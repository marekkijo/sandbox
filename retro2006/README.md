# retro2006

Eight small OpenGL programs I wrote in 2006, running again on today's
desktops and in the browser. Each one is a scene with a control panel on the right: buttons to switch what is drawn and
number fields for its parameters.

| Program | What it shows |
| --- | --- |
| `retro_001_shapes` | A box, sphere, cylinder, a twisted shape and a function surface built from points; size and density are editable |
| `retro_002_snow` | Snow of Koch fractal flakes, each drifting its own way down |
| `retro_003_solar_system` | The planets and their moons on inclined orbits, with orbit lines and motion blur |
| `retro_004_light_shadow` | A lit sphere, cone, box and cylinder with smooth or flat shading and motion blur |
| `retro_005_snow_koch` | The snow again with fog, lighting and motion blur, plus a Koch fractal editor |
| `retro_005_anaglyph` | The same with a red and green 3D view for anaglyph glasses |
| `retro_006_stl_viewer` | A viewer for STL models, filled or as a wireframe |
| `retro_008_motion_blur` | A spinning wireframe cube made of cubes, blurred through the accumulation buffer |

One more program from that set, a bitmap loader, was left out: it was an unfinished experiment that never drew anything.

## How they run today

The programs were written against two things that no longer exist in a usable form:

- **glenv**, my own small Windows DLL. It opened a window, kept a panel of buttons and edit boxes next to the scene, and
  sent everything (create, resize, timer ticks, mouse drags, button pushes, value changes) to one callback in the program.
- **OpenGL 1.1**: `glBegin`/`glEnd`, the matrix stacks, fixed-function lighting and fog, polygon modes and the
  accumulation buffer, none of which exist in WebGL 2 or the OpenGL core profile.

`retro_common` recreates both, so the original code compiles with almost no changes (only the `#include <gl\gl.h>`
paths and one file path in the STL viewer were edited):

- [glenv.cpp](retro_common/glenv.cpp) implements the glenv API on SDL3 and Dear ImGui, through `gp::sdl::Scene3D`.
  Its source is lost, so the look was read from the machine code of the old `glenv.dll`. Flat buttons sit in a column
  on the left and get a raised bevel and bold text under the mouse. The scene is in a sunken frame in the middle, kept
  at 4:3. Label edits are on the right. The bottom right corner has the diagonal stripes and "OpenGL" in the same
  shades of the base color. The scene renders into an offscreen framebuffer, and the timer messages arrive every
  `uiTimerMS`, as `WM_TIMER` did.
- [legacy_gl.cpp](retro_common/legacy_gl.cpp) implements the OpenGL 1.1 calls the programs use. Immediate mode vertices
  are turned into triangles on the CPU (keeping the vertex flat shading takes its color from), and one shader does the
  per-vertex lighting of up to eight lights, color material, normalization and fog. Polygon line mode is done by
  drawing the polygon edges, as OpenGL ES has no `glPolygonMode`. The accumulation buffer is a half float framebuffer.
- [include](retro_common/include) holds `windows.h`, `glenv.h`, `GL/gl.h` and `GL/glu.h` with just what the programs
  need.

Dragging over the scene with the mouse rotates it, and in some programs the wheel zooms, as in the originals.

The panel uses free fonts in place of Tahoma and Times New Roman:
[DejaVu Sans Condensed](https://dejavu-fonts.github.io/) and
[Liberation Serif](https://github.com/liberationfonts/liberation-fonts), with their licenses in
[retro_common/fonts](retro_common/fonts).

## Building

The programs are built with the rest of the repository, for the desktop with the `ninja` preset and for the browser
with `emscripten_no_pthreads`.
