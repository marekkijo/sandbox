#pragma once

#include <gp/gl/texture_object.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace msc {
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
 */
Image load_image(const std::string &path);

/**
 * @brief Loads a PNG or BMP file into a repeating, mipmapped 2D texture. The first row of the file becomes the top
 * of the texture (t = 1), as with the bottom-up BMP files of the original demos.
 */
gp::gl::TextureObject load_texture(const std::string &path);
} // namespace msc
