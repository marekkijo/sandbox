#ifdef GL_ES
precision mediump float;
#endif

in vec3 tex_coord;

uniform samplerCube cube_decal;

out vec4 frag_color;

void main() { frag_color = texture(cube_decal, tex_coord); }
