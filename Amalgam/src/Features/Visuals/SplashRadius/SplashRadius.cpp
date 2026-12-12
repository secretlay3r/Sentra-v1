#include "SplashRadius.h"
#include <algorithm>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static constexpr float FULL_RES = 500.0f;
static constexpr float HALF_RES = 900.0f;
static constexpr float EVEN_LOWER_RES = 1600.0f;
static constexpr int MINIMUM_SEGMENTS = 4;

void CSplashRadius::Draw()
{

    if (!Vars::Competitive::Features::SplashRadius.Value)
        return;


    if (I::EngineVGui->IsGameUIVisible())
        return;

    auto pLocal = H::Entities.GetLocal();
    if (!pLocal)
        return;

    Vec3 playerPos = pLocal->GetAbsOrigin();


    std::vector<SplashCircle> allCircles;


    for (auto pEntity : H::Entities.GetGroup(EGroupType::WORLD_PROJECTILES))
    {
        if (!pEntity || pEntity->IsDormant())
            continue;

        if (!ShouldShowProjectile(pEntity))
            continue;


        if (Vars::Competitive::SplashRadius::ShowOnlyVisible.Value)
        {
            Vec3 entityPos = pEntity->GetAbsOrigin();
            Vec3 localPos = pLocal->GetAbsOrigin();
            Vec3 eyePos = localPos + pLocal->m_vecViewOffset();


            CGameTrace trace = {};
            CTraceFilterHitscan filter = {};
            filter.pSkip = pLocal;
            SDK::Trace(eyePos, entityPos, MASK_VISIBLE, &filter, &trace);


            bool isVisible = (trace.fraction > 0.90f || trace.m_pEnt == pEntity);
            if (!isVisible)
                continue;
        }


        float radius = 0.0f;
        Vec3 circlePosition = pEntity->GetAbsOrigin();
        Vec3 surfaceNormal = {0.0f, 0.0f, 1.0f};
        ETFClassID classID = pEntity->GetClassID();

        if (classID == ETFClassID::CTFGrenadePipebombProjectile)
        {
            auto pSticky = pEntity->As<CTFGrenadePipebombProjectile>();
            if (pSticky)
                radius = pSticky->m_DmgRadius();
        }
        else if (classID == ETFClassID::CTFProjectile_Rocket)
        {

            auto pRocket = pEntity->As<CTFBaseRocket>();
            if (pRocket)
            {
                Vec3 rocketPos = pEntity->GetAbsOrigin();
                Vec3 rocketVel = pRocket->m_vInitialVelocity();


                float velLength = rocketVel.Length();
                if (velLength < 1.0f)
                {
                    radius = 146.0f;

                }
                else
                {

                CGameTrace trace = {};
                CTraceFilterWorldAndPropsOnly filter = {};


                Vec3 endPos = rocketPos + (rocketVel.Normalized() * 4000.0f);
                SDK::Trace(rocketPos, endPos, MASK_SOLID, &filter, &trace);

                if (trace.fraction < 1.0f)
                {
                    Vec3 impactPos = trace.endpos;


                    float distanceToImpact = (impactPos - rocketPos).Length();


                    float maxRadius = 146.0f;
                    float minRadius = maxRadius * 0.2f;



                    float maxDistance = 2000.0f;
                    float normalizedDistance = std::min(distanceToImpact / maxDistance, 1.0f);


                    float radiusScale = 1.0f - normalizedDistance;
                    radius = minRadius + (maxRadius - minRadius) * radiusScale;


                    circlePosition = impactPos;

                    Vector traceNormal = trace.plane.normal;

                    surfaceNormal = {traceNormal.x, traceNormal.y, traceNormal.z};


                    float normalLength = sqrt(surfaceNormal.x * surfaceNormal.x +
                                            surfaceNormal.y * surfaceNormal.y +
                                            surfaceNormal.z * surfaceNormal.z);
                    if (normalLength < 0.1f)
                    {
                        surfaceNormal = {0.0f, 0.0f, 1.0f};
                    }
                    else
                    {

                        surfaceNormal.x /= normalLength;
                        surfaceNormal.y /= normalLength;
                        surfaceNormal.z /= normalLength;

                    }
                }
                else
                {

                    radius = 146.0f;
                }
                }
            }
        }

        if (radius <= 0.0f)
            continue;


        if (Vars::Competitive::SplashRadius::EnemyOnly.Value && pEntity->m_iTeamNum() == pLocal->m_iTeamNum())
            continue;


        SplashCircle circle;
        circle.Position = circlePosition;
        circle.Radius = radius;
        circle.Team = pEntity->m_iTeamNum();
        circle.Entity = pEntity;
        circle.Normal = surfaceNormal;

        allCircles.push_back(circle);
    }

    if (allCircles.empty())
        return;


    std::vector<SplashCircle> mergeableCircles, individualCircles;

    for (const auto& circle : allCircles)
    {

        if (circle.Entity && circle.Entity->GetClassID() == ETFClassID::CTFProjectile_Rocket)
        {
            individualCircles.push_back(circle);
        }
        else
        {
            mergeableCircles.push_back(circle);
        }
    }


    if (Vars::Competitive::SplashRadius::MergeOverlapping.Value && !mergeableCircles.empty())
    {

        std::vector<SplashCircle> redCircles, bluCircles;
        for (const auto& circle : mergeableCircles)
        {
            if (circle.Team == 2)
                redCircles.push_back(circle);
            else if (circle.Team == 3)
                bluCircles.push_back(circle);
        }


        auto redGroups = CreateMergedGroups(redCircles);
        auto bluGroups = CreateMergedGroups(bluCircles);


        for (const auto& group : redGroups)
        {
            int segments = Vars::Competitive::SplashRadius::Segments.Value;
            if (Vars::Competitive::SplashRadius::UseLOD.Value && !group.Circles.empty())
            {
                segments = ComputeLODSegments(group.Circles[0].Position, playerPos);
            }

            DrawMergedGroup(group, segments);
        }


        for (const auto& group : bluGroups)
        {
            int segments = Vars::Competitive::SplashRadius::Segments.Value;
            if (Vars::Competitive::SplashRadius::UseLOD.Value && !group.Circles.empty())
            {
                segments = ComputeLODSegments(group.Circles[0].Position, playerPos);
            }

            DrawMergedGroup(group, segments);
        }
    }


    std::vector<SplashCircle> circlesToDrawIndividually = individualCircles;


    if (!Vars::Competitive::SplashRadius::MergeOverlapping.Value)
    {
        circlesToDrawIndividually.insert(circlesToDrawIndividually.end(),
                                       mergeableCircles.begin(), mergeableCircles.end());
    }


    for (const auto& circle : circlesToDrawIndividually)
    {
        int segments = Vars::Competitive::SplashRadius::Segments.Value;
        if (Vars::Competitive::SplashRadius::UseLOD.Value)
        {
            segments = ComputeLODSegments(circle.Position, playerPos);
        }

        Draw3DPolygon(circle.Position, circle.Radius, circle.Normal, segments, circle.Team);
    }
}

bool CSplashRadius::ShouldShowProjectile(CBaseEntity* pEntity)
{
    ETFClassID classID = pEntity->GetClassID();

    if (classID == ETFClassID::CTFGrenadePipebombProjectile)
    {
        auto pGrenade = pEntity->As<CTFGrenadePipebombProjectile>();
        if (pGrenade)
        {

            if (pGrenade->HasStickyEffects())
                return Vars::Competitive::SplashRadius::ShowStickybombs.Value;
            else
                return Vars::Competitive::SplashRadius::ShowPipebombs.Value;
        }
    }
    else if (classID == ETFClassID::CTFProjectile_Rocket)
        return Vars::Competitive::SplashRadius::ShowRockets.Value;

    return false;
}

float CSplashRadius::Distance2D(const Vec3& pos1, const Vec3& pos2)
{
    float dx = pos1.x - pos2.x;
    float dy = pos1.y - pos2.y;
    return std::sqrt(dx * dx + dy * dy);
}

bool CSplashRadius::IsPointInsideOtherCircles(const Vec3& point, const std::vector<SplashCircle>& circles, const SplashCircle* exclude)
{
    for (const auto& circle : circles)
    {
        if (&circle != exclude)
        {
            float dist = Distance2D(point, circle.Position);
            if (dist < circle.Radius * 0.95f)
            {
                return true;
            }
        }
    }
    return false;
}

std::vector<CircleGroup> CSplashRadius::CreateMergedGroups(const std::vector<SplashCircle>& circles)
{
    std::vector<CircleGroup> groups;
    std::vector<bool> used(circles.size(), false);

    for (size_t i = 0; i < circles.size(); ++i)
    {
        if (used[i])
            continue;

        CircleGroup group;
        group.Circles.push_back(circles[i]);
        group.Team = circles[i].Team;
        used[i] = true;


        for (size_t j = i + 1; j < circles.size(); ++j)
        {
            if (used[j])
                continue;

            const auto& circle1 = circles[i];
            const auto& circle2 = circles[j];

            float dist = Distance2D(circle1.Position, circle2.Position);
            float combinedRadius = circle1.Radius + circle2.Radius;


            if (dist <= combinedRadius)
            {
                group.Circles.push_back(circle2);
                used[j] = true;
            }
        }

        groups.push_back(group);
    }

    return groups;
}

int CSplashRadius::ComputeLODSegments(const Vec3& position, const Vec3& playerPos)
{
    float distance = Distance2D(position, playerPos);
    int maxSegments = Vars::Competitive::SplashRadius::Segments.Value;

    if (distance <= FULL_RES)
        return maxSegments;
    else if (distance <= HALF_RES)
        return static_cast<int>(maxSegments * 0.5f);
    else if (distance <= EVEN_LOWER_RES)
        return static_cast<int>(maxSegments * 0.25f);
    else
        return MINIMUM_SEGMENTS;
}

void CSplashRadius::GenerateTrigCache(int segments)
{
    if (m_LastSegmentCount == segments)
        return;

    m_CosCache.clear();
    m_SinCache.clear();
    m_CosCache.reserve(segments + 1);
    m_SinCache.reserve(segments + 1);

    for (int i = 0; i <= segments; ++i)
    {
        float angle = (static_cast<float>(i) / segments) * 2.0f * M_PI;
        m_CosCache.push_back(std::cos(angle));
        m_SinCache.push_back(std::sin(angle));
    }

    m_LastSegmentCount = segments;
}

void CSplashRadius::DrawMergedGroup(const CircleGroup& group, int segments)
{
    if (group.Circles.empty())
        return;


    GenerateTrigCache(segments);


    Color_t fillColor = Vars::Competitive::SplashRadius::FillColor.Value;
    Color_t edgeColor = Vars::Competitive::SplashRadius::EdgeColor.Value;

    if (Vars::Competitive::SplashRadius::TeamColors.Value)
    {
        if (group.Team == 2)
        {
            fillColor = {255, 0, 0, static_cast<byte>(fillColor.a)};
            edgeColor = {255, 0, 0, static_cast<byte>(edgeColor.a)};
        }
        else if (group.Team == 3)
        {
            fillColor = {3, 219, 252, static_cast<byte>(fillColor.a)};
            edgeColor = {3, 219, 252, static_cast<byte>(edgeColor.a)};
        }
    }


    std::vector<Vec3> allPoints;

    for (const auto& circle : group.Circles)
    {

        for (int i = 0; i <= segments; ++i)
        {
            float worldX = circle.Position.x + m_CosCache[i] * circle.Radius;
            float worldY = circle.Position.y + m_SinCache[i] * circle.Radius;
            float worldZ = circle.Position.z;
            Vec3 worldPoint = {worldX, worldY, worldZ};


            bool isOuterBoundary = !IsPointInsideOtherCircles(worldPoint, group.Circles, &circle);

            if (isOuterBoundary)
            {
                Vec3 screenPos;
                if (SDK::W2S(worldPoint, screenPos))
                {
                    allPoints.push_back(screenPos);
                }
            }
        }
    }

    if (allPoints.empty())
        return;


    std::vector<Vec3> hull = ComputeConvexHull(allPoints);

    if (hull.size() < 3)
        return;


    if (Vars::Competitive::SplashRadius::ShowFill.Value)
    {
        std::vector<Vertex_t> fillVertices;
        for (const auto& point : hull)
        {
            fillVertices.emplace_back(Vertex_t({ { point.x, point.y } }));
        }
        H::Draw.FillPolygon(fillVertices, fillColor);
    }


    if (Vars::Competitive::SplashRadius::ShowEdge.Value)
    {
        int edgeWidth = Vars::Competitive::SplashRadius::EdgeWidth.Value;


        for (size_t i = 0; i < hull.size(); ++i)
        {
            size_t nextIdx = (i + 1) % hull.size();
            Vec3 start = hull[i];
            Vec3 end = hull[nextIdx];

            if (edgeWidth <= 1)
            {

                H::Draw.Line(static_cast<int>(start.x), static_cast<int>(start.y),
                           static_cast<int>(end.x), static_cast<int>(end.y), edgeColor);
            }
            else
            {

                Vec3 direction = { end.x - start.x, end.y - start.y, 0 };
                float length = sqrt(direction.x * direction.x + direction.y * direction.y);

                if (length > 0)
                {

                    Vec3 perpendicular = { -direction.y / length, direction.x / length, 0 };

                    int halfWidth = edgeWidth / 2;


                    for (int offset = -halfWidth; offset <= halfWidth; offset++)
                    {
                        float offsetX = perpendicular.x * offset;
                        float offsetY = perpendicular.y * offset;

                        H::Draw.Line(static_cast<int>(start.x + offsetX), static_cast<int>(start.y + offsetY),
                                   static_cast<int>(end.x + offsetX), static_cast<int>(end.y + offsetY), edgeColor);
                    }
                }
                else
                {

                    H::Draw.Line(static_cast<int>(start.x), static_cast<int>(start.y),
                               static_cast<int>(end.x), static_cast<int>(end.y), edgeColor);
                }
            }
        }
    }
}

Vec3 CSplashRadius::CrossProduct(const Vec3& a, const Vec3& b)
{
    return Vec3(
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    );
}

void CSplashRadius::Draw3DPolygon(const Vec3& center, float radius, const Vec3& normal, int segments, int team)
{

    Color_t fillColor = Vars::Competitive::SplashRadius::FillColor.Value;
    Color_t edgeColor = Vars::Competitive::SplashRadius::EdgeColor.Value;


    if (Vars::Competitive::SplashRadius::TeamColors.Value)
    {
        if (team == 2)
        {
            fillColor = {255, 0, 0, static_cast<byte>(fillColor.a)};
            edgeColor = {255, 0, 0, static_cast<byte>(edgeColor.a)};
        }
        else if (team == 3)
        {
            fillColor = {3, 219, 252, static_cast<byte>(fillColor.a)};
            edgeColor = {3, 219, 252, static_cast<byte>(edgeColor.a)};
        }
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


    if (Vars::Competitive::SplashRadius::ShowFill.Value)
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

            if (Vars::Competitive::SplashRadius::ShowFill.Value)
            {
                vertices.emplace_back(Vertex_t({ { screenPos.x, screenPos.y } }));
            }
        }
    }


    if (Vars::Competitive::SplashRadius::ShowFill.Value && vertices.size() >= 3)
    {
        H::Draw.FillPolygon(vertices, fillColor);
    }


    if (Vars::Competitive::SplashRadius::ShowEdge.Value && edgeScreenPoints.size() >= 2)
    {
        int edgeWidth = Vars::Competitive::SplashRadius::EdgeWidth.Value;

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

                Vec3 direction = { end.x - start.x, end.y - start.y, 0 };
                float length = sqrt(direction.x * direction.x + direction.y * direction.y);

                if (length > 0)
                {

                    Vec3 perpendicular = { -direction.y / length, direction.x / length, 0 };

                    int halfWidth = edgeWidth / 2;


                    for (int offset = -halfWidth; offset <= halfWidth; offset++)
                    {
                        float offsetX = perpendicular.x * offset;
                        float offsetY = perpendicular.y * offset;

                        H::Draw.Line(static_cast<int>(start.x + offsetX), static_cast<int>(start.y + offsetY),
                                   static_cast<int>(end.x + offsetX), static_cast<int>(end.y + offsetY), edgeColor);
                    }
                }
                else
                {

                    H::Draw.Line(static_cast<int>(start.x), static_cast<int>(start.y),
                               static_cast<int>(end.x), static_cast<int>(end.y), edgeColor);
                }
            }
        }
    }
}

std::vector<Vec3> CSplashRadius::ComputeConvexHull(std::vector<Vec3> points)
{
    if (points.size() < 3)
        return points;


    std::sort(points.begin(), points.end(), [](const Vec3& a, const Vec3& b) {
        return a.x < b.x || (a.x == b.x && a.y < b.y);
    });


    points.erase(std::unique(points.begin(), points.end(), [](const Vec3& a, const Vec3& b) {
        return std::abs(a.x - b.x) < 1.0f && std::abs(a.y - b.y) < 1.0f;
    }), points.end());

    if (points.size() < 3)
        return points;


    std::vector<Vec3> hull;
    for (const auto& p : points)
    {
        while (hull.size() >= 2)
        {

            Vec3 a = hull[hull.size() - 2];
            Vec3 b = hull[hull.size() - 1];
            Vec3 c = p;


            float cross = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
            if (cross <= 0)
                hull.pop_back();
            else
                break;
        }
        hull.push_back(p);
    }


    int lowerHullSize = static_cast<int>(hull.size());
    for (int i = static_cast<int>(points.size()) - 2; i >= 0; i--)
    {
        const auto& p = points[i];
        while (hull.size() > lowerHullSize)
        {

            Vec3 a = hull[hull.size() - 2];
            Vec3 b = hull[hull.size() - 1];
            Vec3 c = p;


            float cross = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
            if (cross <= 0)
                hull.pop_back();
            else
                break;
        }
        hull.push_back(p);
    }


    if (hull.size() > 1)
        hull.pop_back();

    return hull;
}