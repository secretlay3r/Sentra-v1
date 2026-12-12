#include "NavEngine.h"
#include "../BotUtils.h"

void CMap::AdjacentCost(void* pArea, std::vector<micropather::StateCost>* pAdjacent)
{
	CNavArea& tArea = *reinterpret_cast<CNavArea*>(pArea);
	for (NavConnect_t& tConnection : tArea.m_vConnections)
	{

		auto tConnectionKey = std::pair<CNavArea*, CNavArea*>(tConnection.m_pArea, tConnection.m_pArea);


		if (m_mVischeckCache.count(tConnectionKey) && m_mVischeckCache[tConnectionKey].m_eVischeckState == VischeckStateEnum::NotVisible)
			continue;


		if (!m_bFreeBlacklistBlocked && std::any_of(m_mFreeBlacklist.begin(), m_mFreeBlacklist.end(), [&](const auto& entry) { return entry.first == tConnection.m_pArea; }))
			continue;

		auto tPoints = DeterminePoints(&tArea, tConnection.m_pArea);
		const auto tDropdown = HandleDropdown(tPoints.m_vCenter, tPoints.m_vNext);
		tPoints.m_vCenter = tDropdown.m_vAdjustedPos;

		float flHeightDiff = tPoints.m_vCenterNext.z - tPoints.m_vCenter.z;


		if (flHeightDiff > PLAYER_CROUCHED_JUMP_HEIGHT)
			continue;

		tPoints.m_vCurrent.z += PLAYER_CROUCHED_JUMP_HEIGHT;
		tPoints.m_vCenter.z += PLAYER_CROUCHED_JUMP_HEIGHT;
		tPoints.m_vNext.z += PLAYER_CROUCHED_JUMP_HEIGHT;

		const auto tKey = std::pair<CNavArea*, CNavArea*>(&tArea, tConnection.m_pArea);
		if (m_mVischeckCache.count(tKey))
		{
			if (m_mVischeckCache[tKey].m_eVischeckState)
			{
				const float cost = tConnection.m_pArea->m_vCenter.DistTo(tArea.m_vCenter);
				pAdjacent->push_back(micropather::StateCost{ reinterpret_cast<void*>(tConnection.m_pArea), cost });
			}
		}
		else
		{

			if (F::NavEngine.IsPlayerPassableNavigation(tPoints.m_vCurrent, tPoints.m_vCenter) &&
				F::NavEngine.IsPlayerPassableNavigation(tPoints.m_vCenter, tPoints.m_vNext))
			{
				m_mVischeckCache[tKey] = CachedConnection_t{ TICKCOUNT_TIMESTAMP(60), VischeckStateEnum::Visible };

				const float flCost = tPoints.m_vNext.DistTo(tPoints.m_vCurrent);
				pAdjacent->push_back(micropather::StateCost{ reinterpret_cast<void*>(tConnection.m_pArea), flCost });
			}
			else
				m_mVischeckCache[tKey] = CachedConnection_t{ TICKCOUNT_TIMESTAMP(60), VischeckStateEnum::NotVisible };
		}
	}
}

DropdownHint_t CMap::HandleDropdown(const Vector& vCurrentPos, const Vector& vNextPos)
{
	DropdownHint_t tHint{};
	tHint.m_vAdjustedPos = vCurrentPos;

	Vector vToTarget = vNextPos - vCurrentPos;
	const float flHeightDiff = vToTarget.z;

	Vector vHorizontal = vToTarget;
	vHorizontal.z = 0.f;
	const float flHorizontalLength = vHorizontal.Length();

	constexpr float kSmallDropGrace = 18.f;
	constexpr float kEdgePadding = 8.f;

	if (flHeightDiff < 0.f)
	{
			const float flDropDistance = -flHeightDiff;
			if (flDropDistance > kSmallDropGrace && flHorizontalLength > 1.f)
			{
				Vector vDirection = vHorizontal / flHorizontalLength;


			const float desiredAdvance = std::clamp(flDropDistance * 0.4f, PLAYER_WIDTH * 0.75f, PLAYER_WIDTH * 2.5f);
			const float flMaxAdvance = std::max(flHorizontalLength - kEdgePadding, 0.f);
			float flApproach = desiredAdvance;
			if (flMaxAdvance > 0.f)
				flApproach = std::min(flApproach, flMaxAdvance);
			else
				flApproach = std::min(flApproach, flHorizontalLength * 0.8f);

			const float minAdvance = std::min(flHorizontalLength * 0.95f, std::max(PLAYER_WIDTH * 0.6f, flHorizontalLength * 0.5f));
			flApproach = std::max(flApproach, minAdvance);
			flApproach = std::min(flApproach, flHorizontalLength * 0.95f);
			tHint.m_flApproachDistance = std::max(flApproach, 0.f);

			tHint.m_vAdjustedPos = vCurrentPos + vDirection * tHint.m_flApproachDistance;
			tHint.m_vAdjustedPos.z = vCurrentPos.z;
			tHint.m_bRequiresDrop = true;
			tHint.m_flDropHeight = flDropDistance;
			tHint.m_vApproachDir = vDirection;
		}
	}
	else if (flHeightDiff > 0.f && flHorizontalLength > 1.f)
	{
		Vector vDirection = vHorizontal / flHorizontalLength;


			const float retreat = std::clamp(flHeightDiff * 0.35f, PLAYER_WIDTH * 0.3f, PLAYER_WIDTH);
			tHint.m_vAdjustedPos = vCurrentPos - vDirection * retreat;
			tHint.m_vAdjustedPos.z = vCurrentPos.z;
			tHint.m_vApproachDir = vDirection * -1.0f;
			tHint.m_flApproachDistance = retreat;
	}

	return tHint;
}

NavPoints_t CMap::DeterminePoints(CNavArea* pCurrentArea, CNavArea* pNextArea)
{
	auto vCurrentCenter = pCurrentArea->m_vCenter;
	auto vNextCenter = pNextArea->m_vCenter;

	auto vCurrentClosest = pCurrentArea->GetNearestPoint(Vector2D(vNextCenter.x, vNextCenter.y));

	auto vNextClosest = pNextArea->GetNearestPoint(Vector2D(vCurrentCenter.x, vCurrentCenter.y));



	auto vClosest = vCurrentClosest;


	if (vClosest.x != vCurrentCenter.x && vClosest.y != vCurrentCenter.y && vClosest.x != vNextCenter.x && vClosest.y != vNextCenter.y)
	{
		vClosest = vNextClosest;

		vClosest.z = pCurrentArea->GetNearestPoint(Vector2D(vNextClosest.x, vNextClosest.y)).z;
	}


	if (Vars::Misc::Movement::NavEngine::SafePathing.Value)
	{







		vClosest = vCurrentCenter + (vNextCenter - vCurrentCenter) * 0.4f;


		float flCornerMargin = PLAYER_WIDTH * 0.75f;


		bool bNearCorner = false;
		Vector vCurrentMins = pCurrentArea->m_vNwCorner;
		Vector vCurrentMaxs = pCurrentArea->m_vSeCorner;

		if (vClosest.x - vCurrentMins.x < flCornerMargin ||
			vCurrentMaxs.x - vClosest.x < flCornerMargin ||
			vClosest.y - vCurrentMins.y < flCornerMargin ||
			vCurrentMaxs.y - vClosest.y < flCornerMargin)
			bNearCorner = true;


		if (bNearCorner)
			vClosest = vClosest + (vCurrentCenter - vClosest).Normalized() * flCornerMargin;


		vClosest = pCurrentArea->GetNearestPoint(Vector2D(vClosest.x, vClosest.y));
	}


	auto vCenterNext = pNextArea->GetNearestPoint(Vector2D(vClosest.x, vClosest.y));

	return NavPoints_t(vCurrentCenter, vClosest, vCenterNext, vNextCenter);
}

CNavArea* CMap::FindClosestNavArea(const Vector& vPos, bool bLocalOrigin)
{
	float flOverallBestDist = FLT_MAX, flBestDist = FLT_MAX;
	Vector vCorrected = vPos; vCorrected.z += PLAYER_CROUCHED_JUMP_HEIGHT;


	CNavArea* pOverallBestArea = nullptr, * pBestArea = nullptr;
	for (auto& tArea : m_navfile.m_vAreas)
	{

		if (bLocalOrigin)
		{
			auto tKey = std::pair<CNavArea*, CNavArea*>(&tArea, &tArea);
			if (m_mVischeckCache.count(tKey) && m_mVischeckCache[tKey].m_eVischeckState == VischeckStateEnum::NotVisible)
				continue;
		}

		float flDist = tArea.m_vCenter.DistToSqr(vPos);
		if (flDist < flBestDist)
		{
			flBestDist = flDist;
			pBestArea = &tArea;
		}

		if (flOverallBestDist < flDist)
			continue;

		auto vCenterCorrected = tArea.m_vCenter;
		vCenterCorrected.z += PLAYER_CROUCHED_JUMP_HEIGHT;


		if (!tArea.IsOverlapping(vPos) || !F::NavEngine.IsVectorVisibleNavigation(vCorrected, vCenterCorrected))
			continue;

		flOverallBestDist = flDist;
		pOverallBestArea = &tArea;


		if (flOverallBestDist == flBestDist)
			return pOverallBestArea;
	}

	return pOverallBestArea ? pOverallBestArea : pBestArea;
}

void CMap::UpdateIgnores(CTFPlayer* pLocal)
{
	static Timer tUpdateTime;
	if (!tUpdateTime.Run(1.f))
		return;


	F::NavEngine.ClearFreeBlacklist(BlacklistReason_t(BlacklistReasonEnum::Sentry));
	F::NavEngine.ClearFreeBlacklist(BlacklistReason_t(BlacklistReasonEnum::SentryMedium));
	F::NavEngine.ClearFreeBlacklist(BlacklistReason_t(BlacklistReasonEnum::SentryLow));
		F::NavEngine.ClearFreeBlacklist(BlacklistReason_t(BlacklistReasonEnum::EnemyInvuln));
	if (Vars::Misc::Movement::NavBot::Blacklist.Value & Vars::Misc::Movement::NavBot::BlacklistEnum::Players)
	{
		for (auto pEntity : H::Entities.GetGroup(EGroupType::PLAYERS_ENEMIES))
		{
			if (!pEntity->IsPlayer())
				continue;

			auto pPlayer = pEntity->As<CTFPlayer>();
			if (!pPlayer->IsAlive())
				continue;


			if (!pPlayer->IsInvulnerable() || (pLocal->m_iClass() == TF_CLASS_HEAVY && G::SavedDefIndexes[SLOT_MELEE] == Heavy_t_TheHolidayPunch))
				continue;


			Vector vPlayerOrigin;
			if (!F::BotUtils.GetDormantOrigin(pPlayer->entindex(), vPlayerOrigin))
				continue;

			vPlayerOrigin.z += PLAYER_CROUCHED_JUMP_HEIGHT;

			for (auto& tArea : m_navfile.m_vAreas)
			{
				Vector vArea = tArea.m_vCenter;
				vArea.z += PLAYER_CROUCHED_JUMP_HEIGHT;


				float flDistSqr = vPlayerOrigin.DistToSqr(vArea);
				if (flDistSqr > pow(1000.0f, 2) || !F::NavEngine.IsVectorVisibleNavigation(vPlayerOrigin, vArea, MASK_SHOT))
					continue;

				m_mFreeBlacklist[&tArea] = BlacklistReasonEnum::EnemyInvuln;
			}
		}
	}

	if (Vars::Misc::Movement::NavBot::Blacklist.Value & Vars::Misc::Movement::NavBot::BlacklistEnum::Sentries)
	{
		for (auto pEntity : H::Entities.GetGroup(EGroupType::BUILDINGS_ENEMIES))
		{
			if (!pEntity->IsBuilding())
				continue;

			auto pBuilding = pEntity->As<CBaseObject>();
			if (pBuilding->GetClassID() != ETFClassID::CObjectSentrygun)
				continue;

			auto pSentry = pBuilding->As<CObjectSentrygun>();


			if (pSentry->m_iState() == SENTRY_STATE_INACTIVE)
				continue;


			bool bStrongClass = pLocal->m_iClass() == TF_CLASS_HEAVY || pLocal->m_iClass() == TF_CLASS_SOLDIER;
			if (bStrongClass && (pSentry->m_bMiniBuilding() || pSentry->m_iUpgradeLevel() == 1))
				continue;

			int iBullets = pSentry->m_iAmmoShells();
			int iRockets = pSentry->m_iAmmoRockets();
			if (iBullets == 0 && (pSentry->m_iUpgradeLevel() != 3 || iRockets == 0))
				continue;



			if ((!pSentry->m_bCarryDeploy() && pSentry->m_bBuilding()) ||
				pSentry->m_bPlacing() || pSentry->m_bHasSapper())
				continue;


			Vector vSentryOrigin;
			if (!F::BotUtils.GetDormantOrigin(pSentry->entindex(), vSentryOrigin))
				continue;


			vSentryOrigin.z += PLAYER_CROUCHED_JUMP_HEIGHT;


			constexpr float flHighDangerRange = 900.0f;
			constexpr float flMediumDangerRange = 1050.0f;
			constexpr float flLowDangerRange = 1200.0f;


			for (auto& tArea : m_navfile.m_vAreas)
			{
				Vector vArea = tArea.m_vCenter;
				vArea.z += PLAYER_CROUCHED_JUMP_HEIGHT;

				float flDistSqr = vSentryOrigin.DistToSqr(vArea);
				bool bHighDanger = flDistSqr <= pow(flHighDangerRange + HALF_PLAYER_WIDTH, 2);
				bool bMediumDanger = !bHighDanger && flDistSqr <= pow(flMediumDangerRange + HALF_PLAYER_WIDTH, 2);
				bool bLowDanger = !bMediumDanger && !bStrongClass && flDistSqr <= pow(flLowDangerRange + HALF_PLAYER_WIDTH, 2);

				BlacklistReasonEnum::BlacklistReasonEnum eReason;
				if (bLowDanger || bMediumDanger)
				{

					if (m_mFreeBlacklist.find(&tArea) != m_mFreeBlacklist.end() || !F::NavEngine.IsVectorVisibleNavigation(vSentryOrigin, vArea, MASK_SHOT))
						continue;

					eReason = bLowDanger ? BlacklistReasonEnum::SentryLow : BlacklistReasonEnum::SentryMedium;
				}
				else if (bHighDanger)
				{

					if (!F::NavEngine.IsVectorVisibleNavigation(vSentryOrigin, vArea, MASK_SHOT))
						continue;


					eReason = BlacklistReasonEnum::Sentry;
				}
				else
					continue;

				m_mFreeBlacklist[&tArea] = eReason;
			}
		}
	}

	if (Vars::Misc::Movement::NavBot::Blacklist.Value & Vars::Misc::Movement::NavBot::BlacklistEnum::Stickies)
	{
			const auto iBlacklistEndTimestamp = TICKCOUNT_TIMESTAMP(Vars::Misc::Movement::NavEngine::StickyIgnoreTime.Value);
			for (auto pEntity : H::Entities.GetGroup(EGroupType::WORLD_PROJECTILES))
			{
				auto pSticky = pEntity->As<CTFGrenadePipebombProjectile>();
				if (pSticky->GetClassID() != ETFClassID::CTFGrenadePipebombProjectile || pSticky->m_iTeamNum() == pLocal->m_iTeamNum() ||
					pSticky->m_iType() != TF_GL_MODE_REMOTE_DETONATE || pSticky->IsDormant() || pSticky->m_vecVelocity().Length2D() > 1.f)
				continue;

			auto vStickyOrigin = pSticky->GetAbsOrigin();

			vStickyOrigin.z += PLAYER_JUMP_HEIGHT / 2.0f;

			for (auto& tArea : m_navfile.m_vAreas)
			{
				Vector vArea = tArea.m_vCenter;
				vArea.z += PLAYER_JUMP_HEIGHT;


				if (vStickyOrigin.DistToSqr(vArea) > pow(130.0f + HALF_PLAYER_WIDTH, 2) || !F::NavEngine.IsVectorVisibleNavigation(vStickyOrigin, vArea, MASK_SHOT))
					continue;


				m_mFreeBlacklist[&tArea] = { BlacklistReasonEnum::Sticky, iBlacklistEndTimestamp };

			}
		}
	}

	static size_t uPreviousBlacklistSize = 0;
	std::erase_if(m_mFreeBlacklist, [](const auto& entry) { return entry.second.m_iTime && entry.second.m_iTime < I::GlobalVars->tickcount; });
	std::erase_if(m_mVischeckCache, [](const auto& entry) { return entry.second.m_iExpireTick < I::GlobalVars->tickcount; });
	std::erase_if(m_mConnectionStuckTime, [](const auto& entry) { return entry.second.m_iExpireTick < I::GlobalVars->tickcount; });

	bool bErased = uPreviousBlacklistSize != m_mFreeBlacklist.size();
	uPreviousBlacklistSize = m_mFreeBlacklist.size();

	if (bErased)
		m_pather.Reset();
}