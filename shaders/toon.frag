#version 450

// toon/cel shading

layout(location = 0) in vec3 fragColor;
layout(location = 1) in vec3 fragNormal;
layout(location = 2) in vec2 fragUV;
layout(location = 3) in vec3 fragWorldPos;
layout(location = 4) in vec4 fragLightSpacePos;

layout(location = 0) out vec4 outColor;

layout(set = 0, binding = 1) uniform Light {
    vec4 direction;
    vec4 color;
    vec4 ambient;
    vec4 camPos;
    mat4 lightSpaceMat;
} light;

layout(set = 0, binding = 2) uniform sampler2DShadow shadowMap;

layout(set = 1, binding = 0) uniform Material{
    vec4  albedo;
    float roughness;
    float metallic;
    float ao;
    float uvScale; // texture repeats across the UVs
} mat;

layout(set = 1, binding = 1) uniform sampler2D baseColorMap;

float shadowPCF(vec4 lightSpacePos)
{
    vec3 projCoords = lightSpacePos.xyz / lightSpacePos.w;

    // Remap XY from [-1,1] to [0,1] for texture lookup.
    // Z is already in [0,1] for Vulkan (unlike OpenGL which needs *0.5+0.5).
    projCoords.xy = projCoords.xy * 0.5 + 0.5;
    if(projCoords.z > 1.0) return 1.0;

    float shadow = 0.0;

    vec2 texelSize = 1.0 / textureSize(shadowMap, 0);

    for ( int x = -1; x <= 1; ++x)
    {
        for (int y = -1; y <= 1; ++y)
        {
            vec2 offset = vec2(x, y) * texelSize;
            shadow += texture(shadowMap, vec3(projCoords.xy + offset, projCoords.z));

        }
    }

    return shadow / 9.0;
}

void main() {
    // texture x material tint x vertex colour; each is white when unused
    // (the sRGB image format means the sample is already linear)
    vec3 albedo = texture(baseColorMap, fragUV * mat.uvScale).rgb
                * mat.albedo.rgb
                * fragColor;

    vec3 N = normalize(fragNormal);
    vec3 V = normalize(light.camPos.xyz - fragWorldPos);
    vec3 L = normalize(-light.direction.xyz);
    vec3 H = normalize(L + V);

    float lit  = max(dot(N, L), 0.0) * shadowPCF(fragLightSpacePos);
    float band = smoothstep(0.05, 0.10, lit); 

    vec3 shadeTone = light.ambient.rgb + vec3(0.25); // raise for softer contrast
    vec3 color     = albedo * mix(shadeTone, light.color.rgb, band);

    float shininess = mix(128.0, 8.0, mat.roughness);
    float spec      = pow(max(dot(N, H), 0.0), shininess);
    color += vec3(0.25) * smoothstep(0.5, 0.55, spec) * band * (1.0 - mat.roughness);


    /* float rim = 1.0 - max(dot(N, V), 0.0);
    color += albedo * 0.3 * smoothstep(0.65, 0.70, rim) * band; */
    float rim    = 1.0 - max(dot(N, V), 0.0);
    float notTop = 1.0 - smoothstep(0.8, 0.95, N.y);
    color += albedo * 0.3 * smoothstep(0.65, 0.70, rim) * band * notTop;

    outColor = vec4(color, 1.0);

}