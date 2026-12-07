#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "Item.hh"
#include "Tomos/util/reflect/TReflectAttr.hh"

namespace NocInDan
{
    struct InventorySlot
    {
        std::string m_item;
        int         m_amount{};

        [[nodiscard]] bool           isEmpty() const { return m_amount <= 0; }
        [[nodiscard]] const ItemDef* def() const;
    };

    bool transfer( InventorySlot& p_from, EquipSlot p_fromEquip, InventorySlot& p_to, EquipSlot p_toEquip );

    class TOMOS_ANN( Tomos::Reflect::DataMeta{ "inventory", "Inventory" } ) Inventory
    {
    public:
        Inventory() = default;
        explicit Inventory( int p_capacity );

        [[nodiscard]] int size() const { return static_cast<int>( m_slots.size() ); }

        [[nodiscard]] auto& slot( this auto& p_self, int p_index ) { return p_self.m_slots[ static_cast<size_t>( p_index ) ]; }

        void resize( int p_capacity );

        [[nodiscard]] int count( std::string_view p_item ) const;
        int               add( std::string_view p_item, int p_amount );
        int               remove( std::string_view p_item, int p_amount );
        void              store( InventorySlot& p_slot );

        std::vector<InventorySlot> m_slots;
    };
}  // namespace NocInDan
