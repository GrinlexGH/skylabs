#pragma once
#include <array>
#include <cstdint>
#include <limits>
#include <string>

#include <glm/ext/matrix_float4x4.hpp>

#include "skylabs/engine/filesystem.hpp"
#include "skylabs/engine/render/renderer.hpp"
#include "skylabs/engine/render/vulkan/bindless.hpp"
#include "skylabs/engine/render/vulkan/buffer.hpp"
#include "skylabs/engine/render/vulkan/command_buffer.hpp"
#include "skylabs/engine/render/vulkan/context.hpp"
#include "skylabs/engine/render/vulkan/graphics_pipeline.hpp"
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

private:
    static constexpr auto kFramesInFlight = 2;
    static constexpr auto kGeometryPoolSize = static_cast<vk::DeviceSize>(128 * 1024 * 1024);

    void RecreateSwapchain();
    void MarkSurfaceLost();

    Image LoadTexture(const std::string& path, const std::string& debugName);

    const filesystem::Filesystem* m_filesystem;

    Context m_context;
    Swapchain m_swapchain { nullptr };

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
    };

    std::array<FrameData, kFramesInFlight> m_frames;
    std::uint32_t m_frameIndex = 0;
    std::uint32_t m_currentImageIndex = std::numeric_limits<std::uint32_t>::max();

    // Resource loading
    vk::raii::CommandPool m_loadingCmdPool { nullptr };
    CommandBuffer m_loadingCmd { nullptr };
    Buffer m_stagingBuffer { nullptr };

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
