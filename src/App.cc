#include "App.hh"

#include <memory>
#include <string>
#include <string_view>

#include "RegisterGameTypes.hh"
#include "Tomos/gpu/vulkan/TVkGpu.hh"
#include "Tomos/gpu/vulkan/renderer/TVkClusteredRenderer.hh"
#include "layers/GameLayer.hh"
#include "layers/UiLayer.hh"
#include "prefabs/PrefabCatalog.hh"
#include "worldgen/WorldGroundMesh.hh"

namespace NocInDan
{
    using namespace std::string_view_literals;

    App::App() : TApplication( Tomos::TWindowProps{ "Noč In Dan", 1280, 720 } )
    {
        initGpu( TOMOS_DEBUG != 0 );
        gpu()->renderer()->registerMeshTechnique( { .m_name    = std::string( g_kGroundTechnique ),
                                                    .m_vertSpv = "nocindan_ground.vert.spv",
                                                    .m_fragSpv = "nocindan_ground.frag.spv",
                                                    .m_blend   = false } );
        for ( const std::string_view bus : { "music"sv, "sfx"sv, "ui"sv } ) audio().createBus( bus );
        registerGameTypes();
        PrefabCatalog::get().load();
        pushLayer( std::make_unique<GameLayer>() );
        pushOverlay( std::make_unique<UiLayer>() );
    }
}  // namespace NocInDan
