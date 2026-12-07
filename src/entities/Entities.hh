#pragma once

#include <glm/glm.hpp>
#include <string_view>

namespace Tomos
{
    class TScene;
    class TSceneNode;
}  // namespace Tomos

namespace NocInDan
{
    struct MobDef;

    inline constexpr glm::vec4 g_kHurtTint( 1.0f, 0.35f, 0.3f, 1.0f );

    Tomos::TSceneNode& spawnPlayer( Tomos::TScene& p_scene, const glm::vec3& p_pos );
    Tomos::TSceneNode& spawnBall( Tomos::TScene& p_scene, const glm::vec3& p_pos );
    Tomos::TSceneNode& spawnMob( Tomos::TScene& p_scene, Tomos::TSceneNode& p_parent, const glm::vec3& p_pos, const MobDef& p_def );
    Tomos::TSceneNode& spawnPickup( Tomos::TScene& p_scene, Tomos::TSceneNode& p_parent, const glm::vec3& p_pos, std::string_view p_item, int p_amount );
    Tomos::TSceneNode& spawnSun( Tomos::TScene& p_scene );
}  // namespace NocInDan
