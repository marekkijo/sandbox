// Fresnel effect: spheres that reflect and refract a cube map depending on the view angle (MSc thesis, 2009).

#include <msc_common/environment_demo.hpp>
#include <msc_common/mesh.hpp>

#include <glm/gtc/matrix_transform.hpp>

#include <array>
#include <memory>

namespace {
struct Ball {
  glm::vec3 position;
  glm::vec4 color;
};

// The four spheres of the original demo, each tinting the refracted light differently.
constexpr auto balls = std::array<Ball, 4>{
    {
     {{0.0f, 0.75f, 1.0f}, {1.0f, 1.0f, 1.0f, 1.0f}},
     {{-1.0f, -0.75f, 0.0f}, {1.0f, 0.25f, 0.25f, 1.0f}},
     {{1.0f, -0.75f, 0.0f}, {0.25f, 1.0f, 0.25f, 1.0f}},
     {{0.0f, 0.75f, -1.0f}, {0.25f, 0.25f, 1.0f, 1.0f}},
     }
};

class FresnelDemo : public msc::EnvironmentDemo {
public:
  FresnelDemo()
      : EnvironmentDemo{"Fresnel effect", "fresnel.fs"} {
    controls().range("Index of refraction ratio", eta_, 0.0f, 2.0f).keys(demo::Key::L, demo::Key::P).rate(0.2);
    controls().range("Fresnel factor", fresnel_, 0.0f, 5.0f).keys(demo::Key::N, demo::Key::M).rate(0.5);
    camera_.distance = 4.5f;
  }

private:
  void setup() override {
    EnvironmentDemo::setup();
    sphere_ = std::make_unique<msc::Mesh>(msc::make_sphere(1.0f, 50, 50));
  }

  void teardown() override {
    sphere_.reset();
    EnvironmentDemo::teardown();
  }

  void draw_objects(const glm::mat4 &projection, const glm::mat4 &view) override {
    program().set_uniform("eta", eta_);
    program().set_uniform("fresnel", fresnel_);
    for (const auto &ball : balls) {
      program().set_uniform("color", ball.color);
      draw_object(*sphere_, projection, glm::translate(view, ball.position));
    }
  }

  float eta_{0.66f};
  float fresnel_{1.0f};
  std::unique_ptr<msc::Mesh> sphere_{};
};
} // namespace

int main(int, char *[]) {
  FresnelDemo demo;
  return demo.run();
}
