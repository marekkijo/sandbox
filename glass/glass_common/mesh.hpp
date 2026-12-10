#pragma once

#include "stl.hpp"

#include <glm/glm.hpp>

#include <cstdint>
#include <optional>
#include <vector>

namespace glass {
/**
 * @brief A triangle mesh ready to be traced by a fragment shader: its triangles, normals and the nodes of a bounding
 * volume hierarchy, each in rows of a float RGBA texture.
 *
 * - triangles: 3 texels a triangle, its corners (xyz).
 * - normals: 3 texels a triangle, the smooth normals at its corners (xyz).
 * - nodes: 2 texels a node, the lower corner of its box and the index of its first triangle or first child (w), the
 *   upper corner and the number of its triangles (w), 0 for a node with children. The two children of a node follow
 *   each other, so the first one is enough.
 */
struct TracedMesh {
  static constexpr int texture_width = 2048;

  std::vector<glm::vec4> triangles{};
  std::vector<glm::vec4> normals{};
  std::vector<glm::vec4> nodes{};
  int triangle_count{};
  int node_count{};

  /**
   * @brief Rows of a texture of texture_width texels needed for one of the arrays (each is padded to whole rows).
   */
  static int rows(const std::vector<glm::vec4> &texels);

  /**
   * @brief The nearest triangle along a ray, by walking the hierarchy as the shader does. For tests.
   */
  std::optional<float> intersect(const glm::vec3 &origin, const glm::vec3 &direction) const;
};

/**
 * @brief Turns the triangles of a model so that its up is +y, scales it so that its longest side is 2, puts it in the
 * middle with its bottom at y = -1 and builds the hierarchy.
 * @param up The up direction of the model as it was made.
 * @param crease_degrees Corners whose faces meet at a sharper angle keep separate normals.
 */
TracedMesh build_traced_mesh(std::vector<Triangle> triangles, const glm::vec3 &up, const float crease_degrees = 50.0f);
} // namespace glass
