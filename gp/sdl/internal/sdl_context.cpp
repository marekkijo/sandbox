#include "sdl_context.hpp"

#include <gp/sdl/internal/misc.hpp>
#include <gp/sdl/sdl.hpp>

#include <stdexcept>

#ifdef __EMSCRIPTEN__
# include <emscripten.h>
#endif

namespace gp::sdl::internal {
SDLContext::SDLContext() {
  if (context_created_) {
    throw std::runtime_error{"SDL context already created"};
  }
  if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS)) {
    throw std::runtime_error{std::string{"SDL_Init error:"} + SDL_GetError()};
  }
  context_created_ = true;
}

SDLContext::~SDLContext() {
  SDL_Quit();
  context_created_ = false;
}

void SDLContext::set_window_event_callback(const std::uint32_t wnd_id, SDLWindowEventCallback callback) {
  window_event_callbacks_[wnd_id] = std::move(callback);
}

void SDLContext::withdraw_window_event_callback(const std::uint32_t wnd_id) { window_event_callbacks_.erase(wnd_id); }

std::uint64_t SDLContext::timestamp() const { return SDL_GetTicks(); }

int SDLContext::exec() const {
  {
    misc::Event event(misc::Event::Type::Init, timestamp());
    for (const auto &[wnd_id, callback] : window_event_callbacks_) {
      const auto wnd = SDL_GetWindowFromID(wnd_id);
      SDL_GetWindowSizeInPixels(wnd, &event.init().width, &event.init().height);
      callback(event);
    }
  }

#ifdef __EMSCRIPTEN__
  emscripten_set_main_loop_arg(emscripten_main_loop, (void *)this, 0, true);
  return return_code_;
#else
  auto return_code = 0;
  auto quit_flag = false;
  while (!quit_flag) {
    return_code = exec_loop(quit_flag);
  }
  return return_code;
#endif
}

void SDLContext::request_close() {
  SDL_Event quit_event;
  quit_event.type = SDL_EVENT_QUIT;
  SDL_PushEvent(&quit_event);
}

#ifdef __EMSCRIPTEN__
void SDLContext::emscripten_main_loop(void *arg) {
  auto *context = static_cast<SDLContext *>(arg);
  auto quit_flag = false;
  context->return_code_ = context->exec_loop(quit_flag);
  if (quit_flag) {
    emscripten_cancel_main_loop();
  }
}
#endif

int SDLContext::exec_loop(bool &quit_flag) const {
  int return_code = 0;
  SDL_Event sdl_event;

  while (SDL_PollEvent(&sdl_event)) {
    switch (sdl_event.type) {
    case SDL_EVENT_QUIT: {
      misc::Event event(misc::Event::Type::Quit, timestamp());
      forward_event_to_all_windows(event);

      quit_flag = true;
    } break;
    case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED: {
      const auto wnd_id = sdl_event.window.windowID;
      misc::Event event(misc::Event::Type::Resize, timestamp());
      event.resize().width = sdl_event.window.data1;
      event.resize().height = sdl_event.window.data2;
      forward_event_to_window(wnd_id, event);
    } break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP: {
      const auto wnd_id = sdl_event.button.windowID;
      misc::Event event(misc::Event::Type::MouseButton, timestamp());
      switch (sdl_event.type) {
      case SDL_EVENT_MOUSE_BUTTON_DOWN:
        event.mouse_button().action = misc::Event::Action::Pressed;
        break;
      case SDL_EVENT_MOUSE_BUTTON_UP:
        event.mouse_button().action = misc::Event::Action::Released;
        break;
      default:
        event.mouse_button().action = misc::Event::Action::None;
        break;
      }
      switch (sdl_event.button.button) {
      case SDL_BUTTON_LEFT:
        event.mouse_button().button = misc::Event::MouseButton::Left;
        break;
      case SDL_BUTTON_MIDDLE:
        event.mouse_button().button = misc::Event::MouseButton::Middle;
        break;
      case SDL_BUTTON_RIGHT:
        event.mouse_button().button = misc::Event::MouseButton::Right;
        break;
      default:
        event.mouse_button().button = misc::Event::MouseButton::None;
        break;
      }
      forward_event_to_window(wnd_id, event);
    } break;
    case SDL_EVENT_MOUSE_MOTION: {
      const auto wnd_id = sdl_event.motion.windowID;
      misc::Event event(misc::Event::Type::MouseMove, timestamp());
      event.mouse_move().x = sdl_event.motion.x;
      event.mouse_move().y = sdl_event.motion.y;
      event.mouse_move().x_rel = sdl_event.motion.xrel;
      event.mouse_move().y_rel = sdl_event.motion.yrel;
      event.mouse_move().mouse_button_mask = misc::Event::MouseButtonMask::None;
      event.mouse_move().mouse_button_mask |=
          (sdl_event.motion.state & SDL_BUTTON_LMASK) ? misc::Event::MouseButtonMask::Left : 0;
      event.mouse_move().mouse_button_mask |=
          (sdl_event.motion.state & SDL_BUTTON_MMASK) ? misc::Event::MouseButtonMask::Middle : 0;
      event.mouse_move().mouse_button_mask |=
          (sdl_event.motion.state & SDL_BUTTON_RMASK) ? misc::Event::MouseButtonMask::Right : 0;
      forward_event_to_window(wnd_id, event);
    } break;
    case SDL_EVENT_MOUSE_WHEEL: {
      const auto wnd_id = sdl_event.wheel.windowID;
      misc::Event event(misc::Event::Type::MouseScroll, timestamp());
      event.mouse_scroll().horizontal = sdl_event.wheel.x;
      event.mouse_scroll().vertical = sdl_event.wheel.y;
      forward_event_to_window(wnd_id, event);
    } break;
    case SDL_EVENT_KEY_DOWN:
    case SDL_EVENT_KEY_UP: {
      const auto wnd_id = sdl_event.key.windowID;
      misc::Event event(misc::Event::Type::Key, timestamp());
      switch (sdl_event.type) {
      case SDL_EVENT_KEY_DOWN:
        event.key().action = misc::Event::Action::Pressed;
        break;
      case SDL_EVENT_KEY_UP:
        event.key().action = misc::Event::Action::Released;
        break;
      default:
        event.key().action = misc::Event::Action::None;
        break;
      }
      event.key().scan_code = to_scan_code(sdl_event.key.scancode);
      forward_event_to_window(wnd_id, event);
    } break;
    case SDL_EVENT_FINGER_DOWN:
    case SDL_EVENT_FINGER_UP:
    case SDL_EVENT_FINGER_CANCELED:
    case SDL_EVENT_FINGER_MOTION: {
      const auto wnd_id = sdl_event.tfinger.windowID;
      misc::Event event(misc::Event::Type::Finger, timestamp());
      switch (sdl_event.type) {
      case SDL_EVENT_FINGER_DOWN:
        event.finger().action = misc::Event::Action::Pressed;
        break;
      case SDL_EVENT_FINGER_UP:
      case SDL_EVENT_FINGER_CANCELED:
        event.finger().action = misc::Event::Action::Released;
        break;
      default:
        event.finger().action = misc::Event::Action::None;
        break;
      }
      // SDL reports fingers in 0..1 of the window; the mouse is in window coordinates.
      auto width = 0;
      auto height = 0;
      SDL_GetWindowSize(SDL_GetWindowFromID(wnd_id), &width, &height);
      event.finger().finger_id = sdl_event.tfinger.fingerID;
      event.finger().x = sdl_event.tfinger.x * static_cast<float>(width);
      event.finger().y = sdl_event.tfinger.y * static_cast<float>(height);
      event.finger().x_rel = sdl_event.tfinger.dx * static_cast<float>(width);
      event.finger().y_rel = sdl_event.tfinger.dy * static_cast<float>(height);
      event.finger().pressure = sdl_event.tfinger.pressure;
      forward_event_to_window(wnd_id, event);
    } break;
    case SDL_EVENT_TEXT_INPUT: {
      const auto wnd_id = sdl_event.text.windowID;
      misc::Event event(misc::Event::Type::TextInput, timestamp());
      event.text_input().text = sdl_event.text.text;
      forward_event_to_window(wnd_id, event);
    } break;
    case SDL_EVENT_DROP_FILE: {
      const auto wnd_id = sdl_event.drop.windowID;
      misc::Event event(misc::Event::Type::DragDrop, timestamp());
      event.drag_drop().filepath = sdl_event.drop.data;
      forward_event_to_window(wnd_id, event);
    } break;
    default:
      break;
    }

    if (quit_flag) {
      return return_code;
    }
  }

  const misc::Event redraw_event(misc::Event::Type::Redraw, timestamp());
  forward_event_to_all_windows(redraw_event);

  return return_code;
}

void SDLContext::forward_event_to_window(const std::uint32_t wnd_id, const misc::Event &event) const {
  const auto it = window_event_callbacks_.find(wnd_id);
  if (it != window_event_callbacks_.end()) {
    it->second(event);
  }
}

void SDLContext::forward_event_to_all_windows(const misc::Event &event) const {
  for (const auto &[wnd_id, callback] : window_event_callbacks_) {
    callback(event);
  }
}

bool SDLContext::context_created_{false};
} // namespace gp::sdl::internal
