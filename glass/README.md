# Glass

Light through glass as it really goes: refracted on the way in, reflected and refracted again inside, refracted on the
way out, as many times as it takes, with an index of refraction for every wavelength, so white light splits into
colors. Inside, the glass can also be turbid, so light scatters in it, or graded, with an index that grows towards the
middle, so light bends on its way through.

It is a new take, in 2026, on two demos of 2009: [chromatic dispersion](../msc) and [metaballs](../metaballs). Those
refracted the light once, at the first surface, with one index for each of red, green and blue, and looked the bent
direction up in the background. That mode is still here, to compare.

Everything is traced per pixel in one fragment shader, [trace.fs](glass/shaders/trace.fs), compiled in three variants:

- **Path tracing** (spectral). Every path carries a wavelength between 380 and 730 nm. At every surface it is reflected
  or refracted with the probability the Fresnel equations give for that angle, totally reflected where Snell's law
  has no answer, and refracted with the index of its own wavelength. The colors are put together with the CIE 1931
  color matching functions, so a mix of all wavelengths is white and each one has its own hue. A path starts with four
  wavelengths spread over the range and keeps only the first at its first refraction (hero wavelength sampling), so
  the floor and reflections are free of color noise. Frames add up while nothing changes; the picture is noisy for
  a moment after every change.
- **Ray tree** (fast). No randomness: for a few wavelengths spread over the range, every surface splits the ray into a
  reflected and a refracted part, the stronger part is followed and the weaker one waits on a stack, until a budget
  of rays is spent. A turbid medium is only an approximation here: light is dimmed by the distance it travels and some
  of the surroundings are added in its place.
- **As in 2009.** The first refraction only: the approximation of the old demos.

The index of a material comes from two numbers found in any glass catalogue: the index at the yellow helium line
(587.6 nm) and the Abbe number, which says how little the index changes across the spectrum. They give the two
coefficients of Cauchy's formula n(λ) = a + b / λ² ([optics](glass_common/optics.hpp)). The materials are water,
crown and flint glass, diamond and an exaggerated one, or any other.

The media inside:

- **Turbid**: light travels a random distance, on average one over the turbidity, before it is scattered in a new
  direction (Henyey-Greenstein; "scattering forward" makes it keep its direction more).
- **Graded index**: the index grows from the surface to a depth under it (signed distance shapes) or towards the
  middle (meshes). The ray follows d(n·dir)/ds = ∇n in small steps, so it curves towards the higher index, as in a
  mirage or a graded index lens.
- **Tint**: absorption by the distance travelled (Beer-Lambert).

The shapes are signed distance functions (metaballs, a sphere, a prism, a round brilliant cut diamond, a rounded cube,
a lens) or meshes: four models of the [STL viewer](../retro2006) of 2006. A mesh is traced through a bounding volume
hierarchy built when it is picked and kept in float textures ([mesh](glass_common/mesh.hpp)), with normals smoothed
across edges that are not creases.

The backgrounds are the photographed cube maps of the [thesis demos](../msc) (on a web page fetched when picked) and three
drawn by the shader itself, brighter than a photograph: a studio with soft boxes, a sunset and a checkerboard room.

The floor and the lamp make caustics: light focused by the glass onto the floor, split into colors. The lamp is
sampled directly from the floor; through the glass its light only arrives along paths that pass the glass, which is
what makes the caustics.

| Control | Keys |
| --- | --- |
| Renderer | `R` |
| Shape | `←` `→` |
| Balls move, blend (metaballs) | `Space`, `D` `E` |
| Material | `M` |
| Index of refraction, Abbe number (custom material) | `,` `.`, `;` `'` |
| Medium | `N` |
| Turbidity, scattering forward | `J` `K`, `U` `I` |
| Index growth inside, growth depth | `G` `H`, `Z` `X` |
| Tint, tint strength | `T`, `O` `P` |
| Bounces | `[` `]` |
| Wavelengths (ray tree) | `-` `=` |
| Samples per frame | `9` `0` |
| Resolution | `C` |
| Background, brightness | `B`, `Q` `W` |
| Floor and lamp, lamp size, lamp brightness | `F`, `7` `8`, `↓` `↑` |
| Exposure | `A` `S` |

Drag rotates the view, a drag with the right button (or two fingers) moves the lamp, the wheel or a pinch zooms.
