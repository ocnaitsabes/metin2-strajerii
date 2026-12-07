#include "stdafx.h"
#include <chrono>
#include <deque>
#include <unordered_set>
#include <fmt/fmt.h>

#include "ClientManager.h"

#include "Main.h"
#include "QID.h"
#include "ItemAwardManager.h"
#include "Cache.h"

extern std::string g_stLocale;
extern int g_test_server;
extern int g_log;

//
// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
// !!!!!!!!!!! IMPORTANT !!!!!!!!!!!!
// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
//
// Check all SELECT syntax on item table before change this function!!!
//
bool CreateItemTableFromRes(MYSQL_RES * res, std::vector<TPlayerItem> * pVec, DWORD dwPID)
{
	if (!res)
	{
		pVec->clear();
		return true;
	}

	int rows;

	if ((rows = mysql_num_rows(res)) <= 0)
	{
		pVec->clear();
		return true;
	}

	pVec->resize(rows);

	for (int i = 0; i < rows; ++i)
	{
		const MYSQL_ROW row = mysql_fetch_row(res);
		TPlayerItem & item = pVec->at(i);

		int cur = 0;

		// Check all SELECT syntax on item table before change this function!!!
		// Check all SELECT syntax on item table before change this function!!!
		// Check all SELECT syntax on item table before change this function!!!
		str_to_number(item.id, row[cur++]);
		str_to_number(item.window, row[cur++]);
		str_to_number(item.pos, row[cur++]);
		str_to_number(item.count, row[cur++]);
		str_to_number(item.vnum, row[cur++]);
		str_to_number(item.alSockets[0], row[cur++]);
		str_to_number(item.alSockets[1], row[cur++]);
		str_to_number(item.alSockets[2], row[cur++]);

		for (int j = 0; j < ITEM_ATTRIBUTE_MAX_NUM; j++)
		{
			str_to_number(item.aAttr[j].bType, row[cur++]);
			str_to_number(item.aAttr[j].sValue, row[cur++]);
		}

		item.owner		= dwPID;
	}

	return true;
}

size_t CreatePlayerSaveQuery(char * pszQuery, size_t querySize, TPlayerTable * pkTab)
{
	size_t queryLen = snprintf(pszQuery, querySize,
			"UPDATE player%s SET "
			"job = %d, "
			"voice = %d, "
			"dir = %d, "
			"x = %d, "
			"y = %d, "
			"z = %d, "
			"map_index = %d, "
			"exit_x = %ld, "
			"exit_y = %ld, "
			"exit_map_index = %ld, "
			"hp = %d, "
			"mp = %d, "
			"stamina = %d, "
			"random_hp = %d, "
			"random_sp = %d, "
			"playtime = %d, "
			"level = %d, "
			"level_step = %d, "
			"st = %d, "
			"ht = %d, "
			"dx = %d, "
			"iq = %d, "
			"gold = %d, "
			"exp = %u, "
			"stat_point = %d, "
			"skill_point = %d, "
			"sub_skill_point = %d, "
			"stat_reset_count = %d, "
			"ip = '%s', "
			"part_main = %d, "
			"part_hair = %d, "
			#ifdef ENABLE_ACCE_COSTUME_SYSTEM
			"part_acce = %d, "
			#endif
			"last_play = NOW(), "
			"skill_group = %d, "
			"alignment = %ld, "
			"horse_level = %d, "
			"horse_riding = %d, "
			"horse_hp = %d, "
			"horse_hp_droptime = %u, "
			"horse_stamina = %d, "
			"horse_skill_point = %d, "
			#ifdef ENABLE_CHEQUE_SYSTEM
			"cheque = %d, "
			#endif
			,
		GetTablePostfix(),
		pkTab->job,
		pkTab->voice,
		pkTab->dir,
		pkTab->x,
		pkTab->y,
		pkTab->z,
		pkTab->lMapIndex,
		pkTab->lExitX,
		pkTab->lExitY,
		pkTab->lExitMapIndex,
		pkTab->hp,
		pkTab->sp,
		pkTab->stamina,
		pkTab->sRandomHP,
		pkTab->sRandomSP,
		pkTab->playtime,
		pkTab->level,
		pkTab->level_step,
		pkTab->st,
		pkTab->ht,
		pkTab->dx,
		pkTab->iq,
		pkTab->gold,
		pkTab->exp,
		pkTab->stat_point,
		pkTab->skill_point,
		pkTab->sub_skill_point,
		pkTab->stat_reset_count,
		pkTab->ip,
		pkTab->parts[PART_MAIN],
		pkTab->parts[PART_HAIR],
		#ifdef ENABLE_ACCE_COSTUME_SYSTEM
		pkTab->parts[PART_ACCE],
		#endif
		pkTab->skill_group,
		pkTab->lAlignment,
		pkTab->horse.bLevel,
		pkTab->horse.bRiding,
		pkTab->horse.sHealth,
		pkTab->horse.dwHorseHealthDropTime,
		pkTab->horse.sStamina,
		pkTab->horse_skill_point
		#ifdef ENABLE_CHEQUE_SYSTEM
		, pkTab->cheque
		#endif
	);

	static char text[8192 + 1];

	CDBManager::instance().EscapeString(text, pkTab->skills, sizeof(pkTab->skills));
	queryLen += snprintf(pszQuery + queryLen, querySize - queryLen, "skill_level = '%s', ", text);

	CDBManager::instance().EscapeString(text, pkTab->quickslot, sizeof(pkTab->quickslot));
	queryLen += snprintf(pszQuery + queryLen, querySize - queryLen, "quickslot = '%s' ", text);

	queryLen += snprintf(pszQuery + queryLen, querySize - queryLen, " WHERE id=%d", pkTab->id);
	return queryLen;
}

CPlayerTableCache * CClientManager::GetPlayerCache(DWORD id)
{
	const auto it = m_map_playerCache.find(id);

	if (it == m_map_playerCache.end())
		return nullptr;

	TPlayerTable* pTable = it->second->Get(false);
	pTable->logoff_interval = GetCurrentTime() - it->second->GetLastUpdateTime();
	return it->second;
}

void CClientManager::PutPlayerCache(TPlayerTable * pNew)
{
	CPlayerTableCache * c;

	c = GetPlayerCache(pNew->id);

	if (!c)
	{
		c = new CPlayerTableCache;
		m_map_playerCache.emplace(pNew->id, c);
	}

	c->Put(pNew);
}

/*
 * PLAYER LOAD
 */
void CClientManager::QUERY_PLAYER_LOAD(CPeer * peer, DWORD dwHandle, TPlayerLoadPacket * packet)
{
	if (m_deletingPlayers.count(packet->player_id))
	{
		peer->EncodeHeader(HEADER_DG_PLAYER_LOAD_FAILED, dwHandle, 0);
		return;
	}

	CPlayerTableCache * c;
	TPlayerTable * pTab;

	CLoginData * pLoginData = GetLoginDataByAID(packet->account_id);

	if (pLoginData)
	{
		for (int n = 0; n < PLAYER_PER_ACCOUNT; ++n)
			if (pLoginData->GetAccountRef().players[n].dwID != 0)
				DeleteLogoutPlayer(pLoginData->GetAccountRef().players[n].dwID);
	}

	//----------------------------------------------------------------

	// ---------------------------------------------------------------

	//----------------------------------

	//----------------------------------
	if ((c = GetPlayerCache(packet->player_id)))
	{
		CLoginData * pkLD = GetLoginDataByAID(packet->account_id);

		if (!pkLD || pkLD->IsPlay())
		{
			sys_log(0, "PLAYER_LOAD_ERROR: LoginData %p IsPlay %d", pkLD, pkLD ? pkLD->IsPlay() : 0);
			peer->EncodeHeader(HEADER_DG_PLAYER_LOAD_FAILED, dwHandle, 0);
			return;
		}

		pTab = c->Get();

		pkLD->SetPlay(true);
		thecore_memcpy(pTab->aiPremiumTimes, pkLD->GetPremiumPtr(), sizeof(pTab->aiPremiumTimes));

		peer->EncodeHeader(HEADER_DG_PLAYER_LOAD_SUCCESS, dwHandle, sizeof(TPlayerTable));
		peer->Encode(*pTab);

		if (packet->player_id != pkLD->GetLastPlayerID())
		{
			TPacketNeedLoginLogInfo logInfo;
			logInfo.dwPlayerID = packet->player_id;

			pkLD->SetLastPlayerID( packet->player_id );

			peer->EncodeHeader( HEADER_DG_NEED_LOGIN_LOG, dwHandle, sizeof(TPacketNeedLoginLogInfo) );
			peer->Encode(logInfo);
		}

		char szQuery[1024] = { 0, };

		TItemCacheSet * pSet = GetItemCacheSet(pTab->id);

		sys_log(0, "[PLAYER_LOAD] ID %s pid %d gold %d ", pTab->name, pTab->id, pTab->gold);

		//--------------------------------------------

		//--------------------------------------------

		/////////////////////////////////////////////

		/////////////////////////////////////////////
		if (pSet)
		{
			static std::vector<TPlayerItem> s_items;
			s_items.resize(pSet->size());

			DWORD dwCount = 0;
			auto it = pSet->begin();

			while (it != pSet->end())
			{
				CItemCache * c = *it++;
				const TPlayerItem * p = c->Get();

				if (p->vnum)
					thecore_memcpy(&s_items[dwCount++], p, sizeof(TPlayerItem));
			}

			if (g_test_server)
				sys_log(0, "ITEM_CACHE: HIT! %s count: %u", pTab->name, dwCount);

			peer->EncodeHeader(HEADER_DG_ITEM_LOAD, dwHandle, sizeof(DWORD) + sizeof(TPlayerItem) * dwCount);
			peer->EncodeDWORD(dwCount);

			if (dwCount)
				peer->Encode(&s_items[0], sizeof(TPlayerItem) * dwCount);

			// Quest
			snprintf(szQuery, sizeof(szQuery),
					"SELECT dwPID,szName,szState,lValue FROM quest%s WHERE dwPID=%d AND lValue<>0",
					GetTablePostfix(), pTab->id);

			CDBManager::instance().ReturnQuery(szQuery, QID_QUEST, peer->GetHandle(), new ClientHandleInfo(dwHandle,0,packet->account_id));

			// Affect
			snprintf(szQuery, sizeof(szQuery),
					"SELECT dwPID,bType,bApplyOn,lApplyValue,dwFlag,lDuration,lSPCost FROM affect%s WHERE dwPID=%d",
					GetTablePostfix(), pTab->id);
			// @fixme402 ClientHandleInfo+pTab->id
			CDBManager::instance().ReturnQuery(szQuery, QID_AFFECT, peer->GetHandle(), new ClientHandleInfo(dwHandle, pTab->id));
		}
		/////////////////////////////////////////////

		/////////////////////////////////////////////
		else
		{
			snprintf(szQuery, sizeof(szQuery),
					"SELECT id,`window`+0,pos,count,vnum,socket0,socket1,socket2,attrtype0,attrvalue0,attrtype1,attrvalue1,attrtype2,attrvalue2,attrtype3,attrvalue3,attrtype4,attrvalue4,attrtype5,attrvalue5,attrtype6,attrvalue6 "
					"FROM item%s WHERE owner_id=%d AND (`window` in ('INVENTORY','EQUIPMENT','DRAGON_SOUL_INVENTORY','BELT_INVENTORY'))",
					GetTablePostfix(), pTab->id);

			CDBManager::instance().ReturnQuery(szQuery,
					QID_ITEM,
					peer->GetHandle(),
					new ClientHandleInfo(dwHandle, pTab->id));
			snprintf(szQuery, sizeof(szQuery),
					"SELECT dwPID, szName, szState, lValue FROM quest%s WHERE dwPID=%d",
					GetTablePostfix(), pTab->id);

			CDBManager::instance().ReturnQuery(szQuery,
					QID_QUEST,
					peer->GetHandle(),
					new ClientHandleInfo(dwHandle, pTab->id));
			snprintf(szQuery, sizeof(szQuery),
					"SELECT dwPID, bType, bApplyOn, lApplyValue, dwFlag, lDuration, lSPCost FROM affect%s WHERE dwPID=%d",
					GetTablePostfix(), pTab->id);

			CDBManager::instance().ReturnQuery(szQuery,
					QID_AFFECT,
					peer->GetHandle(),
					new ClientHandleInfo(dwHandle, pTab->id));
		}
		//ljw
		//return;
	}
	//----------------------------------

	//----------------------------------
	else
	{
		sys_log(0, "[PLAYER_LOAD] Load from PlayerDB pid[%d]", packet->player_id);

		char queryStr[QUERY_MAX_LEN];

		//--------------------------------------------------------------

		//--------------------------------------------------------------
		snprintf(queryStr, sizeof(queryStr),
				"SELECT "
				"id,name,job,voice,dir,x,y,z,map_index,exit_x,exit_y,exit_map_index,hp,mp,stamina,random_hp,random_sp,playtime,"
				"gold,level,level_step,st,ht,dx,iq,exp,"
				"stat_point,skill_point,sub_skill_point,stat_reset_count,part_base,part_hair,"
				#ifdef ENABLE_ACCE_COSTUME_SYSTEM
				"part_acce, "
				#endif
				"skill_level,quickslot,skill_group,alignment,horse_level,horse_riding,horse_hp,horse_hp_droptime,horse_stamina,"
				"UNIX_TIMESTAMP(NOW())-UNIX_TIMESTAMP(last_play),horse_skill_point"
#ifdef ENABLE_CHEQUE_SYSTEM
				", cheque "
#endif
				" FROM player%s WHERE id=%d",
				GetTablePostfix(), packet->player_id);

		const auto pkInfo = new ClientHandleInfo(dwHandle, packet->player_id);
		pkInfo->account_id = packet->account_id;
		CDBManager::instance().ReturnQuery(queryStr, QID_PLAYER, peer->GetHandle(), pkInfo);

		//--------------------------------------------------------------

		//--------------------------------------------------------------
		snprintf(queryStr, sizeof(queryStr),
				"SELECT id,`window`+0,pos,count,vnum,socket0,socket1,socket2,attrtype0,attrvalue0,attrtype1,attrvalue1,attrtype2,attrvalue2,attrtype3,attrvalue3,attrtype4,attrvalue4,attrtype5,attrvalue5,attrtype6,attrvalue6 "
				"FROM item%s WHERE owner_id=%d AND (`window` in ('INVENTORY','EQUIPMENT','DRAGON_SOUL_INVENTORY','BELT_INVENTORY'))",
				GetTablePostfix(), packet->player_id);
		CDBManager::instance().ReturnQuery(queryStr, QID_ITEM, peer->GetHandle(), new ClientHandleInfo(dwHandle, packet->player_id));

		//--------------------------------------------------------------

		//--------------------------------------------------------------
		snprintf(queryStr, sizeof(queryStr),
				"SELECT dwPID,szName,szState,lValue FROM quest%s WHERE dwPID=%d",
				GetTablePostfix(), packet->player_id);
		CDBManager::instance().ReturnQuery(queryStr, QID_QUEST, peer->GetHandle(), new ClientHandleInfo(dwHandle, packet->player_id,packet->account_id));

		//--------------------------------------------------------------

		//--------------------------------------------------------------
		snprintf(queryStr, sizeof(queryStr),
				"SELECT dwPID,bType,bApplyOn,lApplyValue,dwFlag,lDuration,lSPCost FROM affect%s WHERE dwPID=%d",
				GetTablePostfix(), packet->player_id);
		CDBManager::instance().ReturnQuery(queryStr, QID_AFFECT, peer->GetHandle(), new ClientHandleInfo(dwHandle, packet->player_id));
	}
}

void CClientManager::ItemAward(CPeer * peer,char* login)
{
	char login_t[LOGIN_MAX_LEN + 1] = "";
	strlcpy(login_t,login,LOGIN_MAX_LEN + 1);
	std::set<TItemAward *> * pSet = ItemAwardManager::instance().GetByLogin(login_t);
	if(pSet == nullptr)
		return;
	typeof(pSet->begin()) it = pSet->begin();
	while(it != pSet->end() )
	{
		const TItemAward * pItemAward = *(it++);
		const char* whyStr = pItemAward->szWhy;
		char cmdStr[ITEM_AWARD_WHY_MAX_LEN + 1] = "";
		strlcpy(cmdStr, whyStr, sizeof(cmdStr));
		char command[20] = "";
		// @fixme203 directly GetCommand instead of strcpy
		GetCommand(cmdStr, command);
		if( !(strcmp(command,"GIFT") ))
		{
			TPacketItemAwardInfromer giftData;
			strlcpy(giftData.login, pItemAward->szLogin, sizeof(giftData.login));
			strlcpy(giftData.command, command, sizeof(giftData.command));
			giftData.vnum = pItemAward->dwVnum;
			ForwardPacket(HEADER_DG_ITEMAWARD_INFORMER,&giftData,sizeof(TPacketItemAwardInfromer));
		}
	}
}
char* CClientManager::GetCommand(char* str, char* command) const
// @fixme203
{
	char* tok;

	if( str && str[0] == '[' )
	{
		tok = strtok(str,"]");
		if (tok && tok[0] != '\0')
			strlcpy(command, &tok[1], 20);
	}

	return command;
}

bool CreatePlayerTableFromRes(MYSQL_RES * res, TPlayerTable * pkTab)
{
	if (mysql_num_rows(res) == 0)
		return false;

	memset(pkTab, 0, sizeof(TPlayerTable));

	const MYSQL_ROW row = mysql_fetch_row(res);

	int	col = 0;

	// "id,name,job,voice,dir,x,y,z,map_index,exit_x,exit_y,exit_map_index,hp,mp,stamina,random_hp,random_sp,playtime,"
	// "gold,level,level_step,st,ht,dx,iq,exp,"
	// "stat_point,skill_point,sub_skill_point,stat_reset_count,part_base,part_hair,"
	// "skill_level,quickslot,skill_group,alignment,horse_level,horse_riding,horse_hp,horse_stamina FROM player%s WHERE id=%d",
	str_to_number(pkTab->id, row[col++]);
	strlcpy(pkTab->name, row[col++], sizeof(pkTab->name));
	str_to_number(pkTab->job, row[col++]);
	str_to_number(pkTab->voice, row[col++]);
	str_to_number(pkTab->dir, row[col++]);
	str_to_number(pkTab->x, row[col++]);
	str_to_number(pkTab->y, row[col++]);
	str_to_number(pkTab->z, row[col++]);
	str_to_number(pkTab->lMapIndex, row[col++]);
	str_to_number(pkTab->lExitX, row[col++]);
	str_to_number(pkTab->lExitY, row[col++]);
	str_to_number(pkTab->lExitMapIndex,  row[col++]);
	str_to_number(pkTab->hp, row[col++]);
	str_to_number(pkTab->sp, row[col++]);
	str_to_number(pkTab->stamina, row[col++]);
	str_to_number(pkTab->sRandomHP, row[col++]);
	str_to_number(pkTab->sRandomSP, row[col++]);
	str_to_number(pkTab->playtime, row[col++]);
	str_to_number(pkTab->gold, row[col++]);
	str_to_number(pkTab->level, row[col++]);
	str_to_number(pkTab->level_step, row[col++]);
	str_to_number(pkTab->st, row[col++]);
	str_to_number(pkTab->ht, row[col++]);
	str_to_number(pkTab->dx, row[col++]);
	str_to_number(pkTab->iq, row[col++]);
	str_to_number(pkTab->exp, row[col++]);
	str_to_number(pkTab->stat_point, row[col++]);
	str_to_number(pkTab->skill_point, row[col++]);
	str_to_number(pkTab->sub_skill_point, row[col++]);
	str_to_number(pkTab->stat_reset_count, row[col++]);
	str_to_number(pkTab->part_base, row[col++]);
	str_to_number(pkTab->parts[PART_HAIR], row[col++]);
#ifdef ENABLE_ACCE_COSTUME_SYSTEM
	str_to_number(pkTab->parts[PART_ACCE], row[col++]);
#endif

	if (row[col])
		thecore_memcpy(pkTab->skills, row[col], sizeof(pkTab->skills));
	else
		memset(&pkTab->skills, 0, sizeof(pkTab->skills));

	col++;

	if (row[col])
		thecore_memcpy(pkTab->quickslot, row[col], sizeof(pkTab->quickslot));
	else
		memset(pkTab->quickslot, 0, sizeof(pkTab->quickslot));

	col++;

	str_to_number(pkTab->skill_group, row[col++]);
	str_to_number(pkTab->lAlignment, row[col++]);

	str_to_number(pkTab->horse.bLevel, row[col++]);
	str_to_number(pkTab->horse.bRiding, row[col++]);
	str_to_number(pkTab->horse.sHealth, row[col++]);
	str_to_number(pkTab->horse.dwHorseHealthDropTime, row[col++]);
	str_to_number(pkTab->horse.sStamina, row[col++]);
	str_to_number(pkTab->logoff_interval, row[col++]);
	str_to_number(pkTab->horse_skill_point, row[col++]);
#ifdef ENABLE_CHEQUE_SYSTEM
	str_to_number(pkTab->cheque, row[col++]);
#endif
	// reset sub_skill_point
	{
		pkTab->skills[123].bLevel = 0; // SKILL_CREATE

		if (pkTab->level > 9)
		{
			const int max_point = pkTab->level - 9;

			const int skill_point =
				MIN(20, pkTab->skills[121].bLevel) +
				MIN(20, pkTab->skills[124].bLevel) +
				MIN(10, pkTab->skills[131].bLevel) +
				MIN(20, pkTab->skills[141].bLevel) +
				MIN(20, pkTab->skills[142].bLevel);

			pkTab->sub_skill_point = max_point - skill_point;
		}
		else
			pkTab->sub_skill_point = 0;
	}

	return true;
}

void CClientManager::RESULT_COMPOSITE_PLAYER(CPeer * peer, SQLMsg * pMsg, DWORD dwQID)
{
	const auto qi = (CQueryInfo *) pMsg->pvUserData;
	const std::unique_ptr<ClientHandleInfo> info((ClientHandleInfo *) qi->pvData);

	MYSQL_RES * pSQLResult = pMsg->Get()->pSQLResult;
	if (!pSQLResult)
	{
		sys_err("null MYSQL_RES QID %u", dwQID);
		return;
	}

	switch (dwQID)
	{
		case QID_PLAYER:
			sys_log(0, "QID_PLAYER %u %u", info->dwHandle, info->player_id);
			RESULT_PLAYER_LOAD(peer, pSQLResult, info.get());

			break;

		case QID_ITEM:
			sys_log(0, "QID_ITEM %u", info->dwHandle);
			RESULT_ITEM_LOAD(peer, pSQLResult, info->dwHandle, info->player_id);
			break;

		case QID_QUEST:
			{
				sys_log(0, "QID_QUEST %u", info->dwHandle);
				RESULT_QUEST_LOAD(peer, pSQLResult, info->dwHandle, info->player_id);

				const ClientHandleInfo*  temp1 = info.get();
				if (temp1 == nullptr)
					break;

				CLoginData* pLoginData1 = GetLoginDataByAID(temp1->account_id);

				if( pLoginData1->GetAccountRef().login == nullptr)
					break;
				if( pLoginData1 == nullptr)
					break;
				sys_log(0,"info of pLoginData1 before call ItemAwardfunction %d",pLoginData1);
				ItemAward(peer,pLoginData1->GetAccountRef().login);
			}
			break;

		case QID_AFFECT:
			sys_log(0, "QID_AFFECT %u", info->dwHandle);
			// @fixme402 RESULT_AFFECT_LOAD+info->player_id
			RESULT_AFFECT_LOAD(peer, pSQLResult, info->dwHandle, info->player_id);
			break;
	}
}

void CClientManager::RESULT_PLAYER_LOAD(CPeer * peer, MYSQL_RES * pRes, ClientHandleInfo * pkInfo)
{
	TPlayerTable tab;

	if (!CreatePlayerTableFromRes(pRes, &tab))
	{
		peer->EncodeHeader(HEADER_DG_PLAYER_LOAD_FAILED, pkInfo->dwHandle, 0);
		return;
	}

	CLoginData * pkLD = GetLoginDataByAID(pkInfo->account_id);

	if (!pkLD || pkLD->IsPlay())
	{
		sys_log(0, "PLAYER_LOAD_ERROR: LoginData %p IsPlay %d", pkLD, pkLD ? pkLD->IsPlay() : 0);
		peer->EncodeHeader(HEADER_DG_PLAYER_LOAD_FAILED, pkInfo->dwHandle, 0);
		return;
	}

	pkLD->SetPlay(true);
	thecore_memcpy(tab.aiPremiumTimes, pkLD->GetPremiumPtr(), sizeof(tab.aiPremiumTimes));

	peer->EncodeHeader(HEADER_DG_PLAYER_LOAD_SUCCESS, pkInfo->dwHandle, sizeof(TPlayerTable));
	peer->Encode(tab);

	if (tab.id != pkLD->GetLastPlayerID())
	{
		TPacketNeedLoginLogInfo logInfo;
		logInfo.dwPlayerID = tab.id;

		pkLD->SetLastPlayerID( tab.id );

		peer->EncodeHeader( HEADER_DG_NEED_LOGIN_LOG, pkInfo->dwHandle, sizeof(TPacketNeedLoginLogInfo) );
		peer->Encode(logInfo);
	}
}

void CClientManager::RESULT_ITEM_LOAD(CPeer * peer, MYSQL_RES * pRes, DWORD dwHandle, DWORD dwPID)
{
	static std::vector<TPlayerItem> s_items;

	CreateItemTableFromRes(pRes, &s_items, dwPID);
	const DWORD dwCount = s_items.size();

	peer->EncodeHeader(HEADER_DG_ITEM_LOAD, dwHandle, sizeof(DWORD) + sizeof(TPlayerItem) * dwCount);
	peer->EncodeDWORD(dwCount);

	CreateItemCacheSet(dwPID);

	// ITEM_LOAD_LOG_ATTACH_PID
	sys_log(0, "ITEM_LOAD: count %u pid %u", dwCount, dwPID);
	// END_OF_ITEM_LOAD_LOG_ATTACH_PID

	if (dwCount)
	{
		peer->Encode(s_items);

		for (DWORD i = 0; i < dwCount; ++i)
			PutItemCache(&s_items[i], true);
	}
}

// @fixme402 (RESULT_AFFECT_LOAD +dwRealPID)
void CClientManager::RESULT_AFFECT_LOAD(CPeer * peer, MYSQL_RES * pRes, DWORD dwHandle, DWORD dwRealPID) const
{
	int iNumRows;
	if ((iNumRows = mysql_num_rows(pRes)) == 0)
	{
		// @fixme402 begin
		static DWORD dwPID;
		static DWORD dwCount = 0;
		static std::vector<TPacketAffectElement> emptyElements;

		dwPID = dwRealPID;
		sys_log(0, "AFFECT_LOAD: count %u PID %u RealPID %u", dwCount, dwPID, dwRealPID);

		peer->EncodeHeader(HEADER_DG_AFFECT_LOAD, dwHandle, sizeof(DWORD) + sizeof(DWORD) + sizeof(TPacketAffectElement) * dwCount);
		peer->Encode(dwPID);
		peer->Encode(dwCount);
		peer->Encode(emptyElements);
		// @fixme402 end
		return;
	}

	static std::vector<TPacketAffectElement> s_elements;
	s_elements.resize(iNumRows);

	DWORD dwPID = 0;

	MYSQL_ROW row;

	for (int i = 0; i < iNumRows; ++i)
	{
		TPacketAffectElement & r = s_elements[i];
		row = mysql_fetch_row(pRes);

		if (dwPID == 0)
			str_to_number(dwPID, row[0]);

		str_to_number(r.dwType, row[1]);
		str_to_number(r.bApplyOn, row[2]);
		str_to_number(r.lApplyValue, row[3]);
		str_to_number(r.dwFlag, row[4]);
		str_to_number(r.lDuration, row[5]);
		str_to_number(r.lSPCost, row[6]);
	}

	const DWORD dwCount = s_elements.size();
	sys_log(0, "AFFECT_LOAD: count %d PID %u", dwCount, dwPID);

	peer->EncodeHeader(HEADER_DG_AFFECT_LOAD, dwHandle, sizeof(DWORD) + sizeof(DWORD) + sizeof(TPacketAffectElement) * dwCount);
	peer->Encode(dwPID);
	peer->Encode(dwCount);
	peer->Encode(s_elements);
}

void CClientManager::RESULT_QUEST_LOAD(CPeer * peer, MYSQL_RES * pRes, DWORD dwHandle, DWORD pid) const
{
	int iNumRows;

	if ((iNumRows = mysql_num_rows(pRes)) == 0)
	{
		const DWORD dwCount = 0;
		peer->EncodeHeader(HEADER_DG_QUEST_LOAD, dwHandle, sizeof(DWORD));
		peer->Encode(dwCount);
		return;
	}

	static std::vector<TQuestTable> s_table;
	s_table.resize(iNumRows);

	MYSQL_ROW row;

	for (int i = 0; i < iNumRows; ++i)
	{
		TQuestTable & r = s_table[i];

		row = mysql_fetch_row(pRes);

		str_to_number(r.dwPID, row[0]);
		strlcpy(r.szName, row[1], sizeof(r.szName));
		strlcpy(r.szState, row[2], sizeof(r.szState));
		str_to_number(r.lValue, row[3]);
	}

	const DWORD dwCount = s_table.size();
	sys_log(0, "QUEST_LOAD: count %d PID %u", dwCount, s_table[0].dwPID);

	peer->EncodeHeader(HEADER_DG_QUEST_LOAD, dwHandle, sizeof(DWORD) + sizeof(TQuestTable) * s_table.size());
	peer->Encode(dwCount);
	peer->Encode(s_table);
}

/*
 * PLAYER SAVE
 */
void CClientManager::QUERY_PLAYER_SAVE(CPeer * peer, DWORD dwHandle, TPlayerTable * pkTab)
{
	if (g_test_server)
		sys_log(0, "PLAYER_SAVE: %s", pkTab->name);

	if (!m_deletingPlayers.count(pkTab->id))
		PutPlayerCache(pkTab);
}

namespace
{
using CreateClock = std::chrono::steady_clock;
constexpr size_t MaxPendingCharacterCreates = 64;
constexpr auto CharacterCreateCooldown = std::chrono::seconds(30);
std::unordered_set<DWORD> pendingCharacterCreates;
std::unordered_set<DWORD> accountsOnCreateCooldown;
std::deque<std::pair<CreateClock::time_point, DWORD>> createCooldowns;
}

void CClientManager::__QUERY_PLAYER_CREATE(CPeer* peer, DWORD handle, TPlayerCreatePacket* packet)
{
	const auto now = CreateClock::now();
	while (!createCooldowns.empty() && createCooldowns.front().first <= now)
	{
		accountsOnCreateCooldown.erase(createCooldowns.front().second);
		createCooldowns.pop_front();
	}

	const DWORD accountId = packet->account_id;
	const auto& player = packet->player_table;
	const auto* nameEnd = static_cast<const char*>(memchr(player.name, '\0', sizeof(player.name)));
	if (packet->account_index >= PLAYER_PER_ACCOUNT || !nameEnd || nameEnd == player.name ||
		pendingCharacterCreates.size() >= MaxPendingCharacterCreates ||
		accountsOnCreateCooldown.count(accountId) || !pendingCharacterCreates.insert(accountId).second)
	{
		peer->EncodeHeader(HEADER_DG_PLAYER_CREATE_FAILED, handle, 0);
		return;
	}

	auto& db = CDBManager::instance();
	char name[sizeof(player.name) * 2 + 1];
	char skills[sizeof(player.skills) * 2 + 1];
	char quickslot[sizeof(player.quickslot) * 2 + 1];
	db.EscapeString(name, player.name, static_cast<unsigned long>(nameEnd - player.name));
	db.EscapeString(skills, player.skills, sizeof(player.skills));
	db.EscapeString(quickslot, player.quickslot, sizeof(player.quickslot));

	const std::string playerTable = std::string("player") + GetTablePostfix();
	const std::string indexTable = std::string("player_index") + GetTablePostfix();
	const auto slot = fmt::format("pid{}", packet->account_index + 1);
	const auto nameValue = fmt::format("'{}'{}", name, g_stLocale == "sjis" ? " COLLATE sjis_japanese_ci" : "");
	const auto values = fmt::format(
		"{}, '{}', {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, 0, {}, 0, '{}', '{}'",
		accountId, name, player.level, player.st, player.ht, player.dx, player.iq,
		player.job, player.voice, player.dir, player.x, player.y, player.z,
		player.hp, player.sp, player.sRandomHP, player.sRandomSP, player.stat_point,
		player.stamina, player.part_base, player.part_base, player.gold, skills, quickslot);

	// Under REPEATABLE READ the name lookup also locks the index gap for a free name.
	// Keep the slot lock, insertion and slot update on one connection and in one transaction.
	const auto query = fmt::format(R"sql(
BEGIN NOT ATOMIC
    DECLARE slot_pid INT UNSIGNED DEFAULT NULL;
    DECLARE existing_name INT UNSIGNED DEFAULT NULL;
    DECLARE new_pid INT UNSIGNED DEFAULT 0;
    DECLARE create_status INT DEFAULT 0;
    DECLARE EXIT HANDLER FOR SQLEXCEPTION BEGIN ROLLBACK; RESIGNAL; END;
    SET TRANSACTION ISOLATION LEVEL REPEATABLE READ;
    START TRANSACTION;
    SELECT {0} INTO slot_pid FROM {1} WHERE id={2} FOR UPDATE;
    IF slot_pid = 0 THEN
        SELECT id INTO existing_name FROM {3} WHERE name={4} LIMIT 1 FOR UPDATE;
        IF existing_name IS NULL THEN
            INSERT INTO {3}
                (account_id,name,level,st,ht,dx,iq,job,voice,dir,x,y,z,hp,mp,random_hp,random_sp,
                 stat_point,stamina,part_base,part_main,part_hair,gold,playtime,skill_level,quickslot)
                VALUES ({5});
            SET new_pid=LAST_INSERT_ID();
            UPDATE {1} SET {0}=new_pid WHERE id={2} AND {0}=0;
            IF ROW_COUNT() <> 1 THEN
                SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Character slot update failed';
            END IF;
            SET create_status=2;
        ELSE
            SET create_status=1;
        END IF;
    ELSEIF slot_pid IS NOT NULL THEN
        SET create_status=1;
    END IF;
    COMMIT;
    SELECT create_status, new_pid;
END)sql", slot, indexTable, accountId, playerTable, nameValue, values);

	TPacketDGCreateSuccess response{};
	response.bAccountCharacterIndex = packet->account_index;
	strlcpy(response.player.szName, player.name, sizeof(response.player.szName));
	response.player.byJob = player.job;
	response.player.byLevel = 1;
	response.player.byST = player.st;
	response.player.byHT = player.ht;
	response.player.byDX = player.dx;
	response.player.byIQ = player.iq;
	response.player.wMainPart = player.part_base;
	response.player.x = player.x;
	response.player.y = player.y;

	db.ReturnQuery(query, [this, handle, accountId, peerId = peer->GetHandle(), response](SQLMsg& message) mutable
	{
		pendingCharacterCreates.erase(accountId);
		auto* result = message.Get();
		MYSQL_ROW row = !message.uiSQLErrno && result && result->pSQLResult ? mysql_fetch_row(result->pSQLResult) : nullptr;
		unsigned int status = 0;
		if (row && row[0] && row[1])
		{
			str_to_number(status, row[0]);
			str_to_number(response.player.dwID, row[1]);
		}

		const bool created = status == 2 && response.player.dwID != 0;
		if (created)
		{
			accountsOnCreateCooldown.insert(accountId);
			createCooldowns.emplace_back(CreateClock::now() + CharacterCreateCooldown, accountId);
		}

		auto* target = GetPeer(peerId);
		if (!target)
			return;

		if (!created)
		{
			target->EncodeHeader(status == 1 ? HEADER_DG_PLAYER_CREATE_ALREADY : HEADER_DG_PLAYER_CREATE_FAILED, handle, 0);
			return;
		}

		target->EncodeHeader(HEADER_DG_PLAYER_CREATE_SUCCESS, handle, sizeof(response));
		target->Encode(&response, sizeof(response));
	});
}

/*
 * PLAYER DELETE
 */
void CClientManager::__QUERY_PLAYER_DELETE(CPeer* peer, DWORD handle, TPlayerDeletePacket* packet)
{
	const auto fail = [peer, handle, slot = packet->account_index]()
	{
		peer->EncodeHeader(HEADER_DG_PLAYER_DELETE_FAILED, handle, 1);
		peer->EncodeBYTE(slot);
	};

	const DWORD playerId = packet->player_id;
	if (!packet->login[0] || !memchr(packet->login, '\0', sizeof(packet->login)) ||
		!playerId || packet->account_index >= PLAYER_PER_ACCOUNT)
	{
		fail();
		return;
	}

	auto* login = GetLoginDataByLogin(packet->login);
	if (!login || login->IsPlay() || login->GetConnectedPeerHandle() != peer->GetHandle() ||
		m_deletingPlayers.size() >= 64 || m_deletingPlayers.count(playerId))
	{
		fail();
		return;
	}

	const auto& account = login->GetAccountRef();
	if (g_stLocale != "sjis" && !IsChinaEventServer() &&
		(strlen(account.social_id) < 7 ||
		strncmp(packet->private_code, account.social_id + strlen(account.social_id) - 7, 7)))
	{
		fail();
		return;
	}

	auto* cache = GetPlayerCache(playerId);
	if (cache && ((!IsChinaEventServer() && cache->Get()->level >= m_iPlayerDeleteLevelLimit) ||
		cache->Get()->level < m_iPlayerDeleteLevelLimitLower))
	{
		fail();
		return;
	}

	m_deletingPlayers.insert(playerId);
	// Cache flushes and the deletion use the same PLAYER worker.
	if (cache)
	{
		cache->Flush();
		m_map_playerCache.erase(playerId);
		delete cache;
	}
	FlushItemCacheSet(playerId);
	DeleteLogoutPlayer(playerId);

	const auto slot = fmt::format("pid{}", packet->account_index + 1);
	const auto query = fmt::format(R"sql(
BEGIN NOT ATOMIC
    DECLARE saved_name VARCHAR(64) DEFAULT NULL;
    DECLARE saved_level INT DEFAULT NULL;
    DECLARE status_code INT DEFAULT 0;
    DECLARE EXIT HANDLER FOR SQLEXCEPTION BEGIN ROLLBACK; RESIGNAL; END;
    START TRANSACTION;
    SELECT p.name,p.level INTO saved_name,saved_level FROM player{0} p JOIN player_index{0} i
        ON i.id=p.account_id AND i.{1}=p.id WHERE p.id={2} AND i.id={3} FOR UPDATE;
    IF saved_level IS NOT NULL AND ({4} OR saved_level < {5}) AND saved_level >= {6} THEN
        INSERT INTO player{0}_deleted SELECT * FROM player{0} WHERE id={2};
        UPDATE player_index{0} SET {1}=0 WHERE id={3} AND {1}={2};
        IF ROW_COUNT() <> 1 THEN
            SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Character slot could not be cleared';
        END IF;
        DELETE FROM player{0} WHERE id={2};
        DELETE FROM item{0} WHERE owner_id={2}
            AND `window` IN ('INVENTORY','EQUIPMENT','DRAGON_SOUL_INVENTORY','BELT_INVENTORY');
        SET status_code=1;
    END IF;
    COMMIT;
    SELECT status_code,saved_name;
END)sql", GetTablePostfix(), slot, playerId, account.id, IsChinaEventServer() ? 1 : 0,
		m_iPlayerDeleteLevelLimit, m_iPlayerDeleteLevelLimitLower);

	CDBManager::instance().ReturnQuery(query, [this, handle, playerId,
		slotIndex = packet->account_index, peerId = peer->GetHandle()](SQLMsg& message)
	{
		m_deletingPlayers.erase(playerId);
		auto* result = message.Get();
		const auto row = !message.uiSQLErrno && result && result->pSQLResult ? mysql_fetch_row(result->pSQLResult) : nullptr;
		const bool deleted = row && row[0] && row[0][0] == '1' && row[1];
		if (deleted)
		{
			auto& db = CDBManager::instance();
			const auto* suffix = GetTablePostfix();
			for (const char* table : {"quest", "affect"})
				db.AsyncQuery(fmt::format("DELETE FROM {}{} WHERE dwPID={}", table, suffix, playerId).c_str());
			db.AsyncQuery(fmt::format("DELETE FROM guild_member{} WHERE pid={}", suffix, playerId).c_str());
			db.AsyncQuery(fmt::format("DELETE FROM myshop_pricelist{} WHERE owner_id={}", suffix, playerId).c_str());
			char name[129];
			db.EscapeString(name, row[1], static_cast<unsigned long>(strlen(row[1])));
			db.AsyncQuery(fmt::format("DELETE FROM messenger_list{} WHERE account='{}' OR companion='{}'",
				suffix, name, name).c_str());
		}

		if (auto* target = GetPeer(peerId))
		{
			target->EncodeHeader(deleted ? HEADER_DG_PLAYER_DELETE_SUCCESS : HEADER_DG_PLAYER_DELETE_FAILED, handle, 1);
			target->EncodeBYTE(slotIndex);
		}
	});
}

void CClientManager::QUERY_ADD_AFFECT(CPeer * peer, TPacketGDAddAffect * p) const
{
	char queryStr[QUERY_MAX_LEN];
	snprintf(queryStr, sizeof(queryStr),
			"REPLACE INTO affect%s (dwPID, bType, bApplyOn, lApplyValue, dwFlag, lDuration, lSPCost) "
			"VALUES(%u, %u, %u, %ld, %u, %ld, %ld)",
			GetTablePostfix(),
			p->dwPID,
			p->elem.dwType,
			p->elem.bApplyOn,
			p->elem.lApplyValue,
			p->elem.dwFlag,
			p->elem.lDuration,
			p->elem.lSPCost);

	CDBManager::instance().AsyncQuery(queryStr);
}

void CClientManager::QUERY_REMOVE_AFFECT(CPeer * peer, TPacketGDRemoveAffect * p) const
{
	char queryStr[QUERY_MAX_LEN];

	snprintf(queryStr, sizeof(queryStr),
			"DELETE FROM affect%s WHERE dwPID=%u AND bType=%u AND bApplyOn=%u",
			GetTablePostfix(), p->dwPID, p->dwType, p->bApplyOn);

	CDBManager::instance().AsyncQuery(queryStr);
}

void CClientManager::InsertLogoutPlayer(DWORD pid)
{
	const auto it = m_map_logout.find(pid);

	if (it != m_map_logout.end())
	{
		if (g_log)
			sys_log(0, "LOGOUT: Update player time pid(%d)", pid);

		it->second->time = time(nullptr);
		return;
	}

	auto pLogout = new TLogoutPlayer;
	pLogout->pid = pid;
	pLogout->time = time(nullptr);
	m_map_logout.emplace(pid, pLogout);

	if (g_log)
		sys_log(0, "LOGOUT: Insert player pid(%d)", pid);
}

void CClientManager::DeleteLogoutPlayer(DWORD pid)
{
	const auto it = m_map_logout.find(pid);

	if (it != m_map_logout.end())
	{
		delete it->second;
		m_map_logout.erase(it);
	}
}

extern int g_iLogoutSeconds;

void CClientManager::UpdateLogoutPlayer()
{
	const time_t now = time(nullptr);

	auto it = m_map_logout.begin();

	while (it != m_map_logout.end())
	{
		const TLogoutPlayer* pLogout = it->second;

		if (now - g_iLogoutSeconds > pLogout->time)
		{
			FlushItemCacheSet(pLogout->pid);
			FlushPlayerCacheSet(pLogout->pid);

			delete pLogout;
			m_map_logout.erase(it++);
		}
		else
			++it;
	}
}

void CClientManager::FlushPlayerCacheSet(DWORD pid)
{
	const auto it = m_map_playerCache.find(pid);

	if (it != m_map_playerCache.end())
	{
		CPlayerTableCache * c = it->second;
		m_map_playerCache.erase(it);

		c->Flush();
		delete c;
	}
}

