#include "framebuffer.hpp"

#include <gp/gl/renderbuffer.hpp>
#include <gp/gl/texture_object.hpp>

namespace gp::gl {
Framebuffer::Framebuffer() {
  auto id = GLuint{};
  glGenFramebuffers(1, &id);
  id_.reset(check_created(id, "framebuffer"));
}

GLuint Framebuffer::id() const { return id_.get(); }

void Framebuffer::bind(const GLenum target) const { glBindFramebuffer(target, id()); }

void Framebuffer::unbind(const GLenum target) { glBindFramebuffer(target, 0); }

void Framebuffer::attach(const GLenum attachment,
                         const TextureObject &texture,
                         const GLint level,
                         const GLenum target) const {
  glFramebufferTexture2D(target, attachment, texture.target(), texture.id(), level);
}

void Framebuffer::attach(const GLenum attachment, const Renderbuffer &renderbuffer, const GLenum target) const {
  glFramebufferRenderbuffer(target, attachment, GL_RENDERBUFFER, renderbuffer.id());
}

void Framebuffer::detach(const GLenum attachment, const GLenum target) const {
  glFramebufferRenderbuffer(target, attachment, GL_RENDERBUFFER, 0);
}

GLenum Framebuffer::status(const GLenum target) const { return glCheckFramebufferStatus(target); }

bool Framebuffer::is_complete(const GLenum target) const { return status(target) == GL_FRAMEBUFFER_COMPLETE; }
} // namespace gp::gl
