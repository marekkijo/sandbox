#include "orbit_camera.hpp"

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>

namespace demo {
void OrbitCamera::rotate(const glm::vec2 &delta) {
  rotation.x = std::clamp(rotation.x + delta.y * degrees_per_unit, -90.0f, 90.0f);
  rotation.y = std::fmod(rotation.y + delta.x * degrees_per_unit, 360.0f);
}

void OrbitCamera::pan(const glm::vec2 &delta, const float viewport_height) {
  const auto visible_height = 2.0f * distance * std::tan(glm::radians(field_of_view) * 0.5f);
  const auto units_per_point = visible_height / std::max(viewport_height, 1.0f);
  offset += glm::vec2{delta.x, -delta.y} * units_per_point;
}

void OrbitCamera::zoom(const float factor) {
  if (factor > 0.0f) {
    distance = std::clamp(distance / factor, min_distance, max_distance);
  }
}

glm::mat4 OrbitCamera::view() const {
  auto view = glm::translate(glm::mat4{1.0f}, glm::vec3{offset, -distance});
  view = glm::rotate(view, glm::radians(rotation.x), glm::vec3{1.0f, 0.0f, 0.0f});
  return glm::rotate(view, glm::radians(rotation.y), glm::vec3{0.0f, 1.0f, 0.0f});
}

glm::mat4 OrbitCamera::projection(const float aspect_ratio, const float near_plane, const float far_plane) const {
  return glm::perspective(glm::radians(field_of_view), aspect_ratio, near_plane, far_plane);
}
} // namespace demo
