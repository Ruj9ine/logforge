#pragma once
#include <atomic>
#include <cstdint>
#include <filesystem>
#include <ostream>
#include <string>
#include <vector>

#include "logforge/filter.hpp"
#include "logforge/formatter.hpp"
#include "logforge/stats.hpp"

namespace logforge {

struct PipelineOptions {
    std::vector<std::filesystem::path> files;
    Filter filter;
    OutputFormat format = OutputFormat::Text;
    std::ostream* out = nullptr;  ///< null: aggregate only
    unsigned threads = 1;
    std::size_t batch_lines = 2048;
    std::uint64_t limit = 0;
    const std::atomic<bool>* stop = nullptr;  ///< set to request a graceful stop
};

struct PipelineResult {
    Stats stats;               ///< over matching entries
    std::uint64_t scanned = 0; ///< non-empty lines examined
    std::uint64_t truncated = 0;
    bool interrupted = false;
    std::vector<std::string> errors;  ///< files that could not be read
};

/// Output order always follows input order. Memory use does not grow with file size.
/// @throws std::runtime_error if output cannot be written.
PipelineResult run_pipeline(const PipelineOptions& options);

}  // namespace logforge
