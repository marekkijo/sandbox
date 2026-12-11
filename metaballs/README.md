# Metaballs

Balls that merge into one smooth surface when they come close: a reconstruction of a demo I wrote in 2008 and 2009 in
C++ with OpenGL, GLUT and nVidia Cg, first shown in April 2008 at the Festival of Science, Technology and Art in Lodz.

The source of that program is lost. Two things are left of it:

- a build of an early version with its four Cg shaders: per fragment lighting, and a color per vertex;
- a [video](https://www.youtube.com/watch?v=g-nHMmEKCKo) of the later version: the balls as glass, with reflection,
  refraction and chromatic dispersion, inside the cube map of a church.

Everything else is written again, so this is how the demo worked, not its code:

- [field](metaballs_common/field.hpp): every ball adds radius² / distance² to a field; the surface is where the field
  reaches a threshold, 1 at the start. A lower threshold makes the balls bigger and merge from further away, a higher one
  makes them smaller and keeps them apart.
- [marching cubes](metaballs_common/marching_cubes.hpp) finds that surface every frame on a grid. The 256 ways a cube
  can be cut are worked out when the program starts, by following the surface around the faces of the cube, instead
  of the usual typed-in table. Vertices are shared between triangles and take their normals from the slope of the
  field, which is what makes the surface smooth.
- Glass is the dispersion shader of the [thesis demos](../msc) of 2009, with their church cube map and
  a brightness factor, as the church is dark. The early look is `v_fragLight.cg` and `f_fragLight.cg` ported to
  GLSL, with a color for each ball. Both are in [shaders](metaballs/shaders).

| Control | Keys |
| --- | --- |
| Material: glass or painted | `V` |
| Number of balls | `-` `=` |
| Threshold of the surface | `O` `P` |
| Detail of the grid | `[` `]` |
| Balls move, speed | `Space`, `,` `.` |
| Refraction ratio, dispersion, Fresnel factor, brightness (glass) | `K` `L`, `N` `M`, `J` `I`, `H` `U` |
| Background (glass): the church, a lake, a meadow, a beach, a snowy field, Shanghai at night, Leadenhall Market, a sunset, a studio or a checkerboard room | `B` |
| Shininess (painted) | `N` `M` |
| Wireframe | `W` |

Drag rotates the view, the wheel or a pinch zooms.
