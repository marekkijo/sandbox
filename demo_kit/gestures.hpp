#pragma once

#include <gp/misc/event.hpp>

#include <glm/vec2.hpp>

#include <cstdint>
#include <vector>

namespace demo {
/**
 * @brief What the user does with the mouse or with fingers, told the same way for both.
 *
 * | Listener call        | Mouse              | Touch screen          |
 * | -------------------- | ------------------ | --------------------- |
 * | press, release       | left button        | one finger            |
 * | drag                 | left button drag   | one finger drag       |
 * | drag_secondary       | right button drag  | two finger drag       |
 * | drag_both            | both buttons drag  | three finger drag     |
 * | zoom                 | wheel              | pinch                 |
 * | hover                | move, no buttons   | -                     |
 *
 * Positions are in pixels of the window (as its width and height). Movements are in window coordinates, so a drag is
 * as fast on a high pixel density screen as on any other.
 */
class PointerListener {
public:
  virtual ~PointerListener() = default;

  virtual void pointer_pressed(const glm::vec2 & /*position*/) {}

  virtual void pointer_released(const glm::vec2 & /*position*/) {}

  virtual void pointer_hovered(const glm::vec2 & /*position*/) {}

  virtual void pointer_dragged(const glm::vec2 & /*delta*/) {}

  virtual void pointer_dragged_secondary(const glm::vec2 & /*delta*/) {}

  /**
   * @brief Both mouse buttons, or three fingers. A demo that does not tell this apart gets an ordinary drag.
   */
  virtual void pointer_dragged_both(const glm::vec2 &delta) { pointer_dragged(delta); }

  /**
   * @param factor Above 1 to zoom in, below 1 to zoom out; a wheel step is 1.1, a pinch is the ratio of the distance
   * of the fingers to what it was.
   */
  virtual void pointer_zoomed(const float /*factor*/) {}
};

/**
 * @brief Turns mouse and finger events into PointerListener calls.
 */
class Gestures {
public:
  /**
   * @param pixel_density Pixels per unit of the event coordinates.
   */
  void handle(const gp::misc::Event &event, const float pixel_density, PointerListener &listener);

  /**
   * @brief True from the first mouse press or touch on; a demo that moves by itself can stop then.
   */
  bool used() const;

private:
  struct Finger {
    std::uint64_t id{};
    glm::vec2 position{};
  };

  void finger_pressed(const gp::misc::Event::FingerData &data, const float pixel_density, PointerListener &listener);
  void finger_moved(const gp::misc::Event::FingerData &data, const float pixel_density, PointerListener &listener);
  void finger_released(const gp::misc::Event::FingerData &data, const float pixel_density, PointerListener &listener);
  Finger *find(const std::uint64_t id);
  float finger_distance() const;
  glm::vec2 finger_center() const;
  glm::vec2 three_finger_center() const;

  glm::vec2 mouse_{};
  std::vector<Finger> fingers_{};
  bool single_finger_{}; /**< One finger is down and no other has joined it since it touched. */
  bool used_{};
};
} // namespace demo
