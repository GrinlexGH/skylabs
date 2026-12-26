#pragma once
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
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
    explicit CommandBuffer(const vk::raii::Device& device, vk::raii::CommandBuffer&& commandBuffer);

    [[nodiscard]] const vk::raii::CommandBuffer& operator*() const noexcept { return m_handle; }
    [[nodiscard]] const vk::raii::CommandBuffer* operator->() const noexcept { return &m_handle; }

    template <typename F>
        requires requires(const F& f, const CommandBuffer& cmd) {
            { f(cmd) } -> std::same_as<void>;
        }
    void ImmediateSubmit(const vk::raii::Queue& queue, const F& func) const {
        m_handle.begin({ vk::CommandBufferUsageFlagBits::eOneTimeSubmit });
        func(*this);
        m_handle.end();

        const vk::raii::Fence fence { *m_device, vk::FenceCreateInfo { } };

        vk::CommandBufferSubmitInfo cmdInfo { };
        cmdInfo.setCommandBuffer(*m_handle);

        vk::SubmitInfo2 submit { };
        submit.setCommandBufferInfos(cmdInfo);
        queue.submit2(submit, *fence);

        if (m_device->waitForFences({ *fence }, true, std::numeric_limits<std::uint64_t>::max()) !=
            vk::Result::eSuccess) {
            throw std::runtime_error { "Failed to wait for single-time command fence" };
        }
    }

    void PipelineBarrier(const std::vector<std::variant<ImageBarrier, BufferBarrier>>& barriers) const;

    void Copy(const Buffer& src, const Image& dst) const;
    void Copy(const Buffer& src, const Buffer& dst, vk::DeviceSize size,
              const BufferCopyOffsets& offsets = { }) const;

    void GenerateMipmaps(const Image& image, Usage srcUsage = Usage::eTransferWrite,
                         Usage dstUsage = Usage::eSampledFragment) const;

private:
    const vk::raii::Device* m_device = nullptr;
    vk::raii::CommandBuffer m_handle { nullptr };
};

class CommandBufferAllocator {
public:
    explicit CommandBufferAllocator(std::nullptr_t) { }
    explicit CommandBufferAllocator(const vk::raii::Device& device, std::uint32_t familyIndex);
    CommandBufferAllocator(const CommandBufferAllocator&) = delete;
    CommandBufferAllocator(CommandBufferAllocator&&) noexcept = default;
    CommandBufferAllocator& operator=(const CommandBufferAllocator&) = delete;
    CommandBufferAllocator& operator=(CommandBufferAllocator&&) noexcept = default;
    ~CommandBufferAllocator() = default;

    std::vector<CommandBuffer> Allocate(vk::CommandBufferLevel level, std::uint32_t count) const;

private:
    const vk::raii::Device* m_device = nullptr;
    vk::raii::CommandPool m_pool { nullptr };
};
}
