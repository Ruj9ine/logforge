#pragma once
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "logforge/log_entry.hpp"

namespace logforge {

/// Aggregates entries. Partial results can be combined with merge().
struct Stats {
    std::uint64_t total = 0;
    std::uint64_t unstructured = 0;
    std::uint64_t malformed = 0;
    std::array<std::uint64_t, kLevelCount> by_level{};
    std::optional<Timestamp> earliest;
    std::optional<Timestamp> latest;

    /// Bounds memory when every error message is different.
    static constexpr std::size_t kMaxUniqueErrors = 50000;
    std::unordered_map<std::string, std::uint64_t> error_counts;
    std::uint64_t uncounted_errors = 0;

    /// Most frequent ERROR/FATAL messages; ties are ordered by message.
    std::vector<std::pair<std::string, std::uint64_t>> top_errors(std::size_t n) const;

    void add(const LogEntry& entry);
    void merge(const Stats& other);
};

}  // namespace logforge
