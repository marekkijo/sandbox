#include "painter.hpp"

#include <gp/gl/shader.hpp>

namespace retro {
namespace {
// The lighting equation of OpenGL 1.1 for one light, with the material ambient and diffuse following the color
// (GL_COLOR_MATERIAL) and an infinite viewer, computed per vertex.
constexpr auto vertex_shader_code = R"glsl(
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec4 instance_color;
layout(location = 3) in mat4 instance_transform;

uniform mat4 projection;
uniform mat4 model_view;
uniform vec3 color;
uniform bool lighting;
uniform vec4 light_position;
uniform vec3 light_ambient;
uniform vec3 light_diffuse;
uniform vec3 light_specular;
uniform float shininess;
uniform float point_size;

flat out vec3 flat_color;
out vec3 smooth_color;
out float eye_distance;
out float facing;

void main() {
  mat4 to_eye = model_view * instance_transform;
  vec4 eye_position = to_eye * vec4(position, 1.0);
  vec3 eye_normal = normalize(mat3(to_eye) * normal);

  vec3 result = color * instance_color.rgb;
  if (lighting) {
    vec3 to_light = light_position.w == 0.0 ? normalize(light_position.xyz)
                                            : normalize(light_position.xyz - eye_position.xyz);
    float diffuse = max(dot(eye_normal, to_light), 0.0);
    vec3 lit = result * (light_ambient + light_diffuse * diffuse);
    if (diffuse > 0.0) {
      vec3 half_vector = normalize(to_light + vec3(0.0, 0.0, 1.0));
      lit += light_specular * pow(max(dot(eye_normal, half_vector), 0.0), shininess);
    }
    result = lit;
  }
  result = clamp(result, 0.0, 1.0);

  flat_color = result;
  smooth_color = result;
  eye_distance = abs(eye_position.z);
  // The same over a whole flat triangle: negative when it faces the viewer.
  facing = dot(eye_normal, eye_position.xyz);
  gl_Position = projection * eye_position;
  gl_PointSize = point_size;
}
)glsl";

constexpr auto fragment_shader_code = R"glsl(
#ifdef GL_ES
precision highp float;
#endif

uniform bool smooth_shading;
uniform bool edges;
uniform bool fog;
uniform float fog_start;
uniform float fog_end;
uniform vec3 fog_color;

flat in vec3 flat_color;
in vec3 smooth_color;
in float eye_distance;
in float facing;

out vec4 frag_color;

void main() {
  if (edges && facing > 0.0) {
    discard;
  }
  vec3 result = smooth_shading ? smooth_color : flat_color;
  if (fog) {
    float visibility = clamp((fog_end - eye_distance) / (fog_end - fog_start), 0.0, 1.0);
    result = mix(fog_color, result, visibility);
  }
  frag_color = vec4(result, 1.0);
}
)glsl";
} // namespace

Painter::Painter() {
  const auto vertex_shader = gp::gl::Shader{GL_VERTEX_SHADER, vertex_shader_code};
  const auto fragment_shader = gp::gl::Shader{GL_FRAGMENT_SHADER, fragment_shader_code};
  program_ = std::make_unique<gp::gl::ShaderProgram>();
  program_->attach_shader(vertex_shader.id());
  program_->attach_shader(fragment_shader.id());
  program_->link();
  program_->detach_shader(vertex_shader.id());
  program_->detach_shader(fragment_shader.id());

#ifndef __EMSCRIPTEN__
  glEnable(GL_PROGRAM_POINT_SIZE);
#endif

  program_->use();
  set_model_view(glm::mat4{1.0f});
  set_color(glm::vec3{1.0f});
  set_light(std::nullopt);
  set_smooth(false);
  set_fog(std::nullopt);
  set_point_size(1.0f);
  program_->set_uniform("edges", 0);
}

void Painter::begin(const glm::mat4 &projection) {
  program_->use();
  program_->set_uniform("projection", projection);
}

void Painter::set_model_view(const glm::mat4 &model_view) { program_->set_uniform("model_view", model_view); }

void Painter::set_color(const glm::vec3 &color) { program_->set_uniform("color", color); }

void Painter::set_light(const std::optional<Light> &light) {
  program_->set_uniform("lighting", light ? 1 : 0);
  if (light) {
    program_->set_uniform("light_position", light->position);
    program_->set_uniform("light_ambient", light->ambient);
    program_->set_uniform("light_diffuse", light->diffuse);
    program_->set_uniform("light_specular", light->specular);
    program_->set_uniform("shininess", light->shininess);
  }
}

void Painter::set_smooth(const bool smooth) { program_->set_uniform("smooth_shading", smooth ? 1 : 0); }

void Painter::set_fog(const std::optional<Fog> &fog) {
  program_->set_uniform("fog", fog ? 1 : 0);
  if (fog) {
    program_->set_uniform("fog_start", fog->start);
    program_->set_uniform("fog_end", fog->end);
    program_->set_uniform("fog_color", fog->color);
  }
}

void Painter::set_point_size(const float size) { program_->set_uniform("point_size", size); }

void Painter::draw(const Shape &shape, const GLenum mode) {
  set_edges(false);
  shape.draw(mode);
}

void Painter::draw_instances(const Shape &shape, const GLenum mode) {
  set_edges(false);
  shape.draw_instances(mode);
}

void Painter::draw_edges(Shape &shape) {
  set_edges(true);
  shape.draw_edges();
}

void Painter::draw_edges_of_instances(Shape &shape) {
  set_edges(true);
  shape.draw_edges_of_instances();
}

void Painter::set_edges(const bool edges) {
  if (edges != edges_) {
    edges_ = edges;
    program_->set_uniform("edges", edges ? 1 : 0);
  }
}
} // namespace retro
