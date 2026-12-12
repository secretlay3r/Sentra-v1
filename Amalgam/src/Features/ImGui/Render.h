#pragma once
#include "../../SDK/SDK.h"
#include <ImGui/imgui_impl_dx9.h>
#include <ImGui/imgui.h>

class CRender
{
public:
	void Render(IDirect3DDevice9* pDevice);
	void Initialize(IDirect3DDevice9* pDevice);

	void LoadColors();
	void LoadFonts();
	void LoadStyle();

	int Cursor = 2;

	// === CORE COLORS ===
	ImColor Accent = {};
	ImColor Background0 = {};
	ImColor Background0p5 = {};
	ImColor Background1 = {};
	ImColor Background1p5 = {};
	ImColor Background1p5L = {};
	ImColor Background2 = {};
	ImColor Inactive = {};
	ImColor Active = {};

	// === FUTURISTIC GLOW & EFFECTS ===
	ImColor AccentGlow = {};          // Subtle glow variant of accent
	ImColor AccentDim = {};           // Dimmed accent for subtle highlights
	ImColor AccentBright = {};        // Brighter accent for hover states
	ImColor ShadowColor = {};         // Soft shadow for depth
	ImColor GlassOverlay = {};        // Semi-transparent glass effect
	ImColor BorderGlow = {};          // Glow color for focused elements

	// === EFFECT INTENSITIES ===
	float GlowIntensity = 0.35f;      // How strong glow effects appear
	float ShadowIntensity = 0.15f;    // Shadow opacity
	float GlassOpacity = 0.08f;       // Glass/frosted overlay opacity
	float HoverBrightness = 1.15f;    // Brightness multiplier on hover

	// === ANIMATION TIMING ===
	float AnimSpeed = 8.0f;           // Base animation speed multiplier
	float FadeSpeed = 12.0f;          // Fade in/out speed
	float HoverTransition = 0.15f;    // Hover state transition time

	// === GEOMETRY ===
	float CornerRadius = 4.0f;        // Default corner rounding
	float BorderThickness = 1.0f;     // Default border width
	float ShadowOffset = 4.0f;        // Shadow displacement
	float GlowRadius = 8.0f;          // Glow blur radius

	// === SPACING ===
	float ElementPadding = 8.0f;      // Padding inside elements
	float SectionSpacing = 12.0f;     // Space between sections
	float GridUnit = 4.0f;            // Base grid unit for alignment

	// === FONTS ===
	ImFont* FontSmall = nullptr;
	ImFont* FontRegular = nullptr;
	ImFont* FontBold = nullptr;
	ImFont* FontLarge = nullptr;
	ImFont* FontMono = nullptr;
	ImFont* IconFont = nullptr;

	// === HELPER FUNCTIONS ===
	ImColor GetGlowColor(const ImColor& base, float intensity = -1.0f) const;
	ImColor GetHoverColor(const ImColor& base) const;
	ImColor GetDimColor(const ImColor& base, float factor = 0.6f) const;

	IDirect3DDevice9* GetDevice() const { return m_pDevice; }

private:
	IDirect3DDevice9* m_pDevice = nullptr;
};

ADD_FEATURE(CRender, Render);