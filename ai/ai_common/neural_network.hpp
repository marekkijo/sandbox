#pragma once

#include <cstddef>
#include <random>
#include <span>
#include <vector>

namespace ai {
/**
 * @brief Small fully connected feed-forward network.
 *
 * Hidden layers use tanh, the output layer is linear. The network does not learn by itself: its parameters are set
 * from the outside, e.g. by neuroevolution (see evolution.hpp).
 */
class NeuralNetwork {
public:
  NeuralNetwork(const std::size_t inputs, const std::vector<std::size_t> &layers_definition);

  void init_random(const float mid, const float spread, std::mt19937 &rng);
  void set_input(const std::size_t index, const float value);
  [[nodiscard]] const std::vector<float> &get_output() const;
  void feed_forward();

  /** @brief Number of all weights and biases. */
  [[nodiscard]] std::size_t parameter_count() const;
  /** @brief All weights and biases, layer by layer, as one flat vector (the "genome"). */
  [[nodiscard]] std::vector<float> parameters() const;
  /** @brief Inverse of parameters(). */
  void set_parameters(std::span<const float> parameters);

private:
  std::vector<float> inputs_;
  std::vector<std::vector<std::vector<float>>> weights_;
  std::vector<std::vector<float>> biases_;
  std::vector<std::vector<float>> activations_;
};
} // namespace ai
