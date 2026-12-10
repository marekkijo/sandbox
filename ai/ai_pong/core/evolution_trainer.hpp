#pragma once

#include "trainer.hpp"

#include "ai_common/evolution.hpp"
#include "ai_common/neural_network.hpp"

#include <array>
#include <random>

namespace ai::pong {
struct EvolutionTrainerSettings {
  std::size_t population{25u};
  std::size_t hidden_neurons{8u};
  int max_misses{3};                 /**< A network stops playing after this many misses */
  int max_hits{50};                  /**< ... or after this many hits */
  std::size_t max_steps{120u * 60u}; /**< ... or when the generation lasted this many steps (60 s of game time) */
  EvolutionSettings evolution{};
};

/**
 * @brief Neuroevolution: a population of small neural networks plays, the best ones survive and have mutated copies.
 *
 * Nothing is learned during a game. Each generation every network plays the same serves; its fitness is the number
 * of hits. Then the next generation is built from the best networks (see ai::next_generation()).
 */
class EvolutionTrainer : public Trainer {
public:
  static constexpr std::size_t input_count{6u};

  explicit EvolutionTrainer(const std::uint32_t seed,
                            const EvolutionTrainerSettings &settings = EvolutionTrainerSettings{});

  [[nodiscard]] std::string_view name() const override;
  void reset(const std::uint32_t seed) override;
  void train(const std::size_t steps) override;
  [[nodiscard]] Action act(const PongEnv &env) const override;
  [[nodiscard]] std::span<const PongEnv> games() const override;
  [[nodiscard]] std::size_t best_game() const override;
  [[nodiscard]] std::vector<std::string> stats() const override;
  [[nodiscard]] std::span<const ChartSeries> chart() const override;

  [[nodiscard]] std::size_t generation() const;
  /** @brief Best fitness (hits) of the last finished generation. */
  [[nodiscard]] float last_best_fitness() const;

private:
  /** @brief Feeds what the paddle "sees" into the network and picks the action with the largest output. */
  static Action decide(NeuralNetwork &network, const PongEnv &env);

  void start_generation();
  void finish_generation();

  EvolutionTrainerSettings settings_;
  std::mt19937 rng_;
  std::uint32_t serve_seed_{};
  std::vector<NeuralNetwork> networks_;
  std::vector<PongEnv> games_;
  std::vector<std::mt19937> serve_rngs_;
  std::vector<int> hits_;
  std::vector<int> misses_;
  std::vector<bool> playing_;
  std::size_t generation_{};
  std::size_t generation_steps_{};
  float last_best_fitness_{};
  float last_mean_fitness_{};
  float best_fitness_ever_{};
  mutable NeuralNetwork champion_; // act() runs the network, which changes its activations
  std::array<ChartSeries, 2u> chart_{};
};
} // namespace ai::pong
