#include "evolution.hpp"

#include <algorithm>
#include <numeric>
#include <stdexcept>

namespace ai {
std::vector<Genome> next_generation(const std::vector<Genome> &population,
                                    const std::vector<float> &fitness,
                                    const EvolutionSettings &settings,
                                    std::mt19937 &rng) {
  if (population.size() != fitness.size() || population.empty()) {
    throw std::invalid_argument{"next_generation: population and fitness must have the same, non-zero size"};
  }

  auto ranking = std::vector<std::size_t>(population.size());
  std::iota(ranking.begin(), ranking.end(), std::size_t{0u});
  std::stable_sort(ranking.begin(), ranking.end(), [&fitness](const auto a, const auto b) {
    return fitness[a] > fitness[b];
  });

  const auto elite_count = std::min(settings.elite_count, population.size());
  const auto parent_pool = std::clamp(settings.parent_pool, std::size_t{1u}, population.size());

  auto pick_parent = std::uniform_int_distribution<std::size_t>{0u, parent_pool - 1u};
  auto chance = std::uniform_real_distribution<float>{0.0f, 1.0f};
  auto noise = std::normal_distribution<float>{0.0f, settings.mutation_strength};

  auto result = std::vector<Genome>{};
  result.reserve(population.size());
  for (auto i = std::size_t{0u}; i < elite_count; i++) {
    result.push_back(population[ranking[i]]);
  }
  while (result.size() < population.size()) {
    auto child = population[ranking[pick_parent(rng)]];
    for (auto &gene : child) {
      if (chance(rng) < settings.mutation_probability) {
        gene += noise(rng);
      }
    }
    result.push_back(std::move(child));
  }
  return result;
}
} // namespace ai
