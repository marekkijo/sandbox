#pragma once

#include "shape.hpp"

#include <glm/glm.hpp>

#include <cstddef>
#include <random>
#include <vector>

namespace retro {
/**
 * @brief Snowflakes that fall, drift sideways and tumble at random.
 *
 * It moves in the steps of the timer of the programs (see tick_seconds), so the snow falls as it did; between two
 * steps the snowflakes are drawn part of the way, which keeps them smooth at any frame rate.
 */
class Snowfall {
public:
  /**
   * @param half_size The snow falls over a square from -half_size to half_size in X and Z.
   * @param top The height at which snowflakes appear.
   * @param bottom The height below which they are removed.
   */
  Snowfall(const float half_size, const float top, const float bottom);

  /**
   * @brief Moves the snow on. New snowflakes appear only while falling is true.
   */
  void advance(const float seconds, const bool falling);

  /**
   * @brief Runs the given number of timer steps at once, to start with snow already in the air.
   */
  void run_ticks(const int count, const bool falling);

  void clear();

  std::size_t size() const;

  /**
   * @brief Fills the list with one instance per snowflake.
   * @param size The radius of a snowflake, for a shape of radius 1.
   */
  void instances(std::vector<Instance> &instances, const float size) const;

private:
  enum class Drift {
    None,
    Left,
    Right,
    Back,
    Front
  };

  struct State {
    glm::vec3 position{};
    glm::vec3 rotation{}; // degrees around X, then Y, then Z
  };

  struct Flake {
    State now{};
    State before{};
    Drift drift{Drift::None};
  };

  void tick(const bool falling);
  void move(Flake &flake);
  void add_flakes();
  int random(const int count);

  float half_size_{};
  float top_{};
  float bottom_{};
  std::vector<Flake> flakes_{};
  float pending_seconds_{};
  std::minstd_rand generator_{std::random_device{}()};
};
} // namespace retro
