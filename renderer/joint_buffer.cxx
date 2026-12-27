#include "headers/joint_buffer.hxx"
#include "headers/core.hxx"

#include <algorithm>
#include <stdexcept>

JointBuffer::JointBuffer(Core &core, uint32_t framesInFlight, uint32_t capacity)
    : m_core(core), m_frames(framesInFlight), m_capacity(capacity), m_buffer(core)
{
    VkDevice device = core.getDevice();

    // dynamic offsets must be multiples of the device's alignment
    VkPhysicalDeviceProperties props{};
    vkGetPhysicalDeviceProperties(core.getPhysicaldevice(), &props);
    const VkDeviceSize align = props.limits.minUniformBufferOffsetAlignment;
    m_stride = (sizeof(SkeletonUBO) + align - 1) / align * align;

    m_buffer.create(
        m_stride * capacity * framesInFlight, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    m_buffer.mapPersistent();

    VkDescriptorSetLayoutBinding binding{};
    binding.binding         = 0;
    binding.descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC;
    binding.descriptorCount = 1;
    binding.stageFlags      = VK_SHADER_STAGE_VERTEX_BIT;

    VkDescriptorSetLayoutCreateInfo layoutInfo{};
    layoutInfo.sType        = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    layoutInfo.bindingCount = 1;
    layoutInfo.pBindings    = &binding;
    if (vkCreateDescriptorSetLayout(device, &layoutInfo, nullptr, &m_layout) != VK_SUCCESS)
        throw std::runtime_error("JointBuffer: vkCreateDescriptorSetLayout failed!");

    const VkDescriptorPoolSize poolSize{VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, 1};
    VkDescriptorPoolCreateInfo poolInfo{};
    poolInfo.sType         = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    poolInfo.maxSets       = 1;
    poolInfo.poolSizeCount = 1;
    poolInfo.pPoolSizes    = &poolSize;
    if (vkCreateDescriptorPool(device, &poolInfo, nullptr, &m_pool) != VK_SUCCESS)
        throw std::runtime_error("JointBuffer: vkCreateDescriptorPool failed!");

    VkDescriptorSetAllocateInfo allocInfo{};
    allocInfo.sType              = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    allocInfo.descriptorPool     = m_pool;
    allocInfo.descriptorSetCount = 1;
    allocInfo.pSetLayouts        = &m_layout;
    if (vkAllocateDescriptorSets(device, &allocInfo, &m_set) != VK_SUCCESS)
        throw std::runtime_error("JointBuffer: vkAllocateDescriptorSets failed!");

    const VkDescriptorBufferInfo info{m_buffer.get(), 0, sizeof(SkeletonUBO)};
    VkWriteDescriptorSet write{};
    write.sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    write.dstSet          = m_set;
    write.descriptorCount = 1;
    write.descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC;
    write.pBufferInfo     = &info;
    vkUpdateDescriptorSets(device, 1, &write, 0, nullptr);
}

JointBuffer::~JointBuffer()
{
    vkDestroyDescriptorPool(m_core.getDevice(), m_pool, nullptr);
    vkDestroyDescriptorSetLayout(m_core.getDevice(), m_layout, nullptr);
}

void JointBuffer::beginFrame()
{
    m_frame = (m_frame + 1) % m_frames;
    m_count = 0;
    m_uploaded.clear();
}

uint32_t JointBuffer::push(const std::vector<deimos::Mat4x4> &palette)
{
    if (auto it = m_uploaded.find(&palette); it != m_uploaded.end())
        return it->second;

    if (m_count >= m_capacity)
        throw std::runtime_error("JointBuffer: too many skeletons (raise the capacity)");

    SkeletonUBO ubo;
    ubo.root = deimos::Mat4x4::identity();
    std::copy_n(palette.begin(), std::min<size_t>(palette.size(), MAX_JOINTS), ubo.joints.begin());

    const uint32_t offset = static_cast<uint32_t>((m_frame * m_capacity + m_count++) * m_stride);
    m_buffer.uploadData(std::vector<SkeletonUBO>{ubo}, offset);
    m_uploaded[&palette] = offset;
    return offset;
}

void JointBuffer::bind(VkCommandBuffer cmd, VkPipelineLayout layout, uint32_t setIndex, uint32_t offset) const
{
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, layout, setIndex, 1, &m_set, 1, &offset);
}
