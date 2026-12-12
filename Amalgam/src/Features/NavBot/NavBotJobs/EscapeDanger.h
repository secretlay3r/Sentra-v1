#pragma once
#include "../NavBotCore.h"

class CNavBotDanger
{
public:

	bool EscapeDanger(CTFPlayer* pLocal);
	bool EscapeProjectiles(CTFPlayer* pLocal);
	bool EscapeSpawn(CTFPlayer* pLocal);
};

ADD_FEATURE(CNavBotDanger, NavBotDanger);