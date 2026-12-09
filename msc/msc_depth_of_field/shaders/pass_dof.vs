// Port of v_passDoF.cg: a full screen quad.
layout(location = 0) in vec2 position;
layout(location = 1) in vec2 tex_coord;

out vec2 vertex_tex_coord;

void main() {
  gl_Position = vec4(position, 0.0, 1.0);
  vertex_tex_coord = tex_coord;
}
