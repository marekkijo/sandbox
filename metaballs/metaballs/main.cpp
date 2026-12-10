// Metaballs: balls that merge into one smooth surface when they come close.
//
// A reconstruction of a demo I wrote in 2009 in C++ with OpenGL and nVidia Cg, whose source is lost. What is left is
// a build of an early version with its shaders (per fragment lighting, a color per ball) and a video of the later one
// (glass with reflection, refraction and chromatic dispersion inside a church). Both looks are here. The surface is
// found by marching cubes every frame, as it was then.

#include <gp/gl/misc.hpp>
#include <metaballs_common/field.hpp>
#include <metaballs_common/marching_cubes.hpp>
#include <msc_common/demo_scene.hpp>
#include <msc_common/environment_map.hpp>

#include <gp/gl/buffer_object.hpp>
#include <gp/gl/shader_program.hpp>
#include <gp/gl/vertex_array_object.hpp>

#include <glm/gtc/matrix_inverse.hpp>

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

namespace {
struct Vertex {
  glm::vec3 position{};
  glm::vec3 normal{};
  glm::vec3 color{};
};

/** The surface on the GPU; it is replaced every frame. */
class SurfaceMesh {
public:
  SurfaceMesh() {
    vao_.bind();
    vertex_buffer_.bind();
    const auto attribute = [](const GLuint location, const std::size_t offset) {
      glVertexAttribPointer(location, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void *>(offset));
      glEnableVertexAttribArray(location);
    };
    attribute(0, offsetof(Vertex, position));
    attribute(1, offsetof(Vertex, normal));
    attribute(2, offsetof(Vertex, color));
    index_buffer_.bind();
    gp::gl::VertexArrayObject::unbind();
  }

  void set(const std::vector<Vertex> &vertices, const std::vector<std::uint32_t> &indices) {
    vao_.bind();
    vertex_buffer_.bind();
    vertex_buffer_.set_data(static_cast<GLsizeiptr>(vertices.size() * sizeof(Vertex)), vertices.data(), GL_STREAM_DRAW);
    index_buffer_.set_data(static_cast<GLsizeiptr>(indices.size() * sizeof(std::uint32_t)),
                           indices.data(),
                           GL_STREAM_DRAW);
    size_ = static_cast<GLsizei>(indices.size());
  }

  void draw(const GLenum mode) const {
    vao_.bind();
    glDrawElements(mode, size_, GL_UNSIGNED_INT, nullptr);
  }

private:
  gp::gl::VertexArrayObject vao_{};
  gp::gl::BufferObject vertex_buffer_{GL_ARRAY_BUFFER};
  gp::gl::BufferObject index_buffer_{GL_ELEMENT_ARRAY_BUFFER};
  GLsizei size_{};
};

/** How a ball moves: around the middle on its own path, at its own pace. */
struct Path {
  float radius{};
  glm::vec3 color{};
  glm::vec3 pace{};
  glm::vec3 start{};
};

constexpr auto paths = std::array{
    Path{0.60f, {1.00f, 0.35f, 0.30f}, {0.61f, 0.47f, 0.53f}, {0.0f, 1.3f, 2.1f}},
    Path{0.52f, {0.30f, 0.60f, 1.00f}, {0.43f, 0.71f, 0.37f}, {2.4f, 0.2f, 4.0f}},
    Path{0.56f, {0.40f, 1.00f, 0.45f}, {0.79f, 0.31f, 0.59f}, {4.1f, 3.3f, 0.6f}},
    Path{0.46f, {1.00f, 0.85f, 0.25f}, {0.37f, 0.67f, 0.83f}, {1.2f, 5.0f, 3.1f}},
    Path{0.50f, {0.85f, 0.40f, 1.00f}, {0.53f, 0.89f, 0.41f}, {5.3f, 2.2f, 1.7f}},
    Path{0.44f, {0.30f, 0.95f, 0.95f}, {0.97f, 0.59f, 0.67f}, {3.0f, 4.4f, 5.2f}},
    Path{0.48f, {1.00f, 0.60f, 0.20f}, {0.71f, 0.83f, 0.29f}, {0.7f, 2.9f, 4.6f}},
    Path{0.42f, {0.95f, 0.95f, 0.95f}, {0.47f, 0.41f, 0.91f}, {4.7f, 0.9f, 2.5f}},
};

constexpr auto path_reach = 0.9f; // how far from the middle the centers of the balls go

constexpr auto church = 1;               // the background of the video, in msc::background_names()
constexpr auto church_brightness = 2.0f; // 1 is the cube map as it is, which is how dark the video is

enum Material {
  Glass,
  Painted
};

class MetaballsDemo : public msc::DemoScene {
public:
  MetaballsDemo()
      : DemoScene{"Metaballs"} {
    using demo::Key;
    const auto glass = [this]() { return material_ == Glass; };

    controls().choice("Material", material_, {"Glass", "Painted"}).keys(Key::V);
    controls().range("Balls", ball_count_, 2, static_cast<int>(paths.size())).keys(Key::Minus, Key::Equals);
    controls().range("Detail", detail_, 16, 80).keys(Key::LeftBracket, Key::RightBracket).step(8.0);
    controls().toggle("Balls move", moving_).keys(Key::Space);
    controls().range("Speed", speed_, 0.1f, 3.0f).keys(Key::Comma, Key::Period).rate(1.0);
    controls().range("Refraction ratio", refraction_ratio_, 0.4f, 1.0f).keys(Key::K, Key::L).rate(0.2).when(glass);
    controls().range("Dispersion", dispersion_, 0.0f, 0.1f).keys(Key::N, Key::M).rate(0.03).when(glass);
    controls().range("Fresnel factor", fresnel_, 0.0f, 5.0f).keys(Key::J, Key::I).rate(0.5).when(glass);
    controls().range("Brightness", brightness_, 0.5f, 4.0f).keys(Key::H, Key::U).rate(1.0).when(glass);
    controls().choice("Background", background_, msc::background_names()).keys(Key::B).when(glass).on_change([this]() {
      // The church is dark and was lit up; the other backgrounds look right as they are.
      brightness_ = background_ == church ? church_brightness : 1.0f;
      if (environment_map_) {
        environment_map_->select(background_);
      }
    });
    controls().range("Shininess", shininess_, 1.0f, 200.0f).keys(Key::N, Key::M).rate(40.0).when([this]() {
      return material_ == Painted;
    });
    controls().toggle("Wireframe", wireframe_).keys(Key::W);

    camera_.rotation = {8.0f, -35.0f};
    camera_.distance = 4.0f;
    camera_.min_distance = 2.5f;
    camera_.max_distance = 20.0f;
    clear_color_ = {0.04f, 0.05f, 0.07f, 1.0f};
  }

private:
  void setup() override {
    environment_map_ = std::make_unique<msc::EnvironmentMap>(background_);
    glass_program_ = gp::gl::create_shader_program("shaders/common/environment_object.vs", "shaders/glass.fs");
    light_program_ = gp::gl::create_shader_program("shaders/light.vs", "shaders/light.fs");
    mesh_ = std::make_unique<SurfaceMesh>();
  }

  void teardown() override {
    mesh_.reset();
    light_program_.reset();
    glass_program_.reset();
    environment_map_.reset();
  }

  void animate(const float seconds) override {
    if (moving_) {
      time_ += seconds * speed_;
    }

    field_.balls.clear();
    auto reach = 0.0f;
    for (auto index = std::size_t{0}; index < static_cast<std::size_t>(ball_count_); ++index) {
      const auto &path = paths[index];
      field_.balls.push_back({glm::sin(path.start + path.pace * time_) * path_reach, path.radius, path.color});
      reach += path.radius * path.radius;
    }
    // The field falls below the surface value this far from the nearest center, however the balls stand.
    const auto half_size = path_reach + std::sqrt(reach);
    const auto cell_size = 2.0f * half_size / static_cast<float>(detail_ - 2);
    const auto origin = glm::vec3{-half_size - cell_size};

    field_.sample(values_, detail_, origin, cell_size);
    vertices_.clear();
    const auto &triangles =
        marching_cubes_.polygonize(values_,
                                   detail_,
                                   origin,
                                   cell_size,
                                   metaballs::Field::surface_value,
                                   [this](const glm::vec3 &position) {
                                     vertices_.push_back({position, field_.normal(position), field_.color(position)});
                                   });
    if (wireframe_) {
      lines_.clear();
      for (auto at = std::size_t{0}; at + 2 < triangles.size(); at += 3) {
        for (const auto corner : {0u, 1u, 1u, 2u, 2u, 0u}) {
          lines_.push_back(triangles[at + corner]);
        }
      }
      mesh_->set(vertices_, lines_);
    } else {
      mesh_->set(vertices_, triangles);
    }
  }

  void draw(const glm::mat4 &projection, const glm::mat4 &view) override {
    auto &program = material_ == Glass ? *glass_program_ : *light_program_;
    if (material_ == Glass) {
      environment_map_->draw(projection, view, brightness_);
      program.use();
      program.set_uniform("cube_decal", 0);
      glActiveTexture(GL_TEXTURE0);
      environment_map_->texture().bind();
      program.set_uniform("model_view_i", glm::inverse(view));
      program.set_uniform("brightness", brightness_);
      program.set_uniform("eta", refraction_ratio_ + glm::vec3{dispersion_, 0.0f, -dispersion_});
      program.set_uniform("fresnel", fresnel_);
    } else {
      program.use();
      program.set_uniform("global_ambient", glm::vec3{0.35f});
      program.set_uniform("light_color", glm::vec3{1.0f});
      program.set_uniform("light_position", glm::vec3{4.0f, 5.0f, 3.0f});
      program.set_uniform("ke", glm::vec3{0.0f});
      program.set_uniform("ka", glm::vec3{1.0f});
      program.set_uniform("kd", glm::vec3{0.75f});
      program.set_uniform("ks", glm::vec3{0.6f});
      program.set_uniform("shininess", shininess_);
    }
    program.set_uniform("model_view_proj", projection * view);
    program.set_uniform("model_view", view);
    program.set_uniform("model_view_it", glm::inverseTranspose(view));
    mesh_->draw(wireframe_ ? GL_LINES : GL_TRIANGLES);
  }

  int material_{Glass};
  int ball_count_{5};
  int detail_{48};
  bool moving_{true};
  float speed_{1.0f};
  float refraction_ratio_{0.66f};
  float dispersion_{0.02f};
  float fresnel_{1.0f};
  int background_{church};
  float brightness_{church_brightness};
  float shininess_{60.0f};
  bool wireframe_{};
  float time_{};

  metaballs::Field field_{};
  metaballs::MarchingCubes marching_cubes_{};
  std::vector<float> values_{};
  std::vector<Vertex> vertices_{};
  std::vector<std::uint32_t> lines_{};

  std::unique_ptr<msc::EnvironmentMap> environment_map_{};
  std::unique_ptr<gp::gl::ShaderProgram> glass_program_{};
  std::unique_ptr<gp::gl::ShaderProgram> light_program_{};
  std::unique_ptr<SurfaceMesh> mesh_{};
};
} // namespace

int main(int, char *[]) {
  MetaballsDemo demo;
  return demo.run();
}
