#pragma once

#include "controls.hpp"
#include "gestures.hpp"
#include "host.hpp"

#include <gp/misc/event.hpp>
#include <gp/sdl/scene_3d.hpp>

#include <cstdint>
#include <string>

namespace demo {
/**
 * @brief Base of a demo drawn with OpenGL.
 *
 * A demo declares its controls in setup(), draws in draw() and overrides the PointerListener functions it needs. The
 * same controls then work with their keys, in the panel of the desktop build and on the web page, and the same
 * gestures with a mouse and on a touch screen.
 */
class Scene
    : public gp::sdl::Scene3D
    , protected PointerListener {
public:
  explicit Scene(std::string title);

  /**
   * @brief Creates the window and runs the demo until it is closed.
   */
  int run(const int width = 1280, const int height = 800);

protected:
  /**
   * @brief Called once, with the OpenGL context ready: create resources and declare the controls here.
   */
  virtual void setup() = 0;

  /**
   * @brief Called once before the window closes, with the OpenGL context still there.
   */
  virtual void teardown() {}

  /**
   * @brief Called after setup() and whenever the window size changes. The size is in pixels.
   */
  virtual void resized(const int /*width*/, const int /*height*/) {}

  /**
   * @brief Called once per frame, before draw().
   */
  virtual void update(const float /*seconds*/) {}

  /**
   * @brief Draws a frame into the window framebuffer, which is bound and has the whole window as the viewport.
   */
  virtual void draw() = 0;

  /**
   * @brief Called for every mouse, finger and key event the panel has not taken, before the gestures and the controls
   * see it. Most demos do not need it.
   */
  virtual void input(const gp::misc::Event & /*event*/) {}

  /**
   * @brief Called for a key press no control has used (not for its repeats).
   */
  virtual void key_pressed(const Key /*key*/) {}

  Controls &controls();

  /**
   * @brief True once the user has pressed a mouse button or touched the screen.
   */
  bool pointer_used() const;

private:
  void loop(const gp::misc::Event &event) final;

  Host host_;
  std::uint64_t last_timestamp_ms_{};
};
} // namespace demo
