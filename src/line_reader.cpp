#include "logforge/line_reader.hpp"

#include <stdexcept>

namespace logforge {

LineReader::LineReader(const std::filesystem::path& path) : in_(path, std::ios::binary) {
    if (!in_) throw std::runtime_error("cannot open " + path.string());
}

bool LineReader::next(std::string& line) {
    if (!std::getline(in_, line)) {
        if (in_.bad()) throw std::runtime_error("read error");
        return false;
    }
    if (!line.empty() && line.back() == '\r') line.pop_back();
    if (line.size() > kMaxLine) {
        line.resize(kMaxLine);
        ++truncated_;
    }
    return true;
}

}  // namespace logforge
