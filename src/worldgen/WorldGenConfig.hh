#pragma once

#include <cstdint>
#include <vector>

#include "Biome.hh"
#include "IslandMask.hh"
#include "SpawnTable.hh"

namespace NocInDan
{
    struct WorldGenConfig
    {
        static constexpr int kMaxMapSize               = 256;
        static constexpr int kSpawnBudgetReferenceArea = 64 * 64;

        uint64_t m_seed = 0;

        int        m_width  = 128;
        int        m_height = 128;
        float m_cellSize = 8.0f;

        IslandMaskParams m_island{};

        int m_regionCount = 8;

        int m_playerClearRadius = 0;

        int m_maxSpawns = 6000;

        std::vector<BiomeDef> m_biomes;
    };

    WorldGenConfig makeDefaultWorldGenConfig( uint64_t p_seed = 0 );
}
