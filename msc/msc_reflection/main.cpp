// Reflection mapping: a mirror torus inside a cube map (MSc thesis, 2009). The model and the background can be changed.

#include <msc_common/environment_demo.hpp>

namespace {
class ReflectionDemo : public msc::EnvironmentDemo {
public:
  ReflectionDemo()
      : EnvironmentDemo{"Reflection", "reflect.fs", Torus} {}
};
} // namespace

int main(int, char *[]) {
  ReflectionDemo demo;
  return demo.run();
}
