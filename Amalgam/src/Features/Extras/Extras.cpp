#include "Extras.h"
#include "../Players/PlayerUtils.h"
#include <fstream>
#include <random>
#include <filesystem>
#include <shlobj.h>

static std::string GetSentraDir()
{
	char path[MAX_PATH];
	if (SUCCEEDED(SHGetFolderPathA(NULL, CSIDL_PERSONAL, NULL, 0, path)))
		return std::string(path) + "\\Sentra";
	return ".";
}

void CExtras::LoadKillSayMessages()
{
	m_vKillSayMessages.clear();

	std::string filePath = GetSentraDir() + "\\" + Vars::Misc::KillSay::FilePath.Value;

	std::ifstream file(filePath);
	if (!file.is_open())
		return;

	std::string line;
	while (std::getline(file, line) && m_vKillSayMessages.size() < 25)
	{

		if (line.empty() || line[0] == '#' || line[0] == '/')
			continue;


		size_t start = line.find_first_not_of(" \t");
		size_t end = line.find_last_not_of(" \t");
		if (start != std::string::npos && end != std::string::npos)
			m_vKillSayMessages.push_back(line.substr(start, end - start + 1));
	}
}

std::string CExtras::GetRandomKillMessage()
{
	static std::random_device rd;
	static std::mt19937 gen(rd());


	if (Vars::Misc::KillSay::UseFileMessages.Value && !m_vKillSayMessages.empty())
	{
		std::uniform_int_distribution<> dist(0, (int)m_vKillSayMessages.size() - 1);
		return m_vKillSayMessages[dist(gen)];
	}


	std::vector<std::string> messages;
	if (!Vars::Misc::KillSay::RandomList1.Value.empty())
		messages.push_back(Vars::Misc::KillSay::RandomList1.Value);
	if (!Vars::Misc::KillSay::RandomList2.Value.empty())
		messages.push_back(Vars::Misc::KillSay::RandomList2.Value);
	if (!Vars::Misc::KillSay::RandomList3.Value.empty())
		messages.push_back(Vars::Misc::KillSay::RandomList3.Value);
	if (!Vars::Misc::KillSay::RandomList4.Value.empty())
		messages.push_back(Vars::Misc::KillSay::RandomList4.Value);
	if (!Vars::Misc::KillSay::RandomList5.Value.empty())
		messages.push_back(Vars::Misc::KillSay::RandomList5.Value);

	if (messages.empty())
		return Vars::Misc::KillSay::Message.Value;

	std::uniform_int_distribution<> dist(0, (int)messages.size() - 1);
	return messages[dist(gen)];
}

void CExtras::Reset()
{
	m_vKillEffects.clear();
	m_vDamageLog.clear();
	m_vSpeedHistory.clear();
	m_iKillCount = 0;
	m_flScreenFlashAlpha = 0.f;
	m_tStats.Reset();
}

void CExtras::SendChatMessage(const std::string& sMessage, bool bTeam)
{
	if (sMessage.empty())
		return;

	std::string sCmd = bTeam ? "say_team " : "say ";
	sCmd += sMessage;
	I::EngineClient->ClientCmd_Unrestricted(sCmd.c_str());
}

std::string CExtras::ParseKillMessage(const std::string& sMessage, const char* sVictim)
{
	std::string sResult = sMessage;


	size_t pos = sResult.find("{victim}");
	while (pos != std::string::npos)
	{
		sResult.replace(pos, 8, sVictim);
		pos = sResult.find("{victim}", pos + strlen(sVictim));
	}


	pos = sResult.find("{kills}");
	while (pos != std::string::npos)
	{
		sResult.replace(pos, 7, std::to_string(m_tStats.m_iKills));
		pos = sResult.find("{kills}");
	}


	pos = sResult.find("{kdr}");
	while (pos != std::string::npos)
	{
		sResult.replace(pos, 5, std::format("{:.2f}", m_tStats.GetKDR()));
		pos = sResult.find("{kdr}");
	}

	return sResult;
}

void CExtras::Event(IGameEvent* pEvent, uint32_t uHash, CTFPlayer* pLocal)
{
	if (!pLocal)
		return;

	int iLocalIndex = I::EngineClient->GetLocalPlayer();
	auto pResource = H::Entities.GetResource();

	switch (uHash)
	{
	case FNV1A::Hash32Const("player_death"):
	{
		int iAttacker = I::EngineClient->GetPlayerForUserID(pEvent->GetInt("attacker"));
		int iVictim = I::EngineClient->GetPlayerForUserID(pEvent->GetInt("userid"));
		bool bHeadshot = pEvent->GetInt("customkill") == TF_DMG_CUSTOM_HEADSHOT ||
						 pEvent->GetInt("customkill") == TF_DMG_CUSTOM_HEADSHOT_DECAPITATION;
		bool bDomination = pEvent->GetInt("death_flags") & TF_DEATH_DOMINATION;
		bool bRevenge = pEvent->GetInt("death_flags") & TF_DEATH_REVENGE;


		if (iAttacker == iLocalIndex && iVictim != iLocalIndex)
		{
			m_tStats.m_iKills++;
			m_iKillCount++;
			if (bHeadshot)
				m_tStats.m_iHeadshots++;
			if (bDomination)
				m_tStats.m_iDominations++;
			if (bRevenge)
				m_tStats.m_iRevenges++;

			const char* sVictimName = pResource ? pResource->GetName(iVictim) : "Unknown";


			if (Vars::Misc::KillSay::Enabled.Value)
			{
				float flTime = I::EngineClient->Time();
				if (flTime - m_flLastKillSayTime >= Vars::Misc::KillSay::Delay.Value)
				{
					std::string sMessage;


					if (bRevenge && Vars::Misc::KillSay::OnRevenge.Value)
						sMessage = Vars::Misc::KillSay::RevengeMessage.Value;
					else if (bDomination && Vars::Misc::KillSay::OnDomination.Value)
						sMessage = Vars::Misc::KillSay::DominationMessage.Value;
					else if (bHeadshot && Vars::Misc::KillSay::OnHeadshot.Value)
						sMessage = Vars::Misc::KillSay::HeadshotMessage.Value;
					else if (Vars::Misc::KillSay::RandomMessages.Value || Vars::Misc::KillSay::UseFileMessages.Value)
						sMessage = GetRandomKillMessage();
					else
						sMessage = Vars::Misc::KillSay::Message.Value;

					if (!sMessage.empty())
					{
						sMessage = ParseKillMessage(sMessage, sVictimName);
						SendChatMessage(sMessage, Vars::Misc::KillSay::TeamChat.Value);
						m_flLastKillSayTime = flTime;
					}
				}
			}


			if (Vars::KillEffects::Enabled.Value)
			{
				auto pVictim = I::ClientEntityList->GetClientEntity(iVictim);
				if (pVictim)
				{
					KillEffect_t tEffect = {};
					tEffect.m_vPosition = pVictim->GetAbsOrigin();
					tEffect.m_flStartTime = I::EngineClient->Time();
					tEffect.m_flDuration = Vars::KillEffects::Duration.Value;
					tEffect.m_bHeadshot = bHeadshot;
					tEffect.m_iKillCount = m_iKillCount;
					tEffect.m_tColor1 = bHeadshot && Vars::KillEffects::OnHeadshot.Value
						? Vars::KillEffects::HeadshotColor.Value
						: Vars::KillEffects::Color1.Value;
					tEffect.m_tColor2 = Vars::KillEffects::Color2.Value;
					m_vKillEffects.push_back(tEffect);


					if (Vars::KillEffects::Type.Value & Vars::KillEffects::TypeEnum::Flash)
						m_flScreenFlashAlpha = float(Vars::KillEffects::FlashIntensity.Value);
				}
			}

		}


		if (iVictim == iLocalIndex)
		{
			m_tStats.m_iDeaths++;
			m_iKillCount = 0;
		}
		break;
	}
	case FNV1A::Hash32Const("player_hurt"):
	{
		int iAttacker = I::EngineClient->GetPlayerForUserID(pEvent->GetInt("attacker"));
		int iVictim = I::EngineClient->GetPlayerForUserID(pEvent->GetInt("userid"));
		int iDamage = pEvent->GetInt("damageamount");
		bool bCrit = pEvent->GetBool("crit");


		if (iAttacker == iLocalIndex && iVictim != iLocalIndex)
		{
			m_tStats.m_iTotalDamage += iDamage;

			if (Vars::HUD::DamageLog::Enabled.Value && Vars::HUD::DamageLog::ShowDealt.Value)
			{
				const char* sName = pResource ? pResource->GetName(iVictim) : "Unknown";
				m_vDamageLog.push_front({ sName, iDamage, true, bCrit, I::EngineClient->Time() });

				while (m_vDamageLog.size() > size_t(Vars::HUD::DamageLog::MaxEntries.Value))
					m_vDamageLog.pop_back();
			}
		}


		if (iVictim == iLocalIndex && iAttacker != iLocalIndex)
		{
			if (Vars::HUD::DamageLog::Enabled.Value && Vars::HUD::DamageLog::ShowReceived.Value)
			{
				const char* sName = pResource ? pResource->GetName(iAttacker) : "Unknown";
				m_vDamageLog.push_front({ sName, iDamage, false, bCrit, I::EngineClient->Time() });

				while (m_vDamageLog.size() > size_t(Vars::HUD::DamageLog::MaxEntries.Value))
					m_vDamageLog.pop_back();
			}
		}
		break;
	}
	case FNV1A::Hash32Const("teamplay_round_start"):
	{
		m_iKillCount = 0;
		break;
	}
	case FNV1A::Hash32Const("game_newmap"):
	{
		Reset();
		break;
	}
	}
}

void CExtras::Run(CTFPlayer* pLocal, CUserCmd* pCmd)
{

	if (Vars::Misc::Chat::ChatSpam.Value && !Vars::Misc::Chat::ChatSpamMessage.Value.empty())
	{
		float flTime = I::EngineClient->Time();
		if (flTime - m_flLastSpamTime >= Vars::Misc::Chat::ChatSpamDelay.Value)
		{
			SendChatMessage(Vars::Misc::Chat::ChatSpamMessage.Value, Vars::Misc::Chat::ChatSpamTeam.Value);
			m_flLastSpamTime = flTime;
		}
	}


	if (Vars::HUD::Speedometer::Enabled.Value && pLocal->IsAlive())
	{
		Vec3 vVel = pLocal->m_vecVelocity();
		float flSpeed = Vars::HUD::Speedometer::ShowVertical.Value ? vVel.Length() : vVel.Length2D();

		m_vSpeedHistory.push_back(flSpeed);
		while (m_vSpeedHistory.size() > SPEED_HISTORY_SIZE)
			m_vSpeedHistory.pop_front();
	}
}

void CExtras::Draw(CTFPlayer* pLocal)
{
	if (SDK::CleanScreenshot())
		return;

	DrawScreenFlash();
	DrawSpeedometer(pLocal);
	DrawDamageLog();
	DrawSessionStats();
	DrawCustomCrosshair(pLocal);
}

void CExtras::Draw3D(CTFPlayer* pLocal)
{
	if (SDK::CleanScreenshot() || !Vars::KillEffects::Enabled.Value)
		return;

	float flTime = I::EngineClient->Time();


	m_vKillEffects.erase(
		std::remove_if(m_vKillEffects.begin(), m_vKillEffects.end(),
			[flTime](const KillEffect_t& e) { return flTime - e.m_flStartTime > e.m_flDuration; }),
		m_vKillEffects.end()
	);

	for (auto& tEffect : m_vKillEffects)
	{
		float flElapsed = flTime - tEffect.m_flStartTime;
		float flProgress = flElapsed / tEffect.m_flDuration;
		float flAlpha = 1.f - flProgress;

		Color_t tColor = Vars::KillEffects::Gradient.Value
			? tEffect.m_tColor1.Lerp(tEffect.m_tColor2, flProgress)
			: tEffect.m_tColor1;
		tColor.a = byte(255 * flAlpha);


		if (Vars::KillEffects::Type.Value & Vars::KillEffects::TypeEnum::Beam)
		{
			Vec3 vTop = tEffect.m_vPosition + Vec3(0, 0, 2000.f * (1.f - flProgress * 0.5f));
			H::Draw.RenderLine(tEffect.m_vPosition, vTop, tColor, false);
		}


		if (Vars::KillEffects::Type.Value & Vars::KillEffects::TypeEnum::Ring)
		{
			float flRadius = Vars::KillEffects::RingExpand.Value
				? Vars::KillEffects::RingRadius.Value * (1.f + flProgress)
				: Vars::KillEffects::RingRadius.Value;

			H::Draw.RenderWireframeSphere(tEffect.m_vPosition, flRadius, 16, 8, tColor, false);
		}


		if (Vars::KillEffects::ShowKillCount.Value && flElapsed < Vars::KillEffects::KillCountFade.Value)
		{
			Vec3 vScreen;
			Vec3 vTextPos = tEffect.m_vPosition + Vec3(0, 0, 50.f + flElapsed * 30.f);
			if (SDK::W2S(vTextPos, vScreen))
			{
				float flTextAlpha = 1.f - (flElapsed / Vars::KillEffects::KillCountFade.Value);
				Color_t tTextColor = tColor;
				tTextColor.a = byte(255 * flTextAlpha);
				H::Draw.StringOutlined(H::Fonts.GetFont(FONT_ESP), int(vScreen.x), int(vScreen.y),
					tTextColor, { 0, 0, 0, tTextColor.a }, ALIGN_CENTER,
					std::format("#{}", tEffect.m_iKillCount).c_str());
			}
		}
	}
}

void CExtras::DrawScreenFlash()
{
	if (m_flScreenFlashAlpha <= 0.f)
		return;

	Color_t tColor = Vars::KillEffects::Color1.Value;
	tColor.a = byte(m_flScreenFlashAlpha);

	H::Draw.FillRect(0, 0, H::Draw.m_nScreenW, H::Draw.m_nScreenH, tColor);

	m_flScreenFlashAlpha -= I::GlobalVars->frametime * 500.f;
	if (m_flScreenFlashAlpha < 0.f)
		m_flScreenFlashAlpha = 0.f;
}

void CExtras::DrawSpeedometer(CTFPlayer* pLocal)
{
	if (!Vars::HUD::Speedometer::Enabled.Value || !pLocal || !pLocal->IsAlive())
		return;

	int x = Vars::HUD::Speedometer::Position.Value.x;
	int y = Vars::HUD::Speedometer::Position.Value.y;

	Vec3 vVel = pLocal->m_vecVelocity();
	float flSpeed = Vars::HUD::Speedometer::ShowVertical.Value ? vVel.Length() : vVel.Length2D();

	Color_t tColor = Vars::Menu::Theme::Active.Value;
	if (Vars::HUD::Speedometer::ColorBySpeed.Value)
	{
		float flMaxSpeed = SDK::MaxSpeed(pLocal) * 2.f;
		float flRatio = std::clamp(flSpeed / flMaxSpeed, 0.f, 1.f);
		tColor = Vars::Colors::IndicatorBad.Value.Lerp(Vars::Colors::IndicatorGood.Value, flRatio);
	}

	switch (Vars::HUD::Speedometer::Style.Value)
	{
	case Vars::HUD::Speedometer::StyleEnum::Text:
	{
		H::Draw.StringOutlined(H::Fonts.GetFont(FONT_ESP), x, y, tColor, { 0, 0, 0, 255 }, ALIGN_CENTER,
			std::format("{:.0f} u/s", flSpeed).c_str());
		break;
	}
	case Vars::HUD::Speedometer::StyleEnum::Bar:
	{
		float flMaxSpeed = SDK::MaxSpeed(pLocal) * 2.f;
		float flRatio = std::clamp(flSpeed / flMaxSpeed, 0.f, 1.f);

		int iWidth = 200, iHeight = 16;
		H::Draw.FillRectOutline(x - iWidth / 2, y, iWidth, iHeight, { 30, 30, 30, 200 }, { 0, 0, 0, 255 });
		H::Draw.FillRect(x - iWidth / 2 + 1, y + 1, int((iWidth - 2) * flRatio), iHeight - 2, tColor);
		H::Draw.StringOutlined(H::Fonts.GetFont(FONT_ESP), x, y + iHeight / 2 - 6, { 255, 255, 255, 255 }, { 0, 0, 0, 255 }, ALIGN_CENTER,
			std::format("{:.0f}", flSpeed).c_str());
		break;
	}
	case Vars::HUD::Speedometer::StyleEnum::Graph:
	{
		if (m_vSpeedHistory.empty())
			break;

		int iWidth = 200, iHeight = 60;
		H::Draw.FillRectOutline(x - iWidth / 2, y, iWidth, iHeight, { 30, 30, 30, 150 }, { 0, 0, 0, 255 });

		float flMax = *std::max_element(m_vSpeedHistory.begin(), m_vSpeedHistory.end());
		if (flMax < 100.f) flMax = 100.f;

		int iPrevX = 0, iPrevY = 0;
		for (size_t i = 0; i < m_vSpeedHistory.size(); i++)
		{
			int iX = x - iWidth / 2 + int(i * (iWidth - 2) / SPEED_HISTORY_SIZE) + 1;
			int iY = y + iHeight - 2 - int((m_vSpeedHistory[i] / flMax) * (iHeight - 4));

			if (i > 0)
				H::Draw.Line(iPrevX, iPrevY, iX, iY, tColor);

			iPrevX = iX;
			iPrevY = iY;
		}

		H::Draw.StringOutlined(H::Fonts.GetFont(FONT_ESP), x, y - 14, tColor, { 0, 0, 0, 255 }, ALIGN_CENTER,
			std::format("{:.0f} u/s", flSpeed).c_str());
		break;
	}
	}
}

void CExtras::DrawDamageLog()
{
	if (!Vars::HUD::DamageLog::Enabled.Value || m_vDamageLog.empty())
		return;

	int x = Vars::HUD::DamageLog::Position.Value.x;
	int y = Vars::HUD::DamageLog::Position.Value.y;

	float flTime = I::EngineClient->Time();
	float flFadeTime = Vars::HUD::DamageLog::FadeTime.Value;

	int iOffset = 0;
	for (auto it = m_vDamageLog.begin(); it != m_vDamageLog.end();)
	{
		float flAge = flTime - it->m_flTime;
		if (flAge > flFadeTime)
		{
			it = m_vDamageLog.erase(it);
			continue;
		}

		float flAlpha = 1.f - (flAge / flFadeTime);
		Color_t tColor = it->m_bDealt
			? Color_t(100, 255, 100, byte(255 * flAlpha))
			: Color_t(255, 100, 100, byte(255 * flAlpha));

		std::string sText = std::format("{}{} {} ({}{})",
			it->m_bDealt ? "+" : "-",
			it->m_iDamage,
			it->m_bDealt ? "to" : "from",
			it->m_sName,
			it->m_bCrit ? ", CRIT" : "");

		H::Draw.StringOutlined(H::Fonts.GetFont(FONT_ESP), x, y + iOffset, tColor, { 0, 0, 0, tColor.a }, ALIGN_LEFT, sText.c_str());

		iOffset += 14;
		++it;
	}
}

void CExtras::DrawSessionStats()
{
	if (!Vars::HUD::SessionStats::Enabled.Value)
		return;

	int x = Vars::HUD::SessionStats::Position.Value.x;
	int y = Vars::HUD::SessionStats::Position.Value.y;

	Color_t tColor = Vars::Menu::Theme::Active.Value;
	Color_t tBg = { 0, 0, 0, 255 };

	int iOffset = 0;
	H::Draw.StringOutlined(H::Fonts.GetFont(FONT_ESP), x, y + iOffset, Vars::Menu::Theme::Accent.Value, tBg, ALIGN_LEFT, "Session Stats");
	iOffset += 16;

	if (Vars::HUD::SessionStats::ShowKills.Value)
	{
		H::Draw.StringOutlined(H::Fonts.GetFont(FONT_ESP), x, y + iOffset, tColor, tBg, ALIGN_LEFT,
			std::format("Kills: {}", m_tStats.m_iKills).c_str());
		iOffset += 14;
	}

	if (Vars::HUD::SessionStats::ShowDeaths.Value)
	{
		H::Draw.StringOutlined(H::Fonts.GetFont(FONT_ESP), x, y + iOffset, tColor, tBg, ALIGN_LEFT,
			std::format("Deaths: {}", m_tStats.m_iDeaths).c_str());
		iOffset += 14;
	}

	if (Vars::HUD::SessionStats::ShowKDR.Value)
	{
		H::Draw.StringOutlined(H::Fonts.GetFont(FONT_ESP), x, y + iOffset, tColor, tBg, ALIGN_LEFT,
			std::format("KDR: {:.2f}", m_tStats.GetKDR()).c_str());
		iOffset += 14;
	}

	if (Vars::HUD::SessionStats::ShowDamage.Value)
	{
		H::Draw.StringOutlined(H::Fonts.GetFont(FONT_ESP), x, y + iOffset, tColor, tBg, ALIGN_LEFT,
			std::format("Damage: {}", m_tStats.m_iTotalDamage).c_str());
		iOffset += 14;
	}

	if (Vars::HUD::SessionStats::ShowHeadshots.Value)
	{
		H::Draw.StringOutlined(H::Fonts.GetFont(FONT_ESP), x, y + iOffset, tColor, tBg, ALIGN_LEFT,
			std::format("Headshots: {}", m_tStats.m_iHeadshots).c_str());
		iOffset += 14;
	}
}

void CExtras::DrawCustomCrosshair(CTFPlayer* pLocal)
{
	if (!Vars::HUD::Crosshair::Enabled.Value)
		return;

	int x = H::Draw.m_nScreenW / 2;
	int y = H::Draw.m_nScreenH / 2;
	int iSize = Vars::HUD::Crosshair::Size.Value;
	int iGap = Vars::HUD::Crosshair::Gap.Value;
	int iThickness = Vars::HUD::Crosshair::Thickness.Value;
	Color_t tColor = Vars::HUD::Crosshair::Color.Value;
	Color_t tOutline = Vars::HUD::Crosshair::OutlineColor.Value;
	bool bOutline = Vars::HUD::Crosshair::Outline.Value;


	if (Vars::HUD::Crosshair::Dynamic.Value && pLocal && pLocal->IsAlive())
	{
		float flSpeed = pLocal->m_vecVelocity().Length2D();
		float flMaxSpeed = SDK::MaxSpeed(pLocal);
		float flDynamicGap = iGap + int((flSpeed / flMaxSpeed) * Vars::HUD::Crosshair::DynamicScale.Value);
		iGap = int(flDynamicGap);
	}

	auto DrawLine = [&](int x1, int y1, int x2, int y2)
	{
		if (bOutline)
		{
			H::Draw.FillRect(x1 - 1, y1 - 1, x2 - x1 + 2, y2 - y1 + 2, tOutline);
		}
		H::Draw.FillRect(x1, y1, x2 - x1, y2 - y1, tColor);
	};

	switch (Vars::HUD::Crosshair::Style.Value)
	{
	case Vars::HUD::Crosshair::StyleEnum::Cross:
	{

		DrawLine(x - iThickness / 2, y - iGap - iSize, x + iThickness / 2 + iThickness % 2, y - iGap);

		DrawLine(x - iThickness / 2, y + iGap, x + iThickness / 2 + iThickness % 2, y + iGap + iSize);

		DrawLine(x - iGap - iSize, y - iThickness / 2, x - iGap, y + iThickness / 2 + iThickness % 2);

		DrawLine(x + iGap, y - iThickness / 2, x + iGap + iSize, y + iThickness / 2 + iThickness % 2);
		break;
	}
	case Vars::HUD::Crosshair::StyleEnum::Circle:
	{
		if (bOutline)
			H::Draw.LineCircle(x, y, float(iSize + 1), 32, tOutline);
		H::Draw.LineCircle(x, y, float(iSize), 32, tColor);
		break;
	}
	case Vars::HUD::Crosshair::StyleEnum::Dot:
	{
		if (bOutline)
			H::Draw.FillRectOutline(x - iThickness, y - iThickness, iThickness * 2, iThickness * 2, tColor, tOutline);
		else
			H::Draw.FillRect(x - iThickness, y - iThickness, iThickness * 2, iThickness * 2, tColor);
		break;
	}
	case Vars::HUD::Crosshair::StyleEnum::TShape:
	{

		DrawLine(x - iThickness / 2, y - iGap - iSize, x + iThickness / 2 + iThickness % 2, y - iGap);

		DrawLine(x - iGap - iSize, y - iThickness / 2, x - iGap, y + iThickness / 2 + iThickness % 2);

		DrawLine(x + iGap, y - iThickness / 2, x + iGap + iSize, y + iThickness / 2 + iThickness % 2);
		break;
	}
	case Vars::HUD::Crosshair::StyleEnum::Square:
	{
		if (bOutline)
			H::Draw.LineRectOutline(x - iSize, y - iSize, iSize * 2, iSize * 2, tColor, tOutline);
		else
			H::Draw.LineRect(x - iSize, y - iSize, iSize * 2, iSize * 2, tColor);
		break;
	}
	case Vars::HUD::Crosshair::StyleEnum::Image:
	{

		static int iCrosshairTexture = 0;
		static std::string sLoadedPath;

		const auto& sPath = Vars::HUD::Crosshair::ImagePath.Value;
		if (sPath.empty())
		{

			H::Draw.FillRect(x - 2, y - 2, 4, 4, tColor);
			break;
		}


		if (sLoadedPath != sPath || iCrosshairTexture == 0)
		{

			int iNewTexture = I::MatSystemSurface->CreateNewTextureID(true);
			if (iNewTexture > 0)
			{

				if (sPath.find(".vtf") != std::string::npos || sPath.find(".vmt") != std::string::npos)
				{

					iCrosshairTexture = iNewTexture;
				}
				else
				{

					iCrosshairTexture = iNewTexture;
				}
				sLoadedPath = sPath;
			}
		}


		float flScale = Vars::HUD::Crosshair::ImageScale.Value;
		int iImgSize = int(iSize * flScale * 2);
		int iAlpha = Vars::HUD::Crosshair::ImageOpacity.Value;


		Color_t tImgColor = Vars::HUD::Crosshair::ImageTint.Value ? tColor : Color_t(255, 255, 255, iAlpha);
		tImgColor.a = iAlpha;


		H::Draw.FillRect(x - iImgSize / 2, y - 1, iImgSize, 2, tImgColor);
		H::Draw.FillRect(x - 1, y - iImgSize / 2, 2, iImgSize, tImgColor);

		H::Draw.FillRect(x - iImgSize / 2, y - iImgSize / 2, 3, 3, tImgColor);
		H::Draw.FillRect(x + iImgSize / 2 - 3, y - iImgSize / 2, 3, 3, tImgColor);
		H::Draw.FillRect(x - iImgSize / 2, y + iImgSize / 2 - 3, 3, 3, tImgColor);
		H::Draw.FillRect(x + iImgSize / 2 - 3, y + iImgSize / 2 - 3, 3, 3, tImgColor);
		break;
	}
	}
}
