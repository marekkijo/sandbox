#include "solids.hpp"

#include <glm/gtc/constants.hpp>

#include <algorithm>
#include <array>
#include <cmath>

namespace retro {
namespace {
/** A point of the circle of the given radius at the given height; the angle is in steps of a full turn / quality. */
glm::vec3 on_ring(const float radius, const float y, const int step, const int quality) {
  const auto angle = glm::two_pi<float>() * static_cast<float>(step) / static_cast<float>(quality);
  return {std::sin(angle) * radius, y, std::cos(angle) * radius};
}

glm::vec3 face_normal(const glm::vec3 &a, const glm::vec3 &b, const glm::vec3 &c) {
  return glm::normalize(glm::cross(b - a, c - a));
}

/** The normal of a point of a ring: straight away from the axis. */
glm::vec3 away_from_axis(const glm::vec3 &point) { return glm::normalize(glm::vec3{point.x, 0.0f, point.z}); }
} // namespace

Vertices make_sphere(const float radius, const int quality) {
  const auto q = std::max(quality, 4);
  const auto point = [radius, q](const int band, const int step) {
    const auto latitude = glm::pi<float>() * static_cast<float>(band) / static_cast<float>(q);
    return on_ring(std::sin(latitude) * radius, std::cos(latitude) * radius, step, q);
  };
  const auto vertex = [](const glm::vec3 &position) { return Vertex{position, glm::normalize(position)}; };

  auto vertices = Vertices{};
  vertices.reserve(static_cast<std::size_t>(q) * static_cast<std::size_t>(q - 1) * 6u);
  const auto top = glm::vec3{0.0f, radius, 0.0f};
  const auto bottom = glm::vec3{0.0f, -radius, 0.0f};
  for (auto step = 0; step < q; ++step) {
    vertices.push_back(vertex(point(1, step + 1)));
    vertices.push_back(vertex(top));
    vertices.push_back(vertex(point(1, step)));

    vertices.push_back(vertex(bottom));
    vertices.push_back(vertex(point(q - 1, step + 1)));
    vertices.push_back(vertex(point(q - 1, step)));
  }
  for (auto band = 1; band < q - 1; ++band) {
    for (auto step = 0; step < q; ++step) {
      const auto a = point(band, step);
      const auto b = point(band, step + 1);
      const auto c = point(band + 1, step);
      const auto d = point(band + 1, step + 1);
      for (const auto &position : {a, c, b, c, d, b}) {
        vertices.push_back(vertex(position));
      }
    }
  }
  return vertices;
}

Vertices make_cone(const float radius, const float height, const int quality) {
  const auto q = std::max(quality, 3);
  const auto half = height / 2.0f;
  const auto tip = glm::vec3{0.0f, half, 0.0f};
  const auto base_center = glm::vec3{0.0f, -half, 0.0f};
  const auto down = glm::vec3{0.0f, -1.0f, 0.0f};

  auto vertices = Vertices{};
  vertices.reserve(static_cast<std::size_t>(q) * 6u);
  for (auto step = 0; step < q; ++step) {
    const auto b = on_ring(radius, -half, step, q);
    const auto c = on_ring(radius, -half, step + 1, q);
    vertices.push_back({tip, face_normal(tip, b, c)});
    vertices.push_back({b, away_from_axis(b)});
    vertices.push_back({c, away_from_axis(c)});

    vertices.push_back({base_center, down});
    vertices.push_back({c, down});
    vertices.push_back({b, down});
  }
  return vertices;
}

Vertices make_box(const float size) {
  const auto h = size / 2.0f;
  const auto a1 = glm::vec3{h, h, h};
  const auto b1 = glm::vec3{-h, h, h};
  const auto c1 = glm::vec3{h, -h, h};
  const auto d1 = glm::vec3{-h, -h, h};
  const auto a2 = glm::vec3{h, h, -h};
  const auto b2 = glm::vec3{-h, h, -h};
  const auto c2 = glm::vec3{h, -h, -h};
  const auto d2 = glm::vec3{-h, -h, -h};
  const auto faces = std::array<std::array<glm::vec3, 4>, 6>{
      {{a1, b1, d1, c1}, // front
       {d2, b2, a2, c2}, // rear
       {d2, d1, b1, b2}, // left
       {a1, c1, c2, a2}, // right
       {a1, a2, b2, b1}, // top
       {d2, c2, c1, d1}}  // bottom
  };

  auto vertices = Vertices{};
  vertices.reserve(36u);
  for (const auto &face : faces) {
    const auto normal = face_normal(face[0], face[1], face[2]);
    for (const auto index : {0u, 1u, 2u, 0u, 2u, 3u}) {
      vertices.push_back({face[index], normal});
    }
  }
  return vertices;
}

Vertices make_cylinder(const float radius, const float height, const int quality) {
  const auto q = std::max(quality, 3);
  const auto half = height / 2.0f;
  const auto top_center = glm::vec3{0.0f, half, 0.0f};
  const auto bottom_center = glm::vec3{0.0f, -half, 0.0f};
  const auto up = glm::vec3{0.0f, 1.0f, 0.0f};

  auto vertices = Vertices{};
  vertices.reserve(static_cast<std::size_t>(q) * 12u);
  for (auto step = 0; step < q; ++step) {
    const auto top = on_ring(radius, half, step, q);
    const auto next_top = on_ring(radius, half, step + 1, q);
    const auto bottom = on_ring(radius, -half, step, q);
    const auto next_bottom = on_ring(radius, -half, step + 1, q);

    vertices.push_back({bottom_center, -up});
    vertices.push_back({next_bottom, -up});
    vertices.push_back({bottom, -up});

    vertices.push_back({top_center, up});
    vertices.push_back({top, up});
    vertices.push_back({next_top, up});

    vertices.push_back({top, away_from_axis(top)});
    vertices.push_back({bottom, away_from_axis(bottom)});
    vertices.push_back({next_top, away_from_axis(next_top)});

    vertices.push_back({next_top, away_from_axis(next_top)});
    vertices.push_back({bottom, away_from_axis(bottom)});
    vertices.push_back({next_bottom, away_from_axis(next_bottom)});
  }
  return vertices;
}

Vertices make_circle(const float radius, const int quality) {
  const auto q = std::max(quality, 3);
  auto vertices = Vertices{};
  vertices.reserve(static_cast<std::size_t>(q) + 1u);
  for (auto step = 0; step <= q; ++step) {
    vertices.push_back({
        on_ring(radius, 0.0f, step, q),
        glm::vec3{0.0f, 1.0f, 0.0f}
    });
  }
  return vertices;
}
} // namespace retro
