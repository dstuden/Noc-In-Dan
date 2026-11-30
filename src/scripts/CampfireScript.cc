#include "CampfireScript.hh"

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "Tomos/core/scene/TSceneNode.hh"
#include "Tomos/systems/light/TLightComponent.hh"

namespace NocInDan
{
    void CampfireScript::onStart()
    {
        m_light = node().findComponent<Tomos::TLightComponent>();
        for ( Tomos::TSceneNode* child : node().getChildren() )
        {
            if ( m_light != nullptr ) break;
            m_light = child->findComponent<Tomos::TLightComponent>();
        }
        if ( m_light != nullptr ) m_baseIntensity = m_light->m_intensity;

        m_time = static_cast<float>( reinterpret_cast<uintptr_t>( &node() ) % 97u ) * 0.173f;
    }

    void CampfireScript::update( float p_dt )
    {
        m_time += p_dt;
        if ( m_light == nullptr ) return;

        const float t        = m_time;
        const float noise    = 0.55f * std::sin( t * 7.3f ) + 0.30f * std::sin( t * 13.1f + 1.7f ) + 0.15f * std::sin( t * 23.7f + 0.4f );
        m_light->m_intensity = m_baseIntensity * std::max( 0.0f, 1.0f + m_flickerDepth * noise );
    }
}  // namespace NocInDan
