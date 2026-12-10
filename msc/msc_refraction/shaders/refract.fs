// Port of f_refract.cg
#ifdef GL_ES
precision mediump float;
#endif

in vec3 eye_position;
in vec3 eye_normal;

uniform mat4 model_view_i;
uniform samplerCube cube_decal;
uniform float eta;
uniform vec4 color; // tints the glass, white in the original

out vec4 frag_color;

void main() {
  vec3 p = normalize(eye_position);
  vec3 n = normalize(eye_normal);
  vec3 refract_coord = mat3(model_view_i) * refract(p, n, eta);
  frag_color = texture(cube_decal, refract_coord) * color;
}
