#pragma once

#include <cstdint>
#include <glm/glm.hpp>
#include <string>
#include <string_view>

namespace NocInDan
{
    inline constexpr std::string_view g_kItemSheet        = "assets/items/items.png";
    inline constexpr int              g_kItemSheetColumns = 8;

    enum class ItemKind : uint8_t
    {
        Resource,
        Food,
        Tool,
        Weapon,
        Structure
    };

    enum class EquipSlot : uint8_t
    {
        None,
        Hand,
        Body,
        Head
    };

    struct ItemDef
    {
        std::string m_id;
        std::string m_name;
        ItemKind    m_kind     = ItemKind::Resource;
        EquipSlot   m_equip    = EquipSlot::None;
        int         m_icon     = 0;
        int         m_drop     = -1;
        int         m_maxStack = 40;

        float m_hunger = 0.0f;
        float m_health = 0.0f;
        float m_sanity = 0.0f;
        float m_damage = 0.0f;
        float m_light  = 0.0f;

        [[nodiscard]] int dropCell() const { return m_drop >= 0 ? m_drop : m_icon; }
    };

    struct UvRect
    {
        glm::vec2 m_min{ 0.0f };
        glm::vec2 m_max{ 1.0f };
    };

    inline UvRect itemCellUv( int p_cell )
    {
        constexpr float kStep = 1.0f / static_cast<float>( g_kItemSheetColumns );
        const int       col   = p_cell % g_kItemSheetColumns;
        const int       row   = p_cell / g_kItemSheetColumns;
        const glm::vec2 min{ static_cast<float>( col ) * kStep, static_cast<float>( row ) * kStep };
        return { min, min + kStep };
    }
}  // namespace NocInDan
