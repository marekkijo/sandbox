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
| `msc_dynamic_texture` | A wire cube rendered into a 64 x 64 texture that covers another cube, every frame | `F`: nearest / smooth texture filtering |
| `msc_depth_of_field` | Depth of field: a separable blur whose width follows the distance from the focal plane | `W` / `S` / `A` / `D`: move, `L` / `P`: focal distance, `K` / `O`: focal range, `J` / `I`: blur power, `U` / `H`: blur passes, `+` / `-`: cube count |
| `msc_bump_mapping` | A brick wall as a displaced 512 x 512 grid, or as a flat quad with a normal map generated from that grid | `G`: geometry / normal map, `W`: wireframe, `N` / `M`: shininess |
| `msc_vertex_animation` | 10,000 points morphing between a random cloud and three text images, animated in the vertex shader | `N` / `M`: point size |

In every demo the left mouse button rotates the scene and the right mouse button or the wheel zooms. The scene
turns slowly by itself until you touch the mouse. Hold a key to change a parameter; its value is printed when you
release it. Keys that switch something on or off act on a single press.

Some demos give the mouse buttons their own meaning, as the originals did; each demo prints its controls when it
starts.

- `msc_lighting` and `msc_bump_mapping`: the right mouse button moves the light around the object, the middle
  button changes its distance (horizontal drag) and zooms (vertical drag).
- `msc_dynamic_texture`: the right mouse button turns the wire cube inside the texture.
- `msc_depth_of_field`: the left mouse button looks around, the right one turns the small cubes and the middle one
  turns the whole block.

A few original programs are merged: `lightingVertex` and `lightingFragment` are `msc_lighting`;
`bumpMappingGeometry`, `normalMapGenerator` and `bumpMappingNormal` are `msc_bump_mapping`, which generates its
normal map from the grid when it starts, as `normalMapGenerator` did.

## Layout

- `msc_common`: shared code (window and camera controls, meshes replacing `glutSolidSphere` and `glutSolidTorus`,
  cube map and image loading, sky box, render targets, the movable light).
- `msc_<demo>`: one executable per demo, with its shaders in `shaders/`.
- `data`: cube maps and textures shared by all demos.

## Credits

The cube maps in `data/cubemaps` are by Emil Persson (Humus), <http://www.humus.name>, used under the terms in
[`data/cubemaps/HUMUS_README.txt`](data/cubemaps/HUMUS_README.txt).
