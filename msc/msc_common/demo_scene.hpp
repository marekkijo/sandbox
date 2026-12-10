#pragma once

#include <demo_kit/orbit_camera.hpp>
#include <demo_kit/scene.hpp>

#include <glm/glm.hpp>

#include <string>

namespace msc {
/**
 * @brief Base of all MSc demos: a scene the user turns and zooms. It slowly turns by itself until the user turns it
 * with the pointer; the "Auto-rotate" switch turns that on and off.
 */
class DemoScene : public demo::Scene {
public:
  /**
   * @param auto_rotate False for a demo that does not use camera_ for its view: it gets no "Auto-rotate" switch.
   */
  explicit DemoScene(std::string title, const bool auto_rotate = true);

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

  bool auto_rotate_{true};
  void draw() final;
};
} // namespace msc
