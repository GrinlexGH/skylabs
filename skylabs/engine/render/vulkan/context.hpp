#pragma once
#include <cstdint>
#include <limits>

#include <vk_mem_alloc_raii.hpp>
#include <vulkan/vulkan_raii.hpp>

#include "skylabs/engine/render/vulkan/os_adapter.hpp"

namespace sk::render::vulkan {
struct Queue {
    vk::raii::Queue handle { nullptr };
    std::uint32_t family = std::numeric_limits<std::uint32_t>::max();
};

struct Queues {
    Queue compute;
    Queue graphics;
    Queue present;
};

struct DeviceCaps {
    std::uint32_t apiVersion = vk::ApiVersion10;
    bool debugUtils = false;
    bool maintenance5 = false;
    bool memoryPriority = false;
};

class Context {
public:
    explicit Context(const IOSAdapter* osAdapter);
    Context(const Context&) = delete;
    Context(Context&&) = delete;
    Context& operator=(const Context&) = delete;
    Context& operator=(Context&&) = delete;
    ~Context() = default;

    [[nodiscard]] const vk::raii::Instance& Instance() const noexcept { return m_instance; }
    [[nodiscard]] const vk::raii::SurfaceKHR& Surface() const noexcept { return m_surface; }
    [[nodiscard]] const vk::raii::PhysicalDevice& PhysicalDevice() const noexcept {
        return m_physicalDevice;
    }
    [[nodiscard]] const vk::raii::Device& Device() const noexcept { return m_device; }
    [[nodiscard]] DeviceCaps Caps() const noexcept { return m_caps; }
    [[nodiscard]] const Queues& GetQueues() const noexcept { return m_queues; }
    [[nodiscard]] const vma::raii::Allocator& Allocator() const noexcept { return m_allocator; }

    void RecreateSurface();

private:
    const IOSAdapter* m_osAdapter = nullptr;

    vk::raii::Instance m_instance { nullptr };
    vk::raii::DebugUtilsMessengerEXT m_debugUtilsMessenger { nullptr };
    vk::raii::SurfaceKHR m_surface { nullptr };
    vk::raii::PhysicalDevice m_physicalDevice { nullptr };
    vk::raii::Device m_device { nullptr };
    DeviceCaps m_caps;
    Queues m_queues;
    vma::raii::Allocator m_allocator { nullptr };
};
}
