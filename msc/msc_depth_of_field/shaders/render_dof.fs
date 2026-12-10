// Port of f_renderDoF.cg: Blinn-Phong lighting; alpha stores how far the fragment is from the focal plane.
#ifdef GL_ES
precision mediump float;
#endif

in vec3 eye_position;
in vec3 eye_normal;
in vec3 cube_color;

uniform vec3 global_ambient;
uniform vec3 light_color;
uniform vec3 light_position;
uniform vec3 ke;
uniform vec3 ka;
uniform vec3 kd;
uniform vec3 ks;
uniform float shininess;
uniform float dist;
uniform float dist_out;
uniform samplerCube cube_decal; // the surroundings, reflected by every object
uniform mat3 eye_to_world;
uniform float reflectivity; // 0 without a cube map

out vec4 frag_color;

vec3 compute_light(vec3 p,
                   vec3 n,
                   vec3 lp,
                   vec3 global_ambient,
                   vec3 light_color,
                   vec3 ke,
                   vec3 ka,
                   vec3 kd,
                   vec3 ks,
                   float shininess) {
  vec3 emissive = ke;

  vec3 ambient = ka * global_ambient;

  vec3 l = normalize(lp - p);
  vec3 diffuse = kd * light_color * max(dot(n, l), 0.0);

  vec3 v = vec3(0.0, 0.0, 1.0);
  vec3 h = normalize(l + v);
  float facing = (dot(n, l) > 0.0) ? 1.0 : 0.0;
  vec3 specular = ks * light_color * facing * pow(max(dot(n, h), 0.0), shininess);

  return emissive + ambient + diffuse + specular;
}

void main() {
  frag_color.rgb = compute_light(eye_position,
                                 normalize(eye_normal),
                                 light_position,
                                 global_ambient,
                                 light_color,
                                 ke * cube_color,
                                 ka * cube_color,
                                 kd * cube_color,
                                 ks * cube_color,
                                 shininess);
  if (reflectivity > 0.0) {
    vec3 reflected = eye_to_world * reflect(normalize(eye_position), normalize(eye_normal));
    frag_color.rgb = mix(frag_color.rgb, texture(cube_decal, reflected).rgb, reflectivity);
  }
  float pd = clamp(abs(dist + eye_position.z) / dist_out, 0.0, 1.0);
  frag_color.a = mix(0.0, 1.0, pd);
}
