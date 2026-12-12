#include "../SDK/SDK.h"

MAKE_SIGNATURE(CM_BoxTrace, "engine.dll", "48 89 5C 24 ? 48 89 6C 24 ? 48 89 74 24 ? 48 89 7C 24 ? 41 56 48 83 EC ? 45 0F B6 F1", 0x0);
MAKE_SIGNATURE(CM_TraceToLeaf_True, "engine.dll", "48 8B C4 53 56 48 81 EC ? ? ? ? 48 8B B1 ? ? ? ? 48 8B D9 44 0F 29 40 ? 44 0F 28 C3", 0x0);
MAKE_SIGNATURE(CM_TraceToLeaf_False, "engine.dll", "48 8B C4 56 57 48 81 EC ? ? ? ? 48 8B B1 ? ? ? ? 48 8B F9 44 0F 29 40 ? 44 0F 28 C3", 0x0);
MAKE_SIGNATURE(CM_ClipBoxToBrush_True, "engine.dll", "48 89 5C 24 ? 48 89 74 24 ? 57 48 81 EC ? ? ? ? 44 8B 42 ? 48 8B D9 0F 29 7C 24 ? 44 0F 29 4C 24", 0x0);
MAKE_SIGNATURE(CM_ClipBoxToBrush_False, "engine.dll", "48 89 5C 24 ? 57 48 81 EC ? ? ? ? 44 8B 42 ? 48 8B D9 44 0F 29 44 24 ? 44 0F 29 4C 24", 0x0);
MAKE_SIGNATURE(IEngineTrace_TraceRay_SetTraceEntity_Call, "engine.dll", "40 38 7E ? 0F 85", 0x0);

#define MAX_CHECK_COUNT_DEPTH 2
typedef uint32 TraceCounter_t;
typedef CUtlVector<TraceCounter_t> CTraceCounterVec;

struct TraceInfo_t
{
	Vector m_start;
	Vector m_end;
	Vector m_mins;
	Vector m_maxs;
	Vector m_extents;
	Vector m_delta;
	Vector m_invDelta;
	trace_t m_trace;
	trace_t m_stabTrace;
	int m_contents;
	bool m_ispoint;
	bool m_isswept;
	void* m_pBSPData;
	Vector m_DispStabDir;
	int m_bDispHit;
	bool m_bCheckPrimary;
	int m_nCheckDepth;
	TraceCounter_t m_Count[MAX_CHECK_COUNT_DEPTH];
	CTraceCounterVec m_BrushCounters[MAX_CHECK_COUNT_DEPTH];
	CTraceCounterVec m_DispCounters[MAX_CHECK_COUNT_DEPTH];
};

static int s_iOriginalMask = false;
static bool s_bOriginalStartSolid = false;

MAKE_HOOK(IEngineTrace_SetTraceEntity, U::Memory.GetVirtual(I::EngineTrace, 20), void,
	void* rcx, ICollideable* pCollideable, trace_t* pTrace)
{
#ifdef DEBUG_HOOKS
	if (!Vars::Hooks::IEngineTrace_SetTraceEntity[DEFAULT_BIND])
		return CALL_ORIGINAL(rcx, pCollideable, pTrace);
#endif

	const auto dwDesired = S::IEngineTrace_TraceRay_SetTraceEntity_Call();
	const auto dwRetAddr = uintptr_t(_ReturnAddress());

	CALL_ORIGINAL(rcx, pCollideable, pTrace);

	if (dwRetAddr && dwDesired && s_iOriginalMask & CONTENTS_NOSTARTSOLID)
		pTrace->startsolid = false;
}

MAKE_HOOK(CM_BoxTrace, S::CM_BoxTrace(), void,
	const Ray_t& ray, int headnode, int brushmask, bool computeEndpt, trace_t& tr)
{
#ifdef DEBUG_HOOKS
	if (!Vars::Hooks::CM_BoxTrace[DEFAULT_BIND])
		return CALL_ORIGINAL(ray, headnode, brushmask, computeEndpt, tr);
#endif

	CALL_ORIGINAL(ray, headnode, brushmask, computeEndpt, tr);

	s_iOriginalMask = brushmask;
}

MAKE_HOOK(CM_TraceToLeaf_True, S::CM_TraceToLeaf_True(), void,
	TraceInfo_t* pTraceInfo, int ndxLeaf, float startFrac, float endFrac)
{
#ifdef DEBUG_HOOKS
	if (!Vars::Hooks::CM_TraceToLeaf_True[DEFAULT_BIND])
		return CALL_ORIGINAL(pTraceInfo, ndxLeaf, startFrac, endFrac);
#endif

	if (pTraceInfo->m_contents & CONTENTS_NOSTARTSOLID)
	{
		s_bOriginalStartSolid = pTraceInfo->m_trace.startsolid;
		pTraceInfo->m_trace.startsolid = false;
		CALL_ORIGINAL(pTraceInfo, ndxLeaf, startFrac, endFrac);
		pTraceInfo->m_trace.startsolid = s_bOriginalStartSolid;
		return;
	}

	CALL_ORIGINAL(pTraceInfo, ndxLeaf, startFrac, endFrac);
}

MAKE_HOOK(CM_TraceToLeaf_False, S::CM_TraceToLeaf_False(), void,
	TraceInfo_t* pTraceInfo, int ndxLeaf, float startFrac, float endFrac)
{
#ifdef DEBUG_HOOKS
	if (!Vars::Hooks::CM_TraceToLeaf_False[DEFAULT_BIND])
		return CALL_ORIGINAL(pTraceInfo, ndxLeaf, startFrac, endFrac);
#endif

	if (pTraceInfo->m_contents & CONTENTS_NOSTARTSOLID)
	{
		s_bOriginalStartSolid = pTraceInfo->m_trace.startsolid;
		pTraceInfo->m_trace.startsolid = false;
		CALL_ORIGINAL(pTraceInfo, ndxLeaf, startFrac, endFrac);
		pTraceInfo->m_trace.startsolid = s_bOriginalStartSolid;
		return;
	}

	CALL_ORIGINAL(pTraceInfo, ndxLeaf, startFrac, endFrac);
}

MAKE_HOOK(CM_ClipBoxToBrush_True, S::CM_ClipBoxToBrush_True(), void,
	TraceInfo_t* pTraceInfo, void* brush)
{
#ifdef DEBUG_HOOKS
	if (!Vars::Hooks::CM_ClipBoxToBrush_True[DEFAULT_BIND])
		return CALL_ORIGINAL(pTraceInfo, brush);
#endif

	CALL_ORIGINAL(pTraceInfo, brush);

	if (pTraceInfo->m_contents & CONTENTS_NOSTARTSOLID && pTraceInfo->m_trace.startsolid)
	{
		s_bOriginalStartSolid = true;
		pTraceInfo->m_trace.startsolid = false;
	}
}

MAKE_HOOK(CM_ClipBoxToBrush_False, S::CM_ClipBoxToBrush_False(), void,
	TraceInfo_t* pTraceInfo, void* brush)
{
#ifdef DEBUG_HOOKS
	if (!Vars::Hooks::CM_ClipBoxToBrush_False[DEFAULT_BIND])
		return CALL_ORIGINAL(pTraceInfo, brush);
#endif

	CALL_ORIGINAL(pTraceInfo, brush);

	if (pTraceInfo->m_contents & CONTENTS_NOSTARTSOLID && pTraceInfo->m_trace.startsolid)
	{
		s_bOriginalStartSolid = true;
		pTraceInfo->m_trace.startsolid = false;
	}
}