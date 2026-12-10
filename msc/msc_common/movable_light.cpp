#include "movable_light.hpp"

#include <glm/gtc/matrix_transform.hpp>

namespace msc {
namespace {
constexpr auto rotation_speed = 0.2f; // degrees per unit of a drag, as in the original demos
} // namespace

MovableLight::MovableLight(const glm::vec2 &rotation, const float distance)
    : rotation_{rotation}
    , distance_{distance} {}

void MovableLight::drag(const glm::vec2 &delta) { rotation_ += glm::vec2{delta.y, delta.x} * rotation_speed; }

float &MovableLight::distance() { return distance_; }

glm::mat4 MovableLight::model_view(const float camera_distance) const {
  auto result = glm::translate(glm::mat4{1.0f}, glm::vec3{0.0f, 0.0f, -camera_distance});
  result = glm::rotate(result, glm::radians(rotation_.x), glm::vec3{1.0f, 0.0f, 0.0f});
  result = glm::rotate(result, glm::radians(rotation_.y), glm::vec3{0.0f, 1.0f, 0.0f});
  return glm::translate(result, glm::vec3{0.0f, 0.0f, distance_});
}

glm::vec3 MovableLight::eye_position(const float camera_distance) const {
  return glm::vec3{
      model_view(camera_distance) * glm::vec4{0.0f, 0.0f, 0.0f, 1.0f}
  };
}
} // namespace msc
