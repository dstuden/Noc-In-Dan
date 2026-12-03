#pragma once

#include <glm/glm.hpp>
#include <string>

#include "Tomos/gpu/TSpriteShadowMode.hh"

namespace NocInDan
{
    struct PrefabDef
    {
        std::string m_id;

        glm::vec2 m_size{ 1.0f, 1.0f };
        glm::vec4 m_color{ 1.0f, 1.0f, 1.0f, 1.0f };

        std::string m_texturePath;

        bool  m_hasCollider        = false;
        float m_colliderRadius     = 0.35f;
        float m_colliderHalfHeight = 1.0f;

        Tomos::TSpriteShadowMode m_shadow             = Tomos::TSpriteShadowMode::Upright;
        float                    m_sunShadowMinLength = 0.0f;
        float                    m_blobRadius         = 0.0f;
    };
}
