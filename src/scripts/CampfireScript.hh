#pragma once

#include <cmath>

#include "TrackedScript.hh"

namespace Tomos
{
    class TLightComponent;
}  // namespace Tomos

namespace NocInDan
{
    inline float fireFlicker( float p_t )
    {
        return 0.55f * std::sin( p_t * 7.3f ) + 0.30f * std::sin( p_t * 13.1f + 1.7f ) + 0.15f * std::sin( p_t * 23.7f + 0.4f );
    }

    class CampfireScript : public TrackedScript<CampfireScript, &InGameScene::m_fires>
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
