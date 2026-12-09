#pragma once

#include <gp/gl/gl.hpp>

namespace retro {
/**
 * @brief Creates the shaders and buffers of the fixed-function emulation. Needs a current OpenGL context.
 */
void init_legacy_gl();

/**
 * @brief Releases what init_legacy_gl() created.
 */
void shutdown_legacy_gl();

/**
 * @brief The framebuffer the programs draw into: its color texture (read by glAccum) and size in pixels.
 * pixel_scale converts the programs' window coordinates (viewport, point size, raster position) to pixels.
 */
void set_render_target(GLuint framebuffer, GLuint color_texture, int width, int height, float pixel_scale);
} // namespace retro
