#pragma once
#include "AimbotCore.h"
#include "AdvancedSolver.h"
#include <random>

namespace AimbotCore
{



	struct ProjectileConfig
	{
		double initialSpeed = 0.0;
		double gravity = 800.0;
		double dragCoefficient = 0.0;
		double lifetime = 10.0;
		double hullWidth = 0.0;
		double hullHeight = 0.0;
		bool hasGravity = true;
		bool isPiercing = false;
		int maxBounces = 0;
		double bounceCoefficient = 0.0;
		double splashRadius = 0.0;
		Vec3d spawnOffset;


		static ProjectileConfig Rocket() {
			ProjectileConfig c;
			c.initialSpeed = 1100.0;
			c.gravity = 0.0;
			c.hasGravity = false;
			c.hullWidth = 3.0;
			c.hullHeight = 3.0;
			c.splashRadius = 146.0;
			return c;
		}

		static ProjectileConfig Grenade() {
			ProjectileConfig c;
			c.initialSpeed = 1200.0;
			c.gravity = 800.0;
			c.hasGravity = true;
			c.hullWidth = 4.0;
			c.hullHeight = 4.0;
			c.maxBounces = 2;
			c.bounceCoefficient = 0.6;
			c.splashRadius = 146.0;
			return c;
		}

		static ProjectileConfig Arrow() {
			ProjectileConfig c;
			c.initialSpeed = 1875.0;
			c.gravity = 800.0 * 0.5;
			c.hasGravity = true;
			c.hullWidth = 1.0;
			c.hullHeight = 1.0;
			return c;
		}

		static ProjectileConfig Flare() {
			ProjectileConfig c;
			c.initialSpeed = 2000.0;
			c.gravity = 800.0 * 0.3;
			c.hasGravity = true;
			c.hullWidth = 2.0;
			c.hullHeight = 2.0;
			return c;
		}

		static ProjectileConfig Syringe() {
			ProjectileConfig c;
			c.initialSpeed = 1000.0;
			c.gravity = 800.0 * 0.3;
			c.hasGravity = true;
			c.hullWidth = 1.0;
			c.hullHeight = 1.0;
			return c;
		}
	};




	class CMultiArcSolver
	{
	public:
		struct ArcSolution
		{
			Vec3d launchAngles;
			double timeToTarget;
			double arcHeight;
			bool isHighArc;
			double confidence;
			std::vector<Vec3d> pathPoints;
		};


		static std::vector<ArcSolution> FindAllArcs(
			const Vec3d& origin,
			const Vec3d& target,
			const ProjectileConfig& config,
			int maxArcs = 2)
		{
			std::vector<ArcSolution> solutions;

			Vec3d diff = target - origin;
			double horizontalDist = std::sqrt(diff.x * diff.x + diff.y * diff.y);
			double verticalDist = diff.z;

			if (horizontalDist < 1.0)
			{

				if (!config.hasGravity || config.gravity == 0)
				{
					ArcSolution sol;
					sol.launchAngles = Vec3d(0, 0, verticalDist > 0 ? 90 : -90);
					sol.timeToTarget = std::abs(verticalDist) / config.initialSpeed;
					sol.arcHeight = 0;
					sol.isHighArc = false;
					sol.confidence = 1.0;
					solutions.push_back(sol);
				}
				return solutions;
			}

			double speed = config.initialSpeed;
			double g = config.hasGravity ? config.gravity : 0.0;

			if (g == 0)
			{

				double dist = diff.Length();
				double time = dist / speed;

				Vec3d dir = diff.Normalized();
				double pitch = std::asin(dir.z) * PrecisionMath::RAD2DEG_D;
				double yaw = std::atan2(diff.y, diff.x) * PrecisionMath::RAD2DEG_D;

				ArcSolution sol;
				sol.launchAngles = Vec3d(pitch, yaw, 0);
				sol.timeToTarget = time;
				sol.arcHeight = 0;
				sol.isHighArc = false;
				sol.confidence = 1.0;
				solutions.push_back(sol);
				return solutions;
			}



			double speedSq = speed * speed;
			double x = horizontalDist;
			double y = verticalDist;
			double gx2 = g * x * x;

			double discriminant = speedSq * speedSq - g * (gx2 + 2.0 * y * speedSq);

			if (discriminant < 0)
				return solutions;

			double sqrtDisc = std::sqrt(discriminant);


			double angle1 = std::atan((speedSq + sqrtDisc) / (g * x));
			double angle2 = std::atan((speedSq - sqrtDisc) / (g * x));

			double yaw = std::atan2(diff.y, diff.x) * PrecisionMath::RAD2DEG_D;


			if (!std::isnan(angle2) && std::abs(angle2) < M_PI / 2.0)
			{
				double pitch = angle2 * PrecisionMath::RAD2DEG_D;
				double time = x / (speed * std::cos(angle2));

				if (time > 0 && time < config.lifetime)
				{
					ArcSolution sol;
					sol.launchAngles = Vec3d(pitch, yaw, 0);
					sol.timeToTarget = time;
					sol.arcHeight = CalculateArcHeight(speed, angle2, g, time);
					sol.isHighArc = false;
					sol.confidence = 0.9;
					GeneratePathPoints(origin, sol, config, sol.pathPoints);
					solutions.push_back(sol);
				}
			}


			if (maxArcs > 1 && !std::isnan(angle1) && std::abs(angle1) < M_PI / 2.0)
			{
				double pitch = angle1 * PrecisionMath::RAD2DEG_D;
				double time = x / (speed * std::cos(angle1));

				if (time > 0 && time < config.lifetime && angle1 != angle2)
				{
					ArcSolution sol;
					sol.launchAngles = Vec3d(pitch, yaw, 0);
					sol.timeToTarget = time;
					sol.arcHeight = CalculateArcHeight(speed, angle1, g, time);
					sol.isHighArc = true;
					sol.confidence = 0.7;
					GeneratePathPoints(origin, sol, config, sol.pathPoints);
					solutions.push_back(sol);
				}
			}

			return solutions;
		}

	private:
		static double CalculateArcHeight(double speed, double angle, double g, double time)
		{
			double vy = speed * std::sin(angle);
			double tPeak = vy / g;

			if (tPeak < 0 || tPeak > time)
				return 0;

			return vy * tPeak - 0.5 * g * tPeak * tPeak;
		}

		static void GeneratePathPoints(
			const Vec3d& origin,
			const ArcSolution& sol,
			const ProjectileConfig& config,
			std::vector<Vec3d>& points)
		{
			points.clear();

			double pitch = sol.launchAngles.x * PrecisionMath::DEG2RAD_D;
			double yaw = sol.launchAngles.y * PrecisionMath::DEG2RAD_D;

			Vec3d velocity(
				config.initialSpeed * std::cos(pitch) * std::cos(yaw),
				config.initialSpeed * std::cos(pitch) * std::sin(yaw),
				config.initialSpeed * std::sin(pitch)
			);

			int steps = static_cast<int>(sol.timeToTarget / AIMBOT_TICK_INTERVAL) + 1;
			steps = (std::min)(steps, 200);

			Vec3d pos = origin;
			for (int i = 0; i <= steps; i++)
			{
				points.push_back(pos);

				double dt = AIMBOT_TICK_INTERVAL;
				if (config.hasGravity)
					velocity.z -= config.gravity * dt;

				pos = pos + velocity * dt;
			}
		}
	};




	class CWindModel
	{
	public:
		struct WindConfig
		{
			Vec3d baseDirection;
			double baseSpeed;
			double gustFrequency;
			double gustAmplitude;
			double turbulence;
			bool enabled;
		};

	private:
		WindConfig m_config;
		std::mt19937 m_rng;
		double m_gustPhase = 0.0;

	public:
		CWindModel()
		{
			m_config.enabled = false;
			m_config.baseDirection = Vec3d(1, 0, 0);
			m_config.baseSpeed = 0.0;
			m_config.gustFrequency = 0.5;
			m_config.gustAmplitude = 0.3;
			m_config.turbulence = 0.1;
			m_rng.seed(static_cast<unsigned>(std::time(nullptr)));
		}

		void SetConfig(const WindConfig& config) { m_config = config; }


		Vec3d GetWindAt(const Vec3d& position, double time)
		{
			if (!m_config.enabled || m_config.baseSpeed == 0)
				return Vec3d();


			Vec3d wind = m_config.baseDirection * m_config.baseSpeed;


			double gustFactor = std::sin(time * m_config.gustFrequency * 2.0 * M_PI);
			wind = wind * (1.0 + gustFactor * m_config.gustAmplitude);


			if (m_config.turbulence > 0)
			{
				double turbX = std::sin(position.x * 0.01 + time);
				double turbY = std::sin(position.y * 0.01 + time * 1.3);
				double turbZ = std::sin(position.z * 0.01 + time * 0.7);

				wind.x += turbX * m_config.turbulence * m_config.baseSpeed;
				wind.y += turbY * m_config.turbulence * m_config.baseSpeed;
				wind.z += turbZ * m_config.turbulence * m_config.baseSpeed * 0.5;
			}

			return wind;
		}


		Vec3d ApplyWindToVelocity(const Vec3d& velocity, const Vec3d& position, double time, double dt)
		{
			if (!m_config.enabled)
				return velocity;

			Vec3d wind = GetWindAt(position, time);


			Vec3d relVel = velocity - wind;
			double dragFactor = 0.001;

			Vec3d windForce = (wind - velocity) * dragFactor;
			return velocity + windForce * dt;
		}
	};




	class CAdvancedBallisticSolver
	{
	public:
		struct BallisticResult
		{
			Vec3d impactPoint;
			Vec3d impactVelocity;
			double flightTime;
			double totalDistance;
			int bounceCount;
			bool reachedTarget;
			std::vector<Vec3d> trajectory;
			std::vector<double> timestamps;
		};


		static BallisticResult SimulateTrajectory(
			const Vec3d& origin,
			const Vec3d& initialVelocity,
			const ProjectileConfig& config,
			const Vec3d* targetPosition = nullptr,
			double targetRadius = 0.0,
			CWindModel* windModel = nullptr)
		{
			BallisticResult result;
			result.reachedTarget = false;
			result.bounceCount = 0;
			result.totalDistance = 0.0;

			Vec3d pos = origin;
			Vec3d vel = initialVelocity;
			double time = 0.0;
			double dt = AIMBOT_TICK_INTERVAL;

			Vec3d prevPos = pos;

			while (time < config.lifetime)
			{
				result.trajectory.push_back(pos);
				result.timestamps.push_back(time);


				if (targetPosition)
				{
					double distToTarget = (pos - *targetPosition).Length();
					if (distToTarget < targetRadius + config.hullWidth)
					{
						result.reachedTarget = true;
						result.impactPoint = pos;
						result.impactVelocity = vel;
						result.flightTime = time;
						return result;
					}
				}


				if (config.hasGravity)
					vel.z -= config.gravity * dt;


				if (config.dragCoefficient > 0)
				{
					double speed = vel.Length();
					if (speed > 0)
					{
						double dragForce = config.dragCoefficient * speed * speed;
						Vec3d dragVec = vel.Normalized() * (-dragForce * dt);
						vel = vel + dragVec;
					}
				}


				if (windModel)
					vel = windModel->ApplyWindToVelocity(vel, pos, time, dt);


				prevPos = pos;
				pos = pos + vel * dt;
				result.totalDistance += (pos - prevPos).Length();

				time += dt;
			}

			result.impactPoint = pos;
			result.impactVelocity = vel;
			result.flightTime = time;

			return result;
		}


		static Vec3d SolveForMovingTarget(
			const Vec3d& origin,
			const Vec3d& targetPos,
			const Vec3d& targetVel,
			const ProjectileConfig& config,
			int maxIterations = 10,
			double tolerance = 1.0)
		{
			Vec3d predictedTarget = targetPos;
			double lastTime = 0.0;

			for (int iter = 0; iter < maxIterations; iter++)
			{

				auto arcs = CMultiArcSolver::FindAllArcs(origin, predictedTarget, config, 1);
				if (arcs.empty())
					break;

				double flightTime = arcs[0].timeToTarget;


				Vec3d newPredicted = targetPos + targetVel * flightTime;

				double diff = (newPredicted - predictedTarget).Length();
				predictedTarget = newPredicted;

				if (diff < tolerance)
					break;

				lastTime = flightTime;
			}

			return predictedTarget;
		}
	};




	class CHullSweepCollision
	{
	public:
		struct SweepResult
		{
			bool hit;
			Vec3d hitPoint;
			Vec3d hitNormal;
			double fraction;
			int hitEntity;
			int hitContents;
		};


		static SweepResult SweepBox(
			const Vec3d& start,
			const Vec3d& end,
			const Vec3d& mins,
			const Vec3d& maxs,
			const std::vector<std::pair<Vec3d, Vec3d>>& obstacles)
		{
			SweepResult result;
			result.hit = false;
			result.fraction = 1.0;
			result.hitEntity = -1;

			Vec3d direction = end - start;
			double length = direction.Length();
			if (length < PrecisionMath::EPSILON)
				return result;

			direction = direction / length;


			for (size_t i = 0; i < obstacles.size(); i++)
			{
				const auto& [obsMin, obsMax] = obstacles[i];


				Vec3d expandedMin = obsMin - maxs;
				Vec3d expandedMax = obsMax - mins;

				double t = PrecisionMath::RayAABBIntersection(start, direction, expandedMin, expandedMax);

				if (t >= 0 && t < result.fraction * length)
				{
					result.hit = true;
					result.fraction = t / length;
					result.hitPoint = start + direction * t;
					result.hitEntity = static_cast<int>(i);


					Vec3d center = (obsMin + obsMax) * 0.5;
					Vec3d toHit = result.hitPoint - center;


					double ax = std::abs(toHit.x / (expandedMax.x - expandedMin.x));
					double ay = std::abs(toHit.y / (expandedMax.y - expandedMin.y));
					double az = std::abs(toHit.z / (expandedMax.z - expandedMin.z));

					if (ax > ay && ax > az)
						result.hitNormal = Vec3d(toHit.x > 0 ? 1 : -1, 0, 0);
					else if (ay > az)
						result.hitNormal = Vec3d(0, toHit.y > 0 ? 1 : -1, 0);
					else
						result.hitNormal = Vec3d(0, 0, toHit.z > 0 ? 1 : -1);
				}
			}

			return result;
		}


		static SweepResult SweepSphere(
			const Vec3d& start,
			const Vec3d& end,
			double radius,
			const std::vector<std::pair<Vec3d, Vec3d>>& obstacles)
		{

			Vec3d mins(-radius, -radius, -radius);
			Vec3d maxs(radius, radius, radius);
			return SweepBox(start, end, mins, maxs, obstacles);
		}
	};




	class CBounceSolver
	{
	public:
		struct BounceResult
		{
			Vec3d position;
			Vec3d velocity;
			Vec3d normal;
			double energyRemaining;
		};


		static BounceResult CalculateBounce(
			const Vec3d& position,
			const Vec3d& velocity,
			const Vec3d& normal,
			double bounceCoeff)
		{
			BounceResult result;


			double dot = velocity.Dot(normal);
			result.velocity = velocity - normal * (2.0 * dot) * bounceCoeff;
			result.position = position + normal * 0.1;
			result.normal = normal;
			result.energyRemaining = bounceCoeff * bounceCoeff;

			return result;
		}


		static std::vector<Vec3d> SimulateBounces(
			const Vec3d& start,
			const Vec3d& initialVelocity,
			const ProjectileConfig& config,
			const std::vector<std::pair<Vec3d, Vec3d>>& obstacles,
			int maxBounces)
		{
			std::vector<Vec3d> path;
			path.push_back(start);

			Vec3d pos = start;
			Vec3d vel = initialVelocity;
			int bounces = 0;

			while (bounces < maxBounces && bounces < config.maxBounces)
			{

				Vec3d nextPos = pos + vel * 0.1;

				Vec3d mins(-config.hullWidth, -config.hullWidth, -config.hullHeight);
				Vec3d maxs(config.hullWidth, config.hullWidth, config.hullHeight);

				auto sweep = CHullSweepCollision::SweepBox(pos, nextPos, mins, maxs, obstacles);

				if (sweep.hit)
				{
					path.push_back(sweep.hitPoint);
					auto bounce = CalculateBounce(sweep.hitPoint, vel, sweep.hitNormal, config.bounceCoefficient);
					pos = bounce.position;
					vel = bounce.velocity;
					bounces++;
				}
				else
				{
					pos = nextPos;
					path.push_back(pos);
				}


				if (config.hasGravity)
					vel.z -= config.gravity * 0.1;


				if (vel.Length() < 10.0)
					break;
			}

			return path;
		}
	};




	class CSplashDamageCalculator
	{
	public:
		struct SplashResult
		{
			double damage;
			bool inRange;
			bool hasLineOfSight;
			double distanceFromCenter;
		};


		static SplashResult CalculateSplash(
			const Vec3d& explosionCenter,
			const Vec3d& targetPosition,
			double splashRadius,
			double baseDamage,
			bool checkLOS = false)
		{
			SplashResult result;

			result.distanceFromCenter = (targetPosition - explosionCenter).Length();
			result.inRange = result.distanceFromCenter <= splashRadius;
			result.hasLineOfSight = true;

			if (!result.inRange)
			{
				result.damage = 0;
				return result;
			}


			double falloff = 1.0 - (result.distanceFromCenter / splashRadius);
			falloff = (std::max)(0.0, falloff);

			result.damage = baseDamage * falloff;

			return result;
		}


		static Vec3d FindOptimalSplashPoint(
			const Vec3d& targetCenter,
			const Vec3d& targetMins,
			const Vec3d& targetMaxs,
			double splashRadius,
			const Vec3d& shooterPos)
		{

			Vec3d groundPoint = targetCenter;
			groundPoint.z = targetMins.z;


			Vec3d toShooter = (shooterPos - groundPoint).Normalized();
			groundPoint = groundPoint + toShooter * (splashRadius * 0.1);

			return groundPoint;
		}
	};




	class CSpawnPointCalculator
	{
	public:
		struct SpawnInfo
		{
			Vec3d position;
			Vec3d direction;
			Vec3d muzzleOffset;
			double spreadAngle;
		};


		static SpawnInfo CalculateSpawnPoint(
			const Vec3d& eyePosition,
			const Vec3d& eyeAngles,
			const Vec3d& playerVelocity,
			const ProjectileConfig& config)
		{
			SpawnInfo info;


			double pitch = eyeAngles.x * PrecisionMath::DEG2RAD_D;
			double yaw = eyeAngles.y * PrecisionMath::DEG2RAD_D;

			info.direction = Vec3d(
				std::cos(pitch) * std::cos(yaw),
				std::cos(pitch) * std::sin(yaw),
				-std::sin(pitch)
			);


			info.muzzleOffset = config.spawnOffset;


			Vec3d right(
				std::sin(yaw),
				-std::cos(yaw),
				0
			);

			Vec3d up(
				std::sin(pitch) * std::cos(yaw),
				std::sin(pitch) * std::sin(yaw),
				std::cos(pitch)
			);

			info.position = eyePosition +
				info.direction * info.muzzleOffset.x +
				right * info.muzzleOffset.y +
				up * info.muzzleOffset.z;

			info.spreadAngle = 0.0;

			return info;
		}


		static Vec3d AdjustVelocityForPlayerMovement(
			const Vec3d& baseVelocity,
			const Vec3d& playerVelocity,
			double inheritanceFactor = 0.0)
		{
			return baseVelocity + playerVelocity * inheritanceFactor;
		}
	};




	class CProjectilePathPredictor
	{
	public:
		struct PathPoint
		{
			Vec3d position;
			Vec3d velocity;
			double time;
			int leafIndex;
			bool isCollision;
		};


		static std::vector<PathPoint> PredictPath(
			const Vec3d& start,
			const Vec3d& initialVelocity,
			const ProjectileConfig& config,
			double maxTime,
			const CBSPLeafCache* leafCache = nullptr,
			const std::vector<std::pair<Vec3d, Vec3d>>* obstacles = nullptr)
		{
			std::vector<PathPoint> path;

			Vec3d pos = start;
			Vec3d vel = initialVelocity;
			double time = 0.0;
			double dt = AIMBOT_TICK_INTERVAL;

			while (time < maxTime && time < config.lifetime)
			{
				PathPoint point;
				point.position = pos;
				point.velocity = vel;
				point.time = time;
				point.leafIndex = -1;
				point.isCollision = false;


				if (leafCache)
				{

					point.leafIndex = 0;
				}


				if (obstacles && !obstacles->empty())
				{
					Vec3d nextPos = pos + vel * dt;
					Vec3d mins(-config.hullWidth, -config.hullWidth, -config.hullHeight);
					Vec3d maxs(config.hullWidth, config.hullWidth, config.hullHeight);

					auto sweep = CHullSweepCollision::SweepBox(pos, nextPos, mins, maxs, *obstacles);
					if (sweep.hit)
					{
						point.isCollision = true;
						point.position = sweep.hitPoint;
						path.push_back(point);
						break;
					}
				}

				path.push_back(point);


				if (config.hasGravity)
					vel.z -= config.gravity * dt;

				if (config.dragCoefficient > 0)
				{
					double speed = vel.Length();
					if (speed > 0)
					{
						double drag = config.dragCoefficient * speed * dt;
						vel = vel - vel.Normalized() * drag;
					}
				}

				pos = pos + vel * dt;
				time += dt;
			}

			return path;
		}
	};




	class CChargeWeaponCalculator
	{
	public:
		struct ChargeLevel
		{
			double chargeTime;
			double speedMultiplier;
			double damageMultiplier;
		};


		static double GetChargedSpeed(
			double baseSpeed,
			double currentChargeTime,
			double maxChargeTime,
			double maxSpeedMultiplier)
		{
			if (maxChargeTime <= 0)
				return baseSpeed;

			double chargePercent = std::clamp(currentChargeTime / maxChargeTime, 0.0, 1.0);
			double multiplier = 1.0 + (maxSpeedMultiplier - 1.0) * chargePercent;

			return baseSpeed * multiplier;
		}


		static double CalculateRequiredCharge(
			const Vec3d& origin,
			const Vec3d& target,
			double baseSpeed,
			double maxChargeTime,
			double maxSpeedMultiplier,
			double gravity)
		{
			double distance = (target - origin).Length();


			double minCharge = 0.0;
			double maxCharge = maxChargeTime;

			for (int i = 0; i < 10; i++)
			{
				double midCharge = (minCharge + maxCharge) / 2.0;
				double speed = GetChargedSpeed(baseSpeed, midCharge, maxChargeTime, maxSpeedMultiplier);


				double maxRange = (speed * speed) / gravity;

				if (maxRange < distance)
					minCharge = midCharge;
				else
					maxCharge = midCharge;
			}

			return (minCharge + maxCharge) / 2.0;
		}
	};




	class CInterceptCalculator
	{
	public:
		struct InterceptResult
		{
			Vec3d interceptPoint;
			double interceptTime;
			Vec3d requiredAimAngles;
			bool possible;
			double confidence;
		};


		static InterceptResult CalculateIntercept(
			const Vec3d& shooterPos,
			const Vec3d& targetPos,
			const Vec3d& targetVel,
			const ProjectileConfig& config)
		{
			InterceptResult result;
			result.possible = false;


			Vec3d predictedPos = targetPos;
			double lastTime = 0.0;

			for (int iter = 0; iter < 20; iter++)
			{

				auto arcs = CMultiArcSolver::FindAllArcs(shooterPos, predictedPos, config, 1);
				if (arcs.empty())
					break;

				double flightTime = arcs[0].timeToTarget;


				Vec3d newPredicted = targetPos + targetVel * flightTime;


				if ((newPredicted - predictedPos).Length() < 1.0)
				{
					result.possible = true;
					result.interceptPoint = predictedPos;
					result.interceptTime = flightTime;
					result.requiredAimAngles = arcs[0].launchAngles;
					result.confidence = 1.0 - (iter * 0.05);
					return result;
				}

				predictedPos = newPredicted;
				lastTime = flightTime;
			}

			return result;
		}


		static Vec3d CalculateLeadOffset(
			const Vec3d& shooterPos,
			const Vec3d& targetPos,
			const Vec3d& targetVel,
			double projectileSpeed)
		{
			double distance = (targetPos - shooterPos).Length();
			double flightTime = distance / projectileSpeed;

			return targetVel * flightTime;
		}
	};
}
