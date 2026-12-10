#pragma once

#include <gp/misc/event.hpp>
#include <gp/misc/keyboard_state.hpp>

#include <cstddef>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace demo {
using Key = gp::misc::Event::ScanCode;

/**
 * @brief Text shown for a key in the list of controls ("L", "[", "Space").
 */
std::string key_label(const Key key);

/**
 * @brief One thing of a demo the user can change: a switch, a number, a choice of several options or an action.
 *
 * A control is bound to a variable of the demo. It can be changed with its keys, in the panel of the desktop build
 * and on the web page, and all three stay in step.
 */
class Control {
public:
  enum class Kind {
    Toggle,
    Range,
    Choice,
    Action
  };

  /**
   * @brief The keys of the control. A toggle or an action has one key. A range has a key to decrease and a key to
   * increase its value. A choice has a key for the next option, or a pair for the previous and the next one.
   */
  Control &keys(const Key first, const Key second = Key::None);

  /**
   * @brief Shows the control only while the condition holds; its keys work only then, too.
   */
  Control &when(std::function<bool()> visible);

  /**
   * @brief Called after the value was changed by the user (not when the demo changes its variable itself).
   */
  Control &on_change(std::function<void()> callback);

  /**
   * @brief The change of a range per key press or slider notch (the default is 1 for whole numbers and 1/100 of the
   * range otherwise).
   */
  Control &step(const double step);

  /**
   * @brief How much a range changes per second while one of its keys is held (the default is 1/3 of the range).
   * Whole number ranges change by one step per key press instead.
   */
  Control &rate(const double units_per_second);

  Kind kind() const;
  const std::string &label() const;
  Key first_key() const;
  Key second_key() const;
  double min() const;
  double max() const;
  double step() const;
  bool is_integer() const;
  const std::vector<std::string> &options() const;
  bool visible() const;
  double value() const;

private:
  friend class Controls;

  Kind kind_{Kind::Action};
  std::string label_{};
  Key first_key_{Key::None};
  Key second_key_{Key::None};
  double min_{};
  double max_{1.0};
  double step_{};
  double rate_{};
  bool integer_{};
  std::vector<std::string> options_{};
  std::function<double()> get_{};
  std::function<void(double)> set_{};
  std::function<void()> run_{};
  std::function<bool()> visible_{};
  std::function<void()> on_change_{};
};

/**
 * @brief What the mouse or a finger does in the demo, for the list of controls.
 */
enum class PointerInput {
  Drag,          /**< Left mouse button drag, or one finger */
  DragSecondary, /**< Right mouse button drag, or two fingers */
  DragBoth,      /**< Both mouse buttons drag, or three fingers */
  Zoom,          /**< Mouse wheel, or a pinch */
  Tap,           /**< Click or tap */
  Walk,          /**< W A S D and the arrow keys, or the two thumbs */
  Keys           /**< Keys that are not a control (see Controls::keys_help) */
};

struct PointerHelp {
  PointerInput input{};
  std::string label{};
  std::vector<Key> keys{}; /**< Only for PointerInput::Keys */
};

/**
 * @brief The controls of a demo and what the pointer does in it.
 */
class Controls {
public:
  Controls() = default;

  Controls(const Controls &) = delete;
  Controls &operator=(const Controls &) = delete;

  Control &toggle(std::string label, bool &value);
  Control &range(std::string label, float &value, const float min, const float max);
  Control &range(std::string label, int &value, const int min, const int max);
  Control &choice(std::string label, int &value, std::vector<std::string> options);
  Control &action(std::string label, std::function<void()> run);

  /**
   * @brief Says what a pointer input does in the demo; a second call for the same input replaces the first.
   */
  void pointer(const PointerInput input, std::string label);

  /**
   * @brief Adds keys the demo handles itself (held keys, for example) to the list of controls.
   */
  void keys_help(std::vector<Key> keys, std::string label);

  std::size_t size() const;
  const Control &at(const std::size_t index) const;
  const std::vector<PointerHelp> &pointer_help() const;

  /**
   * @brief Sets the value of a control as the user would (clamped, snapped to the step, on_change called).
   */
  void set(const std::size_t index, const double value);

  /**
   * @brief Runs an action, flips a toggle or moves a choice to its next option.
   */
  void trigger(const std::size_t index);

  /**
   * @brief Handles a key press. Returns true when a control used the key.
   */
  bool key_pressed(const Key key, const bool repeated);

  /**
   * @brief Changes the ranges whose keys are held.
   */
  void update(const float seconds, const gp::misc::KeyboardState &keyboard);

  /**
   * @brief Everything about the controls that does not change while the demo runs, as JSON for the web page.
   */
  std::string describe(const std::string &title) const;

  /**
   * @brief The values and visibility of all controls, as JSON for the web page.
   */
  std::string state() const;

private:
  Control &add(const Control::Kind kind, std::string label);
  void change(Control &control, const double value);

  std::vector<std::unique_ptr<Control>> controls_{};
  std::vector<PointerHelp> pointer_help_{};
};
} // namespace demo
