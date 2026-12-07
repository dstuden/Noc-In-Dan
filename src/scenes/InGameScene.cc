#include "InGameScene.hh"

#include <cstdint>
#include <optional>
#include <span>

#include "../entities/Entities.hh"
#include "../movement/Locomotion.hh"
#include "../physics/Layers.hh"
#include "../prefabs/PrefabBuilder.hh"
#include "../scripts/CampfireScript.hh"
#include "../scripts/ChestScript.hh"
#include "../scripts/MobScript.hh"
#include "../scripts/PickupScript.hh"
#include "../scripts/PlayerScript.hh"
#include "../scripts/SunOrbitScript.hh"
#include "../scripts/WorldScript.hh"
#include "../worldgen/Noise.hh"
#include "Tomos/systems/physics/TPhysicsSystem.hh"
#include "Tomos/systems/script/TScriptComponent.hh"
#include "Tomos/util/memory/TLevelStore.hh"
#include "Tomos/util/random/TRandom.hh"

namespace NocInDan
{
    namespace
    {
        constexpr float g_kGroundGap = 0.05f;
        constexpr float g_kSeedGrid  = 16.0f;

        std::optional<uint64_t> g_worldSeed;

        std::optional<glm::vec3> firstPassable( const WorldMap& p_map, const glm::vec3& p_origin, std::span<const glm::vec2> p_offsets )
        {
            for ( const glm::vec2& o : p_offsets )
                if ( p_map.isPassableAtPoint( p_origin.x + o.x, p_origin.z + o.y ) ) return glm::vec3( p_origin.x + o.x, 0.0f, p_origin.z + o.y );
            return std::nullopt;
        }

        template<typename T, typename Valid = decltype( []( const T& ) { return true; } )>
        T* nearest( std::span<T* const> p_scripts, const glm::vec3& p_pos, float p_radius, Valid p_valid = {} )
        {
            T*    best   = nullptr;
            float bestD2 = p_radius * p_radius;
            for ( T* script : p_scripts )
            {
                if ( !p_valid( *script ) ) continue;
                const glm::vec2 d  = flat( script->node().worldPosition() - p_pos );
                const float     d2 = glm::dot( d, d );
                if ( d2 >= bestD2 ) continue;
                bestD2 = d2;
                best   = script;
            }
            return best;
        }

    }  // namespace

    void setWorldSeed( uint64_t p_seed ) { g_worldSeed = p_seed; }

    InGameScene::InGameScene() : Tomos::TScene( "InGame" ) {}

    const WorldMap* InGameScene::worldMap() const { return m_world != nullptr ? m_world->map() : nullptr; }

    const Survival* InGameScene::survival() const { return m_player != nullptr ? &m_player->m_survival : nullptr; }

    const WorldClock* InGameScene::clock() const { return m_sun != nullptr ? &m_sun->m_clock : nullptr; }

    glm::vec3 InGameScene::spawnPoint() const
    {
        const WorldMap& map = *worldMap();
        return { map.cellWorldX( map.m_playerSpawnX ), 0.0f, map.cellWorldZ( map.m_playerSpawnY ) };
    }

    uint64_t InGameScene::seedAt( const glm::vec3& p_pos ) const
    {
        const WorldMap*  map = worldMap();
        const glm::ivec2 q( glm::round( glm::vec2( p_pos.x, p_pos.z ) * g_kSeedGrid ) );
        return Noise::mixSeed( map != nullptr ? map->m_seed : 0,
                               ( static_cast<uint64_t>( static_cast<uint32_t>( q.x ) ) << 32 ) | static_cast<uint32_t>( q.y ) );
    }

    PickupScript* InGameScene::nearestPickup( const glm::vec3& p_pos, float p_radius ) const
    {
        return nearest<PickupScript>( m_pickups, p_pos, p_radius, []( const PickupScript& p_s ) { return p_s.m_amount > 0; } );
    }

    MobScript* InGameScene::nearestMob( const glm::vec3& p_pos, float p_radius ) const
    {
        return nearest<MobScript>( m_mobs, p_pos, p_radius, []( const MobScript& p_s ) { return !p_s.dead(); } );
    }

    ChestScript* InGameScene::nearestChest( const glm::vec3& p_pos, float p_radius ) const { return nearest<ChestScript>( m_chests, p_pos, p_radius ); }

    bool InGameScene::nearFire( const glm::vec3& p_pos, float p_radius ) const { return nearest<CampfireScript>( m_fires, p_pos, p_radius ) != nullptr; }

    bool InGameScene::spaceFree( const glm::vec3& p_pos, float p_radius )
    {
        const WorldMap* map = worldMap();
        return map != nullptr && map->isPassableAtPoint( p_pos.x, p_pos.z ) &&
               ecs().getSystem<Tomos::TPhysicsSystem>()
                       .overlapSphere( { p_pos.x, p_radius + g_kGroundGap, p_pos.z }, p_radius, Layer::g_static | Layer::g_dynamic )
                       .empty();
    }

    void InGameScene::despawn( Tomos::TSceneNode& p_node ) { m_despawns.push_back( p_node.handle() ); }

    void InGameScene::flushDespawns()
    {
        for ( const Tomos::TNodeHandle h : m_despawns ) store().destroyNode( h );
        m_despawns.clear();
    }

    void InGameScene::onSystemsReady()
    {
        createWorld();

        const WorldMap& map   = *worldMap();
        const glm::vec3 spawn = spawnPoint();
        spawnPlayer( *this, spawn );

        constexpr glm::vec2 kFireOffsets[] = { { 2.5f, 1.5f }, { -2.5f, 1.5f }, { 2.5f, -1.5f }, { -2.5f, -1.5f }, { 0.0f, 3.0f } };
        const glm::vec3     fire = firstPassable( map, spawn, kFireOffsets ).value_or( spawn + glm::vec3( kFireOffsets[ 0 ].x, 0.0f, kFireOffsets[ 0 ].y ) );
        spawnPrefab( *this, "campfire", fire );

        constexpr glm::vec2 kBallOffsets[] = { { 1.5f, 0.0f }, { -1.5f, 0.0f } };
        const glm::vec3     ball           = firstPassable( map, fire, kBallOffsets ).value_or( fire + glm::vec3( kBallOffsets[ 1 ].x, 0.0f, 0.0f ) );
        spawnBall( *this, ball + glm::vec3( 0.0f, 6.0f, 0.0f ) );

        spawnSun( *this );
    }

    void InGameScene::createWorld()
    {
        const uint64_t seed = g_worldSeed ? *g_worldSeed : Tomos::TRandom::global().nextUInt64( 0, UINT64_MAX );

        Tomos::TSceneNode& world = createNode( "World" );
        addChild( &world );
        world.addComponent( Tomos::TScriptComponent::make<WorldScript>( seed ) );
    }
}  // namespace NocInDan
