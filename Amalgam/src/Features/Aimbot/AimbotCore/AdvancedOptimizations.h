#pragma once
#include "AimbotCore.h"
#include <immintrin.h>
#include <xmmintrin.h>
#include <emmintrin.h>

namespace AimbotCore
{



	class CSIMDMath
	{
	public:

		static void BatchDot4(
			const float* ax, const float* ay, const float* az,
			const float* bx, const float* by, const float* bz,
			float* results)
		{
			__m128 vax = _mm_loadu_ps(ax);
			__m128 vay = _mm_loadu_ps(ay);
			__m128 vaz = _mm_loadu_ps(az);
			__m128 vbx = _mm_loadu_ps(bx);
			__m128 vby = _mm_loadu_ps(by);
			__m128 vbz = _mm_loadu_ps(bz);

			__m128 result = _mm_add_ps(
				_mm_add_ps(_mm_mul_ps(vax, vbx), _mm_mul_ps(vay, vby)),
				_mm_mul_ps(vaz, vbz));

			_mm_storeu_ps(results, result);
		}


		static void BatchCross4(
			const float* ax, const float* ay, const float* az,
			const float* bx, const float* by, const float* bz,
			float* rx, float* ry, float* rz)
		{
			__m128 vax = _mm_loadu_ps(ax);
			__m128 vay = _mm_loadu_ps(ay);
			__m128 vaz = _mm_loadu_ps(az);
			__m128 vbx = _mm_loadu_ps(bx);
			__m128 vby = _mm_loadu_ps(by);
			__m128 vbz = _mm_loadu_ps(bz);

			__m128 vrx = _mm_sub_ps(_mm_mul_ps(vay, vbz), _mm_mul_ps(vaz, vby));
			__m128 vry = _mm_sub_ps(_mm_mul_ps(vaz, vbx), _mm_mul_ps(vax, vbz));
			__m128 vrz = _mm_sub_ps(_mm_mul_ps(vax, vby), _mm_mul_ps(vay, vbx));

			_mm_storeu_ps(rx, vrx);
			_mm_storeu_ps(ry, vry);
			_mm_storeu_ps(rz, vrz);
		}


		static void BatchNormalize4(
			float* x, float* y, float* z)
		{
			__m128 vx = _mm_loadu_ps(x);
			__m128 vy = _mm_loadu_ps(y);
			__m128 vz = _mm_loadu_ps(z);

			__m128 lenSq = _mm_add_ps(
				_mm_add_ps(_mm_mul_ps(vx, vx), _mm_mul_ps(vy, vy)),
				_mm_mul_ps(vz, vz));

			__m128 invLen = _mm_rsqrt_ps(lenSq);

			_mm_storeu_ps(x, _mm_mul_ps(vx, invLen));
			_mm_storeu_ps(y, _mm_mul_ps(vy, invLen));
			_mm_storeu_ps(z, _mm_mul_ps(vz, invLen));
		}


		static void BatchRayAABB4(
			const float* rayOrigX, const float* rayOrigY, const float* rayOrigZ,
			const float* rayDirX, const float* rayDirY, const float* rayDirZ,
			const Vec3d& boxMin, const Vec3d& boxMax,
			float* results, int* hits)
		{
			__m128 minX = _mm_set1_ps(static_cast<float>(boxMin.x));
			__m128 minY = _mm_set1_ps(static_cast<float>(boxMin.y));
			__m128 minZ = _mm_set1_ps(static_cast<float>(boxMin.z));
			__m128 maxX = _mm_set1_ps(static_cast<float>(boxMax.x));
			__m128 maxY = _mm_set1_ps(static_cast<float>(boxMax.y));
			__m128 maxZ = _mm_set1_ps(static_cast<float>(boxMax.z));

			__m128 origX = _mm_loadu_ps(rayOrigX);
			__m128 origY = _mm_loadu_ps(rayOrigY);
			__m128 origZ = _mm_loadu_ps(rayOrigZ);
			__m128 dirX = _mm_loadu_ps(rayDirX);
			__m128 dirY = _mm_loadu_ps(rayDirY);
			__m128 dirZ = _mm_loadu_ps(rayDirZ);


			__m128 invDirX = _mm_rcp_ps(dirX);
			__m128 invDirY = _mm_rcp_ps(dirY);
			__m128 invDirZ = _mm_rcp_ps(dirZ);


			__m128 t1x = _mm_mul_ps(_mm_sub_ps(minX, origX), invDirX);
			__m128 t2x = _mm_mul_ps(_mm_sub_ps(maxX, origX), invDirX);
			__m128 t1y = _mm_mul_ps(_mm_sub_ps(minY, origY), invDirY);
			__m128 t2y = _mm_mul_ps(_mm_sub_ps(maxY, origY), invDirY);
			__m128 t1z = _mm_mul_ps(_mm_sub_ps(minZ, origZ), invDirZ);
			__m128 t2z = _mm_mul_ps(_mm_sub_ps(maxZ, origZ), invDirZ);


			__m128 tMinX = _mm_min_ps(t1x, t2x);
			__m128 tMaxX = _mm_max_ps(t1x, t2x);
			__m128 tMinY = _mm_min_ps(t1y, t2y);
			__m128 tMaxY = _mm_max_ps(t1y, t2y);
			__m128 tMinZ = _mm_min_ps(t1z, t2z);
			__m128 tMaxZ = _mm_max_ps(t1z, t2z);


			__m128 tNear = _mm_max_ps(_mm_max_ps(tMinX, tMinY), tMinZ);
			__m128 tFar = _mm_min_ps(_mm_min_ps(tMaxX, tMaxY), tMaxZ);


			__m128 hitMask = _mm_and_ps(
				_mm_cmpge_ps(tFar, _mm_setzero_ps()),
				_mm_cmple_ps(tNear, tFar));

			_mm_storeu_ps(results, tNear);


			int mask = _mm_movemask_ps(hitMask);
			hits[0] = (mask & 1) ? 1 : 0;
			hits[1] = (mask & 2) ? 1 : 0;
			hits[2] = (mask & 4) ? 1 : 0;
			hits[3] = (mask & 8) ? 1 : 0;
		}


		static void BatchLerp4(
			const float* a, const float* b, const float* t,
			float* results)
		{
			__m128 va = _mm_loadu_ps(a);
			__m128 vb = _mm_loadu_ps(b);
			__m128 vt = _mm_loadu_ps(t);

			__m128 one = _mm_set1_ps(1.0f);
			__m128 oneMinusT = _mm_sub_ps(one, vt);

			__m128 result = _mm_add_ps(
				_mm_mul_ps(va, oneMinusT),
				_mm_mul_ps(vb, vt));

			_mm_storeu_ps(results, result);
		}
	};




	class CBSPPlaneCache
	{
	public:
		struct CachedPlane
		{
			Vec3d normal;
			double dist;
			int type;
			int signbits;
		};

	private:
		std::vector<CachedPlane> m_planes;
		std::unordered_map<uint64_t, size_t> m_planeIndex;
		mutable std::mutex m_mutex;
		bool m_initialized = false;

	public:
		void Initialize(int planeCount)
		{
			std::lock_guard<std::mutex> lock(m_mutex);
			m_planes.reserve(planeCount);
			m_initialized = true;
		}

		void CachePlane(int index, const Vec3d& normal, double dist, int type)
		{
			std::lock_guard<std::mutex> lock(m_mutex);

			if (static_cast<size_t>(index) >= m_planes.size())
				m_planes.resize(index + 1);

			CachedPlane& plane = m_planes[index];
			plane.normal = normal;
			plane.dist = dist;
			plane.type = type;
			plane.signbits = 0;

			if (normal.x < 0) plane.signbits |= 1;
			if (normal.y < 0) plane.signbits |= 2;
			if (normal.z < 0) plane.signbits |= 4;


			uint64_t hash = std::hash<double>()(normal.x) ^
				(std::hash<double>()(normal.y) << 1) ^
				(std::hash<double>()(normal.z) << 2) ^
				(std::hash<double>()(dist) << 3);
			m_planeIndex[hash] = index;
		}

		const CachedPlane* GetPlane(int index) const
		{
			if (index < 0 || static_cast<size_t>(index) >= m_planes.size())
				return nullptr;
			return &m_planes[index];
		}


		double PointToPlaneDistance(int planeIndex, const Vec3d& point) const
		{
			const CachedPlane* plane = GetPlane(planeIndex);
			if (!plane)
				return 0.0;

			return point.Dot(plane->normal) - plane->dist;
		}

		bool IsInitialized() const { return m_initialized; }
		size_t GetPlaneCount() const { return m_planes.size(); }
	};




	class CBSPLeafCache
	{
	public:
		struct CachedLeaf
		{
			int contents;
			int cluster;
			int area;
			Vec3d mins;
			Vec3d maxs;
			std::vector<int> brushes;
			bool isValid;
		};

	private:
		std::vector<CachedLeaf> m_leaves;
		std::unordered_map<int, int> m_clusterToLeaf;
		mutable std::mutex m_mutex;
		bool m_initialized = false;

	public:
		void Initialize(int leafCount)
		{
			std::lock_guard<std::mutex> lock(m_mutex);
			m_leaves.resize(leafCount);
			m_initialized = true;
		}

		void CacheLeaf(int index, int contents, int cluster, int area,
			const Vec3d& mins, const Vec3d& maxs)
		{
			std::lock_guard<std::mutex> lock(m_mutex);

			if (static_cast<size_t>(index) >= m_leaves.size())
				m_leaves.resize(index + 1);

			CachedLeaf& leaf = m_leaves[index];
			leaf.contents = contents;
			leaf.cluster = cluster;
			leaf.area = area;
			leaf.mins = mins;
			leaf.maxs = maxs;
			leaf.isValid = true;

			if (cluster >= 0)
				m_clusterToLeaf[cluster] = index;
		}

		void AddBrushToLeaf(int leafIndex, int brushIndex)
		{
			std::lock_guard<std::mutex> lock(m_mutex);

			if (static_cast<size_t>(leafIndex) < m_leaves.size())
				m_leaves[leafIndex].brushes.push_back(brushIndex);
		}

		const CachedLeaf* GetLeaf(int index) const
		{
			if (index < 0 || static_cast<size_t>(index) >= m_leaves.size())
				return nullptr;
			return &m_leaves[index];
		}

		int GetLeafFromCluster(int cluster) const
		{
			auto it = m_clusterToLeaf.find(cluster);
			return it != m_clusterToLeaf.end() ? it->second : -1;
		}


		bool IsPointInLeaf(int leafIndex, const Vec3d& point) const
		{
			const CachedLeaf* leaf = GetLeaf(leafIndex);
			if (!leaf || !leaf->isValid)
				return false;

			return point.x >= leaf->mins.x && point.x <= leaf->maxs.x &&
				point.y >= leaf->mins.y && point.y <= leaf->maxs.y &&
				point.z >= leaf->mins.z && point.z <= leaf->maxs.z;
		}

		bool IsInitialized() const { return m_initialized; }
	};




	class CPVSCache
	{
	private:
		std::vector<std::vector<uint8_t>> m_pvsData;
		int m_clusterCount = 0;
		int m_pvsRowBytes = 0;
		mutable std::mutex m_mutex;
		bool m_initialized = false;

	public:
		void Initialize(int clusterCount, int pvsRowBytes)
		{
			std::lock_guard<std::mutex> lock(m_mutex);
			m_clusterCount = clusterCount;
			m_pvsRowBytes = pvsRowBytes;
			m_pvsData.resize(clusterCount);
			m_initialized = true;
		}

		void SetPVSRow(int cluster, const uint8_t* data, int size)
		{
			std::lock_guard<std::mutex> lock(m_mutex);

			if (cluster < 0 || cluster >= m_clusterCount)
				return;

			m_pvsData[cluster].assign(data, data + size);
		}

		bool IsClusterVisible(int fromCluster, int toCluster) const
		{
			if (!m_initialized || fromCluster < 0 || fromCluster >= m_clusterCount ||
				toCluster < 0 || toCluster >= m_clusterCount)
				return true;

			const auto& pvs = m_pvsData[fromCluster];
			if (pvs.empty())
				return true;

			int byteIndex = toCluster >> 3;
			int bitIndex = toCluster & 7;

			if (static_cast<size_t>(byteIndex) >= pvs.size())
				return true;

			return (pvs[byteIndex] & (1 << bitIndex)) != 0;
		}

		bool IsInitialized() const { return m_initialized; }
	};




	template<typename T, size_t BLOCK_SIZE = 64>
	class CMemoryPool
	{
	private:
		struct Block
		{
			alignas(T) uint8_t data[sizeof(T) * BLOCK_SIZE];
			std::bitset<BLOCK_SIZE> used;
			Block* next;
		};

		Block* m_firstBlock = nullptr;
		Block* m_currentBlock = nullptr;
		std::mutex m_mutex;
		size_t m_totalAllocated = 0;
		size_t m_totalUsed = 0;

	public:
		~CMemoryPool()
		{
			Clear();
		}

		T* Allocate()
		{
			std::lock_guard<std::mutex> lock(m_mutex);


			Block* block = m_firstBlock;
			while (block)
			{
				for (size_t i = 0; i < BLOCK_SIZE; i++)
				{
					if (!block->used[i])
					{
						block->used[i] = true;
						m_totalUsed++;
						return reinterpret_cast<T*>(&block->data[i * sizeof(T)]);
					}
				}
				block = block->next;
			}


			Block* newBlock = new Block();
			newBlock->used.reset();
			newBlock->next = nullptr;

			if (m_currentBlock)
				m_currentBlock->next = newBlock;
			else
				m_firstBlock = newBlock;

			m_currentBlock = newBlock;
			m_totalAllocated += BLOCK_SIZE;

			newBlock->used[0] = true;
			m_totalUsed++;
			return reinterpret_cast<T*>(&newBlock->data[0]);
		}

		void Free(T* ptr)
		{
			if (!ptr)
				return;

			std::lock_guard<std::mutex> lock(m_mutex);

			Block* block = m_firstBlock;
			while (block)
			{
				uint8_t* blockStart = block->data;
				uint8_t* blockEnd = blockStart + sizeof(T) * BLOCK_SIZE;
				uint8_t* ptrAddr = reinterpret_cast<uint8_t*>(ptr);

				if (ptrAddr >= blockStart && ptrAddr < blockEnd)
				{
					size_t index = (ptrAddr - blockStart) / sizeof(T);
					if (block->used[index])
					{
						block->used[index] = false;
						m_totalUsed--;

						ptr->~T();
					}
					return;
				}

				block = block->next;
			}
		}

		void Clear()
		{
			std::lock_guard<std::mutex> lock(m_mutex);

			Block* block = m_firstBlock;
			while (block)
			{
				Block* next = block->next;
				delete block;
				block = next;
			}

			m_firstBlock = nullptr;
			m_currentBlock = nullptr;
			m_totalAllocated = 0;
			m_totalUsed = 0;
		}

		size_t GetTotalAllocated() const { return m_totalAllocated; }
		size_t GetTotalUsed() const { return m_totalUsed; }
		double GetUtilization() const
		{
			return m_totalAllocated > 0 ? static_cast<double>(m_totalUsed) / m_totalAllocated : 0.0;
		}
	};




	class CHitboxBatchProcessor
	{
	public:
		struct BatchInput
		{
			Vec3d rayOrigin;
			Vec3d rayDirection;
			int targetEntity;
			int rayId;
		};

		struct BatchOutput
		{
			int rayId;
			int hitboxIndex;
			double hitFraction;
			Vec3d hitPoint;
			bool hit;
		};

	private:
		static constexpr size_t BATCH_SIZE = 16;

	public:

		static void ProcessBatch(
			const std::vector<BatchInput>& inputs,
			const std::vector<CHitboxReconstruction::ReconstructedHitbox>& hitboxes,
			std::vector<BatchOutput>& outputs)
		{
			outputs.clear();
			outputs.reserve(inputs.size());


			for (size_t batchStart = 0; batchStart < inputs.size(); batchStart += BATCH_SIZE)
			{
				size_t batchEnd = (std::min)(batchStart + BATCH_SIZE, inputs.size());
				ProcessBatchSIMD(inputs, batchStart, batchEnd, hitboxes, outputs);
			}
		}

	private:
		static void ProcessBatchSIMD(
			const std::vector<BatchInput>& inputs,
			size_t start, size_t end,
			const std::vector<CHitboxReconstruction::ReconstructedHitbox>& hitboxes,
			std::vector<BatchOutput>& outputs)
		{
			for (size_t i = start; i < end; i++)
			{
				const BatchInput& input = inputs[i];
				BatchOutput output;
				output.rayId = input.rayId;
				output.hit = false;
				output.hitFraction = 1.0;
				output.hitboxIndex = -1;

				for (size_t hb = 0; hb < hitboxes.size(); hb++)
				{
					const auto& hitbox = hitboxes[hb];
					Vec3d localOrigin = input.rayOrigin - hitbox.transform.GetTranslation();

					double t = PrecisionMath::RayAABBIntersection(
						localOrigin, input.rayDirection, hitbox.mins, hitbox.maxs);

					if (t >= 0.0 && t < output.hitFraction)
					{
						output.hit = true;
						output.hitFraction = t;
						output.hitboxIndex = static_cast<int>(hb);
						output.hitPoint = input.rayOrigin + input.rayDirection * t;
					}
				}

				outputs.push_back(output);
			}
		}
	};




	template<typename Key, typename Value, size_t MAX_SIZE = 256>
	class CLRUCache
	{
	private:
		struct CacheEntry
		{
			Key key;
			Value value;
			uint64_t lastAccess;
		};

		std::vector<CacheEntry> m_entries;
		std::unordered_map<Key, size_t> m_index;
		uint64_t m_accessCounter = 0;
		mutable std::mutex m_mutex;

	public:
		bool Get(const Key& key, Value& value)
		{
			std::lock_guard<std::mutex> lock(m_mutex);

			auto it = m_index.find(key);
			if (it == m_index.end())
				return false;

			m_entries[it->second].lastAccess = ++m_accessCounter;
			value = m_entries[it->second].value;
			return true;
		}

		void Put(const Key& key, const Value& value)
		{
			std::lock_guard<std::mutex> lock(m_mutex);

			auto it = m_index.find(key);
			if (it != m_index.end())
			{
				m_entries[it->second].value = value;
				m_entries[it->second].lastAccess = ++m_accessCounter;
				return;
			}


			if (m_entries.size() >= MAX_SIZE)
			{
				size_t oldestIdx = 0;
				uint64_t oldestAccess = m_entries[0].lastAccess;

				for (size_t i = 1; i < m_entries.size(); i++)
				{
					if (m_entries[i].lastAccess < oldestAccess)
					{
						oldestIdx = i;
						oldestAccess = m_entries[i].lastAccess;
					}
				}

				m_index.erase(m_entries[oldestIdx].key);
				m_entries[oldestIdx] = { key, value, ++m_accessCounter };
				m_index[key] = oldestIdx;
			}
			else
			{
				m_index[key] = m_entries.size();
				m_entries.push_back({ key, value, ++m_accessCounter });
			}
		}

		void Clear()
		{
			std::lock_guard<std::mutex> lock(m_mutex);
			m_entries.clear();
			m_index.clear();
		}

		size_t Size() const { return m_entries.size(); }
	};




	class CTickAlignedCache
	{
	public:
		struct TickData
		{
			int tickNumber;
			std::unordered_map<int, Vec3d> entityPositions;
			std::unordered_map<int, Vec3d> entityVelocities;
			std::unordered_map<int, std::vector<CHitboxReconstruction::ReconstructedHitbox>> entityHitboxes;
		};

	private:
		std::deque<TickData> m_tickHistory;
		int m_currentTick = 0;
		static constexpr size_t MAX_TICK_HISTORY = 128;
		mutable std::mutex m_mutex;

	public:
		void BeginTick(int tickNumber)
		{
			std::lock_guard<std::mutex> lock(m_mutex);

			m_currentTick = tickNumber;

			TickData newTick;
			newTick.tickNumber = tickNumber;
			m_tickHistory.push_back(newTick);

			while (m_tickHistory.size() > MAX_TICK_HISTORY)
				m_tickHistory.pop_front();
		}

		void CacheEntityPosition(int entityIndex, const Vec3d& position)
		{
			std::lock_guard<std::mutex> lock(m_mutex);
			if (!m_tickHistory.empty())
				m_tickHistory.back().entityPositions[entityIndex] = position;
		}

		void CacheEntityVelocity(int entityIndex, const Vec3d& velocity)
		{
			std::lock_guard<std::mutex> lock(m_mutex);
			if (!m_tickHistory.empty())
				m_tickHistory.back().entityVelocities[entityIndex] = velocity;
		}

		void CacheEntityHitboxes(int entityIndex,
			const std::vector<CHitboxReconstruction::ReconstructedHitbox>& hitboxes)
		{
			std::lock_guard<std::mutex> lock(m_mutex);
			if (!m_tickHistory.empty())
				m_tickHistory.back().entityHitboxes[entityIndex] = hitboxes;
		}


		bool GetPositionAtTick(int entityIndex, int tick, Vec3d& outPosition) const
		{
			std::lock_guard<std::mutex> lock(m_mutex);

			for (const auto& tickData : m_tickHistory)
			{
				if (tickData.tickNumber == tick)
				{
					auto it = tickData.entityPositions.find(entityIndex);
					if (it != tickData.entityPositions.end())
					{
						outPosition = it->second;
						return true;
					}
				}
			}

			return false;
		}


		bool InterpolatePosition(int entityIndex, double fractionalTick, Vec3d& outPosition) const
		{
			std::lock_guard<std::mutex> lock(m_mutex);

			int tickLow = static_cast<int>(fractionalTick);
			int tickHigh = tickLow + 1;
			double t = fractionalTick - tickLow;

			Vec3d posLow, posHigh;
			bool foundLow = false, foundHigh = false;

			for (const auto& tickData : m_tickHistory)
			{
				auto it = tickData.entityPositions.find(entityIndex);
				if (it != tickData.entityPositions.end())
				{
					if (tickData.tickNumber == tickLow)
					{
						posLow = it->second;
						foundLow = true;
					}
					else if (tickData.tickNumber == tickHigh)
					{
						posHigh = it->second;
						foundHigh = true;
					}
				}
			}

			if (foundLow && foundHigh)
			{
				outPosition = posLow + (posHigh - posLow) * t;
				return true;
			}
			else if (foundLow)
			{
				outPosition = posLow;
				return true;
			}
			else if (foundHigh)
			{
				outPosition = posHigh;
				return true;
			}

			return false;
		}

		int GetCurrentTick() const { return m_currentTick; }
	};




	template<typename T>
	class CSpatialHashGrid
	{
	public:
		struct GridItem
		{
			T data;
			Vec3d position;
			int entityIndex;
		};

	private:
		struct Cell
		{
			std::vector<GridItem> items;
		};

		std::unordered_map<uint64_t, Cell> m_cells;
		double m_cellSize;
		mutable std::mutex m_mutex;

		uint64_t HashPosition(const Vec3d& pos) const
		{
			int64_t x = static_cast<int64_t>(std::floor(pos.x / m_cellSize));
			int64_t y = static_cast<int64_t>(std::floor(pos.y / m_cellSize));
			int64_t z = static_cast<int64_t>(std::floor(pos.z / m_cellSize));


			return static_cast<uint64_t>((x * 73856093) ^ (y * 19349663) ^ (z * 83492791));
		}

	public:
		CSpatialHashGrid(double cellSize = 128.0) : m_cellSize(cellSize) {}

		void Insert(const T& data, const Vec3d& position, int entityIndex)
		{
			std::lock_guard<std::mutex> lock(m_mutex);

			uint64_t hash = HashPosition(position);
			GridItem item;
			item.data = data;
			item.position = position;
			item.entityIndex = entityIndex;
			m_cells[hash].items.push_back(item);
		}

		void Query(const Vec3d& center, double radius, std::vector<GridItem>& results) const
		{
			std::lock_guard<std::mutex> lock(m_mutex);

			results.clear();


			int cellRadius = static_cast<int>(std::ceil(radius / m_cellSize));

			int64_t centerX = static_cast<int64_t>(std::floor(center.x / m_cellSize));
			int64_t centerY = static_cast<int64_t>(std::floor(center.y / m_cellSize));
			int64_t centerZ = static_cast<int64_t>(std::floor(center.z / m_cellSize));

			for (int dx = -cellRadius; dx <= cellRadius; dx++)
			{
				for (int dy = -cellRadius; dy <= cellRadius; dy++)
				{
					for (int dz = -cellRadius; dz <= cellRadius; dz++)
					{
						Vec3d cellPos(
							(centerX + dx) * m_cellSize,
							(centerY + dy) * m_cellSize,
							(centerZ + dz) * m_cellSize);

						uint64_t hash = HashPosition(cellPos);

						auto it = m_cells.find(hash);
						if (it != m_cells.end())
						{
							for (const auto& item : it->second.items)
							{
								double dist = (item.position - center).Length();
								if (dist <= radius)
									results.push_back(item);
							}
						}
					}
				}
			}
		}

		void Remove(int entityIndex)
		{
			std::lock_guard<std::mutex> lock(m_mutex);

			for (auto& [hash, cell] : m_cells)
			{
				cell.items.erase(
					std::remove_if(cell.items.begin(), cell.items.end(),
						[entityIndex](const GridItem& item) {
							return item.entityIndex == entityIndex;
						}),
					cell.items.end());
			}
		}

		void Clear()
		{
			std::lock_guard<std::mutex> lock(m_mutex);
			m_cells.clear();
		}
	};




	class CFrustumCuller
	{
	public:
		struct Frustum
		{
			Vec3d planes[6];
			double distances[6];
		};

	private:
		Frustum m_frustum;
		bool m_valid = false;

	public:
		void SetFromViewMatrix(const Matrix3x4& viewMatrix, double fov, double aspect, double nearZ, double farZ)
		{



			double tanHalfFov = std::tan(fov * 0.5 * PrecisionMath::DEG2RAD_D);


			m_frustum.planes[0] = Vec3d(0, 0, 1);
			m_frustum.distances[0] = nearZ;


			m_frustum.planes[1] = Vec3d(0, 0, -1);
			m_frustum.distances[1] = farZ;


			double halfH = tanHalfFov * nearZ;
			double halfW = halfH * aspect;

			m_frustum.planes[2] = Vec3d(1, 0, halfW).Normalized();
			m_frustum.planes[3] = Vec3d(-1, 0, halfW).Normalized();
			m_frustum.planes[4] = Vec3d(0, 1, halfH).Normalized();
			m_frustum.planes[5] = Vec3d(0, -1, halfH).Normalized();

			m_frustum.distances[2] = 0;
			m_frustum.distances[3] = 0;
			m_frustum.distances[4] = 0;
			m_frustum.distances[5] = 0;

			m_valid = true;
		}


		bool IsAABBVisible(const Vec3d& mins, const Vec3d& maxs) const
		{
			if (!m_valid)
				return true;

			for (int i = 0; i < 6; i++)
			{
				Vec3d positive = mins;
				if (m_frustum.planes[i].x >= 0) positive.x = maxs.x;
				if (m_frustum.planes[i].y >= 0) positive.y = maxs.y;
				if (m_frustum.planes[i].z >= 0) positive.z = maxs.z;

				double dist = positive.Dot(m_frustum.planes[i]) + m_frustum.distances[i];
				if (dist < 0)
					return false;
			}

			return true;
		}


		bool IsSphereVisible(const Vec3d& center, double radius) const
		{
			if (!m_valid)
				return true;

			for (int i = 0; i < 6; i++)
			{
				double dist = center.Dot(m_frustum.planes[i]) + m_frustum.distances[i];
				if (dist < -radius)
					return false;
			}

			return true;
		}
	};




	class CEarlyOutOptimizer
	{
	public:
		struct FilterConfig
		{
			double maxDistance = 8192.0;
			double minDotProduct = -0.5;
			bool checkPVS = true;
			bool checkDistance = true;
			bool checkFrustum = true;
		};

	private:
		FilterConfig m_config;
		CFrustumCuller m_frustum;
		const CPVSCache* m_pvsCache = nullptr;

	public:
		void SetConfig(const FilterConfig& config) { m_config = config; }
		void SetFrustum(const CFrustumCuller& frustum) { m_frustum = frustum; }
		void SetPVSCache(const CPVSCache* cache) { m_pvsCache = cache; }


		bool ShouldProcess(
			const Vec3d& viewOrigin,
			const Vec3d& viewForward,
			const Vec3d& targetPosition,
			int fromCluster,
			int toCluster) const
		{

			if (m_config.checkDistance)
			{
				double distSq = (targetPosition - viewOrigin).LengthSqr();
				if (distSq > m_config.maxDistance * m_config.maxDistance)
					return false;
			}


			Vec3d toTarget = (targetPosition - viewOrigin).Normalized();
			double dot = toTarget.Dot(viewForward);
			if (dot < m_config.minDotProduct)
				return false;


			if (m_config.checkPVS && m_pvsCache && m_pvsCache->IsInitialized())
			{
				if (!m_pvsCache->IsClusterVisible(fromCluster, toCluster))
					return false;
			}

			return true;
		}
	};
}
