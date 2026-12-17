#include "logforge/line_reader.hpp"

#include <algorithm>
#include <cstring>
#include <stdexcept>

namespace logforge {

LineReader::LineReader(const std::filesystem::path& path) : in_(path, std::ios::binary) {
    if (!in_) throw std::runtime_error("cannot open " + path.string());
}

bool LineReader::fill() {
    in_.read(buffer_.data(), static_cast<std::streamsize>(buffer_.size()));
    if (in_.bad()) throw std::runtime_error("read error");
    pos_ = 0;
    size_ = static_cast<std::size_t>(in_.gcount());
    return size_ != 0;
}

bool LineReader::next(std::string& line) {
    line.clear();
    bool any = false;
    bool cut = false;
    while (pos_ < size_ || fill()) {
        any = true;
        const char* start = buffer_.data() + pos_;
        const auto* newline = static_cast<const char*>(std::memchr(start, '\n', size_ - pos_));
        const std::size_t length = newline ? static_cast<std::size_t>(newline - start)
                                           : size_ - pos_;
        const std::size_t room = kMaxLine + 1 - line.size();  // +1 keeps room for '\r'
        line.append(start, std::min(length, room));
        cut = cut || length > room;
        pos_ += length + (newline ? 1 : 0);
        if (newline) break;
    }
    if (!any) return false;
    if (!cut && !line.empty() && line.back() == '\r') line.pop_back();
    if (cut || line.size() > kMaxLine) {
        line.resize(kMaxLine);
        ++truncated_;
    }
    return true;
}

}  // namespace logforge
