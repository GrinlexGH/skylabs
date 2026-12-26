#pragma once
#include <span>

#include <SDL3/SDL_video.h>
#include <vulkan/vulkan.hpp>

namespace sk::sdl::vulkan {
std::span<const char* const> GetInstanceExtensions();
vk::SurfaceKHR CreateSurface(SDL_Window* window, const vk::Instance& instance);
}
