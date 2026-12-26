
#include "headers/gui.hxx"

#include "../renderer/headers/core.hxx"
#include "../renderer/headers/renderpass.hxx"
#include "../renderer/headers/swapchain.hxx"

#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_vulkan.h>

#include <stdexcept>
#include <cstdint>

Gui::Gui(
    Core &core,
    SDL_Window *window,
    RenderPass *renderPass,
    Swapchain *swapchain
)
    : m_core(core)
{

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    m_io = &ImGui::GetIO();
    m_io->ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    ImGui::StyleColorsDark();

    if (!ImGui_ImplSDL3_InitForVulkan(window))
        throw std::runtime_error("Failed to initialise ImGui SDL3 backend");

    VkDescriptorPoolSize pool_sizes[] = {
        {
            VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
            IMGUI_IMPL_VULKAN_MINIMUM_IMAGE_SAMPLER_POOL_SIZE
        }
    };

    VkDescriptorPoolCreateInfo pool_info{};
    pool_info.sType         = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    pool_info.flags         = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
    pool_info.maxSets       = IMGUI_IMPL_VULKAN_MINIMUM_IMAGE_SAMPLER_POOL_SIZE;
    pool_info.poolSizeCount = 1;
    pool_info.pPoolSizes    = pool_sizes;

    VkResult result = vkCreateDescriptorPool(
        m_core.getDevice(),
        &pool_info,
        nullptr,
        &m_descPool
    );

    if (result != VK_SUCCESS)
        throw std::runtime_error("Failed to create ImGui descriptor pool");

    ImGui_ImplVulkan_InitInfo init_info{};

    init_info.ApiVersion     = VK_API_VERSION_1_3;
    init_info.Instance       = m_core.getInstance();
    init_info.PhysicalDevice = m_core.getPhysicaldevice();
    init_info.Device         = m_core.getDevice();

    init_info.QueueFamily = m_core.getGraphicsFamilyIndex();
    init_info.Queue       = m_core.getGraphicsQueue();

    init_info.PipelineCache  = VK_NULL_HANDLE;
    init_info.DescriptorPool = m_descPool;

    init_info.MinImageCount =
        static_cast<uint32_t>(swapchain->getImageViews().size());

    init_info.ImageCount =
        static_cast<uint32_t>(swapchain->getImageViews().size());

    init_info.Allocator = nullptr;

    // ImGui v1.91.9b uses RenderPass directly.
    init_info.RenderPass = renderPass->getHandle();

    if (!ImGui_ImplVulkan_Init(&init_info))
        throw std::runtime_error("Failed to initialise ImGui Vulkan backend");
}

Gui::~Gui()
{
    ImGui_ImplVulkan_Shutdown();

    vkDestroyDescriptorPool(
        m_core.getDevice(),
        m_descPool,
        nullptr
    );

    ImGui_ImplSDL3_Shutdown();

    ImGui::DestroyContext();
}

void Gui::newFrame()
{
    ImGui_ImplVulkan_NewFrame();
    ImGui_ImplSDL3_NewFrame();

    ImGui::NewFrame();
}

void Gui::render()
{
    ImGui::Render();
}
