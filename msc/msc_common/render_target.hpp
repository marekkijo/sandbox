#pragma once

#include <gp/gl/gl.hpp>

namespace msc {
/**
 * @brief An off-screen framebuffer with a color texture and a depth buffer.
 */
class RenderTarget {
public:
  RenderTarget(const int width, const int height, const GLint filter = GL_LINEAR);
  ~RenderTarget();

  RenderTarget(const RenderTarget &) = delete;
  RenderTarget &operator=(const RenderTarget &) = delete;

  /**
   * @brief Directs rendering into the target and sets the viewport to its size.
   */
  void bind() const;

  /**
   * @brief Binds the color texture to the given texture unit.
   */
  void bind_texture(const GLuint unit) const;

  int width() const;
  int height() const;

  /**
   * @brief Restores the window framebuffer and the viewport saved by the last bind().
   */
  static void unbind();

private:
  int width_{};
  int height_{};
  GLuint framebuffer_{};
  GLuint texture_{};
  GLuint depth_buffer_{};
};
} // namespace msc
