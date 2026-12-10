#include "renderer.hpp"

#include <gp/gl/misc.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <utility>

namespace glow {
namespace {
constexpr auto particle_vertex_shader = R"glsl(
layout(location = 0) in vec2 corner;
layout(location = 1) in vec4 position_size;
layout(location = 2) in vec4 color;

uniform mat4 view;
uniform mat4 projection;

out vec2 sprite_coord;
out vec4 sprite_color;

void main() {
  // A square that faces the camera, as large as the particle.
  vec4 eye = view * vec4(position_size.xyz, 1.0);
  eye.xy += corner * position_size.w;
  gl_Position = projection * eye;
  sprite_coord = corner;
  sprite_color = color;
}
)glsl";

constexpr auto particle_fragment_shader = R"glsl(
#ifdef GL_ES
precision highp float;
#endif

uniform int sprite;
uniform int blending;
uniform float sharpness;
uniform float intensity;

in vec2 sprite_coord;
in vec4 sprite_color;

out vec4 frag_color;

float rays(vec2 p, float across, float along) {
  return exp(-abs(p.x) * across) * exp(-abs(p.y) * along) + exp(-abs(p.y) * across) * exp(-abs(p.x) * along);
}

float shape(vec2 p) {
  float r = length(p);
  if (sprite == 0) { // gaussian: the blurred sprite of 2007
    return exp(-r * r * 4.0 * sharpness);
  }
  if (sprite == 1) { // soft ring
    float d = (r - 0.6) * 6.0 * sharpness;
    return max(exp(-d * d), 0.6 * exp(-r * r * 30.0)) * (1.0 - smoothstep(0.9, 1.0, r));
  }
  if (sprite == 2) { // star with rays
    vec2 q = vec2(p.x + p.y, p.x - p.y) * 0.7071;
    float core = exp(-r * r * 12.0 * sharpness);
    float star = core + rays(p, 40.0 * sharpness, 3.0) + 0.5 * rays(q, 50.0 * sharpness, 5.0);
    return clamp(star, 0.0, 1.0) * (1.0 - smoothstep(0.8, 1.0, r));
  }
  if (sprite == 3) { // bokeh: a hexagon of a lens aperture, brighter at the rim
    vec2 a = abs(p);
    float h = max(a.x * 0.866025 + a.y * 0.5, a.y);
    float softness = 0.15 / sharpness;
    float inside = 1.0 - smoothstep(0.8 - softness, 0.8, h);
    float rim = smoothstep(0.5, 0.8, h) * inside;
    return inside * 0.55 + rim * 0.45;
  }
  // a hard dot
  return 1.0 - smoothstep(0.45, 0.45 + 0.05 / sharpness, r);
}

void main() {
  float a = shape(sprite_coord) * sprite_color.a;
  if (a < 0.002) {
    discard;
  }
  vec3 c = sprite_color.rgb * intensity;
  if (blending == 0 || blending == 4) {        // additive, HDR: ONE, ONE
    frag_color = vec4(c * a, a);
  } else if (blending == 1) {                  // screen: ONE, ONE_MINUS_SRC_COLOR
    frag_color = vec4(min(c * a, vec3(1.0)), a);
  } else if (blending == 2) {                  // alpha: SRC_ALPHA, ONE_MINUS_SRC_ALPHA
    frag_color = vec4(min(c, vec3(1.0)), a);
  } else {                                     // multiply: DST_COLOR, ZERO
    frag_color = vec4(1.0 - a * (1.0 - min(c, vec3(1.0))), 1.0);
  }
}
)glsl";

// One triangle that covers the whole screen, made from the vertex number alone.
constexpr auto fullscreen_vertex_shader = R"glsl(
out vec2 tex_coord;

void main() {
  vec2 corner = vec2(float((gl_VertexID << 1) & 2), float(gl_VertexID & 2));
  tex_coord = corner;
  gl_Position = vec4(corner * 2.0 - 1.0, 0.0, 1.0);
}
)glsl";

constexpr auto fade_fragment_shader = R"glsl(
#ifdef GL_ES
precision highp float;
#endif

uniform vec4 color;

out vec4 frag_color;

void main() { frag_color = color; }
)glsl";

constexpr auto bright_fragment_shader = R"glsl(
#ifdef GL_ES
precision highp float;
#endif

uniform sampler2D image;
uniform float threshold;

in vec2 tex_coord;

out vec4 frag_color;

void main() {
  vec3 c = texture(image, tex_coord).rgb;
  float brightness = max(c.r, max(c.g, c.b));
  float kept = max(brightness - threshold, 0.0) / max(brightness, 1e-4);
  frag_color = vec4(c * kept, 1.0);
}
)glsl";

constexpr auto blur_fragment_shader = R"glsl(
#ifdef GL_ES
precision highp float;
#endif

uniform sampler2D image;
uniform vec2 direction; // a texel along the axis, times the radius

in vec2 tex_coord;

out vec4 frag_color;

void main() {
  // Nine taps of a gaussian in five reads, with linear filtering between them.
  vec3 c = texture(image, tex_coord).rgb * 0.2270270;
  c += texture(image, tex_coord + direction * 1.3846154).rgb * 0.3162162;
  c += texture(image, tex_coord - direction * 1.3846154).rgb * 0.3162162;
  c += texture(image, tex_coord + direction * 3.2307692).rgb * 0.0702703;
  c += texture(image, tex_coord - direction * 3.2307692).rgb * 0.0702703;
  frag_color = vec4(c, 1.0);
}
)glsl";

constexpr auto composite_fragment_shader = R"glsl(
#ifdef GL_ES
precision highp float;
#endif

uniform sampler2D scene;
uniform sampler2D bloom;
uniform float bloom_strength;
uniform int tone_map;
uniform float exposure;

in vec2 tex_coord;

out vec4 frag_color;

vec3 aces(vec3 x) {
  // The fit of the ACES curve by Krzysztof Narkowicz.
  return clamp((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14), 0.0, 1.0);
}

void main() {
  vec3 c = texture(scene, tex_coord).rgb + texture(bloom, tex_coord).rgb * bloom_strength;
  if (tone_map == 1) {
    c = aces(c * exposure);
  }
  frag_color = vec4(clamp(c, 0.0, 1.0), 1.0);
}
)glsl";

constexpr auto text_vertex_shader = R"glsl(
layout(location = 0) in vec2 corner;
layout(location = 1) in vec4 rect; // x, y, width, height in pixels from the top left

uniform vec2 viewport;

void main() {
  vec2 pixel = rect.xy + corner * rect.zw;
  gl_Position = vec4(pixel.x / viewport.x * 2.0 - 1.0, 1.0 - pixel.y / viewport.y * 2.0, 0.0, 1.0);
}
)glsl";

constexpr auto text_fragment_shader = R"glsl(
#ifdef GL_ES
precision highp float;
#endif

uniform vec4 color;

out vec4 frag_color;

void main() { frag_color = color; }
)glsl";

// 3 by 5 glyphs, a row per 3 bits from the top.
struct Glyph {
  char character;
  std::array<unsigned char, 5> rows;
};

constexpr std::array<Glyph, 18> glyphs = {
    {
     {'0', {7, 5, 5, 5, 7}},
     {'1', {2, 6, 2, 2, 7}},
     {'2', {7, 1, 7, 4, 7}},
     {'3', {7, 1, 7, 1, 7}},
     {'4', {5, 5, 7, 1, 1}},
     {'5', {7, 4, 7, 1, 7}},
     {'6', {7, 4, 7, 5, 7}},
     {'7', {7, 1, 1, 2, 2}},
     {'8', {7, 5, 7, 5, 7}},
     {'9', {7, 5, 7, 1, 7}},
     {'F', {7, 4, 6, 4, 4}},
     {'P', {7, 5, 7, 4, 4}},
     {'S', {7, 4, 7, 1, 7}},
     {'M', {5, 7, 7, 5, 5}},
     {'X', {5, 5, 2, 5, 5}},
     {'.', {0, 0, 0, 0, 2}},
     {':', {0, 2, 0, 2, 0}},
     {'/', {1, 1, 2, 4, 4}},
     }
};

gp::gl::TextureObject
create_texture(const GLint internal_format, const GLenum type, const int width, const int height) {
  auto texture = gp::gl::TextureObject{GL_TEXTURE_2D};
  texture.bind();
  texture.set_image(0, internal_format, width, height, 0, GL_RGBA, type, nullptr);
  texture.set_parameter(GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  texture.set_parameter(GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  texture.set_parameter(GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  texture.set_parameter(GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  return texture;
}

bool attach(const gp::gl::Framebuffer &framebuffer, const gp::gl::TextureObject &texture) {
  framebuffer.bind();
  framebuffer.attach(GL_COLOR_ATTACHMENT0, texture);
  return framebuffer.is_complete();
}

/**
 * @brief A texture the framebuffer can draw into: half floats, which keep values above 1 for the HDR mode and the
 * faint ends of the trails, where the browser can draw into them; 8 bits otherwise.
 */
void attach_color(gp::gl::Framebuffer &framebuffer, gp::gl::TextureObject &texture, const int width, const int height) {
  texture = create_texture(GL_RGBA16F, GL_HALF_FLOAT, width, height);
  if (!attach(framebuffer, texture)) {
    texture = create_texture(GL_RGBA8, GL_UNSIGNED_BYTE, width, height);
    if (!attach(framebuffer, texture)) {
      throw std::runtime_error("Incomplete framebuffer");
    }
  }
}
} // namespace

Renderer::Renderer() {
  particle_program_ = gp::gl::create_shader_program_from_source(particle_vertex_shader, particle_fragment_shader);
  fade_program_ = gp::gl::create_shader_program_from_source(fullscreen_vertex_shader, fade_fragment_shader);
  bright_program_ = gp::gl::create_shader_program_from_source(fullscreen_vertex_shader, bright_fragment_shader);
  blur_program_ = gp::gl::create_shader_program_from_source(fullscreen_vertex_shader, blur_fragment_shader);
  composite_program_ = gp::gl::create_shader_program_from_source(fullscreen_vertex_shader, composite_fragment_shader);
  text_program_ = gp::gl::create_shader_program_from_source(text_vertex_shader, text_fragment_shader);

  constexpr auto corners = std::array<float, 8>{-1.0f, -1.0f, 1.0f, -1.0f, -1.0f, 1.0f, 1.0f, 1.0f};
  constexpr auto unit_corners = std::array<float, 8>{0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f};

  particle_vao_.bind();
  corner_buffer_.bind();
  corner_buffer_.set_data(sizeof(corners), corners.data(), GL_STATIC_DRAW);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, nullptr);
  instance_buffer_.bind();
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(Instance), nullptr);
  glVertexAttribDivisor(1, 1);
  glEnableVertexAttribArray(2);
  glVertexAttribPointer(2,
                        4,
                        GL_FLOAT,
                        GL_FALSE,
                        sizeof(Instance),
                        reinterpret_cast<const void *>(offsetof(Instance, color))); // NOLINT
  glVertexAttribDivisor(2, 1);

  // The text shares the shape of a square; its corners go from 0 to 1.
  text_vao_.bind();
  text_corner_buffer_.bind();
  text_corner_buffer_.set_data(sizeof(unit_corners), unit_corners.data(), GL_STATIC_DRAW);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, nullptr);
  text_buffer_.bind();
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), nullptr);
  glVertexAttribDivisor(1, 1);
  gp::gl::VertexArrayObject::unbind();
  glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void Renderer::draw(const std::vector<Instance> &instances,
                    const glm::mat4 &view,
                    const glm::mat4 &projection,
                    const Look &look,
                    const float seconds,
                    const int width,
                    const int height) {
  if (!targets_ || width != width_ || height != height_) {
    resize(width, height);
  }
  if (look.blending != last_blending_) {
    clear_scene_ = true;
    last_blending_ = look.blending;
  }

  glDisable(GL_DEPTH_TEST);
  glDisable(GL_CULL_FACE);

  // The scene: cleared, or faded towards the background for the trails.
  targets_->scene_framebuffer.bind();
  glViewport(0, 0, width_, height_);
  if (!look.trails || clear_scene_) {
    glClearColor(look.background.r, look.background.g, look.background.b, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    clear_scene_ = false;
  } else {
    const auto kept = std::pow(1.0f - 1.0f / std::max(look.trail_frames, 1.0f), seconds * 60.0f);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    fade_program_->use();
    fade_program_->set_uniform("color", glm::vec4{look.background, 1.0f - kept});
    fullscreen();
  }

  // The particles.
  glEnable(GL_BLEND);
  switch (look.blending) {
  case Blending::Additive:
  case Blending::Hdr:
    glBlendFunc(GL_ONE, GL_ONE);
    break;
  case Blending::Screen:
    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_COLOR);
    break;
  case Blending::Alpha:
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    break;
  case Blending::Multiply:
    glBlendFunc(GL_DST_COLOR, GL_ZERO);
    break;
  }
  if (!instances.empty()) {
    particle_program_->use();
    particle_program_->set_uniform("view", view);
    particle_program_->set_uniform("projection", projection);
    particle_program_->set_uniform("sprite", static_cast<GLint>(look.sprite));
    particle_program_->set_uniform("blending", static_cast<GLint>(look.blending));
    particle_program_->set_uniform("sharpness", look.sharpness);
    particle_program_->set_uniform("intensity", look.intensity);
    particle_vao_.bind();
    instance_buffer_.bind();
    // A new store every frame: the driver does not wait for the frame that still reads the old one.
    instance_buffer_.set_data(static_cast<GLsizeiptr>(instances.size() * sizeof(Instance)),
                              instances.data(),
                              GL_STREAM_DRAW);
    glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, static_cast<GLsizei>(instances.size()));
  }
  glDisable(GL_BLEND);

  if (look.bloom) {
    draw_bloom(look);
  }

  // The result, into the window.
  gp::gl::Framebuffer::unbind();
  glViewport(0, 0, width_, height_);
  composite_program_->use();
  composite_program_->set_uniform("scene", 0);
  composite_program_->set_uniform("bloom", 1);
  composite_program_->set_uniform("bloom_strength", look.bloom ? look.bloom_strength : 0.0f);
  composite_program_->set_uniform("tone_map", look.blending == Blending::Hdr ? 1 : 0);
  composite_program_->set_uniform("exposure", look.exposure);
  glActiveTexture(GL_TEXTURE1);
  targets_->bloom_a.bind();
  glActiveTexture(GL_TEXTURE0);
  targets_->scene.bind();
  fullscreen();

  glBindTexture(GL_TEXTURE_2D, 0);
  glActiveTexture(GL_TEXTURE1);
  glBindTexture(GL_TEXTURE_2D, 0);
  glActiveTexture(GL_TEXTURE0);
  gp::gl::VertexArrayObject::unbind();
}

void Renderer::draw_text(const std::string &text,
                         const int width,
                         const int height,
                         const float scale,
                         const bool dark) {
  auto rects = std::vector<glm::vec4>{};
  const auto pixel = std::max(2.0f, std::round(2.0f * scale));
  auto x = 10.0f * scale;
  const auto y = 10.0f * scale;
  for (const auto character : text) {
    const auto glyph = std::ranges::find(glyphs, character, &Glyph::character);
    if (glyph != glyphs.end()) {
      for (auto row = 0; row < 5; ++row) {
        for (auto column = 0; column < 3; ++column) {
          if ((glyph->rows[row] >> (2 - column)) & 1) {
            rects.emplace_back(x + static_cast<float>(column) * pixel,
                               y + static_cast<float>(row) * pixel,
                               pixel,
                               pixel);
          }
        }
      }
    }
    x += 4.0f * pixel;
  }
  if (rects.empty()) {
    return;
  }

  glViewport(0, 0, width, height);
  glEnable(GL_BLEND);
  glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE); // the window stays opaque
  text_program_->use();
  text_program_->set_uniform("viewport", glm::vec2{static_cast<float>(width), static_cast<float>(height)});
  text_vao_.bind();
  text_buffer_.bind();
  // A dark shadow first, then the text, so it reads on any background.
  auto shadow = rects;
  for (auto &rect : shadow) {
    rect.x += pixel / 2.0f;
    rect.y += pixel / 2.0f;
  }
  text_buffer_.set_data(static_cast<GLsizeiptr>(shadow.size() * sizeof(glm::vec4)), shadow.data(), GL_STREAM_DRAW);
  text_program_->set_uniform("color", dark ? glm::vec4{1.0f, 1.0f, 1.0f, 0.7f} : glm::vec4{0.0f, 0.0f, 0.0f, 0.7f});
  glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, static_cast<GLsizei>(shadow.size()));
  text_buffer_.set_data(static_cast<GLsizeiptr>(rects.size() * sizeof(glm::vec4)), rects.data(), GL_STREAM_DRAW);
  text_program_->set_uniform("color", dark ? glm::vec4{0.05f, 0.05f, 0.1f, 0.9f} : glm::vec4{1.0f, 1.0f, 1.0f, 0.9f});
  glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, static_cast<GLsizei>(rects.size()));
  glDisable(GL_BLEND);
  gp::gl::VertexArrayObject::unbind();
  glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void Renderer::clear() { clear_scene_ = true; }

void Renderer::resize(const int width, const int height) {
  targets_.reset();
  width_ = std::max(width, 1);
  height_ = std::max(height, 1);
  const auto half_width = std::max(width_ / 2, 1);
  const auto half_height = std::max(height_ / 2, 1);

  auto targets = std::make_unique<Targets>(Targets{
      .scene = gp::gl::TextureObject{GL_TEXTURE_2D},
      .bloom_a = gp::gl::TextureObject{GL_TEXTURE_2D},
      .bloom_b = gp::gl::TextureObject{GL_TEXTURE_2D},
  });
  attach_color(targets->scene_framebuffer, targets->scene, width_, height_);
  attach_color(targets->bloom_a_framebuffer, targets->bloom_a, half_width, half_height);
  attach_color(targets->bloom_b_framebuffer, targets->bloom_b, half_width, half_height);

  // The bloom starts black, so the composite adds nothing while it is off.
  targets->bloom_a_framebuffer.bind();
  glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);

  glBindTexture(GL_TEXTURE_2D, 0);
  gp::gl::Framebuffer::unbind();
  targets_ = std::move(targets);
  clear_scene_ = true;
}

void Renderer::draw_bloom(const Look &look) {
  const auto half_width = std::max(width_ / 2, 1);
  const auto half_height = std::max(height_ / 2, 1);
  const auto texel = glm::vec2{1.0f / static_cast<float>(half_width), 1.0f / static_cast<float>(half_height)};
  glViewport(0, 0, half_width, half_height);

  // The bright parts, at half the size.
  targets_->bloom_a_framebuffer.bind();
  bright_program_->use();
  bright_program_->set_uniform("image", 0);
  bright_program_->set_uniform("threshold", look.bloom_threshold);
  glActiveTexture(GL_TEXTURE0);
  targets_->scene.bind();
  fullscreen();

  // Blurred across and down, three times, wider each time.
  blur_program_->use();
  blur_program_->set_uniform("image", 0);
  for (auto pass = 0; pass < 3; ++pass) {
    const auto radius = look.bloom_radius * static_cast<float>(pass + 1);
    targets_->bloom_b_framebuffer.bind();
    targets_->bloom_a.bind();
    blur_program_->set_uniform("direction", glm::vec2{texel.x * radius, 0.0f});
    fullscreen();
    targets_->bloom_a_framebuffer.bind();
    targets_->bloom_b.bind();
    blur_program_->set_uniform("direction", glm::vec2{0.0f, texel.y * radius});
    fullscreen();
  }
}

void Renderer::fullscreen() const {
  empty_vao_.bind();
  glDrawArrays(GL_TRIANGLES, 0, 3);
}
} // namespace glow
