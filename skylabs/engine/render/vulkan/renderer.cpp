#include "skylabs/engine/render/vulkan/renderer.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <memory>
#include <span>
#include <stdexcept>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include <fmt/format.h>
#include <glm/ext/matrix_float4x4.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <glm/ext/vector_float3.hpp>
#include <glm/gtx/type_aligned.hpp>
#include <glm/trigonometric.hpp>
#include <tracy/Tracy.hpp>
#include <vulkan/vulkan_raii.hpp>

#include "skylabs/engine/filesystem.hpp"
#include "skylabs/engine/logging.hpp"
#include "skylabs/engine/render/vulkan/bindless.hpp"
#include "skylabs/engine/render/vulkan/command_buffer.hpp"
#include "skylabs/engine/render/vulkan/graphics_pipeline.hpp"
#include "skylabs/engine/render/vulkan/image.hpp"
#include "skylabs/engine/utils.hpp"
#include "skylabs/engine/window.hpp"

#include "vulkan/vulkan.hpp"

namespace {
struct TexturePush {
    vk::DeviceAddress viewProjAddr = 0;
    std::uint32_t textureIndex = 0;
    std::uint32_t samplerIndex = 0;
};

struct ViewProjection {
    glm::aligned_mat4 view { 1 };
    glm::aligned_mat4 projection { 1 };
};

glm::mat4 ReverseZPerspective(const unsigned int width, const unsigned int height, const float fov = 90,
                              const float nearZ = 0.01f) {
    glm::mat4 proj = glm::mat4(0.0f);
    const float g = 1.0f / std::tan(0.5f * glm::radians(fov));
    proj[0][0] = g / (static_cast<float>(width) / static_cast<float>(height));
    proj[1][1] = -g;
    proj[2][3] = -1.0f;
    proj[3][2] = nearZ;

    return proj;
}
}

namespace sk::render::vulkan {
Renderer::UploadContext::UploadContext(const Context& context)
    : m_device(&*context.GetDevice()),
      m_queue(&*context.GetQueues().graphics),
      m_allocator(&context.Allocator()) {
    vk::CommandPoolCreateInfo loadingCmdPoolCreateInfo { };
    loadingCmdPoolCreateInfo.setQueueFamilyIndex(context.GetQueues().graphics.FamilyIndex());
    m_cmdPool = vk::raii::CommandPool { *m_device, loadingCmdPoolCreateInfo };

    vk::CommandBufferAllocateInfo loadingCmdAllocateInfo { };
    loadingCmdAllocateInfo.setCommandBufferCount(1);
    loadingCmdAllocateInfo.setCommandPool(m_cmdPool);
    m_cmd = CommandBuffer { std::move(m_device->allocateCommandBuffers(loadingCmdAllocateInfo).back()) };

    m_fence = vk::raii::Fence { *m_device, vk::FenceCreateInfo { } };
}

void Renderer::UploadContext::UploadImage(std::span<const std::byte> pixels, const Image& dst,
                                          bool generateMipmaps, Usage dstUsage) {
    Buffer stagingBuffer { *m_device, *m_allocator, pixels.size_bytes(), MemoryLocation::eHostVisible,
                           vk::BufferUsageFlagBits::eTransferSrc };

    std::memcpy(stagingBuffer.HostAddress(), pixels.data(), pixels.size_bytes());

    ImmediateSubmit([&](const CommandBuffer& cmd) {
        cmd.PipelineBarrier(
            { ImageBarrier { dst, dst.FullRange(), Usage::eNone, Usage::eTransferWrite } });
        cmd.Copy(stagingBuffer, dst);

        if (generateMipmaps) {
            cmd.GenerateMipmaps(dst, Usage::eTransferWrite, dstUsage);
        } else {
            cmd.PipelineBarrier(
                { ImageBarrier { dst, dst.FullRange(), Usage::eTransferWrite, dstUsage } });
        }
    });
}

Renderer::Renderer(const IWindow* const window, const IOSAdapter* const osAdapter,
                   const filesystem::Filesystem& filesystem)
    : m_filesystem(&filesystem), m_context(window, osAdapter) {
    m_swapchain = Swapchain { m_context.PhysicalDevice(),  m_context.GetDevice(),
                              m_context.GetQueues(),       window,
                              m_context.Surface(),         3,
                              vk::PresentModeKHR::eMailbox };

    m_uploadContext = UploadContext { m_context };

    // Frame synchronization
    CreateFrameData();

    // Base pipeline
    m_texture = LoadTexture("assets://texture.jpg", "Watermelons");

    const Shader vert(*m_context.GetDevice(), vk::ShaderStageFlagBits::eVertex,
                      filesystem.LoadAsVector32("res://shaders/triangle.vert.spv"));
    const Shader frag(*m_context.GetDevice(), vk::ShaderStageFlagBits::eFragment,
                      filesystem.LoadAsVector32("res://shaders/triangle.frag.spv"));

    m_bindless = Bindless { m_context };

    vk::SamplerCreateInfo samplerCreateInfo { };
    samplerCreateInfo.maxLod = vk::LodClampNone;
    samplerCreateInfo.magFilter = vk::Filter::eLinear;
    samplerCreateInfo.minFilter = vk::Filter::eLinear;
    samplerCreateInfo.mipmapMode = vk::SamplerMipmapMode::eLinear;
    samplerCreateInfo.addressModeU = vk::SamplerAddressMode::eClampToEdge;
    samplerCreateInfo.addressModeV = vk::SamplerAddressMode::eClampToEdge;
    samplerCreateInfo.addressModeW = vk::SamplerAddressMode::eClampToEdge;
    m_sampler = vk::raii::Sampler { *m_context.GetDevice(), samplerCreateInfo };

    vk::ImageViewCreateInfo textureViewCreateInfo { };
    textureViewCreateInfo.image = *m_texture;
    textureViewCreateInfo.viewType = vk::ImageViewType::e2D;
    textureViewCreateInfo.format = m_texture.Format();
    textureViewCreateInfo.subresourceRange = m_texture.FullRange();
    m_textureView = vk::raii::ImageView { *m_context.GetDevice(), textureViewCreateInfo };

    m_textureHandle = m_bindless.RegisterTexture(m_textureView);
    m_samplerHandle = m_bindless.RegisterSampler(m_sampler);

    vk::PushConstantRange pushConstant {
        vk::ShaderStageFlagBits::eVertex | vk::ShaderStageFlagBits::eFragment, 0, sizeof(TexturePush)
    };

    vk::PipelineLayoutCreateInfo createInfo { };
    createInfo.setSetLayouts({ *m_bindless.Layout() });
    createInfo.setPushConstantRanges({ pushConstant });

    m_pipelineLayout = { *m_context.GetDevice(), createInfo };

    std::array colorFormats { m_swapchain.SurfaceFormat().format };
    m_pipeline =
        GraphicsPipeline { m_context.GetDevice(),
                           { .layout = m_pipelineLayout,
                             .shaders = { &vert, &frag },
                             .vertexBindings = { },
                             .renderingInfo = { { }, colorFormats, m_frames[0].depth.Format() } } };
}

void Renderer::CreateFrameData() {
    for (auto i : utils::Range(kFramesInFlight)) {
        vk::CommandPoolCreateInfo cmdPoolCreateInfo { };
        cmdPoolCreateInfo.queueFamilyIndex = m_context.GetQueues().graphics.FamilyIndex();
        m_frames[i].cmdPool = vk::raii::CommandPool { *m_context.GetDevice(), cmdPoolCreateInfo };

        vk::CommandBufferAllocateInfo cmdAllocateInfo { };
        cmdAllocateInfo.commandBufferCount = 1;
        cmdAllocateInfo.commandPool = m_frames[i].cmdPool;
        m_frames[i].cmd = CommandBuffer { std::move(
            m_context.GetDevice()->allocateCommandBuffers(cmdAllocateInfo).back()) };

        vk::FenceCreateInfo fenceCreateInfo { };
        fenceCreateInfo.flags = vk::FenceCreateFlagBits::eSignaled;
        m_frames[i].fence = vk::raii::Fence { *m_context.GetDevice(), fenceCreateInfo };

        vk::SemaphoreCreateInfo semaphoreCreateInfo { };
        m_frames[i].imageAvailable = vk::raii::Semaphore { *m_context.GetDevice(), semaphoreCreateInfo };

        m_frames[i].viewProjection = Buffer { *m_context.GetDevice(), m_context.Allocator(),
                                              sizeof(ViewProjection), MemoryLocation::eHostVisible };

        m_frames[i].depth =
            Attachment { *m_context.GetDevice(), m_context.Allocator(),
                         ImageCreateInfo { .format = vk::Format::eD32Sfloat,
                                           .extent = vk::Extent3D { m_swapchain.Extent(), 1 },
                                           .usage = vk::ImageUsageFlagBits::eDepthStencilAttachment,
                                           .queueFamilies = { } } };
    }
}

Renderer::~Renderer() {
    try {
        m_context.GetDevice()->waitIdle();
    } catch (const vk::SystemError& e) {
        log::Error("Failed to destroy renderer: {}", e.what());
    }
}

void Renderer::BeginFrame() {
    if (m_frameActive || m_surfaceLost) return;

    FrameData& frame = m_frames[m_frameIndex];

    try {
        // May throw surface lost error
        if (m_dirtySwapchain) {
            if (m_swapchain.IsOutdated()) {
                m_context.GetDevice()->waitIdle();
                RecreateSwapchain();
            }

            m_dirtySwapchain = false;
        }

        {
            ZoneNamed(waitFrameInFlight, "Wait frame in flight");
            std::ignore = m_context.GetDevice()->waitForFences(
                { frame.fence }, vk::True, std::numeric_limits<std::uint64_t>::max());
        }

        // Acquire next image from the swapchain
        vk::Result result;
        std::tie(result, m_currentImageIndex) = m_swapchain->acquireNextImage(
            std::numeric_limits<std::uint64_t>::max(), frame.imageAvailable);

        if (result == vk::Result::eErrorOutOfDateKHR) {
            m_context.GetDevice()->waitIdle();
            RecreateSwapchain();

            std::tie(result, m_currentImageIndex) = m_swapchain->acquireNextImage(
                std::numeric_limits<std::uint64_t>::max(), frame.imageAvailable);

            // If we still can't restore the swapchain, simply skip the frame
            if (result == vk::Result::eErrorOutOfDateKHR) {
                return;
            } else if (result == vk::Result::eSuboptimalKHR) {
                MarkSwapchainDirty();
            }
        } else if (result == vk::Result::eSuboptimalKHR) {
            MarkSwapchainDirty();
        }
    } catch (const vk::SurfaceLostKHRError&) {
        MarkSurfaceLost();
        return;
    }

    const auto& cmd = frame.cmd;
    frame.cmdPool.reset();
    cmd->begin({ vk::CommandBufferUsageFlagBits::eOneTimeSubmit });
    cmd.PipelineBarrier({ ImageBarrier { .image = m_swapchain.Images()[m_currentImageIndex],
                                         .range = m_swapchain.Images()[m_currentImageIndex].FullRange(),
                                         .oldUsage = Usage::eSwapchainAcquire,
                                         .newUsage = Usage::eColorAttachment },
                          ImageBarrier { .image = frame.depth,
                                         .range = frame.depth.FullRange(),
                                         .oldUsage = Usage::eNone,
                                         .newUsage = Usage::eDepthWrite } });

    m_frameActive = true;
}

void Renderer::Draw(const glm::mat4 view, const float fov, float /*deltatime*/) {
    if (!m_frameActive) return;

    // Update model and view
    auto [width, height] = m_swapchain.Extent();

    // Rotate render if we need
    const vk::SurfaceTransformFlagsKHR surfaceTransform = m_swapchain.SurfaceTransform();
    glm::mat4 rotation { 1 };

    if (surfaceTransform == vk::SurfaceTransformFlagBitsKHR::eRotate90) {
        rotation = glm::rotate(glm::mat4(1.0f), glm::radians(90.0f), glm::vec3(0, 0, 1));
    } else if (surfaceTransform == vk::SurfaceTransformFlagBitsKHR::eRotate270) {
        rotation = glm::rotate(glm::mat4(1.0f), glm::radians(270.0f), glm::vec3(0, 0, 1));
    } else if (surfaceTransform == vk::SurfaceTransformFlagBitsKHR::eRotate180) {
        rotation = glm::rotate(glm::mat4(1.0f), glm::radians(180.0f), glm::vec3(0, 0, 1));
    }

    const ViewProjection viewProjection {
        .view = view,
        .projection = rotation * ReverseZPerspective(width, height, fov),
    };

    auto& frame = m_frames[m_frameIndex];

    std::memcpy(frame.viewProjection.HostAddress(), &viewProjection, sizeof(viewProjection));

    // Render frame
    const auto& cmd = frame.cmd;
    const auto& swapchainImage = m_swapchain.Images()[m_currentImageIndex];

    vk::RenderingAttachmentInfo colorAttachmentInfo { };
    colorAttachmentInfo.imageView = *swapchainImage.View();
    colorAttachmentInfo.imageLayout = vk::ImageLayout::eColorAttachmentOptimal;
    colorAttachmentInfo.loadOp = vk::AttachmentLoadOp::eClear;
    colorAttachmentInfo.storeOp = vk::AttachmentStoreOp::eStore;
    colorAttachmentInfo.clearValue.color = vk::ClearColorValue { 0.0f, 0.0f, 0.0f, 0.0f };

    vk::RenderingAttachmentInfo depthAttachmentInfo { };
    depthAttachmentInfo.imageView = *frame.depth.View();
    depthAttachmentInfo.imageLayout = vk::ImageLayout::eDepthStencilAttachmentOptimal;
    depthAttachmentInfo.loadOp = vk::AttachmentLoadOp::eClear;
    depthAttachmentInfo.storeOp = vk::AttachmentStoreOp::eDontCare;
    depthAttachmentInfo.clearValue.depthStencil = vk::ClearDepthStencilValue { 0.0f };

    vk::RenderingInfo renderInfo { };
    renderInfo.renderArea = vk::Rect2D { { 0, 0 }, swapchainImage.Extent2D() };
    renderInfo.layerCount = 1;
    renderInfo.setColorAttachments({ colorAttachmentInfo });
    renderInfo.pDepthAttachment = &depthAttachmentInfo;

    cmd->beginRendering(renderInfo);

    cmd->bindPipeline(vk::PipelineBindPoint::eGraphics, *m_pipeline);
    cmd->setViewport(0, { { 0.0f, 0.0f, static_cast<float>(swapchainImage.Extent().width),
                            static_cast<float>(swapchainImage.Extent().height), 0.0f, 1.0f } });
    cmd->setScissor(0, { { { 0, 0 }, swapchainImage.Extent2D() } });
    cmd->bindDescriptorSets(vk::PipelineBindPoint::eGraphics, m_pipeline.Layout(), 0, m_bindless.Set(),
                            { });

    TexturePush pushConstants {
        .viewProjAddr = frame.viewProjection.DeviceAddress(),
        .textureIndex = m_textureHandle,
        .samplerIndex = m_samplerHandle,
    };

    cmd->pushConstants<TexturePush>(
        m_pipeline.Layout(), vk::ShaderStageFlagBits::eVertex | vk::ShaderStageFlagBits::eFragment, 0,
        pushConstants);

    cmd->draw(6, 1, 0, 0);

    cmd->endRendering();
}

void Renderer::EndFrame() {
    if (!m_frameActive) return;
    m_frameActive = false;

    auto& frame = m_frames[m_frameIndex];

    const auto& cmd = frame.cmd;
    cmd.PipelineBarrier({ ImageBarrier { .image = m_swapchain.Images()[m_currentImageIndex],
                                         .range = m_swapchain.Images()[m_currentImageIndex].FullRange(),
                                         .oldUsage = Usage::eColorAttachment,
                                         .newUsage = Usage::ePresent } });

    cmd->end();

    m_context.GetDevice()->resetFences({ frame.fence });

    vk::SemaphoreSubmitInfo waitInfo { };
    waitInfo.semaphore = frame.imageAvailable;
    waitInfo.stageMask = vk::PipelineStageFlagBits2::eColorAttachmentOutput;

    vk::SemaphoreSubmitInfo signalInfo { };
    signalInfo.semaphore = *m_swapchain.RenderFinishedSemaphores()[m_currentImageIndex];
    signalInfo.stageMask = vk::PipelineStageFlagBits2::eAllCommands;

    vk::CommandBufferSubmitInfo cmdInfo { };
    cmdInfo.commandBuffer = **cmd;

    vk::SubmitInfo2 finalSubmit { };
    finalSubmit.setWaitSemaphoreInfos({ waitInfo });
    finalSubmit.setCommandBufferInfos({ cmdInfo });
    finalSubmit.setSignalSemaphoreInfos({ signalInfo });
    m_context.GetQueues().graphics->submit2(finalSubmit, frame.fence);

    m_frameIndex = (m_frameIndex + 1) % kFramesInFlight;

    try {
        vk::PresentInfoKHR presentInfo { };
        presentInfo.setWaitSemaphores(*m_swapchain.RenderFinishedSemaphores()[m_currentImageIndex]);
        presentInfo.setSwapchains({ **m_swapchain });
        presentInfo.setImageIndices({ m_currentImageIndex });
        const vk::Result result = m_context.GetQueues().present->presentKHR(presentInfo);
        if (result == vk::Result::eErrorOutOfDateKHR) {
            m_context.GetDevice()->waitIdle();
            RecreateSwapchain();
        } else if (result == vk::Result::eSuboptimalKHR) {
            MarkSwapchainDirty();
        }
    } catch (const vk::SurfaceLostKHRError&) {
        MarkSurfaceLost();
    }
}

void Renderer::MarkSwapchainDirty() { m_dirtySwapchain = true; }

void Renderer::OnDeviceReset() {
    m_context.GetDevice()->waitIdle();
    m_swapchain.Clear();
    m_context.RecreateSurface();
    RecreateSwapchain();
    m_surfaceLost = false;
}

void Renderer::RecreateSwapchain() {
    m_swapchain = Swapchain { m_swapchain, { } };

    for (auto i : utils::Range(kFramesInFlight)) {
        m_frames[i].depth =
            Attachment { *m_context.GetDevice(), m_context.Allocator(),
                         ImageCreateInfo { .format = vk::Format::eD32Sfloat,
                                           .extent = vk::Extent3D { m_swapchain.Extent(), 1 },
                                           .usage = vk::ImageUsageFlagBits::eDepthStencilAttachment,
                                           .queueFamilies = { } } };
    }

    m_dirtySwapchain = false;
}

void Renderer::MarkSurfaceLost() { m_surfaceLost = true; }

Image Renderer::LoadTexture(const std::string& path, const std::string& debugName) {
    std::unique_ptr<filesystem::IImage> ramTexture =
        m_filesystem->LoadImage(path, filesystem::ImageFormat::eRGBA32);
    if (!ramTexture) {
        throw std::runtime_error(fmt::format("Failed to load texture: {}", path));
    }

    auto [width, height] = ramTexture->Extent();
    const vk::DeviceSize imageSize = static_cast<vk::DeviceSize>(width) * height * 4;
    const std::uint32_t mipLevels =
        static_cast<std::uint32_t>(std::floor(std::log2(std::max(width, height)))) + 1;

    ImageCreateInfo imageCreateInfo { };
    imageCreateInfo.format = vk::Format::eR8G8B8A8Srgb;
    imageCreateInfo.extent = vk::Extent3D { width, height, 1 };
    imageCreateInfo.mipLevels = mipLevels;
    imageCreateInfo.usage = vk::ImageUsageFlagBits::eTransferSrc | vk::ImageUsageFlagBits::eTransferDst |
                            vk::ImageUsageFlagBits::eSampled;
    Image vramTexture { m_context.Allocator(), imageCreateInfo };

    m_uploadContext.UploadImage({ static_cast<std::byte*>(ramTexture->Pixels()), imageSize },
                                vramTexture);

    if (m_context.GetDevice().Caps().debugUtils) {
        m_context.GetDevice()->setDebugUtilsObjectNameEXT(*vramTexture, debugName);
    }

    return vramTexture;
}
}
