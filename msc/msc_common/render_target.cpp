#include "render_target.hpp"

#include <array>
#include <stdexcept>

namespace msc {
namespace {
std::array<GLint, 4> saved_viewport{};
GLint saved_framebuffer{};
bool inside_target{};
} // namespace

RenderTarget::RenderTarget(const int width, const int height, const GLint filter)
    : width_{width}
    , height_{height}
    , depth_buffer_{GL_DEPTH_COMPONENT24, width, height} {
  texture_.bind();
  texture_.set_image(0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
  texture_.set_parameter(GL_TEXTURE_MIN_FILTER, filter);
  texture_.set_parameter(GL_TEXTURE_MAG_FILTER, filter);
  texture_.set_parameter(GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  texture_.set_parameter(GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  texture_.unbind();

  GLint previous{};
  glGetIntegerv(GL_FRAMEBUFFER_BINDING, &previous);
  framebuffer_.bind();
  framebuffer_.attach(GL_COLOR_ATTACHMENT0, texture_);
  framebuffer_.attach(GL_DEPTH_ATTACHMENT, depth_buffer_);
  const auto complete = framebuffer_.is_complete();
  glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(previous));
  if (!complete) {
    throw std::runtime_error("Incomplete framebuffer");
  }
}

void RenderTarget::bind() const {
  // Save the window framebuffer and viewport only when coming from it, so targets can be chained.
  if (!inside_target) {
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &saved_framebuffer);
    glGetIntegerv(GL_VIEWPORT, saved_viewport.data());
    inside_target = true;
  }
  framebuffer_.bind();
  glViewport(0, 0, width_, height_);
}

void RenderTarget::bind_texture(const GLuint unit) const {
  glActiveTexture(GL_TEXTURE0 + unit);
  texture_.bind();
}

int RenderTarget::width() const { return width_; }

int RenderTarget::height() const { return height_; }

void RenderTarget::unbind() {
  inside_target = false;
  glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(saved_framebuffer));
  glViewport(saved_viewport[0], saved_viewport[1], saved_viewport[2], saved_viewport[3]);
}
} // namespace msc
