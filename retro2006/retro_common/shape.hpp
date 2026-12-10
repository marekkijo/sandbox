#pragma once

#include <gp/gl/buffer_object.hpp>
#include <gp/gl/gl.hpp>
#include <gp/gl/vertex_array_object.hpp>

#include <glm/glm.hpp>

#include <span>
#include <vector>

namespace retro {
struct Vertex {
  glm::vec3 position{};
  glm::vec3 normal{0.0f, 0.0f, 1.0f};
};

using Vertices = std::vector<Vertex>;

/**
 * @brief One copy of a shape drawn with Painter::draw_instances().
 */
struct Instance {
  glm::mat4 transform{1.0f};
  glm::vec4 color{1.0f};
};

/**
 * @brief Vertices on the GPU: a list of triangles, lines or points, depending on how it is drawn.
 *
 * It is drawn through a Painter, which knows the shader.
 */
class Shape {
public:
  Shape();
  explicit Shape(const Vertices &vertices);

  /**
   * @brief Replaces the vertices.
   */
  void set(const Vertices &vertices);

  /**
   * @brief Replaces the copies drawn by Painter::draw_instances().
   */
  void set_instances(const std::span<const Instance> instances);

  GLsizei size() const;
  GLsizei instance_count() const;

  void draw(const GLenum mode) const;
  void draw_instances(const GLenum mode) const;

  /**
   * @brief Draws the edges of a list of triangles as lines; this is what glPolygonMode(GL_LINE) did.
   */
  void draw_edges();
  void draw_edges_of_instances();

private:
  void prepare_edges();

  gp::gl::VertexArrayObject vao_{};
  gp::gl::BufferObject vertex_buffer_{GL_ARRAY_BUFFER};
  gp::gl::BufferObject instance_buffer_{GL_ARRAY_BUFFER};
  gp::gl::BufferObject edge_buffer_{GL_ELEMENT_ARRAY_BUFFER};
  GLsizei size_{};
  GLsizei instance_count_{};
  GLsizei edge_size_{};
  bool edges_ready_{};
};
} // namespace retro
