#include "meshes.hpp"

#include <glm/gtc/constants.hpp>

#include <array>
#include <cmath>
#include <cstddef>
#include <utility>

namespace tictactoe3d {
Mesh::Mesh(const std::vector<Vertex> &vertices, const std::vector<GLuint> &indices)
    : count_{static_cast<GLsizei>(indices.size())} {
  vao_.bind();
  vertices_.bind();
  vertices_.set_data(static_cast<GLsizeiptr>(vertices.size() * sizeof(Vertex)), vertices.data(), GL_STATIC_DRAW);
  indices_.bind();
  indices_.set_data(static_cast<GLsizeiptr>(indices.size() * sizeof(GLuint)), indices.data(), GL_STATIC_DRAW);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), nullptr);
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(1,
                        3,
                        GL_FLOAT,
                        GL_FALSE,
                        sizeof(Vertex),
                        reinterpret_cast<const void *>(offsetof(Vertex, normal))); // NOLINT
  gp::gl::VertexArrayObject::unbind();
}

void Mesh::draw() const {
  vao_.bind();
  glDrawElements(GL_TRIANGLES, count_, GL_UNSIGNED_INT, nullptr);
}

void Lines::set(const std::vector<glm::vec3> &points) {
  count_ = static_cast<GLsizei>(points.size());
  vao_.bind();
  vertices_.bind();
  vertices_.set_data(static_cast<GLsizeiptr>(points.size() * sizeof(glm::vec3)), points.data(), GL_DYNAMIC_DRAW);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), nullptr);
  gp::gl::VertexArrayObject::unbind();
}

void Lines::draw() const {
  if (count_ == 0) {
    return;
  }
  vao_.bind();
  glDrawArrays(GL_LINES, 0, count_);
}

namespace {
// Indices of a grid of (rows + 1) x (columns + 1) vertices, row by row.
std::vector<GLuint> grid_indices(const int rows, const int columns) {
  auto indices = std::vector<GLuint>{};
  const auto stride = static_cast<GLuint>(columns + 1);
  for (auto row = 0; row < rows; ++row) {
    for (auto column = 0; column < columns; ++column) {
      const auto a = static_cast<GLuint>(row) * stride + static_cast<GLuint>(column);
      const auto b = a + stride;
      indices.insert(indices.end(), {a, b, a + 1, a + 1, b, b + 1});
    }
  }
  return indices;
}
} // namespace

Mesh make_torus(const float radius, const float tube, const int segments, const int sides) {
  auto vertices = std::vector<Vertex>{};
  for (auto i = 0; i <= segments; ++i) {
    const auto u = glm::two_pi<float>() * static_cast<float>(i) / static_cast<float>(segments);
    const auto center = glm::vec3{std::cos(u), std::sin(u), 0.0f};
    for (auto j = 0; j <= sides; ++j) {
      const auto v = glm::two_pi<float>() * static_cast<float>(j) / static_cast<float>(sides);
      const auto normal = std::cos(v) * center + std::sin(v) * glm::vec3{0.0f, 0.0f, 1.0f};
      vertices.push_back({center * radius + normal * tube, normal});
    }
  }
  return Mesh{vertices, grid_indices(segments, sides)};
}

Mesh make_capsule(const float length, const float radius, const int segments, const int rings) {
  // Half a sphere at each end, joined by a cylinder: rings of latitude from the bottom pole to the top one.
  auto vertices = std::vector<Vertex>{};
  const auto half = std::max(length / 2.0f - radius, 0.0f);
  const auto latitudes = 2 * rings + 1;
  for (auto i = 0; i <= latitudes; ++i) {
    // The two middle rings share their latitude (the equator), one at each end of the cylinder.
    const auto top = i > rings;
    const auto k = top ? i - 1 : i;
    const auto phi = -glm::half_pi<float>() + glm::pi<float>() * static_cast<float>(k) / static_cast<float>(2 * rings);
    const auto y_offset = top ? half : -half;
    for (auto j = 0; j <= segments; ++j) {
      const auto theta = glm::two_pi<float>() * static_cast<float>(j) / static_cast<float>(segments);
      const auto normal = glm::vec3{std::cos(phi) * std::cos(theta), std::sin(phi), std::cos(phi) * std::sin(theta)};
      vertices.push_back({
          normal * radius + glm::vec3{0.0f, y_offset, 0.0f},
          normal
      });
    }
  }
  return Mesh{vertices, grid_indices(latitudes, segments)};
}

Mesh make_box() {
  auto vertices = std::vector<Vertex>{};
  auto indices = std::vector<GLuint>{};
  for (auto axis = 0; axis < 3; ++axis) {
    for (const auto side : {-1.0f, 1.0f}) {
      auto normal = glm::vec3{};
      normal[axis] = side;
      auto u = glm::vec3{};
      u[(axis + 1) % 3] = 1.0f;
      auto v = glm::vec3{};
      v[(axis + 2) % 3] = 1.0f;
      const auto first = static_cast<GLuint>(vertices.size());
      for (const auto &corner : std::array<glm::vec2, 4>{
               {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}}
      }) {
        vertices.push_back({0.5f * (normal + corner.x * u + corner.y * v), normal});
      }
      indices.insert(indices.end(), {first, first + 1, first + 2, first, first + 2, first + 3});
    }
  }
  return Mesh{vertices, indices};
}

Mesh make_sphere(const float radius, const int segments, const int rings) {
  auto vertices = std::vector<Vertex>{};
  for (auto i = 0; i <= rings; ++i) {
    const auto phi = -glm::half_pi<float>() + glm::pi<float>() * static_cast<float>(i) / static_cast<float>(rings);
    for (auto j = 0; j <= segments; ++j) {
      const auto theta = glm::two_pi<float>() * static_cast<float>(j) / static_cast<float>(segments);
      const auto normal = glm::vec3{std::cos(phi) * std::cos(theta), std::sin(phi), std::cos(phi) * std::sin(theta)};
      vertices.push_back({normal * radius, normal});
    }
  }
  return Mesh{vertices, grid_indices(rings, segments)};
}

Mesh make_star(const float radius) {
  // The eight faces of an octahedron, each raised into a three sided pyramid whose tip points away from the center.
  const auto r = radius / std::sqrt(3.0f); // the tips are the corners of a cube
  const auto edge = radius * 0.42f;        // the corners of the octahedron, on the axes
  auto vertices = std::vector<Vertex>{};
  auto indices = std::vector<GLuint>{};
  const auto triangle = [&](const glm::vec3 &a, glm::vec3 b, glm::vec3 c) {
    auto normal = glm::normalize(glm::cross(b - a, c - a));
    if (glm::dot(normal, a + b + c) < 0.0f) {
      std::swap(b, c);
      normal = -normal;
    }
    const auto first = static_cast<GLuint>(vertices.size());
    vertices.insert(vertices.end(),
                    {
                        {a, normal},
                        {b, normal},
                        {c, normal}
    });
    indices.insert(indices.end(), {first, first + 1, first + 2});
  };
  for (const auto sx : {-1.0f, 1.0f}) {
    for (const auto sy : {-1.0f, 1.0f}) {
      for (const auto sz : {-1.0f, 1.0f}) {
        const auto tip = glm::vec3{sx, sy, sz} * r;
        const auto a = glm::vec3{sx * edge, 0.0f, 0.0f};
        const auto b = glm::vec3{0.0f, sy * edge, 0.0f};
        const auto c = glm::vec3{0.0f, 0.0f, sz * edge};
        triangle(tip, a, b);
        triangle(tip, b, c);
        triangle(tip, c, a);
      }
    }
  }
  return Mesh{vertices, indices};
}

std::vector<glm::vec3> box_edges() {
  auto points = std::vector<glm::vec3>{};
  for (auto axis = 0; axis < 3; ++axis) {
    for (const auto u : {-0.5f, 0.5f}) {
      for (const auto v : {-0.5f, 0.5f}) {
        auto a = glm::vec3{};
        a[axis] = -0.5f;
        a[(axis + 1) % 3] = u;
        a[(axis + 2) % 3] = v;
        auto b = a;
        b[axis] = 0.5f;
        points.push_back(a);
        points.push_back(b);
      }
    }
  }
  return points;
}
} // namespace tictactoe3d
