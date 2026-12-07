#include "Catalogs.hh"

#include <fstream>
#include <nlohmann/json.hpp>

#include "Tomos/util/logger/TLogger.hh"
#include "Tomos/util/path/TPath.hh"
#include "Tomos/util/reflect/TReflectFields.hh"

namespace NocInDan
{
    namespace
    {
        DefCatalog<PrefabDef> g_prefabs;
        DefCatalog<ItemDef>   g_items;
        DefCatalog<MobDef>    g_mobs;
        DefCatalog<RecipeDef> g_recipes;
        DefCatalog<LootDef>   g_loot;
    }  // namespace

    template<typename T>
    void DefCatalog<T>::load( std::string_view p_path )
    {
        m_defs.clear();

        std::ifstream        file( Tomos::TPath::resolve( p_path ) );
        const nlohmann::json j = nlohmann::json::parse( file, nullptr, false );
        if ( !j.is_object() )
        {
            TLOG_ERROR() << "[DefCatalog] '" << p_path << "' is not a JSON object";
            return;
        }

        for ( const auto& [ id, fields ] : j.items() )
        {
            T& def = m_defs[ id ];
            Tomos::Reflect::loadFields( def, fields );
            def.m_id = id;
        }
        TLOG_INFO() << "[DefCatalog] loaded " << m_defs.size() << " def(s) from '" << p_path << "'";
    }

    const DefCatalog<PrefabDef>& prefabs() { return g_prefabs; }
    const DefCatalog<ItemDef>&   items() { return g_items; }
    const DefCatalog<MobDef>&    mobs() { return g_mobs; }
    const DefCatalog<RecipeDef>& recipes() { return g_recipes; }
    const DefCatalog<LootDef>&   loot() { return g_loot; }

    void loadCatalogs()
    {
        g_prefabs.load( "assets/prefabs/prefabs.json" );
        g_items.load( "assets/items/items.json" );
        g_mobs.load( "assets/mobs/mobs.json" );
        g_recipes.load( "assets/items/recipes.json" );
        g_loot.load( "assets/items/loot.json" );
    }
}  // namespace NocInDan
