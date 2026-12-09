// Port of f_vsAnim.cg; round points replace GL_POINT_SMOOTH, which OpenGL ES does not have.
#ifdef GL_ES
precision mediump float;
#endif

in vec4 vertex_color;

out vec4 frag_color;

void main() {
  if (length(gl_PointCoord - vec2(0.5)) > 0.5) {
    discard;
  }
  frag_color = vertex_color;
}
