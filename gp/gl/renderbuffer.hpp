#pragma once

#include <gp/gl/gl.hpp>
#include <gp/gl/handle.hpp>

namespace gp::gl {
/**
 * @brief Represents a renderbuffer object in OpenGL: an image that a Framebuffer draws into and that is never sampled,
 * such as a depth buffer.
 */
class Renderbuffer {
public:
  Renderbuffer();

  /**
   * @brief Creates the renderbuffer and allocates its storage, see set_storage().
   */
  Renderbuffer(const GLenum internal_format, const GLsizei width, const GLsizei height);

  /**
   * @brief Returns the ID of the renderbuffer object.
   */
  GLuint id() const;

  void bind() const;
  static void unbind();

  /**
   * @brief Allocates the storage of the renderbuffer, which must be bound.
   * @param internal_format The format of the image, e.g. GL_DEPTH_COMPONENT24 or GL_RGBA8.
   * @param width The width in pixels.
   * @param height The height in pixels.
   */
  void set_storage(const GLenum internal_format, const GLsizei width, const GLsizei height) const;

  /**
   * @brief Allocates multisampled storage of the renderbuffer, which must be bound.
   * @param samples The number of samples per pixel.
   */
  void set_storage_multisample(const GLsizei samples,
                               const GLenum internal_format,
                               const GLsizei width,
                               const GLsizei height) const;

private:
  Handle<deleters::Renderbuffer> id_{};
};
} // namespace gp::gl
