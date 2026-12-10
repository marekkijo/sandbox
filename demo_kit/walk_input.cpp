#include "walk_input.hpp"

#include <glm/glm.hpp>

#include <algorithm>

namespace demo {
namespace {
using Key = gp::misc::Event::ScanCode;

constexpr auto stick_radius = 56.0f;       // window coordinates; the stick is at full tilt this far from its origin
constexpr auto radians_per_unit = 0.0055f; // of a drag
} // namespace

void WalkInput::handle(const gp::misc::Event &event, const glm::vec2 &window_size) {
  using gp::misc::Event;
  switch (event.type()) {
  case Event::Type::MouseMove:
    if (event.mouse_move().left_is_down()) {
      turn_ += event.mouse_move().x_rel * radians_per_unit;
    }
    break;
  case Event::Type::Finger: {
    const auto &finger = event.finger();
    const auto position = glm::vec2{finger.x, finger.y};
    switch (finger.action) {
    case Event::Action::Pressed:
      if (position.x < window_size.x * 0.5f) {
        if (!stick_) {
          stick_ = Stick{finger.finger_id, position, position};
        }
      } else if (!look_finger_) {
        look_finger_ = finger.finger_id;
      }
      break;
    case Event::Action::Released:
      if (stick_ && stick_->finger == finger.finger_id) {
        stick_.reset();
      }
      if (look_finger_ == finger.finger_id) {
        look_finger_.reset();
      }
      break;
    default:
      if (stick_ && stick_->finger == finger.finger_id) {
        stick_->position = position;
      }
      if (look_finger_ == finger.finger_id) {
        turn_ += finger.x_rel * radians_per_unit;
      }
      break;
    }
  } break;
  default:
    break;
  }
}

WalkInput::Axes WalkInput::axes(const gp::misc::KeyboardState &keyboard) const {
  const auto pair = [&keyboard](const Key negative, const Key positive) {
    return (keyboard.is_down(positive) ? 1.0f : 0.0f) - (keyboard.is_down(negative) ? 1.0f : 0.0f);
  };
  auto axes = Axes{};
  axes.forward = std::clamp(pair(Key::S, Key::W) + pair(Key::Down, Key::Up), -1.0f, 1.0f);
  axes.strafe = pair(Key::A, Key::D);
  axes.turn = pair(Key::Left, Key::Right);
  if (stick_) {
    const auto tilt = (stick_->position - stick_->origin) / stick_radius;
    axes.forward = std::clamp(axes.forward - tilt.y, -1.0f, 1.0f);
    axes.strafe = std::clamp(axes.strafe + tilt.x, -1.0f, 1.0f);
  }
  return axes;
}

float WalkInput::take_turn() {
  const auto turn = turn_;
  turn_ = 0.0f;
  return turn;
}
} // namespace demo
