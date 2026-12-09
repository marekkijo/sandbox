// Depth of field: a cube made of small cubes, blurred by distance from the focal plane (MSc thesis, 2009).
//
// The scene shader writes the distance from the focal plane into alpha. Then a separable blur runs several times,
// horizontally and vertically; its width at each pixel follows that alpha. The original copied the back buffer
// into a texture before each pass; here two framebuffer objects take turns.

#include <msc_common/demo_scene.hpp>
#include <msc_common/mesh.hpp>
#include <msc_common/render_target.hpp>
#include <msc_common/shader_utils.hpp>

#include <gp/gl/buffer_object.hpp>
#include <gp/gl/shader_program.hpp>
#include <gp/gl/vertex_array_object.hpp>

#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <memory>
#include <string>

namespace {
constexpr auto move_speed = 0.2f;           // units per second (0.005 every 25 ms in the original)
constexpr auto rotation_speed = 0.25f;      // degrees per pixel, as in the original demo
constexpr auto cube_rotation_speed = 0.25f; // degrees per pixel, as in the original demo
constexpr auto big_cube_rotation_speed = 0.05f;
constexpr auto max_iterations = 20;
constexpr auto min_step = 0.175f / 2.0f;
constexpr auto max_step = 0.175f * 4.0f;

class DepthOfFieldDemo : public msc::DemoScene {
public:
  DepthOfFieldDemo() {
    using gp::misc::Event;
    add_parameter({"focal distance", &dist_, 0.0f, 5.0f, 0.4f, Event::ScanCode::L, Event::ScanCode::P});
    add_parameter({"focal range", &dist_out_, 0.01f, 5.0f, 0.4f, Event::ScanCode::K, Event::ScanCode::O});
    add_parameter({"blur power", &blur_power_, 0.0f, 0.1f, 0.01f, Event::ScanCode::J, Event::ScanCode::I});
    clear_color_ = glm::vec4{1.0f};
  }

private:
  std::string mouse_help() const override {
    return "left mouse button: look around, right mouse button: turn the small cubes, middle mouse button: turn the "
           "big cube\n  W / S / A / D: move, U / H: more / fewer blur passes, + / -: fewer / more cubes";
  }

  void setup() override {
    cube_ = std::make_unique<msc::Mesh>(msc::make_cube(0.5f));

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

    scene_program_ = msc::create_program("shaders/render_dof.vs", "shaders/render_dof.fs");
    blur_program_ = msc::create_program("shaders/pass_dof.vs", "shaders/dof_blur.fs");
    present_program_ = msc::create_program("shaders/pass_dof.vs", "shaders/present.fs");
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
    cube_.reset();
  }

  bool on_mouse_drag(const gp::misc::Event::MouseButton button, const float dx, const float dy) override {
    using gp::misc::Event;
    switch (button) {
    case Event::MouseButton::Left:
      scene_rotation_ += glm::vec2{dy, dx} * rotation_speed;
      return true;
    case Event::MouseButton::Middle:
      big_cube_rotation_ += glm::vec2{dy, dx} * big_cube_rotation_speed;
      return true;
    case Event::MouseButton::Right:
      cube_rotation_ += glm::vec2{dy, dx} * cube_rotation_speed;
      return true;
    default:
      return false;
    }
  }

  void on_key_press(const gp::misc::Event::ScanCode scan_code) override {
    using gp::misc::Event;
    switch (scan_code) {
    case Event::ScanCode::U:
      iterations_ = std::min(iterations_ + 1, max_iterations);
      std::cout << "blur passes: " << iterations_ << std::endl;
      break;
    case Event::ScanCode::H:
      iterations_ = std::max(iterations_ - 1, 0);
      std::cout << "blur passes: " << iterations_ << std::endl;
      break;
    case Event::ScanCode::Equals:
    case Event::ScanCode::NumericKeypadPlus:
      step_ = std::max(step_ / 2.0f, min_step);
      std::cout << "cube spacing: " << step_ << std::endl;
      break;
    case Event::ScanCode::Minus:
    case Event::ScanCode::NumericKeypadMinus:
      step_ = std::min(step_ * 2.0f, max_step);
      std::cout << "cube spacing: " << step_ << std::endl;
      break;
    default:
      break;
    }
  }

  // W / S move along the view direction and A / D sideways, in the horizontal plane, as in the original.
  void animate(const float seconds) override {
    using gp::misc::Event;
    const auto keyboard = keyboard_state();
    auto forward = 0.0f;
    auto sideways = 0.0f;
    forward += keyboard->is_down(Event::ScanCode::W) ? 1.0f : 0.0f;
    forward -= keyboard->is_down(Event::ScanCode::S) ? 1.0f : 0.0f;
    sideways += keyboard->is_down(Event::ScanCode::A) ? 1.0f : 0.0f;
    sideways -= keyboard->is_down(Event::ScanCode::D) ? 1.0f : 0.0f;
    const auto yaw = glm::radians(scene_rotation_.y);
    const auto step = move_speed * seconds;
    camera_.x += (-std::sin(yaw) * forward + std::cos(yaw) * sideways) * step;
    camera_.z += (std::cos(yaw) * forward + std::sin(yaw) * sideways) * step;
  }

  void draw(const glm::mat4 &projection, const glm::mat4 & /*view*/) override {
    std::array<GLint, 4> viewport{};
    glGetIntegerv(GL_VIEWPORT, viewport.data());
    ensure_targets(viewport[2], viewport[3]);

    // The scene, with the distance from the focal plane in alpha.
    targets_[0]->bind();
    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    draw_cube_of_cubes(projection);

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

  void draw_cube_of_cubes(const glm::mat4 &projection) {
    auto view = glm::rotate(glm::mat4{1.0f}, glm::radians(scene_rotation_.x), glm::vec3{1.0f, 0.0f, 0.0f});
    view = glm::rotate(view, glm::radians(scene_rotation_.y), glm::vec3{0.0f, 1.0f, 0.0f});
    view = glm::translate(view, camera_);
    view = glm::rotate(view, glm::radians(big_cube_rotation_.x), glm::vec3{1.0f, 0.0f, 0.0f});
    view = glm::rotate(view, glm::radians(big_cube_rotation_.y), glm::vec3{0.0f, 1.0f, 0.0f});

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

    constexpr std::array<glm::vec3, 3> colors{
        glm::vec3{1.0f, 0.5f, 0.5f},
        glm::vec3{0.5f, 1.0f, 0.5f},
        glm::vec3{0.5f, 0.5f, 1.0f},
    };
    auto color_index = std::size_t{};
    const auto first = -1.0f + step_ / 2.0f;
    for (auto x = first; x < 1.0f; x += step_) {
      for (auto y = first; y < 1.0f; y += step_) {
        for (auto z = first; z < 1.0f; z += step_) {
          auto model_view = glm::translate(view, glm::vec3{x, y, z});
          model_view = glm::rotate(model_view, glm::radians(cube_rotation_.x), glm::vec3{1.0f, 0.0f, 0.0f});
          model_view = glm::rotate(model_view, glm::radians(cube_rotation_.y), glm::vec3{0.0f, 1.0f, 0.0f});
          model_view = glm::scale(model_view, glm::vec3{step_ / 2.0f});
          scene_program_->set_uniform("model_view_proj", projection * model_view);
          scene_program_->set_uniform("model_view", model_view);
          scene_program_->set_uniform("model_view_it", glm::inverseTranspose(model_view));
          scene_program_->set_uniform("color", colors[color_index]);
          color_index = (color_index + 1) % colors.size();
          cube_->draw();
        }
      }
    }
  }

  void ensure_targets(const int width, const int height) {
    if (targets_[0] && targets_[0]->width() == width && targets_[0]->height() == height) {
      return;
    }
    for (auto &target : targets_) {
      target = std::make_unique<msc::RenderTarget>(width, height);
    }
  }

  glm::vec2 scene_rotation_{4.8f, 39.4f};
  glm::vec3 camera_{1.12f, 0.0f, -0.95f};
  glm::vec2 big_cube_rotation_{};
  glm::vec2 cube_rotation_{};
  float step_{0.175f};
  float dist_{0.2f};
  float dist_out_{1.0f};
  float blur_power_{0.025f};
  int iterations_{3};

  std::unique_ptr<msc::Mesh> cube_{};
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
  return demo.run("Depth Of Field");
}
