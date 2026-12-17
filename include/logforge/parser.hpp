#pragma once
#include <string_view>

#include "logforge/log_entry.hpp"

namespace logforge {

/// Never fails: unrecognised input becomes an unstructured entry.
LogEntry parse_line(std::string_view line);

}  // namespace logforge
