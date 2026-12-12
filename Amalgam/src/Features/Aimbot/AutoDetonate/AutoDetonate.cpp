#include "AutoDetonate.h"

void CAutoDetonate::PredictPlayers(CTFPlayer* pLocal, float flLatency, bool bLocal)
{
	if (!m_mRestore.empty())
		RestorePlayers();

	for (auto pEntity : H::Entities.GetGroup(EGroupType::PLAYERS_ALL))
	{
		auto pPlayer = pEntity->As<CTFPlayer>();
		if (!bLocal
			? (pPlayer == pLocal || !pPlayer->IsAlive() || pPlayer->IsAGhost())
			: (pLocal != pPlayer || !pLocal->IsAlive() || pLocal->IsAGhost()))
			continue;

		m_mRestore[pPlayer] = pPlayer->GetAbsOrigin();

		pPlayer->SetAbsOrigin(SDK::PredictOrigin(pPlayer->m_vecOrigin(), pPlayer->m_vecVelocity(), flLatency, true, pPlayer->m_vecMins() + 0.125f, pPlayer->m_vecMaxs() - 0.125f, pPlayer->SolidMask()));
	}
}

void CAutoDetonate::RestorePlayers()
{
	for (auto& [pEntity, vRestore] : m_mRestore)
		pEntity->SetAbsOrigin(vRestore);
	m_mRestore.clear();
}

static inline bool GetRadius(EGroupType iGroup, CBaseEntity* pProjectile, float& flRadius, CTFWeaponBase*& pWeapon)
{
	if (iGroup == EGroupType::MISC_LOCAL_STICKIES)
		pWeapon = pProjectile->As<CTFGrenadePipebombProjectile>()->m_hOriginalLauncher()->As<CTFWeaponBase>();
	else
		pWeapon = pProjectile->As<CTFProjectile_Flare>()->m_hLauncher()->As<CTFWeaponBase>();
	if (!pWeapon)
	{
		pWeapon = H::Entities.GetWeapon();
		if (!pWeapon)
			return false;
	}

	if (iGroup == EGroupType::MISC_LOCAL_STICKIES)
	{
		auto pPipebomb = pProjectile->As<CTFGrenadePipebombProjectile>();
		if (!pPipebomb->m_flCreationTime() || I::GlobalVars->curtime < pPipebomb->m_flCreationTime() + SDK::AttribHookValue(0.8f, "sticky_arm_time", pWeapon))
			return false;

		flRadius *= 146.f;
		if (!pPipebomb->m_bTouched())
		{
			static auto tf_grenadelauncher_livetime = U::ConVars.FindVar("tf_grenadelauncher_livetime");
			static auto tf_sticky_radius_ramp_time = U::ConVars.FindVar("tf_sticky_radius_ramp_time");
			static auto tf_sticky_airdet_radius = U::ConVars.FindVar("tf_sticky_airdet_radius");
			float flLiveTime = tf_grenadelauncher_livetime ? tf_grenadelauncher_livetime->GetFloat() : 2.1f;
			float flRampTime = tf_sticky_radius_ramp_time ? tf_sticky_radius_ramp_time->GetFloat() : 1.5f;
			float flAirdetRadius = tf_sticky_airdet_radius ? tf_sticky_airdet_radius->GetFloat() : 0.3f;
			flRadius *= Math::RemapVal(I::GlobalVars->curtime - pPipebomb->m_flCreationTime(), flLiveTime, flLiveTime + flRampTime, flAirdetRadius, 1.f);
		}
	}
	else
		flRadius *= 110.f;
	flRadius = SDK::AttribHookValue(flRadius, "mult_explosion_radius", pWeapon);
	return true;
}

static inline bool IsWithinRadiusAABB(CBaseEntity* pEntity, Vec3 vOrigin, float flRadius, float flExtra = 0.f)
{
	if (!pEntity || flRadius <= 0.f)
		return false;

	flRadius += flExtra;


	Vec3 vMins = pEntity->m_vecMins();
	Vec3 vMaxs = pEntity->m_vecMaxs();
	Vec3 vLocal = vOrigin - pEntity->GetAbsOrigin();

	Vec3 vClamped{
		std::clamp(vLocal.x, vMins.x, vMaxs.x),
		std::clamp(vLocal.y, vMins.y, vMaxs.y),
		std::clamp(vLocal.z, vMins.z, vMaxs.z)
	};

	Vec3 vNearest = pEntity->GetAbsOrigin() + vClamped;
	return vNearest.DistTo(vOrigin) <= flRadius;
}

static inline bool CheckEntities(CTFPlayer* pLocal, CTFWeaponBase* pWeapon, CUserCmd* pCmd, CBaseEntity* pProjectile, float flRadius, Vec3 vOrigin)
{
	if (!pLocal || !pProjectile || flRadius <= 0.f)
		return false;

	flRadius -= 1.f;
	if (flRadius <= 0.f)
		return false;

	CBaseEntity* pEntity = nullptr;
	for (CEntitySphereQuery sphere(vOrigin, flRadius);
		pEntity = sphere.GetCurrentEntity();
		sphere.NextEntity())
	{
		if (!pEntity)
			continue;



		const bool bIsInteresting = pEntity->IsPlayer() || pEntity->IsBuilding() || pEntity->IsNPC();
		if (!bIsInteresting)
			continue;

		if (pEntity == pLocal || pEntity->IsPlayer() && (!pEntity->As<CTFPlayer>()->IsAlive() || pEntity->As<CTFPlayer>()->IsAGhost())
			|| !F::AimbotGlobal.FriendlyFire() && pEntity->m_iTeamNum() == pLocal->m_iTeamNum())
			continue;




		if (!IsWithinRadiusAABB(pEntity, vOrigin, flRadius))
			continue;

		Vec3 vCheckPos = pEntity->IsPlayer()
			? pEntity->GetAbsOrigin() + pEntity->As<CTFPlayer>()->GetViewOffset()
			: pEntity->GetCenter();

		if (F::AimbotGlobal.ShouldIgnore(pEntity, pLocal, pWeapon))
			continue;

		if (Vars::Aimbot::Projectile::AutoDetonate.Value & Vars::Aimbot::Projectile::AutoDetonateEnum::IgnoreInvisible && pEntity->IsPlayer() && pEntity->As<CTFPlayer>()->IsInvisible())
			continue;

		if (!SDK::VisPosCollideable(pProjectile, pEntity, vOrigin, vCheckPos, MASK_SHOT))
			continue;

		if (pCmd && pWeapon && pWeapon->GetWeaponID() == TF_WEAPON_PIPEBOMBLAUNCHER && pWeapon->As<CTFPipebombLauncher>()->GetDetonateType() == TF_DETONATE_MODE_DOT)
		{
			Vec3 vAngleTo = Math::CalcAngle(pLocal->GetShootPos(), vOrigin);
			SDK::FixMovement(pCmd, vAngleTo);
			pCmd->viewangles = vAngleTo;
			G::PSilentAngles = true;
		}

		return true;
	}

	return false;
}

bool CAutoDetonate::CheckDetonation(CTFPlayer* pLocal, EGroupType iGroup, float flRadiusScale, CUserCmd* pCmd)
{
	auto& vProjectiles = H::Entities.GetGroup(iGroup);
	if (vProjectiles.empty())
		return false;

	float flLatency = F::Backtrack.GetReal();

	for (auto pProjectile : vProjectiles)
	{
		float flRadius = flRadiusScale;
		CTFWeaponBase* pWeapon = nullptr;
		if (!GetRadius(iGroup, pProjectile, flRadius, pWeapon))
			continue;

		Vec3 vOrigin = SDK::PredictOrigin(pProjectile->m_vecOrigin(), pProjectile->GetAbsVelocity(), flLatency);

		PredictPlayers(pLocal, flLatency);
		bool bCheck = CheckEntities(pLocal, pWeapon, nullptr, pProjectile, flRadius, vOrigin);
		PredictPlayers(pLocal, 0.f);
		bCheck = bCheck && CheckEntities(pLocal, pWeapon, pCmd, pProjectile, flRadius, pProjectile->m_vecOrigin());
		RestorePlayers();
		if (bCheck)
			return true;
	}

	return false;
}

static inline bool CheckLocal(CTFPlayer* pLocal, CTFWeaponBase* pWeapon, CBaseEntity* pProjectile, float flRadius, Vec3 vOrigin)
{
	if (!pLocal || !pProjectile || flRadius <= 0.f)
		return false;

	flRadius += 1.f;




	if (!IsWithinRadiusAABB(pLocal, vOrigin, flRadius, 1.f))
		return false;

	Vec3 vCheckPos = pLocal->GetAbsOrigin() + pLocal->m_vecViewOffset();
	if (!SDK::VisPosWorld(pProjectile, pLocal, vOrigin, vCheckPos, MASK_SHOT))
		return false;

	return true;
}

bool CAutoDetonate::CheckSelf(CTFPlayer* pLocal, EGroupType iGroup)
{
	if (!(Vars::Aimbot::Projectile::AutoDetonate.Value & Vars::Aimbot::Projectile::AutoDetonateEnum::PreventSelfDamage) || !pLocal->IsAlive() || pLocal->IsAGhost())
		return false;

	auto& vProjectiles = H::Entities.GetGroup(iGroup);
	if (vProjectiles.empty())
		return false;

	float flLatency = F::Backtrack.GetReal();

	for (auto pProjectile : vProjectiles)
	{
		float flRadius = 1.f;
		CTFWeaponBase* pWeapon = nullptr;
		if (!GetRadius(iGroup, pProjectile, flRadius, pWeapon))
			continue;

		Vec3 vOrigin = SDK::PredictOrigin(pProjectile->m_vecOrigin(), pProjectile->GetAbsVelocity(), flLatency);

		PredictPlayers(pLocal, 0.f, true);
		bool bCheck = CheckLocal(pLocal, pWeapon, pProjectile, flRadius, vOrigin)
				   && CheckLocal(pLocal, pWeapon, pProjectile, flRadius, pProjectile->m_vecOrigin());
		RestorePlayers();
		if (bCheck)
			return true;
	}

	return false;
}

void CAutoDetonate::Run(CTFPlayer* pLocal, CTFWeaponBase* pWeapon, CUserCmd* pCmd)
{
	if (!Vars::Aimbot::Projectile::AutoDetonate.Value)
		return;

	if ((Vars::Aimbot::Projectile::AutoDetonate.Value & Vars::Aimbot::Projectile::AutoDetonateEnum::Stickies
		&& CheckDetonation(pLocal, EGroupType::MISC_LOCAL_STICKIES, Vars::Aimbot::Projectile::AutodetRadius.Value / 100, pCmd)
		&& !CheckSelf(pLocal, EGroupType::MISC_LOCAL_STICKIES))
		|| (Vars::Aimbot::Projectile::AutoDetonate.Value & Vars::Aimbot::Projectile::AutoDetonateEnum::Flares
		&& CheckDetonation(pLocal, EGroupType::MISC_LOCAL_FLARES, Vars::Aimbot::Projectile::AutodetRadius.Value / 100, pCmd))
		&& !CheckSelf(pLocal, EGroupType::MISC_LOCAL_FLARES))
	{
		pCmd->buttons |= IN_ATTACK2;
	}
}
