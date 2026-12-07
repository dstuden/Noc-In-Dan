#include "Entities.hh"

#include <memory>
#include <string>
#include <string_view>

#include "../components/TiltedCameraComponent.hh"
#include "../data/Catalogs.hh"
#include "../physics/Bodies.hh"
#include "../scripts/MobScript.hh"
#include "../scripts/PickupScript.hh"
#include "../scripts/PlayerScript.hh"
#include "../scripts/SunOrbitScript.hh"
#include "Tomos/core/app/TApplication.hh"
#include "Tomos/core/scene/TScene.hh"
#include "Tomos/gpu/TBillboardMode.hh"
#include "Tomos/gpu/TGpuEnums.hh"
#include "Tomos/gpu/TSpriteAlphaMode.hh"
#include "Tomos/gpu/vulkan/TVkGpu.hh"
#include "Tomos/gpu/vulkan/TVkMaterial.hh"
#include "Tomos/systems/asset/TAssetSystem.hh"
#include "Tomos/systems/light/TLightComponent.hh"
#include "Tomos/systems/mesh/TMeshComponent.hh"
#include "Tomos/systems/mesh/TMeshPrimitives.hh"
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

        void addMesh( Tomos::TSceneNode& p_node, const Tomos::TGpuAsset* p_asset )
        {
            if ( p_asset != nullptr ) p_node.emplaceComponent<Tomos::TMeshComponent>( p_asset->mesh( 0 ), p_asset->material( 0 ) );
        }
    }  // namespace

    Tomos::TSceneNode& spawnPlayer( Tomos::TScene& p_scene, const glm::vec3& p_pos )
    {
        Tomos::TSceneNode& player = addNode( p_scene, p_scene, "Player", p_pos + g_kCharacterLift );
        makeCharacter( player, g_kPlayerRadius, Layer::g_player );

        auto& rig     = player.emplaceComponent<Tomos::TSpriteRigComponent>();
        rig.m_rigPath = "assets/rigs/hero.json";
        rig.m_mode    = Tomos::TBillboardMode::Spherical;
        rig.m_lit     = true;

        auto& torch        = addNode( p_scene, player, "TorchLight", { 0.0f, 1.6f, 0.0f } ).emplaceComponent<Tomos::TLightComponent>();
        torch.m_type       = Tomos::TLightType::Point;
        torch.m_color      = { 1.0f, 0.7f, 0.4f };
        torch.m_intensity  = 0.0f;
        torch.m_castShadow = false;

        Tomos::TSceneNode& camera = addNode( p_scene, p_scene, "Camera", p_pos );
        camera.emplaceComponent<TiltedCameraComponent>().setTarget( &player );

        auto script = std::make_unique<PlayerScript>( camera.handle() );
        script->m_survival.m_inventory.add( "twigs", 6 );
        script->m_survival.m_inventory.add( "flint", 3 );
        script->m_survival.m_inventory.add( "berries", 12 );
        script->m_survival.m_inventory.add( "log", 8 );
        script->m_survival.m_inventory.add( "pelt", 2 );
        player.addComponent( std::make_unique<Tomos::TScriptComponent>( std::move( script ) ) );
        return player;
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
        return ball;
    }

    Tomos::TSceneNode& spawnMob( Tomos::TScene& p_scene, Tomos::TSceneNode& p_parent, const glm::vec3& p_pos, const MobDef& p_def )
    {
        Tomos::TSceneNode& mob = addNode( p_scene, p_parent, p_def.m_id, p_pos + g_kCharacterLift );
        makeCharacter( mob, p_def.m_radius, Layer::g_dynamic );
        auto& rig     = mob.emplaceComponent<Tomos::TSpriteRigComponent>();
        rig.m_rigPath = p_def.m_rig;
        rig.m_mode    = Tomos::TBillboardMode::Spherical;
        rig.m_lit     = true;

        auto script      = std::make_unique<MobScript>( p_def.m_id );
        script->m_health = { .m_minValue = 0.0f, .m_maxValue = p_def.m_health, .m_currentValue = p_def.m_health };
        mob.addComponent( std::make_unique<Tomos::TScriptComponent>( std::move( script ) ) );
        return mob;
    }

    Tomos::TSceneNode& spawnPickup( Tomos::TScene& p_scene, Tomos::TSceneNode& p_parent, const glm::vec3& p_pos, std::string_view p_item, int p_amount )
    {
        auto& gpu = *Tomos::TApplication::get().gpu();

        Tomos::TSceneNode& pickup = addNode( p_scene, p_parent, p_item, p_pos );

        const Tomos::TVkImage* tex    = p_scene.resources().loadImage( gpu, std::string( g_kItemSheet ), Tomos::TTexAddr::Clamp, false );
        auto&                  sprite = pickup.emplaceComponent<Tomos::TSpriteComponent>( tex != nullptr ? tex : &gpu.defaultTexture() );
        const ItemDef*         def    = items().find( p_item );
        const UvRect           uv     = itemCellUv( def != nullptr ? def->dropCell() : 0 );
        sprite.m_uvMin                = uv.m_min;
        sprite.m_uvMax                = uv.m_max;
        sprite.m_size                 = { 1.2f, 1.2f };
        sprite.m_pivot                = { 0.5f, 0.0f };
        sprite.m_mode                 = Tomos::TBillboardMode::Spherical;
        sprite.m_alphaMode            = Tomos::TSpriteAlphaMode::Cutout;
        sprite.m_lit                  = true;

        pickup.addComponent( Tomos::TScriptComponent::make<PickupScript>( p_item, p_amount ) );
        return pickup;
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
}  // namespace NocInDan
