#include "som.hpp"

#include <glm/gtc/constants.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <numeric>
#include <string_view>

namespace tsp {
namespace {
// The letters of the Letters layout, 5 by 5.
constexpr std::array<std::string_view, 5> letters = {
    "##### ##### #### ",
    "  #   #     #   #",
    "  #   ##### #### ",
    "  #       # #    ",
    "  #   ##### #    ",
};

float distance(const glm::vec3 &a, const glm::vec3 &b, const bool sphere) {
  if (sphere) {
    return std::acos(std::clamp(glm::dot(a, b), -1.0f, 1.0f));
  }
  return glm::length(a - b);
}

glm::vec3 on_sphere(std::mt19937 &random) {
  auto normal = std::normal_distribution<float>{0.0f, 1.0f};
  return glm::normalize(glm::vec3{normal(random), normal(random), normal(random)} + glm::vec3{1e-6f});
}
} // namespace

std::vector<glm::vec3> make_cities(const Layout layout, const int count, const bool sphere, std::mt19937 &random) {
  auto uniform = std::uniform_real_distribution<float>{-1.0f, 1.0f};
  auto normal = std::normal_distribution<float>{0.0f, 1.0f};
  auto cities = std::vector<glm::vec3>{};
  const auto n = std::max(count, 3);

  // On the sphere a layout is drawn on the plane and wrapped around it, except Random, which covers it evenly.
  switch (layout) {
  case Layout::Random:
    for (auto i = 0; i < n; ++i) {
      cities.push_back(sphere ? on_sphere(random) : glm::vec3{uniform(random), uniform(random), 0.0f} * 0.95f);
    }
    return cities;
  case Layout::Clusters: {
    const auto groups = std::max(2, n / 25);
    auto centers = std::vector<glm::vec2>{};
    for (auto g = 0; g < groups; ++g) {
      centers.emplace_back(uniform(random) * 0.75f, uniform(random) * 0.75f);
    }
    for (auto i = 0; i < n; ++i) {
      const auto &center = centers[static_cast<std::size_t>(i % groups)];
      cities.emplace_back(glm::clamp(center + glm::vec2{normal(random), normal(random)} * 0.08f, -0.95f, 0.95f), 0.0f);
    }
    break;
  }
  case Layout::Circle:
    for (auto i = 0; i < n; ++i) {
      const auto angle = glm::two_pi<float>() * static_cast<float>(i) / static_cast<float>(n);
      const auto r = 0.8f + 0.05f * normal(random);
      cities.emplace_back(r * std::cos(angle), r * std::sin(angle), 0.0f);
    }
    break;
  case Layout::Grid: {
    const auto side = std::max(2, static_cast<int>(std::ceil(std::sqrt(static_cast<float>(n)))));
    for (auto i = 0; i < side * side && static_cast<int>(cities.size()) < n; ++i) {
      const auto x = static_cast<float>(i % side) / static_cast<float>(side - 1) * 1.8f - 0.9f;
      const auto y = static_cast<float>(i / side) / static_cast<float>(side - 1) * 1.8f - 0.9f;
      cities.emplace_back(x, y, 0.0f);
    }
    break;
  }
  case Layout::Letters: {
    const auto rows = static_cast<int>(letters.size());
    const auto columns = static_cast<int>(letters[0].size());
    auto cell = std::uniform_int_distribution<int>{0, rows * columns - 1};
    auto inside = std::uniform_real_distribution<float>{0.0f, 1.0f};
    while (static_cast<int>(cities.size()) < n) {
      const auto c = cell(random);
      const auto row = c / columns;
      const auto column = c % columns;
      if (letters[static_cast<std::size_t>(row)][static_cast<std::size_t>(column)] != '#') {
        continue;
      }
      const auto size = 1.8f / static_cast<float>(columns);
      cities.emplace_back((static_cast<float>(column) + inside(random)) * size - 0.9f,
                          (static_cast<float>(rows) / 2.0f - static_cast<float>(row) - inside(random)) * size,
                          0.0f);
    }
    break;
  }
  }
  if (sphere) {
    for (auto &city : cities) {
      // Longitude and latitude from the plane.
      const auto longitude = city.x * glm::pi<float>();
      const auto latitude = city.y * glm::half_pi<float>() * 0.9f;
      city = {std::cos(latitude) * std::sin(longitude), std::sin(latitude), std::cos(latitude) * std::cos(longitude)};
    }
  }
  return cities;
}

float tour_length(const std::vector<glm::vec3> &cities, const std::vector<int> &order, const bool sphere) {
  if (order.size() < 2) {
    return 0.0f;
  }
  auto length = 0.0f;
  for (std::size_t i = 0; i < order.size(); ++i) {
    length += distance(cities[static_cast<std::size_t>(order[i])],
                       cities[static_cast<std::size_t>(order[(i + 1) % order.size()])],
                       sphere);
  }
  return length;
}

std::vector<int> nearest_neighbour_two_opt(const std::vector<glm::vec3> &cities, const bool sphere) {
  const auto n = static_cast<int>(cities.size());
  auto order = std::vector<int>{};
  if (n == 0) {
    return order;
  }
  auto visited = std::vector<bool>(static_cast<std::size_t>(n), false);
  order.push_back(0);
  visited[0] = true;
  for (auto k = 1; k < n; ++k) {
    const auto &last = cities[static_cast<std::size_t>(order.back())];
    auto best = -1;
    auto best_distance = std::numeric_limits<float>::max();
    for (auto i = 0; i < n; ++i) {
      if (!visited[static_cast<std::size_t>(i)]) {
        const auto d = distance(last, cities[static_cast<std::size_t>(i)], sphere);
        if (d < best_distance) {
          best_distance = d;
          best = i;
        }
      }
    }
    visited[static_cast<std::size_t>(best)] = true;
    order.push_back(best);
  }

  // 2-opt: reverse a stretch of the tour whenever that makes two edges shorter, until nothing improves.
  const auto at = [&](const int i) { return cities[static_cast<std::size_t>(order[static_cast<std::size_t>(i % n)])]; };
  auto improved = true;
  auto passes = 0;
  while (improved && passes < 50) {
    improved = false;
    ++passes;
    for (auto i = 0; i < n - 1; ++i) {
      for (auto j = i + 2; j < n; ++j) {
        if (i == 0 && j == n - 1) {
          continue;
        }
        const auto before = distance(at(i), at(i + 1), sphere) + distance(at(j), at(j + 1), sphere);
        const auto after = distance(at(i), at(j), sphere) + distance(at(i + 1), at(j + 1), sphere);
        if (after < before - 1e-6f) {
          std::reverse(order.begin() + i + 1, order.begin() + j + 1);
          improved = true;
        }
      }
    }
  }
  return order;
}

void Som::reset(const std::vector<glm::vec3> &cities, const SomParameters &parameters, const bool sphere) {
  const auto count = std::max(8, static_cast<int>(static_cast<float>(cities.size()) * parameters.neurons_per_city));
  neurons_.resize(static_cast<std::size_t>(count));
  // A small ring around the middle of the cities.
  auto center = glm::vec3{};
  for (const auto &city : cities) {
    center += city;
  }
  center /= static_cast<float>(std::max<std::size_t>(cities.size(), 1));
  if (sphere) {
    center = glm::length(center) > 1e-3f ? glm::normalize(center) : glm::vec3{0.0f, 0.0f, 1.0f};
  }
  const auto helper = std::abs(center.y) < 0.9f ? glm::vec3{0.0f, 1.0f, 0.0f} : glm::vec3{1.0f, 0.0f, 0.0f};
  const auto u = sphere ? glm::normalize(glm::cross(center, helper)) : glm::vec3{1.0f, 0.0f, 0.0f};
  const auto v = sphere ? glm::cross(center, u) : glm::vec3{0.0f, 1.0f, 0.0f};
  for (auto i = 0; i < count; ++i) {
    const auto angle = glm::two_pi<float>() * static_cast<float>(i) / static_cast<float>(count);
    auto neuron = center + 0.1f * (std::cos(angle) * u + std::sin(angle) * v);
    neurons_[static_cast<std::size_t>(i)] = sphere ? glm::normalize(neuron) : neuron;
  }
  learning_rate_ = parameters.learning_rate;
  radius_ = std::max(1.0f, parameters.radius * static_cast<float>(count));
  iterations_ = 0;
  last_city_ = -1;
  last_winner_ = -1;
}

bool Som::step(const std::vector<glm::vec3> &cities, const SomParameters &parameters, const bool sphere) {
  if (cities.empty() || neurons_.empty() || settled()) {
    return false;
  }
  const auto city_index = std::uniform_int_distribution<int>{0, static_cast<int>(cities.size()) - 1}(random_);
  const auto &city = cities[static_cast<std::size_t>(city_index)];
  const auto win = winner(city);
  const auto count = static_cast<int>(neurons_.size());

  // The neighbours along the ring, as far as three radii, pulled by a gaussian of their distance on it.
  const auto reach = std::min(count / 2, static_cast<int>(std::ceil(radius_ * 3.0f)));
  for (auto offset = -reach; offset <= reach; ++offset) {
    const auto index = ((win + offset) % count + count) % count;
    const auto d = static_cast<float>(offset);
    const auto influence = std::exp(-d * d / (2.0f * radius_ * radius_));
    auto &neuron = neurons_[static_cast<std::size_t>(index)];
    neuron += learning_rate_ * influence * (city - neuron);
    if (sphere) {
      neuron = glm::normalize(neuron);
    }
  }

  learning_rate_ *= parameters.learning_decay;
  radius_ *= parameters.radius_decay;
  ++iterations_;
  last_city_ = city_index;
  last_winner_ = win;
  return true;
}

int Som::winner(const glm::vec3 &point) const {
  auto best = 0;
  auto best_distance = std::numeric_limits<float>::max();
  for (std::size_t i = 0; i < neurons_.size(); ++i) {
    const auto d = glm::dot(neurons_[i] - point, neurons_[i] - point);
    if (d < best_distance) {
      best_distance = d;
      best = static_cast<int>(i);
    }
  }
  return best;
}

std::vector<int> Som::tour(const std::vector<glm::vec3> &cities) const {
  auto keyed = std::vector<std::pair<int, int>>{};
  for (std::size_t i = 0; i < cities.size(); ++i) {
    keyed.emplace_back(winner(cities[i]), static_cast<int>(i));
  }
  std::ranges::sort(keyed);
  auto order = std::vector<int>{};
  for (const auto &[neuron, city] : keyed) {
    order.push_back(city);
  }
  return order;
}

const std::vector<glm::vec3> &Som::neurons() const { return neurons_; }

float Som::learning_rate() const { return learning_rate_; }

float Som::radius() const { return radius_; }

int Som::iterations() const { return iterations_; }

int Som::last_city() const { return last_city_; }

int Som::last_winner() const { return last_winner_; }

bool Som::settled() const { return radius_ < 0.5f || learning_rate_ < 1e-3f; }
} // namespace tsp
