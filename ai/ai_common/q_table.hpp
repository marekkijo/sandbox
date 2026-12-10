#pragma once

#include <cstddef>
#include <random>
#include <vector>

namespace ai {
/**
 * @brief Tabular Q-learning: one value Q(s, a) per discrete state s and action a.
 *
 * Q(s, a) estimates the sum of future (discounted) rewards after taking action a in state s and acting greedily
 * afterwards. update() moves the estimate towards the one-step target r + gamma * max_a' Q(s', a').
 */
class QTable {
public:
  QTable(const std::size_t states, const std::size_t actions);

  [[nodiscard]] std::size_t states() const;
  [[nodiscard]] std::size_t actions() const;

  [[nodiscard]] float value(const std::size_t state, const std::size_t action) const;
  [[nodiscard]] float max_value(const std::size_t state) const;
  [[nodiscard]] std::size_t best_action(const std::size_t state) const;

  /** @brief Random action with probability epsilon (exploration), best action otherwise (exploitation). */
  [[nodiscard]] std::size_t
  epsilon_greedy_action(const std::size_t state, const float epsilon, std::mt19937 &rng) const;

  /**
   * @brief One Q-learning step.
   * @param terminal true if next_state ends the episode: there is no future value after it.
   */
  void update(const std::size_t state,
              const std::size_t action,
              const float reward,
              const std::size_t next_state,
              const bool terminal,
              const float alpha,
              const float gamma);

  /** @brief Fraction of states that have been updated at least once. */
  [[nodiscard]] float visited_fraction() const;

  void reset();

private:
  std::size_t states_;
  std::size_t actions_;
  std::vector<float> values_;
  std::vector<bool> visited_;
};
} // namespace ai
