#pragma once

#include <array>
#include <string>
#include <string_view>
#include <vector>

namespace NocInDan
{
    struct Ingredient
    {
        std::string m_item;
        int         m_amount = 1;
    };

    struct RecipeDef
    {
        std::string             m_id;
        std::string             m_tab;
        int                     m_amount = 1;
        std::vector<Ingredient> m_ingredients;
    };

    struct CraftTab
    {
        std::string_view m_id;
        std::string_view m_label;
    };

    inline constexpr std::array g_kCraftTabs{ CraftTab{ "tools", "Tools" }, CraftTab{ "light", "Light" }, CraftTab{ "fight", "Fight" },
                                              CraftTab{ "dress", "Dress" }, CraftTab{ "refine", "Refine" } };
}  // namespace NocInDan
