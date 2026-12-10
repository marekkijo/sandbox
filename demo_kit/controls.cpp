#include "controls.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <utility>

namespace demo {
namespace {
const char *kind_name(const Control::Kind kind) {
  switch (kind) {
  case Control::Kind::Toggle:
    return "toggle";
  case Control::Kind::Range:
    return "range";
  case Control::Kind::Choice:
    return "choice";
  default:
    return "action";
  }
}

const char *pointer_name(const PointerInput input) {
  switch (input) {
  case PointerInput::Drag:
    return "drag";
  case PointerInput::DragSecondary:
    return "drag2";
  case PointerInput::DragBoth:
    return "drag3";
  case PointerInput::Zoom:
    return "zoom";
  case PointerInput::Tap:
    return "tap";
  case PointerInput::Keys:
    return "keys";
  default:
    return "walk";
  }
}

int offset_from(const Key key, const Key first) { return static_cast<int>(key) - static_cast<int>(first); }
} // namespace

std::string key_label(const Key key) {
  if (const auto letter = offset_from(key, Key::A); letter >= 0 && letter < 26) {
    return std::string(1, static_cast<char>('A' + letter));
  }
  if (const auto digit = offset_from(key, Key::Number0); digit >= 0 && digit < 10) {
    return std::string(1, static_cast<char>('0' + digit));
  }
  if (const auto function = offset_from(key, Key::F1); function >= 0 && function < 12) {
    return "F" + std::to_string(function + 1);
  }
  switch (key) {
  case Key::Space:
    return "Space";
  case Key::Return:
  case Key::Enter:
    return "Enter";
  case Key::Tab:
    return "Tab";
  case Key::Escape:
    return "Esc";
  case Key::Backspace:
    return "Backspace";
  case Key::Left:
    return "\xe2\x86\x90";
  case Key::Right:
    return "\xe2\x86\x92";
  case Key::Up:
    return "\xe2\x86\x91";
  case Key::Down:
    return "\xe2\x86\x93";
  case Key::LeftBracket:
    return "[";
  case Key::RightBracket:
    return "]";
  case Key::Minus:
    return "-";
  case Key::Equals:
    return "=";
  case Key::Comma:
    return ",";
  case Key::Period:
    return ".";
  case Key::Semicolon:
    return ";";
  case Key::Apostrophe:
    return "'";
  case Key::Slash:
    return "/";
  case Key::Backslash:
    return "\\";
  case Key::Grave:
    return "`";
  case Key::PageUp:
    return "PgUp";
  case Key::PageDown:
    return "PgDn";
  case Key::Home:
    return "Home";
  case Key::End:
    return "End";
  default:
    return "";
  }
}

Control &Control::keys(const Key first, const Key second) {
  first_key_ = first;
  second_key_ = second;
  return *this;
}

Control &Control::when(std::function<bool()> visible) {
  visible_ = std::move(visible);
  return *this;
}

Control &Control::on_change(std::function<void()> callback) {
  on_change_ = std::move(callback);
  return *this;
}

Control &Control::step(const double step) {
  step_ = step;
  return *this;
}

Control &Control::rate(const double units_per_second) {
  rate_ = units_per_second;
  return *this;
}

Control::Kind Control::kind() const { return kind_; }

const std::string &Control::label() const { return label_; }

Key Control::first_key() const { return first_key_; }

Key Control::second_key() const { return second_key_; }

double Control::min() const { return min_; }

double Control::max() const { return max_; }

double Control::step() const { return step_; }

bool Control::is_integer() const { return integer_; }

const std::vector<std::string> &Control::options() const { return options_; }

bool Control::visible() const { return !visible_ || visible_(); }

double Control::value() const { return get_ ? get_() : 0.0; }

Control &Controls::toggle(std::string label, bool &value) {
  auto &control = add(Control::Kind::Toggle, std::move(label));
  control.integer_ = true;
  control.step_ = 1.0;
  control.get_ = [&value] { return value ? 1.0 : 0.0; };
  control.set_ = [&value](const double v) { value = v >= 0.5; };
  return control;
}

Control &Controls::range(std::string label, float &value, const float min, const float max) {
  auto &control = add(Control::Kind::Range, std::move(label));
  control.min_ = min;
  control.max_ = max;
  control.step_ = (static_cast<double>(max) - min) / 100.0;
  control.rate_ = (static_cast<double>(max) - min) / 3.0;
  control.get_ = [&value] { return static_cast<double>(value); };
  control.set_ = [&value](const double v) { value = static_cast<float>(v); };
  return control;
}

Control &Controls::range(std::string label, int &value, const int min, const int max) {
  auto &control = add(Control::Kind::Range, std::move(label));
  control.integer_ = true;
  control.min_ = min;
  control.max_ = max;
  control.step_ = 1.0;
  control.get_ = [&value] { return static_cast<double>(value); };
  control.set_ = [&value](const double v) { value = static_cast<int>(std::lround(v)); };
  return control;
}

Control &Controls::choice(std::string label, int &value, std::vector<std::string> options) {
  auto &control = add(Control::Kind::Choice, std::move(label));
  control.integer_ = true;
  control.max_ = static_cast<double>(options.size()) - 1.0;
  control.step_ = 1.0;
  control.options_ = std::move(options);
  control.get_ = [&value] { return static_cast<double>(value); };
  control.set_ = [&value](const double v) { value = static_cast<int>(std::lround(v)); };
  return control;
}

Control &Controls::action(std::string label, std::function<void()> run) {
  auto &control = add(Control::Kind::Action, std::move(label));
  control.run_ = std::move(run);
  return control;
}

void Controls::pointer(const PointerInput input, std::string label) {
  for (auto &help : pointer_help_) {
    if (help.input == input) {
      help.label = std::move(label);
      return;
    }
  }
  pointer_help_.push_back({input, std::move(label), {}});
}

void Controls::keys_help(std::vector<Key> keys, std::string label) {
  pointer_help_.push_back({PointerInput::Keys, std::move(label), std::move(keys)});
}

std::size_t Controls::size() const { return controls_.size(); }

const Control &Controls::at(const std::size_t index) const { return *controls_.at(index); }

const std::vector<PointerHelp> &Controls::pointer_help() const { return pointer_help_; }

void Controls::set(const std::size_t index, const double value) {
  if (index >= controls_.size()) {
    return;
  }
  auto &control = *controls_[index];
  if (control.kind_ == Control::Kind::Action || !control.visible()) {
    return;
  }
  change(control, value);
}

void Controls::trigger(const std::size_t index) {
  if (index >= controls_.size()) {
    return;
  }
  auto &control = *controls_[index];
  if (!control.visible()) {
    return;
  }
  switch (control.kind_) {
  case Control::Kind::Action:
    if (control.run_) {
      control.run_();
    }
    break;
  case Control::Kind::Toggle:
    change(control, control.value() >= 0.5 ? 0.0 : 1.0);
    break;
  case Control::Kind::Choice:
    change(control, control.value() >= control.max_ ? 0.0 : control.value() + 1.0);
    break;
  default:
    break;
  }
}

bool Controls::key_pressed(const Key key, const bool repeated) {
  if (key == Key::None) {
    return false;
  }
  for (std::size_t index = 0; index < controls_.size(); ++index) {
    auto &control = *controls_[index];
    if ((key != control.first_key_ && key != control.second_key_) || !control.visible()) {
      continue;
    }
    switch (control.kind_) {
    case Control::Kind::Action:
    case Control::Kind::Toggle:
      if (!repeated) {
        trigger(index);
      }
      break;
    case Control::Kind::Choice:
      if (!repeated) {
        if (control.second_key_ == Key::None) {
          trigger(index);
        } else {
          const auto count = control.max_ + 1.0;
          const auto direction = key == control.first_key_ ? -1.0 : 1.0;
          change(control, std::fmod(control.value() + direction + count, count));
        }
      }
      break;
    case Control::Kind::Range:
      // Ranges of real numbers change in update() for as long as the key is held.
      if (control.integer_) {
        change(control, control.value() + (key == control.first_key_ ? -control.step_ : control.step_));
      }
      break;
    }
    return true;
  }
  return false;
}

void Controls::update(const float seconds, const gp::misc::KeyboardState &keyboard) {
  for (auto &owned : controls_) {
    auto &control = *owned;
    if (control.kind_ != Control::Kind::Range || control.integer_ || !control.visible()) {
      continue;
    }
    auto direction = 0.0;
    if (control.first_key_ != Key::None && keyboard.is_down(control.first_key_)) {
      direction -= 1.0;
    }
    if (control.second_key_ != Key::None && keyboard.is_down(control.second_key_)) {
      direction += 1.0;
    }
    if (direction == 0.0) {
      continue;
    }
    const auto value = std::clamp(control.value() + direction * control.rate_ * seconds, control.min_, control.max_);
    if (value != control.value()) {
      control.set_(value);
      if (control.on_change_) {
        control.on_change_();
      }
    }
  }
}

std::string Controls::describe(const std::string &title) const {
  auto controls = nlohmann::json::array();
  for (const auto &owned : controls_) {
    const auto &control = *owned;
    auto keys = nlohmann::json::array();
    for (const auto key : {control.first_key_, control.second_key_}) {
      if (key != Key::None) {
        keys.push_back(key_label(key));
      }
    }
    controls.push_back({
        {   "kind", kind_name(control.kind_)},
        {  "label",           control.label_},
        {   "keys",                     keys},
        {    "min",             control.min_},
        {    "max",             control.max_},
        {   "step",            control.step_},
        {"integer",         control.integer_},
        {"options",         control.options_}
    });
  }
  auto pointer = nlohmann::json::array();
  for (const auto &help : pointer_help_) {
    auto keys = nlohmann::json::array();
    for (const auto key : help.keys) {
      keys.push_back(key_label(key));
    }
    pointer.push_back({
        {"input", pointer_name(help.input)},
        {"label",               help.label},
        { "keys",                     keys}
    });
  }
  return nlohmann::json{
      {   "title",    title},
      {"controls", controls},
      { "pointer",  pointer}
  }
      .dump();
}

std::string Controls::state() const {
  auto values = nlohmann::json::array();
  auto visible = nlohmann::json::array();
  for (const auto &control : controls_) {
    values.push_back(control->value());
    visible.push_back(control->visible());
  }
  return nlohmann::json{
      { "values",  values},
      {"visible", visible}
  }
      .dump();
}

Control &Controls::add(const Control::Kind kind, std::string label) {
  auto control = std::make_unique<Control>();
  control->kind_ = kind;
  control->label_ = std::move(label);
  controls_.push_back(std::move(control));
  return *controls_.back();
}

void Controls::change(Control &control, const double value) {
  auto snapped = value;
  if (control.integer_ && control.step_ > 0.0) {
    snapped = control.min_ + std::round((snapped - control.min_) / control.step_) * control.step_;
  }
  snapped = std::clamp(snapped, control.min_, control.max_);
  if (snapped == control.value()) {
    return;
  }
  control.set_(snapped);
  if (control.on_change_) {
    control.on_change_();
  }
}
} // namespace demo
