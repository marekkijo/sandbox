// Snow of Koch snowflakes with light, fog and motion blur, and one snowflake up close (2006).

#include <retro_common/koch_snow_scene.hpp>

int main(int, char *[]) {
  retro::KochSnowScene scene{"Koch snow", false};
  return scene.run();
}
