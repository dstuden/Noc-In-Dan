#version 450

#include "common/mesh_vert.glsl"

void main()
{
    mat3 normalMatrix;
    gl_Position = transformMeshVertex( normalMatrix );
}
