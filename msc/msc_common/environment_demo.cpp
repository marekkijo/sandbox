#include "environment_demo.hpp"

#include <gp/gl/misc.hpp>

#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <array>
#include <cstddef>
#include <span>
#include <utility>

namespace msc {
namespace {
enum class Shape {
  Torus,
  Sphere,
  TorusKnot,
  Cube
};

/** One object of a model: its shape, where it is, how big and the color of the glass. */
struct Part {
  Shape shape{};
  glm::vec3 position{};
  float scale{1.0f};
  glm::vec4 color{1.0f};
};

constexpr auto torus = std::array{Part{Shape::Torus}};
constexpr auto sphere = std::array{Part{Shape::Sphere}};
constexpr auto torus_knot = std::array{Part{Shape::TorusKnot}};
constexpr auto cube = std::array{Part{Shape::Cube}};

constexpr auto three_balls = std::array{
    Part{Shape::Sphere, {-0.85f, -0.5f, 0.0f}, 0.75f,  {1.0f, 0.3f, 0.3f, 1.0f}},
    Part{Shape::Sphere,  {0.85f, -0.5f, 0.0f}, 0.75f, {0.3f, 1.0f, 0.35f, 1.0f}},
    Part{Shape::Sphere,   {0.0f, 0.97f, 0.0f}, 0.75f, {0.35f, 0.5f, 1.0f, 1.0f}},
};

// The four spheres of the original Fresnel demos, each tinting the refracted light differently.
constexpr auto four_balls = std::array{
    Part{Shape::Sphere,   {0.0f, 0.75f, 1.0f}, 1.0f,   {1.0f, 1.0f, 1.0f, 1.0f}},
    Part{Shape::Sphere, {-1.0f, -0.75f, 0.0f}, 1.0f, {1.0f, 0.25f, 0.25f, 1.0f}},
    Part{Shape::Sphere,  {1.0f, -0.75f, 0.0f}, 1.0f, {0.25f, 1.0f, 0.25f, 1.0f}},
    Part{Shape::Sphere,  {0.0f, 0.75f, -1.0f}, 1.0f, {0.25f, 0.25f, 1.0f, 1.0f}},
};

std::span<const Part> parts(const int model) {
  switch (model) {
  case EnvironmentDemo::Sphere:
    return sphere;
  case EnvironmentDemo::ThreeBalls:
    return three_balls;
  case EnvironmentDemo::FourBalls:
    return four_balls;
  case EnvironmentDemo::TorusKnot:
    return torus_knot;
  case EnvironmentDemo::RoundedCube:
    return cube;
  default:
    return torus;
  }
}

/** How far the camera stands from each model when it is picked. */
float camera_distance(const int model) {
  switch (model) {
  case EnvironmentDemo::ThreeBalls:
    return 4.0f;
  case EnvironmentDemo::FourBalls:
    return 4.5f;
  case EnvironmentDemo::Sphere:
  case EnvironmentDemo::RoundedCube:
    return 3.5f;
  default:
    return 3.0f;
  }
}
} // namespace

EnvironmentDemo::EnvironmentDemo(std::string title, std::string fragment_shader, const Model model)
    : DemoScene{std::move(title)}
    , fragment_shader_{std::move(fragment_shader)}
    , model_{model} {
  using demo::Key;
  controls()
      .choice("Model",
              model_,
              {"Torus", "Sphere", "Three glass balls", "Four balls (2009)", "Torus knot", "Rounded cube"})
      .keys(Key::V)
      .on_change([this]() { camera_.distance = camera_distance(model_); });
  controls().choice("Background", background_, background_names()).keys(Key::B).on_change([this]() {
    if (environment_map_) {
      environment_map_->select(background_);
    }
  });
  camera_.distance = camera_distance(model_);
}

void EnvironmentDemo::setup() {
  environment_map_ = std::make_unique<EnvironmentMap>(background_);
  program_ = gp::gl::create_shader_program("shaders/common/environment_object.vs", "shaders/" + fragment_shader_);
  torus_ = std::make_unique<Mesh>(make_torus(0.5f, 1.0f, 50, 50));
  sphere_ = std::make_unique<Mesh>(make_sphere(1.0f, 50, 50));
  torus_knot_ = std::make_unique<Mesh>(make_torus_knot(2, 3, 1.1f, 0.28f, 256, 32));
  cube_ = std::make_unique<Mesh>(make_rounded_cube(1.0f, 24));
}

void EnvironmentDemo::teardown() {
  cube_.reset();
  torus_knot_.reset();
  sphere_.reset();
  torus_.reset();
  program_.reset();
  environment_map_.reset();
}

void EnvironmentDemo::draw(const glm::mat4 &projection, const glm::mat4 &view) {
  environment_map_->draw(projection, view);

  program_->use();
  program_->set_uniform("cube_decal", 0);
  glActiveTexture(GL_TEXTURE0);
  environment_map_->texture().bind();
  set_uniforms();

  for (const auto &part : parts(model_)) {
    const auto *mesh = torus_.get();
    switch (part.shape) {
    case Shape::Sphere:
      mesh = sphere_.get();
      break;
    case Shape::TorusKnot:
      mesh = torus_knot_.get();
      break;
    case Shape::Cube:
      mesh = cube_.get();
      break;
    case Shape::Torus:
      break;
    }
    program_->set_uniform("color", part.color);
    const auto model_view = glm::scale(glm::translate(view, part.position), glm::vec3{part.scale});
    draw_object(*mesh, projection, model_view);
  }
}

void EnvironmentDemo::draw_object(const Mesh &mesh, const glm::mat4 &projection, const glm::mat4 &model_view) {
  program_->set_uniform("model_view_proj", projection * model_view);
  program_->set_uniform("model_view", model_view);
  program_->set_uniform("model_view_it", glm::inverseTranspose(model_view));
  program_->set_uniform("model_view_i", glm::inverse(model_view));
  mesh.draw();
}

gp::gl::ShaderProgram &EnvironmentDemo::program() { return *program_; }
} // namespace msc
