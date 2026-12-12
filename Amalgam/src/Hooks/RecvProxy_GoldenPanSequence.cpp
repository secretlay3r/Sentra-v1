#include "../SDK/SDK.h"

// Golden Pan animation fix for viewmodels by remapping m_nSequence on DT_BaseViewModel.
// Mirrors the older TF2 snippet you provided, but adapted to this SDK.

static void(*g_OrigViewModelSequence)(const CRecvProxyData* pData, void* pStruct, void* pOut) = nullptr;

static void __cdecl GoldenPan_SequenceProxy(const CRecvProxyData* pData, void* pStruct, void* pOut)
{
	int seq = pData->m_Value.m_Int;

	CTFPlayer* pLocal = H::Entities.GetLocal();
	if (!pLocal)
		return g_OrigViewModelSequence(pData, pStruct, pOut);

	// Viewmodel entity for local player
	CBaseEntity* pViewModel = reinterpret_cast<CBaseEntity*>(pStruct);
	CBaseEntity* pLocalVM = pLocal->m_hViewModel().Get();
	if (!pViewModel || !pLocalVM || pViewModel != pLocalVM)
		return g_OrigViewModelSequence(pData, pStruct, pOut);

	auto pWeaponEnt = H::Entities.GetWeapon();
	if (!pWeaponEnt)
		return g_OrigViewModelSequence(pData, pStruct, pOut);

	CTFWeaponBase* pWeapon = pWeaponEnt->As<CTFWeaponBase>();
	if (!pWeapon)
		return g_OrigViewModelSequence(pData, pStruct, pOut);

	// Check if this weapon is Golden Pan by current defindex
	CEconEntity* pEcon = static_cast<CEconEntity*>(static_cast<CBaseCombatWeapon*>(pWeapon));
	if (!pEcon)
		return g_OrigViewModelSequence(pData, pStruct, pOut);

	// Golden Frying Pan defindex from your list
	constexpr int WPN_GoldenPan = 1071;
	if (pEcon->m_iItemDefinitionIndex() == WPN_GoldenPan)
	{
		int cls = pLocal->m_iClass();
		// Adjust sequences per class (spy/engie left as TODO)
		switch (cls)
		{
		case TF_CLASS_SCOUT:
			if (seq > 4)
				seq -= (seq - 4);
			seq += 12;
			break;
		case TF_CLASS_SOLDIER:
			if (seq > 17)
				seq -= (seq - 17);
			seq += 19;
			break;
		case TF_CLASS_PYRO:
			switch (seq)
			{
			case 3: seq = 20; break;
			case 2: seq = 21; break;
			default: seq = 22; break;
			}
			break;
		case TF_CLASS_HEAVY:
			switch (seq)
			{
			case 8: seq = 26; break;
			case 7: seq = 27; break;
			default: seq = 28; break;
			}
			break;
		case TF_CLASS_MEDIC:
			switch (seq)
			{
			case 3: seq = 18; break;
			case 2: seq = 17; break;
			default: seq = 19; break;
			}
			break;
		case TF_CLASS_DEMOMAN:
		case TF_CLASS_SNIPER:
			seq += 5;
			break;
		default:
			break; // Engie/Spy TODO
		}
	}

	CRecvProxyData dataCopy = *pData;
	dataCopy.m_Value.m_Int = seq;
	g_OrigViewModelSequence(&dataCopy, pStruct, pOut);
}

// Call this during your netvar/proxy initialization.
void Hooks_InitGoldenPanSequenceProxy()
{
	// Golden Pan viewmodel sequence proxy is disabled in this Sentra backport.
	// This stub keeps the symbol available without touching RecvProp internals.
}
