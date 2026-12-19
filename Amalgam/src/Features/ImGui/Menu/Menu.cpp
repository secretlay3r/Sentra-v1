#include "Menu.h"
#include <filesystem>
#include <functional>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cmath>
#include <deque>
#include <boost/property_tree/json_parser.hpp>
#include "Components.h"
#include "../../Configs/Configs.h"
#include "../../Binds/Binds.h"
#include "../../Visuals/Groups/Groups.h"
#include "../../Players/PlayerUtils.h"
#include "../../Spectate/Spectate.h"
#include "../../Resolver/Resolver.h"
#include "../../Visuals/Visuals.h"
#include "../../Misc/Misc.h"
#include "../../Output/Output.h"
#include "../../PacketManip/AntiAim/AntiAim.h"
#include "../../NoSpread/NoSpreadHitscan/NoSpreadHitscan.h"
#include "../../Backtrack/Backtrack.h"
#include "../../Misc/SkinBox/SkinBox.h"
#include "../../../SDK/BSP/bspfile.h"
#include "../../Extras/Extras.h"

static void DrawFramedPanel(ImDrawList* drawList, const ImVec2& pos, const ImVec2& size)
{
	using namespace ImGui;

	const ImVec2 max = pos + size;


	const ImVec4 accent      = F::Render.Accent.Value;
	const ImVec4 bgMain      = F::Render.Background1.Value;
	const ImVec4 bgContrast  = F::Render.Background0.Value;
	const ImVec4 borderColor = F::Render.Background2.Value;

	ImDrawList* bgList = GetBackgroundDrawList();


	const ImU32 colShadow = GetColorU32(ImVec4(0.f, 0.f, 0.f, 0.55f));
	bgList->AddRect(pos - ImVec2(2, 2), max + ImVec2(2, 2), colShadow, 4.f, 0, 2.f);


	const ImU32 colBgMain     = GetColorU32(bgMain);
	const ImU32 colBgContrast = GetColorU32(bgContrast);
	const ImU32 colBorder     = GetColorU32(borderColor);
	const ImU32 colAccent     = GetColorU32(accent);
	const ImU32 colAccentSoft = GetColorU32(ImVec4(accent.x, accent.y, accent.z, accent.w * 0.4f));


	drawList->AddRectFilled(pos, max, colBgContrast, 4.f);


	const ImVec2 innerMin = pos + ImVec2(1, 1);
	const ImVec2 innerMax = max - ImVec2(1, 1);
	drawList->AddRectFilled(innerMin, innerMax, colBgMain, 4.f);


	const float x0 = innerMin.x + 1.f;
	const float x1 = innerMax.x - 1.f;
	const float yTop1 = innerMin.y + 1.f;
	const float yTop2 = innerMin.y + 2.f;
	drawList->AddLine(ImVec2(x0, yTop1), ImVec2(x1, yTop1), colAccent, 1.f);
	drawList->AddLine(ImVec2(x0, yTop2), ImVec2(x1, yTop2), colAccentSoft, 1.f);


	drawList->AddRect(pos, max, colBorder, 4.f, 0, 1.0f);
}

static void DrawTopGradientBar(ImDrawList* , const ImVec2& , float )
{

}

static void DrawTabWaveOverlay(ImDrawList* drawList, const ImVec2& min, const ImVec2& max, float progress, bool leftToRight)
{
	progress = ImClamp(progress, 0.0f, 1.0f);
	if (progress <= 0.0f)
		return;

	const int   segments = 64;
	const float width = max.x - min.x;
	const float segW = width / segments;

	ImVec4 accent = F::Render.Accent.Value;
	accent.w = 0.20f;

	for (int i = 0; i < segments; ++i)
	{
		float offset = (float)i / (float)segments;
		float wave = leftToRight ? (progress * 1.4f - offset) : (progress * 1.4f - (1.0f - offset));
		if (wave <= 0.0f)
			continue;


		wave = ImClamp(wave, 0.0f, 1.0f);
		float eased = wave * wave * (3.0f - 2.0f * wave);

		ImVec4 col = accent;
		col.w *= eased;
		ImU32 colU32 = ImGui::GetColorU32(col);

		float x0 = min.x + segW * i;
		float x1 = min.x + segW * (i + 1);

		drawList->AddRectFilled(ImVec2(x0, min.y), ImVec2(x1, max.y), colU32);
	}
}

static float DrawSidebarHeader(const ImVec2& drawPos, float sideWidth, int& currentBind)
{
	using namespace ImGui;

	float      flOffset = 0.f;
	ImDrawList* drawList = GetWindowDrawList();

	Bind_t bind;
	if (!F::Binds.GetBind(currentBind, &bind))
		currentBind = DEFAULT_BIND;

	if (currentBind != DEFAULT_BIND)
	{
		flOffset = H::Draw.Scale(60);
		drawList->AddRectFilled(
			{ drawPos.x, drawPos.y + H::Draw.Scale(59) },
			{ drawPos.x + H::Draw.Scale(sideWidth - 1), drawPos.y + H::Draw.Scale(60) },
			F::Render.Background2
		);

		SetCursorPos({ H::Draw.Scale(12), H::Draw.Scale(11) });
		FText("Editing bind", 0, F::Render.FontRegular);

		SetCursorPos({ H::Draw.Scale(12), H::Draw.Scale(35) });
		PushStyleColor(ImGuiCol_Text, F::Render.Accent.Value);
		FText(TruncateText(bind.m_sName, H::Draw.Scale(sideWidth - 28)).c_str(), 0, F::Render.FontRegular);
		PopStyleColor();

		SetCursorPos({ H::Draw.Scale(sideWidth - 31), H::Draw.Scale(6) });
		if (IconButton(ICON_MD_CANCEL))
			currentBind = DEFAULT_BIND;
	}
	else if (!Vars::Menu::CheatTitle.Value.empty())
	{

		bool bShowBSP = BSP::g_BSP.IsLoaded() || !BSP::g_BSP.GetMapName().empty();
		flOffset = H::Draw.Scale(bShowBSP ? 52 : 36);
		drawList->AddRectFilled(
			{ drawPos.x, drawPos.y + H::Draw.Scale(bShowBSP ? 51 : 35) },
			{ drawPos.x + H::Draw.Scale(sideWidth - 1), drawPos.y + H::Draw.Scale(bShowBSP ? 52 : 36) },
			F::Render.Background2
		);

		SetCursorPos({ H::Draw.Scale(12), H::Draw.Scale(11) });
		PushStyleColor(ImGuiCol_Text, F::Render.Accent.Value);
		FText(
			TruncateText(Vars::Menu::CheatTitle.Value, H::Draw.Scale(sideWidth - 28), F::Render.FontBold).c_str(),
			0, F::Render.FontBold
		);
		PopStyleColor();


		if (bShowBSP)
		{
			SetCursorPos({ H::Draw.Scale(12), H::Draw.Scale(30) });
			ImVec4 bspColor = BSP::g_BSP.IsLoaded()
				? ImVec4(0.4f, 1.0f, 0.4f, 1.0f)
				: ImVec4(1.0f, 0.4f, 0.4f, 1.0f);
			PushStyleColor(ImGuiCol_Text, bspColor);
			FText(
				TruncateText(BSP::g_BSP.GetStatusString(), H::Draw.Scale(sideWidth - 28), F::Render.FontSmall).c_str(),
				0, F::Render.FontSmall
			);
			PopStyleColor();
		}
	}

	return flOffset;
}

static Color_t HSVToRGB(float h, float s, float v, int a = 255)
{

	float r, g, b;

	int   i = int(h * 6.0f);
	float f = h * 6.0f - i;
	float p = v * (1.0f - s);
	float q = v * (1.0f - f * s);
	float t = v * (1.0f - (1.0f - f) * s);

	switch (i & 6)
	{
	case 0: r = v; g = t; b = p; break;
	case 1: r = q; g = v; b = p; break;
	case 2: r = p; g = v; b = t; break;
	case 3: r = p; g = q; b = v; break;
	case 4: r = t; g = p; b = v; break;
	default:
		r = v; g = p; b = q; break;
	}

	return Color_t(
		int(r * 255.0f + 0.5f),
		int(g * 255.0f + 0.5f),
		int(b * 255.0f + 0.5f),
		a
	);
}

static struct RGBColorBackup_t {
	bool bStored = false;
	Color_t accent;
	Color_t active;
	Color_t inactive;
	Color_t fovCircle;
	Color_t localColor;
} g_RGBBackup;

static void UpdateRGBThemeColors()
{
	static bool bWasEnabled = false;
	bool bEnabled = Vars::Menu::Theme::RGBEnabled.Value;


	if (bEnabled && !bWasEnabled)
	{
		g_RGBBackup.accent = Vars::Menu::Theme::Accent.Value;
		g_RGBBackup.active = Vars::Menu::Theme::Active.Value;
		g_RGBBackup.inactive = Vars::Menu::Theme::Inactive.Value;
		g_RGBBackup.fovCircle = Vars::Colors::FOVCircle.Value;
		g_RGBBackup.localColor = Vars::Colors::Local.Value;
		g_RGBBackup.bStored = true;
	}


	if (!bEnabled && bWasEnabled && g_RGBBackup.bStored)
	{
		Vars::Menu::Theme::Accent.Value = g_RGBBackup.accent;
		Vars::Menu::Theme::Active.Value = g_RGBBackup.active;
		Vars::Menu::Theme::Inactive.Value = g_RGBBackup.inactive;
		Vars::Colors::FOVCircle.Value = g_RGBBackup.fovCircle;
		Vars::Colors::Local.Value = g_RGBBackup.localColor;
	}

	bWasEnabled = bEnabled;

	if (!bEnabled)
		return;

	if (!I::GlobalVars)
		return;


	const float time = I::GlobalVars->curtime;


	int   speedRaw = std::clamp(Vars::Menu::Theme::RGBMode.Value, 0, 100);
	float t = speedRaw / 100.0f;
	float speed = 0.15f + t * 0.85f;


	const float baseHue = fmodf(time * speed * 0.2f, 1.0f);

	auto makeHue = [&](float offset, int a) -> Color_t
		{
			float h = baseHue + offset;
			h -= floorf(h);
			return HSVToRGB(h, 1.0f, 1.0f, a);
		};


	auto& accent = Vars::Menu::Theme::Accent.Value;
	auto& active = Vars::Menu::Theme::Active.Value;
	auto& inactive = Vars::Menu::Theme::Inactive.Value;


	accent = makeHue(0.00f, g_RGBBackup.bStored ? g_RGBBackup.accent.a : accent.a);
	active = makeHue(0.18f, g_RGBBackup.bStored ? g_RGBBackup.active.a : active.a);
	inactive = makeHue(0.36f, g_RGBBackup.bStored ? g_RGBBackup.inactive.a : inactive.a);


	Vars::Colors::FOVCircle.Value = makeHue(0.00f, g_RGBBackup.bStored ? g_RGBBackup.fovCircle.a : Vars::Colors::FOVCircle.Value.a);
	Vars::Colors::Local.Value = makeHue(0.25f, g_RGBBackup.bStored ? g_RGBBackup.localColor.a : Vars::Colors::Local.Value.a);
}

static std::string GetCurrentMapName()
{
	if (!I::EngineClient)
		return "unknown";

	const char* pszLevel = I::EngineClient->GetLevelName();
	if (!pszLevel || !*pszLevel)
		return "unknown";

	std::string s(pszLevel);

	size_t slash = s.find_last_of("/\\");
	if (slash != std::string::npos)
		s = s.substr(slash + 1);

	size_t dot = s.rfind(".bsp");
	if (dot != std::string::npos)
		s = s.substr(0, dot);

	return s.empty() ? "unknown" : s;
}

static std::string FormatServerUptime(int iServerTime)
{
	int iDays = iServerTime / 86400;
	int iHours = iServerTime / 3600 % 24;
	int iMinutes = iServerTime / 60 % 60;
	int iSeconds = iServerTime % 60;

	if (iDays)
		return std::format("{}d, {}h, {}m, {}s", iDays, iHours, iMinutes, iSeconds);
	if (iHours)
		return std::format("{}h, {}m, {}s", iHours, iMinutes, iSeconds);
	if (iMinutes)
		return std::format("{}m, {}s", iMinutes, iSeconds);
	return std::format("{}s", iSeconds);
}

static void DrawWatermark()
{
	using namespace ImGui;


	if (!Vars::Menu::Watermark.Value)
		return;


	if (!I::EngineClient->IsInGame() || I::EngineVGui->IsGameUIVisible() || !I::GlobalVars)
		return;


	CTFPlayer* pLocal = H::Entities.GetLocal();


	const bool bShowSteamName = Vars::Menu::WatermarkShowSteamName.Value;
	const bool bShowSteamID   = Vars::Menu::WatermarkShowSteamID.Value;
	const bool bShowSpeed     = Vars::Menu::WatermarkShowSpeed.Value;
	const bool bShowMap       = Vars::Menu::WatermarkShowMap.Value;
	const bool bShowClass     = Vars::Menu::WatermarkShowClass.Value;
	const bool bShowTickrate  = Vars::Menu::WatermarkShowTickrate.Value;
	const bool bPanelMode     = Vars::Menu::WatermarkPanelMode.Value;


	static float s_flFPS      = 0.0f;
	static float s_flPingMs   = 0.0f;
	static float s_flSpeed    = 0.0f;
	static float s_flLastUpdate = 0.0f;

	const float flCurTime = I::GlobalVars->curtime;
	if (flCurTime - s_flLastUpdate > 0.15f)
	{

		if (I::GlobalVars->frametime > 0.0f)
		{
			const float flFPSNow = 1.0f / I::GlobalVars->frametime;
			if (s_flFPS <= 0.0f)
				s_flFPS = flFPSNow;
			else
				s_flFPS = std::lerp(s_flFPS, flFPSNow, 0.15f);
		}


		if (auto pNet = I::EngineClient->GetNetChannelInfo())
		{
			const float flOut     = pNet->GetLatency(FLOW_OUTGOING);
			const float flIn      = pNet->GetLatency(FLOW_INCOMING);
			const float flPingNow = (flOut + flIn) * 500.0f;
			if (s_flPingMs <= 0.0f)
				s_flPingMs = flPingNow;
			else
				s_flPingMs = std::lerp(s_flPingMs, flPingNow, 0.25f);
		}


		if (pLocal)
		{
			const float flSpeedNow = pLocal->m_vecVelocity().Length2D();
			if (s_flSpeed <= 0.0f)
				s_flSpeed = flSpeedNow;
			else
				s_flSpeed = std::lerp(s_flSpeed, flSpeedNow, 0.25f);
		}

		s_flLastUpdate = flCurTime;
	}




	std::string sTitle = !Vars::Menu::CheatTitle.Value.empty() ?
		Vars::Menu::CheatTitle.Value : "Sentra";

	if (!Vars::Menu::CheatTag.Value.empty())
		sTitle += " [" + Vars::Menu::CheatTag.Value + "]";


	std::string sSteamName;
	char        szSteamId[32]{};

	if (I::SteamFriends)
	{
		if (const char* pszName = I::SteamFriends->GetPersonaName())
			sSteamName = pszName;
	}

	uint64_t uSteamID64 = 0;
	uint32_t uAccountID = 0;
	if (I::SteamUser)
	{
		CSteamID id = I::SteamUser->GetSteamID();
		uSteamID64 = id.ConvertToUint64();
		uAccountID = id.GetAccountID();
	}

	if (uSteamID64)
	{
		_snprintf_s(szSteamId, _TRUNCATE, "%llu", static_cast<unsigned long long>(uSteamID64));
	}
	else if (uAccountID)
	{
		_snprintf_s(szSteamId, _TRUNCATE, "%u", uAccountID);
	}

	std::string sLineTop = sTitle;
	if (bShowSteamName && !sSteamName.empty())
	{
		sLineTop += " | ";
		sLineTop += sSteamName;
	}
	if (bShowSteamID && szSteamId[0] != '\0')
	{
		sLineTop += " (";
		sLineTop += szSteamId;
		sLineTop += ")";
	}


	std::string sLineBottom;
	{
		char buf[64]{};
		_snprintf_s(buf, _TRUNCATE, "fps: %.1f", s_flFPS);
		sLineBottom += buf;

		_snprintf_s(buf, _TRUNCATE, " | ping: %.1f ms", s_flPingMs);
		sLineBottom += buf;

		if (bShowSpeed)
		{
			_snprintf_s(buf, _TRUNCATE, " | speed: %.0f u/s", s_flSpeed);
			sLineBottom += buf;
		}
	}


	std::string sLineExtra;
	if (bShowMap || bShowClass || bShowTickrate)
	{
		bool bFirst = true;

		if (bShowMap)
		{
			std::string sMap = GetCurrentMapName();
			if (!sMap.empty())
			{
				if (!bFirst) sLineExtra += " | ";
				bFirst = false;
				sLineExtra += sMap;
			}
		}

		if (bShowClass && pLocal)
		{
			const char* pszClass = SDK::GetClassByIndex(pLocal->m_iClass(), false);
			if (pszClass && *pszClass)
			{
				if (!bFirst) sLineExtra += " | ";
				bFirst = false;
				sLineExtra += pszClass;
			}
		}

		if (bShowTickrate && I::GlobalVars)
		{
			float flTickrate = I::GlobalVars->interval_per_tick > 0.0f ?
				(1.0f / I::GlobalVars->interval_per_tick) : 0.0f;
			char buf[32]{};
			_snprintf_s(buf, _TRUNCATE, "%.1ft", flTickrate);
			if (!bFirst) sLineExtra += " | ";
			bFirst = false;
			sLineExtra += buf;
		}
	}



	ImDrawList* pDrawList = GetForegroundDrawList();
	const ImVec2 vScreen  = GetIO().DisplaySize;

	ImFont* pFontTitle = F::Render.FontBold ? F::Render.FontBold : F::Render.FontRegular;
	ImFont* pFontStats = F::Render.FontRegular ? F::Render.FontRegular : GetFont();


	ImVec2 vSizeTop{ 0.f, 0.f };
	ImVec2 vSizeBottom{ 0.f, 0.f };
	ImVec2 vSizeExtra{ 0.f, 0.f };

	if (pFontTitle)
	{
		vSizeTop = pFontTitle->CalcTextSizeA(pFontTitle->FontSize, FLT_MAX, -1.0f, sLineTop.c_str());
	}
	if (pFontStats)
	{
		if (!sLineBottom.empty())
			vSizeBottom = pFontStats->CalcTextSizeA(pFontStats->FontSize, FLT_MAX, -1.0f, sLineBottom.c_str());
		if (!sLineExtra.empty())
			vSizeExtra  = pFontStats->CalcTextSizeA(pFontStats->FontSize, FLT_MAX, -1.0f, sLineExtra.c_str());
	}

	const float flPadding = H::Draw.Scale(6.f);
	const float flAccentH = H::Draw.Scale(2.f);
	const float flMargin  = H::Draw.Scale(10.f);
	const float flLineGap = H::Draw.Scale(2.f);

	float flTextW = vSizeTop.x;
	flTextW = std::max(flTextW, vSizeBottom.x);
	flTextW = std::max(flTextW, vSizeExtra.x);

	float flTextH = vSizeTop.y;
	if (!sLineBottom.empty())
		flTextH += flLineGap + vSizeBottom.y;
	if (!sLineExtra.empty())
		flTextH += flLineGap + vSizeExtra.y;

	const float flBoxW = flTextW + flPadding * 2.f;
	const float flBoxH = flTextH + flPadding * 2.f;

	ImVec2 vBoxMin{}, vBoxMax{};

	switch (Vars::Menu::WatermarkPosition.Value)
	{
	case Vars::Menu::WatermarkPositionEnum::TopLeft:
		vBoxMin = { flMargin,               flMargin };
		vBoxMax = { flMargin + flBoxW,      flMargin + flBoxH };
		break;
	case Vars::Menu::WatermarkPositionEnum::TopRight:
		vBoxMax = { vScreen.x - flMargin,   flMargin + flBoxH };
		vBoxMin = { vBoxMax.x - flBoxW,     flMargin };
		break;
	case Vars::Menu::WatermarkPositionEnum::BottomLeft:
		vBoxMin = { flMargin,               vScreen.y - flMargin - flBoxH };
		vBoxMax = { flMargin + flBoxW,      vScreen.y - flMargin };
		break;
	case Vars::Menu::WatermarkPositionEnum::BottomRight:
	default:
		vBoxMax = { vScreen.x - flMargin,   vScreen.y - flMargin };
		vBoxMin = { vBoxMax.x - flBoxW,     vBoxMax.y - flBoxH };
		break;
	}


	const float flRounding = H::Draw.Scale(6.f);
	const float flTimeBar = I::GlobalVars->curtime;


	{
		ImVec4 glowColor = F::Render.Accent.Value;
		glowColor.w = 0.12f;
		for (int g = 3; g >= 1; g--)
		{
			float offset = H::Draw.Scale(float(g) * 1.5f);
			ImVec4 col = glowColor;
			col.w *= (0.25f / float(g));
			pDrawList->AddRect(
				vBoxMin - ImVec2(offset, offset),
				vBoxMax + ImVec2(offset, offset),
				GetColorU32(col),
				flRounding + offset * 0.5f,
				0,
				H::Draw.Scale(1.0f)
			);
		}
	}


	if (bPanelMode)
	{

		ImVec4 colTop = F::Render.Background0.Value;
		ImVec4 colBottom = F::Render.Background1.Value;
		pDrawList->AddRectFilledMultiColor(
			vBoxMin, vBoxMax,
			GetColorU32(colTop),
			GetColorU32(colTop),
			GetColorU32(colBottom),
			GetColorU32(colBottom)
		);
	}
	else
	{

		ImU32 colTop = GetColorU32(ImVec4(0.08f, 0.08f, 0.10f, 0.85f));
		ImU32 colBottom = GetColorU32(ImVec4(0.04f, 0.04f, 0.06f, 0.90f));
		pDrawList->AddRectFilledMultiColor(
			vBoxMin, vBoxMax,
			colTop, colTop,
			colBottom, colBottom
		);
	}


	ImU32 colBdr = GetColorU32(F::Render.Background2.Value);
	pDrawList->AddRect(vBoxMin, vBoxMax, colBdr, flRounding, 0, H::Draw.Scale(1.f));


	if (bPanelMode)
	{

		const float stripW = H::Draw.Scale(3.f);
		ImVec2 vStripMin = { vBoxMin.x - stripW, vBoxMin.y };
		ImVec2 vStripMax = { vBoxMin.x, vBoxMax.y };


		int stripSegs = 16;
		float segH = (vStripMax.y - vStripMin.y) / float(stripSegs);
		for (int s = 0; s < stripSegs; s++)
		{
			float t = float(s) / float(stripSegs);
			float wave = (sinf(flTimeBar * 2.0f + t * 3.14159f * 2.0f) + 1.0f) * 0.5f;
			ImVec4 segCol = F::Render.Accent.Value;
			segCol.w = 0.6f + wave * 0.4f;

			pDrawList->AddRectFilled(
				ImVec2(vStripMin.x, vStripMin.y + segH * s),
				ImVec2(vStripMax.x, vStripMin.y + segH * (s + 1)),
				GetColorU32(segCol),
				s == 0 ? flRounding : (s == stripSegs - 1 ? flRounding : 0.0f),
				s == 0 ? ImDrawFlags_RoundCornersTopLeft : (s == stripSegs - 1 ? ImDrawFlags_RoundCornersBottomLeft : 0)
			);
		}
	}
	else
	{

		const int iSegments = 64;
		const float flWaveSpread = 2.0f;
		const float flFrequency = 1.5f;

		ImVec4 colAccent = F::Render.Accent.Value;
		ImVec4 colDark = colAccent;
		colDark.x *= 0.3f; colDark.y *= 0.3f; colDark.z *= 0.3f;

		const float flSegmentW = flBoxW / float(iSegments);

		for (int i = 0; i < iSegments; ++i)
		{
			const float flPhase = (float(i) / float(iSegments)) * IM_PI * flWaveSpread;
			float tWave = (sinf(flTimeBar * flFrequency + flPhase) + 1.0f) * 0.5f;
			tWave = ImClamp(tWave, 0.0f, 1.0f);

			ImVec4 col = ImLerp(colDark, colAccent, tWave);
			ImU32 colU32 = GetColorU32(col);

			const float x0 = vBoxMin.x + flSegmentW * float(i);
			const float x1 = vBoxMin.x + flSegmentW * float(i + 1);

			pDrawList->AddRectFilled(
				{ x0, vBoxMin.y - flAccentH },
				{ x1, vBoxMin.y },
				colU32
			);
		}
	}


	const ImU32 colTitle = GetColorU32(F::Render.Accent.Value);
	const ImU32 colStats = GetColorU32(ColorToVec(Vars::Colors::WatermarkStats.Value));
	const ImU32 colExtra = GetColorU32(ColorToVec(Vars::Colors::WatermarkExtra.Value));

	ImVec2 vTextPosTop{
		vBoxMin.x + flPadding,
		vBoxMin.y + flPadding
	};

	ImVec2 vTextPosBottom{
		vBoxMin.x + flPadding,
		vTextPosTop.y + vSizeTop.y + (sLineBottom.empty() ? 0.0f : flLineGap)
	};

	ImVec2 vTextPosExtra{
		vBoxMin.x + flPadding,
		vTextPosBottom.y + vSizeBottom.y + (!sLineExtra.empty() ? flLineGap : 0.0f)
	};

	if (pFontTitle)
	{
		pDrawList->AddText(pFontTitle,
			pFontTitle->FontSize,
			vTextPosTop,
			colTitle,
			sLineTop.c_str());
	}
	else
	{
		pDrawList->AddText(vTextPosTop, colTitle, sLineTop.c_str());
	}

	if (!sLineBottom.empty())
	{
		if (pFontStats)
		{
			pDrawList->AddText(pFontStats,
				pFontStats->FontSize,
				vTextPosBottom,
				colStats,
				sLineBottom.c_str());
		}
		else
		{
			pDrawList->AddText(vTextPosBottom, colStats, sLineBottom.c_str());
		}
	}

	if (!sLineExtra.empty())
	{
		if (pFontStats)
		{
			pDrawList->AddText(pFontStats,
				pFontStats->FontSize,
				vTextPosExtra,
				colExtra,
				sLineExtra.c_str());
		}
		else
		{
			pDrawList->AddText(vTextPosExtra, colExtra, sLineExtra.c_str());
		}
	}
}

static void DrawSeedPredictionPanel()
{
	using namespace ImGui;


	if (!(Vars::Menu::Indicators.Value & Vars::Menu::IndicatorsEnum::SeedPrediction))
		return;

	if (Vars::Menu::SeedPredictionStyle.Value != Vars::Menu::SeedPredictionStyleEnum::Modern)
		return;
	if (!I::EngineClient->IsInGame() || !I::GlobalVars)
		return;

	SeedPanelState_t state = F::NoSpreadHitscan.GetSeedPanelState();
	if (!state.bActive && !Vars::Aimbot::General::NoSpread.Value)
		return;


	auto& drag = Vars::Menu::SeedPredictionDisplay.Value;
	ImVec2 pos = { float(drag.x), float(drag.y) };

	ImDrawList* dl = GetForegroundDrawList();
	ImFont* fontBold = F::Render.FontBold ? F::Render.FontBold : F::Render.FontRegular;
	ImFont* font = F::Render.FontSmall ? F::Render.FontSmall : F::Render.FontRegular;
	float fontSize = font ? font->FontSize : GetFontSize();
	float fontSizeBold = fontBold ? fontBold->FontSize : fontSize;
	float lineH = fontSize + H::Draw.Scale(4.f);


	const float panelW = H::Draw.Scale(220.f);
	const float panelH = H::Draw.Scale(10.f) +
		fontSizeBold + H::Draw.Scale(8.f) +
		lineH * 3 +
		H::Draw.Scale(10.f);
	ImVec2 min = pos;
	ImVec2 max = { pos.x + panelW, pos.y + panelH };

	ImVec4 accent = F::Render.Accent.Value;
	ImVec4 bgOuter = F::Render.Background0.Value;
	ImVec4 bgInner = F::Render.Background1.Value;
	ImVec4 textDim = ImVec4(0.6f, 0.6f, 0.6f, 1.0f);
	ImVec4 textNorm = F::Render.Active.Value;
	ImVec4 textGood = ImVec4(0.4f, 0.9f, 0.4f, 1.0f);
	ImVec4 textBad = ImVec4(0.9f, 0.4f, 0.4f, 1.0f);

	ImU32 colBorder = GetColorU32(accent);
	ImU32 colBgOuter = GetColorU32(bgOuter);
	ImU32 colBgInner = GetColorU32(bgInner);


	for (int i = 3; i > 0; i--)
	{
		ImVec4 glowCol = accent;
		glowCol.w = 0.08f * (4 - i);
		dl->AddRect(min - ImVec2(float(i), float(i)), max + ImVec2(float(i), float(i)),
			GetColorU32(glowCol), H::Draw.Scale(6.f), 0, 1.f);
	}


	dl->AddRectFilled(min, max, colBgOuter, H::Draw.Scale(6.f));
	dl->AddRectFilledMultiColor(
		min + ImVec2(1, 1), max - ImVec2(1, 1),
		colBgInner, colBgInner,
		GetColorU32(ImVec4(bgInner.x * 0.8f, bgInner.y * 0.8f, bgInner.z * 0.8f, bgInner.w)),
		GetColorU32(ImVec4(bgInner.x * 0.8f, bgInner.y * 0.8f, bgInner.z * 0.8f, bgInner.w))
	);


	dl->AddRectFilled(min, ImVec2(max.x, min.y + H::Draw.Scale(2.f)), colBorder, H::Draw.Scale(6.f), ImDrawFlags_RoundCornersTop);


	dl->AddRect(min, max, GetColorU32(ImVec4(accent.x, accent.y, accent.z, 0.5f)), H::Draw.Scale(6.f), 0, H::Draw.Scale(1.f));

	float xPad = H::Draw.Scale(12.f);
	float xVal = min.x + H::Draw.Scale(110.f);
	float y = min.y + H::Draw.Scale(8.f);


	dl->AddText(fontBold, fontSizeBold,
		ImVec2(min.x + xPad, y),
		GetColorU32(accent),
		ICON_MD_VERIFIED " SEED PREDICTION");
	y += fontSizeBold + H::Draw.Scale(8.f);


	dl->AddLine(ImVec2(min.x + xPad, y - H::Draw.Scale(4.f)),
		ImVec2(max.x - xPad, y - H::Draw.Scale(4.f)),
		GetColorU32(ImVec4(accent.x, accent.y, accent.z, 0.3f)), 1.f);


	{
		ImVec4 statusCol = state.bSynced ? textGood : textBad;
		const char* statusIcon = state.bSynced ? ICON_MD_CHECK_CIRCLE : ICON_MD_CANCEL;

		dl->AddText(font, fontSize, ImVec2(min.x + xPad, y), GetColorU32(textDim), "Status");
		dl->AddText(font, fontSize, ImVec2(xVal, y), GetColorU32(statusCol),
			state.bSynced ? "Synced" : "Not Synced");
		y += lineH;
	}


	{
		std::string uptime = FormatServerUptime(int(state.flServerTime));
		dl->AddText(font, fontSize, ImVec2(min.x + xPad, y), GetColorU32(textDim), "Server Uptime");
		dl->AddText(font, fontSize, ImVec2(xVal, y), GetColorU32(textNorm), uptime.c_str());
		y += lineH;
	}


	{
		char buf[32]{};
		_snprintf_s(buf, _TRUNCATE, "%.3f", state.flMantissaStep);
		dl->AddText(font, fontSize, ImVec2(min.x + xPad, y), GetColorU32(textDim), "Mantissa Step");
		dl->AddText(font, fontSize, ImVec2(xVal, y), GetColorU32(textNorm), buf);
	}
}

static void DrawLatencyIndicatorPanel()
{
	using namespace ImGui;


	if (!(Vars::Menu::Indicators.Value & Vars::Menu::IndicatorsEnum::LatencyPanel))
		return;
	if (!I::EngineClient->IsInGame() || !I::GlobalVars)
		return;

	LatencyPanelState_t lat = F::Backtrack.GetLatencyPanelState();
	if (!lat.bValid)
		return;

	auto& drag = Vars::Menu::LatencyPanelDisplay.Value;
	ImVec2 pos = { float(drag.x), float(drag.y) };
	ImDrawList* dl = GetForegroundDrawList();

	ImFont* font   = F::Render.FontSmall ? F::Render.FontSmall : F::Render.FontRegular;
	float   fontSize = font ? font->FontSize : GetFontSize();
	float   lineH    = fontSize + H::Draw.Scale(6.f);


	const float panelW = H::Draw.Scale(320.f);
	const float panelH = H::Draw.Scale(8.f) +
		lineH  +
		lineH  +
		lineH  +
		lineH  +
		H::Draw.Scale(16.f);
	ImVec2 min = pos;
	ImVec2 max = { pos.x + panelW, pos.y + panelH };

	ImVec4 accent   = F::Render.Accent.Value;
	ImVec4 bgOuter  = F::Render.Background0.Value;
	ImVec4 bgInner  = F::Render.Background1.Value;

	ImU32 colBorder   = GetColorU32(accent);
	ImU32 colBgOuterU = GetColorU32(bgOuter);
	ImU32 colBgInnerU = GetColorU32(bgInner);


	const float stripW = H::Draw.Scale(3.f);
	ImVec2 stripMin = min;
	ImVec2 stripMax = { min.x + stripW, max.y };
	dl->AddRectFilled(stripMin, stripMax, colBorder, H::Draw.Scale(2.f), ImDrawFlags_RoundCornersLeft);

	ImVec2 panelMin = { stripMax.x, min.y };
	ImVec2 panelMax = max;

	dl->AddRectFilled(panelMin, panelMax, colBgOuterU, H::Draw.Scale(2.f));
	dl->AddRectFilled(panelMin + ImVec2(1, 1), panelMax - ImVec2(1, 1), colBgInnerU, H::Draw.Scale(2.f));
	dl->AddRect(panelMin, panelMax, colBorder, H::Draw.Scale(2.f), 0, H::Draw.Scale(1.f));


	min = panelMin;
	max = panelMax;

	float xPad = H::Draw.Scale(5.f);
	float y    = min.y + H::Draw.Scale(4.f);


	dl->AddText(font, fontSize,
	            ImVec2(min.x + xPad, y),
	            GetColorU32(accent),
	            "latency");
	y += lineH;

	auto drawRow = [&](const char* label, int ms)
	{
		char buf[32]{};
		_snprintf_s(buf, _TRUNCATE, "%dms", ms);

		dl->AddText(font, fontSize,
		           ImVec2(min.x + xPad, y),
		           GetColorU32(F::Render.Active.Value),
		           label);
		dl->AddText(font, fontSize,
		           ImVec2(min.x + H::Draw.Scale(90.f), y),
		           GetColorU32(accent),
		           buf);


		float frac = ms <= 0 ? 0.f : ImClamp(ms / 1000.0f, 0.0f, 1.0f);
		float barPadX = H::Draw.Scale(6.f);
		float barH    = H::Draw.Scale(3.f);
		ImVec2 barMin = ImVec2(min.x + barPadX, y + lineH - H::Draw.Scale(1.f));
		ImVec2 barMax = ImVec2(max.x - barPadX, barMin.y + barH);

		ImVec4 trackCol = F::Render.Background0p5.Value;
		dl->AddRectFilled(barMin, barMax, GetColorU32(trackCol), H::Draw.Scale(1.f));

		ImVec4 fillCol = accent;
		fillCol.w *= 0.6f + 0.4f * frac;
		ImVec2 fillMax = ImVec2(barMin.x + (barMax.x - barMin.x) * frac, barMax.y);
		dl->AddRectFilled(barMin, fillMax, GetColorU32(fillCol), H::Draw.Scale(1.f));

		y += lineH;
	};

	drawRow("fake latency:", lat.fakeMs);
	drawRow("real latency:", lat.realMs);
	drawRow("scoreboard:",  lat.scoreboardMs);
}

static void DrawKeybindDisplay()
{
	using namespace ImGui;

	if (!Vars::HUD::KeybindDisplay::Enabled.Value)
		return;
	if (!I::EngineClient->IsInGame())
		return;


	static std::unordered_map<size_t, float> rowAnimations;
	static float panelAlpha = 0.f;
	static float lastTime = 0.f;
	float curTime = I::GlobalVars ? I::GlobalVars->curtime : 0.f;
	float deltaTime = curTime - lastTime;
	lastTime = curTime;
	if (deltaTime < 0.f || deltaTime > 0.1f) deltaTime = 0.016f;


	struct BindEntry { size_t index; bool active; std::string display; std::string typeStr; };
	std::vector<BindEntry> visibleBinds;
	int iMaxDisplay = Vars::HUD::KeybindDisplay::MaxDisplay.Value;
	bool bCompact = Vars::HUD::KeybindDisplay::Compact.Value;
	bool bShowKeys = Vars::HUD::KeybindDisplay::ShowKeys.Value;
	bool bShowInactive = Vars::HUD::KeybindDisplay::ShowInactive.Value;

	for (size_t i = 0; i < F::Binds.m_vBinds.size() && (int)visibleBinds.size() < iMaxDisplay; i++)
	{
		const auto& bind = F::Binds.m_vBinds[i];
		if (bind.m_iVisibility == BindVisibilityEnum::Hidden)
			continue;

		bool bActive = bind.m_bEnabled && F::Binds.WillBeEnabled(static_cast<int>(i));
		if (!bActive && !bShowInactive)
			continue;

		std::string sDisplay = bind.m_sName;
		std::string sType;

		if (bind.m_iType == BindEnum::Key)
		{
			switch (bind.m_iInfo)
			{
			case BindEnum::KeyEnum::Hold: sType = "hold"; break;
			case BindEnum::KeyEnum::Toggle: sType = "toggle"; break;
			case BindEnum::KeyEnum::DoubleClick: sType = "double"; break;
			default: sType = ""; break;
			}
		}
		else if (bind.m_iType == BindEnum::Class)
			sType = "class";
		else if (bind.m_iType == BindEnum::WeaponType)
			sType = "weapon";
		else if (bind.m_iType == BindEnum::ItemSlot)
			sType = "slot";

		visibleBinds.push_back({ i, bActive, sDisplay, sType });
	}


	bool bShouldShow = !visibleBinds.empty();
	panelAlpha = bShouldShow
		? ImClamp(panelAlpha + deltaTime * 6.f, 0.f, 1.f)
		: ImClamp(panelAlpha - deltaTime * 6.f, 0.f, 1.f);

	if (panelAlpha <= 0.001f)
		return;

	auto& drag = Vars::HUD::KeybindDisplay::Position.Value;
	ImDrawList* dl = GetForegroundDrawList();
	ImFont* fontBold = F::Render.FontBold ? F::Render.FontBold : F::Render.FontRegular;
	ImFont* fontSmall = F::Render.FontSmall ? F::Render.FontSmall : F::Render.FontRegular;
	float fontSize = fontSmall ? fontSmall->FontSize : GetFontSize();
	float titleSize = fontBold ? fontBold->FontSize : fontSize;


	float rowHeight = H::Draw.Scale(22.f);
	float panelWidth = H::Draw.Scale(200.f);
	float headerHeight = H::Draw.Scale(28.f);
	float padding = H::Draw.Scale(10.f);
	float contentHeight = rowHeight * visibleBinds.size() + padding;
	float totalHeight = headerHeight + contentHeight;


	float x = drag.x - panelWidth * 0.5f;
	float y = static_cast<float>(drag.y);

	ImVec2 panelMin = { x, y };
	ImVec2 panelMax = { x + panelWidth, y + totalHeight };

	ImVec4 accent = F::Render.Accent.Value;
	accent.w *= panelAlpha;


	for (int i = 3; i > 0; i--)
	{
		ImVec4 glowCol = accent;
		glowCol.w = 0.1f * (4 - i) * panelAlpha;
		dl->AddRect(panelMin - ImVec2(float(i), float(i)), panelMax + ImVec2(float(i), float(i)),
			GetColorU32(glowCol), H::Draw.Scale(8.f), 0, 1.f);
	}


	ImVec4 bgTop = { 0.08f, 0.08f, 0.10f, 0.95f * panelAlpha };
	ImVec4 bgBot = { 0.05f, 0.05f, 0.07f, 0.95f * panelAlpha };
	dl->AddRectFilledMultiColor(panelMin, panelMax,
		GetColorU32(bgTop), GetColorU32(bgTop),
		GetColorU32(bgBot), GetColorU32(bgBot));


	dl->AddRectFilled(panelMin, { panelMax.x, panelMin.y + H::Draw.Scale(3.f) },
		GetColorU32(accent), H::Draw.Scale(8.f), ImDrawFlags_RoundCornersTop);


	dl->AddRect(panelMin, panelMax, GetColorU32(ImVec4(accent.x, accent.y, accent.z, 0.4f * panelAlpha)),
		H::Draw.Scale(8.f), 0, H::Draw.Scale(1.f));


	float headerY = panelMin.y + H::Draw.Scale(8.f);
	dl->AddText(fontBold, titleSize, { panelMin.x + padding, headerY },
		GetColorU32(accent), ICON_MD_KEYBOARD " Binds");


	float sepY = panelMin.y + headerHeight - H::Draw.Scale(2.f);
	dl->AddLine({ panelMin.x + padding, sepY }, { panelMax.x - padding, sepY },
		GetColorU32(ImVec4(1.f, 1.f, 1.f, 0.1f * panelAlpha)), 1.f);


	float contentY = panelMin.y + headerHeight;
	for (size_t i = 0; i < visibleBinds.size(); i++)
	{
		const auto& entry = visibleBinds[i];


		float& anim = rowAnimations[entry.index];
		anim = entry.active
			? ImClamp(anim + deltaTime * 8.f, 0.f, 1.f)
			: ImClamp(anim - deltaTime * 4.f, 0.f, 1.f);

		float rowY = contentY + i * rowHeight;
		ImVec2 rowMin = { panelMin.x + H::Draw.Scale(4.f), rowY };
		ImVec2 rowMax = { panelMax.x - H::Draw.Scale(4.f), rowY + rowHeight - H::Draw.Scale(2.f) };


		if (anim > 0.01f)
		{
			ImVec4 highlightCol = accent;
			highlightCol.w = 0.15f * anim * panelAlpha;
			dl->AddRectFilled(rowMin, rowMax, GetColorU32(highlightCol), H::Draw.Scale(4.f));


			dl->AddRectFilled({ rowMin.x, rowMin.y + H::Draw.Scale(3.f) },
				{ rowMin.x + H::Draw.Scale(3.f), rowMax.y - H::Draw.Scale(3.f) },
				GetColorU32(ImVec4(accent.x, accent.y, accent.z, anim * panelAlpha)), H::Draw.Scale(1.f));
		}


		ImVec4 textCol = entry.active
			? ImVec4(1.f, 1.f, 1.f, panelAlpha)
			: ImVec4(0.6f, 0.6f, 0.6f, 0.7f * panelAlpha);
		dl->AddText(fontSmall, fontSize, { rowMin.x + H::Draw.Scale(10.f), rowY + H::Draw.Scale(3.f) },
			GetColorU32(textCol), entry.display.c_str());


		if (!entry.typeStr.empty())
		{
			ImVec2 typeSize = fontSmall->CalcTextSizeA(fontSize * 0.85f, FLT_MAX, 0.f, entry.typeStr.c_str());
			ImVec4 typeCol = { 0.5f, 0.5f, 0.5f, 0.8f * panelAlpha };
			dl->AddText(fontSmall, fontSize * 0.85f,
				{ rowMax.x - typeSize.x - H::Draw.Scale(6.f), rowY + H::Draw.Scale(4.f) },
				GetColorU32(typeCol), entry.typeStr.c_str());
		}


		ImVec2 circlePos = { rowMax.x - H::Draw.Scale(52.f), rowY + rowHeight * 0.5f - H::Draw.Scale(1.f) };
		ImVec4 circleCol = entry.active
			? ImVec4(0.3f, 1.f, 0.4f, panelAlpha)
			: ImVec4(0.4f, 0.4f, 0.4f, 0.5f * panelAlpha);
		dl->AddCircleFilled(circlePos, H::Draw.Scale(4.f), GetColorU32(circleCol));
	}
}

static void DrawVelocityGraph()
{
	using namespace ImGui;

	if (!Vars::HUD::VelocityGraph::Enabled.Value)
		return;
	if (!I::EngineClient->IsInGame() || !I::GlobalVars)
		return;

	CTFPlayer* pLocal = H::Entities.GetLocal();
	if (!pLocal || !pLocal->IsAlive())
		return;


	static std::deque<float> vSpeeds;
	static float flPeakSpeed = 0.f;
	static float flLastUpdateTime = 0.f;

	float flSpeed = pLocal->m_vecVelocity().Length2D();
	float flCurTime = I::GlobalVars->curtime;


	if (flCurTime - flLastUpdateTime > 0.016f)
	{
		vSpeeds.push_back(flSpeed);
		if (vSpeeds.size() > 128)
			vSpeeds.pop_front();
		flLastUpdateTime = flCurTime;

		if (flSpeed > flPeakSpeed)
			flPeakSpeed = flSpeed;
	}

	auto& drag = Vars::HUD::VelocityGraph::Position.Value;
	ImDrawList* dl = GetForegroundDrawList();
	ImFont* font = F::Render.FontSmall ? F::Render.FontSmall : F::Render.FontRegular;
	float fontSize = font ? font->FontSize : GetFontSize();

	int iWidth = Vars::HUD::VelocityGraph::Width.Value;
	int iHeight = Vars::HUD::VelocityGraph::Height.Value;
	float flMaxSpeed = static_cast<float>(Vars::HUD::VelocityGraph::MaxSpeed.Value);

	float x = static_cast<float>(drag.x) - iWidth / 2.f;
	float y = static_cast<float>(drag.y);

	Color_t graphColor = Vars::HUD::VelocityGraph::GraphColor.Value;
	Color_t peakColor = Vars::HUD::VelocityGraph::PeakColor.Value;


	ImVec4 bgColor = { 0.1f, 0.1f, 0.1f, 0.8f };
	dl->AddRectFilled({ x - 5, y - 5 }, { x + iWidth + 5, y + iHeight + 25 }, GetColorU32(bgColor), 4.f);


	dl->AddRect({ x, y }, { x + iWidth, y + iHeight }, GetColorU32(ImVec4(0.3f, 0.3f, 0.3f, 1.f)));


	if (vSpeeds.size() > 1)
	{
		float flStepX = static_cast<float>(iWidth) / (vSpeeds.size() - 1);

		for (size_t i = 1; i < vSpeeds.size(); i++)
		{
			float x1 = x + (i - 1) * flStepX;
			float x2 = x + i * flStepX;

			float y1 = y + iHeight - (vSpeeds[i - 1] / flMaxSpeed) * iHeight;
			float y2 = y + iHeight - (vSpeeds[i] / flMaxSpeed) * iHeight;

			y1 = std::clamp(y1, y, y + iHeight);
			y2 = std::clamp(y2, y, y + iHeight);

			dl->AddLine({ x1, y1 }, { x2, y2 }, GetColorU32(ColorToVec(graphColor)), 2.f);
		}
	}


	std::string sSpeed = std::format("{:.0f} u/s", flSpeed);
	dl->AddText(font, fontSize, { x, y + iHeight + 5 }, GetColorU32(F::Render.Active.Value), sSpeed.c_str());


	if (Vars::HUD::VelocityGraph::ShowPeakSpeed.Value)
	{
		std::string sPeak = std::format("Peak: {:.0f}", flPeakSpeed);
		ImVec2 peakSize = font->CalcTextSizeA(fontSize, FLT_MAX, -1.0f, sPeak.c_str());
		dl->AddText(font, fontSize, { x + iWidth - peakSize.x, y + iHeight + 5 }, GetColorU32(ColorToVec(peakColor)), sPeak.c_str());
	}


	if (Vars::HUD::VelocityGraph::ShowAvgSpeed.Value && !vSpeeds.empty())
	{
		float flAvg = 0.f;
		for (float s : vSpeeds) flAvg += s;
		flAvg /= vSpeeds.size();

		std::string sAvg = std::format("Avg: {:.0f}", flAvg);
		ImVec2 avgSize = font->CalcTextSizeA(fontSize, FLT_MAX, -1.0f, sAvg.c_str());
		dl->AddText(font, fontSize, { x + iWidth / 2 - avgSize.x / 2, y + iHeight + 5 }, GetColorU32(ImVec4(0.7f, 0.7f, 0.7f, 1.f)), sAvg.c_str());
	}
}

static void DrawTargetInfoPanel()
{
	using namespace ImGui;

	if (!Vars::HUD::TargetInfo::Enabled.Value)
		return;
	if (!I::EngineClient->IsInGame())
		return;


	if (!G::AimTarget.m_iEntIndex)
		return;

	auto pEnt = I::ClientEntityList->GetClientEntity(G::AimTarget.m_iEntIndex);
	if (!pEnt)
		return;

	CTFPlayer* pTarget = pEnt->As<CTFPlayer>();
	if (!pTarget || pTarget->IsAGhost())
		return;

	CTFPlayer* pLocal = H::Entities.GetLocal();
	if (!pLocal)
		return;

	auto& drag = Vars::HUD::TargetInfo::Position.Value;
	ImDrawList* dl = GetForegroundDrawList();
	ImFont* font = F::Render.FontSmall ? F::Render.FontSmall : F::Render.FontRegular;
	float fontSize = font ? font->FontSize : GetFontSize();
	float lineH = fontSize + 4;

	float x = static_cast<float>(drag.x);
	float y = static_cast<float>(drag.y);


	player_info_t info;
	if (!I::EngineClient->GetPlayerInfo(pTarget->entindex(), &info))
		return;


	float panelW = H::Draw.Scale(180);
	float panelH = lineH * 7;


	ImVec4 bgColor = F::Render.Background1.Value;
	ImVec4 borderColor = F::Render.Accent.Value;

	dl->AddRectFilled({ x - panelW / 2, y }, { x + panelW / 2, y + panelH }, GetColorU32(bgColor), 4.f);
	dl->AddRect({ x - panelW / 2, y }, { x + panelW / 2, y + panelH }, GetColorU32(borderColor), 4.f);


	dl->AddRectFilled({ x - panelW / 2, y }, { x - panelW / 2 + 3, y + panelH }, GetColorU32(borderColor), 2.f);

	float textX = x - panelW / 2 + 10;
	y += 5;


	dl->AddText(font, fontSize, { textX, y }, GetColorU32(F::Render.Accent.Value), info.name);
	y += lineH;


	if (Vars::HUD::TargetInfo::ShowHealth.Value)
	{
		int iHealth = pTarget->m_iHealth();
		int iMaxHealth = pTarget->GetMaxHealth();
		std::string sHealth = std::format("HP: {} / {}", iHealth, iMaxHealth);


		ImVec4 hpColor = iHealth > iMaxHealth * 0.5f ? ImVec4(0.4f, 1.f, 0.4f, 1.f)
			: iHealth > iMaxHealth * 0.25f ? ImVec4(1.f, 1.f, 0.4f, 1.f)
			: ImVec4(1.f, 0.4f, 0.4f, 1.f);

		dl->AddText(font, fontSize, { textX, y }, GetColorU32(hpColor), sHealth.c_str());
		y += lineH;
	}


	if (Vars::HUD::TargetInfo::ShowClass.Value)
	{
		const char* pszClass = SDK::GetClassByIndex(pTarget->m_iClass(), false);
		std::string sClass = std::format("Class: {}", pszClass ? pszClass : "Unknown");
		dl->AddText(font, fontSize, { textX, y }, GetColorU32(F::Render.Active.Value), sClass.c_str());
		y += lineH;
	}


	if (Vars::HUD::TargetInfo::ShowDistance.Value)
	{
		float flDist = pLocal->GetAbsOrigin().DistTo(pTarget->GetAbsOrigin());
		std::string sDist = std::format("Dist: {:.0f} units", flDist);
		dl->AddText(font, fontSize, { textX, y }, GetColorU32(F::Render.Active.Value), sDist.c_str());
		y += lineH;
	}


	if (Vars::HUD::TargetInfo::ShowWeapon.Value)
	{
		auto hWeapon = pTarget->m_hActiveWeapon();
		if (hWeapon.IsValid())
		{
			auto pWeapon = hWeapon.Get()->As<CTFWeaponBase>();
			if (pWeapon)
			{
				int iWeaponID = pWeapon->GetWeaponID();
				std::string sWeapon = std::format("Wpn ID: {}", iWeaponID);
				dl->AddText(font, fontSize, { textX, y }, GetColorU32(F::Render.Active.Value), sWeapon.c_str());
			}
		}
		y += lineH;
	}


	if (Vars::HUD::TargetInfo::ShowConditions.Value)
	{
		std::string sConds;
		if (pTarget->IsCritBoosted()) sConds += "CRIT ";
		if (pTarget->IsInvulnerable()) sConds += "UBER ";
		if (pTarget->InCond(TF_COND_ZOOMED)) sConds += "ZOOM ";
		if (pTarget->InCond(TF_COND_DISGUISED)) sConds += "DISG ";

		if (!sConds.empty())
		{
			dl->AddText(font, fontSize, { textX, y }, GetColorU32(ImVec4(1.f, 0.6f, 0.2f, 1.f)), sConds.c_str());
		}
	}
}

void CMenu::DrawIndicatorsHUD()
{
	DrawWatermark();


	AddDraggable("Seed prediction display", Vars::Menu::SeedPredictionDisplay,
		(Vars::Menu::Indicators.Value & Vars::Menu::IndicatorsEnum::SeedPrediction) != 0,
		{ H::Draw.Scale(260.f), H::Draw.Scale(90.f) });
	AddDraggable("Latency panel display", Vars::Menu::LatencyPanelDisplay,
		(Vars::Menu::Indicators.Value & Vars::Menu::IndicatorsEnum::LatencyPanel) != 0,
		{ H::Draw.Scale(240.f), H::Draw.Scale(90.f) });


	AddDraggable("Keybind display", Vars::HUD::KeybindDisplay::Position,
		Vars::HUD::KeybindDisplay::Enabled.Value,
		{ H::Draw.Scale(150.f), H::Draw.Scale(150.f) });
	AddDraggable("Velocity graph", Vars::HUD::VelocityGraph::Position,
		Vars::HUD::VelocityGraph::Enabled.Value,
		{ static_cast<float>(Vars::HUD::VelocityGraph::Width.Value), static_cast<float>(Vars::HUD::VelocityGraph::Height.Value + 30) });
	AddDraggable("Target info", Vars::HUD::TargetInfo::Position,
		Vars::HUD::TargetInfo::Enabled.Value,
		{ H::Draw.Scale(180.f), H::Draw.Scale(120.f) });

	DrawSeedPredictionPanel();
	DrawLatencyIndicatorPanel();


	DrawKeybindDisplay();
	DrawVelocityGraph();
	DrawTargetInfoPanel();
}

void CMenu::DrawMenu()
{
	using namespace ImGui;


	static bool bSetPosition = false;
	const ImVec2 menuSize = { H::Draw.Scale(750), H::Draw.Scale(500) };

	if (!bSetPosition)
	{
		SetNextWindowPos((GetIO().DisplaySize - menuSize) / 2, ImGuiCond_FirstUseEver);
		SetNextWindowSize(menuSize, ImGuiCond_FirstUseEver);
		bSetPosition = true;
	}

	PushStyleVar(ImGuiStyleVar_WindowMinSize, menuSize);
	if (Begin("Main", nullptr,
		ImGuiWindowFlags_NoScrollbar |
		ImGuiWindowFlags_NoCollapse |
		ImGuiWindowFlags_NoTitleBar |
		ImGuiWindowFlags_NoBackground))
	{
		const ImVec2 vWindowPos = GetWindowPos();
		const ImVec2 vWindowSize = GetWindowSize();


		PushClipRect({ 0, 0 }, { GetIO().DisplaySize.x, GetIO().DisplaySize.y }, false);
		ImDrawList* windowDrawList = GetWindowDrawList();
		DrawFramedPanel(windowDrawList, vWindowPos, vWindowSize);
		DrawTopGradientBar(windowDrawList, vWindowPos, vWindowSize.x);
		PopClipRect();


		const ImVec2 vDrawPos = GetDrawPos();
		float flHeaderOffset = DrawSidebarHeader(vDrawPos, vWindowSize.x - H::Draw.Scale(16), CurrentBind);


		static int iTab = 0;
		static int iVisualsTab = 0;
		static int iAimbotTab = 0;
		static int iMiscTab = 0;
		static int iLogsTab = 0;
		static int iMovementTab = 0;
		static int iSettingsTab = 0;
		static int iHelpTab = 0;
		static int iDebugTab = 0;


		static int   iLastMainTab = 0;
		static float flTabAnimStart = 0.0f;
		const  float flTabAnimDuration = 0.35f;


		static int   iLastSubTab[8] = { 0,0,0,0,0,0,0,0 };
		static float flSubTabAnimStart = 0.0f;
		const  float flSubTabAnimDuration = 0.30f;



		struct SubTabGroup
		{
			const char** labels;
			int          count;
			int* index;
		};

		static const char* szMainTabs[] =
		{
			ICON_MD_GPS_FIXED       "  AIMBOT",
			ICON_MD_VISIBILITY      "  VISUALS",
			ICON_MD_BUILD           "  MISC",
			ICON_MD_ANALYTICS       "  LOGS",
			ICON_MD_DIRECTIONS_RUN  "  MOVEMENT",
			ICON_MD_FOLDER          "  SETTINGS",
			ICON_MD_BUG_REPORT      "  DEBUG",
			ICON_MD_HELP            "  HELP"
		};

		static const char* szAimbotSub[] = { "GENERAL", "DRAW" };
		static const char* szVisualsSub[] = { "ESP", "MISC", "RADAR", "MENU" };
		static const char* szMiscSub[] = { "MAIN", "HVH", "FEATURES", "SKINBOX" };
		static const char* szLoggingSub[] = { "PLAYERLIST", "SETTINGS", "OUTPUT" };
		static const char* szMovementSub[] = { "MAIN" };
		static const char* szSettingsSub[] = { "CONFIG", "BINDS", "MATERIALS", "Updates" };
		static const char* szHelpSub[] = { "GETTING STARTED", "AIMBOT", "VISUALS", "MISC" };

		SubTabGroup subGroups[] =
		{
			{ szAimbotSub,    IM_ARRAYSIZE(szAimbotSub),    &iAimbotTab   },
			{ szVisualsSub,   IM_ARRAYSIZE(szVisualsSub),   &iVisualsTab  },
			{ szMiscSub,      IM_ARRAYSIZE(szMiscSub),      &iMiscTab     },
			{ szLoggingSub,   IM_ARRAYSIZE(szLoggingSub),   &iLogsTab     },
			{ szMovementSub,  IM_ARRAYSIZE(szMovementSub),  &iMovementTab },
			{ szSettingsSub,  IM_ARRAYSIZE(szSettingsSub),  &iSettingsTab },
			{ nullptr,        0,                            &iDebugTab    },
			{ szHelpSub,      IM_ARRAYSIZE(szHelpSub),      &iHelpTab     }
		};

		const int   iMainCount = IM_ARRAYSIZE(szMainTabs);


		const float flTopBarY = flHeaderOffset > 0.f ? flHeaderOffset + H::Draw.Scale(6) : H::Draw.Scale(30);


		PushFont(F::Render.FontBold);
		SetCursorPos({ H::Draw.Scale(16), flTopBarY });
		for (int i = 0; i < iMainCount; ++i)
		{
			ImVec2 labelSize = CalcTextSize(szMainTabs[i]);
			ImVec2 btnSize = { labelSize.x + H::Draw.Scale(20), H::Draw.Scale(26) };

			ImVec4 colBtn = iTab == i ? F::Render.Background1p5.Value : ImVec4(0, 0, 0, 0);
			ImVec4 colBtnHovered = iTab == i ? F::Render.Background1p5L.Value : ImVec4(0, 0, 0, 0.35f);
			ImVec4 colBtnActive = F::Render.Background1p5.Value;
			ImVec4 colText = iTab == i ? F::Render.Active.Value : F::Render.Inactive.Value;

			PushStyleColor(ImGuiCol_Button, colBtn);
			PushStyleColor(ImGuiCol_ButtonHovered, colBtnHovered);
			PushStyleColor(ImGuiCol_ButtonActive, colBtnActive);
			PushStyleColor(ImGuiCol_Text, colText);

			if (Button(szMainTabs[i], btnSize))
			{
				if (iTab != i)
				{

					iLastMainTab = iTab;
					iTab = i;
					flTabAnimStart = ImGui::GetTime();
				}
			}

			PopStyleColor(4);

			SameLine();
		}
		PopFont();


		float flSubBarY = flTopBarY + H::Draw.Scale(26);
		SubTabGroup& activeGroup = subGroups[iTab];

		if (activeGroup.count > 0)
		{
			PushFont(F::Render.FontRegular);


			ImVec2 basePos = { H::Draw.Scale(16), flSubBarY };
			float  xOffset = 0.0f;

			for (int j = 0; j < activeGroup.count; ++j)
			{
				bool   selected = (*activeGroup.index == j);
				ImVec2 labelSize = CalcTextSize(activeGroup.labels[j]);
				ImVec2 btnSize = { labelSize.x + H::Draw.Scale(14), H::Draw.Scale(22) };


				SetCursorPos({ basePos.x + xOffset, basePos.y });

				ImVec4 colBtn = selected ? F::Render.Background1p5.Value : ImVec4(0, 0, 0, 0);
				ImVec4 colBtnHovered = selected ? F::Render.Background1p5L.Value : ImVec4(0, 0, 0, 0.35f);
				ImVec4 colBtnActive = F::Render.Background1p5.Value;
				ImVec4 colText = selected ? F::Render.Active.Value : F::Render.Inactive.Value;

				PushStyleColor(ImGuiCol_Button, colBtn);
				PushStyleColor(ImGuiCol_ButtonHovered, colBtnHovered);
				PushStyleColor(ImGuiCol_ButtonActive, colBtnActive);
				PushStyleColor(ImGuiCol_Text, colText);

				if (Button(activeGroup.labels[j], btnSize))
				{
					if (*activeGroup.index != j)
					{

						iLastSubTab[iTab] = *activeGroup.index;
						*activeGroup.index = j;
						flSubTabAnimStart = ImGui::GetTime();
					}
				}

				PopStyleColor(4);


				xOffset += btnSize.x + H::Draw.Scale(4);
			}

			PopFont();
		}


		static std::string sSearch;
		const float flSearchWidth = H::Draw.Scale(180);
		SetCursorPos({ vWindowSize.x - flSearchWidth - H::Draw.Scale(24), flTopBarY + H::Draw.Scale(2) });
		FInputText("Search...", sSearch, flSearchWidth, ImGuiInputTextFlags_None);
		const bool bSearch = !sSearch.empty();

		if (!bSearch || FCalcTextSize(sSearch.c_str()).x < flSearchWidth - H::Draw.Scale(30))
		{
			SameLine();
			IconImage(ICON_MD_SEARCH);
		}


		const float flContentTop = (activeGroup.count > 0 ? flSubBarY + H::Draw.Scale(30) : flTopBarY + H::Draw.Scale(34));
		SetCursorPos({ H::Draw.Scale(12), flContentTop });
		PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0);
		PushStyleVar(ImGuiStyleVar_WindowPadding, { H::Draw.Scale(8), H::Draw.Scale(8) });

		if (BeginChild("Page", { vWindowSize.x - H::Draw.Scale(24), vWindowSize.y - flContentTop - H::Draw.Scale(12) }, ImGuiChildFlags_AlwaysUseWindowPadding))
		{

			float flAnimT = 0.0f;
			if (flTabAnimStart > 0.0f)
			{
				flAnimT = (ImGui::GetTime() - flTabAnimStart) / flTabAnimDuration;
				if (flAnimT >= 1.0f)
				{
					flTabAnimStart = 0.0f;
					flAnimT = 0.0f;
				}
			}

			float flSubAnimT = 0.0f;
			if (flSubTabAnimStart > 0.0f)
			{
				flSubAnimT = (ImGui::GetTime() - flSubTabAnimStart) / flSubTabAnimDuration;
				if (flSubAnimT >= 1.0f)
				{
					flSubTabAnimStart = 0.0f;
					flSubAnimT = 0.0f;
				}
			}


			bool  bAnyAnim = false;
			float flReveal = 1.0f;
			bool  bLeftToRight = true;

			if (flTabAnimStart > 0.0f && flAnimT > 0.0f)
			{
				bAnyAnim = true;
				flReveal = flAnimT;
				bLeftToRight = (iTab >= iLastMainTab);
			}

			if (flSubTabAnimStart > 0.0f && flSubAnimT > 0.0f)
			{
				int curSub = *activeGroup.index;
				bool bSubDir = (curSub >= iLastSubTab[iTab]);

				if (!bAnyAnim || flSubAnimT > flReveal)
				{
					bAnyAnim = true;
					flReveal = flSubAnimT;
					bLeftToRight = bSubDir;
				}
			}

			flReveal = ImClamp(flReveal, 0.0f, 1.0f);


			ImVec2 childPos = ImGui::GetWindowPos();
			ImVec2 childSize = ImGui::GetWindowSize();
			if (bAnyAnim && flReveal > 0.0f && flReveal < 0.999f)
			{
				ImVec2 clipMin = childPos;
				ImVec2 clipMax = childPos + childSize;
				float width = childSize.x * flReveal;
				if (bLeftToRight)
				{
					clipMax.x = clipMin.x + width;
				}
				else
				{
					clipMin.x = clipMax.x - width;
				}
				ImGui::PushClipRect(clipMin, clipMax, true);
			}

			if (!bSearch)
			{
				switch (iTab)
				{
				case 0: MenuAimbot(iAimbotTab);      break;
				case 1: MenuVisuals(iVisualsTab);    break;
				case 2: MenuMisc(iMiscTab);          break;
				case 3: MenuLogs(iLogsTab);          break;
				case 4: MenuMovement(iMovementTab);  break;
				case 5: MenuSettings(iSettingsTab);  break;
				case 6: MenuDebug();                 break;
				case 7: MenuHelp(iHelpTab);          break;
				default: break;
				}
			}
			else
			{
				MenuSearch(sSearch);
			}


			if (bAnyAnim && flReveal > 0.0f && flReveal < 0.999f)
			{
				ImGui::PopClipRect();
			}


			if (bAnyAnim && flReveal > 0.0f)
			{
				ImDrawList* childDrawList = ImGui::GetWindowDrawList();
				ImVec2 waveMin = childPos;
				ImVec2 waveMax = childPos + childSize;

				float bandWidth = childSize.x * 0.12f;
				if (bLeftToRight)
				{
					float x = waveMin.x + childSize.x * flReveal;
					waveMin.x = x - bandWidth;
					waveMax.x = x;
				}
				else
				{
					float x = waveMin.x + childSize.x * (1.0f - flReveal);
					waveMin.x = x;
					waveMax.x = x + bandWidth;
				}
				DrawTabWaveOverlay(childDrawList, waveMin, waveMax, 1.0f, bLeftToRight);
			}
		}
		EndChild();
		PopStyleVar(2);

		End();
	}
	PopStyleVar();
}

#pragma region Tabs
void CMenu::MenuAimbot(int iTab)
{
	using namespace ImGui;

	switch (iTab)
	{

	case 0:
	{
		if (BeginTable("AimbotGeneralTable", 2))
		{

			TableNextColumn();
			{
				if (Section("General"))
				{
					FDropdown(Vars::Aimbot::General::AimType, FDropdownEnum::Left);
					FDropdown(Vars::Aimbot::General::TargetSelection, FDropdownEnum::Right);
					FDropdown(Vars::Aimbot::General::Target);
					FSlider(Vars::Aimbot::General::AimFOV);
					FToggle(Vars::Aimbot::General::AutoShoot, FToggleEnum::Left);
					FToggle(Vars::Aimbot::General::NoSpread, FToggleEnum::Right);
				} EndSection();
				if (Vars::Debug::Options.Value)
				{
					if (Section("##Debug Targeting"))
					{
						FSlider(Vars::Aimbot::General::HitscanPeek);
						FToggle(Vars::Aimbot::General::PeekDTOnly, FToggleEnum::Left);
						FSlider(Vars::Aimbot::General::NoSpreadOffset);
						FSlider(Vars::Aimbot::General::NoSpreadAverage);
						FSlider(Vars::Aimbot::General::NoSpreadInterval);
						FSlider(Vars::Aimbot::General::NoSpreadBackupInterval);
						FDropdown(Vars::Aimbot::General::AimHoldsFire);
					} EndSection();
				}
				if (Section("Ignore"))
				{
					FDropdown(Vars::Aimbot::General::Ignore);
					FSlider(Vars::Aimbot::General::MaxTargets);
					PushTransparent(!(Vars::Aimbot::General::Ignore.Value & Vars::Aimbot::General::IgnoreEnum::Invisible));
					{
						FSlider(Vars::Aimbot::General::IgnoreInvisible);
					}
					PopTransparent();
					FSlider(Vars::Aimbot::General::AssistStrength);
					PushTransparent(!(Vars::Aimbot::General::Ignore.Value & Vars::Aimbot::General::IgnoreEnum::Unsimulated));
					{
						FSlider(Vars::Aimbot::General::TickTolerance);
					}
					PopTransparent();
				} EndSection();
				if (Section("Hitscan"))
				{
					FDropdown(Vars::Aimbot::Hitscan::Hitboxes, FDropdownEnum::Left);
					FDropdown(Vars::Aimbot::Hitscan::MultipointHitboxes, FDropdownEnum::Right);
					FDropdown(Vars::Aimbot::Hitscan::Modifiers);
					FSlider(Vars::Aimbot::Hitscan::MultipointScale);
					PushTransparent(!(Vars::Aimbot::Hitscan::Modifiers.Value & Vars::Aimbot::Hitscan::ModifiersEnum::Tapfire));
					{
						FSlider(Vars::Aimbot::Hitscan::TapfireDistance);
					}
					PopTransparent();
				} EndSection();
				if (Vars::Debug::Options.Value)
				{
					if (Section("##Debug Hitscan"))
					{
						FSlider(Vars::Aimbot::Hitscan::BoneSizeSubtract);
						FSlider(Vars::Aimbot::Hitscan::BoneSizeMinimumScale);
					} EndSection();
				}
			}

			TableNextColumn();
			{
				if (Section("Projectile"))
				{
					FDropdown(Vars::Aimbot::Projectile::StrafePrediction, FDropdownEnum::Left);
					FDropdown(Vars::Aimbot::Projectile::SplashPrediction, FDropdownEnum::Right);
					FDropdown(Vars::Aimbot::Projectile::AutoDetonate, FDropdownEnum::Left);
					FDropdown(Vars::Aimbot::Projectile::AutoAirblast, FDropdownEnum::Right);
					FDropdown(Vars::Aimbot::Projectile::Hitboxes, FDropdownEnum::Left);
					FDropdown(Vars::Aimbot::Projectile::Modifiers, FDropdownEnum::Right);
					FSlider(Vars::Aimbot::Projectile::MaxSimulationTime, FSliderEnum::Left);
					PushTransparent(!Vars::Aimbot::Projectile::StrafePrediction.Value);
					{
						FSlider(Vars::Aimbot::Projectile::HitChance, FSliderEnum::Right, Vars::Aimbot::Projectile::HitChance.Value <= 0.f ? "Auto" : "%g%%");
					}
					PopTransparent();
					FSlider(Vars::Aimbot::Projectile::AutodetRadius, FSliderEnum::Left);
					FSlider(Vars::Aimbot::Projectile::SplashRadius, FSliderEnum::Right);
					PushTransparent(!Vars::Aimbot::Projectile::AutoRelease.Value);
					{
						FSlider(Vars::Aimbot::Projectile::AutoRelease);
					}
					PopTransparent();
				} EndSection();
				if (Section("Melee", 8))
				{
					FToggle(Vars::Aimbot::Melee::AutoBackstab, FToggleEnum::Left);
					FToggle(Vars::Aimbot::Melee::IgnoreRazorback, FToggleEnum::Right);
					FToggle(Vars::Aimbot::Melee::SwingPrediction, FToggleEnum::Left);
					FToggle(Vars::Aimbot::Melee::WhipTeam, FToggleEnum::Right);
				} EndSection();
				if (Vars::Debug::Options.Value)
				{
					if (Section("##Debug Melee"))
					{
						FSlider(Vars::Aimbot::Melee::SwingOffset, FSliderEnum::Left);
						FToggle(Vars::Aimbot::Melee::SwingPredictLag, FToggleEnum::Right);
						FToggle(Vars::Aimbot::Melee::BackstabAccountPing, FToggleEnum::Left);
						FToggle(Vars::Aimbot::Melee::BackstabDoubleTest, FToggleEnum::Right);
					} EndSection();
				}
				if (Section("Healing"))
				{
					FDropdown(Vars::Aimbot::Healing::HealPriority);
					FToggle(Vars::Aimbot::Healing::AutoHeal, FToggleEnum::Left);
					FToggle(Vars::Aimbot::Healing::AutoArrow, FToggleEnum::Right);
					if (Vars::Debug::Options.Value)
					{
						FSlider(Vars::Aimbot::Healing::AutoArrowHealthThreshold);
						FSlider(Vars::Aimbot::Healing::AutoArrowCooldown);
						FSlider(Vars::Aimbot::Healing::AutoArrowCriticalThreshold);
						FToggle(Vars::Aimbot::Healing::AutoArrowForceOnCritical, FToggleEnum::Left);
						FToggle(Vars::Aimbot::Healing::AutoArrowAnticipateDamage, FToggleEnum::Right);
						FSlider(Vars::Aimbot::Healing::AutoArrowDangerThreshold);
					}
					FToggle(Vars::Aimbot::Healing::AutoRepair, FToggleEnum::Left);
					FToggle(Vars::Aimbot::Healing::AutoSandvich, FToggleEnum::Right);
					FToggle(Vars::Aimbot::Healing::AutoVaccinator, FToggleEnum::Left);
					FToggle(Vars::Aimbot::Healing::ActivateOnVoice, FToggleEnum::Right);
				} EndSection();
				if (Vars::Debug::Options.Value)
				{
					if (Section("##Debug Healing"))
					{
						FSlider(Vars::Aimbot::Healing::AutoVaccinatorBulletScale);
						FSlider(Vars::Aimbot::Healing::AutoVaccinatorBlastScale);
						FSlider(Vars::Aimbot::Healing::AutoVaccinatorFireScale);
						FToggle(Vars::Aimbot::Healing::AutoVaccinatorFlamethrowerDamageOnly);
					} EndSection();
				}
				if (Section("Crit Hack"))
				{
					FToggle(Vars::CritHack::ForceCrits, FToggleEnum::Left);
					FToggle(Vars::CritHack::AvoidRandomCrits, FToggleEnum::Right);
					FToggle(Vars::CritHack::AlwaysMeleeCrit);
				} EndSection();
			}
			EndTable();
		}
		break;
	}

	case 1:
	default:
	{
		if (BeginTable("AimbotDrawTable", 2))
		{

			TableNextColumn();
			{
				if (Section("FOV Circle"))
				{
					FToggle(Vars::Aimbot::General::FOVCircle);
					FColorPicker(Vars::Colors::FOVCircle);
				} EndSection();
				if (Section("Backtrack"))
				{
					FSlider(Vars::Backtrack::Latency);
					FSlider(Vars::Backtrack::Interp);
					FSlider(Vars::Backtrack::Window);
				} EndSection();
				if (Vars::Debug::Options.Value)
				{
					if (Section("##Debug Backtrack"))
					{
						FSlider(Vars::Backtrack::Offset);
					} EndSection();
				}
				if (Section("Backtrack Visuals"))
				{
					FDropdown(Vars::Visuals::Simulation::PlayerPath, FDropdownEnum::None, -20);
					FColorPicker(Vars::Colors::PlayerPath, FColorPickerEnum::SameLine, {}, { H::Draw.Scale(10), H::Draw.Scale(40) });
					FColorPicker(Vars::Colors::PlayerPathIgnoreZ, FColorPickerEnum::SameLine, {}, { H::Draw.Scale(10), H::Draw.Scale(40) });
					FToggle(Vars::Visuals::Simulation::Timed, FToggleEnum::Left);
					FToggle(Vars::Visuals::Simulation::Box, FToggleEnum::Right);
					FSlider(Vars::Visuals::Simulation::DrawDuration);
				} EndSection();
			}

			TableNextColumn();
			{
				if (Section("Projectile Options"))
				{
					FToggle(Vars::Aimbot::Projectile::UseNoRandomAngles, FToggleEnum::Left);
					FToggle(Vars::Aimbot::Projectile::ForceMaxCharge, FToggleEnum::Right);
					FToggle(Vars::Aimbot::Projectile::SkyShotPrevention);
				} EndSection();
			}
			EndTable();
		}
		break;
	}
	}
}

void CMenu::MenuVisuals(int iTab)
{
	using namespace ImGui;

	switch (iTab)
	{

	case 0:
	{

		static size_t iCurrentGroup = 0;

		if (Section("Groups"))
		{
			static std::string sStaticName;

			PushDisabled(F::Groups.m_vGroups.size() >= sizeof(int) * 8);
			{
				FSDropdown("Name", &sStaticName, {}, FDropdownEnum::Left | FSDropdownEnum::AutoUpdate, -H::Draw.Unscale(FCalcTextSize("CREATE").x) - 36);

				PushDisabled(Disabled || sStaticName.empty());
				{
					if (FButton("Create", FButtonEnum::Fit | FButtonEnum::SameLine, { 0, 40 }))
					{
						F::Groups.m_vGroups.emplace_back(sStaticName);
						sStaticName.clear();

						iCurrentGroup = F::Groups.m_vGroups.size() - 1;
					}
				}
				PopDisabled();
			}
			PopDisabled();

			FDropdown(Vars::ESP::ActiveGroups, FDropdownEnum::Right | FDropdownEnum::Multi);

			PushStyleColor(ImGuiCol_Text, F::Render.Inactive.Value);
			SetCursorPos({ H::Draw.Scale(13), H::Draw.Scale(80) });
			FText("Groups");
			SetCursorPosY(GetCursorPosY() - H::Draw.Scale(5));
			PopStyleColor();

			auto positionToIndex = [](ImVec2 vPos)
				{
					int iIndex = floorf((vPos.y - GetCursorPosY() - H::Draw.Scale(4)) / H::Draw.Scale(36)) * 2
						+ (vPos.x > GetWindowWidth() / 2 ? 1 : 0);
					iIndex = std::clamp(iIndex, 0, int(F::Groups.m_vGroups.size() - 1));
					return iIndex;
				};

			static int iDragging = -1;
			if (!IsMouseDown(ImGuiMouseButton_Left))
				iDragging = -1;
			else if (iDragging != -1)
			{
				int iTo = positionToIndex(GetMousePos() - GetDrawPos());
				if (iDragging != iTo)
				{
					SDK::Output("Dragged", std::format("{} -> {}", iDragging, iTo).c_str(), { 0, 255, 255 }, OUTPUT_CONSOLE | OUTPUT_DEBUG);
					F::Groups.Move(iDragging, iTo);
					iDragging = iTo;
				}
			}

			for (auto it = F::Groups.m_vGroups.begin(); it < F::Groups.m_vGroups.end();)
			{
				int iGroup = std::distance(F::Groups.m_vGroups.begin(), it);
				auto& tGroup = *it;

				ImVec2 vOriginalPos = !(iGroup % 2)
					? ImVec2(GetStyle().WindowPadding.x, GetCursorPosY() + H::Draw.Scale(8))
					: ImVec2(GetWindowWidth() / 2 + GetStyle().WindowPadding.x / 2, GetCursorPosY() - H::Draw.Scale(28));


				float flWidth = GetWindowWidth() / 2 - GetStyle().WindowPadding.x * 1.5f;
				float flHeight = H::Draw.Scale(28);
				ImColor tColor = ColorToVec(tGroup.m_tColor.Lerp(Vars::Menu::Theme::Background.Value, 0.5f, LerpEnum::NoAlpha));
				ImVec2 vDrawPos = GetDrawPos() + vOriginalPos;
				if (iCurrentGroup != iGroup)
					GetWindowDrawList()->AddRectFilled(vDrawPos, { vDrawPos.x + flWidth, vDrawPos.y + flHeight }, tColor, H::Draw.Scale(4));
				else
				{
					ImColor tColor2 = { tColor.Value.x * 1.1f, tColor.Value.y * 1.1f, tColor.Value.z * 1.1f, tColor.Value.w };
					GetWindowDrawList()->AddRectFilled(vDrawPos, { vDrawPos.x + flWidth, vDrawPos.y + flHeight }, tColor2, H::Draw.Scale(4));

					tColor2 = ColorToVec(tGroup.m_tColor.Lerp(Vars::Menu::Theme::Background.Value, 0.25f, LerpEnum::NoAlpha));
					float flInset = H::Draw.Scale(0.5f) - 0.5f;
					GetWindowDrawList()->AddRect({ vDrawPos.x + flInset, vDrawPos.y + flInset }, { vDrawPos.x - flInset + flWidth, vDrawPos.y - flInset + flHeight }, tColor2, H::Draw.Scale(4), ImDrawFlags_None, H::Draw.Scale());
				}


				float flTextWidth = flWidth - H::Draw.Scale(36);
				SetCursorPos({ vOriginalPos.x + H::Draw.Scale(9), vOriginalPos.y + H::Draw.Scale(7) });
				PushTransparent(!(Vars::ESP::ActiveGroups.Value & 1 << iGroup), true);
				{
					FText(TruncateText(tGroup.m_sName, flTextWidth).c_str());
				}
				PopTransparent(1, 1);

				SetCursorPos({ vOriginalPos.x + flWidth - H::Draw.Scale(26), vOriginalPos.y + H::Draw.Scale(2) });
				bool bDelete = IconButton(ICON_MD_DELETE);

				SetCursorPos(vOriginalPos);
				bool bClicked = Button(std::format("##{}", iGroup).c_str(), { flWidth, flHeight });
				bool bPopup = IsItemClicked(ImGuiMouseButton_Right);

				if (bClicked)
					iCurrentGroup = iGroup;
				else if (bPopup)
					OpenPopup(std::format("RightClicked{}", iGroup).c_str());
				else if (iDragging == -1 && IsItemHovered() && IsMouseDown(ImGuiMouseButton_Left))
					iDragging = iGroup;

				if (FBeginPopup(std::format("RightClicked{}", iGroup).c_str()))
				{
					PushStyleVar(ImGuiStyleVar_ItemSpacing, { H::Draw.Scale(8), 0 });

					{
						static std::string sInput = "";

						bool bEnter = FInputText("Name...", sInput, H::Draw.Scale(284), ImGuiInputTextFlags_EnterReturnsTrue);
						if (!IsItemFocused())
							sInput = tGroup.m_sName;
						if (bEnter)
							tGroup.m_sName = sInput;
					}

					PopStyleVar();
					EndPopup();
				}

				if (!bDelete)
					++it;
				else
					it = F::Groups.m_vGroups.erase(it);
			}
		} EndSection();

		if (!F::Groups.m_vGroups.empty()
			&& BeginTable("VisualsESPTable", 2))
		{
			iCurrentGroup = std::clamp(iCurrentGroup, size_t(0), F::Groups.m_vGroups.size() - 1);
			auto& tGroup = F::Groups.m_vGroups[iCurrentGroup];


			TableNextColumn();
			{
				if (Section("Color", 8))
				{
					FColorPicker("Group color", &tGroup.m_tColor, FColorPickerEnum::Left);
					FToggle("Tags override color", &tGroup.m_bTagsOverrideColor, FToggleEnum::Right);
				} EndSection();
				if (Section("Targets"))
				{
					FDropdown("Targets", &tGroup.m_iTargets, { "Players", "Buildings", "Projectiles", "Ragdolls", "Objective", "NPCs", "Health", "Ammo", "Money", "Powerups", "Spellbook", "Bombs", "Gargoyle", "##Divider", "Fake angle", "Viewmodel weapon", "Viewmodel hands" }, {}, FDropdownEnum::Multi);
				} EndSection();
				if (Section("Conditions"))
				{
					FDropdown("Conditions", &tGroup.m_iConditions, { "Enemy", "Team", "BLU", "RED", "##Divider", "Local", "Friends", "Party", "Priority", "Target", "##Divider", "Dormant" }, {}, FDropdownEnum::Multi);
					Divider(H::Draw.Scale(), H::Draw.Scale(8), -H::Draw.Scale());
					PushTransparent(!(tGroup.m_iTargets & TargetsEnum::Players));
					{
						FDropdown("Players", &tGroup.m_iPlayers, { "Scout", "Soldier", "Pyro", "Demoman", "Heavy", "Engineer", "Medic", "Sniper", "Spy", "##Divider", "Invulnerable", "Crits", "Invisible", "Disguise" }, {}, FDropdownEnum::Multi, 0, "All");
					}
					PopTransparent();
					PushTransparent(!(tGroup.m_iTargets & TargetsEnum::Buildings));
					{
						FDropdown("Buildings", &tGroup.m_iBuildings, { "Sentry", "Dispenser", "Teleporter" }, {}, FDropdownEnum::Multi, 0, "All");
					}
					PopTransparent();
					PushTransparent(!(tGroup.m_iTargets & TargetsEnum::Projectiles));
					{
						FDropdown("Projectiles", &tGroup.m_iProjectiles, { "Rocket", "Sticky", "Pipe", "Arrow", "Heal", "Flare", "Fire", "Repair", "Cleaver", "Milk", "Jarate", "Gas", "Bauble", "Baseball", "Energy", "Short circuit", "Meteor shower", "Lightning", "Fireball", "Bomb", "Bats", "Pumpkin", "Monoculus", "Skeleton", "Misc" }, {}, FDropdownEnum::Multi, 0, "All");
					}
					PopTransparent();
				} EndSection();
			}

			TableNextColumn();
			{
				if (Section("ESP"))
				{
					std::vector<const char*> vEntries = { "Name", "Box", "Distance" };
					std::vector<int> vValues = { ESPEnum::Name, ESPEnum::Box, ESPEnum::Distance };
					if (tGroup.m_iTargets & TargetsEnum::Players)
					{
						vEntries.insert(vEntries.end(), { "Bones" });
						vValues.insert(vValues.end(), { ESPEnum::Bones });
					}
					if (tGroup.m_iTargets & (TargetsEnum::Players | TargetsEnum::Buildings))
					{
						vEntries.insert(vEntries.end(), { "Health bar", "Health text" });
						vValues.insert(vValues.end(), { ESPEnum::HealthBar, ESPEnum::HealthText });
					}
					if (tGroup.m_iTargets & TargetsEnum::Players)
					{
						vEntries.insert(vEntries.end(), { "Uber bar", "Uber text", "Class icon", "Class text", "Weapon icon", "Weapon text", "Priority", "Labels", "Buffs", "Debuffs" });
						vValues.insert(vValues.end(), { ESPEnum::UberBar, ESPEnum::UberText, ESPEnum::ClassIcon, ESPEnum::ClassText, ESPEnum::WeaponIcon, ESPEnum::WeaponText, ESPEnum::Priority, ESPEnum::Labels, ESPEnum::Buffs, ESPEnum::Debuffs });
					}
					if (tGroup.m_iTargets & (TargetsEnum::Players | TargetsEnum::Buildings | TargetsEnum::Projectiles | TargetsEnum::Objective))
					{
						vEntries.insert(vEntries.end(), { "Flags" });
						vValues.insert(vValues.end(), { ESPEnum::Flags });
					}
					if (tGroup.m_iTargets & TargetsEnum::Players)
					{
						vEntries.insert(vEntries.end(), { "Lag compensation", "Ping", "KDR", "Velocity", "Aim direction", "Resolver info" });
						vValues.insert(vValues.end(), { ESPEnum::LagCompensation, ESPEnum::Ping, ESPEnum::KDR, ESPEnum::Velocity, ESPEnum::AimDirection, ESPEnum::ResolverInfo });
					}
					if (tGroup.m_iTargets & (TargetsEnum::Buildings | TargetsEnum::Projectiles))
					{
						vEntries.insert(vEntries.end(), { "Owner" });
						vValues.insert(vValues.end(), { ESPEnum::Owner });
					}
					if (tGroup.m_iTargets & TargetsEnum::Buildings)
					{
						vEntries.insert(vEntries.end(), { "Level", "Ammo bars", "Ammo text" });
						vValues.insert(vValues.end(), { ESPEnum::Level, ESPEnum::AmmoBars, ESPEnum::AmmoText });
					}
					if (tGroup.m_iTargets & TargetsEnum::Objective)
					{
						vEntries.insert(vEntries.end(), { "Intel return time" });
						vValues.insert(vValues.end(), { ESPEnum::IntelReturnTime });
					}

					PushTransparent(tGroup.m_iTargets && !(tGroup.m_iTargets & TargetsEnum::ESP));
					{
						FDropdown("Draw", &tGroup.m_iESP, vEntries, vValues, FDropdownEnum::Multi);
					}
					PopTransparent();
				} EndSection();
				if (Section("Chams"))
				{
					if (!tGroup.m_iTargets || tGroup.m_iTargets & TargetsEnum::Occluded)
					{
						FMDropdown("Visible material", &tGroup.m_tChams.Visible, FDropdownEnum::Left);
						FMDropdown("Occluded material", &tGroup.m_tChams.Occluded, FDropdownEnum::Right);
					}
					else
						FMDropdown("Material", &tGroup.m_tChams.Visible);
				} EndSection();
				if (Section("Glow", 8))
				{
					PushTransparent(!tGroup.m_tGlow.Stencil);
					{
						FSlider("Stencil scale", &tGroup.m_tGlow.Stencil, 0, 10, 1, "%i", FSliderEnum::Left | FSliderEnum::Min);
					}
					PopTransparent();
					PushTransparent(!tGroup.m_tGlow.Blur);
					{
						FSlider("Blur scale", &tGroup.m_tGlow.Blur, 0.f, 10.f, 1.f, "%g", FSliderEnum::Right | FSliderEnum::Min | FSliderEnum::Precision);
					}
					PopTransparent();
				} EndSection();
				if (Section("Misc", 8))
				{
					FToggle("Backtrack", &tGroup.m_bBacktrack, FToggleEnum::Left);
					SameLine(GetWindowWidth() - H::Draw.Scale(33));
					if (IconButton(ICON_MD_KEYBOARD_ARROW_DOWN))
						OpenPopup("Backtrack");

					FToggle("Offscreen arrows", &tGroup.m_bOffscreenArrows, FToggleEnum::Left);
					SameLine(GetWindowWidth() - H::Draw.Scale(33));
					if (IconButton(ICON_MD_KEYBOARD_ARROW_DOWN))
						OpenPopup("OffscreenArrows");

					FToggle("Sightlines", &tGroup.m_bSightlines, FToggleEnum::Left);
					SameLine(GetWindowWidth() - H::Draw.Scale(33));
					if (IconButton(ICON_MD_KEYBOARD_ARROW_DOWN))
						OpenPopup("Sightlines");

					FToggle("Pickup timer", &tGroup.m_bPickupTimer);

					SetNextWindowSize({ H::Draw.Scale(300), 0 });
					if (FBeginPopup("Backtrack"))
					{
						SetCursorPosY(GetCursorPosY() - H::Draw.Scale(8));
						FDropdown("##Draw", &tGroup.m_iBacktrackDraw, { "Last", "First", "##Divider", "Always" }, {}, FDropdownEnum::Multi, 0, "All");

						FMDropdown("Material", &tGroup.m_vBacktrackChams, FDropdownEnum::Left);
						SetCursorPos({ GetWindowWidth() / 2 + GetStyle().WindowPadding.x / 2, GetCursorPosY() - H::Draw.Scale(32) });
						FToggle("Ignore Z", &tGroup.m_iBacktrackDraw, BacktrackEnum::IgnoreZ, FToggleEnum::Left);

						SetCursorPosY(GetCursorPosY() + H::Draw.Scale(8));
						PushTransparent(!tGroup.m_tBacktrackGlow.Stencil);
						{
							FSlider("Stencil scale## Backtrack", &tGroup.m_tBacktrackGlow.Stencil, 0, 10, 1, "%i", FSliderEnum::Left | FSliderEnum::Min);
						}
						PopTransparent();
						PushTransparent(!tGroup.m_tBacktrackGlow.Blur);
						{
							FSlider("Blur scale## Backtrack", &tGroup.m_tBacktrackGlow.Blur, 0.f, 10.f, 1.f, "%g", FSliderEnum::Right | FSliderEnum::Min | FSliderEnum::Precision);
						}
						PopTransparent();

						EndPopup();
					}

					SetNextWindowSize({ H::Draw.Scale(300), 0 });
					if (FBeginPopup("OffscreenArrows"))
					{
						FSlider("Offset", &tGroup.m_iOffscreenArrowsOffset, 0, 1000, 25, "%i", FSliderEnum::Precision);
						FSlider("Max distance", &tGroup.m_flOffscreenArrowsMaxDistance, 0.f, 5000.f, 50.f, "%g", FSliderEnum::Min | FSliderEnum::Precision);

						EndPopup();
					}

					SetNextWindowSize({ H::Draw.Scale(300), 0 });
					if (FBeginPopup("Sightlines"))
					{
						FToggle("Ignore Z", &tGroup.m_bSightlinesIgnoreZ);

						EndPopup();
					}
				} EndSection();
			}
			EndTable();
		}

		if (Section("ESP Settings"))
		{

			FToggle(Vars::Visuals::ESP::LODEnabled, FToggleEnum::Left);
			FToggle(Vars::Visuals::ESP::FadeEnabled, FToggleEnum::Right);
			FSlider(Vars::Visuals::ESP::LODStartDistance, FSliderEnum::Left);
			FSlider(Vars::Visuals::ESP::LODEndDistance, FSliderEnum::Right);
			FSlider(Vars::Visuals::ESP::FadeStartDistance, FSliderEnum::Left);
			FSlider(Vars::Visuals::ESP::FadeEndDistance, FSliderEnum::Right);
			Divider();

			FSlider(Vars::Visuals::ESP::MaxEntities, FSliderEnum::Left);
			FToggle(Vars::Visuals::ESP::SkipOccluded, FToggleEnum::Right);
			FToggle(Vars::Visuals::ESP::TextShadow, FToggleEnum::Left);
			FSlider(Vars::Visuals::ESP::TextScale, FSliderEnum::Right);
			Divider();

			FColorPicker(Vars::Visuals::ESP::NameColor, FColorPickerEnum::Left);
			FColorPicker(Vars::Visuals::ESP::DistanceColor, FColorPickerEnum::Right);
			FColorPicker(Vars::Visuals::ESP::ConditionColor);
		} EndSection();
		break;
	}

	case 1:
	{
		if (BeginTable("VisualsMiscTable", 2))
		{

			TableNextColumn();
			{
				if (Section("UI"))
				{
					FDropdown(Vars::Visuals::UI::StreamerMode, FDropdownEnum::Left);
					FDropdown(Vars::Visuals::UI::ChatTags, FDropdownEnum::Right, -10);
					FColorPicker(Vars::Colors::Local, FColorPickerEnum::SameLine, {}, { H::Draw.Scale(10), H::Draw.Scale(40) });
					PushTransparent(!Vars::Visuals::UI::FieldOfView.Value);
					{
						FSlider(Vars::Visuals::UI::FieldOfView);
					}
					PopTransparent();
					PushTransparent(!Vars::Visuals::UI::ZoomFieldOfView.Value);
					{
						FSlider(Vars::Visuals::UI::ZoomFieldOfView);
					}
					PopTransparent();

					FToggle(Vars::Visuals::UI::RevealScoreboard, FToggleEnum::Left);
					FToggle(Vars::Visuals::UI::ScoreboardUtility, FToggleEnum::Right);
					FToggle(Vars::Visuals::UI::ScoreboardColors, FToggleEnum::Left);
					FToggle(Vars::Visuals::UI::CleanScreenshots, FToggleEnum::Right);
				} EndSection();
				if (Section("Thirdperson", 8))
				{
					FToggle(Vars::Visuals::Thirdperson::Enabled, FToggleEnum::Left);
					FToggle(Vars::Visuals::Thirdperson::Crosshair, FToggleEnum::Right);
					FSlider(Vars::Visuals::Thirdperson::Distance);
					FSlider(Vars::Visuals::Thirdperson::Right);
					FSlider(Vars::Visuals::Thirdperson::Up);
				} EndSection();
				if (Vars::Debug::Options.Value)
				{
					if (Section("##Debug"))
					{
						FToggle(Vars::Visuals::Thirdperson::Scale, FToggleEnum::Left);
						FToggle(Vars::Visuals::Thirdperson::Collide, FToggleEnum::Right);
					} EndSection();
				}
				if (Section("Effects"))
				{


					FSDropdown(Vars::Visuals::Effects::BulletTracer, FDropdownEnum::Left);
					FSDropdown(Vars::Visuals::Effects::CritTracer, FDropdownEnum::Right);
					FSDropdown(Vars::Visuals::Effects::MedigunBeam, FDropdownEnum::Left);
					FSDropdown(Vars::Visuals::Effects::MedigunCharge, FDropdownEnum::Right);
					FSDropdown(Vars::Visuals::Effects::ProjectileTrail, FDropdownEnum::Left);
					FDropdown(Vars::Visuals::Effects::SpellFootsteps, FDropdownEnum::Right, -10);
					FColorPicker(Vars::Colors::SpellFootstep, FColorPickerEnum::SameLine | FColorPickerEnum::NoTooltip, {}, { H::Draw.Scale(10), H::Draw.Scale(40) });
					FDropdown(Vars::Visuals::Effects::RagdollEffects);
					FToggle(Vars::Visuals::Effects::DrawIconsThroughWalls);
					FToggle(Vars::Visuals::Effects::DrawDamageNumbersThroughWalls);
				} EndSection();
				if (Section("Kill Effects"))
				{
					FToggle(Vars::KillEffects::Enabled);
					FDropdown(Vars::KillEffects::Type);
					FToggle(Vars::KillEffects::Gradient, FToggleEnum::Left);
					FToggle(Vars::KillEffects::OnHeadshot, FToggleEnum::Right);
					FColorPicker(Vars::KillEffects::Color1, FColorPickerEnum::Left);
					FColorPicker(Vars::KillEffects::Color2, FColorPickerEnum::Right);
					FColorPicker(Vars::KillEffects::HeadshotColor);
					FSlider(Vars::KillEffects::Duration);
					FSlider(Vars::KillEffects::BeamWidth, FSliderEnum::Left);
					FSlider(Vars::KillEffects::RingRadius, FSliderEnum::Right);
					FToggle(Vars::KillEffects::RingExpand, FToggleEnum::Left);
					FSlider(Vars::KillEffects::FlashIntensity, FSliderEnum::Right);
					FToggle(Vars::KillEffects::ShowKillCount);
					FSlider(Vars::KillEffects::KillCountFade);
				} EndSection();
				if (Section("HUD Extras"))
				{
					FToggle(Vars::HUD::Speedometer::Enabled, FToggleEnum::Left);
					FDropdown(Vars::HUD::Speedometer::Style, FDropdownEnum::Right);
					FToggle(Vars::HUD::Speedometer::ShowVertical, FToggleEnum::Left);
					FToggle(Vars::HUD::Speedometer::ColorBySpeed, FToggleEnum::Right);
					Divider();
					FToggle(Vars::HUD::DamageLog::Enabled, FToggleEnum::Left);
					FSlider(Vars::HUD::DamageLog::MaxEntries, FSliderEnum::Right);
					FSlider(Vars::HUD::DamageLog::FadeTime, FSliderEnum::Left);
					FToggle(Vars::HUD::DamageLog::ShowDealt, FToggleEnum::Left);
					FToggle(Vars::HUD::DamageLog::ShowReceived, FToggleEnum::Right);
					Divider();
					FToggle(Vars::HUD::SessionStats::Enabled);
					FToggle(Vars::HUD::SessionStats::ShowKills, FToggleEnum::Left);
					FToggle(Vars::HUD::SessionStats::ShowDeaths, FToggleEnum::Right);
					FToggle(Vars::HUD::SessionStats::ShowKDR, FToggleEnum::Left);
					FToggle(Vars::HUD::SessionStats::ShowDamage, FToggleEnum::Right);
					FToggle(Vars::HUD::SessionStats::ShowHeadshots);
					Divider();
					FToggle(Vars::HUD::Crosshair::Enabled, FToggleEnum::Left);
					FDropdown(Vars::HUD::Crosshair::Style, FDropdownEnum::Right);
					FSlider(Vars::HUD::Crosshair::Size, FSliderEnum::Left);
					FSlider(Vars::HUD::Crosshair::Gap, FSliderEnum::Right);
					FSlider(Vars::HUD::Crosshair::Thickness, FSliderEnum::Left);
					FColorPicker(Vars::HUD::Crosshair::Color, FColorPickerEnum::Left);
					FToggle(Vars::HUD::Crosshair::Outline, FToggleEnum::Left);
					FColorPicker(Vars::HUD::Crosshair::OutlineColor, FColorPickerEnum::Right);
					FToggle(Vars::HUD::Crosshair::Dynamic, FToggleEnum::Left);
					FSlider(Vars::HUD::Crosshair::DynamicScale, FSliderEnum::Right);

					PushTransparent(Vars::HUD::Crosshair::Style.Value != Vars::HUD::Crosshair::StyleEnum::Image);
					{
						FInputText("Image file", Vars::HUD::Crosshair::ImagePath.Value);
						FSlider(Vars::HUD::Crosshair::ImageScale, FSliderEnum::Left);
						FSlider(Vars::HUD::Crosshair::ImageOpacity, FSliderEnum::Right);
						FToggle(Vars::HUD::Crosshair::ImageTint);
					}
					PopTransparent();
					Divider();

					FToggle(Vars::HUD::SpectatorWarning::Enabled, FToggleEnum::Left);
					FToggle(Vars::HUD::SpectatorWarning::ShowCount, FToggleEnum::Right);
					FToggle(Vars::HUD::SpectatorWarning::ShowNames, FToggleEnum::Left);
					FToggle(Vars::HUD::SpectatorWarning::FlashWarning, FToggleEnum::Right);
					FColorPicker(Vars::HUD::SpectatorWarning::WarningColor);
					Divider();

					FToggle(Vars::HUD::KeybindDisplay::Enabled, FToggleEnum::Left);
					FToggle(Vars::HUD::KeybindDisplay::ShowInactive, FToggleEnum::Right);
					FToggle(Vars::HUD::KeybindDisplay::ShowKeys, FToggleEnum::Left);
					FToggle(Vars::HUD::KeybindDisplay::Compact, FToggleEnum::Right);
					FSlider(Vars::HUD::KeybindDisplay::MaxDisplay);
					Divider();

					FToggle(Vars::HUD::VelocityGraph::Enabled, FToggleEnum::Left);
					FToggle(Vars::HUD::VelocityGraph::ShowPeakSpeed, FToggleEnum::Right);
					FToggle(Vars::HUD::VelocityGraph::ShowAvgSpeed, FToggleEnum::Left);
					FSlider(Vars::HUD::VelocityGraph::Width, FSliderEnum::Left);
					FSlider(Vars::HUD::VelocityGraph::Height, FSliderEnum::Right);
					FSlider(Vars::HUD::VelocityGraph::MaxSpeed);
					FColorPicker(Vars::HUD::VelocityGraph::GraphColor, FColorPickerEnum::Left);
					FColorPicker(Vars::HUD::VelocityGraph::PeakColor, FColorPickerEnum::Right);
					Divider();

					FToggle(Vars::HUD::TargetInfo::Enabled);
					FToggle(Vars::HUD::TargetInfo::ShowHealth, FToggleEnum::Left);
					FToggle(Vars::HUD::TargetInfo::ShowClass, FToggleEnum::Right);
					FToggle(Vars::HUD::TargetInfo::ShowDistance, FToggleEnum::Left);
					FToggle(Vars::HUD::TargetInfo::ShowWeapon, FToggleEnum::Right);
					FToggle(Vars::HUD::TargetInfo::ShowConditions, FToggleEnum::Left);
					FToggle(Vars::HUD::TargetInfo::ShowPriority, FToggleEnum::Right);
				} EndSection();
			}

			TableNextColumn();
			{
				if (Section("Removals", 8))
				{
					FToggle(Vars::Visuals::Removals::Interpolation, FToggleEnum::Left);
					PushTransparent(Vars::Visuals::Removals::Interpolation.Value);
					{
						FToggle(Vars::Visuals::Removals::Lerp, FToggleEnum::Right);
					}
					PopTransparent();
					FToggle(Vars::Visuals::Removals::Disguises, FToggleEnum::Left);
					FToggle(Vars::Visuals::Removals::Taunts, FToggleEnum::Right);
					FToggle(Vars::Visuals::Removals::Scope, FToggleEnum::Left);
					FToggle(Vars::Visuals::Removals::PostProcessing, FToggleEnum::Right);
					FToggle(Vars::Visuals::Removals::ScreenOverlays, FToggleEnum::Left);
					FToggle(Vars::Visuals::Removals::ScreenEffects, FToggleEnum::Right);
					FToggle(Vars::Visuals::Removals::ViewPunch, FToggleEnum::Left);
					FToggle(Vars::Visuals::Removals::AngleForcing, FToggleEnum::Right);
					FToggle(Vars::Visuals::Removals::Ragdolls, FToggleEnum::Left);
					FToggle(Vars::Visuals::Removals::Gibs, FToggleEnum::Right);
					FToggle(Vars::Visuals::Removals::MOTD, FToggleEnum::Left);
				} EndSection();
				if (Section("Viewmodel", 8))
				{
					FToggle(Vars::Visuals::Viewmodel::CrosshairAim, FToggleEnum::Left);
					FToggle(Vars::Visuals::Viewmodel::ViewmodelAim, FToggleEnum::Right);
					FSlider(Vars::Visuals::Viewmodel::OffsetX, FSliderEnum::Left);
					FSlider(Vars::Visuals::Viewmodel::Pitch, FSliderEnum::Right);
					FSlider(Vars::Visuals::Viewmodel::OffsetY, FSliderEnum::Left);
					FSlider(Vars::Visuals::Viewmodel::Yaw, FSliderEnum::Right);
					FSlider(Vars::Visuals::Viewmodel::OffsetZ, FSliderEnum::Left);
					FSlider(Vars::Visuals::Viewmodel::Roll, FSliderEnum::Right);
					PushTransparent(!Vars::Visuals::Viewmodel::SwayScale.Value || !Vars::Visuals::Viewmodel::SwayInterp.Value);
					{
						FSlider(Vars::Visuals::Viewmodel::SwayScale, FSliderEnum::Left);
						FSlider(Vars::Visuals::Viewmodel::SwayInterp, FSliderEnum::Right);
					}
					PopTransparent();
				} EndSection();
				if (Section("World"))
				{
					FDropdown(Vars::Visuals::World::Modulations);
					FSDropdown(Vars::Visuals::World::WorldTexture, FDropdownEnum::Left);
					FSDropdown(Vars::Visuals::World::SkyboxChanger, FDropdownEnum::Right);
					PushTransparent(!(Vars::Visuals::World::Modulations.Value & Vars::Visuals::World::ModulationsEnum::World));
					{
						FColorPicker(Vars::Colors::WorldModulation, FColorPickerEnum::Left);
					}
					PopTransparent();
					PushTransparent(!(Vars::Visuals::World::Modulations.Value & Vars::Visuals::World::ModulationsEnum::Sky));
					{
						FColorPicker(Vars::Colors::SkyModulation, FColorPickerEnum::Right);
					}
					PopTransparent();
					PushTransparent(!(Vars::Visuals::World::Modulations.Value & Vars::Visuals::World::ModulationsEnum::Prop));
					{
						FColorPicker(Vars::Colors::PropModulation, FColorPickerEnum::Left);
					}
					PopTransparent();
					PushTransparent(!(Vars::Visuals::World::Modulations.Value & Vars::Visuals::World::ModulationsEnum::Particle));
					{
						FColorPicker(Vars::Colors::ParticleModulation, FColorPickerEnum::Right);
					}
					PopTransparent();
					PushTransparent(!(Vars::Visuals::World::Modulations.Value & Vars::Visuals::World::ModulationsEnum::Fog));
					{
						FColorPicker(Vars::Colors::FogModulation, FColorPickerEnum::Left);
					}
					PopTransparent();
					FToggle(Vars::Visuals::World::NearPropFade, FToggleEnum::Left);
					FToggle(Vars::Visuals::World::NoPropFade, FToggleEnum::Right);

					Divider();


					FToggle(Vars::Visuals::World::NightMode, FToggleEnum::Left);
					FToggle(Vars::Visuals::World::Fullbright, FToggleEnum::Right);
					PushTransparent(!Vars::Visuals::World::NightMode.Value);
					FSlider(Vars::Visuals::World::NightModeIntensity);
					PopTransparent();

					FToggle(Vars::Visuals::World::PropTransparency, FToggleEnum::Left);
					FToggle(Vars::Visuals::World::PropWireframe, FToggleEnum::Right);

					Divider();


					FToggle(Vars::Visuals::World::FogOverride);
					PushTransparent(!Vars::Visuals::World::FogOverride.Value);
					FSlider(Vars::Visuals::World::FogStart, FSliderEnum::Left);
					FSlider(Vars::Visuals::World::FogEnd, FSliderEnum::Right);
					FSlider(Vars::Visuals::World::FogDensity);
					PopTransparent();


					FToggle(Vars::Visuals::World::SkyColorOverride);
					PushTransparent(!Vars::Visuals::World::SkyColorOverride.Value);
					FColorPicker(Vars::Visuals::World::SkyColor);
					PopTransparent();

					Divider();


					FToggle(Vars::Visuals::World::DrawSkybox, FToggleEnum::Left);
					FToggle(Vars::Visuals::World::DrawWorld, FToggleEnum::Right);
					FToggle(Vars::Visuals::World::DrawStaticProps);
				} EndSection();
				if (Section("Visual Effects"))
				{

					FToggle(Vars::VisualFX::Glow::RainbowEnabled, FToggleEnum::Left);
					FToggle(Vars::VisualFX::Glow::PulsingEnabled, FToggleEnum::Right);
					PushTransparent(!Vars::VisualFX::Glow::RainbowEnabled.Value);
					FSlider(Vars::VisualFX::Glow::RainbowSpeed, FSliderEnum::Left);
					FSlider(Vars::VisualFX::Glow::RainbowSaturation, FSliderEnum::Right);
					PopTransparent();
					PushTransparent(!Vars::VisualFX::Glow::PulsingEnabled.Value);
					FSlider(Vars::VisualFX::Glow::PulsingSpeed, FSliderEnum::Left);
					FSlider(Vars::VisualFX::Glow::PulsingMinAlpha, FSliderEnum::Right);
					PopTransparent();
					Divider();

					FDropdown(Vars::VisualFX::ESP::HealthBarStyle, FDropdownEnum::Left);
					FDropdown(Vars::VisualFX::ESP::BoxStyle, FDropdownEnum::Right);
					FSlider(Vars::VisualFX::ESP::SkeletonThickness, FSliderEnum::Left);
					FToggle(Vars::VisualFX::ESP::SkeletonGlow, FToggleEnum::Right);
					Divider();

					FToggle(Vars::VisualFX::Chams::RainbowEnabled, FToggleEnum::Left);
					FToggle(Vars::VisualFX::Chams::PulsingEnabled, FToggleEnum::Right);
					PushTransparent(!Vars::VisualFX::Chams::RainbowEnabled.Value);
					FSlider(Vars::VisualFX::Chams::RainbowSpeed);
					PopTransparent();
					PushTransparent(!Vars::VisualFX::Chams::PulsingEnabled.Value);
					FSlider(Vars::VisualFX::Chams::PulsingSpeed);
					PopTransparent();
					FToggle(Vars::VisualFX::Chams::WireframeOverlay);
				} EndSection();
			}
			EndTable();
		}
		break;
	}

	case 2:
	{

		if (BeginTable("RadarTable", 2))
		{

			TableNextColumn();
			{
				if (Section("Main", 8))
				{
					FToggle(Vars::Radar::Main::Enabled, FToggleEnum::Left);
					FDropdown(Vars::Radar::Main::Style, FDropdownEnum::Right);
					FSlider(Vars::Radar::Main::Range, FSliderEnum::Left);
					FToggle(Vars::Radar::Main::AlwaysDraw, FToggleEnum::Right);
					FSlider(Vars::Radar::Main::Scale, FSliderEnum::Left);
					FSlider(Vars::Radar::Main::BackAlpha, FSliderEnum::Right);
					FSlider(Vars::Radar::Main::LineAlpha, FSliderEnum::Left);
					AddResizableDraggable("Radar window", Vars::Radar::Main::Window);
				} EndSection();
				if (Section("Players", 8))
				{
					FToggle(Vars::Radar::Players::Enabled, FToggleEnum::Left);
					FSlider(Vars::Radar::Players::IconSize, FSliderEnum::Right);
					FDropdown(Vars::Radar::Players::IconType, FDropdownEnum::Left);
					FDropdown(Vars::Radar::Players::Draw, FDropdownEnum::Right | FDropdownEnum::Multi);
					FToggle(Vars::Radar::Players::Background, FToggleEnum::Left);
					FToggle(Vars::Radar::Players::Health, FToggleEnum::Right);
					FToggle(Vars::Radar::Players::Height, FToggleEnum::Left);
				} EndSection();
			}

			TableNextColumn();
			{
				if (Section("World", 8))
				{
					FToggle(Vars::Radar::World::Enabled, FToggleEnum::Left);
					FSlider(Vars::Radar::World::IconSize, FSliderEnum::Right);
					FDropdown(Vars::Radar::World::Draw, FDropdownEnum::Left | FDropdownEnum::Multi);
					FToggle(Vars::Radar::World::Background, FToggleEnum::Right);
				} EndSection();
				if (Section("Buildings", 8))
				{
					FToggle(Vars::Radar::Buildings::Enabled, FToggleEnum::Left);
					FSlider(Vars::Radar::Buildings::IconSize, FSliderEnum::Right);
					FDropdown(Vars::Radar::Buildings::Draw, FDropdownEnum::Left | FDropdownEnum::Multi);
					FToggle(Vars::Radar::Buildings::Background, FToggleEnum::Right);
					FToggle(Vars::Radar::Buildings::Health, FToggleEnum::Left);
				} EndSection();
				if (Section("Colors", 8))
				{
					FColorPicker(Vars::Colors::Halloween, FColorPickerEnum::Left);
					FColorPicker(Vars::Colors::Powerup, FColorPickerEnum::Right);
					FColorPicker(Vars::Colors::Money, FColorPickerEnum::Left);
					FColorPicker(Vars::Colors::Ammo, FColorPickerEnum::Right);
					FColorPicker(Vars::Colors::Health, FColorPickerEnum::Left);
				} EndSection();
			}
			EndTable();
		}
		break;
	}

	case 3:
	{
		if (BeginTable("MenuTable", 2))
		{

			TableNextColumn();
			{
				if (Section("Settings", 8))
				{

					FColorPicker(Vars::Menu::Theme::Accent, FColorPickerEnum::Left);
					FColorPicker(Vars::Menu::Theme::Background, FColorPickerEnum::Right);
					FColorPicker(Vars::Menu::Theme::Active, FColorPickerEnum::Left);
					FColorPicker(Vars::Menu::Theme::Inactive, FColorPickerEnum::Right);


					FColorPicker(Vars::Colors::WatermarkStats, FColorPickerEnum::Left);
					FColorPicker(Vars::Colors::WatermarkExtra, FColorPickerEnum::Right);

					FToggle(Vars::Menu::Theme::RGBEnabled, FToggleEnum::Left);


					{
						int speed = Vars::Menu::Theme::RGBMode.Value;
						if (FSlider("RGB speed", &speed, 0, 100, 1, "%i", FSliderEnum::Right))
							Vars::Menu::Theme::RGBMode.Value = speed;
					}


					FToggle(Vars::Menu::Watermark, FToggleEnum::Left);
					FDropdown(Vars::Menu::WatermarkPosition, FDropdownEnum::Right);
					FToggle(Vars::Menu::WatermarkShowSteamName, FToggleEnum::Left);
					FToggle(Vars::Menu::WatermarkShowSteamID,   FToggleEnum::Right);
					FToggle(Vars::Menu::WatermarkShowSpeed,     FToggleEnum::Left);
					FToggle(Vars::Menu::WatermarkPanelMode,     FToggleEnum::Right);
					FToggle(Vars::Menu::WatermarkShowMap,       FToggleEnum::Left);
					FToggle(Vars::Menu::WatermarkShowClass,     FToggleEnum::Right);
					FToggle(Vars::Menu::WatermarkShowTickrate,  FToggleEnum::Left);

					FSDropdown(Vars::Menu::CheatTitle, FDropdownEnum::Left);
					FSDropdown(Vars::Menu::CheatTag, FDropdownEnum::Right);
					FKeybind(Vars::Menu::PrimaryKey, FButtonEnum::Left,
						{ Vars::Menu::SecondaryKey[DEFAULT_BIND], VK_LBUTTON, VK_RBUTTON });
					FKeybind(Vars::Menu::SecondaryKey, FButtonEnum::Right | FButtonEnum::SameLine,
						{ Vars::Menu::PrimaryKey[DEFAULT_BIND], VK_LBUTTON, VK_RBUTTON });
				} EndSection();
			}


			TableNextColumn();
			{
				if (Section("Indicators"))
				{
					FDropdown(Vars::Menu::Indicators);
					if (FSlider(Vars::Menu::Scale))
						H::Fonts.Reload(Vars::Menu::Scale[DEFAULT_BIND]);
					FToggle(Vars::Menu::CheapText);


					using namespace ImGui;
					int& indBits = Vars::Menu::Indicators.Value;
					bool bSeedPanel   = (indBits & Vars::Menu::IndicatorsEnum::SeedPrediction) != 0;
					bool bLatencyPanel = (indBits & Vars::Menu::IndicatorsEnum::LatencyPanel) != 0;

					if (Checkbox("Seed prediction panel", &bSeedPanel))
					{
						if (bSeedPanel)
							indBits |= Vars::Menu::IndicatorsEnum::SeedPrediction;
						else
							indBits &= ~Vars::Menu::IndicatorsEnum::SeedPrediction;
					}

					if (Checkbox("Latency panel (replaces ping)", &bLatencyPanel))
					{
						if (bLatencyPanel)
						{
							indBits |= Vars::Menu::IndicatorsEnum::LatencyPanel;

							indBits &= ~Vars::Menu::IndicatorsEnum::Ping;
						}
						else
						{
							indBits &= ~Vars::Menu::IndicatorsEnum::LatencyPanel;
						}
					}
				} EndSection();
				if (Vars::Debug::Options.Value)
				{
					if (Section("##Debug"))
					{
						FColorPicker(Vars::Colors::IndicatorGood, FColorPickerEnum::Left);
						FColorPicker(Vars::Colors::IndicatorTextGood, FColorPickerEnum::Right);
						FColorPicker(Vars::Colors::IndicatorBad, FColorPickerEnum::Left);
						FColorPicker(Vars::Colors::IndicatorTextBad, FColorPickerEnum::Right);
						FColorPicker(Vars::Colors::IndicatorMid, FColorPickerEnum::Left);
						FColorPicker(Vars::Colors::IndicatorTextMid, FColorPickerEnum::Right);
						FColorPicker(Vars::Colors::IndicatorMisc, FColorPickerEnum::Left);
						FColorPicker(Vars::Colors::IndicatorTextMisc, FColorPickerEnum::Right);
					} EndSection();
				}
			}

			EndTable();
		}
		break;
	}
	}
}

void CMenu::MenuMisc(int iTab)
{
	using namespace ImGui;

	switch (iTab)
	{

	case 0:
	{
		if (BeginTable("MiscTable", 2))
		{

			TableNextColumn();
			{


				if (Section("Automation"))
				{
					FDropdown(Vars::Misc::Automation::AntiBackstab);
					FToggle(Vars::Misc::Automation::AntiAFK, FToggleEnum::Left);
					FToggle(Vars::Misc::Automation::AntiAutobalance, FToggleEnum::Right);
					FToggle(Vars::Misc::Automation::TauntControl, FToggleEnum::Left);
					FToggle(Vars::Misc::Automation::KartControl, FToggleEnum::Right);
					FToggle(Vars::Misc::Automation::AutoF2Ignored, FToggleEnum::Left);
					FToggle(Vars::Misc::Automation::AutoF1Priority, FToggleEnum::Right);
					FToggle(Vars::Misc::Automation::DisguiseAfterBackstab, FToggleEnum::Left);
					FToggle(Vars::Misc::Automation::AutoDisguiseIfUndisguised, FToggleEnum::Right);
					FToggle(Vars::Misc::Automation::AcceptItemDrops, FToggleEnum::Left);
					FDropdown(Vars::Misc::Automation::DisguiseClass, FDropdownEnum::Right);
					FToggle(Vars::Misc::Automation::AutoReport);
					Divider();

					FDropdown(Vars::Misc::Automation::AutoDuel);
					PushTransparent(Vars::Misc::Automation::AutoDuel.Value == 0);
					FToggle(Vars::Misc::Automation::AutoDuelOnlyFriends, FToggleEnum::Left);
					FToggle(Vars::Misc::Automation::AutoDuelOnlyPriority, FToggleEnum::Right);
					PopTransparent();
					Divider();

					FToggle(Vars::Misc::Automation::AutoTaunt);
					PushTransparent(!Vars::Misc::Automation::AutoTaunt.Value);
					FSlider(Vars::Misc::Automation::AutoTauntDelay);
					FToggle(Vars::Misc::Automation::AutoTauntOnlyBackstab, FToggleEnum::Left);
					FToggle(Vars::Misc::Automation::AutoTauntOnlyHeadshot, FToggleEnum::Right);
					PopTransparent();
				} EndSection();
				if (Section("Mann vs. Machine", 8))
				{
					FToggle(Vars::Misc::MannVsMachine::InstantRespawn, FToggleEnum::Left);
					FToggle(Vars::Misc::MannVsMachine::InstantRevive, FToggleEnum::Right);
					FToggle(Vars::Misc::MannVsMachine::AllowInspect, FToggleEnum::Left);
					FToggle(Vars::Misc::MannVsMachine::BuyBot, FToggleEnum::Right);
					PushTransparent(!Vars::Misc::MannVsMachine::BuyBot.Value);
					{
						FSlider(Vars::Misc::MannVsMachine::MaxCash);
					}
					PopTransparent();
				} EndSection();
				if (Section("Clan Tag"))
				{
					FToggle(Vars::Misc::ClanTag::Enabled);
					FTooltip("NOTE: Valve removed clan tag support from TF2. This may not work.");
					PushTransparent(!Vars::Misc::ClanTag::Enabled.Value);
					FDropdown(Vars::Misc::ClanTag::Mode);
					FInputText("Tag text", Vars::Misc::ClanTag::Text.Value);
					FSlider(Vars::Misc::ClanTag::Speed);
					FToggle(Vars::Misc::ClanTag::ClearOnDisable);
					PopTransparent();
				} EndSection();
			}

			TableNextColumn();
			{

				if (Section("Exploits", 15))
				{
					FToggle(Vars::Misc::Exploits::PureBypass, FToggleEnum::Left);
					FToggle(Vars::Misc::Exploits::CheatsBypass, FToggleEnum::Right);
					FToggle(Vars::Misc::Exploits::EquipRegionUnlock, FToggleEnum::Left);
					FToggle(Vars::Misc::Exploits::BackpackExpander, FToggleEnum::Right);
					FToggle(Vars::Misc::Exploits::BreakShootSound, FToggleEnum::Left);
					FTooltip("breaks weapon shoot sound by switching weapons (soldier only)");
					FToggle(Vars::Misc::Exploits::PingReducer, FToggleEnum::Right);
					FToggle(Vars::Misc::Exploits::NoisemakerSpam, FToggleEnum::Left);
					PushTransparent(!Vars::Misc::Exploits::PingReducer.Value);
					{
						FSlider(Vars::Misc::Exploits::PingTarget);
					}
					PopTransparent();
				} EndSection();
				if (Section("Game", 8))
				{
					FToggle(Vars::Misc::Game::AntiCheatCompatibility, FToggleEnum::Left);
					FToggle(Vars::Misc::Game::F2PChatBypass, FToggleEnum::Right);
					FToggle(Vars::Misc::Game::NetworkFix, FToggleEnum::Left);
					FToggle(Vars::Misc::Game::SetupBonesOptimization, FToggleEnum::Right);
					FToggle(Vars::Misc::Game::GetScammed, FToggleEnum::Left);
				} EndSection();

				if (Vars::Debug::Options.Value)
				{
					if (Section("##Debug AntiCheat"))
					{
						FToggle(Vars::Misc::Game::AntiCheatCritHack);
					} EndSection();
				}
				if (Section("Queueing"))
				{
					FDropdown(Vars::Misc::Queueing::ForceRegions);
					FToggle(Vars::Misc::Queueing::FreezeQueue, FToggleEnum::Left);
					FToggle(Vars::Misc::Queueing::AutoCasualQueue, FToggleEnum::Right);
				} EndSection();
			}
			EndTable();
		}
		break;
	}

	case 1:
	{
		if (BeginTable("HvHTable", 2))
		{

			TableNextColumn();
			{
				if (Section("Doubletap", 8))
				{
					FToggle(Vars::Doubletap::Doubletap, FToggleEnum::Left);
					FToggle(Vars::Doubletap::Warp, FToggleEnum::Right);
					FToggle(Vars::Doubletap::RechargeTicks, FToggleEnum::Left);
					FToggle(Vars::Doubletap::AntiWarp, FToggleEnum::Right);
					FSlider(Vars::Doubletap::TickLimit, FSliderEnum::Left);
					FSlider(Vars::Doubletap::WarpRate, FSliderEnum::Right);
					FSlider(Vars::Doubletap::RechargeLimit, FSliderEnum::Left);
					FSlider(Vars::Doubletap::PassiveRecharge, FSliderEnum::Right);
				} EndSection();
				if (Section("Fakelag"))
				{
					FDropdown(Vars::Fakelag::Fakelag, FSliderEnum::Left);
					FDropdown(Vars::Fakelag::Options, FDropdownEnum::Right);
					PushTransparent(Vars::Fakelag::Fakelag.Value != Vars::Fakelag::FakelagEnum::Plain);
					{
						FSlider(Vars::Fakelag::PlainTicks, FSliderEnum::Left);
					}
					PopTransparent();
					PushTransparent(Vars::Fakelag::Fakelag.Value != Vars::Fakelag::FakelagEnum::Random);
					{
						FSlider(Vars::Fakelag::RandomTicks, FSliderEnum::Right);
					}
					PopTransparent();
					FToggle(Vars::Fakelag::UnchokeOnAttack, FToggleEnum::Left);
					FToggle(Vars::Fakelag::RetainBlastJump, FToggleEnum::Right);
				} EndSection();
				if (Vars::Debug::Options.Value)
				{
					if (Section("##Debug Fakelag"))
					{
						FToggle(Vars::Fakelag::RetainSoldierOnly);
					} EndSection();
				}
			}

			TableNextColumn();
			{
				if (Section("Auto Peek", 8))
				{
					FToggle(Vars::AutoPeek::Enabled);
				} EndSection();
				if (Section("Cheater Detection"))
				{
					FDropdown(Vars::CheaterDetection::Methods);
					PushTransparent(!Vars::CheaterDetection::DetectionsRequired.Value);
					{
						FSlider(Vars::CheaterDetection::DetectionsRequired);
					}
					PopTransparent();
					PushTransparent(!(Vars::CheaterDetection::Methods.Value & Vars::CheaterDetection::MethodsEnum::PacketChoking));
					{
						FSlider(Vars::CheaterDetection::MinimumChoking);
					}
					PopTransparent();
					PushTransparent(!(Vars::CheaterDetection::Methods.Value & Vars::CheaterDetection::MethodsEnum::AimFlicking));
					{
						FSlider(Vars::CheaterDetection::MinimumFlick, FSliderEnum::Left);
						FSlider(Vars::CheaterDetection::MaximumNoise, FSliderEnum::Right);
					}
					PopTransparent();
				} EndSection();
				if (Section("Speedhack", 8))
				{
					FToggle(Vars::Speedhack::Enabled);
					PushTransparent(!Vars::Speedhack::Enabled.Value);
					{
						FSlider(Vars::Speedhack::Amount);
					}
					PopTransparent();
				} EndSection();
			}
			EndTable();
		}
		break;
	}

	case 2:
	default:
	{
		if (BeginTable("FeaturesTable", 2))
		{

			TableNextColumn();
			{
				if (Section("Sound"))
				{
					FDropdown(Vars::Misc::Sound::Block);
					FToggle(Vars::Misc::Sound::HitsoundAlways, FToggleEnum::Left);
					FToggle(Vars::Misc::Sound::RemoveDSP, FToggleEnum::Right);
					FToggle(Vars::Misc::Sound::GiantWeaponSounds);
				} EndSection();
				if (Section("Kill Say", 20))
				{
					FToggle(Vars::Misc::KillSay::Enabled);
					FDropdown(Vars::Misc::KillSay::Preset);
					PushTransparent(!Vars::Misc::KillSay::Enabled.Value);
					FInputText("Message", Vars::Misc::KillSay::Message.Value);
					FToggle(Vars::Misc::KillSay::OnHeadshot, FToggleEnum::Left);
					FToggle(Vars::Misc::KillSay::OnDomination, FToggleEnum::Right);
					FToggle(Vars::Misc::KillSay::OnRevenge, FToggleEnum::Left);
					FToggle(Vars::Misc::KillSay::TeamChat, FToggleEnum::Right);
					FSlider(Vars::Misc::KillSay::Delay);
					Divider();

					PushTransparent(!Vars::Misc::KillSay::OnHeadshot.Value);
					FInputText("Headshot msg", Vars::Misc::KillSay::HeadshotMessage.Value);
					PopTransparent();
					PushTransparent(!Vars::Misc::KillSay::OnDomination.Value);
					FInputText("Domination msg", Vars::Misc::KillSay::DominationMessage.Value);
					PopTransparent();
					PushTransparent(!Vars::Misc::KillSay::OnRevenge.Value);
					FInputText("Revenge msg", Vars::Misc::KillSay::RevengeMessage.Value);
					PopTransparent();
					Divider();

					FToggle(Vars::Misc::KillSay::UseFileMessages, FToggleEnum::Left);
					if (FButton("Reload", FButtonEnum::Fit | FButtonEnum::SameLine))
						F::Extras.LoadKillSayMessages();
					PushTransparent(!Vars::Misc::KillSay::UseFileMessages.Value);
					FInputText("File", Vars::Misc::KillSay::FilePath.Value);
					PopTransparent();
					Divider();

					FToggle(Vars::Misc::KillSay::RandomMessages);
					PushTransparent(!Vars::Misc::KillSay::RandomMessages.Value || Vars::Misc::KillSay::UseFileMessages.Value);
					FInputText("Random 1", Vars::Misc::KillSay::RandomList1.Value);
					FInputText("Random 2", Vars::Misc::KillSay::RandomList2.Value);
					FInputText("Random 3", Vars::Misc::KillSay::RandomList3.Value);
					FInputText("Random 4", Vars::Misc::KillSay::RandomList4.Value);
					FInputText("Random 5", Vars::Misc::KillSay::RandomList5.Value);
					PopTransparent();
					Divider();

					FToggle(Vars::Misc::KillSay::IncludeKillCount, FToggleEnum::Left);
					FToggle(Vars::Misc::KillSay::IncludeKDR, FToggleEnum::Right);
					FToggle(Vars::Misc::KillSay::AnnounceStreak, FToggleEnum::Left);
					PushTransparent(!Vars::Misc::KillSay::AnnounceStreak.Value);
					FSlider(Vars::Misc::KillSay::StreakThreshold, FSliderEnum::Right);
					PopTransparent();
					PopTransparent();
					FText("Use {victim}, {kills}, {kdr} as placeholders");
				} EndSection();
				if (Section("Chat"))
				{
					FToggle(Vars::Misc::Chat::ChatSpam, FToggleEnum::Left);
					FToggle(Vars::Misc::Chat::ChatSpamTeam, FToggleEnum::Right);
					FInputText("Spam message", Vars::Misc::Chat::ChatSpamMessage.Value);
					FSlider(Vars::Misc::Chat::ChatSpamDelay);
					FToggle(Vars::Misc::Chat::AutoCallout);
					PushTransparent(!Vars::Misc::Chat::AutoCallout.Value);
					FSlider(Vars::Misc::Chat::CalloutDelay);
					PopTransparent();
				} EndSection();
				if (Section("Voice Spam"))
				{
					FToggle(Vars::Misc::Automation::VoiceSpam::Enable);
					PushTransparent(!Vars::Misc::Automation::VoiceSpam::Enable.Value);
					FToggle(Vars::Misc::Automation::VoiceSpam::Randomize);
					FDropdown(Vars::Misc::Automation::VoiceSpam::VoiceCommand);
					FSlider(Vars::Misc::Automation::VoiceSpam::Interval);
					PopTransparent();
				} EndSection();
				if (Section("Clan Tag"))
				{
					FToggle(Vars::Misc::ClanTag::Enabled);
					PushTransparent(!Vars::Misc::ClanTag::Enabled.Value);
					FDropdown(Vars::Misc::ClanTag::Mode);
					FInputText("Tag text", Vars::Misc::ClanTag::Text.Value);
					PushTransparent(Vars::Misc::ClanTag::Mode.Value == 0);
					FInputText("Animated text", Vars::Misc::ClanTag::AnimatedText.Value);
					PopTransparent();
					FSlider(Vars::Misc::ClanTag::Speed);
					FInputText("Prefix", Vars::Misc::ClanTag::Prefix.Value);
					FInputText("Suffix", Vars::Misc::ClanTag::Suffix.Value);
					FToggle(Vars::Misc::ClanTag::ClearOnDisable);
					PopTransparent();
				} EndSection();
			}

			TableNextColumn();
			{
				if (Section("QoL"))
				{

					FToggle(Vars::Misc::QoL::AutoScreenshotKill, FToggleEnum::Left);
					FToggle(Vars::Misc::QoL::AutoScreenshotHeadshot, FToggleEnum::Right);
					FToggle(Vars::Misc::QoL::AutoScreenshotDomination, FToggleEnum::Left);
					FSlider(Vars::Misc::QoL::AutoScreenshotDelay, FSliderEnum::Right);
					Divider();

					FToggle(Vars::Misc::QoL::NameStealer, FToggleEnum::Left);
					FSlider(Vars::Misc::QoL::NameStealerDelay, FSliderEnum::Right);
					Divider();

					FToggle(Vars::Misc::QoL::AutoReloadCancel, FToggleEnum::Left);
					FToggle(Vars::Misc::QoL::ShowPing, FToggleEnum::Right);
					FToggle(Vars::Misc::QoL::ShowTickrate, FToggleEnum::Left);
					FToggle(Vars::Misc::QoL::AutoJoinTeam, FToggleEnum::Right);
					PushTransparent(!Vars::Misc::QoL::AutoJoinTeam.Value);
					FDropdown(Vars::Misc::QoL::AutoJoinTeamSide);
					PopTransparent();
				} EndSection();
				if (Section("Social"))
				{
					FToggle(Vars::Social::FriendAlert, FToggleEnum::Left);
					FToggle(Vars::Social::FriendAlertSound, FToggleEnum::Right);
					FToggle(Vars::Social::PartyTracker, FToggleEnum::Left);
					FToggle(Vars::Social::FriendESP, FToggleEnum::Right);
					FColorPicker(Vars::Social::PartyColor, FColorPickerEnum::Left);
					FColorPicker(Vars::Social::FriendColor, FColorPickerEnum::Right);
					Divider();
					FToggle(Vars::Social::EnemyFriendWarning, FToggleEnum::Left);
					FToggle(Vars::Social::SteamGroupHighlight, FToggleEnum::Right);
					FColorPicker(Vars::Social::SteamGroupColor);
					Divider();
					FToggle(Vars::Social::VACBanCheck, FToggleEnum::Left);
					FToggle(Vars::Social::GameBanCheck, FToggleEnum::Right);
					FToggle(Vars::Social::ProfilePrivateWarning);
				} EndSection();
				if (Section("Performance"))
				{
					FToggle(Vars::Performance::DisableParticles, FToggleEnum::Left);
					FToggle(Vars::Performance::DisableWeatherEffects, FToggleEnum::Right);
					FToggle(Vars::Performance::ReduceDecals, FToggleEnum::Left);
					FToggle(Vars::Performance::DisableJigglebones, FToggleEnum::Right);
					PushTransparent(!Vars::Performance::ReduceDecals.Value);
					FSlider(Vars::Performance::DecalLimit);
					PopTransparent();
					FToggle(Vars::Performance::DisableRopes, FToggleEnum::Left);
					FToggle(Vars::Performance::DisableSprays, FToggleEnum::Right);
					FToggle(Vars::Performance::LowModelDetail, FToggleEnum::Left);
					FToggle(Vars::Performance::DisableFlashlight, FToggleEnum::Right);
					FToggle(Vars::Performance::DisableShadows);
				} EndSection();
				if (Section("Anti-Cheat"))
				{
					FToggle(Vars::AntiCheat::AntiScreenshot, FToggleEnum::Left);
					FTooltip("Hide overlay during Steam screenshots");
					FToggle(Vars::AntiCheat::AntiOBS, FToggleEnum::Right);
					FTooltip("Attempt to hide overlay from OBS (may not work with all capture methods)");
					FToggle(Vars::AntiCheat::HideFromRecording, FToggleEnum::Left);
					FToggle(Vars::AntiCheat::DisableOnSpec, FToggleEnum::Right);
					Divider();
					FToggle(Vars::AntiCheat::SafeMode);
					PushTransparent(!Vars::AntiCheat::SafeMode.Value);
					FSlider(Vars::AntiCheat::SafeModeLevel);
					PopTransparent();
					FToggle(Vars::AntiCheat::SpectatorSafeAimbot);
					Divider();
					FToggle(Vars::AntiCheat::HumanizeAim);
					PushTransparent(!Vars::AntiCheat::HumanizeAim.Value);
					FSlider(Vars::AntiCheat::HumanizeDelay, FSliderEnum::Left);
					FSlider(Vars::AntiCheat::HumanizeNoise, FSliderEnum::Right);
					PopTransparent();
				} EndSection();
				if (Section("Server Info"))
				{
					FToggle(Vars::ServerInfo::ShowServerInfo);
					PushTransparent(!Vars::ServerInfo::ShowServerInfo.Value);
					FToggle(Vars::ServerInfo::ShowServerName, FToggleEnum::Left);
					FToggle(Vars::ServerInfo::ShowServerIP, FToggleEnum::Right);
					FToggle(Vars::ServerInfo::ShowPlayerCount, FToggleEnum::Left);
					FToggle(Vars::ServerInfo::ShowTickrate, FToggleEnum::Right);
					FToggle(Vars::ServerInfo::ShowTimeLeft, FToggleEnum::Left);
					FToggle(Vars::ServerInfo::ShowMapName, FToggleEnum::Right);
					FToggle(Vars::ServerInfo::ShowNextMap, FToggleEnum::Left);
					FToggle(Vars::ServerInfo::CopyServerIP, FToggleEnum::Right);
					PopTransparent();
				} EndSection();
				if (Section("Training"))
				{
					FToggle(Vars::Training::AimTrainer);
					FToggle(Vars::Training::ShowAccuracy, FToggleEnum::Left);
					FToggle(Vars::Training::ShowHitrate, FToggleEnum::Right);
					FToggle(Vars::Training::ShowHeadshotRate);
					Divider();
					FToggle(Vars::Training::ReactionTimer, FToggleEnum::Left);
					FToggle(Vars::Training::ProjectilePractice, FToggleEnum::Right);
					FToggle(Vars::Training::ShowProjectileImpact);
					Divider();
					FToggle(Vars::Training::SurfPractice, FToggleEnum::Left);
					FToggle(Vars::Training::ShowStrafeSync, FToggleEnum::Right);
					FToggle(Vars::Training::ShowJumpStats);
				} EndSection();
			}
			EndTable();
		}
		break;
	}

	case 3:
	{
		if (BeginTable("HelpersTable", 2))
		{

			TableNextColumn();
			{
				if (Section("Spy Helpers"))
				{
					FToggle(Vars::ClassHelpers::Spy::BackstabCone, FToggleEnum::Left);
					FToggle(Vars::ClassHelpers::Spy::DecloakRadar, FToggleEnum::Right);
					FToggle(Vars::ClassHelpers::Spy::CloakMeterESP, FToggleEnum::Left);
					FToggle(Vars::ClassHelpers::Spy::ShowDisguiseHP, FToggleEnum::Right);
					FColorPicker(Vars::ClassHelpers::Spy::ConeColor, FColorPickerEnum::Left);
					FSlider(Vars::ClassHelpers::Spy::ConeRange, FSliderEnum::Right);
				} EndSection();
				if (Section("Scout Helpers"))
				{
					FToggle(Vars::ClassHelpers::Scout::DoubleJumpIndicator, FToggleEnum::Left);
					FToggle(Vars::ClassHelpers::Scout::MeatShotHelper, FToggleEnum::Right);
					PushTransparent(!Vars::ClassHelpers::Scout::MeatShotHelper.Value);
					FSlider(Vars::ClassHelpers::Scout::MeatShotRange);
					PopTransparent();
					FToggle(Vars::ClassHelpers::Scout::BallTrajectory, FToggleEnum::Left);
					FToggle(Vars::ClassHelpers::Scout::CleaveTrajectory, FToggleEnum::Right);
				} EndSection();
				if (Section("Soldier Helpers"))
				{
					FToggle(Vars::ClassHelpers::Soldier::RJTrajectory, FToggleEnum::Left);
					FToggle(Vars::ClassHelpers::Soldier::MarketGardenTimer, FToggleEnum::Right);
					FToggle(Vars::ClassHelpers::Soldier::GunboatsDamage, FToggleEnum::Left);
					FToggle(Vars::ClassHelpers::Soldier::MantreadIndicator, FToggleEnum::Right);
					FToggle(Vars::ClassHelpers::Soldier::SyncJumpHelper);
					FColorPicker(Vars::ClassHelpers::Soldier::MGTimerColor);
				} EndSection();
				if (Section("Pyro Helpers"))
				{
					FToggle(Vars::ClassHelpers::Pyro::AirblastTiming, FToggleEnum::Left);
					FToggle(Vars::ClassHelpers::Pyro::ReflectPrediction, FToggleEnum::Right);
					FToggle(Vars::ClassHelpers::Pyro::SpyCheckAssist, FToggleEnum::Left);
					FToggle(Vars::ClassHelpers::Pyro::ShowReflectWindow, FToggleEnum::Right);
					FToggle(Vars::ClassHelpers::Pyro::FlareComboHelper);
					FColorPicker(Vars::ClassHelpers::Pyro::SpyCheckColor);
				} EndSection();
				if (Section("Demo Helpers"))
				{
					FToggle(Vars::ClassHelpers::Demo::StickyTrapWarning, FToggleEnum::Left);
					FToggle(Vars::ClassHelpers::Demo::ChargeTrajectory, FToggleEnum::Right);
					FToggle(Vars::ClassHelpers::Demo::TrimpHelper, FToggleEnum::Left);
					FToggle(Vars::ClassHelpers::Demo::PipeLeadIndicator, FToggleEnum::Right);
					FToggle(Vars::ClassHelpers::Demo::StickyJumpHelper);
					FColorPicker(Vars::ClassHelpers::Demo::TrapColor);
				} EndSection();
			}

			TableNextColumn();
			{
				if (Section("Heavy Helpers"))
				{
					FToggle(Vars::ClassHelpers::Heavy::SpinupTimer, FToggleEnum::Left);
					FToggle(Vars::ClassHelpers::Heavy::DamageRampDisplay, FToggleEnum::Right);
					FToggle(Vars::ClassHelpers::Heavy::SandvichTracker);
				} EndSection();
				if (Section("Engineer Helpers"))
				{
					FToggle(Vars::ClassHelpers::Engi::SentryDangerZone, FToggleEnum::Left);
					FToggle(Vars::ClassHelpers::Engi::TeleExitPreview, FToggleEnum::Right);
					FToggle(Vars::ClassHelpers::Engi::WranglerAssist, FToggleEnum::Left);
					FToggle(Vars::ClassHelpers::Engi::BuildingHealthBars, FToggleEnum::Right);
					FToggle(Vars::ClassHelpers::Engi::MetalTracker);
					FColorPicker(Vars::ClassHelpers::Engi::DangerColor);
				} EndSection();
				if (Section("Medic Helpers"))
				{
					FToggle(Vars::ClassHelpers::Medic::HealPriority, FToggleEnum::Left);
					FToggle(Vars::ClassHelpers::Medic::UberBuildRate, FToggleEnum::Right);
					FToggle(Vars::ClassHelpers::Medic::CrossbowHelper, FToggleEnum::Left);
					FToggle(Vars::ClassHelpers::Medic::VaccinatorHelper, FToggleEnum::Right);
					FToggle(Vars::ClassHelpers::Medic::AutoCallMedic);
					PushTransparent(!Vars::ClassHelpers::Medic::AutoCallMedic.Value);
					FSlider(Vars::ClassHelpers::Medic::CallThreshold);
					PopTransparent();
					FColorPicker(Vars::ClassHelpers::Medic::PriorityColor);
				} EndSection();
				if (Section("Sniper Helpers"))
				{
					FToggle(Vars::ClassHelpers::Sniper::ChargeIndicator, FToggleEnum::Left);
					FToggle(Vars::ClassHelpers::Sniper::HeadshotLine, FToggleEnum::Right);
					FToggle(Vars::ClassHelpers::Sniper::NoscopeWarning, FToggleEnum::Left);
					FToggle(Vars::ClassHelpers::Sniper::JarateCooldown, FToggleEnum::Right);
				} EndSection();
				if (Section("Game Awareness"))
				{
					FToggle(Vars::Awareness::ThreatArrows, FToggleEnum::Left);
					FToggle(Vars::Awareness::DamageDirection, FToggleEnum::Right);
					PushTransparent(!Vars::Awareness::ThreatArrows.Value);
					FColorPicker(Vars::Awareness::ThreatColor, FColorPickerEnum::Left);
					FSlider(Vars::Awareness::ThreatDistance, FSliderEnum::Right);
					PopTransparent();
					PushTransparent(!Vars::Awareness::DamageDirection.Value);
					FSlider(Vars::Awareness::DamageDirDuration);
					PopTransparent();
					Divider();
					FToggle(Vars::Awareness::BuffTracker, FToggleEnum::Left);
					FToggle(Vars::Awareness::UberTracker, FToggleEnum::Right);
					FToggle(Vars::Awareness::CapTimer, FToggleEnum::Left);
					FToggle(Vars::Awareness::PayloadDistance, FToggleEnum::Right);
					Divider();
					FToggle(Vars::Awareness::MvMMoneyESP, FToggleEnum::Left);
					FToggle(Vars::Awareness::AmmoPackESP, FToggleEnum::Right);
					FToggle(Vars::Awareness::HealthPackESP);
					PushTransparent(!Vars::Awareness::MvMMoneyESP.Value);
					FColorPicker(Vars::Awareness::MoneyColor);
					PopTransparent();
				} EndSection();
				if (Section("Spectator Info"))
				{
					FToggle(Vars::Spectator::ShowViewMode, FToggleEnum::Left);
					FToggle(Vars::Spectator::ShowDuration, FToggleEnum::Right);
					FToggle(Vars::Spectator::ShowPlatform, FToggleEnum::Left);
					FToggle(Vars::Spectator::AlertOnSpec, FToggleEnum::Right);
					FToggle(Vars::Spectator::AlertSound);
					Divider();
					FColorPicker(Vars::Spectator::FirstPersonColor, FColorPickerEnum::Left);
					FColorPicker(Vars::Spectator::ThirdPersonColor, FColorPickerEnum::Right);
					FColorPicker(Vars::Spectator::KillcamColor);
				} EndSection();
			}
			EndTable();
		}
		break;
	}
	}
}

void CMenu::MenuLogs(int iTab)
{
	using namespace ImGui;

	switch (iTab)
	{

	case 0:
	{
		if (Section("Players"))
		{
				if (I::EngineClient->IsInGame())
				{

					std::lock_guard<std::mutex> lock(F::PlayerUtils.m_mutex);
					const auto& vPlayers = F::PlayerUtils.m_vPlayerCache;

				std::unordered_map<uint64_t, std::vector<const ListPlayer*>> mParties = {};
				std::unordered_map<uint64_t, float> mHues = {};
				for (auto& tPlayer : vPlayers)
				{
					if (tPlayer.m_iParty)
						mParties[tPlayer.m_iParty].push_back(&tPlayer);
				}
				for (auto it = mParties.begin(); it != mParties.end();)
				{
					if (it->second.size() > 1)
						it++;
					else
						it = mParties.erase(it);
				}
				{
					float flParties = mParties.size() + 1 - mParties.contains(1);
					int i = 0; for (auto& [iParty, _] : mParties)
						mHues[iParty] = iParty != 1 ? 360 * ++i / flParties : 0;
				}

				auto getTeamColor = [&](int iTeam, bool bAlive)
					{
						switch (iTeam)
						{
						case 3: return Color_t(100, 150, 200, bAlive ? 255 : 127).Lerp(Vars::Menu::Theme::Background.Value, 0.5f, LerpEnum::NoAlpha);
						case 2: return Color_t(255, 100, 100, bAlive ? 255 : 127).Lerp(Vars::Menu::Theme::Background.Value, 0.5f, LerpEnum::NoAlpha);
						}
						return Color_t(127, 127, 127, 255).Lerp(Vars::Menu::Theme::Background.Value, 0.5f, LerpEnum::NoAlpha);
					};
				auto drawPlayer = [&](const ListPlayer& tPlayer, int x, int y)
					{
						ImVec2 vOriginalPos = { !x ? GetStyle().WindowPadding.x : GetWindowWidth() / 2 + GetStyle().WindowPadding.x / 2, H::Draw.Scale(35 + 36 * y) };


						float flWidth = GetWindowWidth() / 2 - GetStyle().WindowPadding.x * 1.5f;
						float flHeight = H::Draw.Scale(28);
						ImColor tColor = ColorToVec(getTeamColor(tPlayer.m_iTeam, tPlayer.m_bAlive));
						ImVec2 vDrawPos = GetDrawPos() + vOriginalPos;
						GetWindowDrawList()->AddRectFilled(vDrawPos, { vDrawPos.x + flWidth, vDrawPos.y + flHeight }, tColor, H::Draw.Scale(4));


						int lOffset = H::Draw.Scale(10);
						if (tPlayer.m_bLocal || F::Spectate.m_iIntendedTarget == tPlayer.m_iUserID || tPlayer.m_bFriend || tPlayer.m_bParty)
						{
							lOffset += H::Draw.Scale(19);
							SetCursorPos({ vOriginalPos.x + H::Draw.Scale(7), vOriginalPos.y + H::Draw.Scale(6) });
							if (tPlayer.m_bLocal)
								IconImage(ICON_MD_PERSON);
							else if (F::Spectate.m_iIntendedTarget == tPlayer.m_iUserID)
								IconImage(ICON_MD_VISIBILITY);
							else if (tPlayer.m_bFriend)
								IconImage(ICON_MD_GROUP);
							else if (tPlayer.m_bParty)
								IconImage(ICON_MD_GROUPS);
						}
						SetCursorPos({ vOriginalPos.x + lOffset, vOriginalPos.y + H::Draw.Scale(7) });
						auto sName = TruncateText(tPlayer.m_sName, flWidth / 2 - lOffset);
						FText(sName.c_str());
						lOffset += FCalcTextSize(sName.c_str()).x + H::Draw.Scale(8);


						bool bClicked = false;

						if (!tPlayer.m_bFake)
						{

							SetCursorPos({ vOriginalPos.x + lOffset, vOriginalPos.y });
							if (BeginChild(std::format("TagBar{}", tPlayer.m_iUserID).c_str(), { flWidth - lOffset - H::Draw.Scale(4), flHeight }, ImGuiWindowFlags_None, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoBackground))
							{
								std::vector<PriorityLabel_t> vLabels = {};
								std::vector<std::pair<PriorityLabel_t*, int>> vTags = {};
								if (mHues.contains(tPlayer.m_iParty))
									vLabels.emplace_back("Party", F::PlayerUtils.m_vTags[F::PlayerUtils.TagToIndex(PARTY_TAG)].m_tColor.HueShift(mHues[tPlayer.m_iParty]));
								if (tPlayer.m_bF2P)
									vTags.emplace_back(&F::PlayerUtils.m_vTags[F::PlayerUtils.TagToIndex(F2P_TAG)], 0);
								for (auto& iID : F::PlayerUtils.GetPlayerTags(tPlayer.m_uAccountID))
								{
									if (auto pTag = F::PlayerUtils.GetTag(iID))
										vTags.emplace_back(pTag, iID);
								}

								PushFont(F::Render.FontSmall);
								const auto vDrawPos = GetDrawPos();
								float flTagOffset = 0;
								auto drawTag = [&](PriorityLabel_t& tTag, int iID)
									{
										ImColor tTagColor = ColorToVec(tTag.m_tColor);
										float flTagWidth = FCalcTextSize(tTag.m_sName.c_str()).x + H::Draw.Scale(!iID ? 10 : 25);
										float flTagHeight = H::Draw.Scale(20);
										ImVec2 vTagPos = { flTagOffset, H::Draw.Scale(4) };

										GetWindowDrawList()->AddRectFilled(vDrawPos + vTagPos, { vDrawPos.x + vTagPos.x + flTagWidth, vDrawPos.y + vTagPos.y + flTagHeight }, tTagColor, H::Draw.Scale(4));
										SetCursorPos({ vTagPos.x + H::Draw.Scale(5), vTagPos.y + H::Draw.Scale(3) });
										TextColored(VecToColor(tColor).Blend(tTag.m_tColor).IsColorBright() ? ImVec4(0, 0, 0, 1) : ImVec4(1, 1, 1, 1), tTag.m_sName.c_str());
										if (iID)
										{
											SetCursorPos({ vTagPos.x + flTagWidth - H::Draw.Scale(22), vTagPos.y - H::Draw.Scale(2) });
											if (IconButton(ICON_MD_CANCEL))
												F::PlayerUtils.RemoveTag(tPlayer.m_uAccountID, iID, true, tPlayer.m_sName.c_str());
										}

										flTagOffset += flTagWidth + H::Draw.Scale(4);
									};

								for (auto& tTag : vLabels)
									drawTag(tTag, 0);
								for (auto& [pTag, iID] : vTags)
									drawTag(*pTag, iID);
								PopFont();
							} EndChild();

							bClicked = IsItemHovered() && IsMouseReleased(ImGuiMouseButton_Right);
						}
						SetCursorPos(vOriginalPos);
						Button(std::format("##{}", tPlayer.m_iUserID).c_str(), { flWidth, flHeight });
						bClicked = bClicked || IsItemHovered() && IsMouseReleased(ImGuiMouseButton_Right);


						if (bClicked)
							OpenPopup(std::format("Clicked{}", tPlayer.m_iUserID).c_str());
						if (FBeginPopup(std::format("Clicked{}", tPlayer.m_iUserID).c_str()))
						{
							PushStyleVar(ImGuiStyleVar_ItemSpacing, { H::Draw.Scale(8), H::Draw.Scale(8) });

							if (!tPlayer.m_bFake)
							{
								if (FSelectable("Profile"))
									I::SteamFriends->ActivateGameOverlayToUser("steamid", CSteamID(tPlayer.m_uAccountID, k_EUniversePublic, k_EAccountTypeIndividual));
								if (FSelectable("History"))
									I::SteamFriends->ActivateGameOverlayToWebPage(std::format("https://steamhistory.net/id/{}", CSteamID(tPlayer.m_uAccountID, k_EUniversePublic, k_EAccountTypeIndividual).ConvertToUint64()).c_str());
							}

							if (FSelectable(F::Spectate.m_iIntendedTarget == tPlayer.m_iUserID ? "Unspectate" : "Spectate"))
								F::Spectate.SetTarget(tPlayer.m_iUserID);

							if (!I::EngineClient->IsPlayingDemo() && FBeginMenu("Votekick"))
							{
								if (FSelectable("No reason"))
									I::ClientState->SendStringCmd(std::format("callvote Kick \"{} other\"", tPlayer.m_iUserID).c_str());
								if (FSelectable("Cheating"))
									I::ClientState->SendStringCmd(std::format("callvote Kick \"{} cheating\"", tPlayer.m_iUserID).c_str());
								if (FSelectable("Idle"))
									I::ClientState->SendStringCmd(std::format("callvote Kick \"{} idle\"", tPlayer.m_iUserID).c_str());
								if (FSelectable("Scamming"))
									I::ClientState->SendStringCmd(std::format("callvote Kick \"{} scamming\"", tPlayer.m_iUserID).c_str());

								ImGui::EndMenu();
							}

							if (!tPlayer.m_bFake)
							{
								if (FBeginMenu("Add tag"))
								{
									for (auto it = F::PlayerUtils.m_vTags.begin(); it != F::PlayerUtils.m_vTags.end(); it++)
									{
										int iID = std::distance(F::PlayerUtils.m_vTags.begin(), it);
										auto& tTag = *it;
										if (!tTag.m_bAssignable || F::PlayerUtils.HasTag(tPlayer.m_uAccountID, iID))
											continue;

										auto imColor = ColorToVec(tTag.m_tColor);
										PushStyleColor(ImGuiCol_Text, imColor);
										imColor.x /= 3; imColor.y /= 3; imColor.z /= 3;
										if (FSelectable(tTag.m_sName.c_str(), imColor))
											F::PlayerUtils.AddTag(tPlayer.m_uAccountID, iID, true, tPlayer.m_sName.c_str());
										PopStyleColor();
									}

									ImGui::EndMenu();
								}
								if (FBeginMenu("Alias"))
								{
									bool bHasAlias = F::PlayerUtils.m_mPlayerAliases.contains(tPlayer.m_uAccountID);
									static std::string sInput = "";

									bool bEnter = FInputText("Alias...", sInput, H::Draw.Scale(150), ImGuiInputTextFlags_EnterReturnsTrue);
									if (!IsItemFocused())
										sInput = bHasAlias ? F::PlayerUtils.m_mPlayerAliases[tPlayer.m_uAccountID] : "";
									if (bEnter)
									{
										if (sInput.empty() && bHasAlias)
										{
											F::Output.AliasChanged(tPlayer.m_sName.c_str(), "Removed", F::PlayerUtils.m_mPlayerAliases[tPlayer.m_uAccountID].c_str());

											F::PlayerUtils.m_mPlayerAliases.erase(tPlayer.m_uAccountID);
											F::PlayerUtils.m_bSave = true;
										}
										else if (!sInput.empty())
										{
											F::PlayerUtils.m_mPlayerAliases[tPlayer.m_uAccountID] = sInput;
											F::PlayerUtils.m_bSave = true;

											F::Output.AliasChanged(tPlayer.m_sName.c_str(), bHasAlias ? "Changed" : "Added", sInput.c_str());
										}
									}

									ImGui::EndMenu();
								}
							}

							if (Vars::Resolver::Enabled.Value && !tPlayer.m_bLocal && !I::EngineClient->IsPlayingDemo())
							{
								if (FBeginMenu("Set yaw"))
								{
									static std::vector<std::pair<const char*, float>> vYaws = {
										{ "Auto", 0.f },
										{ "Forward", 0.f },
										{ "Left", 90.f },
										{ "Right", -90.f },
										{ "Backwards", 180.f }
									};
									for (auto& [sYaw, flValue] : vYaws)
									{
										if (FSelectable(sYaw))
										{
											switch (FNV1A::Hash32(sYaw))
											{
											case FNV1A::Hash32Const("Auto"):
												F::Resolver.SetYaw(tPlayer.m_iUserID, 0.f, true);
												break;
											default:
												F::Resolver.SetYaw(tPlayer.m_iUserID, flValue);
											}
										}
									}

									ImGui::EndMenu();
								}
								if (FBeginMenu("Set pitch"))
								{
									static std::vector<std::pair<const char*, float>> vPitches = {
										{ "Auto", 0.f },
										{ "Up", -90.f },
										{ "Down", 90.f },
										{ "Zero", 0.f },
										{ "Inverse", 0.f }
									};
									for (auto& [sPitch, flValue] : vPitches)
									{
										if (FSelectable(sPitch))
										{
											switch (FNV1A::Hash32(sPitch))
											{
											case FNV1A::Hash32Const("Auto"):
												F::Resolver.SetPitch(tPlayer.m_iUserID, 0.f, false, true);
												break;
											case FNV1A::Hash32Const("Inverse"):
												F::Resolver.SetPitch(tPlayer.m_iUserID, 0.f, true);
												break;
											default:
												F::Resolver.SetPitch(tPlayer.m_iUserID, flValue);
											}
										}
									}

									ImGui::EndMenu();
								}
								if (FBeginMenu("Set view"))
								{
									static std::vector<std::pair<const char*, bool>> vPitches = {
										{ "Offset from static view", true },
										{ "Offset from view to local", false }
									};
									for (auto& [sPitch, bValue] : vPitches)
									{
										if (FSelectable(sPitch))
											F::Resolver.SetView(tPlayer.m_iUserID, bValue);
									}

									ImGui::EndMenu();
								}
								if (FBeginMenu("Set minwalk"))
								{
									static std::vector<std::pair<const char*, bool>> vPitches = {
										{ "Minwalk on", true },
										{ "Minwalk off", false }
									};
									for (auto& [sPitch, bValue] : vPitches)
									{
										if (FSelectable(sPitch))
											F::Resolver.SetMinwalk(tPlayer.m_iUserID, bValue);
									}

									ImGui::EndMenu();
								}
							}

							if (mParties.contains(tPlayer.m_iParty))
							{
								Divider(H::Draw.Scale(), H::Draw.Scale(1), 0);

								TextColored(F::Render.Inactive.Value, "Partied:");
								for (auto& pPlayer2 : mParties[tPlayer.m_iParty])
									TextColored(F::Render.Inactive.Value, pPlayer2->m_sName.c_str());
							}

							if (tPlayer.m_iLevel != -2)
							{
								Divider(H::Draw.Scale(), H::Draw.Scale(1), 0);

								std::string sLevel = "T? L?";
								if (tPlayer.m_iLevel != -1)
								{
									int iTier = std::max(std::ceil(tPlayer.m_iLevel / 150.f), 1.f);
									int iLevel = ((tPlayer.m_iLevel - 1) % 150) + 1;
									sLevel = std::format("T{} L{}", iTier, iLevel);
								}
								TextColored(F::Render.Inactive.Value, sLevel.c_str());
							}

							PopStyleVar();
							EndPopup();
						}
					};


				std::vector<ListPlayer> vBlu, vRed, vOther;
				for (auto& tPlayer : vPlayers)
				{
					switch (tPlayer.m_iTeam)
					{
					case 3: vBlu.push_back(tPlayer); break;
					case 2: vRed.push_back(tPlayer); break;
					default: vOther.push_back(tPlayer); break;
					}
				}

				int iBlu = 0, iRed = 0;
				for (size_t i = 0; i < vBlu.size(); i++)
				{
					drawPlayer(vBlu[i], 0, int(i));
					iBlu++;
				}
				for (size_t i = 0; i < vRed.size(); i++)
				{
					drawPlayer(vRed[i], 1, int(i));
					iRed++;
				}
				if (vOther.empty())
				{
					SetCursorPos({ 0, H::Draw.Scale(36 * std::max(iBlu, iRed) - 1) }); DebugDummy({ 0, H::Draw.Scale(28) });
				}
				else
				{
					size_t iMax = std::max(iBlu, iRed);
					for (size_t i = 0; i < vOther.size(); i++)
						drawPlayer(vOther[i], i % 2, int(iMax + i / 2));
				}
			}
			else
			{
				SetCursorPos({ H::Draw.Scale(15), H::Draw.Scale(40) });
				FText("Not ingame");
				DebugDummy({ 0, H::Draw.Scale(8) });
			}
		} EndSection();
		if (Section("Tags"))
		{
			static int iID = -1;
			static PriorityLabel_t tTag = {};

			auto vTable = WidgetTable(3, H::Draw.Scale(56), { GetWindowWidth() / 2, GetWindowWidth() / 2 - H::Draw.Scale(90) - GetStyle().WindowPadding.x });

			if (BeginWidgetTable(0, vTable))
			{
				FSDropdown("Name", &tTag.m_sName, {}, FDropdownEnum::Left | FSDropdownEnum::AutoUpdate, -10);
				FColorPicker("Color", &tTag.m_tColor, FColorPickerEnum::SameLine, {}, { H::Draw.Scale(10), H::Draw.Scale(40) });

				PushDisabled(iID == DEFAULT_TAG || iID == IGNORED_TAG);
				{
					int iLabel = Disabled ? 0 : tTag.m_bLabel;
					FDropdown("Type", &iLabel, { "Priority", "Label" }, {}, FDropdownEnum::Right);
					tTag.m_bLabel = iLabel;
					if (Disabled)
						tTag.m_bLabel = false;
				}
				PopDisabled();
			} EndChild();

			if (BeginWidgetTable(1, vTable))
			{
				PushTransparent(tTag.m_bLabel);
				{
					SetCursorPosY(GetCursorPos().y + H::Draw.Scale(12));
					FSlider("Priority", &tTag.m_iPriority, -10, 10);
				}
				PopTransparent();
			} EndChild();

			if (BeginWidgetTable(2, vTable))
			{

				bool bCreate = false, bClear = false;

				SetCursorPos({ GetWindowWidth() - H::Draw.Scale(95), H::Draw.Scale(8) });
				PushDisabled(tTag.m_sName.empty());
				{
					bCreate = FButton(iID != -1 ? ICON_MD_SETTINGS : ICON_MD_ADD, FButtonEnum::None, { 40, 40 }, 0, F::Render.IconFont);
				}
				PopDisabled();


				SetCursorPos({ GetWindowWidth() - H::Draw.Scale(47), H::Draw.Scale(8) });
				bClear = FButton(ICON_MD_CLEAR, FButtonEnum::None, { 40, 40 }, 0, F::Render.IconFont);

				if (bCreate)
				{
					F::PlayerUtils.m_bSave = true;
					if (iID > -1 || iID < F::PlayerUtils.m_vTags.size())
					{
						F::PlayerUtils.m_vTags[iID].m_sName = tTag.m_sName;
						F::PlayerUtils.m_vTags[iID].m_tColor = tTag.m_tColor;
						F::PlayerUtils.m_vTags[iID].m_iPriority = tTag.m_iPriority;
						F::PlayerUtils.m_vTags[iID].m_bLabel = tTag.m_bLabel;
					}
					else
						F::PlayerUtils.m_vTags.push_back(tTag);
				}
				if (bCreate || bClear)
				{
					iID = -1;
					tTag = {};
				}
			} EndChild();

			auto drawTag = [](std::vector<PriorityLabel_t>::iterator it, PriorityLabel_t& _tTag, int y)
				{
					int _iID = std::distance(F::PlayerUtils.m_vTags.begin(), it);

					ImVec2 vOriginalPos = { !_tTag.m_bLabel ? GetStyle().WindowPadding.x : GetWindowWidth() * 2 / 3 + GetStyle().WindowPadding.x / 2, H::Draw.Scale(96 + 36 * y) };


					float flWidth = GetWindowWidth() * (_tTag.m_bLabel ? 1.f / 3 : 2.f / 3) - GetStyle().WindowPadding.x * 1.5f;
					float flHeight = H::Draw.Scale(28);
					ImColor tColor = ColorToVec(_tTag.m_tColor.Lerp(Vars::Menu::Theme::Background.Value, 0.5f, LerpEnum::NoAlpha));
					ImVec2 vDrawPos = GetDrawPos() + vOriginalPos;
					if (iID != _iID)
						GetWindowDrawList()->AddRectFilled(vDrawPos, { vDrawPos.x + flWidth, vDrawPos.y + flHeight }, tColor, H::Draw.Scale(4));
					else
					{
						ImColor tColor2 = { tColor.Value.x * 1.1f, tColor.Value.y * 1.1f, tColor.Value.z * 1.1f, tColor.Value.w };
						GetWindowDrawList()->AddRectFilled(vDrawPos, { vDrawPos.x + flWidth, vDrawPos.y + flHeight }, tColor2, H::Draw.Scale(4));

						tColor2 = ColorToVec(_tTag.m_tColor.Lerp(Vars::Menu::Theme::Background.Value, 0.25f, LerpEnum::NoAlpha));
						float flInset = H::Draw.Scale(0.5f) - 0.5f;
						GetWindowDrawList()->AddRect({ vDrawPos.x + flInset, vDrawPos.y + flInset }, { vDrawPos.x - flInset + flWidth, vDrawPos.y - flInset + flHeight }, tColor2, H::Draw.Scale(4), ImDrawFlags_None, H::Draw.Scale());
					}


					SetCursorPos({ vOriginalPos.x + H::Draw.Scale(9), vOriginalPos.y + H::Draw.Scale(7) });
					FText(TruncateText(_tTag.m_sName, _tTag.m_bLabel ? flWidth - H::Draw.Scale(38) : flWidth / 2 - H::Draw.Scale(20)).c_str());

					if (!_tTag.m_bLabel)
					{
						SetCursorPos({ vOriginalPos.x + flWidth / 2, vOriginalPos.y + H::Draw.Scale(7) });
						FText(std::format("{}", _tTag.m_iPriority).c_str());
					}


					bool bClicked = false, bDelete = false;
					if (!_tTag.m_bLocked)
					{
						SetCursorPos({ vOriginalPos.x + flWidth - H::Draw.Scale(26), vOriginalPos.y + H::Draw.Scale(2) });
						bDelete = IconButton(ICON_MD_DELETE);
					}
					else
					{
						SetCursorPos({ vOriginalPos.x + flWidth - H::Draw.Scale(22), vOriginalPos.y + H::Draw.Scale(6) });
						switch (F::PlayerUtils.IndexToTag(_iID))
						{

						case IGNORED_TAG: IconImage(ICON_MD_DO_NOT_DISTURB); break;
						case CHEATER_TAG: IconImage(ICON_MD_FLAG); break;
						case FRIEND_TAG: IconImage(ICON_MD_GROUP); break;
						case PARTY_TAG: IconImage(ICON_MD_GROUPS); break;
						case F2P_TAG: IconImage(ICON_MD_MONEY_OFF); break;
						}
					}

					SetCursorPos(vOriginalPos);
					bClicked = Button(std::format("##{}", _tTag.m_sName).c_str(), { flWidth, flHeight });

					if (bClicked)
					{
						iID = _iID;
						tTag.m_sName = _tTag.m_sName;
						tTag.m_tColor = _tTag.m_tColor;
						tTag.m_iPriority = _tTag.m_iPriority;
						tTag.m_bLabel = _tTag.m_bLabel;
					}
					if (bDelete)
						OpenPopup(std::format("Confirmation## DeleteTag{}", _iID).c_str());
					if (FBeginPopupModal(std::format("Confirmation## DeleteTag{}", _iID).c_str(), nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_AlwaysUseWindowPadding))
					{
						FText(std::format("Do you really want to delete '{}'?", _tTag.m_sName).c_str());

						if (FButton("Yes", FButtonEnum::Left))
						{
							F::PlayerUtils.m_vTags.erase(it);
							F::PlayerUtils.m_bSave = F::PlayerUtils.m_bSave = true;

							for (auto& [_, vTags] : F::PlayerUtils.m_mPlayerTags)
							{
								for (auto it = vTags.begin(); it != vTags.end();)
								{
									if (_iID == *it)
										vTags.erase(it);
									else
									{
										if (_iID < *it)
											(*it)--;
										it++;
									}
								}
							}

							if (iID == _iID)
							{
								iID = -1;
								tTag = {};
							}
							else if (iID > _iID)
								iID--;

							CloseCurrentPopup();
						}
						if (FButton("No", FButtonEnum::Right | FButtonEnum::SameLine))
							CloseCurrentPopup();

						EndPopup();
					}
				};

			PushStyleColor(ImGuiCol_Text, F::Render.Inactive.Value);
			SetCursorPos({ H::Draw.Scale(13), H::Draw.Scale(80) }); FText("Priorities");
			SetCursorPos({ GetWindowWidth() * 2 / 3 + H::Draw.Scale(9), H::Draw.Scale(80) }); FText("Labels");
			PopStyleColor();

			std::vector<std::pair<std::vector<PriorityLabel_t>::iterator, PriorityLabel_t>> vPriorities = {}, vLabels = {};
			for (auto it = F::PlayerUtils.m_vTags.begin(); it != F::PlayerUtils.m_vTags.end(); it++)
			{
				auto& _tTag = *it;

				if (!_tTag.m_bLabel)
					vPriorities.emplace_back(it, _tTag);
				else
					vLabels.emplace_back(it, _tTag);
			}

			std::sort(vPriorities.begin(), vPriorities.end(), [&](const auto& a, const auto& b) -> bool
				{

					if (std::distance(F::PlayerUtils.m_vTags.begin(), a.first) == DEFAULT_TAG)
						return true;
					if (std::distance(F::PlayerUtils.m_vTags.begin(), b.first) == DEFAULT_TAG)
						return false;


					if (a.second.m_iPriority != b.second.m_iPriority)
						return a.second.m_iPriority > b.second.m_iPriority;

					return a.second.m_sName < b.second.m_sName;
				});
			std::sort(vLabels.begin(), vLabels.end(), [&](const auto& a, const auto& b) -> bool
				{

					if (a.second.m_iPriority != b.second.m_iPriority)
						return a.second.m_iPriority > b.second.m_iPriority;

					return a.second.m_sName < b.second.m_sName;
				});


			int iPriorities = 0, iLabels = 0;
			for (auto& pair : vPriorities)
			{
				drawTag(pair.first, pair.second, iPriorities);
				iPriorities++;
			}
			for (auto& pair : vLabels)
			{
				drawTag(pair.first, pair.second, iLabels);
				iLabels++;
			}
			SetCursorPos({ 0, H::Draw.Scale(60 + 36 * std::max(iPriorities, iLabels)) }); DebugDummy({ 0, H::Draw.Scale(28) });
		} EndSection();
		{
			PushDisabled(F::PlayerUtils.m_bLoad);
			{
				SetCursorPosY(GetCursorPosY() - H::Draw.Scale(8));
				if (FButton(ICON_MD_SYNC, FButtonEnum::None, { 30, 30 }, 0, F::Render.IconFont))
					F::PlayerUtils.m_bLoad = true;

				if (FButton("Export", FButtonEnum::Fit | FButtonEnum::SameLine))
				{

					std::ifstream fStream(F::Configs.m_sCorePath + "Players.json", std::ios_base::app);
					if (fStream.is_open())
					{
						std::string sString;
						{
							std::string line;
							while (std::getline(fStream, line))
								sString += line + "\n";
							if (!sString.empty())
								sString.pop_back();
						}
						fStream.close();

						SDK::SetClipboard(sString);
						SDK::Output("Sentra", "Copied playerlist to clipboard", { 175, 150, 255 }, OUTPUT_CONSOLE | OUTPUT_DEBUG | OUTPUT_TOAST | OUTPUT_MENU);
					}
				}

				{
					static std::vector<PriorityLabel_t> vTags = {};
					static std::unordered_map<uint32_t, std::vector<int>> mPlayerTags = {};
					static std::unordered_map<uint32_t, std::string> mPlayerAliases = {};
					static std::unordered_map<int, int> mAs = {};

					if (FButton("Import", FButtonEnum::Fit | FButtonEnum::SameLine))
					{
						try
						{

							boost::property_tree::ptree tRead;
							std::stringstream ssStream;
							ssStream << SDK::GetClipboard();
							boost::property_tree::read_json(ssStream, tRead);

							mPlayerTags.clear();
							mPlayerAliases.clear();
							mAs.clear();
							vTags = {
								{ "Default", { 200, 200, 200, 255 }, 0, false, false, true },
								{ "Ignored", { 200, 200, 200, 255 }, -1, false, true, true },
								{ "Cheater", { 255, 100, 100, 255 }, 1, false, true, true },
								{ "Friend", { 100, 255, 100, 255 }, 0, true, false, true },
								{ "Party", { 100, 100, 255, 255 }, 0, true, false, true },
								{ "F2P", { 255, 255, 255, 255 }, 0, true, false, true }
							};

							if (auto tSub = tRead.get_child_optional("Config"))
							{
								for (auto& [sName, tChild] : *tSub)
								{
									PriorityLabel_t tTag = {};
									F::Configs.LoadJson(tChild, "Name", tTag.m_sName);
									F::Configs.LoadJson(tChild, "Color", tTag.m_tColor);
									F::Configs.LoadJson(tChild, "Priority", tTag.m_iPriority);
									F::Configs.LoadJson(tChild, "Label", tTag.m_bLabel);

									int iID = F::PlayerUtils.TagToIndex(std::stoi(sName));
									if (iID > -1 && iID < vTags.size())
									{
										vTags[iID].m_sName = tTag.m_sName;
										vTags[iID].m_tColor = tTag.m_tColor;
										vTags[iID].m_iPriority = tTag.m_iPriority;
										vTags[iID].m_bLabel = tTag.m_bLabel;
									}
									else
										vTags.push_back(tTag);
								}
							}

							if (auto tSub = tRead.get_child_optional("Tags"))
							{
								for (auto& [sName, tChild] : *tSub)
								{
									uint32_t uAccountID = std::stoul(sName);
									for (auto& [_, tTag] : tChild)
									{
										const std::string& sTag = tTag.data();

										int iID = F::PlayerUtils.TagToIndex(std::stoi(sTag));
										auto pTag = F::PlayerUtils.GetTag(iID);
										if (!pTag || !pTag->m_bAssignable)
											continue;

										if (!F::PlayerUtils.HasTag(uAccountID, iID, mPlayerTags))
											F::PlayerUtils.AddTag(uAccountID, iID, false, "", mPlayerTags);
									}
								}
							}

							if (auto tSub = tRead.get_child_optional("Aliases"))
							{
								for (auto& [sName, tAlias] : *tSub)
								{
									uint32_t uAccountID = std::stoul(sName);
									const std::string& sAlias = tAlias.data();

									if (!sAlias.empty())
										mPlayerAliases[uAccountID] = sAlias;
								}
							}

							for (int i = 0; i < vTags.size(); i++)
							{
								if (vTags[i].m_bAssignable)
								{
									if (F::PlayerUtils.IndexToTag(i) <= 0)
										mAs[i] = i;
									else
										mAs[i] = -1;
								}
							}
							OpenPopup("Import playerlist");
						}
						catch (...)
						{
							SDK::Output("Sentra", "Failed to import playerlist", { 175, 150, 255, 127 }, OUTPUT_CONSOLE | OUTPUT_DEBUG | OUTPUT_TOAST | OUTPUT_MENU);
						}
					}

					SetNextWindowSize({ H::Draw.Scale(300), 0 });
					if (FBeginPopupModal("Import playerlist", nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_AlwaysUseWindowPadding))
					{
						FText("Import");
						FText("As", FTextEnum::Right | FTextEnum::SameLine);

						for (int i = 0; i < vTags.size(); i++)
						{
							if (!vTags[i].m_bAssignable)
								continue;

							auto& iIDTo = mAs[i];

							ImVec2 vOriginalPos = GetCursorPos();
							PushStyleColor(ImGuiCol_Text, ColorToVec(vTags[i].m_tColor));
							SetCursorPos(vOriginalPos + ImVec2(H::Draw.Scale(8), H::Draw.Scale(5)));
							FText(vTags[i].m_sName.c_str());
							PopStyleColor();
							SetCursorPos(vOriginalPos - ImVec2(0, H::Draw.Scale(8))); DebugDummy({ GetWindowWidth() - GetStyle().WindowPadding.x * 2, H::Draw.Scale(32) });

							std::vector<const char*> vEntries = { "None" };
							std::vector<int> vValues = { 0 };
							for (int i = 0; i < F::PlayerUtils.m_vTags.size(); i++)
							{
								if (F::PlayerUtils.m_vTags[i].m_bAssignable)
								{
									vEntries.push_back(F::PlayerUtils.m_vTags[i].m_sName.c_str());
									vValues.push_back(i + 1);
								}
							}
							PushTransparent(iIDTo == -1);
							{
								int iTo = iIDTo + 1;
								FDropdown(std::format("##{}", i).c_str(), &iTo, vEntries, vValues, FSliderEnum::Right);
								iIDTo = iTo - 1;
							}
							PopTransparent();
						}

						if (FButton("Import", FButtonEnum::Left))
						{
							for (auto& [uAccountID, vTags] : mPlayerTags)
							{
								for (auto& iTag : vTags)
								{
									int iID = mAs.contains(iTag) ? mAs[iTag] : -1;
									if (iID != -1 && !F::PlayerUtils.HasTag(uAccountID, iID))
										F::PlayerUtils.AddTag(uAccountID, iID, false);
								}
							}
							for (auto& [uAccountID, sAlias] : mPlayerAliases)
							{
								if (!F::PlayerUtils.m_mPlayerAliases.contains(uAccountID))
									F::PlayerUtils.m_mPlayerAliases[uAccountID] = sAlias;
							}

							F::PlayerUtils.m_bSave = true;
							SDK::Output("Sentra", "Imported playerlist", { 175, 150, 255 }, OUTPUT_CONSOLE | OUTPUT_DEBUG | OUTPUT_TOAST | OUTPUT_MENU);

							CloseCurrentPopup();
						}
						if (FButton("Cancel", FButtonEnum::Right | FButtonEnum::SameLine))
							CloseCurrentPopup();

						EndPopup();
					}
				}

				if (FButton("Backup", FButtonEnum::Fit | FButtonEnum::SameLine))
				{
					try
					{
						int iBackupCount = 0;
						for (auto& entry : std::filesystem::directory_iterator(F::Configs.m_sCorePath))
						{
							if (!entry.is_regular_file() || entry.path().extension() != F::Configs.m_sConfigExtension)
								continue;

							std::string sConfigName = entry.path().filename().string();
							sConfigName.erase(sConfigName.end() - F::Configs.m_sConfigExtension.size(), sConfigName.end());
							if (sConfigName.find("Backup") != std::string::npos)
								iBackupCount++;
						}
						std::filesystem::copy(
							F::Configs.m_sCorePath + "Players.json",
							F::Configs.m_sCorePath + std::format("Backup{}.json", iBackupCount + 1),
							std::filesystem::copy_options::overwrite_existing
						);
						SDK::Output("Sentra", "Saved backup playerlist", { 175, 150, 255 }, OUTPUT_CONSOLE | OUTPUT_DEBUG | OUTPUT_TOAST | OUTPUT_MENU);
					}
					catch (...)
					{
						SDK::Output("Sentra", "Failed to backup playerlist", { 175, 150, 255, 127 }, OUTPUT_CONSOLE | OUTPUT_DEBUG | OUTPUT_TOAST | OUTPUT_MENU);
					}
				}
			}
			PopDisabled();

			if (FButton("Folder", FButtonEnum::Fit | FButtonEnum::SameLine))
				ShellExecuteA(NULL, NULL, F::Configs.m_sCorePath.c_str(), NULL, NULL, SW_SHOWNORMAL);
		}
		break;
	}

	case 1:
	{
		if (BeginTable("ConfigSettingsTable", 2))
		{

			TableNextColumn();
			{
				if (Section("Logging"))
				{
					FDropdown(Vars::Logging::Logs);
					FDropdown(Vars::Logging::NotificationPosition);
					FSlider(Vars::Logging::Lifetime);
				} EndSection();
				if (Section("Vote Start"))
				{
					PushTransparent(!(Vars::Logging::Logs.Value & Vars::Logging::LogsEnum::VoteStart));
					{
						FDropdown(Vars::Logging::VoteStart::LogTo);
					}
					PopTransparent();
				} EndSection();
				if (Section("Vote Cast"))
				{
					PushTransparent(!(Vars::Logging::Logs.Value & Vars::Logging::LogsEnum::VoteCast));
					{
						FDropdown(Vars::Logging::VoteCast::LogTo);
					}
					PopTransparent();
				} EndSection();
				if (Section("Class Change"))
				{
					PushTransparent(!(Vars::Logging::Logs.Value & Vars::Logging::LogsEnum::ClassChanges));
					{
						FDropdown(Vars::Logging::ClassChange::LogTo);
					}
					PopTransparent();
				} EndSection();
			}

			TableNextColumn();
			{
				if (Section("Damage"))
				{
					PushTransparent(!(Vars::Logging::Logs.Value & Vars::Logging::LogsEnum::Damage));
					{
						FDropdown(Vars::Logging::Damage::LogTo);
					}
					PopTransparent();
				} EndSection();
				if (Section("Cheat Detection"))
				{
					PushTransparent(!(Vars::Logging::Logs.Value & Vars::Logging::LogsEnum::CheatDetection));
					{
						FDropdown(Vars::Logging::CheatDetection::LogTo);
					}
					PopTransparent();
				} EndSection();
				if (Section("Tags"))
				{
					PushTransparent(!(Vars::Logging::Logs.Value & Vars::Logging::LogsEnum::Tags));
					{
						FDropdown(Vars::Logging::Tags::LogTo);
					}
					PopTransparent();
				} EndSection();
				if (Section("Aliases"))
				{
					PushTransparent(!(Vars::Logging::Logs.Value & Vars::Logging::LogsEnum::Aliases));
					{
						FDropdown(Vars::Logging::Aliases::LogTo);
					}
					PopTransparent();
				} EndSection();
				if (Section("Resolver"))
				{
					PushTransparent(!(Vars::Logging::Logs.Value & Vars::Logging::LogsEnum::Resolver));
					{
						FDropdown(Vars::Logging::Resolver::LogTo);
					}
					PopTransparent();
				} EndSection();
			}
			EndTable();
		}
		break;
	}

	case 2:
	{
		if (Section("##Output", false, GetWindowHeight() - GetStyle().WindowPadding.y * 2))
		{
			for (auto& tOutput : m_vOutput)
			{
				ImVec2 vOriginalPos = GetCursorPos();
				size_t iLines = 1;

				float flWidth = GetWindowWidth() - GetStyle().WindowPadding.x * 2;
				if (tOutput.m_sFunction != "")
				{
					float flTitleWidth = 0.f;

					PushStyleColor(ImGuiCol_Text, ColorToVec(tOutput.tAccent));

					auto vWrapped = WrapText(tOutput.m_sFunction, flWidth);
					for (size_t i = 0; i < vWrapped.size(); i++)
					{
						FText(vWrapped[i].c_str());
						if (i == vWrapped.size() - 1)
							flTitleWidth = FCalcTextSize(vWrapped[i].c_str()).x + H::Draw.Scale(4);
					}
					iLines = vWrapped.size();

					PopStyleColor();

					vWrapped = WrapText(tOutput.m_sLog, flWidth - flTitleWidth);
					if (!vWrapped.empty())
					{
						SameLine(flTitleWidth + GetStyle().WindowPadding.x);
						FText(vWrapped.front().c_str());

						if (vWrapped.size() > 1)
						{
							std::string sLog = "";
							for (size_t i = 1; i < vWrapped.size(); i++)
							{
								sLog += vWrapped[i].c_str();
								if (i != vWrapped.size() - 1)
									sLog += " ";
							}
							vWrapped = WrapText(sLog, flWidth);
							for (size_t i = 0; i < vWrapped.size(); i++)
							{
								FText(vWrapped[i].c_str());
								if (i == vWrapped.size() - 1)
									flTitleWidth = FCalcTextSize(vWrapped[i].c_str()).x + H::Draw.Scale(4);
							}
							iLines += vWrapped.size();
						}
					}
				}
				else
				{
					PushStyleColor(ImGuiCol_Text, ColorToVec(tOutput.tAccent));

					auto vWrapped = WrapText(tOutput.m_sLog, flWidth);
					for (size_t i = 0; i < vWrapped.size(); i++)
						FText(vWrapped[i].c_str());
					iLines = vWrapped.size();

					PopStyleColor();
				}

				SetCursorPos(vOriginalPos); DebugDummy({ flWidth, H::Draw.Scale(13) * iLines + GetStyle().WindowPadding.y });

				if (IsItemHovered() && IsMouseReleased(ImGuiMouseButton_Right))
					OpenPopup(std::format("Output{}", tOutput.m_iID).c_str());
				if (FBeginPopup(std::format("Output{}", tOutput.m_iID).c_str()))
				{
					PushStyleVar(ImGuiStyleVar_ItemSpacing, { H::Draw.Scale(8), H::Draw.Scale(8) });

					if (FSelectable("Copy"))
						SDK::SetClipboard(std::format("{}{}{}", tOutput.m_sFunction, tOutput.m_sFunction != "" ? " " : "", tOutput.m_sLog));

					PopStyleVar();
					EndPopup();
				}
			}
		} EndSection();
		break;
	}
	}
}

void CMenu::MenuMovement(int iMovementTab)
{
	using namespace ImGui;

	switch (iMovementTab)
	{

	case 0:
	default:
	{
		if (BeginTable("MovementMainTable", 2))
		{

			TableNextColumn();
			{
				if (Section("Movement"))
				{
					FDropdown(Vars::Misc::Movement::AutoStrafe);
					PushTransparent(Vars::Misc::Movement::AutoStrafe.Value != Vars::Misc::Movement::AutoStrafeEnum::Directional);
					{
						FSlider(Vars::Misc::Movement::AutoStrafeTurnScale, FSliderEnum::Left);
						FSlider(Vars::Misc::Movement::AutoStrafeMaxDelta, FSliderEnum::Right);
					}
					PopTransparent();
					FToggle(Vars::Misc::Movement::Bunnyhop, FToggleEnum::Left);
					FToggle(Vars::Misc::Movement::EdgeJump, FToggleEnum::Right);
					FToggle(Vars::Misc::Movement::AutoJumpbug, FToggleEnum::Left);
					FToggle(Vars::Misc::Movement::NoPush, FToggleEnum::Right);
					FToggle(Vars::Misc::Movement::AutoRocketJump, FToggleEnum::Left);
					FToggle(Vars::Misc::Movement::AutoCTap, FToggleEnum::Right);
					FToggle(Vars::Misc::Movement::FastStop, FToggleEnum::Left);
					FToggle(Vars::Misc::Movement::FastAccelerate, FToggleEnum::Right);
					FToggle(Vars::Misc::Movement::DuckSpeed, FToggleEnum::Left);
					FToggle(Vars::Misc::Movement::MovementLock, FToggleEnum::Right);
					FToggle(Vars::Misc::Movement::BreakJump, FToggleEnum::Left);
					FToggle(Vars::Misc::Movement::ShieldTurnRate, FToggleEnum::Right);
				} EndSection();
			}

			TableNextColumn();
			{
				if (Section("Advanced Movement"))
				{
					FToggle(Vars::Misc::Movement::EdgeBug, FToggleEnum::Left);
					FToggle(Vars::Misc::Movement::EdgeBugNotify, FToggleEnum::Right);
					PushTransparent(!Vars::Misc::Movement::EdgeBug.Value);
					FToggle(Vars::Misc::Movement::EdgeBugSound);
					PopTransparent();

					Divider();

					FToggle(Vars::Misc::Movement::PixelSurf, FToggleEnum::Left);
					FToggle(Vars::Misc::Movement::NullMovement, FToggleEnum::Right);
					PushTransparent(!Vars::Misc::Movement::PixelSurf.Value);
					FSlider(Vars::Misc::Movement::PixelSurfSensitivity);
					PopTransparent();

					Divider();

					FToggle(Vars::Misc::Movement::AutoAlign, FToggleEnum::Left);
					FToggle(Vars::Misc::Movement::SlideWalk, FToggleEnum::Right);
					FToggle(Vars::Misc::Movement::CrouchBoost);
				} EndSection();


				if (Section("Movement HUD"))
				{
					FToggle(Vars::HUD::Speedometer::Enabled, FToggleEnum::Left);
					FToggle(Vars::HUD::VelocityGraph::Enabled, FToggleEnum::Right);

					PushTransparent(!Vars::HUD::Speedometer::Enabled.Value);
					FDropdown(Vars::HUD::Speedometer::Style);
					FToggle(Vars::HUD::Speedometer::ShowVertical, FToggleEnum::Left);
					FToggle(Vars::HUD::Speedometer::ColorBySpeed, FToggleEnum::Right);
					PopTransparent();

					Divider();

					PushTransparent(!Vars::HUD::VelocityGraph::Enabled.Value);
					FSlider(Vars::HUD::VelocityGraph::Width, FSliderEnum::Left);
					FSlider(Vars::HUD::VelocityGraph::Height, FSliderEnum::Right);
					FSlider(Vars::HUD::VelocityGraph::MaxSpeed);
					FToggle(Vars::HUD::VelocityGraph::ShowPeakSpeed, FToggleEnum::Left);
					FToggle(Vars::HUD::VelocityGraph::ShowAvgSpeed, FToggleEnum::Right);
					PopTransparent();
				} EndSection();

				if (Vars::Debug::Options.Value)
				{
					if (Section("##Debug Movement"))
					{
						FSlider(Vars::Misc::Movement::TimingOffset);
						FSlider(Vars::Misc::Movement::ChokeCount);
						FSlider(Vars::Misc::Movement::ApplyAbove);
					} EndSection();
				}
			}
			EndTable();
		}
		break;
	}

	}
}

void CMenu::MenuSettings(int iTab)
{
	using namespace ImGui;

	switch (iTab)
	{

	case 0:
	{
		if (BeginTable("ConfigSettingsTable", 2))
		{


			auto drawConfigs = [](std::string& sStaticName, bool bVisual = false)
				{
					auto& sPath = !bVisual ? F::Configs.m_sConfigPath : F::Configs.m_sVisualsPath;
					auto& sConfig = !bVisual ? F::Configs.m_sCurrentConfig : F::Configs.m_sCurrentVisuals;
					auto sType = !bVisual ? "Config" : "Visual";

					FSDropdown("Name", &sStaticName, {}, FSDropdownEnum::AutoUpdate, -H::Draw.Unscale(FCalcTextSize("CREATE").x + FCalcTextSize("FOLDER").x) - 72);
					PushDisabled(sStaticName.empty());
					{
						if (FButton("Create", FButtonEnum::Fit | FButtonEnum::SameLine, { 0, 40 }))
						{
							if (!std::filesystem::exists(sPath + sStaticName))
							{
								if (!bVisual)
									F::Configs.SaveConfig(sStaticName);
								else
									F::Configs.SaveVisual(sStaticName);
							}
							sStaticName.clear();
						}
					}
					PopDisabled();
					if (FButton("Folder", FButtonEnum::Fit | FButtonEnum::SameLine, { 0, 40 }))
						ShellExecuteA(NULL, NULL, sPath.c_str(), NULL, NULL, SW_SHOWNORMAL);

					std::vector<std::pair<std::filesystem::directory_entry, std::string>> vConfigs = {};
					bool bDefaultFound = false;
					for (auto& entry : std::filesystem::directory_iterator(sPath))
					{
						if (!entry.is_regular_file() || entry.path().extension() != F::Configs.m_sConfigExtension)
							continue;

						std::string sConfigName = entry.path().filename().string();
						sConfigName.erase(sConfigName.end() - F::Configs.m_sConfigExtension.size(), sConfigName.end());
						if (FNV1A::Hash32(sConfigName.c_str()) == FNV1A::Hash32Const("default"))
							bDefaultFound = true;

						vConfigs.emplace_back(entry, sConfigName);
					}
					if (!bVisual)
					{
						if (!bDefaultFound)
							F::Configs.SaveConfig("default");
						std::sort(vConfigs.begin(), vConfigs.end(), [&](const auto& a, const auto& b) -> bool
							{

								if (FNV1A::Hash32(a.second.c_str()) == FNV1A::Hash32Const("default"))
									return true;
								if (FNV1A::Hash32(b.second.c_str()) == FNV1A::Hash32Const("default"))
									return false;

								return a.second < b.second;
							});
					}

					for (auto& [entry, sConfigName] : vConfigs)
					{
						bool bCurrentConfig = FNV1A::Hash32(sConfigName.c_str()) == FNV1A::Hash32(sConfig.c_str());
						ImVec2 vOriginalPos = GetCursorPos();
						SetCursorPos({ vOriginalPos.x + H::Draw.Scale(2), vOriginalPos.y + H::Draw.Scale(2) });
						if (IconButton(bCurrentConfig ? ICON_MD_REFRESH : ICON_MD_DOWNLOAD))
						{
							if (!bVisual)
								F::Configs.LoadConfig(sConfigName);
							else
								F::Configs.LoadVisual(sConfigName);
						}

						{
							float flTextStartX = vOriginalPos.x + H::Draw.Scale(43);
							ImVec2 vTextSize = FCalcTextSize(sConfigName.c_str());
							SetCursorPos({ flTextStartX, vOriginalPos.y + (H::Draw.Scale(28) - vTextSize.y) / 2 });
							float flRightButtonsPadding = H::Draw.Scale(9 + 25 * 2);
							float flTextWidth = std::max(0.f, GetWindowWidth() - flRightButtonsPadding - flTextStartX);
							TextColored(bCurrentConfig ? F::Render.Active.Value : F::Render.Inactive.Value, TruncateText(sConfigName, flTextWidth).c_str());
						}

						int iOffset = 9;

						SetCursorPos({ GetWindowWidth() - H::Draw.Scale(iOffset += 25), vOriginalPos.y + H::Draw.Scale(2) });
						if (IconButton(ICON_MD_DELETE))
							OpenPopup(std::format("Confirmation## Remove{}{}", sType, sConfigName).c_str());

						SetCursorPos({ GetWindowWidth() - H::Draw.Scale(iOffset += 25), vOriginalPos.y + H::Draw.Scale(2) });
						if (IconButton(ICON_MD_SAVE))
						{
							if (!bCurrentConfig || !bVisual && !F::Configs.m_sCurrentVisuals.empty())
								OpenPopup(std::format("Confirmation## Save{}{}", sType, sConfigName).c_str());
							else if (!bVisual)
								F::Configs.SaveConfig(sConfigName);
							else
								F::Configs.SaveVisual(sConfigName);
						}

						if (FBeginPopupModal(std::format("Confirmation## Save{}{}", sType, sConfigName).c_str(), nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_AlwaysUseWindowPadding))
						{
							FText(std::format("Do you really want to override '{}'?", sConfigName).c_str());

							if (FButton("Yes, override", FButtonEnum::Left))
							{
								if (!bVisual)
									F::Configs.SaveConfig(sConfigName);
								else
									F::Configs.SaveVisual(sConfigName);
								CloseCurrentPopup();
							}
							if (FButton("No", FButtonEnum::Right | FButtonEnum::SameLine))
								CloseCurrentPopup();

							EndPopup();
						}

						if (FBeginPopupModal(std::format("Confirmation## Remove{}{}", sType, sConfigName).c_str(), nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_AlwaysUseWindowPadding))
						{
							FText(std::format("Do you really want to remove '{}'?", sConfigName).c_str());

							PushDisabled(!bVisual && FNV1A::Hash32(sConfigName.c_str()) == FNV1A::Hash32Const("default"));
							{
								if (FButton("Yes, delete", FButtonEnum::Fit))
								{
									if (!bVisual)
										F::Configs.DeleteConfig(sConfigName);
									else
										F::Configs.DeleteVisual(sConfigName);
									CloseCurrentPopup();
								}
							}
							PopDisabled();
							if (FButton("Yes, reset", FButtonEnum::Fit | FButtonEnum::SameLine))
							{
								if (!bVisual)
									F::Configs.ResetConfig(sConfigName);
								else
									F::Configs.ResetVisual(sConfigName);
								CloseCurrentPopup();
							}
							if (FButton("No", FButtonEnum::Fit | FButtonEnum::SameLine))
								CloseCurrentPopup();

							EndPopup();
						}

						SetCursorPos(vOriginalPos); DebugDummy({ 0, H::Draw.Scale(28) });
					}
					DebugDummy({ 0, H::Draw.Scale(7) });
				};

			TableNextColumn();
			if (Section("Config"))
			{
				static std::string sStaticName;


				drawConfigs(sStaticName);
			} EndSection();
			SetCursorPosX(GetCursorPosX() + 8);
			PushStyleColor(ImGuiCol_Text, F::Render.Inactive.Value);
			FText("Built @ " __DATE__ ", " __TIME__ ", " __CONFIGURATION__);
			PopStyleColor();


			TableNextColumn();
			if (Section("Visuals"))
			{
				static std::string sStaticName;

				drawConfigs(sStaticName, true);
			} EndSection();

			EndTable();
		}
		break;
	}

	case 1:
	{

		static std::string sBindSearch;
		static int iTypeFilter = -1;


		int iTotalBinds = static_cast<int>(F::Binds.m_vBinds.size());
		int iActiveBinds = 0;
		for (const auto& b : F::Binds.m_vBinds)
			if (b.m_bEnabled && F::Binds.WillBeEnabled(static_cast<int>(&b - &F::Binds.m_vBinds[0])))
				iActiveBinds++;

		if (Section("Settings", 8))
		{
			auto vTable = WidgetTable(3, H::Draw.Scale(24));

			if (BeginWidgetTable(0, vTable))
			{
				FToggle(Vars::Menu::BindWindow);
			} EndChild();

			if (BeginWidgetTable(1, vTable))
			{
				FToggle(Vars::Menu::BindWindowTitle);
			} EndChild();

			if (BeginWidgetTable(2, vTable))
			{
				FToggle(Vars::Menu::MenuShowsBinds);
			} EndChild();
		} EndSection();


		if (Section("Quick Presets", 8))
		{
			auto addPresetBind = [](const char* name, int type, int info, int key = 0) {
				Bind_t preset;
				preset.m_sName = name;
				preset.m_iType = type;
				preset.m_iInfo = info;
				preset.m_iKey = key;
				preset.m_bEnabled = true;
				F::Binds.AddBind(DEFAULT_BIND, preset);
			};

		if (FButton("Sniper", FButtonEnum::Left, { 0, 30 }))
			addPresetBind("Sniper", BindEnum::Class, BindEnum::ClassEnum::Sniper);
		if (FButton("Spy", FButtonEnum::Right | FButtonEnum::SameLine, { 0, 30 }))
			addPresetBind("Spy", BindEnum::Class, BindEnum::ClassEnum::Spy);
		if (FButton("Hitscan", FButtonEnum::Left, { 0, 30 }))
			addPresetBind("Hitscan", BindEnum::WeaponType, BindEnum::WeaponTypeEnum::Hitscan);
		if (FButton("Projectile", FButtonEnum::Right | FButtonEnum::SameLine, { 0, 30 }))
			addPresetBind("Projectile", BindEnum::WeaponType, BindEnum::WeaponTypeEnum::Projectile);
		if (FButton("Melee", FButtonEnum::Left, { 0, 30 }))
			addPresetBind("Melee", BindEnum::WeaponType, BindEnum::WeaponTypeEnum::Melee);
		if (FButton("Primary", FButtonEnum::Right | FButtonEnum::SameLine, { 0, 30 }))
			addPresetBind("Primary", BindEnum::ItemSlot, 0);
		} EndSection();


		if (Section("Filter", 8))
		{

			PushStyleColor(ImGuiCol_Text, F::Render.Accent.Value);
			FText(std::format("Binds: {} total, {} active", iTotalBinds, iActiveBinds).c_str());
			PopStyleColor();


			FInputText("Search binds...", sBindSearch, H::Draw.Scale(200), ImGuiInputTextFlags_None);
			SameLine();
			if (FButton(ICON_MD_CLEAR, FButtonEnum::Fit, { 30, 30 }, 0, F::Render.IconFont))
				sBindSearch.clear();


			FDropdown("Type filter", &iTypeFilter, { "All", "Key", "Class", "Weapon", "Slot" }, { -1, 0, 1, 2, 3 }, FDropdownEnum::None);
		} EndSection();

		if (Section("Binds"))
		{
			static int iBind = DEFAULT_BIND;
			static Bind_t tBind = {};

			static int bParent = false;
			if (bParent)
				SetMouseCursor(ImGuiMouseCursor_Hand);

			auto vTable = WidgetTable(2, H::Draw.Scale(104));

			if (BeginWidgetTable(0, vTable))
			{
				FSDropdown("Name", &tBind.m_sName, {}, FDropdownEnum::Left | FSDropdownEnum::AutoUpdate);
				{
					auto sParent = bParent ? "..." : tBind.m_iParent != DEFAULT_BIND && tBind.m_iParent < F::Binds.m_vBinds.size() ? F::Binds.m_vBinds[tBind.m_iParent].m_sName : "None";
					if (FButton(std::format("Parent: {}", sParent).c_str(), FButtonEnum::Right | FButtonEnum::SameLine | FButtonEnum::NoUpper, { 0, 40 }))
						bParent = 2;
				}
				FDropdown("Type", &tBind.m_iType, { "Key", "Class", "Weapon type", "Item slot" }, {}, FDropdownEnum::Left);
				switch (tBind.m_iType)
				{
				case BindEnum::Key: tBind.m_iInfo = std::clamp(tBind.m_iInfo, 0, 2); FDropdown("Behavior", &tBind.m_iInfo, { "Hold", "Toggle", "Double click" }, {}, FDropdownEnum::Right); break;
				case BindEnum::Class: tBind.m_iInfo = std::clamp(tBind.m_iInfo, 0, 8); FDropdown("Class", &tBind.m_iInfo, { "Scout", "Soldier", "Pyro", "Demoman", "Heavy", "Engineer", "Medic", "Sniper", "Spy" }, {}, FDropdownEnum::Right); break;
				case BindEnum::WeaponType: tBind.m_iInfo = std::clamp(tBind.m_iInfo, 0, 3); FDropdown("Weapon type", &tBind.m_iInfo, { "Hitscan", "Projectile", "Melee", "Throwable" }, {}, FDropdownEnum::Right); break;
				case BindEnum::ItemSlot: tBind.m_iInfo = std::max(tBind.m_iInfo, 0); FDropdown("Item slot", &tBind.m_iInfo, { "1", "2", "3", "4", "5", "6", "7", "8", "9" }, {}, FDropdownEnum::Right); break;
				}
			} EndChild();

			if (BeginWidgetTable(1, vTable))
			{
				int iNot = tBind.m_bNot;
				FDropdown("While", &iNot, { "Active", "Not active" }, {}, FDropdownEnum::Left);
				tBind.m_bNot = iNot;
				FDropdown("Visibility", &tBind.m_iVisibility, { "Always", "While active", "Hidden" }, {}, FDropdownEnum::Right);
				if (tBind.m_iType == 0)
					FKeybind("Key", tBind.m_iKey, FButtonEnum::None, { Vars::Menu::PrimaryKey[DEFAULT_BIND], Vars::Menu::SecondaryKey[DEFAULT_BIND] }, { 0, 40 }, -96);


				bool bCreate = false, bClear = false, bParent = true;
				if (tBind.m_iParent != DEFAULT_BIND)
					bParent = F::Binds.m_vBinds.size() > tBind.m_iParent;

				SetCursorPos({ GetWindowWidth() - H::Draw.Scale(96), H::Draw.Scale(56) });
				PushDisabled(!bParent || !(tBind.m_iType == BindEnum::Key ? tBind.m_iKey : true));
				{
					bool bMatch = iBind != DEFAULT_BIND && F::Binds.m_vBinds.size() > iBind;
					bCreate = FButton(bMatch ? ICON_MD_SETTINGS : ICON_MD_ADD, FButtonEnum::None, { 40, 40 }, 0, F::Render.IconFont);
				}
				PopDisabled();


				SetCursorPos({ GetWindowWidth() - H::Draw.Scale(48), H::Draw.Scale(56) });
				bClear = FButton(ICON_MD_CLEAR, FButtonEnum::None, { 40, 40 }, 0, F::Render.IconFont);

				if (bCreate)
					F::Binds.AddBind(iBind, tBind);
				if (bCreate || bClear)
				{
					iBind = DEFAULT_BIND;
					tBind = {};
				}
			} EndChild();

			PushStyleColor(ImGuiCol_Text, F::Render.Inactive.Value);
			SetCursorPos({ H::Draw.Scale(13), H::Draw.Scale(128) });
			FText("Binds");
			SetCursorPosY(GetCursorPosY() - H::Draw.Scale(5));
			PopStyleColor();

			auto numberToIndex = [](int iNumber, int iLayer)
				{
					int iIndex = -1, i = -1;

					std::unordered_map<int, bool> mBinds = {};
					std::function<void(int)> getBinds = [&](int iParent)
						{
							for (auto it = F::Binds.m_vBinds.begin(); it < F::Binds.m_vBinds.end(); it++)
							{
								int _iBind = std::distance(F::Binds.m_vBinds.begin(), it);
								auto& _tBind = *it;
								if (iParent != _tBind.m_iParent || mBinds.contains(_iBind))
									continue;

								mBinds[_iBind] = true;

								i++;

								if (iIndex == -1 && iParent == iLayer && iNumber <= i)
									iIndex = _iBind;
								getBinds(_iBind);
							}
						};
					getBinds(DEFAULT_BIND);

					return iIndex;
				};
			auto positionToIndex = [&](ImVec2 vPos, int iLayer = DEFAULT_BIND)
				{
					int iIndex = floorf((vPos.y - GetCursorPosY() - H::Draw.Scale(4)) / H::Draw.Scale(36));
					iIndex = std::clamp(iIndex, 0, int(F::Binds.m_vBinds.size() - 1));
					iIndex = numberToIndex(iIndex, iLayer);
					return iIndex;
				};

			static int iDragging = -1, iLayer = DEFAULT_BIND;
			if (!IsMouseDown(ImGuiMouseButton_Left))
				iDragging = -1;
			else if (iDragging != -1)
			{
				int iTo = positionToIndex(GetMousePos() - GetDrawPos(), iLayer);
				if (iTo != -1 && iDragging != iTo)
				{
					SDK::Output("Dragged", std::format("{} -> {}", iDragging, iTo).c_str(), { 255, 0, 255 }, OUTPUT_CONSOLE | OUTPUT_DEBUG);
					F::Binds.Move(iDragging, iTo);
					iDragging = iTo;
				}
			}

			std::unordered_map<int, bool> mBinds = {};
			std::function<void(int, int)> getBinds = [&](int iParent, int x)
				{
					for (auto it = F::Binds.m_vBinds.begin(); it < F::Binds.m_vBinds.end(); it++)
					{
						int _iBind = std::distance(F::Binds.m_vBinds.begin(), it);
						auto& _tBind = *it;
						if (iParent != DEFAULT_BIND - 1 && iParent != _tBind.m_iParent || mBinds.contains(_iBind))
							continue;

					mBinds[_iBind] = true;


						if (!sBindSearch.empty())
						{
							std::string sNameLower = _tBind.m_sName;
							std::string sSearchLower = sBindSearch;
							std::transform(sNameLower.begin(), sNameLower.end(), sNameLower.begin(), ::tolower);
							std::transform(sSearchLower.begin(), sSearchLower.end(), sSearchLower.begin(), ::tolower);
							if (sNameLower.find(sSearchLower) == std::string::npos)
							{
								if (iParent != DEFAULT_BIND - 1)
									getBinds(_iBind, x + 1);
								continue;
							}
						}


						if (iTypeFilter != -1 && _tBind.m_iType != iTypeFilter)
						{
							if (iParent != DEFAULT_BIND - 1)
								getBinds(_iBind, x + 1);
							continue;
						}

						std::string sType; std::string sInfo;
						switch (_tBind.m_iType)
						{
						case BindEnum::Key:
							switch (_tBind.m_iInfo)
							{
							case BindEnum::KeyEnum::Hold: { sType = "hold"; break; }
							case BindEnum::KeyEnum::Toggle: { sType = "toggle"; break; }
							case BindEnum::KeyEnum::DoubleClick: { sType = "double"; break; }
							}
							sInfo = VK2STR(_tBind.m_iKey);
							break;
						case BindEnum::Class:
							sType = "class";
							switch (_tBind.m_iInfo)
							{
							case BindEnum::ClassEnum::Scout: { sInfo = "scout"; break; }
							case BindEnum::ClassEnum::Soldier: { sInfo = "soldier"; break; }
							case BindEnum::ClassEnum::Pyro: { sInfo = "pyro"; break; }
							case BindEnum::ClassEnum::Demoman: { sInfo = "demoman"; break; }
							case BindEnum::ClassEnum::Heavy: { sInfo = "heavy"; break; }
							case BindEnum::ClassEnum::Engineer: { sInfo = "engineer"; break; }
							case BindEnum::ClassEnum::Medic: { sInfo = "medic"; break; }
							case BindEnum::ClassEnum::Sniper: { sInfo = "sniper"; break; }
							case BindEnum::ClassEnum::Spy: { sInfo = "spy"; break; }
							}
							break;
						case BindEnum::WeaponType:
							sType = "weapon";
							switch (_tBind.m_iInfo)
							{
							case BindEnum::WeaponTypeEnum::Hitscan: { sInfo = "hitscan"; break; }
							case BindEnum::WeaponTypeEnum::Projectile: { sInfo = "projectile"; break; }
							case BindEnum::WeaponTypeEnum::Melee: { sInfo = "melee"; break; }
							case BindEnum::WeaponTypeEnum::Throwable: { sInfo = "throwable"; break; }
							}
							break;
						case BindEnum::ItemSlot:
							sType = "slot";
							sInfo = std::format("{}", _tBind.m_iInfo + 1);
							break;
						}
						if (_tBind.m_bNot && (_tBind.m_iType != BindEnum::Key || _tBind.m_iInfo == BindEnum::KeyEnum::Hold))
							sType = std::format("not {}", sType);

						ImVec2 vOriginalPos = { H::Draw.Scale(8) + H::Draw.Scale(28) * std::min(x, 3), GetCursorPosY() + H::Draw.Scale(8) };


						bool bIsActive = _tBind.m_bEnabled && F::Binds.WillBeEnabled(_iBind);


						ImVec4 tTypeTint = ImVec4(0, 0, 0, 0);
						switch (_tBind.m_iType)
						{
						case BindEnum::Key: tTypeTint = ImVec4(0.4f, 0.6f, 1.0f, 0.15f); break;
						case BindEnum::Class: tTypeTint = ImVec4(0.4f, 1.0f, 0.4f, 0.15f); break;
						case BindEnum::WeaponType: tTypeTint = ImVec4(1.0f, 0.6f, 0.2f, 0.15f); break;
						case BindEnum::ItemSlot: tTypeTint = ImVec4(1.0f, 0.4f, 1.0f, 0.15f); break;
						}


						float flWidth = GetWindowWidth() - GetStyle().WindowPadding.x * 2 - H::Draw.Scale(28) * std::min(x, 3);
						float flHeight = H::Draw.Scale(28);
						ImVec2 vDrawPos = GetDrawPos() + vOriginalPos;


						if (bIsActive && I::GlobalVars)
						{
							float flPulse = 0.5f + 0.5f * sinf(I::GlobalVars->curtime * 3.0f);
							ImVec4 glowColor = F::Render.Accent.Value;
							glowColor.w = 0.3f * flPulse;
							GetWindowDrawList()->AddRectFilled(
								{ vDrawPos.x - 2, vDrawPos.y - 2 },
								{ vDrawPos.x + flWidth + 2, vDrawPos.y + flHeight + 2 },
								GetColorU32(glowColor), H::Draw.Scale(6));
						}

						if (iBind != _iBind)
						{

							GetWindowDrawList()->AddRectFilled(vDrawPos, { vDrawPos.x + flWidth, vDrawPos.y + flHeight }, F::Render.Background1p5, H::Draw.Scale(4));

							GetWindowDrawList()->AddRectFilled(vDrawPos, { vDrawPos.x + flWidth, vDrawPos.y + flHeight }, GetColorU32(tTypeTint), H::Draw.Scale(4));
						}
						else
						{
							ImColor tColor = F::Render.Background1p5L;
							GetWindowDrawList()->AddRectFilled(vDrawPos, { vDrawPos.x + flWidth, vDrawPos.y + flHeight }, tColor, H::Draw.Scale(4));

							GetWindowDrawList()->AddRectFilled(vDrawPos, { vDrawPos.x + flWidth, vDrawPos.y + flHeight }, GetColorU32(tTypeTint), H::Draw.Scale(4));

							tColor = ColorToVec((VecToColor(F::Render.Background1p5)).Lerp({ 127, 127, 127 }, 1.f / 9, LerpEnum::NoAlpha));
							float flInset = H::Draw.Scale(0.5f) - 0.5f;
							GetWindowDrawList()->AddRect({ vDrawPos.x + flInset, vDrawPos.y + flInset }, { vDrawPos.x - flInset + flWidth, vDrawPos.y - flInset + flHeight }, tColor, H::Draw.Scale(4), ImDrawFlags_None, H::Draw.Scale());
						}


						if (bIsActive)
						{
							GetWindowDrawList()->AddRectFilled(
								{ vDrawPos.x, vDrawPos.y },
								{ vDrawPos.x + H::Draw.Scale(3), vDrawPos.y + flHeight },
								GetColorU32(F::Render.Accent.Value), H::Draw.Scale(2));
						}


						if (x > 3)
						{
							auto sText = std::format("-> {}", x);
							SetCursorPos({ vOriginalPos.x - FCalcTextSize(sText.c_str()).x - H::Draw.Scale(10), vOriginalPos.y + H::Draw.Scale(7) });
							FText(sText.c_str());
						}

						float flTextWidth = flWidth - H::Draw.Scale(152);
						PushTransparent(!F::Binds.WillBeEnabled(_iBind), true);

						SetCursorPos({ vOriginalPos.x + H::Draw.Scale(9), vOriginalPos.y + H::Draw.Scale(7) });
						FText(TruncateText(_tBind.m_sName, flTextWidth * (1.f / 3) - H::Draw.Scale(20)).c_str());

						SetCursorPos({ vOriginalPos.x + flTextWidth * (1.f / 3), vOriginalPos.y + H::Draw.Scale(7) });
						FText(sType.c_str());

						SetCursorPos({ vOriginalPos.x + flTextWidth * (2.f / 3), vOriginalPos.y + H::Draw.Scale(7) });
						FText(sInfo.c_str());


						int iOffset = 1;

						SetCursorPos({ vOriginalPos.x + flWidth - H::Draw.Scale(iOffset += 25), vOriginalPos.y + H::Draw.Scale(2) });
						bool bDelete = IconButton(ICON_MD_DELETE);


						SetCursorPos({ vOriginalPos.x + flWidth - H::Draw.Scale(iOffset += 25), vOriginalPos.y + H::Draw.Scale(2) });
						if (IconButton(ICON_MD_CONTENT_COPY))
						{
							Bind_t tDupe = _tBind;
							tDupe.m_sName = _tBind.m_sName + " (copy)";
							F::Binds.AddBind(DEFAULT_BIND, tDupe);
						}

						SetCursorPos({ vOriginalPos.x + flWidth - H::Draw.Scale(iOffset += 25), vOriginalPos.y + H::Draw.Scale(2) });
						if (IconButton(ICON_MD_EDIT))
							CurrentBind = CurrentBind != _iBind ? _iBind : DEFAULT_BIND;

						SetCursorPos({ vOriginalPos.x + flWidth - H::Draw.Scale(iOffset += 25), vOriginalPos.y + H::Draw.Scale(2) });
						if (IconButton(!_tBind.m_bNot ? ICON_MD_CODE : ICON_MD_CODE_OFF))
							_tBind.m_bNot = !_tBind.m_bNot;

						PushTransparent(Transparent || _tBind.m_iVisibility == BindVisibilityEnum::Hidden, true);
						SetCursorPos({ vOriginalPos.x + flWidth - H::Draw.Scale(iOffset += 25), vOriginalPos.y + H::Draw.Scale(2) });
						if (IconButton(_tBind.m_iVisibility == BindVisibilityEnum::Always ? ICON_MD_VISIBILITY : ICON_MD_VISIBILITY_OFF))
							_tBind.m_iVisibility = (_tBind.m_iVisibility + 1) % 3;
						PopTransparent(1, 1);

						SetCursorPos({ vOriginalPos.x + flWidth - H::Draw.Scale(iOffset += 25), vOriginalPos.y + H::Draw.Scale(2) });
						if (IconButton(_tBind.m_bEnabled ? ICON_MD_TOGGLE_ON : ICON_MD_TOGGLE_OFF))
							_tBind.m_bEnabled = !_tBind.m_bEnabled;

						SetCursorPos(vOriginalPos);
						bool bClicked = Button(std::format("##{}", _iBind).c_str(), { flWidth, flHeight });
						bool bPopup = IsItemClicked(ImGuiMouseButton_Right);

						PopTransparent(1, 1);

						if (bClicked)
						{
							if (!bParent)
							{
								iBind = _iBind;
								tBind = _tBind;
							}
							else
							{
								bParent = false;
								tBind.m_iParent = _iBind;


								int _iBind2 = _iBind;
								Bind_t _tBind2;
								while (F::Binds.GetBind(_iBind2, &_tBind2))
								{
									if (_iBind2 == iBind)
										tBind.m_iParent = DEFAULT_BIND;
									_iBind2 = _tBind2.m_iParent;
								}
							}
						}
						else if (bPopup)
							OpenPopup(std::format("RightClicked{}", _iBind).c_str());
						else if (iDragging == -1 && IsItemHovered() && IsMouseDown(ImGuiMouseButton_Left))
							iDragging = _iBind, iLayer = iParent;
						if (bDelete)
						{
							if (U::KeyHandler.Down(VK_SHIFT))
								F::Binds.RemoveBind(_iBind);
							else
								OpenPopup(std::format("Confirmation## DeleteBind{}", _iBind).c_str());
						}
						if (FBeginPopupModal(std::format("Confirmation## DeleteBind{}", _iBind).c_str(), nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_AlwaysUseWindowPadding))
						{
							FText(std::format("Do you really want to delete '{}'{}?", _tBind.m_sName, F::Binds.HasChildren(_iBind) ? " and all of its children" : "").c_str());

							if (FButton("Yes", FButtonEnum::Left))
							{
								F::Binds.RemoveBind(_iBind);
								CloseCurrentPopup();

								iBind = DEFAULT_BIND;
								tBind = {};
							}
							if (FButton("No", FButtonEnum::Right | FButtonEnum::SameLine))
								CloseCurrentPopup();

							EndPopup();
						}
						if (FBeginPopup(std::format("RightClicked{}", _iBind).c_str()))
						{
							PushStyleVar(ImGuiStyleVar_ItemSpacing, { H::Draw.Scale(8), 0 });

							{
								static std::string sInput = "";

								bool bEnter = FInputText("Name...", sInput, H::Draw.Scale(284), ImGuiInputTextFlags_EnterReturnsTrue);
								if (!IsItemFocused())
									sInput = _tBind.m_sName;
								if (bEnter)
									_tBind.m_sName = sInput;
							}

							FDropdown("Type", &_tBind.m_iType, { "Key", "Class", "Weapon type", "Item slot" }, {}, FDropdownEnum::Left);
							switch (_tBind.m_iType)
							{
							case BindEnum::Key: _tBind.m_iInfo = std::clamp(_tBind.m_iInfo, 0, 2); FDropdown("Behavior", &_tBind.m_iInfo, { "Hold", "Toggle", "Double click" }, {}, FDropdownEnum::Right); break;
							case BindEnum::Class: _tBind.m_iInfo = std::clamp(_tBind.m_iInfo, 0, 8); FDropdown("Class", &_tBind.m_iInfo, { "Scout", "Soldier", "Pyro", "Demoman", "Heavy", "Engineer", "Medic", "Sniper", "Spy" }, {}, FDropdownEnum::Right); break;
							case BindEnum::WeaponType: _tBind.m_iInfo = std::clamp(_tBind.m_iInfo, 0, 3); FDropdown("Weapon type", &_tBind.m_iInfo, { "Hitscan", "Projectile", "Melee", "Throwable" }, {}, FDropdownEnum::Right); break;
							case BindEnum::ItemSlot: _tBind.m_iInfo = std::max(_tBind.m_iInfo, 0); FDropdown("Item slot", &_tBind.m_iInfo, { "1", "2", "3", "4", "5", "6", "7", "8", "9" }, {}, FDropdownEnum::Right); break;
							}
							if (_tBind.m_iType == BindEnum::Key)
								FKeybind("Key", _tBind.m_iKey);

							PopStyleVar();
							EndPopup();
						}

						if (iParent != DEFAULT_BIND - 1)
							getBinds(_iBind, x + 1);
					}
				};
			getBinds(DEFAULT_BIND, 0);


			if (F::Binds.m_vBinds.size() > mBinds.size())
			{
				PushStyleColor(ImGuiCol_Text, F::Render.Inactive.Value);
				SetCursorPos({ H::Draw.Scale(13), GetCursorPosY() + H::Draw.Scale(5) });
				FText("Dangling");
				SetCursorPosY(GetCursorPosY() - H::Draw.Scale(5));
				PopStyleColor();

				getBinds(DEFAULT_BIND - 1, 0);
			}

			if (bParent == 2)
				bParent = 1;
			else if (bParent && IsMouseReleased(ImGuiMouseButton_Left))
			{
				bParent = false;
				tBind.m_iParent = DEFAULT_BIND;
			}
		} EndSection();
		break;
	}

	case 2:
	{
		static TextEditor TextEditor;
		static std::string CurrentMaterial;
		static bool LockedMaterial;

		bool bTable = false;
		if (!CurrentMaterial.empty())
			bTable = BeginTable("MaterialsTable", 2);
		{
			if (bTable)
			{
				TableSetupColumn("MaterialsTable1", ImGuiTableColumnFlags_WidthFixed, H::Draw.Scale(288));
				TableSetupColumn("MaterialsTable2", ImGuiTableColumnFlags_WidthFixed, GetWindowWidth());


				TableNextColumn();
			}

			if (Section("Manager"))
			{
				static std::string sStaticName;

				FSDropdown("Name", &sStaticName, {}, FSDropdownEnum::AutoUpdate, -H::Draw.Unscale(FCalcTextSize("CREATE").x + FCalcTextSize("FOLDER").x) - 72);
				PushDisabled(sStaticName.empty());
				{
					if (FButton("Create", FButtonEnum::Fit | FButtonEnum::SameLine, { 0, 40 }))
					{
						F::Materials.AddMaterial(sStaticName.c_str());
						sStaticName.clear();
					}
				}
				PopDisabled();
				if (FButton("Folder", FButtonEnum::Fit | FButtonEnum::SameLine, { 0, 40 }))
					ShellExecuteA(NULL, NULL, F::Configs.m_sMaterialsPath.c_str(), NULL, NULL, SW_SHOWNORMAL);

				std::vector<Material_t> vMaterials;
				for (auto& [_, mat] : F::Materials.m_mMaterials)
					vMaterials.push_back(mat);

				std::sort(vMaterials.begin(), vMaterials.end(), [&](const auto& a, const auto& b) -> bool
					{

						if (FNV1A::Hash32(a.m_sName.c_str()) == FNV1A::Hash32Const("None"))
							return true;
						if (FNV1A::Hash32(b.m_sName.c_str()) == FNV1A::Hash32Const("None"))
							return false;


						if (a.m_bLocked && !b.m_bLocked)
							return true;
						if (!a.m_bLocked && b.m_bLocked)
							return false;

						return a.m_sName < b.m_sName;
					});

				for (auto& tMaterial : vMaterials)
				{
					ImVec2 vOriginalPos = GetCursorPos();

					SetCursorPos({ H::Draw.Scale(17), vOriginalPos.y + H::Draw.Scale(14) });
					TextColored(tMaterial.m_bLocked ? F::Render.Inactive.Value : F::Render.Active.Value, TruncateText(tMaterial.m_sName, GetWindowWidth() - GetStyle().WindowPadding.x * 2 - H::Draw.Scale(56)).c_str());

					int iOffset = 9;
					if (!tMaterial.m_bLocked)
					{
						SetCursorPos({ GetWindowWidth() - H::Draw.Scale(iOffset += 25), vOriginalPos.y + H::Draw.Scale(9) });
						if (IconButton(ICON_MD_DELETE))
							OpenPopup(std::format("Confirmation## DeleteMat{}", tMaterial.m_sName).c_str());
						if (FBeginPopupModal(std::format("Confirmation## DeleteMat{}", tMaterial.m_sName).c_str(), nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_AlwaysUseWindowPadding))
						{
							FText(std::format("Do you really want to delete '{}'?", tMaterial.m_sName).c_str());

							if (FButton("Yes", FButtonEnum::Left))
							{
								F::Materials.RemoveMaterial(tMaterial.m_sName.c_str());
								CloseCurrentPopup();
							}
							if (FButton("No", FButtonEnum::Right | FButtonEnum::SameLine))
								CloseCurrentPopup();

							EndPopup();
						}
					}

					SetCursorPos({ GetWindowWidth() - H::Draw.Scale(iOffset += 25), vOriginalPos.y + H::Draw.Scale(9) });
					if (IconButton(ICON_MD_EDIT))
					{
						CurrentMaterial = tMaterial.m_sName;
						LockedMaterial = tMaterial.m_bLocked;

						TextEditor.SetText(F::Materials.GetVMT(FNV1A::Hash32(CurrentMaterial.c_str())));
						TextEditor.SetReadOnlyEnabled(LockedMaterial);
					}

					SetCursorPos(vOriginalPos); DebugDummy({ 0, H::Draw.Scale(28) });
				}
				DebugDummy({ 0, H::Draw.Scale(7) });
			}
			else
				SetScrollY(0);
			EndSection();


			if (bTable)
			{
				TableNextColumn();
				if (CurrentMaterial.length())
				{
					SetCursorPosY(GetScrollY() + GetStyle().WindowPadding.y);
					if (Section("Editor", 0, GetWindowHeight() - GetStyle().WindowPadding.y * 2, true))
					{

						if (!LockedMaterial)
						{
							if (FButton("Save", FButtonEnum::Fit))
							{
								auto sText = TextEditor.GetText();
								F::Materials.EditMaterial(CurrentMaterial.c_str(), sText.c_str());
							}
							SameLine();
						}
						if (FButton("Close", FButtonEnum::Fit))
							CurrentMaterial = "";
						SetCursorPosY(H::Draw.Scale(52));
						PushStyleColor(ImGuiCol_Text, F::Render.Inactive.Value);
						FText(std::format("{}: {}", LockedMaterial ? "Viewing" : "Editing", CurrentMaterial).c_str(), FTextEnum::Right);
						PopStyleColor();


						DebugDummy({ 0, H::Draw.Scale(8) });

						TextEditor.SetLanguageDefinition(TextEditor::LanguageDefinitionId::Cpp);
						TextEditor.SetPaletteIndex(TextEditor::PaletteIndex::Background, F::Render.Background1);
						TextEditor.SetPaletteIndex(TextEditor::PaletteIndex::Default, F::Render.Active);
						TextEditor.SetPaletteIndex(TextEditor::PaletteIndex::Identifier, F::Render.Active);
						TextEditor.SetPaletteIndex(TextEditor::PaletteIndex::Cursor, F::Render.Active);
						TextEditor.SetPaletteIndex(TextEditor::PaletteIndex::LineNumber, F::Render.Inactive);
						TextEditor.SetPaletteIndex(TextEditor::PaletteIndex::Comment, F::Render.Inactive);
						TextEditor.SetPaletteIndex(TextEditor::PaletteIndex::MultiLineComment, F::Render.Inactive);
						TextEditor.SetPaletteIndex(TextEditor::PaletteIndex::Punctuation, F::Render.Inactive);
						TextEditor.SetPaletteIndex(TextEditor::PaletteIndex::ControlCharacter, ImColor(F::Render.Inactive.Value.x, F::Render.Inactive.Value.y, F::Render.Inactive.Value.z, 0.1f));
						TextEditor.SetPaletteIndex(TextEditor::PaletteIndex::String, F::Render.Accent);

						PushFont(F::Render.FontMono);
						ImVec2 vDrawPos = GetDrawPos() + GetCursorPos();
						TextEditor.Render("TextEditor");
						ImVec2 vSize = GetItemRectSize();
						float flInset = H::Draw.Scale(0.5f) - 0.5f;
						GetWindowDrawList()->AddRect({ vDrawPos.x + flInset, vDrawPos.y + flInset }, { vDrawPos.x - flInset + vSize.x, vDrawPos.y - flInset + vSize.y }, F::Render.Background2, H::Draw.Scale(4), ImDrawFlags_None, H::Draw.Scale());
						PopFont();
					} EndSection();
				}

				EndTable();
			}
		}
		break;
	}

	case 3:
	{
		if (Section("Updates"))
		{
			FText("");
			FText("Added a New THing in Movement MOVEMENT RECORDER");
			FText("");
			FText("Its Not always going to be 100% accurate so Theres a warning on that yk");
			FText("");
			FText("Changed The ping thing to a panel just a test not final at all");
			FText("");
			FText("DO NOT touch the Skinbox Menu It WILL break the game for now prolly wont be there when u read this");
			FText("");
			FText("Demo Stickys MIGHT still be laggy");
			FText("");
			FText("MAJOR AIMBOT OVERHAUL - 7000+ lines of new code added");
			FText("New systems: Solver, Collision, Telemetry, Optimizations, Projectile, Visualization");
			FText("Fast Projectile option added for instant shooting (Aimbot > Projectile)");
			FText("");
			FText("Guys Remeber Cheating Is about vanity");
			FText("");
			PushStyleColor(ImGuiCol_Text, F::Render.Accent.Value);
			FText("Source: github.com/secretlay3r");
			PopStyleColor();
			if (IsItemHovered())
			{
				SetMouseCursor(ImGuiMouseCursor_Hand);
				if (IsMouseClicked(ImGuiMouseButton_Left))
					ShellExecuteA(NULL, NULL, "https://github.com/secretlay3r", NULL, NULL, SW_SHOWNORMAL);
			}
		} EndSection();
		break;
	}

	}
}

void CMenu::MenuHelp(int iTab)
{
	using namespace ImGui;

	switch (iTab)
	{

	case 0:
	{
		if (Section("Welcome to Sentra"))
		{
			FText("Sentra is a comprehensive TF2 modification tool.");
			FText("Use the tabs above to navigate between features.");
			FText("");
			FText("Quick Tips:");
			FText("- Press INSERT to toggle menu visibility");
			FText("- Use the search bar to find specific options");
			FText("- Right-click options for keybind settings");
			FText("- Check the Settings tab for config management");
		} EndSection();

		if (Section("Navigation"))
		{
			FText("VISUALS - ESP, chams, glow, world modifications");
			FText("AIMBOT - Targeting, backtrack, anti-aim settings");
			FText("MOVEMENT - Movement automation, strafe helper, recorder");
			FText("MISC - Automation, exploits, quality of life");
			FText("LOGS - Event logging and player tracking");
			FText("SETTINGS - Config, binds, visual customization");
			FText("DEBUG - Developer options and diagnostics");
		} EndSection();
		break;
	}

	case 1:
	{
		if (Section("Aimbot Overview"))
		{
			FText("The aimbot system supports multiple weapon types:");
			FText("");
			FText("Hitscan - Instant hit weapons (rifles, pistols, etc)");
			FText("Projectile - Travel time weapons (rockets, arrows)");
			FText("Melee - Close range weapons with swing prediction");
		} EndSection();

		if (Section("Targeting"))
		{
			FText("Aim Type - Silent (server-side) or Legit (visible)");
			FText("Target Selection - How targets are prioritized");
			FText("FOV - Field of view for target acquisition");
			FText("Ignore options - Filter out certain targets");
		} EndSection();

		if (Section("Backtrack"))
		{
			FText("Exploits lag compensation to hit past positions.");
			FText("Latency - Fake ping for extended backtrack window");
			FText("Window - Maximum backtrack time in milliseconds");
		} EndSection();
		break;
	}

	case 2:
	{
		if (Section("ESP System"))
		{
			FText("ESP uses a group-based system for flexibility.");
			FText("");
			FText("Create groups to define what entities to draw.");
			FText("Each group has its own targets, conditions, and style.");
			FText("Groups can be toggled via the Active Groups dropdown.");
		} EndSection();

		if (Section("Chams & Glow"))
		{
			FText("Chams - Custom materials for player rendering");
			FText("Visible/Occluded - Different materials based on visibility");
			FText("Glow - Outline effect with stencil and blur controls");
		} EndSection();

		if (Section("World Visuals"))
		{
			FText("Modify world rendering properties:");
			FText("- Custom skybox and fog");
			FText("- World modulation (color tinting)");
			FText("- Prop modifications");
		} EndSection();
		break;
	}

	case 3:
	{
		if (Section("Automation"))
		{
			FText("Various automation features:");
			FText("- Auto strafe, bunny hop, duck jump");
			FText("- Auto backstab, airblast, vaccinator");
			FText("- Triggerbot for automatic firing");
		} EndSection();

		if (Section("Exploits"))
		{
			FText("Server exploits and manipulation:");
			FText("- Doubletap (speedhack)");
			FText("- Fakelag (choke packets)");
			FText("- Anti-aim (desync angles)");
		} EndSection();

		if (Section("Quality of Life"))
		{
			FText("Helpful utilities:");
			FText("- Auto queue, auto join, party finder");
			FText("- Chat spam, kill say, name changer");
			FText("- Pickup management, item ESP");
		} EndSection();
		break;
	}
	}
}

void CMenu::MenuDebug()
{
	using namespace ImGui;

	if (BeginTable("DebugTable", 2))
	{

		TableNextColumn();
		{

			if (Section("Debug", 8))
			{
				FToggle(Vars::Debug::Info, FToggleEnum::Left);
				FToggle(Vars::Debug::Logging, FToggleEnum::Right);
				FToggle(Vars::Debug::Options, FToggleEnum::Left);
				FToggle(Vars::Debug::DrawHitboxes, FToggleEnum::Right);
				FToggle(Vars::Debug::AntiAimLines, FToggleEnum::Left);
				FToggle(Vars::Debug::CrashLogging, FToggleEnum::Right);
				FToggle(Vars::Debug::ProjectileSplashDebug);

				bool Hovered = false;
				FToggle(Vars::Debug::AutoLoad, FToggleEnum::Left, &Hovered);
				FTooltip(
					"When enabled, saving/loading a config will also include debug variables "
					"(NOSAVE | DEBUGVAR and Vars::Debug::*). Hold SHIFT while saving to "
					"force-include all NOSAVE vars regardless.",
					Hovered
				);

#ifdef DEBUG_TRACES
				FToggle(Vars::Debug::VisualizeTraces, FToggleEnum::Left);
				FToggle(Vars::Debug::VisualizeTraceHits, FToggleEnum::Right);
#endif
			} EndSection();

			if (Section("3D Drawing Debug"))
			{
				FToggle(Vars::Debug::Draw3D::Enabled);
				FToggle(Vars::Debug::Draw3D::ShowCoordinates, FToggleEnum::Left);
				FToggle(Vars::Debug::Draw3D::ShowBones, FToggleEnum::Right);
				FToggle(Vars::Debug::Draw3D::ShowHitboxes, FToggleEnum::Left);
				FToggle(Vars::Debug::Draw3D::ShowLagComp, FToggleEnum::Right);
				FToggle(Vars::Debug::Draw3D::ShowPrediction, FToggleEnum::Left);
				FToggle(Vars::Debug::Draw3D::ShowEntities, FToggleEnum::Right);
				FToggle(Vars::Debug::Draw3D::PathDebug, FToggleEnum::Left);
				FToggle(Vars::Debug::Draw3D::NetworkDebug, FToggleEnum::Right);
			} EndSection();


#ifdef DEBUG_HOOKS
			if (Section("Hooks", 8))
			{
				int i = 0;
				for (auto& pBase : G::Vars)
				{
					if (pBase->m_sName.find("Vars::Hooks::") == std::string::npos)
						continue;

					FToggle(*pBase->As<bool>(), !(i % 2) ? FToggleEnum::Left : FToggleEnum::Right);
					i++;
				}
			} EndSection();
#endif
		}


		TableNextColumn();
		{

			if (Section("Buttons"))
			{
				if (FButton("cl_fullupdate", FButtonEnum::Left))
					I::EngineClient->ClientCmd_Unrestricted("cl_fullupdate");

				if (FButton("retry", FButtonEnum::Right | FButtonEnum::SameLine))
					I::EngineClient->ClientCmd_Unrestricted("retry");

				if (FButton("Console", FButtonEnum::Left))
					I::EngineClient->ClientCmd_Unrestricted("toggleconsole");

				if (FButton("Fix materials", FButtonEnum::Right | FButtonEnum::SameLine) && F::Materials.m_bLoaded)
					F::Materials.ReloadMaterials();

				if (!I::EngineClient->IsConnected())
				{
					if (FButton("Unlock achievements", FButtonEnum::Left))
						OpenPopup("UnlockAchievements");
					if (FButton("Lock achievements", FButtonEnum::Right | FButtonEnum::SameLine))
						OpenPopup("LockAchievements");

					if (FBeginPopupModal("UnlockAchievements", nullptr,
						ImGuiWindowFlags_AlwaysAutoResize |
						ImGuiWindowFlags_NoTitleBar |
						ImGuiWindowFlags_AlwaysUseWindowPadding))
					{
						FText("Do you really want to unlock all achievements?");

						if (FButton("Yes, unlock", FButtonEnum::Left))
						{
							F::Misc.UnlockAchievements();
							CloseCurrentPopup();
						}
						if (FButton("No", FButtonEnum::Right | FButtonEnum::SameLine))
							CloseCurrentPopup();

						EndPopup();
					}

					if (FBeginPopupModal("LockAchievements", nullptr,
						ImGuiWindowFlags_AlwaysAutoResize |
						ImGuiWindowFlags_NoTitleBar |
						ImGuiWindowFlags_AlwaysUseWindowPadding))
					{
						FText("Do you really want to lock all achievements?");

						if (FButton("Yes, lock", FButtonEnum::Left))
						{
							F::Misc.LockAchievements();
							CloseCurrentPopup();
						}
						if (FButton("No", FButtonEnum::Right | FButtonEnum::SameLine))
							CloseCurrentPopup();

						EndPopup();
					}
				}
			} EndSection();

			if (Section("Extras / QoL", 8))
			{
				if (FButton("Disable voice/text chat", FButtonEnum::Left))
				{
					I::EngineClient->ClientCmd_Unrestricted("voice_enable 0");
					I::EngineClient->ClientCmd_Unrestricted("hud_saytext_time 0");
				}

				if (FButton("Enable voice/text chat", FButtonEnum::Right | FButtonEnum::SameLine))
				{
					I::EngineClient->ClientCmd_Unrestricted("voice_enable 1");
					I::EngineClient->ClientCmd_Unrestricted("hud_saytext_time 12");
				}
			} EndSection();

			if (Section("Local Servers", 8))
			{
				if (FButton("Infinite bot health", FButtonEnum::Left))
				{
					I::EngineClient->ClientCmd_Unrestricted("sv_cheats 1");
					I::EngineClient->ClientCmd_Unrestricted("tf_bot_health_multiplier 100000");
				}

				if (FButton("Remove dormancy", FButtonEnum::Right | FButtonEnum::SameLine))
				{
					I::EngineClient->ClientCmd_Unrestricted("sv_cheats 1");
					I::EngineClient->ClientCmd_Unrestricted("r_norefresh 1");
				}

				if (FButton("Infinite ammo", FButtonEnum::Left))
				{
					I::EngineClient->ClientCmd_Unrestricted("sv_cheats 1");
					I::EngineClient->ClientCmd_Unrestricted("sv_infinite_ammo 1");
				}

				if (FButton("Remove round timer", FButtonEnum::Right | FButtonEnum::SameLine))
				{
					I::EngineClient->ClientCmd_Unrestricted("sv_cheats 1");
					I::EngineClient->ClientCmd_Unrestricted("mp_timelimit 0");
				}
			} EndSection();


			if (Vars::Debug::Options.Value && I::EngineClient->IsConnected())
			{
				if (Section("##Debug", -8))
				{
					if (FButton("Restore lines", FButtonEnum::Left))
					{
						for (auto& tLine : G::LineStorage)
							tLine.m_flTime = I::GlobalVars->curtime + 60.f;
					}
					if (FButton("Restore paths", FButtonEnum::Right | FButtonEnum::SameLine))
					{
						for (auto& tPath : G::PathStorage)
							tPath.m_flTime = I::GlobalVars->curtime + 60.f;
					}
					if (FButton("Restore boxes", FButtonEnum::Left))
					{
						for (auto& tBox : G::BoxStorage)
							tBox.m_flTime = I::GlobalVars->curtime + 60.f;
					}
					if (FButton("Clear visuals", FButtonEnum::Right | FButtonEnum::SameLine))
					{
						G::LineStorage.clear();
						G::PathStorage.clear();
						G::BoxStorage.clear();
						G::SphereStorage.clear();
						G::SweptStorage.clear();
					}
				} EndSection();
			}


		}

		EndTable();
	}
}
void CMenu::MenuSearch(std::string sSearch)
{
	using namespace ImGui;

	if (sSearch.empty())
		return;

	static std::vector<BaseVar*> vVars = {};

	static uint32_t uStaticHash = 0;
	if (const uint32_t uCurrHash = FNV1A::Hash32(sSearch.c_str());
		uCurrHash != uStaticHash)
	{
		std::string sSearch2 = sSearch;
		std::transform(sSearch2.begin(), sSearch2.end(), sSearch2.begin(), ::tolower);

		vVars.clear();
		for (auto& pBase : G::Vars)
		{
			if (!Vars::Debug::Options[DEFAULT_BIND] && pBase->m_iFlags & DEBUGVAR)
				continue;

			std::vector<const char*> vSearch = { pBase->m_sName.c_str(), pBase->m_sSection };
			vSearch.insert(vSearch.end(), pBase->m_vTitle.begin(), pBase->m_vTitle.end());
			vSearch.insert(vSearch.end(), pBase->m_vValues.begin(), pBase->m_vValues.end());
			for (auto pSearch : vSearch)
			{
				std::string sSearch3 = pSearch;
				if (auto iFind = sSearch3.find("Vars::"); iFind != std::string::npos)
					sSearch3 = sSearch3.replace(iFind, strlen("Vars::"), "");
				if (auto iFind = sSearch3.find("##"); iFind != std::string::npos)
					sSearch3 = sSearch3.replace(iFind, strlen("##"), "");
				std::transform(sSearch3.begin(), sSearch3.end(), sSearch3.begin(), ::tolower);
				if (sSearch3.find(sSearch2) != std::string::npos)
				{
					vVars.push_back(pBase);
					break;
				}
			}
		}

		uStaticHash = uCurrHash;
	}

	if (vVars.empty())
		return;

	uint32_t uLastSection = 0;
	int i = 0; for (auto pBase : vVars)
	{
		int iWidgetEnum = WidgetEnum::Invalid, iTypeEnum = WidgetEnum::Invalid;
		if (auto pVar = pBase->As<bool>())
			iWidgetEnum = iTypeEnum = WidgetEnum::FToggle;
		else if (auto pVar = pBase->As<int>())
		{
			if (!pVar->m_vValues.empty()
				|| FNV1A::Hash32(pVar->m_sName.c_str()) == FNV1A::Hash32Const("Vars::ESP::ActiveGroups"))
				iWidgetEnum = iTypeEnum = WidgetEnum::FDropdown;
			else if (pVar->m_sExtra)
				iWidgetEnum = WidgetEnum::FISlider, iTypeEnum = WidgetEnum::FSlider;
			else
				iWidgetEnum = iTypeEnum = WidgetEnum::FKeybind;
		}
		else if (auto pVar = pBase->As<float>())
			iWidgetEnum = WidgetEnum::FFSlider, iTypeEnum = WidgetEnum::FSlider;
		else if (auto pVar = pBase->As<IntRange_t>())
			iWidgetEnum = WidgetEnum::FIRSlider, iTypeEnum = WidgetEnum::FSlider;
		else if (auto pVar = pBase->As<FloatRange_t>())
			iWidgetEnum = WidgetEnum::FFRSlider, iTypeEnum = WidgetEnum::FSlider;
		else if (auto pVar = pBase->As<std::string>())
			iWidgetEnum = WidgetEnum::FSDropdown, iTypeEnum = WidgetEnum::FDropdown;
		else if (auto pVar = pBase->As<std::vector<std::pair<std::string, Color_t>>>())
			iWidgetEnum = WidgetEnum::FMDropdown, iTypeEnum = WidgetEnum::FDropdown;
		else if (auto pVar = pBase->As<Color_t>())
			iWidgetEnum = WidgetEnum::FColorPicker, iTypeEnum = WidgetEnum::FToggle;
		else if (auto pVar = pBase->As<Gradient_t>())
			iWidgetEnum = WidgetEnum::FGColorPicker, iTypeEnum = WidgetEnum::FToggle;
		else
			continue;

		uint32_t uSection = FNV1A::Hash32(pBase->m_sSection);
		if (uSection != uLastSection)
		{
			if (uLastSection)
				EndSection();
			Section(std::format("{}## {}", pBase->m_sSection, pBase->m_sName).c_str());
			i = 0;
		}
		uLastSection = uSection;

		static int iLastEnum = WidgetEnum::Invalid;
		if (!i || iTypeEnum != iLastEnum)
		{
			if (!i)
			{
				switch (iWidgetEnum)
				{
				case WidgetEnum::FToggle:
				case WidgetEnum::FISlider:
				case WidgetEnum::FFSlider:
				case WidgetEnum::FIRSlider:
				case WidgetEnum::FFRSlider:
				case WidgetEnum::FColorPicker:
				case WidgetEnum::FGColorPicker:
					DebugDummy({ 0, H::Draw.Scale(8) });
				}
				i = 2;
			}
			else if (iTypeEnum == WidgetEnum::FToggle && iLastEnum == WidgetEnum::FSlider && (i % 2))
			{
				SetCursorPos({ GetWindowWidth() / 2 + GetStyle().WindowPadding.x / 2, GetRowPos() + H::Draw.Scale(8) });
				i = 0;
			}
			else if (iTypeEnum == WidgetEnum::FSlider && iLastEnum == WidgetEnum::FDropdown && (i % 2) && !vRowSizes.empty())
			{
				auto& tRow = vRowSizes.front();
				tRow.m_vPos.y += H::Draw.Scale(13), tRow.m_vSize.y -= H::Draw.Scale(13);
				SetCursorPos({ GetWindowWidth() / 2 + GetStyle().WindowPadding.x / 2, GetRowPos() });
				i = 0;
			}
			else
				i = 2;
		}
		iLastEnum = iTypeEnum;

		int iOverride = -1;
		switch (iWidgetEnum)
		{
		case WidgetEnum::FToggle:
		{
			auto pVar = pBase->As<bool>();
			if (FToggle(*pVar, !(i % 2) ? FToggleEnum::Left : FToggleEnum::Right, nullptr, iOverride))
			{
				if (FNV1A::Hash32(pVar->m_sName.c_str()) == FNV1A::Hash32Const("Vars::Debug::Options"))
					uStaticHash = 0;
			}
			break;
		}
		case WidgetEnum::FISlider:
		{
			auto pVar = pBase->As<int>();
			FSlider(*pVar, !(i % 2) ? FSliderEnum::Left : FSliderEnum::Right, nullptr, nullptr, iOverride);
			break;
		}
		case WidgetEnum::FFSlider:
		{
			auto pVar = pBase->As<float>();
			const char* sFormat = pVar->m_sExtra;
			switch (FNV1A::Hash32(pVar->m_sName.c_str()))
			{
			case FNV1A::Hash32Const("Vars::Aimbot::Projectile::SplashRotateX"):
			case FNV1A::Hash32Const("Vars::Aimbot::Projectile::SplashRotateY"):
				if (pVar->Map[DEFAULT_BIND] < 0.f)
					sFormat = "random";
			}
			FSlider(*pVar, !(i % 2) ? FSliderEnum::Left : FSliderEnum::Right, sFormat, nullptr, iOverride);
			break;
		}
		case WidgetEnum::FIRSlider:
		{
			auto pVar = pBase->As<IntRange_t>();
			FSlider(*pVar, !(i % 2) ? FSliderEnum::Left : FSliderEnum::Right, nullptr, nullptr, iOverride);
			break;
		}
		case WidgetEnum::FFRSlider:
		{
			auto pVar = pBase->As<FloatRange_t>();
			FSlider(*pVar, !(i % 2) ? FSliderEnum::Left : FSliderEnum::Right, nullptr, nullptr, iOverride);
			break;
		}
		case WidgetEnum::FDropdown:
		{
			auto pVar = pBase->As<int>();
			FDropdown(*pVar, !(i % 2) ? FDropdownEnum::Left : FDropdownEnum::Right, 0, nullptr, iOverride);
			break;
		}
		case WidgetEnum::FSDropdown:
		{
			auto pVar = pBase->As<std::string>();
			FSDropdown(*pVar, !(i % 2) ? FDropdownEnum::Left : FDropdownEnum::Right, 0, nullptr, iOverride);
			break;
		}
		case WidgetEnum::FMDropdown:
		{
			auto pVar = pBase->As<std::vector<std::pair<std::string, Color_t>>>();
			FMDropdown(*pVar, !(i % 2) ? FDropdownEnum::Left : FDropdownEnum::Right, 0, nullptr, iOverride);
			break;
		}
		case WidgetEnum::FColorPicker:
		{
			auto pVar = pBase->As<Color_t>();
			FColorPicker(*pVar, !(i % 2) ? FColorPickerEnum::Left : FColorPickerEnum::Right, {}, { H::Draw.Scale(12), H::Draw.Scale(12) }, {}, nullptr, iOverride, iOverride);
			break;
		}
		case WidgetEnum::FGColorPicker:
		{
			auto pVar = pBase->As<Gradient_t>();
			FColorPicker(*pVar, true, !(i % 2) ? FColorPickerEnum::Left : FColorPickerEnum::Right, {}, { H::Draw.Scale(12), H::Draw.Scale(12) }, {}, nullptr, iOverride);
			FColorPicker(*pVar, false, !(++i % 2) ? FColorPickerEnum::Left : FColorPickerEnum::Right, {}, { H::Draw.Scale(12), H::Draw.Scale(12) }, {}, nullptr, iOverride);
			break;
		}
		case WidgetEnum::FKeybind:
		{
			auto pVar = pBase->As<int>();
			std::vector<int> vIgnore;
			switch (FNV1A::Hash32(pVar->m_sName.c_str()))
			{
			case FNV1A::Hash32Const("Vars::Menu::PrimaryKey"):
				vIgnore = { Vars::Menu::SecondaryKey[DEFAULT_BIND], VK_LBUTTON, VK_RBUTTON };
				break;
			case FNV1A::Hash32Const("Vars::Menu::SecondaryKey"):
				vIgnore = { Vars::Menu::PrimaryKey[DEFAULT_BIND], VK_LBUTTON, VK_RBUTTON };
				break;
			default:
				vIgnore = { Vars::Menu::PrimaryKey[DEFAULT_BIND], Vars::Menu::SecondaryKey[DEFAULT_BIND] };
			}
			FKeybind(iOverride != -1 ? pVar->m_vTitle[iOverride] : pVar->m_vTitle.front(), pVar->Map[DEFAULT_BIND], !(i % 2) ? FButtonEnum::Left : FButtonEnum::Right | FButtonEnum::SameLine, vIgnore);
			break;
		}
		}

		if (iOverride != -2)
			i += i > 1 ? 1 : 2;
	}
	if (uLastSection)
		EndSection();
}

#pragma endregion

struct DragBoxStorage_t
{
	DragBox_t m_tDragBox;
	float m_flScale;
};
static std::unordered_map<uint32_t, DragBoxStorage_t> mDragBoxStorage = {};

struct WindowBoxStorage_t
{
	WindowBox_t m_tWindowBox;
	float m_flScale;
};
static std::unordered_map<uint32_t, WindowBoxStorage_t> s_mWindowBoxStorage = {};

void CMenu::AddResizableDraggable(const char* sLabel, ConfigVar<WindowBox_t>& var, bool bShouldDraw, ImVec2 vMinSize, ImVec2 vMaxSize, ImGuiSizeCallback fCustomCallback)
{
	using namespace ImGui;

	if (!bShouldDraw)
		return;

	auto tWindowBox = FGet(var, true);
	auto uHash = FNV1A::Hash32(sLabel);

	bool bContains = s_mWindowBoxStorage.contains(uHash);
	auto& tStorage = s_mWindowBoxStorage[uHash];

	SetNextWindowSizeConstraints(vMinSize, vMaxSize, fCustomCallback);
	if (!bContains || tWindowBox != tStorage.m_tWindowBox || H::Draw.Scale() != tStorage.m_flScale)
	{
		SetNextWindowPos({ float(tWindowBox.x - tWindowBox.w / 2), float(tWindowBox.y) }, ImGuiCond_Always);
		SetNextWindowSize({ float(tWindowBox.w), float(tWindowBox.h) }, ImGuiCond_Always);
	}

	PushStyleColor(ImGuiCol_WindowBg, {});
	PushStyleColor(ImGuiCol_Border, F::Render.Active.Value);
	PushStyleVar(ImGuiStyleVar_WindowRounding, H::Draw.Scale(3));
	PushStyleVar(ImGuiStyleVar_WindowBorderSize, H::Draw.Scale(1));
	if (Begin(sLabel, nullptr, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoFocusOnAppearing))
	{
		ImVec2 vWindowPos = GetWindowPos();
		ImVec2 vWinSize = GetWindowSize();

		tWindowBox.w = vWinSize.x, tWindowBox.h = vWinSize.y;
		tWindowBox.x = vWindowPos.x + tWindowBox.w / 2, tWindowBox.y = vWindowPos.y;
		tStorage = { tWindowBox, H::Draw.Scale() };
		FSet(var, tWindowBox);

		PushFont(F::Render.FontBold);
		ImVec2 vTextSize = FCalcTextSize(sLabel);
		SetCursorPos({ (vWinSize.x - vTextSize.x) * 0.5f, (vWinSize.y - vTextSize.y) * 0.5f });
		FText(sLabel);
		PopFont();

		End();
	}
	PopStyleVar(2);
	PopStyleColor(2);
}

void CMenu::AddDraggable(const char* sLabel,
	ConfigVar<DragBox_t>& var,
	bool bShouldDraw,
	ImVec2 vSize)
{
	if (!bShouldDraw)
		return;


	DragBox_t tDragBox = ImGui::FGet(var, true);

	const uint32_t uHash = FNV1A::Hash32(sLabel);
	const bool bContains = mDragBoxStorage.contains(uHash);
	auto& tStorage = mDragBoxStorage[uHash];


	if (!bContains || tDragBox != tStorage.m_tDragBox || H::Draw.Scale() != tStorage.m_flScale)
	{
		ImGui::SetNextWindowPos(ImVec2(float(tDragBox.x), float(tDragBox.y)), ImGuiCond_Always);
		ImGui::SetNextWindowSize(vSize, ImGuiCond_Always);
	}

	ImVec2 winPos = ImVec2(float(tDragBox.x), float(tDragBox.y));


	ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0, 0, 0, 0));

	ImVec4 dragBorder = F::Render.Active.Value;
	if (!std::strcmp(sLabel, "Seed prediction display") || !std::strcmp(sLabel, "Latency panel display"))
		dragBorder.w = 0.0f;
	ImGui::PushStyleColor(ImGuiCol_Border, dragBorder);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, H::Draw.Scale(3.0f));
	ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, H::Draw.Scale(1.0f));

	if (ImGui::Begin(sLabel, nullptr,
		ImGuiWindowFlags_NoScrollbar |
		ImGuiWindowFlags_NoCollapse |
		ImGuiWindowFlags_NoTitleBar |
		ImGuiWindowFlags_NoSavedSettings |
		ImGuiWindowFlags_NoBringToFrontOnFocus |
		ImGuiWindowFlags_NoFocusOnAppearing))
	{
		winPos = ImGui::GetWindowPos();
	}

	ImGui::End();
	ImGui::PopStyleVar(2);
	ImGui::PopStyleColor(2);


	DragBox_t tNew = tDragBox;
	tNew.x = int(winPos.x);
	tNew.y = int(winPos.y);

	if (tNew != tDragBox || !bContains || H::Draw.Scale() != tStorage.m_flScale)
	{
		tStorage = { tNew, H::Draw.Scale() };
		ImGui::FSet(var, tNew);
	}
}

struct BindInfo_t
{
	const char* sName;
	std::string sInfo;
	std::string sState;

	int iBind;
	Bind_t& tBind;
};

static std::unordered_map<int, float> s_mBindRowAnimations = {};
static std::unordered_map<int, float> s_mBindGlowAnimations = {};
static float s_flBindPanelAlpha = 0.0f;
static float s_flLastBindTime = 0.0f;

void CMenu::DrawBinds()
{
	using namespace ImGui;

	if (m_bIsOpen ? false : !Vars::Menu::BindWindow.Value || I::EngineVGui->IsGameUIVisible() || I::MatSystemSurface->IsCursorVisible() && !I::EngineClient->IsPlayingDemo())
	{

		s_flBindPanelAlpha = std::lerp(s_flBindPanelAlpha, 0.0f, 0.15f);
		if (s_flBindPanelAlpha < 0.01f) return;
	}
	else
	{

		s_flBindPanelAlpha = std::lerp(s_flBindPanelAlpha, 1.0f, 0.12f);
	}

	const float flCurTime = I::GlobalVars ? I::GlobalVars->curtime : 0.0f;
	const float flDeltaTime = flCurTime - s_flLastBindTime;
	s_flLastBindTime = flCurTime;

	std::vector<BindInfo_t> vInfo;
	std::function<void(int)> getBinds = [&](int iParent)
		{
			for (auto it = F::Binds.m_vBinds.begin(); it < F::Binds.m_vBinds.end(); it++)
			{
				int iBind = std::distance(F::Binds.m_vBinds.begin(), it);
				auto& tBind = *it;
				if (iParent != tBind.m_iParent || !tBind.m_bEnabled && !m_bIsOpen)
					continue;

				if (tBind.m_iVisibility == BindVisibilityEnum::Always || tBind.m_iVisibility == BindVisibilityEnum::WhileActive && tBind.m_bActive || m_bIsOpen)
				{
					std::string sType; std::string sInfo;
					switch (tBind.m_iType)
					{
					case BindEnum::Key:
						switch (tBind.m_iInfo)
						{
						case BindEnum::KeyEnum::Hold:        sType = "hold";    break;
						case BindEnum::KeyEnum::Toggle:      sType = "toggle";  break;
						case BindEnum::KeyEnum::DoubleClick: sType = "double";  break;
						}
						sInfo = VK2STR(tBind.m_iKey);
						break;
					case BindEnum::Class:
						sType = "class";
						switch (tBind.m_iInfo)
						{
						case BindEnum::ClassEnum::Scout:    sInfo = "scout";    break;
						case BindEnum::ClassEnum::Soldier:  sInfo = "soldier";  break;
						case BindEnum::ClassEnum::Pyro:     sInfo = "pyro";     break;
						case BindEnum::ClassEnum::Demoman:  sInfo = "demoman";  break;
						case BindEnum::ClassEnum::Heavy:    sInfo = "heavy";    break;
						case BindEnum::ClassEnum::Engineer: sInfo = "engineer"; break;
						case BindEnum::ClassEnum::Medic:    sInfo = "medic";    break;
						case BindEnum::ClassEnum::Sniper:   sInfo = "sniper";   break;
						case BindEnum::ClassEnum::Spy:      sInfo = "spy";      break;
						}
						break;
					case BindEnum::WeaponType:
						sType = "weapon";
						switch (tBind.m_iInfo)
						{
						case BindEnum::WeaponTypeEnum::Hitscan:    sInfo = "hitscan";    break;
						case BindEnum::WeaponTypeEnum::Projectile: sInfo = "projectile"; break;
						case BindEnum::WeaponTypeEnum::Melee:      sInfo = "melee";      break;
						case BindEnum::WeaponTypeEnum::Throwable:  sInfo = "throwable";  break;
						}
						break;
					case BindEnum::ItemSlot:
						sType = "slot";
						sInfo = std::format("{}", tBind.m_iInfo + 1);
						break;
					}
					if (tBind.m_bNot && (tBind.m_iType != BindEnum::Key || tBind.m_iInfo == BindEnum::KeyEnum::Hold))
						sInfo = std::format("not {}", sInfo);

					vInfo.emplace_back(tBind.m_sName.c_str(), sType, sInfo, iBind, tBind);
				}

				if (tBind.m_bActive || m_bIsOpen)
					getBinds(iBind);
			}
		};
	getBinds(DEFAULT_BIND);
	if (vInfo.empty())
		return;

	static DragBox_t old = { -2147483648, -2147483648 };
	DragBox_t info = m_bIsOpen ? FGet(Vars::Menu::BindsDisplay, true) : Vars::Menu::BindsDisplay.Value;
	if (info != old)
		SetNextWindowPos({ float(info.x), float(info.y) }, ImGuiCond_Always);

	float flNameWidth = 0, flInfoWidth = 0, flStateWidth = 0;
	PushFont(F::Render.FontSmall);
	for (auto& [sName, sInfo, sState, iBind, tBind] : vInfo)
	{
		flNameWidth = std::max(flNameWidth, FCalcTextSize(sName).x);
		flInfoWidth = std::max(flInfoWidth, FCalcTextSize(sInfo.c_str()).x);
		flStateWidth = std::max(flStateWidth, FCalcTextSize(sState.c_str()).x);
	}
	PopFont();
	flNameWidth += H::Draw.Scale(9);
	flInfoWidth += H::Draw.Scale(9);
	flStateWidth += H::Draw.Scale(9);


	float flWidth = flNameWidth + flInfoWidth + flStateWidth + (m_bIsOpen ? H::Draw.Scale(130) : H::Draw.Scale(20));
	float flHeight = H::Draw.Scale(20 * vInfo.size() + (Vars::Menu::BindWindowTitle.Value ? 46 : 14));
	SetNextWindowSize({ flWidth, flHeight });
	PushStyleVar(ImGuiStyleVar_WindowMinSize, { H::Draw.Scale(40), H::Draw.Scale(40) });
	if (Begin("Binds", nullptr, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoCollapse |
		ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoFocusOnAppearing))
	{
		ImVec2 vWindowPos = GetWindowPos();
		ImDrawList* pDrawList = GetWindowDrawList();


		{
			ImVec2 vCardMin = vWindowPos + ImVec2(H::Draw.Scale(4), H::Draw.Scale(4));
			ImVec2 vCardMax = vWindowPos + GetWindowSize() - ImVec2(H::Draw.Scale(4), H::Draw.Scale(4));

			float flRounding = H::Draw.Scale(6.0f);


			ImVec4 glowColor = F::Render.Accent.Value;
			glowColor.w = 0.15f * s_flBindPanelAlpha;
			for (int i = 3; i >= 1; i--)
			{
				float offset = H::Draw.Scale(float(i) * 2.0f);
				ImVec4 col = glowColor;
				col.w *= (0.3f / float(i));
				pDrawList->AddRect(vCardMin - ImVec2(offset, offset), vCardMax + ImVec2(offset, offset),
					ImGui::ColorConvertFloat4ToU32(col), flRounding + offset * 0.5f, 0, H::Draw.Scale(1.5f));
			}


			ImVec4 colTop = F::Render.Background0.Value;
			colTop.w *= s_flBindPanelAlpha;
			ImVec4 colBottom = F::Render.Background1.Value;
			colBottom.w *= s_flBindPanelAlpha;

			pDrawList->AddRectFilledMultiColor(
				vCardMin, vCardMax,
				ImGui::ColorConvertFloat4ToU32(colTop),
				ImGui::ColorConvertFloat4ToU32(colTop),
				ImGui::ColorConvertFloat4ToU32(colBottom),
				ImGui::ColorConvertFloat4ToU32(colBottom)
			);


			ImVec4 borderCol = F::Render.Background2.Value;
			borderCol.w *= s_flBindPanelAlpha;
			pDrawList->AddRect(vCardMin, vCardMax, ImGui::ColorConvertFloat4ToU32(borderCol), flRounding, 0, H::Draw.Scale(1.0f));


			float flWavePhase = flCurTime * 2.0f;
			float flLineWidth = vCardMax.x - vCardMin.x - H::Draw.Scale(4);
			ImVec2 lineStart = vCardMin + ImVec2(H::Draw.Scale(2), 0);
			ImVec2 lineEnd = lineStart + ImVec2(flLineWidth, 0);


			int segments = 32;
			float segWidth = flLineWidth / float(segments);
			for (int s = 0; s < segments; s++)
			{
				float t = float(s) / float(segments);
				float wave = (sinf(flWavePhase + t * 3.14159f * 2.0f) + 1.0f) * 0.5f;
				ImVec4 segCol = F::Render.Accent.Value;
				segCol.w = (0.4f + wave * 0.6f) * s_flBindPanelAlpha;

				pDrawList->AddRectFilled(
					ImVec2(lineStart.x + segWidth * s, vCardMin.y - H::Draw.Scale(2)),
					ImVec2(lineStart.x + segWidth * (s + 1), vCardMin.y),
					ImGui::ColorConvertFloat4ToU32(segCol)
				);
			}
		}

		info.x = vWindowPos.x; info.y = vWindowPos.y; old = info;
		if (m_bIsOpen)
			FSet(Vars::Menu::BindsDisplay, info);

		int iListStart = 8;


		if (Vars::Menu::BindWindowTitle.Value)
		{
			ImVec2 vHeaderMin = vWindowPos + ImVec2(H::Draw.Scale(10), H::Draw.Scale(8));
			ImVec2 vHeaderMax = vHeaderMin + ImVec2(flWidth - H::Draw.Scale(20), H::Draw.Scale(20));

			pDrawList->AddRectFilled(vHeaderMin, vHeaderMax,
				ImGui::ColorConvertFloat4ToU32(F::Render.Background1p5.Value), H::Draw.Scale(3.0f));

			PushFont(F::Render.FontBold);
			pDrawList->AddText(F::Render.FontBold,
				F::Render.FontBold->FontSize,
				vHeaderMin + ImVec2(H::Draw.Scale(6), H::Draw.Scale(2)),
				ImGui::GetColorU32(F::Render.Active.Value),
				"Binds");
			PopFont();

			iListStart = 30;
		}


		ImVec4 colNameActiveV = F::Render.Accent.Value;
		colNameActiveV.w *= s_flBindPanelAlpha;
		ImVec4 colNameInactiveV = ImVec4(0.70f, 0.70f, 0.75f, s_flBindPanelAlpha);
		ImVec4 colInfoActiveV = F::Render.Active.Value;
		colInfoActiveV.w *= s_flBindPanelAlpha;
		ImVec4 colInfoInactiveV = ImVec4(0.60f, 0.60f, 0.65f, s_flBindPanelAlpha);
		ImVec4 colStateV = ImVec4(0.65f, 0.85f, 0.95f, s_flBindPanelAlpha);

		ImU32 colNameActive = ImGui::ColorConvertFloat4ToU32(colNameActiveV);
		ImU32 colNameInactive = ImGui::ColorConvertFloat4ToU32(colNameInactiveV);
		ImU32 colInfoActive = ImGui::ColorConvertFloat4ToU32(colInfoActiveV);
		ImU32 colInfoInactive = ImGui::ColorConvertFloat4ToU32(colInfoInactiveV);
		ImU32 colState = ImGui::ColorConvertFloat4ToU32(colStateV);

		PushFont(F::Render.FontSmall);


		static int iDraggingRow = -1;

		int i = 0;
		for (auto& [sName, sInfo, sState, iBind, tBind] : vInfo)
		{

			float& flRowAnim = s_mBindRowAnimations[iBind];
			flRowAnim = std::lerp(flRowAnim, 1.0f, 0.15f);


			float& flGlowAnim = s_mBindGlowAnimations[iBind];
			if (tBind.m_bActive)
				flGlowAnim = std::lerp(flGlowAnim, 1.0f, 0.2f);
			else
				flGlowAnim = std::lerp(flGlowAnim, 0.0f, 0.15f);

			const float rowBaseY = H::Draw.Scale(iListStart + 20 * i);
			const float rowH = H::Draw.Scale(20);


			float animOffset = (1.0f - flRowAnim) * H::Draw.Scale(20);

			ImVec2 rowMin = ImVec2(
				vWindowPos.x + H::Draw.Scale(10),
				vWindowPos.y + rowBaseY - H::Draw.Scale(2) + animOffset
			);
			ImVec2 rowMax = ImVec2(
				vWindowPos.x + flWidth - H::Draw.Scale(10),
				rowMin.y + rowH + H::Draw.Scale(4)
			);

			bool bRowHovered = ImGui::IsMouseHoveringRect(rowMin, rowMax);


			ImVec4 colBaseV = F::Render.Background1p5.Value;
			colBaseV.w *= s_flBindPanelAlpha * flRowAnim;
			ImVec4 colHoverV = F::Render.Background1p5L.Value;
			colHoverV.w *= s_flBindPanelAlpha * flRowAnim;


			if (flGlowAnim > 0.01f)
			{
				ImVec4 glowCol = F::Render.Accent.Value;
				glowCol.w = 0.08f * flGlowAnim * s_flBindPanelAlpha;
				colBaseV.x += glowCol.x * glowCol.w;
				colBaseV.y += glowCol.y * glowCol.w;
				colBaseV.z += glowCol.z * glowCol.w;
			}

			ImU32 colFill = ImGui::ColorConvertFloat4ToU32(bRowHovered ? colHoverV : colBaseV);

			float rowRadius = H::Draw.Scale(5.0f);
			pDrawList->AddRectFilled(rowMin, rowMax, colFill, rowRadius);


			if (flGlowAnim > 0.01f)
			{
				float pulse = (sinf(flCurTime * 4.0f) + 1.0f) * 0.5f * 0.3f + 0.7f;
				ImVec2 stripMin = ImVec2(rowMin.x + H::Draw.Scale(2), rowMin.y + H::Draw.Scale(3));
				ImVec2 stripMax = ImVec2(rowMin.x + H::Draw.Scale(4), rowMax.y - H::Draw.Scale(3));

				ImVec4 stripCol = F::Render.Accent.Value;
				stripCol.w *= flGlowAnim * pulse * s_flBindPanelAlpha;

				pDrawList->AddRectFilled(
					stripMin,
					stripMax,
					ImGui::ColorConvertFloat4ToU32(stripCol),
					H::Draw.Scale(2)
				);


				ImVec4 stripGlow = stripCol;
				stripGlow.w *= 0.3f;
				pDrawList->AddRectFilled(
					stripMin - ImVec2(H::Draw.Scale(1), 0),
					stripMax + ImVec2(H::Draw.Scale(1), 0),
					ImGui::ColorConvertFloat4ToU32(stripGlow),
					H::Draw.Scale(3)
				);
			}

			float flPosX = 0.0f;
			float rowTextY = H::Draw.Scale(iListStart + 20 * i);


			if (bRowHovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left) && iDraggingRow == -1)
				iDraggingRow = i;
			if (ImGui::IsMouseDown(ImGuiMouseButton_Left) && iDraggingRow == i)
			{

			}


			SetCursorPos({ flPosX += H::Draw.Scale(20), rowTextY });
			PushStyleColor(ImGuiCol_Text, tBind.m_bActive ? colNameActive : colNameInactive);
			FText(sName);
			PopStyleColor();


			SetCursorPos({ flPosX += flNameWidth, rowTextY });
			PushStyleColor(ImGuiCol_Text, tBind.m_bActive ? colInfoActive : colInfoInactive);
			FText(sInfo.c_str());
			PopStyleColor();


			SetCursorPos({ flPosX += flInfoWidth, rowTextY });
			PushStyleColor(ImGuiCol_Text, colState);
			FText(sState.c_str());
			PopStyleColor();


			if (m_bIsOpen)
			{
				PushTransparent(!F::Binds.WillBeEnabled(iBind), true);


				float btnSize = rowH - H::Draw.Scale(2);
				float btnGap = H::Draw.Scale(3);
				float rightX = flWidth - H::Draw.Scale(24) - btnSize;
				float btnY = rowTextY - H::Draw.Scale(1);

				ImU32 colIcon = ImGui::GetColorU32(F::Render.Accent.Value);
				ImU32 colIconDim = IM_COL32(130, 90, 160, 255);


				PushStyleVar(ImGuiStyleVar_FramePadding, { 0.0f, 0.0f });
				PushStyleVar(ImGuiStyleVar_FrameRounding, H::Draw.Scale(3));


				SetCursorPos({ rightX - btnSize * 0 - btnGap * 0, btnY });
				PushStyleColor(ImGuiCol_Text, colIcon);
				bool bDelete = IconButton(ICON_MD_DELETE, btnSize);
				PopStyleColor();


				SetCursorPos({ rightX - btnSize * 1 - btnGap * 1, btnY });
				PushStyleColor(ImGuiCol_Text, tBind.m_bNot ? colIcon : colIconDim);
				if (IconButton(!tBind.m_bNot ? ICON_MD_CODE : ICON_MD_CODE_OFF, btnSize))
					tBind.m_bNot = !tBind.m_bNot;
				PopStyleColor();


				PushTransparent(Transparent || tBind.m_iVisibility == BindVisibilityEnum::Hidden, true);
				SetCursorPos({ rightX - btnSize * 2 - btnGap * 2, btnY });
				PushStyleColor(ImGuiCol_Text,
					tBind.m_iVisibility == BindVisibilityEnum::Always ? colIcon : colIconDim);
				if (IconButton(tBind.m_iVisibility == BindVisibilityEnum::Always ?
					ICON_MD_VISIBILITY : ICON_MD_VISIBILITY_OFF, btnSize))
					tBind.m_iVisibility = (tBind.m_iVisibility + 1) % 3;
				PopStyleColor();
				PopTransparent(1, 1);


				SetCursorPos({ rightX - btnSize * 3 - btnGap * 3, btnY });
				PushStyleColor(ImGuiCol_Text, tBind.m_bEnabled ? colIcon : colIconDim);
				if (IconButton(tBind.m_bEnabled ? ICON_MD_TOGGLE_ON : ICON_MD_TOGGLE_OFF, btnSize))
					tBind.m_bEnabled = !tBind.m_bEnabled;
				PopStyleColor();


				PopStyleVar(2);


				PushFont(F::Render.FontRegular);
				PushStyleVar(ImGuiStyleVar_WindowPadding, { H::Draw.Scale(8), H::Draw.Scale(8) });

				if (bDelete)
				{
					if (U::KeyHandler.Down(VK_SHIFT))
						F::Binds.RemoveBind(iBind);
					else
						OpenPopup(std::format("Confirmation## DeleteBind{}", iBind).c_str());
				}
				if (FBeginPopupModal(std::format("Confirmation## DeleteBind{}", iBind).c_str(), nullptr,
					ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_AlwaysUseWindowPadding))
				{
					FText(std::format("Do you really want to delete '{}'{}?",
						tBind.m_sName,
						F::Binds.HasChildren(iBind) ? " and all of its children" : "").c_str());

					SetCursorPosY(GetCursorPosY() - 8);
					if (FButton("Yes", FButtonEnum::Left))
					{
						F::Binds.RemoveBind(iBind);
						CloseCurrentPopup();
					}
					if (FButton("No", FButtonEnum::Right | FButtonEnum::SameLine))
						CloseCurrentPopup();

					EndPopup();
				}

				PopStyleVar();
				PopFont();
				PopTransparent(1, 1);
			}

			++i;
		}
		PopFont();

		if (!ImGui::IsMouseDown(ImGuiMouseButton_Left))
			iDraggingRow = -1;

		End();
	}
	PopStyleVar();
}

static inline void SquareConstraints(ImGuiSizeCallbackData* data)
{

	data->DesiredSize.x = data->DesiredSize.y = (data->DesiredSize.x + data->DesiredSize.y) / 2;
}

static inline void ManageVars()
{
	Vars::ESP::ActiveGroups.m_vValues = {};
	for (auto& tGroup : F::Groups.m_vGroups)
		Vars::ESP::ActiveGroups.m_vValues.push_back(tGroup.m_sName.c_str());
}

void CMenu::Render()
{
	using namespace ImGui;

	if (!(ImGui::GetIO().DisplaySize.x > 160.f && ImGui::GetIO().DisplaySize.y > 28.f))
		return;


	if (m_bShowLoadingScreen)
	{
		if (m_flLoadingStartTime == 0.f)
			m_flLoadingStartTime = I::GlobalVars ? I::GlobalVars->realtime : 0.f;

		float flCurrentTime = I::GlobalVars ? I::GlobalVars->realtime : 0.f;
		float flElapsed = flCurrentTime - m_flLoadingStartTime;

		if (flElapsed < m_flLoadingDuration && m_flLoadingStartTime > 0.f)
		{
			ImDrawList* dl = GetForegroundDrawList();
			ImVec2 displaySize = GetIO().DisplaySize;
			ImVec2 center = { displaySize.x * 0.5f, displaySize.y * 0.5f };


			float flAlpha = 1.0f;
			if (flElapsed < 0.5f)
				flAlpha = flElapsed / 0.5f;
			else if (flElapsed > m_flLoadingDuration - 0.5f)
				flAlpha = (m_flLoadingDuration - flElapsed) / 0.5f;
			flAlpha = ImClamp(flAlpha, 0.0f, 1.0f);


			dl->AddRectFilled({ 0, 0 }, displaySize, IM_COL32(10, 10, 15, int(240 * flAlpha)));


			ImFont* fontTitle = F::Render.FontBold ? F::Render.FontBold : F::Render.FontRegular;
			float titleSize = fontTitle ? fontTitle->FontSize * 4.0f : 64.0f;
			const char* titleText = "SENTRA";
			ImVec2 titleTextSize = fontTitle ? fontTitle->CalcTextSizeA(titleSize, FLT_MAX, 0.0f, titleText) : ImVec2(300, 60);
			ImVec2 titlePos = { center.x - titleTextSize.x * 0.5f, center.y - titleTextSize.y - 20 };


			ImVec4 accentColor = F::Render.Accent.Value;
			for (int i = 4; i > 0; i--)
			{
				float glowAlpha = 0.15f * (5 - i) * flAlpha;
				ImVec2 offset = { float(i) * 2, float(i) * 2 };
				dl->AddText(fontTitle, titleSize, titlePos - offset, IM_COL32(int(accentColor.x * 255), int(accentColor.y * 255), int(accentColor.z * 255), int(glowAlpha * 255)), titleText);
			}


			dl->AddText(fontTitle, titleSize, titlePos, IM_COL32(int(accentColor.x * 255), int(accentColor.y * 255), int(accentColor.z * 255), int(flAlpha * 255)), titleText);


			ImFont* fontSub = F::Render.FontRegular;
			float subSize = fontSub ? fontSub->FontSize * 1.5f : 24.0f;
			const char* subText = "WELCOME TO GREATNESS";
			ImVec2 subTextSize = fontSub ? fontSub->CalcTextSizeA(subSize, FLT_MAX, 0.0f, subText) : ImVec2(200, 20);
			ImVec2 subPos = { center.x - subTextSize.x * 0.5f, center.y + 20 };


			float subAlpha = flElapsed > 0.3f ? flAlpha : (flElapsed / 0.3f) * flAlpha;
			dl->AddText(fontSub, subSize, subPos, IM_COL32(200, 200, 200, int(subAlpha * 255)), subText);


			float barWidth = 300.f;
			float barHeight = 4.f;
			ImVec2 barMin = { center.x - barWidth * 0.5f, center.y + 60 };
			ImVec2 barMax = { barMin.x + barWidth, barMin.y + barHeight };


			dl->AddRectFilled(barMin, barMax, IM_COL32(40, 40, 50, int(flAlpha * 255)), 2.f);


			float fillProgress = ImClamp(flElapsed / (m_flLoadingDuration - 0.3f), 0.0f, 1.0f);
			ImVec2 fillMax = { barMin.x + barWidth * fillProgress, barMax.y };
			dl->AddRectFilled(barMin, fillMax, IM_COL32(int(accentColor.x * 255), int(accentColor.y * 255), int(accentColor.z * 255), int(flAlpha * 255)), 2.f);


			const char* discordText = "For access Join Discord.gg/spinbots";
			float discordSize = fontSub ? fontSub->FontSize * 1.0f : 16.0f;
			ImVec2 discordTextSize = fontSub ? fontSub->CalcTextSizeA(discordSize, FLT_MAX, 0.0f, discordText) : ImVec2(200, 16);
			ImVec2 discordPos = { center.x - discordTextSize.x * 0.5f, center.y + 90 };
			float discordAlpha = flElapsed > 0.5f ? flAlpha * 0.8f : (flElapsed / 0.5f) * flAlpha * 0.8f;
			dl->AddText(fontSub, discordSize, discordPos, IM_COL32(int(accentColor.x * 255), int(accentColor.y * 255), int(accentColor.z * 255), int(discordAlpha * 255)), discordText);

			return;
		}
		else
		{
			m_bShowLoadingScreen = false;
		}
	}


	m_bInKeybind = m_bWindowHovered = false;
	if (m_bIsOpen)
	{
		for (int iKey = 0; iKey < 256; iKey++)
			U::KeyHandler.StoreKey(iKey);
	}
	else
	{
		U::KeyHandler.StoreKey(Vars::Menu::PrimaryKey.Value);
		U::KeyHandler.StoreKey(Vars::Menu::SecondaryKey.Value);
		U::KeyHandler.StoreKey(VK_F11);
	}
	if (U::KeyHandler.Pressed(Vars::Menu::PrimaryKey.Value) || U::KeyHandler.Pressed(Vars::Menu::SecondaryKey.Value))
		I::MatSystemSurface->SetCursorAlwaysVisible(m_bIsOpen = !m_bIsOpen);

	PushFont(F::Render.FontRegular);

	DrawBinds();
	DrawWatermark();


	const bool bAAIndicatorOn =
		(FGet(Vars::Menu::Indicators) & Vars::Menu::IndicatorsEnum::AntiAim) &&
		Vars::AntiAim::Enabled.Value;

	if (bAAIndicatorOn)
	{
		DragBox_t aaPos = m_bIsOpen
			? FGet(Vars::Menu::AntiAimDisplay, true)
			: Vars::Menu::AntiAimDisplay.Value;

		ImDrawList* dl = ImGui::GetForegroundDrawList();
		const float boxW = H::Draw.Scale(90.0f);
		const float boxH = H::Draw.Scale(36.0f);


		ImVec2 boxMin = { float(aaPos.x) - boxW * 0.5f, float(aaPos.y) };
		ImVec2 boxMax = { boxMin.x + boxW, boxMin.y + boxH };


		ImVec4 aaAccent = F::Render.Accent.Value;
		for (int i = 2; i > 0; i--)
		{
			ImVec4 glow = aaAccent; glow.w = 0.1f * (3 - i);
			dl->AddRect(boxMin - ImVec2(float(i), float(i)), boxMax + ImVec2(float(i), float(i)),
				GetColorU32(glow), H::Draw.Scale(6.f), 0, 1.f);
		}


		dl->AddRectFilled(boxMin, boxMax, IM_COL32(20, 20, 25, 240), H::Draw.Scale(6.0f));

		dl->AddRectFilled(boxMin, { boxMax.x, boxMin.y + H::Draw.Scale(2.f) },
			GetColorU32(aaAccent), H::Draw.Scale(6.f), ImDrawFlags_RoundCornersTop);

		dl->AddRect(boxMin, boxMax, GetColorU32(ImVec4(aaAccent.x, aaAccent.y, aaAccent.z, 0.5f)),
			H::Draw.Scale(6.f), 0, H::Draw.Scale(1.f));

		const float circleRadius = H::Draw.Scale(12.0f);
		ImVec2 circleCenter = { boxMin.x + H::Draw.Scale(18.0f), boxMin.y + boxH * 0.5f };
		dl->AddCircleFilled(circleCenter, circleRadius, GetColorU32(aaAccent), 32);

		const char* txt = "AA";
		const float txtSize = F::Render.FontBold->FontSize * 1.1f;
		ImVec2 txtPos = { circleCenter.x + circleRadius + H::Draw.Scale(8.0f), circleCenter.y - txtSize * 0.4f };
		dl->AddText(F::Render.FontBold, txtSize, txtPos, GetColorU32(F::Render.Active.Value), txt);
	}



	const bool bFLIndicatorOn =
		(FGet(Vars::Menu::Indicators) & Vars::Menu::IndicatorsEnum::Fakelag) &&
		Vars::Fakelag::Fakelag.Value != Vars::Fakelag::FakelagEnum::Off;

	if (bFLIndicatorOn)
	{
		DragBox_t flPos = m_bIsOpen
			? FGet(Vars::Menu::FakelagDisplay, true)
			: Vars::Menu::FakelagDisplay.Value;

		ImDrawList* dl = ImGui::GetForegroundDrawList();
		const float boxW = H::Draw.Scale(90.0f);
		const float boxH = H::Draw.Scale(36.0f);


		ImVec2 boxMin = { float(flPos.x) - boxW * 0.5f, float(flPos.y) };
		ImVec2 boxMax = { boxMin.x + boxW, boxMin.y + boxH };


		ImVec4 flAccent = { 1.0f, 0.6f, 0.2f, 1.0f };
		for (int i = 2; i > 0; i--)
		{
			ImVec4 glow = flAccent; glow.w = 0.1f * (3 - i);
			dl->AddRect(boxMin - ImVec2(float(i), float(i)), boxMax + ImVec2(float(i), float(i)),
				GetColorU32(glow), H::Draw.Scale(6.f), 0, 1.f);
		}


		dl->AddRectFilled(boxMin, boxMax, IM_COL32(20, 20, 25, 240), H::Draw.Scale(6.0f));

		dl->AddRectFilled(boxMin, { boxMax.x, boxMin.y + H::Draw.Scale(2.f) },
			GetColorU32(flAccent), H::Draw.Scale(6.f), ImDrawFlags_RoundCornersTop);

		dl->AddRect(boxMin, boxMax, GetColorU32(ImVec4(flAccent.x, flAccent.y, flAccent.z, 0.5f)),
			H::Draw.Scale(6.f), 0, H::Draw.Scale(1.f));

		const float circleRadius = H::Draw.Scale(12.0f);
		ImVec2 circleCenter = { boxMin.x + H::Draw.Scale(18.0f), boxMin.y + boxH * 0.5f };
		dl->AddCircleFilled(circleCenter, circleRadius, GetColorU32(flAccent), 32);

		const char* txt = "FL";
		const float txtSize = F::Render.FontBold->FontSize * 1.1f;
		ImVec2 txtPos = { circleCenter.x + circleRadius + H::Draw.Scale(8.0f), circleCenter.y - txtSize * 0.4f };
		dl->AddText(F::Render.FontBold, txtSize, txtPos, GetColorU32(F::Render.Active.Value), txt);
	}



	const bool bDTIndicatorOn =
		(FGet(Vars::Menu::Indicators) & Vars::Menu::IndicatorsEnum::Doubletap) &&
		Vars::Doubletap::Doubletap.Value;

	if (bDTIndicatorOn)
	{
		DragBox_t dtPos = m_bIsOpen
			? FGet(Vars::Menu::DoubletapDisplay, true)
			: Vars::Menu::DoubletapDisplay.Value;

		ImDrawList* dl = ImGui::GetForegroundDrawList();
		const float boxW = H::Draw.Scale(90.0f);
		const float boxH = H::Draw.Scale(36.0f);

		ImVec2 boxMin = { float(dtPos.x) - boxW * 0.5f, float(dtPos.y) };
		ImVec2 boxMax = { boxMin.x + boxW, boxMin.y + boxH };


		ImVec4 dtAccent = { 0.3f, 1.0f, 0.4f, 1.0f };
		for (int i = 2; i > 0; i--)
		{
			ImVec4 glow = dtAccent; glow.w = 0.1f * (3 - i);
			dl->AddRect(boxMin - ImVec2(float(i), float(i)), boxMax + ImVec2(float(i), float(i)),
				GetColorU32(glow), H::Draw.Scale(6.f), 0, 1.f);
		}

		dl->AddRectFilled(boxMin, boxMax, IM_COL32(20, 20, 25, 240), H::Draw.Scale(6.0f));
		dl->AddRectFilled(boxMin, { boxMax.x, boxMin.y + H::Draw.Scale(2.f) },
			GetColorU32(dtAccent), H::Draw.Scale(6.f), ImDrawFlags_RoundCornersTop);
		dl->AddRect(boxMin, boxMax, GetColorU32(ImVec4(dtAccent.x, dtAccent.y, dtAccent.z, 0.5f)),
			H::Draw.Scale(6.f), 0, H::Draw.Scale(1.f));

		const float circleRadius = H::Draw.Scale(12.0f);
		ImVec2 circleCenter = { boxMin.x + H::Draw.Scale(18.0f), boxMin.y + boxH * 0.5f };
		dl->AddCircleFilled(circleCenter, circleRadius, GetColorU32(dtAccent), 32);

		const char* txt = "DT";
		const float txtSize = F::Render.FontBold->FontSize * 1.1f;
		ImVec2 txtPos = { circleCenter.x + circleRadius + H::Draw.Scale(8.0f), circleCenter.y - txtSize * 0.4f };
		dl->AddText(F::Render.FontBold, txtSize, txtPos, GetColorU32(F::Render.Active.Value), txt);
	}



	const bool bMoveRecIndicatorOn =
		(FGet(Vars::Menu::Indicators) & Vars::Menu::IndicatorsEnum::MoveRec);

	if (bMoveRecIndicatorOn)
	{
		DragBox_t mrPos = m_bIsOpen
			? FGet(Vars::Menu::MoveRecDisplay, true)
			: Vars::Menu::MoveRecDisplay.Value;

		ImDrawList* dl = ImGui::GetForegroundDrawList();
		const float boxW = H::Draw.Scale(100.0f);
		const float boxH = H::Draw.Scale(36.0f);

		ImVec2 boxMin = { float(mrPos.x) - boxW * 0.5f, float(mrPos.y) };
		ImVec2 boxMax = { boxMin.x + boxW, boxMin.y + boxH };


		ImVec4 mrAccent = { 0.2f, 0.8f, 1.0f, 1.0f };
		for (int i = 2; i > 0; i--)
		{
			ImVec4 glow = mrAccent; glow.w = 0.1f * (3 - i);
			dl->AddRect(boxMin - ImVec2(float(i), float(i)), boxMax + ImVec2(float(i), float(i)),
				GetColorU32(glow), H::Draw.Scale(6.f), 0, 1.f);
		}

		dl->AddRectFilled(boxMin, boxMax, IM_COL32(20, 20, 25, 240), H::Draw.Scale(6.0f));
		dl->AddRectFilled(boxMin, { boxMax.x, boxMin.y + H::Draw.Scale(2.f) },
			GetColorU32(mrAccent), H::Draw.Scale(6.f), ImDrawFlags_RoundCornersTop);
		dl->AddRect(boxMin, boxMax, GetColorU32(ImVec4(mrAccent.x, mrAccent.y, mrAccent.z, 0.5f)),
			H::Draw.Scale(6.f), 0, H::Draw.Scale(1.f));

		const float circleRadius = H::Draw.Scale(12.0f);
		ImVec2 circleCenter = { boxMin.x + H::Draw.Scale(18.0f), boxMin.y + boxH * 0.5f };
		dl->AddCircleFilled(circleCenter, circleRadius, GetColorU32(mrAccent), 32);

		const char* txt = "REC";
		const float txtSize = F::Render.FontBold->FontSize * 1.0f;
		ImVec2 txtPos = { circleCenter.x + circleRadius + H::Draw.Scale(8.0f), circleCenter.y - txtSize * 0.4f };
		dl->AddText(F::Render.FontBold, txtSize, txtPos, GetColorU32(F::Render.Active.Value), txt);
	}



	const bool bSpecIndicatorOn =
		(FGet(Vars::Menu::Indicators) & Vars::Menu::IndicatorsEnum::Spectators);

	if (bSpecIndicatorOn && I::EngineClient->IsInGame())
	{
		CTFPlayer* pLocal = H::Entities.GetLocal();
		if (pLocal && pLocal->IsAlive())
		{

			std::vector<std::string> vSpectatorNames;
			for (int i = 1; i <= I::EngineClient->GetMaxClients(); i++)
			{
				if (i == I::EngineClient->GetLocalPlayer())
					continue;

				player_info_t info;
				if (!I::EngineClient->GetPlayerInfo(i, &info))
					continue;

				auto pPlayer = I::ClientEntityList->GetClientEntity(i);
				if (!pPlayer)
					continue;

				auto pTFPlayer = pPlayer->As<CTFPlayer>();
				if (!pTFPlayer || pTFPlayer->IsAlive())
					continue;

				auto hTarget = pTFPlayer->m_hObserverTarget();
				if (hTarget.IsValid() && hTarget.Get() == pLocal)
					vSpectatorNames.push_back(info.name);
			}

			DragBox_t specPos = m_bIsOpen
				? FGet(Vars::Menu::SpectatorsDisplay, true)
				: Vars::Menu::SpectatorsDisplay.Value;

			ImDrawList* dl = ImGui::GetForegroundDrawList();
			ImFont* font = F::Render.FontBold ? F::Render.FontBold : F::Render.FontRegular;
			ImFont* smallFont = F::Render.FontSmall ? F::Render.FontSmall : font;
			const float fontSize = font->FontSize;
			const float smallFontSize = smallFont->FontSize;
			const float lineH = smallFontSize + H::Draw.Scale(2.f);


			const int nSpecs = static_cast<int>(vSpectatorNames.size());
			const bool bShowNames = Vars::HUD::SpectatorWarning::ShowNames.Value && nSpecs > 0;
			const float boxW = H::Draw.Scale(160.0f);
			const float headerH = H::Draw.Scale(32.0f);
			const float namesH = bShowNames ? (lineH * std::min(nSpecs, 5) + H::Draw.Scale(4.f)) : 0.f;
			const float boxH = headerH + namesH;


			float flAlpha = 1.0f;
			if (nSpecs > 0 && Vars::HUD::SpectatorWarning::FlashWarning.Value)
				flAlpha = 0.8f + 0.2f * sinf(I::GlobalVars->curtime * 4.0f);


			ImVec4 specAccent = nSpecs > 0
				? ImVec4(1.0f, 0.3f, 0.3f, flAlpha)
				: ImVec4(0.4f, 0.8f, 0.4f, 1.0f);


			ImVec2 boxMin = { float(specPos.x) - boxW * 0.5f, float(specPos.y) };
			ImVec2 boxMax = { boxMin.x + boxW, boxMin.y + boxH };


			int glowLayers = nSpecs > 0 ? 3 : 2;
			for (int i = glowLayers; i > 0; i--)
			{
				ImVec4 glow = specAccent; glow.w = 0.12f * (glowLayers + 1 - i) * flAlpha;
				dl->AddRect(boxMin - ImVec2(float(i), float(i)), boxMax + ImVec2(float(i), float(i)),
					GetColorU32(glow), H::Draw.Scale(6.f), 0, 1.f);
			}


			dl->AddRectFilled(boxMin, boxMax, IM_COL32(20, 20, 25, int(240 * flAlpha)), H::Draw.Scale(6.0f));

			dl->AddRectFilled(boxMin, { boxMax.x, boxMin.y + H::Draw.Scale(2.f) },
				GetColorU32(specAccent), H::Draw.Scale(6.f), ImDrawFlags_RoundCornersTop);

			dl->AddRect(boxMin, boxMax, GetColorU32(ImVec4(specAccent.x, specAccent.y, specAccent.z, 0.5f * flAlpha)),
				H::Draw.Scale(6.f), 0, H::Draw.Scale(1.f));


			const float circleRadius = H::Draw.Scale(10.0f);
			ImVec2 circleCenter = { boxMin.x + H::Draw.Scale(16.0f), boxMin.y + headerH * 0.5f };
			dl->AddCircleFilled(circleCenter, circleRadius, GetColorU32(specAccent), 32);


			std::string headerTxt = nSpecs > 0
				? std::format("{} SPEC{}", nSpecs, nSpecs > 1 ? "S" : "")
				: "CLEAR";
			const float txtSize = fontSize * 0.95f;
			ImVec2 txtPos = { circleCenter.x + circleRadius + H::Draw.Scale(8.0f), circleCenter.y - txtSize * 0.4f };
			dl->AddText(font, txtSize, txtPos, GetColorU32(ImVec4(1.f, 1.f, 1.f, flAlpha)), headerTxt.c_str());


			if (bShowNames)
			{
				float nameY = boxMin.y + headerH + H::Draw.Scale(2.f);
				for (int j = 0; j < std::min(nSpecs, 5); j++)
				{
					const auto& name = vSpectatorNames[j];

					std::string displayName = name.length() > 18 ? name.substr(0, 16) + ".." : name;
					dl->AddText(smallFont, smallFontSize,
						{ boxMin.x + H::Draw.Scale(8.f), nameY },
						GetColorU32(ImVec4(0.85f, 0.85f, 0.85f, flAlpha)), displayName.c_str());
					nameY += lineH;
				}
				if (nSpecs > 5)
				{
					std::string moreText = std::format("+{} more", nSpecs - 5);
					dl->AddText(smallFont, smallFontSize,
						{ boxMin.x + H::Draw.Scale(8.f), nameY },
						GetColorU32(ImVec4(0.6f, 0.6f, 0.6f, flAlpha)), moreText.c_str());
				}
			}
		}
	}


	if (m_bIsOpen)
	{
		ManageVars();


		UpdateRGBThemeColors();

		DrawMenu();

		AddDraggable("Ticks", Vars::Menu::TicksDisplay, FGet(Vars::Menu::Indicators) & Vars::Menu::IndicatorsEnum::Ticks);
		AddDraggable("Crit hack", Vars::Menu::CritsDisplay, FGet(Vars::Menu::Indicators) & Vars::Menu::IndicatorsEnum::CritHack);
		AddDraggable("Spectators", Vars::Menu::SpectatorsDisplay, FGet(Vars::Menu::Indicators) & Vars::Menu::IndicatorsEnum::Spectators);
		AddDraggable("Ping", Vars::Menu::PingDisplay, FGet(Vars::Menu::Indicators) & Vars::Menu::IndicatorsEnum::Ping);
		AddDraggable("Conditions", Vars::Menu::ConditionsDisplay, FGet(Vars::Menu::Indicators) & Vars::Menu::IndicatorsEnum::Conditions);
		AddDraggable("Seed prediction", Vars::Menu::SeedPredictionDisplay, FGet(Vars::Menu::Indicators) & Vars::Menu::IndicatorsEnum::SeedPrediction);
		AddResizableDraggable("Camera", Vars::Visuals::Simulation::ProjectileWindow, FGet(Vars::Visuals::Simulation::ProjectileCamera));


		AddDraggable("Anti-aim", Vars::Menu::AntiAimDisplay,
			FGet(Vars::Menu::Indicators) & Vars::Menu::IndicatorsEnum::AntiAim);


		AddDraggable("Fakelag", Vars::Menu::FakelagDisplay,
			FGet(Vars::Menu::Indicators) & Vars::Menu::IndicatorsEnum::Fakelag);
		AddDraggable("Doubletap", Vars::Menu::DoubletapDisplay,
			FGet(Vars::Menu::Indicators) & Vars::Menu::IndicatorsEnum::Doubletap);
		AddDraggable("MoveRec", Vars::Menu::MoveRecDisplay,
			FGet(Vars::Menu::Indicators) & Vars::Menu::IndicatorsEnum::MoveRec);

		F::Render.Cursor = GetMouseCursor();
		m_bWindowHovered = IsWindowHovered(ImGuiHoveredFlags_AnyWindow | ImGuiHoveredFlags_AllowWhenBlockedByPopup | ImGuiHoveredFlags_AllowWhenBlockedByActiveItem);

		if (!vDisabled.empty())
		{
			IM_ASSERT_USER_ERROR(0, "Calling PopDisabled() too little times: stack overflow.");
			Disabled = false;
			vDisabled.clear();
		}
		if (!vTransparent.empty())
		{
			IM_ASSERT_USER_ERROR(0, "Calling PopTransparent() too little times: stack overflow.");
			Transparent = false;
			vTransparent.clear();
		}
	}
	else
		mActiveMap.clear();

	PopFont();
}
void CMenu::AddOutput(const char* sFunction, const char* sLog, Color_t tColor)
{
	static size_t iID = 0;

	m_vOutput.emplace_back(sFunction, sLog, iID++, tColor);
	while (m_vOutput.size() > m_iMaxOutputSize)
		m_vOutput.pop_front();
}
