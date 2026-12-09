// Port of v_reflect.cg / v_refract.cg / v_fresnel.cg: position and normal in eye space.
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;

uniform mat4 model_view_proj;
uniform mat4 model_view;
uniform mat4 model_view_it;

out vec3 eye_position;
out vec3 eye_normal;

void main() {
  gl_Position = model_view_proj * vec4(position, 1.0);
  eye_position = (model_view * vec4(position, 1.0)).xyz;
  eye_normal = mat3(model_view_it) * normal;
}
