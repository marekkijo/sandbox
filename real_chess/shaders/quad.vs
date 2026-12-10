// One rectangle of the scene: the unit quad stretched over rect, at the given depth.
layout(location = 0) in vec2 corner;

uniform mat4 proj;
uniform vec4 rect;
uniform vec4 uv_rect;
uniform float depth;

out vec2 frag_uv;

void main() {
  gl_Position = proj * vec4(mix(rect.xy, rect.zw, corner), depth, 1.0);
  frag_uv = mix(uv_rect.xy, uv_rect.zw, corner);
}
