#include "NoSpreadHitscan.h"

#include "../../Ticks/Ticks.h"
#include <regex>
#include <numeric>

#pragma warning(disable: 4305)

static const Vector g_vecFixedWpnSpreadPellets[] =
{
	Vector(0,0,0),
	Vector(1,0,0),
	Vector(-1,0,0),
	Vector(0,-1,0),
	Vector(0,1,0),
	Vector(0.85,-0.85,0),
	Vector(0.85,0.85,0),
	Vector(-0.85,-0.85,0),
	Vector(-0.85,0.85,0),
	Vector(0,0,0),
};

static const Vector g_vecFixedWpnSpreadPelletsWideLarge[] =
{
	Vector(0.f, 0.f, 0.f),
	Vector(-0.5f, 0.f, 0.f),
	Vector(-1.f, 0.f, 0.f),
	Vector(0.5f, 0.f, 0.f),
	Vector(1.f, 0.f, 0.f),

	Vector(0.f, 0.5f, 0.f),
	Vector(-0.5f, 0.5f, 0.f),
	Vector(-1.f, 0.5f, 0.f),
	Vector(0.5f, 0.5f, 0.f),
	Vector(1.f, 0.5f, 0.f),

	Vector(0.f, -0.5f, 0.f),
	Vector(-0.5f, -0.5f, 0.f),
	Vector(-1.f, -0.5f, 0.f),
	Vector(0.5f, -0.5f, 0.f),
	Vector(1.f, -0.5f, 0.f),
};

MAKE_SIGNATURE(CTFWeaponBaseGun_GetWeaponSpread, "client.dll", "48 89 5C 24 ? 57 48 83 EC ? 4C 63 91", 0x0);

void CNoSpreadHitscan::Reset()
{
	m_bWaitingForPlayerPerf = false;
	m_flServerTime = 0.f;
	m_vTimeDeltas.clear();
	m_dTimeDelta = 0.0;

	m_iSeed = 0;
	m_flMantissaStep = 0.f;

	m_bSynced = false;
}

SeedPanelState_t CNoSpreadHitscan::GetSeedPanelState() const
{
	SeedPanelState_t out{};
	out.bActive = m_bSynced != 0;
	out.flServerTime = m_flServerTime;
	out.flMantissaStep = m_flMantissaStep;
	out.bSynced = m_bSynced != 0;
	return out;
}

bool CNoSpreadHitscan::ShouldRun(CTFPlayer* pLocal, CTFWeaponBase* pWeapon, bool bCreateMove)
{
	if (G::PrimaryWeaponType != EWeaponType::HITSCAN
		|| (bCreateMove ? pWeapon->GetWeaponSpread() : S::CTFWeaponBaseGun_GetWeaponSpread.Call<float>(pWeapon)) <= 0.f)
		return false;

	return bCreateMove ? G::Attacking == 1 : true;
}

int CNoSpreadHitscan::GetSeed(CUserCmd* pCmd)
{
	static auto sv_usercmd_custom_random_seed = U::ConVars.FindVar("sv_usercmd_custom_random_seed");
	if (!sv_usercmd_custom_random_seed->GetBool())
		return pCmd->random_seed & 255;

	double dFloatTime = SDK::PlatFloatTime() + m_dTimeDelta;
	float flTime = float(dFloatTime * 1000.0);
	return *reinterpret_cast<int*>((char*)&flTime) & 255;
}

float CNoSpreadHitscan::CalcMantissaStep(float flV)
{

	float flNextValue = std::nextafter(flV, std::numeric_limits<float>::infinity());
	float flMantissaStep = (flNextValue - flV) * 1000;


	return powf(2, ceilf(logf(flMantissaStep) / logf(2)));
}

std::string CNoSpreadHitscan::GetFormat(int iServerTime)
{
	int iDays = iServerTime / 86400;
	int iHours = iServerTime / 3600 % 24;
	int iMinutes = iServerTime / 60 % 60;
	int iSeconds = iServerTime % 60;

	if (iDays)
		return std::format("{}d {}h", iDays, iHours);
	else if (iHours)
		return std::format("{}h {} min", iHours, iMinutes);
	else
		return std::format("{} min {}s", iMinutes, iSeconds);
}

void CNoSpreadHitscan::AskForPlayerPerf()
{
	if (!Vars::Aimbot::General::NoSpread.Value || !I::EngineClient->IsInGame())
		return Reset();

	if (G::Choking)
		return;

	static Timer tTimer = {};
	if (!m_bWaitingForPlayerPerf ? tTimer.Run(Vars::Aimbot::General::NoSpreadInterval.Value) : tTimer.Run(Vars::Aimbot::General::NoSpreadBackupInterval.Value))
	{
		I::ClientState->SendStringCmd("playerperf");
		m_bWaitingForPlayerPerf = true;
		m_dRequestTime = SDK::PlatFloatTime();
	}
}

bool CNoSpreadHitscan::ParsePlayerPerf(const std::string& sMsg)
{
	if (!Vars::Aimbot::General::NoSpread.Value)
		return false;

	std::smatch match; std::regex_match(sMsg, match, std::regex(R"((\d+.\d+)\s\d+\s\d+\s\d+.\d+\s\d+.\d+\svel\s\d+.\d+)"));

	if (match.size() == 2)
	{
		m_bWaitingForPlayerPerf = false;


		float flNewServerTime = std::stof(match[1].str());
		if (flNewServerTime < m_flServerTime)
			return true;

		bool bLoopback = SDK::IsLoopback();

		m_flServerTime = flNewServerTime;

		if (bLoopback)
			m_dTimeDelta = 0.f;
		else
		{
			m_vTimeDeltas.push_back(m_flServerTime - m_dRequestTime + TICKS_TO_TIME(1));
			while (!m_vTimeDeltas.empty() && m_vTimeDeltas.size() > Vars::Aimbot::General::NoSpreadAverage.Value)
				m_vTimeDeltas.pop_front();
			m_dTimeDelta = std::reduce(m_vTimeDeltas.begin(), m_vTimeDeltas.end()) / m_vTimeDeltas.size();
		}
		m_dTimeDelta += TICKS_TO_TIME(Vars::Aimbot::General::NoSpreadOffset.Value);

		float flMantissaStep = CalcMantissaStep(m_flServerTime);
		m_bSynced = flMantissaStep >= 1.f || bLoopback;


		m_flMantissaStep = flMantissaStep;

		return true;
	}

	return std::regex_match(sMsg, std::regex(R"(\d+.\d+\s\d+\s\d+)"));
}

static bool IsFixedWeaponSpreadEnabled(CTFWeaponBase* pWeapon)
{
	static auto tf_use_fixed_weaponspreads = U::ConVars.FindVar("tf_use_fixed_weaponspreads");
	if (tf_use_fixed_weaponspreads)
	{
		bool bFixedSpread = tf_use_fixed_weaponspreads->GetBool();
		const auto pMatchDesc = I::TFGameRules()->GetMatchGroupDescription();
		if (pMatchDesc)
			bFixedSpread = pMatchDesc->m_bFixedWeaponSpread;

		if (pWeapon && !bFixedSpread)
		{
			int iFixedSpread = SDK::AttribHookValue(0, "fixed_shot_pattern", pWeapon);
			if (iFixedSpread)
				return true;
		}
		return bFixedSpread;
	}
	return false;
}

void CNoSpreadHitscan::Run(CTFPlayer* pLocal, CTFWeaponBase* pWeapon, CUserCmd* pCmd)
{
	if (!ShouldRun(pLocal, pWeapon, true) || Vars::Aimbot::General::AimType.Value == Vars::Aimbot::General::AimTypeEnum::Off)
		return;

	m_iSeed = GetSeed(pCmd);
#ifdef SEEDPRED_DEBUG
	SDK::Output("CNoSpreadHitscan::Run", std::format("{}: {}", SDK::PlatFloatTime() + m_dTimeDelta, m_iSeed).c_str(), { 255, 0, 0 });
#endif

	if (!m_bSynced)
		return;


	float flSpread = pWeapon->GetWeaponSpread();
	int iBulletsPerShot = pWeapon->GetBulletsPerShot();
	float flFireRate = std::ceilf(pWeapon->GetFireRate() / TICK_INTERVAL) * TICK_INTERVAL;

	bool bFixedSpread = (pWeapon->GetDamageType() & DMG_BUCKSHOT) && (iBulletsPerShot > 1) && IsFixedWeaponSpreadEnabled(pWeapon);

	std::vector<Vec3> vBulletCorrections = {};
	Vec3 vAverageSpread = {};
	for (int iBullet = 0; iBullet < iBulletsPerShot; iBullet++)
	{
		SDK::RandomSeed(m_iSeed + iBullet);

		float x = 0.f;
		float y = 0.f;

		if (bFixedSpread)
		{
			if (iBulletsPerShot >= 15)
			{
				int iSpread = iBullet;
				while (iSpread >= ARRAYSIZE(g_vecFixedWpnSpreadPelletsWideLarge))
					iSpread -= ARRAYSIZE(g_vecFixedWpnSpreadPelletsWideLarge);

				x = g_vecFixedWpnSpreadPelletsWideLarge[iSpread].x + I::UniformRandomStream->RandomFloat(-0.07f, 0.07f);
				y = g_vecFixedWpnSpreadPelletsWideLarge[iSpread].y + I::UniformRandomStream->RandomFloat(-0.07f, 0.07f);
			}
			else
			{
				int iSpread = iBullet;
				while (iSpread >= ARRAYSIZE(g_vecFixedWpnSpreadPellets))
					iSpread -= ARRAYSIZE(g_vecFixedWpnSpreadPellets);

				float flScalar = 0.5f;
				x = g_vecFixedWpnSpreadPellets[iSpread].x * flScalar;
				y = g_vecFixedWpnSpreadPellets[iSpread].y * flScalar;
			}
		}
		else
		{
			float flVariance = 0.5f;
			if (iBullet == 0)
			{
				bool bAccuracyBonus = false;
				float flTimeSinceLastShot = I::GlobalVars->curtime - pWeapon->m_flLastFireTime();
				if (iBulletsPerShot > 1 && flTimeSinceLastShot > 0.25f)
					bAccuracyBonus = true;
				else if (iBulletsPerShot == 1 && flTimeSinceLastShot > 1.25f)
					bAccuracyBonus = true;

				if (bAccuracyBonus)
					flVariance = SDK::AttribHookValue(0.f, "mult_spread_scale_first_shot", pWeapon);
			}

			if (flVariance != 0.f)
			{
				x = SDK::RandomFloat(-flVariance, flVariance) + SDK::RandomFloat(-flVariance, flVariance);
				y = SDK::RandomFloat(-flVariance, flVariance) + SDK::RandomFloat(-flVariance, flVariance);
			}
			else
				x = y = 0;
		}

		Vec3 vForward, vRight, vUp; Math::AngleVectors(pCmd->viewangles, &vForward, &vRight, &vUp);
		Vec3 vFixedSpread = vForward + (vRight * x * flSpread) + (vUp * y * flSpread);
		vFixedSpread.Normalize();
		vAverageSpread += vFixedSpread;

		vBulletCorrections.push_back(vFixedSpread);
	}
	vAverageSpread /= static_cast<float>(iBulletsPerShot);

	const auto cFixedSpread = std::ranges::min_element(vBulletCorrections,
		[&](const Vec3& lhs, const Vec3& rhs)
		{
			return lhs.DistTo(vAverageSpread) < rhs.DistTo(vAverageSpread);
		});

	if (cFixedSpread == vBulletCorrections.end())
		return;

	Vec3 vFixedAngles = Math::VectorAngles(*cFixedSpread);

	pCmd->viewangles += pCmd->viewangles - vFixedAngles;
	Math::ClampAngles(pCmd->viewangles);

	G::SilentAngles = true;
}

void CNoSpreadHitscan::Draw(CTFPlayer* pLocal)
{
	if (!(Vars::Menu::Indicators.Value & Vars::Menu::IndicatorsEnum::SeedPrediction) || !Vars::Aimbot::General::NoSpread.Value || !pLocal->IsAlive())
		return;

	if (Vars::Menu::SeedPredictionStyle.Value != Vars::Menu::SeedPredictionStyleEnum::Simple)
		return;

	const DragBox_t dtPos = Vars::Menu::SeedPredictionDisplay.Value;
	const auto& fFont = H::Fonts.GetFont(FONT_INDICATORS);
	const int nTall = fFont.m_nTall + H::Draw.Scale(1);


	int iSizeX = H::Draw.Scale(130, Scale_Round);
	int iSizeY = H::Draw.Scale(50, Scale_Round);
	int iPosX = dtPos.x - iSizeX / 2;
	int iPosY = dtPos.y;


	Color_t tStatusColor = m_bSynced ? Color_t{ 100, 255, 100, 255 } : Color_t{ 255, 200, 100, 255 };
	Color_t tTextColor = Vars::Menu::Theme::Active.Value;


	Color_t tBgColor = { 20, 20, 25, 220 };
	H::Draw.FillRoundRect(iPosX - 4, iPosY - 4, iSizeX + 8, iSizeY + 8, H::Draw.Scale(5, Scale_Round), tBgColor, 16);


	Color_t tOutline = { 60, 60, 70, 255 };
	H::Draw.LineRoundRect(iPosX - 2, iPosY - 2, iSizeX + 4, iSizeY + 4, H::Draw.Scale(4, Scale_Round), tOutline, 16);


	int iBarH = H::Draw.Scale(4, Scale_Round);
	if (m_bSynced)
	{

		H::Draw.FillRoundRect(iPosX, iPosY, iSizeX, iBarH, H::Draw.Scale(2, Scale_Round), tStatusColor, 8);
	}
	else
	{

		static float flPulse = 0.f;
		flPulse = fmodf(flPulse + I::GlobalVars->frametime * 3.f, 6.28f);
		byte bAlpha = static_cast<byte>(180 + 75 * sinf(flPulse));
		Color_t tPulseColor = { tStatusColor.r, tStatusColor.g, tStatusColor.b, bAlpha };
		H::Draw.FillRoundRect(iPosX, iPosY, iSizeX, iBarH, H::Draw.Scale(2, Scale_Round), tPulseColor, 8);
	}

	int iTextY = iPosY + iBarH + H::Draw.Scale(6);


	H::Draw.StringOutlined(fFont, dtPos.x, iTextY, tTextColor, { 0, 0, 0, 180 }, ALIGN_TOP, "SEED PREDICTION");
	iTextY += nTall;


	const char* sStatus = m_bSynced ? "SYNCED" : "SYNCING...";
	H::Draw.StringOutlined(fFont, dtPos.x, iTextY, tStatusColor, { 0, 0, 0, 180 }, ALIGN_TOP, sStatus);
	iTextY += nTall;


	H::Draw.StringOutlined(fFont, dtPos.x, iTextY, { 180, 180, 180, 255 }, { 0, 0, 0, 180 }, ALIGN_TOP, std::format("Uptime: {}", GetFormat(static_cast<int>(m_flServerTime))).c_str());
	iTextY += nTall;


	Color_t tMantissaColor = m_flMantissaStep >= 1.f ? Color_t{ 100, 255, 100, 255 } : Color_t{ 255, 100, 100, 255 };
	H::Draw.StringOutlined(fFont, dtPos.x, iTextY, tMantissaColor, { 0, 0, 0, 180 }, ALIGN_TOP, std::format("Mantissa: {:.0f}", m_flMantissaStep).c_str());

	if (Vars::Debug::Info.Value)
	{
		iTextY += nTall;
		H::Draw.StringOutlined(fFont, dtPos.x, iTextY, { 150, 150, 150, 255 }, { 0, 0, 0, 180 }, ALIGN_TOP, std::format("Delta: {:.3f}", m_dTimeDelta).c_str());
	}
}
