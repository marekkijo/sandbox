// Per-vertex and per-fragment Blinn-Phong lighting of a coarse sphere (MSc thesis, 2009).
//
// The thesis had two programs, lightingVertex and lightingFragment, with the same scene. Here they are one demo:
// V switches between them, so the difference on the coarse (10 x 10) sphere is easy to see.

#include <msc_common/demo_scene.hpp>
#include <msc_common/mesh.hpp>
#include <msc_common/shader_utils.hpp>

#include <gp/gl/shader_program.hpp>

#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <memory>
#include <string>

namespace {
constexpr auto light_rotation_speed = 0.2f; // degrees per pixel, as in the original demos
constexpr auto drag_speed = 0.005f;         // units per pixel, as in the original demos

class LightingDemo : public msc::DemoScene {
public:
  LightingDemo() {
    using gp::misc::Event;
    add_toggle({"per-fragment lighting", &per_fragment_, Event::ScanCode::V});
    add_toggle({"wireframe", &wireframe_, Event::ScanCode::W});
    add_parameter({"shininess", &shininess_, 1.0f, 200.0f, 40.0f, Event::ScanCode::N, Event::ScanCode::M});
    set_rotation({-45.0f, 10.0f});
    set_distance(4.0f);
  }

private:
  std::string mouse_help() const override {
    return "left mouse button: rotate, right mouse button: move the light, middle mouse button: light distance (x) "
           "and zoom (y), wheel: zoom";
  }

  void setup() override {
    sphere_ = std::make_unique<msc::Mesh>(msc::make_sphere(1.0f, 10, 10));
    light_cube_ = std::make_unique<msc::Mesh>(msc::make_cube(0.025f));
    color_program_ = msc::create_program("shaders/common/color.vs", "shaders/common/color.fs");
    vertex_program_ = msc::create_program("shaders/vertex_light.vs", "shaders/vertex_light.fs");
    fragment_program_ = msc::create_program("shaders/fragment_light.vs", "shaders/fragment_light.fs");
  }

  void teardown() override {
    fragment_program_.reset();
    vertex_program_.reset();
    color_program_.reset();
    light_cube_.reset();
    sphere_.reset();
  }

  bool on_mouse_drag(const gp::misc::Event::MouseButton button, const float dx, const float dy) override {
    using gp::misc::Event;
    if (button == Event::MouseButton::Right) {
      light_rotation_.x += dy * light_rotation_speed;
      light_rotation_.y += dx * light_rotation_speed;
      return true;
    }
    if (button == Event::MouseButton::Middle) {
      light_distance_ += dx * drag_speed;
      zoom(-dy * drag_speed);
      return true;
    }
    return false;
  }

  void draw(const glm::mat4 &projection, const glm::mat4 &view) override {
    // The light turns with its own rotation, independent of the scene rotation.
    auto light_model_view = glm::translate(glm::mat4{1.0f}, glm::vec3{0.0f, 0.0f, -distance()});
    light_model_view = glm::rotate(light_model_view, glm::radians(light_rotation_.x), glm::vec3{1.0f, 0.0f, 0.0f});
    light_model_view = glm::rotate(light_model_view, glm::radians(light_rotation_.y), glm::vec3{0.0f, 1.0f, 0.0f});
    const auto light_position = glm::vec3{0.0f, 0.0f, light_distance_};
    const auto light_eye_position = glm::vec3{
        light_model_view * glm::vec4{light_position, 1.0f}
    };

    color_program_->use();
    color_program_->set_uniform("model_view_proj", projection * glm::translate(light_model_view, light_position));
    color_program_->set_uniform("color", glm::vec4{1.0f});
    light_cube_->draw();

    auto &program = per_fragment_ ? *fragment_program_ : *vertex_program_;
    program.use();
    program.set_uniform("model_view_proj", projection * view);
    program.set_uniform("model_view", view);
    program.set_uniform("model_view_it", glm::inverseTranspose(view));
    program.set_uniform("light_position", light_eye_position);
    program.set_uniform("global_ambient", glm::vec3{0.1f});
    program.set_uniform("light_color", glm::vec3{1.0f});
    program.set_uniform("ke", glm::vec3{0.01f});
    program.set_uniform("ka", glm::vec3{0.2f});
    program.set_uniform("kd", glm::vec3{0.9f});
    program.set_uniform("ks", glm::vec3{1.0f});
    program.set_uniform("shininess", shininess_);
    if (wireframe_) {
      sphere_->draw_wireframe();
    } else {
      sphere_->draw();
    }
  }

  bool per_fragment_{true};
  bool wireframe_{false};
  float shininess_{50.0f};
  glm::vec2 light_rotation_{-30.0f, 30.0f};
  float light_distance_{2.0f};

  std::unique_ptr<msc::Mesh> sphere_{};
  std::unique_ptr<msc::Mesh> light_cube_{};
  std::unique_ptr<gp::gl::ShaderProgram> color_program_{};
  std::unique_ptr<gp::gl::ShaderProgram> vertex_program_{};
  std::unique_ptr<gp::gl::ShaderProgram> fragment_program_{};
};
} // namespace

int main(int, char *[]) {
  LightingDemo demo;
  return demo.run("Lighting: per vertex / per fragment");
}
