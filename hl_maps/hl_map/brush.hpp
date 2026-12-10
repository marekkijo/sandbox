#pragma once

#include "map_file.hpp"

#include <glm/vec3.hpp>

#include <string>
#include <vector>

namespace hl_map {
/**
 * @brief A plane: the points p with dot(normal, p) == distance. The normal points out of the brush.
 */
struct Plane {
  glm::vec3 normal{};
  float distance{};
};

/**
 * @brief The plane through the three points of a face, with the normal the way Quake's tools orient it.
 */
Plane plane_of(const Face &face);

/**
 * @brief One face of a brush as a convex polygon, its corners in order.
 */
struct Polygon {
  std::vector<glm::vec3> corners{};
  glm::vec3 normal{};
  std::string texture{};
};

/**
 * @brief The faces of a brush as polygons: each face plane cut by the planes of all the other faces. Faces that are
 * cut away entirely (planes that do not touch the solid) are left out.
 */
std::vector<Polygon> polygons_of(const Brush &brush);

/**
 * @brief The corners of all polygons of a brush entity or a brush, as a box.
 */
struct Bounds {
  glm::vec3 min{1e30f};
  glm::vec3 max{-1e30f};

  void add(const glm::vec3 &point);
  bool empty() const { return min.x > max.x; }
  glm::vec3 center() const { return (min + max) * 0.5f; }
  glm::vec3 size() const { return max - min; }
};
} // namespace hl_map
