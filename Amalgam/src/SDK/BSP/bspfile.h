// SDK/BSP/BSPFile.h
#pragma once
#include "../Definitions/Types.h"  // Vec3, etc.
#include <vector>
#include <string>
#include <cstdint>
#include <unordered_map>

namespace BSP
{
    // Lump indices (Source / TF2)
    enum : int
    {
        LUMP_PLANES = 1,
        LUMP_LEAFS = 10,
        LUMP_NODES = 5,
        LUMP_LEAFFACES = 16,
        LUMP_FACES = 7,
        LUMP_VISIBILITY = 4,
        // etc. – you can extend if needed
    };

    struct lump_t
    {
        int32_t fileofs;
        int32_t filelen;
        int32_t version;
        char    fourCC[4];
    };

    struct dheader_t
    {
        int32_t ident;
        int32_t version;
        lump_t  lumps[64];
        int32_t mapRevision;
    };

    struct dplane_t
    {
        Vec3   normal;
        float  dist;
        int32_t type;
    };

    struct dnode_t
    {
        int32_t planenum;
        int32_t children[2];   // negative = leaf index: -(leaf+1)
        int16_t mins[3];
        int16_t maxs[3];
        uint16_t firstface;
        uint16_t numfaces;
        int16_t area;
        int16_t padding;
    };

    struct dleaf_t
    {
        int32_t contents;
        int16_t cluster;       // -1 = no visibility
        int16_t area;
        int16_t mins[3];
        int16_t maxs[3];
        uint16_t firstleafface;
        uint16_t numleaffaces;
        uint16_t firstleafbrush;
        uint16_t numleafbrushes;
        int16_t leafWaterDataID;
    };

    // LRU cache entry for decompressed PVS data
    struct PVSCacheEntry
    {
        std::vector<uint8_t> data;
        mutable int accessCount = 0;
    };

    class CBSPFile
    {
    public:
        bool LoadCurrentMap(); // get level name from engine, open .bsp
        bool IsLoaded() const { return m_bLoaded; }

        // Get the currently loaded map name (without .bsp extension)
        const std::string& GetMapName() const { return m_sMapName; }

        // Get BSP status string for watermark
        std::string GetStatusString() const 
        {
            if (m_sMapName.empty())
                return "BSP: None";
            return m_bLoaded ? ("BSP: " + m_sMapName) : ("BSP: " + m_sMapName + " (failed)");
        }

        // PVS
        bool IsLeafVisible(int fromLeaf, int toLeaf) const;
        int  PointLeaf(const Vec3& pos) const;

        // Simple brush-only line of sight (no entities/displacements)
        bool TraceRay(const Vec3& start, const Vec3& end) const;

        // Clear PVS cache (call on map change or when memory needed)
        void ClearPVSCache() { m_PVSCache.clear(); }

        // Splash surface finding - returns candidate splash points sorted by quality
        struct SplashSurface
        {
            Vec3 point;      // Surface point to aim at
            Vec3 normal;     // Surface normal
            float quality;   // Higher = better (considers angle, distance, damage potential)
        };
        std::vector<SplashSurface> FindSplashSurfaces(
            const Vec3& targetPos,     // Position of target player
            const Vec3& shooterPos,    // Position of shooter
            float splashRadius,        // Explosion radius
            float maxSearchDist = 256.f, // Max distance to search for surfaces
            int maxResults = 16        // Max surfaces to return
        ) const;

        // Get the plane at a specific leaf (for splash calculations)
        const dplane_t* GetPlaneForLeaf(int leafIndex) const;

    private:
        bool Load(const std::string& path);
        void ParseVisibility();
        void DecompressClusterPVS(int cluster, std::vector<uint8_t>& out) const;
        const std::vector<uint8_t>* GetCachedPVS(int cluster) const;

        bool TraceNode(int nodeIndex, const Vec3& start, const Vec3& end) const;

        bool            m_bLoaded = false;
        dheader_t       m_Header{};
        std::vector<dplane_t> m_Planes;
        std::vector<dnode_t>  m_Nodes;
        std::vector<dleaf_t>  m_Leafs;

        const uint8_t* m_pVisData = nullptr;
        int             m_nClusters = 0;
        int             m_nVisLumpSize = 0;
        std::vector<int32_t> m_ClusterOffsets; // into m_pVisData

        // Map name for status display
        std::string m_sMapName;

        // PVS cache - mutable for const methods
        mutable std::unordered_map<int, PVSCacheEntry> m_PVSCache;
        static constexpr size_t MAX_PVS_CACHE_SIZE = 64;
    };

    extern CBSPFile g_BSP;
}
