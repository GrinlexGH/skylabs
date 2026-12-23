#include "skylabs/engine/render/vulkan/bindless.hpp"

namespace {
vk::PhysicalDeviceDescriptorIndexingProperties GetIndexingProperties(
    const vk::raii::PhysicalDevice& physicalDevice) {
    vk::PhysicalDeviceDescriptorIndexingProperties indexingProperties { };
    vk::PhysicalDeviceProperties2 properties2 { };
    properties2.pNext = &indexingProperties;
    physicalDevice.getProperties2(&properties2);
    return indexingProperties;
}
}

namespace sk::render::vulkan {
Bindless::Bindless(const Context& context) {
    const vk::PhysicalDeviceDescriptorIndexingProperties props =
        GetIndexingProperties(context.PhysicalDevice());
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
