# Sandbox

My playground for graphics programming in C++: a few libraries, and the programs built on them. Some of the programs
are new. Most are things I wrote between 2006 and 2010, when I was learning, brought back to life: they build for
Windows, macOS and Linux and for the browser, and they share one way of being controlled, with the mouse, the
keyboard or fingers.

**They all run in the browser at <https://marekkijo.github.io/demos/>.**

## Programs

| Directory | From | What it is |
| --- | --- | --- |
| [`hl_maps`](hl_maps) | 2002 to 2003 | Half-Life levels I built in QuArK as a teenager, read from their .map files and shown in 3D with their doors, buttons, triggers and characters, and what fires what |
| [`retro2006`](retro2006) | 2006 | Eight small OpenGL programs from my first year with graphics: shapes from points, snow, a solar system, lighting, Koch snowflakes, an STL viewer, motion blur. Rewritten from OpenGL 1.1 to shaders |
| [`glow`](glow) | 2007 | Glow, a screensaver of glowing points (blurred sprites added together), with far more to change than it had: ways of moving, shapes morphed with tweener, sprites, blending, colors, trails and bloom. Rebuilt from its settings window and a video, as the source is lost |
| [`msc`](msc) | 2009 | The demos of my master's thesis on programming the GPU: reflection, refraction, the Fresnel effect, chromatic dispersion, lighting, render to texture, depth of field, bump mapping, vertex animation. Ported from GLUT and nVidia Cg |
| [`metaballs`](metaballs) | 2008 to 2009 | Balls that merge into one surface, by marching cubes, as glass or painted. Rebuilt from a video and a few shaders, as the source is lost |
| [`real_chess`](real_chess) | 2010 | Chess against the computer, with my own chess engine and animation library. Ported from Qt 4 |
| [`tweener`](tweener) | 2010 | That animation library on its own: 31 easing functions for int, float and double values, with a demo that plots them live and moves a point with any of them |
| [`tictactoe3d`](tictactoe3d) | c. 2006 to 2009 | Noughts and crosses in a cube of 3, 4 or 5 cells a side, against the computer or a friend. The cube is turned with the mouse; moves are chosen in its slices laid out flat. Rebuilt from a video |
| [`tsp`](tsp) | c. 2006 to 2009 | The travelling salesman problem solved by a ring of neurons, a self-organizing map of Kohonen, compared with 2-opt, on a plane or a sphere. Rebuilt from a video |
| [`clouds`](clouds) | c. 2006 to 2009 | A cloud of blurred sprites, sorted and lit by a light that turns around it: an amateur experiment of mine, rebuilt from a video |
| [`wolf`](wolf) | 2023 to 2026 | A raycaster in the style of the shooters of the early 1990s, and a program that turns their flat sprites into voxel models |
| [`ai`](ai) | 2024 to 2026 | A Pong paddle that teaches itself to play, by Q-learning or by neuroevolution, with the learning explained step by step |
| [`glass`](glass) | 2026 | Light through glass, refracted as many times as it really is, with a different index for every wavelength; turbid and graded glass; caustics. A new take on the dispersion and metaballs demos of 2009 |
| [`streaming`](streaming) | 2024 to 2026 | Streams a rendered scene as video over WebRTC from one program to another (desktop only) |

## Libraries

| Directory | What it is |
| --- | --- |
| [`gp`](gp) | The base: a window and its events on SDL 3, thin wrappers of OpenGL objects, FFmpeg, JSON and maths helpers |
| [`demo_kit`](demo_kit) | What makes a program a demo: controls that are declared once and work from the keyboard, from a panel in the window and from a web page; mouse and touch gestures; a camera to orbit with and input to walk with |
| [`loaders`](loaders) | Loading of models with Assimp and cgltf |

## Controls

Every demo lists what can be changed in a panel in its window, each thing with its keys. `Tab` hides the panel. On the
web page the same list is part of the page, with a picture of the keyboard.

| | Mouse | Touch |
| --- | --- | --- |
| Rotate, or look around | drag | one finger |
| The second thing a demo lets you move (a light, the scene itself) | drag with the right button | two fingers |
| Zoom | wheel | pinch |
| Walk (raycaster) | `W` `A` `S` `D` or the arrows | a stick under the left thumb; the right thumb turns |

A switch has one key. A number has two, one to lower it and one to raise it; hold them. A choice has a key for the
next option, or two keys for the previous and the next one.

## Building

With the tools below set up, configure and build with one of the presets in `CMakePresets.json`:

```bash
cmake --preset ninja
cmake --build build/ninja --config Release --target metaballs
build/ninja/metaballs/metaballs/Release/metaballs
```

`ninja` builds for the desktop (`vs2022` and `xcode` make projects for the IDEs). `emscripten_no_pthreads` builds for
the browser, which is what the web page uses:

```bash
cmake --preset emscripten_no_pthreads -B build/emscripten_release -DCMAKE_BUILD_TYPE=Release
cmake --build build/emscripten_release --target metaballs
```

Tests are run with `ctest` from the build directory (`ctest --test-dir build/ninja -C Release`).

## Setting up

### Prepare vcpkg

Clone the `vcpkg`:

```bash
git clone https://github.com/microsoft/vcpkg.git
```

Go into the cloned `vcpkg` directory and bootstrap it.

For Windows:

```bash
.\bootstrap-vcpkg.bat -disableMetrics
```

For MacOS and Linux:

```bash
./bootstrap-vcpkg.sh -disableMetrics
```

Add the `vcpkg` directory to your `PATH` environment variable, and create a `VCPKG_ROOT` environment variable pointing to the `vcpkg` directory.

```bash
export VCPKG_ROOT="/path/to/your/vcpkg"
export PATH="$PATH:$VCPKG_ROOT"
```

Make sure to make these changes permanent by adding them to your shell profile, e.g., for `.zprofile`:

```bash
echo 'export VCPKG_ROOT="/path/to/your/vcpkg"' >> ~/.zprofile
echo 'export PATH="$PATH:$VCPKG_ROOT"' >> ~/.zprofile
```

The `vcpkg` clone must not be older than the `baseline` in `vcpkg-configuration.json`. After the baseline is bumped, update and re-bootstrap it:

```bash
git -C "$VCPKG_ROOT" pull
"$VCPKG_ROOT/bootstrap-vcpkg.sh" -disableMetrics
```

Some dependencies are built with Meson, which requires Python 3.10 or newer as the first `python3` on `PATH` (the macOS system `/usr/bin/python3` is 3.9). On macOS install it with `brew install python` and make sure `/opt/homebrew/bin` comes before `/usr/bin` in `PATH`.

### Prepare Emscripten

Clone the `emsdk`:

```bash
git clone https://github.com/emscripten-core/emsdk.git
```

Go into the cloned `emsdk` directory and install and activate the latest Emscripten SDK:

```bash
./emsdk install latest
./emsdk activate latest
source ./emsdk_env.sh
```

Make sure to add the Emscripten environment setup script to your shell profile, e.g., for `.zprofile`:

```bash
echo 'source "/path/to/your/emsdk/emsdk_env.sh"' >> ~/.zprofile
```

> :bulb: **Note:** If you encounter error like `zsh: ./emsdk: bad interpreter: /bin/sh^M: no such file or directory` install `dos2unix` and convert the line endings of the Emscripten scripts:

```bash
dos2unix emsdk/emsdk
dos2unix emsdk/*.sh
```

### Install Pre-commit Hooks

For Windows (python):

```bash
pip install pre-commit
```

For MacOS:

```bash
brew install pre-commit
```

For Linux:

```bash
sudo apt-get install pre-commit
```

Then, run the following command to install the pre-commit hooks:

```bash
pre-commit install
```

### Enable Clang-Tidy

Install LLVM and Clang-Tidy. Follow the instructions below to install them:

For MacOS:

```bash
brew install llvm
```

For Linux:

```bash
sudo apt-get install llvm
```

For Windows download the LLVM installer from [LLVM's official website](https://releases.llvm.org/download.html).

Make sure to add the LLVM and Clang-Tidy binaries to your `PATH` environment variable.

```bash
export LLVM_ROOT="/opt/homebrew/opt/llvm"
export PATH="$PATH:$LLVM_ROOT/bin"
```

Make sure to make these changes permanent by adding them to your shell profile, e.g., for `.zprofile`:

```bash
echo 'export LLVM_ROOT="/opt/homebrew/opt/llvm"' >> ~/.zprofile
echo 'export PATH="$PATH:$LLVM_ROOT/bin"' >> ~/.zprofile
```
