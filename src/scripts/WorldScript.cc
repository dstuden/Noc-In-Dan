#include "WorldScript.hh"

#include <string>
#include <vector>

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

        m_map = std::make_unique<WorldMap>( WorldGenerator{}.generate( makeDefaultWorldGenConfig( m_seed ) ) );

        Tomos::TSceneNode& geometry = world.createNode( "WorldGeometry" );
        geometry.m_transient        = true;
        node().addChild( &geometry );
        buildWorldGeometry( world, gpu, geometry, *m_map );

        std::vector<std::vector<uint32_t>> chunkSpawns( static_cast<size_t>( m_map->chunkCountX() * m_map->chunkCountY() ) );
        for ( uint32_t id = 0; id < m_map->m_spawns.size(); ++id )
        {
            const WorldSpawn& s = m_map->m_spawns[ id ];
            chunkSpawns[ m_map->chunkIndexAt( s.m_x, s.m_z ) ].push_back( id );
        }

        Tomos::TSceneNode& spawns = world.createNode( "Spawns" );
        spawns.m_transient        = true;
        node().addChild( &spawns );
        for ( size_t c = 0; c < chunkSpawns.size(); ++c )
        {
            if ( chunkSpawns[ c ].empty() ) continue;
            Tomos::TSceneNode& chunk = world.createNode( "Chunk " + std::to_string( c ) );
            spawns.addChild( &chunk );
            buildSpawnChunk( world, gpu, chunk, *m_map, chunkSpawns[ c ] );
        }

        m_scene = dynamic_cast<InGameScene*>( &world );
        if ( m_scene != nullptr ) m_scene->m_world = this;

        TLOG_INFO() << "[WorldScript] world " << m_map->m_width << "x" << m_map->m_height << " seed=" << m_seed << " spawns=" << m_map->m_spawns.size();
    }

    void WorldScript::onDetach()
    {
        if ( m_scene != nullptr && m_scene->m_world == this ) m_scene->m_world = nullptr;
    }
}
