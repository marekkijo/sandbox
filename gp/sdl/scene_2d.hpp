#pragma once

#include <gp/misc/event.hpp>
#include <gp/misc/keyboard_state.hpp>
#include <gp/sdl/internal/sdl_context.hpp>
#include <gp/sdl/internal/sdl_window.hpp>
#include <gp/sdl/renderer.hpp>

#include <memory>
#include <string>

namespace gp::sdl {
class Scene2D {
public:
  explicit Scene2D(std::shared_ptr<internal::SDLContext> ctx = nullptr);
  virtual ~Scene2D();

  Scene2D(Scene2D &&) = delete;
  Scene2D &operator=(Scene2D &&) = delete;
  Scene2D(const Scene2D &) = delete;
  Scene2D &operator=(const Scene2D &) = delete;

  void init(const int width, const int height, const std::string &title);
  int exec();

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
  void request_close();
  std::shared_ptr<const Renderer> renderer() const;
  const Renderer &r() const;
  std::shared_ptr<misc::KeyboardState> keyboard_state() const;

private:
  void window_event_callback(const misc::Event &event);

  int width_{};
  int height_{};
  std::string title_{};
  bool high_pixel_density_{};

  std::shared_ptr<internal::SDLContext> ctx_;
  std::unique_ptr<internal::SDLWindow> wnd_;
  std::shared_ptr<Renderer> r_;
};
} // namespace gp::sdl
