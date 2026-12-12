#include "GroupWithOthers.h"
#include "../../Misc/NamedPipe/NamedPipe.h"
#include "../NavEngine/NavEngine.h"

bool CNavBotGroup::GetFormationOffset(CTFPlayer* pLocal, int iPositionIndex, Vector& vOut)
{
    if (iPositionIndex <= 0)
		return false;


	Vector vLeaderVelocity(0, 0, 0);

	if (!m_vLocalBotPositions.empty())
		vLeaderVelocity = m_vLocalBotPositions[0].second;
	else
	{

		vLeaderVelocity = pLocal->m_vecVelocity();
	}


	Vector vDirection = vLeaderVelocity;
	if (vDirection.Length() < 10.0f)
	{
		QAngle viewAngles;
		I::EngineClient->GetViewAngles(viewAngles);
		Math::AngleVectors(viewAngles, &vDirection);
	}

	vDirection.z = 0;
	float length = vDirection.Length();
	if (length > 0.001f) {
		vDirection.x /= length;
		vDirection.y /= length;
		vDirection.z /= length;
	}


	Vector vRight = vDirection.Cross(Vector(0, 0, 1));

	length = vRight.Length();
	if (length > 0.001f) {
		vRight.x /= length;
		vRight.y /= length;
		vRight.z /= length;
	}



	vOut = (vDirection * -m_flFormationDistance * iPositionIndex);
	return true;
}

void CNavBotGroup::UpdateLocalBotPositions(CTFPlayer* pLocal)
{
	if (!m_tUpdateFormationTimer.Run(0.5f))
		return;

	m_vLocalBotPositions.clear();

	auto pResource = H::Entities.GetResource();
	if (!pResource)
		return;

	int iLocalIdx = pLocal->entindex();
	uint32 uLocalUserID = pResource->m_iUserID(iLocalIdx);
	int iLocalTeam = pLocal->m_iTeamNum();


	for (int i = 1; i <= I::EngineClient->GetMaxClients(); i++)
	{
		if (i == iLocalIdx || !pResource->m_bValid(i))
			continue;
#ifdef TEXTMODE

		if (!F::NamedPipe.IsLocalBot(pResource->m_iAccountID(i)))
			continue;
#endif


		auto pEntity = I::ClientEntityList->GetClientEntity(i)->As<CBaseEntity>();
		if (!pEntity || pEntity->IsDormant() ||
			!pEntity->IsPlayer() || pEntity->m_iTeamNum() != iLocalTeam)
			continue;

		auto pPlayer = pEntity->As<CTFPlayer>();
		if (!pPlayer->IsAlive())
			continue;


		m_vLocalBotPositions.push_back({ pResource->m_iUserID(i), pPlayer->m_vecVelocity() });
	}


	std::sort(m_vLocalBotPositions.begin(), m_vLocalBotPositions.end(),
			  [](const std::pair<uint32_t, Vector>& a, const std::pair<uint32_t, Vector>& b)
			  {
				  return a.first < b.first;
			  });


	m_iPositionInFormation = -1;


	std::vector<uint32_t> vAllBotsInOrder;
	vAllBotsInOrder.push_back(uLocalUserID);

	for (const auto& bot : m_vLocalBotPositions)
		vAllBotsInOrder.push_back(bot.first);


	std::sort(vAllBotsInOrder.begin(), vAllBotsInOrder.end());


	for (size_t i = 0; i < vAllBotsInOrder.size(); i++)
	{
		if (vAllBotsInOrder[i] == uLocalUserID)
		{
			m_iPositionInFormation = static_cast<int>(i);
			break;
		}
	}
}

bool CNavBotGroup::Run(CTFPlayer* pLocal, CTFWeaponBase* pWeapon)
{
	if (!(Vars::Misc::Movement::NavBot::Preferences.Value & Vars::Misc::Movement::NavBot::PreferencesEnum::GroupWithOthers))
		return false;



	if (m_iPositionInFormation < 0 || m_vLocalBotPositions.empty())
		return false;


	if (m_iPositionInFormation == 0)
		return false;


	Vector vOffset;
	if (!GetFormationOffset(pLocal, m_iPositionInFormation, vOffset))
		return false;


	Vector vLeaderPos;
	CTFPlayer* pLeaderPlayer = nullptr;

	if (!m_vLocalBotPositions.empty())
	{

		auto pLeader = I::ClientEntityList->GetClientEntity(I::EngineClient->GetPlayerForUserID(m_vLocalBotPositions[0].first))->As<CBaseEntity>();
		if (pLeader && pLeader->IsPlayer())
		{
			pLeaderPlayer = pLeader->As<CTFPlayer>();
			vLeaderPos = pLeaderPlayer->GetAbsOrigin();
		}
	}
	if (!pLeaderPlayer)
		return false;

	if (pLeaderPlayer->m_iTeamNum() != pLocal->m_iTeamNum())
		return false;

	Vector vTargetPos = vLeaderPos + vOffset;


	float flDistToTarget = pLocal->GetAbsOrigin().DistTo(vTargetPos);
	if (flDistToTarget <= 30.f)
		return true;


	if (F::NavEngine.m_eCurrentPriority > PriorityListEnum::Patrol)
		return false;

	static Timer tFailureTimer;
	static int iConsecutiveFailures = 0;
	static Vector vLastTargetPos;


	if (vLastTargetPos.DistTo(vTargetPos) <= 50.f && !F::NavEngine.IsPathing())
	{
		iConsecutiveFailures++;



		if (iConsecutiveFailures >= 3)
		{
			iConsecutiveFailures = 0;


			m_flFormationDistance += 50.0f;
			if (m_flFormationDistance > 300.0f)
				m_flFormationDistance = 120.0f;

			return true;
		}
	}
	else if (vLastTargetPos.DistTo(vTargetPos) > 50.f)
		iConsecutiveFailures = 0;
	vLastTargetPos = vTargetPos;

	if (F::NavEngine.NavTo(vTargetPos, PriorityListEnum::Patrol, true, !F::NavEngine.IsPathing()))
		return true;

	return false;
}