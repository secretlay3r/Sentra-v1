#pragma once
#include "../../../SDK/SDK.h"

struct SeedPanelState_t
{
	bool  bActive = false;
	float flServerTime = 0.f;
	float flMantissaStep = 0.f;
	bool  bSynced = false;
};

class CNoSpreadHitscan
{
private:
	int GetSeed(CUserCmd* pCmd);
	float CalcMantissaStep(float flV);
	std::string GetFormat(int iServerTime);

	bool m_bWaitingForPlayerPerf = false;
	int m_bSynced = 0;
	double m_dRequestTime = 0.0;
	float m_flServerTime = 0.f;
	double m_dTimeDelta = 0.0;
	std::deque<double> m_vTimeDeltas = {};

public:
	void Reset();
	bool ShouldRun(CTFPlayer* pLocal, CTFWeaponBase* pWeapon, bool bCreateMove = false);

	SeedPanelState_t GetSeedPanelState() const;

	void AskForPlayerPerf();
	bool ParsePlayerPerf(const std::string& sMsg);

	void Run(CTFPlayer* pLocal, CTFWeaponBase* pWeapon, CUserCmd* pCmd);
	void Draw(CTFPlayer* pLocal);

	int m_iSeed = 0;
	float m_flMantissaStep = 0.f;
};

ADD_FEATURE(CNoSpreadHitscan, NoSpreadHitscan);