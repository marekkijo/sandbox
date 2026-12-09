// Port of f_fresnelDispersion.cg: a separate index of refraction per color channel.
#ifdef GL_ES
precision mediump float;
#endif

in vec3 eye_position;
in vec3 eye_normal;

uniform mat4 model_view_i;
uniform samplerCube cube_decal;
uniform vec4 color;
uniform vec3 eta;
uniform float fresnel;

out vec4 frag_color;

void main() {
  vec3 p = normalize(eye_position);
  vec3 n = normalize(eye_normal);
  mat3 to_environment = mat3(model_view_i);

  vec4 reflect_color = texture(cube_decal, to_environment * reflect(p, n));
  vec4 refract_color = vec4(texture(cube_decal, to_environment * refract(p, n, eta.r)).r,
                            texture(cube_decal, to_environment * refract(p, n, eta.g)).g,
                            texture(cube_decal, to_environment * refract(p, n, eta.b)).b,
                            1.0) * color;

  float fresnel_factor = clamp(abs(dot(p, n) * fresnel), 0.0, 1.0);
  frag_color = mix(reflect_color, refract_color, fresnel_factor);
}
