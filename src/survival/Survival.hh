#pragma once

#include <optional>

#include "Inventory.hh"
#include "Item.hh"
#include "Stat.hh"
#include "Tomos/util/reflect/TReflectAttr.hh"

namespace NocInDan
{
    inline constexpr int g_kInventorySlots = 15;

    struct RecipeDef;
    enum class DayPhase : uint8_t;

    struct TOMOS_ANN( Tomos::Reflect::DataMeta{ "equipment", "Equipment" } ) Equipment
    {
        InventorySlot m_hand;
        InventorySlot m_body;
        InventorySlot m_head;

        [[nodiscard]] auto* slot( this auto& p_self, EquipSlot p_slot )
        {
            switch ( p_slot )
            {
                case EquipSlot::Hand:
                    return &p_self.m_hand;
                case EquipSlot::Body:
                    return &p_self.m_body;
                case EquipSlot::Head:
                    return &p_self.m_head;
                case EquipSlot::None:
                    break;
            }
            return static_cast<decltype( &p_self.m_hand )>( nullptr );
        }
    };

    struct TOMOS_ANN( Tomos::Reflect::DataMeta{ "survival", "Survival" } ) Survival
    {
        Survival() : m_inventory( g_kInventorySlots ) {}

        Stat<float> m_health{ .m_minValue = 0.0f, .m_maxValue = 100.0f, .m_currentValue = 100.0f };
        Stat<float> m_hunger{ .m_minValue = 0.0f, .m_maxValue = 100.0f, .m_currentValue = 80.0f };
        Stat<float> m_sanity{ .m_minValue = 0.0f, .m_maxValue = 100.0f, .m_currentValue = 90.0f };

        Inventory m_inventory;
        Equipment m_equipment;

        void               tick( float p_dt, DayPhase p_phase, bool p_warm );
        void               revive();
        [[nodiscard]] bool dead() const { return m_health.empty(); }

        void use( int p_index );
        void unequip( EquipSlot p_slot );

        [[nodiscard]] bool canCraft( const RecipeDef& p_recipe ) const;
        std::optional<int> craft( const RecipeDef& p_recipe );
    };
}  // namespace NocInDan
