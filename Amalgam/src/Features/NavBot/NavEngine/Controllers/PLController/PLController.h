#pragma once
#include "../../../../../SDK/SDK.h"
#include <optional>

class CPLController
{
private:

	std::array<std::vector<CBaseEntity*>, 2> m_aPayloads;

public:

	bool GetClosestPayload(Vector vPos, int iTeam, Vector& vOut);

	void Init();
	void Update();
};

ADD_FEATURE(CPLController, PLController);