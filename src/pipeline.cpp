#include "logforge/pipeline.hpp"

#include <functional>
#include <stdexcept>

#include "logforge/line_reader.hpp"
#include "logforge/parser.hpp"

namespace logforge {
namespace {

constexpr std::size_t kBatchBytes = 1U << 20;

struct Batch {
    std::size_t file = 0;
    std::uint64_t first_line = 1;
    std::vector<std::string> lines;
};

struct BatchResult {
    Stats stats;
    std::uint64_t scanned = 0;
    std::string output;
    std::vector<std::size_t> ends;  ///< output size after each match, for --limit
};

BatchResult process(const PipelineOptions& options, const Batch& batch) {
    BatchResult result;
    const std::string source = options.files[batch.file].string();
    std::uint64_t number = batch.first_line;
    for (const auto& line : batch.lines) {
        const auto current = number++;
        if (line.empty()) continue;
        ++result.scanned;
        const LogEntry entry = parse_line(line);
        if (!options.filter.matches(entry)) continue;
        result.stats.add(entry);
        if (options.out != nullptr) {
            append_entry(result.output, options.format, entry, source, current);
            result.ends.push_back(result.output.size());
        }
    }
    return result;
}

bool stop_requested(const PipelineOptions& options) {
    return options.stop != nullptr && options.stop->load();
}

/// Reads every file into batches. Stops early if `emit` returns false.
void read_batches(const PipelineOptions& options, PipelineResult& summary,
                  const std::function<bool(Batch&&)>& emit) {
    for (std::size_t file = 0; file < options.files.size(); ++file) {
        Batch batch{file, 1, {}};
        std::uint64_t next_line = 1;
        std::size_t bytes = 0;
        try {
            LineReader reader(options.files[file]);
            std::string line;
            while (!stop_requested(options) && reader.next(line)) {
                bytes += line.size();
                batch.lines.push_back(line);
                ++next_line;
                if (batch.lines.size() >= options.batch_lines || bytes >= kBatchBytes) {
                    if (!emit(std::move(batch))) return;
                    batch = Batch{file, next_line, {}};
                    bytes = 0;
                }
            }
            summary.truncated += reader.truncated_lines();
        } catch (const std::runtime_error& error) {
            summary.errors.emplace_back(error.what());
        }
        if (!batch.lines.empty() && !emit(std::move(batch))) return;
        if (stop_requested(options)) return;
    }
}

/// Writes one result in order. Returns false once the match limit is reached.
bool collect(const PipelineOptions& options, PipelineResult& summary, BatchResult&& result,
             std::uint64_t& written) {
    summary.scanned += result.scanned;
    summary.stats.merge(result.stats);
    if (options.out == nullptr) return true;
    std::size_t size = result.output.size();
    bool more = true;
    if (options.limit != 0 && written + result.ends.size() >= options.limit) {
        const auto keep = static_cast<std::size_t>(options.limit - written);
        size = keep == 0 ? 0 : result.ends[keep - 1];
        written = options.limit;
        more = false;
    } else {
        written += result.ends.size();
    }
    options.out->write(result.output.data(), static_cast<std::streamsize>(size));
    if (!*options.out) throw std::runtime_error("failed to write output");
    return more;
}

}  // namespace

PipelineResult run_pipeline(const PipelineOptions& options) {
    PipelineResult summary;
    std::uint64_t written = 0;
    if (options.out != nullptr) *options.out << output_header(options.format);
    read_batches(options, summary, [&](Batch&& batch) {
        return collect(options, summary, process(options, batch), written);
    });
    summary.interrupted = stop_requested(options);
    return summary;
}

}  // namespace logforge
