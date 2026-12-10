// Refraction mapping: a glass torus inside a cube map (MSc thesis, 2009). The model and the background can be changed.

#include <msc_common/environment_demo.hpp>

namespace {
class RefractionDemo : public msc::EnvironmentDemo {
public:
  RefractionDemo()
      : EnvironmentDemo{"Refraction", "refract.fs", Torus} {
    controls().range("Index of refraction ratio", eta_, 0.0f, 2.0f).keys(demo::Key::L, demo::Key::P).rate(0.2);
  }

private:
  void set_uniforms() override { program().set_uniform("eta", eta_); }

  float eta_{0.66f};
};
} // namespace

int main(int, char *[]) {
  RefractionDemo demo;
  return demo.run();
}
