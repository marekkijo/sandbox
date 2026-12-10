#pragma once

#include <gp/misc/event.hpp>
#include <gp/misc/keyboard_state.hpp>
#include <gp/sdl/internal/gl_context.hpp>
#include <gp/sdl/internal/sdl_context.hpp>
#include <gp/sdl/internal/sdl_window.hpp>

#include <memory>
#include <mutex>
#include <string>

namespace gp::sdl {
class Scene3D {
public:
  explicit Scene3D(std::shared_ptr<internal::SDLContext> ctx = nullptr);
  virtual ~Scene3D();

  void init(const int width, const int height, const std::string &title, const bool async = false);
  int exec(const bool async_init = false);

  /**
   * @brief Asks for a window with as many pixels as the display has (a Retina display, a phone). Call before init().
   *
   * The Init and Resize events and width() and height() are in pixels; the mouse and finger coordinates are in window
   * coordinates, pixel_density() times smaller.
   */
  void set_high_pixel_density(const bool enabled);

protected:
  virtual void loop(const misc::Event &event) = 0;

  int width() const;
  int height() const;
  float pixel_density() const;
  /**
   * @brief Starts or stops the TextInput events.
   */
  void set_text_input(const bool enabled) const;

  std::uint64_t timestamp() const;
  void swap_buffers() const;
  void request_close();
  std::shared_ptr<misc::KeyboardState> keyboard_state() const;

private:
  void set_gl_hints();
  void platform_gl_init();
  void window_event_callback(const misc::Event &event);

  int width_{};
  int height_{};
  std::string title_{};
  bool high_pixel_density_{};

  std::shared_ptr<internal::SDLContext> ctx_;
  std::shared_ptr<internal::SDLWindow> wnd_;
  std::unique_ptr<internal::GLContext> gl_ctx_;

  std::mutex init_mutex_{};
  std::condition_variable init_cv_{};
  bool init_done_{};
};
} // namespace gp::sdl
