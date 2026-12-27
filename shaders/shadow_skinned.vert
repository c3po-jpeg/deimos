#version 450

// Depth-only pass for skinned meshes: same skinning as animation.vert
layout(location = 0) in vec3  pos;
layout(location = 1) in vec3  normal;  // unused
layout(location = 2) in vec2  uv;      // unused
layout(location = 3) in vec3  color;   // unused
layout(location = 4) in vec4  weights;
layout(location = 5) in ivec4 joints;

const int MAX_JOINTS = 128;

layout(set = 0, binding = 0) uniform Skeleton {
    mat4 rootMat;
    mat4 jointMats[MAX_JOINTS];
} skeleton;

layout(push_constant) uniform ShadowPush {
    mat4 model;
    mat4 lightSpaceMatrix;
} push;

void main()
{
    mat4 skin = mat4(0.0);
    for (int i = 0; i < 4; ++i)
    {
        const int j = joints[i];
        skin += weights[i] * ((j < 0) ? skeleton.rootMat : skeleton.jointMats[min(j, MAX_JOINTS - 1)]);
    }

    const float weightSum = dot(weights, vec4(1.0));
    skin = (weightSum > 1e-5) ? skin / weightSum : skeleton.rootMat;

    gl_Position = push.lightSpaceMatrix * push.model * skin * vec4(pos, 1.0);
}
