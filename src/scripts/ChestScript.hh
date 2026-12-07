#pragma once

#include "../survival/Inventory.hh"
#include "TrackedScript.hh"

namespace NocInDan
{
    struct LootDef;

    inline constexpr int g_kChestSlots = 9;

    class ChestScript : public TrackedScript<ChestScript, &InGameScene::m_chests>
    {
    public:
        void onAttach() override;
        void onDetach() override;

        Inventory m_inventory{ g_kChestSlots };
        bool      m_filled = false;

    private:
        void fill( const LootDef& p_loot );
    };
}  // namespace NocInDan
