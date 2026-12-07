#pragma once

#include <cstdint>
#include <glm/glm.hpp>
#include <string>
#include <string_view>

#include "../combat/Attack.hh"
#include "../survival/Stat.hh"
#include "Tomos/util/random/TRandom.hh"
#include "TrackedScript.hh"

namespace Tomos
{
    class TRigidBodyComponent;
    class TSpriteRigComponent;
}  // namespace Tomos

namespace NocInDan
{
    struct MobDef;

    enum class MobState : uint8_t
    {
        Idle,
        Wander,
        Flee,
        Chase
    };

    class MobScript : public TrackedScript<MobScript, &InGameScene::m_mobs>
    {
    public:
        MobScript() = default;
        explicit MobScript( std::string_view p_mob ) : m_mob( p_mob ) {}

        void onAttach() override;
        void update( float p_dt ) override;

        void damage( float p_amount );

        [[nodiscard]] bool      dead() const { return m_health.empty(); }
        [[nodiscard]] float     radius() const;
        [[nodiscard]] glm::vec3 top() const;
        [[nodiscard]] std::string_view name() const;

        std::string m_mob;
        Stat<float> m_health;
        MobState    m_state = MobState::Idle;

    private:
        void                think( float p_dt, const glm::vec3& p_pos );
        void                pickNextAction();
        void                die();
        [[nodiscard]] float speed() const;

        const MobDef*  m_def = nullptr;
        glm::vec2      m_wish{ 0.0f };
        float          m_actionTimer = 0.0f;
        float          m_flash       = 0.0f;
        Action         m_action;
        Tomos::TRandom m_rng;
        uint64_t       m_seed = 0;

        Tomos::TRigidBodyComponent* m_body = nullptr;
        Tomos::TSpriteRigComponent* m_rig  = nullptr;
    };
}  // namespace NocInDan
