#include "logforge/input.hpp"

#include <algorithm>
#include <stdexcept>

namespace logforge {
namespace fs = std::filesystem;

std::vector<fs::path> expand_inputs(const std::vector<fs::path>& inputs) {
    std::vector<fs::path> files;
    for (const auto& input : inputs) {
        if (fs::is_directory(input)) {
            std::vector<fs::path> found;
            for (const auto& item : fs::recursive_directory_iterator(
                     input, fs::directory_options::skip_permission_denied)) {
                if (item.is_regular_file()) found.push_back(item.path());
            }
            std::sort(found.begin(), found.end());
            files.insert(files.end(), found.begin(), found.end());
        } else if (fs::exists(input)) {
            files.push_back(input);
        } else {
            throw std::runtime_error("no such file or directory: " + input.string());
        }
    }
    return files;
}

}  // namespace logforge
