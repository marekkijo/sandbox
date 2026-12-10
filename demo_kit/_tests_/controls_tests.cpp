#include <demo_kit/controls.hpp>

#include <gp/misc/keyboard_state.hpp>

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

namespace {
using demo::Controls;
using demo::Key;

TEST(Controls, ToggleKey_FlipsOncePerPress) {
  Controls controls;
  auto wireframe = false;
  controls.toggle("Wireframe", wireframe).keys(Key::W);

  EXPECT_TRUE(controls.key_pressed(Key::W, false));
  EXPECT_TRUE(wireframe);
  EXPECT_TRUE(controls.key_pressed(Key::W, true)); // a held key repeats; still its key, but no second flip
  EXPECT_TRUE(wireframe);
  EXPECT_FALSE(controls.key_pressed(Key::X, false));
}

TEST(Controls, IntegerRange_StepsAndClamps) {
  Controls controls;
  auto count = 9;
  auto changes = 0;
  controls.range("Cubes", count, 1, 10).keys(Key::Minus, Key::Equals).on_change([&changes] { ++changes; });

  controls.key_pressed(Key::Equals, false);
  controls.key_pressed(Key::Equals, true);
  EXPECT_EQ(count, 10);
  EXPECT_EQ(changes, 1);
  controls.key_pressed(Key::Minus, false);
  EXPECT_EQ(count, 9);
  controls.set(0, 3.4);
  EXPECT_EQ(count, 3);
  controls.set(0, -20.0);
  EXPECT_EQ(count, 1);
}

TEST(Controls, FloatRange_ChangesWhileKeyIsHeld) {
  Controls controls;
  auto eta = 1.0f;
  controls.range("Eta", eta, 0.0f, 2.0f).keys(Key::L, Key::P).rate(0.5);
  gp::misc::KeyboardState keyboard;
  keyboard.process_key_event({gp::misc::Event::Action::Pressed, Key::P});

  controls.update(1.0f, keyboard);
  EXPECT_FLOAT_EQ(eta, 1.5f);
  controls.update(10.0f, keyboard);
  EXPECT_FLOAT_EQ(eta, 2.0f);
}

TEST(Controls, Choice_CyclesWithOneKeyAndBothWaysWithTwo) {
  Controls controls;
  auto shape = 0;
  auto model = 0;
  controls.choice("Shape", shape, {"Box", "Sphere", "Cylinder"}).keys(Key::S);
  controls.choice("Model", model, {"Fish", "Rose", "Shark"}).keys(Key::LeftBracket, Key::RightBracket);

  controls.key_pressed(Key::S, false);
  controls.key_pressed(Key::S, false);
  controls.key_pressed(Key::S, false);
  EXPECT_EQ(shape, 0);
  controls.key_pressed(Key::LeftBracket, false);
  EXPECT_EQ(model, 2);
  controls.key_pressed(Key::RightBracket, false);
  EXPECT_EQ(model, 0);
}

TEST(Controls, HiddenControl_IgnoresKeysAndSet) {
  Controls controls;
  auto shape = 0;
  auto radius = 50.0f;
  auto runs = 0;
  controls.choice("Shape", shape, {"Box", "Sphere"});
  controls.range("Radius", radius, 1.0f, 100.0f).when([&shape] { return shape == 1; });
  controls.action("Reset", [&runs] { ++runs; }).keys(Key::R).when([&shape] { return shape == 1; });

  controls.set(1, 80.0);
  EXPECT_FALSE(controls.key_pressed(Key::R, false));
  EXPECT_FLOAT_EQ(radius, 50.0f);
  EXPECT_EQ(runs, 0);

  shape = 1;
  controls.set(1, 80.0);
  EXPECT_TRUE(controls.key_pressed(Key::R, false));
  EXPECT_FLOAT_EQ(radius, 80.0f);
  EXPECT_EQ(runs, 1);
}

TEST(Controls, DescribeAndState_AreJsonForThePage) {
  Controls controls;
  auto fog = true;
  auto eta = 0.5f;
  controls.toggle("Fog", fog).keys(Key::F);
  controls.range("Eta", eta, 0.0f, 2.0f).keys(Key::L, Key::P).when([&fog] { return !fog; });
  controls.pointer(demo::PointerInput::Drag, "Rotate");

  const auto description = nlohmann::json::parse(controls.describe("Fresnel"));
  EXPECT_EQ(description["title"], "Fresnel");
  ASSERT_EQ(description["controls"].size(), 2u);
  EXPECT_EQ(description["controls"][0]["kind"], "toggle");
  EXPECT_EQ(description["controls"][0]["keys"], nlohmann::json::array({"F"}));
  EXPECT_EQ(description["controls"][1]["keys"], nlohmann::json::array({"L", "P"}));
  EXPECT_EQ(description["pointer"][0]["input"], "drag");

  const auto state = nlohmann::json::parse(controls.state());
  EXPECT_EQ(state["values"][0], 1.0);
  EXPECT_EQ(state["visible"], nlohmann::json::array({true, false}));
}
} // namespace
