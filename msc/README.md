# MSc thesis: GPU programming for advanced visual effects

Demos from my master's thesis *Programming the Graphics Processing Unit to obtain advanced visual effects*
(University of Lodz, 2009). The originals were written in C++ with OpenGL, GLUT and nVidia Cg. Here they are
ported to the sandbox stack: SDL3, OpenGL 4.1 / OpenGL ES 3.0 and GLSL, so they also run in the browser through
WebAssembly. The shaders stay as close to the original Cg code as GLSL allows; each one names the file it comes
from.

| Target | Effect | Keys |
| --- | --- | --- |
| `msc_reflection` | Reflection mapping: a mirror torus inside a cube map | |
| `msc_refraction` | Refraction mapping: a glass torus | `L` `P`: index of refraction ratio |
| `msc_fresnel` | Fresnel effect: reflection and refraction mixed by the view angle | `L` `P`: index of refraction ratio, `N` `M`: Fresnel factor |
| `msc_dispersion` | Fresnel effect with chromatic dispersion (a refraction ratio per color channel) | `J` `I`, `K` `O`, `L` `P`: ratio for red, green and blue, `N` `M`: Fresnel factor |
| `msc_lighting` | Blinn-Phong lighting of a coarse sphere, per vertex or per fragment | `V`: per fragment lighting, `W`: wireframe, `N` `M`: shininess, `K` `L`: light distance |
| `msc_dynamic_texture` | A wire cube rendered into a 64 x 64 texture that covers another cube, every frame | `F`: smooth texture filtering |
| `msc_depth_of_field` | Depth of field: a separable blur whose width follows the distance from the focal plane, in a cube of cubes, an avenue of spheres, a colonnade or a spiral of rings, inside a cube map that the objects reflect (or in white, as in the original) | `V`: scene, `E`: environment map, `B`: background, `R` `T`: reflections, `W` `A` `S` `D`: move, `Q` `Z`: up and down, `L` `P`: focal distance, `K` `O`: focal range, `J` `I`: blur power, `H` `U`: blur passes, `-` `=`: number of cubes |
| `msc_bump_mapping` | A brick wall as a displaced 512 x 512 grid, or as a flat quad with a normal map generated from that grid | `G`: geometry or normal map, `W`: wireframe, `N` `M`: shininess, `K` `L`: light distance |
| `msc_vertex_animation` | 10,000 points morphing between a random cloud and three text images, animated in the vertex shader | `N` `M`: point size |

In the four environment mapping demos (`msc_reflection`, `msc_refraction`, `msc_fresnel`, `msc_dispersion`) `V`
changes the model (a torus, a sphere, three colored glass balls, the four balls of the original Fresnel demos, a torus
knot or a rounded cube) and `B` the background: the lake and the church of the original demos, five newer panoramas
from Poly Haven (a meadow, a beach, a snowy field, Shanghai at night, Leadenhall Market) or one of three generated ones (a
sunset, a studio lit by soft boxes, a checkerboard room).

The demos are built on [`demo_kit`](../demo_kit): each lists its controls in a panel (`Tab` hides it), with the keys
above, and on its page of the web gallery. Dragging rotates the scene, and the wheel or a pinch zooms. The scene turns
slowly by itself until it is dragged; the "Auto-rotate" switch (`R`) turns that on again. In `msc_dynamic_texture` the
cube inside the texture has its own switch (`T`), turned off by dragging that cube.

A few demos have a second thing to drag, with the right mouse button or with two fingers:

- `msc_lighting` and `msc_bump_mapping`: the light, around the object.
- `msc_dynamic_texture`: the wire cube inside the texture.
- `msc_depth_of_field`: the small cubes. Here a plain drag looks around and the wheel moves forward and back.

A few original programs are merged: `lightingVertex` and `lightingFragment` are `msc_lighting`;
`bumpMappingGeometry`, `normalMapGenerator` and `bumpMappingNormal` are `msc_bump_mapping`, which generates its
normal map from the grid when it starts, as `normalMapGenerator` did.

## Layout

- `msc_common`: shared code (the scene with its orbiting camera, meshes replacing `glutSolidSphere` and
  `glutSolidTorus`, cube map loading and generation, the backgrounds, sky box, render targets, the movable light).
- `msc_<demo>`: one executable per demo, with its shaders in `shaders/`.
- `data`: cube maps and textures. A demo is packaged with only the directories it names in its `CMakeLists.txt`.

## Credits

The lake and church cube maps in `data/cubemaps` are by Emil Persson (Humus), <http://www.humus.name>, used under the
terms in [`data/cubemaps/HUMUS_README.txt`](data/cubemaps/HUMUS_README.txt).

The other photographed cube maps are made from [Poly Haven](https://polyhaven.com) panoramas (CC0), listed with their
authors in [`data/cubemaps/POLYHAVEN.md`](data/cubemaps/POLYHAVEN.md).
