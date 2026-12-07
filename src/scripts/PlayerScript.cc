#include "PlayerScript.hh"

#include <GLFW/glfw3.h>
#include <algorithm>
#include <cmath>
#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>

#include "../components/TiltedCameraComponent.hh"
#include "../data/Catalogs.hh"
#include "../entities/Entities.hh"
#include "../movement/Locomotion.hh"
#include "../physics/Bodies.hh"
#include "../prefabs/PrefabBuilder.hh"
#include "../scenes/InGameScene.hh"
#include "../time/WorldClock.hh"
#include "../worldgen/WorldMap.hh"
#include "CampfireScript.hh"
#include "ChestScript.hh"
#include "MobScript.hh"
#include "PickupScript.hh"
#include "Tomos/core/app/TApplication.hh"
#include "Tomos/core/scene/TScene.hh"
#include "Tomos/core/scene/TSceneNode.hh"
#include "Tomos/core/scene/TSceneResourceBag.hh"
#include "Tomos/gpu/vulkan/TVkGpu.hh"
#include "Tomos/systems/light/TLightComponent.hh"
#include "Tomos/systems/physics/TRigidBodyComponent.hh"
#include "Tomos/systems/spriterig/TSpriteRigComponent.hh"
#include "Tomos/ui/TImGuiBackend.hh"
#include "Tomos/util/memory/TLevelStore.hh"
#include "Tomos/util/random/TRandom.hh"

namespace NocInDan
{
    namespace
    {
        struct EquipPart
        {
            EquipSlot        m_slot;
            std::string_view m_part;
        };

        constexpr std::array g_kEquipParts{ EquipPart{ EquipSlot::Hand, "held" }, EquipPart{ EquipSlot::Body, "armor" }, EquipPart{ EquipSlot::Head, "hat" } };

        constexpr AttackStats g_kAttack{ .m_damage = 5.0f, .m_range = 0.6f, .m_hitRange = 1.2f, .m_windup = 0.2f, .m_recover = 0.15f, .m_period = 0.5f };

        constexpr float g_kTargetRange    = 6.0f;
        constexpr float g_kStagger        = 0.25f;
        constexpr float g_kFlashTime      = 0.2f;
        constexpr float g_kHeadHeight     = 2.0f;
        constexpr float g_kDeathBanner    = 3.0f;
        constexpr float g_kFireWarmth     = 4.5f;
        constexpr float g_kFireLight      = 11.0f;
        constexpr float g_kTorchIntensity = 2.5f;
        constexpr float g_kChestReach     = 2.0f;
        constexpr float g_kSeekRange      = 6.0f;
        constexpr float g_kSpotReach      = 0.3f;
        constexpr float g_kChestLeave     = 2.8f;
        constexpr float g_kPlaceClear     = 1.2f;
        constexpr float g_kPlaceFootprint = 0.6f;
        constexpr float g_kDropDistance   = 0.9f;
    }  // namespace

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
        m_interact = m_actions.action( "Interact" );
        m_actions.bindKey( m_interact, GLFW_KEY_SPACE );
        m_attackKey = m_actions.action( "Attack" );
        m_actions.bindKey( m_attackKey, GLFW_KEY_F );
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
        TrackedScript::onAttach();
        m_survival.m_inventory.resize( g_kInventorySlots );
    }

    void PlayerScript::onStart()
    {
        if ( Tomos::TSceneNode* camNode = cameraNode() )
            if ( auto* cam = camNode->findComponent<TiltedCameraComponent>() ) cam->snap( *camNode );
        for ( Tomos::TSceneNode* child : node().getChildren() )
            if ( ( m_torch = child->findComponent<Tomos::TLightComponent>() ) != nullptr ) break;
    }

    void PlayerScript::update( float p_dt )
    {
        m_actions.poll( Tomos::TApplication::get().window().getNativeWindow() );
        m_flash -= p_dt;
        m_deathBanner -= p_dt;
        m_time += p_dt;

        if ( m_body == nullptr ) m_body = node().findComponent<Tomos::TRigidBodyComponent>();
        if ( m_body == nullptr ) return;
        Tomos::TSceneNode*     camNode = cameraNode();
        TiltedCameraComponent* cam     = camNode != nullptr ? camNode->findComponent<TiltedCameraComponent>() : nullptr;
        if ( cam == nullptr ) return;

        if ( cam->m_controllable )
        {
            if ( m_actions.pressed( m_rotLeft ) ) cam->rotate( +1.0f );
            if ( m_actions.pressed( m_rotRight ) ) cam->rotate( -1.0f );
            if ( m_actions.pressed( m_zoomIn ) ) cam->zoom( +1.0f );
            if ( m_actions.pressed( m_zoomOut ) ) cam->zoom( -1.0f );
        }

        const glm::vec3 pos  = node().worldPosition();
        glm::vec2       wish = cam->groundRight() * m_actions.value( m_moveX ) + cam->groundForward() * m_actions.value( m_moveZ );
        if ( m_scene != nullptr )
        {
            survive( p_dt, pos );
            wish = interact( pos, wish );
            wish = fight( p_dt, pos, wish );
        }

        walk( *m_body, pos, m_scene != nullptr ? m_scene->worldMap() : nullptr, wish, m_moveSpeed );
        syncRig( glm::dot( wish, wish ) > 0.0f );
    }

    void PlayerScript::syncRig( bool p_moving )
    {
        if ( m_rig == nullptr ) m_rig = node().findComponent<Tomos::TSpriteRigComponent>();
        if ( m_rig == nullptr ) return;
        m_rig->play( m_action.attacking() ? "attack" : p_moving ? "walk" : "idle" );
        m_rig->m_tint = m_flash > 0.0f ? g_kHurtTint : glm::vec4( 1.0f );

        if ( m_itemSheet == nullptr )
            if ( Tomos::TVkGpu* gpu = Tomos::TApplication::get().gpu() )
                m_itemSheet = scene().resources().loadImage( *gpu, std::string( g_kItemSheet ), Tomos::TTexAddr::Clamp, false );

        for ( size_t i = 0; i < g_kEquipParts.size(); ++i )
        {
            const auto& [ slot, part ]      = g_kEquipParts[ i ];
            const InventorySlot&   equipped = *m_survival.m_equipment.slot( slot );
            const std::string_view item     = equipped.isEmpty() ? std::string_view{} : std::string_view( equipped.m_item );
            if ( item == m_shownEquipment[ i ] ) continue;
            m_shownEquipment[ i ] = std::string( item );

            const ItemDef* def = items().find( item );
            if ( def != nullptr && m_itemSheet != nullptr )
            {
                const UvRect uv = itemCellUv( def->m_icon );
                m_rig->m_skins.insert_or_assign( std::string( part ), Tomos::TRigPartSkin{ .m_image = m_itemSheet, .m_uvMin = uv.m_min, .m_uvMax = uv.m_max } );
            }
            else
                m_rig->m_skins.erase( part );

            if ( slot != EquipSlot::Head ) continue;
            if ( def != nullptr )
                m_rig->m_skins.insert_or_assign( "hair", Tomos::TRigPartSkin{ .m_visible = false } );
            else
                m_rig->m_skins.erase( "hair" );
        }
    }

    void PlayerScript::survive( float p_dt, const glm::vec3& p_pos )
    {
        const ItemDef* held  = m_survival.m_equipment.m_hand.def();
        const float    light = held != nullptr ? held->m_light : 0.0f;
        if ( m_torch != nullptr )
        {
            m_torch->m_maxRange  = light;
            m_torch->m_intensity = light > 0.0f ? g_kTorchIntensity * ( 1.0f + 0.25f * fireFlicker( m_time ) ) : 0.0f;
        }

        const WorldClock* clock = m_scene->clock();
        if ( clock == nullptr ) return;
        m_survival.tick( p_dt, clock->m_phase, m_scene->nearFire( p_pos, g_kFireWarmth ) );

        const bool dark = clock->m_phase == DayPhase::Night && light <= 0.0f && !m_scene->nearFire( p_pos, g_kFireLight );
        m_dark          = dark ? m_dark + p_dt : 0.0f;
        if ( m_dark >= g_kDarkKill )
        {
            m_dark = 0.0f;
            hurt( m_survival.m_health.m_maxValue );
        }
        if ( m_survival.dead() ) respawn();
    }

    glm::vec2 PlayerScript::interact( const glm::vec3& p_pos, glm::vec2 p_input )
    {
        ChestScript*& open = m_scene->m_openChest;
        if ( open != nullptr && glm::distance( flat( open->node().worldPosition() ), flat( p_pos ) ) > g_kChestLeave ) open = nullptr;

        if ( !std::ranges::contains( m_scene->m_pickups, m_pickGoal ) || m_pickGoal->m_amount <= 0 ) m_pickGoal = nullptr;
        if ( !std::ranges::contains( m_scene->m_chests, m_chestGoal ) ) m_chestGoal = nullptr;
        const bool moving = glm::dot( p_input, p_input ) > 0.0f;
        if ( moving || m_actions.released( m_interact ) )
        {
            m_pickGoal  = nullptr;
            m_chestGoal = nullptr;
        }
        if ( moving )
        {
            m_spot.reset();
            return p_input;
        }

        const auto away = [ & ]( const Tomos::TSceneNode& p_node ) { return flat( p_node.worldPosition() - p_pos ); };
        if ( m_actions.down( m_interact ) && m_pickGoal == nullptr && m_chestGoal == nullptr )
        {
            m_spot.reset();
            m_pickGoal = m_scene->nearestPickup( p_pos, g_kSeekRange );
            if ( ChestScript* chest = m_actions.pressed( m_interact ) ? m_scene->nearestChest( p_pos, g_kSeekRange ) : nullptr;
                 chest != nullptr && ( m_pickGoal == nullptr || glm::length( away( chest->node() ) ) < glm::length( away( m_pickGoal->node() ) ) ) )
            {
                m_pickGoal  = nullptr;
                m_chestGoal = chest;
            }
        }
        if ( m_pickGoal == nullptr && m_chestGoal == nullptr )
        {
            if ( !m_spot ) return p_input;
            const glm::vec2 to = *m_spot - flat( p_pos );
            if ( glm::length( to ) > g_kSpotReach ) return glm::normalize( to );
            m_spot.reset();
            return p_input;
        }

        const glm::vec2 to = away( m_pickGoal != nullptr ? m_pickGoal->node() : m_chestGoal->node() );
        if ( glm::length( to ) > ( m_pickGoal != nullptr ? m_reach : g_kChestReach ) ) return glm::normalize( to );

        if ( m_pickGoal != nullptr )
            m_pickGoal->collect( m_survival.m_inventory );
        else
            open = open == m_chestGoal ? nullptr : m_chestGoal;
        m_pickGoal  = nullptr;
        m_chestGoal = nullptr;
        return glm::vec2( 0.0f );
    }

    void PlayerScript::seek( PickupScript* p_pickup, ChestScript* p_chest, MobScript* p_mob )
    {
        m_pickGoal  = p_pickup;
        m_chestGoal = p_chest;
        m_target    = p_mob;
        m_chase     = p_mob != nullptr;
        m_spot.reset();
    }

    void PlayerScript::walkTo( const glm::vec3& p_spot )
    {
        seek( nullptr, nullptr, nullptr );
        m_spot = flat( p_spot );
    }

    bool PlayerScript::canPlace( const glm::vec3& p_at ) const
    {
        const float d = glm::distance( flat( p_at ), flat( node().worldPosition() ) );
        return m_scene != nullptr && d <= g_kPlaceRange && d >= g_kPlaceClear && m_scene->spaceFree( p_at, g_kPlaceFootprint );
    }

    bool PlayerScript::place( int p_slot, const glm::vec3& p_at )
    {
        InventorySlot& slot = m_survival.m_inventory.slot( p_slot );
        const ItemDef* def  = slot.def();
        if ( def == nullptr || def->m_kind != ItemKind::Structure || !canPlace( p_at ) || spawnPrefab( *m_scene, slot.m_item, p_at ) == nullptr ) return false;
        if ( --slot.m_amount <= 0 ) slot = {};
        return true;
    }

    void PlayerScript::drop( InventorySlot& p_slot )
    {
        if ( p_slot.isEmpty() ) return;
        const float     a  = Tomos::TRandom::global().nextFloat( 0.0f, glm::two_pi<float>() );
        const glm::vec3 at = node().worldPosition() + glm::vec3( std::cos( a ), 0.0f, std::sin( a ) ) * g_kDropDistance;
        spawnPickup( scene(), scene(), glm::vec3( at.x, 0.0f, at.z ), p_slot.m_item, p_slot.m_amount );
        p_slot = {};
    }

    glm::vec2 PlayerScript::fight( float p_dt, const glm::vec3& p_pos, glm::vec2 p_input )
    {
        if ( m_target != nullptr && ( !std::ranges::contains( m_scene->m_mobs, m_target ) || m_target->dead() ) ) m_target = nullptr;
        if ( m_action.tick( p_dt, g_kAttack ) ) strike( p_pos );

        const bool moving = glm::dot( p_input, p_input ) > 0.0f;
        m_chase           = m_chase && !moving && m_target != nullptr;
        if ( moving && m_action.m_phase == ActionPhase::Recover ) m_action.cancel();
        if ( m_action.busy() ) return glm::vec2( 0.0f );
        if ( !m_actions.down( m_attackKey ) && !m_chase )
        {
            m_target = nullptr;
            return p_input;
        }
        if ( moving ) return p_input;

        if ( m_target == nullptr ) m_target = m_scene->nearestMob( p_pos, g_kTargetRange );
        glm::vec2 dir = m_rig != nullptr ? m_rig->m_heading : glm::vec2( 0.0f, 1.0f );
        if ( m_target != nullptr )
        {
            const glm::vec3 at = m_target->node().worldPosition();
            const glm::vec2 to = flat( at - p_pos );
            if ( glm::dot( to, to ) > 1e-6f ) dir = glm::normalize( to );
            if ( edgeDistance( p_pos, g_kPlayerRadius, at, m_target->radius() ) > g_kAttack.m_range ) return dir;
        }
        else if ( !m_actions.pressed( m_attackKey ) )
            return glm::vec2( 0.0f );

        if ( !m_action.canAttack() ) return glm::vec2( 0.0f );
        m_action.attack( g_kAttack );
        m_chase = false;
        if ( m_rig != nullptr )
        {
            m_rig->m_heading = dir;
            m_rig->play( "attack", true );
        }
        return glm::vec2( 0.0f );
    }

    void PlayerScript::strike( const glm::vec3& p_pos )
    {
        MobScript* target = m_target != nullptr ? m_target : m_scene->nearestMob( p_pos, g_kTargetRange );
        if ( target == nullptr || edgeDistance( p_pos, g_kPlayerRadius, target->node().worldPosition(), target->radius() ) > g_kAttack.m_hitRange ) return;

        const ItemDef* def = m_survival.m_equipment.m_hand.def();
        target->damage( def != nullptr && def->m_damage > 0.0f ? def->m_damage : g_kAttack.m_damage );
    }

    void PlayerScript::hurt( float p_amount )
    {
        if ( m_survival.dead() || p_amount <= 0.0f ) return;
        m_survival.m_health.add( -p_amount );
        m_flash = g_kFlashTime;
        m_action.stagger( g_kStagger );
        if ( m_scene != nullptr ) m_scene->hit( node().worldPosition() + glm::vec3( 0.0f, g_kHeadHeight, 0.0f ), p_amount, true );
    }

    void PlayerScript::respawn()
    {
        m_survival.revive();
        m_dark        = 0.0f;
        m_deathBanner = g_kDeathBanner;
        seek( nullptr, nullptr, nullptr );
        m_action.cancel();
        m_body->stop();
        m_body->teleportTo( m_scene->spawnPoint() + g_kCharacterLift );
    }

    void PlayerScript::craft( const RecipeDef& p_recipe )
    {
        if ( const std::optional<int> overflow = m_survival.craft( p_recipe ); overflow > 0 )
            spawnPickup( scene(), scene(), node().worldPosition(), p_recipe.m_id, *overflow );
    }

    void PlayerScript::lateUpdate( float p_dt )
    {
        if ( Tomos::TSceneNode* camNode = cameraNode() )
            if ( auto* cam = camNode->findComponent<TiltedCameraComponent>() ) cam->follow( *camNode, p_dt );
    }
}  // namespace NocInDan
