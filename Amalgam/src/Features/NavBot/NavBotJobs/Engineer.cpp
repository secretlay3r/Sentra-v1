#include "Engineer.h"
#include "GetSupplies.h"
#include "../NavEngine/NavEngine.h"
#include "../NavEngine/Controllers/FlagController/FlagController.h"

bool CNavBotEngineer::BuildingNeedsToBeSmacked(CBaseObject* pBuilding)
{
	if (!pBuilding || pBuilding->m_bPlacing())
		return false;

	if (pBuilding->m_iUpgradeLevel() != 3 || pBuilding->m_iHealth() <= pBuilding->m_iMaxHealth() / 1.25f)
		return true;

	if (pBuilding->GetClassID() == ETFClassID::CObjectSentrygun)
		return pBuilding->As<CObjectSentrygun>()->m_iAmmoShells() <= pBuilding->As<CObjectSentrygun>()->MaxAmmoShells() / 2;

	return false;
}

bool CNavBotEngineer::BlacklistedFromBuilding(CNavArea* pArea)
{

	if (auto pBlackList = F::NavEngine.GetFreeBlacklist())
	{
		for (auto [pBlacklistedArea, tReason] : *pBlackList)
		{
			if (pBlacklistedArea == pArea && tReason.m_eValue == BlacklistReasonEnum::BadBuildSpot)
				return true;
		}
	}
	return false;
}

bool CNavBotEngineer::NavToSentrySpot(Vector vLocalOrigin)
{
	static Timer tWaitUntilPathSentryTimer;


	if (!tWaitUntilPathSentryTimer.Run(0.3f))
		return F::NavEngine.m_eCurrentPriority == PriorityListEnum::Engineer;


	if (m_pMySentryGun && !m_pMySentryGun->m_bPlacing())
	{
		if (m_flDistToSentry <= 100.f)
			return true;


		if (F::NavEngine.m_eCurrentPriority == PriorityListEnum::Engineer ||
			F::NavEngine.NavTo(m_pMySentryGun->GetAbsOrigin(), PriorityListEnum::Engineer))
			return true;
	}

	if (m_vBuildingSpots.empty())
		return false;


	if (F::NavEngine.m_eCurrentPriority == PriorityListEnum::Engineer)
		return false;

	auto uSize = m_vBuildingSpots.size();


	for (int iAttempts = 0; iAttempts < 10 && iAttempts < uSize; ++iAttempts)
	{

		auto iRandomOffset = SDK::RandomInt(0, std::min(3, (int)uSize));

		BuildingSpot_t tRandomSpot;

		if (iAttempts - iRandomOffset < 0)
			tRandomSpot = m_vBuildingSpots[uSize + (iAttempts - iRandomOffset)];
		else
			tRandomSpot = m_vBuildingSpots[iAttempts - iRandomOffset];


		if (F::NavEngine.NavTo(tRandomSpot.m_vPos, PriorityListEnum::Engineer))
		{
			m_tCurrentBuildingSpot = tRandomSpot;
			return true;
		}
	}
	return false;
}

bool CNavBotEngineer::BuildBuilding(CUserCmd* pCmd, CTFPlayer* pLocal, ClosestEnemy_t tClosestEnemy, bool bDispenser)
{
	m_eTaskStage = bDispenser ? EngineerTaskStageEnum::BuildDispenser : EngineerTaskStageEnum::BuildSentry;


	if (m_iBuildAttempts >= 15)
	{
		(*F::NavEngine.GetFreeBlacklist())[F::NavEngine.GetLocalNavArea()] = BlacklistReasonEnum::BadBuildSpot;
		RefreshBuildingSpots(pLocal, tClosestEnemy, true);
		m_tCurrentBuildingSpot = {};
		m_iBuildAttempts = 0;
		return false;
	}








	static float flPrevYaw = 0.0f;

	if (m_tCurrentBuildingSpot.m_flDistanceToTarget != FLT_MAX && m_tCurrentBuildingSpot.m_vPos.DistTo(pLocal->GetAbsOrigin()) <= (bDispenser ? 500.f : 200.f))
	{

		pCmd->viewangles.x = 20.0f;
		pCmd->viewangles.y = flPrevYaw += 2.0f;


		static Timer tAttemptTimer;
		if (tAttemptTimer.Run(0.3f))
			m_iBuildAttempts++;

		if (!pLocal->m_bCarryingObject())
		{
			static Timer command_timer;
			if (command_timer.Run(0.1f))
				I::EngineClient->ClientCmd_Unrestricted(std::format("build {}", bDispenser ? 0 : 2).c_str());
		}

		pCmd->buttons |= IN_ATTACK;
		return true;
	}
	else
	{
		flPrevYaw = 0.0f;
		return NavToSentrySpot(pLocal->GetAbsOrigin());
	}

	return false;
}

bool CNavBotEngineer::SmackBuilding(CUserCmd* pCmd, CTFPlayer* pLocal, CBaseObject* pBuilding)
{
	m_iBuildAttempts = 0;




	m_eTaskStage = pBuilding->GetClassID() == ETFClassID::CObjectDispenser ? EngineerTaskStageEnum::SmackDispenser : EngineerTaskStageEnum::SmackSentry;

	if (pBuilding->GetAbsOrigin().DistTo(pLocal->GetAbsOrigin()) <= 100.f && F::BotUtils.m_iCurrentSlot == SLOT_MELEE)
	{
		if (G::Attacking == 1)
			pCmd->viewangles = Math::CalcAngle(pLocal->GetEyePosition(), pBuilding->GetCenter());
		else
			pCmd->buttons |= IN_ATTACK;
	}
	else if (F::NavEngine.m_eCurrentPriority != PriorityListEnum::Engineer)
		return F::NavEngine.NavTo(pBuilding->GetAbsOrigin(), PriorityListEnum::Engineer);

	return true;
}

void CNavBotEngineer::RefreshBuildingSpots(CTFPlayer* pLocal, ClosestEnemy_t tClosestEnemy, bool bForce)
{
	if (!IsEngieMode(pLocal))
		return;

	bool bHasGunslinger = G::SavedDefIndexes[SLOT_MELEE] == Engi_t_TheGunslinger;
	static Timer tRefreshBuildingSpotsTimer;
	if (bForce || tRefreshBuildingSpotsTimer.Run(bHasGunslinger ? 1.f : 5.f))
	{
		m_vBuildingSpots.clear();
		Vector vTarget;
		if (F::FlagController.GetSpawnPosition(pLocal->m_iTeamNum(), vTarget) ||
			F::BotUtils.GetDormantOrigin(tClosestEnemy.m_iEntIdx, vTarget))
		{

			for (auto& tArea : F::NavEngine.GetNavFile()->m_vAreas)
			{
				if (BlacklistedFromBuilding(&tArea))
					continue;

				if (tArea.m_iTFAttributeFlags & (TF_NAV_SPAWN_ROOM_RED | TF_NAV_SPAWN_ROOM_BLUE | TF_NAV_SPAWN_ROOM_EXIT))
					continue;

				float flDistToTarget = tArea.m_vCenter.DistTo(vTarget);


				if (flDistToTarget >= 4000.f)
					continue;

				if (tArea.m_iTFAttributeFlags & TF_NAV_SENTRY_SPOT)
					m_vBuildingSpots.emplace_back(flDistToTarget, tArea.m_vCenter);
				else
				{
					for (auto tHidingSpot : tArea.m_vHidingSpots)
					{
						if (tHidingSpot.HasGoodCover())
							m_vBuildingSpots.emplace_back(flDistToTarget, tHidingSpot.m_vPos);
					}
				}
			}


			std::sort(m_vBuildingSpots.begin(), m_vBuildingSpots.end(),
					  [&](BuildingSpot_t& a, BuildingSpot_t& b) -> bool
					  {
						  if (bHasGunslinger)
						  {
							  auto flADist = a.m_flDistanceToTarget;
							  auto flBDist = b.m_flDistanceToTarget;


							  if (flADist + 100.0f < 300.0f)
								  flADist += 4000.0f;
							  if (flBDist + 100.0f < 300.0f)
								  flBDist += 4000.0f;

							  if (flADist + 1000.0f < 500.0f)
								  flADist += 1500.0f;
							  if (flBDist + 1000.0f < 500.0f)
								  flBDist += 1500.0f;

							  return flADist < flBDist;
						  }
						  else
							  return a.m_flDistanceToTarget < b.m_flDistanceToTarget;
					  });
		}
	}
}

void CNavBotEngineer::RefreshLocalBuildings(CTFPlayer* pLocal)
{
	if (IsEngieMode(pLocal))
	{
		m_pMySentryGun = nullptr;
		m_pMyDispenser = nullptr;

		for (auto pEntity : H::Entities.GetGroup(EGroupType::BUILDINGS_TEAMMATES))
		{
			auto pObj = pEntity->As<CBaseObject>();
			if (!pObj)
				continue;
			if (pObj->m_hBuilder().Get() != pLocal)
				continue;

			switch (pObj->GetClassID())
			{
			case ETFClassID::CObjectSentrygun:
				m_pMySentryGun = pObj->As<CObjectSentrygun>();
				break;
			case ETFClassID::CObjectDispenser:
				m_pMyDispenser = pObj->As<CObjectDispenser>();
				break;
			default:
				break;
			}
		}

		m_flDistToSentry = m_pMySentryGun ? m_pMySentryGun->GetAbsOrigin().DistTo(pLocal->GetAbsOrigin()) : FLT_MAX;
		m_flDistToDispenser = m_pMyDispenser ? m_pMyDispenser->GetAbsOrigin().DistTo(pLocal->GetAbsOrigin()) : FLT_MAX;
	}
}

void CNavBotEngineer::Reset()
{
	m_pMySentryGun = nullptr;
	m_pMyDispenser = nullptr;
	m_flDistToSentry = FLT_MAX;
	m_flDistToDispenser = FLT_MAX;
	m_iBuildAttempts = 0;
	m_vBuildingSpots.clear();
	m_tCurrentBuildingSpot = {};
	m_eTaskStage = EngineerTaskStageEnum::None;
}

bool CNavBotEngineer::IsEngieMode(CTFPlayer* pLocal)
{
	return (Vars::Misc::Movement::NavBot::Preferences.Value & Vars::Misc::Movement::NavBot::PreferencesEnum::AutoEngie) &&
		pLocal && pLocal->IsAlive() && pLocal->m_iClass() == TF_CLASS_ENGINEER;
}

bool CNavBotEngineer::Run(CUserCmd* pCmd, CTFPlayer* pLocal, ClosestEnemy_t tClosestEnemy)
{
	if (!IsEngieMode(pLocal))
	{
		m_eTaskStage = EngineerTaskStageEnum::None;
		return false;
	}


	if (m_pMySentryGun && !m_pMySentryGun->m_bPlacing())
	{
		if (G::SavedDefIndexes[SLOT_MELEE] == Engi_t_TheGunslinger)
		{

			if (m_pMySentryGun->GetAbsOrigin().DistTo(pLocal->GetAbsOrigin()) >= 1800.f)
				I::EngineClient->ClientCmd_Unrestricted("destroy 2");


			m_eTaskStage = EngineerTaskStageEnum::None;
			return false;
		}
		else
		{

			if (BuildingNeedsToBeSmacked(m_pMySentryGun))
				return SmackBuilding(pCmd, pLocal, m_pMySentryGun);
			else
			{
				if (m_pMyDispenser && !m_pMyDispenser->m_bPlacing())
				{

					if (BuildingNeedsToBeSmacked(m_pMyDispenser))
						return SmackBuilding(pCmd, pLocal, m_pMyDispenser);


					m_eTaskStage = EngineerTaskStageEnum::None;
					return false;
				}
				else
				{

					return BuildBuilding(pCmd, pLocal, tClosestEnemy, true);
				}
			}
		}
	}

	return BuildBuilding(pCmd, pLocal, tClosestEnemy, false);
}
