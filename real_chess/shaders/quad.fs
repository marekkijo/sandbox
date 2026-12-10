#ifdef GL_ES
precision mediump float;
#endif

in vec2 frag_uv;

uniform sampler2D tex;
uniform vec4 color;
uniform int use_texture;

out vec4 out_color;

// GL_MODULATE, as the Qt version set it.
void main() { out_color = use_texture != 0 ? color * texture(tex, frag_uv) : color; }
