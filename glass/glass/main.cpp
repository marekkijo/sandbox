// Glass (2026): light that is refracted as many times as it really is, on the way in, inside and on the way out, with
// an index of refraction for every wavelength, so white light splits into colors. Inside the glass the medium can be
// turbid (light scatters in it) or graded (its index grows towards the inside, so light bends on its way).
//
// A new take on two demos of 2009, chromatic dispersion and metaballs, which refracted the light once, at the first
// surface, with an index per color channel. Everything is traced per pixel in a fragment shader; see
// shaders/trace.fs.

#include <glass_common/mesh.hpp>
#include <glass_common/optics.hpp>
#include <glass_common/stl.hpp>
#include <msc_common/environment_map.hpp>

#include <demo_kit/orbit_camera.hpp>
#include <demo_kit/scene.hpp>

#include <gp/gl/framebuffer.hpp>
#include <gp/gl/gl.hpp>
#include <gp/gl/misc.hpp>
#include <gp/gl/shader_program.hpp>
#include <gp/gl/texture_object.hpp>
#include <gp/gl/vertex_array_object.hpp>

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#ifdef __EMSCRIPTEN__
# include <emscripten/html5.h>
#endif

#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <memory>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {
constexpr auto lambda_min = 380.0f;
constexpr auto lambda_max = 730.0f;
constexpr auto max_balls = 8;

enum Renderer {
  PathTracer,
  RayTree,
  Classic
};

struct Material {
  const char *name;
  float index;
  float abbe;
};

// Index at 587.6 nm and Abbe number
constexpr auto materials = std::array<Material, 5>{
    {
     {"Water", 1.333f, 55.7f},
     {"Crown glass", 1.5168f, 64.17f},
     {"Flint glass", 1.6200f, 36.4f},
     {"Diamond", 2.417f, 55.3f},
     {"Exaggerated", 1.60f, 9.0f},
     }
};

struct Tint {
  const char *name;
  glm::vec3 color; // what is left of white light after one unit of length at strength 1
};

constexpr auto tints = std::array<Tint, 6>{
    {
     {"None", {1.0f, 1.0f, 1.0f}},
     {"Amber", {0.95f, 0.65f, 0.2f}},
     {"Ruby", {0.9f, 0.12f, 0.2f}},
     {"Emerald", {0.15f, 0.8f, 0.35f}},
     {"Sapphire", {0.15f, 0.3f, 0.9f}},
     {"Smoke", {0.5f, 0.5f, 0.5f}},
     }
};

struct Model {
  const char *name;
  const char *file;
  glm::vec3 up;
};

// The signed distance shapes come first, in the order of shape_distance() in the shader, then the meshes.
constexpr auto sdf_shapes = std::array{"Metaballs", "Sphere", "Prism", "Diamond", "Rounded cube", "Lens"};
constexpr auto models = std::array<Model, 4>{
    {
     {"Goblet", "data/models/goblet.stl", {0.0f, 1.0f, 0.0f}},
     {"Head", "data/models/head.stl", {0.0f, 1.0f, 0.0f}},
     {"Fish", "data/models/fish.stl", {0.0f, 0.0f, 1.0f}},
     {"Rose", "data/models/rose.stl", {0.0f, 0.0f, 1.0f}},
     }
};

// After the photographed backgrounds of msc::EnvironmentMap come three drawn by the shader itself, brighter than a
// photograph can be: a studio with soft boxes, a sunset and a checkerboard room. The generated maps of the same names
// in EnvironmentMap are left out.
constexpr auto shader_backgrounds = std::array{"Studio", "Sunset", "Checkerboard"};

std::vector<std::string> photographed_backgrounds() {
  auto names = std::vector<std::string>{};
  for (const auto &name : msc::background_names()) {
    if (std::find(shader_backgrounds.begin(), shader_backgrounds.end(), name) == shader_backgrounds.end()) {
      names.push_back(name);
    }
  }
  return names;
}

std::string read_file(const std::string &path) {
  auto file = std::ifstream{path, std::ios::binary};
  if (!file) {
    throw std::runtime_error("Couldn't open " + path);
  }
  return {std::istreambuf_iterator<char>{file}, std::istreambuf_iterator<char>{}};
}

/** A uniform the compiler removed is not an error here: the variants of the shader use different ones. */
class Uniforms {
public:
  explicit Uniforms(const gp::gl::ShaderProgram &program)
      : program_{program} {}

  GLint location(const std::string &name) {
    const auto found = locations_.find(name);
    if (found != locations_.end()) {
      return found->second;
    }
    return locations_[name] = glGetUniformLocation(program_.id(), name.c_str());
  }

  void set(const std::string &name, const int value) { glUniform1i(location(name), value); }

  void set(const std::string &name, const float value) { glUniform1f(location(name), value); }

  void set(const std::string &name, const glm::vec2 &value) { glUniform2fv(location(name), 1, glm::value_ptr(value)); }

  void set(const std::string &name, const glm::vec3 &value) { glUniform3fv(location(name), 1, glm::value_ptr(value)); }

  void set(const std::string &name, const glm::mat3 &value) {
    glUniformMatrix3fv(location(name), 1, GL_FALSE, glm::value_ptr(value));
  }

  void set(const std::string &name, const std::vector<glm::vec4> &values) {
    glUniform4fv(location(name), static_cast<GLsizei>(values.size()), glm::value_ptr(values.front()));
  }

private:
  const gp::gl::ShaderProgram &program_;
  std::map<std::string, GLint> locations_{};
};

struct Variant {
  std::unique_ptr<gp::gl::ShaderProgram> program{};
  std::unique_ptr<Uniforms> uniforms{};
};

/** A mesh in three float textures, as the shader reads it. */
struct MeshTextures {
  gp::gl::TextureObject triangles{GL_TEXTURE_2D};
  gp::gl::TextureObject normals{GL_TEXTURE_2D};
  gp::gl::TextureObject nodes{GL_TEXTURE_2D};
};

void upload(gp::gl::TextureObject &texture, const std::vector<glm::vec4> &texels) {
  texture.bind();
  glTexImage2D(GL_TEXTURE_2D,
               0,
               GL_RGBA32F,
               glass::TracedMesh::texture_width,
               glass::TracedMesh::rows(texels),
               0,
               GL_RGBA,
               GL_FLOAT,
               texels.data());
  texture.set_parameter(GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  texture.set_parameter(GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  texture.set_parameter(GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  texture.set_parameter(GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}

/** Two images that take turns: the frame is added to one while the other is read. */
class Accumulator {
public:
  Accumulator(const int width, const int height)
      : width_{width}
      , height_{height} {
    // 32-bit floats keep adding up for thousands of frames; WebGL 2 renders into them with EXT_color_buffer_float.
    for (const auto format : {GL_RGBA32F, GL_RGBA16F, GL_RGBA8}) {
      if (create(format)) {
        return;
      }
    }
    throw std::runtime_error("No color format to render into");
  }

  int width() const { return width_; }

  int height() const { return height_; }

  /** Binds the image to write and the other one to unit 0 to read. */
  void begin() const {
    framebuffers_[1 - current_].bind();
    glViewport(0, 0, width_, height_);
    glActiveTexture(GL_TEXTURE0);
    textures_[current_].bind();
  }

  void swap() { current_ = 1 - current_; }

  /** The last complete image. */
  const gp::gl::TextureObject &complete() const { return textures_[current_]; }

  /** The image being written: only the strips done in this pass are valid. */
  const gp::gl::TextureObject &partial() const { return textures_[1 - current_]; }

private:
  bool create(const GLenum format) {
    for (auto i = 0; i < 2; ++i) {
      textures_[i] = gp::gl::TextureObject{GL_TEXTURE_2D};
      textures_[i].bind();
      const auto type = format == GL_RGBA8 ? GL_UNSIGNED_BYTE : GL_FLOAT;
      glTexImage2D(GL_TEXTURE_2D, 0, static_cast<GLint>(format), width_, height_, 0, GL_RGBA, type, nullptr);
      textures_[i].set_parameter(GL_TEXTURE_MIN_FILTER, GL_NEAREST);
      textures_[i].set_parameter(GL_TEXTURE_MAG_FILTER, GL_NEAREST);
      framebuffers_[i] = gp::gl::Framebuffer{};
      framebuffers_[i].bind();
      framebuffers_[i].attach(GL_COLOR_ATTACHMENT0, textures_[i]);
      if (!framebuffers_[i].is_complete()) {
        gp::gl::Framebuffer::unbind();
        return false;
      }
      glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
      glClear(GL_COLOR_BUFFER_BIT);
    }
    gp::gl::Framebuffer::unbind();
    return true;
  }

  int width_{};
  int height_{};
  int current_{};
  std::array<gp::gl::TextureObject, 2> textures_{gp::gl::TextureObject{GL_TEXTURE_2D},
                                                 gp::gl::TextureObject{GL_TEXTURE_2D}};
  std::array<gp::gl::Framebuffer, 2> framebuffers_{};
};

/** How a metaball moves: around the middle on its own path, at its own pace. */
struct BallPath {
  glm::vec3 amplitude;
  glm::vec3 pace;
  glm::vec3 phase;
  float radius;
};

constexpr auto ball_paths = std::array<BallPath, 5>{
    {
     {{0.55f, 0.25f, 0.45f}, {0.53f, 0.71f, 0.37f}, {0.0f, 1.0f, 2.0f}, 0.48f},
     {{0.45f, 0.30f, 0.55f}, {0.41f, 0.29f, 0.61f}, {2.1f, 0.3f, 4.0f}, 0.42f},
     {{0.60f, 0.20f, 0.35f}, {0.67f, 0.47f, 0.31f}, {4.2f, 2.2f, 1.0f}, 0.38f},
     {{0.35f, 0.35f, 0.60f}, {0.23f, 0.59f, 0.43f}, {1.3f, 3.7f, 5.1f}, 0.40f},
     {{0.50f, 0.15f, 0.50f}, {0.37f, 0.83f, 0.53f}, {5.5f, 4.4f, 0.7f}, 0.34f},
     }
};

class GlassDemo : public demo::Scene {
public:
  GlassDemo()
      : Scene{"Glass"} {
    using demo::Key;
    auto shape_names = std::vector<std::string>{sdf_shapes.begin(), sdf_shapes.end()};
    for (const auto &model : models) {
      shape_names.emplace_back(model.name);
    }
    auto material_names = std::vector<std::string>{};
    for (const auto &material : materials) {
      material_names.emplace_back(material.name);
    }
    material_names.emplace_back("Custom");
    auto tint_names = std::vector<std::string>{};
    for (const auto &tint : tints) {
      tint_names.emplace_back(tint.name);
    }

    controls().choice("Renderer", renderer_, {"Path tracing", "Ray tree", "As in 2009"}).keys(Key::R);
    controls().choice("Shape", shape_, shape_names).keys(Key::Left, Key::Right);
    controls().toggle("Balls move", animate_).keys(Key::Space).when([this] { return shape_ == 0; });
    controls().range("Blend", blend_, 0.05f, 1.0f).keys(Key::D, Key::E).rate(0.5).when([this] { return shape_ == 0; });
    controls().choice("Material", material_, material_names).keys(Key::M).on_change([this] { apply_material(); });
    controls()
        .range("Index of refraction", index_, 1.0f, 2.6f)
        .keys(Key::Comma, Key::Period)
        .step(0.001)
        .rate(0.3)
        .when([this] { return material_ == custom_material(); });
    controls()
        .range("Abbe number (less is more dispersion)", abbe_, 3.0f, 100.0f)
        .keys(Key::Semicolon, Key::Apostrophe)
        .step(0.1)
        .rate(20.0)
        .when([this] { return material_ == custom_material(); });
    controls().choice("Medium", medium_, {"Clear", "Turbid", "Graded index", "Turbid and graded"}).keys(Key::N);
    controls().range("Turbidity", turbidity_, 0.1f, 20.0f).keys(Key::J, Key::K).rate(5.0).when([this] {
      return medium_ == 1 || medium_ == 3;
    });
    controls().range("Scattering forward", anisotropy_, -0.9f, 0.9f).keys(Key::U, Key::I).when([this] {
      return medium_ == 1 || medium_ == 3;
    });
    controls().range("Index growth inside", graded_delta_, 0.0f, 0.8f).keys(Key::G, Key::H).when([this] {
      return medium_ >= 2;
    });
    controls().range("Growth depth", graded_depth_, 0.05f, 1.0f).keys(Key::Z, Key::X).when([this] {
      return medium_ >= 2 && !is_mesh();
    });
    controls().choice("Tint", tint_, tint_names).keys(Key::T);
    controls().range("Tint strength", tint_strength_, 0.0f, 3.0f).keys(Key::O, Key::P).when([this] {
      return tint_ != 0;
    });
    controls().range("Bounces", bounces_, 1, 48).keys(Key::LeftBracket, Key::RightBracket).when([this] {
      return renderer_ != Classic;
    });
    controls().range("Wavelengths", wavelengths_, 3, 24).keys(Key::Minus, Key::Equals).when([this] {
      return renderer_ == RayTree;
    });
    controls().range("Samples per frame", samples_, 1, 16).keys(Key::Number9, Key::Number0);
    controls().choice("Resolution", resolution_, {"Full", "Half", "Quarter"}).keys(Key::C);
    auto background_names = photographed_backgrounds();
    photographed_count_ = static_cast<int>(background_names.size());
    background_names.insert(background_names.end(), shader_backgrounds.begin(), shader_backgrounds.end());
    controls().choice("Background", environment_, background_names).keys(Key::B);
    controls().range("Background brightness", environment_brightness_, 0.1f, 4.0f).keys(Key::Q, Key::W);
    controls().toggle("Floor and lamp", floor_on_).keys(Key::F);
    controls().range("Lamp size", lamp_radius_, 0.05f, 1.0f).keys(Key::Number7, Key::Number8).when([this] {
      return floor_on_;
    });
    controls().range("Lamp brightness", lamp_brightness_, 0.0f, 4.0f).keys(Key::Down, Key::Up).when([this] {
      return floor_on_;
    });
    controls().range("Exposure", exposure_, 0.1f, 4.0f).keys(Key::A, Key::S);

    controls().pointer(demo::PointerInput::Drag, "Rotate");
    controls().pointer(demo::PointerInput::DragSecondary, "Move the lamp");
    controls().pointer(demo::PointerInput::Zoom, "Zoom");

    camera_.distance = 4.6f;
    camera_.rotation = {18.0f, -25.0f};
    camera_.min_distance = 1.5f;
    camera_.max_distance = 12.0f;
    camera_.field_of_view = 45.0f;
    apply_material();
  }

private:
  void setup() override {
    trace_source_ = read_file("shaders/trace.fs");
    const auto quad = read_file("shaders/quad.vs");
    quad_source_ = quad;
    display_ = gp::gl::create_shader_program_from_source(quad, read_file("shaders/display.fs"));
    response_norm_ = glass::average_response(lambda_min, lambda_max);
    empty_vao_ = std::make_unique<gp::gl::VertexArrayObject>();
#ifdef __EMSCRIPTEN__
    emscripten_webgl_enable_extension(emscripten_webgl_get_current_context(), "EXT_color_buffer_float");
#endif
  }

  void teardown() override {
    variants_.clear();
    empty_vao_.reset();
    display_.reset();
    accumulator_.reset();
    meshes_.clear();
    environment_map_.reset();
  }

  void update(const float seconds) override {
    if (animate_ && shape_ == 0 && strip_ == 0) {
      time_ += seconds;
    }
    frame_seconds_ = glm::mix(frame_seconds_, std::min(seconds, 1.0f), 0.3f);
  }

  void pointer_dragged(const glm::vec2 &delta) override { camera_.rotate(delta); }

  void pointer_dragged_secondary(const glm::vec2 &delta) override {
    lamp_angles_.x += delta.x * 0.4f;
    lamp_angles_.y = std::clamp(lamp_angles_.y - delta.y * 0.3f, 8.0f, 85.0f);
  }

  void pointer_zoomed(const float factor) override { camera_.zoom(factor); }

  void draw() override {
    const auto divisor = 1 << resolution_;
    const auto width = std::max(1, this->width() / divisor);
    const auto height = std::max(1, this->height() / divisor);
    if (!accumulator_ || accumulator_->width() != width || accumulator_->height() != height) {
      accumulator_ = std::make_unique<Accumulator>(width, height);
      frames_ = 0;
    }

    auto &variant = this->variant(renderer_, is_mesh());
    variant.program->use();
    auto &u = *variant.uniforms;

    const auto view = camera_.view() * glm::translate(glm::mat4{1.0f}, glm::vec3{0.0f, 0.15f, 0.0f});
    const auto camera = glm::inverse(view);
    const auto aspect = static_cast<float>(width) / static_cast<float>(height);
    const auto tan_y = std::tan(glm::radians(camera_.field_of_view) * 0.5f);
    const auto cauchy = glass::Cauchy::from_abbe(index_, abbe_);
    const auto tint = tints[static_cast<std::size_t>(tint_)].color;
    const auto absorption = -glm::log(glm::max(tint, glm::vec3{1e-3f})) * tint_strength_;
    const auto lamp = lamp_position();
    const auto lamp_radiance = glm::vec3{1.0f, 0.96f, 0.9f} * lamp_brightness_ * 6.0f / (lamp_radius_ * lamp_radius_);
    const auto balls = ball_positions();

    // A photographed map may still be on its way on a web page: the previous one is shown until it arrives.
    environment_map().select(environment_ < photographed_count_ ? photographed_index(environment_) : 0);
    const auto shown_map = static_cast<float>(environment_map().texture().id());

    // Anything that changes the picture starts the adding up again.
    const auto state = std::vector<float>{static_cast<float>(renderer_),
                                          static_cast<float>(shape_),
                                          blend_,
                                          index_,
                                          abbe_,
                                          static_cast<float>(medium_),
                                          turbidity_,
                                          anisotropy_,
                                          graded_delta_,
                                          graded_depth_,
                                          static_cast<float>(tint_),
                                          tint_strength_,
                                          static_cast<float>(bounces_),
                                          static_cast<float>(wavelengths_),
                                          static_cast<float>(environment_),
                                          environment_brightness_,
                                          floor_on_ ? 1.0f : 0.0f,
                                          lamp_radius_,
                                          lamp_brightness_,
                                          lamp.x,
                                          lamp.z,
                                          lamp.y,
                                          camera[3].x,
                                          camera[3].y,
                                          camera[3].z,
                                          camera[0].x,
                                          camera[0].y,
                                          camera[0].z,
                                          camera[1].x,
                                          camera[1].y,
                                          camera[1].z,
                                          time_,
                                          static_cast<float>(width),
                                          static_cast<float>(height),
                                          shown_map};
    // A browser gives up on the WebGL context when one piece of GPU work runs too long (a few seconds: the GPU
    // watchdog), and after a few such losses it refuses WebGL to the page until it is restarted. So a frame traces
    // only a strip of the image, one strip after another, and the number of strips follows how long frames take.
    // A change of what is drawn starts with many strips, to be safe, and they merge again while frames are quick.
    const auto structure = std::vector<float>{static_cast<float>(renderer_),
                                              static_cast<float>(shape_),
                                              static_cast<float>(medium_),
                                              static_cast<float>(bounces_),
                                              static_cast<float>(wavelengths_),
                                              static_cast<float>(samples_),
                                              static_cast<float>(width),
                                              static_cast<float>(height)};
    if (structure != last_structure_) {
      last_structure_ = structure;
      strips_ = std::max(strips_, safe_strips);
      frame_seconds_ = 0.0f;
    }
    if (state != last_state_) {
      last_state_ = state;
      frames_ = 0;
      strip_ = 0;
    }
    if (strip_ == 0) {
      if (frame_seconds_ > slow_frame && strips_ < max_strips) {
        strips_ *= 2;
      } else if (frame_seconds_ < quick_frame && strips_ > 1) {
        strips_ /= 2;
      }
      pass_seed_ = frame_counter_++ % 1000000;
    }
    // While the balls move, old frames fade instead of adding up for ever.
    auto blend = 1.0f / static_cast<float>(frames_ + 1);
    if (animate_ && shape_ == 0) {
      blend = std::max(blend, renderer_ == PathTracer ? 0.25f : 0.6f);
    }

    u.set("resolution", glm::vec2{static_cast<float>(width), static_cast<float>(height)});
    u.set("frame", static_cast<int>(pass_seed_));
    u.set("samples", samples_);
    u.set("blend", blend);
    u.set("accumulated", 0);
    u.set("camera_position", glm::vec3{camera[3]});
    u.set("camera_basis", glm::mat3{camera});
    u.set("tan_half_fov", glm::vec2{tan_y * aspect, tan_y});
    // 0: the cube map; 2, 3, 4: studio, sunset, checkerboard room in the shader
    u.set("environment", environment_ < photographed_count_ ? 0 : environment_ - photographed_count_ + 2);
    u.set("cube_map", 1);
    u.set("environment_brightness", environment_brightness_ * (environment_ == 1 ? 2.0f : 1.0f));
    u.set("floor_on", floor_on_ ? 1 : 0);
    u.set("light_position", lamp);
    u.set("light_radius", lamp_radius_);
    u.set("light_radiance", lamp_radiance);
    u.set("shape", std::min(shape_, static_cast<int>(sdf_shapes.size()) - 1));
    u.set("balls", balls);
    u.set("ball_count", static_cast<int>(ball_paths.size()));
    u.set("smoothness", blend_);
    u.set("cauchy_a", cauchy.a);
    u.set("cauchy_b", cauchy.b);
    u.set("response_norm", response_norm_);
    u.set("medium", medium_);
    u.set("absorption", absorption);
    u.set("scattering", turbidity_);
    u.set("anisotropy", anisotropy_);
    u.set("graded_delta", graded_delta_);
    u.set("graded_depth", graded_depth_);
    u.set("max_bounces", bounces_);
    u.set("wavelengths", wavelengths_);

    glActiveTexture(GL_TEXTURE1);
    environment_map().texture().bind();
    if (is_mesh()) {
      const auto &mesh = this->mesh(shape_ - static_cast<int>(sdf_shapes.size()));
      glActiveTexture(GL_TEXTURE2);
      mesh.triangles.bind();
      glActiveTexture(GL_TEXTURE3);
      mesh.normals.bind();
      glActiveTexture(GL_TEXTURE4);
      mesh.nodes.bind();
      u.set("mesh_triangles", 2);
      u.set("mesh_normals", 3);
      u.set("mesh_nodes", 4);
    }

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_BLEND);
    empty_vao_->bind();
    accumulator_->begin();
    const auto strip_height = (height + strips_ - 1) / strips_;
    glEnable(GL_SCISSOR_TEST);
    glScissor(0, strip_ * strip_height, width, strip_height);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glDisable(GL_SCISSOR_TEST);
    glFlush();
    if (++strip_ >= strips_ || strip_ * strip_height >= height) {
      strip_ = 0;
      accumulator_->swap();
      ++frames_;
    }

    // The strips done in this pass come from the new image, the rest from the last complete one.
    gp::gl::Framebuffer::unbind();
    glViewport(0, 0, this->width(), this->height());
    display_->use();
    display_->set_uniform("image", 0);
    display_->set_uniform("exposure", exposure_);
    glActiveTexture(GL_TEXTURE0);
    accumulator_->complete().bind();
    glDrawArrays(GL_TRIANGLES, 0, 3);
    if (strip_ > 0) {
      const auto done = strip_ * strip_height * this->height() / height;
      accumulator_->partial().bind();
      glEnable(GL_SCISSOR_TEST);
      glScissor(0, 0, this->width(), done);
      glDrawArrays(GL_TRIANGLES, 0, 3);
      glDisable(GL_SCISSOR_TEST);
    }
    gp::gl::VertexArrayObject::unbind();
  }

  bool is_mesh() const { return shape_ >= static_cast<int>(sdf_shapes.size()); }

  int custom_material() const { return static_cast<int>(materials.size()); }

  void apply_material() {
    if (material_ < custom_material()) {
      index_ = materials[static_cast<std::size_t>(material_)].index;
      abbe_ = materials[static_cast<std::size_t>(material_)].abbe;
    }
  }

  glm::vec3 lamp_position() const {
    const auto azimuth = glm::radians(lamp_angles_.x);
    const auto elevation = glm::radians(lamp_angles_.y);
    return glm::vec3{std::cos(elevation) * std::sin(azimuth),
                     std::sin(elevation),
                     std::cos(elevation) * std::cos(azimuth)} *
               4.5f +
           glm::vec3{0.0f, -1.0f, 0.0f};
  }

  std::vector<glm::vec4> ball_positions() const {
    auto balls = std::vector<glm::vec4>(max_balls, glm::vec4{0.0f});
    for (std::size_t i = 0; i < ball_paths.size(); ++i) {
      const auto &path = ball_paths[i];
      const auto angle = path.pace * time_ + path.phase;
      balls[i] = glm::vec4{
          glm::sin(angle) * path.amplitude + glm::vec3{0.0f, 0.05f, 0.0f},
          path.radius
      };
    }
    return balls;
  }

  Variant &variant(const int renderer, const bool mesh) {
    const auto key = renderer * 2 + (mesh ? 1 : 0);
    auto &variant = variants_[key];
    if (!variant.program) {
      const auto defines =
          "#define RENDERER " + std::to_string(renderer) + "\n#define MESH " + std::to_string(mesh ? 1 : 0) + "\n";
      variant.program = gp::gl::create_shader_program_from_source(quad_source_, defines + trace_source_);
      variant.uniforms = std::make_unique<Uniforms>(*variant.program);
    }
    return variant;
  }

  const MeshTextures &mesh(const int index) {
    auto &textures = meshes_[index];
    if (!textures) {
      const auto &model = models[static_cast<std::size_t>(index)];
      const auto traced = glass::build_traced_mesh(glass::load_stl(model.file), model.up);
      textures = std::make_unique<MeshTextures>();
      upload(textures->triangles, traced.triangles);
      upload(textures->normals, traced.normals);
      upload(textures->nodes, traced.nodes);
    }
    return *textures;
  }

  msc::EnvironmentMap &environment_map() {
    if (!environment_map_) {
      environment_map_ = std::make_unique<msc::EnvironmentMap>(0);
    }
    return *environment_map_;
  }

  /** The index in msc::background_names() of the n-th photographed background. */
  static int photographed_index(const int n) {
    const auto name = photographed_backgrounds()[static_cast<std::size_t>(n)];
    const auto &all = msc::background_names();
    return static_cast<int>(std::find(all.begin(), all.end(), name) - all.begin());
  }

  int renderer_{PathTracer};
  int shape_{0};
  bool animate_{false};
  int material_{1};
  float index_{1.5168f};
  float abbe_{64.17f};
  int medium_{0};
  float turbidity_{2.0f};
  float anisotropy_{0.3f};
  float blend_{0.45f}; // how far apart the metaballs start to merge
  float graded_delta_{0.35f};
  float graded_depth_{0.5f};
  int tint_{0};
  float tint_strength_{1.0f};
  int bounces_{16};
  int wavelengths_{8};
  int samples_{1};
  int resolution_{1};
  int environment_{0};
  float environment_brightness_{1.0f};
  bool floor_on_{true};
  float lamp_radius_{0.3f};
  float lamp_brightness_{2.0f};
  float exposure_{1.0f};
  glm::vec2 lamp_angles_{40.0f, 50.0f};

  demo::OrbitCamera camera_{};
  float time_{2.0f}; // the balls start where they look merged
  int frames_{};
  static constexpr int safe_strips = 16;
  static constexpr int max_strips = 64;
  static constexpr float slow_frame = 0.06f;  // seconds
  static constexpr float quick_frame = 0.02f; // seconds
  int strips_{safe_strips};
  int strip_{};
  unsigned pass_seed_{};
  float frame_seconds_{};
  std::vector<float> last_structure_{};
  unsigned frame_counter_{};
  glm::vec3 response_norm_{1.0f};
  std::vector<float> last_state_{};

  std::string trace_source_{};
  std::string quad_source_{};
  std::map<int, Variant> variants_{};
  std::unique_ptr<gp::gl::ShaderProgram> display_{};
  std::unique_ptr<Accumulator> accumulator_{};
  std::map<int, std::unique_ptr<MeshTextures>> meshes_{};
  std::unique_ptr<msc::EnvironmentMap> environment_map_{};
  int photographed_count_{};
  std::unique_ptr<gp::gl::VertexArrayObject> empty_vao_{}; // created with the OpenGL context
};
} // namespace

int main(int, char *[]) {
  GlassDemo demo;
  return demo.run();
}
