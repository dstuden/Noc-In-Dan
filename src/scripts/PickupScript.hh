#pragma once

#include <string>
#include <string_view>

#include "TrackedScript.hh"

namespace NocInDan
{
    class Inventory;

    class PickupScript : public TrackedScript<PickupScript, &InGameScene::m_pickups>
    {
    public:
        PickupScript() = default;
        PickupScript( std::string_view p_item, int p_amount ) : m_item( p_item ), m_amount( p_amount ) {}

        bool collect( Inventory& p_into );

        std::string m_item;
        int         m_amount = 1;
    };
}  // namespace NocInDan
