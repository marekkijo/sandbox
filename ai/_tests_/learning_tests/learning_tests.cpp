#include "ai_common/evolution.hpp"
#include "ai_common/neural_network.hpp"
#include "ai_common/q_table.hpp"
#include "core/evolution_trainer.hpp"
#include "core/pong_env.hpp"
#include "core/q_learning_trainer.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <random>

namespace {
using ai::pong::Action;
using ai::pong::PongEnv;

Action follow_ball(const PongEnv &env) {
  const auto dx = env.ball_position().x - env.bottom_paddle();
  if (std::abs(dx) < PongEnv::paddle_speed * PongEnv::time_step) {
    return Action::Stay;
  }
  return dx < 0.0f ? Action::Left : Action::Right;
}

TEST(PongEnvTest, PaddleFollowingTheBallNeverMisses) {
  auto rng = std::mt19937{7u};
  auto env = PongEnv{};
  env.serve(rng);
  auto hits = 0;
  for (auto step = 0; step < 120 * 120; step++) {
    const auto result = env.step(follow_ball(env));
    ASSERT_FALSE(result.bottom_miss);
    hits += result.bottom_hit ? 1 : 0;
    ASSERT_GE(env.ball_position().x, 0.0f);
    ASSERT_LE(env.ball_position().x, 1.0f);
  }
  EXPECT_GT(hits, 20);
}

TEST(PongEnvTest, StandingStillEventuallyMisses) {
  auto rng = std::mt19937{7u};
  auto env = PongEnv{};
  env.serve(rng);
  auto missed = false;
  for (auto step = 0; step < 120 * 60 && !missed; step++) {
    missed = env.step(Action::Stay).bottom_miss;
  }
  EXPECT_TRUE(missed);
}

TEST(PongEnvTest, TopMissCountsOnlyWithTwoPlayers) {
  auto rng = std::mt19937{3u};
  auto env = PongEnv{true};
  env.serve(rng, false);
  auto top_missed = false;
  for (auto step = 0; step < 120 * 10 && !top_missed; step++) {
    env.steer_top_paddle_to(env.ball_position().x < 0.5f ? 1.0f : 0.0f); // run away from the ball
    top_missed = env.step(follow_ball(env)).top_miss;
  }
  EXPECT_TRUE(top_missed);
}

TEST(QTableTest, UpdateMovesTowardsTarget) {
  auto table = ai::QTable{2u, 2u};
  table.update(0u, 1u, 1.0f, 1u, true, 0.5f, 0.9f);
  EXPECT_FLOAT_EQ(table.value(0u, 1u), 0.5f);
  EXPECT_EQ(table.best_action(0u), 1u);

  // Not terminal: the target includes the discounted best value of the next state.
  table.update(1u, 0u, 0.0f, 0u, false, 1.0f, 0.9f);
  EXPECT_FLOAT_EQ(table.value(1u, 0u), 0.45f);
  EXPECT_FLOAT_EQ(table.visited_fraction(), 1.0f);
}

TEST(QTableTest, ZeroEpsilonIsGreedy) {
  auto table = ai::QTable{1u, 3u};
  table.update(0u, 2u, 1.0f, 0u, true, 1.0f, 0.9f);
  auto rng = std::mt19937{1u};
  for (auto i = 0; i < 100; i++) {
    EXPECT_EQ(table.epsilon_greedy_action(0u, 0.0f, rng), 2u);
  }
}

TEST(NeuralNetworkTest, ParametersRoundTrip) {
  auto rng = std::mt19937{1u};
  auto network = ai::NeuralNetwork{
      3u,
      {4u, 2u}
  };
  EXPECT_EQ(network.parameter_count(), 3u * 4u + 4u + 4u * 2u + 2u);
  network.init_random(0.0f, 1.0f, rng);

  auto copy = ai::NeuralNetwork{
      3u,
      {4u, 2u}
  };
  copy.set_parameters(network.parameters());
  for (auto i = std::size_t{0u}; i < 3u; i++) {
    network.set_input(i, 0.3f * static_cast<float>(i));
    copy.set_input(i, 0.3f * static_cast<float>(i));
  }
  network.feed_forward();
  copy.feed_forward();
  EXPECT_EQ(network.get_output(), copy.get_output());
}

TEST(EvolutionTest, ElitesSurviveUnchanged) {
  auto rng = std::mt19937{1u};
  const auto population = std::vector<ai::Genome>{{0.0f}, {1.0f}, {2.0f}, {3.0f}, {4.0f}};
  const auto fitness = std::vector<float>{0.0f, 10.0f, 2.0f, 30.0f, 4.0f};
  const auto next = ai::next_generation(population, fitness, {2u, 2u, 1.0f, 0.1f}, rng);
  ASSERT_EQ(next.size(), population.size());
  EXPECT_EQ(next[0], ai::Genome{3.0f});
  EXPECT_EQ(next[1], ai::Genome{1.0f});
}

TEST(QLearningTrainerTest, LearnsToHitTheBall) {
  auto trainer = ai::pong::QLearningTrainer{1u};
  trainer.train(120u * 60u * 300u); // 300 minutes of game time
  EXPECT_GT(trainer.recent_hits(), 10.0f);
}

TEST(EvolutionTrainerTest, LearnsToHitTheBall) {
  auto trainer = ai::pong::EvolutionTrainer{1u};
  while (trainer.generation() < 60u) {
    trainer.train(1000u);
  }
  EXPECT_GT(trainer.last_best_fitness(), 10.0f);
}
} // namespace
