#include "../SDK/SDK.h"
#include "../Features/Misc/SkinBox/SkinBox.h"

MAKE_SIGNATURE(CAttributeManager_AttribHookInt, "client.dll", "4C 8B DC 49 89 5B ? 49 89 6B ? 49 89 73 ? 57 41 54 41 55 41 56 41 57 48 83 EC ? 48 8B 3D ? ? ? ? 4C 8D 35", 0x0);
MAKE_SIGNATURE(CTFPlayer_FireEvent_AttribHookValue_Call, "client.dll", "8B F8 83 BE", 0x0);

static inline int ColorToInt(Color_t col)
{
    return col.r << 16 | col.g << 8 | col.b;
}

// Helper: check if econent is the local player's active weapon
static bool IsLocalWeapon(void* econent)
{
	if (!econent)
		return false;

	auto pLocal = H::Entities.GetLocal();
	if (!pLocal || !pLocal->IsAlive())
		return false;

	auto pWeapon = H::Entities.GetWeapon();
	if (!pWeapon)
		return false;

	// Compare the econ entity pointer to our weapon
	return econent == static_cast<void*>(pWeapon);
}

MAKE_HOOK(CAttributeManager_AttribHookInt, S::CAttributeManager_AttribHookInt(), int,
	int value, const char* name, void* econent, void* buffer, bool isGlobalConstString)
{
#ifdef DEBUG_HOOKS
	if (!Vars::Hooks::CAttributeManager_AttribHookValue[DEFAULT_BIND])
		return CALL_ORIGINAL(value, name, econent, buffer, isGlobalConstString);
#endif

	const auto dwDesired = S::CTFPlayer_FireEvent_AttribHookValue_Call();
	const auto dwRetAddr = uintptr_t(_ReturnAddress());

	if (dwRetAddr == dwDesired && Vars::Visuals::Effects::SpellFootsteps.Value
		&& econent == H::Entities.GetLocal() && FNV1A::Hash32(name) == FNV1A::Hash32Const("halloween_footstep_type"))
	{
		switch (Vars::Visuals::Effects::SpellFootsteps.Value)
		{
		case Vars::Visuals::Effects::SpellFootstepsEnum::Color: return ColorToInt(Vars::Colors::SpellFootstep.Value);
		case Vars::Visuals::Effects::SpellFootstepsEnum::Team: return 1;
		case Vars::Visuals::Effects::SpellFootstepsEnum::Halloween: return 2;
		}
	}

	// SkinBox attribute spoofing
	if (Vars::Misc::SkinBox::Enabled.Value && IsLocalWeapon(econent) && name)
	{
		const uint32_t uHash = FNV1A::Hash32(name);

		// Australium
		if (uHash == FNV1A::Hash32Const("is_australium_item") && Vars::Misc::SkinBox::Australium.Value)
			return 1;

		// Festive
		if (uHash == FNV1A::Hash32Const("is_festive") && Vars::Misc::SkinBox::Festive.Value)
			return 1;

		// Stat clock / strange counter module
		if (uHash == FNV1A::Hash32Const("weapon_uses_stattrak_module") && Vars::Misc::SkinBox::StatClock.Value)
			return 1;
		if (uHash == FNV1A::Hash32Const("kill_eater") && Vars::Misc::SkinBox::StatClock.Value)
			return 1;

		// Killstreak tier (0=none, 1=basic, 2=spec, 3=pro)
		if (uHash == FNV1A::Hash32Const("killstreak_tier") && Vars::Misc::SkinBox::KillstreakTier.Value > 0)
			return Vars::Misc::SkinBox::KillstreakTier.Value;

		// Killstreak sheen (only for specialized+ killstreaks)
		if (uHash == FNV1A::Hash32Const("killstreak_idleeffect") && Vars::Misc::SkinBox::KillstreakTier.Value >= 2 && Vars::Misc::SkinBox::Sheen.Value > 0)
			return Vars::Misc::SkinBox::Sheen.Value;

		// Killstreak effect (only for professional killstreaks)
		if (uHash == FNV1A::Hash32Const("killstreak_effect") && Vars::Misc::SkinBox::KillstreakTier.Value >= 3 && Vars::Misc::SkinBox::KillstreakEffect.Value > 0)
		{
			// Map our enum (1-10) to TF2's effect IDs (2002+)
			int iBaseEffect = 2002; // Fire Horns
			return iBaseEffect + (Vars::Misc::SkinBox::KillstreakEffect.Value - 1);
		}

		// Paint tint (set_item_tint_rgb)
		if (uHash == FNV1A::Hash32Const("set_item_tint_rgb") && Vars::Misc::SkinBox::PaintTint.Value > 0)
			return Vars::Misc::SkinBox::PaintTint.Value;

		// Allow inspect on all weapons
		if (uHash == FNV1A::Hash32Const("weapon_allow_inspect"))
			return 1;
	}

	return CALL_ORIGINAL(value, name, econent, buffer, isGlobalConstString);
}

// Float hook for any float-based attributes (less common but some skins use them)
MAKE_SIGNATURE(CAttributeManager_AttribHookFloat, "client.dll", "4C 8B DC 49 89 5B ? 49 89 6B ? 56 57 41 54 41 56 41 57 48 83 EC ? 48 8B 3D ? ? ? ? 4C 8D 35", 0x0);

MAKE_HOOK(CAttributeManager_AttribHookFloat, S::CAttributeManager_AttribHookFloat(), float,
	float value, const char* name, void* econent, void* buffer, bool isGlobalConstString)
{
#ifdef DEBUG_HOOKS
	if (!Vars::Hooks::CAttributeManager_AttribHookValue[DEFAULT_BIND])
		return CALL_ORIGINAL(value, name, econent, buffer, isGlobalConstString);
#endif

	// SkinBox float attribute spoofing (for attributes that use float values)
	if (Vars::Misc::SkinBox::Enabled.Value && IsLocalWeapon(econent) && name)
	{
		const uint32_t uHash = FNV1A::Hash32(name);

		// Australium (some queries might use float)
		if (uHash == FNV1A::Hash32Const("is_australium_item") && Vars::Misc::SkinBox::Australium.Value)
			return 1.0f;

		// Festive
		if (uHash == FNV1A::Hash32Const("is_festive") && Vars::Misc::SkinBox::Festive.Value)
			return 1.0f;
	}

	return CALL_ORIGINAL(value, name, econent, buffer, isGlobalConstString);
}
