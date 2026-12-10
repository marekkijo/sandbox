#pragma once

#include <cstddef>
#include <random>
#include <vector>

namespace ai {
/** @brief A genome is the flat list of all parameters of one individual (e.g. NeuralNetwork::parameters()). */
using Genome = std::vector<float>;

struct EvolutionSettings {
  std::size_t elite_count{5};       /**< Best individuals copied unchanged to the next generation */
  std::size_t parent_pool{10};      /**< Children are made from one of this many best individuals */
  float mutation_probability{0.2f}; /**< Chance that one parameter gets mutated */
  float mutation_strength{0.3f};    /**< Standard deviation of the gaussian noise added by a mutation */
};

/**
 * @brief Simple genetic algorithm step: selection, elitism and mutation.
 *
 * Returns the next generation, of the same size as @p population. Individuals with higher fitness are better.
 * The first @p settings.elite_count genomes of the result are the unchanged best ones, sorted from the best.
 */
[[nodiscard]] std::vector<Genome> next_generation(const std::vector<Genome> &population,
                                                  const std::vector<float> &fitness,
                                                  const EvolutionSettings &settings,
                                                  std::mt19937 &rng);
} // namespace ai
