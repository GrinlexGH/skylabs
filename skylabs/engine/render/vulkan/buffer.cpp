#include "skylabs/engine/render/vulkan/buffer.hpp"

#include <cassert>

#include "vulkan/vulkan.hpp"

namespace sk::render::vulkan {
Buffer::Buffer(const vk::raii::Device& device, const vma::raii::Allocator& allocator,
               const vk::DeviceSize size, const MemoryLocation location, vk::BufferUsageFlags usage)
    : m_size(size) {
    vk::BufferCreateInfo createInfo { };
    createInfo.size = size;
    createInfo.sharingMode = vk::SharingMode::eExclusive;
    createInfo.usage = usage | vk::BufferUsageFlagBits::eShaderDeviceAddress;

    vma::AllocationCreateInfo allocationCreateInfo { };
    if (location == MemoryLocation::eDeviceOnly) {
        allocationCreateInfo.usage = vma::MemoryUsage::eAutoPreferDevice;
    } else {
        allocationCreateInfo.usage = vma::MemoryUsage::eAutoPreferHost;
        allocationCreateInfo.flags = vma::AllocationCreateFlagBits::eHostAccessSequentialWrite |
                                     vma::AllocationCreateFlagBits::eMapped;
    }

    vma::AllocationInfo allocationInfo;
    m_handle = vma::raii::Buffer { allocator, createInfo, allocationCreateInfo,
                                   vk::Optional { allocationInfo } };

    m_data = allocationInfo.pMappedData;
    m_address = device.getBufferAddress({ *m_handle });
}
}
