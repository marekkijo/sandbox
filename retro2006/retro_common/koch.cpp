#include "koch.hpp"

#include <glm/gtc/constants.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <random>

namespace retro {
namespace {
struct Builder {
  const std::vector<float> &spike_heights;
  std::vector<glm::vec2> spikes{}; // three points per spike: its foot, tip and other foot

  /** Puts a spike on the edge from start to end, and then on the four edges this makes, steps_left times in all. */
  void add_spikes(const glm::vec2 &start, const glm::vec2 &end, const int steps_left) {
    if (steps_left == 0) {
      return;
    }
    const auto step = steps_left - 1;
    const auto third = (end - start) / 3.0f;
    const auto first_foot = start + third;
    const auto second_foot = start + third * 2.0f;
    // As tall as a third of the edge is long (a little taller than the equilateral spike of the textbook).
    const auto outwards = glm::vec2{-third.y, third.x};
    const auto height = spike_heights.empty() ? 1.0f : spike_heights[static_cast<std::size_t>(step)];
    const auto tip = (first_foot + second_foot) / 2.0f + outwards * height;

    spikes.push_back(first_foot);
    spikes.push_back(tip);
    spikes.push_back(second_foot);

    add_spikes(start, first_foot, step);
    add_spikes(first_foot, tip, step);
    add_spikes(tip, second_foot, step);
    add_spikes(second_foot, end, step);
  }
};

void add_triangle(Vertices &vertices, const glm::vec2 &a, const glm::vec2 &b, const glm::vec2 &c) {
  const auto front = glm::vec3{0.0f, 0.0f, 1.0f};
  vertices.push_back({
      glm::vec3{a, 0.0f},
      front
  });
  vertices.push_back({
      glm::vec3{b, 0.0f},
      front
  });
  vertices.push_back({
      glm::vec3{c, 0.0f},
      front
  });
}
} // namespace

std::vector<float> random_spike_heights(const int steps) {
  static auto generator = std::mt19937{std::random_device{}()};
  auto tenths = std::uniform_int_distribution<int>{0, 20};
  auto heights = std::vector<float>(static_cast<std::size_t>(std::max(steps, 0)));
  for (auto &height : heights) {
    height = static_cast<float>(tenths(generator)) / 10.0f;
  }
  return heights;
}

Vertices make_koch_snowflake(const KochParameters &parameters, const bool two_sided) {
  const auto corners = std::max(parameters.corners, 2);
  const auto steps = std::max(parameters.steps, 0);
  auto spike_heights = parameters.spike_heights;
  if (!spike_heights.empty()) {
    spike_heights.resize(static_cast<std::size_t>(steps), 1.0f);
  }

  auto polygon = std::vector<glm::vec2>{};
  for (auto corner = 0; corner < corners; ++corner) {
    const auto angle = glm::two_pi<float>() * static_cast<float>(corner) / static_cast<float>(corners);
    polygon.emplace_back(std::sin(angle), std::cos(angle));
  }

  auto builder = Builder{spike_heights};
  for (auto corner = 0; corner < corners; ++corner) {
    builder.add_spikes(polygon[static_cast<std::size_t>(corner)],
                       polygon[static_cast<std::size_t>((corner + 1) % corners)],
                       steps);
  }

  auto vertices = Vertices{};
  // The polygon goes clockwise, so every triangle is turned around here to face +Z.
  for (auto corner = 0; corner < corners; ++corner) {
    add_triangle(vertices,
                 glm::vec2{0.0f},
                 polygon[static_cast<std::size_t>((corner + 1) % corners)],
                 polygon[static_cast<std::size_t>(corner)]);
  }
  for (auto spike = std::size_t{0}; spike + 2 < builder.spikes.size(); spike += 3) {
    add_triangle(vertices, builder.spikes[spike], builder.spikes[spike + 2], builder.spikes[spike + 1]);
  }

  if (two_sided) {
    // The same triangles turned half way around the Y axis.
    const auto front_size = vertices.size();
    vertices.reserve(front_size * 2);
    for (auto index = std::size_t{0}; index < front_size; ++index) {
      const auto &front = vertices[index];
      vertices.push_back({
          glm::vec3{-front.position.x, front.position.y,  0.0f},
          glm::vec3{             0.0f,             0.0f, -1.0f}
      });
    }
  }
  return vertices;
}
} // namespace retro
