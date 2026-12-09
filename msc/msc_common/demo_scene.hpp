#pragma once

#include <gp/misc/event.hpp>
#include <gp/sdl/scene_3d.hpp>

#include <glm/glm.hpp>

#include <cstdint>
#include <set>
#include <string>
#include <vector>

namespace msc {
/**
 * @brief A value of the demo that the user changes with a pair of keys while holding them.
 */
struct Parameter {
  std::string name{};
  float *value{};
  float min{};
  float max{};
  float speed{}; /**< Change per second while a key is held. */
  gp::misc::Event::ScanCode decrease{};
  gp::misc::Event::ScanCode increase{};
};

/**
 * @brief An on/off switch of the demo, flipped by a key press.
 */
struct Toggle {
  std::string name{};
  bool *value{};
  gp::misc::Event::ScanCode key{};
};

/**
 * @brief Base of all MSc demos.
 *
 * Reproduces the controls of the original GLUT programs: the left mouse button rotates the scene, the right mouse
 * button (or the wheel) zooms, and every parameter has a pair of keys. Until the user touches the mouse the scene
 * slowly turns by itself.
 */
class DemoScene : public gp::sdl::Scene3D {
public:
  /**
   * @brief Creates the window and runs the demo.
   */
  int run(const std::string &title, const int width = 1024, const int height = 768);

protected:
  virtual void setup() = 0;

  virtual void teardown() {}

  virtual void draw(const glm::mat4 &projection, const glm::mat4 &view) = 0;

  /**
   * @brief Called once per frame before draw().
   */
  virtual void animate(const float /*seconds*/) {}

  /**
   * @brief Lets a demo give a mouse button its own meaning. Return true when the drag was handled; otherwise the left
   * button rotates and the right button zooms.
   */
  virtual bool on_mouse_drag(const gp::misc::Event::MouseButton /*button*/, const float /*dx*/, const float /*dy*/) {
    return false;
  }

  /**
   * @brief Called for every key press (not for repeats), after the toggles.
   */
  virtual void on_key_press(const gp::misc::Event::ScanCode /*scan_code*/) {}

  /**
   * @brief Text printed with the controls, describing the mouse.
   */
  virtual std::string mouse_help() const;

  void add_parameter(Parameter parameter);
  void add_toggle(Toggle toggle);
  void set_distance(const float distance);
  void set_rotation(const glm::vec2 &rotation);
  void zoom(const float delta);
  float distance() const;

  glm::vec4 clear_color_{0.0f, 0.0f, 0.0f, 1.0f};

private:
  void loop(const gp::misc::Event &event) override;

  void resize(const int width, const int height);
  void update(const std::uint64_t timestamp);
  void print_help() const;
  void print_parameter(const Parameter &parameter) const;

  std::string title_{};
  std::vector<Parameter> parameters_{};
  std::vector<Toggle> toggles_{};
  std::set<gp::misc::Event::ScanCode> held_keys_{};

  glm::mat4 projection_{1.0f};
  glm::vec2 rotation_{20.0f, 0.0f}; /**< Degrees around X and Y. */
  float distance_{3.0f};
  bool auto_rotate_{true};
  std::uint64_t last_timestamp_ms_{};
};
} // namespace msc
