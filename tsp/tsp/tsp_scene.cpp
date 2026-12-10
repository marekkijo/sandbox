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

constexpr auto line_vertex_shader = R"glsl(
layout(location = 0) in vec3 position;

uniform mat4 matrix;

void main() { gl_Position = matrix * vec4(position, 1.0); }
)glsl";

constexpr auto line_fragment_shader = R"glsl(
#ifdef GL_ES
precision highp float;
#endif

uniform vec4 color;

out vec4 frag_color;

void main() { frag_color = color; }
)glsl";

constexpr auto dot_vertex_shader = R"glsl(
layout(location = 0) in vec2 corner;
layout(location = 1) in vec4 position_size;
layout(location = 2) in vec4 color;

uniform mat4 matrix;
uniform vec2 viewport;

out vec2 local;
out vec4 dot_color;

void main() {
  // A square of a size in pixels around the projected point.
  vec4 clip = matrix * vec4(position_size.xyz, 1.0);
  clip.xy += corner * position_size.w / viewport * 2.0 * clip.w;
  gl_Position = clip;
  local = corner;
  dot_color = color;
}
)glsl";

constexpr auto dot_fragment_shader = R"glsl(
#ifdef GL_ES
precision highp float;
#endif

uniform int square;

in vec2 local;
in vec4 dot_color;

out vec4 frag_color;

void main() {
  float alpha = 1.0;
  if (square == 0) {
    float r = length(local);
    alpha = 1.0 - smoothstep(0.75, 1.0, r);
  }
  if (alpha <= 0.0) {
    discard;
  }
  frag_color = vec4(dot_color.rgb, dot_color.a * alpha);
}
)glsl";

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
  c.choice("Surface", surface_, {"Plane", "Sphere"}).keys(Key::G).on_change([this]() { new_cities(); });
  c.choice("Cities", layout_, {"Random", "Clusters", "Circle", "Grid", "Letters"}).keys(Key::Y).on_change([this]() {
    new_cities();
  });
  c.range("Number of cities", city_count_, 5, 1000).keys(Key::Minus, Key::Equals).step(5).on_change([this]() {
    new_cities();
  });
  c.action("New cities", [this]() { new_cities(); }).keys(Key::R);
  c.choice("A click", click_mode_, {"Adds a city", "Makes new cities"}).keys(Key::K);
  c.action("Remove all cities", [this]() {
     cities_.clear();
     cities_changed();
   }).keys(Key::C);

  c.range("Neurons per city", neurons_per_city_, 1.0f, 6.0f).on_change([this]() { restart(); });
  c.range("Learning rate", learning_rate_, 0.05f, 1.0f).on_change([this]() { restart(); });
  c.range("Rate half-life", rate_half_life_, 500.0f, 60000.0f).step(500.0).on_change([this]() { restart(); });
  c.range("Neighbourhood", start_radius_, 0.01f, 0.5f).on_change([this]() { restart(); });
  c.range("Neighbourhood half-life", radius_half_life_, 200.0f, 20000.0f).step(100.0).on_change([this]() {
    restart();
  });
  c.range("Iterations per frame", iterations_per_frame_, 1, 2000).keys(Key::LeftBracket, Key::RightBracket);
  c.toggle("Pause", paused_).keys(Key::Space);
  c.action("One iteration", [this]() {
     paused_ = true;
     som_.step(cities_, parameters(), sphere());
   }).keys(Key::Period);
  c.action("Learn again", [this]() { restart(); }).keys(Key::Return);

  c.toggle("Ring of neurons", show_ring_).keys(Key::N);
  c.toggle("Tour of the network", show_som_tour_).keys(Key::T);
  c.toggle("Tour of 2-opt", show_two_opt_).keys(Key::Number2);
  c.toggle("Winner and neighbours", show_winner_).keys(Key::W);
  c.toggle("Chart", show_chart_).keys(Key::H);
  c.toggle("Numbers", show_numbers_).keys(Key::I);
  c.toggle("Sphere turns", turning_).keys(Key::U).when([this]() { return sphere(); });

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
  line_program_ = gp::gl::create_shader_program_from_source(line_vertex_shader, line_fragment_shader);
  dot_program_ = gp::gl::create_shader_program_from_source(dot_vertex_shader, dot_fragment_shader);

  line_vao_ = std::make_unique<gp::gl::VertexArrayObject>();
  line_buffer_ = std::make_unique<gp::gl::BufferObject>(GL_ARRAY_BUFFER);
  line_vao_->bind();
  line_buffer_->bind();
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), nullptr);

  dot_vao_ = std::make_unique<gp::gl::VertexArrayObject>();
  dot_corners_ = std::make_unique<gp::gl::BufferObject>(GL_ARRAY_BUFFER);
  dot_buffer_ = std::make_unique<gp::gl::BufferObject>(GL_ARRAY_BUFFER);
  constexpr auto corners = std::array<float, 8>{-1.0f, -1.0f, 1.0f, -1.0f, -1.0f, 1.0f, 1.0f, 1.0f};
  dot_vao_->bind();
  dot_corners_->bind();
  dot_corners_->set_data(sizeof(corners), corners.data(), GL_STATIC_DRAW);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, nullptr);
  dot_buffer_->bind();
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(Dot), nullptr);
  glVertexAttribDivisor(1, 1);
  glEnableVertexAttribArray(2);
  glVertexAttribPointer(2,
                        4,
                        GL_FLOAT,
                        GL_FALSE,
                        sizeof(Dot),
                        reinterpret_cast<const void *>(offsetof(Dot, color))); // NOLINT
  glVertexAttribDivisor(2, 1);
  gp::gl::VertexArrayObject::unbind();
}

void TspScene::teardown() {
  dot_buffer_.reset();
  dot_corners_.reset();
  dot_vao_.reset();
  line_buffer_.reset();
  line_vao_.reset();
  dot_program_.reset();
  line_program_.reset();
}

void TspScene::update(const float seconds) {
  if (sphere() && turning_ && !pressed_) {
    camera_.rotation.y = std::fmod(camera_.rotation.y + 8.0f * seconds, 360.0f);
  }
  if (!paused_ && cities_.size() >= 3) {
    for (auto i = 0; i < iterations_per_frame_; ++i) {
      if (!som_.step(cities_, parameters(), sphere())) {
        break;
      }
    }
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

std::vector<glm::vec3> TspScene::on_sphere_path(const std::vector<glm::vec3> &points, const bool closed) const {
  // Lines between points of the sphere bend along it: a few steps along each great circle.
  if (!sphere() || points.size() < 2) {
    return points;
  }
  auto result = std::vector<glm::vec3>{};
  const auto count = closed ? points.size() : points.size() - 1;
  for (std::size_t i = 0; i < count; ++i) {
    const auto &a = points[i];
    const auto &b = points[(i + 1) % points.size()];
    const auto angle = std::acos(std::clamp(glm::dot(a, b), -1.0f, 1.0f));
    const auto steps = std::max(1, static_cast<int>(angle / 0.05f));
    for (auto s = 0; s < steps; ++s) {
      const auto t0 = static_cast<float>(s) / static_cast<float>(steps);
      const auto t1 = static_cast<float>(s + 1) / static_cast<float>(steps);
      result.push_back(glm::normalize(glm::mix(a, b, t0)) * 1.002f);
      result.push_back(glm::normalize(glm::mix(a, b, t1)) * 1.002f);
    }
  }
  return result;
}

void TspScene::draw_lines(const std::vector<glm::vec3> &points,
                          const GLenum mode,
                          const glm::mat4 &matrix,
                          const glm::vec4 &color) {
  if (points.size() < 2) {
    return;
  }
  line_program_->use();
  line_program_->set_uniform("matrix", matrix);
  line_program_->set_uniform("color", color);
  line_vao_->bind();
  line_buffer_->bind();
  line_buffer_->set_data(static_cast<GLsizeiptr>(points.size() * sizeof(glm::vec3)), points.data(), GL_STREAM_DRAW);
  glDrawArrays(mode, 0, static_cast<GLsizei>(points.size()));
}

void TspScene::draw_dots(const std::vector<Dot> &dots, const glm::mat4 &matrix) {
  if (dots.empty()) {
    return;
  }
  dot_program_->use();
  dot_program_->set_uniform("matrix", matrix);
  dot_program_->set_uniform("viewport", glm::vec2{static_cast<float>(width()), static_cast<float>(height())});
  dot_program_->set_uniform("square", 0);
  dot_vao_->bind();
  dot_buffer_->bind();
  dot_buffer_->set_data(static_cast<GLsizeiptr>(dots.size() * sizeof(Dot)), dots.data(), GL_STREAM_DRAW);
  glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, static_cast<GLsizei>(dots.size()));
}

void TspScene::draw() {
  glViewport(0, 0, width(), height());
  glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
  glEnable(GL_BLEND);
  // The alpha of the window stays 1: in the browser the page would show through it.
  glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE);

  const auto matrix = view_projection();
  const auto density = pixel_density();
  const auto eye = glm::vec3{
      glm::inverse(camera_.view()) * glm::vec4{0.0f, 0.0f, 0.0f, 1.0f}
  };
  const auto facing = [&](const glm::vec3 &p) { return !sphere() || glm::dot(p, eye - p) > 0.0f; };

  if (sphere()) {
    // The sphere as a faint globe of meridians and parallels, the far side fainter.
    auto globe = std::vector<glm::vec3>{};
    for (auto i = 0; i < 12; ++i) {
      const auto longitude = glm::two_pi<float>() * static_cast<float>(i) / 12.0f;
      for (auto j = 0; j < 32; ++j) {
        const auto a = glm::pi<float>() * (static_cast<float>(j) / 32.0f - 0.5f);
        const auto b = glm::pi<float>() * (static_cast<float>(j + 1) / 32.0f - 0.5f);
        globe.emplace_back(std::cos(a) * std::sin(longitude), std::sin(a), std::cos(a) * std::cos(longitude));
        globe.emplace_back(std::cos(b) * std::sin(longitude), std::sin(b), std::cos(b) * std::cos(longitude));
      }
    }
    for (auto i = 1; i < 6; ++i) {
      const auto latitude = glm::pi<float>() * (static_cast<float>(i) / 6.0f - 0.5f);
      for (auto j = 0; j < 48; ++j) {
        const auto a = glm::two_pi<float>() * static_cast<float>(j) / 48.0f;
        const auto b = glm::two_pi<float>() * static_cast<float>(j + 1) / 48.0f;
        globe.emplace_back(std::cos(latitude) * std::sin(a), std::sin(latitude), std::cos(latitude) * std::cos(a));
        globe.emplace_back(std::cos(latitude) * std::sin(b), std::sin(latitude), std::cos(latitude) * std::cos(b));
      }
    }
    draw_lines(globe, GL_LINES, matrix, glm::vec4{0.3f, 0.35f, 0.6f, 0.25f});
  } else {
    const auto square = std::vector<glm::vec3>{
        {-1, -1, 0},
        { 1, -1, 0},
        { 1,  1, 0},
        {-1,  1, 0}
    };
    draw_lines(square, GL_LINE_LOOP, matrix, glm::vec4{0.3f, 0.35f, 0.6f, 0.35f});
  }

  const auto path = [&](const std::vector<int> &order) {
    auto points = std::vector<glm::vec3>{};
    for (const auto index : order) {
      points.push_back(cities_[static_cast<std::size_t>(index)]);
    }
    return points;
  };
  const auto draw_path = [&](const std::vector<glm::vec3> &points, const glm::vec4 &color) {
    if (sphere()) {
      draw_lines(on_sphere_path(points, true), GL_LINES, matrix, color);
    } else {
      draw_lines(points, GL_LINE_LOOP, matrix, color);
    }
  };

  if (show_two_opt_ && cities_.size() >= 3) {
    draw_path(path(two_opt_tour_), two_opt_color);
  }
  if (show_som_tour_ && cities_.size() >= 3) {
    draw_path(path(som_tour_), som_tour_color);
  }

  auto dots = std::vector<Dot>{};
  if (show_ring_) {
    draw_path(som_.neurons(), ring_color);
    for (const auto &neuron : som_.neurons()) {
      if (facing(neuron)) {
        dots.push_back(Dot{neuron, 2.5f * density, neuron_color});
      }
    }
  }

  // The winner of the city under the pointer (or of the last iteration when stepping) and the neighbours it pulls.
  const auto focus = hovered_city_ >= 0 ? hovered_city_ : (paused_ ? som_.last_city() : -1);
  if (show_winner_ && focus >= 0 && focus < static_cast<int>(cities_.size())) {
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
    draw_lines({city, neurons[static_cast<std::size_t>(win)]}, GL_LINES, matrix, glm::vec4{1.0f, 1.0f, 0.4f, 0.9f});
    dots.push_back(Dot{
        city,
        9.0f * density,
        glm::vec4{1.0f, 1.0f, 0.4f, 0.5f}
    });
  }

  for (const auto &city : cities_) {
    dots.push_back(Dot{
        city,
        (facing(city) ? 5.0f : 3.0f) * density,
        facing(city) ? city_color : glm::vec4{glm::vec3{city_color}, 0.35f}
    });
  }
  draw_dots(dots, matrix);

  if (show_chart_) {
    draw_chart();
  }
  if (show_numbers_) {
    auto lines = std::vector<std::string>{};
    if (cities_.size() >= 3) {
      const auto difference = two_opt_length_ > 0.0f ? (som_length_ / two_opt_length_ - 1.0f) * 100.0f : 0.0f;
      lines.push_back("NETWORK " + format("%.3f", som_length_) + "   2-OPT " + format("%.3f", two_opt_length_) + "   " +
                      (difference >= 0.0f ? "+" : "") + format("%.1f", difference) + "%");
    } else {
      lines.emplace_back("CLICK TO ADD CITIES");
    }
    lines.push_back("ITERATION " + std::to_string(som_.iterations()) + "   RADIUS " + format("%.1f", som_.radius()) +
                    "   RATE " + format("%.3f", som_.learning_rate()) + (som_.settled() ? "   SETTLED" : ""));
    lines.push_back("CITIES " + std::to_string(cities_.size()) + "   NEURONS " + std::to_string(som_.neurons().size()));
    draw_text(lines, glm::vec2{10.0f * density});
  }

  glDisable(GL_BLEND);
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

  draw_lines(
      {
          {        box.x,         box.y, 0},
          {box.x + box.z,         box.y, 0},
          {box.x + box.z, box.y + box.w, 0},
          {        box.x, box.y + box.w, 0}
  },
      GL_LINE_LOOP,
      pixels,
      glm::vec4{1.0f, 1.0f, 1.0f, 0.25f});
  draw_lines({to_box(0.0f, two_opt_length_), to_box(1.0f, two_opt_length_)}, GL_LINES, pixels, two_opt_color);
  auto curve = std::vector<glm::vec3>{};
  for (std::size_t i = 0; i < history_.size(); ++i) {
    curve.push_back(to_box(static_cast<float>(i) / static_cast<float>(history_length - 1), history_[i]));
  }
  draw_lines(curve, GL_LINE_STRIP, pixels, som_tour_color);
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
  dot_program_->use();
  dot_program_->set_uniform("matrix", glm::ortho(0.0f, w, h, 0.0f, -1.0f, 1.0f));
  dot_program_->set_uniform("viewport", glm::vec2{w, h});
  dot_program_->set_uniform("square", 1);
  dot_vao_->bind();
  dot_buffer_->bind();
  dot_buffer_->set_data(static_cast<GLsizeiptr>(dots.size() * sizeof(Dot)), dots.data(), GL_STREAM_DRAW);
  glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, static_cast<GLsizei>(dots.size()));
}
} // namespace tsp
