#include "EscapeDanger.h"
#include "../NavEngine/NavEngine.h"
#include "../NavEngine/Controllers/FlagController/FlagController.h"
#include "../NavEngine/Controllers/Controller.h"

bool CNavBotDanger::EscapeDanger(CTFPlayer* pLocal)
{
    if (!(Vars::Misc::Movement::NavBot::Preferences.Value & Vars::Misc::Movement::NavBot::PreferencesEnum::EscapeDanger))
		return false;


	if (Vars::Misc::Movement::NavBot::Preferences.Value & Vars::Misc::Movement::NavBot::PreferencesEnum::DontEscapeDangerIntel && F::GameObjectiveController.m_eGameMode == TF_GAMETYPE_CTF)
	{
		auto iFlagCarrierIdx = F::FlagController.GetCarrier(pLocal->m_iTeamNum());
		if (iFlagCarrierIdx == pLocal->entindex())
			return false;
	}


	if (F::NavEngine.m_eCurrentPriority > PriorityListEnum::EscapeDanger ||
		F::NavEngine.m_eCurrentPriority == PriorityListEnum::MeleeAttack ||
		F::NavEngine.m_eCurrentPriority == PriorityListEnum::RunSafeReload)
		return false;



	auto pLocalArea = F::NavEngine.GetLocalNavArea();
	if (pLocalArea->m_iTFAttributeFlags & TF_NAV_SPAWN_ROOM_RED ||
		pLocalArea->m_iTFAttributeFlags & TF_NAV_SPAWN_ROOM_BLUE)
		return false;

	auto pBlacklist = F::NavEngine.GetFreeBlacklist();


	bool bInHighDanger = false;
	bool bInMediumDanger = false;
	bool bInLowDanger = false;

	if (pBlacklist && pBlacklist->contains(pLocalArea))
	{

		if ((*pBlacklist)[pLocalArea].m_eValue == BlacklistReasonEnum::BadBuildSpot)
			return false;


		switch ((*pBlacklist)[pLocalArea].m_eValue)
		{
		case BlacklistReasonEnum::Sentry:
		case BlacklistReasonEnum::Sticky:
		case BlacklistReasonEnum::EnemyInvuln:
			bInHighDanger = true;
			break;
		case BlacklistReasonEnum::SentryMedium:
		case BlacklistReasonEnum::EnemyNormal:
			bInMediumDanger = true;
			break;
		case BlacklistReasonEnum::SentryLow:
		case BlacklistReasonEnum::EnemyDormant:
			bInLowDanger = true;
			break;
		}



		bool bShouldEscape = bInHighDanger ||
		                    (bInMediumDanger && pLocal->m_iHealth() < pLocal->GetMaxHealth() * 0.5f);


		bool bImportantTask = (F::NavEngine.m_eCurrentPriority == PriorityListEnum::Capture ||
		                      F::NavEngine.m_eCurrentPriority == PriorityListEnum::GetHealth ||
		                      F::NavEngine.m_eCurrentPriority == PriorityListEnum::Engineer);

		if (!bShouldEscape && bImportantTask)
			return false;


		if (bInLowDanger && !bInMediumDanger && !bInHighDanger && F::NavEngine.m_eCurrentPriority != 0)
			return false;

		static CNavArea* pTargetArea = nullptr;

		if (F::NavEngine.m_eCurrentPriority == PriorityListEnum::EscapeDanger && !pBlacklist->contains(pTargetArea))
			return true;


		Vector vReferencePosition;
		bool bHasTarget = false;


		if (F::NavEngine.m_eCurrentPriority != 0 && F::NavEngine.m_eCurrentPriority != PriorityListEnum::EscapeDanger && F::NavEngine.IsPathing())
		{

			vReferencePosition = F::NavEngine.GetCrumbs()->back().m_vPos;
			bHasTarget = true;
		}
		else
		{

			vReferencePosition = pLocal->GetAbsOrigin();
		}

		std::vector<std::pair<CNavArea*, float>> vSafeAreas;
		std::vector<CNavArea*> vAreaPointers;


		for (auto& tArea : F::NavEngine.GetNavFile()->m_vAreas)
		{

			vAreaPointers.push_back(&tArea);


			auto it = pBlacklist->find(&tArea);
			if (it != pBlacklist->end())
			{

				bool bContinue = false;
				switch (it->second.m_eValue)
				{
				case BlacklistReasonEnum::Sentry:
				case BlacklistReasonEnum::Sticky:
				case BlacklistReasonEnum::EnemyInvuln:

					bContinue = true;
					break;
				case BlacklistReasonEnum::SentryMedium:
				case BlacklistReasonEnum::EnemyNormal:

					bContinue = !bHasTarget || pLocal->m_iHealth() < pLocal->GetMaxHealth() * 0.5f;
					break;
				default:
					break;
				}
				if (bContinue)
					continue;
			}

			float flDistToReference = tArea.m_vCenter.DistTo(vReferencePosition);
			float flDistToCurrent = tArea.m_vCenter.DistTo(pLocal->GetAbsOrigin());


			if (flDistToCurrent < 2000.f)
			{

				float flScore = bHasTarget ? flDistToReference : flDistToCurrent;
				vSafeAreas.push_back({ &tArea, flScore });
			}
		}


		std::sort(vSafeAreas.begin(), vSafeAreas.end(), [](const std::pair<CNavArea*, float>& a, const std::pair<CNavArea*, float>& b) -> bool
		{
			return a.second < b.second;
		});

		int iCalls = 0;

		for (auto& pArea : vSafeAreas)
		{

			iCalls++;
			if (iCalls > 10)
				break;


			bool bIsSafe = true;
			for (auto pEntity : H::Entities.GetGroup(EGroupType::PLAYERS_ENEMIES))
			{
				if (!F::BotUtils.ShouldTarget(pLocal, pLocal->m_hActiveWeapon().Get()->As<CTFWeaponBase>(), pEntity->entindex()))
					continue;


				float flDist = pEntity->GetAbsOrigin().DistTo(pArea.first->m_vCenter);
				if (flDist < F::NavBotCore.m_tSelectedConfig.m_flMinFullDanger * 1.2f)
				{
					bIsSafe = false;
					break;
				}
			}


			if (!bIsSafe)
				continue;

			if (F::NavEngine.NavTo(pArea.first->m_vCenter, PriorityListEnum::EscapeDanger))
			{
				pTargetArea = pArea.first;
				return true;
			}
		}


		if (iCalls <= 0 || (bInHighDanger && iCalls < 10))
		{

			std::sort(vAreaPointers.begin(), vAreaPointers.end(), [&](CNavArea* a, CNavArea* b) -> bool
			{
				return a->m_vCenter.DistTo(pLocal->GetAbsOrigin()) < b->m_vCenter.DistTo(pLocal->GetAbsOrigin());
			});


			for (auto& pArea : vAreaPointers)
			{
				auto it = pBlacklist->find(pArea);
				if (it == pBlacklist->end() ||
				   (bInHighDanger && (it->second.m_eValue == BlacklistReasonEnum::SentryLow || it->second.m_eValue == BlacklistReasonEnum::EnemyDormant)))
				{
					iCalls++;
					if (iCalls > 5)
						break;
					if (F::NavEngine.NavTo(pArea->m_vCenter, PriorityListEnum::EscapeDanger))
					{
						pTargetArea = pArea;
						return true;
					}
				}
			}
		}
	}

	else if (F::NavEngine.m_eCurrentPriority == PriorityListEnum::EscapeDanger)
		F::NavEngine.CancelPath();

	return false;
}

static bool IsPositionSafe(Vector vPos, int iLocalTeam)
{
	if (!(Vars::Misc::Movement::NavBot::Blacklist.Value & Vars::Misc::Movement::NavBot::BlacklistEnum::Stickies) &&
		!(Vars::Misc::Movement::NavBot::Blacklist.Value & Vars::Misc::Movement::NavBot::BlacklistEnum::Projectiles))
		return true;

	for (auto pEntity : H::Entities.GetGroup(EGroupType::WORLD_PROJECTILES))
	{
		if (pEntity->m_iTeamNum() == iLocalTeam)
			continue;

		auto iClassId = pEntity->GetClassID();

		if (Vars::Misc::Movement::NavBot::Blacklist.Value & Vars::Misc::Movement::NavBot::BlacklistEnum::Stickies && iClassId == ETFClassID::CTFGrenadePipebombProjectile)
		{

			if (pEntity->As<CTFGrenadePipebombProjectile>()->m_iType() != TF_GL_MODE_REMOTE_DETONATE)
				continue;

			float flDist = pEntity->m_vecOrigin().DistTo(vPos);
			if (flDist < Vars::Misc::Movement::NavBot::StickyDangerRange.Value)
				return false;
		}


		if (Vars::Misc::Movement::NavBot::Blacklist.Value & Vars::Misc::Movement::NavBot::BlacklistEnum::Projectiles)
		{
			if (iClassId == ETFClassID::CTFProjectile_Rocket ||
				(iClassId == ETFClassID::CTFGrenadePipebombProjectile && pEntity->As<CTFGrenadePipebombProjectile>()->m_iType() == TF_GL_MODE_REGULAR))
			{
				float flDist = pEntity->m_vecOrigin().DistTo(vPos);
				if (flDist < Vars::Misc::Movement::NavBot::ProjectileDangerRange.Value)
					return false;
			}
		}
	}
	return true;
}

bool CNavBotDanger::EscapeProjectiles(CTFPlayer* pLocal)
{
	if (!(Vars::Misc::Movement::NavBot::Blacklist.Value & Vars::Misc::Movement::NavBot::BlacklistEnum::Stickies) &&
		!(Vars::Misc::Movement::NavBot::Blacklist.Value & Vars::Misc::Movement::NavBot::BlacklistEnum::Projectiles))
		return false;


	if (F::NavEngine.m_eCurrentPriority > PriorityListEnum::EscapeDanger)
		return false;


	if (IsPositionSafe(pLocal->GetAbsOrigin(), pLocal->m_iTeamNum()))
	{
		if (F::NavEngine.m_eCurrentPriority == PriorityListEnum::EscapeDanger)
			F::NavEngine.CancelPath();
		return false;
	}

	auto pLocalArea = F::NavEngine.GetLocalNavArea();


	std::vector<std::pair<CNavArea*, float>> vSafeAreas;
	for (auto& tArea : F::NavEngine.GetNavFile()->m_vAreas)
	{

		if (&tArea == pLocalArea)
			continue;


		if (F::NavEngine.GetFreeBlacklist()->find(&tArea) != F::NavEngine.GetFreeBlacklist()->end())
			continue;

		if (IsPositionSafe(tArea.m_vCenter, pLocal->m_iTeamNum()))
		{
			float flDist = tArea.m_vCenter.DistTo(pLocal->GetAbsOrigin());
			vSafeAreas.push_back({ &tArea, flDist });
		}
	}


	std::sort(vSafeAreas.begin(), vSafeAreas.end(),
			  [](const std::pair<CNavArea*, float>& a, const std::pair<CNavArea*, float>& b)
			  {
				  return a.second < b.second;
			  });


	for (auto& pArea : vSafeAreas)
	{
		if (F::NavEngine.NavTo(pArea.first->m_vCenter, PriorityListEnum::EscapeDanger))
			return true;
	}

	return false;
}

bool CNavBotDanger::EscapeSpawn(CTFPlayer* pLocal)
{

	if (!(F::NavEngine.GetLocalNavArea()->m_iTFAttributeFlags & (TF_NAV_SPAWN_ROOM_RED | TF_NAV_SPAWN_ROOM_BLUE)))
	{
		if (F::NavEngine.m_eCurrentPriority == PriorityListEnum::EscapeSpawn)
			F::NavEngine.CancelPath();
		return false;
	}


	static Timer tSpawnEscapeCooldown{};
	if (!tSpawnEscapeCooldown.Run(2.f))
		return F::NavEngine.m_eCurrentPriority == PriorityListEnum::EscapeSpawn;

	const auto vLocalOrigin = pLocal->GetAbsOrigin();
	float flBestDist = FLT_MAX;	CNavArea* pClosest = nullptr;


	for (auto pArea : *F::NavEngine.GetRespawnRoomExitAreas())
	{
		float flDist = pArea->m_vCenter.DistTo(vLocalOrigin);
		if (flBestDist > flDist)
		{
			pClosest = pArea;
			flBestDist = flDist;
		}
	}

	if (pClosest)
	{

		if (F::NavEngine.NavTo(pClosest->m_vCenter, PriorityListEnum::EscapeSpawn))
			return true;
	}
	return false;
}
