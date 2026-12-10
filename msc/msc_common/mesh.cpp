#include "mesh.hpp"

#include <glm/gtc/constants.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <utility>

namespace msc {
namespace {
void add_grid_indices(MeshData &data, const int columns, const int rows) {
  const auto stride = static_cast<GLuint>(columns + 1);
  for (auto row = 0; row < rows; ++row) {
    for (auto column = 0; column < columns; ++column) {
      const auto a = static_cast<GLuint>(row) * stride + static_cast<GLuint>(column);
      const auto b = a + stride;
      data.indices.insert(data.indices.end(), {a, a + 1, b, b, a + 1, b + 1});
    }
  }
}
} // namespace

MeshData make_sphere(const float radius, const int slices, const int stacks) {
  MeshData data;
  data.vertices.reserve(static_cast<std::size_t>((slices + 1) * (stacks + 1)));

  for (auto stack = 0; stack <= stacks; ++stack) {
    const auto v = static_cast<float>(stack) / static_cast<float>(stacks);
    const auto phi = v * glm::pi<float>();
    for (auto slice = 0; slice <= slices; ++slice) {
      const auto u = static_cast<float>(slice) / static_cast<float>(slices);
      const auto theta = u * glm::two_pi<float>();
      const auto normal = glm::vec3{std::sin(phi) * std::cos(theta), std::sin(phi) * std::sin(theta), -std::cos(phi)};
      data.vertices.push_back({
          normal * radius,
          normal,
          {u, v}
      });
    }
  }

  add_grid_indices(data, slices, stacks);
  return data;
}

MeshData make_torus(const float inner_radius, const float outer_radius, const int sides, const int rings) {
  MeshData data;
  data.vertices.reserve(static_cast<std::size_t>((sides + 1) * (rings + 1)));

  for (auto ring = 0; ring <= rings; ++ring) {
    const auto v = static_cast<float>(ring) / static_cast<float>(rings);
    const auto theta = v * glm::two_pi<float>();
    const auto ring_dir = glm::vec3{std::cos(theta), std::sin(theta), 0.0f};
    for (auto side = 0; side <= sides; ++side) {
      const auto u = static_cast<float>(side) / static_cast<float>(sides);
      const auto phi = u * glm::two_pi<float>();
      // phi runs clockwise around the tube so the triangles face outwards (counter-clockwise winding)
      const auto normal = ring_dir * std::cos(phi) - glm::vec3{0.0f, 0.0f, std::sin(phi)};
      data.vertices.push_back({
          ring_dir * outer_radius + normal * inner_radius,
          normal,
          {u, v}
      });
    }
  }

  add_grid_indices(data, sides, rings);
  return data;
}

MeshData make_torus_knot(const int p,
                         const int q,
                         const float radius,
                         const float tube_radius,
                         const int segments,
                         const int sides) {
  const auto curve = [p, q, radius](const float t) {
    const auto qt = static_cast<float>(q) * t;
    const auto pt = static_cast<float>(p) * t;
    const auto r = radius * (2.0f + std::cos(qt)) / 3.0f;
    return glm::vec3{r * std::cos(pt), r * std::sin(pt), radius * std::sin(qt) / 3.0f};
  };

  MeshData data;
  data.vertices.reserve(static_cast<std::size_t>((segments + 1) * (sides + 1)));

  for (auto segment = 0; segment <= segments; ++segment) {
    const auto v = static_cast<float>(segment) / static_cast<float>(segments);
    const auto t = v * glm::two_pi<float>();
    // A frame along the path: the tangent, and two directions across it (as three.js builds its torus knot).
    const auto here = curve(t);
    const auto ahead = curve(t + 0.01f);
    const auto tangent = ahead - here;
    const auto binormal = glm::normalize(glm::cross(tangent, ahead + here));
    const auto across = glm::normalize(glm::cross(binormal, tangent));
    for (auto side = 0; side <= sides; ++side) {
      const auto u = static_cast<float>(side) / static_cast<float>(sides);
      const auto phi = u * glm::two_pi<float>();
      const auto normal = across * std::cos(phi) + binormal * std::sin(phi);
      data.vertices.push_back({
          here + normal * tube_radius,
          normal,
          {u, v}
      });
    }
  }

  add_grid_indices(data, sides, segments);
  return data;
}

MeshData make_cube(const float half_size) { return make_box(glm::vec3{half_size}); }

MeshData make_box(const glm::vec3 &half_size) {
  struct Face {
    glm::vec3 normal;
    glm::vec3 u;
    glm::vec3 v;
  };

  constexpr auto faces = std::array<Face, 6>{
      {
       {{1.0f, 0.0f, 0.0f}, {0.0f, 0.0f, -1.0f}, {0.0f, 1.0f, 0.0f}},
       {{-1.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f}, {0.0f, 1.0f, 0.0f}},
       {{0.0f, 1.0f, 0.0f}, {1.0f, 0.0f, 0.0f}, {0.0f, 0.0f, -1.0f}},
       {{0.0f, -1.0f, 0.0f}, {1.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f}},
       {{0.0f, 0.0f, 1.0f}, {1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}},
       {{0.0f, 0.0f, -1.0f}, {-1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}},
       }
  };

  MeshData data;
  for (const auto &face : faces) {
    const auto base = static_cast<GLuint>(data.vertices.size());
    for (const auto &corner : {
             glm::vec2{-1.0f, -1.0f},
             { 1.0f, -1.0f},
             {-1.0f,  1.0f},
             { 1.0f,  1.0f}
    }) {
      const auto position = (face.normal + face.u * corner.x + face.v * corner.y) * half_size;
      data.vertices.push_back({position, face.normal, (corner + 1.0f) * 0.5f});
    }
    data.indices.insert(data.indices.end(), {base, base + 1, base + 2, base + 2, base + 1, base + 3});
  }
  return data;
}

MeshData make_rounded_cube(const float half_size, const int divisions) {
  struct Side {
    glm::vec3 normal;
    glm::vec3 u;
    glm::vec3 v;
  };

  // The same sides as make_cube(), so the triangles turn the same way.
  constexpr auto sides = std::array<Side, 6>{
      {
       {{1.0f, 0.0f, 0.0f}, {0.0f, 0.0f, -1.0f}, {0.0f, 1.0f, 0.0f}},
       {{-1.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f}, {0.0f, 1.0f, 0.0f}},
       {{0.0f, 1.0f, 0.0f}, {1.0f, 0.0f, 0.0f}, {0.0f, 0.0f, -1.0f}},
       {{0.0f, -1.0f, 0.0f}, {1.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f}},
       {{0.0f, 0.0f, 1.0f}, {1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}},
       {{0.0f, 0.0f, -1.0f}, {-1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}},
       }
  };

  MeshData data;
  for (const auto &side : sides) {
    MeshData grid;
    for (auto row = 0; row <= divisions; ++row) {
      const auto v = static_cast<float>(row) / static_cast<float>(divisions);
      for (auto column = 0; column <= divisions; ++column) {
        const auto u = static_cast<float>(column) / static_cast<float>(divisions);
        // A point of the cube, pushed out along its direction onto the superellipsoid.
        const auto on_cube = side.normal + side.u * (2.0f * u - 1.0f) + side.v * (2.0f * v - 1.0f);
        const auto direction = glm::normalize(on_cube);
        const auto squared = direction * direction;
        const auto unit = direction / std::sqrt(std::sqrt(glm::dot(squared, squared)));
        // The gradient of x^4 + y^4 + z^4.
        const auto normal = glm::normalize(unit * unit * unit);
        grid.vertices.push_back({
            unit * half_size,
            normal,
            {u, v}
        });
      }
    }
    add_grid_indices(grid, divisions, divisions);
    const auto base = static_cast<GLuint>(data.vertices.size());
    data.vertices.insert(data.vertices.end(), grid.vertices.begin(), grid.vertices.end());
    for (const auto index : grid.indices) {
      data.indices.push_back(base + index);
    }
  }
  return data;
}

Mesh::Mesh(const MeshData &data)
    : size_{static_cast<GLsizei>(data.indices.size())} {
  std::vector<std::pair<GLuint, GLuint>> edges;
  edges.reserve(data.indices.size());
  for (std::size_t i = 0; i + 2 < data.indices.size(); i += 3) {
    for (std::size_t k = 0; k < 3; ++k) {
      const auto a = data.indices[i + k];
      const auto b = data.indices[i + (k + 1) % 3];
      edges.emplace_back(std::min(a, b), std::max(a, b));
    }
  }
  std::sort(edges.begin(), edges.end());
  edges.erase(std::unique(edges.begin(), edges.end()), edges.end());

  std::vector<GLuint> edge_indices;
  edge_indices.reserve(edges.size() * 2);
  for (const auto &[a, b] : edges) {
    edge_indices.push_back(a);
    edge_indices.push_back(b);
  }
  edge_size_ = static_cast<GLsizei>(edge_indices.size());

  vao_.bind();

  vertex_buffer_.bind();
  vertex_buffer_.set_data(static_cast<GLsizeiptr>(data.vertices.size() * sizeof(Vertex)),
                          data.vertices.data(),
                          GL_STATIC_DRAW);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void *>(offsetof(Vertex, position)));
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void *>(offsetof(Vertex, normal)));
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(2,
                        2,
                        GL_FLOAT,
                        GL_FALSE,
                        sizeof(Vertex),
                        reinterpret_cast<void *>(offsetof(Vertex, tex_coord)));
  glEnableVertexAttribArray(2);

  // Both element buffers are uploaded with the VAO bound; the triangle one is bound last and stays the default.
  edge_buffer_.bind();
  edge_buffer_.set_data(static_cast<GLsizeiptr>(edge_indices.size() * sizeof(GLuint)),
                        edge_indices.data(),
                        GL_STATIC_DRAW);
  index_buffer_.bind();
  index_buffer_.set_data(static_cast<GLsizeiptr>(data.indices.size() * sizeof(GLuint)),
                         data.indices.data(),
                         GL_STATIC_DRAW);

  gp::gl::VertexArrayObject::unbind();
}

void Mesh::draw() const {
  vao_.bind();
  glDrawElements(GL_TRIANGLES, size_, GL_UNSIGNED_INT, nullptr);
}

void Mesh::set_instances(const std::vector<MeshInstance> &instances) {
  vao_.bind();
  instance_buffer_.bind();
  instance_buffer_.set_data(static_cast<GLsizeiptr>(instances.size() * sizeof(MeshInstance)),
                            instances.data(),
                            GL_STATIC_DRAW);
  const auto attribute = [](const GLuint location, const std::size_t offset) {
    glVertexAttribPointer(location, 3, GL_FLOAT, GL_FALSE, sizeof(MeshInstance), reinterpret_cast<void *>(offset));
    glEnableVertexAttribArray(location);
    glVertexAttribDivisor(location, 1);
  };
  attribute(3, offsetof(MeshInstance, offset));
  attribute(4, offsetof(MeshInstance, color));
  gp::gl::VertexArrayObject::unbind();
  instance_count_ = static_cast<GLsizei>(instances.size());
}

void Mesh::draw_instances() const {
  vao_.bind();
  glDrawElementsInstanced(GL_TRIANGLES, size_, GL_UNSIGNED_INT, nullptr, instance_count_);
}

void Mesh::draw_wireframe() const {
  vao_.bind();
  edge_buffer_.bind();
  glDrawElements(GL_LINES, edge_size_, GL_UNSIGNED_INT, nullptr);
  index_buffer_.bind();
}
} // namespace msc
