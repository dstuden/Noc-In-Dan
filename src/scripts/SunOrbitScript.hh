#pragma once

#include "../utils/GameCalendar.hh"
#include "../utils/WorldClock.hh"
#include "Tomos/systems/script/TScript.hh"

namespace Tomos
{
    class TLightComponent;
    class TColorGradeComponent;
}

namespace NocInDan
{
    class InGameScene;

    class SunOrbitScript : public Tomos::TScript
    {
    public:
        void onAttach() override;
        void onStart() override;
        void onDetach() override;
        void update( float p_dt ) override;

        WorldClock m_clock{};

    private:
        InGameScene*                 m_scene   = nullptr;
        Tomos::TLightComponent*      m_light   = nullptr;
        Tomos::TLightComponent*      m_ambient = nullptr;
        Tomos::TColorGradeComponent* m_grade   = nullptr;
    };
}
