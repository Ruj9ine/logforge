#include "logforge/timestamp.hpp"

#include <cstdio>

namespace logforge {
namespace {

// Reads exactly `count` digits at `pos`, advancing it.
bool digits(std::string_view s, std::size_t& pos, int count, int& out) noexcept {
    if (pos + static_cast<std::size_t>(count) > s.size()) return false;
    out = 0;
    for (int i = 0; i < count; ++i, ++pos) {
        if (s[pos] < '0' || s[pos] > '9') return false;
        out = out * 10 + (s[pos] - '0');
    }
    return true;
}

bool expect(std::string_view s, std::size_t& pos, char ch) noexcept {
    if (pos >= s.size() || s[pos] != ch) return false;
    ++pos;
    return true;
}

}  // namespace

std::optional<Timestamp> parse_timestamp(std::string_view s, std::size_t* consumed) noexcept {
    using namespace std::chrono;
    std::size_t pos = 0;
    int y = 0, mo = 0, d = 0;
    if (!digits(s, pos, 4, y) || !expect(s, pos, '-') || !digits(s, pos, 2, mo) ||
        !expect(s, pos, '-') || !digits(s, pos, 2, d)) {
        return std::nullopt;
    }
    const year_month_day date{year{y}, month{static_cast<unsigned>(mo)},
                              day{static_cast<unsigned>(d)}};
    if (!date.ok()) return std::nullopt;  // rejects 2026-02-30 and friends
    Timestamp result = time_point_cast<milliseconds>(sys_days{date});

    const bool has_time = pos + 1 < s.size() && (s[pos] == 'T' || s[pos] == ' ') &&
                          s[pos + 1] >= '0' && s[pos + 1] <= '9';
    if (has_time) {
        ++pos;
        int h = 0, mi = 0, sec = 0;
        if (!digits(s, pos, 2, h) || !expect(s, pos, ':') || !digits(s, pos, 2, mi) ||
            !expect(s, pos, ':') || !digits(s, pos, 2, sec) || h > 23 || mi > 59 || sec > 59) {
            return std::nullopt;
        }
        result += hours{h} + minutes{mi} + seconds{sec};
        if (pos + 1 < s.size() && (s[pos] == '.' || s[pos] == ',') && s[pos + 1] >= '0' &&
            s[pos + 1] <= '9') {
            ++pos;
            int scale = 100, ms = 0;
            for (; pos < s.size() && s[pos] >= '0' && s[pos] <= '9'; ++pos, scale /= 10) {
                ms += (s[pos] - '0') * scale;
            }
            result += milliseconds{ms};
        }
        if (pos < s.size() && s[pos] == 'Z') {
            ++pos;
        } else if (pos < s.size() && (s[pos] == '+' || s[pos] == '-')) {
            const int sign = s[pos] == '+' ? 1 : -1;
            std::size_t p = pos + 1;
            int oh = 0, om = 0;
            if (digits(s, p, 2, oh)) {
                if (p < s.size() && s[p] == ':') ++p;
                if (digits(s, p, 2, om) && oh <= 23 && om <= 59) {
                    result -= sign * (hours{oh} + minutes{om});
                    pos = p;
                }
            }
        }
    }
    if (consumed != nullptr) *consumed = pos;
    return result;
}

std::optional<Timestamp> parse_bound(std::string_view text, bool upper) noexcept {
    std::size_t used = 0;
    auto time = parse_timestamp(text, &used);
    if (!time || used != text.size()) return std::nullopt;
    if (upper && text.size() == 10) *time += std::chrono::days{1} - std::chrono::milliseconds{1};
    return time;
}

std::string format_timestamp(Timestamp time) {
    using namespace std::chrono;
    const auto day_point = floor<days>(time);
    const year_month_day date{day_point};
    const hh_mm_ss<milliseconds> clock{time - day_point};
    char buffer[40];
    std::snprintf(buffer, sizeof buffer, "%04d-%02u-%02uT%02d:%02d:%02d.%03dZ",
                  static_cast<int>(date.year()), static_cast<unsigned>(date.month()),
                  static_cast<unsigned>(date.day()), static_cast<int>(clock.hours().count()),
                  static_cast<int>(clock.minutes().count()),
                  static_cast<int>(clock.seconds().count()),
                  static_cast<int>(clock.subseconds().count()));
    return buffer;
}

}  // namespace logforge
