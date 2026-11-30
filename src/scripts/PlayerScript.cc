#include "PlayerScript.hh"

#include <GLFW/glfw3.h>
#include <glm/glm.hpp>

#include "../components/TiltedCameraComponent.hh"
#include "../scenes/InGameScene.hh"
#include "Tomos/core/app/TApplication.hh"
#include "Tomos/core/scene/TSceneNode.hh"
#include "Tomos/systems/physics/TRigidBodyComponent.hh"
#include "Tomos/ui/TImGuiBackend.hh"
#include "Tomos/util/memory/TLevelStore.hh"

namespace NocInDan
{
    PlayerScript::PlayerScript()
    {
        m_moveX = m_actions.action( "MoveX" );
        m_actions.bindKeyAxis( m_moveX, GLFW_KEY_A, GLFW_KEY_D );
        m_moveZ = m_actions.action( "MoveZ" );
        m_actions.bindKeyAxis( m_moveZ, GLFW_KEY_S, GLFW_KEY_W );
        m_rotLeft = m_actions.action( "CamRotateLeft" );
        m_actions.bindKey( m_rotLeft, GLFW_KEY_Q );
        m_rotRight = m_actions.action( "CamRotateRight" );
        m_actions.bindKey( m_rotRight, GLFW_KEY_E );
        m_zoomIn = m_actions.action( "CamZoomIn" );
        m_actions.bindKey( m_zoomIn, GLFW_KEY_EQUAL );
        m_actions.bindKey( m_zoomIn, GLFW_KEY_KP_ADD );
        m_zoomOut = m_actions.action( "CamZoomOut" );
        m_actions.bindKey( m_zoomOut, GLFW_KEY_MINUS );
        m_actions.bindKey( m_zoomOut, GLFW_KEY_KP_SUBTRACT );
        m_actions.setBlock( &Tomos::TImGuiBackend::ioBlocksGameInput );
    }

    PlayerScript::PlayerScript( Tomos::TNodeHandle p_camera ) : PlayerScript() { m_camera = p_camera; }

    Tomos::TSceneNode* PlayerScript::cameraNode()
    {
        Tomos::TLevelStore* store = node().store();
        if ( Tomos::TSceneNode* cam = store != nullptr ? store->getNode( m_camera ) : nullptr ) return cam;

        Tomos::TSceneNode* cam = node().root().findByName( "Camera" );
        m_camera               = cam != nullptr ? cam->handle() : Tomos::TNodeHandle{};
        return cam;
    }

    void PlayerScript::onAttach()
    {
        // saves may hold fewer slots than the default
        m_survival.m_inventory.ensureCapacity( g_kInventorySlots );

        m_scene = dynamic_cast<InGameScene*>( &scene() );
        if ( m_scene != nullptr ) m_scene->m_player = this;
    }

    void PlayerScript::onStart()
    {
        if ( Tomos::TSceneNode* camNode = cameraNode() )
            if ( auto* cam = camNode->findComponent<TiltedCameraComponent>() ) cam->snap( *camNode );
    }

    void PlayerScript::onDetach()
    {
        if ( m_scene != nullptr && m_scene->m_player == this ) m_scene->m_player = nullptr;
    }

    void PlayerScript::update( float /*p_dt*/ )
    {
        m_actions.poll( Tomos::TApplication::get().window().getNativeWindow() );

        if ( m_body == nullptr ) m_body = node().findComponent<Tomos::TRigidBodyComponent>();
        if ( m_body == nullptr ) return;
        Tomos::TSceneNode*     camNode = cameraNode();
        TiltedCameraComponent* cam     = camNode != nullptr ? camNode->findComponent<TiltedCameraComponent>() : nullptr;
        if ( cam == nullptr ) return;

        m_locomotor.setWorldMap( m_scene != nullptr ? m_scene->worldMap() : nullptr );

        if ( cam->m_controllable )
        {
            if ( m_actions.pressed( m_rotLeft ) ) cam->rotate( +1.0f );
            if ( m_actions.pressed( m_rotRight ) ) cam->rotate( -1.0f );
            if ( m_actions.pressed( m_zoomIn ) ) cam->zoom( +1.0f );
            if ( m_actions.pressed( m_zoomOut ) ) cam->zoom( -1.0f );
        }

        const float moveX = m_actions.value( m_moveX );
        const float moveZ = m_actions.value( m_moveZ );

        const glm::vec2 wish = cam->groundRight() * moveX + cam->groundForward() * moveZ;

        m_locomotor.m_runSpeed = m_moveSpeed;
        const glm::vec3  pos   = glm::vec3( node().worldMatrix()[ 3 ] );
        const MoveResult move  = m_locomotor.update( pos, wish );
        applyMove( *m_body, move );
    }

    void PlayerScript::lateUpdate( float p_dt )
    {
        if ( Tomos::TSceneNode* camNode = cameraNode() )
            if ( auto* cam = camNode->findComponent<TiltedCameraComponent>() ) cam->follow( *camNode, p_dt );
    }
}  // namespace NocInDan
