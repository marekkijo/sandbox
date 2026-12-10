// Port of f_reflect.cg
#ifdef GL_ES
precision mediump float;
#endif

in vec3 eye_position;
in vec3 eye_normal;

uniform mat4 model_view_i;
uniform samplerCube cube_decal;
uniform vec4 color; // tints the mirror, white in the original

out vec4 frag_color;

void main() {
  vec3 n = normalize(eye_normal);
  vec3 reflect_coord = mat3(model_view_i) * reflect(eye_position, n);
  frag_color = texture(cube_decal, reflect_coord) * color;
}
