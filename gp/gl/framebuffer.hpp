#pragma once

#include <gp/gl/gl.hpp>
#include <gp/gl/handle.hpp>

namespace gp::gl {
class Renderbuffer;
class TextureObject;

/**
 * @brief Represents a framebuffer object in OpenGL: a set of textures and renderbuffers to draw into instead of the
 * window.
 *
 * As with the other objects, the attach and status calls work on the framebuffer bound to `target`, so bind it first.
 */
class Framebuffer {
public:
  Framebuffer();

  /**
   * @brief Returns the ID of the framebuffer object.
   */
  GLuint id() const;

  /**
   * @brief Binds the framebuffer.
   * @param target GL_FRAMEBUFFER (drawing and reading), GL_DRAW_FRAMEBUFFER or GL_READ_FRAMEBUFFER.
   */
  void bind(const GLenum target = GL_FRAMEBUFFER) const;

  /**
   * @brief Binds the window framebuffer (0) to `target`.
   */
  static void unbind(const GLenum target = GL_FRAMEBUFFER);

  /**
   * @brief Attaches a level of a 2D texture.
   * @param attachment E.g. GL_COLOR_ATTACHMENT0 or GL_DEPTH_ATTACHMENT.
   * @param texture A texture whose target is GL_TEXTURE_2D.
   * @param level The mipmap level to draw into.
   */
  void attach(const GLenum attachment,
              const TextureObject &texture,
              const GLint level = 0,
              const GLenum target = GL_FRAMEBUFFER) const;

  /**
   * @brief Attaches a renderbuffer.
   * @param attachment E.g. GL_COLOR_ATTACHMENT0 or GL_DEPTH_ATTACHMENT.
   */
  void attach(const GLenum attachment, const Renderbuffer &renderbuffer, const GLenum target = GL_FRAMEBUFFER) const;

  /**
   * @brief Removes whatever is attached at `attachment`.
   */
  void detach(const GLenum attachment, const GLenum target = GL_FRAMEBUFFER) const;

  /**
   * @brief Returns glCheckFramebufferStatus for the framebuffer bound to `target`.
   */
  GLenum status(const GLenum target = GL_FRAMEBUFFER) const;

  /**
   * @brief Tells whether the framebuffer bound to `target` can be drawn into.
   */
  bool is_complete(const GLenum target = GL_FRAMEBUFFER) const;

private:
  Handle<deleters::Framebuffer> id_{};
};
} // namespace gp::gl
