#pragma once

#include <gp/misc/event.hpp>
#include <gp/misc/keyboard_state.hpp>

#include <glm/vec2.hpp>

#include <cstdint>
#include <optional>

namespace demo {
/**
 * @brief Walking around, as in a first person game.
 *
 * | Movement            | Keyboard and mouse   | Touch screen                        |
 * | ------------------- | -------------------- | ----------------------------------- |
 * | forward, backward   | W, S or up, down     | left thumb: a stick where it lands  |
 * | sideways            | A, D                 | left thumb                          |
 * | turn                | left, right or drag  | right thumb: drag                   |
 */
class WalkInput {
public:
  struct Axes {
    float forward{}; /**< From -1 (backward) to 1 (forward). */
    float strafe{};  /**< From -1 (left) to 1 (right). */
    float turn{};    /**< From -1 (left) to 1 (right), for as long as a key is held. */
  };

  /**
   * @param window_size In the units of the event coordinates.
   */
  void handle(const gp::misc::Event &event, const glm::vec2 &window_size);

  Axes axes(const gp::misc::KeyboardState &keyboard) const;

  /**
   * @brief The angle (in radians, positive to the right) turned by dragging since the last call.
   */
  float take_turn();

private:
  struct Stick {
    std::uint64_t finger{};
    glm::vec2 origin{};
    glm::vec2 position{};
  };

  std::optional<Stick> stick_{};
  std::optional<std::uint64_t> look_finger_{};
  float turn_{};
};
} // namespace demo
