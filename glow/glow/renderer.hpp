#pragma once

#include "particles.hpp"

#include <gp/gl/buffer_object.hpp>
#include <gp/gl/framebuffer.hpp>
#include <gp/gl/gl.hpp>
#include <gp/gl/shader_program.hpp>
#include <gp/gl/texture_object.hpp>
#include <gp/gl/vertex_array_object.hpp>

#include <glm/glm.hpp>

#include <memory>
#include <string>
#include <vector>

namespace glow {
enum class Sprite {
  Gaussian,
  SoftRing,
  Star,
  Bokeh,
  Dot
};

enum class Blending {
  Additive,
  Screen,
  Alpha,
  Multiply,
  Hdr /**< Additive without a limit, then tone mapped */
};

/**
 * @brief How the particles are drawn.
 */
struct Look {
  Sprite sprite{Sprite::Gaussian};
  float sharpness{1.0f};
  Blending blending{Blending::Additive};
  float intensity{1.0f};
  float exposure{1.0f};
  glm::vec3 background{};
  bool trails{};
  float trail_frames{12.0f};
  bool bloom{};
  float bloom_strength{1.0f};
  float bloom_radius{1.5f};
  float bloom_threshold{0.6f};
};

/**
 * @brief Draws the particles as camera-facing sprites, one instance each, into an off-screen image that keeps the
 * trails, adds the bloom and shows the result.
 */
class Renderer {
public:
  Renderer();

  Renderer(const Renderer &) = delete;
  Renderer &operator=(const Renderer &) = delete;

  /**
   * @brief Draws a frame into the window framebuffer. The size is in pixels.
   */
  void draw(const std::vector<Instance> &instances,
            const glm::mat4 &view,
            const glm::mat4 &projection,
            const Look &look,
            const float seconds,
            const int width,
            const int height);

  /**
   * @brief Draws a line of text in the top left corner, over what draw() left. Digits, capitals and a few signs.
   */
  void draw_text(const std::string &text, const int width, const int height, const float scale, const bool dark);

  /**
   * @brief Forgets the trails.
   */
  void clear();

private:
  struct Targets {
    gp::gl::TextureObject scene;
    gp::gl::Framebuffer scene_framebuffer{};
    gp::gl::TextureObject bloom_a;
    gp::gl::Framebuffer bloom_a_framebuffer{};
    gp::gl::TextureObject bloom_b;
    gp::gl::Framebuffer bloom_b_framebuffer{};
  };

  void resize(const int width, const int height);
  void draw_bloom(const Look &look);
  void fullscreen() const;

  std::unique_ptr<gp::gl::ShaderProgram> particle_program_{};
  std::unique_ptr<gp::gl::ShaderProgram> fade_program_{};
  std::unique_ptr<gp::gl::ShaderProgram> bright_program_{};
  std::unique_ptr<gp::gl::ShaderProgram> blur_program_{};
  std::unique_ptr<gp::gl::ShaderProgram> composite_program_{};
  std::unique_ptr<gp::gl::ShaderProgram> text_program_{};

  gp::gl::VertexArrayObject particle_vao_{};
  gp::gl::BufferObject corner_buffer_{GL_ARRAY_BUFFER};
  gp::gl::BufferObject instance_buffer_{GL_ARRAY_BUFFER};
  gp::gl::VertexArrayObject text_vao_{};
  gp::gl::BufferObject text_corner_buffer_{GL_ARRAY_BUFFER};
  gp::gl::BufferObject text_buffer_{GL_ARRAY_BUFFER};
  gp::gl::VertexArrayObject empty_vao_{};

  std::unique_ptr<Targets> targets_{};
  int width_{};
  int height_{};
  bool clear_scene_{true};
  Blending last_blending_{Blending::Additive};
};
} // namespace glow
