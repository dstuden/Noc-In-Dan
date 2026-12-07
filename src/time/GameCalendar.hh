#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>
#include <string_view>

#include "Tomos/gpu/TColorGrade.hh"
#include "Tomos/util/reflect/TReflectEnum.hh"

namespace NocInDan
{
    enum class Season : uint8_t
    {
        Autumn = 0,
        Winter = 1,
        Spring = 2,
        Summer = 3,
    };

    enum class DayPhase : uint8_t
    {
        Day   = 0,
        Dusk  = 1,
        Night = 2,
    };

    struct ClockSegs
    {
        int m_day   = 10;
        int m_dusk  = 4;
        int m_night = 2;
    };

    struct SunLook
    {
        glm::vec3          m_direction{ 0.0f, -1.0f, 0.0f };
        glm::vec3          m_color{ 1.0f };
        float              m_intensity  = 1.0f;
        bool               m_castShadow = true;
        DayPhase           m_phase      = DayPhase::Day;
        glm::vec3          m_ambient{ 0.0f };
        Tomos::TColorGrade m_grade{};
    };

    struct GameCalendar
    {
        static constexpr int   g_kSegsPerDay  = 16;
        static constexpr float g_kSegSeconds  = 16.0f;
        static constexpr float g_kDaySeconds  = static_cast<float>( g_kSegsPerDay ) * g_kSegSeconds;
        static constexpr float g_kSunDistance = 140.0f;
        static constexpr int   g_kSeasonCount = 4;

        static constexpr std::array g_kSeasonLengths{ 20, 15, 20, 15 };

        static constexpr std::array g_kSeasonSegs{
                ClockSegs{ 10, 4, 2 },
                ClockSegs{ 6, 4, 6 },
                ClockSegs{ 10, 4, 2 },
                ClockSegs{ 12, 3, 1 },
        };

        [[nodiscard]] static constexpr size_t index( Season p_season ) { return static_cast<size_t>( p_season ); }

        [[nodiscard]] static constexpr int seasonLength( Season p_season ) { return g_kSeasonLengths[ index( p_season ) ]; }

        [[nodiscard]] static constexpr ClockSegs segsFor( Season p_season ) { return g_kSeasonSegs[ index( p_season ) ]; }

        [[nodiscard]] static constexpr std::string_view seasonName( Season p_season ) { return Tomos::Reflect::enumNameOr( p_season, "Autumn" ); }

        [[nodiscard]] static constexpr std::string_view phaseName( DayPhase p_phase ) { return Tomos::Reflect::enumNameOr( p_phase, "Day" ); }

        [[nodiscard]] static Season nextSeason( Season p_season ) { return static_cast<Season>( ( static_cast<int>( p_season ) + 1 ) % g_kSeasonCount ); }

        struct SeasonSun
        {
            float     m_maxElevation;
            float     m_noonDeclination;
            glm::vec3 m_dayColor;
            glm::vec3 m_duskColor;
            float     m_dayIntensity;
            float     m_duskIntensity;
        };

        static constexpr std::array<SeasonSun, g_kSeasonCount> g_kSeasonSun{ {
                { glm::radians( 58.0f ), glm::radians( -14.0f ), { 1.00f, 0.94f, 0.80f }, { 1.00f, 0.52f, 0.26f }, 0.65f, 0.45f },
                { glm::radians( 42.0f ), glm::radians( -32.0f ), { 0.88f, 0.93f, 1.00f }, { 0.90f, 0.58f, 0.42f }, 0.60f, 0.38f },
                { glm::radians( 62.0f ), glm::radians( 16.0f ), { 0.98f, 1.00f, 0.90f }, { 1.00f, 0.60f, 0.40f }, 0.64f, 0.44f },
                { glm::radians( 78.0f ), glm::radians( 38.0f ), { 1.00f, 0.96f, 0.82f }, { 1.00f, 0.48f, 0.22f }, 0.66f, 0.46f },
        } };

        struct PhaseAt
        {
            DayPhase m_phase;
            float    m_t;
        };

        [[nodiscard]] static PhaseAt phaseAt( float p_timeOfDay, ClockSegs p_segs )
        {
            const float tod     = std::clamp( p_timeOfDay, 0.0f, 0.999999f );
            const float dayEnd  = static_cast<float>( p_segs.m_day ) / static_cast<float>( g_kSegsPerDay );
            const float duskEnd = static_cast<float>( p_segs.m_day + p_segs.m_dusk ) / static_cast<float>( g_kSegsPerDay );

            if ( tod < dayEnd ) return { DayPhase::Day, dayEnd > 1e-6f ? tod / dayEnd : 0.0f };
            if ( tod < duskEnd ) return { DayPhase::Dusk, duskEnd > dayEnd ? ( tod - dayEnd ) / ( duskEnd - dayEnd ) : 0.0f };
            return { DayPhase::Night, duskEnd < 1.0f ? ( tod - duskEnd ) / ( 1.0f - duskEnd ) : 0.0f };
        }

        [[nodiscard]] static SunLook evaluateSun( Season p_season, float p_timeOfDay )
        {
            const ClockSegs segs         = segsFor( p_season );
            const auto [ phase, phaseT ] = phaseAt( p_timeOfDay, segs );
            const SeasonSun& sun         = g_kSeasonSun[ index( p_season ) ];

            const float litEnd = static_cast<float>( segs.m_day + segs.m_dusk ) / static_cast<float>( g_kSegsPerDay );
            const float litT   = ( litEnd > 1e-6f ) ? std::clamp( p_timeOfDay / litEnd, 0.0f, 1.0f ) : 1.0f;
            const float theta  = litT * glm::pi<float>();
            const float rise   = std::sin( theta );

            const float noonY = std::tan( sun.m_maxElevation );
            const float noonZ = std::tan( sun.m_noonDeclination );

            const glm::vec3 sunArc( -std::cos( theta ), rise * noonY, rise * noonZ );

            const float     dip = std::sin( phaseT * glm::pi<float>() );
            const glm::vec3 nightArc( 1.0f - 2.0f * phaseT, -0.20f * dip, -0.25f * noonZ * dip );

            const float     horizonI    = sun.m_duskIntensity * 0.30f;
            constexpr float kNightFloor = 0.02f;

            const glm::vec3 horizonColor = glm::mix( sun.m_duskColor, sun.m_dayColor, 0.25f );
            const glm::vec3 nightColor   = sun.m_duskColor * 0.55f;

            SunLook look;
            look.m_phase      = phase;
            look.m_castShadow = true;

            if ( phase == DayPhase::Night )
            {
                look.m_direction = glm::normalize( -nightArc );
                look.m_color     = glm::mix( horizonColor, nightColor, dip );
                look.m_intensity = glm::mix( horizonI, kNightFloor, dip );
            }
            else
            {
                look.m_direction = glm::normalize( -sunArc );
                look.m_color     = glm::mix( horizonColor, sun.m_dayColor, rise );
                look.m_intensity = glm::mix( horizonI, sun.m_dayIntensity, rise );
            }

            float darkness = 0.0f;
            if ( phase == DayPhase::Dusk )
            {
                darkness = phaseT;
            }
            else if ( phase == DayPhase::Night )
            {
                darkness = 1.0f;
            }
            else
            {
                constexpr float kDawnFadeSeconds = 20.0f;
                const float dawnFrac = std::clamp( kDawnFadeSeconds / ( g_kDaySeconds * ( static_cast<float>( segs.m_day ) / g_kSegsPerDay ) ), 0.01f, 0.5f );
                darkness             = 1.0f - glm::smoothstep( 0.0f, dawnFrac, phaseT );
            }

            applyMood( look, p_season, darkness );
            return look;
        }

    private:
        struct Mood
        {
            glm::vec3          m_ambient;
            Tomos::TColorGrade m_grade;
        };

        static constexpr Mood g_kDayMood{ { 0.33f, 0.32f, 0.30f },
                                          { 1.0f, 1.0f, 0.92f, { 0.01f, 0.008f, 0.0f }, { 1.0f, 1.0f, 1.0f }, { 1.0f, 0.98f, 0.93f }, 0.35f } };
        static constexpr Mood g_kDuskMood{ { 0.15f, 0.11f, 0.10f },
                                           { 1.0f, 1.05f, 0.8f, { 0.03f, 0.0f, 0.03f }, { 1.0f, 0.97f, 0.95f }, { 1.06f, 0.9f, 0.78f }, 0.55f } };
        static constexpr Mood g_kNightMood{ { 0.012f, 0.016f, 0.035f },
                                            { 1.0f, 1.05f, 0.85f, { 0.0f, 0.0f, 0.01f }, { 1.0f, 1.0f, 1.0f }, { 0.97f, 0.96f, 1.0f }, 0.8f } };

        static constexpr std::array<glm::vec3, g_kSeasonCount> g_kSeasonTint{ {
                { 1.02f, 0.99f, 0.94f },
                { 0.92f, 0.97f, 1.06f },
                { 0.97f, 1.03f, 0.95f },
                { 1.05f, 1.00f, 0.92f },
        } };
        static constexpr std::array                            g_kSeasonSaturation{ 1.0f, 0.85f, 1.0f, 1.05f };

        static void applyMood( SunLook& p_look, Season p_season, float p_darkness )
        {
            const float d = std::clamp( p_darkness, 0.0f, 1.0f );
            const float t = glm::smoothstep( 0.0f, 1.0f, d );

            const Mood* from;
            const Mood* to;
            float       w;
            if ( t < 0.5f )
            {
                from = &g_kDayMood;
                to   = &g_kDuskMood;
                w    = t * 2.0f;
            }
            else
            {
                from = &g_kDuskMood;
                to   = &g_kNightMood;
                w    = ( t - 0.5f ) * 2.0f;
            }

            const size_t    s    = index( p_season );
            const glm::vec3 tint = g_kSeasonTint[ s ];
            p_look.m_ambient     = glm::mix( from->m_ambient, to->m_ambient, w ) * tint;
            p_look.m_grade       = Tomos::TColorGrade::mix( from->m_grade, to->m_grade, w );
            p_look.m_grade.m_gain *= tint;
            p_look.m_grade.m_saturation *= g_kSeasonSaturation[ s ];
        }
    };
}  // namespace NocInDan
