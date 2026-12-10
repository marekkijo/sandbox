# retro2006

Eight small OpenGL programs I wrote in 2006, when I was learning to program graphics, rewritten to run on today's
desktops, in the browser and on a phone. They draw what they drew then; how they are written is new.

| Program | What it shows |
| --- | --- |
| `retro_001_shapes` | A box, a sphere, a cylinder, a vase and the graph of a function as clouds of points and rings of lines; sizes and density can be changed |
| `retro_002_snow` | Snow: every snowflake is a small Koch snowflake that drifts and tumbles at random |
| `retro_003_solar_system` | The Sun, nine planets and 23 moons as lit spheres on tilted orbits, with orbit lines and motion blur |
| `retro_004_light_shadow` | A sphere, a cone, a box and a cylinder built triangle by triangle, lit with a sharp highlight, flat or smooth shaded |
| `retro_005_snow_koch` | The snow with light, fog and motion blur, and one Koch snowflake up close: its corners, steps and random spikes can be changed |
| `retro_005_anaglyph` | The same drawn twice, in red and in green, for 3D glasses |
| `retro_006_stl_viewer` | A viewer of binary STL models, solid or as a wireframe |
| `retro_008_motion_blur` | A block of 512 spinning cubes with motion blur |

One more program from that set, a bitmap loader, was left out: it was an unfinished experiment that never drew anything.

## Controls

Every program lists its controls in a panel (`Tab` hides it) and on its page of the web gallery, each with its key.
The same ones in all programs:

| | Mouse | Touch | Keys |
| --- | --- | --- | --- |
| Rotate | drag | one finger | `X`, `Y`, `Z` make the scene turn by itself; a drag stops it |
| Move | drag with the right button | two fingers | |
| Zoom | wheel | pinch | |
| Motion blur | | | `B`, and `[` `]` for its length |
| Choose a shape or a model | | | `←` `→` |

## What changed since 2006

The programs were written for Windows against **glenv**, my own small DLL that opened a window with a column of
buttons and edit boxes next to the scene, and against **OpenGL 1.1**: `glBegin`/`glEnd`, the matrix stacks, the
lighting and fog of the fixed pipeline, polygon modes and the accumulation buffer. Neither exists in OpenGL ES 3 or
WebGL 2. For a while this directory held a recreation of glenv and an emulation of OpenGL 1.1 that let the old
sources compile nearly unchanged; it is in the history of the repository. Now the programs are written again:

- Buttons, edit boxes and three mouse buttons became the controls of [demo_kit](../demo_kit), which work with keys,
  the mouse and touch.
- Vertices go to the GPU once (or when a parameter changes) instead of one `glVertex` call at a time, every frame.
  Snowflakes, planets and cubes are drawn as instances of one shape, in one draw call for all of them.
- One shader lights per vertex with the numbers the programs gave to `glLight` and `glMaterial`, flat or smooth
  shaded, with linear fog, so the pictures match. The solids keep their triangles and the order of their vertices,
  which decides which normal a flat shaded triangle takes.
- Motion blur was `glAccum`; now each frame is blended into a half float texture that keeps the history.
- Animation follows the clock. The programs moved one step per tick of a 33 ms timer; the speeds are the same, at any
  frame rate. The snow still moves in those steps and is drawn smoothly in between.
- The Koch snowflake and the snow were three copies of the same files with small differences, with a hand-written
  linked list for the snowflakes. There is one copy, with `std::vector`. Snowflakes that have fallen out of view are
  removed; they used to pile up forever below the screen and slow the program down.
- The STL viewer checks the size of a file before it reads it, fits every model to the view, and in the browser
  downloads a model when it is chosen instead of all 12 MB at the start.

A few things were chosen for a better first impression and are not how the programs started in 2006: they open on a
scene instead of an empty menu, something already moves, the snow is already in the air and the planets do not start
in one row.

## Layout

- [retro_common](retro_common): `Painter` (the shader), `Shape` (vertices and instances on the GPU), `MotionBlur`,
  the solids, the Koch snowflake, the snowfall, and `Scene`, the base class with the camera and the shared controls.
- One directory per program with its `main.cpp`; the STL viewer also has its reader and its
  [models](retro_006_stl_viewer/models).

## Building

The programs are built with the rest of the repository, for the desktop with the `ninja` preset and for the browser
with `emscripten_no_pthreads`.
