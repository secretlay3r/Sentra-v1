#pragma once
#include "AimbotCore.h"
#include <random>
#include <chrono>
#include <thread>
#include <future>
#include <queue>

namespace AimbotCore
{



	struct SolverConfig
	{

		double coarseStepSize = 0.03;
		double fineStepSize = 0.005;
		double microStepSize = 0.001;
		double switchThreshold = 50.0;
		double microThreshold = 10.0;


		int stochasticSamples = 8;
		double stochasticSpread = 5.0;


		double confidenceThreshold = 0.7;
		double errorDecayRate = 0.9;


		int maxIterations = 100;
		double timeoutMs = 5.0;
		bool enableMultiThread = true;
		int threadCount = 4;
		bool rageMode = false;
	};




	struct SolverStats
	{
		uint64_t totalSolves = 0;
		uint64_t successfulSolves = 0;
		uint64_t timeouts = 0;
		uint64_t deadlocks = 0;
		double avgSolveTimeMs = 0.0;
		double avgIterations = 0.0;
		double avgConfidence = 0.0;


		std::deque<double> solveTimesMs;
		std::deque<double> cpuUsagePercent;
		static constexpr size_t MAX_HISTORY = 100;

		void RecordSolve(double timeMs, int iterations, double confidence, bool success)
		{
			totalSolves++;
			if (success) successfulSolves++;


			avgSolveTimeMs = avgSolveTimeMs * 0.95 + timeMs * 0.05;
			avgIterations = avgIterations * 0.95 + iterations * 0.05;
			avgConfidence = avgConfidence * 0.95 + confidence * 0.05;

			solveTimesMs.push_back(timeMs);
			while (solveTimesMs.size() > MAX_HISTORY)
				solveTimesMs.pop_front();
		}
	};




	struct ConfidenceBand
	{
		Vec3d center;
		Vec3d minBound;
		Vec3d maxBound;
		double confidence = 0.0;
		double uncertainty = 0.0;
		int sampleCount = 0;

		bool IsValid() const { return confidence > 0.0 && sampleCount > 0; }


		Vec3d SamplePoint(std::mt19937& rng) const
		{
			std::uniform_real_distribution<double> dist(-1.0, 1.0);
			return Vec3d(
				center.x + dist(rng) * uncertainty,
				center.y + dist(rng) * uncertainty,
				center.z + dist(rng) * uncertainty * 0.5
			);
		}
	};




	struct StochasticSample
	{
		Vec3d predictedPos;
		Vec3d velocity;
		double probability = 0.0;
		double timeToHit = 0.0;
		bool isValid = false;
	};




	class CMultiPhaseSolver
	{
	public:
		enum class Phase
		{
			Coarse,
			Fine,
			Micro
		};

		struct SolveResult
		{
			Vec3d aimPoint;
			Vec3d predictedTargetPos;
			double timeToHit = 0.0;
			double confidence = 0.0;
			Phase finalPhase = Phase::Coarse;
			int iterations = 0;
			double solveTimeMs = 0.0;
			bool success = false;
			bool deadlock = false;
			ConfidenceBand confidenceBand;
			std::vector<StochasticSample> stochasticSamples;
		};

	private:
		SolverConfig m_config;
		SolverStats m_stats;
		std::mt19937 m_rng;
		std::mutex m_mutex;


		struct HitRecord
		{
			Vec3d predictedPos;
			Vec3d actualPos;
			double error;
			double timestamp;
		};
		std::deque<HitRecord> m_hitHistory;
		static constexpr size_t MAX_HIT_HISTORY = 50;


		std::atomic<bool> m_bSolving{ false };
		std::chrono::steady_clock::time_point m_solveStart;

	public:
		CMultiPhaseSolver()
			: m_rng(std::random_device{}())
		{}


		SolveResult Solve(
			const Vec3d& shooterPos,
			const Vec3d& targetPos,
			const Vec3d& targetVelocity,
			double projectileSpeed,
			double projectileGravity,
			double maxTime = 5.0)
		{
			auto startTime = std::chrono::high_resolution_clock::now();
			m_bSolving = true;
			m_solveStart = std::chrono::steady_clock::now();

			SolveResult result;
			result.predictedTargetPos = targetPos;


			double currentStep = m_config.coarseStepSize;
			Phase currentPhase = Phase::Coarse;
			Vec3d bestAimPoint = targetPos;
			double bestError = std::numeric_limits<double>::max();
			double bestTime = 0.0;

			for (int iter = 0; iter < m_config.maxIterations; iter++)
			{

				if (CheckDeadlock())
				{
					result.deadlock = true;
					m_stats.deadlocks++;
					break;
				}


				for (double t = currentStep; t < maxTime; t += currentStep)
				{
					Vec3d predictedTarget = PredictPosition(targetPos, targetVelocity, t);
					Vec3d toTarget = predictedTarget - shooterPos;
					double dist = toTarget.Length();


					double flightTime = CalculateFlightTime(shooterPos, predictedTarget, projectileSpeed, projectileGravity);

					if (flightTime < 0.0)
						continue;


					double error = std::abs(t - flightTime);

					if (error < bestError)
					{
						bestError = error;
						bestAimPoint = predictedTarget;
						bestTime = t;
					}


					if (dist < m_config.microThreshold && currentPhase != Phase::Micro)
					{
						currentPhase = Phase::Micro;
						currentStep = m_config.microStepSize;
					}
					else if (dist < m_config.switchThreshold && currentPhase == Phase::Coarse)
					{
						currentPhase = Phase::Fine;
						currentStep = m_config.fineStepSize;
					}


					if (error < 0.001)
						break;
				}

				result.iterations = iter + 1;


				if (bestError < 0.01)
					break;
			}

			result.aimPoint = bestAimPoint;
			result.predictedTargetPos = bestAimPoint;
			result.timeToHit = bestTime;
			result.finalPhase = currentPhase;
			result.success = bestError < 0.1;


			result.confidence = CalculateConfidence(bestError);


			result.confidenceBand = GenerateConfidenceBand(bestAimPoint, targetVelocity, result.confidence);


			if (m_config.stochasticSamples > 0)
			{
				result.stochasticSamples = GenerateStochasticSamples(
					shooterPos, targetPos, targetVelocity,
					projectileSpeed, projectileGravity, bestTime);
			}

			auto endTime = std::chrono::high_resolution_clock::now();
			result.solveTimeMs = std::chrono::duration<double, std::milli>(endTime - startTime).count();

			m_bSolving = false;
			m_stats.RecordSolve(result.solveTimeMs, result.iterations, result.confidence, result.success);

			return result;
		}


		std::vector<StochasticSample> GenerateStochasticSamples(
			const Vec3d& shooterPos,
			const Vec3d& targetPos,
			const Vec3d& targetVelocity,
			double projectileSpeed,
			double projectileGravity,
			double baseTime)
		{
			std::vector<StochasticSample> samples;
			samples.reserve(m_config.stochasticSamples);

			std::normal_distribution<double> velDist(0.0, m_config.stochasticSpread);
			std::normal_distribution<double> timeDist(0.0, 0.1);

			for (int i = 0; i < m_config.stochasticSamples; i++)
			{
				StochasticSample sample;


				Vec3d perturbedVel = targetVelocity + Vec3d(
					velDist(m_rng),
					velDist(m_rng),
					velDist(m_rng) * 0.5
				);


				double perturbedTime = baseTime + timeDist(m_rng);
				if (perturbedTime < 0.0) perturbedTime = 0.01;

				sample.predictedPos = PredictPosition(targetPos, perturbedVel, perturbedTime);
				sample.velocity = perturbedVel;
				sample.timeToHit = perturbedTime;


				double deviation = (perturbedVel - targetVelocity).Length();
				sample.probability = std::exp(-deviation * deviation / (2.0 * m_config.stochasticSpread * m_config.stochasticSpread));
				sample.isValid = true;

				samples.push_back(sample);
			}


			double totalProb = 0.0;
			for (const auto& s : samples)
				totalProb += s.probability;
			if (totalProb > 0.0)
			{
				for (auto& s : samples)
					s.probability /= totalProb;
			}

			return samples;
		}


		void RecordHitResult(const Vec3d& predicted, const Vec3d& actual, double timestamp)
		{
			std::lock_guard<std::mutex> lock(m_mutex);

			HitRecord record;
			record.predictedPos = predicted;
			record.actualPos = actual;
			record.error = (predicted - actual).Length();
			record.timestamp = timestamp;

			m_hitHistory.push_back(record);
			while (m_hitHistory.size() > MAX_HIT_HISTORY)
				m_hitHistory.pop_front();


			double avgError = 0.0;
			for (const auto& h : m_hitHistory)
				avgError += h.error;
			avgError /= m_hitHistory.size();


			if (avgError > 20.0)
			{
				m_config.fineStepSize *= 0.9;
				m_config.microStepSize *= 0.9;
			}
			else if (avgError < 5.0 && m_hitHistory.size() > 10)
			{

				m_config.fineStepSize = (std::min)(m_config.fineStepSize * 1.05, 0.01);
				m_config.microStepSize = (std::min)(m_config.microStepSize * 1.05, 0.002);
			}
		}


		const SolverStats& GetStats() const { return m_stats; }
		SolverConfig& GetConfig() { return m_config; }

	private:
		Vec3d PredictPosition(const Vec3d& pos, const Vec3d& vel, double time)
		{
			return pos + vel * time;
		}

		double CalculateFlightTime(const Vec3d& start, const Vec3d& end, double speed, double gravity)
		{
			Vec3d delta = end - start;
			double dist = delta.Length();

			if (speed <= 0.0)
				return -1.0;



			if (std::abs(gravity) < PrecisionMath::EPSILON)
				return dist / speed;


			double time = dist / speed;
			for (int i = 0; i < 5; i++)
			{
				double drop = 0.5 * gravity * time * time;
				double adjustedDist = std::sqrt(delta.x * delta.x + delta.y * delta.y + (delta.z + drop) * (delta.z + drop));
				time = adjustedDist / speed;
			}

			return time;
		}

		double CalculateConfidence(double error)
		{

			double confidence = std::exp(-error * error / 100.0);


			if (!m_hitHistory.empty())
			{
				double historyFactor = static_cast<double>(m_stats.successfulSolves) /
					(std::max)(1ULL, m_stats.totalSolves);
				confidence = confidence * 0.7 + historyFactor * 0.3;
			}

			return std::clamp(confidence, 0.0, 1.0);
		}

		ConfidenceBand GenerateConfidenceBand(const Vec3d& center, const Vec3d& velocity, double confidence)
		{
			ConfidenceBand band;
			band.center = center;
			band.confidence = confidence;


			band.uncertainty = (1.0 - confidence) * 50.0 + 5.0;


			Vec3d velNorm = velocity.Normalized();
			double speed = velocity.Length();
			Vec3d expansion = velNorm * speed * 0.1 + Vec3d(band.uncertainty, band.uncertainty, band.uncertainty * 0.5);

			band.minBound = center - expansion;
			band.maxBound = center + expansion;
			band.sampleCount = m_config.stochasticSamples;

			return band;
		}

		bool CheckDeadlock()
		{
			if (!m_bSolving)
				return false;

			auto now = std::chrono::steady_clock::now();
			double elapsed = std::chrono::duration<double, std::milli>(now - m_solveStart).count();
			return elapsed > m_config.timeoutMs;
		}
	};




	class CCrossTickOptimizer
	{
	public:
		struct TickPrediction
		{
			int tickNumber;
			Vec3d predictedPos;
			Vec3d actualPos;
			double error;
			double timestamp;
		};

	private:
		std::deque<TickPrediction> m_predictions;
		static constexpr size_t MAX_PREDICTIONS = 66;


		Vec3d m_positionBias;
		Vec3d m_velocityBias;
		double m_timeBias = 0.0;

	public:

		void RecordPrediction(int tick, const Vec3d& predicted, double timestamp)
		{
			TickPrediction pred;
			pred.tickNumber = tick;
			pred.predictedPos = predicted;
			pred.timestamp = timestamp;
			pred.error = 0.0;

			m_predictions.push_back(pred);
			while (m_predictions.size() > MAX_PREDICTIONS)
				m_predictions.pop_front();
		}


		void UpdateActual(int tick, const Vec3d& actual)
		{
			for (auto& pred : m_predictions)
			{
				if (pred.tickNumber == tick)
				{
					pred.actualPos = actual;
					pred.error = (pred.predictedPos - actual).Length();


					UpdateBiasCorrections();
					break;
				}
			}
		}


		Vec3d GetCorrectedPrediction(const Vec3d& rawPrediction, const Vec3d& velocity, double time)
		{
			return rawPrediction + m_positionBias + m_velocityBias * time;
		}


		double GetAverageError() const
		{
			if (m_predictions.empty())
				return 0.0;

			double total = 0.0;
			int count = 0;
			for (const auto& p : m_predictions)
			{
				if (p.error > 0.0)
				{
					total += p.error;
					count++;
				}
			}
			return count > 0 ? total / count : 0.0;
		}

	private:
		void UpdateBiasCorrections()
		{
			if (m_predictions.size() < 3)
				return;


			Vec3d totalError;
			int count = 0;

			for (const auto& p : m_predictions)
			{
				if (p.error > 0.0)
				{
					totalError += (p.actualPos - p.predictedPos);
					count++;
				}
			}

			if (count > 0)
			{
				Vec3d avgError = totalError / static_cast<double>(count);


				m_positionBias = m_positionBias * 0.9 + avgError * 0.1;
			}
		}
	};




	class CMultiThreadedArcSolver
	{
	public:
		struct ArcTask
		{
			Vec3d shooterPos;
			Vec3d targetPos;
			Vec3d targetVelocity;
			double projectileSpeed;
			double projectileGravity;
			double pitchMin;
			double pitchMax;
			bool useHighArc;
		};

		struct ArcResult
		{
			Vec3d aimAngles;
			double timeToHit;
			double confidence;
			bool valid;
		};

	private:
		std::vector<std::thread> m_workers;
		std::queue<std::pair<ArcTask, std::promise<ArcResult>>> m_taskQueue;
		std::mutex m_queueMutex;
		std::condition_variable m_condition;
		std::atomic<bool> m_running{ false };
		int m_threadCount = 4;

	public:
		CMultiThreadedArcSolver(int threads = 4)
			: m_threadCount(threads)
		{}

		~CMultiThreadedArcSolver()
		{
			Stop();
		}

		void Start()
		{
			if (m_running)
				return;

			m_running = true;
			for (int i = 0; i < m_threadCount; i++)
			{
				m_workers.emplace_back([this]() { WorkerThread(); });
			}
		}

		void Stop()
		{
			m_running = false;
			m_condition.notify_all();

			for (auto& worker : m_workers)
			{
				if (worker.joinable())
					worker.join();
			}
			m_workers.clear();
		}

		std::future<ArcResult> SubmitTask(const ArcTask& task)
		{
			std::promise<ArcResult> promise;
			auto future = promise.get_future();

			{
				std::lock_guard<std::mutex> lock(m_queueMutex);
				m_taskQueue.push({ task, std::move(promise) });
			}
			m_condition.notify_one();

			return future;
		}


		std::vector<ArcResult> SolveBatch(const std::vector<ArcTask>& tasks)
		{
			std::vector<std::future<ArcResult>> futures;
			futures.reserve(tasks.size());

			for (const auto& task : tasks)
				futures.push_back(SubmitTask(task));

			std::vector<ArcResult> results;
			results.reserve(tasks.size());

			for (auto& future : futures)
				results.push_back(future.get());

			return results;
		}

	private:
		void WorkerThread()
		{
			while (m_running)
			{
				std::pair<ArcTask, std::promise<ArcResult>> item;

				{
					std::unique_lock<std::mutex> lock(m_queueMutex);
					m_condition.wait(lock, [this]() {
						return !m_running || !m_taskQueue.empty();
					});

					if (!m_running && m_taskQueue.empty())
						return;

					if (m_taskQueue.empty())
						continue;

					item = std::move(m_taskQueue.front());
					m_taskQueue.pop();
				}


				ArcResult result = SolveArc(item.first);
				item.second.set_value(result);
			}
		}

		ArcResult SolveArc(const ArcTask& task)
		{
			ArcResult result;
			result.valid = false;

			auto solutions = PrecisionMath::SolveBallisticArc(
				Vec3d(task.shooterPos),
				Vec3d(task.targetPos),
				task.projectileSpeed,
				task.projectileGravity,
				task.pitchMin,
				task.pitchMax
			);

			if (solutions.empty())
				return result;


			const BallisticSolution* selected = nullptr;
			for (const auto& sol : solutions)
			{
				if (sol.m_bHighArc == task.useHighArc)
				{
					selected = &sol;
					break;
				}
			}

			if (!selected && !solutions.empty())
				selected = &solutions[0];

			if (selected && selected->m_bValid)
			{
				result.aimAngles = Vec3d(selected->m_dPitch, selected->m_dYaw, 0.0);
				result.timeToHit = selected->m_dTime;
				result.confidence = 1.0;
				result.valid = true;
			}

			return result;
		}
	};




	class CHybridSolver
	{
	public:

		static BallisticSolution SolveHybrid(
			const Vec3d& start,
			const Vec3d& target,
			double speed,
			double gravity,
			int maxNumericalIterations = 20)
		{

			auto analyticalSolutions = PrecisionMath::SolveBallisticArc(start, target, speed, gravity);

			if (!analyticalSolutions.empty() && analyticalSolutions[0].m_bValid)
				return analyticalSolutions[0];


			return SolveNumerical(start, target, speed, gravity, maxNumericalIterations);
		}

	private:
		static BallisticSolution SolveNumerical(
			const Vec3d& start,
			const Vec3d& target,
			double speed,
			double gravity,
			int maxIterations)
		{
			BallisticSolution result;
			result.m_bValid = false;

			Vec3d delta = target - start;
			double dist2D = delta.Length2D();

			if (dist2D < PrecisionMath::EPSILON)
				return result;


			double yaw = std::atan2(delta.y, delta.x) * PrecisionMath::RAD2DEG_D;
			double pitch = -std::atan2(delta.z, dist2D) * PrecisionMath::RAD2DEG_D;


			for (int i = 0; i < maxIterations; i++)
			{
				Vec3d aimDir = PrecisionMath::AngleVectors(pitch, yaw);
				Vec3d vel = aimDir * speed;


				double timeXY = dist2D / (speed * std::cos(pitch * PrecisionMath::DEG2RAD_D));

				if (timeXY <= 0.0 || timeXY > 10.0)
					break;


				double zAtTime = start.z + vel.z * timeXY - 0.5 * gravity * timeXY * timeXY;
				double error = target.z - zAtTime;

				if (std::abs(error) < 0.1)
				{
					result.m_dPitch = pitch;
					result.m_dYaw = yaw;
					result.m_dTime = timeXY;
					result.m_bValid = true;
					return result;
				}


				double dError = speed * timeXY * std::cos(pitch * PrecisionMath::DEG2RAD_D);

				if (std::abs(dError) < PrecisionMath::EPSILON)
					break;


				pitch += error / dError * 0.5;
				pitch = std::clamp(pitch, -89.0, 89.0);
			}

			return result;
		}
	};




	class CAdaptiveAimSelector
	{
	public:
		struct AimCandidate
		{
			Vec3d position;
			int hitboxIndex;
			double hitProbability;
			double damageMultiplier;
			double score;
		};


		static AimCandidate SelectBest(
			const std::vector<AimCandidate>& candidates,
			bool preferHeadshots = true,
			bool preferHighDamage = true)
		{
			if (candidates.empty())
				return {};

			AimCandidate best = candidates[0];
			double bestScore = -std::numeric_limits<double>::max();

			for (const auto& c : candidates)
			{
				double score = c.hitProbability;

				if (preferHighDamage)
					score *= c.damageMultiplier;


				if (preferHeadshots && c.hitboxIndex == 0)
					score *= 1.5;

				if (score > bestScore)
				{
					bestScore = score;
					best = c;
				}
			}

			best.score = bestScore;
			return best;
		}
	};




	class CHistoricalBehaviorModel
	{
	public:
		struct BehaviorSample
		{
			Vec3d position;
			Vec3d velocity;
			Vec3d acceleration;
			int flags;
			double timestamp;
		};

	private:
		std::unordered_map<int, std::deque<BehaviorSample>> m_entityHistory;
		static constexpr size_t MAX_SAMPLES = 66;

	public:
		void RecordBehavior(int entityIndex, const BehaviorSample& sample)
		{
			auto& history = m_entityHistory[entityIndex];
			history.push_back(sample);
			while (history.size() > MAX_SAMPLES)
				history.pop_front();
		}


		Vec3d PredictPosition(int entityIndex, double futureTime)
		{
			auto it = m_entityHistory.find(entityIndex);
			if (it == m_entityHistory.end() || it->second.size() < 3)
				return Vec3d();

			const auto& history = it->second;
			const auto& latest = history.back();


			Vec3d avgAccel;
			for (size_t i = 1; i < history.size(); i++)
			{
				double dt = history[i].timestamp - history[i - 1].timestamp;
				if (dt > 0.0)
				{
					Vec3d accel = (history[i].velocity - history[i - 1].velocity) / dt;
					avgAccel += accel;
				}
			}
			avgAccel = avgAccel / static_cast<double>(history.size() - 1);


			return latest.position + latest.velocity * futureTime + avgAccel * (0.5 * futureTime * futureTime);
		}


		bool IsStrafer(int entityIndex)
		{
			auto it = m_entityHistory.find(entityIndex);
			if (it == m_entityHistory.end() || it->second.size() < 10)
				return false;


			int directionChanges = 0;
			for (size_t i = 1; i < it->second.size(); i++)
			{
				double dot = it->second[i].velocity.Dot(it->second[i - 1].velocity);
				if (dot < 0.0)
					directionChanges++;
			}

			return directionChanges > static_cast<int>(it->second.size()) / 4;
		}

		void ClearEntity(int entityIndex)
		{
			m_entityHistory.erase(entityIndex);
		}
	};




	class CReactionDelaySimulator
	{
	public:

		static double GetSimulatedDelay(double baseDelay = 0.2, double variance = 0.05)
		{
			static std::mt19937 rng(std::random_device{}());
			std::normal_distribution<double> dist(baseDelay, variance);
			return (std::max)(0.05, dist(rng));
		}


		static Vec3d ApplyReactionDelay(
			const Vec3d& currentPos,
			const Vec3d& velocity,
			double reactionDelay)
		{
			return currentPos + velocity * reactionDelay;
		}
	};




	class CSolverProfiler
	{
	public:
		struct ProfileData
		{
			double cpuTimeMs = 0.0;
			size_t memoryBytes = 0;
			int activeThreads = 0;
			double solverUtilization = 0.0;
		};

	private:
		std::deque<ProfileData> m_history;
		std::chrono::steady_clock::time_point m_frameStart;
		static constexpr size_t MAX_HISTORY = 100;

	public:
		void BeginFrame()
		{
			m_frameStart = std::chrono::steady_clock::now();
		}

		void EndFrame(size_t memUsed, int threads)
		{
			auto now = std::chrono::steady_clock::now();
			double elapsed = std::chrono::duration<double, std::milli>(now - m_frameStart).count();

			ProfileData data;
			data.cpuTimeMs = elapsed;
			data.memoryBytes = memUsed;
			data.activeThreads = threads;
			data.solverUtilization = elapsed / 15.0;

			m_history.push_back(data);
			while (m_history.size() > MAX_HISTORY)
				m_history.pop_front();
		}

		double GetAverageCpuTime() const
		{
			if (m_history.empty())
				return 0.0;

			double total = 0.0;
			for (const auto& p : m_history)
				total += p.cpuTimeMs;
			return total / m_history.size();
		}

		double GetPeakCpuTime() const
		{
			double peak = 0.0;
			for (const auto& p : m_history)
				peak = (std::max)(peak, p.cpuTimeMs);
			return peak;
		}

		const std::deque<ProfileData>& GetHistory() const { return m_history; }
	};
}
