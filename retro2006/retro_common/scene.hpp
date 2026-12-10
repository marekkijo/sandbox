#pragma once

#include "motion_blur.hpp"
#include "painter.hpp"
#include "tick.hpp"

#include <demo_kit/scene.hpp>

#include <glm/glm.hpp>

#include <memory>
#include <string>

namespace retro {
/**
 * @brief Base of the programs from 2006: a scene in front of the camera that the user turns, moves and zooms, which
 * can turn by itself and be drawn with motion blur.
 */
class Scene : public demo::Scene {
public:
  explicit Scene(std::string title);

protected:
  /**
   * @brief Creates the shapes. The painter exists by now.
   */
  virtual void create() = 0;

  /**
   * @brief Releases what create() made.
   */
  virtual void destroy() = 0;

  /**
   * @brief Moves the scene on by a part of a second.
   */
  virtual void animate(const float /*seconds*/) {}

  /**
   * @brief Draws the scene. The frame is cleared and the painter has the projection.
   * @param view Places the scene in front of the camera, turned as the user left it.
   */
  virtual void paint(Painter &painter, const glm::mat4 &view) = 0;

  /**
   * @brief Draws a frame; by default one paint() with view(). A program that draws the scene more than once per
   * frame overrides it.
   */
  virtual void render();

  /**
   * @brief Adds the switches that make the scene turn around the given axes by itself.
   */
  void add_turn_controls(const bool x, const bool y, const bool z);

  /**
   * @brief Adds the motion blur switch and its length.
   */
  void add_blur_controls();

  glm::mat4 view() const;
  glm::mat4 projection() const;
  Painter &painter();

  void pointer_dragged(const glm::vec2 &delta) override;
  void pointer_dragged_secondary(const glm::vec2 &delta) override;
  void pointer_zoomed(const float factor) override;

  glm::vec3 rotation_{};   /**< Degrees around X, then Y, then Z. */
  glm::bvec3 turning_{};   /**< The axes the scene turns around by itself. */
  float turn_speed_{1.0f}; /**< Degrees per tick. */
  glm::vec2 offset_{};
  float distance_{150.0f};
  float min_distance_{10.0f};
  float max_distance_{1000.0f};
  float near_plane_{1.0f};
  float far_plane_{50000.0f};

  bool blur_{};
  float blur_frames_{4.0f}; /**< A frame fades to 1/e in about this many ticks. */
  float max_blur_frames_{100.0f};

private:
  void setup() final;
  void teardown() final;
  void update(const float seconds) final;
  void draw() final;

  std::unique_ptr<Painter> painter_{};
  std::unique_ptr<MotionBlur> motion_blur_{};
  float frame_seconds_{};
};
} // namespace retro
