#pragma once
#include "../../../../SDK/SDK.h"
#include <deque>
#include <unordered_map>

namespace WarpPrediction {

    struct VelocityRecord {
        Vec3 velocity;
        float time;
        bool onGround;
    };


    struct PlayerHistory {
        std::deque<VelocityRecord> records;
        Vec3 lastAcceleration;
        int lastUpdateTick;
        float avgStrafeRate;
    };


    constexpr int MAX_VELOCITY_SAMPLES = 8;
    constexpr float STRAFE_DETECTION_THRESHOLD = 45.f;


    bool ShouldPredict(CTFPlayer* target);
    Vec3 PredictDelta(CTFPlayer* target, const Vec3& eyePos, const Vec3& origin);
    inline Vec3 PredictPos(CTFPlayer* target, const Vec3& eyePos, const Vec3& origin) { return origin + PredictDelta(target, eyePos, origin); }


    void UpdateVelocityHistory(CTFPlayer* target);
    Vec3 GetAcceleration(CTFPlayer* target);
    float GetStrafeRate(CTFPlayer* target);
    float GetPredictionTime(CTFPlayer* target, const Vec3& eyePos, const Vec3& origin);


    void ClearHistory();
    void ClearPlayerHistory(int entIndex);


    extern std::unordered_map<int, PlayerHistory> g_VelocityHistory;
}

