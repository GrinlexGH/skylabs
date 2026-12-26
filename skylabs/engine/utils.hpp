#pragma once
#include <chrono>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <ranges>
#include <variant>

namespace sk::utils {
struct Extent2D {
    std::uint32_t width = 0;
    std::uint32_t height = 0;
};

template <std::integral T>
constexpr auto Range(T stop) {
    return std::views::iota(T { 0 }, stop);
}

class Timer {
public:
    using Clock = std::chrono::high_resolution_clock;
    using TimePoint = std::chrono::time_point<Clock>;

    Timer() : m_start(Clock::now()) { }

    void Reset() { m_start = Clock::now(); }

    auto ElapsedSeconds() const {
        return std::chrono::duration_cast<std::chrono::seconds>(Clock::now() - m_start).count();
    }

    auto ElapsedMilliseconds() const {
        return std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - m_start).count();
    }

    auto ElapsedMicroseconds() const {
        return std::chrono::duration_cast<std::chrono::microseconds>(Clock::now() - m_start).count();
    }

    auto ElapsedNanoseconds() const {
        return std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now() - m_start).count();
    }

private:
    TimePoint m_start;
};

template <class... Ts>
struct Overloaded : Ts... {
    using Ts::operator()...;
};

template <typename... Ts, typename... Fs>
constexpr decltype(auto) operator|(std::variant<Ts...> const& v, Overloaded<Fs...> const& overloaded) {
    return std::visit(overloaded, v);
}

template <typename T>
void HashCombine(std::size_t& seed, const T& val) {
    std::hash<T> hasher;
    seed ^= hasher(val) + 0x9e3779b9 + (seed << 6u) + (seed >> 2u);
}

constexpr std::size_t AlignUp(const std::size_t value, const std::size_t alignment) noexcept {
    return (value + alignment - 1) / alignment * alignment;
}

namespace vulkan {
template <typename Head, typename Ext>
void PrependPNext(Head& head, Ext& ext) {
    ext.pNext = head.pNext;
    head.pNext = &ext;
}
}
}
