// Port of f_textureMapping.cg
#ifdef GL_ES
precision mediump float;
#endif

in vec2 vertex_tex_coord;

uniform sampler2D screen_tex;

out vec4 frag_color;

void main() { frag_color = texture(screen_tex, vertex_tex_coord); }
