#pragma once

#include <array>
#include <charconv>
#include <cstdint>
#include <string>

namespace eurosim::report::detail {

// std::to_chars never looks at any locale, so files always use a dot (Windows with a
// Polish locale would otherwise write "0,25").

inline constexpr int kProbabilityDecimals = 6;

/// value with a fixed number of decimals, e.g. "0.250000".
[[nodiscard]] inline std::string formatFixed(double value, int decimals = kProbabilityDecimals) {
    std::array<char, 64> buffer{};
    const auto result = std::to_chars(buffer.data(), buffer.data() + buffer.size(), value,
                                      std::chars_format::fixed, decimals);
    return {buffer.data(), result.ptr};
}

/// Shortest representation that round-trips, e.g. "1880" or "1875.5".
[[nodiscard]] inline std::string formatShortest(double value) {
    std::array<char, 64> buffer{};
    const auto result = std::to_chars(buffer.data(), buffer.data() + buffer.size(), value);
    return {buffer.data(), result.ptr};
}

/// Integer without digit grouping.
[[nodiscard]] inline std::string formatInteger(std::int64_t value) {
    std::array<char, 24> buffer{};
    const auto result = std::to_chars(buffer.data(), buffer.data() + buffer.size(), value);
    return {buffer.data(), result.ptr};
}

}  // namespace eurosim::report::detail
