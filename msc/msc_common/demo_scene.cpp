#include "demo_scene.hpp"

#include <gp/gl/gl.hpp>
#include <gp/utils/utils.hpp>

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <iostream>
#include <string>

namespace msc {
namespace {
constexpr auto rotation_speed = 0.25f;     // degrees per pixel, as in the original demos
constexpr auto zoom_drag_speed = 0.005f;   // units per pixel, as in the original demos
constexpr auto zoom_scroll_speed = 0.1f;   // fraction of the distance per wheel step
constexpr auto auto_rotation_speed = 6.0f; // degrees per second
constexpr auto min_distance = 0.2f;
constexpr auto max_distance = 50.0f;

std::string key_name(const gp::misc::Event::ScanCode scan_code) {
  const auto index = static_cast<int>(scan_code) - static_cast<int>(gp::misc::Event::ScanCode::A);
  if (index >= 0 && index < 26) {
    return std::string(1, static_cast<char>('A' + index));
  }
  return "?";
}
} // namespace

int DemoScene::run(const std::string &title, const int width, const int height) {
  gp::utils::set_working_directory();
  title_ = title;
  init(width, height, title);
  return exec();
}

void DemoScene::add_parameter(Parameter parameter) { parameters_.push_back(std::move(parameter)); }

void DemoScene::add_toggle(Toggle toggle) { toggles_.push_back(std::move(toggle)); }

void DemoScene::set_distance(const float distance) { distance_ = distance; }

void DemoScene::set_rotation(const glm::vec2 &rotation) { rotation_ = rotation; }

float DemoScene::distance() const { return distance_; }

void DemoScene::zoom(const float delta) { distance_ = std::clamp(distance_ - delta, min_distance, max_distance); }

std::string DemoScene::mouse_help() const { return "left mouse button: rotate, right mouse button or wheel: zoom"; }

void DemoScene::loop(const gp::misc::Event &event) {
  using gp::misc::Event;

  switch (event.type()) {
  case Event::Type::Init:
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);
    setup();
    resize(event.init().width, event.init().height);
    last_timestamp_ms_ = event.timestamp();
    print_help();
    break;
  case Event::Type::Quit:
    teardown();
    break;
  case Event::Type::Resize:
    resize(event.resize().width, event.resize().height);
    break;
  case Event::Type::Redraw: {
    update(event.timestamp());

    auto view = glm::translate(glm::mat4{1.0f}, glm::vec3{0.0f, 0.0f, -distance_});
    view = glm::rotate(view, glm::radians(rotation_.x), glm::vec3{1.0f, 0.0f, 0.0f});
    view = glm::rotate(view, glm::radians(rotation_.y), glm::vec3{0.0f, 1.0f, 0.0f});

    glClearColor(clear_color_.r, clear_color_.g, clear_color_.b, clear_color_.a);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    draw(projection_, view);
    swap_buffers();
  } break;
  case Event::Type::MouseButton:
    if (event.mouse_button().action == Event::Action::Pressed) {
      auto_rotate_ = false;
    }
    break;
  case Event::Type::MouseMove: {
    const auto &move = event.mouse_move();
    if (move.left_is_down() && !on_mouse_drag(Event::MouseButton::Left, move.x_rel, move.y_rel)) {
      rotation_.x += move.y_rel * rotation_speed;
      rotation_.y += move.x_rel * rotation_speed;
    }
    if (move.middle_is_down()) {
      on_mouse_drag(Event::MouseButton::Middle, move.x_rel, move.y_rel);
    }
    if (move.right_is_down() && !on_mouse_drag(Event::MouseButton::Right, move.x_rel, move.y_rel)) {
      zoom(move.y_rel * zoom_drag_speed);
    }
  } break;
  case Event::Type::MouseScroll:
    distance_ =
        std::clamp(distance_ * (1.0f - event.mouse_scroll().vertical * zoom_scroll_speed), min_distance, max_distance);
    break;
  case Event::Type::Key:
    // Held keys repeat their press events; only the first one switches a toggle.
    if (event.key().action == Event::Action::Pressed && held_keys_.insert(event.key().scan_code).second) {
      for (const auto &toggle : toggles_) {
        if (event.key().scan_code == toggle.key) {
          *toggle.value = !*toggle.value;
          std::cout << toggle.name << ": " << (*toggle.value ? "on" : "off") << std::endl;
        }
      }
      on_key_press(event.key().scan_code);
    }
    if (event.key().action == Event::Action::Released) {
      held_keys_.erase(event.key().scan_code);
      for (const auto &parameter : parameters_) {
        if (event.key().scan_code == parameter.decrease || event.key().scan_code == parameter.increase) {
          print_parameter(parameter);
        }
      }
    }
#ifndef __EMSCRIPTEN__
    if (event.key().action == Event::Action::Pressed && event.key().scan_code == Event::ScanCode::Escape) {
      request_close();
    }
#endif
    break;
  default:
    break;
  }
}

void DemoScene::resize(const int width, const int height) {
  glViewport(0, 0, width, height);
  const auto aspect_ratio = static_cast<float>(width) / static_cast<float>(std::max(height, 1));
  projection_ = glm::perspective(glm::radians(60.0f), aspect_ratio, 0.01f, 100.0f);
}

void DemoScene::update(const std::uint64_t timestamp) {
  const auto seconds = static_cast<float>(timestamp - last_timestamp_ms_) / 1000.0f;
  last_timestamp_ms_ = timestamp;

  if (auto_rotate_) {
    rotation_.y += auto_rotation_speed * seconds;
  }

  const auto keyboard = keyboard_state();
  for (auto &parameter : parameters_) {
    auto direction = 0.0f;
    if (keyboard->is_down(parameter.decrease)) {
      direction -= 1.0f;
    }
    if (keyboard->is_down(parameter.increase)) {
      direction += 1.0f;
    }
    *parameter.value =
        std::clamp(*parameter.value + direction * parameter.speed * seconds, parameter.min, parameter.max);
  }

  animate(seconds);
}

void DemoScene::print_help() const {
  std::cout << title_ << "\n"
            << "  " << mouse_help() << "\n";
  for (const auto &parameter : parameters_) {
    std::cout << "  " << parameter.name << ": hold " << key_name(parameter.decrease) << " / "
              << key_name(parameter.increase) << " (" << *parameter.value << ")\n";
  }
  for (const auto &toggle : toggles_) {
    std::cout << "  " << toggle.name << ": press " << key_name(toggle.key) << "\n";
  }
  std::cout << std::flush;
}

void DemoScene::print_parameter(const Parameter &parameter) const {
  std::cout << parameter.name << ": " << *parameter.value << std::endl;
}
} // namespace msc
