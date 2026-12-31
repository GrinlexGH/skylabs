#pragma once
#include <array>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
#include <stdexcept>
#include <string>

#include <glm/ext/matrix_float4x4.hpp>
#include <vk_mem_alloc_raii.hpp>
#include <vulkan/vulkan_raii.hpp>

#include "skylabs/engine/filesystem.hpp"
#include "skylabs/engine/render/renderer.hpp"
#include "skylabs/engine/render/vulkan/bindless.hpp"
#include "skylabs/engine/render/vulkan/buffer.hpp"
#include "skylabs/engine/render/vulkan/command_buffer.hpp"
#include "skylabs/engine/render/vulkan/context.hpp"
#include "skylabs/engine/render/vulkan/graphics_pipeline.hpp"
#include "skylabs/engine/render/vulkan/image.hpp"
#include "skylabs/engine/render/vulkan/os_adapter.hpp"
#include "skylabs/engine/render/vulkan/swapchain.hpp"
#include "skylabs/engine/window.hpp"

namespace sk::render::vulkan {
class Renderer final : public IRenderer {
public:
    explicit Renderer(const IWindow* window, const IOSAdapter* osAdapter,
                      const filesystem::Filesystem& filesystem);
    Renderer(const Renderer&) = delete;
    Renderer(Renderer&&) = delete;
    Renderer& operator=(const Renderer&) = delete;
    Renderer& operator=(Renderer&&) = delete;
    ~Renderer() override;

    void BeginFrame() override;
    void Draw(glm::mat4 view, float fov, float deltaTime) override;
    void EndFrame() override;

    void OnDeviceReset() override;

    void MarkSwapchainDirty();

private:
    static constexpr auto kFramesInFlight = 2;
    static constexpr auto kGeometryPoolSize = static_cast<vk::DeviceSize>(128 * 1024 * 1024);

    void RecreateSwapchain();
    void MarkSurfaceLost();

    Image LoadTexture(const std::string& path, const std::string& debugName);

    const filesystem::Filesystem* m_filesystem;

    Context m_context;
    Swapchain m_swapchain { nullptr };
    bool m_dirtySwapchain = false;

    // Frame integrity
    bool m_frameActive = false;
    bool m_surfaceLost = false;

    // Frame synchronization
    struct FrameData {
        vk::raii::CommandPool cmdPool { nullptr };
        CommandBuffer cmd { nullptr };
        vk::raii::Fence fence { nullptr };
        vk::raii::Semaphore imageAvailable { nullptr };

        Buffer viewProjection { nullptr };
        Attachment depth { nullptr };
    };

    std::array<FrameData, kFramesInFlight> m_frames;
    std::uint32_t m_frameIndex = 0;
    std::uint32_t m_currentImageIndex = std::numeric_limits<std::uint32_t>::max();

    void CreateFrameData();

    // Resource loading
    class UploadContext {
    public:
        UploadContext(std::nullptr_t) { }
        UploadContext(const Context& context);

        void UploadImage(std::span<const std::byte> pixels, const Image& dst,
                         bool generateMipmaps = true, Usage dstUsage = Usage::eSampledFragment);

        template <typename F>
            requires requires(const F& f, const CommandBuffer& cmd) {
                { f(cmd) } -> std::same_as<void>;
            }
        void ImmediateSubmit(const F& func) const {
            m_cmdPool.reset();
            m_cmd->begin({ vk::CommandBufferUsageFlagBits::eOneTimeSubmit });
            func(m_cmd);
            m_cmd->end();

            vk::CommandBufferSubmitInfo cmdInfo { };
            cmdInfo.setCommandBuffer(*m_cmd);

            vk::SubmitInfo2 submit { };
            submit.setCommandBufferInfos(cmdInfo);
            m_queue->submit2(submit, *m_fence);

            if (m_device->waitForFences({ *m_fence }, true, std::numeric_limits<std::uint64_t>::max()) !=
                vk::Result::eSuccess) {
                throw std::runtime_error { "Failed to wait for single-time command fence" };
            }

            m_device->resetFences({ *m_fence });
        }

    private:
        const vk::raii::Device* m_device = nullptr;
        const vk::raii::Queue* m_queue = nullptr;
        const vma::raii::Allocator* m_allocator = nullptr;

        vk::raii::CommandPool m_cmdPool { nullptr };
        CommandBuffer m_cmd { nullptr };
        vk::raii::Fence m_fence { nullptr };
    };

    UploadContext m_uploadContext { nullptr };

    Image m_texture { nullptr };
    vk::raii::Sampler m_sampler { nullptr };
    vk::raii::ImageView m_textureView { nullptr };

    Bindless m_bindless { nullptr };
    TextureHandle m_textureHandle = 0;
    SamplerHandle m_samplerHandle = 0;

    GraphicsPipeline m_pipeline { nullptr };
    vk::raii::PipelineLayout m_pipelineLayout { nullptr };
};
}
