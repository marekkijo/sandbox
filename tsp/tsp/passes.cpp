#include "passes.hpp"

#include <gp/gl/gl.hpp>
#include <gp/gl/misc.hpp>

#include <algorithm>

namespace tsp {
namespace {
// One triangle over the whole window.
constexpr auto fullscreen_vertex_shader = R"glsl(
out vec2 uv;

void main() {
  vec2 p = vec2(float((gl_VertexID << 1) & 2), float(gl_VertexID & 2));
  uv = p;
  gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0);
}
)glsl";

// The point of the plane z = 0 or of the unit sphere seen at a point of the window, as in pick() of the scene.
constexpr auto surface_functions = R"glsl(
bool surface_point(mat4 inverse_view_projection, vec2 ndc, int sphere, out vec3 point, out vec3 direction) {
  vec4 near_point = inverse_view_projection * vec4(ndc, -1.0, 1.0);
  vec4 far_point = inverse_view_projection * vec4(ndc, 1.0, 1.0);
  vec3 origin = near_point.xyz / near_point.w;
  direction = normalize(far_point.xyz / far_point.w - origin);
  if (sphere == 0) {
    point = vec3(origin.xy, 0.0);
    return true;
  }
  float b = dot(origin, direction);
  float c = dot(origin, origin) - 1.0;
  float discriminant = b * b - c;
  if (discriminant < 0.0) {
    return false;
  }
  point = origin + direction * (-b - sqrt(discriminant));
  return true;
}
)glsl";

constexpr auto fade_fragment_shader_main = R"glsl(
uniform sampler2D previous;
uniform mat4 inverse_view_projection;
uniform mat4 previous_view_projection;
uniform int sphere;
uniform float keep;
uniform float floor_value;

in vec2 uv;

out vec4 frag_color;

void main() {
  // Where this point of the surface was in the last frame: the trails stay on the plane or the sphere as it turns.
  vec3 point;
  vec3 direction;
  if (!surface_point(inverse_view_projection, uv * 2.0 - 1.0, sphere, point, direction)) {
    frag_color = vec4(0.0);
    return;
  }
  vec4 clip = previous_view_projection * vec4(point, 1.0);
  vec2 before = clip.xy / clip.w * 0.5 + 0.5;
  if (any(lessThan(before, vec2(0.0))) || any(greaterThan(before, vec2(1.0)))) {
    frag_color = vec4(0.0);
    return;
  }
  frag_color = max(texture(previous, before) * keep - floor_value, vec4(0.0));
}
)glsl";

constexpr auto draw_fragment_shader = R"glsl(
#ifdef GL_ES
precision highp float;
#endif

uniform sampler2D trails;
uniform vec3 stop_0;
uniform vec3 stop_1;
uniform vec3 stop_2;
uniform int own_colors;
uniform float brightness;

in vec2 uv;

out vec4 frag_color;

void main() {
  vec4 value = texture(trails, uv);
  float heat = value.a;
  if (heat < 0.01) {
    discard;
  }
  // The heat falls to 1% over the length of the trail, so its logarithm runs evenly in time: t from 1, new, to 0.
  float t = clamp(1.0 + log(heat) / 4.60517, 0.0, 1.0);
  vec3 color;
  if (own_colors == 1) {
    color = value.rgb / heat * t;
  } else if (t > 0.6667) {
    color = mix(stop_1, stop_0, (t - 0.6667) * 3.0);
  } else if (t > 0.3333) {
    color = mix(stop_2, stop_1, (t - 0.3333) * 3.0);
  } else {
    color = stop_2 * t * 3.0;
  }
  color *= brightness;
  frag_color = vec4(color, clamp(max(color.r, max(color.g, color.b)), 0.0, 1.0));
}
)glsl";

constexpr auto background_fragment_shader = R"glsl(
#ifdef GL_ES
precision highp float;
#endif

uniform int kind;

in vec2 uv;

out vec4 frag_color;

void main() {
  vec3 color = vec3(0.0);
  if (kind == 1) {
    color = mix(vec3(0.0, 0.0, 0.01), vec3(0.03, 0.05, 0.13), uv.y * uv.y);
  } else if (kind == 2) {
    float r = length(uv - 0.5) * 1.4;
    color = mix(vec3(0.11, 0.03, 0.16), vec3(0.0), smoothstep(0.0, 1.0, r));
  }
  frag_color = vec4(color, 1.0);
}
)glsl";

constexpr auto globe_fragment_shader_main = R"glsl(
uniform mat4 inverse_view_projection;
uniform vec3 eye;

in vec2 uv;

out vec4 frag_color;

void main() {
  vec3 point;
  vec3 direction;
  if (!surface_point(inverse_view_projection, uv * 2.0 - 1.0, 1, point, direction)) {
    discard;
  }
  vec3 normal = normalize(point);
  vec3 light = normalize(eye + vec3(-1.5, 2.0, 0.0));
  float diffuse = max(dot(normal, light), 0.0);
  float rim = pow(1.0 - max(dot(normal, -direction), 0.0), 3.0);
  vec3 color = vec3(0.02, 0.03, 0.08) + vec3(0.05, 0.08, 0.2) * diffuse + vec3(0.25, 0.35, 0.9) * rim;
  frag_color = vec4(color, 1.0);
}
)glsl";

std::string fragment(const char *main) {
  return std::string{"#ifdef GL_ES\nprecision highp float;\n#endif\n"} + surface_functions + main;
}

gp::gl::TextureObject make_texture(const GLint internal_format, const GLenum type, const int width, const int height) {
  auto texture = gp::gl::TextureObject{GL_TEXTURE_2D};
  texture.bind();
  texture.set_image(0, internal_format, width, height, 0, GL_RGBA, type, nullptr);
  texture.set_parameter(GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  texture.set_parameter(GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  texture.set_parameter(GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  texture.set_parameter(GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  return texture;
}
} // namespace

void Trails::setup() {
  fade_program_ =
      gp::gl::create_shader_program_from_source(fullscreen_vertex_shader, fragment(fade_fragment_shader_main));
  draw_program_ = gp::gl::create_shader_program_from_source(fullscreen_vertex_shader, draw_fragment_shader);
  vao_ = std::make_unique<gp::gl::VertexArrayObject>();
  width_ = 0;
  height_ = 0;
}

void Trails::teardown() {
  framebuffers_ = {};
  textures_ = {};
  vao_.reset();
  draw_program_.reset();
  fade_program_.reset();
}

void Trails::clear() { clear_ = true; }

void Trails::resize(const int width, const int height) {
  width_ = width;
  height_ = height;
  for (auto i = 0; i < 2; ++i) {
    auto &framebuffer = framebuffers_[static_cast<std::size_t>(i)];
    auto &texture = textures_[static_cast<std::size_t>(i)];
    framebuffer = std::make_unique<gp::gl::Framebuffer>();
    // Half floats fade smoothly to nothing; bytes, where those cannot be drawn into, need a floor to get there.
    texture = make_texture(GL_RGBA16F, GL_HALF_FLOAT, width, height);
    framebuffer->bind();
    framebuffer->attach(GL_COLOR_ATTACHMENT0, *texture);
    bytes_ = !framebuffer->is_complete();
    if (bytes_) {
      texture = make_texture(GL_RGBA8, GL_UNSIGNED_BYTE, width, height);
      framebuffer->attach(GL_COLOR_ATTACHMENT0, *texture);
    }
  }
  gp::gl::Framebuffer::unbind();
  clear_ = true;
}

void Trails::begin(const int width,
                   const int height,
                   const float keep,
                   const glm::mat4 &view_projection,
                   const glm::mat4 &previous_view_projection,
                   const bool sphere) {
  if (width != width_ || height != height_ || !framebuffers_[0]) {
    resize(std::max(width, 1), std::max(height, 1));
  }
  glViewport(0, 0, width_, height_);
  glDisable(GL_BLEND);
  if (clear_) {
    clear_ = false;
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    for (const auto &framebuffer : framebuffers_) {
      framebuffer->bind();
      glClear(GL_COLOR_BUFFER_BIT);
    }
  }
  const auto next = 1 - current_;
  framebuffers_[static_cast<std::size_t>(next)]->bind();
  fade_program_->use();
  fade_program_->set_uniform("previous", 0);
  fade_program_->set_uniform("inverse_view_projection", glm::inverse(view_projection));
  fade_program_->set_uniform("previous_view_projection", previous_view_projection);
  fade_program_->set_uniform("sphere", sphere ? 1 : 0);
  fade_program_->set_uniform("keep", keep);
  fade_program_->set_uniform("floor_value", bytes_ ? 1.5f / 255.0f : 0.0002f);
  glActiveTexture(GL_TEXTURE0);
  textures_[static_cast<std::size_t>(current_)]->bind();
  vao_->bind();
  glDrawArrays(GL_TRIANGLES, 0, 3);
  glBindTexture(GL_TEXTURE_2D, 0);
  current_ = next;

  // The new lines and dots, brighter than what was there.
  glEnable(GL_BLEND);
  glBlendEquation(GL_MAX);
}

void Trails::end() {
  glBlendEquation(GL_FUNC_ADD);
  gp::gl::Framebuffer::unbind();
  glViewport(0, 0, width_, height_);
}

void Trails::draw(const Ramp &ramp, const float brightness) const {
  if (!framebuffers_[0]) {
    return;
  }
  draw_program_->use();
  draw_program_->set_uniform("trails", 0);
  draw_program_->set_uniform("stop_0", ramp.stops[0]);
  draw_program_->set_uniform("stop_1", ramp.stops[1]);
  draw_program_->set_uniform("stop_2", ramp.stops[2]);
  draw_program_->set_uniform("own_colors", ramp.own_colors ? 1 : 0);
  draw_program_->set_uniform("brightness", brightness);
  glActiveTexture(GL_TEXTURE0);
  textures_[static_cast<std::size_t>(current_)]->bind();
  vao_->bind();
  glDrawArrays(GL_TRIANGLES, 0, 3);
  glBindTexture(GL_TEXTURE_2D, 0);
}

void Backdrop::setup() {
  background_program_ = gp::gl::create_shader_program_from_source(fullscreen_vertex_shader, background_fragment_shader);
  globe_program_ =
      gp::gl::create_shader_program_from_source(fullscreen_vertex_shader, fragment(globe_fragment_shader_main));
  vao_ = std::make_unique<gp::gl::VertexArrayObject>();
}

void Backdrop::teardown() {
  vao_.reset();
  globe_program_.reset();
  background_program_.reset();
}

void Backdrop::background(const int kind) const {
  if (kind == 0) {
    return;
  }
  background_program_->use();
  background_program_->set_uniform("kind", kind);
  vao_->bind();
  glDrawArrays(GL_TRIANGLES, 0, 3);
}

void Backdrop::globe(const glm::mat4 &view_projection, const glm::vec3 &eye) const {
  globe_program_->use();
  globe_program_->set_uniform("inverse_view_projection", glm::inverse(view_projection));
  globe_program_->set_uniform("eye", eye);
  vao_->bind();
  glDrawArrays(GL_TRIANGLES, 0, 3);
}
} // namespace tsp
