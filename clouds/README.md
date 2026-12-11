# Clouds

A cloud I made as a student, sometime between 2006 and 2009, as a curiosity: a quite amateur approach that I thought up
myself, without looking at the papers that already described how it is done, just to see how far my own idea would go. A
proof of concept. Only [a video](https://www.youtube.com/watch?v=2GSG4ZeNZnM) is left, so this is a rebuild.

The cloud is a cloud of points, each drawn as a blurred gaussian blob. The sprites are sorted from the back to the front,
so the nearer ones are drawn over the farther ones. Every sprite has a normal of its own, the direction out of the
center of the cloud with a small random tilt for variety, and is lit by a point light that turns around the center: the
side of the cloud facing the light is bright, the far side dark. Both the cloud and the light are turned with the mouse.
In the cloudy sky the clouds and the sun stay in place and the eye flies through them instead: a drag looks around,
W A S D or the arrows fly, Q and E go down and up.

- **Points**: random in a sphere, denser in the middle, a cumulus of blobs on a flat base, where a 3D noise is high
  enough, a shell, a flattened stratus. Their number, the size and softness of the sprites and their opacity.
- **Shading**: by the normals as in the original, or, as an extra, by the path of the light: the points are counted in
  a coarse grid and each sprite is darkened by how much cloud the light passes on its way to it; or both.
- Sorting can be switched off, to see why it was needed. The cloud can billow a little. Skies (the turquoise of the
  original first) and colors of the light.
