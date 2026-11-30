#pragma once

#include <cstdint>

#include "Tomos/systems/physics/TPhysicsLayers.hh"

namespace NocInDan::Layer
{
    constexpr uint32_t g_default = Tomos::TPhysicsLayer::g_default;
    constexpr uint32_t g_static  = Tomos::TPhysicsLayer::bit( 1 );
    constexpr uint32_t g_dynamic = Tomos::TPhysicsLayer::bit( 2 );
    constexpr uint32_t g_player  = Tomos::TPhysicsLayer::bit( 3 );
}  // namespace NocInDan::Layer
