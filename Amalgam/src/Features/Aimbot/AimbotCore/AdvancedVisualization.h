#pragma once
#include "AimbotCore.h"
#include "AdvancedTelemetry.h"
#include <map>

namespace AimbotCore
{



	struct Color4
	{
		uint8_t r, g, b, a;

		Color4() : r(255), g(255), b(255), a(255) {}
		Color4(uint8_t _r, uint8_t _g, uint8_t _b, uint8_t _a = 255)
			: r(_r), g(_g), b(_b), a(_a) {}

		static Color4 Red() { return Color4(255, 0, 0, 255); }
		static Color4 Green() { return Color4(0, 255, 0, 255); }
		static Color4 Blue() { return Color4(0, 0, 255, 255); }
		static Color4 Yellow() { return Color4(255, 255, 0, 255); }
		static Color4 Cyan() { return Color4(0, 255, 255, 255); }
		static Color4 Magenta() { return Color4(255, 0, 255, 255); }
		static Color4 White() { return Color4(255, 255, 255, 255); }
		static Color4 Black() { return Color4(0, 0, 0, 255); }
		static Color4 Orange() { return Color4(255, 165, 0, 255); }


		static Color4 Lerp(const Color4& a, const Color4& b, float t)
		{
			return Color4(
				static_cast<uint8_t>(a.r + (b.r - a.r) * t),
				static_cast<uint8_t>(a.g + (b.g - a.g) * t),
				static_cast<uint8_t>(a.b + (b.b - a.b) * t),
				static_cast<uint8_t>(a.a + (b.a - a.a) * t)
			);
		}


		static Color4 Heatmap(float value)
		{
			value = std::clamp(value, 0.0f, 1.0f);
			if (value < 0.5f)
				return Lerp(Blue(), Green(), value * 2.0f);
			else
				return Lerp(Green(), Red(), (value - 0.5f) * 2.0f);
		}
	};




	class CDebugLineRenderer
	{
	public:
		struct Line
		{
			Vec3d start;
			Vec3d end;
			Color4 color;
			float thickness;
			double duration;
			double spawnTime;
		};

	private:
		std::vector<Line> m_lines;
		std::mutex m_mutex;
		bool m_enabled = false;

	public:
		void SetEnabled(bool enabled) { m_enabled = enabled; }
		bool IsEnabled() const { return m_enabled; }

		void AddLine(const Vec3d& start, const Vec3d& end, const Color4& color,
			float thickness = 1.0f, double duration = 0.0)
		{
			if (!m_enabled)
				return;

			std::lock_guard<std::mutex> lock(m_mutex);

			Line line;
			line.start = start;
			line.end = end;
			line.color = color;
			line.thickness = thickness;
			line.duration = duration;
			line.spawnTime = I::GlobalVars->curtime;
			m_lines.push_back(line);
		}

		void AddRay(const Vec3d& origin, const Vec3d& direction, double length,
			const Color4& color, float thickness = 1.0f, double duration = 0.0)
		{
			AddLine(origin, origin + direction * length, color, thickness, duration);
		}

		void AddArrow(const Vec3d& start, const Vec3d& end, const Color4& color,
			float thickness = 1.0f, double duration = 0.0)
		{
			AddLine(start, end, color, thickness, duration);


			Vec3d dir = (end - start).Normalized();
			double len = (end - start).Length() * 0.1;

			Vec3d perp1(-dir.y, dir.x, 0);
			Vec3d perp2(0, -dir.z, dir.y);

			AddLine(end, end - dir * len + perp1 * len * 0.5, color, thickness, duration);
			AddLine(end, end - dir * len - perp1 * len * 0.5, color, thickness, duration);
		}

		void AddCircle(const Vec3d& center, double radius, const Vec3d& normal,
			const Color4& color, int segments = 16, double duration = 0.0)
		{
			if (!m_enabled)
				return;


			Vec3d up = std::abs(normal.z) < 0.9 ? Vec3d(0, 0, 1) : Vec3d(1, 0, 0);
			Vec3d right = normal.Cross(up).Normalized();
			up = right.Cross(normal).Normalized();

			for (int i = 0; i < segments; i++)
			{
				double angle1 = (2.0 * M_PI * i) / segments;
				double angle2 = (2.0 * M_PI * (i + 1)) / segments;

				Vec3d p1 = center + (right * std::cos(angle1) + up * std::sin(angle1)) * radius;
				Vec3d p2 = center + (right * std::cos(angle2) + up * std::sin(angle2)) * radius;

				AddLine(p1, p2, color, 1.0f, duration);
			}
		}

		void AddSphere(const Vec3d& center, double radius, const Color4& color,
			int segments = 8, double duration = 0.0)
		{
			AddCircle(center, radius, Vec3d(1, 0, 0), color, segments, duration);
			AddCircle(center, radius, Vec3d(0, 1, 0), color, segments, duration);
			AddCircle(center, radius, Vec3d(0, 0, 1), color, segments, duration);
		}

		void ClearExpired()
		{
			std::lock_guard<std::mutex> lock(m_mutex);
			double currentTime = I::GlobalVars->curtime;

			m_lines.erase(
				std::remove_if(m_lines.begin(), m_lines.end(),
					[currentTime](const Line& l) {
						return l.duration > 0 && currentTime - l.spawnTime > l.duration;
					}),
				m_lines.end());
		}

		void Clear()
		{
			std::lock_guard<std::mutex> lock(m_mutex);
			m_lines.clear();
		}

		const std::vector<Line>& GetLines() const { return m_lines; }
	};




	class CDebugBoxRenderer
	{
	public:
		struct Box
		{
			Vec3d mins;
			Vec3d maxs;
			Matrix3x4 transform;
			Color4 color;
			bool filled;
			double duration;
			double spawnTime;
		};

	private:
		std::vector<Box> m_boxes;
		std::mutex m_mutex;
		bool m_enabled = false;

	public:
		void SetEnabled(bool enabled) { m_enabled = enabled; }
		bool IsEnabled() const { return m_enabled; }

		void AddAABB(const Vec3d& mins, const Vec3d& maxs, const Color4& color,
			bool filled = false, double duration = 0.0)
		{
			if (!m_enabled)
				return;

			std::lock_guard<std::mutex> lock(m_mutex);

			Box box;
			box.mins = mins;
			box.maxs = maxs;
			box.color = color;
			box.filled = filled;
			box.duration = duration;
			box.spawnTime = I::GlobalVars->curtime;
			m_boxes.push_back(box);
		}

		void AddOBB(const Vec3d& mins, const Vec3d& maxs, const Matrix3x4& transform,
			const Color4& color, bool filled = false, double duration = 0.0)
		{
			if (!m_enabled)
				return;

			std::lock_guard<std::mutex> lock(m_mutex);

			Box box;
			box.mins = mins;
			box.maxs = maxs;
			box.transform = transform;
			box.color = color;
			box.filled = filled;
			box.duration = duration;
			box.spawnTime = I::GlobalVars->curtime;
			m_boxes.push_back(box);
		}

		void ClearExpired()
		{
			std::lock_guard<std::mutex> lock(m_mutex);
			double currentTime = I::GlobalVars->curtime;

			m_boxes.erase(
				std::remove_if(m_boxes.begin(), m_boxes.end(),
					[currentTime](const Box& b) {
						return b.duration > 0 && currentTime - b.spawnTime > b.duration;
					}),
				m_boxes.end());
		}

		void Clear()
		{
			std::lock_guard<std::mutex> lock(m_mutex);
			m_boxes.clear();
		}

		const std::vector<Box>& GetBoxes() const { return m_boxes; }
	};




	class CPathTracerVisualization
	{
	public:
		struct TracedPath
		{
			std::vector<Vec3d> points;
			std::vector<Color4> colors;
			double startTime;
			double duration;
			bool showVelocity;
			int entityIndex;
		};

	private:
		std::vector<TracedPath> m_paths;
		std::mutex m_mutex;
		bool m_enabled = false;

	public:
		void SetEnabled(bool enabled) { m_enabled = enabled; }
		bool IsEnabled() const { return m_enabled; }

		void StartPath(int entityIndex, const Vec3d& startPos, const Color4& color, double duration = 5.0)
		{
			if (!m_enabled)
				return;

			std::lock_guard<std::mutex> lock(m_mutex);

			TracedPath path;
			path.points.push_back(startPos);
			path.colors.push_back(color);
			path.startTime = I::GlobalVars->curtime;
			path.duration = duration;
			path.showVelocity = false;
			path.entityIndex = entityIndex;


			m_paths.erase(
				std::remove_if(m_paths.begin(), m_paths.end(),
					[entityIndex](const TracedPath& p) {
						return p.entityIndex == entityIndex;
					}),
				m_paths.end());

			m_paths.push_back(path);
		}

		void AddPathPoint(int entityIndex, const Vec3d& point, const Color4& color)
		{
			if (!m_enabled)
				return;

			std::lock_guard<std::mutex> lock(m_mutex);

			for (auto& path : m_paths)
			{
				if (path.entityIndex == entityIndex)
				{
					path.points.push_back(point);
					path.colors.push_back(color);
					break;
				}
			}
		}

		void AddProjectilePath(const std::vector<Vec3d>& points, const Color4& startColor,
			const Color4& endColor, double duration = 3.0)
		{
			if (!m_enabled || points.empty())
				return;

			std::lock_guard<std::mutex> lock(m_mutex);

			TracedPath path;
			path.startTime = I::GlobalVars->curtime;
			path.duration = duration;
			path.entityIndex = -1;

			for (size_t i = 0; i < points.size(); i++)
			{
				path.points.push_back(points[i]);
				float t = static_cast<float>(i) / static_cast<float>(points.size() - 1);
				path.colors.push_back(Color4::Lerp(startColor, endColor, t));
			}

			m_paths.push_back(path);
		}

		void ClearExpired()
		{
			std::lock_guard<std::mutex> lock(m_mutex);
			double currentTime = I::GlobalVars->curtime;

			m_paths.erase(
				std::remove_if(m_paths.begin(), m_paths.end(),
					[currentTime](const TracedPath& p) {
						return currentTime - p.startTime > p.duration;
					}),
				m_paths.end());
		}

		void Clear()
		{
			std::lock_guard<std::mutex> lock(m_mutex);
			m_paths.clear();
		}

		const std::vector<TracedPath>& GetPaths() const { return m_paths; }
	};




	class CHeatmapVisualization
	{
	public:
		struct HeatmapCell
		{
			Vec3d position;
			double value;
			double timestamp;
		};

		struct HeatmapConfig
		{
			double cellSize = 64.0;
			double decayRate = 0.1;
			double maxValue = 10.0;
			bool showValues = false;
		};

	private:
		std::unordered_map<uint64_t, HeatmapCell> m_cells;
		HeatmapConfig m_config;
		std::mutex m_mutex;
		bool m_enabled = false;

		uint64_t HashPosition(const Vec3d& pos) const
		{
			int64_t x = static_cast<int64_t>(std::floor(pos.x / m_config.cellSize));
			int64_t y = static_cast<int64_t>(std::floor(pos.y / m_config.cellSize));
			int64_t z = static_cast<int64_t>(std::floor(pos.z / m_config.cellSize));
			return static_cast<uint64_t>((x * 73856093) ^ (y * 19349663) ^ (z * 83492791));
		}

	public:
		void SetEnabled(bool enabled) { m_enabled = enabled; }
		bool IsEnabled() const { return m_enabled; }
		void SetConfig(const HeatmapConfig& config) { m_config = config; }

		void AddHeat(const Vec3d& position, double amount)
		{
			if (!m_enabled)
				return;

			std::lock_guard<std::mutex> lock(m_mutex);

			uint64_t hash = HashPosition(position);
			auto it = m_cells.find(hash);

			if (it != m_cells.end())
			{
				it->second.value = (std::min)(it->second.value + amount, m_config.maxValue);
				it->second.timestamp = I::GlobalVars->curtime;
			}
			else
			{
				HeatmapCell cell;
				cell.position = Vec3d(
					std::floor(position.x / m_config.cellSize) * m_config.cellSize + m_config.cellSize * 0.5,
					std::floor(position.y / m_config.cellSize) * m_config.cellSize + m_config.cellSize * 0.5,
					std::floor(position.z / m_config.cellSize) * m_config.cellSize + m_config.cellSize * 0.5
				);
				cell.value = amount;
				cell.timestamp = I::GlobalVars->curtime;
				m_cells[hash] = cell;
			}
		}

		void Update()
		{
			if (!m_enabled)
				return;

			std::lock_guard<std::mutex> lock(m_mutex);
			double currentTime = I::GlobalVars->curtime;


			for (auto it = m_cells.begin(); it != m_cells.end();)
			{
				double dt = currentTime - it->second.timestamp;
				it->second.value -= m_config.decayRate * dt;
				it->second.timestamp = currentTime;

				if (it->second.value <= 0.01)
					it = m_cells.erase(it);
				else
					++it;
			}
		}

		void Clear()
		{
			std::lock_guard<std::mutex> lock(m_mutex);
			m_cells.clear();
		}

		std::vector<std::pair<Vec3d, Color4>> GetHeatmapData() const
		{
			std::vector<std::pair<Vec3d, Color4>> data;

			for (const auto& [hash, cell] : m_cells)
			{
				float normalizedValue = static_cast<float>(cell.value / m_config.maxValue);
				Color4 color = Color4::Heatmap(normalizedValue);
				color.a = static_cast<uint8_t>(normalizedValue * 200 + 55);
				data.push_back({ cell.position, color });
			}

			return data;
		}
	};




	class CHitMarkerVisualization
	{
	public:
		struct HitMarker
		{
			Vec3d position;
			Color4 color;
			double damage;
			bool headshot;
			double spawnTime;
			double duration;
		};

	private:
		std::vector<HitMarker> m_markers;
		std::mutex m_mutex;
		bool m_enabled = false;

	public:
		void SetEnabled(bool enabled) { m_enabled = enabled; }
		bool IsEnabled() const { return m_enabled; }

		void AddHitMarker(const Vec3d& position, double damage, bool headshot = false,
			double duration = 1.0)
		{
			if (!m_enabled)
				return;

			std::lock_guard<std::mutex> lock(m_mutex);

			HitMarker marker;
			marker.position = position;
			marker.damage = damage;
			marker.headshot = headshot;
			marker.spawnTime = I::GlobalVars->curtime;
			marker.duration = duration;


			if (headshot)
				marker.color = Color4::Red();
			else if (damage > 100)
				marker.color = Color4::Orange();
			else
				marker.color = Color4::White();

			m_markers.push_back(marker);
		}

		void ClearExpired()
		{
			std::lock_guard<std::mutex> lock(m_mutex);
			double currentTime = I::GlobalVars->curtime;

			m_markers.erase(
				std::remove_if(m_markers.begin(), m_markers.end(),
					[currentTime](const HitMarker& m) {
						return currentTime - m.spawnTime > m.duration;
					}),
				m_markers.end());
		}

		void Clear()
		{
			std::lock_guard<std::mutex> lock(m_mutex);
			m_markers.clear();
		}

		const std::vector<HitMarker>& GetMarkers() const { return m_markers; }
	};




	class CPredictionVisualization
	{
	public:
		struct PredictionGhost
		{
			int entityIndex;
			Vec3d currentPosition;
			Vec3d predictedPosition;
			std::vector<Vec3d> predictionPath;
			double confidence;
			double timestamp;
		};

	private:
		std::unordered_map<int, PredictionGhost> m_ghosts;
		std::mutex m_mutex;
		bool m_enabled = false;

	public:
		void SetEnabled(bool enabled) { m_enabled = enabled; }
		bool IsEnabled() const { return m_enabled; }

		void UpdatePrediction(int entityIndex, const Vec3d& current, const Vec3d& predicted,
			const std::vector<Vec3d>& path, double confidence)
		{
			if (!m_enabled)
				return;

			std::lock_guard<std::mutex> lock(m_mutex);

			PredictionGhost ghost;
			ghost.entityIndex = entityIndex;
			ghost.currentPosition = current;
			ghost.predictedPosition = predicted;
			ghost.predictionPath = path;
			ghost.confidence = confidence;
			ghost.timestamp = I::GlobalVars->curtime;

			m_ghosts[entityIndex] = ghost;
		}

		void RemoveEntity(int entityIndex)
		{
			std::lock_guard<std::mutex> lock(m_mutex);
			m_ghosts.erase(entityIndex);
		}

		void ClearOld(double maxAge = 1.0)
		{
			std::lock_guard<std::mutex> lock(m_mutex);
			double currentTime = I::GlobalVars->curtime;

			for (auto it = m_ghosts.begin(); it != m_ghosts.end();)
			{
				if (currentTime - it->second.timestamp > maxAge)
					it = m_ghosts.erase(it);
				else
					++it;
			}
		}

		void Clear()
		{
			std::lock_guard<std::mutex> lock(m_mutex);
			m_ghosts.clear();
		}

		const std::unordered_map<int, PredictionGhost>& GetGhosts() const { return m_ghosts; }
	};




	class CHitboxVisualization
	{
	public:
		struct HitboxDisplay
		{
			int entityIndex;
			std::vector<CHitboxReconstruction::ReconstructedHitbox> hitboxes;
			std::vector<Color4> colors;
			double timestamp;
			int highlightedHitbox;
		};

	private:
		std::unordered_map<int, HitboxDisplay> m_displays;
		std::mutex m_mutex;
		bool m_enabled = false;

	public:
		void SetEnabled(bool enabled) { m_enabled = enabled; }
		bool IsEnabled() const { return m_enabled; }

		void UpdateHitboxes(int entityIndex,
			const std::vector<CHitboxReconstruction::ReconstructedHitbox>& hitboxes,
			int highlightedHitbox = -1)
		{
			if (!m_enabled)
				return;

			std::lock_guard<std::mutex> lock(m_mutex);

			HitboxDisplay display;
			display.entityIndex = entityIndex;
			display.hitboxes = hitboxes;
			display.timestamp = I::GlobalVars->curtime;
			display.highlightedHitbox = highlightedHitbox;


			for (size_t i = 0; i < hitboxes.size(); i++)
			{
				if (static_cast<int>(i) == highlightedHitbox)
					display.colors.push_back(Color4::Red());
				else if (i == 0)
					display.colors.push_back(Color4::Yellow());
				else
					display.colors.push_back(Color4::Green());
			}

			m_displays[entityIndex] = display;
		}

		void RemoveEntity(int entityIndex)
		{
			std::lock_guard<std::mutex> lock(m_mutex);
			m_displays.erase(entityIndex);
		}

		void Clear()
		{
			std::lock_guard<std::mutex> lock(m_mutex);
			m_displays.clear();
		}

		const std::unordered_map<int, HitboxDisplay>& GetDisplays() const { return m_displays; }
	};




	class CSolverDebugVisualization
	{
	public:
		struct SolverStep
		{
			Vec3d position;
			double error;
			int iteration;
			double timestamp;
		};

		struct SolverSession
		{
			std::vector<SolverStep> steps;
			Vec3d targetPosition;
			Vec3d finalSolution;
			bool converged;
			double startTime;
		};

	private:
		std::deque<SolverSession> m_sessions;
		SolverSession m_currentSession;
		bool m_recording = false;
		std::mutex m_mutex;
		bool m_enabled = false;
		static constexpr size_t MAX_SESSIONS = 10;

	public:
		void SetEnabled(bool enabled) { m_enabled = enabled; }
		bool IsEnabled() const { return m_enabled; }

		void StartSession(const Vec3d& target)
		{
			if (!m_enabled)
				return;

			std::lock_guard<std::mutex> lock(m_mutex);

			m_currentSession = SolverSession();
			m_currentSession.targetPosition = target;
			m_currentSession.startTime = I::GlobalVars->curtime;
			m_currentSession.converged = false;
			m_recording = true;
		}

		void RecordStep(const Vec3d& position, double error, int iteration)
		{
			if (!m_enabled || !m_recording)
				return;

			std::lock_guard<std::mutex> lock(m_mutex);

			SolverStep step;
			step.position = position;
			step.error = error;
			step.iteration = iteration;
			step.timestamp = I::GlobalVars->curtime;

			m_currentSession.steps.push_back(step);
		}

		void EndSession(const Vec3d& solution, bool converged)
		{
			if (!m_enabled || !m_recording)
				return;

			std::lock_guard<std::mutex> lock(m_mutex);

			m_currentSession.finalSolution = solution;
			m_currentSession.converged = converged;

			m_sessions.push_back(m_currentSession);
			while (m_sessions.size() > MAX_SESSIONS)
				m_sessions.pop_front();

			m_recording = false;
		}

		void Clear()
		{
			std::lock_guard<std::mutex> lock(m_mutex);
			m_sessions.clear();
			m_recording = false;
		}

		const std::deque<SolverSession>& GetSessions() const { return m_sessions; }
	};




	class CFOVConeVisualization
	{
	public:
		struct FOVCone
		{
			Vec3d origin;
			Vec3d direction;
			double fovAngle;
			double length;
			Color4 color;
		};

	private:
		std::vector<FOVCone> m_cones;
		std::mutex m_mutex;
		bool m_enabled = false;

	public:
		void SetEnabled(bool enabled) { m_enabled = enabled; }
		bool IsEnabled() const { return m_enabled; }

		void SetFOVCone(const Vec3d& origin, const Vec3d& direction, double fovAngle,
			double length, const Color4& color)
		{
			if (!m_enabled)
				return;

			std::lock_guard<std::mutex> lock(m_mutex);

			m_cones.clear();

			FOVCone cone;
			cone.origin = origin;
			cone.direction = direction;
			cone.fovAngle = fovAngle;
			cone.length = length;
			cone.color = color;

			m_cones.push_back(cone);
		}

		void Clear()
		{
			std::lock_guard<std::mutex> lock(m_mutex);
			m_cones.clear();
		}

		const std::vector<FOVCone>& GetCones() const { return m_cones; }
	};




	class CVisualizationManager
	{
	private:
		CDebugLineRenderer m_lineRenderer;
		CDebugBoxRenderer m_boxRenderer;
		CPathTracerVisualization m_pathTracer;
		CHeatmapVisualization m_heatmap;
		CHitMarkerVisualization m_hitMarkers;
		CPredictionVisualization m_prediction;
		CHitboxVisualization m_hitboxes;
		CSolverDebugVisualization m_solverDebug;
		CFOVConeVisualization m_fovCone;

		bool m_masterEnabled = false;

		static CVisualizationManager* s_instance;

	public:
		static CVisualizationManager& Instance()
		{
			if (!s_instance)
				s_instance = new CVisualizationManager();
			return *s_instance;
		}

		void SetMasterEnabled(bool enabled)
		{
			m_masterEnabled = enabled;
			m_lineRenderer.SetEnabled(enabled);
			m_boxRenderer.SetEnabled(enabled);
			m_pathTracer.SetEnabled(enabled);
			m_heatmap.SetEnabled(enabled);
			m_hitMarkers.SetEnabled(enabled);
			m_prediction.SetEnabled(enabled);
			m_hitboxes.SetEnabled(enabled);
			m_solverDebug.SetEnabled(enabled);
			m_fovCone.SetEnabled(enabled);
		}

		bool IsMasterEnabled() const { return m_masterEnabled; }

		void Update()
		{
			if (!m_masterEnabled)
				return;

			m_lineRenderer.ClearExpired();
			m_boxRenderer.ClearExpired();
			m_pathTracer.ClearExpired();
			m_heatmap.Update();
			m_hitMarkers.ClearExpired();
			m_prediction.ClearOld();
		}

		void ClearAll()
		{
			m_lineRenderer.Clear();
			m_boxRenderer.Clear();
			m_pathTracer.Clear();
			m_heatmap.Clear();
			m_hitMarkers.Clear();
			m_prediction.Clear();
			m_hitboxes.Clear();
			m_solverDebug.Clear();
			m_fovCone.Clear();
		}


		CDebugLineRenderer& Lines() { return m_lineRenderer; }
		CDebugBoxRenderer& Boxes() { return m_boxRenderer; }
		CPathTracerVisualization& Paths() { return m_pathTracer; }
		CHeatmapVisualization& Heatmap() { return m_heatmap; }
		CHitMarkerVisualization& HitMarkers() { return m_hitMarkers; }
		CPredictionVisualization& Prediction() { return m_prediction; }
		CHitboxVisualization& Hitboxes() { return m_hitboxes; }
		CSolverDebugVisualization& SolverDebug() { return m_solverDebug; }
		CFOVConeVisualization& FOVCone() { return m_fovCone; }
	};


	inline CVisualizationManager* CVisualizationManager::s_instance = nullptr;




	class CDebugStatDisplay
	{
	public:
		struct StatEntry
		{
			std::string name;
			double value;
			std::string unit;
			double timestamp;
		};

	private:
		std::map<std::string, StatEntry> m_stats;
		std::mutex m_mutex;
		bool m_enabled = false;

	public:
		void SetEnabled(bool enabled) { m_enabled = enabled; }
		bool IsEnabled() const { return m_enabled; }

		void SetStat(const std::string& name, double value, const std::string& unit = "")
		{
			if (!m_enabled)
				return;

			std::lock_guard<std::mutex> lock(m_mutex);

			StatEntry entry;
			entry.name = name;
			entry.value = value;
			entry.unit = unit;
			entry.timestamp = I::GlobalVars->curtime;

			m_stats[name] = entry;
		}

		void RemoveStat(const std::string& name)
		{
			std::lock_guard<std::mutex> lock(m_mutex);
			m_stats.erase(name);
		}

		void Clear()
		{
			std::lock_guard<std::mutex> lock(m_mutex);
			m_stats.clear();
		}

		const std::map<std::string, StatEntry>& GetStats() const { return m_stats; }

		std::string GetFormattedStats() const
		{
			std::stringstream ss;

			for (const auto& [name, entry] : m_stats)
			{
				ss << name << ": " << std::fixed << std::setprecision(2) << entry.value;
				if (!entry.unit.empty())
					ss << " " << entry.unit;
				ss << "\n";
			}

			return ss.str();
		}
	};
}
