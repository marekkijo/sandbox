#pragma once

#include <gp/misc/event.hpp>

#include <glm/glm.hpp>

namespace msc {
/**
 * @brief The point light of the lighting and bump mapping demos: it circles the object with its own rotation,
 * independent of the scene rotation, at a given distance from the center.
 */
class MovableLight {
public:
  MovableLight(const glm::vec2 &rotation, const float distance);

  /**
   * @brief Right mouse button turns the light, middle mouse button (horizontal drag) changes its distance. Returns
   * true when the drag was used.
   */
  bool drag(const gp::misc::Event::MouseButton button, const float dx, const float dy);

  /**
   * @brief Model view matrix of the light marker, for a camera at the given distance from the center.
   */
  glm::mat4 model_view(const float camera_distance) const;

  /**
   * @brief Light position in eye space.
   */
  glm::vec3 eye_position(const float camera_distance) const;

private:
  glm::vec2 rotation_{};
  float distance_{};
};
} // namespace msc
