#include "Inventory.hh"

#include <algorithm>

#include "../data/Catalogs.hh"

namespace NocInDan
{
    namespace
    {
        int maxStack( std::string_view p_item )
        {
            const ItemDef* def = items().find( p_item );
            return def != nullptr ? std::max( 1, def->m_maxStack ) : 1;
        }

        bool fits( const InventorySlot& p_slot, EquipSlot p_equip )
        {
            if ( p_equip == EquipSlot::None || p_slot.isEmpty() ) return true;
            const ItemDef* def = p_slot.def();
            return def != nullptr && def->m_equip == p_equip;
        }
    }  // namespace

    const ItemDef* InventorySlot::def() const { return isEmpty() ? nullptr : items().find( m_item ); }

    bool transfer( InventorySlot& p_from, EquipSlot p_fromEquip, InventorySlot& p_to, EquipSlot p_toEquip )
    {
        if ( &p_from == &p_to || p_from.isEmpty() ) return false;

        if ( !p_to.isEmpty() && p_to.m_item == p_from.m_item )
        {
            const int moved = std::min( p_from.m_amount, maxStack( p_from.m_item ) - p_to.m_amount );
            if ( moved <= 0 ) return false;
            p_to.m_amount += moved;
            p_from.m_amount -= moved;
            if ( p_from.isEmpty() ) p_from = {};
            return true;
        }

        if ( !fits( p_from, p_toEquip ) || !fits( p_to, p_fromEquip ) ) return false;
        std::swap( p_from, p_to );
        return true;
    }

    Inventory::Inventory( int p_capacity ) { resize( p_capacity ); }

    void Inventory::resize( int p_capacity ) { m_slots.resize( static_cast<size_t>( std::max( 0, p_capacity ) ) ); }

    int Inventory::count( std::string_view p_item ) const
    {
        int n = 0;
        for ( const InventorySlot& s : m_slots )
            if ( !s.isEmpty() && s.m_item == p_item ) n += s.m_amount;
        return n;
    }

    int Inventory::add( std::string_view p_item, int p_amount )
    {
        const int stack = maxStack( p_item );
        for ( const bool fillEmpty : { false, true } )
        {
            for ( InventorySlot& s : m_slots )
            {
                if ( p_amount <= 0 ) return 0;
                if ( s.isEmpty() != fillEmpty || ( !fillEmpty && s.m_item != p_item ) ) continue;
                if ( fillEmpty ) s = { std::string( p_item ), 0 };

                const int moved = std::clamp( stack - s.m_amount, 0, p_amount );
                s.m_amount += moved;
                p_amount -= moved;
            }
        }
        return std::max( 0, p_amount );
    }

    int Inventory::remove( std::string_view p_item, int p_amount )
    {
        int removed = 0;
        for ( InventorySlot& s : m_slots )
        {
            if ( removed >= p_amount ) break;
            if ( s.isEmpty() || s.m_item != p_item ) continue;

            const int taken = std::min( s.m_amount, p_amount - removed );
            s.m_amount -= taken;
            removed += taken;
            if ( s.isEmpty() ) s = {};
        }
        return removed;
    }

    void Inventory::store( InventorySlot& p_slot )
    {
        if ( p_slot.isEmpty() ) return;
        p_slot.m_amount = add( p_slot.m_item, p_slot.m_amount );
        if ( p_slot.isEmpty() ) p_slot = {};
    }
}  // namespace NocInDan
