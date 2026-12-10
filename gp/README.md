# gp

The base every program here is built on: a window with its events, thin wrappers of OpenGL objects, and a few helpers.
It hides the differences between the desktop (OpenGL 4.1) and the browser (OpenGL ES 3.0, which is WebGL 2), so a
program is written once for both.

| Directory | What it is |
| --- | --- |
| [`sdl`](sdl) | `Scene3D`, a window with an OpenGL context, and `Scene2D`, a window drawn with the 2D renderer of SDL 3. A program derives from one of them, gets its events in `loop()` and calls `exec()`. Also `load_image` (PNG, BMP) |
| [`misc`](misc) | `Event`: one type for what happens to the window (init, resize, redraw, quit), the mouse, the keyboard, fingers, typed text and dropped files. `KeyboardState` remembers which keys are held |
| [`gl`](gl) | RAII wrappers of OpenGL objects: buffers, vertex arrays, textures, samplers, framebuffers, renderbuffers, shaders and shader programs, all on one `Handle` that deletes its object once. Helpers to build a program from shader files and to load a texture |
| [`math`](math) | Comparing floats, crossing of line segments, wrapping angles |
| [`utils`](utils) | Splitting strings, reading a text file, random strings, setting the working directory to the program's own |
| [`json`](json) | `Event` to and from JSON, for sending input over the network. A separate target, `gp_json` |
| [`ffmpeg`](ffmpeg) | Deleters for FFmpeg's codec contexts, packets, frames and scalers, and the codec for a name. A separate target, `gp_ffmpeg`, desktop only |

The programs use `gp` through [`demo_kit`](../demo_kit), which adds the controls they share. Only
[AI Pong](../ai/ai_pong), the [streaming](../streaming) programs and the [model loaders](../loaders) use `gp` directly.

A minimal program:

```cpp
#include <gp/sdl/scene_3d.hpp>
#include <gp/misc/event.hpp>

class Clear : public gp::sdl::Scene3D {
  void loop(const gp::misc::Event &event) override {
    if (event.type() == gp::misc::Event::Type::Redraw) {
      glClearColor(0.1f, 0.1f, 0.2f, 1.0f);
      glClear(GL_COLOR_BUFFER_BIT);
      swap_buffers();
    }
  }
};

int main() {
  Clear scene;
  scene.init(800, 600, "Clear");
  return scene.exec();
}
```

Tests are in [`_tests_`](_tests_): events, the `Handle` and `Scene3D`.
