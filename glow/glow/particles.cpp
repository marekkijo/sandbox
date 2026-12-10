#include "particles.hpp"

#include <glm/gtc/constants.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <string_view>

namespace glow {
namespace {
constexpr auto two_pi = glm::two_pi<float>();

// The letters of the Text shape, 5 by 7.
constexpr std::array<std::string_view, 7> glow_letters = {
    " ###  #      ###  #   #",
    "#   # #     #   # #   #",
    "#     #     #   # #   #",
    "# ### #     #   # # # #",
    "#   # #     #   # # # #",
    "#   # #     #   # ## ##",
    " ###  ##### ###  #   #",
};

glm::vec3 hsv(const float hue, const float saturation, const float value) {
  const auto h = glm::fract(hue) * 6.0f;
  const auto rgb = glm::clamp(glm::abs(glm::mod(glm::vec3{h, h + 4.0f, h + 2.0f}, 6.0f) - 3.0f) - 1.0f, 0.0f, 1.0f);
  return value * glm::mix(glm::vec3{1.0f}, rgb, saturation);
}

glm::vec3 gradient(const std::initializer_list<glm::vec3> stops, const float x) {
  const auto count = static_cast<float>(stops.size() - 1);
  const auto position = std::clamp(x, 0.0f, 1.0f) * count;
  const auto index = std::min(static_cast<std::size_t>(position), stops.size() - 2);
  const auto *first = stops.begin() + index;
  return glm::mix(*first, *(first + 1), position - static_cast<float>(index));
}

float smooth_fade(const float life) { return 1.0f - glm::smoothstep(0.7f, 1.0f, life); }
} // namespace

Particles::Particles()
    : tweener_{std::make_unique<tweener::TWEENER>()} {
  morph_progress_.fill(1.0f);
}

Particles::~Particles() = default;

void Particles::reset(const Settings &settings) {
  particles_.clear();
  time_ = 0.0f;
  for (auto group = 0; group < firework_groups; ++group) {
    burst_timers_[group] = static_cast<float>(group) * 0.45f;
  }
  resize(settings);
  if (settings.motion == Motion::Shapes) {
    const auto points = shape_points(shape_, particles_.size(), settings);
    for (std::size_t i = 0; i < particles_.size(); ++i) {
      particles_[i].from = particles_[i].to = particles_[i].position = particles_[i].previous = points[i];
    }
    morph_progress_.fill(1.0f);
  }
}

void Particles::motion_changed(const Settings &settings) {
  for (auto &particle : particles_) {
    particle.velocity = glm::vec3{};
    particle.age = next_random() * particle.life;
  }
  for (auto group = 0; group < firework_groups; ++group) {
    burst_timers_[group] = static_cast<float>(group) * 0.45f;
  }
  if (settings.motion == Motion::Fireworks) {
    // Dark until the first bursts.
    for (auto &particle : particles_) {
      particle.age = particle.life;
    }
  }
}

void Particles::morph_to(const Shape shape, const Settings &settings) {
  shape_ = shape;
  resize(settings);
  const auto points = shape_points(shape, particles_.size(), settings);

  // A wave across the shape: the particles start in groups, from left to right.
  auto min_x = 0.0f;
  auto max_x = 0.0f;
  for (const auto &point : points) {
    min_x = std::min(min_x, point.x);
    max_x = std::max(max_x, point.x);
  }
  const auto width = std::max(max_x - min_x, 1e-3f);
  for (std::size_t i = 0; i < particles_.size(); ++i) {
    auto &particle = particles_[i];
    particle.from = particle.position;
    particle.to = points[i];
    const auto x = (points[i].x - min_x) / width;
    particle.group = std::clamp(static_cast<int>(x * morph_groups), 0, morph_groups - 1);
  }

  // A new TWEENER drops the tweens of a morph that has not finished.
  tweener_ = std::make_unique<tweener::TWEENER>();
  const auto duration_ms = static_cast<unsigned int>(std::max(settings.morph_seconds, 0.05f) * 1000.0f);
  for (auto group = 0; group < morph_groups; ++group) {
    morph_progress_[group] = 0.0f;
    const auto delay = settings.stagger * static_cast<float>(duration_ms) * static_cast<float>(group) /
                       static_cast<float>(morph_groups);
    auto tween =
        tweener::TWEEN{duration_ms, static_cast<tweener::TWEENtype>(settings.easing), static_cast<unsigned int>(delay)};
    tween.addParam(&morph_progress_[group], 1.0f);
    tweener_->addTween(tween);
  }
}

bool Particles::morph_finished() const {
  return std::ranges::all_of(morph_progress_, [](const float progress) { return progress >= 1.0f; });
}

void Particles::update(const float seconds, const Settings &settings) {
  resize(settings);
  tweener_->makeStep();

  const auto dt = std::min(seconds, 0.05f) * settings.speed;
  time_ += dt;

  if (settings.motion == Motion::Fireworks) {
    for (auto group = 0; group < firework_groups; ++group) {
      burst_timers_[group] -= dt;
      if (burst_timers_[group] <= 0.0f) {
        burst(group, settings);
        burst_timers_[group] += 2.2f + next_random() * 1.2f;
      }
    }
  }

  instances_.resize(particles_.size());
  for (std::size_t i = 0; i < particles_.size(); ++i) {
    auto &particle = particles_[i];
    particle.previous = particle.position;
    switch (settings.motion) {
    case Motion::Orbits:
    case Motion::Spiral:
    case Motion::Vortex:
    case Motion::Lissajous:
      place_analytic(particle, settings);
      break;
    case Motion::Shapes: {
      const auto progress = morph_progress_[particle.group];
      const auto wobble = 0.01f * settings.spread *
                          glm::vec3{std::sin(time_ * 2.0f + particle.seed * 40.0f),
                                    std::sin(time_ * 1.7f + particle.seed * 70.0f),
                                    std::sin(time_ * 2.3f + particle.seed * 90.0f)};
      // Elastic and back easings go past 1: no clamping, so they overshoot.
      particle.position = glm::mix(particle.from, particle.to, progress) + wobble;
      break;
    }
    default:
      integrate(particle, dt, settings);
      break;
    }

    const auto speed = dt > 0.0f ? glm::length(particle.position - particle.previous) / dt : 0.0f;
    const auto life = life_fraction(particle, settings);

    auto size = settings.max_size;
    switch (settings.size_mode) {
    case SizeMode::Random:
      size = glm::mix(settings.min_size, settings.max_size, particle.size_seed);
      break;
    case SizeMode::MinToMax:
      size = glm::mix(settings.min_size, settings.max_size, life);
      break;
    case SizeMode::PingPong:
      size = glm::mix(settings.min_size,
                      settings.max_size,
                      0.5f + 0.5f * std::sin(time_ * 2.5f + particle.size_seed * two_pi));
      break;
    case SizeMode::Max:
      break;
    }

    auto alpha = 1.0f;
    if (settings.motion == Motion::Fountain) {
      alpha = smooth_fade(life);
    } else if (settings.motion == Motion::Fireworks) {
      alpha = particle.age >= particle.life ? 0.0f : std::pow(1.0f - life, 1.5f);
    }

    instances_[i] = Instance{
        .position = particle.position,
        .size = alpha > 0.0f ? size : 0.0f,
        .color = glm::vec4{color_of(particle, life, speed, settings), alpha},
    };
  }
}

const std::vector<Instance> &Particles::instances() const { return instances_; }

void Particles::resize(const Settings &settings) {
  const auto count = static_cast<std::size_t>(std::max(settings.count, 1));
  if (particles_.size() > count) {
    particles_.resize(count);
    return;
  }
  const auto first = particles_.size();
  particles_.resize(count);
  for (auto i = first; i < count; ++i) {
    init_particle(particles_[i], settings);
  }
  if (first < count && settings.motion == Motion::Shapes && first > 0) {
    // New particles join the shape from the center.
    const auto points = shape_points(shape_, count, settings);
    for (auto i = first; i < count; ++i) {
      particles_[i].from = glm::vec3{};
      particles_[i].to = points[i];
      particles_[i].group = static_cast<int>(next_random() * morph_groups) % morph_groups;
    }
  }
}

void Particles::init_particle(Particle &particle, const Settings &settings) {
  particle.seed = next_random();
  particle.size_seed = next_random();
  particle.axis = random_unit();
  const auto helper = std::abs(particle.axis.y) < 0.9f ? glm::vec3{0.0f, 1.0f, 0.0f} : glm::vec3{1.0f, 0.0f, 0.0f};
  particle.u = glm::normalize(glm::cross(particle.axis, helper));
  particle.v = glm::cross(particle.axis, particle.u);
  particle.radius = 0.15f + 0.85f * std::sqrt(next_random());
  particle.phase = next_random() * two_pi;
  particle.angular_speed = (0.6f + 0.4f * next_random()) / std::sqrt(particle.radius);
  particle.life = 1.5f + 2.0f * next_random();
  particle.age = next_random() * particle.life;
  particle.group = static_cast<int>(next_random() * 1000.0f);
  particle.position = random_unit() * settings.spread * next_random();
  particle.previous = particle.position;
  particle.velocity = glm::vec3{};
  if (settings.motion == Motion::Fireworks) {
    particle.age = particle.life;
  }
}

void Particles::respawn(Particle &particle, const Settings &settings) {
  // From a nozzle below the center, in a cone upwards.
  const auto spread = settings.spread;
  const auto angle = next_random() * two_pi;
  const auto tilt = 0.25f * std::sqrt(next_random());
  const auto direction = glm::normalize(glm::vec3{std::cos(angle) * tilt, 1.0f, std::sin(angle) * tilt});
  particle.position = glm::vec3{0.0f, -spread, 0.0f};
  particle.previous = particle.position;
  particle.velocity = direction * spread * (1.6f + 0.4f * next_random());
  particle.age = 0.0f;
  particle.life = 1.6f + 0.8f * next_random();
}

void Particles::burst(const int group, const Settings &settings) {
  const auto spread = settings.spread;
  const auto center = random_unit() * spread * 0.6f * std::sqrt(next_random()) + glm::vec3{0.0f, spread * 0.2f, 0.0f};
  const auto hue = next_random();
  for (auto &particle : particles_) {
    if (particle.group % firework_groups != group) {
      continue;
    }
    particle.position = center + random_unit() * spread * 0.02f;
    particle.previous = particle.position;
    particle.velocity = random_unit() * spread * (0.7f + 0.3f * next_random()) * 1.1f;
    particle.age = 0.0f;
    particle.life = 1.4f + 0.8f * next_random();
    // The burst shares one hue, which the Rainbow colors use.
    particle.seed = glm::fract(hue + 0.05f * next_random());
  }
}

void Particles::place_analytic(Particle &particle, const Settings &settings) const {
  const auto spread = settings.spread;
  switch (settings.motion) {
  case Motion::Orbits: {
    const auto angle = particle.phase + time_ * particle.angular_speed;
    particle.position = spread * particle.radius * (std::cos(angle) * particle.u + std::sin(angle) * particle.v);
    break;
  }
  case Motion::Spiral: {
    // A galaxy with three arms that turns as one.
    const auto arm = static_cast<float>(particle.group % 3);
    const auto r = 0.05f + std::pow(particle.radius, 1.4f);
    const auto jitter = (particle.size_seed - 0.5f) * 0.6f * (1.2f - r);
    const auto angle = arm * two_pi / 3.0f + std::log(r * 12.0f + 1.0f) * 2.4f + jitter + time_ * 0.35f;
    const auto thickness = (particle.seed - 0.5f) * 0.12f * (1.1f - r);
    particle.position = spread * glm::vec3{r * std::cos(angle), thickness, r * std::sin(angle)};
    break;
  }
  case Motion::Vortex: {
    const auto height = glm::fract(particle.seed + time_ * 0.12f * (0.7f + 0.6f * particle.size_seed));
    const auto r = 0.08f + 0.75f * std::pow(height, 1.6f) + 0.06f * (particle.radius - 0.5f);
    const auto angle = particle.phase + time_ * 2.2f / (0.25f + height);
    particle.position = spread * glm::vec3{r * std::cos(angle), (height - 0.5f) * 2.2f, r * std::sin(angle)};
    break;
  }
  case Motion::Lissajous: {
    const auto t = particle.phase + time_ * 0.4f;
    const auto drift = time_ * 0.07f;
    const auto offset = 0.06f * (particle.axis * particle.radius);
    particle.position =
        spread *
        (glm::vec3{std::sin(3.0f * t + drift), std::sin(2.0f * t), 0.6f * std::sin(5.0f * t + 2.0f * drift)} + offset);
    break;
  }
  default:
    break;
  }
}

void Particles::integrate(Particle &particle, const float dt, const Settings &settings) {
  const auto spread = settings.spread;
  switch (settings.motion) {
  case Motion::Swarm: {
    const auto target = leader(particle.group % swarm_leaders, settings);
    const auto to_target = target - particle.position;
    const auto distance = std::max(glm::length(to_target), 1e-3f);
    // Steer to the leader, circle around it a little and wander.
    const auto steer = to_target / distance * spread * 2.5f;
    const auto circle = glm::cross(to_target / distance, particle.axis) * spread * 1.2f;
    const auto wander = random_unit() * spread * 3.0f;
    particle.velocity += (steer + circle + wander) * dt;
    const auto max_speed = spread * (1.2f + 0.6f * particle.size_seed);
    const auto speed = glm::length(particle.velocity);
    if (speed > max_speed) {
      particle.velocity *= max_speed / speed;
    }
    break;
  }
  case Motion::Fountain:
    particle.age += dt;
    if (particle.age >= particle.life) {
      respawn(particle, settings);
    }
    particle.velocity.y -= spread * 1.5f * settings.gravity * dt;
    break;
  case Motion::Fireworks:
    particle.age = std::min(particle.age + dt, particle.life);
    particle.velocity *= std::exp(-1.6f * dt);
    particle.velocity.y -= spread * 0.5f * settings.gravity * dt;
    break;
  case Motion::Pointer: {
    const auto target = settings.pointer_active ? settings.pointer : glm::vec3{};
    const auto to_target = target - particle.position;
    const auto distance = glm::length(to_target);
    const auto direction = distance > 1e-3f ? to_target / distance : glm::vec3{};
    // Pulled in, swung around the axis of the particle, slowed down: they orbit the pointer.
    const auto pull = direction * spread * 4.0f;
    const auto swirl = glm::cross(direction, particle.axis) * spread * 2.5f * particle.radius;
    particle.velocity += (pull + swirl) * dt;
    particle.velocity *= std::exp(-1.2f * dt);
    break;
  }
  default:
    break;
  }
  particle.position += particle.velocity * dt;
}

glm::vec3 Particles::leader(const int index, const Settings &settings) const {
  const auto k = static_cast<float>(index);
  const auto t = time_ * (0.35f + 0.07f * k);
  return settings.spread * glm::vec3{0.9f * std::sin(t * 1.1f + k * 1.7f),
                                     0.6f * std::sin(t * 0.8f + k * 2.9f),
                                     0.9f * std::cos(t * 0.9f + k * 0.7f)};
}

std::vector<glm::vec3> Particles::shape_points(const Shape shape, const std::size_t count, const Settings &settings) {
  const auto spread = settings.spread;
  auto points = std::vector<glm::vec3>(count);
  const auto n = static_cast<float>(std::max<std::size_t>(count, 1));
  for (std::size_t i = 0; i < count; ++i) {
    const auto f = static_cast<float>(i);
    auto &point = points[i];
    switch (shape) {
    case Shape::Sphere: {
      // A Fibonacci lattice: evenly over the sphere.
      const auto y = 1.0f - 2.0f * (f + 0.5f) / n;
      const auto r = std::sqrt(std::max(0.0f, 1.0f - y * y));
      const auto angle = f * glm::pi<float>() * (3.0f - std::sqrt(5.0f));
      point = spread * glm::vec3{r * std::cos(angle), y, r * std::sin(angle)};
      break;
    }
    case Shape::Cube: {
      const auto face = static_cast<int>(next_random() * 6.0f) % 6;
      const auto a = next_random() * 2.0f - 1.0f;
      const auto b = next_random() * 2.0f - 1.0f;
      const auto side = face % 2 == 0 ? 1.0f : -1.0f;
      switch (face / 2) {
      case 0:
        point = {side, a, b};
        break;
      case 1:
        point = {a, side, b};
        break;
      default:
        point = {a, b, side};
        break;
      }
      point *= spread * 0.7f;
      break;
    }
    case Shape::Torus: {
      const auto u = next_random() * two_pi;
      const auto v = next_random() * two_pi;
      const auto tube = 0.3f;
      point = spread * glm::vec3{(0.75f + tube * std::cos(v)) * std::cos(u),
                                 tube * std::sin(v),
                                 (0.75f + tube * std::cos(v)) * std::sin(u)};
      break;
    }
    case Shape::Helix: {
      const auto t = next_random() * 2.0f - 1.0f;
      const auto strand = (i % 2 == 0) ? 0.0f : glm::pi<float>();
      const auto angle = t * 4.0f * glm::pi<float>() + strand;
      point = spread * (glm::vec3{0.4f * std::cos(angle), t * 1.1f, 0.4f * std::sin(angle)} + 0.02f * random_unit());
      break;
    }
    case Shape::Ring: {
      const auto angle = next_random() * two_pi;
      const auto r = 0.65f + 0.35f * std::sqrt(next_random());
      point = spread * glm::vec3{r * std::cos(angle), r * std::sin(angle), 0.03f * gaussian()};
      break;
    }
    case Shape::Text: {
      // A random lit cell of the letters, a random place inside it.
      const auto rows = static_cast<int>(glow_letters.size());
      const auto columns = static_cast<int>(glow_letters[0].size());
      auto row = 0;
      auto column = 0;
      do {
        row = static_cast<int>(next_random() * static_cast<float>(rows)) % rows;
        column = static_cast<int>(next_random() * static_cast<float>(columns)) % columns;
      } while (column >= static_cast<int>(glow_letters[row].size()) || glow_letters[row][column] != '#');
      const auto cell = 2.4f * spread / static_cast<float>(columns);
      point = glm::vec3{(static_cast<float>(column) + next_random() - static_cast<float>(columns) / 2.0f) * cell,
                        (static_cast<float>(rows) / 2.0f - static_cast<float>(row) - next_random()) * cell,
                        0.05f * spread * gaussian()};
      break;
    }
    }
  }
  return points;
}

float Particles::life_fraction(const Particle &particle, const Settings &settings) const {
  switch (settings.motion) {
  case Motion::Fountain:
  case Motion::Fireworks:
    return std::clamp(particle.age / particle.life, 0.0f, 1.0f);
  default:
    // The formulas have no life: a slow cycle of its own for every particle.
    return glm::fract(particle.seed * 7.31f + time_ * 0.2f);
  }
}

glm::vec3
Particles::color_of(const Particle &particle, const float life, const float speed, const Settings &settings) const {
  auto second = settings.second_color;
  for (auto channel = 0; channel < 3; ++channel) {
    if (settings.animate_second[channel]) {
      second[channel] = 0.5f + 0.5f * std::sin(time_ * 0.8f + static_cast<float>(channel) * 2.1f);
    }
  }

  const auto palette = [&](const float x) {
    switch (settings.palette) {
    case Palette::BaseToSecond:
      return glm::mix(settings.base_color, second, x);
    case Palette::Fire:
      return gradient(
          {
              {0.5f, 0.05f, 0.0f},
              {1.0f,  0.3f, 0.0f},
              {1.0f, 0.75f, 0.1f},
              {1.0f,  1.0f, 0.8f}
      },
          x);
    case Palette::Ice:
      return gradient(
          {
              {0.05f,  0.1f, 0.5f},
              { 0.1f,  0.5f, 1.0f},
              { 0.5f, 0.95f, 1.0f},
              { 1.0f,  1.0f, 1.0f}
      },
          x);
    case Palette::Neon:
      return gradient(
          {
              { 1.0f,  0.1f, 0.7f},
              {0.55f, 0.15f, 1.0f},
              { 0.1f,  0.9f, 1.0f}
      },
          x);
    case Palette::Rainbow:
      return hsv(x * 0.85f, 0.85f, 1.0f);
    }
    return glm::vec3{1.0f};
  };

  switch (settings.color_mode) {
  case ColorMode::TwoColors:
    return glm::mix(settings.base_color, second, particle.seed);
  case ColorMode::Life:
    return palette(life);
  case ColorMode::Speed:
    return palette(speed / (settings.spread * 1.5f));
  case ColorMode::Distance:
    return palette(glm::length(particle.position) / (settings.spread * 1.1f));
  case ColorMode::Rainbow:
    return hsv(particle.seed + time_ * 0.08f, 0.8f, 1.0f);
  }
  return glm::vec3{1.0f};
}

float Particles::next_random() {
  // xorshift32: fast enough to call for 100,000 particles every frame.
  random_state_ ^= random_state_ << 13;
  random_state_ ^= random_state_ >> 17;
  random_state_ ^= random_state_ << 5;
  return static_cast<float>(random_state_ >> 8) / 16777216.0f;
}

float Particles::gaussian() {
  const auto u = std::max(next_random(), 1e-7f);
  const auto v = next_random();
  return std::sqrt(-2.0f * std::log(u)) * std::cos(two_pi * v);
}

glm::vec3 Particles::random_unit() {
  const auto z = next_random() * 2.0f - 1.0f;
  const auto angle = next_random() * two_pi;
  const auto r = std::sqrt(std::max(0.0f, 1.0f - z * z));
  return {r * std::cos(angle), r * std::sin(angle), z};
}
} // namespace glow
