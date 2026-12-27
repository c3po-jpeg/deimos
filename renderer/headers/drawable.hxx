#ifndef DRAWABLE_HXX
#define DRAWABLE_HXX

#include <vulkan/vulkan.h>

#include "materialpool.hxx"
#include "../../math/headers/mat4.hxx"

struct RenderJob
{
    RenderJob(
        VkBuffer       vb,    VkBuffer   ib,
        uint32_t       vc,    uint32_t   ic,
        deimos::Mat4x4 world, MaterialId matId = DEFAULT_MATERIAL)
        : vertexBuffer(vb),   indexBuffer(ib),
          vertexCount(vc),    indexCount(ic),
          model(world),       material(matId) {}

    VkBuffer       vertexBuffer;
    VkBuffer       indexBuffer; // VK_NULL_HANDLE if none
    uint32_t       vertexCount;
    uint32_t       indexCount;
    deimos::Mat4x4 model;
    MaterialId     material = DEFAULT_MATERIAL;

    // skinned meshes only
    VkBuffer                           skinBuffer = VK_NULL_HANDLE;
    const std::vector<deimos::Mat4x4> *palette    = nullptr;
};

#endif