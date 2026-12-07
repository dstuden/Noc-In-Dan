#include "ChestScript.hh"

#include <algorithm>
#include <inplace_vector>
#include <numeric>

#include "../data/Catalogs.hh"
#include "Tomos/core/scene/TSceneNode.hh"
#include "Tomos/util/random/TRandom.hh"

namespace NocInDan
{
    void ChestScript::onAttach()
    {
        TrackedScript::onAttach();
        if ( m_filled ) return;
        m_filled = true;
        if ( const LootDef* table = loot().find( node().m_name ) ) fill( *table );
    }

    void ChestScript::onDetach()
    {
        TrackedScript::onDetach();
        if ( m_scene != nullptr && m_scene->m_openChest == this ) m_scene->m_openChest = nullptr;
    }

    void ChestScript::fill( const LootDef& p_loot )
    {
        Tomos::TRandom rng( m_scene != nullptr ? m_scene->seedAt( node().worldPosition() ) : 0 );
        const float    total = std::accumulate( p_loot.m_entries.begin(), p_loot.m_entries.end(), 0.0f,
                                                []( float p_sum, const ItemDrop& p_e ) { return p_sum + std::max( p_e.m_weight, 0.0f ); } );
        if ( total <= 0.0f ) return;

        std::inplace_vector<int, g_kChestSlots> free;
        for ( int i = 0; i < std::min( m_inventory.size(), g_kChestSlots ); ++i ) free.push_back( i );

        for ( int roll = rng.nextInt( p_loot.m_minRolls, std::max( p_loot.m_minRolls, p_loot.m_maxRolls ) ); roll > 0 && !free.empty(); --roll )
        {
            float pick = rng.nextFloat( 0.0f, total );
            auto  it   = std::ranges::find_if( p_loot.m_entries, [ & ]( const ItemDrop& p_e ) { return ( pick -= std::max( p_e.m_weight, 0.0f ) ) < 0.0f; } );
            if ( it == p_loot.m_entries.end() ) it = std::prev( p_loot.m_entries.end() );

            const ItemDef* def    = items().find( it->m_item );
            const int      amount = std::min( it->roll( rng ), def != nullptr ? def->m_maxStack : 1 );
            if ( amount <= 0 ) continue;

            const auto slot           = free.begin() + rng.nextInt( 0, static_cast<int>( free.size() ) - 1 );
            m_inventory.slot( *slot ) = { it->m_item, amount };
            free.erase( slot );
        }
    }
}  // namespace NocInDan
