#pragma once

#include <string_view>

#include "../mobs/MobDef.hh"
#include "../prefabs/PrefabDef.hh"
#include "../survival/Item.hh"
#include "../survival/Loot.hh"
#include "../survival/Recipe.hh"
#include "Tomos/util/hash/TStringHash.hh"

namespace NocInDan
{
    template<typename T>
    class DefCatalog
    {
    public:
        void load( std::string_view p_path );

        [[nodiscard]] const T* find( std::string_view p_id ) const
        {
            const auto it = m_defs.find( p_id );
            return it != m_defs.end() ? &it->second : nullptr;
        }

        [[nodiscard]] const Tomos::TStringMap<T>& all() const { return m_defs; }

    private:
        Tomos::TStringMap<T> m_defs;
    };

    const DefCatalog<PrefabDef>& prefabs();
    const DefCatalog<ItemDef>&   items();
    const DefCatalog<MobDef>&    mobs();
    const DefCatalog<RecipeDef>& recipes();
    const DefCatalog<LootDef>&   loot();

    void loadCatalogs();
}  // namespace NocInDan
