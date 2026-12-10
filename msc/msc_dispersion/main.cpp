// Fresnel effect with chromatic dispersion: a separate index of refraction per color channel (MSc thesis, 2009). The
// model and the background can be changed.

#include <msc_common/environment_demo.hpp>

namespace {
class DispersionDemo : public msc::EnvironmentDemo {
public:
  DispersionDemo()
      : EnvironmentDemo{"Chromatic dispersion", "dispersion.fs", FourBalls} {
    controls().range("Refraction ratio, red", eta_.r, 0.0f, 2.0f).keys(demo::Key::J, demo::Key::I).rate(0.2);
    controls().range("Refraction ratio, green", eta_.g, 0.0f, 2.0f).keys(demo::Key::K, demo::Key::O).rate(0.2);
    controls().range("Refraction ratio, blue", eta_.b, 0.0f, 2.0f).keys(demo::Key::L, demo::Key::P).rate(0.2);
    controls().range("Fresnel factor", fresnel_, 0.0f, 5.0f).keys(demo::Key::N, demo::Key::M).rate(0.5);
  }

private:
  void set_uniforms() override {
    program().set_uniform("eta", eta_);
    program().set_uniform("fresnel", fresnel_);
  }

  glm::vec3 eta_{0.68f, 0.66f, 0.64f};
  float fresnel_{1.0f};
};
} // namespace

int main(int, char *[]) {
  DispersionDemo demo;
  return demo.run();
}
