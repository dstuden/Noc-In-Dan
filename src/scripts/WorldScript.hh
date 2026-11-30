#pragma once

#include <cstdint>
#include <memory>
#include <vector>

#include "../worldgen/WorldMap.hh"
#include "Tomos/systems/script/TScript.hh"
#include "Tomos/util/memory/THandle.hh"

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

        void removeSpawn( uint32_t p_id );

        uint64_t              m_seed = 0;
        std::vector<uint32_t> m_removedSpawns;

    private:
        void buildChunk( size_t p_chunk );

        InGameScene*                       m_scene = nullptr;
        std::unique_ptr<WorldMap>          m_map;
        std::vector<std::vector<uint32_t>> m_chunkSpawns;
        std::vector<Tomos::TNodeHandle>    m_chunkNodes;
        Tomos::TNodeHandle                 m_spawnRoot{};
    };
}
