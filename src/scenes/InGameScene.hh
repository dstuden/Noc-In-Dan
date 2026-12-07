#pragma once

#include <cstdint>
#include <glm/glm.hpp>
#include <vector>

#include "Tomos/core/scene/TScene.hh"
#include "Tomos/util/memory/THandle.hh"

namespace NocInDan
{
    class CampfireScript;
    class ChestScript;
    class MobScript;
    class PickupScript;
    class PlayerScript;
    class SunOrbitScript;
    class WorldScript;
    struct Survival;
    struct WorldClock;
    struct WorldMap;

    void setWorldSeed( uint64_t p_seed );

    struct HitMarker
    {
        glm::vec3 m_pos{ 0.0f };
        float     m_amount = 0.0f;
        bool      m_player = false;
        float     m_age    = 0.0f;
    };

    class InGameScene : public Tomos::TScene
    {
    public:
        InGameScene();

        void onSystemsReady() override;

        [[nodiscard]] const WorldMap*   worldMap() const;
        [[nodiscard]] const Survival*   survival() const;
        [[nodiscard]] const WorldClock* clock() const;

        [[nodiscard]] glm::vec3 spawnPoint() const;
        [[nodiscard]] uint64_t  seedAt( const glm::vec3& p_pos ) const;

        [[nodiscard]] PickupScript* nearestPickup( const glm::vec3& p_pos, float p_radius ) const;
        [[nodiscard]] MobScript*    nearestMob( const glm::vec3& p_pos, float p_radius ) const;
        [[nodiscard]] ChestScript*  nearestChest( const glm::vec3& p_pos, float p_radius ) const;
        [[nodiscard]] bool          nearFire( const glm::vec3& p_pos, float p_radius ) const;
        [[nodiscard]] bool          spaceFree( const glm::vec3& p_pos, float p_radius );

        void hit( const glm::vec3& p_pos, float p_amount, bool p_player ) { m_hits.push_back( { p_pos, p_amount, p_player } ); }

        void despawn( Tomos::TSceneNode& p_node );
        void flushDespawns();

        PlayerScript*   m_player = nullptr;
        SunOrbitScript* m_sun    = nullptr;
        WorldScript*    m_world  = nullptr;

        std::vector<PickupScript*>   m_pickups;
        std::vector<MobScript*>      m_mobs;
        std::vector<CampfireScript*> m_fires;
        std::vector<ChestScript*>    m_chests;
        ChestScript*                 m_openChest = nullptr;
        std::vector<HitMarker>       m_hits;

    private:
        void createWorld();

        std::vector<Tomos::TNodeHandle> m_despawns;
    };
}  // namespace NocInDan
