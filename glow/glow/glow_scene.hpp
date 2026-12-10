#pragma once

#include "particles.hpp"
#include "renderer.hpp"

#include <demo_kit/scene.hpp>

#include <glm/glm.hpp>

#include <memory>

namespace glow {
/**
 * @brief Glow (2007): a screensaver of glowing points, blurred sprites added together, rebuilt with far more to
 * change than its settings window had: ways of moving, sprites, blending, colors, trails, bloom.
 */
class GlowScene : public demo::Scene {
public:
  GlowScene();

private:
  void setup() override;
  void teardown() override;
  void update(const float seconds) override;
  void draw() override;

  void pointer_pressed(const glm::vec2 &position) override;
  void pointer_hovered(const glm::vec2 &position) override;
  void pointer_dragged(const glm::vec2 &delta) override;
  void pointer_dragged_secondary(const glm::vec2 &delta) override;
  void pointer_zoomed(const float factor) override;

  void declare_controls();
  void apply_preset();
  void set_pointer(const glm::vec2 &position);
  Look look() const;
  glm::mat4 view() const;
  glm::mat4 projection() const;

  Settings settings_{};
  std::unique_ptr<Particles> particles_{};
  std::unique_ptr<Renderer> renderer_{};

  int preset_{};
  bool paused_{};
  int motion_{};
  int shape_{};
  bool cycle_shapes_{true};
  float hold_seconds_{2.5f};
  float hold_left_{};
  int size_mode_{};
  int color_mode_{};
  int palette_{};
  int sprite_{};
  float sharpness_{1.0f};
  int blending_{};
  float intensity_{1.0f};
  float exposure_{1.0f};
  int background_{};
  bool trails_{};
  float trail_frames_{12.0f};
  bool bloom_{};
  float bloom_strength_{1.0f};
  float bloom_radius_{1.5f};
  float bloom_threshold_{0.6f};
  bool show_fps_{true};

  glm::vec3 rotation_{20.0f, 0.0f, 0.0f}; /**< Degrees around X, then Y, then Z */
  glm::bvec3 turning_{false, true, false};
  glm::vec3 turn_speed_{10.0f, 15.0f, 5.0f}; /**< Degrees per second */
  float distance_{250.0f};
  glm::vec2 pointer_position_{};

  float fps_{};
  float fps_time_{};
  int fps_frames_{};
  float frame_seconds_{};
};
} // namespace glow
