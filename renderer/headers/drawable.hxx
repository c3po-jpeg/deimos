#ifndef DRAWABLE_HXX
#define DRAWABLE_HXX

#include <vulkan/vulkan.h>

#include "materialpool.hxx"
#include "../../math/headers/mat4.hxx"

struct RenderJob
{
    RenderJob(
        VkBuffer vb,     VkBuffer    ib,
        uint32_t vc,     uint32_t    ic,
        Mat4x4   _model, MaterialId matId = DEFAULT_MATERIAL)
        : vertexBuffer(vb), indexBuffer(ib),
          vertexCount(vc),  indexCount(ic),
          model(_model),    material(matId) {}

    VkBuffer    vertexBuffer;
    VkBuffer    indexBuffer; // VK_NULL_HANDLE if none
    uint32_t    vertexCount;
    uint32_t    indexCount;
    Mat4x4      model;
    MaterialId  material = DEFAULT_MATERIAL;
};

#endif