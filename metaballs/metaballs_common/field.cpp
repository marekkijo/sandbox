#include "field.hpp"

#include <algorithm>
#include <cstddef>

namespace metaballs {
namespace {
constexpr auto closest = 1e-6f; // squared distance; keeps the middle of a ball finite

float squared_distance(const glm::vec3 &a, const glm::vec3 &b) {
  const auto difference = a - b;
  return std::max(glm::dot(difference, difference), closest);
}
} // namespace

float Field::value(const glm::vec3 &point) const {
  auto sum = 0.0f;
  for (const auto &ball : balls) {
    sum += ball.radius * ball.radius / squared_distance(point, ball.center);
  }
  return sum;
}

glm::vec3 Field::normal(const glm::vec3 &point) const {
  // The slope of r^2 / d^2 is -2 r^2 (point - center) / d^4; the normal points the other way.
  auto sum = glm::vec3{0.0f};
  for (const auto &ball : balls) {
    const auto distance = squared_distance(point, ball.center);
    sum += (point - ball.center) * (ball.radius * ball.radius / (distance * distance));
  }
  const auto length = glm::length(sum);
  return length > 0.0f ? sum / length : glm::vec3{0.0f, 0.0f, 1.0f};
}

glm::vec3 Field::color(const glm::vec3 &point) const {
  auto sum = glm::vec3{0.0f};
  auto total = 0.0f;
  for (const auto &ball : balls) {
    // Squared, so that a ball keeps its own color until it is well into another one.
    const auto share = ball.radius * ball.radius / squared_distance(point, ball.center);
    sum += ball.color * (share * share);
    total += share * share;
  }
  return total > 0.0f ? sum / total : glm::vec3{1.0f};
}

void Field::sample(std::vector<float> &values, const int cells, const glm::vec3 &origin, const float cell_size) const {
  const auto points = static_cast<std::size_t>(std::max(cells, 0)) + 1u;
  values.assign(points * points * points, 0.0f);
  for (const auto &ball : balls) {
    const auto radius_squared = ball.radius * ball.radius;
    auto index = std::size_t{0};
    for (auto z = std::size_t{0}; z < points; ++z) {
      const auto dz = origin.z + static_cast<float>(z) * cell_size - ball.center.z;
      for (auto y = std::size_t{0}; y < points; ++y) {
        const auto dy = origin.y + static_cast<float>(y) * cell_size - ball.center.y;
        const auto dyz = dy * dy + dz * dz;
        for (auto x = std::size_t{0}; x < points; ++x) {
          const auto dx = origin.x + static_cast<float>(x) * cell_size - ball.center.x;
          values[index++] += radius_squared / std::max(dx * dx + dyz, closest);
        }
      }
    }
  }
}
} // namespace metaballs
