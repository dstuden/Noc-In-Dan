#include "MobScript.hh"

#include <algorithm>
#include <cmath>
#include <glm/gtc/constants.hpp>

#include "../data/Catalogs.hh"
#include "../entities/Entities.hh"
#include "../movement/Locomotion.hh"
#include "../worldgen/Noise.hh"
#include "PlayerScript.hh"
#include "Tomos/core/scene/TSceneNode.hh"
#include "Tomos/systems/physics/TRigidBodyComponent.hh"
#include "Tomos/systems/spriterig/TSpriteRigComponent.hh"
#include "Tomos/util/random/TRandom.hh"

namespace NocInDan
{
    namespace
    {
        constexpr float    g_kStagger      = 0.3f;
        constexpr float    g_kFlashTime    = 0.15f;
        constexpr float    g_kFleeTime     = 4.0f;
        constexpr float    g_kLeash        = 1.6f;
        constexpr float    g_kTopPerRadius = 2.4f;
        constexpr uint64_t g_kDropStream   = 1;
    }  // namespace

    void MobScript::onAttach()
    {
        TrackedScript::onAttach();
        m_def  = mobs().find( m_mob );
        m_body = node().findComponent<Tomos::TRigidBodyComponent>();
        m_rig  = node().findComponent<Tomos::TSpriteRigComponent>();
        m_seed = m_scene != nullptr ? m_scene->seedAt( node().worldPosition() ) : 0;
        m_rng.setSeed( m_seed );
        m_actionTimer = m_rng.nextFloat( 0.0f, 1.5f );
    }

    float MobScript::radius() const { return m_def != nullptr ? m_def->m_radius : 0.5f; }

    std::string_view MobScript::name() const { return m_def != nullptr ? std::string_view( m_def->m_name ) : std::string_view( m_mob ); }

    glm::vec3 MobScript::top() const { return node().worldPosition() + glm::vec3( 0.0f, radius() * g_kTopPerRadius, 0.0f ); }

    void MobScript::pickNextAction()
    {
        m_actionTimer = m_rng.nextFloat( 1.5f, 4.0f );
        if ( m_rng.nextBool( 0.4f ) )
        {
            m_state = MobState::Idle;
            m_wish  = glm::vec2( 0.0f );
            return;
        }
        const float a = m_rng.nextFloat( 0.0f, glm::two_pi<float>() );
        m_state       = MobState::Wander;
        m_wish        = glm::vec2( std::cos( a ), std::sin( a ) );
    }

    void MobScript::think( float p_dt, const glm::vec3& p_pos )
    {
        m_actionTimer -= p_dt;
        PlayerScript* player = m_scene != nullptr ? m_scene->m_player : nullptr;
        const bool    calm   = m_state == MobState::Idle || m_state == MobState::Wander;
        if ( player == nullptr || player->m_survival.dead() )
        {
            m_action.cancel();
            if ( !calm || m_actionTimer <= 0.0f ) pickNextAction();
            return;
        }

        const AttackStats& atk    = m_def->m_attack;
        const glm::vec3    target = player->node().worldPosition();
        const glm::vec2    to     = flat( target - p_pos );
        const float        dist   = glm::length( to );
        const glm::vec2    dir    = dist > 1e-4f ? to / dist : glm::vec2( 0.0f );
        const float        gap    = dist - radius() - g_kPlayerRadius;

        if ( m_action.tick( p_dt, atk ) && gap <= atk.m_hitRange ) player->hurt( atk.m_damage );
        if ( m_action.busy() )
        {
            m_wish = glm::vec2( 0.0f );
            return;
        }

        if ( calm && m_def->m_temper == MobTemper::Hostile && dist < m_def->m_sightRange ) m_state = MobState::Chase;

        switch ( m_state )
        {
            case MobState::Idle:
            case MobState::Wander:
                if ( m_actionTimer <= 0.0f ) pickNextAction();
                break;
            case MobState::Flee:
                m_wish = -dir;
                if ( m_actionTimer <= 0.0f ) pickNextAction();
                break;
            case MobState::Chase:
                if ( dist > m_def->m_sightRange * g_kLeash )
                {
                    pickNextAction();
                    break;
                }
                m_wish = gap > atk.m_range ? dir : glm::vec2( 0.0f );
                if ( gap > atk.m_range || !m_action.canAttack() ) break;

                m_action.attack( atk );
                if ( m_rig != nullptr )
                {
                    m_rig->m_heading = dir;
                    m_rig->play( "attack", true );
                }
                break;
        }
    }

    float MobScript::speed() const
    {
        const bool running = m_state == MobState::Flee || m_state == MobState::Chase;
        return running ? m_def->m_runSpeed : m_def->m_walkSpeed;
    }

    void MobScript::update( float p_dt )
    {
        if ( m_body == nullptr || m_def == nullptr ) return;

        m_flash -= p_dt;

        const glm::vec3 pos = node().worldPosition();
        think( p_dt, pos );
        walk( *m_body, pos, m_scene != nullptr ? m_scene->worldMap() : nullptr, m_wish, speed() );

        if ( m_rig == nullptr ) return;
        m_rig->m_tint = m_flash > 0.0f ? g_kHurtTint : glm::vec4( 1.0f );
        if ( !m_action.attacking() ) m_rig->play( glm::dot( m_wish, m_wish ) > 0.0f ? "walk" : "idle" );
    }

    void MobScript::damage( float p_amount )
    {
        if ( dead() ) return;

        m_health.add( -p_amount );
        m_flash = g_kFlashTime;
        if ( m_action.m_phase != ActionPhase::Windup ) m_action.stagger( g_kStagger );
        if ( m_scene != nullptr ) m_scene->hit( top(), p_amount, false );
        if ( dead() )
        {
            die();
            return;
        }
        if ( m_def == nullptr ) return;

        const bool passive = m_def->m_temper == MobTemper::Passive;
        m_state            = passive ? MobState::Flee : MobState::Chase;
        if ( passive ) m_actionTimer = g_kFleeTime;
    }

    void MobScript::die()
    {
        if ( m_scene == nullptr ) return;

        if ( m_def != nullptr && node().getParent() != nullptr )
        {
            Tomos::TRandom  rng( Noise::mixSeed( m_seed, g_kDropStream ) );
            const glm::vec3 pos = node().worldPosition();
            for ( const ItemDrop& drop : m_def->m_drops )
            {
                if ( !rng.nextBool( drop.m_chance ) ) continue;
                const int amount = drop.roll( rng );
                if ( amount <= 0 ) continue;
                const glm::vec3 at{ pos.x + rng.nextFloat( -0.5f, 0.5f ), 0.0f, pos.z + rng.nextFloat( -0.5f, 0.5f ) };
                spawnPickup( *m_scene, *node().getParent(), at, drop.m_item, amount );
            }
        }
        m_scene->despawn( node() );
    }
}  // namespace NocInDan
