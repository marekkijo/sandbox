#include "scene_2d.hpp"

#include <gp/utils/utils.hpp>

#include <algorithm>
#include <utility>

namespace demo {
namespace {
constexpr auto max_frame_seconds = 0.1f;
} // namespace

Scene2D::Scene2D(std::string title)
    : host_{std::move(title)} {}

int Scene2D::run(const int width, const int height) {
  gp::utils::set_working_directory();
  set_high_pixel_density(true);
  init(width, height, host_.title());
  return exec();
}

Controls &Scene2D::controls() { return host_.controls(); }

bool Scene2D::pointer_used() const { return host_.gestures().used(); }

void Scene2D::loop(const gp::misc::Event &event) {
  using gp::misc::Event;
  switch (event.type()) {
  case Event::Type::Init:
    setup();
    host_.start(Panel::create_for_renderer(renderer()->sdl_renderer()));
    resized(event.init().width, event.init().height);
    last_timestamp_ms_ = event.timestamp();
    break;
  case Event::Type::Quit:
    host_.stop();
    teardown();
    break;
  case Event::Type::Resize:
    resized(event.resize().width, event.resize().height);
    break;
  case Event::Type::Redraw: {
    const auto seconds =
        std::min(static_cast<float>(event.timestamp() - last_timestamp_ms_) / 1000.0f, max_frame_seconds);
    last_timestamp_ms_ = event.timestamp();
    host_.update(seconds, *keyboard_state());
    update(seconds);
    draw();
    host_.draw({width(), height()}, pixel_density(), seconds);
    set_text_input(host_.wants_text_input());
    r().present();
  } break;
  default: {
    if (host_.panel_takes(event)) {
      break;
    }
    input(event);
    const auto key = host_.handle_event(event, pixel_density(), *this);
    if (key == Key::None) {
      break;
    }
#ifndef __EMSCRIPTEN__
    if (key == Key::Escape) {
      request_close();
      break;
    }
#endif
    key_pressed(key);
  } break;
  }
}
} // namespace demo
