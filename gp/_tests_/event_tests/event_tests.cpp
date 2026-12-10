#include <gp/json/misc.hpp>
#include <gp/misc/event.hpp>

#include <gtest/gtest.h>
#include <stdexcept>
#include <utility>

namespace {
using gp::misc::Event;

TEST(EventCopyAssign, SameType_Init_CopiesData) {
  Event src{Event::Type::Init, 1u};
  src.init().width = 1920;
  src.init().height = 1080;

  Event dst{Event::Type::Init, 0u};
  dst = src;

  EXPECT_EQ(dst.type(), Event::Type::Init);
  EXPECT_EQ(dst.timestamp(), 1u);
  EXPECT_EQ(dst.init().width, 1920);
  EXPECT_EQ(dst.init().height, 1080);
}

TEST(EventCopyAssign, CrossType_InitToDragDrop_CopiesFilepath) {
  Event src{Event::Type::DragDrop, 42u};
  src.drag_drop().filepath = "/tmp/file.txt";

  Event dst{Event::Type::Init, 0u};
  dst.init().width = 800;
  dst = src;

  EXPECT_EQ(dst.type(), Event::Type::DragDrop);
  EXPECT_EQ(dst.timestamp(), 42u);
  EXPECT_EQ(dst.drag_drop().filepath, "/tmp/file.txt");
}

TEST(EventCopyAssign, CrossType_DragDropToKey_DestroysFilepath) {
  Event src{Event::Type::Key, 7u};
  src.key().action = Event::Action::Pressed;
  src.key().scan_code = Event::ScanCode::A;

  Event dst{Event::Type::DragDrop, 0u};
  dst.drag_drop().filepath = "/tmp/old.txt";
  dst = src;

  EXPECT_EQ(dst.type(), Event::Type::Key);
  EXPECT_EQ(dst.timestamp(), 7u);
  EXPECT_EQ(dst.key().action, Event::Action::Pressed);
  EXPECT_EQ(dst.key().scan_code, Event::ScanCode::A);
}

TEST(EventCopyAssign, SameType_DragDrop_CopiesFilepath) {
  Event src{Event::Type::DragDrop, 10u};
  src.drag_drop().filepath = "/home/user/drop.png";

  Event dst{Event::Type::DragDrop, 0u};
  dst.drag_drop().filepath = "/old/path.png";
  dst = src;

  EXPECT_EQ(dst.type(), Event::Type::DragDrop);
  EXPECT_EQ(dst.drag_drop().filepath, "/home/user/drop.png");
}

TEST(EventCopyAssign, SelfAssign_DoesNotCrash) {
  Event ev{Event::Type::DragDrop, 5u};
  ev.drag_drop().filepath = "/self/assign.txt";

  ev = ev; // NOLINT(clang-diagnostic-self-assign-overloaded)

  EXPECT_EQ(ev.type(), Event::Type::DragDrop);
  EXPECT_EQ(ev.drag_drop().filepath, "/self/assign.txt");
}

TEST(EventMoveAssign, CrossType_InitToDragDrop_MovesFilepath) {
  Event src{Event::Type::DragDrop, 99u};
  src.drag_drop().filepath = "/move/me.txt";

  Event dst{Event::Type::Init, 0u};
  dst = std::move(src);

  EXPECT_EQ(dst.type(), Event::Type::DragDrop);
  EXPECT_EQ(dst.timestamp(), 99u);
  EXPECT_EQ(dst.drag_drop().filepath, "/move/me.txt");
}

TEST(EventMoveAssign, CrossType_DragDropToKey_DestroysFilepath) {
  Event src{Event::Type::Key, 3u};
  src.key().action = Event::Action::Released;
  src.key().scan_code = Event::ScanCode::Escape;

  Event dst{Event::Type::DragDrop, 0u};
  dst.drag_drop().filepath = "/move/old.txt";
  dst = std::move(src);

  EXPECT_EQ(dst.type(), Event::Type::Key);
  EXPECT_EQ(dst.key().action, Event::Action::Released);
  EXPECT_EQ(dst.key().scan_code, Event::ScanCode::Escape);
}

TEST(EventCopyAssign, CrossType_DragDropToTextInput_CopiesText) {
  Event src{Event::Type::TextInput, 5u};
  src.text_input().text = "za\xc5\xbc\xc3\xb3\xc5\x82\xc4\x87";

  Event dst{Event::Type::DragDrop, 0u};
  dst.drag_drop().filepath = "/tmp/old.txt";
  dst = src;

  EXPECT_EQ(dst.type(), Event::Type::TextInput);
  EXPECT_EQ(dst.timestamp(), 5u);
  EXPECT_EQ(dst.text_input().text, src.text_input().text);
}

TEST(EventMoveAssign, CrossType_TextInputToFinger_CopiesData) {
  Event src{Event::Type::Finger, 8u};
  src.finger() = {Event::Action::Pressed, 3u, 10.0f, 20.0f, 1.0f, -2.0f, 0.5f};

  Event dst{Event::Type::TextInput, 0u};
  dst.text_input().text = "old";
  dst = std::move(src);

  EXPECT_EQ(dst.type(), Event::Type::Finger);
  EXPECT_EQ(dst.finger().action, Event::Action::Pressed);
  EXPECT_EQ(dst.finger().finger_id, 3u);
  EXPECT_FLOAT_EQ(dst.finger().x, 10.0f);
  EXPECT_FLOAT_EQ(dst.finger().y_rel, -2.0f);
  EXPECT_THROW(dst.text_input(), std::runtime_error);
}

TEST(EventJson, Finger_RoundTrip) {
  Event src{Event::Type::Finger, 11u};
  src.finger() = {Event::Action::Released, 7u, 100.5f, 200.25f, -3.0f, 4.0f, 1.0f};

  const auto dst = gp::json::to_event(gp::json::from_event(src));

  EXPECT_EQ(dst.type(), Event::Type::Finger);
  EXPECT_EQ(dst.timestamp(), 11u);
  EXPECT_EQ(dst.finger().action, Event::Action::Released);
  EXPECT_EQ(dst.finger().finger_id, 7u);
  EXPECT_FLOAT_EQ(dst.finger().x, 100.5f);
  EXPECT_FLOAT_EQ(dst.finger().y, 200.25f);
  EXPECT_FLOAT_EQ(dst.finger().x_rel, -3.0f);
  EXPECT_FLOAT_EQ(dst.finger().y_rel, 4.0f);
  EXPECT_FLOAT_EQ(dst.finger().pressure, 1.0f);
}

TEST(EventJson, TextInput_RoundTrip) {
  Event src{Event::Type::TextInput, 12u};
  src.text_input().text = "1,5";

  const auto dst = gp::json::to_event(gp::json::from_event(src));

  EXPECT_EQ(dst.type(), Event::Type::TextInput);
  EXPECT_EQ(dst.text_input().text, "1,5");
}

TEST(EventJson, MouseButton_RoundTrip_KeepsLeftButton) {
  Event src{Event::Type::MouseButton, 13u};
  src.mouse_button().action = Event::Action::Pressed;
  src.mouse_button().button = Event::MouseButton::Left;

  const auto dst = gp::json::to_event(gp::json::from_event(src));

  EXPECT_EQ(dst.mouse_button().action, Event::Action::Pressed);
  EXPECT_EQ(dst.mouse_button().button, Event::MouseButton::Left);
}
} // namespace
