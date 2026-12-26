#pragma once
#include <array>
#include <chrono>
#include <ctime>
#include <string>
#include <string_view>

#ifdef PLATFORM_WINDOWS
#include <cstdint>
#endif

namespace sk::os {
struct LocalTime {
    std::tm tm { };
    std::array<char, 6> tzOffset { };
};

[[nodiscard]] LocalTime GetLocalTime(
    std::chrono::system_clock::time_point tp = std::chrono::system_clock::now()) noexcept;

[[nodiscard]] std::string GetAppRoot();

[[nodiscard]] std::string GetCurrentWorkingDirectory();

[[nodiscard]] std::string JoinPath(std::string_view a, std::string_view b);

#ifdef PLATFORM_WINDOWS
[[nodiscard]] std::string GetWindowsError(std::uint32_t errorCode);
#endif
}
