#pragma once
#include "../../SDK/SDK.h"
#include <filesystem>

class CMisc
{
private:
	void AutoJump(CTFPlayer* pLocal, CUserCmd* pCmd);
	void AutoJumpbug(CTFPlayer* pLocal, CUserCmd* pCmd);
	void AutoStrafe(CTFPlayer* pLocal, CUserCmd* pCmd);
	void MovementLock(CTFPlayer* pLocal, CUserCmd* pCmd);
	void BreakJump(CTFPlayer* pLocal, CUserCmd* pCmd);
	void AntiAFK(CTFPlayer* pLocal, CUserCmd* pCmd);
	void InstantRespawnMVM(CTFPlayer* pLocal);
	void ExecBuyBot(CTFPlayer* pLocal);
	void ResetBuyBot();
	void NoisemakerSpam(CTFPlayer* pLocal);
	void BreakShootSound(CTFPlayer* pLocal, CUserCmd* pCmd);


	void CheatsBypass();
	void WeaponSway();
	void ChatSpam(CTFPlayer* pLocal);

	void TauntKartControl(CTFPlayer* pLocal, CUserCmd* pCmd);
	void FastMovement(CTFPlayer* pLocal, CUserCmd* pCmd);

	void AutoPeek(CTFPlayer* pLocal, CUserCmd* pCmd, bool bPost = false);
	void EdgeJump(CTFPlayer* pLocal, CUserCmd* pCmd, bool bPost = false);

	bool m_bPeekPlaced = false;
	Vec3 m_vPeekReturnPos = {};


	void TryAutoDisguise(CTFPlayer* pLocal);
	void DisguiseAsConfiguredClass(CTFPlayer* pLocal);
	bool IsSpyWithKnife(CTFPlayer* pLocal);
	bool IsDisguised(CTFPlayer* pLocal);


	void ProcessAutoTaunt(CTFPlayer* pLocal);
	bool m_bPendingTaunt = false;
	float m_flAutoTauntTime = 0.f;


	void VoiceSpam(CTFPlayer* pLocal);
	Timer m_tVoiceSpamTimer;


	void NullMovement(CTFPlayer* pLocal, CUserCmd* pCmd);
	void EdgeBugAssist(CTFPlayer* pLocal, CUserCmd* pCmd);
	void PixelSurf(CTFPlayer* pLocal, CUserCmd* pCmd);
	bool m_bEdgeBugDetected = false;
	float m_flEdgeBugTime = 0.f;


	void ClanTagChanger();
	void SetClanTag(const std::string& sTag);
	Timer m_tClanTagTimer;
	bool m_bClanTagWasEnabled = false;



	std::vector<std::string> m_vChatSpamLines;
	Timer m_tChatSpamTimer;
	int m_iCurrentChatSpamIndex = 0;

	int m_iBuybotStep = 1;
	float m_flBuybotClock = 0.0f;

public:
	void RunPre(CTFPlayer* pLocal, CUserCmd* pCmd);
	void RunPost(CTFPlayer* pLocal, CUserCmd* pCmd, bool pSendPacket);

	void Event(IGameEvent* pEvent, uint32_t uNameHash);
	int AntiBackstab(CTFPlayer* pLocal, CUserCmd* pCmd, bool bSendPacket);

	void PingReducer();
	void UnlockAchievements();
	void LockAchievements();

	int m_iWishCmdrate = -1;
	int m_iWishUpdaterate = -1;
};

ADD_FEATURE(CMisc, Misc);