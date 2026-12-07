#include <cstdlib>
#include <cstring>

#include "AsyncSQL.h"

CAsyncSQL::CAsyncSQL() : m_hDB{}
{
}

CAsyncSQL::~CAsyncSQL()
{
	Quit();
	Disconnect();
}

void CAsyncSQL::Disconnect()
{
	m_bConnected = false;
	if (m_handleInitialized)
	{
		mysql_close(&m_hDB);
		m_handleInitialized = false;
	}
}

bool CAsyncSQL::QueryLocaleSet()
{
	std::lock_guard lock(m_mtxSession);
	return !IsConnected() || ApplyLocale();
}

bool CAsyncSQL::ApplyLocale()
{
	if (m_stLocale.empty() || m_stLocale == "ascii")
		return true;

	if (mysql_set_character_set(&m_hDB, m_stLocale.c_str()) == 0)
		return true;

	sys_err("Cannot set SQL charset %s, errno %u", m_stLocale.c_str(), mysql_errno(&m_hDB));
	m_bConnected = false;
	return false;
}

bool CAsyncSQL::Connect()
{
	if (IsConnected())
		return true;

	const auto now = std::chrono::steady_clock::now();
	if (now < m_nextConnectAttempt)
		return false;

	Disconnect();
	if (!mysql_init(&m_hDB))
	{
		m_nextConnectAttempt = now + std::chrono::seconds(1);
		sys_err("mysql_init failed");
		return false;
	}

	m_handleInitialized = true;
	constexpr unsigned int connectTimeout = 3;
	constexpr unsigned int ioTimeout = 5;
	constexpr bool reconnect = false;
	if (mysql_options(&m_hDB, MYSQL_OPT_CONNECT_TIMEOUT, &connectTimeout) ||
		mysql_options(&m_hDB, MYSQL_OPT_READ_TIMEOUT, &ioTimeout) ||
		mysql_options(&m_hDB, MYSQL_OPT_WRITE_TIMEOUT, &ioTimeout) ||
		mysql_options(&m_hDB, MYSQL_OPT_RECONNECT, &reconnect) ||
		(!m_stLocale.empty() && mysql_options(&m_hDB, MYSQL_SET_CHARSET_NAME, m_stLocale.c_str())) ||
		!mysql_real_connect(&m_hDB, m_stHost.c_str(), m_stUser.c_str(), m_stPassword.c_str(),
			m_stDB.c_str(), m_iPort, nullptr, CLIENT_MULTI_STATEMENTS))
	{
		sys_err("Cannot establish SQL session on %s:%d, errno %u",
			m_stHost.c_str(), m_iPort, mysql_errno(&m_hDB));
		m_nextConnectAttempt = std::chrono::steady_clock::now() + std::chrono::seconds(1);
		return false;
	}

	m_bConnected = true;
	return true;
}

bool CAsyncSQL::Setup(CAsyncSQL * sql, bool bNoThread)
{
	return Setup(sql->m_stHost.c_str(),
			sql->m_stUser.c_str(),
			sql->m_stPassword.c_str(),
			sql->m_stDB.c_str(),
			sql->m_stLocale.c_str(),
			bNoThread,
			sql->m_iPort);
}

bool CAsyncSQL::Setup(const char * c_pszHost, const char * c_pszUser, const char * c_pszPassword, const char * c_pszDB, const char * c_pszLocale, bool bNoThread, int iPort)
{
	m_stHost = c_pszHost;
	m_stUser = c_pszUser;
	m_stPassword = c_pszPassword;
	m_stDB = c_pszDB;
	m_iPort = iPort;

	if (c_pszLocale)
	{
		m_stLocale = c_pszLocale;
		sys_log(0, "AsyncSQL: locale %s", m_stLocale.c_str());
	}

	if (bNoThread)
		return Connect();

	m_thread = std::thread([this]
	{
		{
			std::lock_guard lock(m_mtxSession);
			Connect();
		}
		ChildLoop();
		{
			std::lock_guard lock(m_mtxSession);
			Disconnect();
		}
		mysql_thread_end();
	});
	return true;
}

void CAsyncSQL::Quit()
{
	{
		std::lock_guard lock(m_mtxQuery);
		m_bEnd = true;
	}
	m_cvQuery.notify_one();
	if (m_thread.joinable())
		m_thread.join();
}

void CAsyncSQL::ExecuteQuery(SQLMsg& message, bool keepResults)
{
	std::lock_guard lock(m_mtxSession);
	if (!Connect())
		message.uiSQLErrno = CR_CONNECTION_ERROR;
	else if (mysql_real_query(&m_hDB, message.stQuery.c_str(), message.stQuery.size()))
		message.uiSQLErrno = mysql_errno(&m_hDB);
	else
		message.Store(keepResults);

	if (message.uiSQLErrno)
	{
		// The server may already have executed the statement. Only reconnect for later queries.
		switch (message.uiSQLErrno)
		{
			case CR_SERVER_LOST:
			case CR_SERVER_GONE_ERROR:
			case CR_CONNECTION_ERROR:
			case CR_CONN_HOST_ERROR:
			case CR_COMMANDS_OUT_OF_SYNC:
				m_bConnected = false;
				break;
		}
		if (keepResults && !message.Get())
		{
			auto result = new SQLResult;
			result->uiAffectedRows = static_cast<uint32_t>(-1);
			message.vec_pkResult.push_back(result);
		}
		sys_err("SQL query %d failed with errno %u", message.iID, message.uiSQLErrno);
	}
}

std::unique_ptr<SQLMsg> CAsyncSQL::DirectQuery(const char* query)
{
	auto message = std::make_unique<SQLMsg>();
	message->m_pkSQL = &m_hDB;
	message->iID = ++m_iMsgCount;
	message->stQuery = query;
	ExecuteQuery(*message, true);
	return message;
}

void CAsyncSQL::AsyncQuery(const char * c_pszQuery)
{
	const auto p = new SQLMsg;

	p->m_pkSQL = &m_hDB;
	p->iID = ++m_iMsgCount;
	p->stQuery = c_pszQuery;

	PushQuery(p);
}

void CAsyncSQL::ReturnQuery(const char * c_pszQuery, void * pvUserData)
{
	const auto p = new SQLMsg;

	p->m_pkSQL = &m_hDB;
	p->iID = ++m_iMsgCount;
	p->stQuery = c_pszQuery;
	p->bReturn = true;
	p->pvUserData = pvUserData;

	PushQuery(p);
}


void CAsyncSQL::ReturnQuery(const std::string& query, std::function<void(SQLMsg&)> callback)
{
	auto message = new SQLMsg;
	message->m_pkSQL = &m_hDB;
	message->iID = ++m_iMsgCount;
	message->stQuery = query;
	message->bReturn = true;
	message->resultCallback = std::move(callback);
	PushQuery(message);
}

void CAsyncSQL::PushResult(SQLMsg* message)
{
	std::lock_guard lock(m_mtxResult);
	m_queue_result.push(message);
}

bool CAsyncSQL::PopResult(SQLMsg** message)
{
	std::lock_guard lock(m_mtxResult);
	if (m_queue_result.empty())
		return false;

	*message = m_queue_result.front();
	m_queue_result.pop();
	return true;
}

void CAsyncSQL::PushQuery(SQLMsg* message)
{
	{
		std::lock_guard lock(m_mtxQuery);
		m_queue_query.push(message);
	}
	m_cvQuery.notify_one();
}

void CAsyncSQL::ChildLoop()
{
	std::queue<SQLMsg*> batch;
	for (;;)
	{
		{
			std::unique_lock lock(m_mtxQuery);
			m_cvQuery.wait(lock, [this] { return m_bEnd || !m_queue_query.empty(); });
			if (m_queue_query.empty())
				break;
			batch.swap(m_queue_query);
		}

		m_iCopiedQuery += static_cast<int>(batch.size());
		while (!batch.empty())
		{
			std::unique_ptr<SQLMsg> message(batch.front());
			batch.pop();

			const auto start = std::chrono::steady_clock::now();
			ExecuteQuery(*message, message->bReturn);
			const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
				std::chrono::steady_clock::now() - start);
			if (elapsed >= std::chrono::milliseconds(500))
				sys_log(0, "Slow SQL query %d took %lld ms", message->iID, static_cast<long long>(elapsed.count()));

			if (message->bReturn)
				PushResult(message.release());
			++m_iQueryFinished;
		}
	}
}

int CAsyncSQL::GetCopiedQueryCount() const
{
	return m_iCopiedQuery;
}

void CAsyncSQL::ResetCopiedQueryCount()
{
	m_iCopiedQuery = 0;
}

DWORD CAsyncSQL::CountQuery() const
{
	std::lock_guard lock(m_mtxQuery);
	return static_cast<DWORD>(m_queue_query.size());
}

DWORD CAsyncSQL::CountResult() const
{
	std::lock_guard lock(m_mtxResult);
	return static_cast<DWORD>(m_queue_result.size());
}

int CAsyncSQL::CountQueryFinished() const
{
	return m_iQueryFinished;
}

void CAsyncSQL::ResetQueryFinished()
{
	m_iQueryFinished = 0;
}

MYSQL * CAsyncSQL::GetSQLHandle()
{
	return &m_hDB;
}

size_t CAsyncSQL::EscapeString(char* dst, size_t dstSize, const char *src, size_t srcSize)
{
	if (0 == srcSize)
	{
		memset(dst, 0, dstSize);
		return 0;
	}

	if (0 == dstSize)
		return 0;

	if (dstSize < srcSize * 2 + 1)
	{
		char tmp[256];
		const size_t tmpLen = sizeof(tmp) > srcSize ? srcSize : sizeof(tmp);
		strlcpy(tmp, src, tmpLen);

		sys_err("FATAL ERROR!! not enough buffer size (dstSize %u srcSize %u src%s: %s)",
				dstSize, srcSize, tmpLen != srcSize ? "(trimmed to 255 characters)" : "", tmp);

		dst[0] = '\0';
		return 0;
	}

	return mysql_real_escape_string(GetSQLHandle(), dst, src, srcSize);
}


void CAsyncSQL2::SetLocale(const std::string& locale)
{
	std::lock_guard lock(m_mtxSession);
	m_stLocale = locale;
	if (IsConnected())
		ApplyLocale();
}
