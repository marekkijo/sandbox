#pragma once

#include "controls.hpp"

#include <gp/misc/event.hpp>

#include <glm/vec2.hpp>

#include <memory>
#include <string>

struct SDL_Renderer;

namespace demo {
/**
 * @brief The panel of the desktop build: the controls of the demo with their keys, drawn over the scene.
 *
 * In a browser there is no such panel; the web page builds its own from what bridge.hpp sends it.
 */
class Panel {
public:
  virtual ~Panel() = default;

  /**
   * @brief A panel drawn with OpenGL, or nullptr where there is none (in a browser).
   */
  static std::unique_ptr<Panel> create_for_opengl();

  /**
   * @brief A panel drawn with an SDL renderer, or nullptr where there is none (in a browser).
   */
  static std::unique_ptr<Panel> create_for_renderer(SDL_Renderer *renderer);

  /**
   * @brief Returns true when the event belongs to the panel and the scene should not act on it.
   */
  virtual bool handle_event(const gp::misc::Event &event) = 0;

  /**
   * @param window_size In window coordinates (not pixels).
   */
  virtual void draw(Controls &controls,
                    const std::string &title,
                    const glm::vec2 &window_size,
                    const float pixel_density,
                    const float seconds) = 0;

  /**
   * @brief True while the user types into a field of the panel.
   */
  virtual bool wants_text_input() const = 0;
};
} // namespace demo
