#pragma once
#include "AimbotCore.h"
#include "AdvancedSolver.h"
#include "AdvancedCollision.h"
#include "AdvancedTelemetry.h"
#include "AdvancedOptimizations.h"
#include "AdvancedProjectile.h"
#include "AdvancedVisualization.h"
#include <future>
#include <queue>
#include <condition_variable>

namespace AimbotCore
{



	class CThreadPool
	{
	public:
		using Task = std::function<void()>;

	private:
		std::vector<std::thread> m_workers;
		std::queue<Task> m_tasks;
		std::mutex m_queueMutex;
		std::condition_variable m_condition;
		std::atomic<bool> m_stop{ false };
		std::atomic<int> m_activeTasks{ 0 };
		size_t m_threadCount;

	public:
		explicit CThreadPool(size_t numThreads = 0)
		{
			if (numThreads == 0)
				numThreads = std::thread::hardware_concurrency();
			if (numThreads == 0)
				numThreads = 4;

			m_threadCount = numThreads;

			for (size_t i = 0; i < numThreads; i++)
			{
				m_workers.emplace_back([this]() { WorkerThread(); });
			}
		}

		~CThreadPool()
		{
			Shutdown();
		}

		template<typename F, typename... Args>
		auto Submit(F&& func, Args&&... args) -> std::future<decltype(func(args...))>
		{
			using ReturnType = decltype(func(args...));

			auto task = std::make_shared<std::packaged_task<ReturnType()>>(
				std::bind(std::forward<F>(func), std::forward<Args>(args)...)
			);

			std::future<ReturnType> result = task->get_future();

			{
				std::lock_guard<std::mutex> lock(m_queueMutex);
				if (m_stop)
					throw std::runtime_error("ThreadPool stopped");

				m_tasks.emplace([task]() { (*task)(); });
			}

			m_condition.notify_one();
			return result;
		}

		void WaitAll()
		{
			std::unique_lock<std::mutex> lock(m_queueMutex);
			m_condition.wait(lock, [this]() {
				return m_tasks.empty() && m_activeTasks == 0;
			});
		}

		void Shutdown()
		{
			{
				std::lock_guard<std::mutex> lock(m_queueMutex);
				m_stop = true;
			}

			m_condition.notify_all();

			for (auto& worker : m_workers)
			{
				if (worker.joinable())
					worker.join();
			}

			m_workers.clear();
		}

		size_t GetThreadCount() const { return m_threadCount; }
		int GetActiveTasks() const { return m_activeTasks.load(); }
		size_t GetQueueSize() const { return m_tasks.size(); }

	private:
		void WorkerThread()
		{
			while (true)
			{
				Task task;
				{
					std::unique_lock<std::mutex> lock(m_queueMutex);
					m_condition.wait(lock, [this]() {
						return m_stop || !m_tasks.empty();
					});

					if (m_stop && m_tasks.empty())
						return;

					task = std::move(m_tasks.front());
					m_tasks.pop();
					m_activeTasks++;
				}

				task();

				{
					std::lock_guard<std::mutex> lock(m_queueMutex);
					m_activeTasks--;
				}
				m_condition.notify_all();
			}
		}
	};




	class CJobSystem
	{
	public:
		enum class JobPriority : uint8_t
		{
			Low = 0,
			Normal = 1,
			High = 2,
			Critical = 3
		};

		struct Job
		{
			std::function<void()> task;
			JobPriority priority;
			std::string name;
			uint64_t id;
		};

	private:
		struct JobCompare
		{
			bool operator()(const Job& a, const Job& b) const
			{
				return static_cast<uint8_t>(a.priority) < static_cast<uint8_t>(b.priority);
			}
		};

		std::priority_queue<Job, std::vector<Job>, JobCompare> m_pendingJobs;
		std::mutex m_mutex;
		std::atomic<uint64_t> m_nextId{ 0 };
		CThreadPool* m_threadPool = nullptr;

	public:
		void Initialize(CThreadPool* pool)
		{
			m_threadPool = pool;
		}

		uint64_t SubmitJob(std::function<void()> task, JobPriority priority = JobPriority::Normal,
			const std::string& name = "")
		{
			std::lock_guard<std::mutex> lock(m_mutex);

			Job job;
			job.task = std::move(task);
			job.priority = priority;
			job.name = name;
			job.id = m_nextId++;

			m_pendingJobs.push(job);
			return job.id;
		}

		void ProcessJobs(int maxJobs = -1)
		{
			if (!m_threadPool)
				return;

			std::vector<Job> jobsToProcess;

			{
				std::lock_guard<std::mutex> lock(m_mutex);

				int count = 0;
				while (!m_pendingJobs.empty() && (maxJobs < 0 || count < maxJobs))
				{
					jobsToProcess.push_back(m_pendingJobs.top());
					m_pendingJobs.pop();
					count++;
				}
			}


			for (auto& job : jobsToProcess)
			{
				m_threadPool->Submit(job.task);
			}
		}

		size_t GetPendingCount() const
		{
			return m_pendingJobs.size();
		}
	};




	class CEntityStateCache
	{
	public:
		struct EntityState
		{
			Vec3d position;
			Vec3d velocity;
			Vec3d eyePosition;
			Vec3d eyeAngles;
			int health;
			int team;
			bool isAlive;
			bool isVisible;
			double lastUpdate;
			std::vector<CHitboxReconstruction::ReconstructedHitbox> hitboxes;
		};

	private:
		std::unordered_map<int, EntityState> m_states;
		mutable std::shared_mutex m_mutex;
		double m_cacheTimeout = 0.1;

	public:
		void UpdateState(int entityIndex, const EntityState& state)
		{
			std::unique_lock<std::shared_mutex> lock(m_mutex);
			m_states[entityIndex] = state;
		}

		bool GetState(int entityIndex, EntityState& outState) const
		{
			std::shared_lock<std::shared_mutex> lock(m_mutex);

			auto it = m_states.find(entityIndex);
			if (it == m_states.end())
				return false;

			double currentTime = I::GlobalVars->curtime;
			if (currentTime - it->second.lastUpdate > m_cacheTimeout)
				return false;

			outState = it->second;
			return true;
		}

		void RemoveEntity(int entityIndex)
		{
			std::unique_lock<std::shared_mutex> lock(m_mutex);
			m_states.erase(entityIndex);
		}

		void ClearStale()
		{
			std::unique_lock<std::shared_mutex> lock(m_mutex);
			double currentTime = I::GlobalVars->curtime;

			for (auto it = m_states.begin(); it != m_states.end();)
			{
				if (currentTime - it->second.lastUpdate > m_cacheTimeout)
					it = m_states.erase(it);
				else
					++it;
			}
		}

		void Clear()
		{
			std::unique_lock<std::shared_mutex> lock(m_mutex);
			m_states.clear();
		}

		void SetCacheTimeout(double timeout) { m_cacheTimeout = timeout; }

		std::vector<int> GetAllEntityIndices() const
		{
			std::shared_lock<std::shared_mutex> lock(m_mutex);

			std::vector<int> indices;
			for (const auto& [idx, state] : m_states)
				indices.push_back(idx);

			return indices;
		}
	};




	class CTargetEvaluator
	{
	public:
		struct TargetScore
		{
			int entityIndex;
			double totalScore;
			double distanceScore;
			double angleScore;
			double healthScore;
			double threatScore;
			double visibilityScore;
			bool isValid;
		};

		struct EvaluationConfig
		{
			double distanceWeight = 1.0;
			double angleWeight = 2.0;
			double healthWeight = 0.5;
			double threatWeight = 1.0;
			double visibilityWeight = 3.0;
			double maxDistance = 4096.0;
			double maxAngle = 180.0;
		};

	private:
		EvaluationConfig m_config;

	public:
		void SetConfig(const EvaluationConfig& config) { m_config = config; }
		const EvaluationConfig& GetConfig() const { return m_config; }

		TargetScore EvaluateTarget(
			const Vec3d& viewOrigin,
			const Vec3d& viewForward,
			const CEntityStateCache::EntityState& targetState,
			int entityIndex)
		{
			TargetScore score;
			score.entityIndex = entityIndex;
			score.isValid = false;

			if (!targetState.isAlive)
				return score;


			double distance = (targetState.position - viewOrigin).Length();
			if (distance > m_config.maxDistance)
				return score;

			score.distanceScore = 1.0 - (distance / m_config.maxDistance);


			Vec3d toTarget = (targetState.position - viewOrigin).Normalized();
			double dot = toTarget.Dot(viewForward);
			double angle = std::acos(std::clamp(dot, -1.0, 1.0)) * PrecisionMath::RAD2DEG_D;

			if (angle > m_config.maxAngle)
				return score;

			score.angleScore = 1.0 - (angle / m_config.maxAngle);


			score.healthScore = 1.0 - (static_cast<double>(targetState.health) / 450.0);
			score.healthScore = std::clamp(score.healthScore, 0.0, 1.0);


			Vec3d velTowardsUs = viewForward * -1.0;
			double threatDot = targetState.velocity.Normalized().Dot(velTowardsUs);
			score.threatScore = (threatDot + 1.0) * 0.5;


			score.visibilityScore = targetState.isVisible ? 1.0 : 0.0;


			score.totalScore =
				score.distanceScore * m_config.distanceWeight +
				score.angleScore * m_config.angleWeight +
				score.healthScore * m_config.healthWeight +
				score.threatScore * m_config.threatWeight +
				score.visibilityScore * m_config.visibilityWeight;

			score.isValid = true;
			return score;
		}

		std::vector<TargetScore> EvaluateAllTargets(
			const Vec3d& viewOrigin,
			const Vec3d& viewForward,
			const CEntityStateCache& cache)
		{
			std::vector<TargetScore> scores;
			auto indices = cache.GetAllEntityIndices();

			for (int idx : indices)
			{
				CEntityStateCache::EntityState state;
				if (cache.GetState(idx, state))
				{
					TargetScore score = EvaluateTarget(viewOrigin, viewForward, state, idx);
					if (score.isValid)
						scores.push_back(score);
				}
			}


			std::sort(scores.begin(), scores.end(),
				[](const TargetScore& a, const TargetScore& b) {
					return a.totalScore > b.totalScore;
				});

			return scores;
		}
	};




	struct AimResult
	{
		bool valid = false;
		Vec3d aimPoint;
		Vec3d aimAngles;
		int targetEntity = -1;
		int targetHitbox = -1;
		double predictionTime = 0.0;
		double confidence = 0.0;
		std::string failReason;


		ProjectileConfig projectileConfig;
		std::vector<Vec3d> predictedPath;
	};




	class CMasterAimbotSystem
	{
	public:
		struct SystemConfig
		{
			bool enableHitscan = true;
			bool enableProjectile = true;
			bool enableMultiThreading = true;
			bool enableTelemetry = true;
			bool enableVisualization = false;
			int maxTargets = 5;
			double updateRate = 0.015;
		};

	private:

		CThreadPool m_threadPool;
		CJobSystem m_jobSystem;
		CEntityStateCache m_entityCache;
		CTargetEvaluator m_targetEvaluator;


		CMultiPhaseSolver m_hitscanSolver;
		CHybridSolver m_hybridSolver;
		CTickAlignedCache m_tickCache;
		CEarlyOutOptimizer m_earlyOutOptimizer;


		SystemConfig m_config;
		AimResult m_lastResult;
		double m_lastUpdateTime = 0.0;
		std::atomic<bool> m_isProcessing{ false };
		mutable std::shared_mutex m_resultMutex;

		static CMasterAimbotSystem* s_instance;

	public:
		static CMasterAimbotSystem& Instance()
		{
			if (!s_instance)
				s_instance = new CMasterAimbotSystem();
			return *s_instance;
		}

		void Initialize(const SystemConfig& config)
		{
			m_config = config;

			if (m_config.enableMultiThreading)
			{
				m_jobSystem.Initialize(&m_threadPool);
			}

			if (m_config.enableTelemetry)
			{
				CAdvancedTelemetryLogger::LogConfig logConfig;
				logConfig.writeToFile = false;
				CAdvancedTelemetryLogger::Instance().Initialize(logConfig);
			}

			if (m_config.enableVisualization)
			{
				CVisualizationManager::Instance().SetMasterEnabled(true);
			}
		}

		void Shutdown()
		{
			m_threadPool.Shutdown();
			CAdvancedTelemetryLogger::Instance().Shutdown();
			CVisualizationManager::Instance().ClearAll();
		}


		void Update(
			const Vec3d& viewOrigin,
			const Vec3d& viewAngles,
			bool isHitscanWeapon,
			const ProjectileConfig* projectileConfig = nullptr)
		{
			double currentTime = I::GlobalVars->curtime;


			if (currentTime - m_lastUpdateTime < m_config.updateRate)
				return;

			m_lastUpdateTime = currentTime;


			if (m_isProcessing.exchange(true))
				return;


			double pitch = viewAngles.x * PrecisionMath::DEG2RAD_D;
			double yaw = viewAngles.y * PrecisionMath::DEG2RAD_D;
			Vec3d viewForward(
				std::cos(pitch) * std::cos(yaw),
				std::cos(pitch) * std::sin(yaw),
				-std::sin(pitch)
			);

			if (m_config.enableMultiThreading)
			{

				m_jobSystem.SubmitJob([this, viewOrigin, viewForward, viewAngles, isHitscanWeapon, projectileConfig]() {
					ProcessAimInternal(viewOrigin, viewForward, viewAngles, isHitscanWeapon, projectileConfig);
					m_isProcessing = false;
				}, CJobSystem::JobPriority::High, "AimbotProcess");

				m_jobSystem.ProcessJobs();
			}
			else
			{

				ProcessAimInternal(viewOrigin, viewForward, viewAngles, isHitscanWeapon, projectileConfig);
				m_isProcessing = false;
			}
		}


		AimResult GetResult() const
		{
			std::shared_lock<std::shared_mutex> lock(m_resultMutex);
			return m_lastResult;
		}


		void UpdateEntityState(int entityIndex, const CEntityStateCache::EntityState& state)
		{
			m_entityCache.UpdateState(entityIndex, state);
		}

		void RemoveEntity(int entityIndex)
		{
			m_entityCache.RemoveEntity(entityIndex);
		}


		CEntityStateCache& GetEntityCache() { return m_entityCache; }
		CTargetEvaluator& GetTargetEvaluator() { return m_targetEvaluator; }
		SystemConfig& GetConfig() { return m_config; }
		const SystemConfig& GetConfig() const { return m_config; }

	private:
		void ProcessAimInternal(
			const Vec3d& viewOrigin,
			const Vec3d& viewForward,
			const Vec3d& viewAngles,
			bool isHitscanWeapon,
			const ProjectileConfig* projectileConfig)
		{
			AimResult result;
			result.valid = false;


			m_entityCache.ClearStale();


			auto targetScores = m_targetEvaluator.EvaluateAllTargets(viewOrigin, viewForward, m_entityCache);

			if (targetScores.empty())
			{
				result.failReason = "No valid targets";
				SetResult(result);
				return;
			}


			int processedTargets = 0;
			for (const auto& targetScore : targetScores)
			{
				if (processedTargets >= m_config.maxTargets)
					break;

				CEntityStateCache::EntityState targetState;
				if (!m_entityCache.GetState(targetScore.entityIndex, targetState))
					continue;

				if (isHitscanWeapon && m_config.enableHitscan)
				{
					result = ProcessHitscanTarget(viewOrigin, viewAngles, targetState, targetScore.entityIndex);
				}
				else if (!isHitscanWeapon && m_config.enableProjectile && projectileConfig)
				{
					result = ProcessProjectileTarget(viewOrigin, viewAngles, targetState, targetScore.entityIndex, *projectileConfig);
				}

				if (result.valid)
					break;

				processedTargets++;
			}

			if (!result.valid)
				result.failReason = "No hittable targets found";


			if (m_config.enableTelemetry && result.valid)
			{
				CAdvancedTelemetryLogger::Instance().LogRayTrace(
					viewOrigin, (result.aimPoint - viewOrigin).Normalized(),
					1.0, result.targetEntity, result.targetHitbox, true);
			}

			SetResult(result);
		}

		AimResult ProcessHitscanTarget(
			const Vec3d& viewOrigin,
			const Vec3d& viewAngles,
			const CEntityStateCache::EntityState& targetState,
			int entityIndex)
		{
			AimResult result;
			result.valid = false;
			result.targetEntity = entityIndex;

			if (targetState.hitboxes.empty())
			{
				result.failReason = "No hitboxes";
				return result;
			}


			for (size_t i = 0; i < targetState.hitboxes.size(); i++)
			{
				const auto& hitbox = targetState.hitboxes[i];
				Vec3d hitboxCenter = hitbox.transform.GetTranslation() + (hitbox.mins + hitbox.maxs) * 0.5;


				Vec3d toHitbox = hitboxCenter - viewOrigin;
				double dist = toHitbox.Length();
				Vec3d dir = toHitbox / dist;


				double t = PrecisionMath::RayAABBIntersection(
					viewOrigin - hitbox.transform.GetTranslation(),
					dir, hitbox.mins, hitbox.maxs);

				if (t >= 0 && t <= dist)
				{
					result.valid = true;
					result.aimPoint = hitboxCenter;
					result.targetHitbox = static_cast<int>(i);
					result.confidence = 1.0;


					double pitch = -std::asin(dir.z) * PrecisionMath::RAD2DEG_D;
					double yaw = std::atan2(dir.y, dir.x) * PrecisionMath::RAD2DEG_D;
					result.aimAngles = Vec3d(pitch, yaw, 0);

					return result;
				}
			}

			result.failReason = "No hittable hitbox";
			return result;
		}

		AimResult ProcessProjectileTarget(
			const Vec3d& viewOrigin,
			const Vec3d& viewAngles,
			const CEntityStateCache::EntityState& targetState,
			int entityIndex,
			const ProjectileConfig& config)
		{
			AimResult result;
			result.valid = false;
			result.targetEntity = entityIndex;
			result.projectileConfig = config;


			Vec3d predictedTarget = CAdvancedBallisticSolver::SolveForMovingTarget(
				viewOrigin, targetState.position, targetState.velocity, config);


			auto arcs = CMultiArcSolver::FindAllArcs(viewOrigin, predictedTarget, config, 1);

			if (arcs.empty())
			{
				result.failReason = "No valid arc";
				return result;
			}

			const auto& bestArc = arcs[0];

			result.valid = true;
			result.aimPoint = predictedTarget;
			result.aimAngles = bestArc.launchAngles;
			result.predictionTime = bestArc.timeToTarget;
			result.confidence = bestArc.confidence;
			result.predictedPath = bestArc.pathPoints;
			result.targetHitbox = 0;


			if (m_config.enableVisualization)
			{
				CVisualizationManager::Instance().Paths().AddProjectilePath(
					bestArc.pathPoints, Color4::Green(), Color4::Red(), 1.0);
			}

			return result;
		}

		void SetResult(const AimResult& result)
		{
			std::unique_lock<std::shared_mutex> lock(m_resultMutex);
			m_lastResult = result;
		}
	};


	inline CMasterAimbotSystem* CMasterAimbotSystem::s_instance = nullptr;




	class CAimbotPresets
	{
	public:
		static CMasterAimbotSystem::SystemConfig GetDefaultConfig()
		{
			CMasterAimbotSystem::SystemConfig config;
			config.enableHitscan = true;
			config.enableProjectile = true;
			config.enableMultiThreading = true;
			config.enableTelemetry = true;
			config.enableVisualization = false;
			config.maxTargets = 5;
			config.updateRate = 0.015;
			return config;
		}

		static CMasterAimbotSystem::SystemConfig GetPerformanceConfig()
		{
			CMasterAimbotSystem::SystemConfig config;
			config.enableHitscan = true;
			config.enableProjectile = true;
			config.enableMultiThreading = false;
			config.enableTelemetry = false;
			config.enableVisualization = false;
			config.maxTargets = 3;
			config.updateRate = 0.02;
			return config;
		}

		static CMasterAimbotSystem::SystemConfig GetDebugConfig()
		{
			CMasterAimbotSystem::SystemConfig config;
			config.enableHitscan = true;
			config.enableProjectile = true;
			config.enableMultiThreading = false;
			config.enableTelemetry = true;
			config.enableVisualization = true;
			config.maxTargets = 10;
			config.updateRate = 0.015;
			return config;
		}

		static CTargetEvaluator::EvaluationConfig GetAggressiveTargeting()
		{
			CTargetEvaluator::EvaluationConfig config;
			config.distanceWeight = 0.5;
			config.angleWeight = 3.0;
			config.healthWeight = 1.5;
			config.threatWeight = 2.0;
			config.visibilityWeight = 3.0;
			return config;
		}

	static CTargetEvaluator::EvaluationConfig GetDefensiveTargeting()
	{
		CTargetEvaluator::EvaluationConfig config;
		config.distanceWeight = 2.0;
		config.angleWeight = 1.0;
		config.healthWeight = 0.5;
		config.threatWeight = 3.0;
		config.visibilityWeight = 2.0;
		return config;
	}




	static CMasterAimbotSystem::SystemConfig GetRageConfig()
	{
		CMasterAimbotSystem::SystemConfig config;
		config.enableHitscan = true;
		config.enableProjectile = true;
		config.enableMultiThreading = false;
		config.enableTelemetry = false;
		config.enableVisualization = false;
		config.maxTargets = 1;
		config.updateRate = 0.0;
		return config;
	}

	static SolverConfig GetRageSolverConfig()
	{
		SolverConfig config;
		config.maxIterations = 3;
		config.timeoutMs = 0.5;
		config.stochasticSamples = 0;
		config.confidenceThreshold = 0.0;
		config.enableMultiThread = false;
		config.rageMode = true;
		return config;
	}

	static CTargetEvaluator::EvaluationConfig GetRageTargeting()
	{
		CTargetEvaluator::EvaluationConfig config;
		config.distanceWeight = 0.1;
		config.angleWeight = 5.0;
		config.healthWeight = 0.1;
		config.threatWeight = 0.1;
		config.visibilityWeight = 10.0;
		return config;
	}
};






	inline void InitializeAimbotSystem(bool debugMode = false)
	{
		auto config = debugMode ?
			CAimbotPresets::GetDebugConfig() :
			CAimbotPresets::GetDefaultConfig();

		CMasterAimbotSystem::Instance().Initialize(config);
	}


	inline void ShutdownAimbotSystem()
	{
		CMasterAimbotSystem::Instance().Shutdown();
	}


	inline AimResult CalculateAim(
		const Vec3d& viewOrigin,
		const Vec3d& viewAngles,
		bool isHitscanWeapon,
		const ProjectileConfig* projectileConfig = nullptr)
	{
		CMasterAimbotSystem::Instance().Update(viewOrigin, viewAngles, isHitscanWeapon, projectileConfig);
		return CMasterAimbotSystem::Instance().GetResult();
	}
}
