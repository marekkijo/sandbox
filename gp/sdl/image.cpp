#include "image.hpp"

#include <SDL3/SDL.h>

#include <cstddef>
#include <cstring>
#include <memory>
#include <stdexcept>

namespace gp::sdl {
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
} // namespace gp::sdl
