#ifdef GL_ES
precision highp float;
#endif

// Metallic-roughness shading, as glTF describes it: one key light, one fill light and a sky that is lighter above
// than below, instead of an environment map.
in vec3 frag_position;
in vec3 frag_normal;
in vec2 frag_uv;
in vec4 frag_tangent;

uniform vec4 base_color;
uniform float roughness;
uniform float metallic;
uniform int use_color_map;
uniform int use_normal_map;
uniform int use_orm_map;
uniform sampler2D color_map;
uniform sampler2D normal_map;
uniform sampler2D orm_map; // occlusion, roughness, metallic
uniform vec3 eye;

out vec4 out_color;

const float PI = 3.14159265;
const vec3 key_direction = vec3(0.45, 0.8, 0.35);
const vec3 key_color = vec3(2.6, 2.45, 2.25);
const vec3 fill_direction = vec3(-0.6, 0.45, -0.65);
const vec3 fill_color = vec3(0.45, 0.5, 0.65);
const vec3 sky = vec3(0.55, 0.6, 0.72);
const vec3 ground = vec3(0.12, 0.1, 0.09);

vec3 to_linear(vec3 c) { return pow(c, vec3(2.2)); }

float distribution(float n_dot_h, float a) {
  float a2 = a * a;
  float d = n_dot_h * n_dot_h * (a2 - 1.0) + 1.0;
  return a2 / (PI * d * d);
}

float visibility(float n_dot_v, float n_dot_l, float a) {
  float k = a / 2.0;
  return 1.0 / ((n_dot_v * (1.0 - k) + k) * (n_dot_l * (1.0 - k) + k) * 4.0);
}

vec3 light(vec3 n, vec3 v, vec3 l, vec3 color, vec3 diffuse_color, vec3 f0, float a) {
  float n_dot_l = max(dot(n, l), 0.0);
  if (n_dot_l <= 0.0) {
    return vec3(0.0);
  }
  vec3 h = normalize(v + l);
  float n_dot_v = max(dot(n, v), 0.001);
  float n_dot_h = max(dot(n, h), 0.0);
  vec3 f = f0 + (1.0 - f0) * pow(1.0 - max(dot(v, h), 0.0), 5.0);
  vec3 specular = f * distribution(n_dot_h, a) * visibility(n_dot_v, n_dot_l, a);
  return (diffuse_color * (1.0 - f) / PI + specular) * color * n_dot_l;
}

void main() {
  vec4 albedo = base_color;
  if (use_color_map != 0) {
    vec4 texel = texture(color_map, frag_uv);
    albedo *= vec4(to_linear(texel.rgb), texel.a);
  }
  float occlusion = 1.0;
  float rough = roughness;
  float metal = metallic;
  if (use_orm_map != 0) {
    vec3 orm = texture(orm_map, frag_uv).rgb;
    occlusion = orm.r;
    rough *= orm.g;
    metal *= orm.b;
  }
  rough = clamp(rough, 0.04, 1.0);

  vec3 n = normalize(frag_normal);
  if (use_normal_map != 0 && dot(frag_tangent.xyz, frag_tangent.xyz) > 0.0) {
    vec3 t = normalize(frag_tangent.xyz - n * dot(n, frag_tangent.xyz));
    vec3 b = cross(n, t) * frag_tangent.w;
    vec3 m = texture(normal_map, frag_uv).xyz * 2.0 - 1.0;
    n = normalize(mat3(t, b, n) * m);
  }
  vec3 v = normalize(eye - frag_position);
  if (dot(n, v) < 0.0) {
    n = normalize(n + v * (0.01 - dot(n, v)));
  }

  float a = rough * rough;
  vec3 diffuse_color = albedo.rgb * (1.0 - metal);
  vec3 f0 = mix(vec3(0.04), albedo.rgb, metal);
  vec3 color = light(n, v, normalize(key_direction), key_color, diffuse_color, f0, a) +
               light(n, v, normalize(fill_direction), fill_color, diffuse_color, f0, a);

  // The sky: diffuse from the normal, a blurred reflection from the reflected direction.
  vec3 r = reflect(-v, n);
  vec3 ambient_diffuse = mix(ground, sky, n.y * 0.5 + 0.5);
  vec3 ambient_specular = mix(ground, sky * 1.4, smoothstep(-0.3, 0.6, r.y));
  float n_dot_v = max(dot(n, v), 0.0);
  vec3 fresnel = f0 + (max(vec3(1.0 - rough), f0) - f0) * pow(1.0 - n_dot_v, 5.0);
  color += (diffuse_color * ambient_diffuse + ambient_specular * fresnel * (1.0 - rough * 0.7)) * occlusion;

  // Tone mapping (an approximation of ACES) and the display gamma.
  color = clamp((color * (2.51 * color + 0.03)) / (color * (2.43 * color + 0.59) + 0.14), 0.0, 1.0);
  out_color = vec4(pow(color, vec3(1.0 / 2.2)), albedo.a);
}
