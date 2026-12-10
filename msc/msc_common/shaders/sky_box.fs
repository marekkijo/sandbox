#ifdef GL_ES
precision mediump float;
#endif

in vec3 tex_coord;

uniform samplerCube cube_decal;
uniform float brightness;

out vec4 frag_color;

void main() { frag_color = vec4(texture(cube_decal, tex_coord).rgb * brightness, 1.0); }
