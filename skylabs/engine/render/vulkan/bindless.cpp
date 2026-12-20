#include "skylabs/engine/render/vulkan/bindless.hpp"

namespace sk::render::vulkan {
Bindless::Bindless(const Context& context) {
    vk::PhysicalDeviceDescriptorIndexingProperties indexingProperties { };
    vk::PhysicalDeviceProperties2 properties2 { };
    properties2.pNext = &indexingProperties;
    context.PhysicalDevice().getProperties2(&properties2);

    std::uint32_t descriptorCount = indexingProperties.maxDescriptorSetUpdateAfterBindSampledImages;

    vk::DescriptorSetLayoutBinding binding { };
    binding.binding = 0;
    binding.descriptorCount = descriptorCount;
    binding.descriptorType = vk::DescriptorType::eSampledImage;
    binding.stageFlags = vk::ShaderStageFlagBits::eFragment;

    vk::DescriptorSetLayoutCreateInfo layoutInfo { };
    layoutInfo.setBindings({ binding });
    layoutInfo.flags = vk::DescriptorSetLayoutCreateFlagBits::eUpdateAfterBindPool;
}
}
