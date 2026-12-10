#include "host.hpp"

#include "bridge.hpp"

#include <SDL3/SDL.h>

#include <utility>

namespace demo {
Host::Host(std::string title)
    : title_{std::move(title)} {
  // Touches arrive as finger events (see Gestures); SDL would otherwise also report them as a mouse.
  SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");
}

Host::~Host() { stop(); }

Controls &Host::controls() { return controls_; }

const Gestures &Host::gestures() const { return gestures_; }

const std::string &Host::title() const { return title_; }

void Host::start(std::unique_ptr<Panel> panel) {
  panel_ = std::move(panel);
  bridge::attach(&controls_);
  bridge::describe(controls_.describe(title_));
  published_.clear();
  publish_state();
}

void Host::stop() {
  bridge::attach(nullptr);
  panel_.reset();
}

bool Host::panel_takes(const gp::misc::Event &event) {
  using gp::misc::Event;
  if (panel_ && event.type() == Event::Type::Key && event.key().scan_code == Key::Tab) {
    if (event.key().action == Event::Action::Pressed) {
      panel_visible_ = !panel_visible_;
    }
    return true;
  }
  return panel_ && panel_visible_ && panel_->handle_event(event);
}

Key Host::handle_event(const gp::misc::Event &event, const float pixel_density, PointerListener &listener) {
  using gp::misc::Event;
  gestures_.handle(event, pixel_density, listener);
  if (event.type() != Event::Type::Key) {
    return Key::None;
  }
  const auto key = event.key().scan_code;
  if (event.key().action == Event::Action::Released) {
    held_.erase(key);
    return Key::None;
  }
  const auto repeated = !held_.insert(key).second;
  if (controls_.key_pressed(key, repeated) || repeated) {
    return Key::None;
  }
  return key;
}

void Host::update(const float seconds, const gp::misc::KeyboardState &keyboard) {
  if (!wants_text_input()) {
    controls_.update(seconds, keyboard);
  }
}

void Host::draw(const glm::vec2 &window_size, const float pixel_density, const float seconds) {
  if (panel_ && panel_visible_) {
    panel_->draw(controls_, title_, window_size / pixel_density, pixel_density, seconds);
  }
  publish_state();
}

bool Host::wants_text_input() const { return panel_ && panel_visible_ && panel_->wants_text_input(); }

void Host::publish_state() {
  auto current = std::vector<double>{};
  current.reserve(controls_.size() * 2);
  for (std::size_t index = 0; index < controls_.size(); ++index) {
    current.push_back(controls_.at(index).value());
    current.push_back(controls_.at(index).visible() ? 1.0 : 0.0);
  }
  if (current != published_) {
    published_ = std::move(current);
    bridge::state(controls_.state());
  }
}
} // namespace demo
