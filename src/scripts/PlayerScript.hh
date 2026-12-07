#pragma once

#include <array>
#include <glm/glm.hpp>
#include <optional>
#include <string>

#include "../combat/Attack.hh"
#include "../survival/Survival.hh"
#include "Tomos/core/input/TActionMap.hh"
#include "Tomos/util/memory/THandle.hh"
#include "TrackedScript.hh"

namespace Tomos
{
    class TRigidBodyComponent;
    class TLightComponent;
    class TSpriteRigComponent;
    class TVkImage;
}  // namespace Tomos
namespace NocInDan
{
    class ChestScript;
    class MobScript;
    class PickupScript;

    inline constexpr float g_kDarkKill     = 3.0f;
    inline constexpr float g_kPlayerRadius = 0.5f;
    inline constexpr float g_kPlaceRange   = 6.0f;
    inline constexpr float g_kPlaceGrid    = 1.0f;
    class TiltedCameraComponent;

    class PlayerScript : public TrackedScript<PlayerScript, &InGameScene::m_player>
    {
    public:
        PlayerScript();
        explicit PlayerScript( Tomos::TNodeHandle p_camera );

        void onAttach() override;
        void onStart() override;
        void update( float p_dt ) override;
        void lateUpdate( float p_dt ) override;

        void craft( const RecipeDef& p_recipe );
        void hurt( float p_amount );
        bool place( int p_slot, const glm::vec3& p_at );
        void drop( InventorySlot& p_slot );
        void seek( PickupScript* p_pickup, ChestScript* p_chest, MobScript* p_mob );
        void walkTo( const glm::vec3& p_spot );

        [[nodiscard]] bool               canPlace( const glm::vec3& p_at ) const;
        [[nodiscard]] Tomos::TSceneNode* cameraNode();

        Tomos::TNodeHandle m_camera{};
        float              m_moveSpeed = 8.0f;
        float              m_reach     = 1.5f;
        Survival           m_survival;
        float              m_deathBanner = 0.0f;
        float              m_dark        = 0.0f;

    private:
        void      survive( float p_dt, const glm::vec3& p_pos );
        glm::vec2 interact( const glm::vec3& p_pos, glm::vec2 p_input );
        glm::vec2 fight( float p_dt, const glm::vec3& p_pos, glm::vec2 p_input );
        void      strike( const glm::vec3& p_pos );
        void      respawn();
        void      syncRig( bool p_moving );

        Tomos::TActionMap m_actions;
        Tomos::TActionId  m_moveX{};
        Tomos::TActionId  m_moveZ{};
        Tomos::TActionId  m_rotLeft{};
        Tomos::TActionId  m_rotRight{};
        Tomos::TActionId  m_zoomIn{};
        Tomos::TActionId  m_zoomOut{};
        Tomos::TActionId  m_interact{};
        Tomos::TActionId  m_attackKey{};

        float         m_flash = 0.0f;
        float         m_time  = 0.0f;
        Action        m_action;
        MobScript*    m_target    = nullptr;
        PickupScript* m_pickGoal  = nullptr;
        ChestScript*  m_chestGoal = nullptr;
        bool          m_chase     = false;
        std::optional<glm::vec2> m_spot;

        Tomos::TRigidBodyComponent* m_body      = nullptr;
        Tomos::TSpriteRigComponent* m_rig       = nullptr;
        Tomos::TLightComponent*     m_torch     = nullptr;
        const Tomos::TVkImage*      m_itemSheet = nullptr;
        std::array<std::string, 3>  m_shownEquipment;
    };
}  // namespace NocInDan
