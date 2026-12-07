#pragma once

#include <glm/glm.hpp>
#include <nlohmann/json.hpp>
#include <string>
#include <vector>

#include "Tomos/systems/sprite/TSpriteComponent.hh"

namespace NocInDan
{
    struct PrefabDef
    {
        std::string m_id;

        glm::vec2 m_size{ 1.0f, 1.0f };
        glm::vec4 m_color{ 1.0f, 1.0f, 1.0f, 1.0f };
        glm::vec2 m_uvMin{ 0.0f, 0.0f };
        glm::vec2 m_uvMax{ 1.0f, 1.0f };

        Tomos::TSpriteFlipbook m_flipbook{};
        bool                   m_lit = true;

        std::string m_texturePath;
        std::string m_script;

        std::string m_item;
        int         m_amount = 1;

        bool  m_hasCollider        = false;
        float m_colliderRadius     = 0.35f;
        float m_colliderHalfHeight = 1.0f;

        std::vector<nlohmann::json> m_children;

        [[nodiscard]] bool decorative() const { return !m_hasCollider && m_script.empty() && m_children.empty(); }
    };
}  // namespace NocInDan
