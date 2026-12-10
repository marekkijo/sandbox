#include "texture_object.hpp"

#include <stdexcept>

namespace gp::gl {
TextureObject::TextureObject(const GLenum target)
    : target_(target) {
  auto id = GLuint{};
  glGenTextures(1, &id);
  id_.reset(check_created(id, "texture object"));
}

GLuint TextureObject::id() const { return id_.get(); }

GLenum TextureObject::target() const { return target_; }

void TextureObject::bind() const { glBindTexture(target(), id()); }

void TextureObject::unbind() const { glBindTexture(target(), 0); }

void TextureObject::set_image(const GLint level,
                              const GLint internal_format,
                              const GLsizei width,
                              const GLsizei height,
                              const GLint border,
                              const GLenum format,
                              const GLenum type,
                              const void *data) const {
  glTexImage2D(target(), level, internal_format, width, height, border, format, type, data);
}

void TextureObject::set_sub_image(const GLint level,
                                  const GLint xoffset,
                                  const GLint yoffset,
                                  const GLsizei width,
                                  const GLsizei height,
                                  const GLenum format,
                                  const GLenum type,
                                  const void *data) const {
  glTexSubImage2D(target(), level, xoffset, yoffset, width, height, format, type, data);
}

void TextureObject::get_image([[maybe_unused]] const GLint level,
                              [[maybe_unused]] const GLenum format,
                              [[maybe_unused]] const GLenum type,
                              [[maybe_unused]] void *data) const {
#ifndef __EMSCRIPTEN__
  glGetTexImage(target(), level, format, type, data);
#else
  throw std::runtime_error("glGetTexImage is not available in Emscripten");
#endif
}

void TextureObject::set_parameter(const GLenum pname, const GLfloat param) const {
  glTexParameterf(target(), pname, param);
}

void TextureObject::set_parameter(const GLenum pname, const GLint param) const {
  glTexParameteri(target(), pname, param);
}

void TextureObject::set_parameter(const GLenum pname, const GLfloat *params) const {
  glTexParameterfv(target(), pname, params);
}

void TextureObject::set_parameter(const GLenum pname, const GLint *params) const {
  glTexParameteriv(target(), pname, params);
}

void TextureObject::set_parameter_I([[maybe_unused]] const GLenum pname, [[maybe_unused]] const GLint *params) const {
#ifndef __EMSCRIPTEN__
  glTexParameterIiv(target(), pname, params);
#else
  throw std::runtime_error("glTexParameterIiv is not available in Emscripten");
#endif
}

void TextureObject::set_parameter_I([[maybe_unused]] const GLenum pname, [[maybe_unused]] const GLuint *params) const {
#ifndef __EMSCRIPTEN__
  glTexParameterIuiv(target(), pname, params);
#else
  throw std::runtime_error("glTexParameterIuiv is not available in Emscripten");
#endif
}

void TextureObject::get_parameter(const GLenum pname, GLfloat *params) const {
  glGetTexParameterfv(target(), pname, params);
}

void TextureObject::get_parameter(const GLenum pname, GLint *params) const {
  glGetTexParameteriv(target(), pname, params);
}

void TextureObject::get_parameter_I([[maybe_unused]] const GLenum pname, [[maybe_unused]] GLint *params) const {
#ifndef __EMSCRIPTEN__
  glGetTexParameterIiv(target(), pname, params);
#else
  throw std::runtime_error("glGetTexParameterIiv is not available in Emscripten");
#endif
}

void TextureObject::get_parameter_I([[maybe_unused]] const GLenum pname, [[maybe_unused]] GLuint *params) const {
#ifndef __EMSCRIPTEN__
  glGetTexParameterIuiv(target(), pname, params);
#else
  throw std::runtime_error("glGetTexParameterIuiv is not available in Emscripten");
#endif
}
} // namespace gp::gl
