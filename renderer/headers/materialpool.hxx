#ifndef MATERIALPOOL_HXX
#define MATERIALPOOL_HXX

#include <vulkan/vulkan.h>
#include <cstdint>
#include <vector>
#include <memory>

#include "buffer.hxx"
#include "ubo.hxx"
#include "texture.hxx"

class Core;

using MaterialId = uint32_t;
constexpr MaterialId DEFAULT_MATERIAL = 0;

using TextureId = uint32_t;
constexpr TextureId WHITE_TEXTURE = 0;

class MaterialPool
{
public:
    explicit MaterialPool(Core &core, uint32_t capacity = 1024);
    ~MaterialPool();

    MaterialPool(const MaterialPool &)            = delete;
    MaterialPool &operator=(const MaterialPool &) = delete;
    MaterialPool(MaterialPool &&)                 = delete;
    MaterialPool &operator=(MaterialPool &&)      = delete;

    //claims the next free slot, writes the data, returns its id. Throws when full.
    MaterialId create(const MaterialUBO &ubo, TextureId baseColor = WHITE_TEXTURE);

    // uploads RGBA8 sRGB pixels; the pool owns the texture
    TextureId addTexture(const void *rgba, uint32_t width, uint32_t height);

    void update(MaterialId id, const MaterialUBO &ubo);

    VkDescriptorSet getSet(MaterialId id) const;

    VkDescriptorSetLayout getLayout() const { return m_layout; }

    uint32_t count()    const { return m_next; }
    uint32_t capacity() const { return m_capacity; }

private:
    Core                                 &m_core;
    uint32_t                              m_capacity;
    uint32_t                              m_next   = 0;
    VkDeviceSize                          m_stride = 0;
    VkDescriptorSetLayout                 m_layout = VK_NULL_HANDLE;
    VkDescriptorPool                      m_pool   = VK_NULL_HANDLE;
    Buffer                                m_buffer;
    std::vector<VkDescriptorSet>          m_sets;

    VkSampler                             m_sampler = VK_NULL_HANDLE;// shared by all texture;
    std::vector<std::unique_ptr<Texture>> m_textures;

    void createSampler();
    void writeTexture(MaterialId mat_id, TextureId tex_id);
};

#endif