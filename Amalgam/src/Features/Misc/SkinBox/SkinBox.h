#pragma once

#include "../../../SDK/SDK.h"
#include <unordered_map>
#include <string>
#include <vector>

enum rgb_tints
{
	color_similar_to_slate = 3100495,
	deep_commitment_to_purple = 8208497,
	distinctive_lack_of_hue = 1315860,
	manns_mint = 12377523,
	after_eight = 2960676,
	aged_moustache_grey = 8289918,
	extraordinary_abundance_of_tinge = 15132390,
	australium_gold = 15185211,
	color_no_216190216 = 14204632,
	dark_salmon_injustice = 15308410,
	drably_olive = 8421376,
	indubitably_green = 7511618,
	mann_co_orange = 13595446,
	muskelmannbraun = 10843461,
	noble_hatters_violet = 5322826,
	peculiarly_drab_tincture = 12955537,
	pink_as_hell = 16738740,
	radigan_conagher_brown = 6901050,
	the_bitter_taste_of_defeat_and_lime = 3329330,
	the_color_of_a_gentlemanns_business_pants = 15787660,
	ye_olde_rustic_colour = 8154199,
	zepheniahs_Greed = 4345659
};

enum attrib_ids
{

	AT_is_australium_item   = 2027,
	AT_loot_rarity          = 2022,
	AT_item_style_override  = 542,
	AT_ancient_powers       = 150,


	AT_uses_stattrack_module = 719,
	AT_sheen                 = 2014,


	AT_is_festive            = 2053,


	AT_unusual_effect        = 134,
	AT_particle_effect       = 370,

	AT_weapon_allow_inspect  = 731,
};

enum weapon_effects
{
	WE_hot      = 701,
	WE_isotope  = 702,
	WE_cool     = 703,
	WE_energyorb= 704,
};

enum class_id : uint8_t
{
	CLASS_SCOUT,
	CLASS_SOLDIER,
	CLASS_PYRO,
	CLASS_DEMOMAN,
	CLASS_HEAVY,
	CLASS_ENGINEER,
	CLASS_MEDIC,
	CLASS_SNIPER,
	CLASS_SPY,
	CLASS_INVALID
};

enum weapon_slot : uint8_t
{
	SKIN_SLOT_PRIMARY = 0,
	SKIN_SLOT_SECONDARY = 1,
	SKIN_SLOT_MELEE = 2,
	SKIN_SLOT_PDA = 3,
	SKIN_SLOT_PDA2 = 4,
	SKIN_SLOT_MISC = 5,
	SKIN_SLOT_INVALID = 255
};

struct SkinAttributes
{
	bool  bAustralium = false;
	bool  bFestive = false;
	bool  bStatClock = false;
	int   iTintRGB = 0;
	int   iKillstreakTier = 0;
	int   iSheen = 0;
	int   iEffect = 0;
};

struct SkinEntry
{
	bool          bEnabled = false;
	int           iItemDef = 0;
	int           iQuality = 6;
	SkinAttributes attrs;
};

struct WeaponKey
{
	class_id   clazz;
	weapon_slot slot;

	bool operator==(const WeaponKey& o) const noexcept
	{
		return clazz == o.clazz && slot == o.slot;
	}
};

struct WeaponKeyHasher
{
	size_t operator()(const WeaponKey& k) const noexcept
	{
		return (size_t(k.clazz) << 8) ^ size_t(k.slot);
	}
};

struct SkinBoxItem
{
	int         defIndex{};
	std::string name{};
};

struct WarpaintEntry
{
	int              defIndex{};
	std::string      name{};
	std::string      grade{};
	std::vector<int> itemDefindices;
};

class CSkinBox
{
public:
	void RunFrame();
	void OnGameEvent(IGameEvent* event);
	void OnMenu();


	void EnsureItemDBLoaded();


	const std::vector<WarpaintEntry>& GetWarpaints() const;


	const std::vector<SkinBoxItem>& GetAllItems() const { return m_AllItems; }
	const std::vector<int>& GetBackpack() const { return m_Backpack; }
	void AddToBackpack(int defIndex);
	void RemoveFromBackpack(int defIndex);

private:
	std::unordered_map<WeaponKey, SkinEntry, WeaponKeyHasher> m_Skins;


	bool m_DBLoaded = false;
	std::vector<SkinBoxItem> m_AllItems;
	std::vector<int>         m_Backpack;
	std::string              m_Search;

	bool       IsEnabled() const;
	class_id   GetLocalClass() const;
	weapon_slot GetWeaponSlot(CTFWeaponBase* pWeapon) const;

	void ApplyToWeapon(CTFWeaponBase* pWeapon, class_id clazz, weapon_slot slot);
	void ApplyAttributes(CTFWeaponBase* pWeapon, const SkinEntry& entry);
};

namespace F
{
	inline CSkinBox SkinBox;
}
