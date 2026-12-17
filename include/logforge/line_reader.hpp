#pragma once
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>

namespace logforge {

/// Streams a file one line at a time. The stream closes itself (RAII).
class LineReader {
public:
    static constexpr std::size_t kMaxLine = 1U << 20;  ///< longer lines are truncated

    /// @throws std::runtime_error if the file cannot be opened.
    explicit LineReader(const std::filesystem::path& path);

    /// Reads the next line without its terminator. Returns false at end of file.
    bool next(std::string& line);

    std::uint64_t truncated_lines() const noexcept { return truncated_; }

private:
    std::ifstream in_;
    std::uint64_t truncated_ = 0;
};

}  // namespace logforge
