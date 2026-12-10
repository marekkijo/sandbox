#pragma once

#include <gp/gl/gl.hpp>
#include <gp/gl/handle.hpp>

namespace gp::gl {
/**
 * @brief Represents a sampler object in OpenGL: filtering and wrapping kept apart from the texture, so one texture
 * can be read in different ways and one sampler can serve many textures.
 *
 * Unlike the other objects, a sampler is set up without binding it.
 */
class Sampler {
public:
  Sampler();

  /**
   * @brief Returns the ID of the sampler object.
   */
  GLuint id() const;

  /**
   * @brief Makes the sampler override the parameters of the texture bound to texture unit `unit`.
   */
  void bind(const GLuint unit) const;

  /**
   * @brief Lets the texture bound to texture unit `unit` use its own parameters again.
   */
  static void unbind(const GLuint unit);

  /**
   * @brief Sets the value of a sampler parameter, e.g. GL_TEXTURE_MIN_FILTER or GL_TEXTURE_WRAP_S.
   * @{
   */
  void set_parameter(const GLenum pname, const GLint param) const;
  void set_parameter(const GLenum pname, const GLfloat param) const;
  void set_parameter(const GLenum pname, const GLint *params) const;
  void set_parameter(const GLenum pname, const GLfloat *params) const;
  /**
   * @}
   */

  /**
   * @brief Sets the minifying and magnifying filters and the wrapping in both directions in one call.
   */
  void set_filter_and_wrap(const GLint min_filter, const GLint mag_filter, const GLint wrap) const;

private:
  Handle<deleters::Sampler> id_{};
};
} // namespace gp::gl
