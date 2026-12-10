#pragma once

#include <gp/gl/gl.hpp>
#include <gp/gl/handle.hpp>

#include <glm/glm.hpp>

#include <cstddef>
#include <functional>
#include <string>
#include <string_view>
#include <unordered_map>

namespace gp::gl {
/**
 * @brief Represents a shader program in OpenGL.
 *
 * The ShaderProgram class provides functionality to create, manage, and use shader programs in OpenGL.
 * It allows attaching shaders, linking the program, setting uniform values, and using the program for rendering.
 */
class ShaderProgram {
public:
  /**
   * @brief Default constructor.
   */
  ShaderProgram();

  ~ShaderProgram() = default;

  ShaderProgram(const ShaderProgram &) = delete;
  ShaderProgram &operator=(const ShaderProgram &) = delete;
  ShaderProgram(ShaderProgram &&other) noexcept = default;
  ShaderProgram &operator=(ShaderProgram &&other) noexcept = default;

  /**
   * @brief Get the ID of the shader program.
   * @return The ID of the shader program.
   */
  GLuint id() const;

  /**
   * @brief Use the shader program for rendering.
   */
  void use() const;

  /**
   * @brief Attach a shader to the shader program.
   * @param shader The ID of the shader to attach.
   */
  void attach_shader(const GLuint shader) const;

  /**
   * @brief Detach a shader from the shader program.
   * @param shader The ID of the shader to detach.
   */
  void detach_shader(const GLuint shader) const;

  /**
   * @brief Link the shader program. The cached uniform locations are forgotten, as linking can change them.
   */
  void link() const;

  /**
   * @brief Returns the location of a uniform of the linked program, looked up once and cached.
   * @param name The name of the uniform variable.
   * @throw std::runtime_error If the program has no active uniform of that name, also when the compiler removed an
   * unused one.
   */
  GLint uniform_location(const std::string_view name) const;

  /**
   * @brief Set a uniform value of the program, which must be in use. The name is looked up in the cache without
   * building a std::string.
   * @param name The name of the uniform variable.
   * @param value The value to set.
   * @throw std::runtime_error See uniform_location().
   * @{
   */
  void set_uniform(const std::string_view name, const GLint value) const;
  void set_uniform(const std::string_view name, const GLfloat value) const;
  void set_uniform(const std::string_view name, const glm::vec2 &value) const;
  void set_uniform(const std::string_view name, const glm::vec3 &value) const;
  void set_uniform(const std::string_view name, const glm::vec4 &value) const;
  void set_uniform(const std::string_view name, const glm::mat3 &value) const;
  void set_uniform(const std::string_view name, const glm::mat4 &value) const;
  /**
   * @}
   */

private:
  /**
   * @brief Check the link status of the shader program.
   */
  void check_link_status() const;

  /**
   * @brief Hashes std::string and std::string_view alike, so the cache can be searched with either.
   */
  struct NameHash {
    using is_transparent = void;

    std::size_t operator()(const std::string_view name) const noexcept { return std::hash<std::string_view>{}(name); }
  };

  Handle<deleters::Program> id_{};
  mutable std::unordered_map<std::string, GLint, NameHash, std::equal_to<>> uniform_locations_{};
};
} // namespace gp::gl
