#include "evolution_trainer.hpp"

#include <algorithm>
#include <format>
#include <numeric>

namespace ai::pong {
EvolutionTrainer::EvolutionTrainer(const std::uint32_t seed, const EvolutionTrainerSettings &settings)
    : settings_{settings}
    , champion_{input_count, {settings.hidden_neurons, action_count}} {
  reset(seed);
}

std::string_view EvolutionTrainer::name() const { return "Neuroevolution"; }

void EvolutionTrainer::reset(const std::uint32_t seed) {
  rng_.seed(seed);
  networks_.clear();
  for (auto i = std::size_t{0u}; i < settings_.population; i++) {
    networks_.emplace_back(input_count, std::vector<std::size_t>{settings_.hidden_neurons, action_count});
    networks_.back().init_random(0.0f, 1.0f, rng_);
  }
  champion_ = networks_.front();
  generation_ = 0u;
  last_best_fitness_ = 0.0f;
  last_mean_fitness_ = 0.0f;
  best_fitness_ever_ = 0.0f;
  chart_ = {
      ChartSeries{   "best", {}},
      ChartSeries{"average", {}}
  };
  start_generation();
}

void EvolutionTrainer::train(const std::size_t steps) {
  for (auto s = std::size_t{0u}; s < steps; s++) {
    auto anyone_playing = false;
    for (auto i = std::size_t{0u}; i < networks_.size(); i++) {
      if (!playing_[i]) {
        continue;
      }
      const auto result = games_[i].step(decide(networks_[i], games_[i]));
      if (result.bottom_hit) {
        hits_[i]++;
      } else if (result.bottom_miss) {
        misses_[i]++;
        games_[i].serve(serve_rngs_[i]);
      }
      playing_[i] = misses_[i] < settings_.max_misses && hits_[i] < settings_.max_hits;
      anyone_playing = anyone_playing || playing_[i];
    }
    generation_steps_++;
    if (!anyone_playing || generation_steps_ >= settings_.max_steps) {
      finish_generation();
    }
  }
}

Action EvolutionTrainer::act(const PongEnv &env) const { return decide(champion_, env); }

std::span<const PongEnv> EvolutionTrainer::games() const { return games_; }

std::size_t EvolutionTrainer::best_game() const {
  return static_cast<std::size_t>(std::max_element(hits_.begin(), hits_.end()) - hits_.begin());
}

std::vector<std::string> EvolutionTrainer::stats() const {
  const auto playing = std::count(playing_.begin(), playing_.end(), true);
  return {
      std::format("generation {}", generation_),
      std::format("playing {} of {}", playing, networks_.size()),
      std::format("hits now: best {}", hits_.empty() ? 0 : *std::max_element(hits_.begin(), hits_.end())),
      std::format("last gen: best {:.0f}, avg {:.1f}", last_best_fitness_, last_mean_fitness_),
      std::format("best ever {:.0f}", best_fitness_ever_),
  };
}

std::span<const ChartSeries> EvolutionTrainer::chart() const { return chart_; }

std::size_t EvolutionTrainer::generation() const { return generation_; }

float EvolutionTrainer::last_best_fitness() const { return last_best_fitness_; }

Action EvolutionTrainer::decide(NeuralNetwork &network, const PongEnv &env) {
  const auto ball = env.ball_position();
  const auto velocity = env.ball_velocity() / PongEnv::max_ball_speed;
  const auto paddle = env.bottom_paddle();

  // Inputs are centred around zero, roughly in [-1, 1]: small networks learn much easier that way.
  network.set_input(0u, (paddle - 0.5f) * 2.0f);
  network.set_input(1u, (ball.x - 0.5f) * 2.0f);
  network.set_input(2u, (ball.y - 0.5f) * 2.0f);
  network.set_input(3u, velocity.x);
  network.set_input(4u, velocity.y);
  network.set_input(5u, (ball.x - paddle) * 4.0f);
  network.feed_forward();

  const auto &output = network.get_output();
  return static_cast<Action>(std::max_element(output.begin(), output.end()) - output.begin());
}

void EvolutionTrainer::start_generation() {
  // Every network gets exactly the same serves, so the comparison between them is fair.
  serve_seed_ = static_cast<std::uint32_t>(rng_());
  games_.assign(networks_.size(), PongEnv{});
  serve_rngs_.assign(networks_.size(), std::mt19937{serve_seed_});
  for (auto i = std::size_t{0u}; i < networks_.size(); i++) {
    games_[i].serve(serve_rngs_[i]);
  }
  hits_.assign(networks_.size(), 0);
  misses_.assign(networks_.size(), 0);
  playing_.assign(networks_.size(), true);
  generation_steps_ = 0u;
}

void EvolutionTrainer::finish_generation() {
  auto fitness = std::vector<float>(networks_.size());
  std::transform(hits_.begin(), hits_.end(), fitness.begin(), [](const int hits) { return static_cast<float>(hits); });

  const auto best = static_cast<std::size_t>(std::max_element(fitness.begin(), fitness.end()) - fitness.begin());
  last_best_fitness_ = fitness[best];
  last_mean_fitness_ = std::accumulate(fitness.begin(), fitness.end(), 0.0f) / static_cast<float>(fitness.size());
  if (last_best_fitness_ >= best_fitness_ever_) {
    best_fitness_ever_ = last_best_fitness_;
    champion_ = networks_[best];
  }
  chart_[0].push(last_best_fitness_);
  chart_[1].push(last_mean_fitness_);

  auto genomes = std::vector<Genome>{};
  genomes.reserve(networks_.size());
  for (const auto &network : networks_) {
    genomes.push_back(network.parameters());
  }
  const auto children = next_generation(genomes, fitness, settings_.evolution, rng_);
  for (auto i = std::size_t{0u}; i < networks_.size(); i++) {
    networks_[i].set_parameters(children[i]);
  }

  generation_++;
  start_generation();
}
} // namespace ai::pong
