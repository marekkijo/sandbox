#pragma once

#include <gp/gl/buffer_object.hpp>
#include <gp/gl/shader_program.hpp>
#include <gp/gl/vertex_array_object.hpp>

#include <glm/glm.hpp>

#include <memory>
#include <vector>

namespace tsp {
/**
 * @brief A line between two points, with a colour at each end.
 */
struct Segment {
  glm::vec3 a;
  glm::vec4 color_a;
  glm::vec3 b;
  glm::vec4 color_b;
};

/**
 * @brief A round (or square) point of a size in pixels.
 */
struct Dot {
  glm::vec3 position;
  float size;
  glm::vec4 color;
};

/**
 * @brief How the segments and the dots are drawn.
 */
struct Stroke {
  glm::mat4 matrix{1.0f};
  glm::vec2 viewport{1.0f};
  float width{1.0f};     /**< Of the lines, in pixels */
  bool glow{};           /**< A soft gaussian falloff instead of a sharp edge */
  float dot_scale{1.0f}; /**< Of the sizes of the dots */
  float alpha{1.0f};     /**< Multiplies the alpha of every colour */
  bool opaque{};         /**< The alpha of every colour is 1 (for the trails) */
  /**
   * @brief On the sphere the parts on the far side get this alpha; a point is on the far side when it faces away from
   * the eye.
   */
  bool sphere{};
  glm::vec3 eye{};
  float far_alpha{1.0f};
};

/**
 * @brief Draws lines of any width as quads, which WebGL does not do with its lines, and dots as squares. Both write
 * premultiplied colours, so any blending of premultiplied colours works with them.
 */
class Painter {
public:
  void setup();
  void teardown();

  void segments(const std::vector<Segment> &segments, const Stroke &stroke);
  void dots(const std::vector<Dot> &dots, const Stroke &stroke, const bool square = false);

private:
  std::unique_ptr<gp::gl::ShaderProgram> segment_program_{};
  std::unique_ptr<gp::gl::ShaderProgram> dot_program_{};
  std::unique_ptr<gp::gl::BufferObject> corners_{};
  std::unique_ptr<gp::gl::VertexArrayObject> segment_vao_{};
  std::unique_ptr<gp::gl::BufferObject> segment_buffer_{};
  std::unique_ptr<gp::gl::VertexArrayObject> dot_vao_{};
  std::unique_ptr<gp::gl::BufferObject> dot_buffer_{};
};

/**
 * @brief Segments along a path of points: the closed loop, or a strip, or the pairs of GL_LINES.
 */
std::vector<Segment> segment_loop(const std::vector<glm::vec3> &points, const glm::vec4 &color);
std::vector<Segment> segment_strip(const std::vector<glm::vec3> &points, const glm::vec4 &color);
std::vector<Segment> segment_pairs(const std::vector<glm::vec3> &points, const glm::vec4 &color);
} // namespace tsp
