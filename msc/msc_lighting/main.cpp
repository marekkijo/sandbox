// Per-vertex and per-fragment Blinn-Phong lighting of a coarse sphere (MSc thesis, 2009).
//
// The thesis had two programs, lightingVertex and lightingFragment, with the same scene. Here they are one demo:
// V switches between them, so the difference on the coarse (10 x 10) sphere is easy to see.

#include <gp/gl/misc.hpp>
#include <msc_common/demo_scene.hpp>
#include <msc_common/mesh.hpp>
#include <msc_common/movable_light.hpp>

#include <gp/gl/shader_program.hpp>

#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <memory>
#include <string>

namespace {
class LightingDemo : public msc::DemoScene {
public:
  LightingDemo()
      : DemoScene{"Blinn-Phong lighting"} {
    controls().toggle("Per fragment lighting", per_fragment_).keys(demo::Key::V);
    controls().toggle("Wireframe", wireframe_).keys(demo::Key::W);
    controls().range("Shininess", shininess_, 1.0f, 200.0f).keys(demo::Key::N, demo::Key::M).rate(40.0);
    controls().range("Light distance", light_.distance(), 1.1f, 4.0f).keys(demo::Key::K, demo::Key::L).rate(1.0);
    controls().pointer(demo::PointerInput::DragSecondary, "Move the light");
    camera_.rotation = {-45.0f, 10.0f};
    camera_.distance = 4.0f;
  }

private:
  void setup() override {
    sphere_ = std::make_unique<msc::Mesh>(msc::make_sphere(1.0f, 10, 10));
    light_cube_ = std::make_unique<msc::Mesh>(msc::make_cube(0.025f));
    color_program_ = gp::gl::create_shader_program("shaders/common/color.vs", "shaders/common/color.fs");
    vertex_program_ = gp::gl::create_shader_program("shaders/vertex_light.vs", "shaders/vertex_light.fs");
    fragment_program_ = gp::gl::create_shader_program("shaders/fragment_light.vs", "shaders/fragment_light.fs");
  }

  void teardown() override {
    fragment_program_.reset();
    vertex_program_.reset();
    color_program_.reset();
    light_cube_.reset();
    sphere_.reset();
  }

  void pointer_dragged_secondary(const glm::vec2 &delta) override { light_.drag(delta); }

  void draw(const glm::mat4 &projection, const glm::mat4 &view) override {
    const auto light_model_view = light_.model_view(camera_.distance);
    const auto light_eye_position = light_.eye_position(camera_.distance);

    color_program_->use();
    color_program_->set_uniform("model_view_proj", projection * light_model_view);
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
  msc::MovableLight light_{
      {-30.0f, 30.0f},
      2.0f
  };

  std::unique_ptr<msc::Mesh> sphere_{};
  std::unique_ptr<msc::Mesh> light_cube_{};
  std::unique_ptr<gp::gl::ShaderProgram> color_program_{};
  std::unique_ptr<gp::gl::ShaderProgram> vertex_program_{};
  std::unique_ptr<gp::gl::ShaderProgram> fragment_program_{};
};
} // namespace

int main(int, char *[]) {
  LightingDemo demo;
  return demo.run();
}
