#pragma once
#include "../SDK/Definitions/Types.h"
#include "../Utils/Macros/Macros.h"
#include <windows.h>

#include <windows.h>
#include <unordered_map>
#include <typeinfo>

#define DEFAULT_BIND -1

// forward declartion of ConfigVar
template <class T>
class ConfigVar;

class BaseVar
{
public:
	size_t m_iType;
	std::string m_sName;
	int m_iFlags = 0;

	std::vector<const char*> m_vTitle;
	const char* m_sSection;
	union {
		int i = 0;
		float f;
	} m_unMin;
	union {
		int i = 0;
		float f;
	} m_unMax;
	union {
		int i = 0;
		float f;
	} m_unStep;
	std::vector<const char*> m_vValues = {};
	const char* m_sExtra = nullptr;

	// getter for ConfigVar
	template <class T>
	inline ConfigVar<T>* As()
	{
		if (typeid(T).hash_code() != m_iType)
			return nullptr;

		return reinterpret_cast<ConfigVar<T>*>(this);
	}
};

namespace G
{
	inline std::vector<BaseVar*> Vars = {};
};

template <class T>
class ConfigVar : public BaseVar
{
public:
	T Default;
	T Value;
	std::unordered_map<int, T> Map = {};
	ConfigVar(T tValue, std::string sName, const char* sSection, std::vector<const char*> vTitle, int iFlags = 0, std::vector<const char*> vValues = {}, const char* sNone = nullptr)
	{
		Default = tValue;
		Value = tValue;
		Map[DEFAULT_BIND] = tValue;

		m_iType = typeid(T).hash_code();
		m_sName = sName;
		m_iFlags = iFlags;

		m_vTitle = vTitle;
		m_sSection = sSection;
		m_vValues = vValues;
		m_sExtra = sNone;

		G::Vars.push_back(this);
	}
	ConfigVar(T tValue, std::string sName, const char* sSection, std::vector<const char*> vTitle, int iFlags, int iMin, int iMax, int iStep = 1, const char* sFormat = "%i")
	{
		Default = tValue;
		Value = tValue;
		Map[DEFAULT_BIND] = tValue;

		m_iType = typeid(T).hash_code();
		m_sName = sName;
		m_iFlags = iFlags;

		m_vTitle = vTitle;
		m_sSection = sSection;
		m_unMin.i = iMin;
		m_unMax.i = iMax;
		m_unStep.i = iStep;
		m_sExtra = sFormat;

		G::Vars.push_back(this);
	}
	ConfigVar(T tValue, std::string sName, const char* sSection, std::vector<const char*> vTitle, int iFlags, float flMin, float flMax, float flStep = 1.f, const char* sFormat = "%g")
	{
		Default = tValue;
		Value = tValue;
		Map[DEFAULT_BIND] = tValue;

		m_iType = typeid(T).hash_code();
		m_sName = sName;
		m_iFlags = iFlags;

		m_vTitle = vTitle;
		m_sSection = sSection;
		m_unMin.f = flMin;
		m_unMax.f = flMax;
		m_unStep.f = flStep;
		m_sExtra = sFormat;

		G::Vars.push_back(this);
	}

	inline T& operator[](int i)
	{
		return Map[i];
	}
	inline bool contains(int i) const
	{
		return Map.contains(i);
	}
};

#define NAMESPACE_BEGIN(name, ...)\
	namespace name {\
		inline const char* GetNamespace() { return "Vars::"#name"::"; }\
		inline const char* GetSubname() { return ""; }\
		inline const char* GetSection() { return !std::string(#__VA_ARGS__).empty() ? ""#__VA_ARGS__ : #name; }

#define SUBNAMESPACE_BEGIN(name, ...)\
	namespace name {\
		inline const char* GetSubname() { return #name"::"; }\
		inline const char* GetSection() { return !std::string(#__VA_ARGS__).empty() ? ""#__VA_ARGS__ : #name; }

#define NAMESPACE_END(name)\
	}
#define SUBNAMESPACE_END(name)\
	}

#define CVar(name, title, value, ...)\
	inline ConfigVar<decltype(value)> name = { value, std::format("{}{}{}", GetNamespace(), GetSubname(), #name), GetSection(), { title }, __VA_ARGS__ }
#define CVarValues(name, title, value, flags, none, ...)\
	inline ConfigVar<decltype(value)> name = { value, std::format("{}{}{}", GetNamespace(), GetSubname(), #name), GetSection(), { title }, flags, { __VA_ARGS__ }, none }
#define Enum(name, ...)\
	namespace name##Enum { enum name##Enum { __VA_ARGS__ }; }
#define CVarEnum(name, title, value, flags, none, values, ...)\
	CVarValues(name, title, value, flags, none, values);\
	Enum(name, __VA_ARGS__);

#define NONE 0
#define VISUAL (1 << 31)
#define NOSAVE (1 << 30)
#define NOBIND (1 << 29)
#define DEBUGVAR (1 << 28)

// flags to be automatically used in widgets. keep these as the same values as the flags in components, do not include visual flags
#define SLIDER_CLAMP (1 << 2)
#define SLIDER_MIN (1 << 3)
#define SLIDER_MAX (1 << 4)
#define SLIDER_PRECISION (1 << 5)
#define SLIDER_NOAUTOUPDATE (1 << 6)
#define DROPDOWN_MULTI (1 << 2)
#define DROPDOWN_MODIFIABLE (1 << 3)
#define DROPDOWN_CUSTOM (1 << 2)
#define DROPDOWN_AUTOUPDATE (1 << 3)

namespace Vars
{
	NAMESPACE_BEGIN(Config)
		CVar(LoadDebugSettings, "Load debug settings", false);
		CVar(AutoLoadConfig, "Auto load config", true);
		CVar(AutoLoadConfigName, "Auto load config name", std::string("default"), NOBIND);
		CVar(SteamWebAPIKey, "steamwebapi key", std::string(""), NOBIND);
	NAMESPACE_END(Config);

	NAMESPACE_BEGIN(Menu)
		CVar(CheatTitle, "Cheat title", std::string("[Sentra]"), VISUAL | DROPDOWN_AUTOUPDATE);
		CVar(CheatTag, "Cheat tag", std::string("[Sentra]"), VISUAL);
		CVar(PrimaryKey, "Primary key", VK_INSERT, NOBIND);
		CVar(SecondaryKey, "Secondary key", VK_F3, NOBIND);

		CVar(BindWindow, "Bind window", true);
		CVar(BindWindowTitle, "Bind window title", true);
		CVar(MenuShowsBinds, "Menu shows binds", false, NOBIND);

		// Note: SeedPrediction and LatencyPanel bits are still used internally for HUD panels,
		// but are intentionally not exposed in this dropdown so they are controlled only by
		// dedicated checkboxes in the Indicators section.
		CVarEnum(Indicators, "Indicators", 0b00000000, VISUAL | DROPDOWN_MULTI, nullptr,
			VA_LIST("Ticks", "Crit hack", "Spectators", "Ping", "Conditions", "Anti-aim", "Navbot", "Fakelag", "Doubletap", "MoveRec"),
			Ticks = 1 << 0,
			CritHack = 1 << 1,
			Spectators = 1 << 2,
			Ping = 1 << 3,
			Conditions = 1 << 4,
			SeedPrediction = 1 << 5,
			LatencyPanel = 1 << 6,
			AntiAim = 1 << 7,
			NavBot = 1 << 8,
			Fakelag = 1 << 9,
			Doubletap = 1 << 10,
			MoveRec = 1 << 11);

		CVar(BindsDisplay, "Binds display", DragBox_t(100, 100), VISUAL | NOBIND);
		CVar(TicksDisplay, "Ticks display", DragBox_t(), VISUAL | NOBIND);
		CVar(CritsDisplay, "Crits display", DragBox_t(), VISUAL | NOBIND);
		CVar(SpectatorsDisplay, "Spectators display", DragBox_t(), VISUAL | NOBIND);
		CVar(PingDisplay, "Ping display", DragBox_t(), VISUAL | NOBIND);
		CVar(ConditionsDisplay, "Conditions display", DragBox_t(), VISUAL | NOBIND);
		CVar(SeedPredictionDisplay, "Seed prediction display", DragBox_t(), VISUAL | NOBIND);
		CVarEnum(SeedPredictionStyle, "Seed prediction style", 0, VISUAL, nullptr,
			VA_LIST("Simple", "Modern"),
			Simple, Modern);
		CVar(LatencyPanelDisplay, "Latency panel display", DragBox_t(), VISUAL | NOBIND);
		CVar(AntiAimDisplay, "Anti-aim display", DragBox_t(), VISUAL | NOBIND);
		CVar(NavBotDisplay, "Navbot display", DragBox_t(), VISUAL | NOBIND);
		CVar(FakelagDisplay, "Fakelag display", DragBox_t(), VISUAL | NOBIND);
		CVar(DoubletapDisplay, "Doubletap display", DragBox_t(), VISUAL | NOBIND);
		CVar(MoveRecDisplay, "MoveRec display", DragBox_t(), VISUAL | NOBIND);

		CVar(Scale, "Scale", 1.f, NOBIND | SLIDER_MIN | SLIDER_PRECISION | SLIDER_NOAUTOUPDATE, 0.75f, 2.f, 0.25f);
		CVar(CheapText, "Cheap text", false);

		// Watermark options
		CVar(Watermark, "Watermark", true, VISUAL);
		CVarEnum(WatermarkPosition, "Watermark position", 1, VISUAL, nullptr,
			VA_LIST("Top left", "Top right", "Bottom left", "Bottom right"),
			TopLeft, TopRight, BottomLeft, BottomRight);
		CVar(WatermarkShowSteamName, "Watermark show Steam name", true, VISUAL);
		CVar(WatermarkShowSteamID, "Watermark show Steam ID", true, VISUAL);
		CVar(WatermarkShowSpeed, "Watermark show speed", true, VISUAL);
		CVar(WatermarkShowMap, "Watermark show map", false, VISUAL);
		CVar(WatermarkShowClass, "Watermark show class", false, VISUAL);
		CVar(WatermarkShowTickrate, "Watermark show tickrate", false, VISUAL);
		CVar(WatermarkPanelMode, "Watermark panel mode", false, VISUAL);

		SUBNAMESPACE_BEGIN(Theme)
			CVar(Accent, "Accent color", Color_t(175, 150, 255, 255), VISUAL);
		CVar(Background, "Background color", Color_t(0, 0, 0, 250), VISUAL);
		CVar(Active, "Active color", Color_t(255, 255, 255, 255), VISUAL);
		CVar(Inactive, "Inactive color", Color_t(150, 150, 150, 255), VISUAL);

		// 50 as default mid speed
		CVar(RGBEnabled, "Theme RGB", false, VISUAL);
		CVar(RGBMode, "Theme RGB speed", 50, VISUAL);
		
		// Custom background image
		CVar(BackgroundImage, "Background image", false, VISUAL);
		CVar(BackgroundImagePath, "Background image path", std::string(""), VISUAL | DROPDOWN_AUTOUPDATE);
		CVar(BackgroundImageOpacity, "Background image opacity", 0.5f, VISUAL | SLIDER_CLAMP | SLIDER_PRECISION, 0.f, 1.f, 0.05f);
		CVar(BackgroundImageBlur, "Background image blur", false, VISUAL);
		SUBNAMESPACE_END(Theme);
	NAMESPACE_END(Menu);

	NAMESPACE_BEGIN(Colors)
		CVar(FOVCircle, "FOV circle color", Color_t(255, 255, 255, 100), VISUAL);
		CVar(Local, "Local color", Color_t(255, 255, 255, 0), VISUAL);

		// Watermark per-line colors
		CVar(WatermarkStats, "Watermark stats color", Color_t(255, 255, 255, 255), VISUAL);
		CVar(WatermarkExtra, "Watermark extra color", Color_t(200, 200, 200, 255), VISUAL);

		CVar(IndicatorGood, "Indicator good", Color_t(0, 255, 100, 255), NOSAVE | DEBUGVAR);
		CVar(IndicatorMid, "Indicator mid", Color_t(255, 200, 0, 255), NOSAVE | DEBUGVAR);
		CVar(IndicatorBad, "Indicator bad", Color_t(255, 0, 0, 255), NOSAVE | DEBUGVAR);
		CVar(IndicatorMisc, "Indicator misc", Color_t(75, 175, 255, 255), NOSAVE | DEBUGVAR);
		CVar(IndicatorTextGood, "Indicator text good", Color_t(150, 255, 150, 255), NOSAVE | DEBUGVAR);
		CVar(IndicatorTextMid, "Indicator text mid", Color_t(255, 200, 0, 255), NOSAVE | DEBUGVAR);
		CVar(IndicatorTextBad, "Indicator text bad", Color_t(255, 150, 150, 255), NOSAVE | DEBUGVAR);
		CVar(IndicatorTextMisc, "Indicator text misc", Color_t(100, 255, 255, 255), NOSAVE | DEBUGVAR);

		CVar(WorldModulation, VA_LIST("World modulation", "World modulation color"), Color_t(255, 255, 255, 255), VISUAL);
		CVar(SkyModulation, VA_LIST("Sky modulation", "Sky modulation color"), Color_t(255, 255, 255, 255), VISUAL);
		CVar(PropModulation, VA_LIST("Prop modulation", "Prop modulation color"), Color_t(255, 255, 255, 255), VISUAL);
		CVar(ParticleModulation, VA_LIST("Particle modulation", "Particle modulation color"), Color_t(255, 255, 255, 255), VISUAL);
		CVar(FogModulation, VA_LIST("Fog modulation", "Fog modulation color"), Color_t(255, 255, 255, 255), VISUAL);

		// Extra colors used by radar / relative coloring
		CVar(Relative,   "Relative color",   Color_t(255, 255, 255, 255), VISUAL);
		CVar(Halloween,  "Halloween color",  Color_t(191, 97, 106, 255),  VISUAL);
		CVar(Powerup,    "Powerup color",    Color_t(136, 192, 208, 255), VISUAL);
		CVar(Money,      "Money color",      Color_t(163, 190, 140, 255), VISUAL);
		CVar(Ammo,       "Ammo color",       Color_t(143, 188, 187, 255), VISUAL);
		CVar(Health,     "Health color",     Color_t(163, 190, 140, 255), VISUAL);

		CVar(Line, "Line color", Color_t(255, 255, 255, 255), VISUAL);
		CVar(LineIgnoreZ, "Line ignore Z color", Color_t(255, 255, 255, 0), VISUAL);

		CVar(PlayerPath, "Player path color", Color_t(255, 255, 255, 0), VISUAL);
		CVar(PlayerPathIgnoreZ, "Player path ignore Z color", Color_t(255, 255, 255, 255), VISUAL);
		CVar(ProjectilePath, "Projectile path color", Color_t(255, 255, 255, 0), VISUAL);
		CVar(ProjectilePathIgnoreZ, "Projectile path ignore Z color", Color_t(255, 255, 255, 255), VISUAL);
		CVar(TrajectoryPath, "Trajectory path color", Color_t(255, 255, 255, 0), VISUAL);
		CVar(TrajectoryPathIgnoreZ, "Trajectory path ignore Z color", Color_t(255, 255, 255, 255), VISUAL);
		CVar(ShotPath, "Shot path color", Color_t(255, 255, 255, 0), VISUAL);
		CVar(ShotPathIgnoreZ, "Shot path ignore Z color", Color_t(255, 255, 255, 255), VISUAL);
		CVar(SplashRadius, "Splash radius color", Color_t(255, 255, 255, 0), VISUAL);
		CVar(SplashRadiusIgnoreZ, "Splash radius ignore Z color", Color_t(255, 255, 255, 255), VISUAL);
		CVar(RealPath, "Real path color", Color_t(255, 255, 255, 0), NOSAVE | DEBUGVAR);
		CVar(RealPathIgnoreZ, "Real path ignore Z color", Color_t(255, 255, 255, 255), NOSAVE | DEBUGVAR);

		CVar(BoneHitboxEdge, "Bone hitbox edge color", Color_t(255, 255, 255, 255), VISUAL);
		CVar(BoneHitboxEdgeIgnoreZ, "Bone hitbox edge ignore Z color", Color_t(255, 255, 255, 0), VISUAL);
		CVar(BoneHitboxFace, "Bone hitbox face color", Color_t(255, 255, 255, 0), VISUAL);
		CVar(BoneHitboxFaceIgnoreZ, "Bone hitbox face ignore Z color", Color_t(255, 255, 255, 0), VISUAL);
		CVar(TargetHitboxEdge, "Target hitbox edge color", Color_t(255, 150, 150, 255), VISUAL);
		CVar(TargetHitboxEdgeIgnoreZ, "Target hitbox edge ignore Z color", Color_t(255, 150, 150, 0), VISUAL);
		CVar(TargetHitboxFace, "Target hitbox face color", Color_t(255, 150, 150, 0), VISUAL);
		CVar(TargetHitboxFaceIgnoreZ, "Target hitbox face ignore Z color", Color_t(255, 150, 150, 0), VISUAL);
		CVar(BoundHitboxEdge, "Bound hitbox edge color", Color_t(255, 255, 255, 255), VISUAL);
		CVar(BoundHitboxEdgeIgnoreZ, "Bound hitbox edge ignore Z color", Color_t(255, 255, 255, 0), VISUAL);
		CVar(BoundHitboxFace, "Bound hitbox face color", Color_t(255, 255, 255, 0), VISUAL);
		CVar(BoundHitboxFaceIgnoreZ, "Bound hitbox face ignore Z color", Color_t(255, 255, 255, 0), VISUAL);

		CVar(SpellFootstep, "Spell footstep color", Color_t(255, 255, 255, 255), VISUAL);
		
		// Pulsating circle below players
		CVar(PulseCircleTeam, "Pulse circle team color", Color_t(0, 200, 255, 180), VISUAL);
		CVar(PulseCircleEnemy, "Pulse circle enemy color", Color_t(255, 50, 50, 180), VISUAL);
		CVar(PulseCircleLocal, "Pulse circle local color", Color_t(100, 255, 100, 180), VISUAL);
		
		// NavBot / FollowBot visualization colors
		CVar(NavbotPath, "Navbot path color", Color_t(255, 255, 0, 255), VISUAL);
		CVar(NavbotArea, "Navbot area color", Color_t(0, 255, 0, 255), VISUAL);
		CVar(NavbotBlacklist, "Navbot blacklisted color", Color_t(255, 0, 0, 255), VISUAL);
		CVar(FollowbotPathLine, "Followbot path line color", Color_t(255, 255, 0, 255), VISUAL);
		CVar(FollowbotPathBox, "Followbot path box color", Color_t(255, 255, 0, 255), VISUAL);

		// Trigger visualization (optional debug)
		CVar(HurtTrigger, "Hurt trigger color", Color_t(248, 155, 0, 80), VISUAL);
		CVar(IgniteTrigger, "Ignite trigger color", Color_t(248, 155, 0, 80), VISUAL);
		CVar(PushTrigger, "Push trigger color", Color_t(248, 155, 0, 80), VISUAL);
		CVar(RegenerateTrigger, "Regenerate trigger color", Color_t(248, 155, 0, 80), VISUAL);
		CVar(RespawnRoomTrigger, "Respawn room trigger color", Color_t(248, 155, 0, 80), VISUAL);
		CVar(CaptureAreaTrigger, "Capture area trigger color", Color_t(248, 155, 0, 80), VISUAL);
		CVar(CatapultTrigger, "Catapult trigger color", Color_t(248, 155, 0, 80), VISUAL);
		CVar(ApplyImpulseTrigger, "Apply impulse trigger color", Color_t(248, 155, 0, 80), VISUAL);
		CVar(TriggerAngle, "Trigger angle color", Color_t(50, 100, 200, 255), VISUAL);
		CVar(TriggerSurfaceCenter, "Trigger surface center color", Color_t(60, 200, 10, 80), VISUAL);
	NAMESPACE_END(Colors);

	NAMESPACE_BEGIN(Aimbot)
		SUBNAMESPACE_BEGIN(General, Aimbot)
			CVarEnum(AimType, "Aim type", 0, NONE, nullptr,
				VA_LIST("Off", "Plain", "Smooth", "Silent", "Locking", "Assistive"),
				Off, Plain, Smooth, Silent, Locking, Assistive);
			CVarEnum(TargetSelection, "Target selection", 0, NONE, nullptr,
				VA_LIST("FOV", "Distance"),
				FOV, Distance);
			CVarEnum(Target, "Target", 0b0000001, DROPDOWN_MULTI, nullptr,
				VA_LIST("Players", "Sentries", "Dispensers", "Teleporters", "Stickies", "NPCs", "Bombs"),
				Players = 1 << 0, Sentry = 1 << 1, Dispenser = 1 << 2, Teleporter = 1 << 3, Stickies = 1 << 4, NPCs = 1 << 5, Bombs = 1 << 6,
				Building = Sentry | Dispenser | Teleporter);
			CVarEnum(Ignore, "Ignore", 0b00000001000, DROPDOWN_MULTI, nullptr,
				VA_LIST("Friends", "Party", "Unprioritized", "Invulnerable", "Invisible", "Unsimulated", "Dead ringer", "Vaccinator", "Disguised", "Taunting", "Team"),
				Friends = 1 << 0, Party = 1 << 1, Unprioritized = 1 << 2, Invulnerable = 1 << 3, Invisible = 1 << 4, Unsimulated = 1 << 5, DeadRinger = 1 << 6, Vaccinator = 1 << 7, Disguised = 1 << 8, Taunting = 1 << 9, Team = 1 << 10);
			CVar(AimFOV, "Aim FOV", 30.f, SLIDER_CLAMP | SLIDER_PRECISION, 0.f, 180.f);
			CVar(MaxTargets, "Max targets", 2, SLIDER_MIN, 1, 6);
			CVar(IgnoreInvisible, "Ignore invisible", 50.f, SLIDER_CLAMP | SLIDER_PRECISION, 0.f, 100.f, 10.f, "%g%%");
			CVar(AssistStrength, "Assist strength", 25.f, SLIDER_CLAMP | SLIDER_PRECISION, 0.f, 100.f, 1.f, "%g%%");
			CVar(TickTolerance, "Tick tolerance", 4, SLIDER_CLAMP, 0, 21);
			CVar(AutoShoot, "Auto shoot", true);
			CVar(FOVCircle, "FOV Circle", true, VISUAL);
			CVar(NoSpread, "No spread", false);

			CVar(HitscanPeek, "Hitscan peek", 1, NOSAVE | DEBUGVAR, 0, 5);
			CVar(PeekDTOnly, "Peek DT only", true, NOSAVE | DEBUGVAR);
			CVar(NoSpreadOffset, "No spread offset", 0.f, NOSAVE | DEBUGVAR | SLIDER_PRECISION, -1.f, 1.f, 0.1f);
			CVar(NoSpreadAverage, "No spread average", 5, NOSAVE | DEBUGVAR | SLIDER_MIN, 1, 25);
			CVar(NoSpreadInterval, "No spread interval", 0.1f, NOSAVE | DEBUGVAR | SLIDER_MIN, 0.05f, 5.f, 0.1f, "%gs");
			CVar(NoSpreadBackupInterval, "No spread backup interval", 2.f, NOSAVE | DEBUGVAR | SLIDER_MIN, 2.f, 10.f, 0.1f, "%gs");
			CVarEnum(AimHoldsFire, "Aim holds fire", 2, NOSAVE | DEBUGVAR, nullptr,
				VA_LIST("False", "Minigun only", "Always"),
				False, MinigunOnly, Always);
		SUBNAMESPACE_END(Global);

		SUBNAMESPACE_BEGIN(Hitscan)
			CVarEnum(Hitboxes, VA_LIST("Hitboxes", "Hitscan hitboxes"), 0b000111, DROPDOWN_MULTI, nullptr,
				VA_LIST("Head", "Body", "Pelvis", "Arms", "Legs", "##Divider", "Bodyaim if lethal", "Headshot only"),
				Head = 1 << 0, Body = 1 << 1, Pelvis = 1 << 2, Arms = 1 << 3, Legs = 1 << 4, BodyaimIfLethal = 1 << 5, HeadshotOnly = 1 << 6);
			CVarValues(MultipointHitboxes, "Multipoint hitboxes", 0b00000, DROPDOWN_MULTI, "All",
				VA_LIST("Head", "Body", "Pelvis", "Arms", "Legs"));
			CVarEnum(Modifiers, VA_LIST("Modifiers", "Hitscan modifiers"), 0b0100000, DROPDOWN_MULTI, nullptr,
				VA_LIST("Tapfire", "Wait for headshot", "Wait for charge", "Scoped only", "Auto scope", "Auto unscope", "Auto rev minigun", "Extinguish team"),
				Tapfire = 1 << 0, WaitForHeadshot = 1 << 1, WaitForCharge = 1 << 2, ScopedOnly = 1 << 3, AutoScope = 1 << 4, AutoUnscope = 1 << 5, AutoRev = 1 << 6, ExtinguishTeam = 1 << 7);
			CVar(MultipointScale, "Multipoint scale", 0.f, SLIDER_CLAMP | SLIDER_PRECISION, 0.f, 100.f, 5.f, "%g%%");
			CVar(TapfireDistance, "Tapfire distance", 1000.f, SLIDER_MIN | SLIDER_PRECISION, 250.f, 1000.f, 50.f);

			CVar(BoneSizeSubtract, "Bone size subtract", 1.f, NOSAVE | DEBUGVAR | SLIDER_MIN, 0.f, 4.f, 0.25f);
			CVar(BoneSizeMinimumScale, "Bone size minimum scale", 1.f, NOSAVE | DEBUGVAR | SLIDER_CLAMP, 0.f, 1.f, 0.1f);
		SUBNAMESPACE_END(HITSCAN);

		SUBNAMESPACE_BEGIN(Projectile)
			CVarEnum(StrafePrediction, VA_LIST("Predict", "Strafe prediction"), 0b11, DROPDOWN_MULTI, "Off",
				VA_LIST("Air strafing", "Ground strafing", "Counter strafe"),
				Air = 1 << 0, Ground = 1 << 1, CounterStrafe = 1 << 2);
			CVarEnum(SplashPrediction, VA_LIST("Splash", "Splash prediction"), 0, NONE, nullptr,
				VA_LIST("Off", "Include", "Prefer", "Only"),
				Off, Include, Prefer, Only);
			CVarEnum(AutoDetonate, "Auto detonate", 0b00, DROPDOWN_MULTI, "Off",
				VA_LIST("Stickies", "Flares", "##Divider", "Prevent self damage", "Ignore invisible"),
				Stickies = 1 << 0, Flares = 1 << 1, PreventSelfDamage = 1 << 2, IgnoreInvisible = 1 << 3);
			CVarEnum(AutoAirblast, "Auto airblast", 0b000, DROPDOWN_MULTI, "Off", // todo: implement advanced redirect!!
				VA_LIST("Enabled", "##Divider", "Redirect", "Ignore FOV"),
				Enabled = 1 << 0, Redirect = 1 << 1, IgnoreFOV = 1 << 2);
			CVarEnum(Hitboxes, VA_LIST("Hitboxes", "Projectile hitboxes"), 0b001111, DROPDOWN_MULTI, nullptr,
				VA_LIST("Auto", "##Divider", "Head", "Body", "Feet", "##Divider", "Bodyaim if lethal", "Prioritize feet"),
				Auto = 1 << 0, Head = 1 << 1, Body = 1 << 2, Feet = 1 << 3, BodyaimIfLethal = 1 << 4, PrioritizeFeet = 1 << 5);
			CVarEnum(Modifiers, VA_LIST("Modifiers", "Projectile modifiers"), 0b1010, DROPDOWN_MULTI, nullptr,
				VA_LIST("Charge shot", "Cancel charge", "Use prime time"),
				ChargeWeapon = 1 << 0, CancelCharge = 1 << 1, UsePrimeTime = 1 << 2);
			CVar(MaxSimulationTime, "Max simulation time", 2.f, SLIDER_MIN | SLIDER_PRECISION, 0.1f, 10.f, 0.25f, "%gs");
			CVar(HitChance, "Hit chance", 0.f, SLIDER_CLAMP | SLIDER_PRECISION, 0.f, 100.f, 10.f, "%g%%");
			CVar(AutodetRadius, "Autodet radius", 90.f, SLIDER_CLAMP | SLIDER_PRECISION, 0.f, 100.f, 10.f, "%g%%");
			CVar(SplashRadius, "Splash radius", 90.f, SLIDER_CLAMP | SLIDER_PRECISION, 0.f, 100.f, 10.f, "%g%%");
			CVar(AutoRelease, "Auto release", 0.f, SLIDER_CLAMP | SLIDER_PRECISION, 0.f, 100.f, 5.f, "%g%%");

			// Angle / charge behavior flags (per-bind)
			CVar(UseNoRandomAngles, "No random angles", true);
			CVar(ForceMaxCharge, "Force max sticky charge", false);

			CVar(GroundSamples, "Samples", 33, NOSAVE | DEBUGVAR, 3, 66);
			CVar(GroundStraightFuzzyValue, "Straight fuzzy value", 100.f, NOSAVE | DEBUGVAR | SLIDER_PRECISION, 0.f, 500.f, 25.f);
			CVar(GroundLowMinimumSamples, "Low min samples", 16, NOSAVE | DEBUGVAR, 3, 66);
			CVar(GroundHighMinimumSamples, "High min samples", 33, NOSAVE | DEBUGVAR, 3, 66);
			CVar(GroundLowMinimumDistance, "Low min distance", 0.f, NOSAVE | DEBUGVAR | SLIDER_MIN | SLIDER_PRECISION, 0.f, 2500.f, 100.f);
			CVar(GroundHighMinimumDistance, "High min distance", 1000.f, NOSAVE | DEBUGVAR | SLIDER_MIN | SLIDER_PRECISION, 0.f, 2500.f, 100.f);
			CVar(GroundMaxChanges, "Max changes", 0, NOSAVE | DEBUGVAR | SLIDER_MIN | SLIDER_PRECISION, 0, 5);
			CVar(GroundMaxChangeTime, "Max change time", 0, NOSAVE | DEBUGVAR | SLIDER_MIN | SLIDER_PRECISION, 0, 66);

			CVar(AirSamples, "Samples", 33, NOSAVE | DEBUGVAR, 3, 66);
			CVar(AirStraightFuzzyValue, "Straight fuzzy value", 0.f, NOSAVE | DEBUGVAR | SLIDER_PRECISION, 0.f, 500.f, 25.f);
			CVar(AirLowMinimumSamples, "Low min samples", 16, NOSAVE | DEBUGVAR, 3, 66);
			CVar(AirHighMinimumSamples, "High min samples", 16, NOSAVE | DEBUGVAR, 3, 66);
			CVar(AirLowMinimumDistance, "Low min distance", 100000.f, NOSAVE | DEBUGVAR | SLIDER_MIN | SLIDER_PRECISION, 0.f, 2500.f, 100.f);
			CVar(AirHighMinimumDistance, "High min distance", 100000.f, NOSAVE | DEBUGVAR | SLIDER_MIN | SLIDER_PRECISION, 0.f, 2500.f, 100.f);
			CVar(AirMaxChanges, "Max changes", 2, NOSAVE | DEBUGVAR | SLIDER_MIN | SLIDER_PRECISION, 0, 5);
			CVar(AirMaxChangeTime, "Max change time", 16, NOSAVE | DEBUGVAR | SLIDER_MIN | SLIDER_PRECISION, 0, 66);

			CVar(VelocityAverageCount, "Velocity average count", 5, NOSAVE | DEBUGVAR, 1, 10);
			CVar(VerticalShift, "Vertical shift", 5.f, NOSAVE | DEBUGVAR | SLIDER_MIN | SLIDER_PRECISION, 0.f, 10.f, 0.5f);
			CVar(DragOverride, "Drag override", 0.f, NOSAVE | DEBUGVAR | SLIDER_MIN | SLIDER_PRECISION, 0.f, 1.f, 0.01f);
			CVar(TimeOverride, "Time override", 0.f, NOSAVE | DEBUGVAR | SLIDER_MIN | SLIDER_PRECISION, 0.f, 2.f, 0.01f);
			CVar(HuntsmanLerp, "Huntsman lerp", 50.f, NOSAVE | DEBUGVAR | SLIDER_CLAMP | SLIDER_PRECISION, 0.f, 100.f, 1.f, "%g%%");
			CVar(HuntsmanLerpLow, "Huntsman lerp low", 100.f, NOSAVE | DEBUGVAR | SLIDER_CLAMP | SLIDER_PRECISION, 0.f, 100.f, 1.f, "%g%%");
			CVar(HuntsmanAdd, "Huntsman add", 0.f, NOSAVE | DEBUGVAR | SLIDER_CLAMP | SLIDER_PRECISION, 0.f, 20.f);
			CVar(HuntsmanAddLow, "Huntsman add low", 0.f, NOSAVE | DEBUGVAR | SLIDER_CLAMP | SLIDER_PRECISION, 0.f, 20.f);
			CVar(HuntsmanClamp, "Huntsman clamp", 5.f, NOSAVE | DEBUGVAR | SLIDER_CLAMP | SLIDER_PRECISION, 0.f, 10.f, 0.5f);
			CVar(HuntsmanPullPoint, "Huntsman pull point", false, NOSAVE | DEBUGVAR);
			CVar(SplashPoints, "Splash points", 100, NOSAVE | DEBUGVAR | SLIDER_MIN, 1, 400, 5);
			CVar(SplashGrates, "Splash grates", true, NOSAVE | DEBUGVAR);
			CVar(SplashRotateX, "Splash Rx", -1.f, NOSAVE | DEBUGVAR | SLIDER_MIN | SLIDER_PRECISION, -1.f, 360.f);
			CVar(SplashRotateY, "Splash Ry", -1.f, NOSAVE | DEBUGVAR | SLIDER_MIN | SLIDER_PRECISION, -1.f, 360.f);
			CVar(SplashCountDirect, "Direct splash count", 100, NOSAVE | DEBUGVAR | SLIDER_MIN, 1, 100);
			CVar(SplashCountArc, "Arc splash count", 5, NOSAVE | DEBUGVAR | SLIDER_MIN, 1, 100);
			CVar(SplashTraceInterval, "Splash trace interval", 10, NOSAVE | DEBUGVAR, 1, 10);
			CVar(SplashNormalSkip, "Splash normal skip", 1, NOSAVE | DEBUGVAR | SLIDER_MIN, 1, 10);
			CVarEnum(SplashMode, "Splash mode", 0, NOSAVE | DEBUGVAR, nullptr,
				VA_LIST("Multi", "Single"),
				Multi, Single);
			// Roll step in degrees for projectile aimbot roll animation
			CVar(Step, "Roll step", 10, NOSAVE | DEBUGVAR, 1, 90);
			CVarEnum(RocketSplashMode, "Rocket splash mode", 0, NOSAVE | DEBUGVAR, nullptr,
				VA_LIST("Regular", "Special light", "Special heavy"),
				Regular, SpecialLight, SpecialHeavy);
			CVar(DeltaCount, "Delta count", 5, NOSAVE | DEBUGVAR, 1, 5);
			CVarEnum(DeltaMode, "Delta mode", 0, NOSAVE | DEBUGVAR, nullptr,
				VA_LIST("Average", "Max"),
				Average, Max);
			CVarEnum(MovesimFrictionFlags, "Movesim friction flags", 0b01, NOSAVE | DEBUGVAR | DROPDOWN_MULTI, nullptr,
				VA_LIST("Run reduce", "Calculate increase"),
				RunReduce = 1 << 0, CalculateIncrease = 1 << 1);
			
			CVar(UseCurvatureFit, "Use curvature fit", false, NOSAVE | DEBUGVAR);
			CVar(AirForwardModelBlend, "Air forward model blend", 0.f, SLIDER_CLAMP | SLIDER_PRECISION, 0.f, 1.f, 0.1f);
			CVar(GroundTurnScaleK, "Ground turn scale K", 0.f, SLIDER_MIN | SLIDER_PRECISION, 0.f, 0.005f, 0.0005f);
			CVar(UseStabilityMinSamples, "Use stability min samples", false, NOSAVE | DEBUGVAR);

			// Phase 2 Advanced Features
			CVar(UserMovementCompensation, "User move compensation", true); // Compensate for shooter's own velocity
			CVar(EnhancedWarpPrediction, "Enhanced warp prediction", true); // Use improved warp prediction with velocity history
			CVar(EdgeSplashDetection, "Edge splash detection", true); // Find optimal splash angles around corners
			CVar(EdgeSplashMaxAngle, "Edge splash max angle", 45.f, SLIDER_CLAMP | SLIDER_PRECISION, 15.f, 90.f, 5.f, "%g°");
			CVar(ShowArcPrediction, "Show arc prediction", false, VISUAL); // Visualize projectile arc trajectory
			CVar(ArcPredictionSegments, "Arc segments", 32, SLIDER_CLAMP, 8, 64, 4);
			
			// Sky shot and angle validation
			CVar(SkyShotPrevention, "Sky shot prevention", true); // Trace steep angles to verify we won't hit skybox
			
			// RAGE MODE - instant shooting
			CVar(FastProjectile, "Fast projectile", false); // Skips simulation iterations for instant response
		SUBNAMESPACE_END(Projectile);

		SUBNAMESPACE_BEGIN(Melee)
			CVar(AutoBackstab, "Auto backstab", true);
			CVar(IgnoreRazorback, "Ignore razorback", true);
			CVar(SwingPrediction, "Swing prediction", false);
			CVar(WhipTeam, "Whip team", false);
			
			// Improved autobackstab options
			CVar(BackstabYawPrediction, "Backstab yaw prediction", true); // predict target yaw movement
			CVar(BackstabYawPredTicks, "Backstab prediction ticks", 2, SLIDER_CLAMP, 1, 6); // ticks to predict ahead
			CVar(BackstabAngleTolerance, "Backstab angle tolerance", 0.f, SLIDER_CLAMP | SLIDER_PRECISION, -0.2f, 0.2f, 0.01f); // adjust behind threshold
			CVar(BackstabFacestabTolerance, "Backstab facestab tolerance", 0.f, SLIDER_CLAMP | SLIDER_PRECISION, -0.3f, 0.3f, 0.01f); // adjust facestab threshold
			CVar(BackstabSwingPred, "Backstab swing prediction", true); // use movement sim for backstab

			CVar(SwingOffset, "Swing offset", -1, NOSAVE | DEBUGVAR, -1, 1);
			CVar(SwingPredictLag, "Swing predict lag", true, NOSAVE | DEBUGVAR);
			CVar(BackstabAccountPing, "Backstab account ping", true, NOSAVE | DEBUGVAR);
			CVar(BackstabDoubleTest, "Backstab double test", true, NOSAVE | DEBUGVAR);
		SUBNAMESPACE_END(Melee);

		SUBNAMESPACE_BEGIN(Healing)
			CVarEnum(HealPriority, "Heal Priority", 0, NONE, nullptr,
				VA_LIST("None", "Prioritize team", "Prioritize friends", "Friends only"),
				None, PrioritizeTeam, PrioritizeFriends, FriendsOnly);
			CVar(AutoHeal, "Auto heal", false);
			CVar(AutoArrow, "Auto arrow", false);
			CVar(AutoArrowHealthThreshold, "Auto arrow health threshold", 60.f, SLIDER_CLAMP | SLIDER_PRECISION, 0.f, 100.f, 5.f, "%g%%");
			CVar(AutoArrowCooldown, "Auto arrow cooldown", 1.f, SLIDER_CLAMP | SLIDER_PRECISION, 0.f, 10.f, 0.5f, "%gs");
			CVar(AutoArrowCriticalThreshold, "Auto arrow critical threshold", 35.f, SLIDER_CLAMP | SLIDER_PRECISION, 0.f, 100.f, 5.f, "%g%%");
			CVar(AutoArrowForceOnCritical, "Auto arrow force on critical", true);
			CVar(AutoArrowAnticipateDamage, "Auto arrow anticipate damage", true);
			CVar(AutoArrowDangerThreshold, "Auto arrow danger threshold", 0.3f, SLIDER_CLAMP | SLIDER_PRECISION, 0.f, 1.5f, 0.05f);
			CVar(AutoRepair, "Auto repair", false);
			CVar(AutoSandvich, "Auto sandvich", false);
			CVar(AutoVaccinator, "Auto vaccinator", false);
			CVar(ActivateOnVoice, "Activate on voice", false);

			CVar(AutoVaccinatorBulletScale, "Auto vaccinator bullet scale", 100.f, NOSAVE | DEBUGVAR | SLIDER_MIN | SLIDER_PRECISION, 0.f, 200.f, 10.f, "%g%%");
			CVar(AutoVaccinatorBlastScale, "Auto vaccinator blast scale", 100.f, NOSAVE | DEBUGVAR | SLIDER_MIN | SLIDER_PRECISION, 0.f, 200.f, 10.f, "%g%%");
			CVar(AutoVaccinatorFireScale, "Auto vaccinator fire scale", 100.f, NOSAVE | DEBUGVAR | SLIDER_MIN | SLIDER_PRECISION, 0.f, 200.f, 10.f, "%g%%");
			CVar(AutoVaccinatorFlamethrowerDamageOnly, "Auto vaccinator flamethrower damage only", false, NOSAVE | DEBUGVAR);
		SUBNAMESPACE_END(Healing);
	NAMESPACE_END(AIMBOT);
	
	NAMESPACE_BEGIN(CritHack, Crit Hack)
		CVar(ForceCrits, "Force crits", false);
		CVar(AvoidRandomCrits, "Avoid random crits", false);
		CVar(AlwaysMeleeCrit, "Always melee crit", false);
	NAMESPACE_END(CritHack);

	NAMESPACE_BEGIN(Backtrack)
		CVar(Latency, "Fake latency", 0, SLIDER_CLAMP, 0, 1000, 5);
		CVar(Interp, "Fake interp", 0, SLIDER_CLAMP | SLIDER_PRECISION, 0, 1000, 5);
		CVar(Window, VA_LIST("Window", "Backtrack window"), 185, SLIDER_CLAMP | SLIDER_PRECISION, 0, 200, 5);
		CVar(PreferOnShot, "Prefer on shot", false);

		CVar(Offset, "Offset", 0, NOSAVE | DEBUGVAR, -1, 1);
	NAMESPACE_END(Backtrack);

	NAMESPACE_BEGIN(Doubletap)
		CVar(Doubletap, "Doubletap", false);
		CVar(Warp, "Warp", false);
		CVar(RechargeTicks, "Recharge ticks", false);
		CVar(AntiWarp, "Anti-warp", true);
		CVar(TickLimit, "Tick limit", 22, SLIDER_CLAMP, 2, 22);
		CVar(WarpRate, "Warp rate", 22, SLIDER_CLAMP, 2, 22);
		CVar(RechargeLimit, "Recharge limit", 24, SLIDER_MIN, 1, 24);
		CVar(PassiveRecharge, "Passive recharge", 0, SLIDER_CLAMP, 0, 67);
	NAMESPACE_END(DoubleTap)

	NAMESPACE_BEGIN(Fakelag)
		CVarEnum(Fakelag, "Fakelag", 0, NONE, nullptr,
			VA_LIST("Off", "Plain", "Random", "Adaptive"),
			Off, Plain, Random, Adaptive);
		CVarEnum(Options, VA_LIST("Options", "Fakelag options"), 0b000, DROPDOWN_MULTI, nullptr,
			VA_LIST("Only moving", "On unduck", "Not airborne"),
			OnlyMoving = 1 << 0, OnUnduck = 1 << 1, NotAirborne = 1 << 2);
		CVar(PlainTicks, "Plain ticks", 12, SLIDER_CLAMP, 1, 22);
		CVar(RandomTicks, "Random ticks", IntRange_t(14, 18), SLIDER_CLAMP, 1, 22, 1, "%i - %i");
		CVar(UnchokeOnAttack, "Unchoke on attack", true);
		CVar(RetainBlastJump, "Retain blastjump", false);

		CVar(RetainSoldierOnly, "Retain blastjump soldier only", true, NOSAVE | DEBUGVAR);
	NAMESPACE_END(FakeLag);

	NAMESPACE_BEGIN(AutoPeek, Auto Peek)
		CVar(Enabled, VA_LIST("Enabled", "Auto peek"), false);
	NAMESPACE_END(AutoPeek);

	NAMESPACE_BEGIN(Speedhack)
		CVar(Enabled, VA_LIST("Enabled", "Speedhack enabled"), false);
		CVar(Amount, VA_LIST("Amount", "SpeedHack amount"), 1, NONE, 1, 50);
	NAMESPACE_END(Speedhack);

	NAMESPACE_BEGIN(AntiAim, Antiaim)
		CVar(Enabled, VA_LIST("Enabled", "Antiaim enabled"), false);
		CVarEnum(PitchReal, "Real pitch", 0, NONE, nullptr,
			VA_LIST("None", "Up", "Down", "Zero", "Jitter", "Reverse jitter", "Custom"),
			None, Up, Down, Zero, Jitter, ReverseJitter, Custom);
		CVarEnum(PitchFake, "Fake pitch", 0, NONE, nullptr,
			VA_LIST("None", "Up", "Down", "Jitter", "Reverse jitter", "Custom"),
			None, Up, Down, Jitter, ReverseJitter, Custom);
		CVar(PitchRealCustom, "Real pitch value", -89.f, SLIDER_CLAMP | SLIDER_PRECISION, -89.f, 89.f, 1.f);
		CVar(PitchFakeCustom, "Fake pitch value", 89.f, SLIDER_CLAMP | SLIDER_PRECISION, -89.f, 89.f, 1.f);
		CVar(ExtendedPitch, "Extended pitch", false); // allow up to 180 for more extreme head positioning
		CVar(HeadTwist, "Head twist", 0.f, SLIDER_CLAMP | SLIDER_PRECISION, -180.f, 180.f, 5.f); // additional roll-style twist
		Enum(Yaw, Forward, Left, Right, Backwards, Edge, Jitter, Spin, Random, HalfJitter, LBYBreaker, SwayJitter);
		CVarValues(YawReal, "Real yaw", 0, NONE, nullptr,
			"Forward", "Left", "Right", "Backwards", "Edge", "Jitter", "Spin", "Random", "Half Jitter", "LBY Breaker", "Sway Jitter");
		CVarValues(YawFake, "Fake yaw", 0, NONE, nullptr,
			"Forward", "Left", "Right", "Backwards", "Edge", "Jitter", "Spin", "Random", "Half Jitter", "LBY Breaker", "Sway Jitter");
		Enum(YawMode, View, Target, Velocity);
		CVarValues(RealYawBase, "Real base", 0, NONE, nullptr,
			"View", "Target", "Velocity");
		CVarValues(FakeYawBase, "Fake base", 0, NONE, nullptr,
			"View", "Target", "Velocity");
		CVar(RealYawOffset, "Real offset", 0.f, SLIDER_CLAMP | SLIDER_PRECISION, -180.f, 180.f, 5.f);
		CVar(FakeYawOffset, "Fake offset", 0.f, SLIDER_CLAMP | SLIDER_PRECISION, -180.f, 180.f, 5.f);
		CVar(RealYawValue, "Real value", 90.f, SLIDER_CLAMP | SLIDER_PRECISION, -180.f, 180.f, 5.f);
		CVar(FakeYawValue, "Fake value", -90.f, SLIDER_CLAMP | SLIDER_PRECISION, -180.f, 180.f, 5.f);
		CVar(SpinSpeed, "Spin speed", 15.f, SLIDER_PRECISION, -30.f, 30.f);
		CVar(DesyncAmount, "Desync amount", 58.f, SLIDER_CLAMP | SLIDER_PRECISION, 0.f, 58.f, 1.f); // max server-allowed desync
		CVar(JitterRange, "Jitter range", 90.f, SLIDER_CLAMP | SLIDER_PRECISION, 1.f, 180.f, 5.f);
		CVar(SwaySpeed, "Sway speed", 3.f, SLIDER_CLAMP | SLIDER_PRECISION, 0.5f, 10.f, 0.5f);
		CVar(BodyLean, "Body lean", 0.f, SLIDER_CLAMP | SLIDER_PRECISION, -100.f, 100.f, 5.f);
		CVar(MinWalk, "Minwalk", true);
		CVar(AntiOverlap, "Anti-overlap", false);
		CVar(AntiBruteforce, "Anti-bruteforce", false); // randomize timing to throw off resolvers
		CVar(InvalidShootPitch, "Hide pitch on shot", false);
		// LEAN AA - Tilts the model to make headshots harder
		CVar(LeanAA, "Lean AA", false);
		CVar(LeanAmount, "Lean amount", 30.f, SLIDER_CLAMP | SLIDER_PRECISION, -90.f, 90.f, 5.f);
		CVarEnum(LeanMode, "Lean mode", 0, NONE, nullptr,
			VA_LIST("Static", "Jitter", "Sway"),
			Static, Jitter, Sway);
		// Feet AA options
		CVar(FeetAA, "Feet AA", false);
		CVarEnum(FeetMode, "Feet mode", 0, NONE, nullptr,
			VA_LIST("Static", "Jitter", "Spin", "Random"),
			Static, Jitter, Spin, Random);
		CVar(FeetOffset, "Feet offset", 0.f, SLIDER_CLAMP | SLIDER_PRECISION, -180.f, 180.f, 5.f);
		CVar(FeetJitterRange, "Feet jitter range", 45.f, SLIDER_CLAMP | SLIDER_PRECISION, 1.f, 180.f, 5.f);
		// Model breaking options
		CVar(ModelBreaking, "Model breaking", false);
		CVar(ModelBreakAmount, "Model break amount", 30.f, SLIDER_CLAMP | SLIDER_PRECISION, 0.f, 180.f, 5.f);
		// Fake duck - crouch spam to lower hitbox while appearing standing
		CVar(FakeDuck, "Fake duck", false);
		CVar(FakeDuckSpeed, "Fake duck speed", 2, SLIDER_CLAMP, 1, 4); // ticks per duck cycle
	NAMESPACE_END(AntiAim);

	NAMESPACE_BEGIN(Resolver)
		CVar(Enabled, VA_LIST("Enabled", "Resolver enabled"), false);
		CVar(DisableForHitscan, "Disable for hitscan", true); // Bypass resolver for hitscan weapons - prevents misses
		CVar(AutoResolve, "Auto resolve", false);
		CVar(AutoResolveCheatersOnly, "Auto resolve cheaters only", false);
		CVar(AutoResolveHeadshotOnly, "Auto resolve headshot only", false);
		CVar(AutoResolveYawAmount, "Auto resolve yaw", 90.f, SLIDER_CLAMP | SLIDER_PRECISION, -180.f, 180.f, 45.f);
		CVar(AutoResolvePitchAmount, "Auto resolve pitch", 90.f, SLIDER_CLAMP, -180.f, 180.f, 90.f);
		CVar(CycleYaw, "Cycle yaw", 0.f, SLIDER_CLAMP | SLIDER_PRECISION, -180.f, 180.f, 45.f);
		CVar(CyclePitch, "Cycle pitch", 0.f, SLIDER_CLAMP, -180.f, 180.f, 90.f);
		CVar(CycleView, "Cycle view", false);
		CVar(CycleMinwalk, "Cycle minwalk", false);
		// Enhanced resolver options
		CVarEnum(BruteforceMode, "Bruteforce mode", 0, NONE, nullptr,
			VA_LIST("Off", "Sequential", "Random", "Smart"),
			Off, Sequential, Random, Smart);
		CVar(BruteforceAngles, "Bruteforce angles", 8, SLIDER_CLAMP, 4, 16); // number of angles to try
		CVar(BruteforceCycleTime, "Bruteforce cycle time", 0.3f, SLIDER_CLAMP | SLIDER_PRECISION, 0.1f, 1.f, 0.05f);
		CVar(ShowResolverInfo, "Show resolver info", false, VISUAL); // show resolver state on ESP
		CVar(ShowMissIndicator, "Show miss indicator", false, VISUAL); // show when shot misses
		CVar(TrackHitMiss, "Track hit/miss", true); // enable hit/miss tracking per player
		CVar(ResetOnDeath, "Reset on death", true); // reset resolver data on target death
		// Additional resolver configurability
		CVar(AntiAimDetection, "Anti-aim detection", true); // detect anti-aim players
		CVar(OverrideViewAngles, "Override view angles", true); // use resolved angles instead of networked
		CVar(UseVelocityPrediction, "Velocity prediction", false); // predict movement for resolver
		CVar(LBYUpdateDetection, "LBY update detection", true); // detect lower body yaw updates
		CVar(DesyncDetection, "Desync detection", true); // detect desynced players
		CVar(JitterDetection, "Jitter detection", true); // detect jitter anti-aim
		CVar(SpinBotDetection, "Spinbot detection", true); // detect spinbot users
		CVar(FeetYawPrediction, "Feet yaw prediction", false); // predict feet yaw
		CVar(ResolverStrength, "Resolver strength", 100.f, SLIDER_CLAMP | SLIDER_PRECISION, 0.f, 100.f, 10.f, "%g%%");
	NAMESPACE_END(Resolver);

	NAMESPACE_BEGIN(CheaterDetection, Cheater Detection)
		CVarEnum(Methods, "Detection methods", 0b000000, DROPDOWN_MULTI, nullptr,
			VA_LIST("Invalid pitch", "Packet choking", "Aim flicking", "Duck Speed", "Lagcomp abuse", "Critbucket"),
			InvalidPitch = 1 << 0, PacketChoking = 1 << 1, AimFlicking = 1 << 2, DuckSpeed = 1 << 3, LagCompAbuse = 1 << 4, CritManipulation = 1 << 5);
	CVar(DetectionsRequired, "Detections required", 10, SLIDER_MIN, 0, 50);
	CVar(MinimumChoking, "Minimum choking", 20, SLIDER_MIN, 4, 22);
	CVar(MinimumFlick, "Minimum flick angle", 20.f, SLIDER_PRECISION, 10.f, 30.f); // min flick size to suspect
	CVar(MaximumNoise, "Maximum flick noise", 1.f, SLIDER_PRECISION, 1.f, 10.f); // max difference between angles before and after flick
	CVar(LagCompMinimumDelta, "Lag burst delta", 3, SLIDER_MIN, 2, 8);
	CVar(LagCompWindow, "Lag burst window", 1.f, SLIDER_PRECISION, 0.25f, 2.f, 0.05f);
	CVar(LagCompBurstCount, "Lag burst count", 3, SLIDER_MIN, 1, 6);
	CVar(CritWindow, "Crit window size", 12, SLIDER_MIN, 6, 30);
	CVar(CritThreshold, "Crit rate threshold", 85.f, SLIDER_PRECISION, 50.f, 100.f, 5.f);
	NAMESPACE_END(CheaterDetection);

	NAMESPACE_BEGIN(ESP)
		CVarValues(ActiveGroups, "Active groups", int(0b11111111111111111111111111111111), VISUAL | DROPDOWN_MULTI, nullptr);
	NAMESPACE_END(ESP);

	NAMESPACE_BEGIN(Radar)
		SUBNAMESPACE_BEGIN(Main)
			CVar(Enabled, "Radar", false, VISUAL);
			CVarEnum(Style, "Radar style", 0, VISUAL, nullptr,
				VA_LIST("Circle", "Rectangle"),
				Circle, Rectangle);
			CVar(Range, "Radar range", 1500.f, VISUAL | SLIDER_MIN | SLIDER_PRECISION, 250.f, 5000.f, 250.f);
			CVar(AlwaysDraw, "Always draw clamped", true, VISUAL);
			CVar(Window, "Radar window", WindowBox_t(300, 300, 300, 300), VISUAL | NOBIND);
			CVar(Scale, "Radar scale", 0.7f, VISUAL | SLIDER_CLAMP | SLIDER_PRECISION, 0.3f, 1.0f, 0.05f);
			CVar(BackAlpha, "Background alpha", 200, VISUAL | SLIDER_CLAMP, 0, 255);
			CVar(LineAlpha, "Line alpha", 255, VISUAL | SLIDER_CLAMP, 0, 255);
		SUBNAMESPACE_END(Main);

		SUBNAMESPACE_BEGIN(World)
			CVar(Enabled, "World radar", false, VISUAL);
			CVar(IconSize, "World icon size", 12, VISUAL | SLIDER_MIN, 4, 32);
			CVarEnum(Draw, "World draw", 0b0000000, VISUAL | DROPDOWN_MULTI, nullptr,
				VA_LIST("Gargoyle", "Spellbook", "Powerups", "Bombs", "Money", "Ammo", "Health"),
				Gargoyle = 1 << 0,
				Spellbook = 1 << 1,
				Powerup = 1 << 2,
				Bombs = 1 << 3,
				Money = 1 << 4,
				Ammo = 1 << 5,
				Health = 1 << 6);
			CVar(Background, "World icon background", true, VISUAL);
		SUBNAMESPACE_END(World);

		SUBNAMESPACE_BEGIN(Buildings)
			CVar(Enabled, "Buildings radar", false, VISUAL);
			CVar(IconSize, "Building icon size", 12, VISUAL | SLIDER_MIN, 4, 32);
			CVarEnum(Draw, "Building draw", 0b000000, VISUAL | DROPDOWN_MULTI, nullptr,
				VA_LIST("Local", "Prioritized", "Friends", "Party", "Team", "Enemy"),
				Local = 1 << 0,
				Prioritized = 1 << 1,
				Friends = 1 << 2,
				Party = 1 << 3,
				Team = 1 << 4,
				Enemy = 1 << 5);
			CVar(Background, "Building icon background", true, VISUAL);
			CVar(Health, "Building health bar", true, VISUAL);
		SUBNAMESPACE_END(Buildings);

		SUBNAMESPACE_BEGIN(Players)
			CVar(Enabled, "Players radar", true, VISUAL);
			CVar(IconSize, "Player icon size", 12, VISUAL | SLIDER_MIN, 4, 32);
			CVarEnum(Draw, "Players draw", 0b0011111, VISUAL | DROPDOWN_MULTI, nullptr,
				VA_LIST("Local", "Prioritized", "Friends", "Party", "Team", "Enemy", "Cloaked"),
				Local = 1 << 0,
				Prioritized = 1 << 1,
				Friends = 1 << 2,
				Party = 1 << 3,
				Team = 1 << 4,
				Enemy = 1 << 5,
				Cloaked = 1 << 6);
			CVarEnum(IconType, "Icon type", 2, VISUAL, nullptr,
				VA_LIST("Avatars", "Portraits", "Icons"),
				Avatars, Portraits, Icons);
			CVar(Background, "Player icon background", true, VISUAL);
			CVar(Health, "Player health bar", true, VISUAL);
			CVar(Height, "Height arrows", true, VISUAL);
		SUBNAMESPACE_END(Players);
	NAMESPACE_END(Radar);

	NAMESPACE_BEGIN(Visuals)
		SUBNAMESPACE_BEGIN(UI)
			CVarEnum(StreamerMode, "Streamer mode", 0, VISUAL, nullptr,
				VA_LIST("Off", "Local", "Friends", "Party", "All"),
				Off, Local, Friends, Party, All);
			CVarEnum(ChatTags, "Chat tags", 0b000, VISUAL | DROPDOWN_MULTI, nullptr,
				VA_LIST("Local", "Friends", "Party", "Assigned"),
				Local = 1 << 0, Friends = 1 << 1, Party = 1 << 2, Assigned = 1 << 3);
			CVar(FieldOfView, "Field of view## FOV", 0.f, VISUAL | SLIDER_MIN | SLIDER_PRECISION, 0.f, 160.f, 5.f);
			CVar(ZoomFieldOfView, "Zoomed field of view## Zoomed FOV", 0.f, VISUAL | SLIDER_MIN | SLIDER_PRECISION, 0.f, 160.f, 5.f);
			CVar(AspectRatio, "Aspect ratio", 0.f, VISUAL | SLIDER_MIN | SLIDER_PRECISION, 0.f, 5.f, 0.05f);
			CVar(RevealScoreboard, "Reveal scoreboard", false, VISUAL);
			CVar(ScoreboardUtility, "Scoreboard utility", false);
			CVar(ScoreboardColors, "Scoreboard colors", false, VISUAL);
			CVar(CleanScreenshots, "Clean screenshots", true);
		SUBNAMESPACE_END(UI);

		SUBNAMESPACE_BEGIN(Thirdperson)
			CVar(Enabled, "Thirdperson", false, VISUAL);
			CVar(Crosshair, VA_LIST("Crosshair", "Thirdperson crosshair"), false, VISUAL);
			CVar(Distance, "Thirdperson distance", 150.f, VISUAL | SLIDER_PRECISION, 0.f, 400.f, 10.f);
			CVar(Right, "Thirdperson right", 0.f, VISUAL | SLIDER_PRECISION, -100.f, 100.f, 5.f);
			CVar(Up, "Thirdperson up", 0.f, VISUAL | SLIDER_PRECISION, -100.f, 100.f, 5.f);

			CVar(Scale, "Thirdperson scales", true, NOSAVE | DEBUGVAR);
			CVar(Collide, "Thirdperson collides", true, NOSAVE | DEBUGVAR);
		SUBNAMESPACE_END(ThirdPerson);

		SUBNAMESPACE_BEGIN(Removals)
			CVar(Interpolation, VA_LIST("Interpolation", "Remove interpolation"), false);
			CVar(Lerp, VA_LIST("Lerp", "Remove lerp"), true);
			CVar(Disguises, VA_LIST("Disguises", "Remove disguises"), false, VISUAL);
			CVar(Taunts, VA_LIST("Taunts", "Remove taunts"), false, VISUAL);
			CVar(Scope, VA_LIST("Scope", "Remove scope"), false, VISUAL);
			CVar(PostProcessing, VA_LIST("Post processing", "Remove post processing"), false, VISUAL);
			CVar(ScreenOverlays, VA_LIST("Screen overlays", "Remove screen overlays"), false, VISUAL);
			CVar(ScreenEffects, VA_LIST("Screen effects", "Remove screen effects"), false, VISUAL);
			CVar(ViewPunch, VA_LIST("View punch", "Remove view punch"), false, VISUAL);
			CVar(AngleForcing, VA_LIST("Angle forcing", "Remove angle forcing"), false, VISUAL);
			CVar(Ragdolls, VA_LIST("Ragdolls", "Remove ragdoll"), false, VISUAL);
			CVar(Gibs, VA_LIST("Gibs", "Remove gibs"), false, VISUAL);
			CVar(MOTD, VA_LIST("MOTD", "Remove MOTD"), false, VISUAL);
		SUBNAMESPACE_END(Removals);

		SUBNAMESPACE_BEGIN(Players, Player Visuals)
			CVar(PulseCircle, "Pulsating circle", false, VISUAL);
			CVar(PulseCircleRadius, "Pulse circle radius", 32.f, VISUAL | SLIDER_MIN | SLIDER_PRECISION, 16.f, 128.f, 4.f);
			CVar(PulseCircleSpeed, "Pulse circle speed", 2.f, VISUAL | SLIDER_MIN | SLIDER_PRECISION, 0.5f, 8.f, 0.5f);
			CVarEnum(PulseCircleTargets, "Pulse circle targets", 0b110, VISUAL | DROPDOWN_MULTI, nullptr,
				VA_LIST("Local", "Team", "Enemy"),
				Local = 1 << 0, Team = 1 << 1, Enemy = 1 << 2);
		SUBNAMESPACE_END(Players);

		SUBNAMESPACE_BEGIN(Effects)
			CVarValues(BulletTracer, "Bullet tracer", std::string("Default"), VISUAL | DROPDOWN_CUSTOM, nullptr,
				"Default", "None", "Big nasty", "Distortion trail", "Machina", "Sniper rail", "Short circuit", "C.A.P.P.E.R", "Merasmus ZAP", "Merasmus ZAP 2", "Black ink", "Line", "Line ignore Z", "Beam");
			CVarValues(CritTracer, "Crit tracer", std::string("Default"), VISUAL | DROPDOWN_CUSTOM, nullptr,
				"Default", "None", "Big nasty", "Distortion trail", "Machina", "Sniper rail", "Short circuit", "C.A.P.P.E.R", "Merasmus ZAP", "Merasmus ZAP 2", "Black ink", "Line", "Line ignore Z", "Beam");
			CVarValues(MedigunBeam, "Medigun beam", std::string("Default"), VISUAL | DROPDOWN_CUSTOM, nullptr,
				"Default", "None", "Uber", "Dispenser", "Passtime", "Bombonomicon", "White", "Orange");
			CVarValues(MedigunCharge, "Medigun charge", std::string("Default"), VISUAL | DROPDOWN_CUSTOM, nullptr,
				"Default", "None", "Electrocuted", "Halloween", "Fireball", "Teleport", "Burning", "Scorching", "Purple energy", "Green energy", "Nebula", "Purple stars", "Green stars", "Sunbeams", "Spellbound", "Purple sparks", "Yellow sparks", "Green zap", "Yellow zap", "Plasma", "Frostbite", "Time warp", "Purple souls", "Green souls", "Bubbles", "Hearts");
			CVarValues(ProjectileTrail, "Projectile trail", std::string("Default"), VISUAL | DROPDOWN_CUSTOM, nullptr,
				"Default", "None", "Rocket", "Critical", "Energy", "Charged", "Ray", "Fireball", "Teleport", "Fire", "Flame", "Sparks", "Flare", "Trail", "Health", "Smoke", "Bubbles", "Halloween", "Monoculus", "Sparkles", "Rainbow");
			CVarEnum(SpellFootsteps, "Spell footsteps", 0, VISUAL, nullptr,
				VA_LIST("Off", "Color", "Team", "Halloween"),
				Off, Color, Team, Halloween);
			CVarEnum(RagdollEffects, "Ragdoll effects", 0b000000, VISUAL | DROPDOWN_MULTI, nullptr,
				VA_LIST("Burning", "Electrocuted", "Ash", "Dissolve", "##Divider", "Gold", "Ice"),
				Burning = 1 << 0, Electrocuted = 1 << 1, Ash = 1 << 2, Dissolve = 1 << 3, Gold = 1 << 4, Ice = 1 << 5);
			CVar(DrawIconsThroughWalls, "Draw icons through walls", false, VISUAL);
			CVar(DrawDamageNumbersThroughWalls, "Draw damage numbers through walls", false, VISUAL);
		SUBNAMESPACE_END(Tracers);

		SUBNAMESPACE_BEGIN(Viewmodel)
			CVar(CrosshairAim, "Crosshair aim position", false, VISUAL);
			CVar(ViewmodelAim, "Viewmodel aim position", false, VISUAL);
			CVar(OffsetX, VA_LIST("Offset X", "Viewmodel offset X"), 0.f, VISUAL | SLIDER_PRECISION, -45.f, 45.f, 5.f);
			CVar(OffsetY, VA_LIST("Offset Y", "Viewmodel offset Y"), 0.f, VISUAL | SLIDER_PRECISION, -45.f, 45.f, 5.f);
			CVar(OffsetZ, VA_LIST("Offset Z", "Viewmodel offset Z"), 0.f, VISUAL | SLIDER_PRECISION, -45.f, 45.f, 5.f);
			CVar(Pitch, VA_LIST("Pitch", "Viewmodel pitch"), 0.f, VISUAL | SLIDER_CLAMP | SLIDER_PRECISION, -180.f, 180.f, 5.f);
			CVar(Yaw, VA_LIST("Yaw", "Viewmodel yaw"), 0.f, VISUAL | SLIDER_CLAMP | SLIDER_PRECISION, -180.f, 180.f, 5.f);
			CVar(Roll, VA_LIST("Roll", "Viewmodel roll"), 0.f, VISUAL | SLIDER_CLAMP | SLIDER_PRECISION, -180.f, 180.f, 5.f);
			CVar(SwayScale, VA_LIST("Sway scale", "Viewmodel sway scale"), 0.f, VISUAL | SLIDER_MIN | SLIDER_PRECISION, 0.f, 5.f, 0.5f);
			CVar(SwayInterp, VA_LIST("Sway interp", "Viewmodel sway interp"), 0.f, VISUAL | SLIDER_MIN | SLIDER_PRECISION, 0.f, 1.f, 0.1f);
		SUBNAMESPACE_END(Viewmodel);

		SUBNAMESPACE_BEGIN(World)
			CVarEnum(Modulations, "Modulations", 0b00000, VISUAL | DROPDOWN_MULTI, nullptr,
				VA_LIST("World", "Sky", "Prop", "Particle", "Fog"),
				World = 1 << 0, Sky = 1 << 1, Prop = 1 << 2, Particle = 1 << 3, Fog = 1 << 4);
			CVarValues(SkyboxChanger, "Skybox changer", std::string("Off"), VISUAL | DROPDOWN_CUSTOM, nullptr,
				VA_LIST("Off"));
			CVarValues(WorldTexture, "World texture", std::string("Default"), VISUAL | DROPDOWN_CUSTOM, nullptr,
				"Default", "Dev", "Camo", "Black", "White", "Flat");
			CVar(NearPropFade, "Near prop fade", false, VISUAL);
			CVar(NoPropFade, "No prop fade", false, VISUAL);
			// Extended world modulation
			CVar(NightMode, "Night mode", false, VISUAL);
			CVar(NightModeIntensity, "Night intensity", 50, VISUAL | SLIDER_CLAMP, 0, 100);
			CVar(Fullbright, "Fullbright", false, VISUAL);
			CVar(PropTransparency, "Prop transparency", 255, VISUAL | SLIDER_CLAMP, 0, 255);
			CVar(PropWireframe, "Prop wireframe", false, VISUAL);
			CVar(FogOverride, "Fog override", false, VISUAL);
			CVar(FogStart, "Fog start", 0.f, VISUAL | SLIDER_MIN | SLIDER_PRECISION, 0.f, 5000.f, 100.f);
			CVar(FogEnd, "Fog end", 3000.f, VISUAL | SLIDER_MIN | SLIDER_PRECISION, 500.f, 10000.f, 100.f);
			CVar(FogDensity, "Fog density", 0.5f, VISUAL | SLIDER_CLAMP | SLIDER_PRECISION, 0.f, 1.f, 0.05f);
			CVar(SkyColorOverride, "Sky color override", false, VISUAL);
			CVar(SkyColor, "Sky color", Color_t(135, 206, 235, 255), VISUAL);
			CVar(DrawSkybox, "Draw skybox", true, VISUAL);
			CVar(DrawWorld, "Draw world", true, VISUAL);
			CVar(DrawStaticProps, "Draw static props", true, VISUAL);
		SUBNAMESPACE_END(World);

		// ESP Global Settings (optimization and enhancements)
		SUBNAMESPACE_BEGIN(ESP, ESP Settings)
			// LOD (Level of Detail) settings
			CVar(LODEnabled, "LOD enabled", false, VISUAL);
			CVar(LODStartDistance, "LOD start distance", 1500.f, VISUAL | SLIDER_MIN | SLIDER_PRECISION, 500.f, 5000.f, 100.f);
			CVar(LODEndDistance, "LOD end distance", 3000.f, VISUAL | SLIDER_MIN | SLIDER_PRECISION, 1000.f, 8000.f, 100.f);
			CVar(FadeEnabled, "Fade at distance", false, VISUAL);
			CVar(FadeStartDistance, "Fade start distance", 2000.f, VISUAL | SLIDER_MIN | SLIDER_PRECISION, 500.f, 5000.f, 100.f);
			CVar(FadeEndDistance, "Fade end distance", 4000.f, VISUAL | SLIDER_MIN | SLIDER_PRECISION, 1000.f, 8000.f, 100.f);
			// Performance settings
			CVar(MaxEntities, "Max ESP entities", 64, VISUAL | SLIDER_MIN, 16, 128);
			CVar(SkipOccluded, "Skip occluded", false, VISUAL);
			// Enhanced drawing
			CVar(BoxStyle, "Box style", 0, VISUAL);
			CVar(HealthBarStyle, "Health bar style", 0, VISUAL);
			CVar(TextShadow, "Text shadow", true, VISUAL);
			CVar(TextScale, "Text scale", 1.0f, VISUAL | SLIDER_MIN | SLIDER_PRECISION, 0.5f, 2.0f, 0.1f);
			// New ESP element colors
			CVar(NameColor, "Name color", Color_t(255, 255, 255, 255), VISUAL);
			CVar(DistanceColor, "Distance color", Color_t(200, 200, 200, 255), VISUAL);
			CVar(ConditionColor, "Condition color", Color_t(255, 200, 100, 255), VISUAL);
		SUBNAMESPACE_END(ESP);

		SUBNAMESPACE_BEGIN(Beams) // as of now, these will stay out of the menu
			CVar(Model, "Model", std::string("sprites/physbeam.vmt"), VISUAL);
			CVar(Life, "Life", 2.f, VISUAL | SLIDER_MIN | SLIDER_PRECISION, 0.f, 10.f);
			CVar(Width, "Width", 2.f, VISUAL | SLIDER_MIN | SLIDER_PRECISION, 0.f, 10.f);
			CVar(EndWidth, "End width", 2.f, VISUAL | SLIDER_MIN | SLIDER_PRECISION, 0.f, 10.f);
			CVar(FadeLength, "Fade length", 10.f, VISUAL | SLIDER_MIN | SLIDER_PRECISION, 0.f, 30.f);
			CVar(Amplitude, "Amplitude", 2.f, VISUAL | SLIDER_MIN | SLIDER_PRECISION, 0.f, 10.f);
			CVar(Brightness, "Brightness", 255.f, VISUAL | SLIDER_MIN | SLIDER_PRECISION, 0.f, 255.f);
			CVar(Speed, "Speed", 0.2f, VISUAL | SLIDER_MIN | SLIDER_PRECISION, 0.f, 5.f);
			CVar(Segments, "Segments", 2, VISUAL | SLIDER_MIN, 1, 10);
			CVar(Color, "Color", Color_t(255, 255, 255, 255), VISUAL);
			CVarEnum(Flags, "Flags", 0b10000000100000000, VISUAL | DROPDOWN_MULTI, nullptr,
				VA_LIST("Start entity", "End entity", "Fade in", "Fade out", "Sine noise", "Solid", "Shade in", "Shade out", "Only noise once", "No tile", "Use hitboxes", "Start visible", "End visible", "Is active", "Forever", "Halobeam", "Reverse"),
				StartEntity = 1 << 0, EndEntity = 1 << 1, FadeIn = 1 << 2, FadeOut = 1 << 3, SineNoise = 1 << 4, Solid = 1 << 5, ShadeIn = 1 << 6, ShadeOut = 1 << 7, OnlyNoiseOnce = 1 << 8, NoTile = 1 << 9, UseHitboxes = 1 << 10, StartVisible = 1 << 11, EndVisible = 1 << 12, IsActive = 1 << 13, Forever = 1 << 14, Halobeam = 1 << 15, Reverse = 1 << 16);
		SUBNAMESPACE_END(Beams);

		SUBNAMESPACE_BEGIN(Line)
			CVar(Enabled, "Line tracers", false, VISUAL);
			CVar(DrawDuration, VA_LIST("Draw duration", "Line draw duration"), 5.f, VISUAL | SLIDER_MIN | SLIDER_PRECISION, 0.f, 10.f);
		SUBNAMESPACE_END(Line);

		SUBNAMESPACE_BEGIN(Hitbox)
			CVarEnum(BonesEnabled, VA_LIST("Bones enabled", "Hitbox bones enabled"), 0b00, VISUAL | DROPDOWN_MULTI, "Off",
				VA_LIST("On shot", "On hit"),
				OnShot = 1 << 0, OnHit = 1 << 1);
			CVarEnum(BoundsEnabled, VA_LIST("Bounds enabled", "Hitbox bounds enabled"), 0b000, VISUAL | DROPDOWN_MULTI, "Off",
				VA_LIST("On shot", "On hit", "Aim point"),
				OnShot = 1 << 0, OnHit = 1 << 1, AimPoint = 1 << 2);
			CVar(DrawDuration, VA_LIST("Draw duration", "Hitbox draw duration"), 5.f, VISUAL | SLIDER_MIN | SLIDER_PRECISION, 0.f, 10.f);
		SUBNAMESPACE_END(Hitbox);

		SUBNAMESPACE_BEGIN(Simulation)
			Enum(Style, Off, Line, Separators, Spaced, Arrows, Boxes);
			CVarValues(PlayerPath, "Player path", 0, VISUAL, nullptr,
				"Off", "Line", "Separators", "Spaced", "Arrows", "Boxes");
			CVarValues(ProjectilePath, "Projectile path", 0, VISUAL, nullptr,
				"Off", "Line", "Separators", "Spaced", "Arrows", "Boxes");
			CVarValues(TrajectoryPath, "Trajectory path", 0, VISUAL, nullptr,
				"Off", "Line", "Separators", "Spaced", "Arrows", "Boxes");
			CVarValues(ShotPath, "Shot path", 0, VISUAL, nullptr,
				"Off", "Line", "Separators", "Spaced", "Arrows", "Boxes");
			CVarEnum(SplashRadius, "Splash radius", 0b0, VISUAL | DROPDOWN_MULTI, "Off",
				VA_LIST("Simulation", "##Divider", "Priority", "Enemy", "Team", "Local", "Friends", "Party", "##Divider", "Rockets", "Stickies", "Pipes", "Scorch shot", "##Divider", "Trace"),
				Simulation = 1 << 0, Priority = 1 << 1, Enemy = 1 << 2, Team = 1 << 3, Local = 1 << 4, Friends = 1 << 5, Party = 1 << 6, Rockets = 1 << 7, Stickies = 1 << 8, Pipes = 1 << 9, ScorchShot = 1 << 10, Trace = 1 << 11);
			CVar(Timed, VA_LIST("Timed", "Timed path"), false, VISUAL);
			CVar(Box, VA_LIST("Box", "Path box"), true, VISUAL);
			CVar(ProjectileCamera, "Projectile camera", false, VISUAL);
			CVar(ProjectileWindow, "Projectile window", WindowBox_t(), VISUAL | NOBIND);
			CVar(SwingLines, "Swing lines", false, VISUAL);
			CVar(DrawDuration, VA_LIST("Draw duration", "Simulation draw duration"), 5.f, VISUAL | SLIDER_MIN | SLIDER_PRECISION, 0.f, 10.f);

			CVarValues(RealPath, "Real path", 0, NOSAVE | DEBUGVAR, nullptr,
				"Off", "Line", "Separators", "Spaced", "Arrows", "Boxes");
			CVar(SeparatorSpacing, "Separator spacing", 4, NOSAVE | DEBUGVAR, 1, 16);
			CVar(SeparatorLength, "Separator length", 12.f, NOSAVE | DEBUGVAR, 2.f, 16.f);
		SUBNAMESPACE_END(Simulation);

		SUBNAMESPACE_BEGIN(Trajectory)
			CVar(Override, "Simulation override", false, NOSAVE | DEBUGVAR);
			CVar(OffsetX, "Offset X", 16.f, NOSAVE | DEBUGVAR | SLIDER_PRECISION, -25.f, 25.f, 0.5f);
			CVar(OffsetY, "Offset Y", 8.f, NOSAVE | DEBUGVAR | SLIDER_PRECISION, -25.f, 25.f, 0.5f);
			CVar(OffsetZ, "Offset Z", -6.f, NOSAVE | DEBUGVAR | SLIDER_PRECISION, -25.f, 25.f, 0.5f);
			CVar(Pipes, "Pipes", true, NOSAVE | DEBUGVAR);
			CVar(Hull, "Hull", 5.f, NOSAVE | DEBUGVAR | SLIDER_MIN | SLIDER_PRECISION, 0.f, 10.f, 0.5f);
			CVar(Speed, "Speed", 1200.f, NOSAVE | DEBUGVAR | SLIDER_MIN | SLIDER_PRECISION, 0.f, 5000.f, 50.f);
			CVar(Gravity, "Gravity", 1.f, NOSAVE | DEBUGVAR | SLIDER_PRECISION, 0.f, 1.f, 0.1f);
			CVar(LifeTime, "Life time", 2.2f, NOSAVE | DEBUGVAR | SLIDER_MIN | SLIDER_PRECISION, 0.f, 10.f, 0.1f);
			CVar(UpVelocity, "Up velocity", 200.f, NOSAVE | DEBUGVAR | SLIDER_PRECISION, 0.f, 1000.f, 50.f);
			CVar(AngularVelocityX, "Angular velocity X", 600.f, NOSAVE | DEBUGVAR | SLIDER_PRECISION, -1000.f, 1000.f, 50.f);
			CVar(AngularVelocityY, "Angular velocity Y", -1200.f, NOSAVE | DEBUGVAR | SLIDER_PRECISION, -1000.f, 1000.f, 50.f);
			CVar(AngularVelocityZ, "Angular velocity Z", 0.f, NOSAVE | DEBUGVAR | SLIDER_PRECISION, -1000.f, 1000.f, 50.f);
			CVar(Drag, "Drag", 1.f, NOSAVE | DEBUGVAR | SLIDER_PRECISION, 0.f, 2.f, 0.1f);
			CVar(DragX, "Drag X", 0.003902f, NOSAVE | DEBUGVAR | SLIDER_PRECISION, 0.f, 0.1f, 0.01f, "%.15g");
			CVar(DragY, "Drag Y", 0.009962f, NOSAVE | DEBUGVAR | SLIDER_PRECISION, 0.f, 0.1f, 0.01f, "%.15g");
			CVar(DragZ, "Drag Z", 0.009962f, NOSAVE | DEBUGVAR | SLIDER_PRECISION, 0.f, 0.1f, 0.01f, "%.15g");
			CVar(AngularDragX, "Angular drag X", 0.003618f, NOSAVE | DEBUGVAR | SLIDER_PRECISION, 0.f, 0.1f, 0.01f, "%.15g");
			CVar(AngularDragY, "Angular drag Y", 0.001514f, NOSAVE | DEBUGVAR | SLIDER_PRECISION, 0.f, 0.1f, 0.01f, "%.15g");
			CVar(AngularDragZ, "Angular drag Z", 0.001514f, NOSAVE | DEBUGVAR | SLIDER_PRECISION, 0.f, 0.1f, 0.01f, "%.15g");
			CVar(MaxVelocity, "Max velocity", 2000.f, NOSAVE | DEBUGVAR | SLIDER_MIN | SLIDER_PRECISION, 0.f, 4000.f, 50.f);
			CVar(MaxAngularVelocity, "Max angular velocity", 3600.f, NOSAVE | DEBUGVAR | SLIDER_MIN | SLIDER_PRECISION, 0.f, 7200.f, 50.f);
		SUBNAMESPACE_END(ProjectileTrajectory);
	NAMESPACE_END(Visuals);

	NAMESPACE_BEGIN(Competitive)
		SUBNAMESPACE_BEGIN(Features, Competitive)
			CVar(SplashRadius, "Splash radius overlay", false, VISUAL);
			CVar(CraterCheck, "Crater check overlay", false, VISUAL);
		SUBNAMESPACE_END(Features);

		SUBNAMESPACE_BEGIN(SplashRadius, Splash radius)
			CVar(ShowOnlyVisible, "Only show visible projectiles", false, VISUAL);
			CVar(ShowStickybombs, "Show stickybombs", true, VISUAL);
			CVar(ShowPipebombs, "Show pipebombs", true, VISUAL);
			CVar(ShowRockets, "Show rockets", true, VISUAL);
			CVar(EnemyOnly, "Enemy projectiles only", false, VISUAL);
			CVar(MergeOverlapping, "Merge overlapping circles", true, VISUAL);
			CVar(Segments, "Circle segments", 64, VISUAL | SLIDER_MIN, 4, 256);
			CVar(UseLOD, "Use distance-based LOD", true, VISUAL);
			CVar(TeamColors, "Use team colors", true, VISUAL);
			CVar(ShowFill, "Draw filled area", true, VISUAL);
			CVar(ShowEdge, "Draw edge", true, VISUAL);
			CVar(EdgeWidth, "Edge width", 1, VISUAL | SLIDER_MIN, 1, 16);
			CVar(FillColor, "Splash fill color", Color_t(255, 255, 255, 40), VISUAL);
			CVar(EdgeColor, "Splash edge color", Color_t(255, 255, 255, 200), VISUAL);
		SUBNAMESPACE_END(SplashRadius);

		SUBNAMESPACE_BEGIN(CraterCheck, Crater check)
			CVar(OnlyShowLethal, "Only show lethal falls", true, VISUAL);
			CVar(Radius, "Crater radius", 120.f, VISUAL | SLIDER_MIN | SLIDER_PRECISION, 32.f, 512.f, 4.f);
			CVar(Segments, "Crater segments", 32, VISUAL | SLIDER_MIN, 4, 128);
			CVar(ShowFill, "Draw filled area", true, VISUAL);
			CVar(ShowEdge, "Draw edge", true, VISUAL);
			CVar(EdgeWidth, "Edge width", 2, VISUAL | SLIDER_MIN, 1, 16);
			CVar(LethalFillColor, "Lethal fill color", Color_t(255, 80, 80, 60), VISUAL);
			CVar(LethalEdgeColor, "Lethal edge color", Color_t(255, 80, 80, 220), VISUAL);
			CVar(SafeFillColor, "Safe fill color", Color_t(120, 220, 120, 40), VISUAL);
			CVar(SafeEdgeColor, "Safe edge color", Color_t(120, 220, 120, 200), VISUAL);
		SUBNAMESPACE_END(CraterCheck);
	NAMESPACE_END(Competitive);

	NAMESPACE_BEGIN(Misc)
		SUBNAMESPACE_BEGIN(Movement)
			CVarEnum(AutoStrafe, "Auto strafe", 0, NONE, nullptr,
				VA_LIST("Off", "Legit", "Directional"),
				Off, Legit, Directional);
			CVar(AutoStrafeTurnScale, "Auto strafe turn scale", 0.5f, SLIDER_CLAMP | SLIDER_PRECISION, 0.f, 1.f, 0.1f);
			CVar(AutoStrafeMaxDelta, "Auto strafe max delta", 180.f, SLIDER_CLAMP | SLIDER_PRECISION, 0.f, 180.f, 5.f);
			CVar(Bunnyhop, "Bunnyhop", false);
			CVar(EdgeJump, "Edge jump", false);
			CVar(AutoJumpbug, "Auto jumpbug", false);
			CVar(NoPush, "No push", false);
			
			// Advanced movement features
			CVar(EdgeBug, "Edge bug assist", false);
			CVar(EdgeBugNotify, "Edge bug notification", true);
			CVar(EdgeBugSound, "Edge bug sound", true);
			CVar(PixelSurf, "Pixel surf", false);
			CVar(PixelSurfSensitivity, "Pixel surf sensitivity", 1.f, SLIDER_CLAMP | SLIDER_PRECISION, 0.1f, 2.f, 0.1f);
			CVar(NullMovement, "Null movement", false); // Anti-strafe overlap
			CVar(AutoAlign, "Auto align", false); // Align to surface
			CVar(SlideWalk, "Slide walk", false); // Crouch slide momentum
			CVar(CrouchBoost, "Crouch boost", false); // Extra speed from crouch
			
		CVar(AutoRocketJump, "Auto rocket jump", false);
		CVar(AutoCTap, "Auto ctap", false);
		CVar(AllowCtapInAir, "Allow ctap in air", false);
		CVar(CtapInAirDistance, "Ctap in air distance", 25.f, SLIDER_CLAMP | SLIDER_PRECISION, 10.f, 100.f, 5.f);
			CVar(FastStop, "Fast stop", false);
			CVar(FastAccelerate, "Fast accelerate", false);
			CVar(DuckSpeed, "Duck speed", false);
			CVar(MovementLock, "Movement lock", false);
			CVar(BreakJump, "Break jump", false);
			CVar(ShieldTurnRate, "Shield turn rate", false);

			SUBNAMESPACE_BEGIN(NavEngine)
				CVar(Enabled, VA_LIST("Enabled", "Nav engine"), false);
				CVar(PathInSetup, "Path in setup", false);
				CVarEnum(LookAtPath, "Look at path", 0, NONE, nullptr,
					VA_LIST("Off", "Plain", "Silent"),
					Off, Plain, Silent);
				CVarEnum(Draw, "Draw", 0b011, VISUAL | DROPDOWN_MULTI, nullptr,
					VA_LIST("Path", "Areas", "Blacklist"),
					Path = 1 << 0, Areas = 1 << 1, Blacklist = 1 << 2);
				// Advanced nav debug / tuning options (kept NOSAVE like in v2)
				CVar(SafePathing, "Safe pathing", false, NOSAVE | DEBUGVAR);
				CVar(StickyIgnoreTime, "Sticky ignore time", 15, NOSAVE | DEBUGVAR | SLIDER_MIN, 15, 100, 5, "%is");
				CVar(StuckDetectTime, "Stuck detect time", 2, NOSAVE | DEBUGVAR | SLIDER_MIN, 2, 26, 2, "%is");
				CVar(StuckBlacklistTime, "Stuck blacklist time", 120, NOSAVE | DEBUGVAR | SLIDER_MIN, 20, 600, 20, "%is");
				CVar(StuckExpireTime, "Stuck expire time", 5, NOSAVE | DEBUGVAR | SLIDER_MIN, 5, 100, 5, "%is");
				CVar(StuckTime, "Stuck time", 0.2f, NOSAVE | DEBUGVAR | SLIDER_MIN, 0.25f, 0.9f, 0.05f, "%gs");
				CVar(VischeckEnabled, "Vischeck enabled", false, NOSAVE | DEBUGVAR);
				CVar(VischeckTime, "Vischeck time", 2.f, NOSAVE | DEBUGVAR | SLIDER_MIN, 0.005f, 3.f, 0.005f, "%gs");
				CVar(VischeckCacheTime, "Vischeck cache time", 240, NOSAVE | DEBUGVAR | SLIDER_MIN, 10, 500, 10, "%is");
			SUBNAMESPACE_END(NavEngine);

			SUBNAMESPACE_BEGIN(BotUtils)
				CVar(LookAtPathSpeed, "Look at path speed", 25, SLIDER_CLAMP, 0, 120);
				CVarEnum(WeaponSlot, "Force weapon", 0, NONE, nullptr,
					VA_LIST("Off", "Best", "Primary", "Secondary", "Melee", "PDA"),
					Off, Best, Primary, Secondary, Melee, PDA);
				CVarEnum(AutoScope, "Auto scope", 0, NONE, nullptr,
					VA_LIST("Off", "Simple", "MoveSim"),
					Off, Simple, MoveSim);
				CVar(AutoScopeCancelTime, "Auto scope cancel time", 3, SLIDER_MIN, 1, 5, 1, "%is");
				CVar(AutoScopeUseCachedResults, "Auto scope use cached results", true, NOSAVE | DEBUGVAR);
			SUBNAMESPACE_END(BotUtils);

			SUBNAMESPACE_BEGIN(NavBot)
				CVar(Enabled, VA_LIST("Enabled", "Navbot enabled"), false);
				CVarEnum(Blacklist, "Blacklist", 0b0101111, DROPDOWN_MULTI, "None",
					VA_LIST("Normal threats", "Dormant threats", "##Divider", "Players", "Stickies", "Projectiles", "Sentries"),
					NormalThreats = 1 << 0, DormantThreats = 1 << 1, Players = 1 << 2, Stickies = 1 << 3, Projectiles = 1 << 4, Sentries = 1 << 5);
				CVar(BlacklistDelay, "Blacklist normal scan delay", 0.5f, SLIDER_MIN, 0.1f, 1.f, 0.1f, "%gs");
				CVar(BlacklistDormantDelay, "Blacklist dormant scan delay", 1.f, SLIDER_MIN, 0.5f, 5.f, 0.5f, "%gs");
				CVar(BlacklistSlightDangerLimit, "Blacklist slight danger limit", 2, SLIDER_MIN, 1, 10);
				CVarEnum(RechargeDT, "Recharge DT", 0, NONE, nullptr,
					VA_LIST("Off", "On", "If not fakelagging"),
					Off, Always, WaitForFL);
				CVar(RechargeDTDelay, "Recharge DT delay", 5, SLIDER_MIN, 0, 10, 1, "%is");
				CVarEnum(Preferences, "Preferences", 0b0, DROPDOWN_MULTI, nullptr,
					VA_LIST("Get health", "Get ammo", "Reload weapons", "Stalk enemies", "Defend objectives", "Capture objectives", "Help capture objectives", "Escape danger", "Safe capping", "Target sentries", "Auto engie", "##Divider", "Target sentries low range", "Help capture objective friend only", "Dont escape danger with intel", "Group with others"),
					SearchHealth = 1 << 0, SearchAmmo = 1 << 1, ReloadWeapons = 1 << 2, StalkEnemies = 1 << 3, DefendObjectives = 1 << 4, CaptureObjectives = 1 << 5, HelpCaptureObjectives = 1 << 6, EscapeDanger = 1 << 7, SafeCapping = 1 << 8, TargetSentries = 1 << 9, AutoEngie = 1 << 10, TargetSentriesLowRange = 1 << 11, HelpFriendlyCaptureObjectives = 1 << 12, DontEscapeDangerIntel = 1 << 13, GroupWithOthers = 1 << 14);
				CVar(MeleeTargetRange, "Melee target range", 600, NONE, 150, 4000, 50);
				CVar(StickyDangerRange, "Sticky danger range", 600, NOSAVE | DEBUGVAR, 50, 1500, 50);
				CVar(ProjectileDangerRange, "Projectile danger range", 600, NOSAVE | DEBUGVAR, 50, 1500, 50);
			SUBNAMESPACE_END(NavBot);

			SUBNAMESPACE_BEGIN(FollowBot)
				CVar(Enabled, VA_LIST("Enabled", "Followbot enabled"), false);
				CVarEnum(UseNav, "Use nav mesh on", 0, NONE, nullptr,
					VA_LIST("Off", "Normal", "Normal + Dormant"),
					Off, Normal, Dormant);
				CVarEnum(Targets, "Targets", 0b01, DROPDOWN_MULTI, nullptr,
					VA_LIST("Teammates", "Enemies"),
					Teammates = 1 << 0, Enemies = 1 << 1);
				CVarEnum(LookAtPath, "Look at path", 0, NONE, nullptr,
					VA_LIST("Off", "Plain", "Silent"),
					Off, Plain, Silent);
				CVarEnum(LookAtPathMode, "Look at path mode", 0, NONE, nullptr,
					VA_LIST("Path", "Copy target", "Copy target immediate"),
					Path, Copy, CopyImmediate);
				CVar(LookAtPathNoSnap, "Avoid view snap", false);
				CVar(DrawPath, "Draw path nodes", false);
				CVar(MinPriority, "Min follow priority", 0, SLIDER_CLAMP, 0, 10);
				CVar(MaxNodes, "Max path nodes", 300, SLIDER_CLAMP, 50, 500);
				CVar(ActivationDistance, "Activation distance", 300, SLIDER_CLAMP, 10, 1200);
				CVar(FollowDistance, "Follow distance", 60, SLIDER_CLAMP, 10, 150);
				CVar(AbandonDistance, "Abandon distance", 1500, SLIDER_CLAMP, 250, 1500);
				CVar(NavAbandonDistance, "Nav abandon distance", 1500, SLIDER_CLAMP, 2000, 8000);
			SUBNAMESPACE_END(FollowBot);

			CVar(TimingOffset, "Timing offset", 0, NOSAVE | DEBUGVAR, 0, 3);
			CVar(ChokeCount, "Choke count", 1, NOSAVE | DEBUGVAR, 0, 3);
			CVar(ApplyAbove, "Apply timing offset above", 0, NOSAVE | DEBUGVAR, 0, 8);
		SUBNAMESPACE_END(Movement);

		SUBNAMESPACE_BEGIN(Automation)
			CVarEnum(AntiBackstab, "Anti-backstab", 0, NONE, nullptr,
				VA_LIST("Off", "Yaw", "Pitch", "Fake"),
				Off, Yaw, Pitch, Fake);
			CVar(AntiAFK, "Anti-AFK", false);
			CVar(AntiAutobalance, "Anti-autobalance", false);
			CVar(TauntControl, "Taunt control", false);
			CVar(KartControl, "Kart control", false);
			CVar(AutoF2Ignored, "Auto F2 ignored", false);
			CVar(AutoF2IgnoreFriends, "Auto F2 ignore friends", true);
			CVar(AutoF1Priority, "Auto F1 priority", false);
			CVar(AcceptItemDrops, "Auto accept item drops", false);
			CVar(DisguiseAfterBackstab, "Disguise after backstab", false);
			CVar(AutoDisguiseIfUndisguised, "Auto disguise", false);
			CVar(AutoReport, "Auto report players", false);
			CVarEnum(DisguiseClass, "Disguise class", 0, NONE, nullptr,
				VA_LIST("Scout", "Soldier", "Pyro", "Demoman", "Heavy", "Engineer", "Medic", "Sniper", "Spy"),
				Scout, Soldier, Pyro, Demoman, Heavy, Engineer, Medic, Sniper, Spy);
			// Auto duel handling
			CVarEnum(AutoDuel, "Auto duel", 0, NONE, nullptr,
				VA_LIST("Off", "Accept", "Decline"),
				Off, Accept, Decline);
			CVar(AutoDuelOnlyFriends, "Auto duel only friends", false);
			CVar(AutoDuelOnlyPriority, "Auto duel only priority", false);
			
			// Auto taunt after kill
			CVar(AutoTaunt, "Auto taunt after kill", false);
			CVar(AutoTauntDelay, "Auto taunt delay", 0.3f, SLIDER_CLAMP | SLIDER_PRECISION, 0.f, 2.f, 0.1f, "%0.1fs");
			CVar(AutoTauntOnlyBackstab, "Auto taunt only backstab", false);
			CVar(AutoTauntOnlyHeadshot, "Auto taunt only headshot", false);

			SUBNAMESPACE_BEGIN(ChatSpam)
				CVar(Enable, "Chat spam", false);
			CVar(Interval, "Interval", 3.0f, SLIDER_CLAMP | SLIDER_PRECISION, 0.5f, 10.0f, 0.5f, "%0.1fs");
			CVar(TeamChat, "Team chat", false);
			CVar(Randomize, "Randomize", false);
			SUBNAMESPACE_END(ChatSpam);
			
			// Voice command spam
			SUBNAMESPACE_BEGIN(VoiceSpam)
				CVar(Enable, "Voice spam", false);
				CVar(Interval, "Voice interval", 1.5f, SLIDER_CLAMP | SLIDER_PRECISION, 0.3f, 5.0f, 0.1f, "%0.1fs");
				CVar(Randomize, "Randomize voice", true);
				CVarEnum(VoiceCommand, "Voice command", 0, NONE, nullptr,
					VA_LIST("MEDIC!", "Thanks", "Go! Go! Go!", "Move Up", "Yes", "No", "Incoming", "Spy!", "Sentry Ahead", "Help!", "Battle Cry", "Cheers", "Jeers", "Nice Shot", "Good Job"),
					Medic, Thanks, Go, MoveUp, Yes, No, Incoming, Spy, Sentry, Help, BattleCry, Cheers, Jeers, NiceShot, GoodJob);
			SUBNAMESPACE_END(VoiceSpam);
		SUBNAMESPACE_END(Automation);

		SUBNAMESPACE_BEGIN(Exploits)
			CVar(PureBypass, "Pure bypass", false);
			CVar(CheatsBypass, "Cheats bypass", false);
			CVar(EquipRegionUnlock, "Equip region unlock", false);
			CVar(BackpackExpander, "Backpack expander", false);
			CVar(NoisemakerSpam, "Noisemaker spam", false);
			CVar(PingReducer, "Ping reducer", false);
			CVar(BreakShootSound, "Break shoot sound", false);
			CVar(PingTarget, "cl_cmdrate", 1, SLIDER_CLAMP, 1, 66);
		SUBNAMESPACE_END(Exploits);

		SUBNAMESPACE_BEGIN(Game)
			CVar(AntiCheatCompatibility, "Anti-cheat compatibility", false);
			CVar(F2PChatBypass, "F2P chat bypass", false);
			CVar(NetworkFix, "Network fix", false);
			CVar(SetupBonesOptimization, "Bones optimization", false);
			CVar(GetScammed, "Insecure Bypass", false);
			CVar(AntiCheatCritHack, "Anti-cheat crit hack", false, NOSAVE | DEBUGVAR);
		SUBNAMESPACE_END(Game);

		SUBNAMESPACE_BEGIN(Queueing)
			CVarEnum(ForceRegions, "Force regions", 0b0, DROPDOWN_MULTI, nullptr, // i'm not sure all of these are actually used for tf2 servers
				VA_LIST("Atlanta", "Chicago", "Texas", "Los Angeles", "Moses Lake", "New York", "Seattle", "Virginia", "##Divider", "Amsterdam", "Frankfurt", "Helsinki", "London", "Madrid", "Paris", "Stockholm", "Vienna", "Warsaw", "##Divider", "Buenos Aires", "Lima", "Santiago", "Sao Paulo", "##Divider", "Bombay", "Chennai", "Dubai", "Hong Kong", "Madras", "Mumbai", "Seoul", "Singapore", "Tokyo", "Sydney", "##Divider", "Johannesburg"),
				// North America
				DC_ATL = 1 << 0, // Atlanta
				DC_ORD = 1 << 1, // Chicago
				DC_DFW = 1 << 2, // Texas
				DC_LAX = 1 << 3, // Los Angeles
				DC_EAT = 1 << 4, // Moses Lake
				DC_JFK = 1 << 5, // New York
				DC_SEA = 1 << 6, // Seattle
				DC_IAD = 1 << 7, // Virginia
				// Europe
				DC_AMS = 1 << 8, // Amsterdam
				DC_FRA = 1 << 9, // Frankfurt
				DC_HEL = 1 << 10, // Helsinki
				DC_LHR = 1 << 11, // London
				DC_MAD = 1 << 12, // Madrid
				DC_PAR = 1 << 13, // Paris
				DC_STO = 1 << 14, /*& DC_STO2*/ // Stockholm
				DC_VIE = 1 << 15, // Vienna
				DC_WAW = 1 << 16, // Warsaw
				// South America
				DC_EZE = 1 << 17, // Buenos Aires
				DC_LIM = 1 << 18, // Lima
				DC_SCL = 1 << 19, // Santiago
				DC_GRU = 1 << 20, // Sao Paulo
				// Asia
				DC_BOM2 = 1 << 21, // Bombay
				DC_MAA = 1 << 22, // Chennai
				DC_DXB = 1 << 23, // Dubai
				DC_HKG = 1 << 24, // Hong Kong
				DC_MAA2 = 1 << 25, // Madras
				DC_BOM = 1 << 26, // Mumbai
				DC_SEO = 1 << 27, // Seoul
				DC_SGP = 1 << 28, // Singapore
				DC_TYO = 1 << 29, // Tokyo
				// Australia
				DC_SYD = 1 << 30, // Sydney
				// Africa
				DC_JNB = 1 << 31, // Johannesburg

				// Compatibility aliases matching Amalgam-master style names
				ATL = DC_ATL,
				ORD = DC_ORD,
				DFW = DC_DFW,
				LAX = DC_LAX,
				EAT = DC_EAT,
				JFK = DC_JFK,
				SEA = DC_SEA,
				IAD = DC_IAD,
				AMS = DC_AMS,
				FRA = DC_FRA,
				FSN = DC_FRA,
				HEL = DC_HEL,
				LHR = DC_LHR,
				MAD = DC_MAD,
				PAR = DC_PAR,
				STO = DC_STO,
				VIE = DC_VIE,
				WAW = DC_WAW,
				EZE = DC_EZE,
				LIM = DC_LIM,
				SCL = DC_SCL,
				GRU = DC_GRU,
				BOM2 = DC_BOM2,
				MAA = DC_MAA,
				DXB = DC_DXB,
				HKG = DC_HKG,
				MAA2 = DC_MAA2,
				BOM = DC_BOM,
				SEO = DC_SEO,
				SGP = DC_SGP,
				TYO = DC_TYO,
				SYD = DC_SYD,
				JNB = DC_JNB
			);
			CVar(FreezeQueue, "Freeze queue", false);
			CVar(AutoCasualQueue, "Auto casual queue", false);
		SUBNAMESPACE_END(Queueing);

		SUBNAMESPACE_BEGIN(MannVsMachine, Mann vs. Machine)
			CVar(InstantRespawn, "Instant respawn", false);
			CVar(InstantRevive, "Instant revive", false);
			CVar(AllowInspect, "Allow inspect", false);
			CVar(BuyBot, "Buy Bot", false);
			CVar(MaxCash, "Turn off BuyBot at cash", 15000, SLIDER_CLAMP | SLIDER_MIN, 0, 100000, 1000, "%i");
		SUBNAMESPACE_END(MannVsMachine);

		// SkinBox – global cosmetics changer (tied to config via CVars)
		SUBNAMESPACE_BEGIN(SkinBox)
			CVar(Enabled, "Skin box", false);
			// Per-slot item definition indices (applied to current class)
			CVar(PrimaryDefIndex,   "Primary defindex",   0, NONE, 0, 50000);
			CVar(SecondaryDefIndex, "Secondary defindex", 0, NONE, 0, 50000);
			CVar(MeleeDefIndex,     "Melee defindex",     0, NONE, 0, 50000);
			// Shared attributes used for all overridden weapons
			CVar(Quality, "Item quality", 6, NONE, 0, 11);
			CVar(Australium, "Australium", false);
			CVar(Festive, "Festive", false);
			CVar(StatClock, "Stat clock", false);
			CVar(PaintTint, "Paint tint (rgb_tints)", 0, NONE, 0, 20000000);
			// Properly named killstreak tier / sheen / effect enums
			CVarEnum(KillstreakTier, "Killstreak tier", 0, NONE, nullptr,
				VA_LIST("None", "Killstreak", "Specialized Killstreak", "Professional Killstreak"),
				None, Killstreak, Specialized, Professional);
			CVarEnum(Sheen, "Sheen", 0, NONE, "None",
				VA_LIST("Team Shine", "Deadly Daffodil", "Manndarin", "Mean Green", "Agonizing Emerald", "Villainous Violet", "Hot Rod"),
				TeamShine, DeadlyDaffodil, Manndarin, MeanGreen, AgonizingEmerald, VillainousViolet, HotRod);
			CVarEnum(KillstreakEffect, "Killstreak effect", 0, NONE, "None",
				VA_LIST("Fire Horns", "Cerebral Discharge", "Flames", "Hypno-Beam", "Singularity", "Tornado", "Hot", "Isotope", "Cool", "Energy Orb"),
				FireHorns, CerebralDischarge, Flames, HypnoBeam, Singularity, Tornado, Hot, Isotope, Cool, EnergyOrb);
		SUBNAMESPACE_END(SkinBox);

		// Kill Say - chat message on kill
		SUBNAMESPACE_BEGIN(KillSay, Kill Say)
			CVar(Enabled, "Kill say", false);
			CVarEnum(Preset, "Preset", 0, NONE, nullptr,
				VA_LIST("Custom", "Friendly", "Competitive", "Toxic", "Funny", "Meme", "File"),
				Custom, Friendly, Competitive, Toxic, Funny, Meme, File);
			CVar(Message, "Kill say message", std::string("Nice shot on {victim}!"), NOBIND);
			CVar(HeadshotMessage, "Headshot message", std::string("Headshot {victim}!"), NOBIND);
			CVar(DominationMessage, "Domination message", std::string("Dominated {victim}!"), NOBIND);
			CVar(RevengeMessage, "Revenge message", std::string("Revenge on {victim}!"), NOBIND);
			CVar(OnHeadshot, "Say on headshot", false);
			CVar(OnDomination, "Say on domination", false);
			CVar(OnRevenge, "Say on revenge", false);
			CVar(TeamChat, "Use team chat", false);
			CVar(Delay, "Message delay", 0.5f, SLIDER_CLAMP | SLIDER_PRECISION, 0.f, 3.f, 0.1f, "%.1fs");
			CVar(RandomMessages, "Random messages", false);
			// File-based messages (up to 25 entries from killsay.txt)
			CVar(UseFileMessages, "Use file messages", false);
			CVar(FilePath, "File path", std::string("killsay.txt"), NOBIND);
			// Random message lists for variety (legacy - use file for more)
			CVar(RandomList1, "Random msg 1", std::string("gg {victim}"), NOBIND);
			CVar(RandomList2, "Random msg 2", std::string("nice try {victim}"), NOBIND);
			CVar(RandomList3, "Random msg 3", std::string("ez {victim}"), NOBIND);
			CVar(RandomList4, "Random msg 4", std::string("get good {victim}"), NOBIND);
			CVar(RandomList5, "Random msg 5", std::string("{kills} kills btw"), NOBIND);
			CVar(IncludeKillCount, "Include kill count", false);
			CVar(IncludeKDR, "Include KDR", false);
			CVar(AnnounceStreak, "Announce kill streak", false);
			CVar(StreakThreshold, "Streak threshold", 5, SLIDER_CLAMP, 3, 20);
		SUBNAMESPACE_END(KillSay);

		// Chat features
		SUBNAMESPACE_BEGIN(Chat)
			CVar(ChatSpam, "Chat spam", false);
			CVar(ChatSpamMessage, "Spam message", std::string(""), NOBIND);
			CVar(ChatSpamDelay, "Spam delay", 1.f, SLIDER_MIN | SLIDER_PRECISION, 0.5f, 10.f, 0.5f, "%.1fs");
			CVar(ChatSpamTeam, "Spam team chat", false);
			CVar(AutoCallout, "Auto callout", false);
			CVar(CalloutDelay, "Callout delay", 3.f, SLIDER_MIN | SLIDER_PRECISION, 1.f, 10.f, 0.5f, "%.1fs");
		SUBNAMESPACE_END(Chat);

		// Clantag changer
		SUBNAMESPACE_BEGIN(ClanTag, Clan Tag)
			CVar(Enabled, "Clantag changer", false);
			CVarEnum(Mode, "Clantag mode", 0, NONE, nullptr,
				VA_LIST("Static", "Animated", "Typewriter", "Scroll", "Bounce", "Clock", "Custom scroll"),
				Static, Animated, Typewriter, Scroll, Bounce, Clock, CustomScroll);
			CVar(Text, "Clantag text", std::string("Sentra"), NOBIND);
			CVar(AnimatedText, "Animated text", std::string("Sentra | "), NOBIND);
			CVar(Speed, "Animation speed", 0.3f, SLIDER_CLAMP | SLIDER_PRECISION, 0.1f, 2.f, 0.1f, "%.1fs");
			CVar(Prefix, "Clantag prefix", std::string(""), NOBIND);
			CVar(Suffix, "Clantag suffix", std::string(""), NOBIND);
			CVar(ClearOnDisable, "Clear on disable", true);
		SUBNAMESPACE_END(ClanTag);

		SUBNAMESPACE_BEGIN(Sound)
			CVarEnum(Block, VA_LIST("Block", "Sound block"), 0b0000, DROPDOWN_MULTI, nullptr,
				VA_LIST("Footsteps", "Noisemaker", "Frying pan", "Water"),
				Footsteps = 1 << 0, Noisemaker = 1 << 1, FryingPan = 1 << 2, Water = 1 << 3);
			CVar(HitsoundAlways, "Hitsound always", false);
			CVar(RemoveDSP, "Remove DSP", false);
			CVar(GiantWeaponSounds, "Giant weapon sounds", false);
			// Custom hit/kill sounds
			CVar(CustomHitsound, "Custom hitsound", false);
			CVar(CustomKillsound, "Custom killsound", false);
			CVar(HitsoundVolume, "Hitsound volume", 1.f, SLIDER_CLAMP | SLIDER_PRECISION, 0.1f, 1.f, 0.1f);
			CVar(KillsoundVolume, "Killsound volume", 1.f, SLIDER_CLAMP | SLIDER_PRECISION, 0.1f, 1.f, 0.1f);
		SUBNAMESPACE_END(Sound);

		// Quick QoL features
		SUBNAMESPACE_BEGIN(QoL, Quality of Life)
			CVar(AutoScreenshotKill, "Screenshot on kill", false);
			CVar(AutoScreenshotHeadshot, "Screenshot on headshot", false);
			CVar(AutoScreenshotDomination, "Screenshot on domination", false);
			CVar(AutoScreenshotDelay, "Screenshot delay", 0.5f, SLIDER_MIN | SLIDER_PRECISION, 0.f, 3.f, 0.1f, "%.1fs");
			CVar(NameStealer, "Name stealer", false);
			CVar(NameStealerDelay, "Name steal delay", 5.f, SLIDER_MIN | SLIDER_PRECISION, 1.f, 30.f, 1.f, "%.0fs");
			CVar(AutoReloadCancel, "Auto reload cancel", false);
			CVar(ShowPing, "Show ping in watermark", true, VISUAL);
			CVar(ShowTickrate, "Show tickrate", true, VISUAL);
			CVar(AutoJoinTeam, "Auto join team", false);
			CVarEnum(AutoJoinTeamSide, "Preferred team", 0, NONE, nullptr,
				VA_LIST("Auto", "RED", "BLU"),
				Auto, RED, BLU);
		SUBNAMESPACE_END(QoL);
	NAMESPACE_END(Misc);

	NAMESPACE_BEGIN(Logging)
		CVarEnum(Logs, "Logs", 0b0000011, DROPDOWN_MULTI, "Off",
			VA_LIST("Vote start", "Vote cast", "Class changes", "Damage", "Cheat detection", "Tags", "Aliases", "Resolver"),
			VoteStart = 1 << 0, VoteCast = 1 << 1, ClassChanges = 1 << 2, Damage = 1 << 3, CheatDetection = 1 << 4, Tags = 1 << 5, Aliases = 1 << 6, Resolver = 1 << 7);
		Enum(LogTo, Toasts = 1 << 0, Chat = 1 << 1, Party = 1 << 2, Console = 1 << 3, Menu = 1 << 4, Debug = 1 << 5);
		CVarEnum(NotificationPosition, "Notification position", 0, VISUAL, nullptr,
			VA_LIST("Top left", "Top right", "Bottom left", "Bottom right"),
			TopLeft, TopRight, BottomLeft, BottomRight);
		CVar(Lifetime, "Notification time", 5.f, VISUAL, 0.5f, 5.f, 0.5f);

		SUBNAMESPACE_BEGIN(VoteStart, Logging)
			CVarValues(LogTo, VA_LIST("Log to", "Vote start log to"), 0b000001, DROPDOWN_MULTI, nullptr,
				"Toasts", "Chat", "Party", "Console", "Menu", "Debug");
		SUBNAMESPACE_END(VoteStart);

		SUBNAMESPACE_BEGIN(VoteCast, Logging)
			CVarValues(LogTo, VA_LIST("Log to", "Vote cast log to"), 0b000001, DROPDOWN_MULTI, nullptr,
				"Toasts", "Chat", "Party", "Console", "Menu", "Debug");
		SUBNAMESPACE_END(VoteCast);

		SUBNAMESPACE_BEGIN(ClassChange, Logging)
			CVarValues(LogTo, VA_LIST("Log to", "Class change log to"), 0b000001, DROPDOWN_MULTI, nullptr,
				"Toasts", "Chat", "Party", "Console", "Menu", "Debug");
		SUBNAMESPACE_END(ClassChange);

		SUBNAMESPACE_BEGIN(Damage, Logging)
			CVarValues(LogTo, VA_LIST("Log to", "Damage log to"), 0b000001, DROPDOWN_MULTI, nullptr,
				"Toasts", "Chat", "Party", "Console", "Menu", "Debug");
		SUBNAMESPACE_END(Damage);

		SUBNAMESPACE_BEGIN(CheatDetection, Logging)
			CVarValues(LogTo, VA_LIST("Log to", "Cheat detection log to"), 0b000001, DROPDOWN_MULTI, nullptr,
				"Toasts", "Chat", "Party", "Console", "Menu", "Debug");
		SUBNAMESPACE_END(CheatDetection);

		SUBNAMESPACE_BEGIN(Tags, Logging)
			CVarValues(LogTo, VA_LIST("Log to", "Tags log to"), 0b000001, DROPDOWN_MULTI, nullptr,
				"Toasts", "Chat", "Party", "Console", "Menu", "Debug");
		SUBNAMESPACE_END(Tags);

		SUBNAMESPACE_BEGIN(Aliases, Logging)
			CVarValues(LogTo, VA_LIST("Log to", "Aliases log to"), 0b000001, DROPDOWN_MULTI, nullptr,
				"Toasts", "Chat", "Party", "Console", "Menu", "Debug");
		SUBNAMESPACE_END(Aliases);

		SUBNAMESPACE_BEGIN(Resolver, Logging)
			CVarValues(LogTo, VA_LIST("Log to", "Resolver log to"), 0b000001, DROPDOWN_MULTI, nullptr,
				"Toasts", "Chat", "Party", "Console", "Menu", "Debug");
		SUBNAMESPACE_END(Resolver);
	NAMESPACE_END(Logging);

	NAMESPACE_BEGIN(Debug)
		CVar(Info, "Debug info", false, NOSAVE);
		CVar(Logging, "Debug logging", false, NOSAVE);
		CVar(Options, "Debug options", false, NOSAVE);
		CVar(DrawHitboxes, "Show hitboxes", false, NOSAVE);
		CVar(AntiAimLines, "Antiaim lines", false);
		CVar(CrashLogging, "Crash logging", true);
		CVar(AutoLoad, "Auto load debug options", false);
		CVar(ProjectileSplashDebug, "Projectile splash debug", false, NOSAVE | DEBUGVAR);
		
		// 3D Drawing Debug
		SUBNAMESPACE_BEGIN(Draw3D, 3D Drawing)
			CVar(Enabled, "3D draw debug", false, NOSAVE);
			CVar(ShowCoordinates, "Show coordinates", false, NOSAVE);
			CVar(ShowBones, "Show bone indices", false, NOSAVE);
			CVar(ShowHitboxes, "Show all hitboxes", false, NOSAVE);
			CVar(ShowLagComp, "Show lag compensation", false, NOSAVE);
			CVar(ShowPrediction, "Show prediction", false, NOSAVE);
			CVar(ShowEntities, "Show entity list", false, NOSAVE);
			CVar(PathDebug, "Movement path debug", false, NOSAVE);
			CVar(NetworkDebug, "Network debug", false, NOSAVE);
		SUBNAMESPACE_END(Draw3D);
		
		// Aimbot Debug Visualization
		SUBNAMESPACE_BEGIN(Aimbot, Aimbot Debug)
			CVar(ShowTraces, "Show hitscan traces", false, NOSAVE); // Draw trace lines
			CVar(ShowHitFractions, "Show hit fractions", false, NOSAVE); // Display fraction at hit point
			CVar(ShowProjectileArcs, "Show projectile arcs", false, NOSAVE); // Draw predicted arcs
			CVar(ShowTargetPrediction, "Show target prediction", false, NOSAVE); // Draw predicted positions
			CVar(ShowCollisionPoints, "Show collision points", false, NOSAVE); // Collision debug markers
			CVar(LogTraceResults, "Log trace results", false, NOSAVE); // Console logging
			CVar(ArcSegments, "Arc debug segments", 32, NOSAVE | SLIDER_CLAMP, 8, 64); // Segments for arc visualization
			CVar(TraceDuration, "Trace display duration", 0.5f, NOSAVE | SLIDER_MIN | SLIDER_PRECISION, 0.1f, 3.f, 0.1f, "%.1fs");
		SUBNAMESPACE_END(Aimbot);
#ifdef DEBUG_TRACES
		CVar(VisualizeTraces, "Visualize traces", false, NOSAVE);
		CVar(VisualizeTraceHits, "Visualize trace hits", false, NOSAVE);
#endif
	NAMESPACE_END(Debug);

	// Kill Effects
	NAMESPACE_BEGIN(KillEffects, Kill Effects)
		CVar(Enabled, "Kill effects", false, VISUAL);
		CVarEnum(Type, "Effect type", 0b0001, VISUAL | DROPDOWN_MULTI, nullptr,
			VA_LIST("Skull icon", "Beam to sky", "Ground ring", "Screen flash", "Confetti", "Spiral", "Shockwave", "Text popup"),
			Skull = 1 << 0, Beam = 1 << 1, Ring = 1 << 2, Flash = 1 << 3, Confetti = 1 << 4, Spiral = 1 << 5, Shockwave = 1 << 6, TextPopup = 1 << 7);
		CVar(Color1, "Effect color 1", Color_t(255, 50, 50, 255), VISUAL);
		CVar(Color2, "Effect color 2", Color_t(255, 200, 50, 255), VISUAL);
		CVar(Gradient, "Use gradient", true, VISUAL);
		CVar(Duration, "Effect duration", 2.f, VISUAL | SLIDER_MIN | SLIDER_PRECISION, 0.5f, 10.f, 0.5f, "%.1fs");
		CVar(BeamWidth, "Beam width", 4.f, VISUAL | SLIDER_MIN | SLIDER_PRECISION, 1.f, 16.f, 1.f);
		CVar(RingRadius, "Ring radius", 64.f, VISUAL | SLIDER_MIN | SLIDER_PRECISION, 16.f, 256.f, 8.f);
		CVar(RingExpand, "Ring expand", true, VISUAL);
		CVar(FlashIntensity, "Flash intensity", 100, VISUAL | SLIDER_CLAMP, 10, 255);
		CVar(OnHeadshot, "Extra on headshot", true, VISUAL);
		CVar(HeadshotColor, "Headshot color", Color_t(255, 0, 0, 255), VISUAL);
		CVar(ShowKillCount, "Show kill count", true, VISUAL);
		CVar(KillCountFade, "Kill count fade", 3.f, VISUAL | SLIDER_MIN | SLIDER_PRECISION, 1.f, 10.f, 0.5f, "%.1fs");
		// New effect options
		CVar(SpiralRadius, "Spiral radius", 48.f, VISUAL | SLIDER_MIN | SLIDER_PRECISION, 16.f, 128.f, 8.f);
		CVar(SpiralSpeed, "Spiral speed", 3.f, VISUAL | SLIDER_MIN | SLIDER_PRECISION, 1.f, 10.f, 0.5f);
		CVar(ShockwaveSize, "Shockwave size", 128.f, VISUAL | SLIDER_MIN | SLIDER_PRECISION, 32.f, 256.f, 16.f);
		CVar(PopupText, "Popup text", std::string("ELIMINATED"), VISUAL | NOBIND);
		CVar(RainbowEffects, "Rainbow effects", false, VISUAL);
		CVar(RainbowSpeed, "Rainbow speed", 2.f, VISUAL | SLIDER_MIN | SLIDER_PRECISION, 0.5f, 10.f, 0.5f);
		CVar(ScaleByDamage, "Scale by damage", false, VISUAL);
		CVar(PlaySound, "Play sound", false, VISUAL);
		CVarEnum(SoundType, "Sound type", 0, VISUAL, nullptr,
			VA_LIST("Ding", "Explosion", "Laser", "Custom"),
			Ding, Explosion, Laser, CustomSound);
	NAMESPACE_END(KillEffects);

	// HUD Additions
	NAMESPACE_BEGIN(HUD)
		SUBNAMESPACE_BEGIN(Speedometer)
			CVar(Enabled, "Speedometer", false, VISUAL);
			CVarEnum(Style, "Speedometer style", 0, VISUAL, nullptr,
				VA_LIST("Text only", "Bar", "Graph"),
				Text, Bar, Graph);
			CVar(Position, "Speedometer position", DragBox_t(640, 400), VISUAL | NOBIND);
			CVar(ShowVertical, "Show vertical speed", false, VISUAL);
			CVar(ColorBySpeed, "Color by speed", true, VISUAL);
		SUBNAMESPACE_END(Speedometer);

		SUBNAMESPACE_BEGIN(DamageLog, Damage Log)
			CVar(Enabled, "Damage log", false, VISUAL);
			CVar(Position, "Damage log position", DragBox_t(100, 300), VISUAL | NOBIND);
			CVar(MaxEntries, "Max entries", 10, VISUAL | SLIDER_CLAMP, 3, 20);
			CVar(FadeTime, "Fade time", 5.f, VISUAL | SLIDER_MIN | SLIDER_PRECISION, 1.f, 15.f, 0.5f, "%.1fs");
			CVar(ShowDealt, "Show dealt", true, VISUAL);
			CVar(ShowReceived, "Show received", true, VISUAL);
		SUBNAMESPACE_END(DamageLog);

		SUBNAMESPACE_BEGIN(SessionStats, Session Stats)
			CVar(Enabled, "Session stats", false, VISUAL);
			CVar(Position, "Stats position", DragBox_t(10, 200), VISUAL | NOBIND);
			CVar(ShowKills, "Show kills", true, VISUAL);
			CVar(ShowDeaths, "Show deaths", true, VISUAL);
			CVar(ShowKDR, "Show KDR", true, VISUAL);
			CVar(ShowDamage, "Show total damage", true, VISUAL);
			CVar(ShowHeadshots, "Show headshots", true, VISUAL);
		SUBNAMESPACE_END(SessionStats);

		// Spectator Warning HUD
		SUBNAMESPACE_BEGIN(SpectatorWarning, Spectator Warning)
			CVar(Enabled, "Spectator warning", false, VISUAL);
			CVar(Position, "Warning position", DragBox_t(640, 100), VISUAL | NOBIND);
			CVar(ShowCount, "Show spectator count", true, VISUAL);
			CVar(ShowNames, "Show spectator names", true, VISUAL);
			CVar(FlashWarning, "Flash warning", true, VISUAL);
			CVar(PlaySound, "Play sound", false, VISUAL);
			CVar(WarningColor, "Warning color", Color_t(255, 50, 50, 255), VISUAL);
		SUBNAMESPACE_END(SpectatorWarning);

		// Active Keybinds Display
		SUBNAMESPACE_BEGIN(KeybindDisplay, Keybind Display)
			CVar(Enabled, "Keybind display", false, VISUAL);
			CVar(Position, "Keybind position", DragBox_t(10, 400), VISUAL | NOBIND);
			CVar(ShowInactive, "Show inactive binds", false, VISUAL);
			CVar(ShowKeys, "Show key names", true, VISUAL);
			CVar(Compact, "Compact mode", false, VISUAL);
			CVar(MaxDisplay, "Max displayed", 10, VISUAL | SLIDER_CLAMP, 3, 20);
		SUBNAMESPACE_END(KeybindDisplay);

		// Velocity Graph
		SUBNAMESPACE_BEGIN(VelocityGraph, Velocity Graph)
			CVar(Enabled, "Velocity graph", false, VISUAL);
			CVar(Position, "Graph position", DragBox_t(640, 500), VISUAL | NOBIND);
			CVar(Width, "Graph width", 200, VISUAL | SLIDER_CLAMP, 100, 400);
			CVar(Height, "Graph height", 60, VISUAL | SLIDER_CLAMP, 30, 150);
			CVar(MaxSpeed, "Max speed scale", 500, VISUAL | SLIDER_CLAMP, 300, 2000);
			CVar(ShowPeakSpeed, "Show peak speed", true, VISUAL);
			CVar(ShowAvgSpeed, "Show avg speed", true, VISUAL);
			CVar(GraphColor, "Graph color", Color_t(100, 200, 255, 255), VISUAL);
			CVar(PeakColor, "Peak color", Color_t(255, 200, 50, 255), VISUAL);
		SUBNAMESPACE_END(VelocityGraph);

		// Target Info Panel
		SUBNAMESPACE_BEGIN(TargetInfo, Target Info)
			CVar(Enabled, "Target info panel", false, VISUAL);
			CVar(Position, "Target info position", DragBox_t(640, 550), VISUAL | NOBIND);
			CVar(ShowHealth, "Show health", true, VISUAL);
			CVar(ShowClass, "Show class", true, VISUAL);
			CVar(ShowDistance, "Show distance", true, VISUAL);
			CVar(ShowWeapon, "Show weapon", true, VISUAL);
			CVar(ShowConditions, "Show conditions", true, VISUAL);
			CVar(ShowPriority, "Show priority", true, VISUAL);
		SUBNAMESPACE_END(TargetInfo);

		SUBNAMESPACE_BEGIN(Crosshair, Custom Crosshair)
			CVar(Enabled, "Custom crosshair", false, VISUAL);
			CVarEnum(Style, "Crosshair style", 0, VISUAL, nullptr,
				VA_LIST("Cross", "Circle", "Dot", "T-shape", "Square", "Image"),
				Cross, Circle, Dot, TShape, Square, Image);
			CVar(Size, "Crosshair size", 10, VISUAL | SLIDER_CLAMP, 2, 50);
			CVar(Gap, "Crosshair gap", 4, VISUAL | SLIDER_CLAMP, 0, 20);
			CVar(Thickness, "Crosshair thickness", 2, VISUAL | SLIDER_CLAMP, 1, 10);
			CVar(Color, "Crosshair color", Color_t(0, 255, 0, 255), VISUAL);
			CVar(Outline, "Crosshair outline", true, VISUAL);
			CVar(OutlineColor, "Outline color", Color_t(0, 0, 0, 255), VISUAL);
			CVar(Dynamic, "Dynamic spread", false, VISUAL);
			CVar(DynamicScale, "Dynamic scale", 5.f, VISUAL | SLIDER_MIN | SLIDER_PRECISION, 1.f, 20.f, 0.5f);
			// Custom image crosshair
			CVar(ImagePath, "Image path", std::string(""), VISUAL | NOBIND);
			CVar(ImageScale, "Image scale", 1.f, VISUAL | SLIDER_MIN | SLIDER_PRECISION, 0.25f, 4.f, 0.25f);
			CVar(ImageOpacity, "Image opacity", 255, VISUAL | SLIDER_CLAMP, 50, 255);
			CVar(ImageTint, "Tint image", false, VISUAL);
		SUBNAMESPACE_END(Crosshair);
	NAMESPACE_END(HUD);

	// Visual Enhancements for Glow/ESP/Chams
	NAMESPACE_BEGIN(VisualFX, Visual Effects)
		SUBNAMESPACE_BEGIN(Glow, Glow Effects)
			CVar(RainbowEnabled, "Rainbow glow", false, VISUAL);
			CVar(RainbowSpeed, "Rainbow speed", 1.f, VISUAL | SLIDER_MIN | SLIDER_PRECISION, 0.1f, 5.f, 0.1f);
			CVar(RainbowSaturation, "Rainbow saturation", 1.f, VISUAL | SLIDER_CLAMP | SLIDER_PRECISION, 0.f, 1.f, 0.1f);
			CVar(PulsingEnabled, "Pulsing glow", false, VISUAL);
			CVar(PulsingSpeed, "Pulsing speed", 2.f, VISUAL | SLIDER_MIN | SLIDER_PRECISION, 0.5f, 10.f, 0.5f);
			CVar(PulsingMinAlpha, "Pulsing min alpha", 50, VISUAL | SLIDER_CLAMP, 0, 255);
		SUBNAMESPACE_END(Glow);
		
		SUBNAMESPACE_BEGIN(ESP, ESP Effects)
			CVarEnum(HealthBarStyle, "Health bar style", 0, VISUAL, nullptr,
				VA_LIST("Default", "Segmented", "Chunky", "Smooth gradient"),
				Default, Segmented, Chunky, SmoothGradient);
			CVarEnum(BoxStyle, "Box style", 0, VISUAL, nullptr,
				VA_LIST("Default", "Corners", "Corners filled", "3D Box"),
				DefaultBox, Corners, CornersFilled, Box3D);
			CVar(SkeletonThickness, "Skeleton thickness", 1, VISUAL | SLIDER_CLAMP, 1, 5);
			CVar(SkeletonGlow, "Skeleton glow", false, VISUAL);
		SUBNAMESPACE_END(ESP);
		
		SUBNAMESPACE_BEGIN(Chams, Chams Effects)
			CVar(RainbowEnabled, "Rainbow chams", false, VISUAL);
			CVar(RainbowSpeed, "Chams rainbow speed", 1.f, VISUAL | SLIDER_MIN | SLIDER_PRECISION, 0.1f, 5.f, 0.1f);
			CVar(PulsingEnabled, "Pulsing chams", false, VISUAL);
			CVar(PulsingSpeed, "Chams pulsing speed", 2.f, VISUAL | SLIDER_MIN | SLIDER_PRECISION, 0.5f, 10.f, 0.5f);
			CVar(WireframeOverlay, "Wireframe overlay", false, VISUAL);
		SUBNAMESPACE_END(Chams);
	NAMESPACE_END(VisualFX);

	// TF2 Class-Specific Helpers
	NAMESPACE_BEGIN(ClassHelpers, Class Helpers)
		// Spy Helper Features
		SUBNAMESPACE_BEGIN(Spy, Spy Helper)
			CVar(BackstabCone, "Backstab cone visualizer", false, VISUAL);
			CVar(ConeColor, "Cone color", Color_t(255, 50, 50, 150), VISUAL);
			CVar(ConeRange, "Cone range", 200.f, VISUAL | SLIDER_CLAMP | SLIDER_PRECISION, 100.f, 400.f, 25.f);
			CVar(DecloakRadar, "Decloak sound radar", false, VISUAL);
			CVar(DecloakRadius, "Decloak radar radius", 1000.f, VISUAL | SLIDER_CLAMP, 500.f, 2000.f);
			CVar(DecloakSound, "Play decloak alert", true);
			CVar(ShowDisguiseHP, "Show disguise HP match", false, VISUAL);
			CVar(CloakMeterESP, "Enemy cloak meter", false, VISUAL);
		SUBNAMESPACE_END(Spy);
		
		// Pyro Helper Features
		SUBNAMESPACE_BEGIN(Pyro, Pyro Helper)
			CVar(AirblastTiming, "Airblast timing helper", false, VISUAL);
			CVar(ShowReflectWindow, "Show reflect window", true, VISUAL);
			CVar(ReflectPrediction, "Reflect trajectory preview", false, VISUAL);
			CVar(SpyCheckAssist, "Spy check assist", false);
			CVar(SpyCheckColor, "Suspicious player color", Color_t(255, 150, 0, 255), VISUAL);
			CVar(FlareComboHelper, "Flare combo indicator", false, VISUAL);
		SUBNAMESPACE_END(Pyro);
		
		// Demoman Helper Features
		SUBNAMESPACE_BEGIN(Demo, Demo Helper)
			CVar(StickyTrapWarning, "Sticky trap warning", false, VISUAL);
			CVar(TrapColor, "Trap warning color", Color_t(255, 50, 50, 200), VISUAL);
			CVar(TrapRadius, "Trap detection radius", 150.f, VISUAL | SLIDER_CLAMP | SLIDER_PRECISION, 50.f, 300.f, 10.f);
			CVar(ChargeTrajectory, "Charge trajectory preview", false, VISUAL);
			CVar(TrimpHelper, "Trimp angle helper", false, VISUAL);
			CVar(PipeLeadIndicator, "Pipe lead indicator", false, VISUAL);
			CVar(StickyJumpHelper, "Sticky jump trajectory", false, VISUAL);
		SUBNAMESPACE_END(Demo);
		
		// Soldier Helper Features
		SUBNAMESPACE_BEGIN(Soldier, Soldier Helper)
			CVar(RJTrajectory, "RJ trajectory preview", false, VISUAL);
			CVar(MarketGardenTimer, "Market garden timer", false, VISUAL);
			CVar(MGTimerColor, "MG timer color", Color_t(255, 200, 50, 255), VISUAL);
			CVar(GunboatsDamage, "Gunboats damage calc", false, VISUAL);
			CVar(MantreadIndicator, "Mantread stomp indicator", false, VISUAL);
			CVar(SyncJumpHelper, "Sync jump helper", false, VISUAL);
		SUBNAMESPACE_END(Soldier);
		
		// Medic Helper Features
		SUBNAMESPACE_BEGIN(Medic, Medic Helper)
			CVar(HealPriority, "Heal priority overlay", false, VISUAL);
			CVar(PriorityColor, "Priority color", Color_t(50, 255, 50, 200), VISUAL);
			CVar(UberBuildRate, "Uber build rate display", false, VISUAL);
			CVar(CrossbowHelper, "Crossbow aim helper", false, VISUAL);
			CVar(AutoCallMedic, "Auto call medic", false);
			CVar(CallThreshold, "Call HP threshold", 50, SLIDER_CLAMP, 10, 100);
			CVar(VaccinatorHelper, "Vaccinator resist helper", false, VISUAL);
		SUBNAMESPACE_END(Medic);
		
		// Engineer Helper Features
		SUBNAMESPACE_BEGIN(Engi, Engineer Helper)
			CVar(SentryDangerZone, "Sentry danger zones", false, VISUAL);
			CVar(DangerColor, "Danger zone color", Color_t(255, 50, 50, 100), VISUAL);
			CVar(TeleExitPreview, "Tele exit preview", false, VISUAL);
			CVar(BuildingHealthBars, "Building health bars", false, VISUAL);
			CVar(WranglerAssist, "Wrangler aim assist", false);
			CVar(MetalTracker, "Metal tracking", false, VISUAL);
		SUBNAMESPACE_END(Engi);
		
		// Sniper Helper Features
		SUBNAMESPACE_BEGIN(Sniper, Sniper Helper)
			CVar(ChargeIndicator, "Charge indicator", false, VISUAL);
			CVar(HeadshotLine, "Headshot line", false, VISUAL);
			CVar(NoscopeWarning, "Noscope warning", false, VISUAL);
			CVar(JarateCooldown, "Jarate cooldown display", false, VISUAL);
		SUBNAMESPACE_END(Sniper);
		
		// Heavy Helper Features
		SUBNAMESPACE_BEGIN(Heavy, Heavy Helper)
			CVar(SpinupTimer, "Spinup timer", false, VISUAL);
			CVar(DamageRampDisplay, "Damage ramp display", false, VISUAL);
			CVar(SandvichTracker, "Sandvich cooldown", false, VISUAL);
		SUBNAMESPACE_END(Heavy);
		
		// Scout Helper Features
		SUBNAMESPACE_BEGIN(Scout, Scout Helper)
			CVar(DoubleJumpIndicator, "Double jump indicator", false, VISUAL);
			CVar(MeatShotHelper, "Meatshot range circle", false, VISUAL);
			CVar(MeatShotRange, "Meatshot range", 512.f, VISUAL | SLIDER_CLAMP, 256.f, 1024.f);
			CVar(BallTrajectory, "Sandman ball trajectory", false, VISUAL);
			CVar(CleaveTrajectory, "Cleaver trajectory", false, VISUAL);
		SUBNAMESPACE_END(Scout);
	NAMESPACE_END(ClassHelpers);

	// Game Awareness Indicators
	NAMESPACE_BEGIN(Awareness, Game Awareness)
		CVar(ThreatArrows, "Threat direction arrows", false, VISUAL);
		CVar(ThreatColor, "Threat arrow color", Color_t(255, 50, 50, 200), VISUAL);
		CVar(ThreatDistance, "Threat max distance", 1500.f, VISUAL | SLIDER_CLAMP, 500.f, 3000.f);
		CVar(DamageDirection, "Damage direction indicator", false, VISUAL);
		CVar(DamageDirDuration, "Damage indicator duration", 2.f, VISUAL | SLIDER_CLAMP | SLIDER_PRECISION, 0.5f, 5.f, 0.5f);
		CVar(BuffTracker, "Buff banner tracker", false, VISUAL);
		CVar(UberTracker, "Enemy uber tracker", false, VISUAL);
		CVar(CapTimer, "Cap point timer", false, VISUAL);
		CVar(PayloadDistance, "Payload distance display", false, VISUAL);
		CVar(MvMMoneyESP, "MvM money ESP", false, VISUAL);
		CVar(MoneyColor, "Money color", Color_t(50, 255, 50, 255), VISUAL);
		CVar(AmmoPackESP, "Ammo pack ESP", false, VISUAL);
		CVar(HealthPackESP, "Health pack ESP", false, VISUAL);
	NAMESPACE_END(Awareness);

	// Spectator Enhancements
	NAMESPACE_BEGIN(Spectator, Spectator Info)
		CVar(ShowViewMode, "Show view mode", true, VISUAL);
		CVar(ShowDuration, "Show spec duration", true, VISUAL);
		CVar(ShowPlatform, "Show platform", false, VISUAL);
		CVar(AlertOnSpec, "Alert when spectated", false);
		CVar(AlertSound, "Spectator alert sound", false);
		CVar(FirstPersonColor, "1st person color", Color_t(255, 100, 100, 255), VISUAL);
		CVar(ThirdPersonColor, "3rd person color", Color_t(100, 255, 100, 255), VISUAL);
		CVar(KillcamColor, "Killcam color", Color_t(100, 100, 255, 255), VISUAL);
	NAMESPACE_END(Spectator);

	// Combat Enhancements
	NAMESPACE_BEGIN(Combat, Combat)
		CVar(HitMarker, "Hit marker", false, VISUAL);
		CVar(HitMarkerSound, "Hit marker sound", true);
		CVar(HitMarkerColor, "Hit marker color", Color_t(255, 255, 255, 255), VISUAL);
		CVar(HitMarkerCritColor, "Crit hit color", Color_t(255, 50, 50, 255), VISUAL);
		CVar(HitMarkerSize, "Hit marker size", 10, VISUAL | SLIDER_CLAMP, 5, 30);
		CVar(HitMarkerDuration, "Hit marker duration", 0.3f, VISUAL | SLIDER_CLAMP | SLIDER_PRECISION, 0.1f, 1.f, 0.1f);
		CVar(KillStreakCounter, "Kill streak counter", false, VISUAL);
		CVar(KillStreakPosition, "KS counter position", DragBox_t(100, 100), VISUAL | NOBIND);
		CVar(ShowKillFeed, "Custom kill feed", false, VISUAL);
		CVar(KillFeedOnlyLocal, "Kill feed only local", true, VISUAL);
		CVar(HeadshotIndicator, "Headshot indicator", false, VISUAL);
		CVar(BackstabIndicator, "Backstab indicator", false, VISUAL);
		CVar(CritGlow, "Crit glow effect", false, VISUAL);
		CVar(CritGlowColor, "Crit glow color", Color_t(255, 200, 50, 200), VISUAL);
		CVar(DamageNumbers, "Enhanced damage numbers", false, VISUAL);
		CVar(DamageNumbersScale, "Damage number scale", 1.f, VISUAL | SLIDER_CLAMP | SLIDER_PRECISION, 0.5f, 2.f, 0.1f);
		CVar(DamageNumbersColor, "Damage number color", Color_t(255, 255, 0, 255), VISUAL);
	NAMESPACE_END(Combat);

	// Social Features
	NAMESPACE_BEGIN(Social, Social)
		CVar(FriendAlert, "Friend join alert", false);
		CVar(FriendAlertSound, "Friend alert sound", true);
		CVar(PartyTracker, "Party member tracker", false, VISUAL);
		CVar(PartyColor, "Party color", Color_t(100, 200, 255, 255), VISUAL);
		CVar(FriendESP, "Friend ESP highlight", false, VISUAL);
		CVar(FriendColor, "Friend ESP color", Color_t(50, 255, 50, 255), VISUAL);
		CVar(EnemyFriendWarning, "Enemy friend warning", false);
		CVar(SteamGroupHighlight, "Steam group highlight", false, VISUAL);
		CVar(SteamGroupColor, "Steam group color", Color_t(200, 100, 255, 255), VISUAL);
		CVar(VACBanCheck, "VAC ban checker", false);
		CVar(GameBanCheck, "Game ban checker", false);
		CVar(ProfilePrivateWarning, "Private profile warning", false);
	NAMESPACE_END(Social);

	// Performance Tweaks
	NAMESPACE_BEGIN(Performance, Performance)
		CVar(DisableParticles, "Disable particles", false);
		CVar(DisableWeatherEffects, "Disable weather", false);
		CVar(ReduceDecals, "Reduce decals", false);
		CVar(DecalLimit, "Max decals", 100, SLIDER_CLAMP, 10, 500);
		CVar(DisableJigglebones, "Disable jigglebones", false);
		CVar(DisableRopes, "Disable ropes", false);
		CVar(DisableSprays, "Disable sprays", false);
		CVar(LowModelDetail, "Low model detail", false);
		CVar(DisableFlashlight, "Disable flashlight", false);
		CVar(DisableShadows, "Disable shadows", false);
	NAMESPACE_END(Performance);

	// Anti-Cheat Measures
	NAMESPACE_BEGIN(AntiCheat, Anti-Cheat)
		CVar(AntiScreenshot, "Anti screenshot", false);
		CVar(AntiOBS, "Anti OBS capture", false);
		CVar(HideFromRecording, "Hide from recording", false);
		CVar(SafeMode, "Safe mode", false);
		CVar(SafeModeLevel, "Safe mode level", 1, SLIDER_CLAMP, 1, 3);
		CVar(DisableOnSpec, "Disable when spectated", false);
		CVar(SpectatorSafeAimbot, "Spectator safe aimbot", false);
		CVar(HumanizeAim, "Humanize aim", false);
		CVar(HumanizeDelay, "Humanize delay", 50, SLIDER_CLAMP, 10, 200);
		CVar(HumanizeNoise, "Humanize noise", 2.f, SLIDER_CLAMP | SLIDER_PRECISION, 0.5f, 10.f, 0.5f);
	NAMESPACE_END(AntiCheat);

	// Server Info
	NAMESPACE_BEGIN(ServerInfo, Server Info)
		CVar(ShowServerInfo, "Server info panel", false, VISUAL);
		CVar(ServerInfoPosition, "Server info position", DragBox_t(10, 400), VISUAL | NOBIND);
		CVar(ShowServerName, "Show server name", true, VISUAL);
		CVar(ShowServerIP, "Show server IP", false, VISUAL);
		CVar(ShowPlayerCount, "Show player count", true, VISUAL);
		CVar(ShowTickrate, "Show tickrate", true, VISUAL);
		CVar(ShowTimeLeft, "Show time left", true, VISUAL);
		CVar(ShowMapName, "Show map name", true, VISUAL);
		CVar(ShowNextMap, "Show next map", false, VISUAL);
		CVar(CopyServerIP, "Copy IP keybind", false);
	NAMESPACE_END(ServerInfo);

	// Training/Practice Features
	NAMESPACE_BEGIN(Training, Training)
		CVar(AimTrainer, "Aim trainer mode", false);
		CVar(ShowAccuracy, "Show accuracy", false, VISUAL);
		CVar(ShowHitrate, "Show hitrate", false, VISUAL);
		CVar(ShowHeadshotRate, "Show headshot rate", false, VISUAL);
		CVar(ReactionTimer, "Reaction time test", false);
		CVar(ProjectilePractice, "Projectile practice", false);
		CVar(ShowProjectileImpact, "Show proj impact point", false, VISUAL);
		CVar(SurfPractice, "Surf practice mode", false);
		CVar(ShowStrafeSync, "Show strafe sync", false, VISUAL);
		CVar(ShowJumpStats, "Show jump stats", false, VISUAL);
	NAMESPACE_END(Training);


#ifdef DEBUG_HOOKS
	NAMESPACE_BEGIN(Hooks)
		CVar(bf_read_ReadString, "bf_read_ReadString", true, NOSAVE | DEBUGVAR);
		CVar(CAchievementMgr_CheckAchievementsEnabled, "CAchievementMgr_CheckAchievementsEnabled", true, NOSAVE | DEBUGVAR);
		CVar(CAttributeManager_AttribHookValue, "CAttributeManager_AttribHookValue", true, NOSAVE | DEBUGVAR);
		CVar(CBaseAnimating_Interpolate, "CBaseAnimating_Interpolate", true, NOSAVE | DEBUGVAR);
		CVar(CBaseAnimating_MaintainSequenceTransitions, "CBaseAnimating_MaintainSequenceTransitions", true, NOSAVE | DEBUGVAR);
		CVar(CBaseAnimating_SetSequence, "CBaseAnimating_SetSequence", true, NOSAVE | DEBUGVAR);
		CVar(CBaseAnimating_SetupBones, "CBaseAnimating_SetupBones", true, NOSAVE | DEBUGVAR);
		CVar(CBaseAnimating_UpdateClientSideAnimation, "CBaseAnimating_UpdateClientSideAnimation", true, NOSAVE | DEBUGVAR);
		CVar(CBaseEntity_BaseInterpolatePart1, "CBaseEntity_BaseInterpolatePart1", true, NOSAVE | DEBUGVAR);
		CVar(CBaseEntity_EstimateAbsVelocity, "CBaseEntity_EstimateAbsVelocity", true, NOSAVE | DEBUGVAR);
		CVar(CBaseEntity_ResetLatched, "CBaseEntity_ResetLatched", true, NOSAVE | DEBUGVAR);
		CVar(CBaseEntity_SetAbsVelocity, "CBaseEntity_SetAbsVelocity", true, NOSAVE | DEBUGVAR);
		CVar(CBaseEntity_WorldSpaceCenter, "CBaseEntity_WorldSpaceCenter", true, NOSAVE | DEBUGVAR);
		CVar(CBaseHudChatLine_InsertAndColorizeText, "CBaseHudChatLine_InsertAndColorizeText", true, NOSAVE | DEBUGVAR);
		CVar(CBasePlayer_CalcPlayerView, "CBasePlayer_CalcPlayerView", true, NOSAVE | DEBUGVAR);
		CVar(CBasePlayer_CalcViewModelView, "CBasePlayer_CalcViewModelView", true, NOSAVE | DEBUGVAR);
		CVar(CBasePlayer_ItemPostFrame, "CBasePlayer_ItemPostFrame", true, NOSAVE | DEBUGVAR);
		CVar(CBaseViewModel_ShouldFlipViewModel, "CBaseViewModel_ShouldFlipViewModel", true, NOSAVE | DEBUGVAR);
		CVar(Cbuf_ExecuteCommand, "Cbuf_ExecuteCommand", true, NOSAVE | DEBUGVAR);
		CVar(CClientModeShared_DoPostScreenSpaceEffects, "CClientModeShared_DoPostScreenSpaceEffects", true, NOSAVE | DEBUGVAR);
		CVar(CClientModeShared_OverrideView, "CClientModeShared_OverrideView", true, NOSAVE | DEBUGVAR);
		CVar(CClientModeShared_ShouldDrawViewModel, "CClientModeShared_ShouldDrawViewModel", true, NOSAVE | DEBUGVAR);
		CVar(CClientState_GetClientInterpAmount, "CClientState_GetClientInterpAmount", true, NOSAVE | DEBUGVAR);
		CVar(CClientState_ProcessFixAngle, "CClientState_ProcessFixAngle", true, NOSAVE | DEBUGVAR);
		CVar(CHLClient_CreateMove, "CHLClient_CreateMove", true, NOSAVE | DEBUGVAR);
		CVar(CHLClient_DispatchUserMessage, "CHLClient_DispatchUserMessage", true, NOSAVE | DEBUGVAR);
		CVar(CHLClient_FrameStageNotify, "CHLClient_FrameStageNotify", true, NOSAVE | DEBUGVAR);
		CVar(CHLClient_LevelShutdown, "CHLClient_LevelShutdown", true, NOSAVE | DEBUGVAR);
		CVar(CHudCrosshair_GetDrawPosition, "CHudCrosshair_GetDrawPosition", true, NOSAVE | DEBUGVAR);
		CVar(CInput_GetUserCmd, "CInput_GetUserCmd", true, NOSAVE | DEBUGVAR);
		CVar(CInput_ValidateUserCmd, "CInput_ValidateUserCmd", true, NOSAVE | DEBUGVAR);
		CVar(CInventoryManager_ShowItemsPickedUp, "CInventoryManager_ShowItemsPickedUp", true, NOSAVE | DEBUGVAR);
		CVar(CL_CheckForPureServerWhitelist, "CL_CheckForPureServerWhitelist", true, NOSAVE | DEBUGVAR);
		CVar(CL_Move, "CL_Move", true, NOSAVE | DEBUGVAR);
		CVar(CL_ProcessPacketEntities, "CL_ProcessPacketEntities", true, NOSAVE | DEBUGVAR);
		CVar(CL_ReadPackets, "CL_ReadPackets", true, NOSAVE | DEBUGVAR);
		CVar(ClientModeTFNormal_BIsFriendOrPartyMember, "ClientModeTFNormal_BIsFriendOrPartyMember", true, NOSAVE | DEBUGVAR);
		CVar(ClientModeTFNormal_UpdateSteamRichPresence, "ClientModeTFNormal_UpdateSteamRichPresence", true, NOSAVE | DEBUGVAR);
		CVar(CMatchInviteNotification_OnTick, "CMatchInviteNotification_OnTick", true, NOSAVE | DEBUGVAR);
		CVar(CMaterial_Uncache, "CMaterial_Uncache", true, NOSAVE | DEBUGVAR);
		CVar(CNetChannel_SendDatagram, "CNetChannel_SendDatagram", true, NOSAVE | DEBUGVAR);
		CVar(CNetChannel_SendNetMsg, "CNetChannel_SendNetMsg", true, NOSAVE | DEBUGVAR);
		CVar(COPRenderSprites_Render, "COPRenderSprites_Render", true, NOSAVE | DEBUGVAR);
		CVar(CParticleProperty_Create, "CParticleProperty_Create", true, NOSAVE | DEBUGVAR);
		CVar(CPlayerResource_GetPlayerName, "CPlayerResource_GetPlayerName", true, NOSAVE | DEBUGVAR);
		CVar(CPrediction_RunSimulation, "CPrediction_RunSimulation", true, NOSAVE | DEBUGVAR);
		CVar(CRendering3dView_EnableWorldFog, "CRendering3dView_EnableWorldFog", true, NOSAVE | DEBUGVAR);
		CVar(CSkyboxView_Enable3dSkyboxFog, "CSkyboxView_Enable3dSkyboxFog", true, NOSAVE | DEBUGVAR);
		CVar(CSniperDot_GetRenderingPositions, "CSniperDot_GetRenderingPositions", true, NOSAVE | DEBUGVAR);
		CVar(CSoundEmitterSystem_EmitSound, "CSoundEmitterSystem_EmitSound", true, NOSAVE | DEBUGVAR);
		CVar(CStaticPropMgr_ComputePropOpacity, "CStaticPropMgr_ComputePropOpacity", true, NOSAVE | DEBUGVAR);
		CVar(CStaticPropMgr_DrawStaticProps, "CStaticPropMgr_DrawStaticProps", true, NOSAVE | DEBUGVAR);
		CVar(CStudioRender_DrawModelStaticProp, "CStudioRender_DrawModelStaticProp", true, NOSAVE | DEBUGVAR);
		CVar(CStudioRender_SetAlphaModulation, "CStudioRender_SetAlphaModulation", true, NOSAVE | DEBUGVAR);
		CVar(CStudioRender_SetColorModulation, "CStudioRender_SetColorModulation", true, NOSAVE | DEBUGVAR);
		CVar(CTFBadgePanel_SetupBadge, "CTFBadgePanel_SetupBadge", true, NOSAVE | DEBUGVAR);
		CVar(CTFClientScoreBoardDialog_UpdatePlayerAvatar, "CTFClientScoreBoardDialog_UpdatePlayerAvatar", true, NOSAVE | DEBUGVAR);
		CVar(CTFGCClientSystem_UpdateAssignedLobby, "CTFGCClientSystem_UpdateAssignedLobby", true, NOSAVE | DEBUGVAR);
		CVar(CTFHudDeathNotice_AddAdditionalMsg, "CTFHudDeathNotice_AddAdditionalMsg", true, NOSAVE | DEBUGVAR);
		CVar(CTFInput_ApplyMouse, "CTFInput_ApplyMouse", true, NOSAVE | DEBUGVAR);
		CVar(CTFPlayer_AvoidPlayers, "CTFPlayer_AvoidPlayers", true, NOSAVE | DEBUGVAR);
		CVar(CTFPlayer_BRenderAsZombie, "CTFPlayer_BRenderAsZombie", true, NOSAVE | DEBUGVAR);
		CVar(CTFPlayer_BuildTransformations, "CTFPlayer_BuildTransformations", true, NOSAVE | DEBUGVAR);
		CVar(CTFPlayer_DoAnimationEvent, "CTFPlayer_DoAnimationEvent", true, NOSAVE | DEBUGVAR);
		CVar(CTFPlayer_FireBullet, "CTFPlayer_FireBullet", true, NOSAVE | DEBUGVAR);
		CVar(CTFPlayer_IsPlayerClass, "CTFPlayer_IsPlayerClass", true, NOSAVE | DEBUGVAR);
		CVar(CTFPlayer_ShouldDraw, "CTFPlayer_ShouldDraw", true, NOSAVE | DEBUGVAR);
		CVar(CTFPlayer_UpdateStepSound, "CTFPlayer_UpdateStepSound", true, NOSAVE | DEBUGVAR);
		CVar(CTFPlayerInventory_GetMaxItemCount, "CTFPlayerInventory_GetMaxItemCount", true, NOSAVE | DEBUGVAR);
		CVar(CTFPlayerInventory_VerifyChangedLoadoutsAreValid, "CTFPlayerInventory_VerifyChangedLoadoutsAreValid", true, NOSAVE | DEBUGVAR);
		CVar(CTFPlayerPanel_GetTeam, "CTFPlayerPanel_GetTeam", true, NOSAVE | DEBUGVAR);
		CVar(CTFPlayerShared_InCond, "CTFPlayerShared_InCond", true, NOSAVE | DEBUGVAR);
		CVar(CTFPlayerShared_IsPlayerDominated, "CTFPlayerShared_IsPlayerDominated", true, NOSAVE | DEBUGVAR);
		CVar(CTFRagdoll_CreateTFRagdoll, "CTFRagdoll_CreateTFRagdoll", true, NOSAVE | DEBUGVAR);
		CVar(CTFWeaponBase_CalcIsAttackCritical, "CTFWeaponBase_CalcIsAttackCritical", true, NOSAVE | DEBUGVAR);
		CVar(CTFWeaponBase_GetShootSound, "CTFWeaponBase_GetShootSound", true, NOSAVE | DEBUGVAR);
		CVar(CThirdPersonManager_Update, "CThirdPersonManager_Update", true, NOSAVE | DEBUGVAR);
		CVar(CViewRender_DrawUnderwaterOverlay, "CViewRender_DrawUnderwaterOverlay", true, NOSAVE | DEBUGVAR);
		CVar(CViewRender_LevelInit, "CViewRender_LevelInit", true, NOSAVE | DEBUGVAR);
		CVar(CViewRender_PerformScreenOverlay, "CViewRender_PerformScreenOverlay", true, NOSAVE | DEBUGVAR);
		CVar(CViewRender_RenderView, "CViewRender_RenderView", true, NOSAVE | DEBUGVAR);
		CVar(DoEnginePostProcessing, "DoEnginePostProcessing", true, NOSAVE | DEBUGVAR);
		CVar(DSP_Process, "DSP_Process", true, NOSAVE | DEBUGVAR);
		CVar(FX_FireBullets, "FX_FireBullets", true, NOSAVE | DEBUGVAR);
		CVar(GetClientInterpAmount, "GetClientInterpAmount", true, NOSAVE | DEBUGVAR);
		CVar(HostState_Shutdown, "HostState_Shutdown", true, NOSAVE | DEBUGVAR);
		CVar(IEngineTrace_SetTraceEntity, "IEngineTrace_SetTraceEntity", true, NOSAVE | DEBUGVAR);
		CVar(IEngineTrace_TraceRay, "IEngineTrace_TraceRay", true, NOSAVE | DEBUGVAR);
		CVar(IEngineVGui_Paint, "IEngineVGui_Paint", true, NOSAVE | DEBUGVAR);
		CVar(IMatSystemSurface_OnScreenSizeChanged, "IMatSystemSurface_OnScreenSizeChanged", true, NOSAVE | DEBUGVAR);
		CVar(IPanel_PaintTraverse, "IPanel_PaintTraverse", true, NOSAVE | DEBUGVAR);
		CVar(ISteamFriends_GetFriendPersonaName, "ISteamFriends_GetFriendPersonaName", true, NOSAVE | DEBUGVAR);
		CVar(ISteamNetworkingUtils_GetPingToDataCenter, "ISteamNetworkingUtils_GetPingToDataCenter", true, NOSAVE | DEBUGVAR);
		CVar(IVEngineClient_ClientCmd_Unrestricted, "IVEngineClient_ClientCmd_Unrestricted", true, NOSAVE | DEBUGVAR);
		CVar(IVModelRender_DrawModelExecute, "IVModelRender_DrawModelExecute", true, NOSAVE | DEBUGVAR);
		CVar(IVModelRender_ForcedMaterialOverride, "IVModelRender_ForcedMaterialOverride", true, NOSAVE | DEBUGVAR);
		CVar(KeyValues_SetInt, "KeyValues_SetInt", true, NOSAVE | DEBUGVAR);
		CVar(NotificationQueue_Add, "NotificationQueue_Add", true, NOSAVE | DEBUGVAR);
		CVar(R_DrawSkyBox, "R_DrawSkyBox", true, NOSAVE | DEBUGVAR);
		CVar(RecvProxy_SimulationTime, "RecvProxy_SimulationTime", true, NOSAVE | DEBUGVAR);
		CVar(TF_IsHolidayActive, "TF_IsHolidayActive", true, NOSAVE | DEBUGVAR);
		CVar(VGuiMenuBuilder_AddMenuItem, "VGuiMenuBuilder_AddMenuItem", true, NOSAVE | DEBUGVAR);
	NAMESPACE_END(Hooks);
#endif
}