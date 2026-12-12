#pragma once
#include "../../../../../SDK/SDK.h"

#define MAX_CONTROL_POINTS 8
#define MAX_PREVIOUS_POINTS 3

class CBaseTeamObjectiveResource;

struct CPInfo
{

	int m_iIdx = -1;
	Vector m_vPos = {};
	bool m_bGotPos = false;
	std::array<bool, 2> m_bCanCap = {false, false};
	CPInfo() = default;
};

class CCPController
{
private:
	std::array<CPInfo, MAX_CONTROL_POINTS + 1> m_aControlPointData;
	CBaseTeamObjectiveResource* m_pObjectiveResource = nullptr;


	void UpdateObjectiveResource();
	void UpdateControlPoints();

	struct PointIgnore
	{
		std::string m_sMapName;
		int m_iPointIdx;
		PointIgnore(std::string sName, int iIndex) : m_sMapName{ std::move(sName) }, m_iPointIdx{ iIndex } {};
	};



	std::array<PointIgnore, 1> m_aIgnorePoints{ PointIgnore("cp_steel", 4) };


	bool TeamCanCapPoint(int iIndex, int iTeam);
	int GetPreviousPointForPoint(int iIndex, int iTeam, int iPrevIdx);
	int GetFarthestOwnedControlPoint(int iTeam);


	bool IsPointUseable(int iIndex, int iTeam);

public:

	bool GetClosestControlPoint(Vector vPos, int iTeam, Vector& vOut);
	bool GetClosestControlPointInfo(Vector vPos, int iTeam, std::pair<int, Vector>& tOut);

	void Init();
	void Update();
};

ADD_FEATURE(CCPController, CPController);