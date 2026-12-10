#pragma once

#include "wolf_common/raw_map.hpp"

#include <gp/misc/keyboard_state.hpp>

#include <SDL3/SDL.h>
#include <glm/vec2.hpp>

#include <memory>

namespace wolf {
class PlayerState {
public:
  explicit PlayerState(const RawMap &raw_map, const float move_speed = 3.0f, const float rot_speed = 1.5f);

  void set_keyboard_state(std::shared_ptr<gp::misc::KeyboardState> keyboard_state);
  void set_noclip(bool noclip);
  /**
   * @brief Moves and turns the player by what the keyboard state says: up, down or W, S to move, left, right or A, D
   * to turn.
   */
  void animate(const std::uint64_t time_elapsed_ms);
  /**
   * @brief Moves and turns the player.
   *
   * @param seconds Time since the last call.
   * @param forward From -1 (backward) to 1 (forward).
   * @param strafe From -1 (to the left) to 1 (to the right).
   * @param turn_rate From -1 (left) to 1 (right): how fast the player turns during this time.
   * @param turn_angle An angle (in radians, positive to the right) to turn by at once, as from dragging.
   */
  void walk(const float seconds,
            const float forward,
            const float strafe,
            const float turn_rate,
            const float turn_angle = 0.0f);

  float orientation() const;
  glm::vec2 pos() const;
  glm::ivec2 block_pos() const;
  glm::vec2 dir() const;

private:
  static constexpr auto player_size_ = 0.75f;

  const RawMap &raw_map_;
  const float move_speed_{};
  const float rot_speed_{};
  float orientation_{};
  glm::vec2 pos_{};

  std::shared_ptr<gp::misc::KeyboardState> dummy_keyboard_state_{std::make_shared<gp::misc::KeyboardState>()};
  std::shared_ptr<gp::misc::KeyboardState> keyboard_state_{dummy_keyboard_state_};
  bool noclip_{false};

  float deduce_orientation(const RawMap &raw_map) const;
  int move_direction() const;
  int rot_direction() const;

  float resolved_x_collision(const float delta_x) const;
  float resolved_y_collision(const float delta_y) const;

  SDL_FRect get_player_rect() const;
};
} // namespace wolf
