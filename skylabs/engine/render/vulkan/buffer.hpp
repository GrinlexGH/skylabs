#pragma once
#include <cstddef>
#include <cstdint>

#include <vk_mem_alloc_raii.hpp>

#include "skylabs/engine/render/vulkan/context.hpp"

namespace sk::render::vulkan {
enum class MemoryLocation : std::uint8_t {
    eDeviceOnly = 0,
    eHostVisible,
};

class Buffer {
public:
    explicit Buffer(std::nullptr_t) { }
    Buffer(const vk::raii::Device& device, const vma::raii::Allocator& allocator, vk::DeviceSize size,
           MemoryLocation location, vk::BufferUsageFlags usage = { });

    [[nodiscard]] const vma::raii::Buffer& operator*() const noexcept { return m_handle; }
    [[nodiscard]] const vma::raii::Buffer* operator->() const noexcept { return &m_handle; }

    [[nodiscard]] vk::DeviceAddress DeviceAddress() const noexcept { return m_address; }
    [[nodiscard]] void* HostAddress() const noexcept { return m_data; }
    [[nodiscard]] std::size_t Size() const noexcept { return m_size; }

private:
    vma::raii::Buffer m_handle { nullptr };

    void* m_data = nullptr;
    vk::DeviceSize m_size = 0;
    vk::DeviceAddress m_address = 0;
};
}
