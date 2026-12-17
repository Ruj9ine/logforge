#include "logforge/filter.hpp"

namespace logforge {

bool Filter::matches(const LogEntry& entry) const {
    if (level_mask != 0 && (level_mask & (1U << static_cast<unsigned>(entry.level))) == 0) {
        return false;
    }
    if (min_level && entry.level < *min_level) return false;
    if ((since || until) && !entry.timestamp) return false;
    if (since && *entry.timestamp < *since) return false;
    if (until && *entry.timestamp > *until) return false;
    return true;
}

}  // namespace logforge
