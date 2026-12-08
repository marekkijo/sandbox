layout(location = 0) in vec3 position;

uniform mat4 model_view_proj;

out vec3 tex_coord;

void main() {
  tex_coord = position;
  gl_Position = model_view_proj * vec4(position, 1.0);
}
