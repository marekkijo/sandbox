#include "sampler.hpp"

namespace gp::gl {
Sampler::Sampler() {
  auto id = GLuint{};
  glGenSamplers(1, &id);
  id_.reset(check_created(id, "sampler"));
}

GLuint Sampler::id() const { return id_.get(); }

void Sampler::bind(const GLuint unit) const { glBindSampler(unit, id()); }

void Sampler::unbind(const GLuint unit) { glBindSampler(unit, 0); }

void Sampler::set_parameter(const GLenum pname, const GLint param) const { glSamplerParameteri(id(), pname, param); }

void Sampler::set_parameter(const GLenum pname, const GLfloat param) const { glSamplerParameterf(id(), pname, param); }

void Sampler::set_parameter(const GLenum pname, const GLint *params) const {
  glSamplerParameteriv(id(), pname, params);
}

void Sampler::set_parameter(const GLenum pname, const GLfloat *params) const {
  glSamplerParameterfv(id(), pname, params);
}

void Sampler::set_filter_and_wrap(const GLint min_filter, const GLint mag_filter, const GLint wrap) const {
  set_parameter(GL_TEXTURE_MIN_FILTER, min_filter);
  set_parameter(GL_TEXTURE_MAG_FILTER, mag_filter);
  set_parameter(GL_TEXTURE_WRAP_S, wrap);
  set_parameter(GL_TEXTURE_WRAP_T, wrap);
}
} // namespace gp::gl
