#ifndef TEXTURE_HXX
#define TEXTURE_HXX

#include <vulkan/vulkan.h>

class Core;

struct TextureConfig{
    VkExtent2D            extent           = {0, 0};
    VkFormat              format           = VK_FORMAT_UNDEFINED;
    VkImageUsageFlags     usage            = 0;
    VkImageAspectFlags    aspectMask       = VK_IMAGE_ASPECT_COLOR_BIT;
    VkImageTiling         tiling           = VK_IMAGE_TILING_OPTIMAL;
    VkMemoryPropertyFlags memoryProperties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
    uint32_t              mipLevels        = 1;
};

class Texture
{
public:
    explicit Texture(Core &core,const TextureConfig &config);

    Texture(Core &core, const void *rgba, uint32_t width, uint32_t height,
            VkFormat format = VK_FORMAT_R8G8B8A8_SRGB);

    Texture(const Texture &)            = delete;
    Texture &operator=(const Texture &) = delete;
    Texture(Texture &&)                 = delete;
    Texture &operator=(Texture &&)      = delete;

    ~Texture();

    VkImage     getImage() const { return m_image; }
    VkImageView getView()  const { return m_view;  }
    VkFormat    getFormat() const { return m_format; }
private:

    Core           &m_core;
    VkImage         m_image     = VK_NULL_HANDLE;
    VkImageView     m_view      = VK_NULL_HANDLE;
    VkDeviceMemory  m_memory    = VK_NULL_HANDLE;
    VkFormat        m_format    = VK_FORMAT_UNDEFINED;
    uint32_t        m_mipLevels = 1;

    void upload(const void *rgba, uint32_t width, uint32_t height);
    void createImage(const TextureConfig &config);
    void createImageView(VkImageAspectFlags aspectMask);
};

#endif