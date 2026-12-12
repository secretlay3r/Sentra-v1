#include "SkinBox.h"
#include <format>

static const std::vector<WarpaintEntry> g_Warpaints =
{
	{ 82,  "Airwolf",              "Mercenary", { 15144, 15154, 15156 } },
	{ 232, "Alien Tech",           "Mercenary", { 17232 } },
	{ 252, "Alpine",               "Mercenary", { 17252 } },
	{ 28,  "American Pastoral",    "Civilian",  { 15028 } },
	{ 305, "Anodized Aloha",       "Mercenary", { 16305 } },
	{ 26,  "Antique Annihilator",  "Civilian",  { 15026 } },
	{ 57,  "Aqua Marine",          "Mercenary", { 15057 } },
	{ 60,  "Autumn",               "Civilian",  { 15066, 15074, 15077, 15081, 15082, 15085 } },
	{ 160, "Autumn Mk.II",         "Freelance", { 16160 } },
	{ 29,  "Backcountry Blaster",  "Civilian",  { 15029 } },

};

static SkinEntry GetConfiguredEntry(class_id clazz, weapon_slot slot)
{
	SkinEntry entry{};



	int itemDef = 0;
	switch (slot)
	{
	case SKIN_SLOT_PRIMARY:   itemDef = Vars::Misc::SkinBox::PrimaryDefIndex.Value;   break;
	case SKIN_SLOT_SECONDARY: itemDef = Vars::Misc::SkinBox::SecondaryDefIndex.Value; break;
	case SKIN_SLOT_MELEE:     itemDef = Vars::Misc::SkinBox::MeleeDefIndex.Value;     break;
	default: break;
	}

	if (itemDef <= 0)
		return entry;

	entry.bEnabled = true;
	entry.iItemDef = itemDef;
	entry.iQuality = Vars::Misc::SkinBox::Quality.Value;


	entry.attrs.bAustralium = Vars::Misc::SkinBox::Australium.Value;
	entry.attrs.bFestive    = Vars::Misc::SkinBox::Festive.Value;
	entry.attrs.bStatClock  = Vars::Misc::SkinBox::StatClock.Value;
	entry.attrs.iTintRGB    = Vars::Misc::SkinBox::PaintTint.Value;
	entry.attrs.iKillstreakTier = Vars::Misc::SkinBox::KillstreakTier.Value;
	entry.attrs.iSheen      = Vars::Misc::SkinBox::Sheen.Value;
	entry.attrs.iEffect     = Vars::Misc::SkinBox::KillstreakEffect.Value;

	return entry;
}

bool CSkinBox::IsEnabled() const
{
	return Vars::Misc::SkinBox::Enabled.Value;
}

class_id CSkinBox::GetLocalClass() const
{

	CTFPlayer* pLocal = H::Entities.GetLocal();
	if (!pLocal)
		return CLASS_INVALID;

	int tfClass = pLocal->m_iClass();
	switch (tfClass)
	{
	case 1: return CLASS_SCOUT;
	case 2: return CLASS_SNIPER;
	case 3: return CLASS_SOLDIER;
	case 4: return CLASS_DEMOMAN;
	case 5: return CLASS_MEDIC;
	case 6: return CLASS_HEAVY;
	case 7: return CLASS_PYRO;
	case 8: return CLASS_SPY;
	case 9: return CLASS_ENGINEER;
	default: break;
	}
	return CLASS_INVALID;
}

weapon_slot CSkinBox::GetWeaponSlot(CTFWeaponBase* pWeapon) const
{
	if (!pWeapon)
		return SKIN_SLOT_INVALID;


	int iSlot = pWeapon->GetSlot();
	switch (iSlot)
	{
	case 0: return SKIN_SLOT_PRIMARY;
	case 1: return SKIN_SLOT_SECONDARY;
	case 2: return SKIN_SLOT_MELEE;
	default: break;
	}

	return SKIN_SLOT_PRIMARY;
}

void CSkinBox::ApplyAttributes(CTFWeaponBase* pWeapon, const SkinEntry& entry)
{
	if (!pWeapon)
		return;








	(void)entry;
}

void CSkinBox::ApplyToWeapon(CTFWeaponBase* pWeapon, class_id clazz, weapon_slot slot)
{
	if (!pWeapon || slot == SKIN_SLOT_INVALID || clazz == CLASS_INVALID)
		return;

	SkinEntry entry = GetConfiguredEntry(clazz, slot);
	if (!entry.bEnabled)
		return;



	CEconEntity* pEcon = static_cast<CEconEntity*>(static_cast<CBaseCombatWeapon*>(pWeapon));
	if (pEcon)
	{
		int& def = pEcon->m_iItemDefinitionIndex();
		if (def != entry.iItemDef)
			def = entry.iItemDef;
	}

	ApplyAttributes(pWeapon, entry);
}

void CSkinBox::EnsureItemDBLoaded()
{
	if (m_DBLoaded)
		return;

	m_DBLoaded = true;
	m_AllItems.clear();


	for (const auto& wp : g_Warpaints)
	{
		for (int def : wp.itemDefindices)
		{
			SkinBoxItem item;
			item.defIndex = def;

			if (wp.grade.empty())
				item.name = std::format("{} #{}", wp.name, def);
			else
				item.name = std::format("{} #{} ({})", wp.name, def, wp.grade);
			m_AllItems.push_back(std::move(item));
		}
	}

	std::sort(m_AllItems.begin(), m_AllItems.end(),
		[](const SkinBoxItem& a, const SkinBoxItem& b) { return a.defIndex < b.defIndex; });
}

void CSkinBox::AddToBackpack(int defIndex)
{
	if (defIndex <= 0)
		return;
	if (std::find(m_Backpack.begin(), m_Backpack.end(), defIndex) != m_Backpack.end())
		return;
	m_Backpack.push_back(defIndex);
}

const std::vector<WarpaintEntry>& CSkinBox::GetWarpaints() const
{
	return g_Warpaints;
}

void CSkinBox::RemoveFromBackpack(int defIndex)
{
	auto it = std::find(m_Backpack.begin(), m_Backpack.end(), defIndex);
	if (it != m_Backpack.end())
		m_Backpack.erase(it);
}

void CSkinBox::RunFrame()
{
	if (!IsEnabled())
		return;

	if (!I::EngineClient || !I::EngineClient->IsInGame())
		return;

	CTFPlayer* pLocal = H::Entities.GetLocal();
	if (!pLocal || !pLocal->IsAlive())
		return;

	class_id clazz = GetLocalClass();
	if (clazz == CLASS_INVALID)
		return;


	if (auto pWeapon = H::Entities.GetWeapon())
	{
		weapon_slot slot = GetWeaponSlot(pWeapon->As<CTFWeaponBase>());
		ApplyToWeapon(pWeapon->As<CTFWeaponBase>(), clazz, slot);
	}
}

void CSkinBox::OnGameEvent(IGameEvent* event)
{

	(void)event;
}

void CSkinBox::OnMenu()
{

}
