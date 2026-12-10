#include "scene.hpp"

#include <gp/gl/gl.hpp>
#include <gp/utils/utils.hpp>

#include <SDL3/SDL.h>

#include <algorithm>
#include <utility>

namespace demo {
namespace {
constexpr auto max_frame_seconds = 0.1f; // a frame after a pause (a hidden browser tab) does not jump ahead
} // namespace

Scene::Scene(std::string title)
    : host_{std::move(title)} {}

int Scene::run(const int width, const int height) {
  gp::utils::set_working_directory();
  set_high_pixel_density(true);
  init(width, height, host_.title());
  return exec();
}

Controls &Scene::controls() { return host_.controls(); }

bool Scene::pointer_used() const { return host_.gestures().used(); }

void Scene::loop(const gp::misc::Event &event) {
  using gp::misc::Event;
  switch (event.type()) {
  case Event::Type::Init:
    SDL_GL_SetSwapInterval(1);
    setup();
    host_.start(Panel::create_for_opengl());
    glViewport(0, 0, event.init().width, event.init().height);
    resized(event.init().width, event.init().height);
    last_timestamp_ms_ = event.timestamp();
    break;
  case Event::Type::Quit:
    host_.stop();
    teardown();
    break;
  case Event::Type::Resize:
    glViewport(0, 0, event.resize().width, event.resize().height);
    resized(event.resize().width, event.resize().height);
    break;
  case Event::Type::Redraw: {
    const auto seconds =
        std::min(static_cast<float>(event.timestamp() - last_timestamp_ms_) / 1000.0f, max_frame_seconds);
    last_timestamp_ms_ = event.timestamp();
    host_.update(seconds, *keyboard_state());
    update(seconds);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, width(), height());
    draw();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, width(), height());
    host_.draw({width(), height()}, pixel_density(), seconds);
    set_text_input(host_.wants_text_input());
    swap_buffers();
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
