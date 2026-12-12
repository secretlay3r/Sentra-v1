#include "bspfile.h"
#include "../SDK.h"                    // SDK::GetLevelName
#include "../Definitions/Misc/BSPFlags.h" // CONTENTS_*

#include <fstream>
#include <algorithm>
#include <cstring>
#include <type_traits>
#include <filesystem>
#include <Windows.h>

namespace BSP
{
    // 'VBSP' magic
    static constexpr int BSP_ID = ('V') | ('B' << 8) | ('S' << 16) | ('P' << 24);

    CBSPFile g_BSP{};

    // ------------------------------------------------------------------------
    // Get the TF2 game directory dynamically
    // ------------------------------------------------------------------------
    static std::string GetGameDirectory()
    {
        // Try to get the path from the game module
        char szPath[MAX_PATH] = {};
        if (GetModuleFileNameA(nullptr, szPath, MAX_PATH))
        {
            std::filesystem::path gamePath(szPath);
            // Go up from hl2.exe to tf/maps
            auto tfMaps = gamePath.parent_path() / "tf" / "maps";
            if (std::filesystem::exists(tfMaps))
                return tfMaps.string() + "\\";
        }

        // Fallback paths to check
        const char* fallbackPaths[] = {
            "C:\\Program Files (x86)\\Steam\\steamapps\\common\\Team Fortress 2\\tf\\maps\\",
            "C:\\Program Files\\Steam\\steamapps\\common\\Team Fortress 2\\tf\\maps\\",
            "D:\\Steam\\steamapps\\common\\Team Fortress 2\\tf\\maps\\",
            "D:\\SteamLibrary\\steamapps\\common\\Team Fortress 2\\tf\\maps\\",
            "E:\\Steam\\steamapps\\common\\Team Fortress 2\\tf\\maps\\",
        };

        for (const char* path : fallbackPaths)
        {
            if (std::filesystem::exists(path))
                return path;
        }

        return "";
    }

    // ------------------------------------------------------------------------
    // Load BSP for the current map
    // ------------------------------------------------------------------------
    bool CBSPFile::LoadCurrentMap()
    {
        // Clear previous state
        m_sMapName.clear();
        ClearPVSCache();

        // SDK::GetLevelName() usually returns something like "maps/cp_badlands.bsp".
        std::string levelPath = SDK::GetLevelName();
        if (levelPath.empty())
            return false;

        // Strip leading directories, keep just the map file.
        const char* psz = levelPath.c_str();
        const char* lastSlashF = std::strrchr(psz, '/');
        const char* lastSlashB = std::strrchr(psz, '\\');
        const char* nameStart = psz;

        if (lastSlashF && lastSlashF > nameStart)
            nameStart = lastSlashF + 1;
        if (lastSlashB && lastSlashB > nameStart)
            nameStart = lastSlashB + 1;

        std::string mapFile(nameStart); // e.g. "cp_badlands.bsp" or "cp_badlands"

        auto HasBspExt = [](const std::string& s) -> bool
            {
                if (s.size() < 4)
                    return false;
                const char* ext = s.c_str() + s.size() - 4;
#ifdef _WIN32
                return _stricmp(ext, ".bsp") == 0;
#else
                return strcasecmp(ext, ".bsp") == 0;
#endif
            };

        if (!HasBspExt(mapFile))
            mapFile += ".bsp";

        // Store map name without extension for display
        m_sMapName = mapFile.substr(0, mapFile.size() - 4);

        // Get game directory dynamically
        std::string basePath = GetGameDirectory();
        if (basePath.empty())
            return false;

        std::string fullPath = basePath + mapFile;
        
        // Verify the file exists in the maps directory
        if (!std::filesystem::exists(fullPath))
            return false;

        return Load(fullPath);
    }

    // ------------------------------------------------------------------------
    // Core BSP load
    // ------------------------------------------------------------------------
    bool CBSPFile::Load(const std::string& path)
    {
        // Reset any previous state
        m_bLoaded = false;
        m_Header = {};
        m_Planes.clear();
        m_Nodes.clear();
        m_Leafs.clear();
        m_ClusterOffsets.clear();
        m_nClusters = 0;
        m_nVisLumpSize = 0;
        ClearPVSCache();

        if (m_pVisData)
        {
            delete[] const_cast<uint8_t*>(m_pVisData);
            m_pVisData = nullptr;
        }

        // Use binary mode with larger buffer for faster reading
        std::ifstream file(path, std::ios::binary);
        if (!file.good())
            return false;

        // Set a larger read buffer for performance
        static char readBuffer[65536];
        file.rdbuf()->pubsetbuf(readBuffer, sizeof(readBuffer));

        file.read(reinterpret_cast<char*>(&m_Header), sizeof(m_Header));
        if (!file.good())
            return false;

        if (m_Header.ident != BSP_ID)
            return false;

        // Helper: read a lump into a std::vector<T>
        auto readLump = [&file, this](int lumpIndex, auto& outVec)
            {
                const lump_t& lump = m_Header.lumps[lumpIndex];
                if (lump.filelen <= 0)
                    return;

                using VecType = std::remove_reference_t<decltype(outVec)>;
                using Elem = typename VecType::value_type;
                std::size_t count = static_cast<std::size_t>(lump.filelen) / sizeof(Elem);
                if (!count)
                    return;

                outVec.resize(count);
                file.seekg(lump.fileofs, std::ios::beg);
                file.read(reinterpret_cast<char*>(outVec.data()), count * sizeof(Elem));
            };

        readLump(LUMP_PLANES, m_Planes);
        readLump(LUMP_NODES, m_Nodes);
        readLump(LUMP_LEAFS, m_Leafs);

        // VISIBILITY lump: read directly into owned buffer (avoid double allocation)
        const lump_t& visLump = m_Header.lumps[LUMP_VISIBILITY];
        if (visLump.filelen > 0)
        {
            m_nVisLumpSize = visLump.filelen;
            m_pVisData = new uint8_t[m_nVisLumpSize];
            file.seekg(visLump.fileofs, std::ios::beg);
            file.read(reinterpret_cast<char*>(const_cast<uint8_t*>(m_pVisData)), m_nVisLumpSize);
        }

        if (m_Planes.empty() || m_Nodes.empty() || m_Leafs.empty())
            return false;

        ParseVisibility();
        m_bLoaded = true;
        return true;
    }

    // ------------------------------------------------------------------------
    // VIS parsing / PVS table
    // ------------------------------------------------------------------------
    void CBSPFile::ParseVisibility()
    {
        m_ClusterOffsets.clear();
        m_nClusters = 0;

        if (!m_pVisData || m_nVisLumpSize < static_cast<int>(sizeof(int32_t)))
            return;

        // First int in VIS lump is the number of clusters.
        std::memcpy(&m_nClusters, m_pVisData, sizeof(int32_t));
        if (m_nClusters <= 0)
        {
            m_nClusters = 0;
            return;
        }

        // Then an array of [cluster][2] int32 offsets: PVS and PAS.
        std::size_t tableBytes = static_cast<std::size_t>(m_nClusters) * 2u * sizeof(int32_t);
        if (m_nVisLumpSize < static_cast<int>(sizeof(int32_t) + tableBytes))
        {
            m_nClusters = 0;
            return;
        }

        m_ClusterOffsets.resize(m_nClusters, -1);
        const int32_t* pOffsets = reinterpret_cast<const int32_t*>(m_pVisData + sizeof(int32_t));
        for (int i = 0; i < m_nClusters; ++i)
        {
            m_ClusterOffsets[i] = pOffsets[i * 2 + 0]; // PVS only
        }
    }

    void CBSPFile::DecompressClusterPVS(int cluster, std::vector<uint8_t>& out) const
    {
        out.clear();

        if (!m_pVisData || m_nClusters <= 0)
            return;
        if (cluster < 0 || cluster >= m_nClusters)
            return;
        if (m_ClusterOffsets.empty())
            return;

        int offset = m_ClusterOffsets[cluster];
        if (offset < 0 || offset >= m_nVisLumpSize)
            return;

        const uint8_t* in = m_pVisData + offset;
        int numBytes = (m_nClusters + 7) / 8;
        out.resize(numBytes);

        uint8_t* outPtr = out.data();
        uint8_t* outEnd = outPtr + numBytes;

        while (outPtr < outEnd)
        {
            uint8_t b = *in++;
            if (b)
            {
                *outPtr++ = b;
            }
            else
            {
                if (in + 1 >= m_pVisData + m_nVisLumpSize)
                    break;
                uint16_t run = static_cast<uint16_t>(in[0]) |
                    (static_cast<uint16_t>(in[1]) << 8);
                in += 2;
                while (run-- && outPtr < outEnd)
                    *outPtr++ = 0;
            }
        }
    }

    // Get cached PVS or decompress and cache it
    const std::vector<uint8_t>* CBSPFile::GetCachedPVS(int cluster) const
    {
        auto it = m_PVSCache.find(cluster);
        if (it != m_PVSCache.end())
        {
            it->second.accessCount++;
            return &it->second.data;
        }

        // Evict oldest entry if cache is full
        if (m_PVSCache.size() >= MAX_PVS_CACHE_SIZE)
        {
            auto oldest = m_PVSCache.begin();
            for (auto iter = m_PVSCache.begin(); iter != m_PVSCache.end(); ++iter)
            {
                if (iter->second.accessCount < oldest->second.accessCount)
                    oldest = iter;
            }
            m_PVSCache.erase(oldest);
        }

        // Decompress and cache
        PVSCacheEntry entry;
        DecompressClusterPVS(cluster, entry.data);
        if (entry.data.empty())
            return nullptr;

        auto result = m_PVSCache.emplace(cluster, std::move(entry));
        return &result.first->second.data;
    }

    bool CBSPFile::IsLeafVisible(int fromLeaf, int toLeaf) const
    {
        if (!m_bLoaded)
            return true; // fail-open if BSP not loaded

        if (fromLeaf < 0 || fromLeaf >= static_cast<int>(m_Leafs.size()) ||
            toLeaf < 0 || toLeaf >= static_cast<int>(m_Leafs.size()))
            return true;

        const dleaf_t& leafFrom = m_Leafs[fromLeaf];
        const dleaf_t& leafTo = m_Leafs[toLeaf];

        if (leafFrom.cluster < 0 || leafTo.cluster < 0)
            return true;

        // Use cached PVS instead of decompressing every time
        const std::vector<uint8_t>* pvs = GetCachedPVS(leafFrom.cluster);
        if (!pvs || pvs->empty())
            return true;

        int index = leafTo.cluster >> 3; // /8
        int bit = leafTo.cluster & 7;  // %8
        if (index < 0 || index >= static_cast<int>(pvs->size()))
            return true;

        return ((*pvs)[index] & (1 << bit)) != 0;
    }

    // ------------------------------------------------------------------------
    // BSP point query
    // ------------------------------------------------------------------------
    int CBSPFile::PointLeaf(const Vec3& pos) const
    {
        if (!m_bLoaded || m_Nodes.empty() || m_Planes.empty() || m_Leafs.empty())
            return -1;

        const dnode_t* pNodes = m_Nodes.data();
        const dplane_t* pPlanes = m_Planes.data();
        const int nPlaneCount = static_cast<int>(m_Planes.size());

        int nodeIndex = 0; // root
        while (nodeIndex >= 0)
        {
            const dnode_t& node = pNodes[nodeIndex];
            if (node.planenum < 0 || node.planenum >= nPlaneCount)
                return -1;

            const dplane_t& plane = pPlanes[node.planenum];
            // Inline dot product for performance
            float dist = plane.normal.x * pos.x + plane.normal.y * pos.y + plane.normal.z * pos.z - plane.dist;
            nodeIndex = dist >= 0.0f ? node.children[0] : node.children[1];
        }

        return -nodeIndex - 1; // leaf index
    }

    // ------------------------------------------------------------------------
    // BSP raycast (brush-only, no entities) - Iterative version
    // ------------------------------------------------------------------------
    struct TraceStackEntry
    {
        int nodeIndex;
        Vec3 start;
        Vec3 end;
    };

    bool CBSPFile::TraceNode(int nodeIndex, const Vec3& start, const Vec3& end) const
    {
        // Pre-cache pointers to avoid repeated vector lookups
        const dnode_t* pNodes = m_Nodes.data();
        const dplane_t* pPlanes = m_Planes.data();
        const dleaf_t* pLeafs = m_Leafs.data();
        const int nNodeCount = static_cast<int>(m_Nodes.size());
        const int nPlaneCount = static_cast<int>(m_Planes.size());
        const int nLeafCount = static_cast<int>(m_Leafs.size());

        // Use a stack to avoid recursion overhead
        static thread_local std::vector<TraceStackEntry> stack;
        stack.clear();
        stack.reserve(64); // Typical BSP depth

        stack.push_back({ nodeIndex, start, end });

        while (!stack.empty())
        {
            TraceStackEntry entry = stack.back();
            stack.pop_back();

            if (entry.nodeIndex < 0)
            {
                int leafIndex = -entry.nodeIndex - 1;
                if (leafIndex >= 0 && leafIndex < nLeafCount)
                {
                    const dleaf_t& leaf = pLeafs[leafIndex];
                    if (leaf.contents & (CONTENTS_SOLID | CONTENTS_MOVEABLE | CONTENTS_WINDOW))
                        return true;
                }
                continue;
            }

            if (entry.nodeIndex >= nNodeCount)
                continue;

            const dnode_t& node = pNodes[entry.nodeIndex];
            if (node.planenum < 0 || node.planenum >= nPlaneCount)
                continue;

            const dplane_t& plane = pPlanes[node.planenum];

            // Inline dot products
            float startDist = plane.normal.x * entry.start.x + plane.normal.y * entry.start.y + plane.normal.z * entry.start.z - plane.dist;
            float endDist = plane.normal.x * entry.end.x + plane.normal.y * entry.end.y + plane.normal.z * entry.end.z - plane.dist;

            // Both on same side - traverse one child only
            if (startDist >= 0.0f && endDist >= 0.0f)
            {
                stack.push_back({ node.children[0], entry.start, entry.end });
                continue;
            }
            if (startDist <= 0.0f && endDist <= 0.0f)
            {
                stack.push_back({ node.children[1], entry.start, entry.end });
                continue;
            }

            // Ray crosses plane - need to check both sides
            float totalDist = startDist - endDist;
            float frac = (totalDist != 0.0f) ? (startDist / totalDist) : 0.0f;
            if (frac < 0.0f) frac = 0.0f;
            else if (frac > 1.0f) frac = 1.0f;

            Vec3 mid;
            mid.x = entry.start.x + (entry.end.x - entry.start.x) * frac;
            mid.y = entry.start.y + (entry.end.y - entry.start.y) * frac;
            mid.z = entry.start.z + (entry.end.z - entry.start.z) * frac;

            int front = node.children[0];
            int back = node.children[1];
            if (startDist < 0.0f)
            {
                int tmp = front; front = back; back = tmp;
            }

            // Push back child first (will be processed after front)
            stack.push_back({ back, mid, entry.end });
            stack.push_back({ front, entry.start, mid });
        }

        return false;
    }

    bool CBSPFile::TraceRay(const Vec3& start, const Vec3& end) const
    {
        if (!m_bLoaded || m_Nodes.empty())
            return false;

        return TraceNode(0, start, end);
    }

    const dplane_t* CBSPFile::GetPlaneForLeaf(int leafIndex) const
    {
        if (!m_bLoaded || leafIndex < 0 || leafIndex >= static_cast<int>(m_Leafs.size()))
            return nullptr;
        
        // Walk back up the tree to find the splitting plane
        // This is a simplified approach - we find the nearest plane to the leaf
        for (const auto& node : m_Nodes)
        {
            int front = node.children[0];
            int back = node.children[1];
            
            // Check if this node leads to our leaf
            if ((front < 0 && -front - 1 == leafIndex) ||
                (back < 0 && -back - 1 == leafIndex))
            {
                if (node.planenum >= 0 && node.planenum < static_cast<int>(m_Planes.size()))
                    return &m_Planes[node.planenum];
            }
        }
        return nullptr;
    }

    std::vector<CBSPFile::SplashSurface> CBSPFile::FindSplashSurfaces(
        const Vec3& targetPos,
        const Vec3& shooterPos,
        float splashRadius,
        float maxSearchDist,
        int maxResults
    ) const
    {
        std::vector<SplashSurface> results;
        if (!m_bLoaded || m_Planes.empty())
            return results;

        results.reserve(maxResults * 2);

        // Direction from shooter to target (projectile travel direction)
        Vec3 shootDir = (targetPos - shooterPos);
        float shootDist = shootDir.Length();
        if (shootDist > 0.f)
            shootDir = shootDir / shootDist;

        // Sample directions around the target to find surfaces
        // Focus on ground, walls near the target
        static const Vec3 sampleDirs[] = {
            { 0.f, 0.f, -1.f },    // Ground (primary)
            { 1.f, 0.f, 0.f },     // +X wall
            { -1.f, 0.f, 0.f },    // -X wall
            { 0.f, 1.f, 0.f },     // +Y wall
            { 0.f, -1.f, 0.f },    // -Y wall
            { 0.707f, 0.707f, 0.f },   // Diagonal
            { -0.707f, 0.707f, 0.f },
            { 0.707f, -0.707f, 0.f },
            { -0.707f, -0.707f, 0.f },
            { 0.f, 0.f, 1.f },     // Ceiling (rare but possible)
            { 0.5f, 0.f, -0.866f },    // Angled down
            { -0.5f, 0.f, -0.866f },
            { 0.f, 0.5f, -0.866f },
            { 0.f, -0.5f, -0.866f },
        };
        constexpr int numSamples = sizeof(sampleDirs) / sizeof(sampleDirs[0]);

        for (int i = 0; i < numSamples; ++i)
        {
            Vec3 traceEnd = targetPos + sampleDirs[i] * maxSearchDist;
            
            // Use BSP trace to find solid surface
            if (!TraceRay(targetPos, traceEnd))
                continue; // No solid hit in this direction

            // Binary search to find the actual hit point
            Vec3 hitPoint = targetPos;
            Vec3 lo = targetPos;
            Vec3 hi = traceEnd;
            for (int j = 0; j < 8; ++j) // 8 iterations for ~1 unit precision over 256 units
            {
                Vec3 mid = (lo + hi) * 0.5f;
                if (TraceRay(targetPos, mid))
                    hi = mid;
                else
                {
                    lo = mid;
                    hitPoint = mid;
                }
            }

            // Get the surface normal from the sample direction (inverted)
            Vec3 normal = sampleDirs[i] * -1.f;

            // Calculate distance from target to surface
            float distToSurface = (hitPoint - targetPos).Length();
            if (distToSurface > splashRadius * 1.5f)
                continue; // Too far for effective splash

            // Calculate quality score
            float quality = 0.f;

            // 1. Closer surfaces are better (more damage)
            float distScore = 1.f - (distToSurface / (splashRadius * 1.5f));
            quality += distScore * 40.f;

            // 2. Ground splashes are generally more reliable
            if (sampleDirs[i].z < -0.5f)
                quality += 20.f;

            // 3. Surface should be visible from shooter position
            // Check if the splash point is accessible
            Vec3 projectileAimPoint = hitPoint + normal * 2.f; // Slightly off surface
            if (!TraceRay(shooterPos, projectileAimPoint))
                quality += 25.f; // Clear shot to surface
            else
                quality -= 50.f; // Blocked, much less useful

            // 4. Normal facing shooter is better (projectile can hit it)
            float normalDot = normal.Dot(shootDir * -1.f);
            if (normalDot > 0.f)
                quality += normalDot * 15.f;

            // 5. Surface near target's feet is better for ground-based players
            if (hitPoint.z < targetPos.z + 10.f && hitPoint.z > targetPos.z - 100.f)
                quality += 10.f;

            if (quality > 0.f)
            {
                SplashSurface surf;
                surf.point = hitPoint;
                surf.normal = normal;
                surf.quality = quality;
                results.push_back(surf);
            }
        }

        // Sort by quality (highest first)
        std::sort(results.begin(), results.end(), [](const SplashSurface& a, const SplashSurface& b) {
            return a.quality > b.quality;
        });

        // Trim to max results
        if (results.size() > static_cast<size_t>(maxResults))
            results.resize(maxResults);

        return results;
    }
}
