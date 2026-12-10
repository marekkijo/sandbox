// Fresnel effect with chromatic dispersion: a separate index of refraction per color channel (MSc thesis, 2009).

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

class DispersionDemo : public msc::EnvironmentDemo {
public:
  DispersionDemo()
      : EnvironmentDemo{"Chromatic dispersion", "dispersion.fs"} {
    controls().range("Refraction ratio, red", eta_.r, 0.0f, 2.0f).keys(demo::Key::J, demo::Key::I).rate(0.2);
    controls().range("Refraction ratio, green", eta_.g, 0.0f, 2.0f).keys(demo::Key::K, demo::Key::O).rate(0.2);
    controls().range("Refraction ratio, blue", eta_.b, 0.0f, 2.0f).keys(demo::Key::L, demo::Key::P).rate(0.2);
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

  glm::vec3 eta_{0.68f, 0.66f, 0.64f};
  float fresnel_{1.0f};
  std::unique_ptr<msc::Mesh> sphere_{};
};
} // namespace

int main(int, char *[]) {
  DispersionDemo demo;
  return demo.run();
}
