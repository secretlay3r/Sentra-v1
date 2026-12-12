

#pragma once

#include <cstdint>

struct MoveData;

class YawAccumulator
{
public:
    void Begin(float straightFuzzyValue, int maxChanges, int maxChangeTimeTicks, float maxSpeedClamp);

    bool Step(MoveData& newer, MoveData& older);
    float Finalize(int minTicks, int dynamicMinTicks) const;
    int   AccumulatedTicks() const { return m_ticks; }
    float AccumulatedTickSpan() const { return m_tickSpan; }
    float WeightedSamples() const { return m_weightSum; }
    int   ChangeCount() const { return m_changes; }
    int   ClampEvents() const { return m_clampEvents; }
    int   LowAmplitudeEvents() const { return m_lowAmplitudeEvents; }

private:

    float m_straightFuzzy = 0.f;
    int   m_maxChanges = 0;
    int   m_maxChangeTime = 0;
    float m_maxSpeed = 0.f;


    bool  m_started = false;
    int   m_changes = 0;
    int   m_startTick = 0;
    int   m_ticks = 0;
    float m_tickSpan = 0.f;
    float m_weightedYaw = 0.f;
    float m_weightSum = 0.f;
    int   m_lastSign = 0;
    bool  m_lastZero = false;
    int   m_clampEvents = 0;
    int   m_lowAmplitudeEvents = 0;
};