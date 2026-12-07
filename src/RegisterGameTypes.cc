#include "RegisterGameTypes.hh"

#include "Tomos/systems/TComponentRegistry.hh"
#include "Tomos/systems/physics/TPhysicsLayers.hh"
#include "Tomos/systems/script/TScriptRegistry.hh"
#include "Tomos/util/reflect/TReflectComponent.hh"
#include "components/TiltedCameraComponent.hh"
#include "physics/Layers.hh"
#include "scripts/CampfireScript.hh"
#include "scripts/ChestScript.hh"
#include "scripts/MobScript.hh"
#include "scripts/PickupScript.hh"
#include "scripts/PlayerScript.hh"
#include "scripts/SunOrbitScript.hh"
#include "scripts/WorldScript.hh"

namespace NocInDan
{
    void registerGameTypes()
    {
        auto& components = Tomos::TComponentRegistry::get();

        components.registerType( Tomos::Reflect::makePodComponent<TiltedCameraComponent>() );

        auto& layers = Tomos::TPhysicsLayerNames::get();
        layers.setName( Layer::g_static, "Static" );
        layers.setName( Layer::g_dynamic, "Dynamic" );
        layers.setName( Layer::g_player, "Player" );

        auto& scripts = Tomos::TScriptRegistry::get();
        scripts.registerType<PlayerScript>( "Player" );
        scripts.registerType<MobScript>( "Mob" );
        scripts.registerType<WorldScript>( "World" );
        scripts.registerType<SunOrbitScript>( "SunOrbit" );
        scripts.registerType<CampfireScript>( "Campfire" );
        scripts.registerType<ChestScript>( "Chest" );
        scripts.registerType<PickupScript>( "Pickup" );
    }
}  // namespace NocInDan
