#pragma once

#include "Tomos/core/scene/TScene.hh"

namespace NocInDan
{
    class PlayerScript;
    class SunOrbitScript;
    class WorldScript;
    struct Survival;
    struct WorldClock;
    struct WorldMap;

    class InGameScene : public Tomos::TScene
    {
    public:
        InGameScene();

        void onSystemsReady() override;

        [[nodiscard]] const WorldMap*   worldMap() const;
        [[nodiscard]] const Survival*   survival() const;
        [[nodiscard]] const WorldClock* clock() const;

        PlayerScript*   m_player = nullptr;
        SunOrbitScript* m_sun    = nullptr;
        WorldScript*    m_world  = nullptr;

    private:
        void createPlayer();
        void createWorld();
        void createLight();
        void createCampfire();
        void spawnMobs();
    };
}
