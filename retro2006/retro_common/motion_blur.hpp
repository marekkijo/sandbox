#pragma once

#include <gp/gl/framebuffer.hpp>
#include <gp/gl/gl.hpp>
#include <gp/gl/renderbuffer.hpp>
#include <gp/gl/shader_program.hpp>
#include <gp/gl/texture_object.hpp>
#include <gp/gl/vertex_array_object.hpp>

#include <memory>

namespace retro {
/**
 * @brief Motion blur by blending every frame into the ones before it.
 *
 * The programs did it with the accumulation buffer (glAccum), which OpenGL ES does not have. Here the frame is
 * drawn into a texture and blended into a second one that keeps the history, and that one is shown.
 */
class MotionBlur {
public:
  MotionBlur();

  MotionBlur(const MotionBlur &) = delete;
  MotionBlur &operator=(const MotionBlur &) = delete;

  /**
   * @brief Directs the drawing of a frame into the off-screen texture. The size is in pixels.
   */
  void begin(const int width, const int height);

  /**
   * @brief Blends the frame into the history and shows the result in the window framebuffer.
   * @param weight The share of the new frame in the result, above 0 and up to 1.
   */
  void end(const float weight);

  /**
   * @brief Forgets the history: the picture then builds up again from black, as after glClear(GL_ACCUM_BUFFER_BIT).
   */
  void clear();

private:
  void resize(const int width, const int height);

  std::unique_ptr<gp::gl::ShaderProgram> program_{};
  gp::gl::VertexArrayObject vao_{};
  int width_{};
  int height_{};

  /**
   * @brief The off-screen images, made again whenever the size changes.
   */
  struct Targets {
    gp::gl::TextureObject frame_texture;
    gp::gl::Renderbuffer frame_depth;
    gp::gl::Framebuffer frame_framebuffer{};
    gp::gl::TextureObject history_texture;
    gp::gl::Framebuffer history_framebuffer{};
  };

  std::unique_ptr<Targets> targets_{};
  bool clear_history_{true};
};
} // namespace retro
