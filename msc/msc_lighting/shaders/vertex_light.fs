// Port of f_vertLight.cg
#ifdef GL_ES
precision mediump float;
#endif

in vec4 vertex_color;

out vec4 frag_color;

void main() { frag_color = vertex_color; }
