#pragma once

#include "pong_env.hpp"

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace ai::pong {
/** @brief One line of the progress chart. */
struct ChartSeries {
  std::string_view label;
  std::vector<float> values;

  /** @brief Appends a value; when the series grows too long, neighbouring values are averaged to halve it. */
  void push(const float value);

  static constexpr std::size_t max_size{256u};
};

/** @brief A learning method that teaches the bottom paddle to play Pong. */
class Trainer {
public:
  Trainer() = default;
  virtual ~Trainer() = default;

  Trainer(const Trainer &) = delete;
  Trainer &operator=(const Trainer &) = delete;
  Trainer(Trainer &&) = delete;
  Trainer &operator=(Trainer &&) = delete;

  [[nodiscard]] virtual std::string_view name() const = 0;

  /** @brief Forgets everything learned so far. */
  virtual void reset(const std::uint32_t seed) = 0;

  /** @brief Advances the training by the given number of simulation steps. */
  virtual void train(const std::size_t steps) = 0;

  /** @brief What the best agent learned so far would do in this situation, without any exploration. */
  [[nodiscard]] virtual Action act(const PongEnv &env) const = 0;

  /** @brief Games currently played by the training, to be drawn. */
  [[nodiscard]] virtual std::span<const PongEnv> games() const = 0;

  /** @brief Index of the game played by the best agent among games(). */
  [[nodiscard]] virtual std::size_t best_game() const = 0;

  /** @brief Short text lines with the state of the training. */
  [[nodiscard]] virtual std::vector<std::string> stats() const = 0;

  /** @brief Training progress: paddle hits over time. */
  [[nodiscard]] virtual std::span<const ChartSeries> chart() const = 0;
};
} // namespace ai::pong
