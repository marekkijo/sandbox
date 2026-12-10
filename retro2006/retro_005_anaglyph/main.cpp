// The Koch snow drawn twice, in red and in green, for 3D glasses (2006).

#include <retro_common/koch_snow_scene.hpp>

int main(int, char *[]) {
  retro::KochSnowScene scene{"Koch snow in 3D", true};
  return scene.run();
}
