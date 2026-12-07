#pragma once

#include <cstdint>
#include <glm/glm.hpp>

#include "../movement/Locomotion.hh"

namespace NocInDan
{
    struct AttackStats
    {
        float m_damage   = 0.0f;
        float m_range    = 0.5f;
        float m_hitRange = 1.0f;
        float m_windup   = 0.5f;
        float m_recover  = 0.3f;
        float m_period   = 2.5f;
    };

    enum class ActionPhase : uint8_t
    {
        Ready,
        Windup,
        Recover,
        Stagger
    };

    struct Action
    {
        ActionPhase m_phase    = ActionPhase::Ready;
        float       m_left     = 0.0f;
        float       m_cooldown = 0.0f;

        [[nodiscard]] bool busy() const { return m_phase != ActionPhase::Ready; }
        [[nodiscard]] bool attacking() const { return m_phase == ActionPhase::Windup || m_phase == ActionPhase::Recover; }
        [[nodiscard]] bool canAttack() const { return !busy() && m_cooldown <= 0.0f; }

        void attack( const AttackStats& p_stats )
        {
            enter( ActionPhase::Windup, p_stats.m_windup );
            m_cooldown = p_stats.m_period;
        }

        void stagger( float p_time ) { enter( ActionPhase::Stagger, p_time ); }
        void cancel() { m_phase = ActionPhase::Ready; }

        bool tick( float p_dt, const AttackStats& p_stats )
        {
            m_cooldown -= p_dt;
            m_left -= p_dt;
            if ( !busy() || m_left > 0.0f ) return false;
            const bool strike = m_phase == ActionPhase::Windup;
            if ( strike )
                enter( ActionPhase::Recover, p_stats.m_recover );
            else
                cancel();
            return strike;
        }

    private:
        void enter( ActionPhase p_phase, float p_time )
        {
            m_phase = p_phase;
            m_left  = p_time;
        }
    };

    inline float edgeDistance( const glm::vec3& p_a, float p_ra, const glm::vec3& p_b, float p_rb )
    {
        return glm::distance( flat( p_a ), flat( p_b ) ) - p_ra - p_rb;
    }
}  // namespace NocInDan
