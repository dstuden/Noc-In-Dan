#include "Entities.hh"

#include <cstdint>
#include <memory>
#include <string>
#include <string_view>

#include "../components/TiltedCameraComponent.hh"
#include "../physics/Bodies.hh"
#include "../scripts/CampfireScript.hh"
#include "../scripts/MobScript.hh"
#include "../scripts/PlayerScript.hh"
#include "../scripts/SunOrbitScript.hh"
#include "Tomos/core/app/TApplication.hh"
#include "Tomos/core/scene/TScene.hh"
#include "Tomos/gpu/TBillboardMode.hh"
#include "Tomos/gpu/TGpuEnums.hh"
#include "Tomos/gpu/TSpriteAlphaMode.hh"
#include "Tomos/gpu/TSpriteShadowMode.hh"
#include "Tomos/gpu/vulkan/TVkGpu.hh"
#include "Tomos/gpu/vulkan/TVkMaterial.hh"
#include "Tomos/systems/asset/TAssetSystem.hh"
#include "Tomos/systems/blob/TBlobShadowComponent.hh"
#include "Tomos/systems/light/TLightComponent.hh"
#include "Tomos/systems/mesh/TMeshComponent.hh"
#include "Tomos/systems/mesh/TMeshPrimitives.hh"
#include "Tomos/systems/particle/TParticleEmitterComponent.hh"
#include "Tomos/systems/post/TColorGradeComponent.hh"
#include "Tomos/systems/script/TScriptComponent.hh"
#include "Tomos/systems/sprite/TSpriteComponent.hh"
#include "Tomos/systems/spriterig/TSpriteRigComponent.hh"

namespace NocInDan
{
    namespace
    {
        Tomos::TSceneNode& addNode( Tomos::TScene& p_scene, Tomos::TSceneNode& p_parent, std::string_view p_name, const glm::vec3& p_pos )
        {
            Tomos::TSceneNode& node = p_scene.createNode( std::string( p_name ) );
            p_parent.addChild( &node );
            node.m_transform.setTranslation( p_pos );
            return node;
        }

        void addBlobShadow( Tomos::TSceneNode& p_node, float p_radius, float p_height )
        {
            auto& blob    = p_node.emplaceComponent<Tomos::TBlobShadowComponent>();
            blob.m_radius = p_radius;
            blob.m_offset = { 0.0f, -p_height, 0.0f };
        }

        void addMesh( Tomos::TSceneNode& p_node, const Tomos::TGpuAsset* p_asset )
        {
            if ( p_asset != nullptr ) p_node.emplaceComponent<Tomos::TMeshComponent>( p_asset->mesh( 0 ), p_asset->material( 0 ) );
        }
    }

    Tomos::TSceneNode& spawnPlayer( Tomos::TScene& p_scene, const glm::vec3& p_pos )
    {
        constexpr float kRadius = 0.5f;
        auto&           app     = Tomos::TApplication::get();

        Tomos::TSceneNode& player = addNode( p_scene, p_scene, "Player", p_pos );
        makeDynamicSphere( player, kRadius, Layer::g_player );

        Tomos::TVkMaterialDesc mat{};
        mat.m_baseColorFactor = glm::vec4( 0.95f, 0.35f, 0.2f, 1.0f );
        mat.m_roughnessFactor = 0.55f;
        mat.m_emissionFactor  = glm::vec3( 0.95f, 0.35f, 0.2f ) * 0.08f;
        addMesh( player, Tomos::TMeshPrimitives::boxAsset( *app.gpu(), app.assetSystem(), "NocInDan.Player", mat ) );
        addBlobShadow( player, 0.75f, kRadius );

        Tomos::TSceneNode& camera = addNode( p_scene, p_scene, "Camera", p_pos );
        camera.emplaceComponent<TiltedCameraComponent>().setTarget( &player );

        auto script = std::make_unique<PlayerScript>( camera.handle() );
        script->m_survival.m_inventory.add( 1, 6 );
        script->m_survival.m_inventory.add( 2, 3 );
        script->m_survival.m_inventory.add( 3, 12 );
        player.addComponent( std::make_unique<Tomos::TScriptComponent>( std::move( script ) ) );
        return player;
    }

    Tomos::TSceneNode& spawnCampfire( Tomos::TScene& p_scene, const glm::vec3& p_pos )
    {
        constexpr std::string_view kSheet       = "assets/prefabs/campfire.png";
        constexpr uint16_t         kSheetFrames = 6;
        auto&                      gpu          = *Tomos::TApplication::get().gpu();

        Tomos::TSceneNode& fire = addNode( p_scene, p_scene, "Campfire", p_pos );
        makeStaticCylinder( fire, 0.55f, 0.5f );
        fire.emplaceComponent<Tomos::TBlobShadowComponent>().m_radius = 0.5f;

        const Tomos::TVkImage* tex    = p_scene.resources().loadImage( gpu, std::string( kSheet ), Tomos::TTexAddr::Clamp, false );
        auto&                  sprite = fire.emplaceComponent<Tomos::TSpriteComponent>( tex != nullptr ? tex : &gpu.defaultTexture() );
        sprite.m_animRef.m_path       = kSheet;
        sprite.m_size                 = { 1.4f, 1.4f };
        sprite.m_pivot                = { 0.5f, 0.0f };
        sprite.m_flipbook             = { .m_columns = kSheetFrames, .m_frameCount = kSheetFrames, .m_fps = 9.0f };
        sprite.m_mode                 = Tomos::TBillboardMode::Cylindrical;
        sprite.m_alphaMode            = Tomos::TSpriteAlphaMode::Cutout;
        sprite.m_shadowMode           = Tomos::TSpriteShadowMode::None;
        sprite.m_emissive             = 1.0f;

        auto& light        = addNode( p_scene, fire, "CampfireLight", { 0.0f, 1.7f, 0.0f } ).emplaceComponent<Tomos::TLightComponent>();
        light.m_type       = Tomos::TLightType::Point;
        light.m_color      = { 1.0f, 0.75f, 0.45f };
        light.m_intensity  = 6.0f;
        light.m_maxRange   = 8.0f;
        light.m_castShadow = true;

        auto& embers         = addNode( p_scene, fire, "CampfireEmbers", { 0.0f, 0.55f, 0.0f } ).emplaceComponent<Tomos::TParticleEmitterComponent>();
        embers.m_rate        = 14.0f;
        embers.m_lifetimeMin = 0.7f;
        embers.m_lifetimeMax = 1.6f;
        embers.m_velocityMin = { -0.35f, 0.9f, -0.35f };
        embers.m_velocityMax = { 0.35f, 2.0f, 0.35f };
        embers.m_sizeStart   = { 0.07f, 0.07f };
        embers.m_sizeEnd     = { 0.015f, 0.015f };
        embers.m_colorStart  = { 1.0f, 0.65f, 0.2f, 1.0f };
        embers.m_colorEnd    = { 1.0f, 0.15f, 0.0f, 0.0f };
        embers.m_gravity     = -0.5f;
        embers.m_seed        = 1;

        auto& glow         = addNode( p_scene, fire, "CampfireGlow", { 0.0f, 0.35f, 0.0f } ).emplaceComponent<Tomos::TParticleEmitterComponent>();
        glow.m_rate        = 24.0f;
        glow.m_lifetimeMin = 0.25f;
        glow.m_lifetimeMax = 0.5f;
        glow.m_velocityMin = { -0.15f, 0.6f, -0.15f };
        glow.m_velocityMax = { 0.15f, 1.4f, 0.15f };
        glow.m_sizeStart   = { 0.8f, 0.8f };
        glow.m_sizeEnd     = { 0.12f, 0.12f };
        glow.m_colorStart  = { 1.0f, 0.55f, 0.15f, 0.35f };
        glow.m_colorEnd    = { 1.0f, 0.25f, 0.05f, 0.0f };
        glow.m_gravity     = 0.0f;
        glow.m_seed        = 2;

        fire.addComponent( Tomos::TScriptComponent::make<CampfireScript>() );
        return fire;
    }

    Tomos::TSceneNode& spawnBall( Tomos::TScene& p_scene, const glm::vec3& p_pos )
    {
        constexpr float kRadius = 0.5f;
        auto&           app     = Tomos::TApplication::get();

        Tomos::TSceneNode& ball = addNode( p_scene, p_scene, "TestBall", p_pos );
        auto&              body = makeDynamicSphere( ball, kRadius, Layer::g_dynamic );
        body.m_restitution      = 0.6f;
        body.m_linearDamping    = 0.02f;

        Tomos::TVkMaterialDesc mat{};
        mat.m_baseColorFactor = glm::vec4( 0.2f, 0.55f, 0.95f, 1.0f );
        mat.m_roughnessFactor = 0.4f;
        addMesh( ball, Tomos::TMeshPrimitives::sphereAsset( *app.gpu(), app.assetSystem(), "TestBall", mat ) );
        addBlobShadow( ball, 0.6f, kRadius );
        return ball;
    }

    Tomos::TSceneNode& spawnPig( Tomos::TScene& p_scene, const glm::vec3& p_pos )
    {
        constexpr float kRadius = 0.4f;

        Tomos::TSceneNode& pig = addNode( p_scene, p_scene, "Pig", p_pos );
        makeDynamicSphere( pig, kRadius, Layer::g_dynamic );
        addBlobShadow( pig, 0.45f, kRadius );
        pig.emplaceComponent<Tomos::TSpriteRigComponent>().m_rigPath = "assets/rigs/pig.json";
        pig.addComponent( Tomos::TScriptComponent::make<MobScript>() );
        return pig;
    }

    Tomos::TSceneNode& spawnSun( Tomos::TScene& p_scene )
    {
        Tomos::TSceneNode& sun                                = addNode( p_scene, p_scene, "Sun", glm::vec3( 0.0f ) );
        sun.emplaceComponent<Tomos::TLightComponent>().m_type = Tomos::TLightType::Directional;
        sun.emplaceComponent<Tomos::TColorGradeComponent>();
        addNode( p_scene, sun, "Ambient", glm::vec3( 0.0f ) ).emplaceComponent<Tomos::TLightComponent>().m_type = Tomos::TLightType::Ambient;
        sun.addComponent( Tomos::TScriptComponent::make<SunOrbitScript>() );
        return sun;
    }
}
