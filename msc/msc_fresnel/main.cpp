// Fresnel effect: spheres that reflect and refract a cube map depending on the view angle (MSc thesis, 2009). The
// model and the background can be changed.

#include <msc_common/environment_demo.hpp>

namespace {
class FresnelDemo : public msc::EnvironmentDemo {
public:
  FresnelDemo()
      : EnvironmentDemo{"Fresnel effect", "fresnel.fs", FourBalls} {
    controls().range("Index of refraction ratio", eta_, 0.0f, 2.0f).keys(demo::Key::L, demo::Key::P).rate(0.2);
    controls().range("Fresnel factor", fresnel_, 0.0f, 5.0f).keys(demo::Key::N, demo::Key::M).rate(0.5);
  }

private:
  void set_uniforms() override {
    program().set_uniform("eta", eta_);
    program().set_uniform("fresnel", fresnel_);
  }

  float eta_{0.66f};
  float fresnel_{1.0f};
};
} // namespace

int main(int, char *[]) {
  FresnelDemo demo;
  return demo.run();
}
