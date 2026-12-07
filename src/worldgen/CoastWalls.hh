#pragma once

#include <glm/glm.hpp>
#include <vector>

#include "WorldMap.hh"

namespace NocInDan
{

    // Axis-aligned XZ footprint of one invisible wall box (world space).
    struct WallBox
    {
        glm::vec2 m_center{ 0.0f };
        glm::vec2 m_size{ 0.0f };
    };

    // Wall boxes along the drawn shoreline (shore() in nocindan_ground.frag), plus map-edge borders.
    [[nodiscard]] std::vector<WallBox> buildCoastWalls( const WorldMap& p_world );

}  // namespace NocInDan
