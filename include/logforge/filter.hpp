#pragma once
#include <optional>
#include <string>

#include "logforge/log_entry.hpp"

namespace logforge {

/// All set criteria must match. A default-constructed filter matches everything.
struct Filter {
    unsigned level_mask = 0;  ///< bit per LogLevel; 0 means any
    std::optional<LogLevel> min_level;
    std::optional<Timestamp> since;
    std::optional<Timestamp> until;
    std::string text;          ///< substring of the raw line
    bool ignore_case = false;  ///< ASCII case folding only

    bool matches(const LogEntry& entry) const;
};

}  // namespace logforge
