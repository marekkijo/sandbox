#include "environment_map.hpp"

#include <gp/gl/misc.hpp>

#include <stb_image.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <vector>

namespace msc {
namespace {
struct RgbImage {
  int width{};
  int height{};
  std::vector<std::uint8_t> pixels{}; // rows from the top, 3 bytes per pixel
};

RgbImage load_rgb_image(const std::string &path) {
  auto image = RgbImage{};
  auto channels = 0;
  auto *data = stbi_load(path.c_str(), &image.width, &image.height, &channels, 3);
  if (data == nullptr) {
    throw std::runtime_error("Couldn't load " + path + ": " + stbi_failure_reason());
  }
  image.pixels.assign(data, data + static_cast<std::size_t>(image.width) * static_cast<std::size_t>(image.height) * 3);
  stbi_image_free(data);
  return image;
}
} // namespace

std::unique_ptr<gp::gl::TextureObject>
load_cube_map(const std::string &directory, const std::string &extension, const bool bottom_up) {
  constexpr auto faces = std::array{"posx", "negx", "posy", "negy", "posz", "negz"};

  auto texture = std::make_unique<gp::gl::TextureObject>(GL_TEXTURE_CUBE_MAP);
  texture->bind();
  glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

  for (std::size_t face = 0; face < faces.size(); ++face) {
    auto image = load_rgb_image(directory + "/" + faces[face] + extension);
    if (bottom_up) {
      const auto row_size = static_cast<std::size_t>(image.width) * 3;
      for (std::size_t top = 0, bottom = static_cast<std::size_t>(image.height) - 1; top < bottom; ++top, --bottom) {
        std::swap_ranges(image.pixels.begin() + static_cast<std::ptrdiff_t>(top * row_size),
                         image.pixels.begin() + static_cast<std::ptrdiff_t>((top + 1) * row_size),
                         image.pixels.begin() + static_cast<std::ptrdiff_t>(bottom * row_size));
      }
    }

    glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + static_cast<GLenum>(face),
                 0,
                 GL_RGB8,
                 image.width,
                 image.height,
                 0,
                 GL_RGB,
                 GL_UNSIGNED_BYTE,
                 image.pixels.data());
  }

  glGenerateMipmap(GL_TEXTURE_CUBE_MAP);
  texture->set_parameter(GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  texture->set_parameter(GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
  texture->set_parameter(GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  texture->set_parameter(GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  texture->set_parameter(GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
  return texture;
}

std::unique_ptr<gp::gl::TextureObject> make_cube_map(const int size,
                                                     const std::function<glm::vec3(const glm::vec3 &)> &color) {
  // The direction through the texel at (s, t) of each face, -1..1 from the first texel to the last, as the OpenGL
  // specification maps directions to cube map faces.
  using FaceDirection = glm::vec3 (*)(float, float);
  constexpr auto faces = std::array<FaceDirection, 6>{
      [](const float s, const float t) { return glm::vec3{1.0f, -t, -s}; },
      [](const float s, const float t) { return glm::vec3{-1.0f, -t, s}; },
      [](const float s, const float t) { return glm::vec3{s, 1.0f, t}; },
      [](const float s, const float t) { return glm::vec3{s, -1.0f, -t}; },
      [](const float s, const float t) { return glm::vec3{s, -t, 1.0f}; },
      [](const float s, const float t) { return glm::vec3{-s, -t, -1.0f}; },
  };

  auto texture = std::make_unique<gp::gl::TextureObject>(GL_TEXTURE_CUBE_MAP);
  texture->bind();
  glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

  const auto extent = static_cast<std::size_t>(size);
  std::vector<std::uint8_t> pixels(extent * extent * 3);
  for (std::size_t face = 0; face < faces.size(); ++face) {
    auto *pixel = pixels.data();
    for (auto row = 0; row < size; ++row) {
      const auto t = 2.0f * (static_cast<float>(row) + 0.5f) / static_cast<float>(size) - 1.0f;
      for (auto column = 0; column < size; ++column) {
        const auto s = 2.0f * (static_cast<float>(column) + 0.5f) / static_cast<float>(size) - 1.0f;
        const auto rgb = glm::clamp(color(glm::normalize(faces[face](s, t))), 0.0f, 1.0f) * 255.0f + 0.5f;
        *pixel++ = static_cast<std::uint8_t>(rgb.r);
        *pixel++ = static_cast<std::uint8_t>(rgb.g);
        *pixel++ = static_cast<std::uint8_t>(rgb.b);
      }
    }
    glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + static_cast<GLenum>(face),
                 0,
                 GL_RGB8,
                 size,
                 size,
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

namespace {
constexpr auto generated_size = 256;

/** A sky at dusk over a dark plain, with the sun low above the horizon. */
glm::vec3 sunset(const glm::vec3 &direction) {
  const auto sun = glm::normalize(glm::vec3{0.6f, 0.1f, -0.8f});
  const auto height = direction.y;
  auto color = glm::vec3{};
  if (height >= 0.0f) {
    color = glm::mix(glm::vec3{1.0f, 0.55f, 0.25f}, glm::vec3{0.10f, 0.13f, 0.38f}, std::pow(height, 0.45f));
  } else {
    color = glm::mix(glm::vec3{0.35f, 0.18f, 0.12f}, glm::vec3{0.04f, 0.03f, 0.05f}, std::pow(-height, 0.3f));
  }
  const auto towards_sun = std::max(glm::dot(direction, sun), 0.0f);
  color += glm::vec3{1.0f, 0.6f, 0.3f} * (0.6f * std::pow(towards_sun, 12.0f) + 0.5f * std::pow(towards_sun, 300.0f));
  color += glm::vec3{1.0f, 0.95f, 0.8f} * glm::smoothstep(0.9990f, 0.9994f, towards_sun);
  return color;
}

/** A dark photo studio lit by large soft boxes, with a pale floor: glass shows its edges best here. */
glm::vec3 studio(const glm::vec3 &direction) {
  auto color = glm::mix(glm::vec3{0.06f}, glm::vec3{0.16f}, direction.y * 0.5f + 0.5f);
  if (direction.y < -0.25f) {
    color = glm::mix(color, glm::vec3{0.55f, 0.54f, 0.52f}, glm::smoothstep(-0.25f, -0.45f, direction.y));
  }
  // One box above and three around, each a rectangle seen in a range of heights and of angles around the Y axis.
  color += glm::vec3{1.0f} * glm::smoothstep(0.86f, 0.88f, direction.y);

  struct Box {
    float angle; // degrees around the Y axis
    float half_width;
    glm::vec3 light;
  };

  constexpr auto boxes = std::array<Box, 3>{
      {
       {50.0f, 14.0f, {1.0f, 0.95f, 0.85f}},
       {-70.0f, 9.0f, {0.75f, 0.85f, 1.0f}},
       {170.0f, 20.0f, {0.9f, 0.9f, 0.9f}},
       }
  };
  const auto angle = glm::degrees(std::atan2(direction.x, -direction.z));
  for (const auto &box : boxes) {
    const auto off = std::abs(std::remainder(angle - box.angle, 360.0f));
    const auto inside = glm::smoothstep(box.half_width + 1.0f, box.half_width, off) *
                        glm::smoothstep(0.55f, 0.53f, std::abs(direction.y - 0.05f));
    color += box.light * inside;
  }
  return color;
}

/** A room tiled with a checkerboard, a different color on each pair of opposite walls. */
glm::vec3 checkerboard(const glm::vec3 &direction) {
  const auto magnitude = glm::abs(direction);
  auto axis = 0;
  if (magnitude.y > magnitude.x && magnitude.y >= magnitude.z) {
    axis = 1;
  } else if (magnitude.z > magnitude.x && magnitude.z > magnitude.y) {
    axis = 2;
  }
  const auto on_wall = direction / magnitude[axis];
  const auto u = on_wall[(axis + 1) % 3];
  const auto v = on_wall[(axis + 2) % 3];
  constexpr auto tiles = 4.0f; // per half of a wall
  const auto odd = (static_cast<int>(std::floor(u * tiles)) + static_cast<int>(std::floor(v * tiles))) & 1;
  constexpr auto colors = std::array{
      glm::vec3{ 1.0f, 0.62f, 0.25f},
      glm::vec3{0.92f, 0.92f, 0.92f},
      glm::vec3{0.25f, 0.75f, 0.85f},
  };
  return odd != 0 ? colors[static_cast<std::size_t>(axis)] : glm::vec3{0.08f, 0.08f, 0.1f};
}

struct Background {
  std::string name;
  std::string directory;                      // a photographed cube map in data/cubemaps
  glm::vec3 (*generate)(const glm::vec3 &){}; // or a generated one
  std::string extension{".jpg"};
  bool bottom_up{}; // the two maps of the thesis demos, uploaded the way the originals did
};

const std::vector<Background> &backgrounds() {
  static const auto list = std::vector<Background>{
      {"Lake", "data/cubemaps/lake", {}, ".png", true},
      {"Church", "data/cubemaps/church", {}, ".png", true},
      {"Meadow", "data/cubemaps/meadow"},
      {"Beach", "data/cubemaps/beach"},
      {"Snowy field", "data/cubemaps/snow"},
      {"Shanghai at night", "data/cubemaps/shanghai"},
      {"Leadenhall Market", "data/cubemaps/market"},
      {"Sunset", {}, &sunset},
      {"Studio", {}, &studio},
      {"Checkerboard", {}, &checkerboard},
  };
  return list;
}
} // namespace

const std::vector<std::string> &background_names() {
  static const auto names = []() {
    auto list = std::vector<std::string>{};
    for (const auto &background : backgrounds()) {
      list.push_back(background.name);
    }
    return list;
  }();
  return names;
}

EnvironmentMap::EnvironmentMap(const int background)
    : textures_(backgrounds().size())
    , shader_program_{gp::gl::create_shader_program("shaders/common/sky_box")} {
  select(background);
}

void EnvironmentMap::select(const int background) {
  selected_ = std::clamp(background, 0, static_cast<int>(textures_.size()) - 1);
  auto &texture = textures_[static_cast<std::size_t>(selected_)];
  if (!texture) {
    const auto &source = backgrounds()[static_cast<std::size_t>(selected_)];
    texture = source.generate ? make_cube_map(generated_size, source.generate)
                              : load_cube_map(source.directory, source.extension, source.bottom_up);
  }
}

const gp::gl::TextureObject &EnvironmentMap::texture() const { return *textures_[static_cast<std::size_t>(selected_)]; }

void EnvironmentMap::draw(const glm::mat4 &projection, const glm::mat4 &view, const float brightness) const {
  const auto rotation_only = glm::mat4{glm::mat3{view}};

  glDepthMask(GL_FALSE);
  glDisable(GL_CULL_FACE);

  shader_program_->use();
  shader_program_->set_uniform("model_view_proj", projection * rotation_only);
  shader_program_->set_uniform("cube_decal", 0);
  shader_program_->set_uniform("brightness", brightness);
  glActiveTexture(GL_TEXTURE0);
  texture().bind();
  sky_box_.draw();

  glEnable(GL_CULL_FACE);
  glDepthMask(GL_TRUE);
}
} // namespace msc
