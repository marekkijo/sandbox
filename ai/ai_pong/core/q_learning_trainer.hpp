#pragma once

#include "trainer.hpp"

#include "ai_common/q_table.hpp"

#include <array>
#include <deque>
#include <random>

namespace ai::pong {
struct QLearningSettings {
  float alpha{0.2f};             /**< Learning rate: how far one update moves Q towards the new estimate */
  float gamma{0.99f};            /**< Discount: how much a reward one step later is worth */
  float epsilon_start{1.0f};     /**< Exploration at the start: 1 means fully random moves */
  float epsilon_min{0.01f};      /**< Exploration never drops below this */
  float epsilon_decay{0.995f};   /**< Exploration multiplier after each episode */
  int max_hits{50};              /**< An episode is cut after this many hits */
  float distance_penalty{0.01f}; /**< Small punishment for being far from a falling ball (reward shaping) */
};

/**
 * @brief Tabular Q-learning: the agent remembers, for every (coarse) situation and every action, how good it was.
 *
 * The situation (state) is the ball position, its direction and the ball position relative to the paddle, each cut
 * into a few bins. The agent gets +1 for a hit, -1 for a miss and a tiny penalty for being far from a falling ball.
 */
class QLearningTrainer : public Trainer {
public:
  static constexpr std::size_t x_bins{12u};
  static constexpr std::size_t y_bins{12u};
  static constexpr std::size_t direction_bins{4u};
  static constexpr std::array<float, 11u>
      relative_x_edges{-0.5f, -0.25f, -0.12f, -0.06f, -0.02f, 0.0f, 0.02f, 0.06f, 0.12f, 0.25f, 0.5f};
  static constexpr std::size_t relative_x_bins{relative_x_edges.size() + 1u};
  static constexpr std::size_t state_count{x_bins * y_bins * direction_bins * relative_x_bins};

  explicit QLearningTrainer(const std::uint32_t seed, const QLearningSettings &settings = QLearningSettings{});

  /** @brief Turns the continuous game into one of state_count discrete states. */
  [[nodiscard]] static std::size_t state_of(const PongEnv &env);

  [[nodiscard]] std::string_view name() const override;
  void reset(const std::uint32_t seed) override;
  void train(const std::size_t steps) override;
  [[nodiscard]] Action act(const PongEnv &env) const override;
  [[nodiscard]] std::span<const PongEnv> games() const override;
  [[nodiscard]] std::size_t best_game() const override;
  [[nodiscard]] std::vector<std::string> stats() const override;
  [[nodiscard]] std::span<const ChartSeries> chart() const override;

  [[nodiscard]] std::size_t episodes() const;
  [[nodiscard]] float epsilon() const;
  /** @brief Average hits per episode over the last recent_window episodes. */
  [[nodiscard]] float recent_hits() const;

  static constexpr std::size_t recent_window{100u};

private:
  void finish_episode();

  QLearningSettings settings_;
  QTable table_{state_count, action_count};
  std::mt19937 rng_;
  PongEnv env_;
  std::size_t state_{};
  float epsilon_{};
  std::size_t episodes_{};
  std::size_t steps_{};
  int episode_hits_{};
  int best_episode_hits_{};
  std::deque<int> recent_;
  int recent_sum_{};
  std::array<ChartSeries, 1u> chart_{};
};
} // namespace ai::pong
