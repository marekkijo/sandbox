// The accumulated image on the screen: exposure, tone mapping, sRGB.
#ifdef GL_ES
precision highp float;
precision highp int;
precision highp sampler2D;
#endif

in vec2 uv;
out vec4 frag_color;

uniform sampler2D image; // 32-bit float, not filterable everywhere: filtered here
uniform float exposure;

vec3 fetch_clamped(ivec2 p, ivec2 size) { return max(texelFetch(image, clamp(p, ivec2(0), size - 1), 0).rgb, 0.0); }

// Fitted ACES filmic curve (Krzysztof Narkowicz).
vec3 tone_map(vec3 x) { return clamp((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14), 0.0, 1.0); }

void main() {
  ivec2 size = textureSize(image, 0);
  vec2 p = uv * vec2(size) - 0.5;
  ivec2 i = ivec2(floor(p));
  vec2 f = p - vec2(i);
  vec3 c = mix(mix(fetch_clamped(i, size), fetch_clamped(i + ivec2(1, 0), size), f.x),
               mix(fetch_clamped(i + ivec2(0, 1), size), fetch_clamped(i + ivec2(1, 1), size), f.x),
               f.y);
  vec3 mapped = tone_map(c * exposure);
  frag_color = vec4(pow(mapped, vec3(1.0 / 2.2)), 1.0);
}
