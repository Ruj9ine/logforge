#include "logforge/stats.hpp"

#include <algorithm>

namespace logforge {
namespace {

void widen(Stats& s, Timestamp low, Timestamp high) {
    s.earliest = s.earliest ? std::min(*s.earliest, low) : low;
    s.latest = s.latest ? std::max(*s.latest, high) : high;
}

// Collapses digit runs so "user 17 failed" and "user 42 failed" group together.
std::string error_key(const std::string& message) {
    constexpr std::size_t kMaxKey = 200;
    std::string key;
    for (const char ch : message) {
        if (key.size() >= kMaxKey) break;
        const bool digit = ch >= '0' && ch <= '9';
        if (digit && !key.empty() && key.back() == '#') continue;
        key += digit ? '#' : ch;
    }
    return key;
}

void count_error(Stats& s, const std::string& key, std::uint64_t n) {
    if (const auto it = s.error_counts.find(key); it != s.error_counts.end()) {
        it->second += n;
    } else if (s.error_counts.size() < Stats::kMaxUniqueErrors) {
        s.error_counts.emplace(key, n);
    } else {
        s.uncounted_errors += n;
    }
}

}  // namespace

void Stats::add(const LogEntry& entry) {
    ++total;
    if (!entry.structured) ++unstructured;
    if (entry.malformed) ++malformed;
    ++by_level[static_cast<std::size_t>(entry.level)];
    if (entry.timestamp) widen(*this, *entry.timestamp, *entry.timestamp);
    if (entry.level >= LogLevel::Error) count_error(*this, error_key(entry.message), 1);
}

void Stats::merge(const Stats& other) {
    total += other.total;
    unstructured += other.unstructured;
    malformed += other.malformed;
    for (std::size_t i = 0; i < kLevelCount; ++i) by_level[i] += other.by_level[i];
    if (other.earliest) widen(*this, *other.earliest, *other.latest);
    uncounted_errors += other.uncounted_errors;
    for (const auto& [key, n] : other.error_counts) count_error(*this, key, n);
}

std::vector<std::pair<std::string, std::uint64_t>> Stats::top_errors(std::size_t n) const {
    std::vector<std::pair<std::string, std::uint64_t>> items(error_counts.begin(),
                                                             error_counts.end());
    const auto count = static_cast<std::ptrdiff_t>(std::min(n, items.size()));
    std::partial_sort(items.begin(), items.begin() + count, items.end(),
                      [](const auto& a, const auto& b) {
                          return a.second != b.second ? a.second > b.second : a.first < b.first;
                      });
    items.resize(static_cast<std::size_t>(count));
    return items;
}

}  // namespace logforge
