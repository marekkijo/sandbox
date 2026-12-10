#include "q_table.hpp"

#include <algorithm>
#include <stdexcept>

namespace ai {
QTable::QTable(const std::size_t states, const std::size_t actions)
    : states_{states}
    , actions_{actions}
    , values_(states * actions, 0.0f)
    , visited_(states, false) {
  if (states == 0u || actions == 0u) {
    throw std::invalid_argument{"QTable: states and actions must not be zero"};
  }
}

std::size_t QTable::states() const { return states_; }

std::size_t QTable::actions() const { return actions_; }

float QTable::value(const std::size_t state, const std::size_t action) const {
  return values_.at(state * actions_ + action);
}

float QTable::max_value(const std::size_t state) const {
  const auto row = values_.begin() + static_cast<std::ptrdiff_t>(state * actions_);
  return *std::max_element(row, row + static_cast<std::ptrdiff_t>(actions_));
}

std::size_t QTable::best_action(const std::size_t state) const {
  const auto row = values_.begin() + static_cast<std::ptrdiff_t>(state * actions_);
  return static_cast<std::size_t>(std::max_element(row, row + static_cast<std::ptrdiff_t>(actions_)) - row);
}

std::size_t QTable::epsilon_greedy_action(const std::size_t state, const float epsilon, std::mt19937 &rng) const {
  if (std::uniform_real_distribution<float>{0.0f, 1.0f}(rng) < epsilon) {
    return std::uniform_int_distribution<std::size_t>{0u, actions_ - 1u}(rng);
  }
  return best_action(state);
}

void QTable::update(const std::size_t state,
                    const std::size_t action,
                    const float reward,
                    const std::size_t next_state,
                    const bool terminal,
                    const float alpha,
                    const float gamma) {
  const auto target = terminal ? reward : reward + gamma * max_value(next_state);
  auto &q = values_.at(state * actions_ + action);
  q += alpha * (target - q);
  visited_[state] = true;
}

float QTable::visited_fraction() const {
  return static_cast<float>(std::count(visited_.begin(), visited_.end(), true)) / static_cast<float>(states_);
}

void QTable::reset() {
  std::fill(values_.begin(), values_.end(), 0.0f);
  std::fill(visited_.begin(), visited_.end(), false);
}
} // namespace ai
