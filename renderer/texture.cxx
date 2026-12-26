#include "headers/texture.hxx"
#include "headers/core.hxx"
#include "headers/buffer.hxx"

#include <algorithm>
#include <bit>
#include <stdexcept>
#include <vector>

namespace
{
    void transition(
        VkCommandBuffer      cmd,       VkImage              image, uint32_t baseMip, uint32_t count,
        VkImageLayout        from,      VkImageLayout        to,
        VkAccessFlags        srcAccess, VkAccessFlags        dstAcces,
        VkPipelineStageFlags srcStage,  VkPipelineStageFlags dstStage)
    {
        VkImageMemoryBarrier barrier{};
        barrier.sType               = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
        barrier.oldLayout           = from;
        barrier.newLayout           = to;
        barrier.srcAccessMask       = srcAccess;
        barrier.dstAccessMask       = dstAcces;
        barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.image               = image;
        barrier.subresourceRange    = {VK_IMAGE_ASPECT_COLOR_BIT, baseMip, count, 0, 1};

        vkCmdPipelineBarrier(cmd, srcStage, dstStage, 0, 0, nullptr, 0, nullptr, 1, &barrier);
    }
}

Texture::Texture(Core &core, const TextureConfig &config)
    : m_core(core), m_format(config.format), m_mipLevels(config.mipLevels)
{
    createImage(config);
    createImageView(config.aspectMask);
}

Texture::Texture(Core &core, const void *rgba, uint32_t width, uint32_t height, VkFormat format)
    : m_core(core), m_format(format)
{
    // Mips are made by blitting with linear filtering, which the format must support
    VkFormatProperties props{};
    vkGetPhysicalDeviceFormatProperties(core.getPhysicaldevice(), format, &props);
    if (props.optimalTilingFeatures & VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT)
        m_mipLevels = static_cast<uint32_t>(std::bit_width(std::max(width, height)));

    TextureConfig config{};
    config.extent    = {width, height};
    config.format    = format;
    config.mipLevels = m_mipLevels;
    config.usage     = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | // source of each blit
                       VK_IMAGE_USAGE_TRANSFER_DST_BIT | // staging copy + blits
                       VK_IMAGE_USAGE_SAMPLED_BIT;       // read by the shader

    createImage(config);
    upload(rgba, width, height);
    createImageView(VK_IMAGE_ASPECT_COLOR_BIT);
}

Texture::~Texture()
{
    VkDevice device = m_core.getDevice();
    vkDestroyImageView(device, m_view,   nullptr);
    vkDestroyImage    (device, m_image,  nullptr);
    vkFreeMemory      (device, m_memory, nullptr);
}

void Texture::upload(const void *rgba, uint32_t width, uint32_t height)
{
    const auto *bytes = static_cast<const uint8_t*>(rgba);
    const std::vector<uint8_t> pixels(bytes, bytes + size_t(width) * height * 4);

    //1. CPU -> staging buffer
    Buffer staging(m_core);
    staging.create(
        pixels.size(), VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    staging.uploadData(pixels);

    VkCommandBuffer cmd = m_core.beginSigleTimeCommands();

    transition(cmd, m_image, 0, m_mipLevels,
    VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 
    0, VK_ACCESS_TRANSFER_WRITE_BIT,
    VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);

    // for level 1
    VkBufferImageCopy region{};
    region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
    region.imageExtent      = {width, height, 1};
    vkCmdCopyBufferToImage(cmd, staging.get(), m_image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);

    int32_t w = static_cast<int32_t>(width);
    int32_t h = static_cast<int32_t>(height);

    for(uint32_t level = 1; level < m_mipLevels; ++level)
    {
        transition(cmd, m_image, level - 1, 1,
        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
        VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT, 
        VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);

        const int32_t nextW = std::max(w / 2, 1);
        const int32_t nextH = std::max(h / 2, 1);

        VkImageBlit blit{};
        blit.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, level - 1, 0, 1}; 
        blit.srcOffsets[1]  = {w, h, 1};
        blit.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, level, 0, 1};
        blit.dstOffsets[1]  = {nextW, nextH, 1};

        vkCmdBlitImage(cmd, 
                    m_image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                    m_image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                    1, &blit, VK_FILTER_LINEAR);
        
        // now to the frag shader
        transition(cmd, m_image, level - 1, 1,
                VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                VK_ACCESS_TRANSFER_READ_BIT, VK_ACCESS_SHADER_READ_BIT,
                VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);
        w = nextW;
        h = nextH;
    }

    //the last level was never used as a source
    transition(cmd, m_image, m_mipLevels - 1, 1,
            VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
            VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT,
            VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);
    
    m_core.endSingleTimeCommands(cmd);
}

void Texture::createImage(const TextureConfig &config)
{
    VkDevice device = m_core.getDevice();

    VkImageCreateInfo imageInfo{};
    imageInfo.sType         = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    imageInfo.imageType     = VK_IMAGE_TYPE_2D;
    imageInfo.extent.width  = config.extent.width;
    imageInfo.extent.height = config.extent.height;
    imageInfo.extent.depth  = 1;          // 2D image — depth dimension is always 1
    imageInfo.mipLevels     = config.mipLevels;          
    imageInfo.arrayLayers   = 1;          // not a cubemap or array texture
    imageInfo.format        = config.format;
    imageInfo.tiling        = config.tiling;
    imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;  // contents don't matter at creation
    imageInfo.usage         = config.usage;
    imageInfo.samples       = VK_SAMPLE_COUNT_1_BIT;      // no MSAA yet
    imageInfo.sharingMode   = VK_SHARING_MODE_EXCLUSIVE;  // one queue family at a time

    if (vkCreateImage(device, &imageInfo, nullptr, &m_image) != VK_SUCCESS)
        throw std::runtime_error("Texture: vkCreateImage failed!");

    // Query what memory type the driver wants for this image.
    // Images have alignment and type requirements just like buffers.
    VkMemoryRequirements memReqs{};
    vkGetImageMemoryRequirements(device, m_image, &memReqs);

    VkMemoryAllocateInfo allocInfo{};
    allocInfo.sType           = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocInfo.allocationSize  = memReqs.size;
    allocInfo.memoryTypeIndex = findMemoryType(
        memReqs.memoryTypeBits,
        m_core.getPhysicaldevice(),
        config.memoryProperties);

    if (vkAllocateMemory(device, &allocInfo, nullptr, &m_memory) != VK_SUCCESS)
    {
        vkDestroyImage(device, m_image, nullptr);
        m_image = VK_NULL_HANDLE;
        throw std::runtime_error("Texture: vkAllocateMemory failed!");
    }

    vkBindImageMemory(device, m_image, m_memory, 0);
}

void Texture::createImageView(VkImageAspectFlags aspectMask)
{
    VkImageViewCreateInfo viewInfo{};
    viewInfo.sType                           = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    viewInfo.image                           = m_image;
    viewInfo.viewType                        = VK_IMAGE_VIEW_TYPE_2D;
    viewInfo.format                          = m_format;
    viewInfo.subresourceRange.aspectMask     = aspectMask;
    viewInfo.subresourceRange.baseMipLevel   = 0;
    viewInfo.subresourceRange.levelCount     = m_mipLevels;
    viewInfo.subresourceRange.baseArrayLayer = 0;
    viewInfo.subresourceRange.layerCount     = 1;

    if (vkCreateImageView(m_core.getDevice(), &viewInfo, nullptr, &m_view) != VK_SUCCESS)
        throw std::runtime_error("Texture: vkCreateImageView failed!");
}