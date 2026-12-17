#include "logforge/formatter.hpp"

#include <cstdio>

namespace logforge {
namespace {

// Length of the valid UTF-8 sequence starting at s[i], or 0 if invalid.
std::size_t utf8_length(std::string_view s, std::size_t i) noexcept {
    const auto byte = [&](std::size_t k) { return static_cast<unsigned char>(s[k]); };
    const unsigned char lead = byte(i);
    std::size_t n = 0;
    if (lead >= 0xC2 && lead <= 0xDF) n = 2;
    else if (lead >= 0xE0 && lead <= 0xEF) n = 3;
    else if (lead >= 0xF0 && lead <= 0xF4) n = 4;
    if (n == 0 || i + n > s.size()) return 0;
    for (std::size_t k = 1; k < n; ++k) {
        if ((byte(i + k) & 0xC0) != 0x80) return 0;
    }
    if ((lead == 0xE0 && byte(i + 1) < 0xA0) || (lead == 0xED && byte(i + 1) > 0x9F) ||
        (lead == 0xF0 && byte(i + 1) < 0x90) || (lead == 0xF4 && byte(i + 1) > 0x8F)) {
        return 0;
    }
    return n;
}

void append_csv(std::string& out, std::string_view value) {
    if (value.find_first_of(",\"\r\n") == std::string_view::npos) {
        out += value;
        return;
    }
    out += '"';
    for (const char ch : value) {
        if (ch == '"') out += '"';
        out += ch;
    }
    out += '"';
}

}  // namespace

void append_json_string(std::string& out, std::string_view value) {
    out += '"';
    for (std::size_t i = 0; i < value.size();) {
        const auto ch = static_cast<unsigned char>(value[i]);
        if (ch == '"' || ch == '\\') {
            out += '\\';
            out += static_cast<char>(ch);
        } else if (ch < 0x20) {
            char buffer[8];
            std::snprintf(buffer, sizeof buffer, "\\u%04x", static_cast<unsigned>(ch));
            out += buffer;
        } else if (ch < 0x80) {
            out += static_cast<char>(ch);
        } else if (const auto n = utf8_length(value, i)) {
            out += value.substr(i, n);
            i += n;
            continue;
        } else {
            out += "\xEF\xBF\xBD";
        }
        ++i;
    }
    out += '"';
}

std::string_view output_header(OutputFormat format) noexcept {
    return format == OutputFormat::Csv ? "source,line,timestamp,level,component,message\n" : "";
}

void append_entry(std::string& out, OutputFormat format, const LogEntry& e,
                  std::string_view source, std::uint64_t line) {
    const std::string time = e.timestamp ? format_timestamp(*e.timestamp) : std::string{};
    switch (format) {
        case OutputFormat::Text:
            out += e.raw;
            break;
        case OutputFormat::Json:
            out += "{\"source\":";
            append_json_string(out, source);
            out += ",\"line\":" + std::to_string(line) + ",\"timestamp\":";
            if (time.empty()) out += "null";
            else append_json_string(out, time);
            out += ",\"level\":";
            append_json_string(out, to_string(e.level));
            out += ",\"component\":";
            append_json_string(out, e.component);
            out += ",\"message\":";
            append_json_string(out, e.message);
            out += '}';
            break;
        case OutputFormat::Csv:
            append_csv(out, source);
            out += ',' + std::to_string(line) + ',' + time + ',';
            out += to_string(e.level);
            out += ',';
            append_csv(out, e.component);
            out += ',';
            append_csv(out, e.message);
            break;
    }
    out += '\n';
}

}  // namespace logforge
