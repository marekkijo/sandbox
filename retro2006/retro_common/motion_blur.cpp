#include "motion_blur.hpp"

#include <gp/gl/shader.hpp>

#include <algorithm>
#include <stdexcept>

namespace retro {
namespace {
// One triangle that covers the whole screen, made from the vertex number alone.
constexpr auto vertex_shader_code = R"glsl(
out vec2 tex_coord;

void main() {
  vec2 corner = vec2(float((gl_VertexID << 1) & 2), float(gl_VertexID & 2));
  tex_coord = corner;
  gl_Position = vec4(corner * 2.0 - 1.0, 0.0, 1.0);
}
)glsl";

constexpr auto fragment_shader_code = R"glsl(
#ifdef GL_ES
precision highp float;
#endif

uniform sampler2D image;
uniform float weight;

in vec2 tex_coord;

out vec4 frag_color;

void main() { frag_color = vec4(texture(image, tex_coord).rgb, weight); }
)glsl";

GLuint create_texture(const GLint internal_format, const GLenum type, const int width, const int height) {
  auto texture = GLuint{};
  glGenTextures(1, &texture);
  glBindTexture(GL_TEXTURE_2D, texture);
  glTexImage2D(GL_TEXTURE_2D, 0, internal_format, width, height, 0, GL_RGBA, type, nullptr);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  return texture;
}

bool attach(const GLuint framebuffer, const GLuint texture) {
  glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture, 0);
  return glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
}
} // namespace

MotionBlur::MotionBlur() {
  const auto vertex_shader = gp::gl::Shader{GL_VERTEX_SHADER, vertex_shader_code};
  const auto fragment_shader = gp::gl::Shader{GL_FRAGMENT_SHADER, fragment_shader_code};
  program_ = std::make_unique<gp::gl::ShaderProgram>();
  program_->attach_shader(vertex_shader.id());
  program_->attach_shader(fragment_shader.id());
  program_->link();
  program_->detach_shader(vertex_shader.id());
  program_->detach_shader(fragment_shader.id());
}

MotionBlur::~MotionBlur() { release(); }

void MotionBlur::begin(const int width, const int height) {
  if (width != width_ || height != height_) {
    resize(width, height);
  }
  glBindFramebuffer(GL_FRAMEBUFFER, frame_framebuffer_);
  glViewport(0, 0, width_, height_);
}

void MotionBlur::end(const float weight) {
  glDisable(GL_DEPTH_TEST);
  glDisable(GL_CULL_FACE);
  program_->use();
  program_->set_uniform("image", 0);
  glActiveTexture(GL_TEXTURE0);
  vao_.bind();

  // history = history * (1 - weight) + frame * weight
  glBindFramebuffer(GL_FRAMEBUFFER, history_framebuffer_);
  if (clear_history_) {
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    clear_history_ = false;
  }
  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  glBindTexture(GL_TEXTURE_2D, frame_texture_);
  program_->set_uniform("weight", std::clamp(weight, 0.0f, 1.0f));
  glDrawArrays(GL_TRIANGLES, 0, 3);
  glDisable(GL_BLEND);

  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  glBindTexture(GL_TEXTURE_2D, history_texture_);
  program_->set_uniform("weight", 1.0f);
  glDrawArrays(GL_TRIANGLES, 0, 3);

  glBindTexture(GL_TEXTURE_2D, 0);
  gp::gl::VertexArrayObject::unbind();
}

void MotionBlur::clear() { clear_history_ = true; }

void MotionBlur::resize(const int width, const int height) {
  release();
  width_ = width;
  height_ = height;

  frame_texture_ = create_texture(GL_RGBA8, GL_UNSIGNED_BYTE, width, height);
  glGenRenderbuffers(1, &frame_depth_);
  glBindRenderbuffer(GL_RENDERBUFFER, frame_depth_);
  glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, width, height);
  glBindRenderbuffer(GL_RENDERBUFFER, 0);
  glGenFramebuffers(1, &frame_framebuffer_);
  if (!attach(frame_framebuffer_, frame_texture_)) {
    throw std::runtime_error("Incomplete framebuffer");
  }
  glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, frame_depth_);

  // A long blur adds a hundredth of each frame, which 8 bits per channel cannot hold: the accumulation buffer had
  // 16. Half floats do the same where the browser can draw into them (EXT_color_buffer_float or _half_float).
  glGenFramebuffers(1, &history_framebuffer_);
  history_texture_ = create_texture(GL_RGBA16F, GL_HALF_FLOAT, width, height);
  if (!attach(history_framebuffer_, history_texture_)) {
    glDeleteTextures(1, &history_texture_);
    history_texture_ = create_texture(GL_RGBA8, GL_UNSIGNED_BYTE, width, height);
    if (!attach(history_framebuffer_, history_texture_)) {
      throw std::runtime_error("Incomplete framebuffer");
    }
  }

  glBindTexture(GL_TEXTURE_2D, 0);
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  clear_history_ = true;
}

void MotionBlur::release() {
  glDeleteFramebuffers(1, &frame_framebuffer_);
  glDeleteFramebuffers(1, &history_framebuffer_);
  glDeleteRenderbuffers(1, &frame_depth_);
  glDeleteTextures(1, &frame_texture_);
  glDeleteTextures(1, &history_texture_);
  frame_framebuffer_ = 0;
  history_framebuffer_ = 0;
  frame_depth_ = 0;
  frame_texture_ = 0;
  history_texture_ = 0;
}
} // namespace retro
