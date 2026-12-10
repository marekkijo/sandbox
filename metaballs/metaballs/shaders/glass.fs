// The glass of the later version of the program: reflection and refraction mixed by the view angle, with a separate
// index of refraction per color channel. It is f_fresnelDispersion.cg of the thesis demos, which the program shared
// its effects with, plus a brightness factor: the church it stands in is dark.
#ifdef GL_ES
precision mediump float;
#endif

in vec3 eye_position;
in vec3 eye_normal;

uniform mat4 model_view_i;
uniform samplerCube cube_decal;
uniform vec3 eta;
uniform float fresnel;
uniform float brightness;

out vec4 frag_color;

void main() {
  vec3 p = normalize(eye_position);
  vec3 n = normalize(eye_normal);
  mat3 to_environment = mat3(model_view_i);

  vec3 reflect_color = texture(cube_decal, to_environment * reflect(p, n)).rgb;
  vec3 refract_color = vec3(texture(cube_decal, to_environment * refract(p, n, eta.r)).r,
                            texture(cube_decal, to_environment * refract(p, n, eta.g)).g,
                            texture(cube_decal, to_environment * refract(p, n, eta.b)).b);

  float fresnel_factor = clamp(abs(dot(p, n) * fresnel), 0.0, 1.0);
  frag_color = vec4(mix(reflect_color, refract_color, fresnel_factor) * brightness, 1.0);
}
