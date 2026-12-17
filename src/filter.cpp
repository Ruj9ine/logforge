#include "logforge/filter.hpp"

#include <algorithm>

namespace logforge {
namespace {

char lower(char c) noexcept { return (c >= 'A' && c <= 'Z') ? static_cast<char>(c + 32) : c; }

}  // namespace

bool Filter::matches(const LogEntry& entry) const {
    if (level_mask != 0 && (level_mask & (1U << static_cast<unsigned>(entry.level))) == 0) {
        return false;
    }
    if (min_level && entry.level < *min_level) return false;
    if ((since || until) && !entry.timestamp) return false;
    if (since && *entry.timestamp < *since) return false;
    if (until && *entry.timestamp > *until) return false;
    if (text.empty()) return true;
    if (!ignore_case) return entry.raw.find(text) != std::string::npos;
    return std::search(entry.raw.begin(), entry.raw.end(), text.begin(), text.end(),
                       [](char a, char b) { return lower(a) == lower(b); }) != entry.raw.end();
}

}  // namespace logforge
