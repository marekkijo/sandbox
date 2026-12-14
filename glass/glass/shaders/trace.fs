// Light through glass: as many refractions and reflections as the light takes, with the index of refraction of every
// wavelength of its own.
//
// Compiled in three variants, chosen by the program with RENDERER:
//   RENDERER_PATH    A spectral path tracer. Every path carries one wavelength, at every surface it is reflected or
//                    refracted with the probability given by the Fresnel equations, inside a turbid medium it is
//                    scattered. The frames add up to the image.
//   RENDERER_TREE    A deterministic ray tree for a few wavelengths: every surface splits the ray into a reflected
//                    and a refracted one, the weaker one is kept for later while the stronger one is followed.
//   RENDERER_CLASSIC The approximation of the 2009 demos: one refraction at the first surface, one index per color
//                    channel, and the background seen straight through.
// and MESH (0 or 1): a triangle mesh in a bounding volume hierarchy instead of a signed distance function.

#ifdef GL_ES
precision highp float;
precision highp int;
precision highp sampler2D;
precision highp samplerCube;
#endif

#define RENDERER_PATH 0
#define RENDERER_TREE 1
#define RENDERER_CLASSIC 2

#ifndef RENDERER
#define RENDERER RENDERER_PATH
#endif
#ifndef MESH
#define MESH 0
#endif
#ifndef SHAPE
#define SHAPE 0
#endif

const float PI = 3.14159265358979;
const float FLOOR_Y = -1.0;
const float FLOOR_RADIUS = 7.0;
const float BOUNDS_RADIUS = 1.75; // every shape fits in a sphere of this radius around the origin
const float EPSILON = 4e-4;
const float LAMBDA_MIN = 380.0;
const float LAMBDA_MAX = 730.0;

const int MEDIUM_CLEAR = 0;
const int MEDIUM_TURBID = 1;
const int MEDIUM_GRADED = 2;
const int MEDIUM_TURBID_GRADED = 3;

in vec2 uv;
out vec4 frag_color;

uniform vec2 resolution;
uniform int frame;
uniform int samples;
uniform float blend; // weight of this frame in the accumulated image
uniform sampler2D accumulated;

uniform vec3 camera_position;
uniform mat3 camera_basis; // right, up, backwards
uniform vec2 tan_half_fov;

uniform int environment; // 0: the cube map; 2 studio; 3 sunset; 4 checkerboard room
uniform samplerCube cube_map;
uniform float environment_brightness;

uniform int floor_on;
uniform vec3 light_position;
uniform float light_radius;
uniform vec3 light_radiance;

uniform vec4 balls[8];
uniform int ball_count;
uniform float smoothness;

uniform float cauchy_a; // n(lambda) = a + b / lambda^2, lambda in micrometres
uniform float cauchy_b;
uniform vec3 response_norm; // the average of response() over the visible range

uniform int medium;
uniform vec3 absorption;  // per unit of length, red, green and blue
uniform float scattering; // per unit of length
uniform float anisotropy; // of the Henyey-Greenstein phase function
uniform float graded_delta; // how much the index grows towards the inside
uniform float graded_depth; // how deep under the surface it grows (signed distance shapes)

uniform int max_bounces;
uniform int wavelengths; // ray tree
uniform int step_budget; // see steps_left

// How many more steps (of ray marching, of the graded medium, nodes and triangles of a mesh) one trace may take. A
// browser hangs, or loses the WebGL context, when a draw runs for long, so no pixel may take a lot longer than
// others whatever the settings: a trace out of steps ends where it is.
int steps_left = 0;

bool out_of_steps() { return steps_left <= 0; }

#if MESH
uniform sampler2D mesh_triangles; // 3 texels a triangle: the corners
uniform sampler2D mesh_normals;   // 3 texels a triangle: the normals at the corners
uniform sampler2D mesh_nodes;     // 2 texels a node: min and first, max and count
const int TEXTURE_WIDTH = 2048;
#endif

// ---------------------------------------------------------------------------------------------------------------
// Random numbers

uint rng_state;

uint pcg() {
  rng_state = rng_state * 747796405u + 2891336453u;
  uint word = ((rng_state >> ((rng_state >> 28u) + 4u)) ^ rng_state) * 277803737u;
  return (word >> 22u) ^ word;
}

float random() { return float(pcg() >> 8u) / 16777216.0; }

vec2 random2() { return vec2(random(), random()); }

// ---------------------------------------------------------------------------------------------------------------
// Light and color

// CIE 1931 color matching functions, the multi-lobe fit of Wyman, Sloan and Shirley (2013).
float lobe(float x, float mu, float s1, float s2) {
  float t = (x - mu) / (x < mu ? s1 : s2);
  return exp(-0.5 * t * t);
}

vec3 cie_xyz(float lambda) {
  float x = 1.056 * lobe(lambda, 599.8, 37.9, 31.0) + 0.362 * lobe(lambda, 442.0, 16.0, 26.7) -
            0.065 * lobe(lambda, 501.1, 20.4, 26.2);
  float y = 0.821 * lobe(lambda, 568.8, 46.9, 40.5) + 0.286 * lobe(lambda, 530.9, 16.3, 31.1);
  float z = 1.217 * lobe(lambda, 437.0, 11.8, 36.0) + 0.681 * lobe(lambda, 459.0, 26.0, 13.8);
  return vec3(x, y, z);
}

// How much one wavelength adds to the red, green and blue of the image (linear sRGB, may be negative).
vec3 response(float lambda) {
  const mat3 xyz_to_rgb = mat3(3.2406, -0.9689, 0.0557, -1.5372, 1.8758, -0.2040, -0.4986, 0.0415, 1.0570);
  return xyz_to_rgb * cie_xyz(lambda) / response_norm;
}

float index_of_refraction(float lambda) {
  float micrometres = lambda * 0.001;
  return cauchy_a + cauchy_b / (micrometres * micrometres);
}

vec3 srgb_to_linear(vec3 c) { return pow(c, vec3(2.2)); }

float checker(vec2 p) {
  vec2 c = floor(p);
  return mod(c.x + c.y, 2.0);
}

vec3 environment_color(vec3 d) {
  vec3 c;
  if (environment == 0) {
    c = srgb_to_linear(texture(cube_map, d).rgb);
  } else if (environment == 2) { // studio: a dark room with three soft boxes
    c = vec3(0.03, 0.032, 0.035) + vec3(0.04) * max(d.y, 0.0);
    // soft boxes: directions and sizes
    vec3 boxes[3] = vec3[3](normalize(vec3(-0.8, 0.9, 0.5)), normalize(vec3(0.9, 0.5, 0.3)), normalize(vec3(0.0, 0.3, -1.0)));
    vec2 sizes[3] = vec2[3](vec2(0.35, 0.18), vec2(0.12, 0.4), vec2(0.5, 0.06));
    float strength[3] = float[3](6.0, 4.0, 3.0);
    for (int i = 0; i < 3; ++i) {
      vec3 axis = boxes[i];
      float cosine = dot(d, axis);
      if (cosine > 0.0) {
        vec3 u = normalize(cross(axis, vec3(0.0, 1.0, 0.0) + vec3(0.0, 0.0, 1e-3)));
        vec3 v = cross(u, axis);
        vec2 q = vec2(dot(d, u), dot(d, v)) / cosine;
        vec2 edge = smoothstep(sizes[i], sizes[i] * 0.92, abs(q));
        c += vec3(strength[i]) * edge.x * edge.y;
      }
    }
  } else if (environment == 3) { // sunset
    float h = d.y;
    vec3 sky = mix(vec3(1.0, 0.45, 0.2), vec3(0.15, 0.25, 0.6), smoothstep(0.0, 0.5, h));
    vec3 ground = vec3(0.08, 0.06, 0.05);
    c = mix(ground, sky, smoothstep(-0.02, 0.02, h));
    vec3 sun = normalize(vec3(0.6, 0.12, -0.8));
    float s = dot(d, sun);
    c += vec3(1.0, 0.7, 0.4) * (smoothstep(0.9993, 0.9996, s) * 60.0 + pow(max(s, 0.0), 60.0) * 0.6);
  } else { // a room with checkered walls
    vec3 a = abs(d);
    float m = max(a.x, max(a.y, a.z));
    vec3 p = d / m * 6.0;
    vec3 tint;
    vec2 face;
    if (m == a.y) {
      face = p.xz;
      tint = d.y > 0.0 ? vec3(0.9) : vec3(0.6, 0.6, 0.65);
    } else if (m == a.x) {
      face = p.zy;
      tint = d.x > 0.0 ? vec3(0.9, 0.35, 0.3) : vec3(0.3, 0.45, 0.9);
    } else {
      face = p.xy;
      tint = d.z > 0.0 ? vec3(0.35, 0.8, 0.4) : vec3(0.9, 0.85, 0.4);
    }
    c = tint * (0.25 + 0.75 * checker(face));
    if (d.y > 0.0) {
      vec2 lamp = abs(p.xz);
      c += vec3(5.0) * step(lamp.x, 1.5) * step(lamp.y, 1.5) * step(5.9, p.y);
    }
  }
  return c * environment_brightness;
}

// The light that reaches a diffuse surface from the environment, roughly (no shadow but the floor's own).
vec3 ambient_light(vec3 n) {
  if (environment == 0) {
    return srgb_to_linear(textureLod(cube_map, n, 8.0).rgb) * environment_brightness;
  }
  vec3 sum = environment_color(n) * 0.4;
  sum += environment_color(normalize(n + vec3(0.6, 0.3, 0.0))) * 0.15;
  sum += environment_color(normalize(n + vec3(-0.6, 0.3, 0.0))) * 0.15;
  sum += environment_color(normalize(n + vec3(0.0, 0.3, 0.6))) * 0.15;
  sum += environment_color(normalize(n + vec3(0.0, 0.3, -0.6))) * 0.15;
  return sum;
}

vec3 floor_albedo(vec3 p) { return mix(vec3(0.75), vec3(0.35), checker(p.xz * 2.0)); }

// ---------------------------------------------------------------------------------------------------------------
// Directions

mat3 basis(vec3 n) {
  vec3 t = abs(n.y) < 0.99 ? normalize(cross(n, vec3(0.0, 1.0, 0.0))) : normalize(cross(n, vec3(1.0, 0.0, 0.0)));
  return mat3(t, cross(n, t), n);
}

vec3 cosine_direction(vec3 n) {
  vec2 r = random2();
  float phi = 2.0 * PI * r.x;
  float s = sqrt(r.y);
  return basis(n) * vec3(cos(phi) * s, sin(phi) * s, sqrt(1.0 - r.y));
}

// A new direction after scattering, Henyey-Greenstein.
vec3 scatter_direction(vec3 d, float g) {
  vec2 r = random2();
  float cosine;
  if (abs(g) < 1e-3) {
    cosine = 1.0 - 2.0 * r.x;
  } else {
    float s = (1.0 - g * g) / (1.0 - g + 2.0 * g * r.x);
    cosine = (1.0 + g * g - s * s) / (2.0 * g);
  }
  float sine = sqrt(max(0.0, 1.0 - cosine * cosine));
  float phi = 2.0 * PI * r.y;
  return basis(d) * vec3(cos(phi) * sine, sin(phi) * sine, cosine);
}

// Unpolarized reflectance of a dielectric surface. cos_i is between the ray and the normal facing it. Returns 1 for
// total internal reflection; cos_t is the cosine of the refracted ray otherwise.
float fresnel(float cos_i, float n_i, float n_t, out float cos_t) {
  float sin_t = n_i / n_t * sqrt(max(0.0, 1.0 - cos_i * cos_i));
  if (sin_t >= 1.0) {
    cos_t = 0.0;
    return 1.0;
  }
  cos_t = sqrt(1.0 - sin_t * sin_t);
  float rs = (n_i * cos_i - n_t * cos_t) / (n_i * cos_i + n_t * cos_t);
  float rp = (n_i * cos_t - n_t * cos_i) / (n_i * cos_t + n_t * cos_i);
  return 0.5 * (rs * rs + rp * rp);
}

vec3 refracted(vec3 d, vec3 n, float eta, float cos_i, float cos_t) { return eta * d + (eta * cos_i - cos_t) * n; }

// ---------------------------------------------------------------------------------------------------------------
// The shapes as signed distance functions

float smooth_min(float a, float b, float k) {
  float h = max(k - abs(a - b), 0.0) / k;
  return min(a, b) - h * h * k * 0.25;
}

float facet(vec2 rq, float tilt_degrees, vec2 through, float side) {
  float t = radians(tilt_degrees);
  vec2 n = vec2(sin(t), side * cos(t));
  return dot(n, rq - through);
}

// A round brilliant cut: 8-fold symmetric, so the angle around the axis is folded into the first sixteenth.
float diamond(vec3 p) {
  const float girdle = 0.02;
  const float table = 0.56;
  float crown_height = girdle + (1.0 - table) * tan(radians(34.5));
  float r = length(p.xz);
  float a = atan(p.z, p.x);
  a = mod(a, PI / 4.0);
  a = a > PI / 8.0 ? PI / 4.0 - a : a;
  vec2 q = vec2(cos(a), sin(a)) * r;
  float r0 = q.x;                                         // along a main facet
  float r16 = dot(q, vec2(cos(PI / 16.0), sin(PI / 16.0))); // along a girdle facet
  float r8 = dot(q, vec2(cos(PI / 8.0), sin(PI / 8.0)));    // along a star facet
  float d = r - 1.0;
  d = max(d, p.y - crown_height);
  d = max(d, facet(vec2(r0, p.y), 34.5, vec2(1.0, girdle), 1.0));
  d = max(d, facet(vec2(r16, p.y), 42.0, vec2(1.0, girdle), 1.0));
  d = max(d, facet(vec2(r8, p.y), 21.0, vec2(table, crown_height), 1.0));
  d = max(d, facet(vec2(r0, p.y), 40.75, vec2(1.0, -girdle), -1.0));
  d = max(d, facet(vec2(r16, p.y), 42.0, vec2(1.0, -girdle), -1.0));
  return d;
}

// The shape is chosen when the shader is compiled: shape_distance() is inlined many times, and a shader with all the
// shapes in every copy takes long to compile.
float shape_distance(vec3 p) {
#if SHAPE == 0 // metaballs
  float d = 1e9;
  for (int i = 0; i < 8; ++i) {
    if (i >= ball_count) {
      break;
    }
    d = smooth_min(d, length(p - balls[i].xyz) - balls[i].w, smoothness);
  }
  return d;
#elif SHAPE == 1 // sphere
  return length(p) - 1.0;
#elif SHAPE == 2 // triangular prism, lying along z
  vec3 o = p - vec3(0.0, -0.5, 0.0);
  vec3 q = abs(o);
  return max(q.z - 0.9, max(q.x * 0.866025 + o.y * 0.5, -o.y) - 0.5);
#elif SHAPE == 3 // diamond
  return diamond(p * 1.1) / 1.1;
#elif SHAPE == 4 // cube with rounded edges
  vec3 q = abs(p - vec3(0.0, -0.17, 0.0)) - vec3(0.75);
  return length(max(q, 0.0)) + min(max(q.x, max(q.y, q.z)), 0.0) - 0.08;
#else // lens, biconvex
  vec3 o = p - vec3(0.0, 0.13, 0.0);
  return max(length(o - vec3(0.0, 0.0, -1.65)), length(o - vec3(0.0, 0.0, 1.65))) - 2.0;
#endif
}

vec3 shape_normal(vec3 p) {
  const vec2 k = vec2(1.0, -1.0);
  const float h = 2e-4;
  return normalize(k.xyy * shape_distance(p + k.xyy * h) + k.yyx * shape_distance(p + k.yyx * h) +
                   k.yxy * shape_distance(p + k.yxy * h) + k.xxx * shape_distance(p + k.xxx * h));
}

// ---------------------------------------------------------------------------------------------------------------
// Meshes

#if MESH
vec4 fetch(sampler2D s, int index) { return texelFetch(s, ivec2(index % TEXTURE_WIDTH, index / TEXTURE_WIDTH), 0); }

vec2 box_hit(vec3 ro, vec3 inverse_d, vec3 lo, vec3 hi) {
  vec3 t0 = (lo - ro) * inverse_d;
  vec3 t1 = (hi - ro) * inverse_d;
  vec3 near = min(t0, t1);
  vec3 far = max(t0, t1);
  return vec2(max(max(near.x, near.y), max(near.z, 0.0)), min(min(far.x, far.y), far.z));
}

// Nearest triangle along the ray closer than t_max: its distance, index and barycentric coordinates.
bool mesh_hit(vec3 ro, vec3 rd, float t_max, out float t, out int triangle, out vec2 barycentric) {
  vec3 inverse_d = 1.0 / (rd + vec3(1e-9));
  int stack[32];
  int top = 0;
  stack[top++] = 0;
  t = t_max;
  triangle = -1;
  barycentric = vec2(0.0);
  for (int guard = 0; guard < 4096 && top > 0; ++guard) {
    if (--steps_left < 0) {
      return false;
    }
    int node = stack[--top];
    vec4 a = fetch(mesh_nodes, node * 2);
    vec4 b = fetch(mesh_nodes, node * 2 + 1);
    vec2 span = box_hit(ro, inverse_d, a.xyz, b.xyz);
    if (span.x > span.y || span.x > t) {
      continue;
    }
    int first = int(a.w);
    int count = int(b.w);
    if (count > 0) {
      steps_left -= count / 4;
      for (int i = 0; i < count; ++i) {
        int tri = first + i;
        vec3 v0 = fetch(mesh_triangles, tri * 3).xyz;
        vec3 e1 = fetch(mesh_triangles, tri * 3 + 1).xyz - v0;
        vec3 e2 = fetch(mesh_triangles, tri * 3 + 2).xyz - v0;
        vec3 pv = cross(rd, e2);
        float det = dot(e1, pv);
        if (abs(det) < 1e-12) {
          continue;
        }
        float inv = 1.0 / det;
        vec3 tv = ro - v0;
        float u = dot(tv, pv) * inv;
        if (u < 0.0 || u > 1.0) {
          continue;
        }
        vec3 qv = cross(tv, e1);
        float v = dot(rd, qv) * inv;
        if (v < 0.0 || u + v > 1.0) {
          continue;
        }
        float d = dot(e2, qv) * inv;
        if (d > EPSILON * 0.25 && d < t) {
          t = d;
          triangle = tri;
          barycentric = vec2(u, v);
        }
      }
    } else if (top < 30) {
      // the nearer child last, so it is looked at first
      vec4 la = fetch(mesh_nodes, first * 2);
      vec4 lb = fetch(mesh_nodes, first * 2 + 1);
      vec4 ra = fetch(mesh_nodes, first * 2 + 2);
      vec4 rb = fetch(mesh_nodes, first * 2 + 3);
      float left = box_hit(ro, inverse_d, la.xyz, lb.xyz).x;
      float right = box_hit(ro, inverse_d, ra.xyz, rb.xyz).x;
      if (left < right) {
        stack[top++] = first + 1;
        stack[top++] = first;
      } else {
        stack[top++] = first;
        stack[top++] = first + 1;
      }
    }
  }
  return triangle >= 0;
}

// Geometric and interpolated normal of a triangle, both pointing out of the mesh.
void mesh_normals_at(int tri, vec2 bc, out vec3 geometric, out vec3 shading) {
  vec3 v0 = fetch(mesh_triangles, tri * 3).xyz;
  vec3 v1 = fetch(mesh_triangles, tri * 3 + 1).xyz;
  vec3 v2 = fetch(mesh_triangles, tri * 3 + 2).xyz;
  geometric = normalize(cross(v1 - v0, v2 - v0));
  vec3 n0 = fetch(mesh_normals, tri * 3).xyz;
  vec3 n1 = fetch(mesh_normals, tri * 3 + 1).xyz;
  vec3 n2 = fetch(mesh_normals, tri * 3 + 2).xyz;
  shading = normalize(n0 * (1.0 - bc.x - bc.y) + n1 * bc.x + n2 * bc.y);
}
#endif

// ---------------------------------------------------------------------------------------------------------------
// The surface of the object, from outside and from inside

// Distance to the surface of the object along the ray (from outside if inside is false), or -1. The normal points out.
float object_hit(vec3 ro, vec3 rd, float t_max, bool inside, out vec3 normal) {
  normal = vec3(0.0, 1.0, 0.0);
#if MESH
  float t;
  int tri;
  vec2 bc;
  if (!mesh_hit(ro, rd, t_max, t, tri, bc)) {
    return -1.0;
  }
  vec3 geometric;
  vec3 shading;
  mesh_normals_at(tri, bc, geometric, shading);
  // a smooth normal must not face away from the ray more than the triangle itself does
  normal = dot(shading, geometric) > 0.2 ? shading : geometric;
  return t;
#else
  float t = 0.0;
  float t_end = t_max;
  if (!inside) {
    // only inside the bounding sphere
    float b = dot(ro, rd);
    float c = dot(ro, ro) - BOUNDS_RADIUS * BOUNDS_RADIUS;
    float h = b * b - c;
    if (h < 0.0) {
      return -1.0;
    }
    h = sqrt(h);
    t = max(-b - h, 0.0);
    t_end = min(t_max, -b + h);
    if (t > t_end) {
      return -1.0;
    }
  }
  float side = inside ? -1.0 : 1.0;
  for (int i = 0; i < 160; ++i) {
    if (--steps_left < 0) {
      break;
    }
    vec3 p = ro + rd * t;
    float d = side * shape_distance(p);
    if (d < EPSILON) {
      normal = shape_normal(p);
      return t;
    }
    t += max(d * 0.9, EPSILON * 0.5);
    if (t > t_end) {
      break;
    }
  }
  return -1.0;
#endif
}

// 0 at the surface, growing towards the inside: where the graded medium has a higher index.
float graded_profile(vec3 p) {
#if MESH
  vec3 c = p - vec3(0.0, 0.0, 0.0);
  return clamp(1.0 - dot(c, c), 0.0, 1.0);
#else
  return smoothstep(0.0, graded_depth, -shape_distance(p));
#endif
}

vec3 graded_gradient(vec3 p) {
  const vec2 k = vec2(1.0, -1.0);
  const float h = 1e-3;
  return (k.xyy * graded_profile(p + k.xyy * h) + k.yyx * graded_profile(p + k.yyx * h) +
          k.yxy * graded_profile(p + k.yxy * h) + k.xxx * graded_profile(p + k.xxx * h)) /
         (4.0 * h);
}

bool graded() { return medium == MEDIUM_GRADED || medium == MEDIUM_TURBID_GRADED; }

bool turbid() { return medium == MEDIUM_TURBID || medium == MEDIUM_TURBID_GRADED; }

float index_at(vec3 p, float n_surface) { return graded() ? n_surface + graded_delta * graded_profile(p) : n_surface; }

// ---------------------------------------------------------------------------------------------------------------
// The world outside the object

const int HIT_NONE = 0;
const int HIT_OBJECT = 1;
const int HIT_FLOOR = 2;
const int HIT_LIGHT = 3;

float sphere_hit(vec3 ro, vec3 rd, vec3 center, float radius) {
  vec3 o = ro - center;
  float b = dot(o, rd);
  float c = dot(o, o) - radius * radius;
  float h = b * b - c;
  if (h < 0.0) {
    return -1.0;
  }
  h = sqrt(h);
  float t = -b - h;
  return t > 0.0 ? t : (-b + h > 0.0 ? -b + h : -1.0);
}

float floor_hit(vec3 ro, vec3 rd) {
  if (floor_on == 0 || rd.y >= 0.0 || ro.y <= FLOOR_Y) {
    return -1.0;
  }
  float t = (FLOOR_Y - ro.y) / rd.y;
  vec3 p = ro + rd * t;
  return dot(p.xz, p.xz) < FLOOR_RADIUS * FLOOR_RADIUS ? t : -1.0;
}

int outside_hit(vec3 ro, vec3 rd, bool with_object, out float t, out vec3 normal) {
  int kind = HIT_NONE;
  t = 1e9;
  normal = vec3(0.0, 1.0, 0.0);
  float tf = floor_hit(ro, rd);
  if (tf > 0.0) {
    t = tf;
    kind = HIT_FLOOR;
  }
  if (floor_on != 0) {
    float tl = sphere_hit(ro, rd, light_position, light_radius);
    if (tl > 0.0 && tl < t) {
      t = tl;
      kind = HIT_LIGHT;
    }
  }
  if (with_object) {
    vec3 n;
    float to = object_hit(ro, rd, t, false, n);
    if (to >= 0.0 && to < t) {
      t = to;
      kind = HIT_OBJECT;
      normal = n;
    }
  }
  return kind;
}

// Direct light on the floor at p from the lamp, if nothing is in the way. Sampled over the cone of the sphere.
vec3 lamp_on_floor(vec3 p) {
  vec3 to_light = light_position - p;
  float distance2 = dot(to_light, to_light);
  float sin2 = light_radius * light_radius / distance2;
  float cos_max = sqrt(max(0.0, 1.0 - sin2));
  vec2 r = random2();
  float cosine = 1.0 - r.x * (1.0 - cos_max);
  float sine = sqrt(max(0.0, 1.0 - cosine * cosine));
  float phi = 2.0 * PI * r.y;
  vec3 dir = basis(normalize(to_light)) * vec3(cos(phi) * sine, sin(phi) * sine, cosine);
  if (dir.y <= 0.0) {
    return vec3(0.0);
  }
  vec3 n;
  if (object_hit(p, dir, sqrt(distance2), false, n) >= 0.0) {
    return vec3(0.0); // through the glass the light arrives along the paths that pass it
  }
  float solid_angle = 2.0 * PI * (1.0 - cos_max);
  return light_radiance * dir.y * solid_angle / PI;
}

// ---------------------------------------------------------------------------------------------------------------
// Inside the object

const int INSIDE_EXIT = 0;
const int INSIDE_SCATTER = 1;
const int INSIDE_LOST = 2;

// Moves a ray through the inside until it reaches the surface (INSIDE_EXIT, normal out of the object) or, in a turbid
// medium, until it is scattered (INSIDE_SCATTER, in the path tracer only). In a graded medium the ray bends on its
// way. Absorption is applied to weight. In the ray tree, a turbid medium dims the ray and adds the light it scatters
// towards the viewer to glow, roughly.
int travel_inside(inout vec3 p, inout vec3 d, float n_surface, inout vec3 weight, inout vec3 glow, out vec3 normal) {
  normal = vec3(0.0, 1.0, 0.0);
  float free_path = turbid() ? -log(max(random(), 1e-7)) / max(scattering, 1e-4) : 1e9;
#if RENDERER == RENDERER_TREE
  free_path = 1e9;
#endif
  if (!graded()) {
    vec3 n;
    float t = object_hit(p, d, 1e3, true, n);
    if (t < 0.0) {
      return INSIDE_LOST;
    }
    if (free_path < t) {
      p += d * free_path;
      weight *= exp(-absorption * free_path);
      return INSIDE_SCATTER;
    }
#if RENDERER == RENDERER_TREE
    if (turbid()) {
      float transmitted = exp(-scattering * t);
      glow += weight * (1.0 - transmitted) * ambient_light(d) * 0.7;
      weight *= transmitted;
    }
#endif
    p += d * t;
    weight *= exp(-absorption * t);
    normal = n;
    return INSIDE_EXIT;
  }

  // graded index: d (n d) / ds = grad n, in small steps
  float n = index_at(p, n_surface);
  vec3 direction_times_n = d * n;
  float travelled = 0.0;
  for (int i = 0; i < 400; ++i) {
    steps_left -= 4;
    if (out_of_steps()) {
      break;
    }
#if MESH
    float h = 0.03;
#else
    float h = clamp(-shape_distance(p), 0.006, 0.04);
#endif
    vec3 step_d = normalize(direction_times_n);
    vec3 nrm;
    float t = object_hit(p, step_d, h, true, nrm);
#if !MESH
    if (t < 0.0 && shape_distance(p + step_d * h) > 0.0) {
      t = h;
      nrm = shape_normal(p + step_d * h);
    }
#endif
    float step_length = t >= 0.0 ? t : h;
    if (travelled + step_length > free_path) {
      float rest = free_path - travelled;
      p += step_d * rest;
      d = step_d;
      weight *= exp(-absorption * rest);
      return INSIDE_SCATTER;
    }
#if RENDERER == RENDERER_TREE
    if (turbid()) {
      float transmitted = exp(-scattering * step_length);
      glow += weight * (1.0 - transmitted) * ambient_light(step_d) * 0.7;
      weight *= transmitted;
    }
#endif
    weight *= exp(-absorption * step_length);
    travelled += step_length;
    p += step_d * step_length;
    if (t >= 0.0) {
      d = step_d;
      normal = nrm;
      return INSIDE_EXIT;
    }
    direction_times_n += graded_delta * graded_gradient(p) * step_length;
    n = index_at(p, n_surface);
    direction_times_n = normalize(direction_times_n) * n;
  }
  return INSIDE_LOST;
}

#if RENDERER == RENDERER_PATH
// ---------------------------------------------------------------------------------------------------------------
// Spectral path tracer

// The path starts with four wavelengths, spread over the range ("hero wavelength" sampling): while it only meets the
// floor or reflections, they all go the same way and the color is seen at once. The first refraction keeps only the
// first one.
//
// A path that runs out of bounces (or of steps) leaves the glass where it is and sees the world in its direction,
// instead of nothing: with few bounces the light caught inside by total internal reflection would show as dark bands.
vec3 shade_outside(vec3 ro, vec3 rd);

vec3 trace_path(vec3 ro, vec3 rd, vec4 lambdas) {
  float n_glass = index_of_refraction(lambdas.x);
  vec3 spectral = (response(lambdas.x) + response(lambdas.y) + response(lambdas.z) + response(lambdas.w)) * 0.25;
  vec3 weight = vec3(1.0);
  vec3 radiance = vec3(0.0);
  vec3 unused_glow = vec3(0.0);
  bool inside = false;
  bool count_lamp = true; // the lamp seen directly, or by a path the light sampling on the floor did not cover

  int bounce = 0;  // surfaces met
  int scatters = 0; // scattering events in a turbid medium, limited on their own
  bool cut = false;
  for (int guard = 0; guard < 160; ++guard) {
    if (bounce >= max_bounces || scatters >= 96 || out_of_steps()) {
      cut = true;
      break;
    }
    if (bounce + scatters / 4 > 3) { // Russian roulette
      float keep = clamp(max(weight.r, max(weight.g, weight.b)), 0.05, 1.0);
      if (random() > keep) {
        break;
      }
      weight /= keep;
    }

    if (!inside) {
      float t;
      vec3 normal;
      int kind = outside_hit(ro, rd, true, t, normal);
      if (kind == HIT_NONE) {
        radiance += weight * environment_color(rd) * spectral;
        break;
      }
      vec3 p = ro + rd * t;
      if (kind == HIT_LIGHT) {
        if (count_lamp) {
          radiance += weight * light_radiance * spectral;
        }
        break;
      }
      if (kind == HIT_FLOOR) {
        vec3 albedo = floor_albedo(p);
        radiance += weight * albedo * lamp_on_floor(p + vec3(0.0, EPSILON, 0.0)) * spectral;
        weight *= albedo;
        ro = p + vec3(0.0, EPSILON, 0.0);
        rd = cosine_direction(vec3(0.0, 1.0, 0.0));
        count_lamp = false;
        ++bounce;
        continue;
      }
      // into the glass, or reflected
      ++bounce;
      count_lamp = true;
      float n_t = index_at(p, n_glass);
      float cos_i = -dot(rd, normal);
      if (cos_i < 0.0) { // a smooth normal facing away: treat the surface as if hit at grazing angle
        normal = normalize(normal + rd * (cos_i - 1e-3));
        cos_i = -dot(rd, normal);
      }
      float cos_t;
      float f = fresnel(cos_i, 1.0, n_t, cos_t);
      if (random() < f) {
        rd = reflect(rd, normal);
        ro = p + normal * EPSILON * 2.0;
      } else {
        rd = normalize(refracted(rd, normal, 1.0 / n_t, cos_i, cos_t));
        ro = p - normal * EPSILON * 2.0;
        inside = true;
        spectral = response(lambdas.x);
      }
      continue;
    }

    vec3 normal;
    int event = travel_inside(ro, rd, n_glass, weight, unused_glow, normal);
    if (event == INSIDE_LOST) {
      break;
    }
    if (event == INSIDE_SCATTER) {
      rd = scatter_direction(rd, anisotropy);
      ++scatters;
      continue;
    }
    ++bounce;
    // at the surface, from inside
    float n_i = index_at(ro, n_glass);
    vec3 facing = -normal;
    float cos_i = -dot(rd, facing);
    if (cos_i < 0.0) {
      facing = normalize(facing + rd * (cos_i - 1e-3));
      cos_i = -dot(rd, facing);
    }
    float cos_t;
    float f = fresnel(cos_i, n_i, 1.0, cos_t);
    if (random() < f) {
      rd = reflect(rd, facing);
      ro += facing * EPSILON * 2.0;
    } else {
      rd = normalize(refracted(rd, facing, n_i, cos_i, cos_t));
      ro -= facing * EPSILON * 2.0;
      inside = false;
    }
  }
  // after the floor the lamp was sampled already, and the rest of the light from there is small
  if (cut && count_lamp) {
    radiance += weight * shade_outside(ro, rd) * spectral;
  }
  return radiance;
}
#endif

// What a ray that leaves the object, or misses it, sees: the background, the floor or the lamp, without the object.
vec3 shade_outside(vec3 ro, vec3 rd) {
  float t;
  vec3 normal;
  int kind = outside_hit(ro, rd, false, t, normal);
  if (kind == HIT_NONE) {
    return environment_color(rd);
  }
  if (kind == HIT_LIGHT) {
    return light_radiance;
  }
  vec3 p = ro + rd * t;
  vec3 lit = ambient_light(vec3(0.0, 1.0, 0.0)) * 0.6;
  vec3 to_light = light_position - p;
  vec3 dir = normalize(to_light);
  float cos_max = sqrt(max(0.0, 1.0 - light_radius * light_radius / dot(to_light, to_light)));
  vec3 direct = light_radiance * dir.y * 2.0 * PI * (1.0 - cos_max) / PI;
  vec3 n;
  float to = object_hit(p + vec3(0.0, EPSILON, 0.0), dir, length(to_light), false, n);
  if (to >= 0.0) {
    // a colored shadow: through the glass in a straight line, losing what the two surfaces reflect
    vec3 q = p + dir * to - n * EPSILON * 2.0;
    vec3 n2;
    float through = object_hit(q, dir, 1e3, true, n2);
    float r0 = (cauchy_a - 1.0) / (cauchy_a + 1.0);
    r0 *= r0;
    direct *= (1.0 - r0) * (1.0 - r0) * exp(-absorption * max(through, 0.0)) *
              (turbid() ? exp(-scattering * max(through, 0.0)) : 1.0);
  }
  return floor_albedo(p) * (lit + direct);
}

#if RENDERER == RENDERER_TREE
// ---------------------------------------------------------------------------------------------------------------
// Ray tree: every surface splits the ray, the weaker part waits on a stack
//
// Every branch has its own limit of surfaces (twice Bounces from the camera), so a ray caught inside by total internal
// reflection does not use up the others. A branch too weak to keep, or with no room on the stack, gives its share to
// the one that is followed, and a ray that runs out of surfaces leaves the glass where it is and sees the world in its
// direction: no light is lost, which would show as dark bands that follow the number of reflections.

const int STACK_SIZE = 12;

vec3 trace_tree(vec3 camera_ro, vec3 camera_rd, float lambda) {
  float n_glass = index_of_refraction(lambda);
  vec3 stack_o[STACK_SIZE];
  vec3 stack_d[STACK_SIZE];
  vec3 stack_w[STACK_SIZE];
  bool stack_inside[STACK_SIZE];
  int stack_depth[STACK_SIZE];
  int top = 0;
  stack_o[0] = camera_ro;
  stack_d[0] = camera_rd;
  stack_w[0] = vec3(1.0);
  stack_inside[0] = false;
  stack_depth[0] = 0;
  top = 1;
  vec3 color = vec3(0.0);
  int segments = 0;                    // of the whole tree
  int budget = min(max_bounces * 2, 96); // of one branch

  for (int guard = 0; guard < 128 && top > 0; ++guard) {
    --top;
    vec3 ro = stack_o[top];
    vec3 rd = stack_d[top];
    vec3 w = stack_w[top];
    bool inside = stack_inside[top];
    int depth = stack_depth[top];

    // Every turn of this loop ends at most one ray that leaves the glass; it is shaded in one place, at the end, so
    // shade_outside() is inlined once: a shader with many copies of it takes long to compile.
    for (int i = 0; i < 128; ++i) {
      bool stop = false;
      bool shade = false;
      vec3 shade_o = ro;
      vec3 shade_d = rd;
      vec3 shade_w = w;
      if (depth >= budget || segments >= budget * 4 || out_of_steps()) {
        // out of rays: what is left sees the world as if the glass ended here
        shade = true;
        stop = true;
      } else if (!inside) {
        ++segments;
        ++depth;
        vec3 normal;
        float t;
        int kind = outside_hit(ro, rd, true, t, normal);
        if (kind != HIT_OBJECT) {
          shade = true;
          stop = true;
        } else {
          vec3 p = ro + rd * t;
          float n_t = index_at(p, n_glass);
          float cos_i = max(-dot(rd, normal), 1e-4);
          float cos_t;
          float f = fresnel(cos_i, 1.0, n_t, cos_t);
          // follow the refracted ray, keep the reflected one
          vec3 split_o = p + normal * EPSILON * 2.0;
          vec3 split_d = reflect(rd, normal);
          vec3 split_w = w * f;
          if (max(split_w.r, max(split_w.g, split_w.b)) > 0.01 && top < STACK_SIZE) {
            stack_o[top] = split_o;
            stack_d[top] = split_d;
            stack_w[top] = split_w;
            stack_inside[top] = false;
            stack_depth[top] = depth;
            ++top;
          } else {
            shade = true;
            shade_o = split_o;
            shade_d = split_d;
            shade_w = split_w;
          }
          w *= 1.0 - f;
          ro = p - normal * EPSILON * 2.0;
          rd = normalize(refracted(rd, normal, 1.0 / n_t, cos_i, cos_t));
          inside = true;
        }
      } else {
        ++segments;
        ++depth;
        vec3 normal;
        vec3 glow = vec3(0.0);
        int event = travel_inside(ro, rd, n_glass, w, glow, normal);
        color += glow;
        if (event != INSIDE_EXIT) {
          stop = true;
        } else {
          float n_i = index_at(ro, n_glass);
          vec3 facing = -normal;
          float cos_i = max(-dot(rd, facing), 1e-4);
          float cos_t;
          float f = fresnel(cos_i, n_i, 1.0, cos_t);
          vec3 reflected_d = reflect(rd, facing);
          if (f >= 1.0) { // total internal reflection
            ro += facing * EPSILON * 2.0;
            rd = reflected_d;
          } else {
            vec3 out_d = normalize(refracted(rd, facing, n_i, cos_i, cos_t));
            // follow the stronger part, keep the weaker
            bool follow_out = f < 0.5;
            vec3 keep_o = follow_out ? ro + facing * EPSILON * 2.0 : ro - facing * EPSILON * 2.0;
            vec3 keep_d = follow_out ? reflected_d : out_d;
            vec3 keep_w = w * (follow_out ? f : 1.0 - f);
            bool keep_inside = follow_out;
            if (max(keep_w.r, max(keep_w.g, keep_w.b)) > 0.01 && top < STACK_SIZE) {
              stack_o[top] = keep_o;
              stack_d[top] = keep_d;
              stack_w[top] = keep_w;
              stack_inside[top] = keep_inside;
              stack_depth[top] = depth;
              ++top;
              w *= follow_out ? 1.0 - f : f;
            } else if (!keep_inside) {
              shade = true;
              shade_o = keep_o;
              shade_d = keep_d;
              shade_w = keep_w;
              w *= f;
            }
            // else: the reflection inside is too weak to keep and the ray goes on with all of it
            if (follow_out) {
              ro -= facing * EPSILON * 2.0;
              rd = out_d;
              inside = false;
            } else {
              ro += facing * EPSILON * 2.0;
              rd = reflected_d;
            }
          }
        }
      }
      if (shade) {
        color += shade_w * shade_outside(shade_o, shade_d);
      }
      if (stop) {
        break;
      }
    }
  }
  return color;
}
#endif

#if RENDERER == RENDERER_CLASSIC
// ---------------------------------------------------------------------------------------------------------------
// As in 2009: refraction at the first surface only, an index per color channel

vec3 trace_classic(vec3 ro, vec3 rd) {
  float t;
  vec3 normal;
  int kind = outside_hit(ro, rd, true, t, normal);
  if (kind != HIT_OBJECT) {
    return shade_outside(ro, rd);
  }
  vec3 p = ro + rd * t;
  vec3 eta = 1.0 / vec3(index_of_refraction(610.0), index_of_refraction(550.0), index_of_refraction(465.0));
  vec3 color;
  color.r = environment_color(refract(rd, normal, eta.r)).r;
  color.g = environment_color(refract(rd, normal, eta.g)).g;
  color.b = environment_color(refract(rd, normal, eta.b)).b;
  float cos_t;
  float f = fresnel(-dot(rd, normal), 1.0, cauchy_a, cos_t);
  return mix(color, shade_outside(p + normal * EPSILON * 2.0, reflect(rd, normal)), f);
}
#endif

// ---------------------------------------------------------------------------------------------------------------

void main() {
  ivec2 pixel = ivec2(gl_FragCoord.xy);
  rng_state = uint(pixel.x) * 1973u + uint(pixel.y) * 9277u + uint(frame) * 26699u;
  rng_state = rng_state * 747796405u + 1u;
  pcg();

  float pixel_offset = random();
  vec3 sum = vec3(0.0);
  int count = 0;
  for (int s = 0; s < 16; ++s) {
    if (s >= samples) {
      break;
    }
    vec2 jitter = random2() - 0.5;
    vec2 ndc = ((gl_FragCoord.xy + jitter) / resolution) * 2.0 - 1.0;
    vec3 rd = normalize(camera_basis * vec3(ndc * tan_half_fov, -1.0));
    vec3 ro = camera_position;
#if RENDERER == RENDERER_PATH
    // every pixel goes through the range in steps of the golden ratio, frame by frame, so it sees all colors soon
    float u = fract(pixel_offset + float(frame * samples + s) * 0.618034);
    vec4 lambdas = mix(vec4(LAMBDA_MIN), vec4(LAMBDA_MAX), fract(vec4(u) + vec4(0.0, 0.25, 0.5, 0.75)));
    steps_left = step_budget;
    sum += trace_path(ro, rd, lambdas);
    ++count;
#elif RENDERER == RENDERER_TREE
    // the wavelengths spread evenly over the visible range, shifted a little every frame
    float shift = fract(pixel_offset + float(frame) * 0.618034);
    for (int i = 0; i < 32; ++i) {
      if (i >= wavelengths) {
        break;
      }
      float lambda = mix(LAMBDA_MIN, LAMBDA_MAX, (float(i) + shift) / float(wavelengths));
      steps_left = step_budget;
      sum += trace_tree(ro, rd, lambda) * response(lambda);
      ++count;
    }
#else
    steps_left = step_budget;
    sum += trace_classic(ro, rd);
    ++count;
#endif
  }
  vec3 color = sum / float(max(count, 1));
  // keep the odd very bright sample from leaving a white dot that takes a long time to fade
  float peak = max(color.r, max(color.g, color.b));
  color *= peak > 20.0 ? 20.0 / peak : 1.0;
  vec3 previous = texelFetch(accumulated, pixel, 0).rgb;
  frag_color = vec4(mix(previous, color, blend), 1.0);
}
