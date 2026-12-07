#pragma once

#include "GameCalendar.hh"
#include "Tomos/util/reflect/TReflectAttr.hh"

namespace NocInDan
{
    struct TOMOS_ANN( Tomos::Reflect::DataMeta{ "worldClock", "World Clock" } ) WorldClock
    {
        float  m_timeOfDay   = 0.25f;
        int    m_dayCount    = 1;
        int    m_year        = 1;
        Season m_season      = Season::Autumn;
        int    m_dayInSeason = 0;

        TOMOS_ANN( Tomos::Reflect::Skip{} ) DayPhase m_phase = DayPhase::Day;

        void advance( float p_dt )
        {
            for ( m_timeOfDay += p_dt / GameCalendar::g_kDaySeconds; m_timeOfDay >= 1.0f; m_timeOfDay -= 1.0f )
            {
                ++m_dayCount;
                if ( ++m_dayInSeason < GameCalendar::seasonLength( m_season ) ) continue;
                m_dayInSeason = 0;
                m_season      = GameCalendar::nextSeason( m_season );
                if ( m_season == Season::Autumn ) ++m_year;
            }
        }
    };
}  // namespace NocInDan
