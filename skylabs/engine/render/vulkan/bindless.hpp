#pragma once
#include <cstddef>
#include <cstdint>

#include <vulkan/vulkan_raii.hpp>

#include "skylabs/engine/render/vulkan/context.hpp"

namespace sk::render::vulkan {

using TextureHandle = std::uint32_t;
using SamplerHandle = std::uint32_t;

class Bindless {
public:
    explicit Bindless(std::nullptr_t) { }
    explicit Bindless(const vk::raii::PhysicalDevice& physicalDevice, const vk::raii::Device& device);

    TextureHandle RegisterTexture(vk::ImageView view);
    SamplerHandle RegisterSampler(vk::Sampler sampler);

    [[nodiscard]] const vk::raii::DescriptorSetLayout& Layout() const { return m_setLayout; }
    [[nodiscard]] vk::DescriptorSet Set() const { return m_set; }

private:
    const vk::raii::Device* m_device = nullptr;

    vk::raii::DescriptorSetLayout m_setLayout { nullptr };
    vk::raii::DescriptorPool m_pool { nullptr };
    vk::DescriptorSet m_set { nullptr };

    std::uint32_t m_nextImageIndex = 0;
    std::uint32_t m_nextSamplerIndex = 0;
};
}
