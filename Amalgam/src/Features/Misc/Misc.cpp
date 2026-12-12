#include "Misc.h"

#include "../Backtrack/Backtrack.h"
#include "../Ticks/Ticks.h"
#include "../Players/PlayerUtils.h"
#include "../Aimbot/AutoRocketJump/AutoRocketJump.h"
#include "../Configs/Configs.h"
#include <filesystem>
#include "../ImGui/Menu/Menu.h"

#include <iostream>
#include <fstream>
#include <string>
MAKE_SIGNATURE(ReportPlayerAccount, "client.dll", "48 89 5C 24 ? 57 48 83 EC ? 48 8B D9 8B FA 48 C1 E9", 0x0);

void CMisc::RunPre(CTFPlayer* pLocal, CUserCmd* pCmd)
{
	CheatsBypass();
	WeaponSway();
	AntiAFK(pLocal, pCmd);
	InstantRespawnMVM(pLocal);
	NoisemakerSpam(pLocal);
	ProcessAutoTaunt(pLocal);
	VoiceSpam(pLocal);
	ClanTagChanger();

	if (!pLocal->IsAlive() || pLocal->IsAGhost() || pLocal->m_MoveType() != MOVETYPE_WALK || pLocal->IsSwimming()
		|| pLocal->IsTaunting() || pLocal->InCond(TF_COND_HALLOWEEN_KART) || pLocal->InCond(TF_COND_SHIELD_CHARGE))
		return;

	ExecBuyBot(pLocal);
	AutoJump(pLocal, pCmd);
	EdgeJump(pLocal, pCmd);
	AutoJumpbug(pLocal, pCmd);
	AutoStrafe(pLocal, pCmd);
	NullMovement(pLocal, pCmd);
	EdgeBugAssist(pLocal, pCmd);
	PixelSurf(pLocal, pCmd);
	AutoPeek(pLocal, pCmd);
	MovementLock(pLocal, pCmd);
	BreakJump(pLocal, pCmd);


	if (Vars::Misc::Automation::AutoDisguiseIfUndisguised.Value)
		TryAutoDisguise(pLocal);
}

void CMisc::RunPost(CTFPlayer* pLocal, CUserCmd* pCmd, bool pSendPacket)
{
	if (!pLocal->IsAlive() || pLocal->IsAGhost() || pLocal->m_MoveType() != MOVETYPE_WALK || pLocal->IsSwimming()
		|| pLocal->InCond(TF_COND_SHIELD_CHARGE))
		return;

	if (pLocal->IsTaunting() || pLocal->InCond(TF_COND_HALLOWEEN_KART))
		TauntKartControl(pLocal, pCmd);
	else
	{
		EdgeJump(pLocal, pCmd, true);
		AutoPeek(pLocal, pCmd, true);
		FastMovement(pLocal, pCmd);
	}
}

void CMisc::AutoJump(CTFPlayer* pLocal, CUserCmd* pCmd)
{
	if (!Vars::Misc::Movement::Bunnyhop.Value)
		return;

	if (auto pWeapon = H::Entities.GetWeapon(); pWeapon && pWeapon->GetWeaponID() == TF_WEAPON_GRAPPLINGHOOK && pWeapon->As<CTFGrapplingHook>()->m_hProjectile())
		return;

	static bool bStaticJump = false, bStaticGrounded = false, bLastAttempted = false;
	const bool bLastJump = bStaticJump, bLastGrounded = bStaticGrounded;
	const bool bCurJump = bStaticJump = pCmd->buttons & IN_JUMP, bCurGrounded = bStaticGrounded = pLocal->m_hGroundEntity();

	if (bCurJump && bLastJump && (bCurGrounded ? !pLocal->IsDucking() : true))
	{
		if (!(bCurGrounded && !bLastGrounded))
			pCmd->buttons &= ~IN_JUMP;

		if (!(pCmd->buttons & IN_JUMP) && bCurGrounded && !bLastAttempted)
			pCmd->buttons |= IN_JUMP;
	}

	if (Vars::Misc::Game::AntiCheatCompatibility.Value)
	{
		static int iJumps = 0;
		if (bCurGrounded)
		{
			if (!bLastGrounded && pCmd->buttons & IN_JUMP)
				iJumps++;
			else
				iJumps = 0;

			if (iJumps > 9)
				pCmd->buttons &= ~IN_JUMP;
		}
	}
	bLastAttempted = pCmd->buttons & IN_JUMP;
}

void CMisc::AutoJumpbug(CTFPlayer* pLocal, CUserCmd* pCmd)
{
	if (!Vars::Misc::Movement::AutoJumpbug.Value || !(pCmd->buttons & IN_DUCK) || pLocal->m_hGroundEntity() || pLocal->m_vecVelocity().z > -650.f)
		return;

	float flUnduckHeight = 20 * pLocal->m_flModelScale();
	float flTraceDistance = flUnduckHeight + 2;

	CGameTrace trace = {};
	CTraceFilterWorldAndPropsOnly filter = {};

	Vec3 vOrigin = pLocal->m_vecOrigin();
	SDK::TraceHull(vOrigin, vOrigin - Vec3(0, 0, flTraceDistance), pLocal->m_vecMins(), pLocal->m_vecMaxs(), pLocal->SolidMask(), &filter, &trace);
	if (!trace.DidHit() || trace.fraction * flTraceDistance < flUnduckHeight)
		return;

	pCmd->buttons &= ~IN_DUCK;
	pCmd->buttons |= IN_JUMP;
}

void CMisc::AutoStrafe(CTFPlayer* pLocal, CUserCmd* pCmd)
{
	if (!Vars::Misc::Movement::AutoStrafe.Value || pLocal->m_hGroundEntity() || !(pLocal->m_afButtonLast() & IN_JUMP) && (pCmd->buttons & IN_JUMP))
		return;

	switch (Vars::Misc::Movement::AutoStrafe.Value)
	{
	case Vars::Misc::Movement::AutoStrafeEnum::Legit:
	{
		static auto cl_sidespeed = U::ConVars.FindVar("cl_sidespeed");
		const float flSideSpeed = cl_sidespeed->GetFloat();

		if (pCmd->mousedx)
		{
			pCmd->forwardmove = 0.f;
			pCmd->sidemove = pCmd->mousedx > 0 ? flSideSpeed : -flSideSpeed;
		}
		break;
	}
	case Vars::Misc::Movement::AutoStrafeEnum::Directional:
	{

		if (!(pCmd->buttons & (IN_FORWARD | IN_BACK | IN_MOVELEFT | IN_MOVERIGHT)))
			break;

		float flForward = pCmd->forwardmove, flSide = pCmd->sidemove;

		Vec3 vForward, vRight; Math::AngleVectors(pCmd->viewangles, &vForward, &vRight, nullptr);
		vForward.Normalize2D(), vRight.Normalize2D();

		Vec3 vWishDir = Math::VectorAngles({ vForward.x * flForward + vRight.x * flSide, vForward.y * flForward + vRight.y * flSide, 0.f });
		Vec3 vCurDir = Math::VectorAngles(pLocal->m_vecVelocity());
		float flDirDelta = Math::NormalizeAngle(vWishDir.y - vCurDir.y);
		if (fabsf(flDirDelta) > Vars::Misc::Movement::AutoStrafeMaxDelta.Value)
			break;

		float flTurnScale = Math::RemapVal(Vars::Misc::Movement::AutoStrafeTurnScale.Value, 0.f, 1.f, 0.9f, 1.f);
		float flRotation = DEG2RAD((flDirDelta > 0.f ? -90.f : 90.f) + flDirDelta * flTurnScale);
		float flCosRot = cosf(flRotation), flSinRot = sinf(flRotation);

		pCmd->forwardmove = flCosRot * flForward - flSinRot * flSide;
		pCmd->sidemove = flSinRot * flForward + flCosRot * flSide;
	}
	}
}

void CMisc::MovementLock(CTFPlayer* pLocal, CUserCmd* pCmd)
{
	static bool bLock = false;

	if (!Vars::Misc::Movement::MovementLock.Value)
	{
		bLock = false;
		return;
	}

	static Vec3 vMove = {}, vView = {};
	if (!bLock)
	{
		bLock = true;
		vMove = { pCmd->forwardmove, pCmd->sidemove, pCmd->upmove };
		vView = pCmd->viewangles;
	}

	pCmd->forwardmove = vMove.x, pCmd->sidemove = vMove.y, pCmd->upmove = vMove.z;
	SDK::FixMovement(pCmd, vView, pCmd->viewangles);
}

void CMisc::BreakJump(CTFPlayer* pLocal, CUserCmd* pCmd)
{
	if (!Vars::Misc::Movement::BreakJump.Value || F::AutoRocketJump.IsRunning())
		return;

	static bool bStaticJump = false;
	const bool bLastJump = bStaticJump;
	const bool bCurrJump = bStaticJump = pCmd->buttons & IN_JUMP;

	static int iTickSinceGrounded = -1;
	if (pLocal->m_hGroundEntity().Get())
		iTickSinceGrounded = -1;
	iTickSinceGrounded++;

	switch (iTickSinceGrounded)
	{
	case 0:
		if (bLastJump || !bCurrJump || pLocal->IsDucking())
			return;
		break;
	case 1:
		break;
	default:
		return;
	}

	pCmd->buttons |= IN_DUCK;
}

void CMisc::AntiAFK(CTFPlayer* pLocal, CUserCmd* pCmd)
{
	static Timer tTimer = {};

	if (pCmd->buttons & (IN_MOVELEFT | IN_MOVERIGHT | IN_FORWARD | IN_BACK) || !pLocal->IsAlive())
		tTimer.Update();
	else if (Vars::Misc::Automation::AntiAFK.Value && tTimer.Run(25.f))
		pCmd->buttons |= IN_FORWARD;
}

void CMisc::NullMovement(CTFPlayer* pLocal, CUserCmd* pCmd)
{
	if (!Vars::Misc::Movement::NullMovement.Value)
		return;



	if ((pCmd->buttons & IN_MOVELEFT) && (pCmd->buttons & IN_MOVERIGHT))
	{
		static bool bLastLeft = false;
		if (pCmd->sidemove > 0)
		{
			if (bLastLeft)
				pCmd->buttons &= ~IN_MOVELEFT;
			else
				pCmd->buttons &= ~IN_MOVERIGHT;
		}
		else if (pCmd->sidemove < 0)
		{
			if (!bLastLeft)
				pCmd->buttons &= ~IN_MOVERIGHT;
			else
				pCmd->buttons &= ~IN_MOVELEFT;
		}
		bLastLeft = pCmd->sidemove < 0;
	}


	if ((pCmd->buttons & IN_FORWARD) && (pCmd->buttons & IN_BACK))
	{
		static bool bLastForward = false;
		if (pCmd->forwardmove > 0)
		{
			if (!bLastForward)
				pCmd->buttons &= ~IN_BACK;
			else
				pCmd->buttons &= ~IN_FORWARD;
		}
		else if (pCmd->forwardmove < 0)
		{
			if (bLastForward)
				pCmd->buttons &= ~IN_FORWARD;
			else
				pCmd->buttons &= ~IN_BACK;
		}
		bLastForward = pCmd->forwardmove > 0;
	}
}

void CMisc::EdgeBugAssist(CTFPlayer* pLocal, CUserCmd* pCmd)
{
	if (!Vars::Misc::Movement::EdgeBug.Value)
		return;



	static float flLastZVel = 0.f;
	static bool bWasFalling = false;

	float flZVel = pLocal->m_vecVelocity().z;
	bool bFalling = flZVel < -300.f && !pLocal->m_hGroundEntity();


	if (bWasFalling && !bFalling && flLastZVel < -500.f && fabsf(flZVel) < 50.f)
	{

		if (Vars::Misc::Movement::EdgeBugNotify.Value)
		{
			I::EngineClient->ClientCmd_Unrestricted("play buttons/button17.wav");
		}
		m_bEdgeBugDetected = true;
		m_flEdgeBugTime = I::GlobalVars->curtime;
	}


	if (bFalling && (pCmd->buttons & IN_DUCK))
	{
		Vec3 vOrigin = pLocal->m_vecOrigin();
		Vec3 vVelocity = pLocal->m_vecVelocity();


		CGameTrace trace = {};
		CTraceFilterWorldAndPropsOnly filter = {};
		float flCheckDist = fabsf(flZVel) * TICK_INTERVAL * 2.f;

		SDK::TraceHull(vOrigin, vOrigin - Vec3(0, 0, flCheckDist),
			pLocal->m_vecMins(), pLocal->m_vecMaxs(), MASK_PLAYERSOLID, &filter, &trace);

		if (trace.DidHit() && trace.IsDispSurface())
		{

			pCmd->buttons &= ~IN_DUCK;
		}
	}

	flLastZVel = flZVel;
	bWasFalling = bFalling;
}

void CMisc::PixelSurf(CTFPlayer* pLocal, CUserCmd* pCmd)
{
	if (!Vars::Misc::Movement::PixelSurf.Value || pLocal->m_hGroundEntity())
		return;



	Vec3 vVelocity = pLocal->m_vecVelocity();
	float flSpeed = vVelocity.Length2D();

	if (flSpeed < 100.f)
		return;


	if (vVelocity.z > -50.f || vVelocity.z < -500.f)
		return;


	CGameTrace trace = {};
	CTraceFilterWorldAndPropsOnly filter = {};
	Vec3 vOrigin = pLocal->m_vecOrigin();


	Vec3 vVelDir = vVelocity;
	vVelDir.Normalize();

	SDK::Trace(vOrigin, vOrigin + vVelDir * 64.f - Vec3(0, 0, 32.f), MASK_PLAYERSOLID, &filter, &trace);

	if (!trace.DidHit() || trace.IsDispSurface())
		return;


	float flSurfAngle = acosf(trace.plane.normal.z) * (180.f / 3.14159f);
	if (flSurfAngle < 30.f || flSurfAngle > 75.f)
		return;


	Vec3 vSurfRight = trace.plane.normal.Cross(Vec3(0, 0, 1));
	vSurfRight.Normalize();


	float flDot = vVelocity.Dot(vSurfRight);
	float flSensitivity = Vars::Misc::Movement::PixelSurfSensitivity.Value;


	if (fabsf(flDot) > 10.f)
	{
		float flAdjust = flDot > 0 ? -flSensitivity : flSensitivity;
		pCmd->sidemove += flAdjust * 50.f;
	}
}

void CMisc::InstantRespawnMVM(CTFPlayer* pLocal)
{
	if (!Vars::Misc::MannVsMachine::InstantRespawn.Value || pLocal->IsAlive())
		return;

	KeyValues* kv = new KeyValues("MVM_Revive_Response");
	kv->SetBool("accepted", true);
	I::EngineClient->ServerCmdKeyValues(kv);
}
void CMisc::ExecBuyBot(CTFPlayer* pLocal)
{
	if (!Vars::Misc::MannVsMachine::BuyBot.Value)
		return;

	auto pGameRules = I::TFGameRules();
	if (!pGameRules || !pGameRules->m_bPlayingMannVsMachine())
		return;

	if (!pLocal->m_bInUpgradeZone())
		return;


	if (Vars::Misc::MannVsMachine::MaxCash.Value > 0 && pLocal->m_nCurrency() >= Vars::Misc::MannVsMachine::MaxCash.Value)
		return;

	static auto tfMvmRespec = U::ConVars.FindVar("tf_mvm_respec_enabled");
	if (tfMvmRespec->GetInt() != 1)
		return;

	float flCurTime = I::GlobalVars->curtime;
	if (m_flBuybotClock > flCurTime)
		return;

	switch (m_iBuybotStep)
	{
		case 1:
			I::EngineClient->ServerCmdKeyValues(new KeyValues("MvM_UpgradesBegin"));
			{
				KeyValues* kv = new KeyValues("MVM_Upgrade");
				KeyValues* sub = kv->FindKey("Upgrade", true);
				sub->SetInt("itemslot", 1);
				sub->SetInt("Upgrade", 19);
				sub->SetInt("count", 1);
				I::EngineClient->ServerCmdKeyValues(kv);
			}
			{
				KeyValues* kv = new KeyValues("MVM_Upgrade");
				KeyValues* sub = kv->FindKey("Upgrade", true);
				sub->SetInt("itemslot", 1);
				sub->SetInt("Upgrade", 19);
				sub->SetInt("count", 1);
				I::EngineClient->ServerCmdKeyValues(kv);
			}
			{
				KeyValues* kv = new KeyValues("MvM_UpgradesDone");
				kv->SetInt("num_upgrades", 2);
				I::EngineClient->ServerCmdKeyValues(kv);
			}
			break;
		case 2:
			I::EngineClient->ServerCmdKeyValues(new KeyValues("MvM_UpgradesBegin"));
			{
				KeyValues* kv = new KeyValues("MVM_Upgrade");
				KeyValues* sub = kv->FindKey("Upgrade", true);
				sub->SetInt("itemslot", 1);
				sub->SetInt("Upgrade", 19);
				sub->SetInt("count", -1);
				I::EngineClient->ServerCmdKeyValues(kv);
			}
			{
				KeyValues* kv = new KeyValues("MVM_Upgrade");
				KeyValues* sub = kv->FindKey("Upgrade", true);
				sub->SetInt("itemslot", 1);
				sub->SetInt("Upgrade", 19);
				sub->SetInt("count", 1);
				I::EngineClient->ServerCmdKeyValues(kv);
			}
			I::EngineClient->ServerCmdKeyValues(new KeyValues("MVM_Respec"));
			{
				KeyValues* kv = new KeyValues("MvM_UpgradesDone");
				kv->SetInt("num_upgrades", -1);
				I::EngineClient->ServerCmdKeyValues(kv);
			}
			break;
		case 3:
			I::EngineClient->ServerCmdKeyValues(new KeyValues("MvM_UpgradesBegin"));
			{
				KeyValues* kv = new KeyValues("MVM_Upgrade");
				KeyValues* sub = kv->FindKey("Upgrade", true);
				sub->SetInt("itemslot", 1);
				sub->SetInt("Upgrade", 19);
				sub->SetInt("count", 1);
				I::EngineClient->ServerCmdKeyValues(kv);
			}
			{
				KeyValues* kv = new KeyValues("MVM_Upgrade");
				KeyValues* sub = kv->FindKey("Upgrade", true);
				sub->SetInt("itemslot", 1);
				sub->SetInt("Upgrade", 19);
				sub->SetInt("count", 1);
				I::EngineClient->ServerCmdKeyValues(kv);
			}
			{
				KeyValues* kv = new KeyValues("MVM_Upgrade");
				KeyValues* sub = kv->FindKey("Upgrade", true);
				sub->SetInt("itemslot", 1);
				sub->SetInt("Upgrade", 19);
				sub->SetInt("count", -1);
				I::EngineClient->ServerCmdKeyValues(kv);
			}
			{
				KeyValues* kv = new KeyValues("MVM_Upgrade");
				KeyValues* sub = kv->FindKey("Upgrade", true);
				sub->SetInt("itemslot", 1);
				sub->SetInt("Upgrade", 19);
				sub->SetInt("count", -1);
				I::EngineClient->ServerCmdKeyValues(kv);
			}
			{
				KeyValues* kv = new KeyValues("MvM_UpgradesDone");
				kv->SetInt("num_upgrades", 0);
				I::EngineClient->ServerCmdKeyValues(kv);
			}
			break;
	}
	m_iBuybotStep = m_iBuybotStep % 3 + 1;
	m_flBuybotClock = flCurTime + 0.2f;
}

void CMisc::ResetBuyBot()
{
	m_iBuybotStep = 1;
	m_flBuybotClock = 0.0f;
}

void CMisc::BreakShootSound(CTFPlayer* pLocal, CUserCmd* pCmd)
{
	static int iOriginalWeaponSlot = -1;
	auto pWeapon = H::Entities.GetWeapon();
	if (!Vars::Misc::Exploits::BreakShootSound.Value || F::Ticks.m_bDoubletap || pLocal->m_iClass() != TF_CLASS_SOLDIER || !pWeapon)
		return;

	static bool bLastWasInAttack = false;
	static int iLastWeaponSelect = -1;
	const int iCurrSlot = pWeapon->GetSlot();
	if (pCmd->weaponselect && pCmd->weaponselect != iLastWeaponSelect)
		iOriginalWeaponSlot = -1;

	auto pSwap = iCurrSlot == SLOT_SECONDARY ? pLocal->GetWeaponFromSlot(SLOT_PRIMARY) : iCurrSlot == SLOT_PRIMARY ? pLocal->GetWeaponFromSlot(SLOT_SECONDARY) : pLocal->GetWeaponFromSlot(iOriginalWeaponSlot);
	if (pSwap && pSwap->CanBeSelected() && !pCmd->weaponselect)
	{
		if (bLastWasInAttack)
		{
			if (iOriginalWeaponSlot < 0)
			{
				iOriginalWeaponSlot = iCurrSlot;
				pCmd->weaponselect = pSwap->entindex();
				iLastWeaponSelect = pCmd->weaponselect;
			}
		}
		else
		{
			if (iOriginalWeaponSlot == iCurrSlot && G::CanPrimaryAttack)
				iOriginalWeaponSlot = -1;
			else if (iOriginalWeaponSlot >= 0 && iOriginalWeaponSlot != iCurrSlot)
			{
				pCmd->weaponselect = pSwap->entindex();
				iLastWeaponSelect = pCmd->weaponselect;
			}
		}
	}

	bLastWasInAttack = G::Attacking == 1 && G::CanPrimaryAttack;
}

void CMisc::NoisemakerSpam(CTFPlayer* pLocal)
{
	if (!Vars::Misc::Exploits::NoisemakerSpam.Value || !pLocal->IsAlive() || pLocal->IsAGhost()
		|| pLocal->m_bUsingActionSlot() || pLocal->m_flNextNoiseMakerTime() > I::GlobalVars->curtime)
		return;

	KeyValues* kv = new KeyValues("use_action_slot_item_server");
	I::EngineClient->ServerCmdKeyValues(kv);
}

void CMisc::CheatsBypass()
{
	static bool bCheatSet = false;
	static auto sv_cheats = U::ConVars.FindVar("sv_cheats");
	if (Vars::Misc::Exploits::CheatsBypass.Value)
	{
		sv_cheats->m_nValue = 1;
		bCheatSet = true;
	}
	else if (bCheatSet)
	{
		sv_cheats->m_nValue = 0;
		bCheatSet = false;
	}
}

void CMisc::WeaponSway()
{
	static auto cl_wpn_sway_interp = U::ConVars.FindVar("cl_wpn_sway_interp");
	static auto cl_wpn_sway_scale = U::ConVars.FindVar("cl_wpn_sway_scale");

	bool bSway = Vars::Visuals::Viewmodel::SwayInterp.Value || Vars::Visuals::Viewmodel::SwayScale.Value;
	cl_wpn_sway_interp->SetValue(bSway ? Vars::Visuals::Viewmodel::SwayInterp.Value : 0.f);
	cl_wpn_sway_scale->SetValue(bSway ? Vars::Visuals::Viewmodel::SwayScale.Value : 0.f);
}

void CMisc::TauntKartControl(CTFPlayer* pLocal, CUserCmd* pCmd)
{
	if (Vars::Misc::Automation::TauntControl.Value && pLocal->IsTaunting() && pLocal->m_bAllowMoveDuringTaunt())
	{
		if (pLocal->m_bTauntForceMoveForward())
		{
			if (pCmd->buttons & IN_BACK)
				pCmd->viewangles.x = 91.f;
			else if (!(pCmd->buttons & IN_FORWARD))
				pCmd->viewangles.x = 90.f;
		}
		if (pCmd->buttons & IN_MOVELEFT)
			pCmd->sidemove = pCmd->viewangles.x == 90.f ? -450.f : -pLocal->m_flTauntForceMoveForwardSpeed();
		else if (pCmd->buttons & IN_MOVERIGHT)
			pCmd->sidemove = pCmd->viewangles.x == 90.f ? 450.f : pLocal->m_flTauntForceMoveForwardSpeed();
	}
	else if (Vars::Misc::Automation::KartControl.Value && pLocal->InCond(TF_COND_HALLOWEEN_KART))
	{
		const bool bForward = pCmd->buttons & IN_FORWARD;
		const bool bBack = pCmd->buttons & IN_BACK;
		const bool bLeft = pCmd->buttons & IN_MOVELEFT;
		const bool bRight = pCmd->buttons & IN_MOVERIGHT;

		const bool flipVar = I::GlobalVars->tickcount % 2;
		if (bForward && (!bLeft && !bRight || !flipVar))
		{
			pCmd->forwardmove = 450.f;
			pCmd->viewangles.x = 0.f;
		}
		else if (bBack && (!bLeft && !bRight || !flipVar))
		{
			pCmd->forwardmove = 450.f;
			pCmd->viewangles.x = 91.f;
		}
		else if (pCmd->buttons & (IN_FORWARD | IN_BACK | IN_MOVELEFT | IN_MOVERIGHT))
		{
			if (flipVar || !F::Ticks.CanChoke())
			{
				Vec3 vMove = { pCmd->forwardmove, pCmd->sidemove, 0.f };
				Vec3 vAngMoveReverse = Math::VectorAngles(vMove * -1.f);
				pCmd->forwardmove = -vMove.Length();
				pCmd->sidemove = 0.f;
				pCmd->viewangles.y = fmodf(pCmd->viewangles.y - vAngMoveReverse.y, 360.f);
				pCmd->viewangles.z = 270.f;
				G::PSilentAngles = true;
			}
		}
		else
			pCmd->viewangles.x = 90.f;

		G::SilentAngles = true;
	}
}

void CMisc::FastMovement(CTFPlayer* pLocal, CUserCmd* pCmd)
{
	if (!pLocal->m_hGroundEntity() || pLocal->InCond(TF_COND_HALLOWEEN_KART))
		return;

	const float flSpeed = pLocal->m_vecVelocity().Length2D();
	const int flMaxSpeed = std::min(pLocal->m_flMaxspeed() * 0.9f, 520.f) - 10.f;
	const int iRun = !pCmd->forwardmove && !pCmd->sidemove ? 0 : flSpeed < flMaxSpeed ? 1 : 2;

	switch (iRun)
	{
	case 0:
	{
		if (!Vars::Misc::Movement::FastStop.Value || !flSpeed)
			return;

		Vec3 vDirection = pLocal->m_vecVelocity().ToAngle();
		vDirection.y = pCmd->viewangles.y - vDirection.y;
		Vec3 vNegatedDirection = vDirection.FromAngle() * -flSpeed;
		pCmd->forwardmove = vNegatedDirection.x;
		pCmd->sidemove = vNegatedDirection.y;

		break;
	}
	case 1:
	{
		if ((pLocal->IsDucking() ? !Vars::Misc::Movement::DuckSpeed.Value : !Vars::Misc::Movement::FastAccelerate.Value)
			|| Vars::Misc::Game::AntiCheatCompatibility.Value
			|| G::Attacking == 1 || F::Ticks.m_bDoubletap || F::Ticks.m_bSpeedhack || F::Ticks.m_bRecharge || G::AntiAim || I::GlobalVars->tickcount % 2)
			return;

		if (!(pCmd->buttons & (IN_FORWARD | IN_BACK | IN_MOVELEFT | IN_MOVERIGHT)))
			return;

		Vec3 vMove = { pCmd->forwardmove, pCmd->sidemove, 0.f };
		Vec3 vAngMoveReverse = Math::VectorAngles(vMove * -1.f);
		pCmd->forwardmove = -vMove.Length();
		pCmd->sidemove = 0.f;
		pCmd->viewangles.y = fmodf(pCmd->viewangles.y - vAngMoveReverse.y, 360.f);
		pCmd->viewangles.z = 270.f;
		G::PSilentAngles = true;

		break;
	}
	}
}

bool CMisc::IsSpyWithKnife(CTFPlayer* pLocal)
{
	if (!pLocal)
		return false;
	if (pLocal->m_iClass() != TF_CLASS_SPY)
		return false;
	auto pWep = H::Entities.GetWeapon();
	return pWep && pWep->GetWeaponID() == TF_WEAPON_KNIFE;
}

bool CMisc::IsDisguised(CTFPlayer* pLocal)
{

	if (pLocal->InCond(TF_COND_DISGUISED))
		return true;

	return pLocal->m_nDisguiseClass() > TF_CLASS_UNDEFINED && pLocal->m_nDisguiseClass() < TF_CLASS_COUNT_ALL;
}

void CMisc::DisguiseAsConfiguredClass(CTFPlayer* pLocal)
{
	if (!pLocal || pLocal->IsTaunting())
		return;


	static const int kUiToTfClass[9] = {
		TF_CLASS_SCOUT,
		TF_CLASS_SOLDIER,
		TF_CLASS_PYRO,
		TF_CLASS_DEMOMAN,
		TF_CLASS_HEAVY,
		TF_CLASS_ENGINEER,
		TF_CLASS_MEDIC,
		TF_CLASS_SNIPER,
		TF_CLASS_SPY
	};

	int cfg = std::clamp(Vars::Misc::Automation::DisguiseClass.Value, 0, 8);
	int tfClass = kUiToTfClass[cfg];





	std::string sCmd = "disguise ";
	sCmd += std::to_string(tfClass);
	sCmd += " ";
	sCmd += "-1";
	I::EngineClient->ClientCmd_Unrestricted(sCmd.c_str());
}

void CMisc::TryAutoDisguise(CTFPlayer* pLocal)
{
	if (!pLocal || !pLocal->IsAlive())
		return;
	if (pLocal->m_iClass() != TF_CLASS_SPY)
		return;
	if (IsDisguised(pLocal))
		return;


	static Timer tTimer = {};
	if (!tTimer.Run(0.6f))
		return;

	DisguiseAsConfiguredClass(pLocal);
}

void CMisc::ProcessAutoTaunt(CTFPlayer* pLocal)
{
	if (!m_bPendingTaunt)
		return;

	if (!pLocal || !pLocal->IsAlive() || pLocal->IsTaunting())
	{
		m_bPendingTaunt = false;
		return;
	}

	if (I::GlobalVars->curtime >= m_flAutoTauntTime)
	{

		I::EngineClient->ClientCmd_Unrestricted("+taunt");
		I::EngineClient->ClientCmd_Unrestricted("-taunt");
		m_bPendingTaunt = false;
	}
}

void CMisc::ClanTagChanger()
{
	if (!Vars::Misc::ClanTag::Enabled.Value)
	{
		if (m_bClanTagWasEnabled && Vars::Misc::ClanTag::ClearOnDisable.Value)
		{
			SetClanTag("");
			m_bClanTagWasEnabled = false;
		}
		return;
	}

	m_bClanTagWasEnabled = true;

	if (!m_tClanTagTimer.Run(Vars::Misc::ClanTag::Speed.Value))
		return;

	std::string sTag;
	std::string sText = Vars::Misc::ClanTag::Text.Value;
	std::string sAnimated = Vars::Misc::ClanTag::AnimatedText.Value;
	std::string sPrefix = Vars::Misc::ClanTag::Prefix.Value;
	std::string sSuffix = Vars::Misc::ClanTag::Suffix.Value;

	switch (Vars::Misc::ClanTag::Mode.Value)
	{
	case Vars::Misc::ClanTag::ModeEnum::Static:
		sTag = sPrefix + sText + sSuffix;
		break;

	case Vars::Misc::ClanTag::ModeEnum::Animated:
	{

		static size_t iFrame = 0;
		if (!sAnimated.empty())
		{
			iFrame = (iFrame + 1) % sAnimated.length();
			sTag = sPrefix + sAnimated.substr(iFrame) + sAnimated.substr(0, iFrame) + sSuffix;
		}
		break;
	}

	case Vars::Misc::ClanTag::ModeEnum::Typewriter:
	{

		static size_t iLen = 0;
		iLen = (iLen + 1) % (sText.length() + 1);
		sTag = sPrefix + sText.substr(0, iLen) + sSuffix;
		break;
	}

	case Vars::Misc::ClanTag::ModeEnum::Scroll:
	{

		static size_t iOffset = 0;
		if (!sText.empty())
		{
			iOffset = (iOffset + 1) % sText.length();
			sTag = sPrefix + sText.substr(iOffset) + sText.substr(0, iOffset) + sSuffix;
		}
		break;
	}

	case Vars::Misc::ClanTag::ModeEnum::Bounce:
	{

		static int iPos = 0;
		static bool bForward = true;
		int iMaxPad = 8;

		std::string sPadding(iPos, ' ');
		sTag = sPrefix + sPadding + sText + sSuffix;

		if (bForward) { iPos++; if (iPos >= iMaxPad) bForward = false; }
		else { iPos--; if (iPos <= 0) bForward = true; }
		break;
	}

	case Vars::Misc::ClanTag::ModeEnum::Clock:
	{
		time_t tNow = time(nullptr);
		tm tLocal;
		localtime_s(&tLocal, &tNow);
		char szTime[16];
		strftime(szTime, sizeof(szTime), "%H:%M:%S", &tLocal);
		sTag = sPrefix + std::string(szTime) + sSuffix;
		break;
	}

	case Vars::Misc::ClanTag::ModeEnum::CustomScroll:
	{

		static size_t iFrame = 0;
		std::string sPadded = sText + "   ";
		iFrame = (iFrame + 1) % sPadded.length();
		sTag = sPrefix + sPadded.substr(iFrame) + sPadded.substr(0, iFrame) + sSuffix;
		sTag = sTag.substr(0, 15);
		break;
	}
	}


	if (sTag.length() > 15)
		sTag = sTag.substr(0, 15);

	SetClanTag(sTag);
}

void CMisc::SetClanTag(const std::string& sTag)
{
	static auto tf_clantag = U::ConVars.FindVar("tf_lobby_container_clantag");
	if (tf_clantag)
		tf_clantag->SetValue(sTag.c_str());
}

void CMisc::VoiceSpam(CTFPlayer* pLocal)
{
	if (!Vars::Misc::Automation::VoiceSpam::Enable.Value)
		return;

	if (!pLocal || !pLocal->IsAlive())
		return;

	if (!m_tVoiceSpamTimer.Run(Vars::Misc::Automation::VoiceSpam::Interval.Value))
		return;






	static const std::pair<int, int> voiceCommands[] = {
		{0, 0},
		{0, 1},
		{0, 2},
		{0, 3},
		{0, 6},
		{0, 7},
		{1, 0},
		{1, 1},
		{1, 2},
		{2, 0},
		{2, 1},
		{2, 2},
		{2, 3},
		{2, 6},
		{2, 7},
	};

	int iCommand = Vars::Misc::Automation::VoiceSpam::VoiceCommand.Value;
	if (Vars::Misc::Automation::VoiceSpam::Randomize.Value)
		iCommand = rand() % 15;

	iCommand = std::clamp(iCommand, 0, 14);
	auto [menu, slot] = voiceCommands[iCommand];

	std::string sCmd = "voicemenu " + std::to_string(menu) + " " + std::to_string(slot);
	I::EngineClient->ClientCmd_Unrestricted(sCmd.c_str());
}

void CMisc::AutoPeek(CTFPlayer* pLocal, CUserCmd* pCmd, bool bPost)
{
	static bool bReturning = false;

	if (!bPost)
	{
		if (Vars::AutoPeek::Enabled.Value)
		{
			Vec3 vLocalPos = pLocal->m_vecOrigin();

			if (bReturning)
			{
				if (vLocalPos.DistTo2D(m_vPeekReturnPos) < 8.f)
				{
					bReturning = false;
					return;
				}

				SDK::WalkTo(pCmd, pLocal, m_vPeekReturnPos);
				pCmd->buttons &= ~IN_JUMP;
			}
			else if (!pLocal->m_hGroundEntity())
				m_bPeekPlaced = false;

			if (!m_bPeekPlaced)
			{
				m_vPeekReturnPos = vLocalPos;
				m_bPeekPlaced = true;
			}
			else
			{
				static Timer tTimer = {};
				if (tTimer.Run(0.7f))
					H::Particles.DispatchParticleEffect("ping_circle", m_vPeekReturnPos, {});
			}
		}
		else
			m_bPeekPlaced = bReturning = false;
	}
	else if (G::Attacking && m_bPeekPlaced)
		bReturning = true;
}

void CMisc::EdgeJump(CTFPlayer* pLocal, CUserCmd* pCmd, bool bPost)
{
	if (!Vars::Misc::Movement::EdgeJump.Value)
		return;

	static bool bStaticGround = false;
	if (!bPost)
		bStaticGround = pLocal->m_hGroundEntity();
	else if (bStaticGround && !pLocal->m_hGroundEntity())
		pCmd->buttons |= IN_JUMP;
}

void CMisc::Event(IGameEvent* pEvent, uint32_t uHash)
{
	switch (uHash)
	{
	case FNV1A::Hash32Const("player_spawn"):
		m_bPeekPlaced = false;
		break;
	case FNV1A::Hash32Const("player_death"):
	{

		int attacker = pEvent->GetInt("attacker");
		int userid = I::EngineClient->GetPlayerForUserID(attacker);
		if (userid != I::EngineClient->GetLocalPlayer())
			break;

		auto pLocal = H::Entities.GetLocal();
		if (!pLocal || !pLocal->IsAlive())
			break;


		bool bBackstab = false;
		bool bHeadshot = false;
		int iCustomKill = pEvent->GetInt("customkill", -1);
		if (iCustomKill != -1)
		{
			bBackstab = (iCustomKill == 2);
			bHeadshot = (iCustomKill == 1);
		}
		else if (IsSpyWithKnife(pLocal))
			bBackstab = true;


		if (Vars::Misc::Automation::AutoTaunt.Value)
		{
			bool bShouldTaunt = true;


			if (Vars::Misc::Automation::AutoTauntOnlyBackstab.Value && !bBackstab)
				bShouldTaunt = false;
			if (Vars::Misc::Automation::AutoTauntOnlyHeadshot.Value && !bHeadshot)
				bShouldTaunt = false;

			if (bShouldTaunt)
			{
				m_flAutoTauntTime = I::GlobalVars->curtime + Vars::Misc::Automation::AutoTauntDelay.Value;
				m_bPendingTaunt = true;
			}
		}


		if (Vars::Misc::Automation::DisguiseAfterBackstab.Value && bBackstab && IsSpyWithKnife(pLocal))
			DisguiseAsConfiguredClass(pLocal);
		break;
	}
	}
}

int CMisc::AntiBackstab(CTFPlayer* pLocal, CUserCmd* pCmd, bool bSendPacket)
{
	if (!Vars::Misc::Automation::AntiBackstab.Value || !bSendPacket || G::Attacking == 1 || !pLocal || pLocal->m_MoveType() != MOVETYPE_WALK || pLocal->InCond(TF_COND_HALLOWEEN_KART))
		return 0;

	std::vector<std::pair<Vec3, CBaseEntity*>> vTargets = {};
	for (auto pEntity : H::Entities.GetGroup(EGroupType::PLAYERS_ENEMIES))
	{
		auto pPlayer = pEntity->As<CTFPlayer>();
		if (!pPlayer->IsAlive() || pPlayer->IsAGhost() || pPlayer->InCond(TF_COND_STEALTHED))
			continue;

		auto pWeapon = pPlayer->m_hActiveWeapon()->As<CTFWeaponBase>();
		if (!pWeapon
			|| pWeapon->GetWeaponID() != TF_WEAPON_KNIFE
			&& !(G::PrimaryWeaponType == EWeaponType::MELEE && SDK::AttribHookValue(0, "crit_from_behind", pWeapon) > 0)
			&& !(pWeapon->GetWeaponID() == TF_WEAPON_FLAMETHROWER && SDK::AttribHookValue(0, "set_flamethrower_back_crit", pWeapon) == 1)
			|| F::PlayerUtils.IsIgnored(pPlayer->entindex()))
			continue;

		Vec3 vLocalPos = pLocal->GetCenter();
		Vec3 vTargetPos1 = pPlayer->GetCenter();
		Vec3 vTargetPos2 = vTargetPos1 + pPlayer->m_vecVelocity() * F::Backtrack.GetReal();
		float flDistance = std::max(std::max(SDK::MaxSpeed(pPlayer), SDK::MaxSpeed(pLocal)), pPlayer->m_vecVelocity().Length());
		if ((vLocalPos.DistTo(vTargetPos1) > flDistance || !SDK::VisPosWorld(pLocal, pPlayer, vLocalPos, vTargetPos1))
			&& (vLocalPos.DistTo(vTargetPos2) > flDistance || !SDK::VisPosWorld(pLocal, pPlayer, vLocalPos, vTargetPos2)))
			continue;

		vTargets.emplace_back(vTargetPos2, pEntity);
	}
	if (vTargets.empty())
		return 0;

	std::sort(vTargets.begin(), vTargets.end(), [&](const auto& a, const auto& b) -> bool
		{
			return pLocal->GetCenter().DistTo(a.first) < pLocal->GetCenter().DistTo(b.first);
		});

	auto& pTargetPos = vTargets.front();
	switch (Vars::Misc::Automation::AntiBackstab.Value)
	{
	case Vars::Misc::Automation::AntiBackstabEnum::Yaw:
	{
		Vec3 vAngleTo = Math::CalcAngle(pLocal->m_vecOrigin(), pTargetPos.first);
		vAngleTo.x = pCmd->viewangles.x;
		SDK::FixMovement(pCmd, vAngleTo);
		pCmd->viewangles = vAngleTo;

		return 1;
	}
	case Vars::Misc::Automation::AntiBackstabEnum::Pitch:
	case Vars::Misc::Automation::AntiBackstabEnum::Fake:
	{
		bool bCheater = F::PlayerUtils.HasTag(pTargetPos.second->entindex(), F::PlayerUtils.TagToIndex(CHEATER_TAG));

		if (!bCheater)
		{
			auto TargetIsBehind = [&]()
				{
					Vec3 vToTarget = (pLocal->m_vecOrigin() - pTargetPos.first).To2D();
					const float flDist = vToTarget.Normalize();
					if (!flDist)
						return true;

					float flTolerance = 0.0625f;
					float flExtra = 2.f * flTolerance / flDist;
					float flPosVsTargetViewMinDot = 0.f - 0.0031f - flExtra;

					Vec3 vTargetForward; Math::AngleVectors(pCmd->viewangles, &vTargetForward);
					vTargetForward.Normalize2D();

					return vToTarget.Dot(vTargetForward) > flPosVsTargetViewMinDot;
				};

			if (!TargetIsBehind())
				return 0;
		}

		if (!bCheater || Vars::Misc::Automation::AntiBackstab.Value == Vars::Misc::Automation::AntiBackstabEnum::Pitch)
		{
			pCmd->forwardmove *= -1;
			pCmd->viewangles.x = 269.f;
		}
		else
		{
			pCmd->viewangles.x = 271.f;
		}


		return 2;
	}
	}

	return 0;
}

void CMisc::PingReducer()
{
	static Timer tTimer = {};
	if (!tTimer.Run(0.1f))
		return;

	static auto cl_cmdrate = U::ConVars.FindVar("cl_cmdrate");
	int iTarget = Vars::Misc::Exploits::PingReducer.Value ? Vars::Misc::Exploits::PingTarget.Value : cl_cmdrate->GetInt();
	if (m_iWishCmdrate != iTarget)
	{
		m_iWishCmdrate = iTarget;

		auto pNetChan = reinterpret_cast<CNetChannel*>(I::EngineClient->GetNetChannelInfo());
		if (pNetChan && I::EngineClient->IsConnected())
		{
			NET_SetConVar tConvar = { "cl_cmdrate", std::to_string(m_iWishCmdrate).c_str() };
			pNetChan->SendNetMsg(tConvar);
		}
	}

	static auto sv_maxupdaterate = U::ConVars.FindVar("sv_maxupdaterate");
	iTarget = sv_maxupdaterate->GetInt();
	if (m_iWishUpdaterate != iTarget)
	{
		m_iWishUpdaterate = iTarget;

		auto pNetChan = reinterpret_cast<CNetChannel*>(I::EngineClient->GetNetChannelInfo());
		if (pNetChan && I::EngineClient->IsConnected())
		{
			NET_SetConVar tConvar = { "cl_updaterate", std::to_string(m_iWishUpdaterate).c_str() };
			pNetChan->SendNetMsg(tConvar);
		}
	}
}

void CMisc::UnlockAchievements()
{
	const auto pAchievementMgr = U::Memory.CallVirtual<114, IAchievementMgr*>(I::EngineClient);
	if (pAchievementMgr)
	{
		I::SteamUserStats->RequestCurrentStats();
		for (int i = 0; i < pAchievementMgr->GetAchievementCount(); i++)
			pAchievementMgr->AwardAchievement(pAchievementMgr->GetAchievementByIndex(i)->GetAchievementID());
		I::SteamUserStats->StoreStats();
		I::SteamUserStats->RequestCurrentStats();
	}
}

void CMisc::LockAchievements()
{
	const auto pAchievementMgr = U::Memory.CallVirtual<114, IAchievementMgr*>(I::EngineClient);
	if (pAchievementMgr)
	{
		I::SteamUserStats->RequestCurrentStats();
		for (int i = 0; i < pAchievementMgr->GetAchievementCount(); i++)
			I::SteamUserStats->ClearAchievement(pAchievementMgr->GetAchievementByIndex(i)->GetName());
		I::SteamUserStats->StoreStats();
		I::SteamUserStats->RequestCurrentStats();
	}
}

void CMisc::ChatSpam(CTFPlayer* pLocal)
{
	auto ResetChatTimer = [&]()
	{
		m_tChatSpamTimer.Update();
	};

	if (!Vars::Misc::Automation::ChatSpam::Enable.Value)
	{
		ResetChatTimer();
		return;
	}

	if (!pLocal->IsAlive() || !pLocal->IsInValidTeam() || pLocal->m_iClass() == TF_CLASS_UNDEFINED)
	{
		ResetChatTimer();
		return;
	}

	auto EnsureChatLinesLoaded = [&]() -> bool
	{
		if (!m_vChatSpamLines.empty())
			return true;

		auto LoadLinesFrom = [&](const std::string& sPath) -> bool
		{
			std::ifstream file(sPath);
			if (!file.is_open())
				return false;

			std::vector<std::string> vLines = {};
			std::string sLine;
			while (std::getline(file, sLine))
			{
				if (!sLine.empty())
					vLines.push_back(sLine);
			}

			if (vLines.empty())
				return false;

			m_vChatSpamLines = std::move(vLines);
			m_iCurrentChatSpamIndex = 0;
			SDK::Output("ChatSpam", std::format("Loaded {} lines from {}", m_vChatSpamLines.size(), sPath).c_str(), {}, OUTPUT_CONSOLE | OUTPUT_DEBUG);
			return true;
		};

		char szGamePath[MAX_PATH] = {};
		GetModuleFileNameA(GetModuleHandleA("tf_win64.exe"), szGamePath, MAX_PATH);
		std::string sGameDir = szGamePath;
		if (const size_t uLastSlash = sGameDir.find_last_of("\\/"); uLastSlash != std::string::npos)
			sGameDir.resize(uLastSlash);

		SDK::Output("ChatSpam", "Loading chat lines from file", {}, OUTPUT_CONSOLE | OUTPUT_DEBUG);

		const std::vector<std::string> vCandidatePaths = {
			"cat_chatspam.txt",
			sGameDir + "\\tf\\cat_chatspam.txt"
		};

		for (const auto& sPath : vCandidatePaths)
		{
			if (LoadLinesFrom(sPath))
				return true;
		}

		const std::string sDefaultPath = sGameDir + "\\Amalgam\\cat_chatspam.txt";
		std::ofstream newFile(sDefaultPath);
		if (newFile.is_open())
		{
			newFile << "This is a default message from cat_chatspam.txt\n";
			newFile << "Edit this file Amalgam/cat_chatspam.txt\n";
			newFile << "Each line will be sent as a separate message\n";
			newFile << "[Amalgam] Chat Spam is working!\n";
			newFile << "Put your chat spam lines in this file\n";
			newFile.close();

			if (LoadLinesFrom(sDefaultPath))
				return true;
		}

		SDK::Output("ChatSpam", "Failed to load or create chat spam file, using built-in messages", {}, OUTPUT_CONSOLE | OUTPUT_DEBUG);
		m_vChatSpamLines = {
			"Put your chat spam lines in Amalgam/cat_chatspam.txt",
			"ChatSpam is running but couldn't find Amalgam/cat_chatspam.txt",
			"[Amalgam] Chat Spam is working!"
		};
		m_iCurrentChatSpamIndex = 0;

		return true;
	};

	if (!EnsureChatLinesLoaded() || m_vChatSpamLines.empty())
		return;

	float flSpamInterval = Vars::Misc::Automation::ChatSpam::Interval.Value;
	if (flSpamInterval < 0.2f)
		flSpamInterval = 0.2f;

	if (!m_tChatSpamTimer.Run(flSpamInterval))
		return;

	auto FetchNextChatLine = [&]() -> std::string
	{
		const size_t uLineCount = m_vChatSpamLines.size();
		if (!uLineCount)
			return {};

		if (Vars::Misc::Automation::ChatSpam::Randomize.Value)
		{
			int iMax = static_cast<int>(uLineCount) - 1;
			if (iMax < 0)
				iMax = 0;
			const int iRandomIndex = SDK::RandomInt(0, iMax);
			if (iRandomIndex >= 0 && iRandomIndex < static_cast<int>(uLineCount))
				return m_vChatSpamLines[iRandomIndex];
			return "[ChatSpam]";
		}

		if (m_iCurrentChatSpamIndex < 0 || m_iCurrentChatSpamIndex >= static_cast<int>(uLineCount))
			m_iCurrentChatSpamIndex = 0;

		const std::string& sLine = m_vChatSpamLines[m_iCurrentChatSpamIndex];
		m_iCurrentChatSpamIndex = (m_iCurrentChatSpamIndex + 1) % static_cast<int>(uLineCount);
		return sLine;
	};

	std::string sChatLine = FetchNextChatLine();
	if (sChatLine.empty())
		return;

	if (sChatLine.length() > 150)
		sChatLine.resize(150);

	std::string sChatCommand;
	if (Vars::Misc::Automation::ChatSpam::TeamChat.Value)
		sChatCommand = "say_team \"" + sChatLine + "\"";
	else
		sChatCommand = "say \"" + sChatLine + "\"";

	SDK::Output("ChatSpam", std::format("Sending: {}", sChatCommand).c_str(), {}, OUTPUT_CONSOLE | OUTPUT_DEBUG);
	I::EngineClient->ClientCmd_Unrestricted(sChatCommand.c_str());
}
