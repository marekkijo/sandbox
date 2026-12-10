#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace gp::sdl {
/**
 * @brief An RGB image in memory, rows from top to bottom, 3 bytes per pixel.
 */
struct Image {
  int width{};
  int height{};
  std::vector<std::uint8_t> pixels{};

  const std::uint8_t *pixel(const int x, const int y) const;
};

/**
 * @brief Loads a PNG or BMP file.
 * @throw std::runtime_error If the file cannot be loaded.
 */
Image load_image(const std::string &path);
} // namespace gp::sdl
