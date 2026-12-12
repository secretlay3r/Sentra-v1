#include "WarpPrediction.h"

namespace WarpPrediction {

    std::unordered_map<int, PlayerHistory> g_VelocityHistory;


    static inline float Cross2D(const Vec3& a, const Vec3& b) { return a.x * b.y - a.y * b.x; }
    static inline float AngleBetween2D(const Vec3& a, const Vec3& b) {
        float lenA = a.Length2D(), lenB = b.Length2D();
        if (lenA < 0.1f || lenB < 0.1f) return 0.f;
        float dot = (a.x * b.x + a.y * b.y) / (lenA * lenB);
        return RAD2DEG(acosf(std::clamp(dot, -1.f, 1.f)));
    }

    bool ShouldPredict(CTFPlayer* target) {
        if (!target) return false;


        Vec3 vel = target->m_vecVelocity();
        float speed = vel.Length2D();



        if (speed < 50.f)
            return false;


        int chokedTicks = H::Entities.GetChoke(target->entindex());
        float lagComp = H::Entities.GetLagCompensation(target->entindex());




        if (!Vars::Aimbot::Projectile::EnhancedWarpPrediction.Value)
            return lagComp > 0.f && speed >= 100.f;


        return (lagComp > 0.f || chokedTicks > 0) && speed >= 100.f;
    }

    void UpdateVelocityHistory(CTFPlayer* target) {
        if (!target) return;

        int entIndex = target->entindex();
        int currentTick = I::GlobalVars->tickcount;

        auto& history = g_VelocityHistory[entIndex];


        if (history.lastUpdateTick == currentTick)
            return;

        history.lastUpdateTick = currentTick;


        VelocityRecord record;
        record.velocity = target->m_vecVelocity();
        record.time = I::GlobalVars->curtime;
        record.onGround = target->IsOnGround();

        history.records.push_front(record);


        while (history.records.size() > MAX_VELOCITY_SAMPLES)
            history.records.pop_back();


        if (history.records.size() >= 2) {
            const auto& curr = history.records[0];
            const auto& prev = history.records[1];
            float dt = curr.time - prev.time;
            if (dt > 0.001f) {
                history.lastAcceleration = (curr.velocity - prev.velocity) / dt;
            }
        }


        if (history.records.size() >= 3) {
            int directionChanges = 0;
            float totalTime = 0.f;

            for (size_t i = 1; i < history.records.size() - 1; i++) {
                const auto& prev = history.records[i + 1];
                const auto& curr = history.records[i];

                float angle = AngleBetween2D(prev.velocity, curr.velocity);
                if (angle > STRAFE_DETECTION_THRESHOLD)
                    directionChanges++;

                totalTime += curr.time - prev.time;
            }

            if (totalTime > 0.01f)
                history.avgStrafeRate = directionChanges / totalTime;
        }
    }

    Vec3 GetAcceleration(CTFPlayer* target) {
        if (!target) return {};

        int entIndex = target->entindex();
        auto it = g_VelocityHistory.find(entIndex);
        if (it == g_VelocityHistory.end())
            return {};

        return it->second.lastAcceleration;
    }

    float GetStrafeRate(CTFPlayer* target) {
        if (!target) return 0.f;

        int entIndex = target->entindex();
        auto it = g_VelocityHistory.find(entIndex);
        if (it == g_VelocityHistory.end())
            return 0.f;

        return it->second.avgStrafeRate;
    }

    float GetPredictionTime(CTFPlayer* target, const Vec3& eyePos, const Vec3& origin) {
        if (!target) return 0.f;


        INetChannelInfo* pNetChanInfo = I::EngineClient->GetNetChannelInfo();
        float flLatency = pNetChanInfo ? (pNetChanInfo->GetLatency(FLOW_OUTGOING) + pNetChanInfo->GetLatency(FLOW_INCOMING)) : 0.f;


        float flLerp = H::Entities.GetLagCompensation(target->entindex());


        int chokedTicks = H::Entities.GetChoke(target->entindex());
        float flChokeTime = TICKS_TO_TIME(chokedTicks);


        float flPredTime = flLatency + flLerp + flChokeTime;


        return std::clamp(flPredTime, TICK_INTERVAL, 0.5f);
    }

    Vec3 PredictDelta(CTFPlayer* target, const Vec3& eyePos, const Vec3& origin) {
        if (!target) return {};


        UpdateVelocityHistory(target);

        Vec3 v = target->m_vecVelocity();
        Vec3 v2d = { v.x, v.y, 0.f };
        float speed = v2d.Length();

        if (speed <= 1.f) return {};


        float dt = GetPredictionTime(target, eyePos, origin);


        Vec3 accel = GetAcceleration(target);


        Vec3 dir = (origin - eyePos);
        dir.z = 0.f;
        if (dir.IsZero()) return {};
        dir.Normalize();

        Vec3 vNorm = v2d / speed;





        float dirDot = std::clamp(dir.Dot(vNorm), -1.f, 1.f);


        float crossVal = Cross2D(dir, vNorm);




        float baseScale = 1.0f;



        float dirScale = 0.85f + 0.3f * dirDot;


        float strafeRate = GetStrafeRate(target);
        float strafeScale = 1.0f - std::clamp(strafeRate * 0.1f, 0.f, 0.3f);


        float finalScale = baseScale * dirScale * strafeScale;



        Vec3 delta = v * (dt * finalScale);



        if (!accel.IsZero()) {
            Vec3 accelDelta = accel * 0.5f * dt * dt * finalScale;

            float accelLimit = speed * dt * 0.5f;
            if (accelDelta.Length() > accelLimit)
                accelDelta = accelDelta.Normalized() * accelLimit;
            delta += accelDelta;
        }


        if (!target->IsOnGround()) {
            delta *= 0.85f;
        }

        return delta;
    }

    void ClearHistory() {
        g_VelocityHistory.clear();
    }

    void ClearPlayerHistory(int entIndex) {
        g_VelocityHistory.erase(entIndex);
    }
}
