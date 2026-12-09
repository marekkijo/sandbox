// Port of f_normalGen.cg: stores the normal as a color.
#ifdef GL_ES
precision mediump float;
#endif

in vec3 vertex_normal;

out vec4 frag_color;

void main() {
  vec3 n = normalize(vertex_normal);
  frag_color = vec4((n + 1.0) / 2.0, 1.0);
}
