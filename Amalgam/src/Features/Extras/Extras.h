#pragma once

#include "../../SDK/SDK.h"
#include <deque>

struct KillEffect_t
{
	Vec3 m_vPosition = {};
	float m_flStartTime = 0.f;
	float m_flDuration = 0.f;
	bool m_bHeadshot = false;
	int m_iKillCount = 0;
	Color_t m_tColor1 = {};
	Color_t m_tColor2 = {};
};

struct DamageEntry_t
{
	std::string m_sName = "";
	int m_iDamage = 0;
	bool m_bDealt = true;
	bool m_bCrit = false;
	float m_flTime = 0.f;
};

struct SessionStats_t
{
	int m_iKills = 0;
	int m_iDeaths = 0;
	int m_iHeadshots = 0;
	int m_iTotalDamage = 0;
	int m_iDominations = 0;
	int m_iRevenges = 0;
	float m_flSessionStart = 0.f;

	void Reset()
	{
		m_iKills = 0;
		m_iDeaths = 0;
		m_iHeadshots = 0;
		m_iTotalDamage = 0;
		m_iDominations = 0;
		m_iRevenges = 0;
		m_flSessionStart = I::EngineClient->Time();
	}

	float GetKDR() const
	{
		return m_iDeaths > 0 ? float(m_iKills) / float(m_iDeaths) : float(m_iKills);
	}
};

class CExtras
{
private:

	float m_flLastKillSayTime = 0.f;
	std::vector<std::string> m_vKillSayMessages = {};
	std::string GetRandomKillMessage();


	std::vector<KillEffect_t> m_vKillEffects = {};
	int m_iKillCount = 0;
	float m_flScreenFlashAlpha = 0.f;


	std::deque<DamageEntry_t> m_vDamageLog = {};


	float m_flLastSpamTime = 0.f;


	std::deque<float> m_vSpeedHistory = {};
	static constexpr int SPEED_HISTORY_SIZE = 60;


	void SendChatMessage(const std::string& sMessage, bool bTeam);
	std::string ParseKillMessage(const std::string& sMessage, const char* sVictim);

public:
	SessionStats_t m_tStats = {};

	void Event(IGameEvent* pEvent, uint32_t uHash, CTFPlayer* pLocal);
	void Run(CTFPlayer* pLocal, CUserCmd* pCmd);
	void Draw(CTFPlayer* pLocal);
	void Draw3D(CTFPlayer* pLocal);
	void Reset();
	void LoadKillSayMessages();


	void DrawSpeedometer(CTFPlayer* pLocal);
	void DrawDamageLog();
	void DrawSessionStats();
	void DrawCustomCrosshair(CTFPlayer* pLocal);
	void DrawScreenFlash();
};

ADD_FEATURE(CExtras, Extras);
