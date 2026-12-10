#pragma once

#include <glm/glm.hpp>

#include <cstdint>
#include <random>
#include <vector>

namespace tsp {
enum class Layout {
  Random,
  Clusters,
  Circle,
  Grid,
  Letters
};

/**
 * @brief The cities, in a square from -1 to 1 (z = 0), or on the unit sphere.
 */
std::vector<glm::vec3> make_cities(const Layout layout, const int count, const bool sphere, std::mt19937 &random);

/**
 * @brief The length of a closed tour through the cities in the given order; along great circles on the sphere.
 */
float tour_length(const std::vector<glm::vec3> &cities, const std::vector<int> &order, const bool sphere);

/**
 * @brief Nearest neighbour from the first city, then 2-opt until no swap of two edges shortens the tour.
 */
std::vector<int> nearest_neighbour_two_opt(const std::vector<glm::vec3> &cities, const bool sphere);

struct SomParameters {
  float neurons_per_city{2.5f};
  float learning_rate{0.8f};
  float learning_decay{0.99997f}; /**< Per iteration */
  float radius{0.1f};             /**< The neighbourhood at the start, as a share of the neurons */
  float radius_decay{0.9997f};    /**< Per iteration */
};

/**
 * @brief A self-organizing map of Kohonen: a ring of neurons. Every iteration a random city pulls the neuron nearest to
 * it, the winner, and the neurons next to the winner on the ring, less the farther they are along it. As the pull and
 * the neighbourhood shrink, the ring settles through all the cities and its order is a tour.
 */
class Som {
public:
  void reset(const std::vector<glm::vec3> &cities, const SomParameters &parameters, const bool sphere);

  /**
   * @brief One iteration with a random city. Returns false once the network has settled.
   */
  bool step(const std::vector<glm::vec3> &cities, const SomParameters &parameters, const bool sphere);

  /**
   * @brief The neuron nearest to a point.
   */
  int winner(const glm::vec3 &point) const;

  /**
   * @brief The cities in the order of their winners along the ring.
   */
  std::vector<int> tour(const std::vector<glm::vec3> &cities) const;

  const std::vector<glm::vec3> &neurons() const;
  float learning_rate() const;
  float radius() const; /**< In neurons */
  int iterations() const;
  int last_city() const;
  int last_winner() const;
  bool settled() const;

private:
  std::vector<glm::vec3> neurons_{};
  float learning_rate_{};
  float radius_{};
  int iterations_{};
  int last_city_{-1};
  int last_winner_{-1};
  std::mt19937 random_{1};
};
} // namespace tsp
