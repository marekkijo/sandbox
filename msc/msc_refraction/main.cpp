// Refraction mapping: a glass torus inside a cube map (MSc thesis, 2009).

#include <msc_common/environment_demo.hpp>
#include <msc_common/mesh.hpp>

#include <memory>

namespace {
class RefractionDemo : public msc::EnvironmentDemo {
public:
  RefractionDemo()
      : EnvironmentDemo{"Refraction", "refract.fs"} {
    controls().range("Index of refraction ratio", eta_, 0.0f, 2.0f).keys(demo::Key::L, demo::Key::P).rate(0.2);
  }

private:
  void setup() override {
    EnvironmentDemo::setup();
    torus_ = std::make_unique<msc::Mesh>(msc::make_torus(0.5f, 1.0f, 50, 50));
  }

  void teardown() override {
    torus_.reset();
    EnvironmentDemo::teardown();
  }

  void draw_objects(const glm::mat4 &projection, const glm::mat4 &view) override {
    program().set_uniform("eta", eta_);
    draw_object(*torus_, projection, view);
  }

  float eta_{0.66f};
  std::unique_ptr<msc::Mesh> torus_{};
};
} // namespace

int main(int, char *[]) {
  RefractionDemo demo;
  return demo.run();
}
