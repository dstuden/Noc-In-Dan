#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "Biome.hh"
#include "GroundTileId.hh"

namespace NocInDan
{
    struct SpawnEntry
    {
        std::string m_prefabId;

        float m_density     = 0.0f;
        float m_clumpFreq   = 0.0f;
        float m_clumpCutoff = 0.5f;

        float m_minSpacing = 2.0f;

        bool m_avoidPlayerSpawn = true;
        bool m_requireInterior  = true;
    };

    struct MobSpawnEntry
    {
        std::string m_mobId;

        float m_density  = 0.0f;
        int   m_groupMin = 1;
        int   m_groupMax = 1;
    };

    struct GroundMixEntry
    {
        GroundTileId m_tile   = GroundTileId::Grass;
        float        m_weight = 1.0f;
    };

    struct BiomeDef
    {
        BiomeId                    m_id               = BiomeId::None;
        float                      m_regionWeight     = 1.0f;
        bool                       m_allowPlayerSpawn = false;
        std::vector<SpawnEntry>    m_spawns;
        std::vector<MobSpawnEntry> m_mobs;

        std::vector<GroundMixEntry> m_groundMix;
        float                       m_groundNoiseFreq = 0.12f;
    };
}  // namespace NocInDan
