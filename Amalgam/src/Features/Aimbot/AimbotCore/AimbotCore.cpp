#include "AimbotCore.h"

namespace AimbotCore
{



	std::mutex CTelemetryLogger::s_mutex;
	std::deque<HitscanTelemetry> CTelemetryLogger::s_hitscanLogs;
	std::deque<ProjectileTelemetry> CTelemetryLogger::s_projectileLogs;
	std::atomic<uint64_t> CTelemetryLogger::s_nextRayId{ 1 };
	std::atomic<uint64_t> CTelemetryLogger::s_nextProjectileId{ 1 };




	std::mutex CTickCache::s_mutex;
	std::unordered_map<int, CTickCache::EntityCache> CTickCache::s_entityCache;
	int CTickCache::s_currentTick = -1;
}
