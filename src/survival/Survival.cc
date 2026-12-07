#include "Survival.hh"

#include <algorithm>
#include <array>

#include "../data/Catalogs.hh"
#include "../time/GameCalendar.hh"

namespace NocInDan
{
    namespace
    {
        constexpr float g_kHungerDrain  = 100.0f / ( 3.0f * GameCalendar::g_kDaySeconds );
        constexpr float g_kStarveDamage = 1.5f;
        constexpr float g_kFedRegen     = 0.2f;
        constexpr float g_kFedFraction  = 0.75f;
        constexpr float g_kWarmSanity   = 0.5f;

        constexpr std::array g_kSanityDrain{ 0.05f, 0.15f, 0.4f };
    }  // namespace

    void Survival::tick( float p_dt, DayPhase p_phase, bool p_warm )
    {
        if ( dead() ) return;

        m_hunger.add( -g_kHungerDrain * p_dt );
        m_sanity.add( ( p_warm ? g_kWarmSanity : -g_kSanityDrain[ static_cast<size_t>( p_phase ) ] ) * p_dt );

        if ( m_hunger.empty() )
            m_health.add( -g_kStarveDamage * p_dt );
        else if ( m_hunger.fraction() >= g_kFedFraction )
            m_health.add( g_kFedRegen * p_dt );
    }

    void Survival::revive()
    {
        m_health.fill( 1.0f );
        m_hunger.fill( 0.5f );
        m_sanity.fill( 0.5f );
    }

    void Survival::use( int p_index )
    {
        InventorySlot& from = m_inventory.slot( p_index );
        const ItemDef* def  = from.def();
        if ( def == nullptr ) return;

        if ( InventorySlot* to = m_equipment.slot( def->m_equip ) )
        {
            std::swap( from, *to );
            return;
        }

        if ( def->m_kind != ItemKind::Food ) return;
        m_hunger.add( def->m_hunger );
        m_health.add( def->m_health );
        m_sanity.add( def->m_sanity );
        if ( --from.m_amount <= 0 ) from = {};
    }

    void Survival::unequip( EquipSlot p_slot )
    {
        if ( InventorySlot* slot = m_equipment.slot( p_slot ) ) m_inventory.store( *slot );
    }

    bool Survival::canCraft( const RecipeDef& p_recipe ) const
    {
        return std::ranges::all_of( p_recipe.m_ingredients, [ & ]( const Ingredient& p_in ) { return m_inventory.count( p_in.m_item ) >= p_in.m_amount; } );
    }

    std::optional<int> Survival::craft( const RecipeDef& p_recipe )
    {
        if ( !canCraft( p_recipe ) ) return std::nullopt;
        for ( const Ingredient& in : p_recipe.m_ingredients ) m_inventory.remove( in.m_item, in.m_amount );
        return m_inventory.add( p_recipe.m_id, p_recipe.m_amount );
    }
}  // namespace NocInDan
