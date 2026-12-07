#include "UiLayer.hh"

#include <GLFW/glfw3.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <glm/gtc/constants.hpp>
#include <optional>
#include <string>
#include <tuple>
#include <utility>

#include "../components/TiltedCameraComponent.hh"
#include "../data/Catalogs.hh"
#include "../movement/Locomotion.hh"
#include "../scenes/InGameScene.hh"
#include "../scripts/ChestScript.hh"
#include "../scripts/MobScript.hh"
#include "../scripts/PickupScript.hh"
#include "../scripts/PlayerScript.hh"
#include "../survival/Survival.hh"
#include "../time/GameCalendar.hh"
#include "../time/WorldClock.hh"
#include "Tomos/core/app/TApplication.hh"
#include "Tomos/core/events/mouse/TMouseEvent.hh"
#include "Tomos/core/input/TInput.hh"
#include "Tomos/core/layers/TSceneLayer.hh"
#include "Tomos/ui/TImGuiBackend.hh"
#include "Tomos/util/image/TImageLoad.hh"
#include "Tomos/util/logger/TLogger.hh"
#include "Tomos/util/memory/TArenaAllocator.hh"
#include "Tomos/util/memory/TFrameAllocator.hh"

namespace NocInDan
{
    namespace
    {
        constexpr std::array<std::string_view, static_cast<size_t>( HudTex::Count )> g_kHudNames{ "disc",       "ring",  "wedge",   "panel", "slot",
                                                                                                  "slot_frame", "heart", "stomach", "brain" };
        constexpr float                                                              g_kMaskRadius = 0.44f;

        constexpr glm::vec4 g_kInk( 0.08f, 0.06f, 0.05f, 1.0f );
        constexpr glm::vec4 g_kPaper( 0.95f, 0.91f, 0.82f, 1.0f );
        constexpr glm::vec4 g_kDim( 0.58f, 0.53f, 0.45f, 1.0f );
        constexpr glm::vec4 g_kPanelTint( 0.17f, 0.14f, 0.11f, 0.86f );
        constexpr glm::vec4 g_kSlotTint( 0.36f, 0.32f, 0.27f, 0.92f );
        constexpr glm::vec4 g_kEquipTint( 0.30f, 0.25f, 0.18f, 0.92f );
        constexpr glm::vec4 g_kBadgeBack( 0.11f, 0.09f, 0.07f, 0.9f );
        constexpr glm::vec4 g_kHealthFill( 0.72f, 0.16f, 0.14f, 1.0f );
        constexpr glm::vec4 g_kHitMob( 1.0f, 0.86f, 0.45f, 1.0f );
        constexpr glm::vec4 g_kHitPlayer( 0.95f, 0.25f, 0.2f, 1.0f );

        constexpr glm::vec4 g_kPlaceOk( 0.75f, 0.95f, 0.6f, 0.75f );
        constexpr glm::vec4 g_kPlaceBad( 0.95f, 0.35f, 0.3f, 0.45f );

        constexpr int   g_kCraftRows = 5;
        constexpr float g_kDragStart = 6.0f;
        constexpr float g_kHitLife   = 0.9f;
        constexpr float g_kHitRise   = 1.2f;
        constexpr float g_kPickPx    = 36.0f;
        constexpr float g_kPickRise  = 1.0f;

        template<typename... Args>
        std::string_view frameText( std::format_string<const Args&...> p_fmt, const Args&... p_args )
        {
            const size_t size = std::formatted_size( p_fmt, p_args... );
            char*        out  = Tomos::TFrameAllocator::get().arena().alloc<char>( size );
            std::format_to_n( out, static_cast<std::ptrdiff_t>( size ), p_fmt, p_args... );
            return { out, size };
        }

        glm::vec4 lighten( const glm::vec4& p_c ) { return { glm::min( glm::vec3( p_c ) * 1.4f, 1.0f ), p_c.a }; }
    }  // namespace

    UiLayer::UiLayer() : TUiLayer( std::make_unique<Tomos::TCanvasBackend>(), "HUD" )
    {
        m_input.setBlock( &Tomos::TImGuiBackend::ioBlocksGameInput );
        m_input.bindMouseButton( m_input.action( "Click" ), GLFW_MOUSE_BUTTON_LEFT );
        m_input.bindMouseButton( m_input.action( "Cancel" ), GLFW_MOUSE_BUTTON_RIGHT );
        m_input.bindKey( m_input.action( "Cancel" ), GLFW_KEY_ESCAPE );
        m_input.bindKey( m_input.action( "Close" ), GLFW_KEY_ESCAPE );
        m_input.bindKey( m_input.action( "Craft" ), GLFW_KEY_C );
    }

    Tomos::TCanvasBackend& UiLayer::canvasBackend() { return static_cast<Tomos::TCanvasBackend&>( backend() ); }

    void UiLayer::onAttach()
    {
        TUiLayer::onAttach();
        loadAssets();
    }

    void UiLayer::onDetach()
    {
        TUiLayer::onDetach();
        releaseAssets();
    }

    void UiLayer::onEvent( Tomos::TEvent& p_event )
    {
        TUiLayer::onEvent( p_event );
        if ( p_event.type() == Tomos::TMouseScrolledEvent::staticType() )
            m_wheel += static_cast<float>( static_cast<Tomos::TMouseScrolledEvent&>( p_event ).getYOffset() );
    }

    void UiLayer::releaseAssets()
    {
        m_font.reset();
        Tomos::TVkGpu* gpu     = Tomos::TApplication::get().gpu();
        auto           release = [ gpu ]( std::unique_ptr<Tomos::TVkImage>& p_img )
        {
            if ( p_img != nullptr && gpu != nullptr ) gpu->retire( std::move( *p_img ) );
            p_img.reset();
        };
        for ( auto& img : m_hud ) release( img );
        release( m_items );
    }

    void UiLayer::loadAssets()
    {
        Tomos::TVkGpu* gpu = Tomos::TApplication::get().gpu();
        if ( gpu == nullptr ) return;

        m_font = Tomos::TFont::load( *gpu, "assets/ui/fonts/CaveatBrush-Regular.ttf", 48.0f );
        if ( m_font == nullptr ) TLOG_WARN() << "[UiLayer] font load failed";

        for ( size_t i = 0; i < m_hud.size(); ++i )
            m_hud[ i ] = Tomos::createSampledImageFromFile( *gpu, std::format( "assets/ui/hud/{}.png", g_kHudNames[ i ] ) );
        m_items = Tomos::createSampledImageFromFile( *gpu, std::string( g_kItemSheet ) );
    }

    void UiLayer::panel( Tomos::TCanvas& p_canvas, HudTex p_tex, float p_x, float p_y, float p_w, float p_h, const glm::vec4& p_tint ) const
    {
        const float m = p_tex == HudTex::Panel ? 24.0f : 16.0f;
        p_canvas.nineSlice( tex( p_tex ), p_x, p_y, p_w, p_h, { m, m, m, m }, p_tint, px( 0.5f ) );
    }

    void UiLayer::label( Tomos::TCanvas& p_canvas, std::string_view p_text, float p_x, float p_y, float p_size, const glm::vec4& p_color ) const
    {
        if ( m_font == nullptr ) return;
        const float off = std::max( 1.0f, p_size * 0.06f );
        p_canvas.text( *m_font, p_text, p_x + off, p_y + off, p_size, glm::vec4( g_kInk.r, g_kInk.g, g_kInk.b, 0.85f * p_color.a ) );
        p_canvas.text( *m_font, p_text, p_x, p_y, p_size, p_color );
    }

    void UiLayer::drawBadge( Tomos::TCanvas& p_canvas, HudTex p_icon, float p_cx, float p_cy, float p_pct, float p_value, const glm::vec4& p_fill )
    {
        const float r    = px( 27.0f );
        const float quad = r / g_kMaskRadius;
        const float x    = p_cx - quad * 0.5f;
        const float y    = p_cy - quad * 0.5f;

        p_canvas.image( tex( HudTex::Disc ), x, y, quad, quad, g_kBadgeBack );
        p_canvas.image( tex( HudTex::Disc ), x, y + quad * ( 1.0f - p_pct ), quad, quad * p_pct, p_fill, { 0.0f, 1.0f - p_pct }, { 1.0f, 1.0f } );

        if ( hovered( p_cx - r, p_cy - r, r * 2.0f, r * 2.0f ) && m_font != nullptr )
        {
            const std::string_view value = frameText( "{}", static_cast<int>( std::round( p_value ) ) );
            const float            size  = px( 26.0f );
            label( p_canvas, value, p_cx - m_font->measure( value, size ) * 0.5f, p_cy - size * 0.55f, size, g_kPaper );
        }
        else
        {
            const float icon = r * 1.15f;
            p_canvas.image( tex( p_icon ), p_cx - icon * 0.5f, p_cy - icon * 0.5f, icon, icon, glm::vec4( g_kPaper.r, g_kPaper.g, g_kPaper.b, 0.9f ) );
        }
        p_canvas.image( tex( HudTex::Ring ), x, y, quad, quad, g_kInk );
    }

    void UiLayer::drawStats( Tomos::TCanvas& p_canvas, const Survival& p_survival, float p_cx, float p_top )
    {
        const float dx = px( 36.0f );
        const float dy = px( 60.0f );
        drawBadge( p_canvas, HudTex::Stomach, p_cx - dx, p_top, p_survival.m_hunger.fraction(), p_survival.m_hunger.m_currentValue,
                   glm::vec4( 0.85f, 0.55f, 0.16f, 1.0f ) );
        drawBadge( p_canvas, HudTex::Brain, p_cx + dx, p_top, p_survival.m_sanity.fraction(), p_survival.m_sanity.m_currentValue,
                   glm::vec4( 0.58f, 0.42f, 0.66f, 1.0f ) );
        drawBadge( p_canvas, HudTex::Heart, p_cx, p_top + dy, p_survival.m_health.fraction(), p_survival.m_health.m_currentValue, g_kHealthFill );
    }

    void UiLayer::drawClock( Tomos::TCanvas& p_canvas, const WorldClock& p_clock, float p_cx, float p_cy )
    {
        constexpr float kTau  = glm::two_pi<float>();
        const float     r     = px( 46.0f );
        const float     quad  = r / g_kMaskRadius;
        const ClockSegs segs  = GameCalendar::segsFor( p_clock.m_season );
        const float     slice = kTau / static_cast<float>( GameCalendar::g_kSegsPerDay );

        p_canvas.image( tex( HudTex::Disc ), p_cx - quad * 0.5f, p_cy - quad * 0.5f, quad, quad, g_kBadgeBack );
        for ( int i = 0; i < GameCalendar::g_kSegsPerDay; ++i )
        {
            const glm::vec4 color = i < segs.m_day                 ? glm::vec4( 0.93f, 0.76f, 0.30f, 1.0f )
                                    : i < segs.m_day + segs.m_dusk ? glm::vec4( 0.80f, 0.33f, 0.22f, 1.0f )
                                                                   : glm::vec4( 0.24f, 0.29f, 0.48f, 1.0f );
            p_canvas.imageRotated( tex( HudTex::Wedge ), p_cx, p_cy, quad * 0.97f, quad * 0.97f, ( static_cast<float>( i ) + 0.5f ) * slice, color );
        }

        const float angle = std::clamp( p_clock.m_timeOfDay, 0.0f, 1.0f ) * kTau;
        const float hand  = r * 0.82f;
        p_canvas.imageRotated( p_canvas.whiteTexture(), p_cx + std::sin( angle ) * hand * 0.5f, p_cy - std::cos( angle ) * hand * 0.5f, px( 3.5f ), hand, angle,
                               g_kInk );
        const float cap = px( 7.0f ) / g_kMaskRadius;
        p_canvas.image( tex( HudTex::Disc ), p_cx - cap * 0.5f, p_cy - cap * 0.5f, cap, cap, g_kInk );
        p_canvas.image( tex( HudTex::Ring ), p_cx - quad * 0.5f, p_cy - quad * 0.5f, quad, quad, g_kInk );

        if ( m_font == nullptr ) return;
        const std::string_view day  = frameText( "Day {}", p_clock.m_dayCount );
        const float            size = px( 22.0f );
        label( p_canvas, day, p_cx - m_font->measure( day, size ) * 0.5f, p_cy + r * 0.18f, size, g_kPaper );

        const std::string_view season =
                frameText( "{} {}  Y{}", GameCalendar::seasonName( p_clock.m_season ), GameCalendar::phaseName( p_clock.m_phase ), p_clock.m_year );
        const float small = px( 18.0f );
        label( p_canvas, season, p_cx - r - px( 10.0f ) - m_font->measure( season, small ), p_cy - small * 0.6f, small, g_kPaper );
    }

    void UiLayer::pollInput( const Tomos::TCanvas& p_canvas )
    {
        GLFWwindow* window = Tomos::TApplication::get().window().getNativeWindow();
        m_input.poll( window );

        int winW = 0;
        int winH = 0;
        glfwGetWindowSize( window, &winW, &winH );
        double mx = 0.0;
        double my = 0.0;
        Tomos::TInput::mousePosition( mx, my, window );
        const float toCanvas = winW > 0 ? p_canvas.width() / static_cast<float>( winW ) : 1.0f;
        m_mouse              = glm::vec2( static_cast<float>( mx ), static_cast<float>( my ) ) * toCanvas;
        m_scale              = std::max( 1.0f, p_canvas.height() / 720.0f );
        m_canvasSize         = { p_canvas.width(), p_canvas.height() };

        m_click   = m_input.pressed( "Click" );
        m_release = m_input.released( "Click" );
        m_drop    = {};
        m_tip     = {};
        m_overUi  = false;
        if ( m_grab == Grab::Pressed && glm::distance( m_mouse, m_pressAt ) > px( g_kDragStart ) ) m_grab = Grab::Dragging;

        if ( m_input.pressed( "Craft" ) ) m_craftingOpen = !m_craftingOpen;
        if ( m_input.pressed( "Close" ) ) m_craftingOpen = false;
        if ( m_input.pressed( "Cancel" ) ) m_placing.reset();
    }

    bool UiLayer::hovered( float p_x, float p_y, float p_w, float p_h ) const
    {
        return m_mouse.x >= p_x && m_mouse.x < p_x + p_w && m_mouse.y >= p_y && m_mouse.y < p_y + p_h;
    }

    bool UiLayer::clicked( float p_x, float p_y, float p_w, float p_h )
    {
        if ( !m_click || !hovered( p_x, p_y, p_w, p_h ) ) return false;
        m_click = false;
        return true;
    }

    void UiLayer::drawItemIcon( Tomos::TCanvas& p_canvas, std::string_view p_item, float p_x, float p_y, float p_size, const glm::vec4& p_tint )
    {
        const ItemDef* def = items().find( p_item );
        if ( def == nullptr || m_items == nullptr ) return;
        const UvRect uv = itemCellUv( def->m_icon );
        p_canvas.image( m_items.get(), p_x, p_y, p_size, p_size, p_tint, uv.m_min, uv.m_max );
    }

    std::string_view UiLayer::verbFor( const SlotRef& p_ref ) const
    {
        if ( p_ref.m_kind == SlotKind::Equip ) return "Unequip";
        if ( p_ref.m_kind == SlotKind::Chest ) return "Take";
        if ( m_chestOpen ) return "Store";
        const ItemDef* def = p_ref.m_slot->def();
        if ( def == nullptr ) return {};
        if ( def->m_kind == ItemKind::Structure ) return "Place";
        if ( def->m_equip != EquipSlot::None ) return "Equip";
        return def->m_kind == ItemKind::Food ? "Eat" : "";
    }

    void UiLayer::slotWidget( Tomos::TCanvas& p_canvas, float p_x, float p_y, float p_size, const SlotRef& p_ref, const glm::vec4& p_bg )
    {
        const InventorySlot& slot   = *p_ref.m_slot;
        const bool           hot    = hovered( p_x, p_y, p_size, p_size );
        const bool           lifted = m_grab == Grab::Dragging && m_drag.m_slot == p_ref.m_slot;
        const bool           chosen = p_ref.m_kind == SlotKind::Inventory && p_ref.m_index == m_placing;
        panel( p_canvas, HudTex::Slot, p_x, p_y, p_size, p_size, hot || chosen ? lighten( p_bg ) : p_bg );
        panel( p_canvas, HudTex::SlotFrame, p_x, p_y, p_size, p_size, chosen ? g_kPaper : g_kInk );

        if ( hot && m_release ) m_drop = p_ref;
        if ( slot.isEmpty() ) return;
        if ( hot )
        {
            if ( const ItemDef* def = slot.def() ) m_tip = { def->m_name, verbFor( p_ref ), { p_x + p_size * 0.5f, p_y } };
            if ( m_click )
            {
                m_drag    = p_ref;
                m_grab    = Grab::Pressed;
                m_pressAt = m_mouse;
                m_click   = false;
            }
        }
        if ( lifted ) return;

        const float inset = p_size * 0.1f;
        drawItemIcon( p_canvas, slot.m_item, p_x + inset, p_y + inset, p_size - inset * 2.0f );
        if ( m_font == nullptr || slot.m_amount <= 1 ) return;

        const std::string_view amount = frameText( "{}", slot.m_amount );
        const float            size   = px( 20.0f );
        label( p_canvas, amount, p_x + p_size - m_font->measure( amount, size ) - px( 5.0f ), p_y + p_size - size - px( 3.0f ), size, g_kPaper );
    }

    void UiLayer::drawTip( Tomos::TCanvas& p_canvas )
    {
        if ( m_tip.m_name.empty() || m_grab == Grab::Dragging || m_font == nullptr ) return;
        const std::string_view text = m_tip.m_verb.empty() ? m_tip.m_name : frameText( "{}  -  {}", m_tip.m_name, m_tip.m_verb );
        const float            size = px( 22.0f );
        const float            w    = m_font->measure( text, size ) + px( 24.0f );
        const float            h    = size + px( 16.0f );
        const float            x    = std::clamp( m_tip.m_at.x - w * 0.5f, 0.0f, p_canvas.width() - w );
        const float            y    = m_tip.m_at.y - h - px( 6.0f );
        panel( p_canvas, HudTex::Panel, x, y, w, h, g_kPanelTint );
        label( p_canvas, text, x + px( 12.0f ), y + px( 6.0f ), size, g_kPaper );
    }

    void UiLayer::activate( const SlotRef& p_ref, PlayerScript& p_player, ChestScript* p_chest )
    {
        Survival& survival = p_player.m_survival;
        switch ( p_ref.m_kind )
        {
            case SlotKind::Equip:
                survival.unequip( p_ref.m_equip );
                break;
            case SlotKind::Chest:
                survival.m_inventory.store( *p_ref.m_slot );
                break;
            case SlotKind::Inventory:
                if ( p_chest != nullptr )
                    p_chest->m_inventory.store( *p_ref.m_slot );
                else if ( const ItemDef* def = p_ref.m_slot->def(); def != nullptr && def->m_kind == ItemKind::Structure )
                    m_placing = m_placing == p_ref.m_index ? std::nullopt : std::optional( p_ref.m_index );
                else
                    survival.use( p_ref.m_index );
                break;
        }
    }

    void UiLayer::finishDrag( Tomos::TCanvas& p_canvas, PlayerScript& p_player, ChestScript* p_chest )
    {
        if ( m_grab == Grab::None ) return;
        const bool moved = m_grab == Grab::Dragging;
        if ( moved && !m_drag.m_slot->isEmpty() )
        {
            const float size = px( 44.0f );
            drawItemIcon( p_canvas, m_drag.m_slot->m_item, m_mouse.x - size * 0.5f, m_mouse.y - size * 0.5f, size );
        }
        if ( !m_release ) return;

        m_grab             = Grab::None;
        const SlotRef from = std::exchange( m_drag, {} );
        if ( from.m_slot->isEmpty() ) return;
        if ( !moved )
            activate( from, p_player, p_chest );
        else if ( m_drop.m_slot != nullptr )
            transfer( *from.m_slot, from.m_equip, *m_drop.m_slot, m_drop.m_equip );
        else if ( !m_overUi )
            p_player.drop( *from.m_slot );
    }

    void UiLayer::drawInventory( Tomos::TCanvas& p_canvas, PlayerScript& p_player )
    {
        constexpr std::array kEquip{ std::pair{ EquipSlot::Hand, "Hand" }, std::pair{ EquipSlot::Body, "Body" }, std::pair{ EquipSlot::Head, "Head" } };

        Survival&   survival = p_player.m_survival;
        Inventory&  inv      = survival.m_inventory;
        const float slot     = px( 48.0f );
        const float gap      = px( 4.0f );
        const float pad      = px( 6.0f );
        const float split    = px( 18.0f );
        const float cells    = static_cast<float>( inv.size() + static_cast<int>( kEquip.size() ) );
        const float barW     = cells * slot + ( cells - 2.0f ) * gap + split + pad * 2.0f;
        const float barH     = slot + pad * 2.0f;
        const float barX     = ( p_canvas.width() - barW ) * 0.5f;
        const float barY     = p_canvas.height() - barH - px( 12.0f );
        const float sy       = barY + pad;

        panel( p_canvas, HudTex::Panel, barX, barY, barW, barH, g_kPanelTint );
        m_overUi = m_overUi || hovered( barX, barY, barW, barH );

        for ( int i = 0; i < inv.size(); ++i )
            slotWidget( p_canvas, barX + pad + static_cast<float>( i ) * ( slot + gap ), sy, slot, { &inv.slot( i ), SlotKind::Inventory, i }, g_kSlotTint );

        const float equipX = barX + pad + static_cast<float>( inv.size() ) * ( slot + gap ) - gap + split;
        for ( size_t i = 0; i < kEquip.size(); ++i )
        {
            const auto& [ which, name ] = kEquip[ i ];
            const float    sx           = equipX + static_cast<float>( i ) * ( slot + gap );
            InventorySlot& worn         = *survival.m_equipment.slot( which );
            slotWidget( p_canvas, sx, sy, slot, { &worn, SlotKind::Equip, 0, which }, g_kEquipTint );

            if ( !worn.isEmpty() || m_font == nullptr ) continue;
            const float size = px( 17.0f );
            p_canvas.text( *m_font, name, sx + ( slot - m_font->measure( name, size ) ) * 0.5f, sy + ( slot - size ) * 0.5f, size, g_kDim );
        }
    }

    void UiLayer::drawChest( Tomos::TCanvas& p_canvas, ChestScript& p_chest )
    {
        constexpr int kCols = 3;

        Inventory&  inv    = p_chest.m_inventory;
        const int   rows   = ( inv.size() + kCols - 1 ) / kCols;
        const float slot   = px( 48.0f );
        const float gap    = px( 4.0f );
        const float pad    = px( 8.0f );
        const float titleH = px( 30.0f );
        const float w      = static_cast<float>( kCols ) * ( slot + gap ) - gap + pad * 2.0f;
        const float h      = titleH + static_cast<float>( rows ) * ( slot + gap ) - gap + pad * 2.0f;
        const float x      = ( p_canvas.width() - w ) * 0.5f;
        const float y      = p_canvas.height() - px( 150.0f ) - h;

        panel( p_canvas, HudTex::Panel, x, y, w, h, g_kPanelTint );
        m_overUi = m_overUi || hovered( x, y, w, h );
        label( p_canvas, "Chest", x + pad, y + pad * 0.5f, px( 24.0f ), g_kPaper );

        for ( int i = 0; i < inv.size(); ++i )
            slotWidget( p_canvas, x + pad + static_cast<float>( i % kCols ) * ( slot + gap ),
                        y + pad + titleH + static_cast<float>( i / kCols ) * ( slot + gap ), slot, { &inv.slot( i ), SlotKind::Chest, i }, g_kSlotTint );
    }

    void UiLayer::drawCrafting( Tomos::TCanvas& p_canvas, PlayerScript& p_player )
    {
        const float tabW   = px( 110.0f );
        const float tabH   = px( 38.0f );
        const float listW  = px( 340.0f );
        const float rowH   = px( 66.0f );
        const float pad    = px( 8.0f );
        const float x      = px( 20.0f );
        const float titleH = px( 36.0f );
        const float tabsH  = static_cast<float>( g_kCraftTabs.size() ) * ( tabH + pad ) - pad;

        Tomos::TArenaVector<const RecipeDef*> list{ Tomos::TArenaAllocator<const RecipeDef*>( Tomos::TFrameAllocator::get().arena() ) };
        for ( const auto& [ id, recipe ] : recipes().all() )
            if ( recipe.m_tab == g_kCraftTabs[ static_cast<size_t>( m_craftTab ) ].m_id ) list.push_back( &recipe );
        std::ranges::sort( list, {}, &RecipeDef::m_id );

        const float listH = std::max( tabsH, static_cast<float>( g_kCraftRows ) * ( rowH + pad ) - pad );
        const float y     = ( p_canvas.height() - listH - titleH ) * 0.5f;
        const float top   = y + titleH;
        const float lx    = x + tabW + pad;
        const int   rows  = static_cast<int>( list.size() );

        if ( hovered( lx, top, listW, listH ) ) m_craftScroll -= static_cast<int>( std::round( m_wheel ) );
        m_craftScroll = std::clamp( m_craftScroll, 0, std::max( 0, rows - g_kCraftRows ) );

        const glm::vec4 frame( x - pad * 1.5f, y - pad, tabW + listW + pad * 4.0f, listH + titleH + pad * 2.5f );
        panel( p_canvas, HudTex::Panel, frame.x, frame.y, frame.z, frame.w, g_kPanelTint );
        m_overUi = m_overUi || hovered( frame.x, frame.y, frame.z, frame.w );
        label( p_canvas, "Crafting", x, y - px( 2.0f ), px( 28.0f ), g_kPaper );

        for ( size_t i = 0; i < g_kCraftTabs.size(); ++i )
        {
            const float ty     = top + static_cast<float>( i ) * ( tabH + pad );
            const bool  active = static_cast<int>( i ) == m_craftTab;
            const bool  hot    = hovered( x, ty, tabW, tabH );
            panel( p_canvas, HudTex::Slot, x, ty, tabW, tabH, active ? g_kEquipTint : hot ? lighten( g_kSlotTint ) : g_kSlotTint );
            panel( p_canvas, HudTex::SlotFrame, x, ty, tabW, tabH, g_kInk );
            label( p_canvas, g_kCraftTabs[ i ].m_label, x + px( 12.0f ), ty + ( tabH - px( 24.0f ) ) * 0.5f, px( 24.0f ), active || hot ? g_kPaper : g_kDim );
            if ( !clicked( x, ty, tabW, tabH ) ) continue;
            m_craftTab    = static_cast<int>( i );
            m_craftScroll = 0;
        }

        if ( rows > g_kCraftRows )
        {
            const float barX = lx + listW + pad * 0.4f;
            const float barW = px( 4.0f );
            p_canvas.image( p_canvas.whiteTexture(), barX, top, barW, listH, g_kBadgeBack );
            p_canvas.image( p_canvas.whiteTexture(), barX, top + listH * static_cast<float>( m_craftScroll ) / static_cast<float>( rows ), barW,
                            listH * static_cast<float>( g_kCraftRows ) / static_cast<float>( rows ), g_kDim );
        }

        for ( int i = m_craftScroll; i < std::min( rows, m_craftScroll + g_kCraftRows ); ++i )
        {
            const RecipeDef& recipe = *list[ static_cast<size_t>( i ) ];
            const ItemDef*   out    = items().find( recipe.m_id );
            const float      ry     = top + static_cast<float>( i - m_craftScroll ) * ( rowH + pad );
            const bool       can    = p_player.m_survival.canCraft( recipe );
            const bool       hot    = hovered( lx, ry, listW, rowH );
            panel( p_canvas, HudTex::Slot, lx, ry, listW, rowH, hot && can ? lighten( g_kSlotTint ) : g_kSlotTint );
            panel( p_canvas, HudTex::SlotFrame, lx, ry, listW, rowH, g_kInk );

            const float icon = rowH - pad * 2.0f;
            drawItemIcon( p_canvas, recipe.m_id, lx + pad, ry + pad, icon );
            if ( out != nullptr )
                label( p_canvas, recipe.m_amount > 1 ? frameText( "{} x{}", out->m_name, recipe.m_amount ) : std::string_view( out->m_name ),
                       lx + icon + pad * 2.0f, ry + pad * 0.5f, px( 22.0f ), can ? g_kPaper : g_kDim );

            float       ix  = lx + icon + pad * 2.0f;
            const float ing = px( 22.0f );
            for ( const Ingredient& in : recipe.m_ingredients )
            {
                const int have = p_player.m_survival.m_inventory.count( in.m_item );
                drawItemIcon( p_canvas, in.m_item, ix, ry + rowH - ing - pad, ing );
                ix += ing + px( 2.0f );
                if ( m_font == nullptr ) continue;

                const std::string_view count = frameText( "{}/{}", have, in.m_amount );
                const float            size  = px( 18.0f );
                label( p_canvas, count, ix, ry + rowH - pad - ( ing + size ) * 0.5f, size,
                       have >= in.m_amount ? glm::vec4( 0.55f, 0.82f, 0.38f, 1.0f ) : glm::vec4( 0.92f, 0.38f, 0.30f, 1.0f ) );
                ix += m_font->measure( count, size ) + px( 12.0f );
            }

            if ( can && clicked( lx, ry, listW, rowH ) ) p_player.craft( recipe );
        }
    }

    void UiLayer::drawWorldMarks( Tomos::TCanvas& p_canvas, InGameScene& p_game, float p_dt )
    {
        const float barW   = px( 46.0f );
        const float barH   = px( 6.0f );
        const float border = px( 1.5f );
        for ( const MobScript* mob : p_game.m_mobs )
        {
            if ( mob->dead() || mob->m_health.m_currentValue >= mob->m_health.m_maxValue ) continue;
            const std::optional<glm::vec2> at = toScreen( mob->top() );
            if ( !at ) continue;
            const float x = at->x - barW * 0.5f;
            const float y = at->y - barH;
            p_canvas.image( p_canvas.whiteTexture(), x - border, y - border, barW + border * 2.0f, barH + border * 2.0f, g_kInk );
            p_canvas.image( p_canvas.whiteTexture(), x, y, barW * mob->m_health.fraction(), barH, g_kHealthFill );
        }

        for ( HitMarker& hit : p_game.m_hits )
        {
            hit.m_age += p_dt;
            const float                    t  = std::min( hit.m_age / g_kHitLife, 1.0f );
            const std::optional<glm::vec2> at = toScreen( hit.m_pos + glm::vec3( 0.0f, t * g_kHitRise, 0.0f ) );
            if ( !at || m_font == nullptr ) continue;
            const std::string_view text  = frameText( "-{}", static_cast<int>( std::round( hit.m_amount ) ) );
            const float            size  = px( hit.m_player ? 30.0f : 26.0f );
            const glm::vec4        color = hit.m_player ? g_kHitPlayer : g_kHitMob;
            label( p_canvas, text, at->x - m_font->measure( text, size ) * 0.5f, at->y - size, size, glm::vec4( glm::vec3( color ), 1.0f - t * t ) );
        }
        std::erase_if( p_game.m_hits, []( const HitMarker& p_hit ) { return p_hit.m_age >= g_kHitLife; } );

        if ( const float dark = std::min( p_game.m_player->m_dark / g_kDarkKill, 1.0f ); dark > 0.0f )
        {
            p_canvas.image( p_canvas.whiteTexture(), 0.0f, 0.0f, p_canvas.width(), p_canvas.height(), glm::vec4( 0.0f, 0.0f, 0.0f, 0.8f * dark ) );
            constexpr std::string_view kLurk = "Something lurks in the dark...";
            const float                size  = px( 40.0f );
            if ( m_font != nullptr )
                label( p_canvas, kLurk, ( p_canvas.width() - m_font->measure( kLurk, size ) ) * 0.5f, p_canvas.height() * 0.3f, size,
                       glm::vec4( glm::vec3( g_kHitPlayer ), dark ) );
        }

        const float banner = p_game.m_player->m_deathBanner;
        if ( banner <= 0.0f || m_font == nullptr ) return;
        constexpr std::string_view kDied = "You died";
        const float                size  = px( 64.0f );
        label( p_canvas, kDied, ( p_canvas.width() - m_font->measure( kDied, size ) ) * 0.5f, p_canvas.height() * 0.35f, size,
               glm::vec4( glm::vec3( g_kHitPlayer ), std::min( banner, 1.0f ) ) );
    }

    void UiLayer::updateView( PlayerScript& p_player, const Tomos::TCanvas& p_canvas )
    {
        Tomos::TSceneNode*     camNode = p_player.cameraNode();
        TiltedCameraComponent* cam     = camNode != nullptr ? camNode->findComponent<TiltedCameraComponent>() : nullptr;
        if ( cam != nullptr && p_canvas.height() > 0.0f )
            m_viewProj = cam->projMatrix( p_canvas.width() / p_canvas.height() ) * glm::inverse( camNode->worldMatrix() );
    }

    std::optional<glm::vec2> UiLayer::toScreen( const glm::vec3& p_world ) const
    {
        const glm::vec4 clip = m_viewProj * glm::vec4( p_world, 1.0f );
        if ( clip.w <= 0.0f ) return std::nullopt;
        return ( glm::vec2( clip ) / clip.w * 0.5f + 0.5f ) * m_canvasSize;
    }

    std::optional<glm::vec3> UiLayer::mouseGround() const
    {
        const glm::mat4 inv  = glm::inverse( m_viewProj );
        const glm::vec2 ndc  = m_mouse / m_canvasSize * 2.0f - 1.0f;
        const glm::vec4 near = inv * glm::vec4( ndc, 0.0f, 1.0f );
        const glm::vec4 far  = inv * glm::vec4( ndc, 1.0f, 1.0f );
        const glm::vec3 a    = glm::vec3( near ) / near.w;
        const glm::vec3 b    = glm::vec3( far ) / far.w;
        if ( std::abs( b.y - a.y ) < 1e-6f ) return std::nullopt;
        return a + ( b - a ) * ( -a.y / ( b.y - a.y ) );
    }

    void UiLayer::drawPlacement( Tomos::TCanvas& p_canvas, PlayerScript& p_player )
    {
        if ( !m_placing ) return;
        const InventorySlot& slot = p_player.m_survival.m_inventory.slot( *m_placing );
        const ItemDef*       def  = slot.def();
        if ( def == nullptr || def->m_kind != ItemKind::Structure )
        {
            m_placing.reset();
            return;
        }

        const glm::vec3  pos = p_player.node().worldPosition();
        const glm::ivec2 centre( glm::round( glm::vec2( pos.x, pos.z ) / g_kPlaceGrid ) );
        const int        reach = static_cast<int>( std::ceil( g_kPlaceRange / g_kPlaceGrid ) );
        const float      dot   = px( 9.0f );
        for ( int dz = -reach; dz <= reach; ++dz )
        {
            for ( int dx = -reach; dx <= reach; ++dx )
            {
                const glm::vec3 point( static_cast<float>( centre.x + dx ) * g_kPlaceGrid, 0.0f, static_cast<float>( centre.y + dz ) * g_kPlaceGrid );
                if ( glm::distance( flat( point ), flat( pos ) ) > g_kPlaceRange ) continue;
                if ( const std::optional<glm::vec2> at = toScreen( point ) )
                    p_canvas.image( tex( HudTex::Disc ), at->x - dot * 0.5f, at->y - dot * 0.5f, dot, dot,
                                    p_player.canPlace( point ) ? g_kPlaceOk : g_kPlaceBad );
            }
        }

        const std::optional<glm::vec3> ground = mouseGround();
        if ( !ground || m_overUi ) return;
        const glm::vec3 snap( std::round( ground->x / g_kPlaceGrid ) * g_kPlaceGrid, 0.0f, std::round( ground->z / g_kPlaceGrid ) * g_kPlaceGrid );
        const bool      ok                = p_player.canPlace( snap );
        const std::optional<glm::vec2> at = toScreen( snap );
        if ( !at ) return;

        const float ring = px( 34.0f );
        const float icon = px( 72.0f );
        p_canvas.image( tex( HudTex::Ring ), at->x - ring * 0.5f, at->y - ring * 0.5f, ring, ring, ok ? g_kPlaceOk : g_kPlaceBad );
        drawItemIcon( p_canvas, slot.m_item, at->x - icon * 0.5f, at->y - icon * 0.85f, icon,
                      ok ? glm::vec4( 1.0f, 1.0f, 1.0f, 0.75f ) : glm::vec4( 1.0f, 0.45f, 0.4f, 0.55f ) );
        if ( ok && m_click && p_player.place( *m_placing, snap ) ) m_click = false;
    }

    void UiLayer::hoverWorld( InGameScene& p_game, PlayerScript& p_player )
    {
        if ( m_overUi || m_placing || m_grab != Grab::None ) return;
        float      best = px( g_kPickPx );
        const auto near = [ & ]( const glm::vec3& p_foot, const glm::vec3& p_top )
        {
            const std::optional<glm::vec2> a = toScreen( p_foot );
            const std::optional<glm::vec2> b = toScreen( p_top );
            if ( !a || !b ) return false;
            const glm::vec2 ab = *b - *a;
            const float     t  = std::clamp( glm::dot( m_mouse - *a, ab ) / std::max( glm::dot( ab, ab ), 1e-6f ), 0.0f, 1.0f );
            const float     d  = glm::distance( m_mouse, *a + ab * t );
            if ( d >= best ) return false;
            best = d;
            return true;
        };
        const auto rise = []( const Tomos::TSceneNode& p_node ) { return p_node.worldPosition() + glm::vec3( 0.0f, g_kPickRise, 0.0f ); };

        PickupScript* pickup = nullptr;
        ChestScript*  chest  = nullptr;
        MobScript*    mob    = nullptr;
        for ( PickupScript* s : p_game.m_pickups )
            if ( s->m_amount > 0 && near( s->node().worldPosition(), rise( s->node() ) ) ) pickup = s;
        for ( ChestScript* s : p_game.m_chests )
            if ( near( s->node().worldPosition(), rise( s->node() ) ) ) std::tie( pickup, chest ) = std::tuple( nullptr, s );
        for ( MobScript* s : p_game.m_mobs )
            if ( !s->dead() && near( s->node().worldPosition(), s->top() ) ) std::tie( pickup, chest, mob ) = std::tuple( nullptr, nullptr, s );

        const ItemDef* item = pickup != nullptr ? items().find( pickup->m_item ) : nullptr;
        if ( item != nullptr )
            m_tip = { item->m_name, "Pick up", m_mouse };
        else if ( chest != nullptr )
            m_tip = { "Chest", p_game.m_openChest == chest ? "Close" : "Open", m_mouse };
        else if ( mob != nullptr )
            m_tip = { mob->name(), "Attack", m_mouse };

        if ( !m_click ) return;
        m_click = false;
        if ( pickup != nullptr || chest != nullptr || mob != nullptr )
            p_player.seek( pickup, chest, mob );
        else if ( const std::optional<glm::vec3> ground = mouseGround() )
            p_player.walkTo( *ground );
    }

    void UiLayer::onUi( float p_dt )
    {
        Tomos::TCanvas& canvas = canvasBackend().canvas();
        if ( !canvas.recording() ) return;

        auto* game = dynamic_cast<InGameScene*>( &Tomos::TSceneLayer::scene() );
        if ( game == nullptr ) return;
        pollInput( canvas );

        PlayerScript* player = game->m_player;
        if ( player != nullptr )
        {
            updateView( *player, canvas );
            drawWorldMarks( canvas, *game, p_dt );
        }

        const float hudX   = canvas.width() - px( 76.0f );
        const float clockY = px( 62.0f );
        if ( const WorldClock* clock = game->clock() ) drawClock( canvas, *clock, hudX, clockY );
        if ( const Survival* survival = game->survival() ) drawStats( canvas, *survival, hudX, clockY + px( 88.0f ) );

        if ( player != nullptr )
        {
            ChestScript* chest = game->m_openChest;
            m_chestOpen        = chest != nullptr;
            if ( m_craftingOpen ) drawCrafting( canvas, *player );
            if ( chest != nullptr ) drawChest( canvas, *chest );
            drawInventory( canvas, *player );
            drawPlacement( canvas, *player );
            hoverWorld( *game, *player );
            drawTip( canvas );
            finishDrag( canvas, *player, chest );
        }
        m_wheel = 0.0f;
    }
}  // namespace NocInDan
