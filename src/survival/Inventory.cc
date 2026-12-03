#include "Inventory.hh"

namespace NocInDan
{
    Inventory::Inventory( int p_capacity ) : m_slots( static_cast<size_t>( p_capacity > 0 ? p_capacity : 0 ) ) {}

    const InventorySlot& Inventory::slot( int p_index ) const { return m_slots[ static_cast<size_t>( p_index ) ]; }

    InventorySlot& Inventory::slot( int p_index ) { return m_slots[ static_cast<size_t>( p_index ) ]; }

    void Inventory::ensureCapacity( int p_capacity )
    {
        if ( p_capacity > size() ) m_slots.resize( static_cast<size_t>( p_capacity ) );
    }

    int Inventory::findFirstEmpty() const
    {
        for ( int i = 0; i < size(); ++i )
        {
            if ( m_slots[ static_cast<size_t>( i ) ].isEmpty() ) return i;
        }
        return -1;
    }

    int Inventory::add( size_t p_itemId, int p_amount )
    {
        if ( p_amount <= 0 ) return 0;

        for ( InventorySlot& s : m_slots )
        {
            if ( !s.isEmpty() && s.m_itemId == p_itemId )
            {
                s.m_amount += p_amount;
                return 0;
            }
        }

        const int empty = findFirstEmpty();
        if ( empty < 0 ) return p_amount;

        m_slots[ static_cast<size_t>( empty ) ] = InventorySlot{ p_itemId, p_amount };
        return 0;
    }
}
