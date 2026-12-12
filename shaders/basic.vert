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

// These are active only when drawing the existing nurse during a walk cycle.
// The heights/widths used in walkPose() are fitted to assets/models/player/
// nurse.glb only - re-measure them if the nurse model is replaced (see Player.cpp).
uniform bool uWalkActive;
uniform float uWalkBlend;
uniform float uWalkDrop;
uniform mat4 uLeftThigh, uLeftShin, uLeftFoot, uLeftArm;
uniform mat4 uRightThigh, uRightShin, uRightFoot, uRightArm;

out vec3 vFragPos;   // world-space position (for lighting later)
out vec3 vNormal;    // world-space normal
out vec2 vTexCoords;

void walkPose(inout vec3 pos, inout vec3 normal)
{
    bool left = aPos.x < 0.0;
    mat4 thigh = left ? uLeftThigh : uRightThigh;
    mat4 shin = left ? uLeftShin : uRightShin;
    mat4 foot = left ? uLeftFoot : uRightFoot;
    mat4 arm = left ? uLeftArm : uRightArm;

    vec4 vertex = vec4(aPos, 1.0);
    float ankle = smoothstep(0.038, 0.078, aPos.y);
    float knee = smoothstep(0.220, 0.283, aPos.y);
    float hip = 1.0 - smoothstep(0.432, 0.539, aPos.y);
    float armMask = smoothstep(0.106, 0.127, abs(aPos.x)) *
                          smoothstep(0.360, 0.423, aPos.y) *
                          (1.0 - smoothstep(0.705, 0.813, aPos.y));

    vec3 legPos = mix(mix((foot * vertex).xyz, (shin * vertex).xyz, ankle),
                            (thigh * vertex).xyz, knee);
    vec3 legNormal = mix(mix(aNormal, mat3(shin) * aNormal, ankle),
                               mat3(thigh) * aNormal, knee);
    vec3 bodyPos = aPos - vec3(0.0, uWalkDrop, 0.0);
    // At rest the undeformed mesh is used. Fade in joint bending as the step starts.
    pos = mix(bodyPos, mix(bodyPos, legPos, uWalkBlend), hip * (1.0 - armMask));
    normal = mix(aNormal, legNormal, hip * (1.0 - armMask) * uWalkBlend);
    pos = mix(pos, (arm * vertex).xyz, armMask);
    normal = normalize(mix(normal, mat3(arm) * aNormal, armMask));
}

void main()
{
    vec3 pos = aPos;
    vec3 normal = aNormal;
    if (uWalkActive) walkPose(pos, normal);

    vec4 worldPos = uModel * vec4(pos, 1.0);
    vFragPos = worldPos.xyz;
    vNormal = mat3(transpose(inverse(uModel))) * normal;
    vTexCoords = aTexCoords;
    gl_Position = uProjection * uView * worldPos;
}
