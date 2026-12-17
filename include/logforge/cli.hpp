#pragma once
#include <string>
#include <string_view>
#include <vector>

#include "logforge/options.hpp"

namespace logforge {

/// Precedence: defaults, then --config, then explicit flags.
/// @throws UsageError on invalid input.
Options parse_args(const std::vector<std::string>& args);

std::string_view usage() noexcept;

}  // namespace logforge
