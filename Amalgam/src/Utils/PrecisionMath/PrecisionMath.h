#pragma once
#include <cmath>
#include <algorithm>
#include <limits>
#include <optional>
#include <vector>
#include "../../SDK/SDK.h"

// Double-precision vector for accurate ballistic calculations
struct Vec3d
{
	double x = 0.0, y = 0.0, z = 0.0;

	Vec3d() = default;
	Vec3d(double _x, double _y, double _z) : x(_x), y(_y), z(_z) {}
	explicit Vec3d(const Vec3& v) : x(v.x), y(v.y), z(v.z) {}

	Vec3 ToFloat() const { return Vec3(static_cast<float>(x), static_cast<float>(y), static_cast<float>(z)); }

	Vec3d operator+(const Vec3d& v) const { return { x + v.x, y + v.y, z + v.z }; }
	Vec3d operator-(const Vec3d& v) const { return { x - v.x, y - v.y, z - v.z }; }
	Vec3d operator*(double s) const { return { x * s, y * s, z * s }; }
	Vec3d operator/(double s) const { return { x / s, y / s, z / s }; }
	Vec3d& operator+=(const Vec3d& v) { x += v.x; y += v.y; z += v.z; return *this; }
	Vec3d& operator-=(const Vec3d& v) { x -= v.x; y -= v.y; z -= v.z; return *this; }
	Vec3d& operator*=(double s) { x *= s; y *= s; z *= s; return *this; }

	double Dot(const Vec3d& v) const { return x * v.x + y * v.y + z * v.z; }
	double Length() const { return std::sqrt(x * x + y * y + z * z); }
	double Length2D() const { return std::sqrt(x * x + y * y); }
	double LengthSqr() const { return x * x + y * y + z * z; }
	double Length2DSqr() const { return x * x + y * y; }

	Vec3d Normalized() const
	{
		double len = Length();
		return len > 0.0 ? *this / len : Vec3d();
	}

	bool IsValid() const
	{
		return std::isfinite(x) && std::isfinite(y) && std::isfinite(z);
	}

	bool IsZero(double tolerance = 1e-9) const
	{
		return std::abs(x) < tolerance && std::abs(y) < tolerance && std::abs(z) < tolerance;
	}
};

// Ballistic solution result
struct BallisticSolution
{
	double m_dPitch = 0.0;       // Pitch angle in degrees
	double m_dYaw = 0.0;         // Yaw angle in degrees
	double m_dTime = 0.0;        // Time to target in seconds
	bool m_bHighArc = false;     // True if this is the high arc solution
	bool m_bValid = false;       // Whether solution is valid

	// Convert to float for engine use
	float GetPitchFloat() const { return static_cast<float>(m_dPitch); }
	float GetYawFloat() const { return static_cast<float>(m_dYaw); }
	float GetTimeFloat() const { return static_cast<float>(m_dTime); }
};

namespace PrecisionMath
{
	// Constants
	constexpr double PI_D = 3.14159265358979323846;
	constexpr double DEG2RAD_D = PI_D / 180.0;
	constexpr double RAD2DEG_D = 180.0 / PI_D;
	constexpr double EPSILON = 1e-9;
	constexpr double SOURCE_GRAVITY = 800.0;
	constexpr double SOURCE_TICK_INTERVAL = 0.015; // 66.67 tick

	// Angle utilities
	inline double NormalizeAngle(double angle)
	{
		while (angle > 180.0) angle -= 360.0;
		while (angle < -180.0) angle += 360.0;
		return angle;
	}

	inline bool IsValidAngle(double pitch, double yaw)
	{
		return std::isfinite(pitch) && std::isfinite(yaw) &&
			pitch >= -89.0 && pitch <= 89.0;
	}

	// Vector angle calculation (double precision)
	inline Vec3d CalcAngle(const Vec3d& src, const Vec3d& dst)
	{
		Vec3d delta = dst - src;
		double len2D = delta.Length2D();

		double pitch = 0.0, yaw = 0.0;

		if (len2D > EPSILON)
		{
			pitch = -std::atan2(delta.z, len2D) * RAD2DEG_D;
			yaw = std::atan2(delta.y, delta.x) * RAD2DEG_D;
		}
		else if (delta.z > 0.0)
		{
			pitch = -90.0;
		}
		else if (delta.z < 0.0)
		{
			pitch = 90.0;
		}

		return Vec3d(pitch, yaw, 0.0);
	}

	// Forward vector from angles (double precision)
	inline Vec3d AngleVectors(double pitch, double yaw)
	{
		double cp = std::cos(pitch * DEG2RAD_D);
		double sp = std::sin(pitch * DEG2RAD_D);
		double cy = std::cos(yaw * DEG2RAD_D);
		double sy = std::sin(yaw * DEG2RAD_D);

		return Vec3d(cp * cy, cp * sy, -sp);
	}

	// ============================================
	// PARAMETRIC PROJECTILE MOTION SOLVER
	// p(t) = p0 + v0*t + 0.5*g*t^2
	// ============================================

	// Solve time-to-target using quadratic formula
	// Returns up to 2 valid times (low arc, high arc)
	inline std::vector<double> SolveTimeToTarget(
		const Vec3d& vStart,
		const Vec3d& vTarget,
		double dSpeed,
		double dGravity)
	{
		std::vector<double> solutions;

		if (dSpeed <= 0.0)
			return solutions;

		Vec3d delta = vTarget - vStart;
		double dist2D = delta.Length2D();
		double dz = delta.z;

		// For zero gravity, it's a straight line
		if (std::abs(dGravity) < EPSILON)
		{
			double dist = delta.Length();
			if (dist > EPSILON)
			{
				double time = dist / dSpeed;
				if (time > 0.0 && time < 10.0)
					solutions.push_back(time);
			}
			return solutions;
		}

		// Full 3D ballistic solution using quartic reduction
		// Time is found by solving: dist2D = v*cos(theta)*t
		//                           dz = v*sin(theta)*t - 0.5*g*t^2
		// Eliminating theta gives a quartic in t, but we can simplify:

		double v2 = dSpeed * dSpeed;
		double v4 = v2 * v2;
		double g = dGravity;
		double g2 = g * g;

		// Discriminant for the pitch angle solution
		// root = v^4 - g*(g*dist2D^2 + 2*dz*v^2)
		double dist2D_sq = dist2D * dist2D;
		double root = v4 - g * (g * dist2D_sq + 2.0 * dz * v2);

		if (root < 0.0)
			return solutions; // No valid trajectory

		double sqrt_root = std::sqrt(root);

		// Two possible pitch angles (low and high arc)
		double tanTheta_low = (v2 - sqrt_root) / (g * dist2D);
		double tanTheta_high = (v2 + sqrt_root) / (g * dist2D);

		// For each valid pitch, calculate time
		auto calcTime = [&](double tanTheta) -> std::optional<double>
			{
				double theta = std::atan(tanTheta);
				double cosTheta = std::cos(theta);

				if (std::abs(cosTheta) < EPSILON)
					return std::nullopt;

				double time = dist2D / (cosTheta * dSpeed);

				// Validate time is positive and reasonable
				if (time > 0.0 && time < 10.0)
					return time;

				return std::nullopt;
			};

		// Low arc solution
		if (auto timeLow = calcTime(tanTheta_low))
			solutions.push_back(*timeLow);

		// High arc solution (only if significantly different)
		if (auto timeHigh = calcTime(tanTheta_high))
		{
			// Only add if it's meaningfully different from low arc
			if (solutions.empty() || std::abs(solutions[0] - *timeHigh) > 0.01)
				solutions.push_back(*timeHigh);
		}

		// Sort by time (prefer shorter flight time)
		std::sort(solutions.begin(), solutions.end());

		return solutions;
	}

	// Full ballistic solution with multiple arcs
	inline std::vector<BallisticSolution> SolveBallisticArc(
		const Vec3d& vStart,
		const Vec3d& vTarget,
		double dSpeed,
		double dGravity,
		double dPitchMin = -89.0,
		double dPitchMax = 89.0)
	{
		std::vector<BallisticSolution> results;

		if (dSpeed <= 0.0)
			return results;

		Vec3d delta = vTarget - vStart;
		double dist2D = delta.Length2D();
		double dz = delta.z;

		// Zero gravity case
		if (std::abs(dGravity) < EPSILON)
		{
			Vec3d angles = CalcAngle(vStart, vTarget);
			if (angles.x >= dPitchMin && angles.x <= dPitchMax)
			{
				BallisticSolution sol;
				sol.m_dPitch = angles.x;
				sol.m_dYaw = angles.y;
				sol.m_dTime = delta.Length() / dSpeed;
				sol.m_bHighArc = false;
				sol.m_bValid = sol.m_dTime > 0.0 && sol.m_dTime < 10.0;
				if (sol.m_bValid)
					results.push_back(sol);
			}
			return results;
		}

		double v2 = dSpeed * dSpeed;
		double v4 = v2 * v2;
		double g = dGravity;

		double dist2D_sq = dist2D * dist2D;
		double root = v4 - g * (g * dist2D_sq + 2.0 * dz * v2);

		if (root < 0.0)
			return results;

		double sqrt_root = std::sqrt(root);

		// Yaw is simply the direction to target in 2D
		double yaw = std::atan2(delta.y, delta.x) * RAD2DEG_D;

		// Calculate both arc solutions
		auto calcSolution = [&](double tanTheta, bool bHighArc) -> std::optional<BallisticSolution>
			{
				double theta = std::atan(tanTheta);
				double pitch = -theta * RAD2DEG_D; // Negative because Source uses inverted pitch

				// Check pitch limits
				if (pitch < dPitchMin || pitch > dPitchMax)
					return std::nullopt;

				double cosTheta = std::cos(theta);
				if (std::abs(cosTheta) < EPSILON)
					return std::nullopt;

				double time = dist2D / (cosTheta * dSpeed);

				if (time <= 0.0 || time > 10.0)
					return std::nullopt;

				BallisticSolution sol;
				sol.m_dPitch = pitch;
				sol.m_dYaw = yaw;
				sol.m_dTime = time;
				sol.m_bHighArc = bHighArc;
				sol.m_bValid = true;

				return sol;
			};

		// Low arc (preferred)
		double tanTheta_low = (v2 - sqrt_root) / (g * dist2D);
		if (auto sol = calcSolution(tanTheta_low, false))
			results.push_back(*sol);

		// High arc
		double tanTheta_high = (v2 + sqrt_root) / (g * dist2D);
		if (auto sol = calcSolution(tanTheta_high, true))
			results.push_back(*sol);

		return results;
	}

	// ============================================
	// PROJECTILE POSITION AT TIME
	// ============================================
	inline Vec3d GetProjectilePosition(
		const Vec3d& vStart,
		const Vec3d& vVelocity,
		double dGravity,
		double dTime)
	{
		// p(t) = p0 + v0*t + 0.5*g*t^2
		Vec3d pos = vStart + vVelocity * dTime;
		pos.z -= 0.5 * dGravity * dTime * dTime;
		return pos;
	}

	// ============================================
	// NEWTON-RAPHSON REFINEMENT
	// Iteratively improve time-to-target estimate
	// ============================================
	inline double RefineTimeToTarget(
		const Vec3d& vStart,
		const Vec3d& vTarget,
		double dSpeed,
		double dGravity,
		double dInitialTime,
		int iMaxIterations = 5,
		double dTolerance = 0.001)
	{
		double t = dInitialTime;

		for (int i = 0; i < iMaxIterations; i++)
		{
			Vec3d delta = vTarget - vStart;
			double dist2D = delta.Length2D();

			if (dist2D < EPSILON)
				break;

			// Calculate where projectile would be at time t
			double z_at_t = vStart.z + (delta.z / t + 0.5 * dGravity * t) * t - 0.5 * dGravity * t * t;

			// Error in z position
			double error = vTarget.z - z_at_t;

			if (std::abs(error) < dTolerance)
				break;

			// Derivative of error with respect to t
			// d(error)/dt = -g*t
			double deriv = -dGravity * t;

			if (std::abs(deriv) < EPSILON)
				break;

			// Newton-Raphson step
			double dt = error / deriv;
			t += dt * 0.5; // Damped update for stability

			// Ensure t stays positive and reasonable
			t = std::clamp(t, 0.001, 10.0);
		}

		return t;
	}

	// ============================================
	// RAY-HITBOX INTERSECTION (fraction-preserving)
	// ============================================
	inline double RayAABBIntersection(
		const Vec3d& vRayStart,
		const Vec3d& vRayDir,
		const Vec3d& vMins,
		const Vec3d& vMaxs)
	{
		double tMin = 0.0;
		double tMax = std::numeric_limits<double>::max();

		for (int i = 0; i < 3; i++)
		{
			double rayComp = (i == 0) ? vRayDir.x : (i == 1) ? vRayDir.y : vRayDir.z;
			double startComp = (i == 0) ? vRayStart.x : (i == 1) ? vRayStart.y : vRayStart.z;
			double minComp = (i == 0) ? vMins.x : (i == 1) ? vMins.y : vMins.z;
			double maxComp = (i == 0) ? vMaxs.x : (i == 1) ? vMaxs.y : vMaxs.z;

			if (std::abs(rayComp) < EPSILON)
			{
				// Ray parallel to slab
				if (startComp < minComp || startComp > maxComp)
					return -1.0;
			}
			else
			{
				double invD = 1.0 / rayComp;
				double t1 = (minComp - startComp) * invD;
				double t2 = (maxComp - startComp) * invD;

				if (t1 > t2) std::swap(t1, t2);

				tMin = std::max(tMin, t1);
				tMax = std::min(tMax, t2);

				if (tMin > tMax)
					return -1.0;
			}
		}

		return tMin;
	}

	// Check if any overlap exists (for micro-hit detection)
	inline bool HasAnyOverlap(
		const Vec3d& vRayStart,
		const Vec3d& vRayDir,
		const Vec3d& vMins,
		const Vec3d& vMaxs,
		double dMaxDist)
	{
		double t = RayAABBIntersection(vRayStart, vRayDir, vMins, vMaxs);
		return t >= 0.0 && t <= dMaxDist;
	}

	// ============================================
	// DRAG MODEL (optional deterministic)
	// v(t+dt) = v(t)*(1 - k*dt) - g*dt
	// ============================================
	inline Vec3d ApplyDrag(
		const Vec3d& vVelocity,
		double dDragCoeff,
		double dGravity,
		double dDeltaTime)
	{
		Vec3d newVel = vVelocity * (1.0 - dDragCoeff * dDeltaTime);
		newVel.z -= dGravity * dDeltaTime;
		return newVel;
	}

	// Simulate projectile with drag over multiple ticks
	inline Vec3d SimulateProjectileWithDrag(
		Vec3d vPos,
		Vec3d vVelocity,
		double dGravity,
		double dDragCoeff,
		int iTicks)
	{
		for (int i = 0; i < iTicks; i++)
		{
			vVelocity = ApplyDrag(vVelocity, dDragCoeff, dGravity, SOURCE_TICK_INTERVAL);
			vPos += vVelocity * SOURCE_TICK_INTERVAL;
		}
		return vPos;
	}
}
