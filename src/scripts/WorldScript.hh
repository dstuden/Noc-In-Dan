#pragma once

#include <cstdint>
#include <memory>

#include "../worldgen/WorldMap.hh"
#include "Tomos/systems/script/TScript.hh"

namespace NocInDan
{
    class InGameScene;

    class WorldScript : public Tomos::TScript
    {
    public:
        WorldScript() = default;
        explicit WorldScript( uint64_t p_seed ) : m_seed( p_seed ) {}

        void onAttach() override;
        void onDetach() override;

        [[nodiscard]] const WorldMap* map() const { return m_map.get(); }

        uint64_t m_seed = 0;

    private:
        InGameScene*              m_scene = nullptr;
        std::unique_ptr<WorldMap> m_map;
    };
}
