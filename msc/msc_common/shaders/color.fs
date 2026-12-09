// Port of f_passColor.cg
#ifdef GL_ES
precision mediump float;
#endif

uniform vec4 color;

out vec4 frag_color;

void main() { frag_color = color; }
