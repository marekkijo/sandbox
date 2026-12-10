#include "environment_map.hpp"

#include <gp/gl/misc.hpp>

#include <SDL3/SDL.h>

#include <array>
#include <cstddef>
#include <cstring>
#include <stdexcept>
#include <vector>

namespace msc {
namespace {
using SurfacePtr = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>;

SurfacePtr load_rgb_surface(const std::string &path) {
  auto surface = SurfacePtr{SDL_LoadSurface(path.c_str()), &SDL_DestroySurface};
  if (!surface) {
    throw std::runtime_error("Couldn't load " + path + ": " + SDL_GetError());
  }
  auto rgb = SurfacePtr{SDL_ConvertSurface(surface.get(), SDL_PIXELFORMAT_RGB24), &SDL_DestroySurface};
  if (!rgb) {
    throw std::runtime_error("Couldn't convert " + path + ": " + SDL_GetError());
  }
  return rgb;
}
} // namespace

std::unique_ptr<gp::gl::TextureObject> load_cube_map(const std::string &directory) {
  constexpr auto faces = std::array{"posx", "negx", "posy", "negy", "posz", "negz"};

  auto texture = std::make_unique<gp::gl::TextureObject>(GL_TEXTURE_CUBE_MAP);
  texture->bind();
  glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

  for (std::size_t face = 0; face < faces.size(); ++face) {
    const auto surface = load_rgb_surface(directory + "/" + faces[face] + ".png");
    const auto row_size = static_cast<std::size_t>(surface->w) * 3;

    std::vector<std::uint8_t> pixels(row_size * static_cast<std::size_t>(surface->h));
    for (auto row = 0; row < surface->h; ++row) {
      const auto *src =
          static_cast<const std::uint8_t *>(surface->pixels) + static_cast<std::size_t>(row) * surface->pitch;
      std::memcpy(pixels.data() + static_cast<std::size_t>(surface->h - 1 - row) * row_size, src, row_size);
    }

    glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + static_cast<GLenum>(face),
                 0,
                 GL_RGB8,
                 surface->w,
                 surface->h,
                 0,
                 GL_RGB,
                 GL_UNSIGNED_BYTE,
                 pixels.data());
  }

  glGenerateMipmap(GL_TEXTURE_CUBE_MAP);
  texture->set_parameter(GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  texture->set_parameter(GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
  texture->set_parameter(GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  texture->set_parameter(GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  texture->set_parameter(GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
  return texture;
}

EnvironmentMap::EnvironmentMap(const std::string &directory)
    : texture_{load_cube_map(directory)}
    , shader_program_{gp::gl::create_shader_program("shaders/common/sky_box")} {}

const gp::gl::TextureObject &EnvironmentMap::texture() const { return *texture_; }

void EnvironmentMap::draw(const glm::mat4 &projection, const glm::mat4 &view, const float brightness) const {
  const auto rotation_only = glm::mat4{glm::mat3{view}};

  glDepthMask(GL_FALSE);
  glDisable(GL_CULL_FACE);

  shader_program_->use();
  shader_program_->set_uniform("model_view_proj", projection * rotation_only);
  shader_program_->set_uniform("cube_decal", 0);
  shader_program_->set_uniform("brightness", brightness);
  glActiveTexture(GL_TEXTURE0);
  texture_->bind();
  sky_box_.draw();

  glEnable(GL_CULL_FACE);
  glDepthMask(GL_TRUE);
}
} // namespace msc
