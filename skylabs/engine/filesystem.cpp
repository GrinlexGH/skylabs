#include "skylabs/engine/filesystem.hpp"

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

#include "skylabs/engine/logging.hpp"

namespace {
template <typename T>
std::vector<T> LoadAsGenericVector(const sk::filesystem::Filesystem& fs, std::string_view uri) {
    const auto stream = fs.LoadAsIO(uri);
    if (!stream) return { };

    const std::size_t totalBytes = stream->Size();
    if (totalBytes == 0) return { };

    if constexpr (sizeof(T) > 1) {
        if (totalBytes % sizeof(T) != 0) {
            sk::log::Error("File '{}' size ({}) is not a multiple of {}", uri, totalBytes, sizeof(T));
            return { };
        }
    }

    std::vector<T> result(totalBytes / sizeof(T));
    if (stream->Read(result.data(), totalBytes) != totalBytes) {
        sk::log::Error("Failed to read entire file '{}'", uri);
        return { };
    }

    return result;
}

template <typename Fn>
auto TryResolve(const std::unordered_map<std::string, std::vector<std::string>>& mountPoints,
                std::string_view uri, Fn&& fn) {
    const std::size_t protocolEnd = uri.find("://");
    if (protocolEnd == std::string_view::npos) {
        return fn(std::string(uri));
    }

    const std::string scheme(uri.substr(0, protocolEnd));
    std::string_view relativePath = uri.substr(protocolEnd + 3);
    while (relativePath.starts_with('/')) {
        relativePath.remove_prefix(1);
    }

    if (const auto it = mountPoints.find(scheme); it != mountPoints.end()) {
        std::string fullPath;
        for (const std::string& root : it->second) {
            fullPath.clear();
            fullPath.reserve(root.size() + relativePath.size());
            fullPath.append(root);
            fullPath.append(relativePath);

            if (auto result = fn(fullPath)) {
                return result;
            }
        }
    }

    return decltype(fn(std::declval<const std::string&>())) { };
}
}

namespace sk::filesystem {
Filesystem::Filesystem(std::unique_ptr<IFilesystemBackend> backend) : m_backend(std::move(backend)) { }

void Filesystem::Mount(const std::string_view scheme, const std::string_view physicalPath) {
    assert(!scheme.empty() && "Mount scheme must not be empty");
    assert(scheme.find("://") == std::string_view::npos &&
           physicalPath.find("://") == std::string_view::npos &&
           "Scheme and physical path must not contain '://'");

    std::string normalizedPath { physicalPath };
    if (!normalizedPath.empty()) {
        std::ranges::replace(normalizedPath, '\\', '/');
        while (normalizedPath.size() > 1 && normalizedPath.ends_with('/')) {
            normalizedPath.pop_back();
        }

        if (!normalizedPath.ends_with('/')) {
            normalizedPath.push_back('/');
        }
    }

    m_mountPoints[std::string(scheme)].push_back(std::move(normalizedPath));
}

std::string Filesystem::LoadAsString(const std::string_view uri) const {
    const std::unique_ptr<IFileStream> stream = LoadAsIO(uri);
    if (!stream) return { };

    const std::size_t size = stream->Size();
    if (size == 0) return { };

    std::string result;
    result.resize(size);
    if (stream->Read(result.data(), size) != size) {
        log::Error("Failed to read entire file '{}'", uri);
        return { };
    }

    return result;
}

std::unique_ptr<IFileStream> Filesystem::LoadAsIO(const std::string_view uri) const {
    return TryResolve(m_mountPoints, uri,
                      [&](const std::string& path) { return m_backend->OpenRead(path); });
}

std::vector<std::byte> Filesystem::LoadAsVectorByte(const std::string_view uri) const {
    return LoadAsGenericVector<std::byte>(*this, uri);
}

std::vector<std::uint8_t> Filesystem::LoadAsVector8(const std::string_view uri) const {
    return LoadAsGenericVector<std::uint8_t>(*this, uri);
}

std::vector<std::uint32_t> Filesystem::LoadAsVector32(const std::string_view uri) const {
    return LoadAsGenericVector<std::uint32_t>(*this, uri);
}

std::unique_ptr<IImage> Filesystem::LoadImage(const std::string_view uri,
                                              const ImageFormat format) const {
    return TryResolve(m_mountPoints, uri,
                      [&](const std::string& path) { return m_backend->OpenImage(path, format); });
}
}
