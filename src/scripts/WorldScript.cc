#include "WorldScript.hh"

#include <algorithm>
#include <format>
#include <numeric>
#include <ranges>
#include <string>
#include <vector>

#include "../data/Catalogs.hh"
#include "../entities/Entities.hh"
#include "../prefabs/PrefabBuilder.hh"
#include "../scenes/InGameScene.hh"
#include "../worldgen/WorldGenConfig.hh"
#include "../worldgen/WorldGenerator.hh"
#include "../worldgen/WorldGeometry.hh"
#include "Tomos/core/app/TApplication.hh"
#include "Tomos/core/scene/TScene.hh"
#include "Tomos/gpu/vulkan/TVkGpu.hh"
#include "Tomos/util/logger/TLogger.hh"

namespace NocInDan
{
    void WorldScript::onAttach()
    {
        Tomos::TScene& world = scene();
        auto&          gpu   = *Tomos::TApplication::get().gpu();

        TrackedScript::onAttach();
        m_map = std::make_unique<WorldMap>( WorldGenerator{}.generate( makeDefaultWorldGenConfig( m_seed ) ) );

        auto group = [ & ]( Tomos::TSceneNode& p_parent, std::string p_name ) -> Tomos::TSceneNode&
        {
            Tomos::TSceneNode& g = world.createNode( std::move( p_name ) );
            g.m_transient        = true;
            p_parent.addChild( &g );
            return g;
        };

        buildWorldGeometry( world, gpu, group( node(), "WorldGeometry" ), *m_map );

        auto                  chunkOf = [ & ]( uint32_t p_id ) { return m_map->chunkIndexAt( m_map->m_spawns[ p_id ].m_x, m_map->m_spawns[ p_id ].m_z ); };
        std::vector<uint32_t> ids( m_map->m_spawns.size() );
        std::ranges::iota( ids, 0u );
        std::ranges::stable_sort( ids, {}, chunkOf );

        Tomos::TSceneNode& spawns = group( node(), "Spawns" );
        for ( const auto chunk : ids | std::views::chunk_by( [ & ]( uint32_t p_a, uint32_t p_b ) { return chunkOf( p_a ) == chunkOf( p_b ); } ) )
            buildSpawnChunk( world, gpu, group( spawns, std::format( "Chunk {}", chunkOf( chunk.front() ) ) ), *m_map, chunk );

        Tomos::TSceneNode& mobNodes = group( node(), "Mobs" );
        for ( const WorldSpawn& s : m_map->m_mobSpawns )
            if ( const MobDef* def = mobs().find( s.m_id ) ) spawnMob( world, mobNodes, { s.m_x, 0.0f, s.m_z }, *def );

        TLOG_INFO() << "[WorldScript] world " << m_map->m_width << "x" << m_map->m_height << " seed=" << m_seed << " spawns=" << m_map->m_spawns.size()
                    << " mobs=" << m_map->m_mobSpawns.size();
    }
}  // namespace NocInDan
