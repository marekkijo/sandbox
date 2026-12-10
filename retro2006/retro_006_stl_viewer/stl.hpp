#pragma once

#include <retro_common/shape.hpp>

#include <cstddef>
#include <span>

/**
 * @brief Reads the triangles of a binary STL file.
 *
 * The model is moved to the origin and scaled so that it fits a sphere of the given radius: the files come in all
 * sizes, from a few units to thousands. Returns no vertices for a file that is not a binary STL.
 */
retro::Vertices read_stl(const std::span<const std::byte> file, const float fit_radius);
