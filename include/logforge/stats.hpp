#pragma once
#include <array>
#include <cstdint>
#include <optional>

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

    void add(const LogEntry& entry);
    void merge(const Stats& other);
};

}  // namespace logforge
