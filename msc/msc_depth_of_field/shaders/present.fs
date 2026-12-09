// Copies the result to the screen.
#ifdef GL_ES
precision mediump float;
#endif

in vec2 vertex_tex_coord;

uniform sampler2D scr_tex;

out vec4 frag_color;

void main() { frag_color = vec4(texture(scr_tex, vertex_tex_coord).rgb, 1.0); }
