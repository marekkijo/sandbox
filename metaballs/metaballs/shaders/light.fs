// Port of f_fragLight.cg of the 2009 program: Blinn-Phong lighting per fragment, multiplied by the color that comes
// from the vertices. As there, the highlight is not cut off on the side turned away from the light.
#ifdef GL_ES
precision mediump float;
#endif

in vec3 eye_position;
in vec3 eye_normal;
in vec3 vertex_color;

uniform vec3 global_ambient;
uniform vec3 light_color;
uniform vec3 light_position; // in eye space
uniform vec3 ke;
uniform vec3 ka;
uniform vec3 kd;
uniform vec3 ks;
uniform float shininess;

out vec4 frag_color;

void main() {
  vec3 n = normalize(eye_normal);

  vec3 emissive = ke;

  vec3 ambient = ka * global_ambient;

  vec3 l = normalize(light_position - eye_position);
  float diffuse_light = max(dot(n, l), 0.0);
  vec3 diffuse = kd * light_color * diffuse_light;

  vec3 v = normalize(-eye_position);
  vec3 h = normalize(l + v);
  float specular_light = pow(max(dot(n, h), 0.0), shininess);
  vec3 specular = ks * light_color * specular_light;

  frag_color = vec4((emissive + ambient + diffuse + specular) * vertex_color, 1.0);
}
