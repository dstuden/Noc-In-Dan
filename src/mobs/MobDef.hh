#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "../combat/Attack.hh"
#include "../survival/Loot.hh"

namespace NocInDan
{
    enum class MobTemper : uint8_t
    {
        Passive,
        Neutral,
        Hostile
    };

    struct MobDef
    {
        std::string m_id;
        std::string m_name;
        std::string m_rig;

        float     m_radius     = 0.4f;
        float     m_walkSpeed  = 2.0f;
        float     m_runSpeed   = 4.0f;
        float     m_health     = 50.0f;
        float     m_sightRange = 6.0f;
        MobTemper m_temper     = MobTemper::Passive;

        AttackStats m_attack;

        std::vector<ItemDrop> m_drops;
    };
}  // namespace NocInDan
