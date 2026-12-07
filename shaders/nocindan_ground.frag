#version 450
#extension GL_EXT_nonuniform_qualifier : require

// Grid ground: blends the layers of the four cells around a fragment (bilinear, then by
// brightness). UVs are cell coordinates. Layer table and cell ids come from binding 5,
// textures from the bindless table (set 2).

#include "common/mesh_shading.glsl"

const uint k_maxGroundLayers = 32u;

struct GroundLayer
{
    vec4  tint;
    uint  texSlot;
    float uvScale;
    float roughness;
    uint  blend;  // 0 = never blended into neighbours
};

layout( std430, set = 1, binding = 5 ) readonly buffer GroundData
{
    uint        width;
    uint        height;
    uint        oceanLayer;
    uint        cliffSlot;
    GroundLayer layers[ k_maxGroundLayers ];
    uint        ids[];  // four u8 ids per uint, row-major
} ground;

layout( set = 2, binding = 0 ) uniform sampler2D tTextures[];

const float k_heightInfluence = 0.5;   // how much layer brightness breaks up the blend
const float k_blendDepth      = 0.12;  // softness of the transition between layers

const float k_shoreRamp    = 0.35;
const float k_shoreWobble  = 0.55;
const float k_shoreBias    = 0.25;
const float k_landFloor    = 0.05;
const float k_inkWidth     = 0.007;
const float k_rimWidth     = 0.06;
const float k_lipDepth     = 0.08;
const float k_lipSteps     = 6.0;
const float k_shallowWidth = 0.22;
const float k_cliffAspect  = 21.0;
const float k_cliffTop     = 0.06;

const vec3 k_ink         = vec3( 0.018, 0.014, 0.010 );
const vec3 k_shallowTint = vec3( 0.07, 0.13, 0.13 );

uint cellId( ivec2 p_cell )
{
    if ( p_cell.x < 0 || p_cell.y < 0 || p_cell.x >= int( ground.width ) || p_cell.y >= int( ground.height ) ) return 0u;
    const uint i = uint( p_cell.y ) * ground.width + uint( p_cell.x );
    return ( ground.ids[ i >> 2u ] >> ( ( i & 3u ) * 8u ) ) & 0xFFu;
}

bool isLand( uint p_id ) { return p_id < k_maxGroundLayers && ground.layers[ p_id ].blend != 0u; }

float hash( vec2 p_p )
{
    const uvec2 q = uvec2( ivec2( p_p ) );
    const uint  h = ( q.x * 374761393u ) ^ ( q.y * 668265263u );
    const uint  m = ( h ^ ( h >> 13u ) ) * 1274126177u;
    return float( ( m ^ ( m >> 16u ) ) & 0x00FFFFFFu ) / 16777215.0;
}

float valueNoise( vec2 p_p )
{
    const vec2 i = floor( p_p );
    const vec2 f = p_p - i;
    const vec2 u = f * f * ( 3.0 - 2.0 * f );
    return mix( mix( hash( i ), hash( i + vec2( 1.0, 0.0 ) ), u.x ), mix( hash( i + vec2( 0.0, 1.0 ) ), hash( i + vec2( 1.0, 1.0 ) ), u.x ), u.y );
}

float wobble( vec2 p_uv ) { return valueNoise( p_uv * 2.3 ) * 0.55 + valueNoise( p_uv * 7.1 ) * 0.3 + valueNoise( p_uv * 19.3 ) * 0.15 - 0.5; }

float coastWeight( vec2 p_uv ) { return mix( 0.3, 1.7, valueNoise( p_uv * 4.3 + 17.0 ) ); }

float shore( vec2 p_uv )
{
    const vec2  p     = p_uv - 0.5;
    const ivec2 base  = ivec2( floor( p ) );
    const vec2  f     = smoothstep( 0.5 - k_shoreRamp, 0.5 + k_shoreRamp, p - vec2( base ) );
    float       l[ 4 ];
    float       near = 1.0;
    for ( int k = 0; k < 4; ++k )
    {
        const ivec2 cell = base + ivec2( k & 1, k >> 1 );
        l[ k ]           = isLand( cellId( cell ) ) ? 1.0 : 0.0;
        if ( l[ k ] > 0.0 ) near = min( near, length( max( abs( p_uv - vec2( cell ) - 0.5 ) - 0.5, 0.0 ) ) );
    }
    const float blend = mix( mix( l[ 0 ], l[ 1 ], f.x ), mix( l[ 2 ], l[ 3 ], f.x ), f.y );
    return max( blend - 0.5 + k_shoreBias * smoothstep( 0.0, 0.25, blend ) + wobble( p_uv ) * k_shoreWobble, k_landFloor - near * 2.0 );
}

bool nearLand( vec2 p_uv )
{
    const ivec2 base = ivec2( floor( p_uv - 0.5 ) );
    return isLand( cellId( base ) ) || isLand( cellId( base + ivec2( 1, 0 ) ) ) || isLand( cellId( base + ivec2( 0, 1 ) ) ) ||
           isLand( cellId( base + ivec2( 1, 1 ) ) );
}

vec3 landAlbedo( vec2 p_dx, vec2 p_dy, out float p_rough )
{
    const vec2  p    = vUV - 0.5;
    const ivec2 base = ivec2( floor( p ) );
    const vec2  f    = p - vec2( base );

    uint  id[ 4 ];
    float w[ 4 ];
    int   n = 0;
    for ( int k = 0; k < 4; ++k )
    {
        const ivec2 o   = ivec2( k & 1, k >> 1 );
        const uint  cid = cellId( base + o );
        const float cw  = ( o.x == 1 ? f.x : 1.0 - f.x ) * ( o.y == 1 ? f.y : 1.0 - f.y );
        if ( !isLand( cid ) || cw <= 0.0 ) continue;

        int j = 0;
        while ( j < n && id[ j ] != cid ) ++j;
        if ( j == n )
        {
            id[ n ] = cid;
            w[ n ]  = 0.0;
            ++n;
        }
        w[ j ] += cw;
    }

    vec3  c[ 4 ];
    float s[ 4 ];
    float top = 0.0;
    for ( int j = 0; j < n; ++j )
    {
        const GroundLayer layer = ground.layers[ id[ j ] ];
        const float       uvs   = layer.uvScale;
        c[ j ] = textureGrad( tTextures[ nonuniformEXT( layer.texSlot ) ], vUV * uvs, p_dx * uvs, p_dy * uvs ).rgb * layer.tint.rgb;
        s[ j ] = w[ j ] + dot( c[ j ], vec3( 0.299, 0.587, 0.114 ) ) * k_heightInfluence;
        top    = max( top, s[ j ] );
    }

    vec3  albedo = vec3( 0.0 );
    float sum    = 0.0;
    p_rough      = 0.0;
    for ( int j = 0; j < n; ++j )
    {
        const float b = max( s[ j ] - ( top - k_blendDepth ), 0.0 );
        albedo += c[ j ] * b;
        p_rough += ground.layers[ id[ j ] ].roughness * b;
        sum += b;
    }
    if ( sum <= 0.0 ) return vec3( 0.0 );
    p_rough /= sum;
    return albedo / sum;
}

vec3 waterAlbedo( vec2 p_dx, vec2 p_dy )
{
    const GroundLayer layer = ground.layers[ ground.oceanLayer ];
    const float       uvs   = layer.uvScale;
    const vec2        drift = vec2( scene.time * 0.006, sin( scene.time * 0.15 ) * 0.01 );
    return textureGrad( tTextures[ nonuniformEXT( layer.texSlot ) ], ( vUV + drift ) * uvs, p_dx * uvs, p_dy * uvs ).rgb * layer.tint.rgb;
}

vec4 cliffFace( vec2 p_rim, float p_lip, float p_depth, vec2 p_toCamera, vec2 p_dx, vec2 p_dy )
{
    const float e = 0.04;
    const vec2  g = vec2( shore( p_rim + vec2( e, 0.0 ) ) - shore( p_rim - vec2( e, 0.0 ) ), shore( p_rim + vec2( 0.0, e ) ) - shore( p_rim - vec2( 0.0, e ) ) );
    vec2        w = g * g;
    w *= w;
    w /= max( w.x + w.y, 1e-8 );

    const float uScale = 1.0 / ( p_depth * k_cliffAspect );
    const float vSpan  = 1.0 - k_cliffTop;
    const float v      = k_cliffTop + min( p_lip, 0.98 ) * vSpan;
    const float dvx    = dot( p_dx, p_toCamera ) / p_depth * vSpan;
    const float dvy    = dot( p_dy, p_toCamera ) / p_depth * vSpan;

    vec4 c = vec4( 0.0 );
    if ( w.x > 0.0 )
        c += w.x * textureGrad( tTextures[ nonuniformEXT( ground.cliffSlot ) ], vec2( p_rim.y * uScale, v ), vec2( p_dx.y * uScale, dvx ), vec2( p_dy.y * uScale, dvy ) );
    if ( w.y > 0.0 )
        c += w.y * textureGrad( tTextures[ nonuniformEXT( ground.cliffSlot ) ], vec2( p_rim.x * uScale, v ), vec2( p_dx.x * uScale, dvx ), vec2( p_dy.x * uScale, dvy ) );
    return c;
}

vec3 withCliff( vec3 p_water, float p_h, vec2 p_toCamera, vec2 p_dx, vec2 p_dy )
{
    const float depth = k_lipDepth * mix( 0.6, 1.25, valueNoise( vUV * 1.7 + 5.0 ) );
    float       prevD = 0.0;
    float       prevH = p_h;
    for ( float i = 1.0; i <= k_lipSteps; i += 1.0 )
    {
        const float d  = depth * i / k_lipSteps;
        const float hh = shore( vUV - p_toCamera * d );
        if ( hh >= 0.0 )
        {
            const float hit   = mix( prevD, d, prevH / ( prevH - hh ) );
            const vec4  cliff = cliffFace( vUV - p_toCamera * hit, hit / depth, depth, p_toCamera, p_dx, p_dy );
            return mix( p_water, cliff.rgb, cliff.a );
        }
        prevD = d;
        prevH = hh;
    }
    return p_water;
}

void main()
{
    const vec2 dx = dFdx( vUV );
    const vec2 dy = dFdy( vUV );

    const float h          = shore( vUV );
    const float hPerPixel  = max( length( vec2( dFdx( h ), dFdy( h ) ) ), 1e-5 );
    const float cellsPerPx = max( length( vec2( length( dx ), length( dy ) ) ) * 0.7071, 1e-5 );
    const float dist       = h / hPerPixel * cellsPerPx;

    const vec2  toCamera = normalize( scene.viewInv[ 2 ].xz + vec2( 1e-4 ) );
    const float weight   = coastWeight( vUV );

    vec3  albedo;
    float rough = 0.95;
    if ( h >= 0.0 )
    {
        albedo = landAlbedo( dx, dy, rough ) * mix( 0.72, 1.0, smoothstep( 0.0, k_rimWidth * weight, dist ) );
    }
    else
    {
        albedo = waterAlbedo( dx, dy );
        if ( -dist < k_shallowWidth * 1.2 )
            albedo += k_shallowTint * ( 1.0 - smoothstep( 0.0, 1.0, -dist / k_shallowWidth + wobble( vUV * 3.0 + scene.time * 0.05 ) * 0.4 ) );
        if ( nearLand( vUV ) ) albedo = withCliff( albedo, h, toCamera, dx, dy );
    }

    const float ink = 1.0 - smoothstep( k_inkWidth * weight - cellsPerPx, k_inkWidth * weight + cellsPerPx, abs( dist ) );
    albedo          = mix( albedo, k_ink, ink );

    const vec3 color = shadeSurface( albedo * material.baseFactor.rgb, 0.0, clamp( rough, k_dielectricF0, 1.0 ), normalize( vNormal ),
                                     material.emissionFactor );
    outColor         = vec4( color, 1.0 );
}
