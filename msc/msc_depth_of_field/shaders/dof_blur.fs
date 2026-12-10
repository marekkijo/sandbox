// Port of f_horizDoFBlur.cg and f_vertiDoFBlur.cg (direction (1, 0) or (0, 1)): a blur whose width grows with the
// distance from the focal plane stored in alpha. Sharp samples (low alpha) are weighted down, so they do not bleed.
// The original took 5 samples on each side, made for a window of 800 pixels; on a big screen the samples lie far
// apart and the blur shows stripes, so here there are 12.
#ifdef GL_ES
precision mediump float;
#endif

in vec2 vertex_tex_coord;

uniform float power;
uniform vec3 direction; // only xy is used
uniform sampler2D scr_tex;

out vec4 frag_color;

void main() {
  const int steps_count = 12;

  vec4 color = texture(scr_tex, vertex_tex_coord);
  float div = 1.0;
  float jump_width = color.a * power;
  for (int i = 1; i <= steps_count; ++i) {
    vec2 jump = direction.xy * jump_width * (float(i) / float(steps_count));
    vec4 color1 = texture(scr_tex, vertex_tex_coord + jump);
    vec4 color2 = texture(scr_tex, vertex_tex_coord - jump);
    color.rgb += color1.rgb * color1.a + color2.rgb * color2.a;
    div += color1.a + color2.a;
  }
  color.rgb /= div;
  frag_color = color;
}
