#ifndef JOINT_BUFFER_HXX
#define JOINT_BUFFER_HXX

#include <vulkan/vulkan.h>
#include <unordered_map>
#include <vector>
#include <array>

#include "buffer.hxx"
#include "../../math/headers/mat4.hxx"

class Core;

constexpr uint32_t MAX_JOINTS = 128;
/**
 * One large uniform buffer holding every skeleton drawn in a frame, with a region
 * per frame in flight. A single dynamic descriptor set covers it: the offset given
 * at bind time picks the skeleton.
 */
struct SkeletonUBO
{
    deimos::Mat4x4 root;
    std::array<deimos::Mat4x4, MAX_JOINTS> joints;
};

class JointBuffer
{
    public:
    JointBuffer(Core &core, uint32_t framesInFlight, uint32_t capacity = 64);
    ~JointBuffer();

    JointBuffer(const JointBuffer &)            = delete;
    JointBuffer &operator=(const JointBuffer &) = delete;

    void beginFrame();

    uint32_t push(const std::vector<deimos::Mat4x4> &palette);

    void bind(VkCommandBuffer cmd, VkPipelineLayout layout, uint32_t setIndex, uint32_t offset) const;

    VkDescriptorSetLayout getLayout() const { return m_layout; }
    VkDescriptorSet       getSet()    const { return m_set; }

private:
    Core        &m_core;
    uint32_t     m_frames, m_capacity;
    uint32_t     m_frame = 0, m_count = 0;
    VkDeviceSize m_stride = 0;
    Buffer       m_buffer;

    VkDescriptorSetLayout m_layout = VK_NULL_HANDLE;
    VkDescriptorPool      m_pool   = VK_NULL_HANDLE;
    VkDescriptorSet       m_set    = VK_NULL_HANDLE;

    // meshes sharing a skeleton are uploaded once per frame
    std::unordered_map<const void *, uint32_t> m_uploaded;
};

#endif