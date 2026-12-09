// OpenGL 1.1 fixed-function pipeline emulated on OpenGL 3.3 core / OpenGL ES 3.0, for the calls the 2006 programs
// make. Vertices given between glBegin and glEnd are triangulated on the CPU and drawn at glEnd with a shader that
// does the fixed-function per-vertex lighting and fog. The accumulation buffer is a half float framebuffer.

#include "legacy_gl_internal.hpp"

#include <GL/gl.h>
#include <GL/glu.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <array>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

// GL/gl.h redirects these names to the functions below; here they mean the real OpenGL calls.
#undef glEnable
#undef glDisable
#undef glIsEnabled
#undef glClear
#undef glViewport
#undef glColorMask
#undef glFlush
#ifdef __EMSCRIPTEN__
# define REAL(name) name
#else
# define REAL(name) glad_##name
#endif

namespace {
constexpr auto max_lights = 8;

#ifdef __EMSCRIPTEN__
constexpr auto shader_header = "#version 300 es\nprecision highp float;\n";
#else
constexpr auto shader_header = "#version 330 core\n";
#endif

constexpr auto pipeline_vs = R"(
layout(location = 0) in vec4 a_position;
layout(location = 1) in vec3 a_normal;
layout(location = 2) in vec4 a_color;

struct Light {
  bool enabled;
  vec4 ambient;
  vec4 diffuse;
  vec4 specular;
  vec4 position;
  vec3 spot_direction;
  float spot_exponent;
  float spot_cutoff;
  float constant_attenuation;
  float linear_attenuation;
  float quadratic_attenuation;
};

uniform mat4 u_modelview;
uniform mat4 u_projection;
uniform mat3 u_normal_matrix;
uniform bool u_lighting;
uniform bool u_normalize;
uniform bool u_color_material;
uniform int u_color_material_mode; // 0 ambient and diffuse, 1 ambient, 2 diffuse, 3 specular, 4 emission
uniform Light u_lights[8];
uniform vec4 u_model_ambient;
uniform vec4 u_material_ambient;
uniform vec4 u_material_diffuse;
uniform vec4 u_material_specular;
uniform vec4 u_material_emission;
uniform float u_material_shininess;
uniform int u_fog_mode; // 0 off, 1 linear, 2 exp, 3 exp2
uniform float u_fog_start;
uniform float u_fog_end;
uniform float u_fog_density;
uniform float u_point_size;

FLAT out vec4 v_color;
out float v_fog;

void main() {
  vec4 eye = u_modelview * a_position;
  vec3 p = eye.xyz / eye.w;
  gl_Position = u_projection * eye;
  gl_PointSize = u_point_size;

  if (!u_lighting) {
    v_color = a_color;
  } else {
    vec4 ambient = u_material_ambient;
    vec4 diffuse = u_material_diffuse;
    vec4 specular = u_material_specular;
    vec4 emission = u_material_emission;
    if (u_color_material) {
      if (u_color_material_mode == 0 || u_color_material_mode == 1) ambient = a_color;
      if (u_color_material_mode == 0 || u_color_material_mode == 2) diffuse = a_color;
      if (u_color_material_mode == 3) specular = a_color;
      if (u_color_material_mode == 4) emission = a_color;
    }

    vec3 n = u_normal_matrix * a_normal;
    if (u_normalize) n = normalize(n);

    vec3 color = emission.rgb + ambient.rgb * u_model_ambient.rgb;
    for (int i = 0; i < 8; ++i) {
      if (!u_lights[i].enabled) continue;
      vec3 l;
      float attenuation = 1.0;
      if (u_lights[i].position.w != 0.0) {
        vec3 to_light = u_lights[i].position.xyz / u_lights[i].position.w - p;
        float d = length(to_light);
        l = to_light / d;
        attenuation = 1.0 / (u_lights[i].constant_attenuation + u_lights[i].linear_attenuation * d +
                             u_lights[i].quadratic_attenuation * d * d);
      } else {
        l = normalize(u_lights[i].position.xyz);
      }
      if (u_lights[i].spot_cutoff != 180.0) {
        float spot = dot(-l, normalize(u_lights[i].spot_direction));
        attenuation *= spot < cos(radians(u_lights[i].spot_cutoff)) ? 0.0
                                                                       : pow(max(spot, 0.0), u_lights[i].spot_exponent);
      }
      float n_dot_l = max(dot(n, l), 0.0);
      vec3 h = normalize(l + vec3(0.0, 0.0, 1.0));
      float n_dot_h = max(dot(n, h), 0.0);
      float shine = n_dot_l > 0.0 ? (u_material_shininess == 0.0 ? 1.0 : pow(n_dot_h, u_material_shininess)) : 0.0;
      color += attenuation * (u_lights[i].ambient.rgb * ambient.rgb + n_dot_l * u_lights[i].diffuse.rgb * diffuse.rgb +
                              shine * u_lights[i].specular.rgb * specular.rgb);
    }
    v_color = vec4(clamp(color, 0.0, 1.0), diffuse.a);
  }

  float c = abs(p.z);
  v_fog = 1.0;
  if (u_fog_mode == 1) v_fog = (u_fog_end - c) / (u_fog_end - u_fog_start);
  if (u_fog_mode == 2) v_fog = exp(-u_fog_density * c);
  if (u_fog_mode == 3) v_fog = exp(-(u_fog_density * c) * (u_fog_density * c));
  v_fog = clamp(v_fog, 0.0, 1.0);
}
)";

constexpr auto pipeline_fs = R"(
FLAT in vec4 v_color;
in float v_fog;

uniform vec4 u_fog_color;

out vec4 frag_color;

void main() { frag_color = vec4(mix(u_fog_color.rgb, v_color.rgb, v_fog), v_color.a); }
)";

constexpr auto quad_vs = R"(
uniform vec4 u_rect; // x0, y0, x1, y1 in normalized device coordinates

out vec2 v_tex_coord;

void main() {
  vec2 corner = vec2(float(gl_VertexID & 1), float(gl_VertexID >> 1));
  v_tex_coord = corner;
  gl_Position = vec4(mix(u_rect.xy, u_rect.zw, corner), 0.0, 1.0);
}
)";

constexpr auto quad_fs = R"(
in vec2 v_tex_coord;

uniform sampler2D u_texture;
uniform bool u_use_texture;
uniform vec4 u_value;

out vec4 frag_color;

void main() { frag_color = (u_use_texture ? texture(u_texture, v_tex_coord) : vec4(1.0)) * u_value; }
)";

struct Light {
  bool enabled{};
  glm::vec4 ambient{0.0f, 0.0f, 0.0f, 1.0f};
  glm::vec4 diffuse{0.0f, 0.0f, 0.0f, 1.0f};
  glm::vec4 specular{0.0f, 0.0f, 0.0f, 1.0f};
  glm::vec4 position{0.0f, 0.0f, 1.0f, 0.0f};
  glm::vec3 spot_direction{0.0f, 0.0f, -1.0f};
  float spot_exponent{};
  float spot_cutoff{180.0f};
  float constant_attenuation{1.0f};
  float linear_attenuation{};
  float quadratic_attenuation{};
};

struct Material {
  glm::vec4 ambient{0.2f, 0.2f, 0.2f, 1.0f};
  glm::vec4 diffuse{0.8f, 0.8f, 0.8f, 1.0f};
  glm::vec4 specular{0.0f, 0.0f, 0.0f, 1.0f};
  glm::vec4 emission{0.0f, 0.0f, 0.0f, 1.0f};
  float shininess{};
};

struct Vertex {
  glm::vec4 position{};
  glm::vec3 normal{};
  glm::vec4 color{};
};

// A triangle of the primitive being drawn, with flags for the edges that belong to the original polygon (polygon
// mode GL_LINE draws only those, like the edge flags of OpenGL 1.1).
struct Triangle {
  std::array<std::size_t, 3> vertices{};
  std::array<bool, 3> edges{true, true, true};
};

class Program {
public:
  Program() = default;

  Program(const std::string &vertex_source, const std::string &fragment_source) {
    const auto vertex = compile(GL_VERTEX_SHADER, vertex_source);
    const auto fragment = compile(GL_FRAGMENT_SHADER, fragment_source);
    id_ = glCreateProgram();
    glAttachShader(id_, vertex);
    glAttachShader(id_, fragment);
    glLinkProgram(id_);
    glDeleteShader(vertex);
    glDeleteShader(fragment);
    GLint status{};
    glGetProgramiv(id_, GL_LINK_STATUS, &status);
    if (status == GL_FALSE) {
      std::array<char, 2048> log{};
      glGetProgramInfoLog(id_, static_cast<GLsizei>(log.size()), nullptr, log.data());
      throw std::runtime_error(std::string{"retro2006 shader link error: "} + log.data());
    }
  }

  GLuint id() const { return id_; }

  GLint location(const std::string &name) const { return glGetUniformLocation(id_, name.c_str()); }

  void release() {
    if (id_ != 0) {
      glDeleteProgram(id_);
      id_ = 0;
    }
  }

private:
  static GLuint compile(const GLenum type, const std::string &source) {
    const auto shader = glCreateShader(type);
    const auto *text = source.c_str();
    glShaderSource(shader, 1, &text, nullptr);
    glCompileShader(shader);
    GLint status{};
    glGetShaderiv(shader, GL_COMPILE_STATUS, &status);
    if (status == GL_FALSE) {
      std::array<char, 2048> log{};
      glGetShaderInfoLog(shader, static_cast<GLsizei>(log.size()), nullptr, log.data());
      throw std::runtime_error(std::string{"retro2006 shader compile error: "} + log.data());
    }
    return shader;
  }

  GLuint id_{};
};

struct State {
  // Matrices
  GLenum matrix_mode{GL_MODELVIEW};
  std::vector<glm::mat4> modelview{glm::mat4{1.0f}};
  std::vector<glm::mat4> projection{glm::mat4{1.0f}};

  // Current vertex attributes and the primitive being specified
  glm::vec4 color{1.0f};
  glm::vec3 normal{0.0f, 0.0f, 1.0f};
  bool inside_begin{};
  GLenum primitive{};
  std::vector<Vertex> vertices{};

  // Lighting
  bool lighting{};
  bool normalize{};
  bool color_material{};
  GLenum color_material_mode{GL_AMBIENT_AND_DIFFUSE};
  std::array<Light, max_lights> lights{};
  glm::vec4 model_ambient{0.2f, 0.2f, 0.2f, 1.0f};
  Material material{};
  GLenum shade_model{GL_SMOOTH};

  // Fog
  bool fog{};
  GLenum fog_mode{GL_EXP};
  float fog_density{1.0f};
  float fog_start{};
  float fog_end{1.0f};
  glm::vec4 fog_color{0.0f};

  // Rasterization
  GLenum polygon_mode_front{GL_FILL};
  GLenum polygon_mode_back{GL_FILL};
  std::array<GLboolean, 4> color_mask{GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE};
  std::array<GLint, 4> viewport{}; // in the programs' window coordinates
  glm::vec4 raster_position{};     // window coordinates, in pixels

  // Render target
  GLuint target_framebuffer{};
  GLuint target_texture{};
  int target_width{1};
  int target_height{1};
  float pixel_scale{1.0f};

  // Accumulation buffer
  glm::vec4 accum_clear{0.0f};
  GLuint accum_framebuffer{};
  GLuint accum_texture{};
  int accum_width{};
  int accum_height{};

  // GPU objects
  Program smooth_program{};
  Program flat_program{};
  Program quad_program{};
  GLuint vao{};
  GLuint vbo{};
  GLuint quad_vao{};
  GLuint pixels_texture{};
};

State state;

glm::mat4 &current_matrix() {
  return state.matrix_mode == GL_PROJECTION ? state.projection.back() : state.modelview.back();
}

void set_vec4(const Program &program, const std::string &name, const glm::vec4 &value) {
  glUniform4fv(program.location(name), 1, glm::value_ptr(value));
}

void set_float(const Program &program, const std::string &name, const float value) {
  glUniform1f(program.location(name), value);
}

void set_int(const Program &program, const std::string &name, const int value) {
  glUniform1i(program.location(name), value);
}

void upload_pipeline_uniforms(const Program &program) {
  const auto &modelview = state.modelview.back();
  glUniformMatrix4fv(program.location("u_modelview"), 1, GL_FALSE, glm::value_ptr(modelview));
  glUniformMatrix4fv(program.location("u_projection"), 1, GL_FALSE, glm::value_ptr(state.projection.back()));
  const auto normal_matrix = glm::mat3{glm::inverseTranspose(modelview)};
  glUniformMatrix3fv(program.location("u_normal_matrix"), 1, GL_FALSE, glm::value_ptr(normal_matrix));
  set_int(program, "u_lighting", state.lighting ? 1 : 0);
  set_int(program, "u_normalize", state.normalize ? 1 : 0);
  set_int(program, "u_color_material", state.color_material ? 1 : 0);
  auto color_material_mode = 0;
  switch (state.color_material_mode) {
  case GL_AMBIENT:
    color_material_mode = 1;
    break;
  case GL_DIFFUSE:
    color_material_mode = 2;
    break;
  case GL_SPECULAR:
    color_material_mode = 3;
    break;
  case GL_EMISSION:
    color_material_mode = 4;
    break;
  default:
    break;
  }
  set_int(program, "u_color_material_mode", color_material_mode);
  for (auto i = 0; i < max_lights; ++i) {
    const auto &light = state.lights[static_cast<std::size_t>(i)];
    const auto prefix = "u_lights[" + std::to_string(i) + "].";
    set_int(program, prefix + "enabled", light.enabled ? 1 : 0);
    if (!light.enabled) {
      continue;
    }
    set_vec4(program, prefix + "ambient", light.ambient);
    set_vec4(program, prefix + "diffuse", light.diffuse);
    set_vec4(program, prefix + "specular", light.specular);
    set_vec4(program, prefix + "position", light.position);
    glUniform3fv(program.location(prefix + "spot_direction"), 1, glm::value_ptr(light.spot_direction));
    set_float(program, prefix + "spot_exponent", light.spot_exponent);
    set_float(program, prefix + "spot_cutoff", light.spot_cutoff);
    set_float(program, prefix + "constant_attenuation", light.constant_attenuation);
    set_float(program, prefix + "linear_attenuation", light.linear_attenuation);
    set_float(program, prefix + "quadratic_attenuation", light.quadratic_attenuation);
  }
  set_vec4(program, "u_model_ambient", state.model_ambient);
  set_vec4(program, "u_material_ambient", state.material.ambient);
  set_vec4(program, "u_material_diffuse", state.material.diffuse);
  set_vec4(program, "u_material_specular", state.material.specular);
  set_vec4(program, "u_material_emission", state.material.emission);
  set_float(program, "u_material_shininess", state.material.shininess);
  auto fog_mode = 0;
  if (state.fog) {
    fog_mode = state.fog_mode == GL_LINEAR ? 1 : state.fog_mode == GL_EXP2 ? 3 : 2;
  }
  set_int(program, "u_fog_mode", fog_mode);
  set_float(program, "u_fog_start", state.fog_start);
  set_float(program, "u_fog_end", state.fog_end);
  set_float(program, "u_fog_density", state.fog_density);
  set_vec4(program, "u_fog_color", state.fog_color);
  set_float(program, "u_point_size", state.pixel_scale);
}

void draw_vertices(const std::vector<Vertex> &vertices, const GLenum mode) {
  if (vertices.empty()) {
    return;
  }
  const auto &program = state.shade_model == GL_FLAT ? state.flat_program : state.smooth_program;
  glUseProgram(program.id());
  upload_pipeline_uniforms(program);
  glBindVertexArray(state.vao);
  glBindBuffer(GL_ARRAY_BUFFER, state.vbo);
  glBufferData(GL_ARRAY_BUFFER,
               static_cast<GLsizeiptr>(vertices.size() * sizeof(Vertex)),
               vertices.data(),
               GL_STREAM_DRAW);
  glDrawArrays(mode, 0, static_cast<GLsizei>(vertices.size()));
  glBindVertexArray(0);
}

// Splits the primitive into triangles; the last vertex of each triangle is the one OpenGL 1.1 takes the flat
// shading color from (the first vertex for GL_POLYGON).
std::vector<Triangle> triangulate(const GLenum primitive, const std::size_t count) {
  std::vector<Triangle> triangles;
  switch (primitive) {
  case GL_TRIANGLES:
    for (std::size_t i = 0; i + 2 < count; i += 3) {
      triangles.push_back({
          {i, i + 1, i + 2}
      });
    }
    break;
  case GL_TRIANGLE_STRIP:
    for (std::size_t i = 0; i + 2 < count; ++i) {
      triangles.push_back(i % 2 == 0 ? Triangle{{i, i + 1, i + 2}} : Triangle{{i + 1, i, i + 2}});
    }
    break;
  case GL_TRIANGLE_FAN:
    for (std::size_t i = 0; i + 2 < count; ++i) {
      triangles.push_back({
          {0, i + 1, i + 2}
      });
    }
    break;
  case GL_QUADS:
    for (std::size_t i = 0; i + 3 < count; i += 4) {
      triangles.push_back({
          {   i, i + 1, i + 3},
          {true, false,  true}
      });
      triangles.push_back({
          {i + 1, i + 2, i + 3},
          { true,  true, false}
      });
    }
    break;
  case GL_QUAD_STRIP:
    for (std::size_t i = 0; i + 3 < count; i += 2) {
      // The quad is i, i + 1, i + 3, i + 2; its color comes from i + 3.
      triangles.push_back({
          {i + 2,     i, i + 3},
          { true, false,  true}
      });
      triangles.push_back({
          {   i, i + 1, i + 3},
          {true,  true, false}
      });
    }
    break;
  case GL_POLYGON:
    for (std::size_t i = 0; count >= 3 && i < count - 2; ++i) {
      triangles.push_back({
          {i + 1,          i + 2,      0},
          { true, i == count - 3, i == 0}
      });
    }
    break;
  default:
    break;
  }
  return triangles;
}

void flush_primitive() {
  const auto &vertices = state.vertices;
  std::vector<Vertex> lines;
  std::vector<Vertex> points;

  switch (state.primitive) {
  case GL_POINTS:
    draw_vertices(vertices, GL_POINTS);
    return;
  case GL_LINES:
    draw_vertices(vertices, GL_LINES);
    return;
  case GL_LINE_STRIP:
  case GL_LINE_LOOP:
    for (std::size_t i = 0; i + 1 < vertices.size(); ++i) {
      lines.push_back(vertices[i]);
      lines.push_back(vertices[i + 1]);
    }
    if (state.primitive == GL_LINE_LOOP && vertices.size() > 2) {
      lines.push_back(vertices.back());
      lines.push_back(vertices.front());
    }
    draw_vertices(lines, GL_LINES);
    return;
  default:
    break;
  }

  const auto triangles = triangulate(state.primitive, vertices.size());
  std::vector<Vertex> filled;
  filled.reserve(triangles.size() * 3);

  if (state.polygon_mode_front == GL_FILL && state.polygon_mode_back == GL_FILL) {
    for (const auto &triangle : triangles) {
      for (const auto index : triangle.vertices) {
        filled.push_back(vertices[index]);
      }
    }
    draw_vertices(filled, GL_TRIANGLES);
    return;
  }

  // Polygon modes: OpenGL ES has no glPolygonMode, so the facing of each triangle is found here and its edges or
  // corners are drawn as lines or points. Culled triangles are skipped, as OpenGL culls before the polygon mode.
  GLint front_face{};
  GLint cull_face{};
  glGetIntegerv(GL_FRONT_FACE, &front_face);
  glGetIntegerv(GL_CULL_FACE_MODE, &cull_face);
  const auto culling = REAL(glIsEnabled)(GL_CULL_FACE) == GL_TRUE;
  const auto mvp = state.projection.back() * state.modelview.back();

  for (const auto &triangle : triangles) {
    std::array<glm::vec2, 3> ndc{};
    for (std::size_t k = 0; k < 3; ++k) {
      const auto clip = mvp * vertices[triangle.vertices[k]].position;
      ndc[k] = glm::vec2{clip} / (clip.w != 0.0f ? clip.w : 1.0f);
    }
    const auto area = (ndc[1].x - ndc[0].x) * (ndc[2].y - ndc[0].y) - (ndc[2].x - ndc[0].x) * (ndc[1].y - ndc[0].y);
    const auto front = (area > 0.0f) == (front_face == GL_CCW);
    if (culling && (cull_face == GL_FRONT_AND_BACK || (cull_face == GL_FRONT) == front)) {
      continue;
    }
    const auto mode = front ? state.polygon_mode_front : state.polygon_mode_back;
    if (mode == GL_FILL) {
      for (const auto index : triangle.vertices) {
        filled.push_back(vertices[index]);
      }
    } else if (mode == GL_LINE) {
      for (std::size_t k = 0; k < 3; ++k) {
        if (triangle.edges[k]) {
          lines.push_back(vertices[triangle.vertices[k]]);
          lines.push_back(vertices[triangle.vertices[(k + 1) % 3]]);
        }
      }
    } else {
      for (std::size_t k = 0; k < 3; ++k) {
        if (triangle.edges[k]) {
          points.push_back(vertices[triangle.vertices[k]]);
        }
      }
    }
  }
  draw_vertices(filled, GL_TRIANGLES);
  draw_vertices(lines, GL_LINES);
  draw_vertices(points, GL_POINTS);
}

void ensure_accum_buffer() {
  if (state.accum_framebuffer != 0 && state.accum_width == state.target_width &&
      state.accum_height == state.target_height) {
    return;
  }
  if (state.accum_framebuffer == 0) {
    glGenFramebuffers(1, &state.accum_framebuffer);
    glGenTextures(1, &state.accum_texture);
  }
  state.accum_width = state.target_width;
  state.accum_height = state.target_height;
  glBindTexture(GL_TEXTURE_2D, state.accum_texture);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, state.accum_width, state.accum_height, 0, GL_RGBA, GL_HALF_FLOAT, nullptr);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  glBindFramebuffer(GL_FRAMEBUFFER, state.accum_framebuffer);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, state.accum_texture, 0);
  if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
    throw std::runtime_error("retro2006: the accumulation buffer needs half float render targets");
  }
  GLfloat clear[4]{};
  glGetFloatv(GL_COLOR_CLEAR_VALUE, clear);
  glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
  REAL(glClear)(GL_COLOR_BUFFER_BIT);
  glClearColor(clear[0], clear[1], clear[2], clear[3]);
  glBindFramebuffer(GL_FRAMEBUFFER, state.target_framebuffer);
}

// Draws a rectangle with the quad program, with the given render state, and restores what it changes.
struct QuadPass {
  GLuint framebuffer{};
  int width{};
  int height{};
  glm::vec4 rect{-1.0f, -1.0f, 1.0f, 1.0f};
  GLuint texture{};
  glm::vec4 value{1.0f};
  bool blend{};
  GLenum blend_source{GL_ONE};
  GLenum blend_destination{GL_ZERO};
  bool full_color_mask{};
};

void draw_quad(const QuadPass &pass) {
  std::array<GLint, 4> viewport{};
  glGetIntegerv(GL_VIEWPORT, viewport.data());
  GLint blend_source_rgb{};
  GLint blend_destination_rgb{};
  GLint blend_source_alpha{};
  GLint blend_destination_alpha{};
  glGetIntegerv(GL_BLEND_SRC_RGB, &blend_source_rgb);
  glGetIntegerv(GL_BLEND_DST_RGB, &blend_destination_rgb);
  glGetIntegerv(GL_BLEND_SRC_ALPHA, &blend_source_alpha);
  glGetIntegerv(GL_BLEND_DST_ALPHA, &blend_destination_alpha);
  const auto depth_test = REAL(glIsEnabled)(GL_DEPTH_TEST);
  const auto blend = REAL(glIsEnabled)(GL_BLEND);
  const auto cull = REAL(glIsEnabled)(GL_CULL_FACE);

  glBindFramebuffer(GL_FRAMEBUFFER, pass.framebuffer);
  REAL(glViewport)(0, 0, pass.width, pass.height);
  REAL(glDisable)(GL_DEPTH_TEST);
  REAL(glDisable)(GL_CULL_FACE);
  if (pass.blend) {
    REAL(glEnable)(GL_BLEND);
    glBlendFunc(pass.blend_source, pass.blend_destination);
  } else {
    REAL(glDisable)(GL_BLEND);
  }
  if (pass.full_color_mask) {
    REAL(glColorMask)(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
  }

  const auto &program = state.quad_program;
  glUseProgram(program.id());
  set_vec4(program, "u_rect", pass.rect);
  set_vec4(program, "u_value", pass.value);
  set_int(program, "u_use_texture", pass.texture != 0 ? 1 : 0);
  set_int(program, "u_texture", 0);
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, pass.texture);
  glBindVertexArray(state.quad_vao);
  glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
  glBindVertexArray(0);

  const auto &mask = state.color_mask;
  REAL(glColorMask)(mask[0], mask[1], mask[2], mask[3]);
  glBlendFuncSeparate(static_cast<GLenum>(blend_source_rgb),
                      static_cast<GLenum>(blend_destination_rgb),
                      static_cast<GLenum>(blend_source_alpha),
                      static_cast<GLenum>(blend_destination_alpha));
  blend == GL_TRUE ? REAL(glEnable)(GL_BLEND) : REAL(glDisable)(GL_BLEND);
  depth_test == GL_TRUE ? REAL(glEnable)(GL_DEPTH_TEST) : REAL(glDisable)(GL_DEPTH_TEST);
  cull == GL_TRUE ? REAL(glEnable)(GL_CULL_FACE) : REAL(glDisable)(GL_CULL_FACE);
  REAL(glViewport)(viewport[0], viewport[1], viewport[2], viewport[3]);
  glBindFramebuffer(GL_FRAMEBUFFER, state.target_framebuffer);
}

bool set_legacy_capability(const GLenum cap, const bool enabled) {
  if (cap >= GL_LIGHT0 && cap < GL_LIGHT0 + max_lights) {
    state.lights[cap - GL_LIGHT0].enabled = enabled;
    return true;
  }
  switch (cap) {
  case GL_LIGHTING:
    state.lighting = enabled;
    return true;
  case GL_NORMALIZE:
    state.normalize = enabled;
    return true;
  case GL_FOG:
    state.fog = enabled;
    return true;
  case GL_COLOR_MATERIAL:
    state.color_material = enabled;
    if (enabled) {
      glColor4f(state.color.r, state.color.g, state.color.b, state.color.a); // the material takes the current color
    }
    return true;
  case GL_POINT_SMOOTH:
  case GL_LINE_SMOOTH:
    return true; // not emulated
  default:
    return false;
  }
}

void set_material(const GLenum pname, const GLfloat *params) {
  const auto value = glm::make_vec4(params);
  switch (pname) {
  case GL_AMBIENT:
    state.material.ambient = value;
    break;
  case GL_DIFFUSE:
    state.material.diffuse = value;
    break;
  case GL_AMBIENT_AND_DIFFUSE:
    state.material.ambient = value;
    state.material.diffuse = value;
    break;
  case GL_SPECULAR:
    state.material.specular = value;
    break;
  case GL_EMISSION:
    state.material.emission = value;
    break;
  case GL_SHININESS:
    state.material.shininess = params[0];
    break;
  default:
    break;
  }
}
} // namespace

namespace retro {
void init_legacy_gl() {
  const auto pipeline_header = std::string{shader_header};
  state.smooth_program =
      Program{pipeline_header + "#define FLAT\n" + pipeline_vs, pipeline_header + "#define FLAT\n" + pipeline_fs};
  state.flat_program = Program{pipeline_header + "#define FLAT flat\n" + pipeline_vs,
                               pipeline_header + "#define FLAT flat\n" + pipeline_fs};
  state.quad_program = Program{pipeline_header + quad_vs, pipeline_header + quad_fs};

  glGenVertexArrays(1, &state.vao);
  glGenBuffers(1, &state.vbo);
  glBindVertexArray(state.vao);
  glBindBuffer(GL_ARRAY_BUFFER, state.vbo);
  glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void *>(offsetof(Vertex, position)));
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void *>(offsetof(Vertex, normal)));
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void *>(offsetof(Vertex, color)));
  glEnableVertexAttribArray(2);
  glBindVertexArray(0);
  glGenVertexArrays(1, &state.quad_vao);
  glGenTextures(1, &state.pixels_texture);

#ifndef __EMSCRIPTEN__
  REAL(glEnable)(GL_PROGRAM_POINT_SIZE);
#endif

  // OpenGL 1.1 defaults that differ from zero.
  state.lights[0].diffuse = glm::vec4{1.0f};
  state.lights[0].specular = glm::vec4{1.0f};
}

void shutdown_legacy_gl() {
  state.smooth_program.release();
  state.flat_program.release();
  state.quad_program.release();
  glDeleteVertexArrays(1, &state.vao);
  glDeleteVertexArrays(1, &state.quad_vao);
  glDeleteBuffers(1, &state.vbo);
  glDeleteTextures(1, &state.pixels_texture);
  if (state.accum_framebuffer != 0) {
    glDeleteFramebuffers(1, &state.accum_framebuffer);
    glDeleteTextures(1, &state.accum_texture);
  }
  state = State{};
}

void set_render_target(const GLuint framebuffer,
                       const GLuint color_texture,
                       const int width,
                       const int height,
                       const float pixel_scale) {
  state.target_framebuffer = framebuffer;
  state.target_texture = color_texture;
  state.target_width = width;
  state.target_height = height;
  state.pixel_scale = pixel_scale;
  glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
}
} // namespace retro

// Core functions with fixed-function state

void retro_glEnable(const GLenum cap) {
  if (!set_legacy_capability(cap, true)) {
    REAL(glEnable)(cap);
  }
}

void retro_glDisable(const GLenum cap) {
  if (!set_legacy_capability(cap, false)) {
    REAL(glDisable)(cap);
  }
}

GLboolean retro_glIsEnabled(const GLenum cap) {
  if (cap >= GL_LIGHT0 && cap < GL_LIGHT0 + max_lights) {
    return state.lights[cap - GL_LIGHT0].enabled ? GL_TRUE : GL_FALSE;
  }
  switch (cap) {
  case GL_LIGHTING:
    return state.lighting ? GL_TRUE : GL_FALSE;
  case GL_NORMALIZE:
    return state.normalize ? GL_TRUE : GL_FALSE;
  case GL_FOG:
    return state.fog ? GL_TRUE : GL_FALSE;
  case GL_COLOR_MATERIAL:
    return state.color_material ? GL_TRUE : GL_FALSE;
  default:
    return REAL(glIsEnabled)(cap);
  }
}

void retro_glClear(GLbitfield mask) {
  if ((mask & GL_ACCUM_BUFFER_BIT) != 0) {
    ensure_accum_buffer();
    GLfloat clear[4]{};
    glGetFloatv(GL_COLOR_CLEAR_VALUE, clear);
    glBindFramebuffer(GL_FRAMEBUFFER, state.accum_framebuffer);
    REAL(glColorMask)(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glClearColor(state.accum_clear.r, state.accum_clear.g, state.accum_clear.b, state.accum_clear.a);
    REAL(glClear)(GL_COLOR_BUFFER_BIT);
    glClearColor(clear[0], clear[1], clear[2], clear[3]);
    REAL(glColorMask)(state.color_mask[0], state.color_mask[1], state.color_mask[2], state.color_mask[3]);
    glBindFramebuffer(GL_FRAMEBUFFER, state.target_framebuffer);
    mask &= ~static_cast<GLbitfield>(GL_ACCUM_BUFFER_BIT);
  }
  if (mask != 0) {
    REAL(glClear)(mask);
  }
}

void retro_glViewport(const GLint x, const GLint y, const GLsizei width, const GLsizei height) {
  state.viewport = {x, y, width, height};
  const auto scale = state.pixel_scale;
  REAL(glViewport)(static_cast<GLint>(std::lround(static_cast<float>(x) * scale)),
                   static_cast<GLint>(std::lround(static_cast<float>(y) * scale)),
                   static_cast<GLsizei>(std::lround(static_cast<float>(width) * scale)),
                   static_cast<GLsizei>(std::lround(static_cast<float>(height) * scale)));
}

void retro_glPolygonMode(const GLenum face, const GLenum mode) {
  if (face == GL_FRONT || face == GL_FRONT_AND_BACK) {
    state.polygon_mode_front = mode;
  }
  if (face == GL_BACK || face == GL_FRONT_AND_BACK) {
    state.polygon_mode_back = mode;
  }
}

void retro_glColorMask(const GLboolean red, const GLboolean green, const GLboolean blue, const GLboolean alpha) {
  state.color_mask = {red, green, blue, alpha};
  REAL(glColorMask)(red, green, blue, alpha);
}

void retro_glFlush() {}

// Matrices

void glMatrixMode(const GLenum mode) { state.matrix_mode = mode; }

void glLoadIdentity() { current_matrix() = glm::mat4{1.0f}; }

void glPushMatrix() {
  auto &stack = state.matrix_mode == GL_PROJECTION ? state.projection : state.modelview;
  stack.push_back(stack.back());
}

void glPopMatrix() {
  auto &stack = state.matrix_mode == GL_PROJECTION ? state.projection : state.modelview;
  if (stack.size() > 1) {
    stack.pop_back();
  }
}

void glLoadMatrixf(const GLfloat *m) { current_matrix() = glm::make_mat4(m); }

void glMultMatrixf(const GLfloat *m) { current_matrix() *= glm::make_mat4(m); }

void glRotatef(const GLfloat angle, const GLfloat x, const GLfloat y, const GLfloat z) {
  const auto axis = glm::vec3{x, y, z};
  if (glm::length(axis) > 0.0f) {
    current_matrix() = glm::rotate(current_matrix(), glm::radians(angle), axis);
  }
}

void glTranslatef(const GLfloat x, const GLfloat y, const GLfloat z) {
  current_matrix() = glm::translate(current_matrix(), glm::vec3{x, y, z});
}

void glScalef(const GLfloat x, const GLfloat y, const GLfloat z) {
  current_matrix() = glm::scale(current_matrix(), glm::vec3{x, y, z});
}

void glOrtho(const GLdouble left,
             const GLdouble right,
             const GLdouble bottom,
             const GLdouble top,
             const GLdouble z_near,
             const GLdouble z_far) {
  current_matrix() *= glm::mat4{glm::ortho(left, right, bottom, top, z_near, z_far)};
}

void glFrustum(const GLdouble left,
               const GLdouble right,
               const GLdouble bottom,
               const GLdouble top,
               const GLdouble z_near,
               const GLdouble z_far) {
  current_matrix() *= glm::mat4{glm::frustum(left, right, bottom, top, z_near, z_far)};
}

// Immediate mode

void glBegin(const GLenum mode) {
  state.inside_begin = true;
  state.primitive = mode;
  state.vertices.clear();
}

void glEnd() {
  state.inside_begin = false;
  flush_primitive();
  state.vertices.clear();
}

void glVertex3f(const GLfloat x, const GLfloat y, const GLfloat z) {
  state.vertices.push_back({
      glm::vec4{x, y, z, 1.0f},
      state.normal,
      state.color
  });
}

void glVertex2f(const GLfloat x, const GLfloat y) { glVertex3f(x, y, 0.0f); }

void glVertex2i(const GLint x, const GLint y) { glVertex3f(static_cast<GLfloat>(x), static_cast<GLfloat>(y), 0.0f); }

void glVertex3fv(const GLfloat *v) { glVertex3f(v[0], v[1], v[2]); }

void glNormal3f(const GLfloat x, const GLfloat y, const GLfloat z) { state.normal = {x, y, z}; }

void glNormal3fv(const GLfloat *v) { glNormal3f(v[0], v[1], v[2]); }

void glColor4f(const GLfloat r, const GLfloat g, const GLfloat b, const GLfloat a) {
  state.color = {r, g, b, a};
  if (state.color_material) {
    const auto value = std::array<GLfloat, 4>{r, g, b, a};
    set_material(state.color_material_mode, value.data());
  }
}

void glColor3f(const GLfloat r, const GLfloat g, const GLfloat b) { glColor4f(r, g, b, 1.0f); }

void glColor3fv(const GLfloat *v) { glColor4f(v[0], v[1], v[2], 1.0f); }

void glColor4ub(const GLubyte r, const GLubyte g, const GLubyte b, const GLubyte a) {
  glColor4f(static_cast<GLfloat>(r) / 255.0f,
            static_cast<GLfloat>(g) / 255.0f,
            static_cast<GLfloat>(b) / 255.0f,
            static_cast<GLfloat>(a) / 255.0f);
}

void glColor3ub(const GLubyte r, const GLubyte g, const GLubyte b) { glColor4ub(r, g, b, 255); }

// Lighting and materials

void glShadeModel(const GLenum mode) { state.shade_model = mode; }

void glLightfv(const GLenum light, const GLenum pname, const GLfloat *params) {
  if (light < GL_LIGHT0 || light >= GL_LIGHT0 + max_lights) {
    return;
  }
  auto &target = state.lights[light - GL_LIGHT0];
  switch (pname) {
  case GL_AMBIENT:
    target.ambient = glm::make_vec4(params);
    break;
  case GL_DIFFUSE:
    target.diffuse = glm::make_vec4(params);
    break;
  case GL_SPECULAR:
    target.specular = glm::make_vec4(params);
    break;
  case GL_POSITION:
    target.position = state.modelview.back() * glm::make_vec4(params); // stored in eye space, as in OpenGL
    break;
  case GL_SPOT_DIRECTION:
    target.spot_direction = glm::mat3{state.modelview.back()} * glm::make_vec3(params);
    break;
  case GL_SPOT_EXPONENT:
    target.spot_exponent = params[0];
    break;
  case GL_SPOT_CUTOFF:
    target.spot_cutoff = params[0];
    break;
  case GL_CONSTANT_ATTENUATION:
    target.constant_attenuation = params[0];
    break;
  case GL_LINEAR_ATTENUATION:
    target.linear_attenuation = params[0];
    break;
  case GL_QUADRATIC_ATTENUATION:
    target.quadratic_attenuation = params[0];
    break;
  default:
    break;
  }
}

void glLightf(const GLenum light, const GLenum pname, const GLfloat param) { glLightfv(light, pname, &param); }

void glLighti(const GLenum light, const GLenum pname, const GLint param) {
  glLightf(light, pname, static_cast<GLfloat>(param));
}

void glLightModelfv(const GLenum pname, const GLfloat *params) {
  if (pname == GL_LIGHT_MODEL_AMBIENT) {
    state.model_ambient = glm::make_vec4(params);
  }
}

void glMaterialfv(const GLenum face, const GLenum pname, const GLfloat *params) {
  if (face == GL_FRONT || face == GL_FRONT_AND_BACK) {
    set_material(pname, params);
  }
}

void glMaterialf(const GLenum face, const GLenum pname, const GLfloat param) { glMaterialfv(face, pname, &param); }

void glMateriali(const GLenum face, const GLenum pname, const GLint param) {
  glMaterialf(face, pname, static_cast<GLfloat>(param));
}

void glColorMaterial(const GLenum, const GLenum mode) { state.color_material_mode = mode; }

// Fog

void glFogf(const GLenum pname, const GLfloat param) {
  switch (pname) {
  case GL_FOG_MODE:
    state.fog_mode = static_cast<GLenum>(param);
    break;
  case GL_FOG_DENSITY:
    state.fog_density = param;
    break;
  case GL_FOG_START:
    state.fog_start = param;
    break;
  case GL_FOG_END:
    state.fog_end = param;
    break;
  default:
    break;
  }
}

void glFogi(const GLenum pname, const GLint param) { glFogf(pname, static_cast<GLfloat>(param)); }

void glFogfv(const GLenum pname, const GLfloat *params) {
  if (pname == GL_FOG_COLOR) {
    state.fog_color = glm::make_vec4(params);
  } else {
    glFogf(pname, params[0]);
  }
}

// Accumulation buffer

void glClearAccum(const GLfloat red, const GLfloat green, const GLfloat blue, const GLfloat alpha) {
  state.accum_clear = {red, green, blue, alpha};
}

void glAccum(const GLenum op, const GLfloat value) {
  ensure_accum_buffer();
  QuadPass pass{};
  pass.framebuffer = state.accum_framebuffer;
  pass.width = state.accum_width;
  pass.height = state.accum_height;
  pass.full_color_mask = true;
  switch (op) {
  case GL_ACCUM: // accum += color * value
    pass.texture = state.target_texture;
    pass.value = glm::vec4{value};
    pass.blend = true;
    pass.blend_source = GL_ONE;
    pass.blend_destination = GL_ONE;
    break;
  case GL_LOAD: // accum = color * value
    pass.texture = state.target_texture;
    pass.value = glm::vec4{value};
    break;
  case GL_ADD: // accum += value
    pass.value = glm::vec4{value};
    pass.blend = true;
    pass.blend_source = GL_ONE;
    pass.blend_destination = GL_ONE;
    break;
  case GL_MULT: // accum *= value
    pass.value = glm::vec4{value};
    pass.blend = true;
    pass.blend_source = GL_ZERO;
    pass.blend_destination = GL_SRC_COLOR;
    break;
  case GL_RETURN: // color = accum * value, through the color mask
    pass.framebuffer = state.target_framebuffer;
    pass.width = state.target_width;
    pass.height = state.target_height;
    pass.texture = state.accum_texture;
    pass.value = glm::vec4{value};
    pass.full_color_mask = false;
    break;
  default:
    return;
  }
  draw_quad(pass);
}

// Pixels

void glRasterPos2i(const GLint x, const GLint y) {
  const auto clip = state.projection.back() * state.modelview.back() *
                    glm::vec4{static_cast<float>(x), static_cast<float>(y), 0.0f, 1.0f};
  const auto ndc = glm::vec2{clip} / clip.w;
  const auto scale = state.pixel_scale;
  const auto &viewport = state.viewport;
  state.raster_position = {
      (static_cast<float>(viewport[0]) + (ndc.x + 1.0f) * 0.5f * static_cast<float>(viewport[2])) * scale,
      (static_cast<float>(viewport[1]) + (ndc.y + 1.0f) * 0.5f * static_cast<float>(viewport[3])) * scale,
      0.0f,
      1.0f};
}

void glDrawPixels(const GLsizei width,
                  const GLsizei height,
                  const GLenum format,
                  const GLenum type,
                  const void *pixels) {
  glBindTexture(GL_TEXTURE_2D, state.pixels_texture);
  const auto internal_format = format == GL_RGBA ? GL_RGBA8 : GL_RGB8;
  glTexImage2D(GL_TEXTURE_2D, 0, internal_format, width, height, 0, format, type, pixels);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

  // Window coordinates (pixels) to normalized device coordinates of the whole render target.
  const auto to_ndc = [](const float pixel, const int size) { return pixel / static_cast<float>(size) * 2.0f - 1.0f; };
  const auto x0 = state.raster_position.x;
  const auto y0 = state.raster_position.y;
  const auto x1 = x0 + static_cast<float>(width) * state.pixel_scale;
  const auto y1 = y0 + static_cast<float>(height) * state.pixel_scale;

  QuadPass pass{};
  pass.framebuffer = state.target_framebuffer;
  pass.width = state.target_width;
  pass.height = state.target_height;
  pass.rect = {to_ndc(x0, state.target_width),
               to_ndc(y0, state.target_height),
               to_ndc(x1, state.target_width),
               to_ndc(y1, state.target_height)};
  pass.texture = state.pixels_texture;
  draw_quad(pass);
}

// GLU

void gluPerspective(const GLdouble fovy, const GLdouble aspect, const GLdouble z_near, const GLdouble z_far) {
  current_matrix() *= glm::mat4{glm::perspective(glm::radians(fovy), aspect, z_near, z_far)};
}

void gluOrtho2D(const GLdouble left, const GLdouble right, const GLdouble bottom, const GLdouble top) {
  glOrtho(left, right, bottom, top, -1.0, 1.0);
}

void gluLookAt(const GLdouble eye_x,
               const GLdouble eye_y,
               const GLdouble eye_z,
               const GLdouble center_x,
               const GLdouble center_y,
               const GLdouble center_z,
               const GLdouble up_x,
               const GLdouble up_y,
               const GLdouble up_z) {
  current_matrix() *= glm::mat4{glm::lookAt(glm::dvec3{eye_x, eye_y, eye_z},
                                            glm::dvec3{center_x, center_y, center_z},
                                            glm::dvec3{up_x, up_y, up_z})};
}
