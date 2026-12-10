#pragma once

#include <gp/gl/buffer_object.hpp>
#include <gp/gl/gl.hpp>
#include <gp/gl/vertex_array_object.hpp>

#include <glm/glm.hpp>

#include <vector>

namespace msc {
/**
 * @brief Vertex layout shared by all demo meshes: position (0), normal (1), texture coordinates (2).
 */
struct Vertex {
  glm::vec3 position{};
  glm::vec3 normal{};
  glm::vec2 tex_coord{};
};

struct MeshData {
  std::vector<Vertex> vertices{};
  std::vector<GLuint> indices{};
};

/**
 * @brief Generates a UV sphere, the equivalent of glutSolidSphere (poles on the Z axis).
 */
MeshData make_sphere(const float radius, const int slices, const int stacks);

/**
 * @brief Generates a torus around the Z axis, the equivalent of glutSolidTorus.
 * @param inner_radius Radius of the tube.
 * @param outer_radius Distance from the center of the torus to the center of the tube.
 */
MeshData make_torus(const float inner_radius, const float outer_radius, const int sides, const int rings);

/**
 * @brief Generates a (p, q) torus knot: a tube that winds p times around the Z axis and q times through the hole.
 * @param radius Distance from the center to the middle of the knot's path.
 * @param tube_radius Radius of the tube.
 */
MeshData make_torus_knot(const int p,
                         const int q,
                         const float radius,
                         const float tube_radius,
                         const int segments,
                         const int sides);

/**
 * @brief Generates a rounded cube, the superellipsoid |x|^4 + |y|^4 + |z|^4 = half_size^4. Unlike a cube it has no flat
 * faces, so refraction through it shows the surroundings instead of one stretched spot of them.
 * @param divisions Grid cells along each edge of each of its six sides.
 */
MeshData make_rounded_cube(const float half_size, const int divisions);

/**
 * @brief Generates a cube centered at the origin; the normals point outwards.
 */
MeshData make_cube(const float half_size);

/**
 * @brief Generates a box centered at the origin with the given half sizes along X, Y and Z; the normals point outwards.
 */
MeshData make_box(const glm::vec3 &half_size);

/**
 * @brief One copy of a mesh drawn by Mesh::draw_instances(): where it is (attribute 3) and its color (attribute 4).
 */
struct MeshInstance {
  glm::vec3 offset{};
  glm::vec3 color{1.0f};
};

/**
 * @brief Mesh uploaded to the GPU, drawn as indexed triangles.
 */
class Mesh {
public:
  explicit Mesh(const MeshData &data);

  void draw() const;

  /**
   * @brief Sets the copies that draw_instances() draws in one call.
   */
  void set_instances(const std::vector<MeshInstance> &instances);

  void draw_instances() const;

  /**
   * @brief Draws the triangle edges as lines (glPolygonMode is not available in OpenGL ES).
   */
  void draw_wireframe() const;

private:
  gp::gl::VertexArrayObject vao_{};
  gp::gl::BufferObject vertex_buffer_{GL_ARRAY_BUFFER};
  gp::gl::BufferObject index_buffer_{GL_ELEMENT_ARRAY_BUFFER};
  gp::gl::BufferObject edge_buffer_{GL_ELEMENT_ARRAY_BUFFER};
  gp::gl::BufferObject instance_buffer_{GL_ARRAY_BUFFER};
  GLsizei size_{};
  GLsizei instance_count_{};
  GLsizei edge_size_{};
};
} // namespace msc
