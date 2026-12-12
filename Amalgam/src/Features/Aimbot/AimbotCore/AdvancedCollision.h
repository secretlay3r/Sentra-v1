#pragma once
#include "AimbotCore.h"
#include <algorithm>
#include <numeric>

namespace AimbotCore
{



	class CCapsuleCollision
	{
	public:
		struct Capsule
		{
			Vec3d start;
			Vec3d end;
			double radius;

			Vec3d GetCenter() const { return (start + end) * 0.5; }
			double GetLength() const { return (end - start).Length(); }
			Vec3d GetAxis() const { return (end - start).Normalized(); }
		};

		struct CollisionResult
		{
			bool collided = false;
			Vec3d contactPoint;
			Vec3d normal;
			double penetration = 0.0;
			double timeOfImpact = 0.0;
		};


		static CollisionResult CapsuleToCapsule(const Capsule& a, const Capsule& b)
		{
			CollisionResult result;


			Vec3d closestA, closestB;
			ClosestPointsOnSegments(a.start, a.end, b.start, b.end, closestA, closestB);

			Vec3d diff = closestB - closestA;
			double distSq = diff.LengthSqr();
			double radiusSum = a.radius + b.radius;

			if (distSq <= radiusSum * radiusSum)
			{
				double dist = std::sqrt(distSq);
				result.collided = true;
				result.penetration = radiusSum - dist;
				result.normal = dist > PrecisionMath::EPSILON ? diff / dist : Vec3d(0, 0, 1);
				result.contactPoint = closestA + result.normal * a.radius;
			}

			return result;
		}


		static CollisionResult SweptCapsuleToCapsule(
			const Capsule& a, const Vec3d& velocityA,
			const Capsule& b, const Vec3d& velocityB,
			double deltaTime)
		{
			CollisionResult result;


			Vec3d relVel = velocityA - velocityB;
			double relSpeed = relVel.Length();

			if (relSpeed < PrecisionMath::EPSILON)
			{

				return CapsuleToCapsule(a, b);
			}


			double tMin = 0.0;
			double tMax = deltaTime;
			const int MAX_ITERATIONS = 16;

			for (int i = 0; i < MAX_ITERATIONS; i++)
			{
				double tMid = (tMin + tMax) * 0.5;


				Capsule aAtT = a;
				aAtT.start = a.start + velocityA * tMid;
				aAtT.end = a.end + velocityA * tMid;

				Capsule bAtT = b;
				bAtT.start = b.start + velocityB * tMid;
				bAtT.end = b.end + velocityB * tMid;

				CollisionResult testResult = CapsuleToCapsule(aAtT, bAtT);

				if (testResult.collided)
				{
					tMax = tMid;
					result = testResult;
					result.timeOfImpact = tMid;
				}
				else
				{
					tMin = tMid;
				}

				if (tMax - tMin < 0.0001)
					break;
			}

			return result;
		}

	private:
		static void ClosestPointsOnSegments(
			const Vec3d& p1, const Vec3d& q1,
			const Vec3d& p2, const Vec3d& q2,
			Vec3d& c1, Vec3d& c2)
		{
			Vec3d d1 = q1 - p1;
			Vec3d d2 = q2 - p2;
			Vec3d r = p1 - p2;

			double a = d1.Dot(d1);
			double e = d2.Dot(d2);
			double f = d2.Dot(r);

			double s, t;

			if (a < PrecisionMath::EPSILON && e < PrecisionMath::EPSILON)
			{
				s = t = 0.0;
			}
			else if (a < PrecisionMath::EPSILON)
			{
				s = 0.0;
				t = std::clamp(f / e, 0.0, 1.0);
			}
			else
			{
				double c = d1.Dot(r);
				if (e < PrecisionMath::EPSILON)
				{
					t = 0.0;
					s = std::clamp(-c / a, 0.0, 1.0);
				}
				else
				{
					double b = d1.Dot(d2);
					double denom = a * e - b * b;

					if (denom != 0.0)
						s = std::clamp((b * f - c * e) / denom, 0.0, 1.0);
					else
						s = 0.0;

					t = (b * s + f) / e;

					if (t < 0.0)
					{
						t = 0.0;
						s = std::clamp(-c / a, 0.0, 1.0);
					}
					else if (t > 1.0)
					{
						t = 1.0;
						s = std::clamp((b - c) / a, 0.0, 1.0);
					}
				}
			}

			c1 = p1 + d1 * s;
			c2 = p2 + d2 * t;
		}
	};




	class CMovingObstaclePredictor
	{
	public:
		struct MovingObstacle
		{
			Vec3d position;
			Vec3d velocity;
			Vec3d size;
			int entityIndex;
			double lastUpdate;
		};

	private:
		std::vector<MovingObstacle> m_obstacles;
		std::mutex m_mutex;

	public:
		void UpdateObstacle(int entityIndex, const Vec3d& pos, const Vec3d& vel, const Vec3d& size)
		{
			std::lock_guard<std::mutex> lock(m_mutex);

			for (auto& obs : m_obstacles)
			{
				if (obs.entityIndex == entityIndex)
				{
					obs.position = pos;
					obs.velocity = vel;
					obs.size = size;
					obs.lastUpdate = I::GlobalVars->curtime;
					return;
				}
			}

			MovingObstacle newObs;
			newObs.entityIndex = entityIndex;
			newObs.position = pos;
			newObs.velocity = vel;
			newObs.size = size;
			newObs.lastUpdate = I::GlobalVars->curtime;
			m_obstacles.push_back(newObs);
		}


		bool WillBeBlocked(
			const Vec3d& projectileStart,
			const Vec3d& projectileVelocity,
			double projectileRadius,
			double maxTime,
			Vec3d& outBlockPoint,
			double& outBlockTime)
		{
			std::lock_guard<std::mutex> lock(m_mutex);

			for (const auto& obs : m_obstacles)
			{

				for (double t = 0.0; t < maxTime; t += AIMBOT_TICK_INTERVAL)
				{
					Vec3d projPos = projectileStart + projectileVelocity * t;
					Vec3d obsPos = obs.position + obs.velocity * t;


					Vec3d diff = projPos - obsPos;
					Vec3d expandedSize = obs.size + Vec3d(projectileRadius, projectileRadius, projectileRadius);

					if (std::abs(diff.x) < expandedSize.x &&
						std::abs(diff.y) < expandedSize.y &&
						std::abs(diff.z) < expandedSize.z)
					{
						outBlockPoint = projPos;
						outBlockTime = t;
						return true;
					}
				}
			}

			return false;
		}

		void ClearStaleObstacles(double maxAge = 1.0)
		{
			std::lock_guard<std::mutex> lock(m_mutex);

			double currentTime = I::GlobalVars->curtime;
			m_obstacles.erase(
				std::remove_if(m_obstacles.begin(), m_obstacles.end(),
					[currentTime, maxAge](const MovingObstacle& obs) {
						return currentTime - obs.lastUpdate > maxAge;
					}),
				m_obstacles.end());
		}
	};




	class CSoftBodyCollision
	{
	public:
		struct SoftBodySurface
		{
			Vec3d center;
			Vec3d normal;
			double radius;
			double softness;
		};


		static Vec3d CalculateDeflection(
			const Vec3d& incomingVelocity,
			const SoftBodySurface& surface,
			double penetrationDepth)
		{

			double energyAbsorbed = surface.softness * penetrationDepth;
			double remainingEnergy = 1.0 - std::clamp(energyAbsorbed, 0.0, 0.9);


			double dot = incomingVelocity.Dot(surface.normal);
			Vec3d reflected = incomingVelocity - surface.normal * (2.0 * dot);

			return reflected * remainingEnergy;
		}


		static bool IsInsideSoftBody(
			const Vec3d& point,
			const SoftBodySurface& surface,
			double& outPenetration)
		{
			Vec3d toPoint = point - surface.center;
			double dist = toPoint.Length();


			double effectiveRadius = surface.radius * (1.0 + surface.softness * 0.2);

			if (dist < effectiveRadius)
			{
				outPenetration = effectiveRadius - dist;
				return true;
			}

			return false;
		}
	};




	class CHitboxOverlapWeighting
	{
	public:
		struct OverlapInfo
		{
			int hitboxIndex;
			double overlapVolume;
			double damageMultiplier;
			Vec3d hitPoint;
		};


		static OverlapInfo GetBestHitbox(
			const Vec3d& rayStart,
			const Vec3d& rayDir,
			const std::vector<CHitboxReconstruction::ReconstructedHitbox>& hitboxes,
			double rayLength)
		{
			std::vector<OverlapInfo> overlaps;

			for (size_t i = 0; i < hitboxes.size(); i++)
			{
				const auto& hb = hitboxes[i];
				Vec3d localStart = rayStart - hb.transform.GetTranslation();

				double t = PrecisionMath::RayAABBIntersection(localStart, rayDir, hb.mins, hb.maxs);

				if (t >= 0.0 && t <= rayLength)
				{
					OverlapInfo info;
					info.hitboxIndex = static_cast<int>(i);
					info.hitPoint = rayStart + rayDir * t;


					Vec3d exitPoint = rayStart + rayDir * rayLength;
					Vec3d localExit = exitPoint - hb.transform.GetTranslation();
					double exitT = PrecisionMath::RayAABBIntersection(localExit, rayDir * -1.0, hb.mins, hb.maxs);

					info.overlapVolume = exitT > 0.0 ? exitT : 1.0;


					info.damageMultiplier = (i == 0) ? 3.0 : 1.0;

					overlaps.push_back(info);
				}
			}

			if (overlaps.empty())
				return {};


			std::sort(overlaps.begin(), overlaps.end(),
				[](const OverlapInfo& a, const OverlapInfo& b) {
					return (a.overlapVolume * a.damageMultiplier) > (b.overlapVolume * b.damageMultiplier);
				});

			return overlaps[0];
		}
	};




	class CEdgeSmoothing
	{
	private:
		struct EdgeHistory
		{
			Vec3d position;
			double timestamp;
		};

		std::unordered_map<int, std::deque<EdgeHistory>> m_entityEdges;
		static constexpr size_t MAX_EDGE_HISTORY = 5;

	public:

		Vec3d SmoothEdgePosition(
			int entityIndex,
			const Vec3d& rawPosition,
			const Vec3d& hitboxCenter,
			double edgeThreshold = 2.0)
		{
			double distToCenter = (rawPosition - hitboxCenter).Length();


			if (distToCenter < edgeThreshold)
				return rawPosition;

			auto& history = m_entityEdges[entityIndex];
			history.push_back({ rawPosition, I::GlobalVars->curtime });

			while (history.size() > MAX_EDGE_HISTORY)
				history.pop_front();


			if (history.size() < 2)
				return rawPosition;

			Vec3d smoothed;
			double totalWeight = 0.0;

			for (size_t i = 0; i < history.size(); i++)
			{
				double weight = static_cast<double>(i + 1);
				smoothed += history[i].position * weight;
				totalWeight += weight;
			}

			return smoothed / totalWeight;
		}

		void ClearEntity(int entityIndex)
		{
			m_entityEdges.erase(entityIndex);
		}
	};




	class CMultiHitReconciliation
	{
	public:
		struct HitEvent
		{
			Vec3d position;
			int entityIndex;
			int hitboxIndex;
			double fraction;
			double damage;
			double timestamp;
		};

	private:
		std::vector<HitEvent> m_pendingHits;
		std::mutex m_mutex;

	public:

		void RegisterHit(const HitEvent& hit)
		{
			std::lock_guard<std::mutex> lock(m_mutex);
			m_pendingHits.push_back(hit);
		}


		std::vector<HitEvent> ReconcileHits(double currentTime, double tickDuration)
		{
			std::lock_guard<std::mutex> lock(m_mutex);

			std::vector<HitEvent> thisTickHits;


			for (const auto& hit : m_pendingHits)
			{
				if (currentTime - hit.timestamp < tickDuration)
					thisTickHits.push_back(hit);
			}


			std::sort(thisTickHits.begin(), thisTickHits.end(),
				[](const HitEvent& a, const HitEvent& b) {
					return a.fraction < b.fraction;
				});


			m_pendingHits.erase(
				std::remove_if(m_pendingHits.begin(), m_pendingHits.end(),
					[currentTime, tickDuration](const HitEvent& h) {
						return currentTime - h.timestamp >= tickDuration;
					}),
				m_pendingHits.end());

			return thisTickHits;
		}

		void Clear()
		{
			std::lock_guard<std::mutex> lock(m_mutex);
			m_pendingHits.clear();
		}
	};




	class CAdaptiveRayCount
	{
	public:
		struct RayConfig
		{
			int minRays = 1;
			int maxRays = 16;
			double densityThreshold = 5;
		};

	private:
		RayConfig m_config;

	public:

		int GetOptimalRayCount(
			const Vec3d& origin,
			const std::vector<Vec3d>& entityPositions,
			double searchRadius)
		{

			int nearbyEntities = 0;
			for (const auto& pos : entityPositions)
			{
				if ((pos - origin).Length() < searchRadius)
					nearbyEntities++;
			}


			int rayCount = m_config.minRays + nearbyEntities;
			return std::clamp(rayCount, m_config.minRays, m_config.maxRays);
		}


		void AdjustForPerformance(double frameTime, double targetFrameTime = 15.0)
		{
			if (frameTime > targetFrameTime * 1.2)
			{

				m_config.maxRays = (std::max)(m_config.minRays, m_config.maxRays - 1);
			}
			else if (frameTime < targetFrameTime * 0.5)
			{

				m_config.maxRays = (std::min)(32, m_config.maxRays + 1);
			}
		}

		RayConfig& GetConfig() { return m_config; }
	};




	class CMicroFractionResolver
	{
	public:

		static double ResolveMicroFraction(
			const Vec3d& rayStart,
			const Vec3d& rayDir,
			const Vec3d& hitboxMins,
			const Vec3d& hitboxMaxs,
			int subdivisions = 10)
		{
			double baseFraction = PrecisionMath::RayAABBIntersection(rayStart, rayDir, hitboxMins, hitboxMaxs);

			if (baseFraction < 0.0)
				return -1.0;


			double stepSize = 1.0 / subdivisions;
			double bestFraction = baseFraction;

			for (int i = -subdivisions / 2; i <= subdivisions / 2; i++)
			{
				double testFraction = baseFraction + i * stepSize * 0.1;
				Vec3d testPoint = rayStart + rayDir * testFraction;


				if (testPoint.x >= hitboxMins.x && testPoint.x <= hitboxMaxs.x &&
					testPoint.y >= hitboxMins.y && testPoint.y <= hitboxMaxs.y &&
					testPoint.z >= hitboxMins.z && testPoint.z <= hitboxMaxs.z)
				{
					if (testFraction < bestFraction)
						bestFraction = testFraction;
				}
			}

			return bestFraction;
		}
	};




	class CPenetrationSolver
	{
	public:
		struct PenetrationLayer
		{
			Vec3d entryPoint;
			Vec3d exitPoint;
			double thickness;
			int materialType;
			double damageMultiplier;
		};

		struct PenetrationResult
		{
			std::vector<PenetrationLayer> layers;
			double totalPenetration;
			double finalDamageMultiplier;
			Vec3d finalPosition;
			bool fullyPenetrated;
		};


		static PenetrationResult TracePenetration(
			const Vec3d& start,
			const Vec3d& dir,
			double maxDistance,
			const std::vector<std::pair<Vec3d, Vec3d>>& surfaces,
			const std::vector<int>& materialTypes)
		{
			PenetrationResult result;
			result.totalPenetration = 0.0;
			result.finalDamageMultiplier = 1.0;
			result.fullyPenetrated = true;

			Vec3d currentPos = start;
			double remainingDist = maxDistance;

			for (size_t i = 0; i < surfaces.size() && remainingDist > 0; i++)
			{
				double entryT = PrecisionMath::RayAABBIntersection(currentPos, dir, surfaces[i].first, surfaces[i].second);

				if (entryT < 0 || entryT > remainingDist)
					continue;

				PenetrationLayer layer;
				layer.entryPoint = currentPos + dir * entryT;
				layer.materialType = i < materialTypes.size() ? materialTypes[i] : 0;


				Vec3d insidePoint = layer.entryPoint + dir * 0.1;
				double exitT = PrecisionMath::RayAABBIntersection(insidePoint, dir, surfaces[i].first, surfaces[i].second);

				if (exitT > 0)
				{
					layer.exitPoint = insidePoint + dir * exitT;
					layer.thickness = (layer.exitPoint - layer.entryPoint).Length();
				}
				else
				{
					layer.exitPoint = layer.entryPoint;
					layer.thickness = 0;
				}


				layer.damageMultiplier = GetMaterialDamageMultiplier(layer.materialType, layer.thickness);
				result.finalDamageMultiplier *= layer.damageMultiplier;

				result.layers.push_back(layer);
				result.totalPenetration += layer.thickness;

				currentPos = layer.exitPoint;
				remainingDist -= entryT + layer.thickness;


				if (result.totalPenetration > GetMaxPenetration(layer.materialType))
				{
					result.fullyPenetrated = false;
					break;
				}
			}

			result.finalPosition = currentPos;
			return result;
		}

	private:
		static double GetMaterialDamageMultiplier(int materialType, double thickness)
		{

			const double reductionRates[] = { 0.0, 0.02, 0.1, 0.05 };
			int idx = std::clamp(materialType, 0, 3);
			return (std::max)(0.1, 1.0 - reductionRates[idx] * thickness);
		}

		static double GetMaxPenetration(int materialType)
		{
			const double maxPen[] = { 9999.0, 50.0, 10.0, 30.0 };
			int idx = std::clamp(materialType, 0, 3);
			return maxPen[idx];
		}
	};




	class CRayReflection
	{
	public:
		struct ReflectionResult
		{
			Vec3d reflectedDir;
			Vec3d reflectionPoint;
			double energyRemaining;
			bool validReflection;
		};


		static ReflectionResult CalculateReflection(
			const Vec3d& incomingDir,
			const Vec3d& hitPoint,
			const Vec3d& surfaceNormal,
			double reflectivity = 0.8)
		{
			ReflectionResult result;

			double dot = incomingDir.Dot(surfaceNormal);


			if (dot >= 0)
			{
				result.validReflection = false;
				return result;
			}

			result.reflectedDir = incomingDir - surfaceNormal * (2.0 * dot);
			result.reflectionPoint = hitPoint;
			result.energyRemaining = reflectivity;
			result.validReflection = true;

			return result;
		}


		static bool TraceReflectedRay(
			const ReflectionResult& reflection,
			const std::vector<CHitboxReconstruction::ReconstructedHitbox>& hitboxes,
			double maxDistance,
			Vec3d& outHitPoint,
			int& outHitboxIndex)
		{
			if (!reflection.validReflection)
				return false;

			for (size_t i = 0; i < hitboxes.size(); i++)
			{
				const auto& hb = hitboxes[i];
				Vec3d localStart = reflection.reflectionPoint - hb.transform.GetTranslation();

				double t = PrecisionMath::RayAABBIntersection(localStart, reflection.reflectedDir, hb.mins, hb.maxs);

				if (t > 0.1 && t < maxDistance)
				{
					outHitPoint = reflection.reflectionPoint + reflection.reflectedDir * t;
					outHitboxIndex = static_cast<int>(i);
					return true;
				}
			}

			return false;
		}
	};




	class CBatchRayReorder
	{
	public:
		struct RayTask
		{
			Vec3d start;
			Vec3d dir;
			double maxDist;
			int priority;
			int targetEntity;
		};


		static void OptimizeRayOrder(std::vector<RayTask>& rays)
		{

			std::sort(rays.begin(), rays.end(),
				[](const RayTask& a, const RayTask& b) {
					return a.priority > b.priority;
				});


			std::stable_sort(rays.begin(), rays.end(),
				[](const RayTask& a, const RayTask& b) {
					if (a.priority == b.priority)
						return a.targetEntity < b.targetEntity;
					return false;
				});
		}


		static int CalculatePriority(
			const Vec3d& rayStart,
			const Vec3d& targetCenter,
			double fovAngle)
		{
			Vec3d toTarget = (targetCenter - rayStart).Normalized();
			Vec3d forward(1, 0, 0);

			double dot = toTarget.Dot(forward);
			double angle = std::acos(std::clamp(dot, -1.0, 1.0)) * PrecisionMath::RAD2DEG_D;


			if (angle < fovAngle * 0.25)
				return 3;
			else if (angle < fovAngle * 0.5)
				return 2;
			else if (angle < fovAngle)
				return 1;
			return 0;
		}
	};




	class CPortalOcclusion
	{
	public:
		struct Portal
		{
			Vec3d center;
			Vec3d normal;
			double width;
			double height;
			int areaFrom;
			int areaTo;
			bool isOpen;
		};


		static bool RayPassesThroughPortal(
			const Vec3d& rayStart,
			const Vec3d& rayDir,
			const Portal& portal,
			double maxDist)
		{
			if (!portal.isOpen)
				return false;


			double denom = rayDir.Dot(portal.normal);
			if (std::abs(denom) < PrecisionMath::EPSILON)
				return false;

			double t = (portal.center - rayStart).Dot(portal.normal) / denom;
			if (t < 0 || t > maxDist)
				return false;

			Vec3d hitPoint = rayStart + rayDir * t;
			Vec3d toHit = hitPoint - portal.center;


			double localX = std::abs(toHit.x);
			double localY = std::abs(toHit.y);

			return localX < portal.width * 0.5 && localY < portal.height * 0.5;
		}


		static bool FindPortalPath(
			const Vec3d& start,
			const Vec3d& end,
			const std::vector<Portal>& portals,
			std::vector<const Portal*>& outPath)
		{


			for (const auto& portal : portals)
			{
				if (portal.isOpen)
				{

					Vec3d dir = (end - start).Normalized();
					if (RayPassesThroughPortal(start, dir, portal, (end - start).Length()))
					{
						outPath.push_back(&portal);
					}
				}
			}

			return !outPath.empty();
		}
	};




	class CTemporaryGeometry
	{
	public:
		struct TempGeom
		{
			Vec3d mins;
			Vec3d maxs;
			double spawnTime;
			double lifetime;
			int ownerEntity;
		};

	private:
		std::vector<TempGeom> m_geometry;
		std::mutex m_mutex;

	public:
		void AddGeometry(const TempGeom& geom)
		{
			std::lock_guard<std::mutex> lock(m_mutex);
			m_geometry.push_back(geom);
		}

		void RemoveExpired(double currentTime)
		{
			std::lock_guard<std::mutex> lock(m_mutex);
			m_geometry.erase(
				std::remove_if(m_geometry.begin(), m_geometry.end(),
					[currentTime](const TempGeom& g) {
						return currentTime - g.spawnTime > g.lifetime;
					}),
				m_geometry.end());
		}

		bool CheckCollision(
			const Vec3d& rayStart,
			const Vec3d& rayDir,
			double maxDist,
			double currentTime,
			Vec3d& outHitPoint)
		{
			std::lock_guard<std::mutex> lock(m_mutex);

			double closestT = maxDist;
			bool hit = false;

			for (const auto& geom : m_geometry)
			{
				if (currentTime - geom.spawnTime > geom.lifetime)
					continue;

				double t = PrecisionMath::RayAABBIntersection(rayStart, rayDir, geom.mins, geom.maxs);

				if (t >= 0 && t < closestT)
				{
					closestT = t;
					hit = true;
				}
			}

			if (hit)
				outHitPoint = rayStart + rayDir * closestT;

			return hit;
		}
	};




	class CEntityRotationPredictor
	{
	public:
		struct RotationSample
		{
			Quaternion rotation;
			double timestamp;
		};

	private:
		std::unordered_map<int, std::deque<RotationSample>> m_entityRotations;
		static constexpr size_t MAX_SAMPLES = 10;

	public:
		void RecordRotation(int entityIndex, const Quaternion& rotation, double timestamp)
		{
			auto& samples = m_entityRotations[entityIndex];
			samples.push_back({ rotation, timestamp });
			while (samples.size() > MAX_SAMPLES)
				samples.pop_front();
		}


		Quaternion PredictRotation(int entityIndex, double futureTime)
		{
			auto it = m_entityRotations.find(entityIndex);
			if (it == m_entityRotations.end() || it->second.size() < 2)
				return Quaternion();

			const auto& samples = it->second;


			const auto& latest = samples.back();
			const auto& prev = samples[samples.size() - 2];

			double dt = latest.timestamp - prev.timestamp;
			if (dt < PrecisionMath::EPSILON)
				return latest.rotation;


			double predictionDt = futureTime - latest.timestamp;
			double t = predictionDt / dt;

			return Quaternion::Slerp(prev.rotation, latest.rotation, 1.0 + t);
		}

		void ClearEntity(int entityIndex)
		{
			m_entityRotations.erase(entityIndex);
		}
	};
}
