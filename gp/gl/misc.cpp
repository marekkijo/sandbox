#include "misc.hpp"

#include <gp/gl/shader.hpp>
#include <gp/sdl/image.hpp>
#include <gp/utils/utils.hpp>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace gp::gl {
std::unique_ptr<ShaderProgram> create_shader_program(const std::string &program_name) {
  return create_shader_program(program_name + ".vs", program_name + ".fs");
}

std::unique_ptr<ShaderProgram> create_shader_program(const std::string &vertex_shader_file,
                                                     const std::string &fragment_shader_file) {
  return create_shader_program_from_source(gp::utils::load_txt_file(vertex_shader_file),
                                           gp::utils::load_txt_file(fragment_shader_file));
}

std::unique_ptr<ShaderProgram> create_shader_program_from_source(const std::string_view vertex_shader_code,
                                                                 const std::string_view fragment_shader_code) {
  const auto vertex_shader = Shader{GL_VERTEX_SHADER, std::string{vertex_shader_code}};
  const auto fragment_shader = Shader{GL_FRAGMENT_SHADER, std::string{fragment_shader_code}};

  auto shader_program = std::make_unique<ShaderProgram>();
  shader_program->attach_shader(vertex_shader.id());
  shader_program->attach_shader(fragment_shader.id());
  shader_program->link();
  shader_program->detach_shader(vertex_shader.id());
  shader_program->detach_shader(fragment_shader.id());

  return shader_program;
}

TextureObject load_texture(const std::string &path) {
  const auto image = gp::sdl::load_image(path);

  // OpenGL expects the bottom row first.
  const auto row_size = static_cast<std::size_t>(image.width) * 3;
  std::vector<std::uint8_t> flipped(image.pixels.size());
  for (auto row = 0; row < image.height; ++row) {
    std::memcpy(flipped.data() + static_cast<std::size_t>(row) * row_size,
                image.pixels.data() + static_cast<std::size_t>(image.height - 1 - row) * row_size,
                row_size);
  }

  auto texture = TextureObject{GL_TEXTURE_2D};
  texture.bind();
  glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
  texture.set_image(0, GL_RGB8, image.width, image.height, 0, GL_RGB, GL_UNSIGNED_BYTE, flipped.data());
  glGenerateMipmap(GL_TEXTURE_2D);
  texture.set_parameter(GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  texture.set_parameter(GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_NEAREST);
  texture.set_parameter(GL_TEXTURE_WRAP_S, GL_REPEAT);
  texture.set_parameter(GL_TEXTURE_WRAP_T, GL_REPEAT);
  texture.unbind();
  return texture;
}
} // namespace gp::gl
