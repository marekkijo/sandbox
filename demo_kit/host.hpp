#pragma once

#include "controls.hpp"
#include "gestures.hpp"
#include "panel.hpp"

#include <gp/misc/event.hpp>
#include <gp/misc/keyboard_state.hpp>

#include <glm/vec2.hpp>

#include <memory>
#include <set>
#include <string>
#include <vector>

namespace demo {
/**
 * @brief What every demo has besides its scene: the controls, the gestures and the panel (or the web page) showing
 * them. Scene and Scene2D each own one and pass their events through it.
 */
class Host {
public:
  explicit Host(std::string title);
  ~Host();

  Host(const Host &) = delete;
  Host &operator=(const Host &) = delete;

  Controls &controls();
  const Gestures &gestures() const;
  const std::string &title() const;

  /**
   * @brief Call when the window exists and the demo has declared its controls.
   */
  void start(std::unique_ptr<Panel> panel);
  void stop();

  /**
   * @brief True when the event belongs to the panel; it then must not be handled any further.
   */
  bool panel_takes(const gp::misc::Event &event);

  /**
   * @brief Passes mouse and finger events to the listener and key presses to the controls.
   * @return The key that was pressed and that no control used, for the demo itself; Key::None otherwise.
   */
  Key handle_event(const gp::misc::Event &event, const float pixel_density, PointerListener &listener);

  /**
   * @brief Once per frame, before the demo updates itself.
   */
  void update(const float seconds, const gp::misc::KeyboardState &keyboard);

  /**
   * @brief Once per frame, after the demo has drawn itself.
   * @param window_size In pixels.
   */
  void draw(const glm::vec2 &window_size, const float pixel_density, const float seconds);

  bool wants_text_input() const;

private:
  void publish_state();

  std::string title_;
  Controls controls_{};
  Gestures gestures_{};
  std::unique_ptr<Panel> panel_{};
  std::vector<double> published_{};
  std::set<Key> held_{};
  bool panel_visible_{true};
};
} // namespace demo
