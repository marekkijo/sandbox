#pragma once

#include <gp/gl/buffer_object.hpp>
#include <gp/gl/gl.hpp>
#include <gp/gl/vertex_array_object.hpp>

#include <glm/glm.hpp>

#include <vector>

namespace tictactoe3d {
struct Vertex {
  glm::vec3 position;
  glm::vec3 normal;
};

/**
 * @brief Triangles with normals, in a vertex array of their own.
 */
class Mesh {
public:
  Mesh(const std::vector<Vertex> &vertices, const std::vector<GLuint> &indices);

  void draw() const;

private:
  gp::gl::VertexArrayObject vao_{};
  gp::gl::BufferObject vertices_{GL_ARRAY_BUFFER};
  gp::gl::BufferObject indices_{GL_ELEMENT_ARRAY_BUFFER};
  GLsizei count_{};
};

/**
 * @brief Lines of a single color, positions only.
 */
class Lines {
public:
  Lines() = default;

  void set(const std::vector<glm::vec3> &points);
  void draw() const;

private:
  gp::gl::VertexArrayObject vao_{};
  gp::gl::BufferObject vertices_{GL_ARRAY_BUFFER};
  GLsizei count_{};
};

/**
 * @brief A ring around the Z axis: the radius of the ring and of its tube.
 */
Mesh make_torus(const float radius, const float tube, const int segments = 48, const int sides = 16);

/**
 * @brief A bar along the Y axis, centered, with rounded ends: its whole length and its radius.
 */
Mesh make_capsule(const float length, const float radius, const int segments = 20, const int rings = 8);

/**
 * @brief A cube from -0.5 to 0.5, flat shaded.
 */
Mesh make_box();

/**
 * @brief A sphere around the origin.
 */
Mesh make_sphere(const float radius, const int segments = 32, const int rings = 16);

/**
 * @brief A star of eight spikes, flat shaded: an octahedron with a pyramid on every face (the stella octangula).
 * @param radius How far the tips reach from the center.
 */
Mesh make_star(const float radius);

/**
 * @brief The twelve edges of a cube from -0.5 to 0.5, as pairs of points for Lines.
 */
std::vector<glm::vec3> box_edges();
} // namespace tictactoe3d
