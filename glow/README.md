# Glow

A screensaver I wrote in 2007: glowing points that move around the center of the screen, each a blurred sprite added
to what is behind it. Its settings window had two colors (the second one animated per channel), the speed, the number of
points, the smallest and largest size with three ways between them ("Min to Max", "Ping - Pong", "Set on Max"),
rotations around X, Y and Z and the spread. The installer, its screenshots and
[a video](https://www.youtube.com/watch?v=AmnGyBpe4eE) are what is left; the source is lost, so this is a rebuild.

It keeps all of those settings and adds a lot more:

- **Motion**: orbits around the center, a spiral galaxy, a vortex, a Lissajous curve, a swarm that follows a few
  leaders, a fountain, fireworks, following the pointer, and shapes (sphere, cube, torus, helix, ring, the word GLOW)
  that the particles fly between. The flights are animated by [tweener](../tweener), the easing library of RealChess:
  one tween per slice of the shape, delayed one after another, with any of its 31 easings.
- **Sprite**: a gaussian (the one of 2007), a soft ring, a star with rays, a bokeh hexagon, a hard dot.
- **Blending**: additive, screen, alpha, multiply (on white) and HDR: additive without a limit, then tone mapped with
  the ACES curve and an exposure.
- **Colors**: the two colors of 2007, or a palette (fire, ice, neon, rainbow, base to second) by the life, the speed or
  the distance from the center, or a rainbow.
- **Trails**: every frame fades towards the background instead of being cleared.
- **Bloom**: the bright parts blurred at half the size and added again, to compare with the glow of the sprites alone.
- Up to 100,000 particles, one instanced square each; presets; the frame rate in the corner.

The particles move on the CPU: the formula motions place every particle by time, the others integrate velocities.
They are drawn into a half float image where the browser allows it, so the HDR mode and the faint ends of the trails
keep their values.
