#pragma once

#include <array>
#include <glm/glm.hpp>
#include <memory>
#include <optional>
#include <string_view>

#include "../survival/Item.hh"
#include "Tomos/core/input/TActionMap.hh"
#include "Tomos/gpu/vulkan/TVkImage.hh"
#include "Tomos/ui/TUiLayer.hh"
#include "Tomos/ui/canvas/TCanvas.hh"
#include "Tomos/ui/canvas/TCanvasBackend.hh"
#include "Tomos/ui/canvas/TFont.hh"

namespace NocInDan
{

    class ChestScript;
    class InGameScene;
    class PlayerScript;
    struct InventorySlot;
    struct WorldClock;
    struct Survival;

    enum class SlotKind : uint8_t
    {
        Inventory,
        Equip,
        Chest
    };

    struct SlotRef
    {
        InventorySlot* m_slot  = nullptr;
        SlotKind       m_kind  = SlotKind::Inventory;
        int            m_index = 0;
        EquipSlot      m_equip = EquipSlot::None;
    };

    enum class Grab : uint8_t
    {
        None,
        Pressed,
        Dragging
    };

    struct SlotTip
    {
        std::string_view m_name;
        std::string_view m_verb;
        glm::vec2            m_at{ 0.0f };
    };

    enum class HudTex : uint8_t
    {
        Disc,
        Ring,
        Wedge,
        Panel,
        Slot,
        SlotFrame,
        Heart,
        Stomach,
        Brain,
        Count
    };

    class UiLayer : public Tomos::TUiLayer
    {
    public:
        UiLayer();

        void onAttach() override;
        void onDetach() override;
        void onUi( float p_dt ) override;
        void onEvent( Tomos::TEvent& p_event ) override;

    private:
        [[nodiscard]] Tomos::TCanvasBackend& canvasBackend();
        void                                 loadAssets();
        void                                 releaseAssets();

        [[nodiscard]] float                  px( float p_designPixels ) const { return p_designPixels * m_scale; }
        [[nodiscard]] const Tomos::TVkImage* tex( HudTex p_tex ) const { return m_hud[ static_cast<size_t>( p_tex ) ].get(); }
        void panel( Tomos::TCanvas& p_canvas, HudTex p_tex, float p_x, float p_y, float p_w, float p_h, const glm::vec4& p_tint ) const;
        void label( Tomos::TCanvas& p_canvas, std::string_view p_text, float p_x, float p_y, float p_size, const glm::vec4& p_color ) const;

        void drawBadge( Tomos::TCanvas& p_canvas, HudTex p_icon, float p_cx, float p_cy, float p_pct, float p_value, const glm::vec4& p_fill );
        void drawStats( Tomos::TCanvas& p_canvas, const Survival& p_survival, float p_cx, float p_top );
        void drawClock( Tomos::TCanvas& p_canvas, const WorldClock& p_clock, float p_cx, float p_cy );
        void drawInventory( Tomos::TCanvas& p_canvas, PlayerScript& p_player );
        void drawChest( Tomos::TCanvas& p_canvas, ChestScript& p_chest );
        void drawCrafting( Tomos::TCanvas& p_canvas, PlayerScript& p_player );
        void drawWorldMarks( Tomos::TCanvas& p_canvas, InGameScene& p_game, float p_dt );
        void drawPlacement( Tomos::TCanvas& p_canvas, PlayerScript& p_player );
        void hoverWorld( InGameScene& p_game, PlayerScript& p_player );
        void drawTip( Tomos::TCanvas& p_canvas );
        void slotWidget( Tomos::TCanvas& p_canvas, float p_x, float p_y, float p_size, const SlotRef& p_ref, const glm::vec4& p_bg );
        void finishDrag( Tomos::TCanvas& p_canvas, PlayerScript& p_player, ChestScript* p_chest );
        void activate( const SlotRef& p_ref, PlayerScript& p_player, ChestScript* p_chest );
        void drawItemIcon( Tomos::TCanvas& p_canvas, std::string_view p_item, float p_x, float p_y, float p_size, const glm::vec4& p_tint = glm::vec4( 1.0f ) );
        void pollInput( const Tomos::TCanvas& p_canvas );
        void updateView( PlayerScript& p_player, const Tomos::TCanvas& p_canvas );

        [[nodiscard]] std::string_view         verbFor( const SlotRef& p_ref ) const;
        [[nodiscard]] std::optional<glm::vec2> toScreen( const glm::vec3& p_world ) const;
        [[nodiscard]] std::optional<glm::vec3> mouseGround() const;

        [[nodiscard]] bool hovered( float p_x, float p_y, float p_w, float p_h ) const;
        [[nodiscard]] bool clicked( float p_x, float p_y, float p_w, float p_h );

        std::unique_ptr<Tomos::TFont>                                                      m_font;
        std::array<std::unique_ptr<Tomos::TVkImage>, static_cast<size_t>( HudTex::Count )> m_hud;
        std::unique_ptr<Tomos::TVkImage>                                                   m_items;
        Tomos::TActionMap                                                                  m_input;

        float     m_scale = 1.0f;
        glm::vec2 m_mouse{ -1.0f };
        glm::vec2 m_canvasSize{ 1.0f };
        glm::vec2 m_pressAt{ 0.0f };
        glm::mat4 m_viewProj{ 1.0f };
        SlotRef   m_drag;
        Grab      m_grab = Grab::None;
        SlotRef   m_drop;
        SlotTip   m_tip;
        bool      m_click        = false;
        bool      m_release      = false;
        bool      m_overUi       = false;
        bool      m_chestOpen    = false;
        bool      m_craftingOpen = false;
        int       m_craftTab     = 0;
        int       m_craftScroll  = 0;
        float     m_wheel        = 0.0f;

        std::optional<int> m_placing;
    };

}  // namespace NocInDan
