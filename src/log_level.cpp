#include "logforge/log_level.hpp"

#include <array>

namespace logforge {
namespace {

bool iequals(std::string_view a, std::string_view upper) noexcept {
    if (a.size() != upper.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i) {
        const char ch = (a[i] >= 'a' && a[i] <= 'z') ? static_cast<char>(a[i] - 32) : a[i];
        if (ch != upper[i]) return false;
    }
    return true;
}

constexpr std::array<std::string_view, kLevelCount> kNames{"UNKNOWN", "DEBUG", "INFO",
                                                           "WARN",    "ERROR", "FATAL"};
}  // namespace

std::optional<LogLevel> parse_level(std::string_view text) noexcept {
    for (std::size_t i = 1; i < kNames.size(); ++i) {
        if (iequals(text, kNames[i])) return static_cast<LogLevel>(i);
    }
    if (iequals(text, "WARNING")) return LogLevel::Warn;
    return std::nullopt;
}

std::string_view to_string(LogLevel level) noexcept {
    return kNames[static_cast<std::size_t>(level)];
}

}  // namespace logforge
