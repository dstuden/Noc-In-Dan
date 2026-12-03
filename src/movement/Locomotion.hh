#pragma once

#include <glm/glm.hpp>

namespace Tomos
{
    class TRigidBodyComponent;
}

namespace NocInDan
{
    struct WorldMap;

    void walk( Tomos::TRigidBodyComponent& p_body, const glm::vec3& p_pos, const WorldMap* p_map, glm::vec2 p_wishDir, float p_speed );
}
