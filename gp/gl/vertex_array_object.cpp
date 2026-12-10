#include "vertex_array_object.hpp"

namespace gp::gl {
VertexArrayObject::VertexArrayObject() {
  auto id = GLuint{};
  glGenVertexArrays(1, &id);
  id_.reset(check_created(id, "vertex array object"));
}

GLuint VertexArrayObject::id() const { return id_.get(); }

void VertexArrayObject::bind() const { glBindVertexArray(id()); }

void VertexArrayObject::unbind() { glBindVertexArray(0); }
} // namespace gp::gl
