#include "CampfireScript.hh"

#include <algorithm>

#include "Tomos/core/scene/TSceneNode.hh"
#include "Tomos/systems/light/TLightComponent.hh"
#include "Tomos/util/random/TRandom.hh"

namespace NocInDan
{
    void CampfireScript::onStart()
    {
        for ( Tomos::TSceneNode* child : node().getChildren() )
            if ( ( m_light = child->findComponent<Tomos::TLightComponent>() ) != nullptr ) break;
        if ( m_light != nullptr ) m_baseIntensity = m_light->m_intensity;
        m_time = Tomos::TRandom::global().nextFloat( 0.0f, 16.0f );
    }

    void CampfireScript::update( float p_dt )
    {
        m_time += p_dt;
        if ( m_light == nullptr ) return;

        m_light->m_intensity = m_baseIntensity * std::max( 0.0f, 1.0f + m_flickerDepth * fireFlicker( m_time ) );
    }
}  // namespace NocInDan
