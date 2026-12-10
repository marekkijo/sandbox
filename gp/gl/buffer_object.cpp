#include "buffer_object.hpp"

#include <stdexcept>

namespace gp::gl {
BufferObject::BufferObject(const GLenum target)
    : target_(target) {
  auto id = GLuint{};
  glGenBuffers(1, &id);
  id_.reset(check_created(id, "buffer object"));
}

GLuint BufferObject::id() const { return id_.get(); }

GLenum BufferObject::target() const { return target_; }

void BufferObject::bind() const { glBindBuffer(target(), id()); }

void BufferObject::unbind() const { glBindBuffer(target(), 0); }

void BufferObject::set_data(const GLsizeiptr size, const void *data, const GLenum usage) const {
  glBufferData(target(), size, data, usage);
}

void BufferObject::set_sub_data(const GLintptr offset, const GLsizeiptr size, const void *data) const {
  glBufferSubData(target(), offset, size, data);
}

void BufferObject::get_sub_data([[maybe_unused]] const GLintptr offset,
                                [[maybe_unused]] const GLsizeiptr size,
                                [[maybe_unused]] void *data) const {
#ifndef __EMSCRIPTEN__
  glGetBufferSubData(target(), offset, size, data);
#else
  throw std::runtime_error("glGetBufferSubData is not available in Emscripten");
#endif
}

void *BufferObject::map([[maybe_unused]] const GLenum access) const {
#ifndef __EMSCRIPTEN__
  return glMapBuffer(target(), access);
#else
  throw std::runtime_error("glMapBuffer is not available in Emscripten");
#endif
}

void *BufferObject::map_range(const GLintptr offset, const GLsizeiptr length, const GLbitfield access) const {
  return glMapBufferRange(target(), offset, length, access);
}

void BufferObject::flush_mapped_range(const GLintptr offset, const GLsizeiptr length) const {
  glFlushMappedBufferRange(target(), offset, length);
}

void BufferObject::unmap() const { glUnmapBuffer(target()); }

void BufferObject::get_parameter(const GLenum value, GLint *data) const {
  glGetBufferParameteriv(target(), value, data);
}

void BufferObject::get_parameter(const GLenum value, GLint64 *data) const {
  glGetBufferParameteri64v(target(), value, data);
}
} // namespace gp::gl
