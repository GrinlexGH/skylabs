#include "skylabs/engine/render/vulkan/bindless.hpp"

#include <cstdint>

namespace {
vk::PhysicalDeviceVulkan12Properties GetIndexingProperties(
    const vk::raii::PhysicalDevice& physicalDevice) {
    vk::PhysicalDeviceVulkan12Properties vulkan12Properties { };
    vk::PhysicalDeviceProperties2 properties2 { };
    properties2.pNext = &vulkan12Properties;
    physicalDevice.getProperties2(&properties2);
    return vulkan12Properties;
}
}

namespace sk::render::vulkan {
Bindless::Bindless(const Context& context) {
    const vk::PhysicalDeviceVulkan12Properties props = GetIndexingProperties(context.PhysicalDevice());
    const std::uint32_t descriptorCount = props.maxDescriptorSetUpdateAfterBindSampledImages;

    vk::DescriptorSetLayoutBinding binding { };
    binding.binding = 0;
    binding.descriptorCount = descriptorCount;
    binding.descriptorType = vk::DescriptorType::eSampledImage;
    binding.stageFlags = vk::ShaderStageFlagBits::eFragment;

    vk::DescriptorSetLayoutCreateInfo setLayoutInfo { };
    setLayoutInfo.setBindings({ binding });
    setLayoutInfo.flags = vk::DescriptorSetLayoutCreateFlagBits::eUpdateAfterBindPool;

    m_setLayout = vk::raii::DescriptorSetLayout { *context.GetDevice(), setLayoutInfo };
}
}
