#pragma once
#include <cstdint>
#include <string>
#include <cstdint>
#include <string_view>

#include "logforge/log_entry.hpp"

namespace logforge {

enum class OutputFormat { Text, Json, Csv };

/// Appends `value` as a quoted JSON string. Invalid UTF-8 becomes U+FFFD.
void append_json_string(std::string& out, std::string_view value);

/// Appends one newline-terminated record to `out`.
void append_entry(std::string& out, OutputFormat format, const LogEntry& entry,
                  std::string_view source, std::uint64_t line);

/// Header row for formats that need one, otherwise empty.
std::string_view output_header(OutputFormat format) noexcept;

}  // namespace logforge
