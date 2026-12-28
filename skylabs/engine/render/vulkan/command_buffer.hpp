#pragma once
#include <cstddef>
#include <cstdint>
#include <variant>
#include <vector>

#include "skylabs/engine/render/vulkan/buffer.hpp"
#include "skylabs/engine/render/vulkan/image.hpp"

namespace sk::render::vulkan {
enum class BarrierType : std::uint8_t { eRegular, eRelease, eAcquire };

enum class Usage : std::uint8_t {
    eNone,
    eColorAttachment,
    eDepthWrite,
    eDepthRead,
    eSampledFragment,
    eVertexRead,
    eComputeWrite,
    eTransferRead,
    eTransferWrite,
    eSwapchainAcquire,
    ePresent
};

struct ImageBarrier {
    const Image& image;
    vk::ImageSubresourceRange range { };
    Usage oldUsage = Usage::eNone;
    Usage newUsage = Usage::eNone;
    BarrierType type = BarrierType::eRegular;
    std::uint32_t srcQueue = vk::QueueFamilyIgnored;
    std::uint32_t dstQueue = vk::QueueFamilyIgnored;
};

struct BufferBarrier {
    const Buffer& buffer;
    Usage oldUsage = Usage::eNone;
    Usage newUsage = Usage::eNone;
    BarrierType type = BarrierType::eRegular;
    std::uint32_t srcQueue = vk::QueueFamilyIgnored;
    std::uint32_t dstQueue = vk::QueueFamilyIgnored;
};

struct BufferCopyOffsets {
    vk::DeviceSize srcOffset = 0;
    vk::DeviceSize dstOffset = 0;
};

class CommandBuffer {
public:
    explicit CommandBuffer(std::nullptr_t) { }
    explicit CommandBuffer(vk::raii::CommandBuffer&& commandBuffer);

    [[nodiscard]] const vk::raii::CommandBuffer& operator*() const noexcept { return m_handle; }
    [[nodiscard]] const vk::raii::CommandBuffer* operator->() const noexcept { return &m_handle; }

    void PipelineBarrier(const std::vector<std::variant<ImageBarrier, BufferBarrier>>& barriers) const;

    void Copy(const Buffer& src, const Image& dst) const;
    void Copy(const Buffer& src, const Buffer& dst, vk::DeviceSize size,
              const BufferCopyOffsets& offsets = { }) const;

    void GenerateMipmaps(const Image& image, Usage srcUsage = Usage::eTransferWrite,
                         Usage dstUsage = Usage::eSampledFragment) const;

private:
    vk::raii::CommandBuffer m_handle { nullptr };
};
}
