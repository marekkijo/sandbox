#include "snowfall.hpp"

#include "tick.hpp"

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>

namespace retro {
namespace {
constexpr auto grid_cells = 40;         // a new snowflake can appear at each point of a grid over the square
constexpr auto chance_per_point = 2000; // one in this many, per tick
constexpr auto max_ticks_per_frame = 5;
constexpr auto slow = 0.125f;
constexpr auto fast = 0.25f;
constexpr auto tumble_degrees = 3.0f;
} // namespace

Snowfall::Snowfall(const float half_size, const float top, const float bottom)
    : half_size_{half_size}
    , top_{top}
    , bottom_{bottom} {}

void Snowfall::advance(const float seconds, const bool falling) {
  pending_seconds_ += seconds;
  auto ticks = 0;
  while (pending_seconds_ >= tick_seconds) {
    pending_seconds_ -= tick_seconds;
    if (ticks++ < max_ticks_per_frame) {
      tick(falling);
    }
  }
}

void Snowfall::run_ticks(const int count, const bool falling) {
  for (auto index = 0; index < count; ++index) {
    tick(falling);
  }
}

void Snowfall::clear() { flakes_.clear(); }

std::size_t Snowfall::size() const { return flakes_.size(); }

void Snowfall::instances(std::vector<Instance> &instances, const float size) const {
  const auto part = pending_seconds_ / tick_seconds;
  instances.clear();
  instances.reserve(flakes_.size());
  for (const auto &flake : flakes_) {
    const auto position = glm::mix(flake.before.position, flake.now.position, part);
    const auto rotation = glm::mix(flake.before.rotation, flake.now.rotation, part);
    auto transform = glm::translate(glm::mat4{1.0f}, position);
    transform = glm::rotate(transform, glm::radians(rotation.x), glm::vec3{1.0f, 0.0f, 0.0f});
    transform = glm::rotate(transform, glm::radians(rotation.y), glm::vec3{0.0f, 1.0f, 0.0f});
    transform = glm::rotate(transform, glm::radians(rotation.z), glm::vec3{0.0f, 0.0f, 1.0f});
    transform = glm::scale(transform, glm::vec3{size});
    instances.push_back({transform, glm::vec4{1.0f}});
  }
}

void Snowfall::tick(const bool falling) {
  for (auto &flake : flakes_) {
    flake.before = flake.now;
    move(flake);
  }
  std::erase_if(flakes_, [this](const Flake &flake) { return flake.now.position.y < bottom_; });
  if (falling) {
    add_flakes();
  }
}

void Snowfall::move(Flake &flake) {
  auto &position = flake.now.position;
  if (flake.drift == Drift::None) {
    // Mostly straight down; now and then it starts to drift to one of the four sides.
    switch (random(8)) {
    case 0:
      position.x -= slow;
      flake.drift = Drift::Left;
      break;
    case 1:
      position.x += slow;
      flake.drift = Drift::Right;
      break;
    case 2:
      position.z -= slow;
      flake.drift = Drift::Back;
      break;
    case 3:
      position.z += slow;
      flake.drift = Drift::Front;
      break;
    default:
      break;
    }
    position.y -= fast;
  } else {
    // Sideways and slowly down, until (one time in five) it goes back to falling straight.
    const auto keeps_drifting = random(5) != 0;
    const auto sideways = keeps_drifting ? fast : slow;
    switch (flake.drift) {
    case Drift::Left:
      position.x -= sideways;
      break;
    case Drift::Right:
      position.x += sideways;
      break;
    case Drift::Back:
      position.z -= sideways;
      break;
    default:
      position.z += sideways;
      break;
    }
    position.y -= keeps_drifting ? slow : fast;
    if (!keeps_drifting) {
      flake.drift = Drift::None;
    }
  }

  // One time in seven it keeps its orientation; otherwise it tumbles a little around one axis.
  const auto tumble = random(7);
  if (tumble != 0) {
    const auto axis = (tumble - 1) / 2;
    flake.now.rotation[axis] += tumble % 2 == 1 ? tumble_degrees : -tumble_degrees;
  }
}

void Snowfall::add_flakes() {
  const auto cell = 2.0f * half_size_ / static_cast<float>(grid_cells);
  for (auto row = 0; row <= grid_cells; ++row) {
    for (auto column = 0; column <= grid_cells; ++column) {
      if (random(chance_per_point) != 0) {
        continue;
      }
      auto flake = Flake{};
      flake.now.position = {-half_size_ + static_cast<float>(column) * cell,
                            top_,
                            -half_size_ + static_cast<float>(row) * cell};
      flake.before = flake.now;
      flakes_.push_back(flake);
    }
  }
}

int Snowfall::random(const int count) { return std::uniform_int_distribution<int>{0, count - 1}(generator_); }
} // namespace retro
