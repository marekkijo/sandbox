#include "cloud.hpp"

#include <glm/gtc/constants.hpp>

#include <algorithm>
#include <cmath>
#include <numeric>
#include <random>

namespace clouds {
namespace {
float hash(const glm::ivec3 &p) {
  auto h = static_cast<std::uint32_t>(p.x) * 374761393u + static_cast<std::uint32_t>(p.y) * 668265263u +
           static_cast<std::uint32_t>(p.z) * 2147483647u;
  h = (h ^ (h >> 13)) * 1274126177u;
  return static_cast<float>((h ^ (h >> 16)) & 0xffffffu) / 16777215.0f;
}

// Value noise: random values at the corners of a grid, smoothly mixed in between.
float value_noise(const glm::vec3 &p) {
  const auto cell = glm::floor(p);
  const auto f = p - cell;
  const auto s = f * f * (3.0f - 2.0f * f);
  const auto c = glm::ivec3{cell};
  auto result = 0.0f;
  for (auto corner = 0; corner < 8; ++corner) {
    const auto offset = glm::ivec3{corner & 1, (corner >> 1) & 1, (corner >> 2) & 1};
    const auto weight = (offset.x ? s.x : 1.0f - s.x) * (offset.y ? s.y : 1.0f - s.y) * (offset.z ? s.z : 1.0f - s.z);
    result += weight * hash(c + offset);
  }
  return result;
}

float fbm(const glm::vec3 &p) {
  auto sum = 0.0f;
  auto amplitude = 0.5f;
  auto q = p;
  for (auto octave = 0; octave < 4; ++octave) {
    sum += amplitude * value_noise(q);
    q *= 2.03f;
    amplitude *= 0.5f;
  }
  return sum;
}
} // namespace

void Cloud::generate(const Distribution distribution, const int count, const float radius, const std::uint32_t seed) {
  radius_ = radius;
  auto random = std::mt19937{seed};
  auto uniform = std::uniform_real_distribution<float>{0.0f, 1.0f};
  auto normal = std::normal_distribution<float>{0.0f, 1.0f};
  const auto direction = [&]() {
    return glm::normalize(glm::vec3{normal(random), normal(random), normal(random)} + glm::vec3{1e-6f});
  };
  const auto in_sphere = [&]() { return direction() * std::cbrt(uniform(random)); };

  // The blobs of the cumulus: a big one in the middle, smaller ones around and on top.
  auto blobs = std::vector<glm::vec4>{
      {0.0f, 0.0f, 0.0f, 0.6f}
  };
  for (auto i = 0; i < 6; ++i) {
    const auto angle = glm::two_pi<float>() * static_cast<float>(i) / 6.0f + uniform(random);
    const auto r = 0.35f + 0.25f * uniform(random);
    blobs.emplace_back(std::cos(angle) * r * 1.2f,
                       0.1f * uniform(random),
                       std::sin(angle) * r * 0.7f,
                       0.3f + 0.15f * uniform(random));
  }
  blobs.emplace_back(0.1f, 0.4f, 0.0f, 0.4f);

  points_.clear();
  points_.reserve(static_cast<std::size_t>(count));
  auto attempts = 0;
  while (static_cast<int>(points_.size()) < count && attempts < count * 50) {
    ++attempts;
    auto p = glm::vec3{};
    switch (distribution) {
    case Distribution::Uniform:
      p = in_sphere();
      break;
    case Distribution::Centered:
      p = glm::vec3{normal(random), normal(random), normal(random)} * 0.4f;
      break;
    case Distribution::Cumulus: {
      const auto &blob = blobs[std::uniform_int_distribution<std::size_t>{0, blobs.size() - 1}(random)];
      p = glm::vec3{blob} + in_sphere() * blob.w;
      if (p.y < -0.25f) {
        continue; // the flat base
      }
      break;
    }
    case Distribution::Noise: {
      p = in_sphere();
      const auto falloff = 1.0f - glm::length(p);
      if (fbm(p * 2.5f + glm::vec3{static_cast<float>(seed % 97)}) + 0.35f * falloff < 0.55f) {
        continue;
      }
      break;
    }
    case Distribution::Shell:
      p = direction() * (0.75f + 0.25f * uniform(random));
      break;
    case Distribution::Flat:
      p = in_sphere() * glm::vec3{1.3f, 0.35f, 0.9f};
      break;
    }
    const auto jitter = direction() * uniform(random);
    points_.push_back(Point{
        .home = p * radius,
        .position = p * radius,
        .jitter = jitter,
        .size_seed = uniform(random),
        .phase = uniform(random) * glm::two_pi<float>(),
    });
  }
  density_dirty_ = true;
}

void Cloud::billow(const float time, const float amount) {
  if (amount <= 0.0f) {
    return;
  }
  for (auto &point : points_) {
    const auto t = time * 0.4f + point.phase;
    point.position =
        point.home + amount * radius_ * 0.04f * glm::vec3{std::sin(t), std::sin(t * 1.3f + 1.0f), std::cos(t * 0.9f)};
  }
  density_dirty_ = true;
}

float Cloud::radius() const { return radius_; }

void Cloud::build_density() {
  // Every point adds to the cells of a coarse grid around it, enough to tell how much cloud lies in the way.
  grid_.assign(static_cast<std::size_t>(grid_size * grid_size * grid_size), 0.0f);
  const auto extent = radius_ * 1.6f;
  grid_min_ = glm::vec3{-extent};
  grid_cell_ = 2.0f * extent / static_cast<float>(grid_size);
  for (const auto &point : points_) {
    const auto g = glm::ivec3{glm::floor((point.position - grid_min_) / grid_cell_)};
    if (glm::any(glm::lessThan(g, glm::ivec3{0})) || glm::any(glm::greaterThanEqual(g, glm::ivec3{grid_size}))) {
      continue;
    }
    grid_[static_cast<std::size_t>(g.x + grid_size * (g.y + grid_size * g.z))] += 1.0f;
  }
  // Points per cell, as a share of a cell that is full when points sit a sprite apart.
  const auto scale = 1.0f / std::max(1.0f, static_cast<float>(points_.size()) / 4000.0f);
  for (auto &cell : grid_) {
    cell *= scale;
  }
  density_dirty_ = false;
}

float Cloud::density_at(const glm::vec3 &position) const {
  const auto g = glm::ivec3{glm::floor((position - grid_min_) / grid_cell_)};
  if (glm::any(glm::lessThan(g, glm::ivec3{0})) || glm::any(glm::greaterThanEqual(g, glm::ivec3{grid_size}))) {
    return 0.0f;
  }
  return grid_[static_cast<std::size_t>(g.x + grid_size * (g.y + grid_size * g.z))];
}

const std::vector<Sprite> &Cloud::light(const Lighting &lighting, const glm::vec3 &eye, const bool sort) {
  const auto uses_path = lighting.shading != Shading::Normals;
  if (uses_path && density_dirty_) {
    build_density();
  }

  sprites_.resize(points_.size());
  for (std::size_t i = 0; i < points_.size(); ++i) {
    const auto &point = points_[i];
    const auto to_light = glm::normalize(lighting.light - point.position);

    // The normal of 2007: out of the center, tilted a little at random.
    auto lit = 1.0f;
    if (lighting.shading != Shading::LightPath) {
      const auto out = glm::length(point.home) > 1e-4f ? glm::normalize(point.home) : glm::vec3{0.0f, 1.0f, 0.0f};
      const auto normal = glm::normalize(out + point.jitter * lighting.normal_jitter * 2.0f);
      // Half-Lambert: the far side fades out gradually instead of being cut off at the terminator.
      const auto facing = 0.5f + 0.5f * glm::dot(normal, to_light);
      lit *= facing * facing;
    }
    if (uses_path) {
      // March to the light through the grid and add up the cloud on the way.
      const auto step = grid_cell_;
      const auto distance = glm::length(lighting.light - point.position);
      const auto steps = std::min(static_cast<int>(distance / step), grid_size * 2);
      auto optical_depth = 0.0f;
      auto p = point.position + to_light * step;
      for (auto s = 0; s < steps; ++s, p += to_light * step) {
        optical_depth += density_at(p);
      }
      lit *= std::exp(-optical_depth * lighting.density * 0.6f);
    }
    const auto brightness = lighting.ambient + (1.0f - lighting.ambient) * lit;
    const auto color = glm::mix(lighting.shadow_color, lighting.light_color, std::clamp(brightness, 0.0f, 1.0f));
    sprites_[i] = Sprite{
        .position = point.position,
        .size = glm::mix(lighting.min_size, lighting.max_size, point.size_seed),
        .color = glm::vec4{color, lighting.opacity},
    };
  }

  if (sort) {
    // From the back to the front: the ones nearest the camera are drawn last, over the others.
    std::ranges::sort(sprites_, [&eye](const Sprite &a, const Sprite &b) {
      const auto da = a.position - eye;
      const auto db = b.position - eye;
      return glm::dot(da, da) > glm::dot(db, db);
    });
  }
  return sprites_;
}
} // namespace clouds
