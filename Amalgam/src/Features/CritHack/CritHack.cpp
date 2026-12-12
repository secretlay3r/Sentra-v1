#include "CritHack.h"

#include "../Ticks/Ticks.h"

#include <algorithm>
#include <limits>
#include <cmath>

namespace
{
    constexpr int   kWeaponRandomRange = 10000;
    constexpr float kCritMultiplier = 3.0f;
    constexpr float kBaseCritChance = 0.02f;
    constexpr float kRapidCritChance = 0.02f;
    constexpr float kMeleeCritChance = 0.15f;
    constexpr float kRapidCritDuration = 2.0f;

    constexpr float kStatsSendFrequency = 1.0f;

    constexpr int   kSeedAttempts = 4096;
    constexpr int   kBucketAttempts = 1000;

    inline float ComputeCritMult(int shots, int crits, bool melee)
    {
        if (melee)
            return 0.5f;

        const float ratio = static_cast<float>(crits + 1) / static_cast<float>(shots + 1);
        return Math::RemapVal(ratio, 0.1f, 1.0f, 1.0f, 3.0f);
    }
}

int CCritHack::GetCritCommand(CTFWeaponBase* pWeapon, int iCommandNumber, bool bCrit, bool bSafe)
{
    for (int i = iCommandNumber; i < iCommandNumber + kSeedAttempts; i++)
    {
        if (IsCritCommand(i, pWeapon, bCrit, bSafe))
            return i;
    }
    return 0;
}

bool CCritHack::IsCritCommand(int iCommandNumber, CTFWeaponBase* pWeapon, bool bCrit, bool bSafe)
{
    const int iSeed = CommandToSeed(iCommandNumber);
    return IsCritSeed(iSeed, pWeapon, bCrit, bSafe);
}

bool CCritHack::IsCritSeed(int iSeed, CTFWeaponBase* pWeapon, bool bCrit, bool bSafe)
{
    if (iSeed == pWeapon->m_iCurrentSeed())
        return false;

    SDK::RandomSeed(iSeed);
    const int iRandom = SDK::RandomInt(0, kWeaponRandomRange - 1);

    if (bSafe)
    {
        int lowerBound;
        int upperBound;

        if (m_bMelee)
        {
            lowerBound = 1500;
            upperBound = 6000;
        }
        else
        {
            lowerBound = 100;
            upperBound = 800;
        }

        lowerBound = static_cast<int>(lowerBound * m_flMultCritChance);
        upperBound = static_cast<int>(upperBound * m_flMultCritChance);

        if (bCrit)
        {
            if (lowerBound >= 0)
                return iRandom < lowerBound;
        }
        else
        {
            if (upperBound < kWeaponRandomRange)
                return !(iRandom < upperBound);
        }
    }

    const int critRange = static_cast<int>(m_flCritChance * kWeaponRandomRange);
    return bCrit ? (iRandom < critRange) : !(iRandom < critRange);
}

int CCritHack::CommandToSeed(int iCommandNumber)
{
    const int iSeed = MD5_PseudoRandom(iCommandNumber) & std::numeric_limits<int>::max();
    const int iMask = m_bMelee
        ? (m_iEntIndex << 16) | (I::EngineClient->GetLocalPlayer() << 8)
        : (m_iEntIndex << 8) | I::EngineClient->GetLocalPlayer();
    return iSeed ^ iMask;
}

void CCritHack::UpdateWeaponInfo(CTFPlayer* pLocal, CTFWeaponBase* pWeapon)
{
    m_iEntIndex = pWeapon->entindex();
    m_bMelee = pWeapon->GetSlot() == SLOT_MELEE;

    if (m_bMelee)
    {
        m_flCritChance = kMeleeCritChance * pLocal->GetCritMult();
    }
    else if (pWeapon->IsRapidFire())
    {
        m_flCritChance = kRapidCritChance * pLocal->GetCritMult();
        const float flNonCritDuration = (kRapidCritDuration / m_flCritChance) - kRapidCritDuration;
        m_flCritChance = 1.0f / flNonCritDuration;
    }
    else
    {
        m_flCritChance = kBaseCritChance * pLocal->GetCritMult();
    }

    m_flMultCritChance = SDK::AttribHookValue(1.0f, "mult_crit_chance", pWeapon);
    m_flCritChance *= m_flMultCritChance;


    static CTFWeaponBase* s_pLastWeapon = nullptr;
    const CTFWeaponBase* pOldWeapon = s_pLastWeapon;
    s_pLastWeapon = pWeapon;

    static float s_flLastBucket = 0.0f;
    const float flLastBucket = s_flLastBucket;
    const float flBucket = s_flLastBucket = pWeapon->m_flCritTokenBucket();

    static int s_iLastCritChecks = 0;
    const int iLastCritChecks = s_iLastCritChecks;
    const int iCritChecks = s_iLastCritChecks = pWeapon->m_nCritChecks();

    static int s_iLastCritSeedRequests = 0;
    const int iLastCritSeedRequests = s_iLastCritSeedRequests;
    const int iCritSeedRequests = s_iLastCritSeedRequests = pWeapon->m_nCritSeedRequests();

    if (pWeapon == pOldWeapon &&
        flBucket == flLastBucket &&
        iCritChecks == iLastCritChecks &&
        iCritSeedRequests == iLastCritSeedRequests)
    {
        return;
    }

    static auto tf_weapon_criticals_bucket_cap = U::ConVars.FindVar("tf_weapon_criticals_bucket_cap");
    const float flBucketCap = tf_weapon_criticals_bucket_cap->GetFloat();
    const bool bRapidFire = pWeapon->IsRapidFire();
    const float flFireRate = pWeapon->GetFireRate();

    float flDamage = pWeapon->GetDamage();
    int nProjectilesPerShot = pWeapon->GetBulletsPerShot(false);

    if (!m_bMelee && nProjectilesPerShot > 0)
        nProjectilesPerShot = SDK::AttribHookValue(nProjectilesPerShot, "mult_bullets_per_shot", pWeapon);
    else
        nProjectilesPerShot = 1;

    flDamage *= static_cast<float>(nProjectilesPerShot);
    const float flBaseDamage = flDamage;

    if (bRapidFire)
    {
        flDamage *= kRapidCritDuration / flFireRate;
        if (flDamage * kCritMultiplier > flBucketCap)
            flDamage = flBucketCap / kCritMultiplier;
    }

    const float flMult = ComputeCritMult(iCritChecks, iCritSeedRequests, m_bMelee);
    const float flCost = flDamage * kCritMultiplier;

    const int iPotentialCrits = static_cast<int>(
        (std::max(flBucketCap, flBucket) - flBaseDamage) /
        (kCritMultiplier * flDamage / (m_bMelee ? 2.0f : 1.0f) - flBaseDamage)
        );

    int iAvailableCrits = 0;
    {
        int iTestShots = iCritChecks;
        int iTestCrits = iCritSeedRequests;
        float flTestBucket = flBucket;

        for (int i = 0; i < kBucketAttempts; i++)
        {
            ++iTestShots;
            ++iTestCrits;

            const float flTestMult = ComputeCritMult(iTestShots, iTestCrits, m_bMelee);

            if (flTestBucket < flBucketCap)
                flTestBucket = std::min(flTestBucket + flBaseDamage, flBucketCap);

            flTestBucket -= flCost * flTestMult;
            if (flTestBucket < 0.0f)
                break;

            ++iAvailableCrits;
        }
    }

    int iNextCrit = 0;
    if (iAvailableCrits != iPotentialCrits)
    {
        int iTestShots = iCritChecks;
        int iTestCrits = iCritSeedRequests;
        float flTestBucket = flBucket;
        float flTickBase = I::GlobalVars->curtime;
        float flLastRapidFireCritCheckTime = pWeapon->m_flLastRapidFireCritCheckTime();

        for (int i = 0; i < kBucketAttempts; i++)
        {
            int iCrits = 0;
            {
                int iTestShots2 = iTestShots;
                int iTestCrits2 = iTestCrits;
                float flTestBucket2 = flTestBucket;

                for (int j = 0; j < kBucketAttempts; j++)
                {
                    ++iTestShots2;
                    ++iTestCrits2;

                    const float flTestMult = ComputeCritMult(iTestShots2, iTestCrits2, m_bMelee);

                    if (flTestBucket2 < flBucketCap)
                        flTestBucket2 = std::min(flTestBucket2 + flBaseDamage, flBucketCap);

                    flTestBucket2 -= flCost * flTestMult;
                    if (flTestBucket2 < 0.0f)
                        break;

                    ++iCrits;
                }
            }

            if (iAvailableCrits < iCrits)
                break;

            if (!bRapidFire)
            {
                ++iTestShots;
            }
            else
            {
                flTickBase += std::ceilf(flFireRate / TICK_INTERVAL) * TICK_INTERVAL;
                if (flTickBase >= flLastRapidFireCritCheckTime + 1.0f || (!i && flTestBucket == flBucketCap))
                {
                    ++iTestShots;
                    flLastRapidFireCritCheckTime = flTickBase;
                }
            }

            if (flTestBucket < flBucketCap)
                flTestBucket = std::min(flTestBucket + flBaseDamage, flBucketCap);

            ++iNextCrit;
        }
    }

    m_flDamage = flBaseDamage;
    m_flCost = flCost * flMult;
    m_iPotentialCrits = iPotentialCrits;
    m_iAvailableCrits = iAvailableCrits;
    m_iNextCrit = iNextCrit;
}

void CCritHack::UpdateInfo(CTFPlayer* pLocal, CTFWeaponBase* pWeapon)
{
    UpdateWeaponInfo(pLocal, pWeapon);

    m_bCritBanned = false;
    m_flDamageTilFlip = 0.0f;

    if (!m_bMelee)
    {
        const float flNormalizedDamage = m_iCritDamage / kCritMultiplier;
        const float flCritChance = m_flCritChance + 0.1f;

        if (m_iRangedDamage && m_iCritDamage)
        {
            const float flObservedCritChance =
                flNormalizedDamage / (flNormalizedDamage + m_iRangedDamage - m_iCritDamage);
            m_bCritBanned = flObservedCritChance > flCritChance;
        }

        if (m_bCritBanned)
        {
            m_flDamageTilFlip =
                flNormalizedDamage / flCritChance + flNormalizedDamage * 2.0f - m_iRangedDamage;
        }
        else
        {
            m_flDamageTilFlip =
                kCritMultiplier *
                (flNormalizedDamage - flCritChance * (flNormalizedDamage + m_iRangedDamage - m_iCritDamage)) /
                (flCritChance - 1.0f);
        }
    }

    if (auto pResource = H::Entities.GetResource())
    {
        m_iResourceDamage = pResource->m_iDamage(I::EngineClient->GetLocalPlayer());


        m_iDesyncDamage = m_iRangedDamage + m_iMeleeDamage - m_iResourceDamage;
    }
}

bool CCritHack::WeaponCanCrit(CTFWeaponBase* pWeapon, bool bWeaponOnly)
{
    if (!pWeapon)
        return false;

    if (!bWeaponOnly && !pWeapon->AreRandomCritsEnabled())
        return false;

    if (SDK::AttribHookValue(1.0f, "mult_crit_chance", pWeapon) <= 0.0f)
        return false;

    switch (pWeapon->GetWeaponID())
    {
    case TF_WEAPON_PDA:
    case TF_WEAPON_PDA_ENGINEER_BUILD:
    case TF_WEAPON_PDA_ENGINEER_DESTROY:
    case TF_WEAPON_PDA_SPY:
    case TF_WEAPON_PDA_SPY_BUILD:
    case TF_WEAPON_BUILDER:
    case TF_WEAPON_INVIS:
    case TF_WEAPON_JAR_MILK:
    case TF_WEAPON_LUNCHBOX:
    case TF_WEAPON_BUFF_ITEM:
    case TF_WEAPON_FLAME_BALL:
    case TF_WEAPON_ROCKETPACK:
    case TF_WEAPON_JAR_GAS:
    case TF_WEAPON_LASER_POINTER:
    case TF_WEAPON_MEDIGUN:
    case TF_WEAPON_SNIPERRIFLE:
    case TF_WEAPON_SNIPERRIFLE_DECAP:
    case TF_WEAPON_SNIPERRIFLE_CLASSIC:
    case TF_WEAPON_COMPOUND_BOW:
    case TF_WEAPON_JAR:
    case TF_WEAPON_KNIFE:
    case TF_WEAPON_PASSTIME_GUN:
        return false;

    default:
        return true;
    }
}

void CCritHack::Reset()
{
    m_iCritDamage = 0;
    m_iRangedDamage = 0;
    m_iMeleeDamage = 0;
    m_iResourceDamage = 0;
    m_iDesyncDamage = 0;

    m_bCritBanned = false;
    m_flDamageTilFlip = 0.0f;

    m_mHealthHistory.clear();


}

int CCritHack::GetCritRequest(CUserCmd* pCmd, CTFWeaponBase* pWeapon)
{
    const bool bCanCrit = (m_iAvailableCrits > 0) && !m_bCritBanned;
    bool bPressed = Vars::CritHack::ForceCrits.Value;

    if (Vars::CritHack::AlwaysMeleeCrit.Value && m_bMelee
        && (Vars::Aimbot::General::AutoShoot.Value
            ? (pCmd->buttons & IN_ATTACK) && !(G::OriginalCmd.buttons & IN_ATTACK)
            : Vars::Aimbot::General::AimType.Value)
        && G::AimTarget.m_iEntIndex)
    {
        auto pEntity = I::ClientEntityList->GetClientEntity(G::AimTarget.m_iEntIndex)->As<CBaseEntity>();
        if (pEntity && pEntity->IsPlayer())
            bPressed = true;
    }

    const bool bSkip = Vars::CritHack::AvoidRandomCrits.Value;
    const bool bDesync = CommandToSeed(pCmd->command_number) == pWeapon->m_iCurrentSeed();

    if (bCanCrit && bPressed)
        return CritRequestEnum::Crit;

    if (bSkip || bDesync)
        return CritRequestEnum::Skip;

    return CritRequestEnum::Any;
}

void CCritHack::Run(CTFPlayer* pLocal, CTFWeaponBase* pWeapon, CUserCmd* pCmd)
{
    if (!pWeapon || !pLocal->IsAlive() || pLocal->IsAGhost() || !I::EngineClient->IsInGame())
        return;

    UpdateInfo(pLocal, pWeapon);

    if (pLocal->IsCritBoosted() || pWeapon->m_flCritTime() > I::GlobalVars->curtime || !WeaponCanCrit(pWeapon))
        return;

    if (pWeapon->GetWeaponID() == TF_WEAPON_MINIGUN && (pCmd->buttons & IN_ATTACK))
        pCmd->buttons &= ~IN_ATTACK2;

    bool bAttacking = G::Attacking  || F::Ticks.m_bDoubletap || F::Ticks.m_bSpeedhack;

    if (m_bMelee)
    {
        bAttacking = G::CanPrimaryAttack && (pCmd->buttons & IN_ATTACK);
        if (!bAttacking && pWeapon->GetWeaponID() == TF_WEAPON_FISTS)
            bAttacking = G::CanPrimaryAttack && (pCmd->buttons & IN_ATTACK2);
    }
    else if (pWeapon->GetWeaponID() == TF_WEAPON_MINIGUN && !(G::LastUserCmd->buttons & IN_ATTACK))
    {
        bAttacking = false;
    }
    else if (!bAttacking)
    {
        switch (pWeapon->GetWeaponID())
        {
        case TF_WEAPON_ROCKETLAUNCHER:
        case TF_WEAPON_ROCKETLAUNCHER_DIRECTHIT:
            if (pWeapon->IsInReload() && G::CanPrimaryAttack && SDK::AttribHookValue(0, "can_overload", pWeapon))
            {
                const int iClip1 = pWeapon->m_iClip1();
                if (pWeapon->m_bRemoveable() && iClip1 > 0)
                    bAttacking = true;
                else if (iClip1 >= pWeapon->GetMaxClip1() ||
                    (iClip1 > 0 && pLocal->GetAmmoCount(pWeapon->m_iPrimaryAmmoType()) == 0))
                    bAttacking = true;
            }
            break;
        }
    }

    if (!bAttacking || (pWeapon->IsRapidFire() && I::GlobalVars->curtime < pWeapon->m_flLastRapidFireCritCheckTime() + 1.0f))
        return;

    const int iRequest = GetCritRequest(pCmd, pWeapon);
    if (iRequest == CritRequestEnum::Any)
        return;

    if (!Vars::Misc::Game::AntiCheatCompatibility.Value)
    {
        if (const int iCommand = GetCritCommand(pWeapon, pCmd->command_number, iRequest == CritRequestEnum::Crit))
        {
            pCmd->command_number = iCommand;
            pCmd->random_seed = MD5_PseudoRandom(iCommand) & std::numeric_limits<int>::max();
        }
    }
    else if (Vars::Misc::Game::AntiCheatCritHack.Value)
    {
        if (!IsCritCommand(pCmd->command_number, pWeapon, iRequest == CritRequestEnum::Crit, false))
        {
            pCmd->buttons &= ~IN_ATTACK;
            pCmd->viewangles = G::OriginalCmd.viewangles;
            G::PSilentAngles = false;
        }
    }
}

int CCritHack::PredictCmdNum(CTFPlayer* pLocal, CTFWeaponBase* pWeapon, CUserCmd* pCmd)
{
    auto getCmdNum = [&](int iCommandNumber)
        {
            if (!pWeapon || !pLocal->IsAlive() || !I::EngineClient->IsInGame() ||
                Vars::Misc::Game::AntiCheatCompatibility.Value ||
                pLocal->IsCritBoosted() ||
                pWeapon->m_flCritTime() > I::GlobalVars->curtime ||
                !WeaponCanCrit(pWeapon))
            {
                return iCommandNumber;
            }

            UpdateInfo(pLocal, pWeapon);

            if (pWeapon->IsRapidFire() && I::GlobalVars->curtime < pWeapon->m_flLastRapidFireCritCheckTime() + 1.0f)
                return iCommandNumber;

            const int iRequest = GetCritRequest(pCmd, pWeapon);
            if (iRequest == CritRequestEnum::Any)
                return iCommandNumber;

            if (const int iCommand = GetCritCommand(pWeapon, iCommandNumber, iRequest == CritRequestEnum::Crit))
                return iCommand;

            return iCommandNumber;
        };

    static int s_iCachedCmdNumber = 0;
    static int s_iLastInputCmd = 0;

    if (pCmd->command_number != s_iLastInputCmd)
    {
        s_iCachedCmdNumber = getCmdNum(pCmd->command_number);
        s_iLastInputCmd = pCmd->command_number;
    }

    return s_iCachedCmdNumber;
}

void CCritHack::Event(IGameEvent* pEvent, uint32_t uHash, CTFPlayer* pLocal)
{
    switch (uHash)
    {
    case FNV1A::Hash32Const("player_hurt"):
    {
        if (!pLocal)
            break;

        const int iVictim = I::EngineClient->GetPlayerForUserID(pEvent->GetInt("userid"));
        const int iAttacker = I::EngineClient->GetPlayerForUserID(pEvent->GetInt("attacker"));
        const bool bCrit = pEvent->GetBool("crit") || pEvent->GetBool("minicrit");
        int iDamage = pEvent->GetInt("damageamount");
        int iHealth = pEvent->GetInt("health");
        const int iWeaponID = pEvent->GetInt("weaponid");

        if (m_mHealthHistory.contains(iVictim))
        {
            auto& tHistory = m_mHealthHistory[iVictim];
            auto pVictim = I::ClientEntityList->GetClientEntity(iVictim)->As<CTFPlayer>();

            if (!iHealth)
            {
                iDamage = std::min(iDamage, tHistory.m_iNewHealth);
            }
            else if (pVictim && (pVictim->m_bFeignDeathReady() || pVictim->InCond(TF_COND_FEIGN_DEATH)))
            {

                int iOldHealth =
                    (tHistory.m_mHistory.contains(iHealth)
                        ? tHistory.m_mHistory[iHealth].m_iOldHealth
                        : tHistory.m_iNewHealth) %
                    32768;

                if (iHealth > iOldHealth)
                {
                    for (auto& [_, tOldHealth] : tHistory.m_mHistory)
                    {
                        const int iOldHealth2 = tOldHealth.m_iOldHealth % 32768;
                        if (iOldHealth2 > iHealth)
                            iOldHealth = iHealth > iOldHealth ? iOldHealth2 : std::min(iOldHealth, iOldHealth2);
                    }
                }

                iDamage = std::clamp(iOldHealth - iHealth, 0, iDamage);
            }
        }

        if (iHealth)
            StoreHealthHistory(iVictim, iHealth);

        if (iVictim == iAttacker || iAttacker != I::EngineClient->GetLocalPlayer())
            break;

        if (auto pGameRules = I::TFGameRules())
        {
            auto pMatchDesc = pGameRules->GetMatchGroupDescription();
            if (pMatchDesc && pGameRules->m_iRoundState() != GR_STATE_RND_RUNNING)
            {
                switch (pMatchDesc->m_eMatchType)
                {
                case MATCH_TYPE_COMPETITIVE:
                case MATCH_TYPE_CASUAL:
                    return;
                default:
                    break;
                }
            }
        }



        CTFWeaponBase* pWeapon = nullptr;

        for (int i = 0; i < MAX_WEAPONS; i++)
        {
            auto pWeapon2 = pLocal->GetWeaponFromSlot(i);
            if (!pWeapon2 || pWeapon2->GetWeaponID() != iWeaponID)
                continue;

            pWeapon = pWeapon2;
            break;
        }

        if (!pWeapon || pWeapon->GetSlot() != SLOT_MELEE)
        {
            m_iRangedDamage += iDamage;
            if (bCrit && !pLocal->IsCritBoosted())
                m_iCritDamage += iDamage;
        }
        else
        {
            m_iMeleeDamage += iDamage;
        }

        break;
    }
    case FNV1A::Hash32Const("scorestats_accumulated_update"):
    case FNV1A::Hash32Const("mvm_reset_stats"):
        m_iRangedDamage = 0;
        m_iCritDamage = 0;
        m_iMeleeDamage = 0;
        break;
    case FNV1A::Hash32Const("client_beginconnect"):
    case FNV1A::Hash32Const("client_disconnect"):
    case FNV1A::Hash32Const("game_newmap"):
        Reset();
        break;
    default:
        break;
    }
}

void CCritHack::Store()
{
    for (int n = 1; n <= I::EngineClient->GetMaxClients(); n++)
    {
        auto pPlayer = I::ClientEntityList->GetClientEntity(n)->As<CTFPlayer>();
        if (pPlayer && pPlayer->IsAlive() && !pPlayer->IsAGhost())
            StoreHealthHistory(pPlayer->entindex(), pPlayer->m_iHealth());
    }
}

void CCritHack::StoreHealthHistory(int iIndex, int iHealth, bool bDamage)
{
    const bool bContains = m_mHealthHistory.contains(iIndex);
    auto& tHistory = m_mHealthHistory[iIndex];

    if (!bContains)
    {
        tHistory = { iHealth, iHealth };
    }
    else if (iHealth != tHistory.m_iNewHealth)
    {
        const int key = iHealth % 32768;
        const int fallbackOld = tHistory.m_iNewHealth;

        if (bDamage && tHistory.m_mHistory.contains(key))
            tHistory.m_iOldHealth = std::max(tHistory.m_mHistory[key].m_iOldHealth, iHealth);
        else
            tHistory.m_iOldHealth = std::max(fallbackOld, iHealth);

        tHistory.m_iNewHealth = iHealth;
    }

    const int bucketKey = iHealth % 32768;
    const float now = static_cast<float>(SDK::PlatFloatTime());

    tHistory.m_mHistory[bucketKey] = { tHistory.m_iOldHealth, now };

    while (tHistory.m_mHistory.size() > 3)
    {
        auto it = std::min_element(
            tHistory.m_mHistory.begin(),
            tHistory.m_mHistory.end(),
            [](const auto& a, const auto& b)
            {
                return a.second.m_flTime < b.second.m_flTime;
            });

        if (it == tHistory.m_mHistory.end())
            break;

        tHistory.m_mHistory.erase(it);
    }
}

#ifdef SERVER_CRIT_DATA
MAKE_SIGNATURE(CTFGameStats_FindPlayerStats, "server.dll", "4C 8B C1 48 85 D2 75", 0x0);
MAKE_SIGNATURE(UTIL_PlayerByIndex, "server.dll", "48 83 EC ? 8B D1 85 C9 7E ? 48 8B 05", 0x0);

static void* pCTFGameStats = nullptr;
MAKE_HOOK(CTFGameStats_FindPlayerStats, S::CTFGameStats_FindPlayerStats(), void*,
    void* rcx, CBasePlayer* pPlayer)
{
    pCTFGameStats = rcx;
    return CALL_ORIGINAL(rcx, pPlayer);
}
#endif

static void DrawCritGradientBar(int x, int y, int w, int h, float flRatio, Color_t tColorTop, Color_t tColorBottom, bool bGlow = true)
{
    if (flRatio <= 0.f)
        return;

    int iBarWidth = static_cast<int>(w * std::clamp(flRatio, 0.f, 1.f));
    if (iBarWidth <= 0)
        return;


    if (bGlow && flRatio > 0.1f)
    {
        Color_t tGlow = tColorTop;
        tGlow.a = static_cast<byte>(40 * flRatio);
        H::Draw.FillRect(x - 2, y - 2, iBarWidth + 4, h + 4, tGlow);
    }


    for (int i = 0; i < h; i++)
    {
        float flGradientRatio = static_cast<float>(i) / std::max(h - 1, 1);
        Color_t tSliceColor = {
            static_cast<byte>(tColorTop.r + (tColorBottom.r - tColorTop.r) * flGradientRatio),
            static_cast<byte>(tColorTop.g + (tColorBottom.g - tColorTop.g) * flGradientRatio),
            static_cast<byte>(tColorTop.b + (tColorBottom.b - tColorTop.b) * flGradientRatio),
            255
        };
        H::Draw.FillRect(x, y + i, iBarWidth, 1, tSliceColor);
    }


    if (iBarWidth > 2)
    {
        Color_t tHighlight = { 255, 255, 255, 60 };
        H::Draw.FillRect(x, y, iBarWidth, 1, tHighlight);
    }
}

void CCritHack::Draw(CTFPlayer* pLocal)
{
    if (!(Vars::Menu::Indicators.Value & Vars::Menu::IndicatorsEnum::CritHack) || !I::EngineClient->IsInGame())
        return;

    auto pWeapon = H::Entities.GetWeapon();
    if (!pWeapon || !pLocal->IsAlive() || pLocal->IsAGhost()
        || !WeaponCanCrit(pWeapon, true))
        return;

    const DragBox_t critPos = Vars::Menu::CritsDisplay.Value;
    const auto& fFont = H::Fonts.GetFont(FONT_INDICATORS);
    const int nTall = fFont.m_nTall + H::Draw.Scale(1);

    if (!pWeapon->AreRandomCritsEnabled())
    {
        H::Draw.StringOutlined(fFont, critPos.x, critPos.y + 2, Vars::Colors::IndicatorTextBad.Value, { 0, 0, 0, 180 }, ALIGN_TOP, "Random crits disabled");
        return;
    }

    float flTickBase = TICKS_TO_TIME(pLocal->m_nTickBase());


    const int iWidth = H::Draw.Scale(120, Scale_Round);
    const int iHeight = H::Draw.Scale(14, Scale_Round);
    const int iCenterX = critPos.x;
    const int iBoxX = iCenterX - iWidth / 2;
    const int iBoxY = critPos.y + fFont.m_nTall + H::Draw.Scale(6);

    bool bCritReady = m_iAvailableCrits > 0 && !m_bCritBanned;
    bool bCritBanned = m_bCritBanned;


    Color_t tBarTop, tBarBottom, tTextColor;
    if (bCritReady)
    {
        tBarTop = { 100, 255, 100, 255 };
        tBarBottom = { 50, 180, 50, 255 };
        tTextColor = Vars::Menu::Theme::Active.Value;
    }
    else if (bCritBanned)
    {
        tBarTop = { 255, 100, 100, 255 };
        tBarBottom = { 180, 50, 50, 255 };
        tTextColor = { 255, 100, 100, 255 };
    }
    else
    {
        tBarTop = { 255, 200, 100, 255 };
        tBarBottom = { 200, 140, 50, 255 };
        tTextColor = Vars::Menu::Theme::Active.Value;
    }


    if (m_iPotentialCrits > 0)
    {
        int iCrits = m_iAvailableCrits;
        std::string sLabel = std::to_string(iCrits);
        if (iCrits == kBucketAttempts)
            sLabel += "+";
        sLabel += " / ";
        sLabel += std::to_string(m_iPotentialCrits);
        sLabel += " crits";

        H::Draw.StringOutlined(fFont, iCenterX, critPos.y + 2, tTextColor, { 0, 0, 0, 180 }, ALIGN_TOP, sLabel.c_str());
    }
    else
    {
        H::Draw.StringOutlined(fFont, iCenterX, critPos.y + 2, tTextColor, { 0, 0, 0, 180 }, ALIGN_TOP, "0 crits");
    }


    Color_t tBgColor = { 20, 20, 25, 220 };
    H::Draw.FillRoundRect(iBoxX - 3, iBoxY - 3, iWidth + 6, iHeight + 6, H::Draw.Scale(4, Scale_Round), tBgColor, 16);


    Color_t tOutline = { 60, 60, 70, 255 };
    H::Draw.LineRoundRect(iBoxX - 1, iBoxY - 1, iWidth + 2, iHeight + 2, H::Draw.Scale(3, Scale_Round), tOutline, 16);


    if (m_iPotentialCrits > 0)
    {
        float flRatio = static_cast<float>(m_iAvailableCrits) / m_iPotentialCrits;

        static float flLerpRatio = 0.f;
        float flLerpSpeed = std::min(I::GlobalVars->frametime * 12.f, 1.f);
        flLerpRatio = Math::RemapVal(flLerpSpeed, 0.f, 1.f, flLerpRatio, flRatio);

        H::Draw.StartClipping(iBoxX, iBoxY, iWidth, iHeight);
        DrawCritGradientBar(iBoxX, iBoxY, iWidth, iHeight, flLerpRatio, tBarTop, tBarBottom, bCritReady);
        H::Draw.EndClipping();
    }

    int yOffset = iBoxY + iHeight + H::Draw.Scale(6);

    if (Vars::Misc::Game::AntiCheatCompatibility.Value)
    {
        H::Draw.StringOutlined(fFont, critPos.x, yOffset, Vars::Colors::IndicatorTextBad.Value, { 0, 0, 0, 180 }, ALIGN_TOP, "Anticheat mode");
        yOffset += nTall;
    }

    if (pLocal->IsCritBoosted())
    {
        H::Draw.StringOutlined(fFont, critPos.x, yOffset, { 100, 200, 255, 255 }, { 0, 0, 0, 180 }, ALIGN_TOP, "CRIT BOOSTED");
        yOffset += nTall;
    }
    else if (pWeapon->m_flCritTime() > flTickBase)
    {
        float flTime = pWeapon->m_flCritTime() - flTickBase;
        H::Draw.StringOutlined(fFont, critPos.x, yOffset, { 100, 200, 255, 255 }, { 0, 0, 0, 180 }, ALIGN_TOP, std::format("Streaming {:.1f}s", flTime).c_str());
        yOffset += nTall;
    }
    else if (!m_bCritBanned)
    {
        if (m_iPotentialCrits > 0 && m_iAvailableCrits == 0)
        {
            int iShots = m_iNextCrit;
            std::string sLabel = "Next in ";
            sLabel += std::to_string(iShots);
            if (iShots == kBucketAttempts)
                sLabel += "+";
            sLabel += iShots != 1 ? " shots" : " shot";

            H::Draw.StringOutlined(fFont, critPos.x, yOffset, { 255, 200, 100, 255 }, { 0, 0, 0, 180 }, ALIGN_TOP, sLabel.c_str());
            yOffset += nTall;
        }
    }
    else
    {
        H::Draw.StringOutlined(fFont, critPos.x, yOffset, { 255, 100, 100, 255 }, { 0, 0, 0, 180 }, ALIGN_TOP, std::format("Need {} dmg", static_cast<int>(ceilf(m_flDamageTilFlip))).c_str());
        yOffset += nTall;
    }

    if (m_flDamageTilFlip && !m_bCritBanned)
    {
        H::Draw.StringOutlined(fFont, critPos.x, yOffset, { 100, 255, 100, 255 }, { 0, 0, 0, 180 }, ALIGN_TOP, std::format("{} dmg banked", static_cast<int>(floorf(m_flDamageTilFlip))).c_str());
        yOffset += nTall;
    }

    if (m_iDesyncDamage)
    {
        auto tColor = m_iDesyncDamage < 0
            ? Vars::Menu::Theme::Active.Value.Lerp(Vars::Colors::IndicatorTextMid.Value, std::min(fabsf(m_iDesyncDamage) / 100, 1.f))
            : Vars::Colors::IndicatorTextBad.Value;
        H::Draw.StringOutlined(fFont, critPos.x, yOffset, tColor, { 0, 0, 0, 180 }, ALIGN_TOP, std::format("{}{} desync", m_iDesyncDamage > 0 ? "+" : "", m_iDesyncDamage).c_str());
        yOffset += nTall;
    }

    if (Vars::Debug::Info.Value)
    {
        H::Draw.StringOutlined(fFont, critPos.x, yOffset, Vars::Menu::Theme::Active.Value, { 0, 0, 0, 180 }, ALIGN_TOP, std::format("RangedDamage: {}, CritDamage: {}", m_iRangedDamage, m_iCritDamage).c_str());
        yOffset += nTall * 2;
        H::Draw.StringOutlined(fFont, critPos.x, yOffset, Vars::Menu::Theme::Active.Value, { 0, 0, 0, 180 }, ALIGN_TOP, std::format("Bucket: {:.2f}, Shots: {}, Crits: {}", pWeapon->m_flCritTokenBucket(), pWeapon->m_nCritChecks(), pWeapon->m_nCritSeedRequests()).c_str());
        yOffset += nTall * 2;
        H::Draw.StringOutlined(fFont, critPos.x, yOffset, Vars::Menu::Theme::Active.Value, { 0, 0, 0, 180 }, ALIGN_TOP, std::format("Damage: {:.0f}, Cost: {:.2f}", m_flDamage, m_flCost).c_str());
        yOffset += nTall;
        H::Draw.StringOutlined(fFont, critPos.x, yOffset, Vars::Menu::Theme::Active.Value, { 0, 0, 0, 180 }, ALIGN_TOP, std::format("CritChance: {:.2f} ({:.2f})", m_flCritChance, m_flCritChance + 0.1f).c_str());
    }
}
