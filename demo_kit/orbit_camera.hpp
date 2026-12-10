#pragma once

#include <glm/glm.hpp>

namespace demo {
/**
 * @brief A camera that looks at a point and is turned around it, moved closer and shifted sideways.
 */
struct OrbitCamera {
  glm::vec2 rotation{20.0f, 0.0f}; /**< Degrees around the X and then the Y axis. */
  float distance{3.0f};
  glm::vec2 offset{}; /**< Shift of the view, in the units of the scene. */
  float min_distance{0.2f};
  float max_distance{50.0f};
  float degrees_per_unit{0.25f}; /**< Rotation per unit of a drag. */
  float field_of_view{60.0f};    /**< Vertical, in degrees. */

  /**
   * @brief Turns the camera by a drag (in window coordinates).
   */
  void rotate(const glm::vec2 &delta);

  /**
   * @brief Shifts the view by a drag, so that the scene follows the pointer at the looked-at point.
   * @param viewport_height In window coordinates.
   */
  void pan(const glm::vec2 &delta, const float viewport_height);

  /**
   * @brief Moves closer (factor above 1) or away.
   */
  void zoom(const float factor);

  glm::mat4 view() const;
  glm::mat4 projection(const float aspect_ratio, const float near_plane, const float far_plane) const;
};
} // namespace demo
