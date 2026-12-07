#ifndef __INC_METIN_II_ASYNCSQL_H__
#define __INC_METIN_II_ASYNCSQL_H__

#include "../libthecore/include/stdafx.h"
#include "../libthecore/include/log.h"

#include <string>
#include <queue>
#include <vector>
#include <map>
#include <mysql/mysql.h>
#include <mysql/errmsg.h>
#include <mysql/mysqld_error.h>
#include <memory>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <functional>
#include <mutex>
#include <thread>

#define QUERY_MAX_LEN 8192

typedef struct _SQLResult
{
	_SQLResult()
	   	: pSQLResult(nullptr), uiNumRows(0), uiAffectedRows(0), uiInsertID(0)
	{
	}

	~_SQLResult()
	{
		if (pSQLResult)
		{
			mysql_free_result(pSQLResult);
			pSQLResult = nullptr;
		}
	}

	MYSQL_RES *	pSQLResult;
	uint32_t		uiNumRows;
	uint32_t		uiAffectedRows;
	uint32_t		uiInsertID;
} SQLResult;

typedef struct _SQLMsg
{
	_SQLMsg() : m_pkSQL(nullptr), iID(0), uiResultPos(0), pvUserData(nullptr), bReturn(false), uiSQLErrno(0)
	{
	}

	~_SQLMsg()
	{
		auto first = vec_pkResult.begin();
		const auto past = vec_pkResult.end();

		while (first != past)
			delete *(first++);

		vec_pkResult.clear();
	}

	void Store(bool keepResults)
	{
		int nextResult;
		do
		{
			auto pRes = std::make_unique<SQLResult>();

			pRes->pSQLResult = mysql_store_result(m_pkSQL);
			pRes->uiInsertID = mysql_insert_id(m_pkSQL);
			pRes->uiAffectedRows = mysql_affected_rows(m_pkSQL);

			if (pRes->pSQLResult)
			{
				pRes->uiNumRows = mysql_num_rows(pRes->pSQLResult);
			}
			else
			{
				pRes->uiNumRows = 0;
			}

			if (!pRes->pSQLResult && mysql_field_count(m_pkSQL) != 0 && mysql_errno(m_pkSQL))
				uiSQLErrno = mysql_errno(m_pkSQL);
			if (keepResults)
				vec_pkResult.push_back(pRes.release());

			if (uiSQLErrno)
				return;
			nextResult = mysql_next_result(m_pkSQL);
		} while (nextResult == 0);

		if (nextResult > 0)
			uiSQLErrno = mysql_errno(m_pkSQL);
	}

	SQLResult * Get() const
	{
		if (uiResultPos >= vec_pkResult.size())
			return nullptr;

		return vec_pkResult[uiResultPos];
	}

	bool Next()
	{
		if (uiResultPos + 1 >= vec_pkResult.size())
			return false;

		++uiResultPos;
		return true;
	}

	MYSQL *			m_pkSQL;
	int				iID;
	std::string			stQuery;

	std::vector<SQLResult *>	vec_pkResult;
	unsigned int		uiResultPos;

	std::function<void(_SQLMsg&)> resultCallback;
	void *			pvUserData;
	bool			bReturn;

	unsigned int		uiSQLErrno;
} SQLMsg;

class CAsyncSQL
{
	public:
		CAsyncSQL();
		virtual ~CAsyncSQL();

		void		Quit();

		bool   		Setup(const char * c_pszHost, const char * c_pszUser, const char * c_pszPassword, const char * c_pszDB, const char * c_pszLocale,
			bool bNoThread = false, int iPort = 0);
		bool		Setup(CAsyncSQL * sql, bool bNoThread = false);

		bool		IsConnected() const { return m_bConnected; }
		bool		QueryLocaleSet();

		void		AsyncQuery(const char * c_pszQuery);
		void		ReturnQuery(const char * c_pszQuery, void * pvUserData);
		void		ReturnQuery(const std::string& query, std::function<void(SQLMsg&)> callback);
		std::unique_ptr<SQLMsg>	DirectQuery(const char * c_pszQuery);

		DWORD		CountQuery() const;
		DWORD		CountResult() const;

		void		PushResult(SQLMsg * p);
		bool		PopResult(SQLMsg ** pp);

		MYSQL *		GetSQLHandle();

		int			CountQueryFinished() const;
		void		ResetQueryFinished();

		size_t		EscapeString(char* dst, size_t dstSize, const char *src, size_t srcSize);

		int GetCopiedQueryCount() const;
		void ResetCopiedQueryCount();

	protected:
		bool ApplyLocale();
		std::string m_stLocale;
		std::mutex m_mtxSession;

	private:
		bool Connect();
		void Disconnect();
		void ExecuteQuery(SQLMsg& message, bool keepResults);
		void PushQuery(SQLMsg* message);
		void ChildLoop();

		MYSQL m_hDB;

		std::string	m_stHost;
		std::string	m_stUser;
		std::string	m_stPassword;
		std::string	m_stDB;

		int m_iPort = 0;
		std::atomic<int> m_iMsgCount{0};
		std::atomic<int> m_iQueryFinished{0};
		std::atomic<int> m_iCopiedQuery{0};
		std::atomic<bool> m_bConnected{false};
		bool m_handleInitialized = false;
		std::chrono::steady_clock::time_point m_nextConnectAttempt = std::chrono::steady_clock::time_point::min();

		std::queue<SQLMsg*> m_queue_query;
		std::queue<SQLMsg*> m_queue_result;
		mutable std::mutex m_mtxQuery;
		mutable std::mutex m_mtxResult;
		std::condition_variable m_cvQuery;
		bool m_bEnd = false;
		std::thread m_thread;
};

class CAsyncSQL2 : public CAsyncSQL
{
	public:
		void SetLocale ( const std::string & stLocale );
};

#endif

