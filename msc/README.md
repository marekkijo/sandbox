# MSc thesis: GPU programming for advanced visual effects

Demos from my master's thesis *Programming the Graphics Processing Unit to obtain advanced visual effects*
(University of Lodz, 2009). The originals were written in C++ with OpenGL, GLUT and nVidia Cg. Here they are
ported to the sandbox stack: SDL3, OpenGL 4.1 / OpenGL ES 3.0 and GLSL, so they also run in the browser through
WebAssembly. The shaders stay as close to the original Cg code as GLSL allows; each one names the file it comes
from.

| Target | Effect | Keys |
| --- | --- | --- |
| `msc_reflection` | Reflection mapping: a mirror torus inside a cube map | |
| `msc_refraction` | Refraction mapping: a glass torus | `L` / `P`: index of refraction ratio |
| `msc_fresnel` | Fresnel effect: reflection and refraction mixed by the view angle | `L` / `P`: eta, `N` / `M`: Fresnel factor |
| `msc_dispersion` | Fresnel effect with chromatic dispersion (one eta per color channel) | `J` / `I`, `K` / `O`, `L` / `P`: eta for R, G, B; `N` / `M`: Fresnel factor |
| `msc_lighting` | Blinn-Phong lighting of a coarse sphere, per vertex or per fragment | `V`: per vertex / per fragment, `W`: wireframe, `N` / `M`: shininess |
| `msc_vertex_animation` | 10,000 points morphing between a random cloud and three text images, animated in the vertex shader | `N` / `M`: point size |

In every demo the left mouse button rotates the scene and the right mouse button or the wheel zooms. The scene
turns slowly by itself until you touch the mouse. Hold a key to change a parameter; its value is printed when you
release it. Keys that switch something on or off act on a single press.

In `msc_lighting` the right mouse button moves the light around the sphere, and the middle button changes its
distance (horizontal drag) and zooms (vertical drag), as in the original programs `lightingVertex` and
`lightingFragment`, which are one demo here.

## Layout

- `msc_common`: shared code (window and camera controls, meshes replacing `glutSolidSphere` and `glutSolidTorus`,
  cube map and image loading, sky box).
- `msc_<demo>`: one executable per demo, with its shaders in `shaders/`.
- `data`: cube maps and textures shared by all demos.

## Credits

The cube maps in `data/cubemaps` are by Emil Persson (Humus), <http://www.humus.name>, used under the terms in
[`data/cubemaps/HUMUS_README.txt`](data/cubemaps/HUMUS_README.txt).
