#include "motion_blur.hpp"

#include <gp/gl/shader.hpp>

#include <algorithm>
#include <memory>
#include <stdexcept>
#include <utility>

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

gp::gl::TextureObject
create_texture(const GLint internal_format, const GLenum type, const int width, const int height) {
  auto texture = gp::gl::TextureObject{GL_TEXTURE_2D};
  texture.bind();
  texture.set_image(0, internal_format, width, height, 0, GL_RGBA, type, nullptr);
  texture.set_parameter(GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  texture.set_parameter(GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  texture.set_parameter(GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  texture.set_parameter(GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  return texture;
}

bool attach(const gp::gl::Framebuffer &framebuffer, const gp::gl::TextureObject &texture) {
  framebuffer.bind();
  framebuffer.attach(GL_COLOR_ATTACHMENT0, texture);
  return framebuffer.is_complete();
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

void MotionBlur::begin(const int width, const int height) {
  if (!targets_ || width != width_ || height != height_) {
    resize(width, height);
  }
  targets_->frame_framebuffer.bind();
  glViewport(0, 0, width_, height_);
}

void MotionBlur::end(const float weight) {
  if (!targets_) {
    return;
  }
  glDisable(GL_DEPTH_TEST);
  glDisable(GL_CULL_FACE);
  program_->use();
  program_->set_uniform("image", 0);
  glActiveTexture(GL_TEXTURE0);
  vao_.bind();

  // history = history * (1 - weight) + frame * weight
  targets_->history_framebuffer.bind();
  if (clear_history_) {
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    clear_history_ = false;
  }
  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  targets_->frame_texture.bind();
  program_->set_uniform("weight", std::clamp(weight, 0.0f, 1.0f));
  glDrawArrays(GL_TRIANGLES, 0, 3);
  glDisable(GL_BLEND);

  gp::gl::Framebuffer::unbind();
  targets_->history_texture.bind();
  program_->set_uniform("weight", 1.0f);
  glDrawArrays(GL_TRIANGLES, 0, 3);

  glBindTexture(GL_TEXTURE_2D, 0);
  gp::gl::VertexArrayObject::unbind();
}

void MotionBlur::clear() { clear_history_ = true; }

void MotionBlur::resize(const int width, const int height) {
  targets_.reset();
  width_ = width;
  height_ = height;

  // A long blur adds a hundredth of each frame, which 8 bits per channel cannot hold: the accumulation buffer had
  // 16. Half floats do the same where the browser can draw into them (EXT_color_buffer_float or _half_float).
  auto targets = std::make_unique<Targets>(Targets{
      .frame_texture = create_texture(GL_RGBA8, GL_UNSIGNED_BYTE, width, height),
      .frame_depth = gp::gl::Renderbuffer{GL_DEPTH_COMPONENT24, width, height},
      .history_texture = create_texture(GL_RGBA16F, GL_HALF_FLOAT, width, height),
  });
  if (!attach(targets->frame_framebuffer, targets->frame_texture)) {
    throw std::runtime_error("Incomplete framebuffer");
  }
  targets->frame_framebuffer.attach(GL_DEPTH_ATTACHMENT, targets->frame_depth);

  if (!attach(targets->history_framebuffer, targets->history_texture)) {
    targets->history_texture = create_texture(GL_RGBA8, GL_UNSIGNED_BYTE, width, height);
    if (!attach(targets->history_framebuffer, targets->history_texture)) {
      throw std::runtime_error("Incomplete framebuffer");
    }
  }

  glBindTexture(GL_TEXTURE_2D, 0);
  gp::gl::Framebuffer::unbind();
  targets_ = std::move(targets);
  clear_history_ = true;
}
} // namespace retro
