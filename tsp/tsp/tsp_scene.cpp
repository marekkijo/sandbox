#include "tsp_scene.hpp"

#include <gp/gl/gl.hpp>
#include <gp/gl/misc.hpp>

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdio>

namespace tsp {
namespace {
using demo::Key;

constexpr auto city_color = glm::vec4{1.0f, 0.3f, 0.25f, 1.0f};
constexpr auto neuron_color = glm::vec4{0.35f, 0.55f, 1.0f, 1.0f};
constexpr auto ring_color = glm::vec4{0.35f, 0.55f, 1.0f, 0.6f};
constexpr auto som_tour_color = glm::vec4{0.4f, 1.0f, 0.5f, 0.85f};
constexpr auto two_opt_color = glm::vec4{1.0f, 0.7f, 0.2f, 0.85f};
constexpr auto history_length = 300;
constexpr auto tap_travel = 6.0f;

// 3 by 5 glyphs, a row per 3 bits from the top.
struct Glyph {
  char character;
  std::array<unsigned char, 5> rows;
};

constexpr std::array<Glyph, 42> glyphs = {
    {
     {'0', {7, 5, 5, 5, 7}}, {'1', {2, 6, 2, 2, 7}}, {'2', {7, 1, 7, 4, 7}}, {'3', {7, 1, 7, 1, 7}},
     {'4', {5, 5, 7, 1, 1}}, {'5', {7, 4, 7, 1, 7}}, {'6', {7, 4, 7, 5, 7}}, {'7', {7, 1, 1, 2, 2}},
     {'8', {7, 5, 7, 5, 7}}, {'9', {7, 5, 7, 1, 7}}, {'A', {2, 5, 7, 5, 5}}, {'B', {6, 5, 6, 5, 6}},
     {'C', {7, 4, 4, 4, 7}}, {'D', {6, 5, 5, 5, 6}}, {'E', {7, 4, 6, 4, 7}}, {'F', {7, 4, 6, 4, 4}},
     {'G', {7, 4, 5, 5, 7}}, {'H', {5, 5, 7, 5, 5}}, {'I', {7, 2, 2, 2, 7}}, {'J', {1, 1, 1, 5, 7}},
     {'K', {5, 5, 6, 5, 5}}, {'L', {4, 4, 4, 4, 7}}, {'M', {5, 7, 7, 5, 5}}, {'N', {6, 5, 5, 5, 5}},
     {'O', {7, 5, 5, 5, 7}}, {'P', {7, 5, 7, 4, 4}}, {'Q', {7, 5, 5, 7, 1}}, {'R', {7, 5, 6, 5, 5}},
     {'S', {7, 4, 7, 1, 7}}, {'T', {7, 2, 2, 2, 2}}, {'U', {5, 5, 5, 5, 7}}, {'V', {5, 5, 5, 5, 2}},
     {'W', {5, 5, 7, 7, 5}}, {'X', {5, 5, 2, 5, 5}}, {'Y', {5, 5, 2, 2, 2}}, {'Z', {7, 1, 2, 4, 7}},
     {'.', {0, 0, 0, 0, 2}}, {'-', {0, 0, 7, 0, 0}}, {'+', {0, 2, 7, 2, 0}}, {'%', {5, 1, 2, 4, 5}},
     {':', {0, 2, 0, 2, 0}}, {'/', {1, 1, 2, 4, 4}},
     }
};

std::string format(const char *pattern, const double value) {
  auto buffer = std::array<char, 32>{};
  std::snprintf(buffer.data(), buffer.size(), pattern, value);
  return buffer.data();
}
} // namespace

TspScene::TspScene()
    : Scene{"TSP"} {
  camera_.distance = 3.2f;
  camera_.min_distance = 1.5f;
  camera_.max_distance = 10.0f;

  auto &c = controls();
  c.choice("Panel", panel_, {"Network", "Effects"}).keys(Key::P);
  const auto network = [this]() { return panel_ == 0; };
  const auto effects = [this]() { return panel_ == 1; };

  c.choice("Surface", surface_, {"Plane", "Sphere"}).keys(Key::G).when(network).on_change([this]() { new_cities(); });
  c.choice("Cities", layout_, {"Random", "Clusters", "Circle", "Grid", "Letters"})
      .keys(Key::Y)
      .when(network)
      .on_change([this]() { new_cities(); });
  c.range("Number of cities", city_count_, 5, 1000)
      .keys(Key::Minus, Key::Equals)
      .step(5)
      .when(network)
      .on_change([this]() { new_cities(); });
  c.action("New cities", [this]() { new_cities(); }).keys(Key::R).when(network);
  c.choice("A click", click_mode_, {"Adds a city", "Makes new cities"}).keys(Key::K).when(network);
  c.action("Remove all cities",
           [this]() {
             cities_.clear();
             cities_changed();
           })
      .keys(Key::C)
      .when(network);

  c.range("Neurons per city", neurons_per_city_, 1.0f, 6.0f).when(network).on_change([this]() { restart(); });
  c.range("Learning rate", learning_rate_, 0.05f, 1.0f).when(network).on_change([this]() { restart(); });
  c.range("Rate half-life", rate_half_life_, 500.0f, 60000.0f).step(500.0).when(network).on_change([this]() {
    restart();
  });
  c.range("Neighbourhood", start_radius_, 0.01f, 0.5f).when(network).on_change([this]() { restart(); });
  c.range("Neighbourhood half-life", radius_half_life_, 200.0f, 20000.0f).step(100.0).when(network).on_change([this]() {
    restart();
  });
  c.range("Iterations per frame", iterations_per_frame_, 1, 2000)
      .keys(Key::LeftBracket, Key::RightBracket)
      .when(network);
  c.toggle("Pause", paused_).keys(Key::Space);
  c.action("One iteration",
           [this]() {
             paused_ = true;
             som_.step(cities_, parameters(), sphere());
           })
      .keys(Key::Period)
      .when(network);
  c.action("Learn again", [this]() { restart(); }).keys(Key::Return).when(network);

  c.toggle("Ring of neurons", show_ring_).keys(Key::N).when(network);
  c.toggle("Tour of the network", show_som_tour_).keys(Key::T).when(network);
  c.toggle("Tour of 2-opt", show_two_opt_).keys(Key::Number2).when(network);
  c.toggle("Winner and neighbours", show_winner_).keys(Key::W).when(network);
  c.toggle("Chart", show_chart_).keys(Key::H).when(network);
  c.toggle("Numbers", show_numbers_).keys(Key::I).when(network);
  c.toggle("Sphere turns", turning_).keys(Key::U).when([this]() { return sphere(); });

  // Effects: how it looks, none of it changes what the network does.
  c.choice("Look", look_, {"Original", "Comet", "Neon", "Embers", "Ice globe"})
      .keys(Key::V)
      .when(effects)
      .on_change([this]() { apply_look(); });
  c.choice("Trails", trails_, {"Off", "Ring", "Ring and neurons", "All that moves"})
      .keys(Key::L)
      .when(effects)
      .on_change([this]() { trail_image_.clear(); });
  const auto with_trails = [this]() { return panel_ == 1 && trails_ != 0; };
  c.range("Trail length", trail_seconds_, 0.1f, 8.0f).when(with_trails);
  c.choice("Trail colours", trail_colors_, {"Blue, violet, orange", "Fire", "Ice", "Neon", "Own colours"})
      .keys(Key::O)
      .when(with_trails);
  c.range("Trail brightness", trail_brightness_, 0.2f, 2.0f).when(with_trails);
  c.choice("Blending", blending_, {"Normal", "Additive", "Screen", "Lighten"}).keys(Key::B).when(effects);
  c.choice("Ring colours", ring_coloring_, {"Blue", "Along the ring", "By movement"}).keys(Key::M).when(effects);
  c.range("Line width", line_width_, 0.5f, 6.0f).when(effects);
  c.range("Neuron size", neuron_size_, 0.0f, 10.0f).when(effects);
  c.range("City size", city_size_, 1.0f, 15.0f).when(effects);
  c.toggle("Glow", glow_).keys(Key::J).when(effects);
  const auto with_glow = [this]() { return panel_ == 1 && glow_; };
  c.range("Glow strength", glow_strength_, 0.05f, 2.0f).when(with_glow);
  c.range("Glow width", glow_width_, 2.0f, 40.0f).when(with_glow);
  c.toggle("Cities flash when they pull", flashes_).keys(Key::F).when(effects);
  c.choice("Background", background_, {"Black", "Night blue", "Violet"}).keys(Key::E).when(effects);
  const auto on_sphere = [this]() { return panel_ == 1 && sphere(); };
  c.toggle("Solid globe", solid_globe_).keys(Key::S).when(on_sphere);
  c.range("Meridians", meridians_, 0, 72).when(on_sphere);
  c.range("Parallels", parallels_, 0, 35).when(on_sphere);
  c.range("Grid brightness", grid_brightness_, 0.0f, 1.0f).when(effects);

  c.pointer(demo::PointerInput::Tap, "Add a city (or new cities)");
  c.pointer(demo::PointerInput::Drag, "Move a city; rotate the sphere");
  c.pointer(demo::PointerInput::Zoom, "Zoom");

  new_cities();
}

TspScene::~TspScene() = default;

bool TspScene::sphere() const { return surface_ == 1; }

SomParameters TspScene::parameters() const {
  return SomParameters{
      .neurons_per_city = neurons_per_city_,
      .learning_rate = learning_rate_,
      .learning_decay = std::pow(0.5f, 1.0f / rate_half_life_),
      .radius = start_radius_,
      .radius_decay = std::pow(0.5f, 1.0f / radius_half_life_),
  };
}

void TspScene::new_cities() {
  cities_ = make_cities(static_cast<Layout>(layout_), city_count_, sphere(), random_);
  cities_changed();
}

void TspScene::cities_changed() {
  two_opt_tour_ = nearest_neighbour_two_opt(cities_, sphere());
  two_opt_length_ = tour_length(cities_, two_opt_tour_, sphere());
  restart();
}

void TspScene::restart() {
  som_.reset(cities_, parameters(), sphere());
  history_.clear();
  som_tour_.clear();
  som_length_ = 0.0f;
}

void TspScene::setup() {
  painter_.setup();
  trail_image_.setup();
  backdrop_.setup();
  previous_view_projection_ = view_projection();
}

void TspScene::teardown() {
  backdrop_.teardown();
  trail_image_.teardown();
  painter_.teardown();
}

void TspScene::update(const float seconds) {
  frame_seconds_ = seconds;
  if (sphere() && turning_ && !pressed_) {
    camera_.rotation.y = std::fmod(camera_.rotation.y + 8.0f * seconds, 360.0f);
  }
  city_flashes_.resize(cities_.size(), 0.0f);
  for (auto &flash : city_flashes_) {
    flash *= std::exp(-4.0f * seconds);
  }
  if (!paused_ && cities_.size() >= 3) {
    for (auto i = 0; i < iterations_per_frame_; ++i) {
      if (!som_.step(cities_, parameters(), sphere())) {
        break;
      }
      const auto city = som_.last_city();
      if (city >= 0 && city < static_cast<int>(city_flashes_.size())) {
        city_flashes_[static_cast<std::size_t>(city)] = 1.0f;
      }
    }
  }
  // How fast each neuron moves, smoothed, for the colours by movement.
  const auto &neurons = som_.neurons();
  if (previous_neurons_.size() != neurons.size()) {
    previous_neurons_ = neurons;
    neuron_speeds_.assign(neurons.size(), 0.0f);
  } else if (seconds > 0.0f) {
    const auto blend = 1.0f - std::exp(-6.0f * seconds);
    for (std::size_t i = 0; i < neurons.size(); ++i) {
      const auto speed = glm::length(neurons[i] - previous_neurons_[i]) / seconds;
      neuron_speeds_[i] += (speed - neuron_speeds_[i]) * blend;
    }
    previous_neurons_ = neurons;
  }
  if (cities_.size() >= 3) {
    som_tour_ = som_.tour(cities_);
    som_length_ = tour_length(cities_, som_tour_, sphere());
  }
  history_timer_ += seconds;
  if (history_timer_ >= 0.1f && !som_.settled() && !paused_) {
    history_timer_ = 0.0f;
    history_.push_back(som_length_);
    while (static_cast<int>(history_.size()) > history_length) {
      history_.pop_front();
    }
  }
}

void TspScene::apply_look() {
  // Everything as in the original first, then what the look changes.
  trails_ = 0;
  trail_seconds_ = 1.5f;
  trail_colors_ = 0;
  trail_brightness_ = 1.0f;
  blending_ = 0;
  ring_coloring_ = 0;
  line_width_ = 1.0f;
  neuron_size_ = 2.5f;
  city_size_ = 5.0f;
  glow_ = false;
  glow_strength_ = 0.6f;
  glow_width_ = 10.0f;
  flashes_ = false;
  background_ = 0;
  solid_globe_ = false;
  meridians_ = 12;
  parallels_ = 5;
  grid_brightness_ = 0.25f;
  switch (look_) {
  case 1: // Comet
    trails_ = 2;
    blending_ = 1;
    glow_ = true;
    glow_strength_ = 0.35f;
    break;
  case 2: // Neon
    trails_ = 1;
    trail_seconds_ = 0.6f;
    trail_colors_ = 4;
    ring_coloring_ = 1;
    line_width_ = 2.0f;
    neuron_size_ = 3.0f;
    blending_ = 1;
    glow_ = true;
    glow_strength_ = 0.8f;
    glow_width_ = 14.0f;
    background_ = 1;
    break;
  case 3: // Embers
    trails_ = 3;
    trail_seconds_ = 2.0f;
    trail_colors_ = 1;
    trail_brightness_ = 0.7f;
    ring_coloring_ = 2;
    city_size_ = 4.0f;
    blending_ = 1;
    glow_ = true;
    glow_strength_ = 0.5f;
    flashes_ = true;
    solid_globe_ = true;
    break;
  case 4: // Ice globe
    trails_ = 1;
    trail_seconds_ = 2.5f;
    trail_colors_ = 2;
    blending_ = 1;
    glow_ = true;
    glow_width_ = 12.0f;
    background_ = 1;
    solid_globe_ = true;
    meridians_ = 24;
    parallels_ = 11;
    grid_brightness_ = 0.35f;
    break;
  default:
    break;
  }
  trail_image_.clear();
}

void TspScene::set_blending(const int blending) const {
  // The colours are premultiplied; the alpha of the window stays 1, or in the browser the page would show through.
  glEnable(GL_BLEND);
  switch (blending) {
  case 1: // Additive
    glBlendEquation(GL_FUNC_ADD);
    glBlendFuncSeparate(GL_ONE, GL_ONE, GL_ZERO, GL_ONE);
    break;
  case 2: // Screen: 1 - (1 - a)(1 - b)
    glBlendEquation(GL_FUNC_ADD);
    glBlendFuncSeparate(GL_ONE_MINUS_DST_COLOR, GL_ONE, GL_ZERO, GL_ONE);
    break;
  case 3: // Lighten: the brighter of the two
    glBlendEquationSeparate(GL_MAX, GL_FUNC_ADD);
    glBlendFuncSeparate(GL_ONE, GL_ONE, GL_ZERO, GL_ONE);
    break;
  default: // Normal
    glBlendEquation(GL_FUNC_ADD);
    glBlendFuncSeparate(GL_ONE, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE);
    break;
  }
}

Stroke TspScene::stroke(const glm::mat4 &matrix) const {
  return Stroke{
      .matrix = matrix,
      .viewport = glm::vec2{static_cast<float>(width()), static_cast<float>(height())},
      .width = line_width_ * pixel_density(),
      .sphere = sphere(),
      .eye = glm::vec3{glm::inverse(camera_.view()) * glm::vec4{0.0f, 0.0f, 0.0f, 1.0f}},
      .far_alpha = sphere() && solid_globe_ ? 0.0f : 1.0f,
  };
}

glm::mat4 TspScene::view_projection() const {
  const auto w = static_cast<float>(std::max(width(), 1));
  const auto h = static_cast<float>(std::max(height(), 1));
  if (sphere()) {
    return camera_.projection(w / h, 0.1f, 50.0f) * camera_.view();
  }
  // The square from -1 to 1 fills the shorter side, with a margin.
  const auto extent = 1.1f / zoom_;
  const auto aspect = w / h;
  if (aspect >= 1.0f) {
    return glm::ortho(-extent * aspect, extent * aspect, -extent, extent, -1.0f, 1.0f);
  }
  return glm::ortho(-extent, extent, -extent / aspect, extent / aspect, -1.0f, 1.0f);
}

glm::vec2 TspScene::to_window(const glm::vec3 &point) const {
  const auto clip = view_projection() * glm::vec4{point, 1.0f};
  const auto ndc = glm::vec2{clip} / clip.w;
  return {(ndc.x * 0.5f + 0.5f) * static_cast<float>(width()), (0.5f - ndc.y * 0.5f) * static_cast<float>(height())};
}

std::optional<glm::vec3> TspScene::pick(const glm::vec2 &position) const {
  const auto ndc = glm::vec2{position.x / static_cast<float>(std::max(width(), 1)) * 2.0f - 1.0f,
                             1.0f - position.y / static_cast<float>(std::max(height(), 1)) * 2.0f};
  const auto inverse = glm::inverse(view_projection());
  const auto near_point = inverse * glm::vec4{ndc, -1.0f, 1.0f};
  const auto far_point = inverse * glm::vec4{ndc, 1.0f, 1.0f};
  const auto origin = glm::vec3{near_point} / near_point.w;
  const auto direction = glm::normalize(glm::vec3{far_point} / far_point.w - origin);
  if (!sphere()) {
    const auto p = glm::vec3{glm::vec2{origin}, 0.0f};
    if (std::abs(p.x) > 1.0f || std::abs(p.y) > 1.0f) {
      return std::nullopt;
    }
    return p;
  }
  // The nearer crossing of the ray with the unit sphere.
  const auto b = glm::dot(origin, direction);
  const auto c = glm::dot(origin, origin) - 1.0f;
  const auto discriminant = b * b - c;
  if (discriminant < 0.0f) {
    return std::nullopt;
  }
  return glm::normalize(origin + direction * (-b - std::sqrt(discriminant)));
}

int TspScene::city_near(const glm::vec2 &position) const {
  auto best = -1;
  auto best_distance = 12.0f * pixel_density();
  const auto eye = glm::vec3{
      glm::inverse(camera_.view()) * glm::vec4{0.0f, 0.0f, 0.0f, 1.0f}
  };
  for (std::size_t i = 0; i < cities_.size(); ++i) {
    if (sphere() && glm::dot(cities_[i], eye - cities_[i]) < 0.0f) {
      continue; // the far side of the sphere
    }
    const auto d = glm::length(to_window(cities_[i]) - position);
    if (d < best_distance) {
      best_distance = d;
      best = static_cast<int>(i);
    }
  }
  return best;
}

void TspScene::pointer_pressed(const glm::vec2 &position) {
  pressed_ = true;
  press_position_ = position;
  pointer_ = position;
  press_travel_ = 0.0f;
  dragged_city_ = city_near(position);
}

void TspScene::pointer_released(const glm::vec2 &position) {
  // A tap is a release near the press; the movement in between does not count, as the first event after the pointer
  // jumps somewhere can arrive as a drag.
  const auto tapped = glm::length(position - press_position_) < tap_travel * pixel_density();
  if (pressed_ && tapped && dragged_city_ < 0) {
    if (click_mode_ == 1) {
      new_cities();
    } else if (const auto point = pick(position)) {
      cities_.push_back(*point);
      cities_changed();
    }
  } else if (dragged_city_ >= 0 && !tapped) {
    // The network follows the moved city as it learns; 2-opt is solved again for the new place.
    two_opt_tour_ = nearest_neighbour_two_opt(cities_, sphere());
    two_opt_length_ = tour_length(cities_, two_opt_tour_, sphere());
  }
  pressed_ = false;
  dragged_city_ = -1;
}

void TspScene::pointer_hovered(const glm::vec2 &position) {
  pointer_ = position;
  hovered_city_ = city_near(position);
}

void TspScene::pointer_dragged(const glm::vec2 &delta) {
  press_travel_ += glm::length(delta);
  pointer_ += delta * pixel_density();
  if (dragged_city_ >= 0) {
    if (const auto point = pick(pointer_)) {
      cities_[static_cast<std::size_t>(dragged_city_)] = *point;
    }
    hovered_city_ = dragged_city_;
    return;
  }
  if (sphere()) {
    turning_ = false;
    camera_.rotate(delta);
  }
}

void TspScene::pointer_zoomed(const float factor) {
  if (sphere()) {
    camera_.zoom(factor);
  } else {
    zoom_ = std::clamp(zoom_ * factor, 0.5f, 4.0f);
  }
}

namespace {
glm::vec3 hue(const float h) {
  const auto k = glm::vec3{0.0f, 2.0f / 3.0f, 1.0f / 3.0f};
  const auto p = glm::abs(glm::fract(glm::vec3{h} + k) * 6.0f - 3.0f);
  return glm::clamp(p - 1.0f, 0.0f, 1.0f);
}

// From slow to fast.
glm::vec3 movement_color(const float t) {
  constexpr auto stops = std::array<glm::vec3, 4>{
      glm::vec3{0.15f, 0.25f, 0.85f},
      glm::vec3{0.65f, 0.25f, 0.95f},
      glm::vec3{ 1.0f,  0.5f,  0.1f},
      glm::vec3{ 1.0f, 0.95f,  0.7f}
  };
  const auto x = std::clamp(t, 0.0f, 1.0f) * 3.0f;
  const auto i = std::min(static_cast<int>(x), 2);
  return glm::mix(stops[static_cast<std::size_t>(i)],
                  stops[static_cast<std::size_t>(i + 1)],
                  x - static_cast<float>(i));
}

Ramp ramp(const int colors) {
  switch (colors) {
  case 1: // Fire
    return Ramp{
        {glm::vec3{1.0f, 0.95f, 0.6f}, glm::vec3{1.0f, 0.55f, 0.1f}, glm::vec3{0.7f, 0.08f, 0.02f}}
    };
  case 2: // Ice
    return Ramp{
        {glm::vec3{0.85f, 0.95f, 1.0f}, glm::vec3{0.3f, 0.75f, 1.0f}, glm::vec3{0.1f, 0.2f, 0.7f}}
    };
  case 3: // Neon
    return Ramp{
        {glm::vec3{0.3f, 1.0f, 0.6f}, glm::vec3{0.1f, 0.8f, 1.0f}, glm::vec3{0.9f, 0.2f, 0.9f}}
    };
  case 4: // Own colours
    return Ramp{{}, true};
  default: // Blue, violet, orange, as the ring is blue
    return Ramp{
        {glm::vec3{0.35f, 0.55f, 1.0f}, glm::vec3{0.65f, 0.25f, 0.95f}, glm::vec3{1.0f, 0.5f, 0.1f}}
    };
  }
}
} // namespace

std::vector<Segment> TspScene::path(const std::vector<glm::vec3> &points, const std::vector<glm::vec4> &colors) const {
  auto result = std::vector<Segment>{};
  if (points.size() < 2) {
    return result;
  }
  for (std::size_t i = 0; i < points.size(); ++i) {
    const auto j = (i + 1) % points.size();
    const auto &a = points[i];
    const auto &b = points[j];
    if (!sphere()) {
      result.push_back(Segment{a, colors[i], b, colors[j]});
      continue;
    }
    // Lines between points of the sphere bend along it: a few steps along each great circle.
    const auto angle = std::acos(std::clamp(glm::dot(a, b), -1.0f, 1.0f));
    const auto steps = std::max(1, static_cast<int>(angle / 0.05f));
    for (auto s = 0; s < steps; ++s) {
      const auto t0 = static_cast<float>(s) / static_cast<float>(steps);
      const auto t1 = static_cast<float>(s + 1) / static_cast<float>(steps);
      result.push_back(Segment{glm::normalize(glm::mix(a, b, t0)) * 1.002f,
                               glm::mix(colors[i], colors[j], t0),
                               glm::normalize(glm::mix(a, b, t1)) * 1.002f,
                               glm::mix(colors[i], colors[j], t1)});
    }
  }
  return result;
}

std::vector<Segment> TspScene::path(const std::vector<glm::vec3> &points, const glm::vec4 &color) const {
  return path(points, std::vector<glm::vec4>(points.size(), color));
}

std::vector<glm::vec4> TspScene::ring_colors() const {
  const auto &neurons = som_.neurons();
  auto colors = std::vector<glm::vec4>(neurons.size(), ring_color);
  if (ring_coloring_ == 1) {
    // The order along the ring, as a rainbow.
    for (std::size_t i = 0; i < colors.size(); ++i) {
      colors[i] = glm::vec4{hue(static_cast<float>(i) / static_cast<float>(colors.size())), 0.85f};
    }
  } else if (ring_coloring_ == 2 && neuron_speeds_.size() == colors.size()) {
    // Where the network is still pulling hard, hot; where it settled, cold.
    auto fastest = 1e-4f;
    for (const auto speed : neuron_speeds_) {
      fastest = std::max(fastest, speed);
    }
    for (std::size_t i = 0; i < colors.size(); ++i) {
      colors[i] = glm::vec4{movement_color(std::sqrt(neuron_speeds_[i] / fastest)), 0.85f};
    }
  }
  return colors;
}

std::vector<Segment> TspScene::globe_grid() const {
  auto points = std::vector<glm::vec3>{};
  const auto at = [](const float latitude, const float longitude) {
    return glm::vec3{std::cos(latitude) * std::sin(longitude),
                     std::sin(latitude),
                     std::cos(latitude) * std::cos(longitude)};
  };
  for (auto i = 0; i < meridians_; ++i) {
    const auto longitude = glm::two_pi<float>() * static_cast<float>(i) / static_cast<float>(meridians_);
    for (auto j = 0; j < 32; ++j) {
      points.push_back(at(glm::pi<float>() * (static_cast<float>(j) / 32.0f - 0.5f), longitude));
      points.push_back(at(glm::pi<float>() * (static_cast<float>(j + 1) / 32.0f - 0.5f), longitude));
    }
  }
  for (auto i = 1; i <= parallels_; ++i) {
    const auto latitude = glm::pi<float>() * (static_cast<float>(i) / static_cast<float>(parallels_ + 1) - 0.5f);
    for (auto j = 0; j < 48; ++j) {
      points.push_back(at(latitude, glm::two_pi<float>() * static_cast<float>(j) / 48.0f));
      points.push_back(at(latitude, glm::two_pi<float>() * static_cast<float>(j + 1) / 48.0f));
    }
  }
  return segment_pairs(points, glm::vec4{0.3f, 0.35f, 0.6f, grid_brightness_});
}

void TspScene::winner_parts(std::vector<Segment> &segments, std::vector<Dot> &dots) const {
  const auto focus = hovered_city_ >= 0 ? hovered_city_ : (paused_ ? som_.last_city() : -1);
  if (!show_winner_ || focus < 0 || focus >= static_cast<int>(cities_.size()) || som_.neurons().empty()) {
    return;
  }
  const auto density = pixel_density();
  const auto &city = cities_[static_cast<std::size_t>(focus)];
  const auto win = som_.winner(city);
  const auto &neurons = som_.neurons();
  const auto count = static_cast<int>(neurons.size());
  const auto radius = std::max(som_.radius(), 0.5f);
  const auto reach = std::min(count / 2, static_cast<int>(std::ceil(radius * 3.0f)));
  for (auto offset = -reach; offset <= reach; ++offset) {
    const auto index = ((win + offset) % count + count) % count;
    const auto d = static_cast<float>(offset);
    const auto influence = std::exp(-d * d / (2.0f * radius * radius));
    dots.push_back(Dot{
        neurons[static_cast<std::size_t>(index)],
        (3.0f + 4.0f * influence) * density,
        glm::vec4{1.0f, 1.0f, 0.4f, 0.25f + 0.75f * influence}
    });
  }
  constexpr auto yellow = glm::vec4{1.0f, 1.0f, 0.4f, 0.9f};
  segments.push_back(Segment{city, yellow, neurons[static_cast<std::size_t>(win)], yellow});
  dots.push_back(Dot{
      city,
      9.0f * density,
      glm::vec4{1.0f, 1.0f, 0.4f, 0.5f}
  });
}

void TspScene::draw_trails(const glm::mat4 &matrix, const float seconds) {
  const auto keep = std::pow(0.01f, std::max(seconds, 0.0f) / std::max(trail_seconds_, 0.05f));
  trail_image_.begin(width(), height(), keep, matrix, previous_view_projection_, sphere());
  auto s = stroke(matrix);
  s.opaque = true;
  s.width = (line_width_ + 1.0f) * pixel_density();
  s.far_alpha = 0.0f; // the trails stay on the near side, where they can follow the turning sphere
  const auto eye = s.eye;
  const auto facing = [&](const glm::vec3 &p) { return !sphere() || glm::dot(p, eye - p) > 0.0f; };

  auto segments = path(som_.neurons(), ring_colors());
  auto dots = std::vector<Dot>{};
  if (trails_ >= 2 && neuron_size_ > 0.0f) {
    const auto colors = ring_colors();
    for (std::size_t i = 0; i < som_.neurons().size(); ++i) {
      if (facing(som_.neurons()[i])) {
        dots.push_back(Dot{som_.neurons()[i], (neuron_size_ + 0.5f) * pixel_density(), colors[i]});
      }
    }
  }
  if (trails_ >= 3) {
    if (show_som_tour_) {
      auto points = std::vector<glm::vec3>{};
      for (const auto index : som_tour_) {
        points.push_back(cities_[static_cast<std::size_t>(index)]);
      }
      const auto tour = path(points, som_tour_color);
      segments.insert(segments.end(), tour.begin(), tour.end());
    }
    winner_parts(segments, dots);
    if (dragged_city_ >= 0 && dragged_city_ < static_cast<int>(cities_.size())) {
      dots.push_back(Dot{cities_[static_cast<std::size_t>(dragged_city_)], city_size_ * pixel_density(), city_color});
    }
  }
  painter_.segments(segments, s);
  painter_.dots(dots, s);
  trail_image_.end();
}

void TspScene::draw() {
  const auto matrix = view_projection();
  const auto density = pixel_density();
  const auto base = stroke(matrix);
  const auto eye = base.eye;
  const auto facing = [&](const glm::vec3 &p) { return !sphere() || glm::dot(p, eye - p) > 0.0f; };
  const auto solid = sphere() && solid_globe_;

  // The trails first, into their own image, and only what was chosen to leave them.
  if (trails_ != 0 && cities_.size() >= 3) {
    draw_trails(matrix, frame_seconds_);
  } else {
    trail_image_.clear();
  }
  previous_view_projection_ = matrix;

  glViewport(0, 0, width(), height());
  glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
  glDisable(GL_BLEND);
  backdrop_.background(background_);
  if (solid) {
    backdrop_.globe(matrix, eye);
  }
  set_blending(blending_);

  auto grid = base;
  grid.width = density;
  if (sphere()) {
    painter_.segments(globe_grid(), grid);
  } else {
    const auto square = std::vector<glm::vec3>{
        {-1, -1, 0},
        { 1, -1, 0},
        { 1,  1, 0},
        {-1,  1, 0}
    };
    painter_.segments(segment_loop(square, glm::vec4{0.3f, 0.35f, 0.6f, std::min(grid_brightness_ * 1.4f, 1.0f)}),
                      grid);
  }

  if (trails_ != 0 && cities_.size() >= 3) {
    trail_image_.draw(ramp(trail_colors_), trail_brightness_);
  }

  const auto city_path = [&](const std::vector<int> &order) {
    auto points = std::vector<glm::vec3>{};
    for (const auto index : order) {
      points.push_back(cities_[static_cast<std::size_t>(index)]);
    }
    return points;
  };

  // What glows: the tours, the ring and its neurons, the cities.
  auto lines = std::vector<Segment>{};
  if (show_two_opt_ && cities_.size() >= 3) {
    const auto tour = path(city_path(two_opt_tour_), two_opt_color);
    lines.insert(lines.end(), tour.begin(), tour.end());
  }
  if (show_som_tour_ && cities_.size() >= 3) {
    const auto tour = path(city_path(som_tour_), som_tour_color);
    lines.insert(lines.end(), tour.begin(), tour.end());
  }
  auto points = std::vector<Dot>{};
  if (show_ring_) {
    const auto colors = ring_colors();
    const auto ring = path(som_.neurons(), colors);
    lines.insert(lines.end(), ring.begin(), ring.end());
    if (neuron_size_ > 0.0f) {
      for (std::size_t i = 0; i < som_.neurons().size(); ++i) {
        const auto &neuron = som_.neurons()[i];
        if (facing(neuron)) {
          points.push_back(Dot{
              neuron,
              neuron_size_ * density,
              ring_coloring_ == 0 ? neuron_color : glm::vec4{glm::vec3{colors[i]}, 1.0f}
          });
        }
      }
    }
  }
  auto cities = std::vector<Dot>{};
  for (std::size_t i = 0; i < cities_.size(); ++i) {
    const auto &city = cities_[i];
    if (facing(city)) {
      cities.push_back(Dot{city, city_size_ * density, city_color});
    } else if (!solid) {
      cities.push_back(Dot{
          city,
          city_size_ * 0.6f * density,
          glm::vec4{glm::vec3{city_color}, 0.35f}
      });
    }
  }

  if (glow_) {
    // A wide soft copy underneath, always added: light does not cover light.
    set_blending(1);
    auto soft = base;
    soft.glow = true;
    soft.width = glow_width_ * density;
    soft.alpha = glow_strength_ * 0.5f;
    painter_.segments(lines, soft);
    soft.dot_scale = 3.0f;
    soft.alpha = glow_strength_;
    painter_.dots(points, soft);
    painter_.dots(cities, soft);
    set_blending(blending_);
  }
  painter_.segments(lines, base);

  // The flash of a city that just pulled the ring, under the cities.
  if (flashes_) {
    auto flashes = std::vector<Dot>{};
    for (std::size_t i = 0; i < cities_.size() && i < city_flashes_.size(); ++i) {
      if (city_flashes_[i] > 0.02f && facing(cities_[i])) {
        flashes.push_back(Dot{
            cities_[i],
            (city_size_ + 14.0f * city_flashes_[i]) * density,
            glm::vec4{1.0f, 0.8f, 0.35f, 0.6f * city_flashes_[i]}
        });
      }
    }
    auto soft = base;
    soft.glow = true;
    painter_.dots(flashes, soft);
  }

  auto winner_lines = std::vector<Segment>{};
  winner_parts(winner_lines, points);
  painter_.segments(winner_lines, base);
  points.insert(points.end(), cities.begin(), cities.end());
  painter_.dots(points, base);

  set_blending(0);
  if (show_chart_) {
    draw_chart();
  }
  if (show_numbers_) {
    auto text = std::vector<std::string>{};
    if (cities_.size() >= 3) {
      const auto difference = two_opt_length_ > 0.0f ? (som_length_ / two_opt_length_ - 1.0f) * 100.0f : 0.0f;
      text.push_back("NETWORK " + format("%.3f", som_length_) + "   2-OPT " + format("%.3f", two_opt_length_) + "   " +
                     (difference >= 0.0f ? "+" : "") + format("%.1f", difference) + "%");
    } else {
      text.emplace_back("CLICK TO ADD CITIES");
    }
    text.push_back("ITERATION " + std::to_string(som_.iterations()) + "   RADIUS " + format("%.1f", som_.radius()) +
                   "   RATE " + format("%.3f", som_.learning_rate()) + (som_.settled() ? "   SETTLED" : ""));
    text.push_back("CITIES " + std::to_string(cities_.size()) + "   NEURONS " + std::to_string(som_.neurons().size()));
    draw_text(text, glm::vec2{10.0f * density});
  }

  glDisable(GL_BLEND);
  glBlendEquation(GL_FUNC_ADD);
  gp::gl::VertexArrayObject::unbind();
  glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void TspScene::draw_chart() {
  // The length of the tour of the network over the last half minute, against the length of 2-opt.
  if (history_.size() < 2 || two_opt_length_ <= 0.0f) {
    return;
  }
  const auto w = static_cast<float>(width());
  const auto h = static_cast<float>(height());
  const auto density = pixel_density();
  const auto box = glm::vec4{12.0f * density,
                             h - 12.0f * density - std::min(h * 0.2f, 140.0f * density),
                             std::min(w * 0.35f, 320.0f * density),
                             std::min(h * 0.2f, 140.0f * density)};
  const auto pixels = glm::ortho(0.0f, w, h, 0.0f, -1.0f, 1.0f);

  auto top = two_opt_length_;
  for (const auto value : history_) {
    top = std::max(top, value);
  }
  const auto bottom = two_opt_length_ * 0.9f;
  const auto to_box = [&](const float x, const float value) {
    const auto y = (value - bottom) / std::max(top - bottom, 1e-4f);
    return glm::vec3{box.x + x * box.z, box.y + (1.0f - y) * box.w, 0.0f};
  };

  auto s = Stroke{
      .matrix = pixels,
      .viewport = glm::vec2{w, h},
      .width = density
  };
  painter_.segments(segment_loop(
                        {
                            {        box.x,         box.y, 0},
                            {box.x + box.z,         box.y, 0},
                            {box.x + box.z, box.y + box.w, 0},
                            {        box.x, box.y + box.w, 0}
  },
                        glm::vec4{1.0f, 1.0f, 1.0f, 0.25f}),
                    s);
  painter_.segments(segment_strip({to_box(0.0f, two_opt_length_), to_box(1.0f, two_opt_length_)}, two_opt_color), s);
  auto curve = std::vector<glm::vec3>{};
  for (std::size_t i = 0; i < history_.size(); ++i) {
    curve.push_back(to_box(static_cast<float>(i) / static_cast<float>(history_length - 1), history_[i]));
  }
  painter_.segments(segment_strip(curve, som_tour_color), s);
}

void TspScene::draw_text(const std::vector<std::string> &lines, const glm::vec2 &origin) {
  const auto density = pixel_density();
  const auto pixel = std::max(2.0f, std::round(2.0f * density));
  auto dots = std::vector<Dot>{};
  auto y = origin.y;
  for (const auto &line : lines) {
    auto x = origin.x;
    for (const auto character : line) {
      const auto glyph = std::ranges::find(glyphs, character, &Glyph::character);
      if (glyph != glyphs.end()) {
        for (auto row = 0; row < 5; ++row) {
          for (auto column = 0; column < 3; ++column) {
            if ((glyph->rows[static_cast<std::size_t>(row)] >> (2 - column)) & 1) {
              const auto center = glm::vec3{x + (static_cast<float>(column) + 0.5f) * pixel,
                                            y + (static_cast<float>(row) + 0.5f) * pixel,
                                            0.0f};
              dots.push_back(Dot{
                  center,
                  pixel / 2.0f,
                  glm::vec4{1.0f, 1.0f, 1.0f, 0.85f}
              });
            }
          }
        }
      }
      x += 4.0f * pixel;
    }
    y += 8.0f * pixel;
  }
  const auto w = static_cast<float>(width());
  const auto h = static_cast<float>(height());
  painter_.dots(dots,
                Stroke{
                    .matrix = glm::ortho(0.0f, w, h, 0.0f, -1.0f, 1.0f),
                    .viewport = glm::vec2{w, h}
  },
                true);
}
} // namespace tsp
