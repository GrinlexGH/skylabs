#pragma once
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <vector>

#include "skylabs/engine/render/vulkan/context.hpp"
#include "skylabs/engine/render/vulkan/image.hpp"
#include "skylabs/engine/window.hpp"

namespace sk::render::vulkan {
struct SwapchainRecreateInfo {
    std::optional<std::uint32_t> imageCount = std::nullopt;
    std::optional<vk::PresentModeKHR> presentMode = std::nullopt;
};

enum class SwapchainStatus : std::uint8_t { eOk, eSuboptimal, eOutOfDate };

struct AcquiredImage {
    std::uint32_t index = std::numeric_limits<std::uint32_t>::max();
    const Attachment* image = nullptr;
    vk::Semaphore renderFinished { nullptr };
};

struct AcquireResult {
    SwapchainStatus status = SwapchainStatus::eOutOfDate;
    AcquiredImage image;
};

class Swapchain {
public:
    explicit Swapchain(const Context& ctx, const IWindow* window, std::uint32_t desiredImageCount,
                       vk::PresentModeKHR desiredPresentMode);

    [[nodiscard]] AcquireResult AcquireNextImage(vk::Semaphore imageAvailable) const;
    [[nodiscard]] SwapchainStatus Present(const AcquiredImage& presentImage) const;

    void Clear();
    void Recreate(SwapchainRecreateInfo override = { });

    [[nodiscard]] bool IsOutdated() const;

    [[nodiscard]] vk::SurfaceFormatKHR SurfaceFormat() const { return m_surfaceFormat; }
    [[nodiscard]] vk::SurfaceTransformFlagsKHR SurfaceTransform() const { return m_surfaceTransform; }
    [[nodiscard]] vk::Extent2D Extent() const { return m_extent; }
    [[nodiscard]] vk::PresentModeKHR PresentMode() const { return m_presentMode; }

private:
    void CreateSwapchain(const std::uint32_t desiredImageCount, vk::PresentModeKHR desiredPresentMode,
                         VkSwapchainKHR oldHandle);

    const Context* m_context = nullptr;
    const IWindow* m_window = nullptr;

    vk::raii::SwapchainKHR m_handle { nullptr };

    std::uint32_t m_desiredImageCount = std::numeric_limits<std::uint32_t>::max();
    vk::PresentModeKHR m_desiredPresentMode { };

    vk::SurfaceFormatKHR m_surfaceFormat { };
    vk::SurfaceTransformFlagsKHR m_surfaceTransform;
    vk::Extent2D m_extent { };
    vk::PresentModeKHR m_presentMode { };

    std::vector<Attachment> m_images;
    std::vector<vk::raii::Semaphore> m_renderFinishedSemaphores;
};
}
