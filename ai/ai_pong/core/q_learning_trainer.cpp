#include "q_learning_trainer.hpp"

#include <algorithm>
#include <cmath>
#include <format>

namespace ai::pong {
namespace {
std::size_t bin(const float value, const std::size_t bins) {
  const auto index = static_cast<int>(std::floor(value * static_cast<float>(bins)));
  return static_cast<std::size_t>(std::clamp(index, 0, static_cast<int>(bins) - 1));
}
} // namespace

QLearningTrainer::QLearningTrainer(const std::uint32_t seed, const QLearningSettings &settings)
    : settings_{settings} {
  reset(seed);
}

std::size_t QLearningTrainer::state_of(const PongEnv &env) {
  const auto ball = env.ball_position();
  const auto velocity = env.ball_velocity();

  const auto x = bin(ball.x, x_bins);
  const auto y = bin(ball.y, y_bins);
  const auto direction = (velocity.x > 0.0f ? 2u : 0u) + (velocity.y > 0.0f ? 1u : 0u);
  const auto relative_x = static_cast<std::size_t>(
      std::upper_bound(relative_x_edges.begin(), relative_x_edges.end(), ball.x - env.bottom_paddle()) -
      relative_x_edges.begin());

  return ((x * y_bins + y) * direction_bins + direction) * relative_x_bins + relative_x;
}

std::string_view QLearningTrainer::name() const { return "Q-learning"; }

void QLearningTrainer::reset(const std::uint32_t seed) {
  rng_.seed(seed);
  table_.reset();
  env_ = PongEnv{};
  env_.serve(rng_);
  state_ = state_of(env_);
  epsilon_ = settings_.epsilon_start;
  episodes_ = 0u;
  steps_ = 0u;
  episode_hits_ = 0;
  best_episode_hits_ = 0;
  recent_.clear();
  recent_sum_ = 0;
  chart_ = {
      ChartSeries{"average hits", {}}
  };
}

void QLearningTrainer::train(const std::size_t steps) {
  for (auto i = std::size_t{0u}; i < steps; i++) {
    // 1. Pick an action: sometimes random (to discover), usually the best one known so far.
    const auto action = table_.epsilon_greedy_action(state_, epsilon_, rng_);

    // 2. Let the game react and turn what happened into a reward.
    const auto result = env_.step(static_cast<Action>(action));
    auto reward = 0.0f;
    if (result.bottom_hit) {
      reward = 1.0f;
      episode_hits_++;
    } else if (result.bottom_miss) {
      reward = -1.0f;
    } else if (env_.ball_velocity().y > 0.0f) {
      reward = -settings_.distance_penalty * std::abs(env_.ball_position().x - env_.bottom_paddle());
    }

    // 3. Learn: move Q(state, action) towards reward + discounted value of the next state.
    const auto next_state = state_of(env_);
    table_.update(state_, action, reward, next_state, result.bottom_miss, settings_.alpha, settings_.gamma);
    state_ = next_state;
    steps_++;

    if (result.bottom_miss || episode_hits_ >= settings_.max_hits) {
      finish_episode();
    }
  }
}

Action QLearningTrainer::act(const PongEnv &env) const {
  return static_cast<Action>(table_.best_action(state_of(env)));
}

std::span<const PongEnv> QLearningTrainer::games() const { return {&env_, 1u}; }

std::size_t QLearningTrainer::best_game() const { return 0u; }

std::vector<std::string> QLearningTrainer::stats() const {
  return {
      std::format("episode {}", episodes_),
      std::format("hits now {}, best {}", episode_hits_, best_episode_hits_),
      std::format("avg hits (last {}) {:.1f}", recent_window, recent_hits()),
      std::format("exploration {:.0f}%", epsilon_ * 100.0f),
      std::format("states seen {:.0f}%", table_.visited_fraction() * 100.0f),
  };
}

std::span<const ChartSeries> QLearningTrainer::chart() const { return chart_; }

std::size_t QLearningTrainer::episodes() const { return episodes_; }

float QLearningTrainer::epsilon() const { return epsilon_; }

float QLearningTrainer::recent_hits() const {
  return recent_.empty() ? 0.0f : static_cast<float>(recent_sum_) / static_cast<float>(recent_.size());
}

void QLearningTrainer::finish_episode() {
  episodes_++;
  best_episode_hits_ = std::max(best_episode_hits_, episode_hits_);
  recent_.push_back(episode_hits_);
  recent_sum_ += episode_hits_;
  if (recent_.size() > recent_window) {
    recent_sum_ -= recent_.front();
    recent_.pop_front();
  }
  if (episodes_ % 10u == 0u) {
    chart_[0].push(recent_hits());
  }

  epsilon_ = std::max(settings_.epsilon_min, epsilon_ * settings_.epsilon_decay);
  episode_hits_ = 0;
  env_.serve(rng_);
  state_ = state_of(env_);
}
} // namespace ai::pong
