#include "image.hpp"

#include <SDL3/SDL.h>

#include <cstddef>
#include <cstring>
#include <memory>
#include <stdexcept>
#include <vector>

namespace msc {
const std::uint8_t *Image::pixel(const int x, const int y) const {
  return pixels.data() +
         (static_cast<std::size_t>(y) * static_cast<std::size_t>(width) + static_cast<std::size_t>(x)) * 3;
}

Image load_image(const std::string &path) {
  using SurfacePtr = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>;

  const auto surface = SurfacePtr{SDL_LoadSurface(path.c_str()), &SDL_DestroySurface};
  if (!surface) {
    throw std::runtime_error("Couldn't load " + path + ": " + SDL_GetError());
  }
  const auto rgb = SurfacePtr{SDL_ConvertSurface(surface.get(), SDL_PIXELFORMAT_RGB24), &SDL_DestroySurface};
  if (!rgb) {
    throw std::runtime_error("Couldn't convert " + path + ": " + SDL_GetError());
  }

  Image image{rgb->w, rgb->h, {}};
  const auto row_size = static_cast<std::size_t>(rgb->w) * 3;
  image.pixels.resize(row_size * static_cast<std::size_t>(rgb->h));
  for (auto row = 0; row < rgb->h; ++row) {
    std::memcpy(image.pixels.data() + static_cast<std::size_t>(row) * row_size,
                static_cast<const std::uint8_t *>(rgb->pixels) + static_cast<std::size_t>(row) * rgb->pitch,
                row_size);
  }
  return image;
}

gp::gl::TextureObject load_texture(const std::string &path) {
  auto image = load_image(path);

  // OpenGL expects the bottom row first.
  const auto row_size = static_cast<std::size_t>(image.width) * 3;
  std::vector<std::uint8_t> flipped(image.pixels.size());
  for (auto row = 0; row < image.height; ++row) {
    std::memcpy(flipped.data() + static_cast<std::size_t>(row) * row_size,
                image.pixels.data() + static_cast<std::size_t>(image.height - 1 - row) * row_size,
                row_size);
  }

  gp::gl::TextureObject texture{GL_TEXTURE_2D};
  texture.bind();
  glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
  texture.set_image(0, GL_RGB8, image.width, image.height, 0, GL_RGB, GL_UNSIGNED_BYTE, flipped.data());
  glGenerateMipmap(GL_TEXTURE_2D);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
  texture.unbind();
  return texture;
}
} // namespace msc
