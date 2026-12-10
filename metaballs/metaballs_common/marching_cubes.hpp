#pragma once

#include <glm/glm.hpp>

#include <array>
#include <cstdint>
#include <functional>
#include <vector>

namespace metaballs {
/**
 * @brief The surface where a field has a given value, as triangles, by marching cubes.
 *
 * The field is sampled at the points of a regular grid. Every cell of the grid, a cube, is cut by the surface in one
 * of 256 ways, depending on which of its corners are inside. The way to cut each of them is worked out when the
 * object is made, by following the surface around the six faces of the cube, instead of being a typed-in table.
 */
class MarchingCubes {
public:
  /**
   * @brief Called for every vertex of the surface, with its position.
   */
  using VertexAdded = std::function<void(const glm::vec3 &position)>;

  MarchingCubes();

  /**
   * @brief Finds the surface in a cube of space.
   *
   * @param values The field at the grid points, x fastest, then y, then z: (cells + 1) cubed numbers. Points with a
   * value above the threshold are inside.
   * @param cells The number of cells along each side.
   * @param origin The corner of the cube with the lowest coordinates.
   * @param cell_size The length of the side of a cell.
   * @param vertex_added Called once for each vertex, in the order of their indices.
   * @return Three indices per triangle, counterclockwise seen from outside. Neighboring triangles share vertices.
   */
  const std::vector<std::uint32_t> &polygonize(const std::vector<float> &values,
                                               const int cells,
                                               const glm::vec3 &origin,
                                               const float cell_size,
                                               const float threshold,
                                               const VertexAdded &vertex_added);

private:
  /** The triangles of one of the 256 ways: three edges of the cube (0 to 11) per triangle. */
  using Case = std::vector<std::uint8_t>;

  static Case make_case(const unsigned inside_corners);

  std::array<Case, 256> cases_{};
  std::vector<std::int32_t> edge_vertices_{}; // the vertex on each edge of the grid, or -1
  std::vector<std::uint32_t> indices_{};
};
} // namespace metaballs
