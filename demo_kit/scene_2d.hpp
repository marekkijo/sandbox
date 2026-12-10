#pragma once

#include "controls.hpp"
#include "gestures.hpp"
#include "host.hpp"

#include <gp/misc/event.hpp>
#include <gp/sdl/scene_2d.hpp>

#include <cstdint>
#include <string>

namespace demo {
/**
 * @brief Base of a demo drawn with the 2D renderer; otherwise the same as Scene.
 */
class Scene2D
    : public gp::sdl::Scene2D
    , protected PointerListener {
public:
  explicit Scene2D(std::string title);

  /**
   * @brief Creates the window and runs the demo until it is closed.
   */
  int run(const int width = 1280, const int height = 800);

protected:
  /**
   * @brief Called once, with the renderer ready: create resources and declare the controls here.
   */
  virtual void setup() = 0;

  virtual void teardown() {}

  /**
   * @brief Called after setup() and whenever the window size changes. The size is in pixels.
   */
  virtual void resized(const int /*width*/, const int /*height*/) {}

  virtual void update(const float /*seconds*/) {}

  /**
   * @brief Draws a frame; the frame is presented after the panel has been drawn over it.
   */
  virtual void draw() = 0;

  /**
   * @brief Called for every mouse, finger and key event the panel has not taken, before the gestures and the controls
   * see it.
   */
  virtual void input(const gp::misc::Event & /*event*/) {}

  /**
   * @brief Called for a key press no control has used (not for its repeats).
   */
  virtual void key_pressed(const Key /*key*/) {}

  Controls &controls();
  bool pointer_used() const;

private:
  void loop(const gp::misc::Event &event) final;

  Host host_;
  std::uint64_t last_timestamp_ms_{};
};
} // namespace demo
