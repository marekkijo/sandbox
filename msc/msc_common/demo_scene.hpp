#pragma once

#include <demo_kit/orbit_camera.hpp>
#include <demo_kit/scene.hpp>

#include <glm/glm.hpp>

#include <string>

namespace msc {
/**
 * @brief Base of all MSc demos: a scene the user turns and zooms. Until the user touches it, it slowly turns by itself.
 */
class DemoScene : public demo::Scene {
public:
  explicit DemoScene(std::string title);

protected:
  virtual void draw(const glm::mat4 &projection, const glm::mat4 &view) = 0;

  /**
   * @brief Called once per frame before draw().
   */
  virtual void animate(const float /*seconds*/) {}

  void pointer_dragged(const glm::vec2 &delta) override;
  void pointer_zoomed(const float factor) override;

  demo::OrbitCamera camera_{};
  glm::vec4 clear_color_{0.0f, 0.0f, 0.0f, 1.0f};

private:
  void update(const float seconds) final;
  void draw() final;
};
} // namespace msc
