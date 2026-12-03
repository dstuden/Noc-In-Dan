#pragma once

#include <glm/glm.hpp>

namespace Tomos
{
    class TScene;
    class TSceneNode;
}

namespace NocInDan
{
    Tomos::TSceneNode& spawnPlayer( Tomos::TScene& p_scene, const glm::vec3& p_pos );
    Tomos::TSceneNode& spawnCampfire( Tomos::TScene& p_scene, const glm::vec3& p_pos );
    Tomos::TSceneNode& spawnBall( Tomos::TScene& p_scene, const glm::vec3& p_pos );
    Tomos::TSceneNode& spawnPig( Tomos::TScene& p_scene, const glm::vec3& p_pos );
    Tomos::TSceneNode& spawnSun( Tomos::TScene& p_scene );
}
