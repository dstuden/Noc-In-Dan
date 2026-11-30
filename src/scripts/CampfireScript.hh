#pragma once

#include "Tomos/systems/script/TScript.hh"

namespace Tomos
{
    class TLightComponent;
}  // namespace Tomos

namespace NocInDan
{
    class CampfireScript : public Tomos::TScript
    {
    public:
        void onStart() override;
        void update( float p_dt ) override;

        float m_baseIntensity = 6.0f;
        float m_flickerDepth  = 0.3f;

    private:
        Tomos::TLightComponent* m_light = nullptr;

        float m_time = 0.0f;
    };
}  // namespace NocInDan
