#include <algorithm>
#include <atomic>
#include <csignal>
#include <fstream>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

#include "logforge/cli.hpp"
#include "logforge/input.hpp"
#include "logforge/pipeline.hpp"

namespace {

using namespace logforge;

std::atomic<bool> g_stop{false};
static_assert(std::atomic<bool>::is_always_lock_free, "needed inside a signal handler");

// A handler may do very little safely: set a flag and let the pipeline wind down.
// A second Ctrl+C gets the default behaviour and ends the process at once.
extern "C" void request_stop(int signal) {
    g_stop.store(true);
    std::signal(signal, SIG_DFL);
}

void print_stats(std::ostream& out, const PipelineResult& r) {
    const Stats& s = r.stats;
    out << "lines scanned : " << r.scanned << '\n'
        << "matched       : " << s.total << '\n'
        << "unstructured  : " << s.unstructured << '\n'
        << "malformed     : " << s.malformed << '\n'
        << "truncated     : " << r.truncated << '\n';
    for (std::size_t i = 0; i < kLevelCount; ++i) {
        const std::string name{to_string(static_cast<LogLevel>(i))};
        out << name << std::string(14 - name.size(), ' ') << ": " << s.by_level[i] << '\n';
    }
    if (s.earliest) {
        out << "first         : " << format_timestamp(*s.earliest) << '\n'
            << "last          : " << format_timestamp(*s.latest) << '\n';
    }
}

void print_errors(std::ostream& out, const Stats& s, std::size_t top) {
    for (const auto& [message, count] : s.top_errors(top)) out << count << '\t' << message << '\n';
    if (s.uncounted_errors != 0) {
        out << "note: " << s.uncounted_errors << " errors exceeded the unique-message cap\n";
    }
}

int run(const Options& options) {
    PipelineOptions job;
    job.files = expand_inputs(options.inputs);
    job.filter = options.filter;
    job.format = options.format;
    job.limit = options.limit;
    job.threads = options.threads != 0 ? options.threads
                                       : std::max(1U, std::thread::hardware_concurrency());

    job.stop = &g_stop;
    std::signal(SIGINT, request_stop);
    std::signal(SIGTERM, request_stop);

    std::ofstream file;
    if (options.output) {
        for (const auto& input : job.files) {
            std::error_code ignored;
            if (std::filesystem::equivalent(input, *options.output, ignored)) {
                throw UsageError("--output would overwrite an input file");
            }
        }
        file.open(*options.output, std::ios::binary);
        if (!file) throw std::runtime_error("cannot write " + options.output->string());
    }
    std::ostream& out = options.output ? file : std::cout;
    if (options.command == Command::Filter) job.out = &out;

    const PipelineResult result = run_pipeline(job);
    if (options.command == Command::Stats) print_stats(out, result);
    if (options.command == Command::Errors) print_errors(out, result.stats, options.top);
    out.flush();
    if (!out) throw std::runtime_error("failed to write output");

    for (const auto& error : result.errors) std::cerr << "logforge: " << error << '\n';
    if (result.interrupted) {
        std::cerr << "logforge: interrupted, results are partial\n";
        return 130;
    }
    return result.errors.empty() ? 0 : 1;
}

}  // namespace

int main(int argc, char** argv) {
    std::ios::sync_with_stdio(false);
    try {
        const auto options = parse_args(std::vector<std::string>(argv + 1, argv + argc));
        if (options.command == Command::Help) {
            std::cout << usage();
            return 0;
        }
        if (options.command == Command::Version) {
            std::cout << "logforge " << LOGFORGE_VERSION << '\n';
            return 0;
        }
        return run(options);
    } catch (const UsageError& error) {
        std::cerr << "logforge: " << error.what() << "\nTry 'logforge --help'.\n";
        return 2;
    } catch (const std::exception& error) {
        std::cerr << "logforge: " << error.what() << '\n';
        return 1;
    }
}
