// A piece or the board of the 3D view.
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec2 uv;
layout(location = 3) in vec4 tangent;

uniform mat4 model;
uniform mat4 normal_model; // the inverse transpose of model
uniform mat4 view_proj;

out vec3 frag_position;
out vec3 frag_normal;
out vec2 frag_uv;
out vec4 frag_tangent;

void main() {
  vec4 world = model * vec4(position, 1.0);
  frag_position = world.xyz;
  frag_normal = mat3(normal_model) * normal;
  frag_tangent = vec4(mat3(model) * tangent.xyz, tangent.w);
  frag_uv = uv;
  gl_Position = view_proj * world;
}
