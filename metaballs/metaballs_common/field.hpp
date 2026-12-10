#pragma once

#include <glm/glm.hpp>

#include <vector>

namespace metaballs {
struct Ball {
  glm::vec3 center{};
  float radius{1.0f};
  glm::vec3 color{1.0f};
};

/**
 * @brief The field of a set of metaballs: each ball adds radius squared over distance squared, so the field is 1 on
 * the surface of a ball that is alone, and balls that come close merge.
 */
class Field {
public:
  static constexpr auto surface_value = 1.0f;

  std::vector<Ball> balls{};

  float value(const glm::vec3 &point) const;

  /**
   * @brief The direction straight out of the surface at a point: against the slope of the field.
   */
  glm::vec3 normal(const glm::vec3 &point) const;

  /**
   * @brief The colors of the balls mixed by how much each one adds to the field at a point.
   */
  glm::vec3 color(const glm::vec3 &point) const;

  /**
   * @brief Fills the values of the field at the points of a grid, x fastest, then y, then z.
   * @param cells The number of cells along each side; there is one more point than cells.
   */
  void sample(std::vector<float> &values, const int cells, const glm::vec3 &origin, const float cell_size) const;
};
} // namespace metaballs
