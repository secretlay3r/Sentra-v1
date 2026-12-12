#pragma once
#include "../../../SDK/SDK.h"
#include "../../../Utils/PrecisionMath/PrecisionMath.h"
#include "../../../SDK/BSP/bspfile.h"
#include <vector>
#include <array>
#include <deque>
#include <mutex>
#include <atomic>
#include <unordered_map>
#include <functional>

namespace AimbotCore
{



	constexpr double AIMBOT_TICK_INTERVAL = 0.015;
	constexpr double MAX_BACKTRACK_TIME = 0.2;
	constexpr double INTERPOLATION_AMOUNT = 0.1;
	constexpr int MAX_CACHED_TICKS = 24;
	constexpr int SIMD_BATCH_SIZE = 4;




	struct Quaternion
	{
		double w = 1.0, x = 0.0, y = 0.0, z = 0.0;

		Quaternion() = default;
		Quaternion(double _w, double _x, double _y, double _z) : w(_w), x(_x), y(_y), z(_z) {}


		static Quaternion FromAxisAngle(const Vec3d& axis, double angle)
		{
			double halfAngle = angle * 0.5;
			double s = std::sin(halfAngle);
			return Quaternion(std::cos(halfAngle), axis.x * s, axis.y * s, axis.z * s);
		}


		static Quaternion FromEuler(double pitch, double yaw, double roll)
		{
			double cy = std::cos(yaw * PrecisionMath::DEG2RAD_D * 0.5);
			double sy = std::sin(yaw * PrecisionMath::DEG2RAD_D * 0.5);
			double cp = std::cos(pitch * PrecisionMath::DEG2RAD_D * 0.5);
			double sp = std::sin(pitch * PrecisionMath::DEG2RAD_D * 0.5);
			double cr = std::cos(roll * PrecisionMath::DEG2RAD_D * 0.5);
			double sr = std::sin(roll * PrecisionMath::DEG2RAD_D * 0.5);

			return Quaternion(
				cr * cp * cy + sr * sp * sy,
				sr * cp * cy - cr * sp * sy,
				cr * sp * cy + sr * cp * sy,
				cr * cp * sy - sr * sp * cy
			);
		}

		Quaternion operator*(const Quaternion& q) const
		{
			return Quaternion(
				w * q.w - x * q.x - y * q.y - z * q.z,
				w * q.x + x * q.w + y * q.z - z * q.y,
				w * q.y - x * q.z + y * q.w + z * q.x,
				w * q.z + x * q.y - y * q.x + z * q.w
			);
		}

		Quaternion Conjugate() const { return Quaternion(w, -x, -y, -z); }

		double Length() const { return std::sqrt(w * w + x * x + y * y + z * z); }

		Quaternion Normalized() const
		{
			double len = Length();
			return len > 0.0 ? Quaternion(w / len, x / len, y / len, z / len) : *this;
		}


		Vec3d Rotate(const Vec3d& v) const
		{
			Quaternion vq(0, v.x, v.y, v.z);
			Quaternion result = (*this) * vq * Conjugate();
			return Vec3d(result.x, result.y, result.z);
		}


		void ToMatrix3x3(double out[3][3]) const
		{
			double xx = x * x, yy = y * y, zz = z * z;
			double xy = x * y, xz = x * z, yz = y * z;
			double wx = w * x, wy = w * y, wz = w * z;

			out[0][0] = 1.0 - 2.0 * (yy + zz);
			out[0][1] = 2.0 * (xy - wz);
			out[0][2] = 2.0 * (xz + wy);
			out[1][0] = 2.0 * (xy + wz);
			out[1][1] = 1.0 - 2.0 * (xx + zz);
			out[1][2] = 2.0 * (yz - wx);
			out[2][0] = 2.0 * (xz - wy);
			out[2][1] = 2.0 * (yz + wx);
			out[2][2] = 1.0 - 2.0 * (xx + yy);
		}


		static Quaternion Slerp(const Quaternion& a, const Quaternion& b, double t)
		{
			double dot = a.w * b.w + a.x * b.x + a.y * b.y + a.z * b.z;
			Quaternion b2 = b;

			if (dot < 0.0)
			{
				dot = -dot;
				b2 = Quaternion(-b.w, -b.x, -b.y, -b.z);
			}

			if (dot > 0.9995)
			{

				return Quaternion(
					a.w + t * (b2.w - a.w),
					a.x + t * (b2.x - a.x),
					a.y + t * (b2.y - a.y),
					a.z + t * (b2.z - a.z)
				).Normalized();
			}

			double theta = std::acos(dot);
			double sinTheta = std::sin(theta);
			double wa = std::sin((1.0 - t) * theta) / sinTheta;
			double wb = std::sin(t * theta) / sinTheta;

			return Quaternion(
				wa * a.w + wb * b2.w,
				wa * a.x + wb * b2.x,
				wa * a.y + wb * b2.y,
				wa * a.z + wb * b2.z
			);
		}
	};




	struct Matrix4x4d
	{
		double m[4][4] = { {1,0,0,0}, {0,1,0,0}, {0,0,1,0}, {0,0,0,1} };

		static Matrix4x4d Identity() { return Matrix4x4d(); }

		static Matrix4x4d FromTranslation(const Vec3d& t)
		{
			Matrix4x4d mat;
			mat.m[0][3] = t.x;
			mat.m[1][3] = t.y;
			mat.m[2][3] = t.z;
			return mat;
		}

		static Matrix4x4d FromQuaternion(const Quaternion& q)
		{
			Matrix4x4d mat;
			double rot[3][3];
			q.ToMatrix3x3(rot);
			for (int i = 0; i < 3; i++)
				for (int j = 0; j < 3; j++)
					mat.m[i][j] = rot[i][j];
			return mat;
		}

		static Matrix4x4d FromMatrix3x4(const matrix3x4& src)
		{
			Matrix4x4d mat;
			for (int i = 0; i < 3; i++)
				for (int j = 0; j < 4; j++)
					mat.m[i][j] = src[i][j];
			return mat;
		}

		void ToMatrix3x4(matrix3x4& out) const
		{
			for (int i = 0; i < 3; i++)
				for (int j = 0; j < 4; j++)
					out[i][j] = static_cast<float>(m[i][j]);
		}

		Matrix4x4d operator*(const Matrix4x4d& other) const
		{
			Matrix4x4d result;
			for (int i = 0; i < 4; i++)
			{
				for (int j = 0; j < 4; j++)
				{
					result.m[i][j] = 0;
					for (int k = 0; k < 4; k++)
						result.m[i][j] += m[i][k] * other.m[k][j];
				}
			}
			return result;
		}

		Vec3d TransformPoint(const Vec3d& p) const
		{
			return Vec3d(
				m[0][0] * p.x + m[0][1] * p.y + m[0][2] * p.z + m[0][3],
				m[1][0] * p.x + m[1][1] * p.y + m[1][2] * p.z + m[1][3],
				m[2][0] * p.x + m[2][1] * p.y + m[2][2] * p.z + m[2][3]
			);
		}

		Vec3d TransformVector(const Vec3d& v) const
		{
			return Vec3d(
				m[0][0] * v.x + m[0][1] * v.y + m[0][2] * v.z,
				m[1][0] * v.x + m[1][1] * v.y + m[1][2] * v.z,
				m[2][0] * v.x + m[2][1] * v.y + m[2][2] * v.z
			);
		}

		Vec3d GetTranslation() const
		{
			return Vec3d(m[0][3], m[1][3], m[2][3]);
		}
	};




	struct InterpolationSample
	{
		Vec3d position;
		Vec3d velocity;
		double time = 0.0;
	};

	class CSubTickInterpolator
	{
	public:

		static Vec3d HermiteInterpolate(
			const Vec3d& p0, const Vec3d& v0,
			const Vec3d& p1, const Vec3d& v1,
			double t)
		{
			double t2 = t * t;
			double t3 = t2 * t;


			double h00 = 2.0 * t3 - 3.0 * t2 + 1.0;
			double h10 = t3 - 2.0 * t2 + t;
			double h01 = -2.0 * t3 + 3.0 * t2;
			double h11 = t3 - t2;

			return p0 * h00 + v0 * h10 + p1 * h01 + v1 * h11;
		}


		static Vec3d CatmullRomInterpolate(
			const Vec3d& p0, const Vec3d& p1,
			const Vec3d& p2, const Vec3d& p3,
			double t)
		{
			double t2 = t * t;
			double t3 = t2 * t;

			return p1 * 1.0 +
				(p2 - p0) * (0.5 * t) +
				(p0 * 2.0 - p1 * 5.0 + p2 * 4.0 - p3) * (0.5 * t2) +
				(p1 * 3.0 - p0 - p2 * 3.0 + p3) * (0.5 * t3);
		}


		static Vec3d GetSubTickEyePosition(
			const std::deque<InterpolationSample>& samples,
			double targetTime)
		{
			if (samples.size() < 2)
				return samples.empty() ? Vec3d() : samples.back().position;


			for (size_t i = 1; i < samples.size(); i++)
			{
				if (samples[i].time >= targetTime)
				{
					const auto& s0 = samples[i - 1];
					const auto& s1 = samples[i];

					double dt = s1.time - s0.time;
					if (dt < PrecisionMath::EPSILON)
						return s0.position;

					double t = (targetTime - s0.time) / dt;
					t = std::clamp(t, 0.0, 1.0);


					Vec3d v0 = s0.velocity * dt;
					Vec3d v1 = s1.velocity * dt;

					return HermiteInterpolate(s0.position, v0, s1.position, v1, t);
				}
			}


			const auto& last = samples.back();
			double dt = targetTime - last.time;
			return last.position + last.velocity * dt;
		}


		static double CalculateInterpolationDelta(
			const Vec3d& interpolated,
			const Vec3d& raw)
		{
			return (interpolated - raw).Length();
		}
	};




	struct HitscanTelemetry
	{
		uint64_t rayId = 0;
		Vec3d origin;
		Vec3d direction;
		std::vector<int> leafOrder;
		double hitFraction = 1.0;
		bool edgeOverlap = false;
		int hitboxIndex = -1;
		int entityIndex = -1;
		double timestamp = 0.0;
	};

	struct ProjectileTelemetry
	{
		uint64_t projectileId = 0;
		std::vector<Vec3d> positions;
		std::vector<Vec3d> velocities;
		std::vector<double> hitFractions;
		std::vector<int> leafTraversal;
		bool usedHighArc = false;
		double flightTime = 0.0;
		int targetEntity = -1;
		double timestamp = 0.0;
	};

	class CTelemetryLogger
	{
	private:
		static std::mutex s_mutex;
		static std::deque<HitscanTelemetry> s_hitscanLogs;
		static std::deque<ProjectileTelemetry> s_projectileLogs;
		static std::atomic<uint64_t> s_nextRayId;
		static std::atomic<uint64_t> s_nextProjectileId;
		static constexpr size_t MAX_LOG_ENTRIES = 1000;

	public:
		static uint64_t BeginHitscanTrace()
		{
			return s_nextRayId.fetch_add(1);
		}

		static void LogHitscan(const HitscanTelemetry& log)
		{
			std::lock_guard<std::mutex> lock(s_mutex);
			s_hitscanLogs.push_back(log);
			while (s_hitscanLogs.size() > MAX_LOG_ENTRIES)
				s_hitscanLogs.pop_front();
		}

		static uint64_t BeginProjectileTrace()
		{
			return s_nextProjectileId.fetch_add(1);
		}

		static void LogProjectile(const ProjectileTelemetry& log)
		{
			std::lock_guard<std::mutex> lock(s_mutex);
			s_projectileLogs.push_back(log);
			while (s_projectileLogs.size() > MAX_LOG_ENTRIES)
				s_projectileLogs.pop_front();
		}

		static std::vector<HitscanTelemetry> GetRecentHitscanLogs(size_t count)
		{
			std::lock_guard<std::mutex> lock(s_mutex);
			std::vector<HitscanTelemetry> result;
			size_t start = s_hitscanLogs.size() > count ? s_hitscanLogs.size() - count : 0;
			for (size_t i = start; i < s_hitscanLogs.size(); i++)
				result.push_back(s_hitscanLogs[i]);
			return result;
		}

		static std::vector<ProjectileTelemetry> GetRecentProjectileLogs(size_t count)
		{
			std::lock_guard<std::mutex> lock(s_mutex);
			std::vector<ProjectileTelemetry> result;
			size_t start = s_projectileLogs.size() > count ? s_projectileLogs.size() - count : 0;
			for (size_t i = start; i < s_projectileLogs.size(); i++)
				result.push_back(s_projectileLogs[i]);
			return result;
		}

		static void Clear()
		{
			std::lock_guard<std::mutex> lock(s_mutex);
			s_hitscanLogs.clear();
			s_projectileLogs.clear();
		}
	};




	class CBSPCollision
	{
	public:

		struct Hull
		{
			Vec3d mins;
			Vec3d maxs;
		};

		static Hull GetProjectileHull(int weaponId)
		{

			switch (weaponId)
			{
			case TF_WEAPON_ROCKETLAUNCHER:
			case TF_WEAPON_ROCKETLAUNCHER_DIRECTHIT:
				return { Vec3d(-4, -4, -4), Vec3d(4, 4, 4) };
			case TF_WEAPON_GRENADELAUNCHER:
			case TF_WEAPON_PIPEBOMBLAUNCHER:
				return { Vec3d(-4, -4, -4), Vec3d(4, 4, 4) };
			case TF_WEAPON_COMPOUND_BOW:
				return { Vec3d(-1, -1, -1), Vec3d(1, 1, 1) };
			case TF_WEAPON_CROSSBOW:
				return { Vec3d(-1, -1, -1), Vec3d(1, 1, 1) };
			default:
				return { Vec3d(-2, -2, -2), Vec3d(2, 2, 2) };
			}
		}


		static bool TraceHull(
			const Vec3d& start,
			const Vec3d& end,
			const Hull& hull,
			std::vector<int>* outLeafOrder = nullptr)
		{

			Vec3d expandedMins = hull.mins;
			Vec3d expandedMaxs = hull.maxs;


			if (BSP::g_BSP.IsLoaded())
			{

				int startLeaf = BSP::g_BSP.PointLeaf(start.ToFloat());
				if (outLeafOrder)
					outLeafOrder->push_back(startLeaf);


				return BSP::g_BSP.TraceRay(start.ToFloat(), end.ToFloat());
			}

			return true;
		}


		static bool IsSolidContent(int contents)
		{
			return (contents & 0x1) || (contents & 0x4000);
		}


		static bool HitsSky(int contents)
		{
			return (contents & 0x4000) != 0;
		}
	};




	class CGeometryIntersection
	{
	public:

		static double RayCapsuleIntersection(
			const Vec3d& rayStart,
			const Vec3d& rayDir,
			const Vec3d& capsuleStart,
			const Vec3d& capsuleEnd,
			double radius)
		{
			Vec3d d = capsuleEnd - capsuleStart;
			Vec3d m = rayStart - capsuleStart;

			double dd = d.Dot(d);
			double nd = rayDir.Dot(d);
			double mn = m.Dot(rayDir);
			double md = m.Dot(d);
			double mm = m.Dot(m);
			double nn = rayDir.Dot(rayDir);


			if (dd < PrecisionMath::EPSILON)
			{

				double a = nn;
				double b = 2.0 * m.Dot(rayDir);
				double c = mm - radius * radius;
				double disc = b * b - 4.0 * a * c;

				if (disc < 0.0)
					return -1.0;

				double t = (-b - std::sqrt(disc)) / (2.0 * a);
				return t >= 0.0 ? t : -1.0;
			}


			double k = mm - radius * radius;


			double a = dd * nn - nd * nd;
			double b = dd * mn - nd * md;
			double c = dd * k - md * md;

			if (std::abs(a) > PrecisionMath::EPSILON)
			{
				double disc = b * b - a * c;
				if (disc >= 0.0)
				{
					double t = (-b - std::sqrt(disc)) / a;
					if (t >= 0.0)
					{
						double y = md + t * nd;
						if (y >= 0.0 && y <= dd)
							return t;
					}
				}
			}


			auto checkCap = [&](const Vec3d& center) -> double
				{
					Vec3d oc = rayStart - center;
					double a = nn;
					double b = 2.0 * oc.Dot(rayDir);
					double c = oc.Dot(oc) - radius * radius;
					double disc = b * b - 4.0 * a * c;

					if (disc < 0.0)
						return -1.0;

					double t = (-b - std::sqrt(disc)) / (2.0 * a);
					return t >= 0.0 ? t : -1.0;
				};

			double t1 = checkCap(capsuleStart);
			double t2 = checkCap(capsuleEnd);

			if (t1 >= 0.0 && (t2 < 0.0 || t1 < t2))
				return t1;
			return t2;
		}


		static double RayOBBIntersection(
			const Vec3d& rayStart,
			const Vec3d& rayDir,
			const Vec3d& boxMins,
			const Vec3d& boxMaxs,
			const Matrix4x4d& transform)
		{

			Matrix4x4d invTransform;


			Vec3d localStart = rayStart - transform.GetTranslation();
			Vec3d localDir = rayDir;

			return PrecisionMath::RayAABBIntersection(localStart, localDir, boxMins, boxMaxs);
		}


		static bool SweptSphereIntersection(
			const Vec3d& sphereStart,
			const Vec3d& sphereEnd,
			double sphereRadius,
			const Vec3d& rayStart,
			const Vec3d& rayDir,
			double& outT)
		{

			Vec3d sphereDir = sphereEnd - sphereStart;
			Vec3d relPos = sphereStart - rayStart;

			double a = sphereDir.Dot(sphereDir) - 2.0 * sphereDir.Dot(rayDir) + rayDir.Dot(rayDir);
			double b = 2.0 * (relPos.Dot(sphereDir) - relPos.Dot(rayDir) - sphereDir.Dot(rayDir) + rayDir.Dot(rayDir));
			double c = relPos.Dot(relPos) - 2.0 * relPos.Dot(rayDir) + rayDir.Dot(rayDir) - sphereRadius * sphereRadius;

			double disc = b * b - 4.0 * a * c;
			if (disc < 0.0)
				return false;

			outT = (-b - std::sqrt(disc)) / (2.0 * a);
			return outT >= 0.0 && outT <= 1.0;
		}
	};




	class CLagCompensation
	{
	public:
		struct LagRecord
		{
			Vec3d position;
			Vec3d velocity;
			double simTime = 0.0;
			matrix3x4 bones[128];
			int tickCount = 0;
		};


		static double GetEffectiveLatency()
		{
			auto* pNetChannel = I::EngineClient->GetNetChannelInfo();
			if (!pNetChannel)
				return 0.0;

			double latency = pNetChannel->GetLatency(FLOW_OUTGOING) + pNetChannel->GetLatency(FLOW_INCOMING);
			double interp = std::max(0.0, static_cast<double>(Vars::Backtrack::Interp.Value));

			return latency + interp + AIMBOT_TICK_INTERVAL;
		}


		static Vec3d GetServerTimePosition(
			const std::deque<LagRecord>& records,
			double serverTime)
		{
			if (records.empty())
				return Vec3d();


			for (size_t i = 1; i < records.size(); i++)
			{
				if (records[i].simTime >= serverTime)
				{
					const auto& r0 = records[i - 1];
					const auto& r1 = records[i];

					double dt = r1.simTime - r0.simTime;
					if (dt < PrecisionMath::EPSILON)
						return r0.position;

					double t = (serverTime - r0.simTime) / dt;
					t = std::clamp(t, 0.0, 1.0);

					return CSubTickInterpolator::HermiteInterpolate(
						r0.position, r0.velocity * dt,
						r1.position, r1.velocity * dt, t);
				}
			}

			return records.back().position;
		}


		static Vec3d PredictServerPosition(
			const Vec3d& currentPos,
			const Vec3d& velocity,
			double predictionTime)
		{
			return currentPos + velocity * predictionTime;
		}
	};




	class CHitboxReconstruction
	{
	public:
		struct ReconstructedHitbox
		{
			Vec3d mins;
			Vec3d maxs;
			Matrix4x4d transform;
			int boneIndex = -1;
			int hitboxIndex = -1;
		};


		static std::vector<ReconstructedHitbox> ReconstructHitboxes(
			CBaseEntity* pEntity,
			const matrix3x4* pBoneMatrices)
		{
			std::vector<ReconstructedHitbox> hitboxes;

			if (!pEntity || !pBoneMatrices)
				return hitboxes;

			auto* pModel = pEntity->GetModel();
			if (!pModel)
				return hitboxes;

			auto* pHDR = I::ModelInfoClient->GetStudiomodel(pModel);
			if (!pHDR)
				return hitboxes;

			auto* pSet = pHDR->pHitboxSet(pEntity->As<CBaseAnimating>()->m_nHitboxSet());
			if (!pSet)
				return hitboxes;

			for (int i = 0; i < pSet->numhitboxes; i++)
			{
				auto* pBox = pSet->pHitbox(i);
				if (!pBox)
					continue;

				ReconstructedHitbox hb;
				hb.mins = Vec3d(pBox->bbmin.x, pBox->bbmin.y, pBox->bbmin.z);
				hb.maxs = Vec3d(pBox->bbmax.x, pBox->bbmax.y, pBox->bbmax.z);
				hb.transform = Matrix4x4d::FromMatrix3x4(pBoneMatrices[pBox->bone]);
				hb.boneIndex = pBox->bone;
				hb.hitboxIndex = i;

				hitboxes.push_back(hb);
			}

			return hitboxes;
		}


		static Vec3d GetHitboxCenter(const ReconstructedHitbox& hb)
		{
			Vec3d localCenter = (hb.mins + hb.maxs) * 0.5;
			return hb.transform.TransformPoint(localCenter);
		}
	};




	class CPVSEnforcement
	{
	public:
		struct PortalState
		{
			int areaFrom = -1;
			int areaTo = -1;
			bool isOpen = true;
		};


		static bool IsTargetPotentiallyVisible(
			const Vec3d& viewerPos,
			const Vec3d& targetPos)
		{
			if (!BSP::g_BSP.IsLoaded())
				return true;

			int viewerLeaf = BSP::g_BSP.PointLeaf(viewerPos.ToFloat());
			int targetLeaf = BSP::g_BSP.PointLeaf(targetPos.ToFloat());

			return BSP::g_BSP.IsLeafVisible(viewerLeaf, targetLeaf);
		}


		static bool IsPathValidThroughPortals(
			const Vec3d& start,
			const Vec3d& end,
			const std::vector<PortalState>& portals)
		{

			for (const auto& portal : portals)
			{
				if (!portal.isOpen)
				{


				}
			}
			return true;
		}
	};




	class CPredictionErrorAnalysis
	{
	public:
		struct ErrorSample
		{
			Vec3d predictedPos;
			Vec3d actualPos;
			double timestamp = 0.0;
		};


		static double CalculateError(const Vec3d& predicted, const Vec3d& actual)
		{
			return (predicted - actual).Length();
		}


		static double GetRecommendedStepSize(
			const std::deque<ErrorSample>& samples,
			double currentStep,
			double errorThreshold = 5.0)
		{
			if (samples.size() < 3)
				return currentStep;

			double avgError = 0.0;
			for (const auto& s : samples)
				avgError += CalculateError(s.predictedPos, s.actualPos);
			avgError /= samples.size();

			if (avgError > errorThreshold)
			{

				return (std::max)(currentStep * 0.5, AIMBOT_TICK_INTERVAL * 0.5);
			}
			else if (avgError < errorThreshold * 0.25)
			{

				return (std::min)(currentStep * 1.5, AIMBOT_TICK_INTERVAL * 2.0);
			}

			return currentStep;
		}
	};




	class CTickCache
	{
	private:
		static std::mutex s_mutex;

		struct EntityCache
		{
			Vec3d position;
			Vec3d velocity;
			std::vector<CHitboxReconstruction::ReconstructedHitbox> hitboxes;
			int tick = -1;
		};

		static std::unordered_map<int, EntityCache> s_entityCache;
		static int s_currentTick;

	public:
		static void BeginTick(int tick)
		{
			std::lock_guard<std::mutex> lock(s_mutex);
			if (tick != s_currentTick)
			{
				s_entityCache.clear();
				s_currentTick = tick;
			}
		}

		static bool GetCachedPosition(int entityIndex, Vec3d& outPos)
		{
			std::lock_guard<std::mutex> lock(s_mutex);
			auto it = s_entityCache.find(entityIndex);
			if (it != s_entityCache.end() && it->second.tick == s_currentTick)
			{
				outPos = it->second.position;
				return true;
			}
			return false;
		}

		static void CacheEntity(
			int entityIndex,
			const Vec3d& position,
			const Vec3d& velocity,
			const std::vector<CHitboxReconstruction::ReconstructedHitbox>& hitboxes)
		{
			std::lock_guard<std::mutex> lock(s_mutex);
			s_entityCache[entityIndex] = { position, velocity, hitboxes, s_currentTick };
		}
	};




	namespace SIMD
	{

		inline void BatchRayAABBTest4(
			const Vec3d rayStarts[4],
			const Vec3d rayDirs[4],
			const Vec3d& boxMins,
			const Vec3d& boxMaxs,
			bool results[4])
		{


			for (int i = 0; i < 4; i++)
			{
				double t = PrecisionMath::RayAABBIntersection(
					rayStarts[i], rayDirs[i], boxMins, boxMaxs);
				results[i] = (t >= 0.0);
			}
		}


		inline int BatchHitboxTest(
			const Vec3d& rayStart,
			const Vec3d& rayDir,
			const std::vector<CHitboxReconstruction::ReconstructedHitbox>& hitboxes,
			double* outFractions)
		{
			int hitCount = 0;
			size_t count = hitboxes.size();


			for (size_t i = 0; i < count; i += 4)
			{
				size_t batchSize = std::min(size_t(4), count - i);

				for (size_t j = 0; j < batchSize; j++)
				{
					const auto& hb = hitboxes[i + j];
					Vec3d localStart = rayStart - hb.transform.GetTranslation();

					double t = PrecisionMath::RayAABBIntersection(
						localStart, rayDir, hb.mins, hb.maxs);

					if (t >= 0.0)
					{
						outFractions[i + j] = t;
						hitCount++;
					}
					else
					{
						outFractions[i + j] = -1.0;
					}
				}
			}

			return hitCount;
		}
	}




	namespace Transform
	{

		inline Vec3d LocalToWorld(const Vec3d& localPos, const Matrix4x4d& entityTransform)
		{
			return entityTransform.TransformPoint(localPos);
		}


		inline Vec3d WorldToLocal(const Vec3d& worldPos, const Matrix4x4d& entityTransform)
		{

			return worldPos - entityTransform.GetTranslation();
		}


		inline Matrix4x4d BuildEntityTransform(const Vec3d& origin, const Vec3d& angles)
		{
			Quaternion q = Quaternion::FromEuler(angles.x, angles.y, angles.z);
			Matrix4x4d rot = Matrix4x4d::FromQuaternion(q);
			Matrix4x4d trans = Matrix4x4d::FromTranslation(origin);
			return trans * rot;
		}


		inline void LogTransform(const char* name, const Vec3d& pos, const Vec3d& angles)
		{

		}
	}




	namespace AxisConsistency
	{




		inline Vec3d NormalizeAngles(const Vec3d& angles)
		{
			Vec3d result;
			result.x = std::clamp(PrecisionMath::NormalizeAngle(angles.x), -89.0, 89.0);
			result.y = PrecisionMath::NormalizeAngle(angles.y);
			result.z = PrecisionMath::NormalizeAngle(angles.z);
			return result;
		}


		inline Vec3d DegreesToRadians(const Vec3d& degrees)
		{
			return Vec3d(
				degrees.x * PrecisionMath::DEG2RAD_D,
				degrees.y * PrecisionMath::DEG2RAD_D,
				degrees.z * PrecisionMath::DEG2RAD_D
			);
		}


		inline Vec3d RadiansToDegrees(const Vec3d& radians)
		{
			return Vec3d(
				radians.x * PrecisionMath::RAD2DEG_D,
				radians.y * PrecisionMath::RAD2DEG_D,
				radians.z * PrecisionMath::RAD2DEG_D
			);
		}


		inline bool IsValidPosition(const Vec3d& pos)
		{
			constexpr double MAX_COORD = 16384.0;
			return std::abs(pos.x) < MAX_COORD &&
				std::abs(pos.y) < MAX_COORD &&
				std::abs(pos.z) < MAX_COORD;
		}


		inline double HammerUnitsToMeters(double hu)
		{
			return hu * 0.01905;
		}

		inline double MetersToHammerUnits(double m)
		{
			return m / 0.01905;
		}
	}




	class CDamageCollision
	{
	public:

		static bool CheckMicroOverlap(
			const Vec3d& rayStart,
			const Vec3d& rayDir,
			const CHitboxReconstruction::ReconstructedHitbox& hitbox,
			double maxDistance,
			double& outFraction)
		{
			Vec3d localStart = rayStart - hitbox.transform.GetTranslation();


			Vec3d expandedMins = hitbox.mins - Vec3d(0.5, 0.5, 0.5);
			Vec3d expandedMaxs = hitbox.maxs + Vec3d(0.5, 0.5, 0.5);

			double t = PrecisionMath::RayAABBIntersection(localStart, rayDir, expandedMins, expandedMaxs);

			if (t >= 0.0 && t <= maxDistance)
			{
				outFraction = t;
				return true;
			}

			return false;
		}


		static int CalculateDamage(
			int baseDamage,
			double distance,
			double falloffStart,
			double falloffEnd,
			bool isHeadshot,
			double headshotMultiplier)
		{
			double damage = baseDamage;


			if (distance > falloffStart)
			{
				double falloff = 1.0 - (distance - falloffStart) / (falloffEnd - falloffStart);
				falloff = std::clamp(falloff, 0.5, 1.0);
				damage *= falloff;
			}


			if (isHeadshot)
				damage *= headshotMultiplier;

			return static_cast<int>(std::ceil(damage));
		}
	};





	class CDeterministicSolver
	{
	public:
		struct TraceResult
		{
			bool hit = false;
			double fraction = 1.0;
			Vec3d hitPoint;
			Vec3d hitNormal;
			int hitboxIndex = -1;
			int entityIndex = -1;
			int leafIndex = -1;
			bool isEdgeHit = false;
		};


		static TraceResult TraceRay(
			const Vec3d& start,
			const Vec3d& end,
			const std::vector<std::pair<int, std::vector<CHitboxReconstruction::ReconstructedHitbox>>>& entityHitboxes,
			std::vector<int>* outLeafOrder = nullptr)
		{
			TraceResult result;
			Vec3d dir = end - start;
			double maxDist = dir.Length();

			if (maxDist < PrecisionMath::EPSILON)
				return result;

			Vec3d dirNorm = dir.Normalized();


			if (BSP::g_BSP.IsLoaded())
			{
				if (!BSP::g_BSP.TraceRay(start.ToFloat(), end.ToFloat()))
				{

					result.hit = true;
					result.fraction = 0.5;
					result.hitPoint = start + dir * result.fraction;
					return result;
				}
			}


			double closestFraction = 1.0;

			for (const auto& [entityIdx, hitboxes] : entityHitboxes)
			{
				for (size_t i = 0; i < hitboxes.size(); i++)
				{
					const auto& hb = hitboxes[i];
					double fraction;

					if (CDamageCollision::CheckMicroOverlap(start, dirNorm, hb, maxDist, fraction))
					{
						if (fraction < closestFraction)
						{
							closestFraction = fraction;
							result.hit = true;
							result.fraction = fraction / maxDist;
							result.hitPoint = start + dir * result.fraction;
							result.hitboxIndex = static_cast<int>(i);
							result.entityIndex = entityIdx;


							Vec3d localStart = start - hb.transform.GetTranslation();
							double normalT = PrecisionMath::RayAABBIntersection(
								localStart, dirNorm, hb.mins, hb.maxs);
							result.isEdgeHit = (normalT < 0.0);
						}
					}
				}
			}

			return result;
		}
	};
}

