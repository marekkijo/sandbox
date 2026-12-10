#pragma once

#include "shape.hpp"

namespace retro {
/**
 * @brief The solids the programs built by hand with glBegin and glVertex, as lists of triangles around the origin.
 *
 * The triangles and the order of their vertices are those of the programs, so flat shading, which takes the color of
 * the last vertex of a triangle, picks the same normals as it did then.
 */

/**
 * @brief A sphere with the poles on the Y axis.
 * @param quality The number of segments around and of bands from pole to pole.
 */
Vertices make_sphere(const float radius, const int quality);

/**
 * @brief A cone with the tip up.
 */
Vertices make_cone(const float radius, const float height, const int quality);

Vertices make_box(const float size);

/**
 * @brief A cylinder along the Y axis.
 */
Vertices make_cylinder(const float radius, const float height, const int quality);

/**
 * @brief A circle in the XZ plane as a closed line strip.
 */
Vertices make_circle(const float radius, const int quality);
} // namespace retro
