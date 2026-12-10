#include "shader_program.hpp"

#include <glm/gtc/type_ptr.hpp>

#include <stdexcept>
#include <utility>

namespace gp::gl {
ShaderProgram::ShaderProgram() { id_.reset(check_created(glCreateProgram(), "shader program")); }

GLuint ShaderProgram::id() const { return id_.get(); }

void ShaderProgram::use() const { glUseProgram(id()); }

void ShaderProgram::attach_shader(const GLuint shader) const { glAttachShader(id(), shader); }

void ShaderProgram::detach_shader(const GLuint shader) const { glDetachShader(id(), shader); }

void ShaderProgram::link() const {
  uniform_locations_.clear();
  glLinkProgram(id());
  check_link_status();
}

GLint ShaderProgram::uniform_location(const std::string_view name) const {
  if (const auto it = uniform_locations_.find(name); it != uniform_locations_.end()) {
    return it->second;
  }
  auto key = std::string{name};
  const auto location = glGetUniformLocation(id(), key.c_str());
  if (location == -1) {
    throw std::runtime_error("Uniform " + key + " not found");
  }
  uniform_locations_.emplace(std::move(key), location);
  return location;
}

void ShaderProgram::set_uniform(const std::string_view name, const GLint value) const {
  glUniform1i(uniform_location(name), value);
}

void ShaderProgram::set_uniform(const std::string_view name, const GLfloat value) const {
  glUniform1f(uniform_location(name), value);
}

void ShaderProgram::set_uniform(const std::string_view name, const glm::vec2 &value) const {
  glUniform2fv(uniform_location(name), 1, glm::value_ptr(value));
}

void ShaderProgram::set_uniform(const std::string_view name, const glm::vec3 &value) const {
  glUniform3fv(uniform_location(name), 1, glm::value_ptr(value));
}

void ShaderProgram::set_uniform(const std::string_view name, const glm::vec4 &value) const {
  glUniform4fv(uniform_location(name), 1, glm::value_ptr(value));
}

void ShaderProgram::set_uniform(const std::string_view name, const glm::mat3 &value) const {
  glUniformMatrix3fv(uniform_location(name), 1, GL_FALSE, glm::value_ptr(value));
}

void ShaderProgram::set_uniform(const std::string_view name, const glm::mat4 &value) const {
  glUniformMatrix4fv(uniform_location(name), 1, GL_FALSE, glm::value_ptr(value));
}

void ShaderProgram::check_link_status() const {
  auto success = GL_FALSE;
  glGetProgramiv(id(), GL_LINK_STATUS, &success);
  if (!success) {
    auto info_log_length = 0;
    glGetProgramiv(id(), GL_INFO_LOG_LENGTH, &info_log_length);
    auto error_message = std::string(info_log_length + 1, '\0');
    glGetProgramInfoLog(id(), info_log_length, nullptr, error_message.data());
    throw std::runtime_error("Program error: " + error_message);
  }
}
} // namespace gp::gl
