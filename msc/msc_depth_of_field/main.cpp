// Depth of field: a cube made of small cubes, blurred by distance from the focal plane (MSc thesis, 2009). Three more
// scenes go further into the distance: an avenue of spheres on a tiled floor, a colonnade and a spiral of rings. A cube
// map can surround them and be reflected in them.
//
// The scene shader writes the distance from the focal plane into alpha. Then a separable blur runs several times,
// horizontally and vertically; its width at each pixel follows that alpha. The original copied the back buffer
// into a texture before each pass; here two framebuffer objects take turns.

#include <gp/gl/misc.hpp>
#include <msc_common/demo_scene.hpp>
#include <msc_common/environment_map.hpp>
#include <msc_common/mesh.hpp>
#include <msc_common/render_target.hpp>

#include <gp/gl/buffer_object.hpp>
#include <gp/gl/shader_program.hpp>
#include <gp/gl/vertex_array_object.hpp>

#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

namespace {
constexpr auto move_speed = 0.2f;           // units per second (0.005 every 25 ms in the original)
constexpr auto rotation_speed = 0.25f;      // degrees per pixel, as in the original demo
constexpr auto cube_rotation_speed = 0.25f; // degrees per pixel, as in the original demo
constexpr auto zoom_move = 0.5f;            // units per doubling of a pinch
constexpr auto lift_speed = 0.3f;           // units per second up or down
constexpr auto min_height = -1.5f;
constexpr auto max_height = 2.5f;
constexpr auto max_iterations = 20;
// The distance between the small cubes: every step down doubles their number along each edge of the big cube.
constexpr auto steps = std::array{0.7f, 0.35f, 0.175f, 0.0875f};

enum Scene {
  CubeOfCubes,
  Spheres,
  Colonnade,
  Rings
};

/** Where the viewer stands and what is in focus when a scene is picked. */
struct View {
  glm::vec2 rotation;
  glm::vec3 position;
  float dist;
  float dist_out;
};

constexpr auto views = std::array{
    View{{4.8f, 39.4f}, {1.12f, 0.0f, -0.95f}, 0.2f, 1.0f},
    View{{22.0f, 0.0f},  {0.0f, -0.9f, -2.4f}, 2.6f, 1.6f},
    View{ {4.0f, 0.0f}, {0.0f, -0.35f, -2.6f}, 3.0f, 1.5f},
    View{ {0.0f, 0.0f},   {0.0f, 0.0f, -2.4f}, 4.0f, 1.5f},
};

constexpr auto floor_level = -0.22f; // the top of the floor tiles, on which the spheres and the columns stand

/** A light color of the given hue (0..1), for the objects that go into the distance. */
glm::vec3 pastel(const float hue) {
  const auto rgb =
      glm::clamp(glm::abs(glm::mod(hue * 6.0f + glm::vec3{0.0f, 4.0f, 2.0f}, 6.0f) - 3.0f) - 1.0f, 0.0f, 1.0f);
  return glm::mix(glm::vec3{1.0f}, rgb, 0.6f);
}

class DepthOfFieldDemo : public msc::DemoScene {
public:
  DepthOfFieldDemo()
      : DemoScene{"Depth of field", false} {
    using demo::Key;
    controls().range("Focal distance", dist_, 0.0f, 5.0f).keys(Key::L, Key::P).rate(0.4);
    controls().range("Focal range", dist_out_, 0.01f, 5.0f).keys(Key::K, Key::O).rate(0.4);
    // The viewer can also go up and down, down to just above the floor where there is one.
    controls()
        .range("Height", height_, min_height, max_height)
        .keys(Key::Z, Key::Q)
        .rate(lift_speed)
        .on_change([this]() { keep_above_floor(); });
    controls().range("Blur power", blur_power_, 0.0f, 0.1f).keys(Key::J, Key::I).rate(0.01);
    controls().range("Blur passes", iterations_, 0, max_iterations).keys(Key::H, Key::U);
    controls()
        .choice("Scene", scene_, {"Cube of cubes", "Avenue of spheres", "Colonnade", "Spiral of rings"})
        .keys(Key::V)
        .on_change([this]() {
          const auto &view = views[static_cast<std::size_t>(scene_)];
          scene_rotation_ = view.rotation;
          position_ = view.position;
          height_ = -view.position.y;
          cube_rotation_ = {};
          dist_ = view.dist;
          dist_out_ = view.dist_out;
        });
    const auto environment = [this]() { return environment_; };
    controls().toggle("Environment map", environment_).keys(Key::E);
    controls()
        .choice("Background", background_, msc::background_names())
        .keys(Key::B)
        .when(environment)
        .on_change([this]() {
          if (environment_map_) {
            environment_map_->select(background_);
          }
        });
    controls().range("Reflections", reflectivity_, 0.0f, 1.0f).keys(Key::R, Key::T).rate(0.5).when(environment);
    controls().choice("Cubes", density_, {"27", "216", "1728", "12167"}).keys(Key::Minus, Key::Equals).when([this]() {
      return scene_ == CubeOfCubes;
    });
    // Here the pointer moves the viewer and not the scene.
    controls().pointer(demo::PointerInput::Drag, "Look around");
    controls().pointer(demo::PointerInput::Zoom, "Move forward and back");
    controls().pointer(demo::PointerInput::DragSecondary, "Turn the cubes");
    controls().keys_help({Key::W, Key::A, Key::S, Key::D}, "Move");
    clear_color_ = glm::vec4{1.0f};
  }

private:
  void setup() override {
    cube_ = std::make_unique<msc::Mesh>(msc::make_cube(0.5f));
    sphere_ = std::make_unique<msc::Mesh>(msc::make_sphere(1.0f, 24, 16));
    ring_ = std::make_unique<msc::Mesh>(msc::make_torus(0.3f, 1.0f, 16, 40));
    floor_ = std::make_unique<msc::Mesh>(msc::make_box({0.24f, 0.02f, 0.24f}));
    column_ = std::make_unique<msc::Mesh>(msc::make_box({0.12f, 0.8f, 0.12f}));
    capital_ = std::make_unique<msc::Mesh>(msc::make_box({0.2f, 0.05f, 0.2f}));
    place_spheres();
    place_floor();
    place_columns();
    place_rings();

    constexpr std::array<float, 16> quad{
        -1.0f,
        -1.0f,
        0.0f,
        0.0f,
        1.0f,
        -1.0f,
        1.0f,
        0.0f,
        -1.0f,
        1.0f,
        0.0f,
        1.0f,
        1.0f,
        1.0f,
        1.0f,
        1.0f,
    };
    quad_vao_ = std::make_unique<gp::gl::VertexArrayObject>();
    quad_buffer_ = std::make_unique<gp::gl::BufferObject>(GL_ARRAY_BUFFER);
    quad_vao_->bind();
    quad_buffer_->bind();
    quad_buffer_->set_data(static_cast<GLsizeiptr>(sizeof(quad)), quad.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), nullptr);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), reinterpret_cast<void *>(2 * sizeof(float)));
    glEnableVertexAttribArray(1);
    gp::gl::VertexArrayObject::unbind();

    scene_program_ = gp::gl::create_shader_program("shaders/render_dof.vs", "shaders/render_dof.fs");
    blur_program_ = gp::gl::create_shader_program("shaders/pass_dof.vs", "shaders/dof_blur.fs");
    present_program_ = gp::gl::create_shader_program("shaders/pass_dof.vs", "shaders/present.fs");
  }

  void teardown() override {
    present_program_.reset();
    blur_program_.reset();
    scene_program_.reset();
    for (auto &target : targets_) {
      target.reset();
    }
    quad_buffer_.reset();
    quad_vao_.reset();
    environment_map_.reset();
    capital_.reset();
    column_.reset();
    floor_.reset();
    ring_.reset();
    sphere_.reset();
    cube_.reset();
    instances_density_ = -1;
  }

  void pointer_dragged(const glm::vec2 &delta) override {
    scene_rotation_ += glm::vec2{delta.y, delta.x} * rotation_speed;
  }

  void pointer_dragged_secondary(const glm::vec2 &delta) override {
    cube_rotation_ += glm::vec2{delta.y, delta.x} * cube_rotation_speed;
  }

  // The wheel or a pinch moves along the view direction, as W and S do.
  void pointer_zoomed(const float factor) override { move(std::log(factor) * zoom_move, 0.0f); }

  // W / S move along the view direction and A / D sideways, in the horizontal plane, as in the original; Q / Z (the
  // Height control) move up and down.
  void animate(const float seconds) override {
    using gp::misc::Event;
    const auto keyboard = keyboard_state();
    auto forward = 0.0f;
    auto sideways = 0.0f;
    forward += keyboard->is_down(Event::ScanCode::W) ? 1.0f : 0.0f;
    forward -= keyboard->is_down(Event::ScanCode::S) ? 1.0f : 0.0f;
    sideways += keyboard->is_down(Event::ScanCode::A) ? 1.0f : 0.0f;
    sideways -= keyboard->is_down(Event::ScanCode::D) ? 1.0f : 0.0f;
    move(forward * move_speed * seconds, sideways * move_speed * seconds);
    keep_above_floor();
  }

  void keep_above_floor() {
    if (scene_ == Spheres || scene_ == Colonnade) {
      height_ = std::max(height_, floor_level + 0.03f);
    }
  }

  void move(const float forward, const float sideways) {
    const auto yaw = glm::radians(scene_rotation_.y);
    position_.x += -std::sin(yaw) * forward + std::cos(yaw) * sideways;
    position_.z += std::cos(yaw) * forward + std::sin(yaw) * sideways;
  }

  void draw(const glm::mat4 &projection, const glm::mat4 & /*view*/) override {
    std::array<GLint, 4> viewport{};
    glGetIntegerv(GL_VIEWPORT, viewport.data());
    ensure_targets(viewport[2], viewport[3]);

    // The scene, with the distance from the focal plane in alpha.
    targets_[0]->bind();
    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    draw_scene(projection);

    // The blur passes, ping-ponging between the two targets.
    glDisable(GL_DEPTH_TEST);
    quad_vao_->bind();
    blur_program_->use();
    blur_program_->set_uniform("power", blur_power_);
    blur_program_->set_uniform("scr_tex", 0);
    for (auto i = 0; i < iterations_; ++i) {
      blur_pass(*targets_[0], *targets_[1], glm::vec3{1.0f, 0.0f, 0.0f});
      blur_pass(*targets_[1], *targets_[0], glm::vec3{0.0f, 1.0f, 0.0f});
    }
    msc::RenderTarget::unbind();

    present_program_->use();
    present_program_->set_uniform("scr_tex", 0);
    targets_[0]->bind_texture(0);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    glEnable(GL_DEPTH_TEST);
  }

  void blur_pass(const msc::RenderTarget &source, const msc::RenderTarget &destination, const glm::vec3 &direction) {
    destination.bind();
    blur_program_->set_uniform("direction", direction);
    source.bind_texture(0);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
  }

  void draw_scene(const glm::mat4 &projection) {
    auto view = glm::rotate(glm::mat4{1.0f}, glm::radians(scene_rotation_.x), glm::vec3{1.0f, 0.0f, 0.0f});
    view = glm::rotate(view, glm::radians(scene_rotation_.y), glm::vec3{0.0f, 1.0f, 0.0f});
    view = glm::translate(view, glm::vec3{position_.x, -height_, position_.z});

    // The background is infinitely far, so the sky box shader writes the full blur into alpha.
    if (environment_) {
      if (!environment_map_) {
        environment_map_ = std::make_unique<msc::EnvironmentMap>(background_);
      }
      environment_map_->draw(projection, view);
    }

    scene_program_->use();
    scene_program_->set_uniform("global_ambient", glm::vec3{0.1f});
    scene_program_->set_uniform("light_color", glm::vec3{1.0f});
    scene_program_->set_uniform("light_position", glm::vec3{0.0f, 100.0f, 100.0f});
    scene_program_->set_uniform("ke", glm::vec3{0.01f});
    scene_program_->set_uniform("ka", glm::vec3{0.2f});
    scene_program_->set_uniform("kd", glm::vec3{0.9f});
    scene_program_->set_uniform("ks", glm::vec3{1.0f});
    scene_program_->set_uniform("shininess", 50.0f);
    scene_program_->set_uniform("dist", dist_);
    scene_program_->set_uniform("dist_out", dist_out_);
    // The objects reflect the cube map: it is looked up in world space, so the eye space reflection is turned back.
    scene_program_->set_uniform("cube_decal", 0);
    scene_program_->set_uniform("eye_to_world", glm::transpose(glm::mat3{view}));
    scene_program_->set_uniform("reflectivity", environment_ && environment_map_ ? reflectivity_ : 0.0f);
    if (environment_ && environment_map_) {
      glActiveTexture(GL_TEXTURE0);
      environment_map_->texture().bind();
    }
    scene_program_->set_uniform("projection", projection);
    scene_program_->set_uniform("view", view);

    // The copies of a mesh are turned and scaled the same way; where each is and its color are in the instances.
    // The objects of the original turn with the second drag; the floor and the columns stay where they are.
    auto turned = glm::rotate(glm::mat4{1.0f}, glm::radians(cube_rotation_.x), glm::vec3{1.0f, 0.0f, 0.0f});
    turned = glm::rotate(turned, glm::radians(cube_rotation_.y), glm::vec3{0.0f, 1.0f, 0.0f});
    const auto draw_mesh = [this](const msc::Mesh &mesh, const glm::mat4 &transform) {
      scene_program_->set_uniform("cube", transform);
      mesh.draw_instances();
    };
    switch (scene_) {
    case Spheres:
      draw_mesh(*floor_, glm::mat4{1.0f});
      draw_mesh(*sphere_, glm::scale(turned, glm::vec3{0.2f}));
      break;
    case Colonnade:
      draw_mesh(*floor_, glm::mat4{1.0f});
      draw_mesh(*column_, glm::mat4{1.0f});
      draw_mesh(*capital_, glm::mat4{1.0f});
      break;
    case Rings:
      draw_mesh(*ring_, glm::scale(turned, glm::vec3{0.25f}));
      break;
    default:
      if (instances_density_ != density_) {
        place_cubes();
      }
      draw_mesh(*cube_, glm::scale(turned, glm::vec3{steps[static_cast<std::size_t>(density_)] / 2.0f}));
      break;
    }
  }

  /** A checkerboard of tiles under the spheres and the columns, reaching far into the distance. */
  void place_floor() {
    auto instances = std::vector<msc::MeshInstance>{};
    for (auto row = 0; row < 40; ++row) {
      for (auto column = -6; column <= 6; ++column) {
        const auto light = (row + column) % 2 == 0;
        instances.push_back({
            glm::vec3{static_cast<float>(column) * 0.5f, floor_level - 0.02f, 1.5f - static_cast<float>(row) * 0.5f},
            light ? glm::vec3{                            0.92f,                0.9f,                                 0.86f}
            : glm::vec3{                            0.35f,               0.33f,                                 0.32f}
        });
      }
    }
    floor_->set_instances(instances);
  }

  /** Two rows of columns with their capitals, walking away from the viewer. */
  void place_columns() {
    auto columns = std::vector<msc::MeshInstance>{};
    auto capitals = std::vector<msc::MeshInstance>{};
    constexpr auto count = 16;
    for (auto index = 0; index < count; ++index) {
      const auto z = 1.0f - static_cast<float>(index) * 1.0f;
      const auto color = pastel(static_cast<float>(index) / static_cast<float>(count));
      for (const auto x : {-1.0f, 1.0f}) {
        columns.push_back({
            glm::vec3{    x, floor_level + 0.8f,     z},
            glm::mix(glm::vec3{0.95f,               0.9f, 0.82f},
            color, 0.35f)
        });
        capitals.push_back({
            glm::vec3{    x, floor_level + 1.65f,     z},
            glm::vec3{0.95f,               0.92f, 0.85f}
        });
      }
    }
    column_->set_instances(columns);
    capital_->set_instances(capitals);
  }

  /** Rows of spheres on the ground, from just in front of the viewer far into the distance. */
  void place_spheres() {
    auto instances = std::vector<msc::MeshInstance>{};
    constexpr auto rows = 32;
    for (auto row = 0; row < rows; ++row) {
      for (auto column = -6; column <= 6; ++column) {
        instances.push_back({
            glm::vec3{static_cast<float>(column) * 0.5f, floor_level + 0.2f, 1.0f - static_cast<float>(row) * 0.5f},
            pastel(static_cast<float>(row) / static_cast<float>(rows))
        });
      }
    }
    sphere_->set_instances(instances);
  }

  /** Rings facing the viewer along a spiral that goes away from them. */
  void place_rings() {
    auto instances = std::vector<msc::MeshInstance>{};
    constexpr auto count = 64;
    for (auto index = 0; index < count; ++index) {
      const auto angle = static_cast<float>(index) * 0.45f;
      instances.push_back({
          glm::vec3{0.8f * std::cos(angle), 0.8f * std::sin(angle), 1.0f - static_cast<float>(index) * 0.15f},
          pastel(static_cast<float>(index) / 24.0f)
      });
    }
    ring_->set_instances(instances);
  }

  /** Fills the big cube with small ones, in three colors in turn. */
  void place_cubes() {
    constexpr std::array<glm::vec3, 3> colors{
        glm::vec3{1.0f, 0.5f, 0.5f},
        glm::vec3{0.5f, 1.0f, 0.5f},
        glm::vec3{0.5f, 0.5f, 1.0f},
    };
    auto instances = std::vector<msc::MeshInstance>{};
    const auto step = steps[static_cast<std::size_t>(density_)];
    const auto first = -1.0f + step / 2.0f;
    for (auto x = first; x < 1.0f; x += step) {
      for (auto y = first; y < 1.0f; y += step) {
        for (auto z = first; z < 1.0f; z += step) {
          instances.push_back({
              glm::vec3{x, y, z},
              colors[instances.size() % colors.size()]
          });
        }
      }
    }
    cube_->set_instances(instances);
    instances_density_ = density_;
  }

  void ensure_targets(const int width, const int height) {
    if (targets_[0] && targets_[0]->width() == width && targets_[0]->height() == height) {
      return;
    }
    for (auto &target : targets_) {
      target = std::make_unique<msc::RenderTarget>(width, height);
    }
  }

  int scene_{CubeOfCubes};
  glm::vec2 scene_rotation_{views[CubeOfCubes].rotation};
  glm::vec3 position_{views[CubeOfCubes].position};
  glm::vec2 cube_rotation_{};
  float height_{-views[CubeOfCubes].position.y}; // the viewer's height; position_.y is not used
  bool environment_{true};                       // without it the scene floats in white, as in the original
  int background_{};                             // index into msc::background_names()
  float reflectivity_{0.35f};
  int density_{2};
  int instances_density_{-1};
  float dist_{views[CubeOfCubes].dist};
  float dist_out_{views[CubeOfCubes].dist_out};
  float blur_power_{0.025f};
  int iterations_{3};

  std::unique_ptr<msc::Mesh> cube_{};
  std::unique_ptr<msc::Mesh> sphere_{};
  std::unique_ptr<msc::Mesh> ring_{};
  std::unique_ptr<msc::Mesh> floor_{};
  std::unique_ptr<msc::Mesh> column_{};
  std::unique_ptr<msc::Mesh> capital_{};
  std::unique_ptr<msc::EnvironmentMap> environment_map_{};
  std::unique_ptr<gp::gl::VertexArrayObject> quad_vao_{};
  std::unique_ptr<gp::gl::BufferObject> quad_buffer_{};
  std::array<std::unique_ptr<msc::RenderTarget>, 2> targets_{};
  std::unique_ptr<gp::gl::ShaderProgram> scene_program_{};
  std::unique_ptr<gp::gl::ShaderProgram> blur_program_{};
  std::unique_ptr<gp::gl::ShaderProgram> present_program_{};
};
} // namespace

int main(int, char *[]) {
  DepthOfFieldDemo demo;
  return demo.run();
}
