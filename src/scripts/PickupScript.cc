#include "PickupScript.hh"

#include "../survival/Inventory.hh"

namespace NocInDan
{
    bool PickupScript::collect( Inventory& p_into )
    {
        const int left = p_into.add( m_item, m_amount );
        if ( left == m_amount ) return false;

        m_amount = left;
        if ( m_amount <= 0 && m_scene != nullptr ) m_scene->despawn( node() );
        return true;
    }
}  // namespace NocInDan
