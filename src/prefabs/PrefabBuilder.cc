#include "PrefabBuilder.hh"

#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "../data/Catalogs.hh"
#include "../entities/Entities.hh"
#include "../physics/Bodies.hh"
#include "Tomos/core/app/TApplication.hh"
#include "Tomos/core/scene/TScene.hh"
#include "Tomos/core/scene/TSceneNode.hh"
#include "Tomos/core/scene/TSceneSerializer.hh"
#include "Tomos/gpu/TBillboardMode.hh"
#include "Tomos/gpu/TGpuEnums.hh"
#include "Tomos/gpu/TSpriteAlphaMode.hh"
#include "Tomos/gpu/vulkan/TVkGpu.hh"
#include "Tomos/systems/script/TScriptComponent.hh"
#include "Tomos/systems/sprite/TSpriteInstancesComponent.hh"
#include "Tomos/util/logger/TLogger.hh"

namespace NocInDan
{
    namespace
    {
        const Tomos::TVkImage* resolveTexture( Tomos::TScene& p_scene, Tomos::TVkGpu& p_gpu, const std::string& p_path )
        {
            if ( p_path.empty() ) return &p_gpu.defaultTexture();
            const Tomos::TVkImage* img = p_scene.resources().loadImage( p_gpu, p_path, Tomos::TTexAddr::Clamp, false );
            return img == nullptr || img == &p_gpu.missingTexture() ? &p_gpu.defaultTexture() : img;
        }

        void applyStyle( Tomos::TSpriteComponent& p_sprite, const PrefabDef& p_def )
        {
            p_sprite.m_size      = p_def.m_size;
            p_sprite.m_color     = p_def.m_color;
            p_sprite.m_uvMin     = p_def.m_uvMin;
            p_sprite.m_uvMax     = p_def.m_uvMax;
            p_sprite.m_flipbook  = p_def.m_flipbook;
            p_sprite.m_pivot     = { 0.5f, 0.0f };
            p_sprite.m_mode      = Tomos::TBillboardMode::Spherical;
            p_sprite.m_alphaMode = Tomos::TSpriteAlphaMode::Cutout;
            p_sprite.m_lit       = p_def.m_lit;
        }

        void attachScript( Tomos::TSceneNode& p_node, const PrefabDef& p_def )
        {
            if ( p_def.m_script.empty() ) return;
            if ( auto script = Tomos::TScriptComponent::makeFromType( p_def.m_script ) )
                p_node.addComponent( std::move( script ) );
            else
                TLOG_WARN() << "[PrefabBuilder] prefab '" << p_def.m_id << "' has unknown script '" << p_def.m_script << "'";
        }

        const PrefabDef* findPrefab( std::string_view p_id )
        {
            const PrefabDef*                       def = prefabs().find( p_id );
            static std::unordered_set<std::string> s_warned;
            if ( def == nullptr && s_warned.emplace( p_id ).second ) TLOG_WARN() << "[PrefabBuilder] unknown prefab '" << p_id << "'";
            return def;
        }
    }  // namespace

    Tomos::TSceneNode& spawnPrefab( Tomos::TScene& p_scene, Tomos::TVkGpu& p_gpu, Tomos::TSceneNode& p_parent, const PrefabDef& p_def, const glm::vec3& p_pos )
    {
        Tomos::TSceneNode& node = p_scene.createNode( p_def.m_id );
        node.m_transform.setTranslation( p_pos );
        p_parent.addChild( &node );

        auto& sprite = node.emplaceComponent<Tomos::TSpriteComponent>( resolveTexture( p_scene, p_gpu, p_def.m_texturePath ) );
        applyStyle( sprite, p_def );

        if ( p_def.m_hasCollider ) makeStaticCylinder( node, p_def.m_colliderRadius, p_def.m_colliderHalfHeight );
        for ( const nlohmann::json& child : p_def.m_children )
            node.addChild( &Tomos::TSceneSerializer::instantiate( p_scene, Tomos::TApplication::get().assetSystem(), p_gpu, child ) );
        attachScript( node, p_def );
        return node;
    }

    Tomos::TSceneNode* spawnPrefab( Tomos::TScene& p_scene, std::string_view p_id, const glm::vec3& p_pos )
    {
        const PrefabDef* def = findPrefab( p_id );
        return def != nullptr ? &spawnPrefab( p_scene, *Tomos::TApplication::get().gpu(), p_scene, *def, p_pos ) : nullptr;
    }

    void buildSpawnChunk( Tomos::TScene& p_scene, Tomos::TVkGpu& p_gpu, Tomos::TSceneNode& p_parent, const WorldMap& p_map, std::span<const uint32_t> p_ids )
    {
        std::unordered_map<const PrefabDef*, std::vector<glm::vec3>> decoration;

        for ( const uint32_t id : p_ids )
        {
            const WorldSpawn& spawn = p_map.m_spawns[ id ];
            const PrefabDef*  def   = findPrefab( spawn.m_id );
            if ( def == nullptr ) continue;

            const glm::vec3 pos{ spawn.m_x, 0.0f, spawn.m_z };
            if ( !def->m_item.empty() )
            {
                spawnPickup( p_scene, p_parent, pos, def->m_item, def->m_amount );
                continue;
            }
            if ( def->decorative() )
            {
                decoration[ def ].push_back( pos );
                continue;
            }

            spawnPrefab( p_scene, p_gpu, p_parent, *def, pos );
        }

        for ( auto& [ def, positions ] : decoration )
        {
            Tomos::TSceneNode& node = p_scene.createNode( def->m_id );
            p_parent.addChild( &node );

            auto& batch = node.emplaceComponent<Tomos::TSpriteInstancesComponent>( resolveTexture( p_scene, p_gpu, def->m_texturePath ) );
            applyStyle( batch, *def );
            batch.setPositions( std::move( positions ) );
        }
    }
}  // namespace NocInDan
