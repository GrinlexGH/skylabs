#pragma once
#include <cstddef>
#include <span>

#include <SDL3/SDL_video.h>

#include "skylabs/engine/render/vulkan/os_adapter.hpp"

namespace sk::sdl::vulkan {
class OSAdapter final : public render::vulkan::IOSAdapter {
public:
    explicit OSAdapter(std::nullptr_t) { }
    explicit OSAdapter(SDL_Window* window) : m_windowHandle(window) { }

    [[nodiscard]] PFN_vkGetInstanceProcAddr GetVkGetInstanceProcAddr() const override;
    [[nodiscard]] std::span<const char* const> RequiredInstanceExtensions() const override;
    [[nodiscard]] vk::SurfaceKHR CreateSurface(const vk::Instance& instance) const override;

private:
    SDL_Window* m_windowHandle = nullptr;
};
}
