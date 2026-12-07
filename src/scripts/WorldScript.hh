#pragma once

#include <cstdint>
#include <memory>

#include "../worldgen/WorldMap.hh"
#include "TrackedScript.hh"

namespace NocInDan
{
    class WorldScript : public TrackedScript<WorldScript, &InGameScene::m_world>
    {
    public:
        WorldScript() = default;
        explicit WorldScript( uint64_t p_seed ) : m_seed( p_seed ) {}

        void onAttach() override;

        [[nodiscard]] const WorldMap* map() const { return m_map.get(); }

        uint64_t m_seed = 0;

    private:
        std::unique_ptr<WorldMap> m_map;
    };
}  // namespace NocInDan
