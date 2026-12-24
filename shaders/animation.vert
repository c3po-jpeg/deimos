#version 450

layout(location = 0) in vec3  pos;
layout(location = 1) in vec3  normal;
layout(location = 2) in vec2  uv;
layout(location = 3) in vec3  color;
layout(location = 4) in vec4  weights;
layout(location = 5) in ivec4 joints;   // joint index per influence; -1 = no joint (stay at the model root)

layout(location = 0) out vec3 fragColor;
layout(location = 1) out vec3 fragNormal;
layout(location = 2) out vec2 fragUV;
layout(location = 3) out vec3 fragWorldPos;
layout(location = 4) out vec4 fragLightSpacePos; // passed to frag for shadow lookup

layout(set = 0, binding = 0) uniform Camera {
    mat4 view;
    mat4 proj;
} camera;

layout(set = 0, binding = 1) uniform Light {
    vec4 direction;
    vec4 color;
    vec4 ambient;
    vec4 cameraPos; // w unused
    mat4 lightSpaceMatrix;
} light;

layout(push_constant) uniform PushConstants {
    mat4 model;
} push;

// Per-skeleton data lives in its own set (2), not in the material set (1):
// material sets are shared between meshes, joint matrices change every frame.
// Vulkan GLSL requires non-opaque uniforms to be inside a block.
const int MAX_JOINTS = 128; // 128 * 64 B = 8 KiB, well under the 16 KiB UBO minimum

layout(set = 2, binding = 0) uniform Skeleton {
    mat4 rootMat;               // used by joint index -1: follows the model root (usually identity)
    mat4 jointMats[MAX_JOINTS]; // jointWorld * inverseBind, column-major (like the camera UBO)
} skeleton;

void main()
{
    // Blend the joint matrices ONCE, then use
    mat4 skin = mat4(0.0);
    for (int i = 0; i < 4; ++i)
    {
        const int j = joints[i];
        // -1 = this influence is not driven by a joint: it follows the root matrix.
        const mat4 m = (j < 0) ? 
            skeleton.rootMat : skeleton.jointMats[min(j, MAX_JOINTS - 1)];
        skin += weights[i] * m;
    }

    const float weightSum = dot(weights, vec4(1.0));
    skin = (weightSum > 1e-5) ? skin / weightSum : skeleton.rootMat;

    const vec4 skinnedPos    = skin * vec4(pos, 1.0);
    const vec3 skinnedNormal = mat3(skin) * normal; // fine for rotation + uniform scale

    const vec4 worldPos = push.model * skinnedPos;
    gl_Position         = camera.proj * camera.view * worldPos;

    fragWorldPos      = worldPos.xyz;
    fragColor         = color;
    fragUV            = uv;
    fragNormal        = normalize(mat3(transpose(inverse(push.model))) * skinnedNormal);
    fragLightSpacePos = light.lightSpaceMatrix * worldPos;
}