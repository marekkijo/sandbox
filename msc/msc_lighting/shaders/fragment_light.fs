// Port of f_fragLight.cg: Blinn-Phong lighting computed per fragment.
#ifdef GL_ES
precision mediump float;
#endif

in vec3 eye_position;
in vec3 eye_normal;

uniform vec3 light_position; // in eye space
uniform vec3 global_ambient;
uniform vec3 light_color;
uniform vec3 ke;
uniform vec3 ka;
uniform vec3 kd;
uniform vec3 ks;
uniform float shininess;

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
  vec3 n = normalize(eye_normal);
  frag_color =
      vec4(compute_light(eye_position, n, light_position, global_ambient, light_color, ke, ka, kd, ks, shininess), 1.0);
}
