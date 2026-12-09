// Port of v_matrixMul.cg: transformed position, flat color.
layout(location = 0) in vec3 position;

uniform mat4 model_view_proj;

void main() { gl_Position = model_view_proj * vec4(position, 1.0); }
