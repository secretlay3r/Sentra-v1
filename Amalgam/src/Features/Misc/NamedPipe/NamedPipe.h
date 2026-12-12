#pragma once

#ifdef TEXTMODE
#include "../../../SDK/SDK.h"

class CNamedPipe
{
public:
	void Initialize() {}
	void Shutdown() {}

	bool IsLocalBot(uint32_t) { return false; }
	void AnnounceCaptureSpotClaim(const std::string&, int, const Vector&, float = 1.0f) {}
	void AnnounceCaptureSpotRelease(const std::string&, int) {}
	std::vector<Vector> GetReservedCaptureSpots(const std::string&, int, uint32_t = 0) { return {}; }

	void Store(CTFPlayer* = nullptr, bool = false) {}
	void Event(IGameEvent*, uint32_t) {}
	void Reset() {}
};

ADD_FEATURE(CNamedPipe, NamedPipe);
#endif
