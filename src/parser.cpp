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

// Stores a recognised key from a structured record.
void assign_field(LogEntry& entry, std::string_view key, std::string value) {
    if (key == "timestamp" || key == "time" || key == "ts") {
        std::size_t used = 0;
        const auto time = parse_timestamp(value, &used);
        if (time && used == value.size()) entry.timestamp = time;
        else entry.malformed = true;
    } else if (key == "level" || key == "severity") {
        if (const auto level = parse_level(value)) entry.level = *level;
    } else if (key == "message" || key == "msg") {
        entry.message = std::move(value);
    } else if (key == "component" || key == "logger" || key == "service") {
        entry.component = std::move(value);
    }
}

void skip_space(std::string_view s, std::size_t& pos) noexcept {
    while (pos < s.size() && (s[pos] == ' ' || s[pos] == '\t')) ++pos;
}

void append_utf8(std::string& out, unsigned code) {
    if (code < 0x80) {
        out += static_cast<char>(code);
    } else if (code < 0x800) {
        out += static_cast<char>(0xC0 | (code >> 6));
        out += static_cast<char>(0x80 | (code & 0x3F));
    } else {
        out += static_cast<char>(0xE0 | (code >> 12));
        out += static_cast<char>(0x80 | ((code >> 6) & 0x3F));
        out += static_cast<char>(0x80 | (code & 0x3F));
    }
}

// Reads a quoted string starting at s[pos] == '"'.
bool read_quoted(std::string_view s, std::size_t& pos, std::string& out) {
    out.clear();
    for (++pos; pos < s.size(); ++pos) {
        char ch = s[pos];
        if (ch == '"') {
            ++pos;
            return true;
        }
        if (ch == '\\') {
            if (++pos >= s.size()) return false;
            switch (s[pos]) {
                case 'n': ch = '\n'; break;
                case 't': ch = '\t'; break;
                case 'r': ch = '\r'; break;
                case 'b': ch = '\b'; break;
                case 'f': ch = '\f'; break;
                case 'u': {
                    if (pos + 4 >= s.size()) return false;
                    unsigned code = 0;
                    for (int i = 0; i < 4; ++i) {
                        const char h = s[++pos];
                        if (h >= '0' && h <= '9') code = code * 16 + static_cast<unsigned>(h - '0');
                        else if (h >= 'a' && h <= 'f') code = code * 16 + static_cast<unsigned>(h - 'a' + 10);
                        else if (h >= 'A' && h <= 'F') code = code * 16 + static_cast<unsigned>(h - 'A' + 10);
                        else return false;
                    }
                    // Surrogate halves are not valid on their own.
                    append_utf8(out, (code >= 0xD800 && code <= 0xDFFF) ? 0xFFFDu : code);
                    continue;
                }
                default: ch = s[pos];
            }
        }
        out += ch;
    }
    return false;
}

// Skips a nested object or array without recursion, so deep input cannot overflow the stack.
bool skip_nested(std::string_view s, std::size_t& pos) {
    int depth = 0;
    std::string ignored;
    while (pos < s.size()) {
        const char ch = s[pos];
        if (ch == '"') {
            if (!read_quoted(s, pos, ignored)) return false;
            continue;
        }
        if (ch == '{' || ch == '[') ++depth;
        if (ch == '}' || ch == ']') --depth;
        ++pos;
        if (depth == 0) return true;
    }
    return false;
}

// JSON Lines: one object per line. Only top-level fields are extracted.
bool parse_json(std::string_view s, LogEntry& entry) {
    std::size_t pos = 1;  // past '{'
    std::string key, value;
    while (true) {
        skip_space(s, pos);
        if (pos < s.size() && s[pos] == '}') break;
        if (pos >= s.size() || s[pos] != '"' || !read_quoted(s, pos, key)) return false;
        skip_space(s, pos);
        if (pos >= s.size() || s[pos] != ':') return false;
        ++pos;
        skip_space(s, pos);
        if (pos >= s.size()) return false;
        if (s[pos] == '"') {
            if (!read_quoted(s, pos, value)) return false;
            assign_field(entry, key, value);
        } else if (s[pos] == '{' || s[pos] == '[') {
            if (!skip_nested(s, pos)) return false;
        } else {
            const auto end = s.find_first_of(",}", pos);
            if (end == std::string_view::npos || end == pos) return false;
            pos = end;
        }
        skip_space(s, pos);
        if (pos < s.size() && s[pos] == ',') ++pos;
        else if (pos >= s.size() || s[pos] != '}') return false;
    }
    skip_space(s, ++pos);
    return pos == s.size();
}

// logfmt: `key=value key="quoted value"`.
bool parse_logfmt(std::string_view s, LogEntry& entry) {
    std::size_t pos = 0;
    std::string value;
    while (pos < s.size()) {
        const auto eq = s.find('=', pos);
        if (eq == std::string_view::npos) return false;
        const std::string_view key = s.substr(pos, eq - pos);
        if (key.empty() || key.find(' ') != std::string_view::npos) return false;
        pos = eq + 1;
        if (pos < s.size() && s[pos] == '"') {
            if (!read_quoted(s, pos, value)) return false;
        } else {
            const auto end = s.find(' ', pos);
            value = s.substr(pos, end == std::string_view::npos ? end : end - pos);
            pos += value.size();
        }
        assign_field(entry, key, value);
        skip_space(s, pos);
    }
    return true;
}

bool starts_like_logfmt(std::string_view s) noexcept {
    for (const std::string_view prefix : {"ts=", "time=", "timestamp=", "level=", "severity="}) {
        if (s.starts_with(prefix)) return true;
    }
    return false;
}

}  // namespace

LogEntry parse_line(std::string_view line) {
    LogEntry entry;
    entry.raw = line;
    if (!line.empty() && line.front() == '{') {
        if (parse_json(line, entry)) {
            entry.structured = true;
            return entry;
        }
        entry = LogEntry{};
        entry.raw = line;
        entry.message = line;
        entry.malformed = true;
        return entry;
    }
    if (starts_like_logfmt(line)) {
        if (parse_logfmt(line, entry)) {
            entry.structured = true;
            return entry;
        }
        entry = LogEntry{};
        entry.raw = line;
        entry.malformed = true;
    }
    parse_plain(line, entry);
    return entry;
}

}  // namespace logforge
