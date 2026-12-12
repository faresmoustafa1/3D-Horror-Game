#version 330 core

in vec3 vFragPos;
in vec3 vNormal;
in vec2 vTexCoords;

struct Light {
    int type; // 0 point, 1 spot, 2 directional
    vec3 position;
    vec3 direction;
    vec3 color;
    float intensity;
    float inner;
    float outer;
};

uniform sampler2D uDiffuse;
uniform vec3 uTint;
uniform vec3 uEmission;
uniform vec3 uViewPos;
uniform vec3 uWindowCenter;
uniform vec3 uWindowHalfSize;
uniform float uAmbient;
uniform int uLightCount;
uniform Light uLights[8];

out vec4 FragColor;

// Trace toward the directional source. Only rays through the four panes enter.
float windowTransmission(vec3 toLight)
{
    if (toLight.x <= 0.001) return 0.0;
    float travel = (uWindowCenter.x - vFragPos.x) / toLight.x;
    if (travel <= 0.0) return 0.0;
    vec2 aperture = abs((vFragPos + travel * toLight - uWindowCenter).yz);
    vec2 edge = uWindowHalfSize.xy - aperture;
    vec2 throughFrame = smoothstep(vec2(0.025), vec2(0.085), edge);
    vec2 throughBars = smoothstep(vec2(0.028), vec2(0.058), aperture);
    return throughFrame.x * throughFrame.y * throughBars.x * throughBars.y;
}

vec3 phongLight(Light light, vec3 normal, vec3 viewDirection, vec3 albedo)
{
    vec3 toLight = -light.direction;
    float attenuation = 1.0;
    if (light.type == 2) {
        attenuation = windowTransmission(toLight);
    } else {
        vec3 offset = light.position - vFragPos;
        float range = max(length(offset), 0.001);
        toLight = offset / range;
        if (light.type == 1) {
            float cone = dot(-toLight, light.direction);
            attenuation = smoothstep(light.outer, light.inner, cone) /
                          (1.0 + 0.16 * range + 0.073 * range * range);
        } else {
            attenuation = 1.0 / (1.0 + 0.27 * range + 0.19 * range * range);
        }
    }
    float lambert = max(dot(normal, toLight), 0.0);
    if (lambert <= 0.0 || attenuation <= 0.0) return vec3(0.0);

    vec3 reflected = reflect(-toLight, normal);
    float highlight = pow(max(dot(viewDirection, reflected), 0.0), 28.0);
    return (albedo * lambert + vec3(0.23) * highlight) *
           light.color * light.intensity * attenuation;
}

void main()
{
    vec4 texColor = texture(uDiffuse, vTexCoords);
    if (texColor.a < 0.1) discard;

    vec3 normal = normalize(vNormal);
    if (!gl_FrontFacing) normal = -normal;
    vec3 viewDirection = normalize(uViewPos - vFragPos);
    vec3 albedo = texColor.rgb * uTint;
    vec3 lighting = albedo * uAmbient + texColor.rgb * uEmission;
    for (int i = 0; i < uLightCount; ++i) {
        lighting += phongLight(uLights[i], normal, viewDirection, albedo);
    }
    FragColor = vec4(lighting, texColor.a);
}
