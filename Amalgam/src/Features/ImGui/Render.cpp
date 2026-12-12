#include "Render.h"

#include "../../Hooks/Direct3DDevice9.h"
#include <ImGui/imgui_impl_win32.h>
#include "Fonts/MaterialDesign/MaterialIcons.h"
#include "Fonts/MaterialDesign/IconDefinitions.h"
#include "Fonts/CascadiaMono/CascadiaMono.h"
#include "Fonts/Roboto/RobotoMedium.h"
#include "Fonts/Roboto/RobotoBlack.h"
#include "Menu/Menu.h"

void CRender::Render(IDirect3DDevice9* pDevice)
{
	using namespace ImGui;

	m_pDevice = pDevice;

	static std::once_flag initFlag;
	std::call_once(initFlag, [&]
		{
			Initialize(pDevice);
		});

	LoadColors();
	{
		static float flStaticScale = Vars::Menu::Scale.Value;
		float flOldScale = flStaticScale;
		float flNewScale = flStaticScale = Vars::Menu::Scale.Value;
		if (flNewScale != flOldScale)
		{
			LoadFonts();
			LoadStyle();
		}
	}

	DWORD dwOldRGB; pDevice->GetRenderState(D3DRS_SRGBWRITEENABLE, &dwOldRGB);
	pDevice->SetRenderState(D3DRS_SRGBWRITEENABLE, false);
	ImGui_ImplDX9_NewFrame();
	ImGui_ImplWin32_NewFrame();
	NewFrame();


	F::Menu.DrawIndicatorsHUD();
	F::Menu.Render();

	EndFrame();
	ImGui::Render();
	ImGui_ImplDX9_RenderDrawData(GetDrawData());
	pDevice->SetRenderState(D3DRS_SRGBWRITEENABLE, dwOldRGB);
}

void CRender::LoadColors()
{
	using namespace ImGui;

	auto ColorToVec = [](Color_t tColor) -> ImColor
		{
			return { tColor.r / 255.f, tColor.g / 255.f, tColor.b / 255.f, tColor.a / 255.f };
		};

	// === CORE COLORS ===
	Accent = ColorToVec(Vars::Menu::Theme::Accent.Value);
	Background0 = ColorToVec(Vars::Menu::Theme::Background.Value);
	Background0p5 = ColorToVec(Vars::Menu::Theme::Background.Value.Lerp({ 127, 127, 127 }, 0.5f / 9, LerpEnum::NoAlpha));
	Background1 = ColorToVec(Vars::Menu::Theme::Background.Value.Lerp({ 127, 127, 127 }, 1.f / 9, LerpEnum::NoAlpha));
	Background1p5 = ColorToVec(Vars::Menu::Theme::Background.Value.Lerp({ 127, 127, 127 }, 1.5f / 9, LerpEnum::NoAlpha));
	Background1p5L = { Background1p5.Value.x * 1.1f, Background1p5.Value.y * 1.1f, Background1p5.Value.z * 1.1f, Background1p5.Value.w };
	Background2 = ColorToVec(Vars::Menu::Theme::Background.Value.Lerp({ 127, 127, 127 }, 2.f / 9, LerpEnum::NoAlpha));
	Inactive = ColorToVec(Vars::Menu::Theme::Inactive.Value);
	Active = ColorToVec(Vars::Menu::Theme::Active.Value);

	// === FUTURISTIC GLOW & EFFECT COLORS ===
	AccentGlow = { Accent.Value.x, Accent.Value.y, Accent.Value.z, GlowIntensity };
	AccentDim = { Accent.Value.x * 0.6f, Accent.Value.y * 0.6f, Accent.Value.z * 0.6f, Accent.Value.w };
	AccentBright = { 
		std::min(Accent.Value.x * HoverBrightness, 1.0f),
		std::min(Accent.Value.y * HoverBrightness, 1.0f),
		std::min(Accent.Value.z * HoverBrightness, 1.0f),
		Accent.Value.w
	};
	ShadowColor = { 0.0f, 0.0f, 0.0f, ShadowIntensity };
	GlassOverlay = { 1.0f, 1.0f, 1.0f, GlassOpacity };
	BorderGlow = { Accent.Value.x, Accent.Value.y, Accent.Value.z, GlowIntensity * 0.8f };

	// === IMGUI STYLE COLORS ===
	ImVec4* colors = GetStyle().Colors;
	colors[ImGuiCol_Border] = Background2;
	colors[ImGuiCol_Button] = {};
	colors[ImGuiCol_ButtonHovered] = { AccentDim.Value.x, AccentDim.Value.y, AccentDim.Value.z, 0.15f };
	colors[ImGuiCol_ButtonActive] = { AccentDim.Value.x, AccentDim.Value.y, AccentDim.Value.z, 0.25f };
	colors[ImGuiCol_FrameBg] = Background1p5;
	colors[ImGuiCol_FrameBgHovered] = Background1p5L;
	colors[ImGuiCol_FrameBgActive] = Background1p5;
	colors[ImGuiCol_Header] = {};
	colors[ImGuiCol_HeaderHovered] = { AccentDim.Value.x, AccentDim.Value.y, AccentDim.Value.z, 0.2f };
	colors[ImGuiCol_HeaderActive] = { AccentDim.Value.x, AccentDim.Value.y, AccentDim.Value.z, 0.3f };
	colors[ImGuiCol_ModalWindowDimBg] = { Background0.Value.x, Background0.Value.y, Background0.Value.z, 0.6f };
	colors[ImGuiCol_PopupBg] = { Background1.Value.x, Background1.Value.y, Background1.Value.z, 0.98f };
	colors[ImGuiCol_ResizeGrip] = { Accent.Value.x, Accent.Value.y, Accent.Value.z, 0.2f };
	colors[ImGuiCol_ResizeGripActive] = Accent;
	colors[ImGuiCol_ResizeGripHovered] = AccentDim;
	colors[ImGuiCol_ScrollbarBg] = { Background0.Value.x, Background0.Value.y, Background0.Value.z, 0.3f };
	colors[ImGuiCol_ScrollbarGrab] = Background2;
	colors[ImGuiCol_ScrollbarGrabHovered] = { Background2.Value.x * 1.2f, Background2.Value.y * 1.2f, Background2.Value.z * 1.2f, Background2.Value.w };
	colors[ImGuiCol_ScrollbarGrabActive] = Accent;
	colors[ImGuiCol_Text] = Active;
	colors[ImGuiCol_TextDisabled] = Inactive;
	colors[ImGuiCol_WindowBg] = {};
	colors[ImGuiCol_CheckMark] = Accent;
	colors[ImGuiCol_SliderGrab] = Accent;
	colors[ImGuiCol_SliderGrabActive] = AccentBright;
	colors[ImGuiCol_Tab] = Background1p5;
	colors[ImGuiCol_TabHovered] = AccentDim;
	colors[ImGuiCol_TabActive] = Accent;
	colors[ImGuiCol_Separator] = { Background2.Value.x, Background2.Value.y, Background2.Value.z, 0.5f };
	colors[ImGuiCol_SeparatorHovered] = AccentDim;
	colors[ImGuiCol_SeparatorActive] = Accent;
}

void CRender::LoadFonts()
{
	static bool bHasLoaded = false;

	auto& io = ImGui::GetIO();
	if (bHasLoaded)
	{
		ImGui_ImplDX9_InvalidateDeviceObjects();
		io.Fonts->ClearFonts();
	}

	ImFontConfig fontConfig;
	fontConfig.OversampleH = 2;
	constexpr ImWchar fontRange[]{ 0x0020, 0x00FF, 0x0400, 0x044F, 0 };
#ifndef AMALGAM_CUSTOM_FONTS
	FontSmall = io.Fonts->AddFontFromFileTTF(R"(C:\Windows\Fonts\verdana.ttf)", H::Draw.Scale(11), &fontConfig, fontRange);
	FontRegular = io.Fonts->AddFontFromFileTTF(R"(C:\Windows\Fonts\verdana.ttf)", H::Draw.Scale(13), &fontConfig, fontRange);
	FontBold = io.Fonts->AddFontFromFileTTF(R"(C:\Windows\Fonts\verdanab.ttf)", H::Draw.Scale(13), &fontConfig, fontRange);
	FontLarge = io.Fonts->AddFontFromFileTTF(R"(C:\Windows\Fonts\verdana.ttf)", H::Draw.Scale(14), &fontConfig, fontRange);
	FontMono = io.Fonts->AddFontFromFileTTF(R"(C:\Windows\Fonts\cour.ttf)", H::Draw.Scale(16), &fontConfig, fontRange);
#else
	FontSmall = io.Fonts->AddFontFromMemoryCompressedTTF(RobotoMedium_compressed_data, RobotoMedium_compressed_size, H::Draw.Scale(12), &fontConfig, fontRange);
	FontRegular = io.Fonts->AddFontFromMemoryCompressedTTF(RobotoMedium_compressed_data, RobotoMedium_compressed_size, H::Draw.Scale(13), &fontConfig, fontRange);
	FontBold = io.Fonts->AddFontFromMemoryCompressedTTF(RobotoBlack_compressed_data, RobotoBlack_compressed_size, H::Draw.Scale(13), &fontConfig, fontRange);
	FontLarge = io.Fonts->AddFontFromMemoryCompressedTTF(RobotoMedium_compressed_data, RobotoMedium_compressed_size, H::Draw.Scale(15), &fontConfig, fontRange);
	FontMono = io.Fonts->AddFontFromMemoryCompressedTTF(CascadiaMono_compressed_data, CascadiaMono_compressed_size, H::Draw.Scale(15), &fontConfig, fontRange);
#endif

	ImFontConfig iconConfig;
	iconConfig.PixelSnapH = true;
	constexpr ImWchar iconRange[]{ short(ICON_MIN_MD), short(ICON_MAX_MD), 0 };
	IconFont = io.Fonts->AddFontFromMemoryCompressedTTF(MaterialIcons_compressed_data, MaterialIcons_compressed_size, H::Draw.Scale(16), &iconConfig, iconRange);

	io.Fonts->Build();
	io.ConfigDebugHighlightIdConflicts = false;

	bHasLoaded = true;
}

void CRender::LoadStyle()
{
	using namespace ImGui;

	auto& style = GetStyle();

	// === TEXT ALIGNMENT ===
	style.ButtonTextAlign = { 0.5f, 0.5f };
	style.SelectableTextAlign = { 0.0f, 0.5f };
	style.CellPadding     = { H::Draw.Scale(GridUnit), 0 };

	// === BORDERS - Refined thin borders for futuristic look ===
	style.ChildBorderSize = H::Draw.Scale(BorderThickness);
	style.FrameBorderSize = H::Draw.Scale(BorderThickness);
	style.WindowBorderSize= H::Draw.Scale(BorderThickness);
	style.PopupBorderSize = H::Draw.Scale(BorderThickness);
	style.TabBorderSize   = 0.0f;

	// === ROUNDING - Smooth futuristic corners ===
	style.ChildRounding   = H::Draw.Scale(CornerRadius);
	style.FrameRounding   = H::Draw.Scale(CornerRadius);
	style.WindowRounding  = H::Draw.Scale(CornerRadius + 2.0f);
	style.PopupRounding   = H::Draw.Scale(CornerRadius);
	style.GrabRounding    = H::Draw.Scale(CornerRadius);
	style.TabRounding     = H::Draw.Scale(CornerRadius);
	style.ScrollbarRounding = H::Draw.Scale(CornerRadius);

	// === SPACING - Grid-aligned for clean layout ===
	style.FramePadding    = { H::Draw.Scale(ElementPadding * 0.75f), H::Draw.Scale(GridUnit) };
	style.ItemInnerSpacing= { H::Draw.Scale(GridUnit), H::Draw.Scale(GridUnit * 0.75f) };
	style.ItemSpacing     = { H::Draw.Scale(ElementPadding), H::Draw.Scale(ElementPadding * 0.75f) };
	style.IndentSpacing   = H::Draw.Scale(SectionSpacing * 2);

	// === SCROLLBAR - Sleek minimal design ===
	style.ScrollbarSize   = H::Draw.Scale(6.0f);
	style.GrabMinSize     = H::Draw.Scale(12.0f);

	// === WINDOW ===
	style.WindowPadding   = { 0, 0 };
	style.WindowMinSize   = { H::Draw.Scale(100), H::Draw.Scale(100) };

	// === ANTI-ALIASING ===
	style.AntiAliasedLines = true;
	style.AntiAliasedFill  = true;
	style.AntiAliasedLinesUseTex = true;
}

void CRender::Initialize(IDirect3DDevice9* pDevice)
{
	ImGui::CreateContext();
	ImGui_ImplWin32_Init(WndProc::hwWindow);
	ImGui_ImplDX9_Init(pDevice);

	auto& io = ImGui::GetIO();

	io.LogFilename = nullptr;
	io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

	LoadFonts();
	LoadStyle();
}

// === HELPER FUNCTION IMPLEMENTATIONS ===

ImColor CRender::GetGlowColor(const ImColor& base, float intensity) const
{
	float useIntensity = (intensity < 0.0f) ? GlowIntensity : intensity;
	return { base.Value.x, base.Value.y, base.Value.z, useIntensity };
}

ImColor CRender::GetHoverColor(const ImColor& base) const
{
	return {
		std::min(base.Value.x * HoverBrightness, 1.0f),
		std::min(base.Value.y * HoverBrightness, 1.0f),
		std::min(base.Value.z * HoverBrightness, 1.0f),
		base.Value.w
	};
}

ImColor CRender::GetDimColor(const ImColor& base, float factor) const
{
	return {
		base.Value.x * factor,
		base.Value.y * factor,
		base.Value.z * factor,
		base.Value.w
	};
}
