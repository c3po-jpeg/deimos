#include "headers/materialpool.hxx"
#include "headers/core.hxx"
#include "headers/material.hxx"

#include <cassert>
#include <stdexcept>

MaterialPool::MaterialPool(Core &core, uint32_t capacity)
    : m_core(core),
      m_capacity(capacity),
      m_buffer(core)
{
    VkDevice device = m_core.getDevice();

    VkPhysicalDeviceProperties props{};
    vkGetPhysicalDeviceProperties(m_core.getPhysicaldevice(), &props);
    const VkDeviceSize align = props.limits.minUniformBufferOffsetAlignment;
    m_stride                 = (sizeof(MaterialUBO) + align - 1) / align * align;

    VkDescriptorSetLayoutBinding bindings[2]{};
    bindings[0].binding         = 0;
    bindings[0].descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    bindings[0].descriptorCount = 1;
    bindings[0].stageFlags      = VK_SHADER_STAGE_FRAGMENT_BIT;

    bindings[1].binding         = 1;
    bindings[1].descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    bindings[1].descriptorCount = 1;
    bindings[1].stageFlags      = VK_SHADER_STAGE_FRAGMENT_BIT;

    VkDescriptorSetLayoutCreateInfo layoutInfo{};
    layoutInfo.sType        = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    layoutInfo.bindingCount = 2;
    layoutInfo.pBindings    = bindings;

    if (vkCreateDescriptorSetLayout(device, &layoutInfo, nullptr, &m_layout) != VK_SUCCESS)
        throw std::runtime_error("MaterialPool: vkCreateDescriptorSetLayout failed!");

    const VkDescriptorPoolSize poolSizes[2] = {
        {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, capacity},
        {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, capacity}
    };

    VkDescriptorPoolCreateInfo poolInfo{};
    poolInfo.sType         = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    poolInfo.poolSizeCount = 2;
    poolInfo.pPoolSizes    = poolSizes;
    poolInfo.maxSets       = capacity;

    if (vkCreateDescriptorPool(device, &poolInfo, nullptr, &m_pool) != VK_SUCCESS)
        throw std::runtime_error("MaterialPool: vkCreateDescriptorPool failed!");

    m_buffer.create(
        m_stride * capacity,
        VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    m_buffer.mapPersistent();

    std::vector<VkDescriptorSetLayout> layouts(capacity, m_layout);

    VkDescriptorSetAllocateInfo allocInfo{};
    allocInfo.sType              = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    allocInfo.descriptorPool     = m_pool;
    allocInfo.descriptorSetCount = capacity;
    allocInfo.pSetLayouts        = layouts.data();

    m_sets.resize(capacity);
    if (vkAllocateDescriptorSets(device, &allocInfo, m_sets.data()) != VK_SUCCESS)
        throw std::runtime_error("MaterialPool: vkAllocateDescriptorSets failed!");

    std::vector<VkDescriptorBufferInfo> infos(capacity);
    std::vector<VkWriteDescriptorSet>   writes(capacity);

    for (uint32_t i = 0; i < capacity; ++i)
    {
        infos[i].buffer = m_buffer.get();
        infos[i].offset = static_cast<VkDeviceSize>(i) * m_stride; // multiple of align
        infos[i].range  = sizeof(MaterialUBO);                     // what the shader sees

        writes[i]                 = {};
        writes[i].sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        writes[i].dstSet          = m_sets[i];
        writes[i].dstBinding      = 0;                              // must match the layout
        writes[i].dstArrayElement = 0;
        writes[i].descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        writes[i].descriptorCount = 1;
        writes[i].pBufferInfo     = &infos[i];
    }
    vkUpdateDescriptorSets(device, capacity, writes.data(), 0, nullptr);

    createSampler();
    const uint8_t white[4] = {255, 255, 255, 255};
    addTexture(white, 1, 1);

    this->create(Material{}.toUBO());

}

MaterialPool::~MaterialPool()
{
    vkDestroySampler(m_core.getDevice(), m_sampler, nullptr);
    vkDestroyDescriptorPool(m_core.getDevice(), m_pool, nullptr);
    vkDestroyDescriptorSetLayout(m_core.getDevice(), m_layout, nullptr);
}

void MaterialPool::createSampler()
{
    VkSamplerCreateInfo info{};
    info.sType        = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    info.magFilter    = VK_FILTER_LINEAR;
    info.minFilter    = VK_FILTER_LINEAR;
    info.mipmapMode   = VK_SAMPLER_MIPMAP_MODE_LINEAR; // blend between mip levels
    info.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    info.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    info.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    info.maxLod       = VK_LOD_CLAMP_NONE;             // allow every level

    if (vkCreateSampler(m_core.getDevice(), &info, nullptr, &m_sampler) != VK_SUCCESS)
        throw std::runtime_error("MaterialPool: vkCreateSampler failed!");
}

TextureId MaterialPool::addTexture(const void *rgba, uint32_t w, uint32_t h)
{
    m_textures.push_back(std::make_unique<Texture>(m_core, rgba, w, h));
    return static_cast<TextureId>(m_textures.size() - 1);
}

void MaterialPool::writeTexture(MaterialId m_id, TextureId t_id)
{
    VkDescriptorImageInfo image{};
    image.sampler     = m_sampler;
    image.imageView   = m_textures.at(t_id)->getView();
    image.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

    VkWriteDescriptorSet write{};
    write.sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    write.dstSet          = m_sets[m_id];
    write.dstBinding      = 1;
    write.descriptorCount = 1;
    write.descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    write.pImageInfo      = &image;

    vkUpdateDescriptorSets(m_core.getDevice(), 1, &write, 0, nullptr);
}

MaterialId MaterialPool::create(const MaterialUBO &ubo, TextureId baseColor)
{
    if (m_next >= m_capacity)
        throw std::runtime_error("MaterialPool: out of material slots (raise the capacity)");

    const MaterialId id = m_next++;
    this->update(id, ubo);
    this->writeTexture(id, baseColor);
    return id;
}

void MaterialPool::update(MaterialId id, const MaterialUBO &ubo)
{
    assert(id < m_next && "MaterialPool::update: invalid material id");
    // Buffer::uploadData writes straight into the mapped memory at this offset.
    m_buffer.uploadData(std::vector<MaterialUBO>{ubo}, static_cast<VkDeviceSize>(id) * m_stride);
}

VkDescriptorSet MaterialPool::getSet(MaterialId id) const
{
    assert(id < m_next && "MaterialPool::getSet: invalid material id");
    return m_sets[id];
}
