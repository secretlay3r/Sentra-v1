#include "CraterCheck.h"
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

void CCraterCheck::Draw()
{

    if (!Vars::Competitive::Features::CraterCheck.Value)
        return;


    if (I::EngineVGui->IsGameUIVisible())
        return;

    auto pLocal = H::Entities.GetLocal();
    if (!pLocal || !pLocal->IsAlive())
        return;


    if (!IsPlayerAirborne(pLocal))
        return;


    Vec3 hitPos, hitNormal;
    {
        Vec3 start = pLocal->GetAbsOrigin();
        Vec3 end   = start + Vec3(0.f, 0.f, -2000.0f);

        CGameTrace trace = {};
        CTraceFilterWorldAndPropsOnly filter = {};
        SDK::Trace(start, end, MASK_SOLID, &filter, &trace);

        if (!trace.DidHit())
            return;

        hitPos    = trace.endpos;
        hitNormal = trace.plane.normal;
    }



    float dotProduct = hitNormal.z;



    if (dotProduct < 0.5f)
        return;


    Vec3 playerPos = pLocal->GetAbsOrigin();
    float currentFallVelocity = std::abs(pLocal->m_vecVelocity().z);


    float distanceToLanding = playerPos.z - hitPos.z;



    float gravity = 800.0f;
    float finalVelocitySquared = (currentFallVelocity * currentFallVelocity) + (2 * gravity * distanceToLanding);
    float predictedLandingVelocity = std::sqrt(std::max(0.0f, finalVelocitySquared));


    float fallDamage = CalculateFallDamage(pLocal, predictedLandingVelocity);
    bool willDie = (fallDamage >= pLocal->m_iHealth());


    if (Vars::Competitive::CraterCheck::OnlyShowLethal.Value && !willDie)
        return;


    float radius = Vars::Competitive::CraterCheck::Radius.Value;
    int segments = Vars::Competitive::CraterCheck::Segments.Value;

    Draw3DPolygon(hitPos, radius, hitNormal, segments, willDie);
}

bool CCraterCheck::IsPlayerAirborne(CTFPlayer* pLocal)
{
    if (!pLocal)
        return false;


    CBaseEntity* pGroundEntity = pLocal->m_hGroundEntity().Get();
    if (pGroundEntity)
        return false;


    float zVelocity = pLocal->m_vecVelocity().z;
    float fallVelocity = std::abs(zVelocity);



    if (zVelocity >= -100.0f)
        return false;


    Vec3 playerPos = pLocal->GetAbsOrigin();
    Vec3 downPos = playerPos + Vec3(0, 0, -2000.0f);

    CGameTrace trace = {};
    CTraceFilterWorldAndPropsOnly filter = {};
    SDK::Trace(playerPos, downPos, MASK_SOLID, &filter, &trace);

    if (trace.DidHit())
    {
        float heightAboveGround = playerPos.z - trace.endpos.z;



        if (heightAboveGround < 72.0f)
            return false;
    }

    return true;
}

bool CCraterCheck::GetAimTraceResult(CTFPlayer* pLocal, Vec3& hitPos, Vec3& hitNormal)
{
    if (!pLocal)
        return false;


    Vec3 vForward;
    Math::AngleVectors(I::EngineClient->GetViewAngles(), &vForward);

    Vec3 vStart = pLocal->GetEyePosition();
    Vec3 vEnd = vStart + (vForward * 8192.0f);


    CGameTrace trace = {};
    CTraceFilterWorldAndPropsOnly filter = {};
    SDK::Trace(vStart, vEnd, MASK_SOLID, &filter, &trace);

    if (!trace.DidHit())
        return false;

    hitPos = trace.endpos;
    hitNormal = trace.plane.normal;

    return true;
}

float CCraterCheck::CalculateFallDamage(CTFPlayer* pLocal, float fallVelocity)
{
    if (!pLocal || fallVelocity <= 650.0f)
        return 0.0f;


    int maxHealth = pLocal->GetMaxHealth();



    float fallDamage = fallVelocity * float(maxHealth) / 6000.0f;

    return fallDamage;
}

void CCraterCheck::Draw3DPolygon(const Vec3& center, float radius, const Vec3& normal, int segments, bool willDie)
{

    Color_t fillColor, edgeColor;

    if (willDie)
    {
        fillColor = Vars::Competitive::CraterCheck::LethalFillColor.Value;
        edgeColor = Vars::Competitive::CraterCheck::LethalEdgeColor.Value;
    }
    else
    {
        fillColor = Vars::Competitive::CraterCheck::SafeFillColor.Value;
        edgeColor = Vars::Competitive::CraterCheck::SafeEdgeColor.Value;
    }


    float length = std::sqrt(normal.x * normal.x + normal.y * normal.y + normal.z * normal.z);
    if (length == 0.0f)
        return;

    Vec3 normalizedNormal = {normal.x / length, normal.y / length, normal.z / length};


    Vec3 v1;
    if (std::abs(normalizedNormal.x) < std::abs(normalizedNormal.y) && std::abs(normalizedNormal.x) < std::abs(normalizedNormal.z))
    {
        v1 = {1.0f, 0.0f, 0.0f};
    }
    else if (std::abs(normalizedNormal.y) < std::abs(normalizedNormal.z))
    {
        v1 = {0.0f, 1.0f, 0.0f};
    }
    else
    {
        v1 = {0.0f, 0.0f, 1.0f};
    }


    Vec3 u = CrossProduct(normalizedNormal, v1);
    float uLength = std::sqrt(u.x * u.x + u.y * u.y + u.z * u.z);
    if (uLength == 0.0f)
        return;

    u = {u.x / uLength, u.y / uLength, u.z / uLength};


    Vec3 v = CrossProduct(normalizedNormal, u);


    float angleStep = 2.0f * M_PI / segments;
    std::vector<Vertex_t> vertices;


    if (Vars::Competitive::CraterCheck::ShowFill.Value)
    {
        Vec3 centerScreen;
        if (SDK::W2S(center, centerScreen))
        {
            vertices.emplace_back(Vertex_t({ { centerScreen.x, centerScreen.y } }));
        }
    }


    std::vector<Vec3> edgeScreenPoints;

    for (int i = 0; i <= segments; ++i)
    {
        float angle = i * angleStep;


        Vec3 point = {
            center.x + radius * (u.x * std::cos(angle) + v.x * std::sin(angle)),
            center.y + radius * (u.y * std::cos(angle) + v.y * std::sin(angle)),
            center.z + radius * (u.z * std::cos(angle) + v.z * std::sin(angle))
        };


        Vec3 screenPos;
        if (SDK::W2S(point, screenPos))
        {
            edgeScreenPoints.push_back(screenPos);

            if (Vars::Competitive::CraterCheck::ShowFill.Value)
            {
                vertices.emplace_back(Vertex_t({ { screenPos.x, screenPos.y } }));
            }
        }
    }


    if (Vars::Competitive::CraterCheck::ShowFill.Value && vertices.size() >= 3)
    {
        H::Draw.FillPolygon(vertices, fillColor);
    }


    if (Vars::Competitive::CraterCheck::ShowEdge.Value && edgeScreenPoints.size() >= 2)
    {
        int edgeWidth = Vars::Competitive::CraterCheck::EdgeWidth.Value;

        for (size_t i = 0; i < edgeScreenPoints.size() - 1; ++i)
        {
            Vec3 start = edgeScreenPoints[i];
            Vec3 end = edgeScreenPoints[i + 1];

            if (edgeWidth <= 1)
            {

                H::Draw.Line(static_cast<int>(start.x), static_cast<int>(start.y),
                           static_cast<int>(end.x), static_cast<int>(end.y), edgeColor);
            }
            else
            {

                for (int w = 0; w < edgeWidth; ++w)
                {
                    for (int h = 0; h < edgeWidth; ++h)
                    {
                        H::Draw.Line(static_cast<int>(start.x) + w, static_cast<int>(start.y) + h,
                                   static_cast<int>(end.x) + w, static_cast<int>(end.y) + h, edgeColor);
                    }
                }
            }
        }
    }
}

Vec3 CCraterCheck::CrossProduct(const Vec3& a, const Vec3& b)
{
    return {
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    };
}