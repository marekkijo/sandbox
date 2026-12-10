#include "pong_env.hpp"

#include <glm/geometric.hpp>

#include <algorithm>
#include <cmath>
#include <numbers>

namespace ai::pong {
namespace {
constexpr auto paddle_min_x = PongEnv::paddle_width / 2.0f;
constexpr auto paddle_max_x = 1.0f - PongEnv::paddle_width / 2.0f;
constexpr auto max_bounce_angle = std::numbers::pi_v<float> / 3.0f; // 60 degrees from the vertical
} // namespace

PongEnv::PongEnv(const bool two_players)
    : two_players_{two_players} {}

void PongEnv::serve(std::mt19937 &rng, const bool towards_bottom) {
  auto x = std::uniform_real_distribution<float>{0.2f, 0.8f};
  auto dx = std::uniform_real_distribution<float>{-0.6f, 0.6f};
  ball_position_ = {x(rng), towards_bottom ? 0.3f : 0.7f};
  ball_velocity_ = glm::normalize(glm::vec2{dx(rng), towards_bottom ? 1.0f : -1.0f}) * serve_speed;
}

StepResult PongEnv::step(const Action bottom_action, const Action top_action) {
  auto result = StepResult{};

  bottom_paddle_ = move_paddle(bottom_paddle_, bottom_action);
  if (two_players_) {
    top_paddle_ = move_paddle(top_paddle_, top_action);
  }

  const auto previous = ball_position_;
  ball_position_ += ball_velocity_ * time_step;

  // Side walls: mirror the ball back into the field.
  if (ball_position_.x < ball_radius) {
    ball_position_.x = 2.0f * ball_radius - ball_position_.x;
    ball_velocity_.x = -ball_velocity_.x;
  } else if (ball_position_.x > 1.0f - ball_radius) {
    ball_position_.x = 2.0f * (1.0f - ball_radius) - ball_position_.x;
    ball_velocity_.x = -ball_velocity_.x;
  }

  const auto speed = std::min(glm::length(ball_velocity_) * speed_up, max_ball_speed);
  const auto reach = paddle_width / 2.0f + ball_radius;

  // Bottom paddle: only a ball that crosses the paddle surface during this step can be hit.
  const auto bottom_surface = 1.0f - paddle_height - ball_radius;
  if (ball_velocity_.y > 0.0f && previous.y <= bottom_surface && ball_position_.y > bottom_surface) {
    const auto offset = (ball_position_.x - bottom_paddle_) / reach;
    if (std::abs(offset) <= 1.0f) {
      ball_position_.y = 2.0f * bottom_surface - ball_position_.y;
      ball_velocity_ = bounce_velocity(offset, speed, true);
      result.bottom_hit = true;
    }
  }

  // Top: a wall for one player, a paddle for two.
  const auto top_surface = two_players_ ? paddle_height + ball_radius : ball_radius;
  if (ball_velocity_.y < 0.0f && previous.y >= top_surface && ball_position_.y < top_surface) {
    const auto offset = (ball_position_.x - top_paddle_) / reach;
    if (!two_players_) {
      ball_position_.y = 2.0f * top_surface - ball_position_.y;
      ball_velocity_.y = -ball_velocity_.y;
    } else if (std::abs(offset) <= 1.0f) {
      ball_position_.y = 2.0f * top_surface - ball_position_.y;
      ball_velocity_ = bounce_velocity(offset, speed, false);
      result.top_hit = true;
    }
  }

  result.bottom_miss = ball_position_.y > 1.0f + ball_radius;
  result.top_miss = two_players_ && ball_position_.y < -ball_radius;
  return result;
}

void PongEnv::steer_top_paddle_to(const float x) {
  const auto max_move = paddle_speed * time_step;
  top_paddle_ = std::clamp(top_paddle_ + std::clamp(x - top_paddle_, -max_move, max_move), paddle_min_x, paddle_max_x);
}

bool PongEnv::two_players() const { return two_players_; }

glm::vec2 PongEnv::ball_position() const { return ball_position_; }

glm::vec2 PongEnv::ball_velocity() const { return ball_velocity_; }

float PongEnv::bottom_paddle() const { return bottom_paddle_; }

float PongEnv::top_paddle() const { return top_paddle_; }

float PongEnv::move_paddle(const float paddle, const Action action) {
  auto direction = 0.0f;
  if (action == Action::Left) {
    direction = -1.0f;
  } else if (action == Action::Right) {
    direction = 1.0f;
  }
  return std::clamp(paddle + direction * paddle_speed * time_step, paddle_min_x, paddle_max_x);
}

glm::vec2 PongEnv::bounce_velocity(const float offset, const float speed, const bool upwards) {
  // The further from the paddle centre the ball hits, the more sideways it flies away.
  const auto angle = offset * max_bounce_angle;
  return glm::vec2{std::sin(angle), upwards ? -std::cos(angle) : std::cos(angle)} * speed;
}
} // namespace ai::pong
