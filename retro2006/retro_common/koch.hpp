#pragma once

#include "shape.hpp"

#include <vector>

namespace retro {
/**
 * @brief What a Koch snowflake is made from.
 */
struct KochParameters {
  int corners{3}; /**< Of the polygon it starts from. */
  int steps{2};   /**< How many times a spike is put on every edge. */

  /**
   * @brief The height of the spikes of each step, as a part of the regular one. Empty for the regular snowflake;
   * otherwise one number per step.
   */
  std::vector<float> spike_heights{};
};

/**
 * @brief Random spike heights (0 to 2) for a snowflake with the given number of steps.
 */
std::vector<float> random_spike_heights(const int steps);

/**
 * @brief Builds a Koch snowflake of radius 1 in the XY plane as a list of triangles: the polygon and then a
 * triangle for every spike.
 * @param two_sided Adds the same triangles facing the other way, so the snowflake is seen from both sides with
 * back faces culled.
 */
Vertices make_koch_snowflake(const KochParameters &parameters, const bool two_sided);
} // namespace retro
