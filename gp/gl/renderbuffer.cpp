#include "renderbuffer.hpp"

namespace gp::gl {
Renderbuffer::Renderbuffer() {
  auto id = GLuint{};
  glGenRenderbuffers(1, &id);
  id_.reset(check_created(id, "renderbuffer"));
}

Renderbuffer::Renderbuffer(const GLenum internal_format, const GLsizei width, const GLsizei height)
    : Renderbuffer() {
  bind();
  set_storage(internal_format, width, height);
  unbind();
}

GLuint Renderbuffer::id() const { return id_.get(); }

void Renderbuffer::bind() const { glBindRenderbuffer(GL_RENDERBUFFER, id()); }

void Renderbuffer::unbind() { glBindRenderbuffer(GL_RENDERBUFFER, 0); }

void Renderbuffer::set_storage(const GLenum internal_format, const GLsizei width, const GLsizei height) const {
  glRenderbufferStorage(GL_RENDERBUFFER, internal_format, width, height);
}

void Renderbuffer::set_storage_multisample(const GLsizei samples,
                                           const GLenum internal_format,
                                           const GLsizei width,
                                           const GLsizei height) const {
  glRenderbufferStorageMultisample(GL_RENDERBUFFER, samples, internal_format, width, height);
}
} // namespace gp::gl
