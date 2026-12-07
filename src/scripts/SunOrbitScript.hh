#pragma once

#include "../time/GameCalendar.hh"
#include "../time/WorldClock.hh"
#include "TrackedScript.hh"

namespace Tomos
{
    class TLightComponent;
    class TColorGradeComponent;
}  // namespace Tomos

namespace NocInDan
{
    class SunOrbitScript : public TrackedScript<SunOrbitScript, &InGameScene::m_sun>
    {
    public:
        void onStart() override;
        void update( float p_dt ) override;

        WorldClock m_clock{};

    private:
        Tomos::TLightComponent*      m_light   = nullptr;
        Tomos::TLightComponent*      m_ambient = nullptr;
        Tomos::TColorGradeComponent* m_grade   = nullptr;
    };
}  // namespace NocInDan
