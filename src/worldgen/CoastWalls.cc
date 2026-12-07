#include "CoastWalls.hh"

#include <algorithm>
#include <cstdint>

#include "CellRects.hh"
#include "Noise.hh"

namespace NocInDan
{
    namespace
    {
        constexpr float g_kShoreRamp   = 0.35f;
        constexpr float g_kShoreWobble = 0.55f;
        constexpr float g_kShoreBias   = 0.25f;
        constexpr float g_kLandFloor   = 0.05f;
        constexpr int   g_kWallSteps   = 8;

        float wobble( glm::vec2 p_uv )
        {
            const auto octave = [ & ]( float p_freq ) { return Noise::valueNoise2( p_uv.x * p_freq, p_uv.y * p_freq, 0u ); };
            return octave( 2.3f ) * 0.55f + octave( 7.1f ) * 0.3f + octave( 19.3f ) * 0.15f - 0.5f;
        }

        float shore( const WorldMap& p_w, glm::vec2 p_uv )
        {
            const glm::vec2  p = p_uv - 0.5f;
            const glm::ivec2 base( glm::floor( p ) );
            const glm::vec2  f = glm::smoothstep( glm::vec2( 0.5f - g_kShoreRamp ), glm::vec2( 0.5f + g_kShoreRamp ), p - glm::vec2( base ) );
            float            l[ 4 ];
            float            near = 1.0f;
            for ( int k = 0; k < 4; ++k )
            {
                const glm::ivec2 cell = base + glm::ivec2( k & 1, k >> 1 );
                l[ k ]                = p_w.landAt( cell.x, cell.y ) ? 1.0f : 0.0f;
                if ( l[ k ] > 0.0f ) near = std::min( near, glm::length( glm::max( glm::abs( p_uv - glm::vec2( cell ) - 0.5f ) - 0.5f, 0.0f ) ) );
            }
            const float blend = glm::mix( glm::mix( l[ 0 ], l[ 1 ], f.x ), glm::mix( l[ 2 ], l[ 3 ], f.x ), f.y );
            return std::max( blend - 0.5f + g_kShoreBias * glm::smoothstep( 0.0f, 0.25f, blend ) + wobble( p_uv ) * g_kShoreWobble,
                             g_kLandFloor - near * 2.0f );
        }
    }  // namespace

    std::vector<WallBox> buildCoastWalls( const WorldMap& p_world )
    {
        std::vector<WallBox> walls;

        const int   w    = p_world.m_width;
        const int   h    = p_world.m_height;
        const int   sw   = w * g_kWallSteps;
        const int   sh   = h * g_kWallSteps;
        const float step = p_world.m_cellSize / static_cast<float>( g_kWallSteps );
        const float mapW = p_world.worldWidth();
        const float mapD = p_world.worldDepth();

        auto mixed = [ & ]( int p_x, int p_y )
        {
            const bool land = p_world.landAt( p_x, p_y );
            for ( int dy = -1; dy <= 1; ++dy )
                for ( int dx = -1; dx <= 1; ++dx )
                    if ( p_world.landAt( p_x + dx, p_y + dy ) != land ) return true;
            return false;
        };

        std::vector<uint8_t> land( static_cast<size_t>( sw ) * static_cast<size_t>( sh ), 0 );
        for ( int cy = 0; cy < h; ++cy )
        {
            for ( int cx = 0; cx < w; ++cx )
            {
                const bool coast = mixed( cx, cy );
                const bool solid = p_world.landAt( cx, cy );
                for ( int y = cy * g_kWallSteps; y < ( cy + 1 ) * g_kWallSteps; ++y )
                    for ( int x = cx * g_kWallSteps; x < ( cx + 1 ) * g_kWallSteps; ++x )
                        land[ static_cast<size_t>( y ) * static_cast<size_t>( sw ) + static_cast<size_t>( x ) ] =
                                coast ? shore( p_world, ( glm::vec2( x, y ) + 0.5f ) / static_cast<float>( g_kWallSteps ) ) >= 0.0f : solid;
            }
        }

        auto landSub = [ & ]( int p_x, int p_y )
        {
            return p_x >= 0 && p_y >= 0 && p_x < sw && p_y < sh &&
                   land[ static_cast<size_t>( p_y ) * static_cast<size_t>( sw ) + static_cast<size_t>( p_x ) ] != 0;
        };
        auto isWall = [ & ]( int p_x, int p_y )
        {
            if ( landSub( p_x, p_y ) ) return false;
            for ( int dy = -1; dy <= 1; ++dy )
                for ( int dx = -1; dx <= 1; ++dx )
                    if ( landSub( p_x + dx, p_y + dy ) ) return true;
            return false;
        };

        for ( const CellRect& r : mergeCellRects( sw, sh, isWall ) )
        {
            const glm::vec2 lo( static_cast<float>( r.m_x0 ), static_cast<float>( r.m_y0 ) );
            const glm::vec2 hi( static_cast<float>( r.m_x1 + 1 ), static_cast<float>( r.m_y1 + 1 ) );
            walls.push_back( { ( lo + hi ) * 0.5f * step - glm::vec2( mapW, mapD ) * 0.5f, ( hi - lo ) * step } );
        }

        auto edgeHasLand = [ & ]( bool p_horizontal, int p_fixed )
        {
            const int n = p_horizontal ? w : h;
            for ( int i = 0; i < n; ++i )
                if ( p_horizontal ? p_world.landAt( i, p_fixed ) : p_world.landAt( p_fixed, i ) ) return true;
            return false;
        };
        const float s = p_world.m_cellSize;
        if ( edgeHasLand( true, 0 ) ) walls.push_back( { { 0.0f, -0.5f * ( mapD + s ) }, { mapW + 2.0f * s, s } } );
        if ( edgeHasLand( true, h - 1 ) ) walls.push_back( { { 0.0f, 0.5f * ( mapD + s ) }, { mapW + 2.0f * s, s } } );
        if ( edgeHasLand( false, 0 ) ) walls.push_back( { { -0.5f * ( mapW + s ), 0.0f }, { s, mapD } } );
        if ( edgeHasLand( false, w - 1 ) ) walls.push_back( { { 0.5f * ( mapW + s ), 0.0f }, { s, mapD } } );
        return walls;
    }
}  // namespace NocInDan
