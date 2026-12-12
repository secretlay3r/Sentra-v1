#include "CPController.h"

void CCPController::UpdateObjectiveResource()
{

	m_pObjectiveResource = nullptr;
}

void CCPController::UpdateControlPoints()
{

}

bool CCPController::TeamCanCapPoint(int iIndex, int iTeam)
{
	(void)iIndex; (void)iTeam;
	return false;
}

int CCPController::GetPreviousPointForPoint(int iIndex, int iTeam, int iPrevIdx)
{
	(void)iIndex; (void)iTeam; (void)iPrevIdx;
	return -1;
}

int CCPController::GetFarthestOwnedControlPoint(int iTeam)
{
	(void)iTeam;
	return -1;
}

bool CCPController::IsPointUseable(int iIndex, int iTeam)
{
	(void)iIndex; (void)iTeam;
	return false;
}

bool CCPController::GetClosestControlPointInfo(Vector vPos, int iTeam, std::pair<int, Vector>& tOut)
{
	(void)vPos; (void)iTeam; (void)tOut;
	return false;
}

bool CCPController::GetClosestControlPoint(Vector vPos, int iTeam, Vector& vOut)
{
	(void)vPos; (void)iTeam; (void)vOut;
	return false;
}

void CCPController::Init()
{
	for (auto& cp : m_aControlPointData)
		cp = CPInfo();

	m_pObjectiveResource = nullptr;
}

void CCPController::Update()
{

}
