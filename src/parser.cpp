#include "logforge/parser.hpp"

namespace logforge {
namespace {

std::string_view trim_left(std::string_view s) noexcept {
    while (!s.empty() && (s.front() == ' ' || s.front() == '\t')) s.remove_prefix(1);
    return s;
}

bool looks_like_date(std::string_view s) noexcept {
    const auto digit = [](char c) { return c >= '0' && c <= '9'; };
    return s.size() >= 10 && digit(s[0]) && digit(s[1]) && digit(s[2]) && digit(s[3]) &&
           s[4] == '-' && digit(s[5]) && digit(s[6]) && s[7] == '-';
}

// Accepts `LEVEL`, `LEVEL:` or `[LEVEL]` at the start of `rest`.
bool take_level(std::string_view& rest, LogLevel& level) noexcept {
    const bool bracket = !rest.empty() && rest.front() == '[';
    std::string_view body = rest.substr(bracket ? 1 : 0);
    const auto end = body.find_first_of(bracket ? "]" : " \t:");
    if (bracket && end == std::string_view::npos) return false;
    const auto parsed = parse_level(body.substr(0, end));
    if (!parsed) return false;
    level = *parsed;
    body.remove_prefix(end == std::string_view::npos ? body.size() : end + 1);
    if (!body.empty() && body.front() == ':') body.remove_prefix(1);
    rest = trim_left(body);
    return true;
}

// Free text: only an upper-case level word counts, to limit false positives.
LogLevel find_level_word(std::string_view s) noexcept {
    std::size_t start = 0;
    for (std::size_t i = 0; i <= s.size(); ++i) {
        const bool upper = i < s.size() && s[i] >= 'A' && s[i] <= 'Z';
        if (upper) continue;
        if (i > start) {
            if (const auto level = parse_level(s.substr(start, i - start))) return *level;
        }
        start = i + 1;
    }
    return LogLevel::Unknown;
}

void parse_plain(std::string_view line, LogEntry& entry) {
    std::string_view rest = line;
    const bool bracket = !rest.empty() && rest.front() == '[';
    const std::string_view candidate = rest.substr(bracket ? 1 : 0);
    if (looks_like_date(candidate)) {
        std::size_t used = 0;
        const auto time = parse_timestamp(candidate, &used);
        if (time && (!bracket || (used < candidate.size() && candidate[used] == ']'))) {
            entry.timestamp = time;
            rest = trim_left(candidate.substr(used + (bracket ? 1 : 0)));
        } else {
            entry.malformed = true;
        }
    }
    const bool has_level = take_level(rest, entry.level);
    entry.structured = entry.timestamp.has_value() || has_level;
    if (entry.structured && !rest.empty() && rest.front() == '[') {
        const auto end = rest.find(']');
        if (end != std::string_view::npos) {
            entry.component = rest.substr(1, end - 1);
            rest = trim_left(rest.substr(end + 1));
        }
    }
    if (!has_level) entry.level = find_level_word(rest);
    entry.message = rest;
}

}  // namespace

LogEntry parse_line(std::string_view line) {
    LogEntry entry;
    entry.raw = line;
    parse_plain(line, entry);
    return entry;
}

}  // namespace logforge
