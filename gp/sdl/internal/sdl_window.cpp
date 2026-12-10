#include "sdl_window.hpp"

#include <gp/misc/event.hpp>
#include <gp/sdl/sdl.hpp>

#include <stdexcept>

namespace gp::sdl::internal {
SDLWindow::SDLWindow(std::shared_ptr<SDLContext> ctx,
                     const int width,
                     const int height,
                     const std::string &title,
                     SDL_WindowFlags flags)
    : ctx_{std::move(ctx)}
    , wnd_{SDL_CreateWindow(title.c_str(), width, height, flags)} {
  if (!wnd()) {
    throw std::runtime_error{std::string{"SDL_CreateWindow error:"} + SDL_GetError()};
  }
}

SDLWindow::~SDLWindow() {
  ctx_->withdraw_window_event_callback(wnd_id());
  SDL_DestroyWindow(wnd());
}

SDL_Window *SDLWindow::wnd() const { return wnd_; }

float SDLWindow::pixel_density() const {
  const auto density = SDL_GetWindowPixelDensity(wnd());
  return density > 0.0f ? density : 1.0f;
}

void SDLWindow::set_text_input(const bool enabled) const {
  if (enabled == SDL_TextInputActive(wnd())) {
    return;
  }
  if (enabled) {
    SDL_StartTextInput(wnd());
  } else {
    SDL_StopTextInput(wnd());
  }
}

std::shared_ptr<misc::KeyboardState> SDLWindow::keyboard_state() const { return keyboard_state_; }

void SDLWindow::set_window_event_callback(SDLWindowEventCallback callback) {
  ctx_->set_window_event_callback(wnd_id(), [this](const misc::Event &event) {
    if (event.type() == misc::Event::Type::Key) {
      keyboard_state_->process_key_event(event.key());
    }
    if (window_event_callback_) {
      window_event_callback_(event);
    }
  });

  window_event_callback_ = std::move(callback);
}

Uint32 SDLWindow::wnd_id() const { return SDL_GetWindowID(wnd()); }
} // namespace gp::sdl::internal
