#pragma once

#include <algorithm>
#include <string>
#include <vector>

#include "Tomos/util/random/TRandom.hh"

namespace NocInDan
{
    struct ItemDrop
    {
        std::string m_item;
        int         m_min    = 1;
        int         m_max    = 1;
        float       m_chance = 1.0f;
        float       m_weight = 1.0f;

        [[nodiscard]] int roll( Tomos::TRandom& p_rng ) const { return p_rng.nextInt( m_min, std::max( m_min, m_max ) ); }
    };

    struct LootDef
    {
        std::string           m_id;
        int                   m_minRolls = 1;
        int                   m_maxRolls = 3;
        std::vector<ItemDrop> m_entries;
    };
}  // namespace NocInDan
