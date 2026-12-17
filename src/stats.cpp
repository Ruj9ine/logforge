#include "logforge/stats.hpp"

#include <algorithm>

namespace logforge {
namespace {

void widen(Stats& s, Timestamp low, Timestamp high) {
    s.earliest = s.earliest ? std::min(*s.earliest, low) : low;
    s.latest = s.latest ? std::max(*s.latest, high) : high;
}

}  // namespace

void Stats::add(const LogEntry& entry) {
    ++total;
    if (!entry.structured) ++unstructured;
    if (entry.malformed) ++malformed;
    ++by_level[static_cast<std::size_t>(entry.level)];
    if (entry.timestamp) widen(*this, *entry.timestamp, *entry.timestamp);
}

void Stats::merge(const Stats& other) {
    total += other.total;
    unstructured += other.unstructured;
    malformed += other.malformed;
    for (std::size_t i = 0; i < kLevelCount; ++i) by_level[i] += other.by_level[i];
    if (other.earliest) widen(*this, *other.earliest, *other.latest);
}

}  // namespace logforge
