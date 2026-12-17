#include "logforge/cli.hpp"

#include <utility>

namespace logforge {

std::string_view usage() noexcept {
    return R"(LogForge - log processing and analysis

Usage:
  logforge filter [options] <file|dir>...           print matching lines
  logforge search <text> [options] <file|dir>...    filter by text
  logforge stats  [options] <file|dir>...           counts by level and time range
  logforge errors [options] <file|dir>...           most frequent errors

Options:
  --level L[,L]     exact levels: debug,info,warn,error,fatal
  --min-level L     this level and above
  --since T         YYYY-MM-DD or YYYY-MM-DDTHH:MM:SS
  --until T         inclusive upper bound
  --text S          substring of the line
  -i, --ignore-case ASCII case-insensitive text match
  --format F        text (default), json, csv
  --output FILE     write matches to FILE
  --limit N         stop after N matches
  --top N           number of errors to list (default 10)
  --threads N       worker threads (default: hardware)
  --config FILE     key = value settings
  -h, --help        show this help
  --version         show the version
)";
}

Options parse_args(const std::vector<std::string>& args) {
    Options o;
    if (args.empty()) return o;
    const std::string& command = args[0];
    if (command == "-h" || command == "--help" || command == "help") return o;
    if (command == "--version") {
        o.command = Command::Version;
        return o;
    }

    std::size_t i = 1;
    if (command == "filter") {
        o.command = Command::Filter;
    } else if (command == "stats") {
        o.command = Command::Stats;
    } else if (command == "errors") {
        o.command = Command::Errors;
    } else if (command == "search") {
        o.command = Command::Filter;
        if (args.size() < 2) throw UsageError("search needs a text to look for");
        o.filter.text = args[i++];
    } else {
        throw UsageError("unknown command: " + command);
    }

    std::vector<std::pair<std::string, std::string>> flags;
    std::string config;
    bool options_done = false;
    for (; i < args.size(); ++i) {
        const std::string& arg = args[i];
        if (options_done || arg.size() < 2 || arg[0] != '-') {
            o.inputs.emplace_back(arg);
        } else if (arg == "--") {
            options_done = true;
        } else if (arg == "-h" || arg == "--help") {
            o.command = Command::Help;
            return o;
        } else if (arg == "-i" || arg == "--ignore-case") {
            flags.emplace_back("ignore-case", "true");
        } else {
            if (i + 1 >= args.size()) throw UsageError(arg + " needs a value");
            const std::string& value = args[++i];
            if (arg == "--config") config = value;
            else if (arg == "--output") o.output = value;
            else if (arg.starts_with("--")) flags.emplace_back(arg.substr(2), value);
            else throw UsageError("unknown option: " + arg);
        }
    }
    if (!config.empty()) load_config(config, o);
    for (const auto& [key, value] : flags) apply_option(o, key, value);
    if (o.inputs.empty()) throw UsageError("no input files given");
    return o;
}

}  // namespace logforge
