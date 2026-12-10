#include "gestures.hpp"

#include <glm/glm.hpp>

#include <algorithm>
#include <cmath>

namespace demo {
namespace {
constexpr auto wheel_step_factor = 1.1f;
constexpr auto max_wheel_steps = 3.0f;
constexpr auto min_pinch_distance = 8.0f;
} // namespace

void Gestures::handle(const gp::misc::Event &event, const float pixel_density, PointerListener &listener) {
  using gp::misc::Event;
  switch (event.type()) {
  case Event::Type::MouseButton:
    used_ = true;
    if (event.mouse_button().button == Event::MouseButton::Left) {
      if (event.mouse_button().action == Event::Action::Pressed) {
        listener.pointer_pressed(mouse_ * pixel_density);
      } else {
        listener.pointer_released(mouse_ * pixel_density);
      }
    }
    break;
  case Event::Type::MouseMove: {
    const auto &move = event.mouse_move();
    mouse_ = {move.x, move.y};
    const auto delta = glm::vec2{move.x_rel, move.y_rel};
    // The button state of the event itself: a release outside of the window never arrives as a button event.
    if (move.left_is_down() && move.right_is_down()) {
      listener.pointer_dragged_both(delta);
    } else if (move.left_is_down()) {
      listener.pointer_dragged(delta);
    } else if (move.right_is_down()) {
      listener.pointer_dragged_secondary(delta);
    } else {
      listener.pointer_hovered(mouse_ * pixel_density);
    }
  } break;
  case Event::Type::MouseScroll: {
    const auto steps = std::clamp(event.mouse_scroll().vertical, -max_wheel_steps, max_wheel_steps);
    if (steps != 0.0f) {
      used_ = true;
      listener.pointer_zoomed(std::pow(wheel_step_factor, steps));
    }
  } break;
  case Event::Type::Finger:
    used_ = true;
    switch (event.finger().action) {
    case Event::Action::Pressed:
      finger_pressed(event.finger(), pixel_density, listener);
      break;
    case Event::Action::Released:
      finger_released(event.finger(), pixel_density, listener);
      break;
    default:
      finger_moved(event.finger(), pixel_density, listener);
      break;
    }
    break;
  default:
    break;
  }
}

bool Gestures::used() const { return used_; }

void Gestures::finger_pressed(const gp::misc::Event::FingerData &data,
                              const float pixel_density,
                              PointerListener &listener) {
  const auto position = glm::vec2{data.x, data.y};
  if (auto *finger = find(data.finger_id)) {
    finger->position = position;
    return;
  }
  // A second finger ends what the first one was doing; the two then drag and pinch together, and the one that
  // stays down longer does nothing more.
  if (single_finger_) {
    single_finger_ = false;
    listener.pointer_released(fingers_.front().position * pixel_density);
  }
  fingers_.push_back({data.finger_id, position});
  if (fingers_.size() == 1) {
    single_finger_ = true;
    listener.pointer_pressed(position * pixel_density);
  }
}

void Gestures::finger_moved(const gp::misc::Event::FingerData &data,
                            const float /*pixel_density*/,
                            PointerListener &listener) {
  auto *finger = find(data.finger_id);
  if (finger == nullptr) {
    return;
  }
  const auto position = glm::vec2{data.x, data.y};
  if (fingers_.size() == 1) {
    const auto delta = position - finger->position;
    finger->position = position;
    if (single_finger_) {
      listener.pointer_dragged(delta);
    }
    return;
  }
  if (fingers_.size() >= 3) {
    // Three fingers move together, without a pinch.
    if (finger == &fingers_[0] || finger == &fingers_[1] || finger == &fingers_[2]) {
      const auto center_before = three_finger_center();
      finger->position = position;
      listener.pointer_dragged_both(three_finger_center() - center_before);
    } else {
      finger->position = position;
    }
    return;
  }
  if (finger != &fingers_[0] && finger != &fingers_[1]) {
    finger->position = position;
    return;
  }
  const auto distance_before = finger_distance();
  const auto center_before = finger_center();
  finger->position = position;
  const auto distance = finger_distance();
  if (distance_before > min_pinch_distance && distance > min_pinch_distance) {
    listener.pointer_zoomed(distance / distance_before);
  }
  listener.pointer_dragged_secondary(finger_center() - center_before);
}

void Gestures::finger_released(const gp::misc::Event::FingerData &data,
                               const float pixel_density,
                               PointerListener &listener) {
  if (find(data.finger_id) == nullptr) {
    return;
  }
  std::erase_if(fingers_, [&data](const Finger &f) { return f.id == data.finger_id; });
  if (single_finger_) {
    single_finger_ = false;
    listener.pointer_released(glm::vec2{data.x, data.y} * pixel_density);
  }
}

Gestures::Finger *Gestures::find(const std::uint64_t id) {
  const auto it = std::ranges::find_if(fingers_, [id](const Finger &finger) { return finger.id == id; });
  return it != fingers_.end() ? &*it : nullptr;
}

float Gestures::finger_distance() const { return glm::distance(fingers_[0].position, fingers_[1].position); }

glm::vec2 Gestures::finger_center() const { return (fingers_[0].position + fingers_[1].position) * 0.5f; }

glm::vec2 Gestures::three_finger_center() const {
  return (fingers_[0].position + fingers_[1].position + fingers_[2].position) / 3.0f;
}
} // namespace demo
