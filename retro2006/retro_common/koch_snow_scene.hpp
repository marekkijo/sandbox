#pragma once

#include "koch.hpp"
#include "scene.hpp"
#include "snowfall.hpp"

#include <memory>
#include <string>
#include <vector>

namespace retro {
/**
 * @brief Snow made of Koch snowflakes, or one of them up close, with light, fog and motion blur.
 *
 * Two programs share it; the second one can also draw it twice, in red and in green, for 3D glasses.
 */
class KochSnowScene : public Scene {
public:
  KochSnowScene(std::string title, const bool with_red_green_3d);

private:
  enum Subject {
    Snow,
    OneSnowflake
  };

  void create() override;
  void destroy() override;
  void animate(const float seconds) override;
  void paint(Painter &painter, const glm::mat4 &view) override;
  void render() override;

  void show_subject();
  void rebuild_snowflake();

  bool with_red_green_3d_{};
  int subject_{Snow};
  bool falling_{true};
  bool light_{true};
  bool fog_{true};
  bool random_spikes_{};
  bool red_green_3d_{};
  KochParameters koch_{};
  std::vector<float> random_heights_{};
  float snowflake_size_{1.0f};
  bool snowflake_changed_{true};

  Snowfall snowfall_{200.0f, 150.0f, -150.0f};
  std::vector<Instance> instances_{};
  std::unique_ptr<Shape> snowflake_{};
};
} // namespace retro
