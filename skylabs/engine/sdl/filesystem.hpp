#pragma once
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>

#include <SDL3/SDL_iostream.h>
#include <SDL3/SDL_surface.h>

#include "skylabs/engine/filesystem.hpp"
#include "skylabs/engine/utils.hpp"

namespace sk::sdl {
class Image final : public filesystem::IImage {
public:
    explicit Image(SDL_Surface* surface, filesystem::ImageFormat format);
    Image(const Image&) = delete;
    Image(Image&& rhs) noexcept;
    Image& operator=(const Image&) = delete;
    Image& operator=(Image&& rhs) noexcept;
    ~Image() override;

    [[nodiscard]] utils::Extent2D Extent() const override {
        return { .width = static_cast<std::uint32_t>(m_surface->w),
                 .height = static_cast<std::uint32_t>(m_surface->h) };
    }

    [[nodiscard]] filesystem::ImageFormat Format() const override { return m_format; }
    [[nodiscard]] void* Pixels() const override { return m_surface ? m_surface->pixels : nullptr; }

private:
    SDL_Surface* m_surface = nullptr;
    filesystem::ImageFormat m_format;
};

class FileStream final : public filesystem::IFileStream {
public:
    explicit FileStream(SDL_IOStream* stream);
    FileStream(const FileStream&) = delete;
    FileStream(FileStream&& rhs) noexcept;
    FileStream& operator=(const FileStream&) = delete;
    FileStream& operator=(FileStream&& rhs) noexcept;
    ~FileStream() override;

    std::size_t Read(void* ptr, std::size_t size) override;
    std::size_t Write(const void* ptr, std::size_t size) override;
    std::int64_t Seek(std::int64_t offset, filesystem::Whence whence) override;
    std::int64_t Tell() const override;
    std::size_t Size() const override;
    bool Flush() override;

    [[nodiscard]] static SDL_IOStream* CreateIOStreamFromResource(IFileStream* stream);

private:
    void Close();

    SDL_IOStream* m_stream = nullptr;
};

class FilesystemBackend final : public filesystem::IFilesystemBackend {
public:
    ~FilesystemBackend() override = default;

    [[nodiscard]] bool Exists(const std::string& path) const override;
    [[nodiscard]] std::unique_ptr<filesystem::IFileStream> OpenRead(
        const std::string& path) const override;
    [[nodiscard]] std::unique_ptr<filesystem::IImage> OpenImage(
        const std::string& path, filesystem::ImageFormat format) const override;
};
}
