#include "neural_network.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace ai {
namespace {
// tanh squashes any sum into (-1, 1) and, unlike ReLU, never gets stuck at a constant zero output.
float hidden_activation(const float x) { return std::tanh(x); }
} // namespace

NeuralNetwork::NeuralNetwork(const std::size_t inputs, const std::vector<std::size_t> &layers_definition)
    : inputs_(inputs)
    , weights_(layers_definition.size())
    , biases_(layers_definition.size())
    , activations_(layers_definition.size()) {
  for (auto l_it = std::size_t{0u}; l_it < layers_definition.size(); l_it++) {
    weights_[l_it].resize(layers_definition[l_it]);
    biases_[l_it].resize(layers_definition[l_it]);
    activations_[l_it].resize(layers_definition[l_it]);
    const auto current_weights_size = l_it == 0u ? inputs : layers_definition[l_it - 1u];
    std::for_each(weights_[l_it].begin(), weights_[l_it].end(), [current_weights_size](auto &weights) {
      weights.resize(current_weights_size);
    });
  }
}

void NeuralNetwork::init_random(const float mid, const float spread, std::mt19937 &rng) {
  std::uniform_real_distribution<float> distribution(mid - spread, mid + spread);

  for (auto l_it = std::size_t{0u}; l_it < weights_.size(); l_it++) {
    for (auto n_it = std::size_t{0u}; n_it < weights_[l_it].size(); n_it++) {
      for (auto &weight : weights_[l_it][n_it]) {
        weight = distribution(rng);
      }
      biases_[l_it][n_it] = distribution(rng);
    }
  }
}

void NeuralNetwork::set_input(const std::size_t index, const float value) {
  if (index >= inputs_.size()) {
    throw std::out_of_range{"NeuralNetwork::set_input: index out of range"};
  }
  inputs_[index] = value;
}

const std::vector<float> &NeuralNetwork::get_output() const { return activations_.back(); }

void NeuralNetwork::feed_forward() {
  for (auto l_it = std::size_t{0u}; l_it < weights_.size(); l_it++) {
    const auto &layer_inputs = l_it == 0u ? inputs_ : activations_[l_it - 1u];
    const auto is_output_layer = l_it + 1u == weights_.size();
    for (auto n_it = std::size_t{0u}; n_it < weights_[l_it].size(); n_it++) {
      auto sum = biases_[l_it][n_it];
      for (auto w_it = std::size_t{0u}; w_it < weights_[l_it][n_it].size(); w_it++) {
        sum += weights_[l_it][n_it][w_it] * layer_inputs[w_it];
      }
      activations_[l_it][n_it] = is_output_layer ? sum : hidden_activation(sum);
    }
  }
}

std::size_t NeuralNetwork::parameter_count() const {
  auto count = std::size_t{0u};
  for (auto l_it = std::size_t{0u}; l_it < weights_.size(); l_it++) {
    for (const auto &weights : weights_[l_it]) {
      count += weights.size();
    }
    count += biases_[l_it].size();
  }
  return count;
}

std::vector<float> NeuralNetwork::parameters() const {
  auto result = std::vector<float>{};
  result.reserve(parameter_count());
  for (auto l_it = std::size_t{0u}; l_it < weights_.size(); l_it++) {
    for (auto n_it = std::size_t{0u}; n_it < weights_[l_it].size(); n_it++) {
      result.insert(result.end(), weights_[l_it][n_it].begin(), weights_[l_it][n_it].end());
      result.push_back(biases_[l_it][n_it]);
    }
  }
  return result;
}

void NeuralNetwork::set_parameters(std::span<const float> parameters) {
  if (parameters.size() != parameter_count()) {
    throw std::invalid_argument{"NeuralNetwork::set_parameters: wrong number of parameters"};
  }
  auto it = parameters.begin();
  for (auto l_it = std::size_t{0u}; l_it < weights_.size(); l_it++) {
    for (auto n_it = std::size_t{0u}; n_it < weights_[l_it].size(); n_it++) {
      for (auto &weight : weights_[l_it][n_it]) {
        weight = *it++;
      }
      biases_[l_it][n_it] = *it++;
    }
  }
}
} // namespace ai
