#include "skylabs/engine/render/vulkan/swapchain.hpp"

#include <cassert>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

#include <VkBootstrap.h>
#include <fmt/format.h>
#include <fmt/ranges.h>

#include "skylabs/engine/window.hpp"

namespace {
vk::SurfaceCapabilitiesKHR SurfaceCapabilities(const vk::raii::PhysicalDevice& physicalDevice,
                                               const vk::raii::SurfaceKHR& surface) {
    const vk::PhysicalDeviceSurfaceInfo2KHR surfaceInfo { *surface };
    return physicalDevice.getSurfaceCapabilities2KHR(surfaceInfo).surfaceCapabilities;
}

vk::Extent2D SurfaceExtent(const vk::SurfaceCapabilitiesKHR& caps, const sk::IWindow* window) {
    vk::Extent2D surfaceExtent = caps.currentExtent;
    if (surfaceExtent.width == std::numeric_limits<std::uint32_t>::max()) {
        const auto [width, height] = window->DrawableSize();
        surfaceExtent = vk::Extent2D { width, height };
    }

    assert(surfaceExtent.height != 0 && surfaceExtent.width != 0);

    return surfaceExtent;
}
}

namespace sk::render::vulkan {
Swapchain::Swapchain(const Context& ctx, const IWindow* window, const std::uint32_t desiredImageCount,
                     vk::PresentModeKHR desiredPresentMode)
    : m_context(&ctx), m_window(window) {
    CreateSwapchain(desiredImageCount, desiredPresentMode, VK_NULL_HANDLE);
}

AcquireResult Swapchain::AcquireNextImage(const vk::Semaphore imageAvailable) const {
    const auto [result, index] =
        m_handle.acquireNextImage(std::numeric_limits<std::uint64_t>::max(), imageAvailable);

    SwapchainStatus status = SwapchainStatus::eOk;
    if (result == vk::Result::eErrorOutOfDateKHR) {
        status = SwapchainStatus::eOutOfDate;
        return { status, { } };
    }

    if (result == vk::Result::eSuboptimalKHR) {
        status = SwapchainStatus::eSuboptimal;
    }

    return { status, { index, &m_images[index], m_renderFinishedSemaphores[index] } };
}

SwapchainStatus Swapchain::Present(const AcquiredImage& presentImage) const {
    vk::PresentInfoKHR presentInfo { };
    presentInfo.setWaitSemaphores({ presentImage.renderFinished });
    presentInfo.setSwapchains({ m_handle });
    presentInfo.setImageIndices({ presentImage.index });
    const vk::Result result = m_context->GetQueues().present.handle.presentKHR(presentInfo);

    if (result == vk::Result::eErrorOutOfDateKHR) {
        return SwapchainStatus::eOutOfDate;
    }

    if (result == vk::Result::eSuboptimalKHR) {
        return SwapchainStatus::eSuboptimal;
    }

    return SwapchainStatus::eOk;
}

void Swapchain::Clear() {
    m_images.clear();
    m_handle.clear();
    m_renderFinishedSemaphores.clear();
}

void Swapchain::Recreate(SwapchainRecreateInfo override) {
    CreateSwapchain(override.imageCount.value_or(m_desiredImageCount),
                    override.presentMode.value_or(m_desiredPresentMode), *m_handle);
}

bool Swapchain::IsOutdated() const {
    // Is the check too crude?
    const auto caps = SurfaceCapabilities(m_context->PhysicalDevice(), m_context->Surface());
    return !*m_handle || SurfaceExtent(caps, m_window) != m_extent ||
           caps.currentTransform != m_surfaceTransform;
}

void Swapchain::CreateSwapchain(const std::uint32_t desiredImageCount,
                                vk::PresentModeKHR desiredPresentMode, VkSwapchainKHR oldHandle) {
    m_desiredImageCount = desiredImageCount;
    m_desiredPresentMode = desiredPresentMode;

    const vk::SurfaceCapabilitiesKHR caps =
        SurfaceCapabilities(m_context->PhysicalDevice(), m_context->Surface());
    vk::Extent2D desiredExtent = SurfaceExtent(caps, m_window);

    vkb::SwapchainBuilder swapchainBuilder { *m_context->PhysicalDevice(), *m_context->Device(),
                                             *m_context->Surface(),
                                             m_context->GetQueues().graphics.family,
                                             m_context->GetQueues().present.family };

    auto swapchainResult =
        swapchainBuilder.set_old_swapchain(oldHandle)
            .set_desired_format(
                vk::SurfaceFormatKHR { vk::Format::eR8G8B8A8Srgb, vk::ColorSpaceKHR::eSrgbNonlinear })
            .add_fallback_format(
                vk::SurfaceFormatKHR { vk::Format::eB8G8R8A8Srgb, vk::ColorSpaceKHR::eSrgbNonlinear })
            .set_desired_present_mode(static_cast<VkPresentModeKHR>(desiredPresentMode))
            .add_fallback_present_mode(static_cast<VkPresentModeKHR>(vk::PresentModeKHR::eMailbox))
            .add_fallback_present_mode(static_cast<VkPresentModeKHR>(vk::PresentModeKHR::eFifo))
            .use_default_image_usage_flags()
            .set_desired_extent(desiredExtent.width, desiredExtent.height)
            .set_desired_min_image_count(desiredImageCount)
            .set_pre_transform_flags(static_cast<VkSurfaceTransformFlagBitsKHR>(caps.currentTransform))
            .build();

    if (!swapchainResult) {
        const std::string message =
            fmt::format("Failed to create vulkan swapchain ({}): {}", swapchainResult.error().message(),
                        fmt::join(swapchainResult.detailed_failure_reasons(), "; "));
        throw std::runtime_error { message };
    }

    vkb::Swapchain vkbSwapchain = swapchainResult.value();

    m_images.clear();
    m_renderFinishedSemaphores.clear();

    m_handle = vk::raii::SwapchainKHR { m_context->Device(), vkbSwapchain.swapchain };
    m_surfaceFormat = vk::SurfaceFormatKHR { static_cast<vk::Format>(vkbSwapchain.image_format),
                                             static_cast<vk::ColorSpaceKHR>(vkbSwapchain.color_space) };
    m_surfaceTransform = caps.currentTransform;
    m_extent = vkbSwapchain.extent;
    m_presentMode = static_cast<vk::PresentModeKHR>(vkbSwapchain.present_mode);

    const std::vector<vk::Image> rawImages = m_handle.getImages();
    m_images.reserve(rawImages.size());
    m_renderFinishedSemaphores.reserve(rawImages.size());

    for (auto& image : rawImages) {
        m_images.emplace_back(m_context->Device(), image, m_surfaceFormat.format,
                              vk::Extent3D { m_extent, 1 }, 1, 1, vk::SampleCountFlagBits::e1,
                              vk::ImageViewType::e2D);
        m_renderFinishedSemaphores.emplace_back(m_context->Device(), vk::SemaphoreCreateInfo { });
    }
}
}
