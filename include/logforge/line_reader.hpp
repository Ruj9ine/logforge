#pragma once
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace logforge {

/// Streams a file in 256 KiB blocks and splits it into lines. Over-long lines are
/// truncated while reading, so memory stays bounded even without any newline.
class LineReader {
public:
    static constexpr std::size_t kMaxLine = 1U << 20;  ///< longer lines are truncated

    /// @throws std::runtime_error if the file cannot be opened.
    explicit LineReader(const std::filesystem::path& path);

    /// Reads the next line without its terminator. Returns false at end of file.
    bool next(std::string& line);

    std::uint64_t truncated_lines() const noexcept { return truncated_; }

private:
    bool fill();

    std::ifstream in_;
    std::vector<char> buffer_ = std::vector<char>(1U << 18);
    std::size_t pos_ = 0;
    std::size_t size_ = 0;
    std::uint64_t truncated_ = 0;
};

}  // namespace logforge
