#include "brush.hpp"

#include <glm/glm.hpp>

#include <cmath>

namespace hl_map {
namespace {
constexpr auto world_size = 65536.0f; // larger than any map
constexpr auto epsilon = 0.01f;

// A square on the plane, larger than the world (as BaseWindingForPlane of qbsp).
std::vector<glm::vec3> base_winding(const Plane &plane) {
  const auto n = plane.normal;
  const auto a = glm::abs(n);
  auto up = glm::vec3{0.0f, 0.0f, 1.0f};
  if (a.z >= a.x && a.z >= a.y) {
    up = glm::vec3{1.0f, 0.0f, 0.0f};
  }
  up = glm::normalize(up - n * glm::dot(up, n));
  const auto right = glm::cross(up, n);
  const auto origin = n * plane.distance;
  up *= world_size;
  const auto r = right * world_size;
  return {origin - r + up, origin + r + up, origin + r - up, origin - r - up};
}

// Keeps the part of the polygon behind the plane (inside the brush).
std::vector<glm::vec3> clip(const std::vector<glm::vec3> &corners, const Plane &plane) {
  auto out = std::vector<glm::vec3>{};
  const auto count = corners.size();
  for (std::size_t i = 0; i < count; ++i) {
    const auto &a = corners[i];
    const auto &b = corners[(i + 1) % count];
    const auto da = glm::dot(plane.normal, a) - plane.distance;
    const auto db = glm::dot(plane.normal, b) - plane.distance;
    if (da <= epsilon) {
      out.push_back(a);
    }
    if ((da < -epsilon && db > epsilon) || (da > epsilon && db < -epsilon)) {
      out.push_back(a + (b - a) * (da / (da - db)));
    }
  }
  return out;
}
} // namespace

Plane plane_of(const Face &face) {
  const auto &p = face.points;
  auto normal = glm::cross(p[0] - p[1], p[2] - p[1]);
  const auto length = glm::length(normal);
  if (length > 0.0f) {
    normal /= length;
  }
  return {normal, glm::dot(normal, p[1])};
}

std::vector<Polygon> polygons_of(const Brush &brush) {
  auto planes = std::vector<Plane>{};
  planes.reserve(brush.faces.size());
  for (const auto &face : brush.faces) {
    planes.push_back(plane_of(face));
  }
  auto polygons = std::vector<Polygon>{};
  for (std::size_t i = 0; i < planes.size(); ++i) {
    if (glm::dot(planes[i].normal, planes[i].normal) < 0.5f) {
      continue; // three points on a line
    }
    auto corners = base_winding(planes[i]);
    for (std::size_t j = 0; j < planes.size() && corners.size() >= 3; ++j) {
      if (j == i) {
        continue;
      }
      // The same plane written twice: keep the first only.
      if (glm::dot(planes[i].normal, planes[j].normal) > 0.9999f &&
          std::abs(planes[i].distance - planes[j].distance) < epsilon) {
        if (j < i) {
          corners.clear();
        }
        continue;
      }
      corners = clip(corners, planes[j]);
    }
    if (corners.size() >= 3) {
      polygons.push_back({std::move(corners), planes[i].normal, brush.faces[i].texture});
    }
  }
  return polygons;
}

void Bounds::add(const glm::vec3 &point) {
  min = glm::min(min, point);
  max = glm::max(max, point);
}
} // namespace hl_map
