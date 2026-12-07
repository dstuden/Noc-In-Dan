#include "WorldGenConfig.hh"

#include <string>
#include <string_view>

namespace NocInDan
{
    namespace
    {
        SpawnEntry prop( std::string_view p_id, float p_density, float p_spacing, float p_clumpFreq = 0.0f, float p_clumpCutoff = 0.5f )
        {
            return { .m_prefabId    = std::string( p_id ),
                     .m_density     = p_density,
                     .m_clumpFreq   = p_clumpFreq,
                     .m_clumpCutoff = p_clumpCutoff,
                     .m_minSpacing  = p_spacing };
        }

        MobSpawnEntry mob( std::string_view p_id, float p_density, int p_groupMin, int p_groupMax )
        {
            return { .m_mobId = std::string( p_id ), .m_density = p_density, .m_groupMin = p_groupMin, .m_groupMax = p_groupMax };
        }
    }  // namespace

    WorldGenConfig makeDefaultWorldGenConfig( uint64_t p_seed )
    {
        WorldGenConfig cfg;
        cfg.m_seed        = p_seed;
        cfg.m_width       = 64;
        cfg.m_height      = 64;
        cfg.m_regionCount = 8;
        cfg.m_maxSpawns   = 9000;

        cfg.m_biomes = {
                { .m_id               = BiomeId::Plains,
                  .m_regionWeight     = 1.0f,
                  .m_allowPlayerSpawn = false,
                  .m_spawns = { prop( "chest", 0.03f, 6.0f ), prop( "burnt_campfire", 0.03f, 6.0f ), prop( "sign", 0.02f, 8.0f ), prop( "boulder", 0.1f, 4.0f ),
                                prop( "boulder_round", 0.1f, 4.0f ), prop( "tree_small", 0.15f, 2.5f, 0.2f, 0.65f ), prop( "berry_shrub", 0.1f, 3.0f ),
                                prop( "shrub", 0.1f, 3.0f ), prop( "twigs_pickup", 0.1f, 2.0f ), prop( "flint_pickup", 0.1f, 2.0f ),
                                prop( "rocks_pickup", 0.1f, 2.0f ), prop( "tall_grass", 1.2f, 1.2f, 0.25f, 0.45f ), prop( "grass_tuft", 1.5f, 1.0f ),
                                prop( "grass_sprig", 0.8f, 1.0f ) },
                  .m_mobs   = { mob( "sheep", 0.012f, 2, 4 ), mob( "cow", 0.005f, 1, 3 ) },
                  .m_groundMix = { { GroundTileId::Grass, 0.8f }, { GroundTileId::Rocky, 0.2f } } },
                { .m_id               = BiomeId::Forest,
                  .m_regionWeight     = 1.4f,
                  .m_allowPlayerSpawn = true,
                  .m_spawns = { prop( "chest", 0.03f, 6.0f ), prop( "tree_large", 0.5f, 3.5f, 0.15f, 0.45f ), prop( "tree_medium", 0.6f, 3.0f, 0.15f, 0.45f ),
                                prop( "tree_small", 0.3f, 2.5f ), prop( "sapling", 0.3f, 1.5f ), prop( "berry_bush", 0.1f, 2.5f ), prop( "bush", 0.15f, 2.5f ),
                                prop( "mushroom_red", 0.1f, 1.0f, 0.3f, 0.6f ), prop( "grass_tuft", 0.5f, 1.0f ), prop( "twigs_pickup", 0.1f, 2.0f ),
                                prop( "log_pickup", 0.05f, 3.0f ) },
                  .m_mobs   = { mob( "sheep", 0.006f, 1, 2 ) },
                  .m_groundMix = { { GroundTileId::Forest, 0.75f }, { GroundTileId::Grass, 0.25f } } },
                { .m_id               = BiomeId::Swamp,
                  .m_regionWeight     = 0.7f,
                  .m_allowPlayerSpawn = false,
                  .m_spawns           = { prop( "eye_bush", 0.1f, 3.0f ), prop( "tree_small", 0.1f, 2.5f ), prop( "mushroom_blue", 0.2f, 1.0f, 0.3f, 0.55f ),
                                          prop( "reeds", 1.5f, 1.0f, 0.3f, 0.45f ), prop( "tall_grass", 0.6f, 1.2f ) },
                  .m_mobs             = { mob( "bug", 0.012f, 2, 3 ) },
                  .m_groundMix        = { { GroundTileId::Marsh, 1.0f } } },
                { .m_id               = BiomeId::Desert,
                  .m_regionWeight     = 0.8f,
                  .m_allowPlayerSpawn = false,
                  .m_spawns           = { prop( "burnt_tent", 0.03f, 10.0f ), prop( "burnt_chest", 0.03f, 6.0f ), prop( "skeleton", 0.05f, 8.0f ),
                                          prop( "boulder", 0.15f, 4.0f ), prop( "boulder_round", 0.12f, 4.0f ), prop( "boulder_gold", 0.06f, 5.0f ),
                                          prop( "rocks_pickup", 0.1f, 2.0f ), prop( "flint_pickup", 0.1f, 2.0f ), prop( "grass_sprig", 0.2f, 1.5f ) },
                  .m_mobs             = {},
                  .m_groundMix        = { { GroundTileId::Sand, 0.85f }, { GroundTileId::Rocky, 0.15f } } },
                { .m_id               = BiomeId::Tundra,
                  .m_regionWeight     = 0.55f,
                  .m_allowPlayerSpawn = false,
                  .m_spawns           = { prop( "tree_large", 0.1f, 3.5f ), prop( "tree_medium", 0.25f, 3.0f, 0.2f, 0.5f ), prop( "boulder_round", 0.1f, 4.0f ),
                                          prop( "sapling", 0.1f, 1.5f ), prop( "rocks_pickup", 0.1f, 2.0f ) },
                  .m_mobs             = {},
                  .m_groundMix        = { { GroundTileId::Snow, 0.8f }, { GroundTileId::Rocky, 0.2f } } },
        };

        return cfg;
    }
}  // namespace NocInDan
