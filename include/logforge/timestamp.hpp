#pragma once
#include <chrono>
#include <optional>
#include <string>
#include <string_view>

namespace logforge {

/// UTC instant with millisecond precision.
using Timestamp = std::chrono::sys_time<std::chrono::milliseconds>;

/// Parses `YYYY-MM-DD[( |T)HH:MM:SS[(.|,)fff][Z|+HH:MM]]` at the start of `text`.
/// Times without a zone are treated as UTC. On success `consumed` receives the length used.
std::optional<Timestamp> parse_timestamp(std::string_view text,
                                         std::size_t* consumed = nullptr) noexcept;

/// Parses a whole filter bound. A date-only upper bound covers the entire day.
std::optional<Timestamp> parse_bound(std::string_view text, bool upper) noexcept;

/// Formats as `YYYY-MM-DDTHH:MM:SS.mmmZ`.
std::string format_timestamp(Timestamp time);

}  // namespace logforge
