// Port of v_normalGen.cg: the flat grid (x, y in -1..1) is drawn straight into clip space.
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;

out vec3 vertex_normal;

void main() {
  gl_Position = vec4(position, 1.0);
  vertex_normal = normal;
}
