// Port of v_vsAnim.cg: every point moves from position A to position B along an S-curve.
layout(location = 0) in vec3 position_a;
layout(location = 1) in vec3 color_a;
layout(location = 2) in vec3 position_b;
layout(location = 3) in vec3 color_b;

uniform mat4 model_view_proj;
uniform float anim_pos;
uniform float point_size;

out vec4 vertex_color;

float scurve(float time) { return 1.0 / (1.0 + exp(-time)); }

void main() {
  float fun_pos = scurve(anim_pos);
  gl_Position = model_view_proj * vec4(mix(position_a, position_b, fun_pos), 1.0);
  vertex_color = vec4(mix(color_a, color_b, fun_pos), 0.25);
  gl_PointSize = point_size;
}
