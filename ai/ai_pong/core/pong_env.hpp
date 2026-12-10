#pragma once

#include <glm/vec2.hpp>

#include <cstddef>
#include <cstdint>
#include <random>

namespace ai::pong {
/** @brief What a paddle can do in one simulation step. */
enum class Action : std::uint8_t {
  Left,
  Stay,
  Right,
};

inline constexpr std::size_t action_count{3u};

/** @brief What happened during one simulation step. */
struct StepResult {
  bool bottom_hit{};  /**< The bottom paddle (the agent) hit the ball */
  bool bottom_miss{}; /**< The ball left the field at the bottom */
  bool top_hit{};     /**< The top paddle hit the ball (two players only) */
  bool top_miss{};    /**< The ball left the field at the top (two players only) */
};

/**
 * @brief Pong simulation without any rendering, the "environment" of reinforcement learning.
 *
 * The field is the unit square, x grows to the right and y grows down. The agent's paddle is at the bottom. With one
 * player the top edge is a wall, with two players there is a second paddle at the top. The simulation always advances
 * by the same, fixed time step, so the same actions always give the same game, no matter how fast it is rendered.
 */
class PongEnv {
public:
  static constexpr float time_step{1.0f / 120.0f}; /**< Seconds of game time per step */
  static constexpr float paddle_width{0.15f};
  static constexpr float paddle_height{0.025f};
  static constexpr float paddle_speed{1.2f}; /**< Field widths per second */
  static constexpr float ball_radius{0.012f};
  static constexpr float serve_speed{0.6f};
  static constexpr float max_ball_speed{1.4f};
  static constexpr float speed_up{1.05f}; /**< Ball speed multiplier after each paddle hit */

  explicit PongEnv(const bool two_players = false);

  /** @brief Puts the ball back in play at a random position and angle, flying to the bottom or to the top. */
  void serve(std::mt19937 &rng, const bool towards_bottom = true);

  /** @brief Advances the game by time_step seconds. */
  StepResult step(const Action bottom_action, const Action top_action = Action::Stay);

  /** @brief Places the top paddle directly, e.g. under the mouse or the finger, limited by its speed. */
  void steer_top_paddle_to(const float x);

  [[nodiscard]] bool two_players() const;
  [[nodiscard]] glm::vec2 ball_position() const;
  [[nodiscard]] glm::vec2 ball_velocity() const;
  [[nodiscard]] float bottom_paddle() const; /**< Centre x of the bottom paddle */
  [[nodiscard]] float top_paddle() const;    /**< Centre x of the top paddle */

private:
  static float move_paddle(const float paddle, const Action action);
  static glm::vec2 bounce_velocity(const float offset, const float speed, const bool upwards);

  bool two_players_;
  glm::vec2 ball_position_{0.5f, 0.5f};
  glm::vec2 ball_velocity_{0.0f, serve_speed};
  float bottom_paddle_{0.5f};
  float top_paddle_{0.5f};
};
} // namespace ai::pong
