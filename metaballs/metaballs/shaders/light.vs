// Port of v_fragLight.cg of the 2009 program: passes the position, the normal and the color of the vertex on to the
// fragment shader. The lighting is done in eye space here; the original did it in object space.
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec3 color;

uniform mat4 model_view_proj;
uniform mat4 model_view;
uniform mat4 model_view_it;

out vec3 eye_position;
out vec3 eye_normal;
out vec3 vertex_color;

void main() {
  gl_Position = model_view_proj * vec4(position, 1.0);
  eye_position = (model_view * vec4(position, 1.0)).xyz;
  eye_normal = mat3(model_view_it) * normal;
  vertex_color = color;
}
