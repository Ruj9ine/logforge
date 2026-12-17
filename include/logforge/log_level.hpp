#pragma once
#include <optional>
#include <string_view>

namespace logforge {

enum class LogLevel { Unknown = 0, Debug, Info, Warn, Error, Fatal };

inline constexpr std::size_t kLevelCount = 6;

/// Case-insensitive; accepts WARNING as an alias for WARN.
std::optional<LogLevel> parse_level(std::string_view text) noexcept;

std::string_view to_string(LogLevel level) noexcept;

}  // namespace logforge
