#pragma once
#include "AimbotCore.h"
#include "AdvancedSolver.h"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <chrono>
#include <functional>

namespace AimbotCore
{



	struct TelemetryEntry
	{
		enum class Type : uint8_t
		{
			RayTrace,
			ProjectilePath,
			HitDetection,
			PredictionError,
			SolverIteration,
			PerformanceMetric,
			CollisionEvent,
			TargetSwitch,
			MissAnalysis,
			Custom
		};

		Type type;
		uint64_t timestamp;
		uint32_t frameNumber;
		uint32_t tickNumber;
		int entityIndex;
		Vec3d position;
		Vec3d direction;
		Vec3d velocity;
		double value1;
		double value2;
		double value3;
		int intValue1;
		int intValue2;
		std::string message;
		bool success;
	};




	template<typename T, size_t SIZE>
	class TelemetryRingBuffer
	{
	private:
		std::array<T, SIZE> m_buffer;
		std::atomic<size_t> m_writeIndex{ 0 };
		std::atomic<size_t> m_readIndex{ 0 };
		std::atomic<size_t> m_count{ 0 };
		mutable std::mutex m_mutex;

	public:
		bool Push(const T& item)
		{
			std::lock_guard<std::mutex> lock(m_mutex);

			size_t writeIdx = m_writeIndex.load();
			m_buffer[writeIdx] = item;
			m_writeIndex = (writeIdx + 1) % SIZE;

			if (m_count < SIZE)
				m_count++;

			return true;
		}

		bool Pop(T& item)
		{
			std::lock_guard<std::mutex> lock(m_mutex);

			if (m_count == 0)
				return false;

			size_t readIdx = m_readIndex.load();
			item = m_buffer[readIdx];
			m_readIndex = (readIdx + 1) % SIZE;
			m_count--;

			return true;
		}

		size_t Count() const { return m_count.load(); }
		bool IsEmpty() const { return m_count.load() == 0; }
		bool IsFull() const { return m_count.load() >= SIZE; }

		void Clear()
		{
			std::lock_guard<std::mutex> lock(m_mutex);
			m_writeIndex = 0;
			m_readIndex = 0;
			m_count = 0;
		}


		std::vector<T> GetAll() const
		{
			std::lock_guard<std::mutex> lock(m_mutex);
			std::vector<T> result;
			result.reserve(m_count);

			size_t idx = m_readIndex.load();
			for (size_t i = 0; i < m_count; i++)
			{
				result.push_back(m_buffer[idx]);
				idx = (idx + 1) % SIZE;
			}

			return result;
		}
	};




	class CAdvancedTelemetryLogger
	{
	public:
		struct LogConfig
		{
			bool enableRayTracing = true;
			bool enableProjectiles = true;
			bool enablePrediction = true;
			bool enablePerformance = true;
			bool enableCollision = true;
			bool enableMissAnalysis = true;
			bool writeToFile = false;
			std::string logFilePath = "aimbot_telemetry.log";
			size_t maxEntriesInMemory = 10000;
		};

	private:
		LogConfig m_config;
		TelemetryRingBuffer<TelemetryEntry, 10000> m_buffer;
		std::ofstream m_fileStream;
		std::mutex m_fileMutex;
		uint32_t m_frameCounter = 0;
		std::chrono::high_resolution_clock::time_point m_startTime;

		static CAdvancedTelemetryLogger* s_instance;

	public:
		static CAdvancedTelemetryLogger& Instance()
		{
			if (!s_instance)
				s_instance = new CAdvancedTelemetryLogger();
			return *s_instance;
		}

		void Initialize(const LogConfig& config)
		{
			m_config = config;
			m_startTime = std::chrono::high_resolution_clock::now();

			if (m_config.writeToFile)
			{
				std::lock_guard<std::mutex> lock(m_fileMutex);
				m_fileStream.open(m_config.logFilePath, std::ios::out | std::ios::trunc);
				if (m_fileStream.is_open())
				{
					m_fileStream << "# Aimbot Telemetry Log\n";
					m_fileStream << "# Started: " << GetTimestampString() << "\n\n";
				}
			}
		}

		void Shutdown()
		{
			if (m_fileStream.is_open())
			{
				std::lock_guard<std::mutex> lock(m_fileMutex);
				m_fileStream << "\n# End of log\n";
				m_fileStream.close();
			}
		}


		void LogRayTrace(
			const Vec3d& start,
			const Vec3d& dir,
			double fraction,
			int hitEntity,
			int hitbox,
			bool hit)
		{
			if (!m_config.enableRayTracing)
				return;

			TelemetryEntry entry;
			entry.type = TelemetryEntry::Type::RayTrace;
			entry.timestamp = GetMicroseconds();
			entry.frameNumber = m_frameCounter;
			entry.tickNumber = I::GlobalVars ? I::GlobalVars->tickcount : 0;
			entry.position = start;
			entry.direction = dir;
			entry.value1 = fraction;
			entry.intValue1 = hitEntity;
			entry.intValue2 = hitbox;
			entry.success = hit;

			m_buffer.Push(entry);
			WriteToFile(entry);
		}


		void LogProjectilePath(
			int projectileId,
			const Vec3d& position,
			const Vec3d& velocity,
			double time,
			int leafIndex)
		{
			if (!m_config.enableProjectiles)
				return;

			TelemetryEntry entry;
			entry.type = TelemetryEntry::Type::ProjectilePath;
			entry.timestamp = GetMicroseconds();
			entry.frameNumber = m_frameCounter;
			entry.tickNumber = I::GlobalVars ? I::GlobalVars->tickcount : 0;
			entry.entityIndex = projectileId;
			entry.position = position;
			entry.velocity = velocity;
			entry.value1 = time;
			entry.intValue1 = leafIndex;
			entry.success = true;

			m_buffer.Push(entry);
			WriteToFile(entry);
		}


		void LogPredictionError(
			int entityIndex,
			const Vec3d& predicted,
			const Vec3d& actual,
			double errorMagnitude)
		{
			if (!m_config.enablePrediction)
				return;

			TelemetryEntry entry;
			entry.type = TelemetryEntry::Type::PredictionError;
			entry.timestamp = GetMicroseconds();
			entry.frameNumber = m_frameCounter;
			entry.tickNumber = I::GlobalVars ? I::GlobalVars->tickcount : 0;
			entry.entityIndex = entityIndex;
			entry.position = predicted;
			entry.direction = actual;
			entry.value1 = errorMagnitude;
			entry.success = errorMagnitude < 5.0;

			m_buffer.Push(entry);
			WriteToFile(entry);
		}


		void LogSolverIteration(
			int iteration,
			double currentError,
			double stepSize,
			const Vec3d& currentSolution)
		{
			TelemetryEntry entry;
			entry.type = TelemetryEntry::Type::SolverIteration;
			entry.timestamp = GetMicroseconds();
			entry.frameNumber = m_frameCounter;
			entry.intValue1 = iteration;
			entry.value1 = currentError;
			entry.value2 = stepSize;
			entry.position = currentSolution;

			m_buffer.Push(entry);
		}


		void LogPerformance(
			const std::string& metricName,
			double value,
			double threshold = 0.0)
		{
			if (!m_config.enablePerformance)
				return;

			TelemetryEntry entry;
			entry.type = TelemetryEntry::Type::PerformanceMetric;
			entry.timestamp = GetMicroseconds();
			entry.frameNumber = m_frameCounter;
			entry.message = metricName;
			entry.value1 = value;
			entry.value2 = threshold;
			entry.success = threshold == 0.0 || value <= threshold;

			m_buffer.Push(entry);
			WriteToFile(entry);
		}


		void LogMiss(
			int entityIndex,
			const Vec3d& aimPoint,
			const Vec3d& actualHitPoint,
			const std::string& reason)
		{
			if (!m_config.enableMissAnalysis)
				return;

			TelemetryEntry entry;
			entry.type = TelemetryEntry::Type::MissAnalysis;
			entry.timestamp = GetMicroseconds();
			entry.frameNumber = m_frameCounter;
			entry.tickNumber = I::GlobalVars ? I::GlobalVars->tickcount : 0;
			entry.entityIndex = entityIndex;
			entry.position = aimPoint;
			entry.direction = actualHitPoint;
			entry.value1 = (aimPoint - actualHitPoint).Length();
			entry.message = reason;
			entry.success = false;

			m_buffer.Push(entry);
			WriteToFile(entry);
		}

		void IncrementFrame() { m_frameCounter++; }
		uint32_t GetFrameCount() const { return m_frameCounter; }

		const TelemetryRingBuffer<TelemetryEntry, 10000>& GetBuffer() const { return m_buffer; }
		LogConfig& GetConfig() { return m_config; }

	private:
		uint64_t GetMicroseconds()
		{
			auto now = std::chrono::high_resolution_clock::now();
			return std::chrono::duration_cast<std::chrono::microseconds>(now - m_startTime).count();
		}

		std::string GetTimestampString()
		{
			auto now = std::chrono::system_clock::now();
			auto time = std::chrono::system_clock::to_time_t(now);
			std::stringstream ss;
			ss << std::put_time(std::localtime(&time), "%Y-%m-%d %H:%M:%S");
			return ss.str();
		}

		void WriteToFile(const TelemetryEntry& entry)
		{
			if (!m_config.writeToFile || !m_fileStream.is_open())
				return;

			std::lock_guard<std::mutex> lock(m_fileMutex);

			m_fileStream << "[" << entry.timestamp << "] ";
			m_fileStream << "F" << entry.frameNumber << " T" << entry.tickNumber << " ";

			switch (entry.type)
			{
			case TelemetryEntry::Type::RayTrace:
				m_fileStream << "RAY ";
				m_fileStream << "(" << entry.position.x << "," << entry.position.y << "," << entry.position.z << ") -> ";
				m_fileStream << "(" << entry.direction.x << "," << entry.direction.y << "," << entry.direction.z << ") ";
				m_fileStream << "frac=" << entry.value1 << " ent=" << entry.intValue1 << " hb=" << entry.intValue2;
				m_fileStream << (entry.success ? " HIT" : " MISS");
				break;

			case TelemetryEntry::Type::ProjectilePath:
				m_fileStream << "PROJ ";
				m_fileStream << "id=" << entry.entityIndex << " ";
				m_fileStream << "pos=(" << entry.position.x << "," << entry.position.y << "," << entry.position.z << ") ";
				m_fileStream << "vel=(" << entry.velocity.x << "," << entry.velocity.y << "," << entry.velocity.z << ") ";
				m_fileStream << "t=" << entry.value1 << " leaf=" << entry.intValue1;
				break;

			case TelemetryEntry::Type::PredictionError:
				m_fileStream << "PRED_ERR ";
				m_fileStream << "ent=" << entry.entityIndex << " ";
				m_fileStream << "err=" << entry.value1;
				break;

			case TelemetryEntry::Type::PerformanceMetric:
				m_fileStream << "PERF ";
				m_fileStream << entry.message << "=" << entry.value1;
				if (entry.value2 > 0)
					m_fileStream << " (threshold=" << entry.value2 << ")";
				break;

			case TelemetryEntry::Type::MissAnalysis:
				m_fileStream << "MISS ";
				m_fileStream << "ent=" << entry.entityIndex << " ";
				m_fileStream << "dist=" << entry.value1 << " ";
				m_fileStream << "reason=\"" << entry.message << "\"";
				break;

			default:
				m_fileStream << "CUSTOM " << entry.message;
				break;
			}

			m_fileStream << "\n";
			m_fileStream.flush();
		}
	};


	inline CAdvancedTelemetryLogger* CAdvancedTelemetryLogger::s_instance = nullptr;




	class CShotReplaySystem
	{
	public:
		struct ReplayFrame
		{
			double timestamp;
			Vec3d playerPosition;
			Vec3d playerAngles;
			Vec3d targetPosition;
			Vec3d targetVelocity;
			Vec3d aimPoint;
			Vec3d shotDirection;
			double predictionTime;
			bool fired;
			bool hit;
			int hitbox;
			double damage;
		};

		struct ReplaySession
		{
			std::vector<ReplayFrame> frames;
			double startTime;
			double endTime;
			int targetEntity;
			int shotsFired;
			int shotsHit;
			double accuracy;
		};

	private:
		std::vector<ReplaySession> m_sessions;
		ReplaySession m_currentSession;
		bool m_recording = false;
		size_t m_maxSessions = 100;
		size_t m_maxFramesPerSession = 1000;

	public:
		void StartRecording(int targetEntity)
		{
			if (m_recording)
				StopRecording();

			m_currentSession = ReplaySession();
			m_currentSession.startTime = I::GlobalVars->curtime;
			m_currentSession.targetEntity = targetEntity;
			m_currentSession.shotsFired = 0;
			m_currentSession.shotsHit = 0;
			m_recording = true;
		}

		void RecordFrame(const ReplayFrame& frame)
		{
			if (!m_recording)
				return;

			if (m_currentSession.frames.size() < m_maxFramesPerSession)
			{
				m_currentSession.frames.push_back(frame);

				if (frame.fired)
				{
					m_currentSession.shotsFired++;
					if (frame.hit)
						m_currentSession.shotsHit++;
				}
			}
		}

		void StopRecording()
		{
			if (!m_recording)
				return;

			m_currentSession.endTime = I::GlobalVars->curtime;
			m_currentSession.accuracy = m_currentSession.shotsFired > 0
				? static_cast<double>(m_currentSession.shotsHit) / m_currentSession.shotsFired
				: 0.0;

			m_sessions.push_back(m_currentSession);

			while (m_sessions.size() > m_maxSessions)
				m_sessions.erase(m_sessions.begin());

			m_recording = false;
		}

		bool IsRecording() const { return m_recording; }


		const ReplaySession* GetSession(size_t index) const
		{
			return index < m_sessions.size() ? &m_sessions[index] : nullptr;
		}

		size_t GetSessionCount() const { return m_sessions.size(); }


		double GetAverageAccuracy() const
		{
			if (m_sessions.empty())
				return 0.0;

			double total = 0.0;
			for (const auto& session : m_sessions)
				total += session.accuracy;

			return total / m_sessions.size();
		}

		void ClearSessions()
		{
			m_sessions.clear();
		}
	};




	class CPredictionErrorTracker
	{
	public:
		struct ErrorSample
		{
			double timestamp;
			double error;
			Vec3d predicted;
			Vec3d actual;
			int entityIndex;
			double predictionTime;
		};

	private:
		std::deque<ErrorSample> m_samples;
		std::unordered_map<int, std::deque<ErrorSample>> m_perEntitySamples;
		static constexpr size_t MAX_SAMPLES = 1000;
		static constexpr size_t MAX_PER_ENTITY = 100;

	public:
		void RecordError(int entityIndex, const Vec3d& predicted, const Vec3d& actual, double predictionTime)
		{
			ErrorSample sample;
			sample.timestamp = I::GlobalVars->curtime;
			sample.predicted = predicted;
			sample.actual = actual;
			sample.error = (predicted - actual).Length();
			sample.entityIndex = entityIndex;
			sample.predictionTime = predictionTime;

			m_samples.push_back(sample);
			while (m_samples.size() > MAX_SAMPLES)
				m_samples.pop_front();

			auto& entitySamples = m_perEntitySamples[entityIndex];
			entitySamples.push_back(sample);
			while (entitySamples.size() > MAX_PER_ENTITY)
				entitySamples.pop_front();


			CAdvancedTelemetryLogger::Instance().LogPredictionError(entityIndex, predicted, actual, sample.error);
		}


		double GetAverageError(double timeWindow = 5.0) const
		{
			double currentTime = I::GlobalVars->curtime;
			double total = 0.0;
			int count = 0;

			for (auto it = m_samples.rbegin(); it != m_samples.rend(); ++it)
			{
				if (currentTime - it->timestamp > timeWindow)
					break;

				total += it->error;
				count++;
			}

			return count > 0 ? total / count : 0.0;
		}


		double GetErrorPercentile(double percentile) const
		{
			if (m_samples.empty())
				return 0.0;

			std::vector<double> errors;
			for (const auto& sample : m_samples)
				errors.push_back(sample.error);

			std::sort(errors.begin(), errors.end());

			size_t index = static_cast<size_t>(errors.size() * percentile / 100.0);
			index = (std::min)(index, errors.size() - 1);

			return errors[index];
		}


		double GetEntityAverageError(int entityIndex) const
		{
			auto it = m_perEntitySamples.find(entityIndex);
			if (it == m_perEntitySamples.end() || it->second.empty())
				return 0.0;

			double total = 0.0;
			for (const auto& sample : it->second)
				total += sample.error;

			return total / it->second.size();
		}


		bool IsEntityPredictable(int entityIndex, double threshold = 10.0) const
		{
			return GetEntityAverageError(entityIndex) < threshold;
		}

		void ClearEntity(int entityIndex)
		{
			m_perEntitySamples.erase(entityIndex);
		}

		void Clear()
		{
			m_samples.clear();
			m_perEntitySamples.clear();
		}
	};




	class CHitMissAnalyzer
	{
	public:
		enum class MissReason : uint8_t
		{
			Unknown,
			PredictionError,
			TargetMoved,
			ObstacleBlocked,
			SpreadRNG,
			HitboxMismatch,
			LagCompensation,
			TickMismatch,
			ServerReject
		};

		struct AnalysisResult
		{
			MissReason reason;
			double confidence;
			std::string description;
			Vec3d suggestedCorrection;
		};

	private:
		struct ShotRecord
		{
			Vec3d aimPoint;
			Vec3d actualHit;
			Vec3d targetPosition;
			Vec3d targetVelocity;
			double timestamp;
			double predictionTime;
			bool hit;
			int entityIndex;
		};

		std::deque<ShotRecord> m_shotHistory;
		static constexpr size_t MAX_HISTORY = 500;

	public:
		void RecordShot(
			const Vec3d& aimPoint,
			const Vec3d& actualHit,
			const Vec3d& targetPos,
			const Vec3d& targetVel,
			double predictionTime,
			bool hit,
			int entityIndex)
		{
			ShotRecord record;
			record.aimPoint = aimPoint;
			record.actualHit = actualHit;
			record.targetPosition = targetPos;
			record.targetVelocity = targetVel;
			record.timestamp = I::GlobalVars->curtime;
			record.predictionTime = predictionTime;
			record.hit = hit;
			record.entityIndex = entityIndex;

			m_shotHistory.push_back(record);
			while (m_shotHistory.size() > MAX_HISTORY)
				m_shotHistory.pop_front();


			if (!hit)
			{
				AnalysisResult analysis = AnalyzeMiss(record);
				CAdvancedTelemetryLogger::Instance().LogMiss(entityIndex, aimPoint, actualHit, analysis.description);
			}
		}

		AnalysisResult AnalyzeMiss(const ShotRecord& record)
		{
			AnalysisResult result;
			result.reason = MissReason::Unknown;
			result.confidence = 0.0;

			Vec3d diff = record.actualHit - record.aimPoint;
			double distance = diff.Length();


			Vec3d predictedMovement = record.targetVelocity * record.predictionTime;
			double predictionDistance = predictedMovement.Length();

			if (distance > predictionDistance * 0.5 && predictionDistance > 1.0)
			{
				result.reason = MissReason::PredictionError;
				result.confidence = 0.8;
				result.description = "Prediction error - target moved differently than expected";
				result.suggestedCorrection = diff * -1.0;
				return result;
			}


			if (distance < 5.0 && record.actualHit.z < record.aimPoint.z - 10.0)
			{
				result.reason = MissReason::ObstacleBlocked;
				result.confidence = 0.7;
				result.description = "Shot blocked by obstacle";
				return result;
			}


			if (distance < 10.0 && distance > 2.0)
			{
				result.reason = MissReason::SpreadRNG;
				result.confidence = 0.6;
				result.description = "Possible spread/RNG deviation";
				return result;
			}


			result.reason = MissReason::Unknown;
			result.confidence = 0.3;
			result.description = "Unknown miss reason, distance=" + std::to_string(distance);

			return result;
		}


		double GetAccuracy(double timeWindow = 0.0) const
		{
			if (m_shotHistory.empty())
				return 0.0;

			double currentTime = I::GlobalVars->curtime;
			int hits = 0;
			int total = 0;

			for (auto it = m_shotHistory.rbegin(); it != m_shotHistory.rend(); ++it)
			{
				if (timeWindow > 0 && currentTime - it->timestamp > timeWindow)
					break;

				if (it->hit)
					hits++;
				total++;
			}

			return total > 0 ? static_cast<double>(hits) / total : 0.0;
		}


		std::unordered_map<MissReason, int> GetMissReasonBreakdown() const
		{
			std::unordered_map<MissReason, int> breakdown;

			for (const auto& record : m_shotHistory)
			{
				if (!record.hit)
				{
					AnalysisResult analysis = const_cast<CHitMissAnalyzer*>(this)->AnalyzeMiss(record);
					breakdown[analysis.reason]++;
				}
			}

			return breakdown;
		}
	};




	class CFrameTimeProfiler
	{
	public:
		struct ProfileSection
		{
			std::string name;
			double startTime;
			double endTime;
			double duration;
		};

		struct FrameProfile
		{
			uint32_t frameNumber;
			double totalTime;
			std::vector<ProfileSection> sections;
		};

	private:
		std::deque<FrameProfile> m_frameProfiles;
		FrameProfile m_currentFrame;
		std::unordered_map<std::string, ProfileSection> m_activeSections;
		std::chrono::high_resolution_clock::time_point m_frameStart;
		static constexpr size_t MAX_FRAMES = 300;

	public:
		void BeginFrame(uint32_t frameNumber)
		{
			m_currentFrame = FrameProfile();
			m_currentFrame.frameNumber = frameNumber;
			m_frameStart = std::chrono::high_resolution_clock::now();
		}

		void BeginSection(const std::string& name)
		{
			ProfileSection section;
			section.name = name;
			section.startTime = GetElapsedMs();
			m_activeSections[name] = section;
		}

		void EndSection(const std::string& name)
		{
			auto it = m_activeSections.find(name);
			if (it == m_activeSections.end())
				return;

			it->second.endTime = GetElapsedMs();
			it->second.duration = it->second.endTime - it->second.startTime;

			m_currentFrame.sections.push_back(it->second);
			m_activeSections.erase(it);


			CAdvancedTelemetryLogger::Instance().LogPerformance(name + "_time", it->second.duration);
		}

		void EndFrame()
		{
			m_currentFrame.totalTime = GetElapsedMs();
			m_frameProfiles.push_back(m_currentFrame);

			while (m_frameProfiles.size() > MAX_FRAMES)
				m_frameProfiles.pop_front();

			CAdvancedTelemetryLogger::Instance().LogPerformance("frame_total", m_currentFrame.totalTime, 16.67);
		}

		double GetAverageFrameTime() const
		{
			if (m_frameProfiles.empty())
				return 0.0;

			double total = 0.0;
			for (const auto& frame : m_frameProfiles)
				total += frame.totalTime;

			return total / m_frameProfiles.size();
		}

		double GetAverageSectionTime(const std::string& name) const
		{
			double total = 0.0;
			int count = 0;

			for (const auto& frame : m_frameProfiles)
			{
				for (const auto& section : frame.sections)
				{
					if (section.name == name)
					{
						total += section.duration;
						count++;
					}
				}
			}

			return count > 0 ? total / count : 0.0;
		}

		const std::deque<FrameProfile>& GetFrameProfiles() const { return m_frameProfiles; }

	private:
		double GetElapsedMs() const
		{
			auto now = std::chrono::high_resolution_clock::now();
			return std::chrono::duration<double, std::milli>(now - m_frameStart).count();
		}
	};




	class CScopedProfiler
	{
	private:
		CFrameTimeProfiler* m_profiler;
		std::string m_sectionName;

	public:
		CScopedProfiler(CFrameTimeProfiler* profiler, const std::string& name)
			: m_profiler(profiler), m_sectionName(name)
		{
			if (m_profiler)
				m_profiler->BeginSection(m_sectionName);
		}

		~CScopedProfiler()
		{
			if (m_profiler)
				m_profiler->EndSection(m_sectionName);
		}
	};

#define PROFILE_SCOPE(profiler, name) CScopedProfiler _profiler_##__LINE__(profiler, name)




	class CDiagnosticOverlay
	{
	public:
		struct OverlayLine
		{
			Vec3d start;
			Vec3d end;
			int r, g, b, a;
			double duration;
			double spawnTime;
		};

		struct OverlayBox
		{
			Vec3d mins;
			Vec3d maxs;
			int r, g, b, a;
			double duration;
			double spawnTime;
		};

		struct OverlayText
		{
			Vec3d position;
			std::string text;
			int r, g, b, a;
			double duration;
			double spawnTime;
		};

	private:
		std::vector<OverlayLine> m_lines;
		std::vector<OverlayBox> m_boxes;
		std::vector<OverlayText> m_texts;
		std::mutex m_mutex;
		bool m_enabled = false;

	public:
		void SetEnabled(bool enabled) { m_enabled = enabled; }
		bool IsEnabled() const { return m_enabled; }

		void AddLine(const Vec3d& start, const Vec3d& end, int r, int g, int b, int a = 255, double duration = 0.0)
		{
			if (!m_enabled)
				return;

			std::lock_guard<std::mutex> lock(m_mutex);
			OverlayLine line;
			line.start = start;
			line.end = end;
			line.r = r;
			line.g = g;
			line.b = b;
			line.a = a;
			line.duration = duration;
			line.spawnTime = I::GlobalVars->curtime;
			m_lines.push_back(line);
		}

		void AddBox(const Vec3d& mins, const Vec3d& maxs, int r, int g, int b, int a = 255, double duration = 0.0)
		{
			if (!m_enabled)
				return;

			std::lock_guard<std::mutex> lock(m_mutex);
			OverlayBox box;
			box.mins = mins;
			box.maxs = maxs;
			box.r = r;
			box.g = g;
			box.b = b;
			box.a = a;
			box.duration = duration;
			box.spawnTime = I::GlobalVars->curtime;
			m_boxes.push_back(box);
		}

		void AddText(const Vec3d& position, const std::string& text, int r, int g, int b, int a = 255, double duration = 0.0)
		{
			if (!m_enabled)
				return;

			std::lock_guard<std::mutex> lock(m_mutex);
			OverlayText txt;
			txt.position = position;
			txt.text = text;
			txt.r = r;
			txt.g = g;
			txt.b = b;
			txt.a = a;
			txt.duration = duration;
			txt.spawnTime = I::GlobalVars->curtime;
			m_texts.push_back(txt);
		}

		void ClearExpired()
		{
			std::lock_guard<std::mutex> lock(m_mutex);
			double currentTime = I::GlobalVars->curtime;

			auto lineIt = std::remove_if(m_lines.begin(), m_lines.end(),
				[currentTime](const OverlayLine& l) {
					return l.duration > 0 && currentTime - l.spawnTime > l.duration;
				});
			m_lines.erase(lineIt, m_lines.end());

			auto boxIt = std::remove_if(m_boxes.begin(), m_boxes.end(),
				[currentTime](const OverlayBox& b) {
					return b.duration > 0 && currentTime - b.spawnTime > b.duration;
				});
			m_boxes.erase(boxIt, m_boxes.end());

			auto textIt = std::remove_if(m_texts.begin(), m_texts.end(),
				[currentTime](const OverlayText& t) {
					return t.duration > 0 && currentTime - t.spawnTime > t.duration;
				});
			m_texts.erase(textIt, m_texts.end());
		}

		void ClearAll()
		{
			std::lock_guard<std::mutex> lock(m_mutex);
			m_lines.clear();
			m_boxes.clear();
			m_texts.clear();
		}

		const std::vector<OverlayLine>& GetLines() const { return m_lines; }
		const std::vector<OverlayBox>& GetBoxes() const { return m_boxes; }
		const std::vector<OverlayText>& GetTexts() const { return m_texts; }
	};




	class CTelemetryExporter
	{
	public:
		static bool ExportToCSV(
			const TelemetryRingBuffer<TelemetryEntry, 10000>& buffer,
			const std::string& filename)
		{
			std::ofstream file(filename);
			if (!file.is_open())
				return false;


			file << "timestamp,frame,tick,type,entity,pos_x,pos_y,pos_z,dir_x,dir_y,dir_z,value1,value2,value3,int1,int2,success,message\n";

			auto entries = buffer.GetAll();
			for (const auto& entry : entries)
			{
				file << entry.timestamp << ",";
				file << entry.frameNumber << ",";
				file << entry.tickNumber << ",";
				file << static_cast<int>(entry.type) << ",";
				file << entry.entityIndex << ",";
				file << entry.position.x << "," << entry.position.y << "," << entry.position.z << ",";
				file << entry.direction.x << "," << entry.direction.y << "," << entry.direction.z << ",";
				file << entry.value1 << "," << entry.value2 << "," << entry.value3 << ",";
				file << entry.intValue1 << "," << entry.intValue2 << ",";
				file << (entry.success ? 1 : 0) << ",";
				file << "\"" << entry.message << "\"\n";
			}

			return true;
		}

		static bool ExportToJSON(
			const TelemetryRingBuffer<TelemetryEntry, 10000>& buffer,
			const std::string& filename)
		{
			std::ofstream file(filename);
			if (!file.is_open())
				return false;

			auto entries = buffer.GetAll();

			file << "{\n  \"entries\": [\n";

			for (size_t i = 0; i < entries.size(); i++)
			{
				const auto& entry = entries[i];

				file << "    {\n";
				file << "      \"timestamp\": " << entry.timestamp << ",\n";
				file << "      \"frame\": " << entry.frameNumber << ",\n";
				file << "      \"tick\": " << entry.tickNumber << ",\n";
				file << "      \"type\": " << static_cast<int>(entry.type) << ",\n";
				file << "      \"entity\": " << entry.entityIndex << ",\n";
				file << "      \"position\": [" << entry.position.x << "," << entry.position.y << "," << entry.position.z << "],\n";
				file << "      \"direction\": [" << entry.direction.x << "," << entry.direction.y << "," << entry.direction.z << "],\n";
				file << "      \"values\": [" << entry.value1 << "," << entry.value2 << "," << entry.value3 << "],\n";
				file << "      \"intValues\": [" << entry.intValue1 << "," << entry.intValue2 << "],\n";
				file << "      \"success\": " << (entry.success ? "true" : "false") << ",\n";
				file << "      \"message\": \"" << entry.message << "\"\n";
				file << "    }";

				if (i < entries.size() - 1)
					file << ",";
				file << "\n";
			}

			file << "  ]\n}\n";

			return true;
		}
	};
}
