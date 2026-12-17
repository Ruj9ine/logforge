#include "logforge/options.hpp"

#include <algorithm>
#include <charconv>
#include <cstdint>
#include <fstream>
#include <string>

namespace logforge {
namespace {

[[noreturn]] void bad(std::string_view key, std::string_view value) {
    throw UsageError("invalid value for " + std::string(key) + ": '" + std::string(value) + "'");
}

std::uint64_t number(std::string_view key, std::string_view value, std::uint64_t max) {
    std::uint64_t result = 0;
    const auto* end = value.data() + value.size();
    const auto [ptr, error] = std::from_chars(value.data(), end, result);
    if (value.empty() || error != std::errc{} || ptr != end || result > max) bad(key, value);
    return result;
}

LogLevel level(std::string_view key, std::string_view value) {
    const auto parsed = parse_level(value);
    if (!parsed) bad(key, value);
    return *parsed;
}

std::string_view trim(std::string_view s) {
    const auto first = s.find_first_not_of(" \t\r");
    if (first == std::string_view::npos) return {};
    return s.substr(first, s.find_last_not_of(" \t\r") - first + 1);
}

}  // namespace

void apply_option(Options& o, std::string_view key, std::string_view value) {
    if (key == "level") {
        o.filter.level_mask = 0;
        std::size_t start = 0;
        while (start <= value.size()) {
            const auto comma = std::min(value.find(',', start), value.size());
            o.filter.level_mask |=
                1U << static_cast<unsigned>(level(key, value.substr(start, comma - start)));
            start = comma + 1;
        }
    } else if (key == "min-level" || key == "min_level") {
        o.filter.min_level = level(key, value);
    } else if (key == "since" || key == "until") {
        const bool upper = key == "until";
        const auto bound = parse_bound(value, upper);
        if (!bound) bad(key, value);
        (upper ? o.filter.until : o.filter.since) = bound;
    } else if (key == "text") {
        o.filter.text = value;
    } else if (key == "ignore-case" || key == "ignore_case") {
        if (value != "true" && value != "false") bad(key, value);
        o.filter.ignore_case = value == "true";
    } else if (key == "format") {
        if (value == "text") o.format = OutputFormat::Text;
        else if (value == "json") o.format = OutputFormat::Json;
        else if (value == "csv") o.format = OutputFormat::Csv;
        else bad(key, value);
    } else if (key == "threads") {
        o.threads = static_cast<unsigned>(number(key, value, 256));
    } else if (key == "top") {
        o.top = static_cast<std::size_t>(number(key, value, 1000000));
    } else if (key == "limit") {
        o.limit = number(key, value, UINT64_MAX);
    } else {
        throw UsageError("unknown option: " + std::string(key));
    }
}

void load_config(const std::filesystem::path& path, Options& options) {
    std::ifstream in(path);
    if (!in) throw UsageError("cannot open config file: " + path.string());
    std::string line;
    while (std::getline(in, line)) {
        const auto text = trim(line);
        if (text.empty() || text.front() == '#') continue;
        const auto eq = text.find('=');
        if (eq == std::string_view::npos) throw UsageError("config line without '=': " + line);
        apply_option(options, trim(text.substr(0, eq)), trim(text.substr(eq + 1)));
    }
}

}  // namespace logforge
