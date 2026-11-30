#pragma once

#include "../movement/LocomotorController.hh"
#include "../utils/Survival.hh"
#include "Tomos/core/input/TActionMap.hh"
#include "Tomos/systems/script/TScript.hh"
#include "Tomos/util/memory/THandle.hh"

namespace Tomos
{
    class TRigidBodyComponent;
}
namespace NocInDan
{
    class InGameScene;
    class TiltedCameraComponent;

    class PlayerScript : public Tomos::TScript
    {
    public:
        PlayerScript();
        explicit PlayerScript( Tomos::TNodeHandle p_camera );

        void onAttach() override;
        void onStart() override;
        void onDetach() override;
        void update( float p_dt ) override;
        // camera follow, after physics interpolation
        void lateUpdate( float p_dt ) override;

        Tomos::TNodeHandle m_camera{};
        float              m_moveSpeed = 8.0f;
        Survival           m_survival;

    private:
        [[nodiscard]] Tomos::TSceneNode* cameraNode();

        InGameScene*        m_scene = nullptr;
        LocomotorController m_locomotor;

        Tomos::TActionMap m_actions;
        Tomos::TActionId  m_moveX{};
        Tomos::TActionId  m_moveZ{};
        Tomos::TActionId  m_rotLeft{};
        Tomos::TActionId  m_rotRight{};
        Tomos::TActionId  m_zoomIn{};
        Tomos::TActionId  m_zoomOut{};

        Tomos::TRigidBodyComponent* m_body = nullptr;
    };
}  // namespace NocInDan
