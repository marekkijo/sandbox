#pragma once

#include <gp/gl/shader_program.hpp>

#include <memory>
#include <string>

namespace msc {
/**
 * @brief Creates a shader program from a vertex and a fragment shader file (with their extensions).
 */
std::unique_ptr<gp::gl::ShaderProgram> create_program(const std::string &vertex_shader_file,
                                                      const std::string &fragment_shader_file);
} // namespace msc
