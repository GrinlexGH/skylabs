#pragma once
#include <cstddef>

#include <SDL3/SDL_video.h>

#include "skylabs/engine/utils.hpp"
#include "skylabs/engine/window.hpp"

namespace sk::sdl {
class Window final : public IWindow {
public:
    Window() = delete;
    explicit Window(std::nullptr_t) { }
    explicit Window(const char* title, int w, int h, SDL_WindowFlags flags = 0);
    Window(const Window&) = delete;
    Window(Window&& other) noexcept;
    Window& operator=(const Window&) = delete;
    Window& operator=(Window&& rhs) noexcept;
    ~Window() override;

    [[nodiscard]] SDL_Window* operator*() const noexcept { return m_handle; }

    [[nodiscard]] utils::Extent2D DrawableSize() const override;
    [[nodiscard]] bool IsMinimized() const override;
    [[nodiscard]] bool IsRenderAvailable() const override;

private:
    void Cleanup();

    SDL_Window* m_handle = nullptr;
};
}
