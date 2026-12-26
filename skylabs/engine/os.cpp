#include <chrono>
#include <ctime>
#include <filesystem>
#include <memory>
#include <string>
#include <string_view>

#include <fmt/format.h>

#ifdef PLATFORM_WINDOWS
#include <windows.h>
#endif

#include "skylabs/engine/logging.hpp"
#include "skylabs/engine/os.hpp"

namespace {
#ifdef PLATFORM_WINDOWS
std::string WideToUtf8(const std::wstring_view wstr) {
    if (wstr.empty()) return { };

    const int sizeNeeded = WideCharToMultiByte(CP_UTF8, 0, wstr.data(), static_cast<int>(wstr.size()),
                                               nullptr, 0, nullptr, nullptr);

    if (sizeNeeded <= 0) {
        sk::log::Error("Failed to convert UTF-16 to UTF-8. Windows error code: 0x{:08X}",
                       GetLastError());
        return { };
    }

    std::string str(sizeNeeded, '\0');
    WideCharToMultiByte(CP_UTF8, 0, wstr.data(), static_cast<int>(wstr.size()), str.data(), sizeNeeded,
                        nullptr, nullptr);

    return str;
}

struct LocalFreeDeleter {
    void operator()(void* ptr) const noexcept { LocalFree(ptr); }
};
#endif

std::string EnsureTrailingSlash(std::string path) {
    if (!path.empty() && path.back() != '/') {
        path.push_back('/');
    }

    return path;
}
}

namespace sk::os {
LocalTime GetLocalTime(const std::chrono::system_clock::time_point tp) noexcept {
    const std::time_t t = std::chrono::system_clock::to_time_t(tp);
    LocalTime result { };

#ifdef PLATFORM_WINDOWS
    localtime_s(&result.tm, &t);
#else
    localtime_r(&t, &result.tm);
#endif

    char tempBuf[6] { };
    std::strftime(tempBuf, sizeof(tempBuf), "%z", &result.tm);
    std::memcpy(result.tzOffset.data(), tempBuf, 6);

    return result;
}

std::string GetCurrentWorkingDirectory() {
    std::error_code ec;
    const std::filesystem::path p = std::filesystem::current_path(ec);
    if (ec) {
        log::Error("Failed to get current working directory: {}", ec.message());
        return { };
    }

#ifdef PLATFORM_WINDOWS
    return EnsureTrailingSlash(WideToUtf8(p.generic_wstring()));
#else
    return EnsureTrailingSlash(p.generic_string());
#endif
}

std::string JoinPath(std::string_view a, std::string_view b) {
    if (a.empty()) return std::string(b);
    if (b.empty()) return std::string(a);

    while (a.size() > 1 && a.ends_with('/')) a.remove_suffix(1);
    while (b.starts_with('/')) b.remove_prefix(1);

    std::string result;
    result.reserve(a.size() + 1 + b.size());
    result.append(a);
    if (!a.ends_with('/')) result.push_back('/');
    result.append(b);

    return result;
}

#ifdef PLATFORM_WINDOWS
std::string GetAppRoot() {
    static const std::string cachedPath = [] -> std::string {
        std::wstring buffer(MAX_PATH, L'\0');
        while (true) {
            const DWORD size =
                GetModuleFileNameW(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));

            if (size == 0) {
                log::Error("Failed to get executable directory: {}",
                           GetWindowsError(static_cast<std::uint32_t>(GetLastError())));

                return { };
            }

            if (size < buffer.size()) {
                buffer.resize(size);
                break;
            }

            buffer.resize(buffer.size() + MAX_PATH);
        }

        return EnsureTrailingSlash(
            WideToUtf8(std::filesystem::path { buffer }.parent_path().generic_wstring()));
    }();

    return cachedPath;
}

std::string GetWindowsError(const std::uint32_t errorCode) {
    wchar_t* rawText = nullptr;
    const DWORD charCount =
        FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM |
                           FORMAT_MESSAGE_IGNORE_INSERTS | FORMAT_MESSAGE_MAX_WIDTH_MASK,
                       nullptr, static_cast<DWORD>(errorCode), MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
                       reinterpret_cast<LPWSTR>(&rawText), 0, nullptr);

    const std::unique_ptr<wchar_t, LocalFreeDeleter> errorText { rawText };

    if (charCount == 0 || errorText == nullptr) {
        return fmt::format("0x{:08X}", errorCode);
    }

    return WideToUtf8({ errorText.get(), charCount });
}
#else
std::string GetAppRoot() {
    static const std::string cachedPath = [] -> std::string {
        std::error_code ec;
        const std::filesystem::path p = std::filesystem::read_symlink("/proc/self/exe", ec);
        if (ec) {
            log::Error("Failed to get executable directory: {}", ec.message());
            return { };
        }

        return EnsureTrailingSlash(p.parent_path().parent_path().generic_string());
    }();

    return cachedPath;
}
#endif
}
