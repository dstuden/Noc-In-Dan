#include "InGameScene.hh"

#include <cstdint>
#include <optional>
#include <span>

#include "../entities/Entities.hh"
#include "../scripts/PlayerScript.hh"
#include "../scripts/SunOrbitScript.hh"
#include "../scripts/WorldScript.hh"
#include "Tomos/systems/script/TScriptComponent.hh"
#include "Tomos/util/random/TRandom.hh"

namespace NocInDan
{
    namespace
    {
        std::optional<glm::vec3> firstPassable( const WorldMap& p_map, const glm::vec3& p_origin, std::span<const glm::vec2> p_offsets )
        {
            for ( const glm::vec2& o : p_offsets )
                if ( p_map.isPassableAtPoint( p_origin.x + o.x, p_origin.z + o.y ) ) return glm::vec3( p_origin.x + o.x, 0.0f, p_origin.z + o.y );
            return std::nullopt;
        }
    }

    InGameScene::InGameScene() : Tomos::TScene( "InGame" ) {}

    const WorldMap* InGameScene::worldMap() const { return m_world != nullptr ? m_world->map() : nullptr; }

    const Survival* InGameScene::survival() const { return m_player != nullptr ? &m_player->m_survival : nullptr; }

    const WorldClock* InGameScene::clock() const { return m_sun != nullptr ? &m_sun->m_clock : nullptr; }

    void InGameScene::onSystemsReady()
    {
        createWorld();

        const WorldMap& map = *worldMap();
        const glm::vec3 spawn{ map.cellWorldX( map.m_playerSpawnX ), 0.0f, map.cellWorldZ( map.m_playerSpawnY ) };
        spawnPlayer( *this, spawn + glm::vec3( 0.0f, 2.0f, 0.0f ) );

        constexpr glm::vec2 kFireOffsets[] = { { 2.5f, 1.5f }, { -2.5f, 1.5f }, { 2.5f, -1.5f }, { -2.5f, -1.5f }, { 0.0f, 3.0f } };
        const glm::vec3     fire = firstPassable( map, spawn, kFireOffsets ).value_or( spawn + glm::vec3( kFireOffsets[ 0 ].x, 0.0f, kFireOffsets[ 0 ].y ) );
        spawnCampfire( *this, fire );

        constexpr glm::vec2 kBallOffsets[] = { { 1.5f, 0.0f }, { -1.5f, 0.0f } };
        const glm::vec3     ball           = firstPassable( map, fire, kBallOffsets ).value_or( fire + glm::vec3( kBallOffsets[ 1 ].x, 0.0f, 0.0f ) );
        spawnBall( *this, ball + glm::vec3( 0.0f, 6.0f, 0.0f ) );

        constexpr glm::vec2 kPigOffsets[] = { { 4.0f, 3.0f }, { -5.0f, 2.0f }, { 2.0f, -5.0f } };
        for ( const glm::vec2& o : kPigOffsets )
            if ( const auto pig = firstPassable( map, spawn, std::span( &o, 1 ) ) ) spawnPig( *this, *pig + glm::vec3( 0.0f, 0.5f, 0.0f ) );

        spawnSun( *this );
    }

    void InGameScene::createWorld()
    {
        const uint64_t seed = Tomos::TRandom::global().nextUInt64( 0, UINT64_MAX );

        Tomos::TSceneNode& world = createNode( "World" );
        addChild( &world );
        world.addComponent( Tomos::TScriptComponent::make<WorldScript>( seed ) );
    }
}
