#pragma once
#include <optional>
#include <string>

#include "logforge/log_level.hpp"
#include "logforge/timestamp.hpp"

namespace logforge {

/// One parsed line. It owns its strings so it can safely outlive the input buffer.
struct LogEntry {
    std::optional<Timestamp> timestamp;
    LogLevel level = LogLevel::Unknown;
    std::string component;
    std::string message;
    std::string raw;
    bool structured = false;  ///< a timestamp or level was recognised in a known position
    bool malformed = false;   ///< looked structured but could not be parsed
};

}  // namespace logforge
