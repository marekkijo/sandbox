# demo_kit

What the programs of this repository have in common once they are demos: things the viewer can change, and ways to
change them that are the same everywhere.

A demo declares its controls once, each bound to one of its variables:

```cpp
#include <demo_kit/scene.hpp>

class Spinner : public demo::Scene {
public:
  Spinner()
      : Scene{"Spinner"} {
    using demo::Key;
    controls().toggle("Turns", turning_).keys(Key::Space);
    controls().range("Speed", speed_, 0.0f, 360.0f).keys(Key::Minus, Key::Equals).when([this]() { return turning_; });
    controls().choice("Shape", shape_, {"Cube", "Sphere"}).keys(Key::Left, Key::Right);
    controls().action("Start again", [this]() { angle_ = 0.0f; }).keys(Key::R);
    controls().pointer(demo::PointerInput::Drag, "Rotate");
  }

private:
  void setup() override {}                  // the OpenGL context is ready: create shaders and buffers
  void update(const float seconds) override { angle_ += turning_ ? speed_ * seconds : 0.0f; }
  void draw() override {}                   // one frame, into the window
  void pointer_dragged(const glm::vec2 &delta) override { angle_ += delta.x; }

  bool turning_{true};
  float speed_{90.0f};
  int shape_{};
  float angle_{};
};

int main() { return Spinner{}.run(); }
```

From that one list the demo gets:

- **keys**: a press for a switch, an action or a choice, and a pair of keys held down for a number;
- **a panel** in the window of the desktop build, drawn with ImGui, with every control, its value and its keys
  (`Tab` hides it);
- **a description for a web page**: in the browser there is no panel inside the canvas. The demo hands its controls
  to the page as JSON, the page draws them as part of itself and sends changes back, and both stay in step
  ([`bridge.hpp`](bridge.hpp)).

Pointer input arrives as gestures, the same for a mouse and for fingers ([`gestures.hpp`](gestures.hpp)): a drag (one
finger), a second drag (the right button, or two fingers), a zoom (the wheel, or a pinch) and a tap.
[`OrbitCamera`](orbit_camera.hpp) turns these into a camera that orbits a point, and [`WalkInput`](walk_input.hpp)
into walking: keys on the desktop, two thumbs on a phone.

`demo::Scene` is for demos that draw with OpenGL, `demo::Scene2D` for those that draw with the 2D renderer of SDL.
