#include "shape.hpp"

#include <cstddef>

namespace retro {
namespace {
constexpr auto position_location = GLuint{0};
constexpr auto normal_location = GLuint{1};
constexpr auto instance_color_location = GLuint{2};
constexpr auto instance_transform_location = GLuint{3}; // a mat4 takes four locations
} // namespace

Shape::Shape() {
  vao_.bind();

  vertex_buffer_.bind();
  glVertexAttribPointer(position_location,
                        3,
                        GL_FLOAT,
                        GL_FALSE,
                        sizeof(Vertex),
                        reinterpret_cast<void *>(offsetof(Vertex, position)));
  glEnableVertexAttribArray(position_location);
  glVertexAttribPointer(normal_location,
                        3,
                        GL_FLOAT,
                        GL_FALSE,
                        sizeof(Vertex),
                        reinterpret_cast<void *>(offsetof(Vertex, normal)));
  glEnableVertexAttribArray(normal_location);

  instance_buffer_.bind();
  glVertexAttribPointer(instance_color_location,
                        4,
                        GL_FLOAT,
                        GL_FALSE,
                        sizeof(Instance),
                        reinterpret_cast<void *>(offsetof(Instance, color)));
  glEnableVertexAttribArray(instance_color_location);
  glVertexAttribDivisor(instance_color_location, 1);
  for (auto column = GLuint{0}; column < 4; ++column) {
    const auto location = instance_transform_location + column;
    glVertexAttribPointer(location,
                          4,
                          GL_FLOAT,
                          GL_FALSE,
                          sizeof(Instance),
                          reinterpret_cast<void *>(offsetof(Instance, transform) + column * sizeof(glm::vec4)));
    glEnableVertexAttribArray(location);
    glVertexAttribDivisor(location, 1);
  }

  // A draw without instances reads the first one, so there always is one.
  const auto single = Instance{};
  instance_buffer_.set_data(sizeof(Instance), &single, GL_DYNAMIC_DRAW);

  gp::gl::VertexArrayObject::unbind();
}

Shape::Shape(const Vertices &vertices)
    : Shape{} {
  set(vertices);
}

void Shape::set(const Vertices &vertices) {
  vertex_buffer_.bind();
  vertex_buffer_.set_data(static_cast<GLsizeiptr>(vertices.size() * sizeof(Vertex)), vertices.data(), GL_STATIC_DRAW);
  if (static_cast<GLsizei>(vertices.size()) != size_) {
    edges_ready_ = false;
  }
  size_ = static_cast<GLsizei>(vertices.size());
}

void Shape::set_instances(const std::span<const Instance> instances) {
  instance_count_ = static_cast<GLsizei>(instances.size());
  if (instances.empty()) {
    return;
  }
  instance_buffer_.bind();
  instance_buffer_.set_data(static_cast<GLsizeiptr>(instances.size_bytes()), instances.data(), GL_DYNAMIC_DRAW);
}

GLsizei Shape::size() const { return size_; }

GLsizei Shape::instance_count() const { return instance_count_; }

void Shape::draw(const GLenum mode) const {
  if (size_ == 0) {
    return;
  }
  vao_.bind();
  glDrawArrays(mode, 0, size_);
}

void Shape::draw_instances(const GLenum mode) const {
  if (size_ == 0 || instance_count_ == 0) {
    return;
  }
  vao_.bind();
  glDrawArraysInstanced(mode, 0, size_, instance_count_);
}

void Shape::draw_edges() {
  prepare_edges();
  if (edge_size_ == 0) {
    return;
  }
  vao_.bind();
  glDrawElements(GL_LINES, edge_size_, GL_UNSIGNED_INT, nullptr);
}

void Shape::draw_edges_of_instances() {
  prepare_edges();
  if (edge_size_ == 0 || instance_count_ == 0) {
    return;
  }
  vao_.bind();
  glDrawElementsInstanced(GL_LINES, edge_size_, GL_UNSIGNED_INT, nullptr, instance_count_);
}

void Shape::prepare_edges() {
  if (edges_ready_) {
    return;
  }
  // The vertices are a plain list of triangles, so the edges follow from their number alone.
  auto indices = std::vector<GLuint>{};
  const auto triangles = static_cast<GLuint>(size_) / 3u;
  indices.reserve(triangles * 6u);
  for (auto triangle = GLuint{0}; triangle < triangles; ++triangle) {
    const auto first = triangle * 3u;
    for (const auto offset : {0u, 1u, 1u, 2u, 2u, 0u}) {
      indices.push_back(first + offset);
    }
  }
  vao_.bind();
  edge_buffer_.bind();
  edge_buffer_.set_data(static_cast<GLsizeiptr>(indices.size() * sizeof(GLuint)), indices.data(), GL_STATIC_DRAW);
  edge_size_ = static_cast<GLsizei>(indices.size());
  edges_ready_ = true;
}
} // namespace retro
