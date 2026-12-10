#include <demo_kit/gestures.hpp>
#include <demo_kit/walk_input.hpp>

#include <gp/misc/keyboard_state.hpp>

#include <gtest/gtest.h>

#include <string>

namespace {
using gp::misc::Event;

struct Recorder : demo::PointerListener {
  void pointer_pressed(const glm::vec2 &position) override {
    log += "P";
    last = position;
  }

  void pointer_released(const glm::vec2 &position) override {
    log += "R";
    last = position;
  }

  void pointer_dragged(const glm::vec2 &delta) override {
    log += "D";
    drag += delta;
  }

  void pointer_dragged_secondary(const glm::vec2 &delta) override {
    log += "S";
    secondary += delta;
  }

  void pointer_zoomed(const float factor) override {
    log += "Z";
    zoom *= factor;
  }

  std::string log{};
  glm::vec2 last{};
  glm::vec2 drag{};
  glm::vec2 secondary{};
  float zoom{1.0f};
};

Event finger(const Event::Action action, const std::uint64_t id, const float x, const float y) {
  Event event{Event::Type::Finger, 0u};
  event.finger() = {action, id, x, y, 0.0f, 0.0f, 1.0f};
  return event;
}

TEST(Gestures, Mouse_LeftDragRightDragAndWheel) {
  demo::Gestures gestures;
  Recorder recorder;

  Event move{Event::Type::MouseMove, 0u};
  move.mouse_move() = {10.0f, 20.0f, 3.0f, 4.0f, Event::MouseButtonMask::Left};
  gestures.handle(move, 2.0f, recorder);
  move.mouse_move().mouse_button_mask = Event::MouseButtonMask::Right;
  gestures.handle(move, 2.0f, recorder);
  Event wheel{Event::Type::MouseScroll, 0u};
  wheel.mouse_scroll().vertical = 1.0f;
  gestures.handle(wheel, 2.0f, recorder);
  Event press{Event::Type::MouseButton, 0u};
  press.mouse_button() = {Event::Action::Pressed, Event::MouseButton::Left};
  gestures.handle(press, 2.0f, recorder);

  EXPECT_EQ(recorder.log, "DSZP");
  EXPECT_EQ(recorder.drag, (glm::vec2{3.0f, 4.0f}));
  EXPECT_EQ(recorder.secondary, (glm::vec2{3.0f, 4.0f}));
  EXPECT_FLOAT_EQ(recorder.zoom, 1.1f);
  EXPECT_EQ(recorder.last, (glm::vec2{20.0f, 40.0f})); // positions are in pixels
  EXPECT_TRUE(gestures.used());
}

TEST(Gestures, OneFinger_PressesDragsAndReleases) {
  demo::Gestures gestures;
  Recorder recorder;

  gestures.handle(finger(Event::Action::Pressed, 1u, 100.0f, 100.0f), 1.0f, recorder);
  gestures.handle(finger(Event::Action::None, 1u, 110.0f, 95.0f), 1.0f, recorder);
  gestures.handle(finger(Event::Action::Released, 1u, 110.0f, 95.0f), 1.0f, recorder);

  EXPECT_EQ(recorder.log, "PDR");
  EXPECT_EQ(recorder.drag, (glm::vec2{10.0f, -5.0f}));
}

TEST(Gestures, TwoFingers_PinchAndDragTogether_ThenTheLastFingerDoesNothing) {
  demo::Gestures gestures;
  Recorder recorder;

  gestures.handle(finger(Event::Action::Pressed, 1u, 100.0f, 100.0f), 1.0f, recorder);
  gestures.handle(finger(Event::Action::Pressed, 2u, 200.0f, 100.0f), 1.0f, recorder);
  EXPECT_EQ(recorder.log, "PR"); // the second finger ends the press of the first
  recorder.log.clear();

  gestures.handle(finger(Event::Action::None, 2u, 300.0f, 100.0f), 1.0f, recorder);
  EXPECT_EQ(recorder.log, "ZS");
  EXPECT_FLOAT_EQ(recorder.zoom, 2.0f);
  EXPECT_EQ(recorder.secondary, (glm::vec2{50.0f, 0.0f}));
  recorder.log.clear();

  gestures.handle(finger(Event::Action::Released, 2u, 300.0f, 100.0f), 1.0f, recorder);
  gestures.handle(finger(Event::Action::None, 1u, 150.0f, 150.0f), 1.0f, recorder);
  gestures.handle(finger(Event::Action::Released, 1u, 150.0f, 150.0f), 1.0f, recorder);
  EXPECT_EQ(recorder.log, "");
}

TEST(WalkInput, KeysAndThumbs) {
  demo::WalkInput walk;
  gp::misc::KeyboardState keyboard;
  const auto window = glm::vec2{800.0f, 400.0f};

  keyboard.process_key_event({Event::Action::Pressed, Event::ScanCode::W});
  keyboard.process_key_event({Event::Action::Pressed, Event::ScanCode::Left});
  auto axes = walk.axes(keyboard);
  EXPECT_FLOAT_EQ(axes.forward, 1.0f);
  EXPECT_FLOAT_EQ(axes.turn, -1.0f);
  keyboard.process_key_event({Event::Action::Released, Event::ScanCode::W});

  // Left thumb: a stick where it lands. Right thumb: turns by dragging.
  walk.handle(finger(Event::Action::Pressed, 1u, 100.0f, 300.0f), window);
  walk.handle(finger(Event::Action::None, 1u, 100.0f, 100.0f), window);
  axes = walk.axes(keyboard);
  EXPECT_FLOAT_EQ(axes.forward, 1.0f);
  EXPECT_FLOAT_EQ(axes.strafe, 0.0f);

  walk.handle(finger(Event::Action::Pressed, 2u, 600.0f, 200.0f), window);
  auto drag = finger(Event::Action::None, 2u, 700.0f, 200.0f);
  drag.finger().x_rel = 100.0f;
  walk.handle(drag, window);
  EXPECT_GT(walk.take_turn(), 0.0f);
  EXPECT_FLOAT_EQ(walk.take_turn(), 0.0f);

  walk.handle(finger(Event::Action::Released, 1u, 100.0f, 100.0f), window);
  EXPECT_FLOAT_EQ(walk.axes(keyboard).forward, 0.0f);
}
} // namespace
