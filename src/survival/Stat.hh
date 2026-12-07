#pragma once

#include <algorithm>
#include <cmath>
#include <type_traits>

#include "Tomos/util/reflect/TReflectAttr.hh"

namespace NocInDan
{
    template<typename T>
        requires std::is_arithmetic_v<T>
    struct TOMOS_ANN( Tomos::Reflect::DataMeta{ "stat", "Stat" } ) Stat
    {
        T m_minValue     = 0;
        T m_maxValue     = 100;
        T m_currentValue = 100;

        void add( T p_delta ) { m_currentValue = std::clamp<T>( m_currentValue + p_delta, m_minValue, m_maxValue ); }
        void fill( float p_fraction ) { m_currentValue = static_cast<T>( std::lerp( m_minValue, m_maxValue, p_fraction ) ); }

        [[nodiscard]] bool  empty() const { return m_currentValue <= m_minValue; }
        [[nodiscard]] float fraction() const
        {
            const float span = static_cast<float>( m_maxValue - m_minValue );
            return span > 0.0f ? std::clamp( static_cast<float>( m_currentValue - m_minValue ) / span, 0.0f, 1.0f ) : 0.0f;
        }
    };
}  // namespace NocInDan
