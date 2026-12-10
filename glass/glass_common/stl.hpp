#pragma once

#include <glm/glm.hpp>

#include <array>
#include <cstddef>
#include <span>
#include <string>
#include <vector>

namespace glass {
using Triangle = std::array<glm::vec3, 3>;

/**
 * @brief Reads the triangles of an STL file, binary or text.
 * @throw std::runtime_error If the data is not an STL file.
 */
std::vector<Triangle> parse_stl(std::span<const std::byte> data);

/**
 * @brief Reads the triangles of an STL file from disk.
 * @throw std::runtime_error If the file cannot be read or is not an STL file.
 */
std::vector<Triangle> load_stl(const std::string &path);
} // namespace glass
