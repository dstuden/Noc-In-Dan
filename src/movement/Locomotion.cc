#include "Locomotion.hh"

#include <cmath>

#include "../worldgen/WorldMap.hh"
#include "Tomos/systems/physics/TRigidBodyComponent.hh"

namespace NocInDan
{
    void walk( Tomos::TRigidBodyComponent& p_body, const glm::vec3& p_pos, const WorldMap* p_map, glm::vec2 p_wishDir, float p_speed )
    {
        const float wishLenSq = glm::dot( p_wishDir, p_wishDir );
        if ( wishLenSq > 1.0f ) p_wishDir /= std::sqrt( wishLenSq );

        float ground = 1.0f;
        if ( p_map != nullptr )
        {
            const TileMovementRules& rules = p_map->rulesAtPoint( p_pos.x, p_pos.z );
            if ( rules.m_passable ) ground = rules.m_speedMultiplier;
        }

        const glm::vec2 velocity  = p_wishDir * p_speed * ground;
        p_body.m_linearVelocity.x = velocity.x;
        p_body.m_linearVelocity.z = velocity.y;
    }
}
