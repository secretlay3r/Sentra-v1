#pragma once
#include "Map.h"

Enum(PriorityList, None,
	 Patrol = 5,
	 LowPrioGetHealth,
	 StayNear,
	 RunReload, RunSafeReload,
	 SnipeSentry,
	 Capture,
	 GetAmmo,
	 MeleeAttack,
	 Engineer,
	 GetHealth,
	 EscapeSpawn, EscapeDanger,
	 Followbot
)

struct Crumb_t
{
	CNavArea* m_pNavArea = nullptr;
	Vector m_vPos = {};
	bool m_bRequiresDrop = false;
	float m_flDropHeight = 0.f;
	float m_flApproachDistance = 0.f;
	Vector m_vApproachDir = {};
};

struct RespawnRoom_t
{
	int m_iTeam = 0;
	TriggerData_t tData = {};
};

class CNavEngine
{
private:
	std::unique_ptr<CMap> m_pMap;
	std::vector<Crumb_t> m_vCrumbs;
	std::vector<RespawnRoom_t> m_vRespawnRooms;
	std::vector<CNavArea*> m_vRespawnRoomExitAreas;
	CNavArea* m_pLocalArea;

	Timer m_tTimeSpentOnCrumbTimer = {};
	Timer m_tInactivityTimer = {};

	bool m_bCurrentNavToLocal = false;
	bool m_bRepathOnFail = false;
	bool m_bPathing = false;
	bool m_bUpdatedRespawnRooms = false;

	bool IsSetupTime();


	void AbandonPath();
	void UpdateRespawnRooms();
public:


	bool IsVectorVisibleNavigation(const Vector vFrom, const Vector vTo, unsigned int nMask = MASK_SHOT_HULL);

	bool IsPlayerPassableNavigation(const Vector vFrom, Vector vTo, unsigned int nMask = MASK_PLAYERSOLID);


	bool IsPathing() { return !m_vCrumbs.empty(); }


	bool IsNavMeshLoaded() const { return m_pMap && m_pMap->m_eState == NavStateEnum::Active; }
	std::string GetNavFilePath() const { return m_pMap ? m_pMap->m_sMapName : ""; }
	bool HasRespawnRooms() const { return !m_vRespawnRooms.empty(); }

	void ClearRespawnRooms() { m_vRespawnRooms.clear(); }
	void AddRespawnRoom(int iTeam, TriggerData_t tTrigger) { m_vRespawnRooms.emplace_back(iTeam, tTrigger); }

	std::vector<CNavArea*>* GetRespawnRoomExitAreas() { return &m_vRespawnRoomExitAreas; }

	CNavArea* FindClosestNavArea(const Vector vOrigin, bool bLocalOrigin = true) { return m_pMap->FindClosestNavArea(vOrigin, bLocalOrigin); }
	CNavFile* GetNavFile() { return &m_pMap->m_navfile; }


	std::vector<Crumb_t>* GetCrumbs() { return &m_vCrumbs; }


	std::unordered_map<CNavArea*, BlacklistReason_t>* GetFreeBlacklist() { return &m_pMap->m_mFreeBlacklist; }
	std::unordered_map<CNavArea*, BlacklistReason_t> GetFreeBlacklist(BlacklistReason_t tReason)
	{
		std::unordered_map<CNavArea*, BlacklistReason_t> mReturnMap;
		for (auto&[pNav, tBlacklist] : m_pMap->m_mFreeBlacklist)
		{

			if (tBlacklist.m_eValue == tReason.m_eValue)
				mReturnMap[pNav] = tBlacklist;
		}
		return mReturnMap;
	}


	void ClearFreeBlacklist() const { m_pMap->m_mFreeBlacklist.clear(); }
	void ClearFreeBlacklist(BlacklistReason_t tReason)
	{
		std::erase_if(m_pMap->m_mFreeBlacklist, [&tReason](const auto& entry)
					  {
						  return entry.second.m_eValue == tReason.m_eValue;
					  });
	}


	bool IsReady(bool bRoundCheck = false);
	bool IsBlacklistIrrelevant();


	void CancelPath();

	PriorityListEnum::PriorityListEnum m_eCurrentPriority = PriorityListEnum::None;
	Crumb_t m_tCurrentCrumb;
	Crumb_t m_tLastCrumb;
	Vector m_vLastDestination;

public:
	void FollowCrumbs(CTFPlayer* pLocal, CTFWeaponBase* pWeapon, CUserCmd* pCmd);
	void VischeckPath();
	void CheckBlacklist(CTFPlayer* pLocal);
	void UpdateStuckTime(CTFPlayer* pLocal);


	bool NavTo(const Vector& vDestination, PriorityListEnum::PriorityListEnum ePriority = PriorityListEnum::Patrol, bool bShouldRepath = true, bool bNavToLocal = true, bool bIsRepath = true);

	float GetPathCost(const Vector& vLocalOrigin, const Vector& vDestination);

	CNavArea* GetLocalNavArea() const { return m_pLocalArea; }
	CNavArea* GetLocalNavArea(const Vector& vLocalOrigin);

	void Run(CTFPlayer* pLocal, CTFWeaponBase* pWeapon, CUserCmd* pCmd);
	void Reset(bool bForced = false);
	void Render();
};

ADD_FEATURE(CNavEngine, NavEngine);