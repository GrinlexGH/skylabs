#include "skylabs/engine/render/vulkan/bindless.hpp"

#include <algorithm>
#include <array>
#include <cstdint>

#include <vulkan/vulkan_raii.hpp>

#include "vulkan/vulkan.hpp"

namespace {
struct IndexingProperties {
    vk::PhysicalDeviceLimits limits { };
    vk::PhysicalDeviceVulkan12Properties props12 { };
};

IndexingProperties GetIndexingProperties(const vk::raii::PhysicalDevice& physicalDevice) {
    vk::PhysicalDeviceVulkan12Properties vulkan12Properties { };
    vk::PhysicalDeviceProperties2 properties2 { };
    properties2.pNext = &vulkan12Properties;
    physicalDevice.getProperties2(&properties2);
    return { .limits = properties2.properties.limits, .props12 = vulkan12Properties };
}
}

namespace sk::render::vulkan {
Bindless::Bindless(const vk::raii::PhysicalDevice& physicalDevice, const vk::raii::Device& device)
    : m_device(&device) {
    const auto [limits, props] = GetIndexingProperties(physicalDevice);
    const std::uint32_t imageCount = std::min(1024u, props.maxDescriptorSetUpdateAfterBindSampledImages);
    const std::uint32_t samplerCount = 1;

    // Set layout
    vk::DescriptorSetLayoutBinding imageBinding { };
    imageBinding.binding = 0;
    imageBinding.descriptorCount = imageCount;
    imageBinding.descriptorType = vk::DescriptorType::eSampledImage;
    imageBinding.stageFlags = vk::ShaderStageFlagBits::eAllGraphics | vk::ShaderStageFlagBits::eCompute;

    vk::DescriptorSetLayoutBinding samplerBinding { };
    samplerBinding.binding = 1;
    samplerBinding.descriptorCount = samplerCount;
    samplerBinding.descriptorType = vk::DescriptorType::eSampler;
    samplerBinding.stageFlags =
        vk::ShaderStageFlagBits::eAllGraphics | vk::ShaderStageFlagBits::eCompute;

    std::array bindings { imageBinding, samplerBinding };

    vk::DescriptorBindingFlags bindingFlags = vk::DescriptorBindingFlagBits::ePartiallyBound |
                                              vk::DescriptorBindingFlagBits::eUpdateAfterBind |
                                              vk::DescriptorBindingFlagBits::eUpdateUnusedWhilePending;

    std::array flags { bindingFlags, bindingFlags };

    vk::DescriptorSetLayoutBindingFlagsCreateInfo flagsCreateInfo { };
    flagsCreateInfo.setBindingFlags(flags);

    vk::DescriptorSetLayoutCreateInfo setLayoutInfo { };
    setLayoutInfo.setBindings(bindings);
    setLayoutInfo.pNext = &flagsCreateInfo;
    setLayoutInfo.flags = vk::DescriptorSetLayoutCreateFlagBits::eUpdateAfterBindPool;

    m_setLayout = vk::raii::DescriptorSetLayout { *m_device, setLayoutInfo };

    // Pool
    vk::DescriptorPoolSize imagePoolSize { };
    imagePoolSize.descriptorCount = imageCount;
    imagePoolSize.type = vk::DescriptorType::eSampledImage;

    vk::DescriptorPoolSize samplerPoolSize { };
    samplerPoolSize.descriptorCount = samplerCount;
    samplerPoolSize.type = vk::DescriptorType::eSampler;

    std::array poolSizes = { imagePoolSize, samplerPoolSize };

    vk::DescriptorPoolCreateInfo poolCreateInfo { };
    poolCreateInfo.setPoolSizes(poolSizes);
    poolCreateInfo.maxSets = 1;
    poolCreateInfo.flags = vk::DescriptorPoolCreateFlagBits::eUpdateAfterBind;

    m_pool = vk::raii::DescriptorPool { *m_device, poolCreateInfo };

    // Allocating sets
    vk::DescriptorSetAllocateInfo allocateInfo { };
    allocateInfo.descriptorPool = m_pool;
    allocateInfo.setSetLayouts({ *m_setLayout });

    m_set = m_device->allocateDescriptorSets(allocateInfo).back().release();
}

TextureHandle Bindless::RegisterTexture(const vk::ImageView view) {
    const std::uint32_t index = m_nextImageIndex++;

    vk::DescriptorImageInfo imageInfo { };
    imageInfo.imageView = view;
    imageInfo.imageLayout = vk::ImageLayout::eShaderReadOnlyOptimal;

    vk::WriteDescriptorSet write { };
    write.dstSet = m_set;
    write.dstBinding = 0;
    write.descriptorCount = 1;
    write.descriptorType = vk::DescriptorType::eSampledImage;
    write.dstArrayElement = index;
    write.pImageInfo = &imageInfo;

    m_device->updateDescriptorSets({ write }, { });

    return index;
}

SamplerHandle Bindless::RegisterSampler(const vk::Sampler sampler) {
    const std::uint32_t index = m_nextSamplerIndex++;

    vk::DescriptorImageInfo samplerInfo { };
    samplerInfo.sampler = sampler;

    vk::WriteDescriptorSet write { };
    write.dstSet = m_set;
    write.dstBinding = 1;
    write.descriptorCount = 1;
    write.descriptorType = vk::DescriptorType::eSampler;
    write.dstArrayElement = index;
    write.pImageInfo = &samplerInfo;

    m_device->updateDescriptorSets({ write }, { });

    return index;
}
}
