#pragma once
#include <cstdint>
#include <filesystem>
#include <optional>
#include <stdexcept>
#include <string_view>
#include <vector>

#include "logforge/filter.hpp"
#include "logforge/formatter.hpp"

namespace logforge {

enum class Command { Help, Version, Filter, Stats, Errors };

/// A mistake by the user, reported without a stack of internal detail.
struct UsageError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

struct Options {
    Command command = Command::Help;
    Filter filter;
    OutputFormat format = OutputFormat::Text;
    unsigned threads = 0;     ///< 0 means one per hardware thread
    std::size_t top = 10;
    std::uint64_t limit = 0;  ///< 0 means unlimited
    std::optional<std::filesystem::path> output;
    std::vector<std::filesystem::path> inputs;
};

/// Single place where a named setting is validated; shared by config files and flags.
void apply_option(Options& options, std::string_view key, std::string_view value);

/// Reads `key = value` lines; `#` starts a comment line.
void load_config(const std::filesystem::path& path, Options& options);

}  // namespace logforge
