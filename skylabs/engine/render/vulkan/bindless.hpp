#pragma once
#include "skylabs/engine/render/vulkan/context.hpp"

namespace sk::render::vulkan {
class Bindless {
public:
    Bindless(const Context& context);

private:
    vk::raii::DescriptorSetLayout m_setLayout { nullptr };
};
}
