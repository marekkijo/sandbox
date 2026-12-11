#include "painter.hpp"

#include <gp/gl/gl.hpp>
#include <gp/gl/misc.hpp>

#include <algorithm>
#include <array>
#include <cstddef>

namespace tsp {
namespace {
constexpr auto segment_vertex_shader = R"glsl(
layout(location = 0) in vec2 corner;
layout(location = 1) in vec3 a;
layout(location = 2) in vec4 color_a;
layout(location = 3) in vec3 b;
layout(location = 4) in vec4 color_b;

uniform mat4 matrix;
uniform vec2 viewport;
uniform float reach;
uniform float alpha;
uniform int opaque;
uniform int sphere;
uniform vec3 eye;
uniform float far_alpha;

out vec2 local;
out float length_px;
out vec4 color;

vec2 to_pixels(vec4 clip) { return (clip.xy / clip.w * 0.5 + 0.5) * viewport; }

void main() {
  // A quad around the segment in pixels, longer by the reach at both ends for round caps.
  vec4 clip_a = matrix * vec4(a, 1.0);
  vec4 clip_b = matrix * vec4(b, 1.0);
  vec2 pixel_a = to_pixels(clip_a);
  vec2 pixel_b = to_pixels(clip_b);
  vec2 d = pixel_b - pixel_a;
  float l = length(d);
  vec2 along_dir = l > 1e-4 ? d / l : vec2(1.0, 0.0);
  vec2 across_dir = vec2(-along_dir.y, along_dir.x);
  bool first = corner.x < 0.5;
  float along = first ? -reach : l + reach;
  float across = corner.y * reach;
  vec2 p = pixel_a + along_dir * along + across_dir * across;

  vec3 point = first ? a : b;
  vec4 c = first ? color_a : color_b;
  if (opaque == 1) {
    c.a = 1.0;
  }
  c.a *= alpha;
  if (sphere == 1 && dot(point, eye - point) < 0.0) {
    c.a *= far_alpha;
  }
  float z = first ? clip_a.z / clip_a.w : clip_b.z / clip_b.w;
  gl_Position = vec4(p / viewport * 2.0 - 1.0, clamp(z, -1.0, 1.0), 1.0);
  local = vec2(along, across);
  length_px = l;
  color = c;
}
)glsl";

constexpr auto segment_fragment_shader = R"glsl(
#ifdef GL_ES
precision highp float;
#endif

uniform float half_width;
uniform int glow;

in vec2 local;
in float length_px;
in vec4 color;

out vec4 frag_color;

void main() {
  // The distance to the segment, in pixels.
  float x = local.x < 0.0 ? local.x : (local.x > length_px ? local.x - length_px : 0.0);
  float d = length(vec2(x, local.y));
  float coverage = glow == 1 ? exp(-2.5 * d * d / (half_width * half_width)) : clamp(half_width + 0.5 - d, 0.0, 1.0);
  float a = color.a * coverage;
  if (a <= 0.002) {
    discard;
  }
  frag_color = vec4(color.rgb * a, a);
}
)glsl";

constexpr auto dot_vertex_shader = R"glsl(
layout(location = 0) in vec2 corner;
layout(location = 1) in vec4 position_size;
layout(location = 2) in vec4 color;

uniform mat4 matrix;
uniform vec2 viewport;
uniform float scale;
uniform float alpha;
uniform int opaque;

out vec2 local;
out vec4 dot_color;

void main() {
  // A square of a size in pixels around the projected point.
  vec2 square_corner = vec2(corner.x * 2.0 - 1.0, corner.y);
  vec4 clip = matrix * vec4(position_size.xyz, 1.0);
  clip.xy += square_corner * position_size.w * scale / viewport * 2.0 * clip.w;
  gl_Position = clip;
  local = square_corner;
  dot_color = color;
  if (opaque == 1) {
    dot_color.a = 1.0;
  }
  dot_color.a *= alpha;
}
)glsl";

constexpr auto dot_fragment_shader = R"glsl(
#ifdef GL_ES
precision highp float;
#endif

uniform int square;
uniform int glow;

in vec2 local;
in vec4 dot_color;

out vec4 frag_color;

void main() {
  float coverage = 1.0;
  if (square == 0) {
    float r = length(local);
    coverage = glow == 1 ? exp(-4.0 * r * r) : 1.0 - smoothstep(0.75, 1.0, r);
  }
  float a = dot_color.a * coverage;
  if (a <= 0.002) {
    discard;
  }
  frag_color = vec4(dot_color.rgb * a, a);
}
)glsl";
} // namespace

void Painter::setup() {
  segment_program_ = gp::gl::create_shader_program_from_source(segment_vertex_shader, segment_fragment_shader);
  dot_program_ = gp::gl::create_shader_program_from_source(dot_vertex_shader, dot_fragment_shader);

  // (end, side) of a segment; a dot maps it to a square from -1 to 1.
  constexpr auto corners = std::array<float, 8>{0.0f, -1.0f, 1.0f, -1.0f, 0.0f, 1.0f, 1.0f, 1.0f};
  corners_ = std::make_unique<gp::gl::BufferObject>(GL_ARRAY_BUFFER);
  corners_->bind();
  corners_->set_data(sizeof(corners), corners.data(), GL_STATIC_DRAW);

  segment_vao_ = std::make_unique<gp::gl::VertexArrayObject>();
  segment_buffer_ = std::make_unique<gp::gl::BufferObject>(GL_ARRAY_BUFFER);
  segment_vao_->bind();
  corners_->bind();
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, nullptr);
  segment_buffer_->bind();
  const auto attribute = [](const GLuint index, const GLint size, const std::size_t offset, const GLsizei stride) {
    glEnableVertexAttribArray(index);
    glVertexAttribPointer(index, size, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<const void *>(offset)); // NOLINT
    glVertexAttribDivisor(index, 1);
  };
  attribute(1, 3, offsetof(Segment, a), sizeof(Segment));
  attribute(2, 4, offsetof(Segment, color_a), sizeof(Segment));
  attribute(3, 3, offsetof(Segment, b), sizeof(Segment));
  attribute(4, 4, offsetof(Segment, color_b), sizeof(Segment));

  dot_vao_ = std::make_unique<gp::gl::VertexArrayObject>();
  dot_buffer_ = std::make_unique<gp::gl::BufferObject>(GL_ARRAY_BUFFER);
  dot_vao_->bind();
  corners_->bind();
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, nullptr);
  dot_buffer_->bind();
  attribute(1, 4, offsetof(Dot, position), sizeof(Dot));
  attribute(2, 4, offsetof(Dot, color), sizeof(Dot));
  gp::gl::VertexArrayObject::unbind();
}

void Painter::teardown() {
  dot_buffer_.reset();
  dot_vao_.reset();
  segment_buffer_.reset();
  segment_vao_.reset();
  corners_.reset();
  dot_program_.reset();
  segment_program_.reset();
}

void Painter::segments(const std::vector<Segment> &segments, const Stroke &stroke) {
  if (segments.empty()) {
    return;
  }
  const auto half_width = std::max(stroke.width, 0.5f) * 0.5f;
  segment_program_->use();
  segment_program_->set_uniform("matrix", stroke.matrix);
  segment_program_->set_uniform("viewport", stroke.viewport);
  segment_program_->set_uniform("half_width", half_width);
  segment_program_->set_uniform("reach", stroke.glow ? half_width * 1.6f : half_width + 1.0f);
  segment_program_->set_uniform("glow", stroke.glow ? 1 : 0);
  segment_program_->set_uniform("alpha", stroke.alpha);
  segment_program_->set_uniform("opaque", stroke.opaque ? 1 : 0);
  segment_program_->set_uniform("sphere", stroke.sphere ? 1 : 0);
  segment_program_->set_uniform("eye", stroke.eye);
  segment_program_->set_uniform("far_alpha", stroke.far_alpha);
  segment_vao_->bind();
  segment_buffer_->bind();
  segment_buffer_->set_data(static_cast<GLsizeiptr>(segments.size() * sizeof(Segment)),
                            segments.data(),
                            GL_STREAM_DRAW);
  glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, static_cast<GLsizei>(segments.size()));
}

void Painter::dots(const std::vector<Dot> &dots, const Stroke &stroke, const bool square) {
  if (dots.empty()) {
    return;
  }
  dot_program_->use();
  dot_program_->set_uniform("matrix", stroke.matrix);
  dot_program_->set_uniform("viewport", stroke.viewport);
  dot_program_->set_uniform("scale", stroke.dot_scale);
  dot_program_->set_uniform("alpha", stroke.alpha);
  dot_program_->set_uniform("opaque", stroke.opaque ? 1 : 0);
  dot_program_->set_uniform("square", square ? 1 : 0);
  dot_program_->set_uniform("glow", stroke.glow ? 1 : 0);
  dot_vao_->bind();
  dot_buffer_->bind();
  dot_buffer_->set_data(static_cast<GLsizeiptr>(dots.size() * sizeof(Dot)), dots.data(), GL_STREAM_DRAW);
  glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, static_cast<GLsizei>(dots.size()));
}

std::vector<Segment> segment_loop(const std::vector<glm::vec3> &points, const glm::vec4 &color) {
  auto result = segment_strip(points, color);
  if (points.size() >= 3) {
    result.push_back(Segment{points.back(), color, points.front(), color});
  }
  return result;
}

std::vector<Segment> segment_strip(const std::vector<glm::vec3> &points, const glm::vec4 &color) {
  auto result = std::vector<Segment>{};
  for (std::size_t i = 1; i < points.size(); ++i) {
    result.push_back(Segment{points[i - 1], color, points[i], color});
  }
  return result;
}

std::vector<Segment> segment_pairs(const std::vector<glm::vec3> &points, const glm::vec4 &color) {
  auto result = std::vector<Segment>{};
  for (std::size_t i = 1; i < points.size(); i += 2) {
    result.push_back(Segment{points[i - 1], color, points[i], color});
  }
  return result;
}
} // namespace tsp
