// Port of v_renderDoF.cg. The original drew the cubes one by one. They differ only in where they are and in color,
// so here these two come with every instance and all the cubes are drawn in one call.
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 3) in vec3 instance_offset;
layout(location = 4) in vec3 instance_color;

uniform mat4 projection;
uniform mat4 view; // places the block of cubes in front of the viewer
uniform mat4 cube; // turns and scales every cube around its own center

out vec3 eye_position;
out vec3 eye_normal;
out vec3 cube_color;

void main() {
  vec4 eye = view * vec4(instance_offset + (cube * vec4(position, 1.0)).xyz, 1.0);
  gl_Position = projection * eye;
  eye_position = eye.xyz;
  // Both matrices only turn (the cube one also scales evenly), so they can be used for the normal as they are.
  eye_normal = normalize(mat3(view) * mat3(cube) * normal);
  cube_color = instance_color;
}
