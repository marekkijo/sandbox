#include "shader_utils.hpp"

#include <gp/gl/shader.hpp>
#include <gp/utils/utils.hpp>

namespace msc {
std::unique_ptr<gp::gl::ShaderProgram> create_program(const std::string &vertex_shader_file,
                                                      const std::string &fragment_shader_file) {
  const auto vertex_shader =
      std::make_unique<gp::gl::Shader>(GL_VERTEX_SHADER, gp::utils::load_txt_file(vertex_shader_file));
  const auto fragment_shader =
      std::make_unique<gp::gl::Shader>(GL_FRAGMENT_SHADER, gp::utils::load_txt_file(fragment_shader_file));

  auto program = std::make_unique<gp::gl::ShaderProgram>();
  program->attach_shader(vertex_shader->id());
  program->attach_shader(fragment_shader->id());
  program->link();
  program->detach_shader(vertex_shader->id());
  program->detach_shader(fragment_shader->id());
  return program;
}
} // namespace msc
