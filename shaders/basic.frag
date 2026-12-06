// =============================================================================
// basic.frag - Part A test fragment shader.
// Samples the diffuse texture and applies ONE very simple placeholder light
// (ambient + a directional "sun") so textures are clearly visible.
//
// Lighting/Horror member: replace this with the real multi-light shader.
// Keep the inputs (vFragPos, vNormal, vTexCoords) and uniforms uDiffuse/uTint.
// =============================================================================
#version 330 core

in vec3 vFragPos;
in vec3 vNormal;
in vec2 vTexCoords;

uniform sampler2D uDiffuse;  // texture unit 0
uniform vec3 uTint;          // per-object color multiplier (white = none)
uniform vec3 uLightDir;      // direction the light travels (placeholder)
uniform float uAmbient;      // 0..1 (placeholder)
uniform vec3 uViewPos;       // camera position (unused here, for later)

out vec4 FragColor;

void main()
{
    vec4 texColor = texture(uDiffuse, vTexCoords);
    if (texColor.a < 0.1) {
        discard; // cut-out textures (curtain holes, leaves...)
    }

    // Two-sided: flip the normal for back faces so thin props are lit on both sides.
    vec3 n = normalize(vNormal);
    if (!gl_FrontFacing) {
        n = -n;
    }
    float diffuse = max(dot(n, -normalize(uLightDir)), 0.0);
    float light = uAmbient + (1.0 - uAmbient) * diffuse;

    FragColor = vec4(texColor.rgb * uTint * light, texColor.a);
}
