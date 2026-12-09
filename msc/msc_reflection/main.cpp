// Reflection mapping: a mirror torus inside a cube map (MSc thesis, 2009).

#include <msc_common/environment_demo.hpp>
#include <msc_common/mesh.hpp>

#include <memory>

namespace {
class ReflectionDemo : public msc::EnvironmentDemo {
public:
  ReflectionDemo()
      : EnvironmentDemo{"reflect.fs"} {}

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
    draw_object(*torus_, projection, view);
  }

  std::unique_ptr<msc::Mesh> torus_{};
};
} // namespace

int main(int, char *[]) {
  ReflectionDemo demo;
  return demo.run("Reflection Mapping");
}
