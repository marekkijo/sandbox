// Port of v_texMapping.cg (geometry bump mapping) and v_normalMapping.cg (normal mapping, which ignores the normal).
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec2 tex_coord;

uniform mat4 model_view_proj;
uniform mat4 model_view;
uniform mat4 model_view_it;

out vec2 vertex_tex_coord;
out vec3 eye_position;
out vec3 eye_normal;

void main() {
  gl_Position = model_view_proj * vec4(position, 1.0);
  vertex_tex_coord = tex_coord;
  eye_position = (model_view * vec4(position, 1.0)).xyz;
  eye_normal = mat3(model_view_it) * normal;
}
