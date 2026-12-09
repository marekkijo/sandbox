// Port of v_textureMapping.cg
layout(location = 0) in vec3 position;
layout(location = 2) in vec2 tex_coord;

uniform mat4 model_view_proj;

out vec2 vertex_tex_coord;

void main() {
  gl_Position = model_view_proj * vec4(position, 1.0);
  vertex_tex_coord = tex_coord;
}
