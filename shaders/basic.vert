// =============================================================================
// basic.vert - Part A test vertex shader.
// Transforms vertices with model/view/projection and passes world-space
// position, normal and texture coordinates to the fragment shader.
// =============================================================================
#version 330 core

layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoords;

uniform mat4 uModel;
uniform mat4 uView;
uniform mat4 uProjection;

out vec3 vFragPos;   // world-space position (for lighting later)
out vec3 vNormal;    // world-space normal
out vec2 vTexCoords;

void main()
{
    vec4 worldPos = uModel * vec4(aPos, 1.0);
    vFragPos = worldPos.xyz;
    // Normal matrix: correct normals even with non-uniform scale.
    vNormal = mat3(transpose(inverse(uModel))) * aNormal;
    vTexCoords = aTexCoords;
    gl_Position = uProjection * uView * worldPos;
}
