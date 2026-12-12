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

    VkDescriptorSetLayoutBinding binding{};
    binding.binding         = 0;
    binding.descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    binding.descriptorCount = 1;
    binding.stageFlags      = VK_SHADER_STAGE_FRAGMENT_BIT;

    VkDescriptorSetLayoutCreateInfo layoutInfo{};
    layoutInfo.sType        = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    layoutInfo.bindingCount = 1;
    layoutInfo.pBindings    = &binding;

    if (vkCreateDescriptorSetLayout(device, &layoutInfo, nullptr, &m_layout) != VK_SUCCESS)
        throw std::runtime_error("MaterialPool: vkCreateDescriptorSetLayout failed!");

    VkDescriptorPoolSize poolSize{};
    poolSize.type            = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    poolSize.descriptorCount = capacity;

    VkDescriptorPoolCreateInfo poolInfo{};
    poolInfo.sType         = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    poolInfo.poolSizeCount = 1;
    poolInfo.pPoolSizes    = &poolSize;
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

    this->create(Material{}.toUBO());

}

MaterialPool::~MaterialPool()
{

    vkDestroyDescriptorPool(m_core.getDevice(), m_pool, nullptr);
    vkDestroyDescriptorSetLayout(m_core.getDevice(), m_layout, nullptr);
}

MaterialId MaterialPool::create(const MaterialUBO &ubo)
{
    if (m_next >= m_capacity)
        throw std::runtime_error("MaterialPool: out of material slots (raise the capacity)");

    const MaterialId id = m_next++;
    this->update(id, ubo);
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
