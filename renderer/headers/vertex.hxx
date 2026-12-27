#ifndef VERTEX_HXX
#define VERTEX_HXX

#include <vulkan/vulkan.h>
#include <vector>
#include "../../math/headers/vec2.hxx"
#include "../../math/headers/vec3.hxx"

/**
 * Vertex3D -- the single vertex type used by all shapes.
 *
 * Layout:
 *   location 0 -- pos    (vec3)
 *   location 1 -- normal (vec3)
 *   location 2 -- uv     (vec2)
 *   location 3 -- color  (vec3)
 */
struct Vertex3D
{
    deimos::Vec3f pos;
    deimos::Vec3f normal;
    deimos::Vec2f uv;
    deimos::Vec3f col;

    static VkVertexInputBindingDescription                getBindingDescription();
    static std::vector<VkVertexInputAttributeDescription> getAttributeDescriptions();
};

/**
 * SkinVertex -- second vertex buffer (binding 1), only for skinned meshes.
 * Matches animation.vert:
 *   location 4 -- weights (vec4)
 *   location 5 -- joints  (ivec4)
 */
struct SkinVertex
{
    float    weights[4];
    int16_t  joints[4];

    static VkVertexInputBindingDescription                getBindingDescription();
    static std::vector<VkVertexInputAttributeDescription> getAttributeDescriptions();
};

#endif