#include "PLController.h"

void CPLController::Init()
{

	for (auto& vEntities : m_aPayloads)
		vEntities.clear();
}

void CPLController::Update()
{

	{

		for (auto& vEntities : m_aPayloads)
			vEntities.clear();

		for (auto pPayload : H::Entities.GetGroup(EGroupType::WORLD_OBJECTIVE))
		{
			if (pPayload->GetClassID() != ETFClassID::CObjectCartDispenser)
				continue;

			int iTeam = pPayload->m_iTeamNum();


			if (iTeam < TF_TEAM_RED || iTeam > TF_TEAM_BLUE)
				continue;


			m_aPayloads.at(iTeam - TF_TEAM_RED).push_back(pPayload);
		}
	}
}

bool CPLController::GetClosestPayload(Vector vPos, int iTeam, Vector& vOut)
{

	if (iTeam < TF_TEAM_RED || iTeam > TF_TEAM_BLUE)
		return false;

	float flBestDist = FLT_MAX;
	Vector vBestPos;

	for (auto pEntity : m_aPayloads[iTeam - TF_TEAM_RED])
	{
		if (pEntity->GetClassID() != ETFClassID::CObjectCartDispenser || pEntity->IsDormant())
			continue;

		const auto vOrigin = pEntity->GetAbsOrigin();
		const auto flDist = vOrigin.DistToSqr(vPos);
		if (flDist < flBestDist)
		{
			vBestPos = vOrigin;
			flBestDist = flDist;
		}
	}
	vOut = vBestPos;
	return flBestDist != FLT_MAX;
}