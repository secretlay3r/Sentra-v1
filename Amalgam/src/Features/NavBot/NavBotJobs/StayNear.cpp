#include "StayNear.h"
#include "../NavEngine/NavEngine.h"
#include "../../Players/PlayerUtils.h"
#include <unordered_set>

bool CNavBotStayNear::StayNearTarget(int iEntIndex)
{
	auto pEntity = I::ClientEntityList->GetClientEntity(iEntIndex);
	if (!pEntity)
		return false;

	Vector vOrigin;


	if (!F::BotUtils.GetDormantOrigin(iEntIndex, vOrigin))
		return false;

	auto pLocalArea = F::NavEngine.GetLocalNavArea();


	vOrigin.z += PLAYER_CROUCHED_JUMP_HEIGHT;


	std::vector<std::pair<CNavArea*, float>> vGoodAreas{};

	for (auto& tArea : F::NavEngine.GetNavFile()->m_vAreas)
	{
		auto vAreaOrigin = tArea.m_vCenter;


		if (!IsAreaValidForStayNear(vOrigin, &tArea, false))
			continue;


		vGoodAreas.emplace_back(&tArea, (vOrigin).DistTo(vAreaOrigin));
	}

	if (F::NavBotCore.m_tSelectedConfig.m_bPreferFar)
		std::sort(vGoodAreas.begin(), vGoodAreas.end(), [](std::pair<CNavArea*, float> a, std::pair<CNavArea*, float> b) { return a.second > b.second; });
	else
		std::sort(vGoodAreas.begin(), vGoodAreas.end(), [](std::pair<CNavArea*, float> a, std::pair<CNavArea*, float> b) { return a.second < b.second; });


	if (std::ranges::any_of(vGoodAreas, [&](std::pair<CNavArea*, float> pair) -> bool
		{
			return F::NavEngine.NavTo(pair.first->m_vCenter, PriorityListEnum::StayNear, true, !F::NavEngine.IsPathing());
		})
		)
	{
		m_iStayNearTargetIdx = pEntity->entindex();
		if (auto pPlayerResource = H::Entities.GetResource())
			m_sFollowTargetName = SDK::ConvertUtf8ToWide(pPlayerResource->GetName(pEntity->entindex()));
		return true;
	}

	return false;
}

bool CNavBotStayNear::IsAreaValidForStayNear(Vector vEntOrigin, CNavArea* pArea, bool bFixLocalZ)
{
	if (bFixLocalZ)
		vEntOrigin.z += PLAYER_CROUCHED_JUMP_HEIGHT;
	auto vAreaOrigin = pArea->m_vCenter;
	vAreaOrigin.z += PLAYER_CROUCHED_JUMP_HEIGHT;

	float flDist = vEntOrigin.DistTo(vAreaOrigin);

	if (flDist < F::NavBotCore.m_tSelectedConfig.m_flMinFullDanger)
		return false;


	if (F::NavEngine.GetFreeBlacklist()->find(pArea) != F::NavEngine.GetFreeBlacklist()->end())
		return false;


	if (flDist > F::NavBotCore.m_tSelectedConfig.m_flMax)
		return false;

	CGameTrace trace = {};
	CTraceFilterWorldAndPropsOnly filter = {};


	SDK::Trace(vEntOrigin, vAreaOrigin, MASK_SHOT | CONTENTS_GRATE, &filter, &trace);
	return trace.fraction == 1.f;
}

int CNavBotStayNear::IsStayNearTargetValid(CTFPlayer* pLocal, CTFWeaponBase* pWeapon, int iEntIndex)
{
	int iShouldTarget = F::BotUtils.ShouldTarget(pLocal, pWeapon, iEntIndex);
	int iResult = iEntIndex ? iShouldTarget : 0;
	return iResult;
}

bool CNavBotStayNear::Run(CTFPlayer* pLocal, CTFWeaponBase* pWeapon)
{
	static Timer tStaynearCooldown{};
	static Timer tInvalidTargetTimer{};
	static int iStayNearTargetIdx = -1;



	constexpr int MAX_STAYNEAR_CHECKS_RANGE = 3;
	constexpr int MAX_STAYNEAR_CHECKS_CLOSE = 2;


	if (!(Vars::Misc::Movement::NavBot::Preferences.Value & Vars::Misc::Movement::NavBot::PreferencesEnum::StalkEnemies))
	{
		iStayNearTargetIdx = -1;
		return false;
	}



	if (!tStaynearCooldown.Run(F::NavBotCore.m_tSelectedConfig.m_bPreferFar ? 2.f : 0.5f))
		return F::NavEngine.m_eCurrentPriority == PriorityListEnum::StayNear;


	if (F::NavEngine.m_eCurrentPriority > PriorityListEnum::StayNear)
	{
		iStayNearTargetIdx = -1;
		return false;
	}

	int iPreviousTargetValid = IsStayNearTargetValid(pLocal, pWeapon, iStayNearTargetIdx);

	if (iPreviousTargetValid)
	{
		tInvalidTargetTimer.Update();


		int iPriority = H::Entities.GetPriority(iStayNearTargetIdx);
		if (iPriority > F::PlayerUtils.m_vTags[F::PlayerUtils.TagToIndex(DEFAULT_TAG)].m_iPriority)
		{
			if (StayNearTarget(iStayNearTargetIdx))
				return true;
		}

		Vector vOrigin;
		if (F::BotUtils.GetDormantOrigin(iStayNearTargetIdx, vOrigin))
		{

			if (F::NavEngine.IsPathing())
			{
				auto pCrumbs = F::NavEngine.GetCrumbs();

				if (pCrumbs->size() > 2)
				{
					auto tLastCrumb = (*pCrumbs)[pCrumbs->size() - 2];

					if (IsAreaValidForStayNear(vOrigin, tLastCrumb.m_pNavArea))
						return true;
				}
			}

			else if (F::NavBotCore.m_tSelectedConfig.m_bPreferFar && IsAreaValidForStayNear(vOrigin, F::NavEngine.GetLocalNavArea()))
				return true;
		}

		if (StayNearTarget(iStayNearTargetIdx))
			return true;

	}

	else if (iPreviousTargetValid == -1 && !tInvalidTargetTimer.Check(0.1f))
		return F::NavEngine.m_eCurrentPriority == PriorityListEnum::StayNear;


	iStayNearTargetIdx = -1;
	tInvalidTargetTimer.Update();


	if (F::NavEngine.m_eCurrentPriority == PriorityListEnum::StayNear)
		F::NavEngine.CancelPath();

	std::vector<std::pair<int, int>> vPriorityPlayers{};
	std::unordered_set<int> sHasPriority{};
	for (const auto& pEntity : H::Entities.GetGroup(EGroupType::PLAYERS_ENEMIES))
	{
		int iPriority = H::Entities.GetPriority(pEntity->entindex());
		if (iPriority > F::PlayerUtils.m_vTags[F::PlayerUtils.TagToIndex(DEFAULT_TAG)].m_iPriority)
		{
			vPriorityPlayers.push_back({ pEntity->entindex(), iPriority });
			sHasPriority.insert(pEntity->entindex());
		}
	}
	std::sort(vPriorityPlayers.begin(), vPriorityPlayers.end(), [](std::pair<int, int> a, std::pair<int, int> b) { return a.second > b.second; });


	for (auto [iPlayerIdx, _] : vPriorityPlayers)
	{
		if (!IsStayNearTargetValid(pLocal, pWeapon, iPlayerIdx))
			continue;

		if (StayNearTarget(iPlayerIdx))
		{
			iStayNearTargetIdx = iPlayerIdx;
			return true;
		}
	}


	int iCalls = 0;
	auto iAdvanceCount = F::NavBotCore.m_tSelectedConfig.m_bPreferFar ? MAX_STAYNEAR_CHECKS_RANGE : MAX_STAYNEAR_CHECKS_CLOSE;
	std::vector<std::pair<int, float>> vSortedPlayers{};
	for (auto pEntity : H::Entities.GetGroup(EGroupType::PLAYERS_ENEMIES))
	{
		if (iCalls >= iAdvanceCount)
			break;
		iCalls++;


		if (sHasPriority.contains(pEntity->entindex()))
			continue;

		auto iPlayerIdx = pEntity->entindex();
		if (!IsStayNearTargetValid(pLocal, pWeapon, iPlayerIdx))
		{
			iCalls--;
			continue;
		}

		Vector vOrigin;
		if (!F::BotUtils.GetDormantOrigin(iPlayerIdx, vOrigin))
			continue;

		vSortedPlayers.push_back({ iPlayerIdx, vOrigin.DistTo(pLocal->GetAbsOrigin()) });
	}
	if (!vSortedPlayers.empty())
	{
		std::sort(vSortedPlayers.begin(), vSortedPlayers.end(), [](std::pair<int, float> a, std::pair<int, float> b) { return a.second < b.second; });

		for (auto [iIdx, _] : vSortedPlayers)
		{

			if (StayNearTarget(iIdx))
			{
				iStayNearTargetIdx = iIdx;
				return true;
			}
		}
	}




	tStaynearCooldown.Update();
	return false;
}
