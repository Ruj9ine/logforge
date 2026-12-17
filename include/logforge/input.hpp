#pragma once
#include <filesystem>
#include <vector>

namespace logforge {

/// Expands directories recursively (sorted). Files are kept in the order given.
/// @throws std::runtime_error if a path does not exist.
std::vector<std::filesystem::path> expand_inputs(const std::vector<std::filesystem::path>& inputs);

}  // namespace logforge
