#include "tweener_scene.hpp"

#include <glm/common.hpp>

#include <algorithm>
#include <cmath>
#include <random>
#include <stdexcept>
#include <utility>

namespace tweener_demo {
namespace {
// The names of tweener::TWEENtype, in its order.
constexpr std::array<const char *, TweenerScene::easing_count> easing_names{
    "LINEAR",     "IN_QUAD",     "OUT_QUAD",      "INOUT_QUAD",   "IN_CUBIC",    "OUT_CUBIC",     "INOUT_CUBIC",
    "IN_QUART",   "OUT_QUART",   "INOUT_QUART",   "IN_QUINT",     "OUT_QUINT",   "INOUT_QUINT",   "IN_SINE",
    "OUT_SINE",   "INOUT_SINE",  "IN_EXPO",       "OUT_EXPO",     "INOUT_EXPO",  "IN_CIRC",       "OUT_CIRC",
    "INOUT_CIRC", "IN_ELASTIC",  "OUT_ELASTIC",   "INOUT_ELASTIC", "IN_BACK",    "OUT_BACK",      "INOUT_BACK",
    "IN_BOUNCE",  "OUT_BOUNCE",  "INOUT_BOUNCE"};

// Midnight, the colors of the web page.
constexpr std::uint32_t background = 0x0b1020;
constexpr std::uint32_t panel = 0x141b33;
constexpr std::uint32_t panel_hover = 0x1f2850;
constexpr std::uint32_t corner_fill = 0x070a16; // the corner plot of the Point view, darker than the area under it
constexpr std::uint32_t grid = 0x2a3358;
constexpr std::uint32_t text_dim = 0x8b93b8;
constexpr std::uint32_t text_bright = 0xe6e9f5;
constexpr std::uint32_t accent = 0x8b7cff;
constexpr std::uint32_t accent_light = 0xc6bdff;
constexpr std::uint32_t linear_gray = 0x5d6688;

// The values of the elastic and back easings leave 0..1: the plots show -0.5..1.5.
constexpr auto plot_min = -0.5f;
constexpr auto plot_max = 1.5f;
constexpr auto pause_seconds = 0.8f;
constexpr auto idle_seconds = 1.5f;
constexpr std::size_t trail_length = 90u;

bool inside(const SDL_FRect &box, const glm::vec2 p) {
  return p.x >= box.x && p.y >= box.y && p.x < box.x + box.w && p.y < box.y + box.h;
}

glm::vec2 plot_point(const SDL_FRect &box, const glm::vec2 sample) {
  return {box.x + sample.x * box.w, box.y + box.h * (1.0f - (sample.y - plot_min) / (plot_max - plot_min))};
}
} // namespace

TweenerScene::TweenerScene()
    : demo::Scene2D{"Tweener"} {}

TweenerScene::~TweenerScene() = default;

void TweenerScene::tween_finished(const tweener::TWEENid id, void *obj) {
  auto *scene = static_cast<TweenerScene *>(obj);
  if (id == scene->time_id_) {
    scene->curves_running_ = false;
    scene->pause_ = pause_seconds;
    return;
  }
  for (auto &trip : scene->trips_) {
    if (trip.id == id) {
      trip.done = true;
    }
    if (trip.linear_id == id) {
      trip.linear_done = true;
    }
  }
}

void TweenerScene::setup() {
  if (!TTF_Init()) {
    throw std::runtime_error{"Couldn't initialize TTF: " + std::string{SDL_GetError()}};
  }
  font_.reset(TTF_OpenFont("data/JetBrainsMono-Regular.ttf", 12.0f * pixel_density()));
  if (!font_) {
    throw std::runtime_error{"Couldn't load the font: " + std::string{SDL_GetError()}};
  }

  std::vector<std::string> names(easing_names.begin(), easing_names.end());
  controls().choice("View", view_, {"Curves", "Point"}).keys(demo::Key::V);
  controls()
      .choice("Easing", easing_, names)
      .keys(demo::Key::LeftBracket, demo::Key::RightBracket)
      .when([this]() { return view_ == 1; });
  controls().range("Duration (s)", duration_, 0.3f, 4.0f).step(0.1).keys(demo::Key::Minus, demo::Key::Equals);
  controls().toggle("Compare with LINEAR", compare_).keys(demo::Key::L).when([this]() { return view_ == 1; });
  controls().pointer(demo::PointerInput::Tap,
                     "Curves: open an easing in the Point view; Point: send the point there, or tap the curve in the "
                     "corner to go back");

  start_curves();
}

void TweenerScene::teardown() {
  labels_.clear();
  font_.reset();
  TTF_Quit();
}

void TweenerScene::start_curves() {
  // The time axis and the 31 values start together and run for the same time.
  time_ = 0.0f;
  tweener::TWEEN time_tween(static_cast<unsigned int>(duration_ms()), tweener::LINEAR, 0, &tween_finished, this);
  time_tween.addParam(&time_, 1.0f);
  time_id_ = tw_.addTween(time_tween);
  for (auto i = 0; i < easing_count; ++i) {
    auto &curve = curves_[static_cast<std::size_t>(i)];
    curve.value = 0.0f;
    curve.samples.clear();
    tweener::TWEEN tween(static_cast<unsigned int>(duration_ms()), static_cast<tweener::TWEENtype>(i));
    tween.addParam(&curve.value, 1.0f);
    tw_.addTween(tween);
  }
  curves_running_ = true;
}

void TweenerScene::sample_curves() {
  for (auto &curve : curves_) {
    curve.samples.emplace_back(time_, curve.value);
  }
}

int TweenerScene::duration_ms() const { return static_cast<int>(std::lround(duration_ * 1000.0f)); }

void TweenerScene::update(const float seconds) {
  const auto was_running = curves_running_;
  tw_.makeStep();
  if (was_running) {
    sample_curves();
    if (!curves_running_) {
      for (auto &curve : curves_) {
        curve.previous = curve.samples;
      }
    }
  } else {
    pause_ -= seconds;
    if (pause_ <= 0.0f) {
      start_curves();
    }
  }

  trips_.remove_if([](const Trip &trip) { return trip.done && trip.linear_done; });
  if (!trips_.empty()) {
    point_ = trips_.back().position;
    point_linear_ = trips_.back().linear;
    idle_ = 0.0f;
  } else {
    idle_ += seconds;
  }
  trail_.push_back(point_);
  if (trail_.size() > trail_length) {
    trail_.erase(trail_.begin());
  }

  // Without taps the point keeps moving on its own.
  if (view_ == 1 && idle_ > idle_seconds) {
    static std::mt19937 random{std::random_device{}()};
    std::uniform_real_distribution<float> place(0.1f, 0.9f);
    send_point({place(random), place(random)});
  }
}

void TweenerScene::pointer_pressed(const glm::vec2 &position) {
  pointer_ = position;
  if (view_ == 0) {
    // A tap on a curve opens the Point view with that easing.
    if (const auto easing = curve_at(position); easing >= 0) {
      easing_ = easing;
      view_ = 1;
      idle_ = 0.0f;
    }
    return;
  }
  // A tap on the curve in the corner goes back to all the curves.
  const auto corner = corner_plot();
  if (inside(corner, position)) {
    view_ = 0;
    return;
  }
  const auto area = point_area();
  if (area.w <= 0.0f || area.h <= 0.0f) {
    return;
  }
  const auto target = glm::vec2{(position.x - area.x) / area.w, (position.y - area.y) / area.h};
  send_point(glm::clamp(target, glm::vec2{0.0f}, glm::vec2{1.0f}));
}

void TweenerScene::pointer_hovered(const glm::vec2 &position) { pointer_ = position; }

int TweenerScene::curve_at(const glm::vec2 position) const {
  for (auto i = 0; i < easing_count; ++i) {
    const auto cell = curve_cell(i);
    if (inside(cell, position)) {
      return i;
    }
  }
  return -1;
}

void TweenerScene::send_point(const glm::vec2 target) {
  target_ = target;
  idle_ = 0.0f;
  auto &trip = trips_.emplace_back();
  trip.position = point_;
  trip.linear = point_linear_;

  tweener::TWEEN tween(static_cast<unsigned int>(duration_ms()), static_cast<tweener::TWEENtype>(easing_), 0,
                       &tween_finished, this);
  tween.addParam(&trip.position.x, target.x);
  tween.addParam(&trip.position.y, target.y);
  trip.id = tw_.addTween(tween);

  tweener::TWEEN linear(static_cast<unsigned int>(duration_ms()), tweener::LINEAR, 0, &tween_finished, this);
  linear.addParam(&trip.linear.x, target.x);
  linear.addParam(&trip.linear.y, target.y);
  trip.linear_id = tw_.addTween(linear);
}

void TweenerScene::draw() {
  set_color(background);
  r().clear();
  if (view_ == 0) {
    draw_curves();
  } else {
    draw_point();
  }
}

// The cell of each easing in the Curves view: the grid with the largest cells that fits the window.
SDL_FRect TweenerScene::curve_cell(const int easing) const {
  const auto w = static_cast<float>(width());
  const auto h = static_cast<float>(height());
  const auto margin = 12.0f * pixel_density();
  auto best_cols = 1;
  auto best_size = 0.0f;
  for (auto cols = 1; cols <= easing_count; ++cols) {
    const auto rows = (easing_count + cols - 1) / cols;
    const auto size = std::min((w - margin) / static_cast<float>(cols), (h - margin) / static_cast<float>(rows));
    if (size > best_size) {
      best_size = size;
      best_cols = cols;
    }
  }
  const auto rows = (easing_count + best_cols - 1) / best_cols;
  const auto cell_w = (w - margin) / static_cast<float>(best_cols);
  const auto cell_h = (h - margin) / static_cast<float>(rows);
  const auto col = easing % best_cols;
  const auto row = easing / best_cols;
  return SDL_FRect{margin + static_cast<float>(col) * cell_w, margin + static_cast<float>(row) * cell_h,
                   cell_w - margin, cell_h - margin};
}

void TweenerScene::draw_curves() {
  const auto hovered = curve_at(pointer_);
  for (auto i = 0; i < easing_count; ++i) {
    draw_plot(curve_cell(i), curves_[static_cast<std::size_t>(i)], i, true, time_, i == hovered ? panel_hover : panel);
    if (i == hovered) {
      set_color(accent);
      frame(curve_cell(i), 1.5f * pixel_density());
    }
  }
}

void TweenerScene::draw_plot(
    const SDL_FRect &cell, const Curve &curve, const int easing, const bool show_label, const float time,
    const std::uint32_t fill) {
  set_color(fill);
  SDL_RenderFillRect(renderer()->sdl_renderer(), &cell);

  const auto density = pixel_density();
  const auto label_h = show_label ? 18.0f * density : 0.0f;
  const auto pad = 6.0f * density;
  const auto bar_w = 10.0f * density;
  if (show_label) {
    text(easing_names[static_cast<std::size_t>(easing)], cell.x + pad, cell.y + 3.0f * density, text_dim);
  }
  const auto box =
      SDL_FRect{cell.x + pad, cell.y + label_h + pad, cell.w - 3.0f * pad - bar_w, cell.h - label_h - 2.0f * pad};
  if (box.w <= 0.0f || box.h <= 0.0f) {
    return;
  }

  // The lines of the start and the end value.
  set_color(grid);
  for (const auto value : {0.0f, 1.0f}) {
    const auto p = plot_point(box, {0.0f, value});
    SDL_RenderLine(renderer()->sdl_renderer(), box.x, p.y, box.x + box.w, p.y);
  }

  set_color(accent, 70);
  polyline(curve.previous, box);
  set_color(accent_light);
  polyline(curve.samples, box);

  // Where the value is now: on the curve, and as a motion along the bar on the right.
  const auto value = curve.samples.empty() ? (curve.previous.empty() ? 0.0f : curve.previous.back().y)
                                           : curve.samples.back().y;
  const auto head = plot_point(box, {curve.samples.empty() ? 1.0f : time, value});
  set_color(accent);
  disc(head, 3.5f * density);

  const auto bar_x = box.x + box.w + pad + bar_w / 2.0f;
  set_color(grid);
  SDL_RenderLine(renderer()->sdl_renderer(), bar_x, plot_point(box, {0.0f, 0.0f}).y, bar_x,
                 plot_point(box, {0.0f, 1.0f}).y);
  set_color(text_bright);
  disc({bar_x, head.y}, 4.0f * density);
}

SDL_FRect TweenerScene::point_area() const {
  const auto margin = 24.0f * pixel_density();
  return {margin, margin, static_cast<float>(width()) - 2.0f * margin, static_cast<float>(height()) - 2.0f * margin};
}

SDL_FRect TweenerScene::corner_plot() const {
  const auto area = point_area();
  const auto density = pixel_density();
  const auto plot_w = std::min(220.0f * density, area.w * 0.4f);
  const auto plot_h = plot_w * 0.75f;
  return SDL_FRect{area.x + area.w - plot_w - 8.0f * density, area.y + area.h - plot_h - 8.0f * density, plot_w,
                   plot_h};
}

// A frame inside the box, in the current color.
void TweenerScene::frame(const SDL_FRect &box, const float thickness) const {
  auto *sdl = renderer()->sdl_renderer();
  const auto sides = std::array<SDL_FRect, 4>{
      SDL_FRect{box.x, box.y, box.w, thickness},
      SDL_FRect{box.x, box.y + box.h - thickness, box.w, thickness},
      SDL_FRect{box.x, box.y, thickness, box.h},
      SDL_FRect{box.x + box.w - thickness, box.y, thickness, box.h},
  };
  SDL_RenderFillRects(sdl, sides.data(), static_cast<int>(sides.size()));
}

void TweenerScene::draw_point() {
  const auto area = point_area();
  const auto density = pixel_density();
  const auto to_screen = [&area](const glm::vec2 p) { return glm::vec2{area.x + p.x * area.w, area.y + p.y * area.h}; };

  set_color(panel);
  SDL_RenderFillRect(renderer()->sdl_renderer(), &area);

  // The target.
  set_color(grid);
  const auto target = to_screen(target_);
  disc(target, 9.0f * density);
  set_color(panel);
  disc(target, 6.0f * density);

  // The trail of the point, fading out.
  for (std::size_t i = 0; i < trail_.size(); ++i) {
    const auto fade = static_cast<float>(i + 1) / static_cast<float>(trail_.size());
    set_color(accent, static_cast<std::uint8_t>(150.0f * fade));
    disc(to_screen(trail_[i]), (1.5f + 3.0f * fade) * density);
  }

  if (compare_) {
    set_color(linear_gray);
    disc(to_screen(point_linear_), 7.0f * density);
  }
  set_color(text_bright);
  disc(to_screen(point_), 10.0f * density);
  set_color(accent);
  disc(to_screen(point_), 7.0f * density);

  // The chosen easing, its curve in the corner: darker than the area and framed, lit under the mouse, since a tap
  // on it goes back to all the curves.
  const auto cell = corner_plot();
  const auto hovered = inside(cell, pointer_);
  draw_plot(cell, curves_[static_cast<std::size_t>(easing_)], easing_, true, time_,
            hovered ? panel_hover : corner_fill);
  set_color(hovered ? accent : grid);
  frame(cell, (hovered ? 2.0f : 1.5f) * density);
  if (hovered) {
    text("< all curves", cell.x, cell.y - 18.0f * density, accent_light);
  }

  text(std::string{"tweener::"} + easing_names[static_cast<std::size_t>(easing_)], area.x + 10.0f * density,
       area.y + 8.0f * density, text_bright);
  if (compare_) {
    text("gray: tweener::LINEAR", area.x + 10.0f * density, area.y + 26.0f * density, linear_gray);
  }
}

void TweenerScene::set_color(const std::uint32_t rgb, const std::uint8_t alpha) const {
  SDL_SetRenderDrawColor(renderer()->sdl_renderer(), static_cast<std::uint8_t>((rgb >> 16u) & 0xffu),
                         static_cast<std::uint8_t>((rgb >> 8u) & 0xffu), static_cast<std::uint8_t>(rgb & 0xffu),
                         alpha);
}

// A line two pixels wide (per pixel of density) through the samples, as triangles.
void TweenerScene::polyline(const std::vector<glm::vec2> &points, const SDL_FRect &box) const {
  if (points.size() < 2u) {
    return;
  }
  SDL_FColor color;
  SDL_GetRenderDrawColorFloat(renderer()->sdl_renderer(), &color.r, &color.g, &color.b, &color.a);
  const auto half = 1.0f * pixel_density();
  std::vector<SDL_Vertex> vertices;
  vertices.reserve(points.size() * 6u);
  for (std::size_t i = 1; i < points.size(); ++i) {
    const auto a = plot_point(box, points[i - 1]);
    const auto b = plot_point(box, points[i]);
    auto d = b - a;
    const auto length = std::sqrt(d.x * d.x + d.y * d.y);
    if (length < 0.001f) {
      continue;
    }
    d /= length;
    const auto n = glm::vec2{-d.y, d.x} * half;
    const auto quad = std::array<glm::vec2, 6>{a + n, a - n, b + n, b + n, a - n, b - n};
    for (const auto &q : quad) {
      vertices.push_back({{q.x, q.y}, color, {0.0f, 0.0f}});
    }
  }
  SDL_RenderGeometry(renderer()->sdl_renderer(), nullptr, vertices.data(), static_cast<int>(vertices.size()),
                     nullptr, 0);
}

void TweenerScene::disc(const glm::vec2 center, const float radius) const {
  SDL_FColor color;
  SDL_GetRenderDrawColorFloat(renderer()->sdl_renderer(), &color.r, &color.g, &color.b, &color.a);
  constexpr auto segments = 20;
  std::vector<SDL_Vertex> vertices;
  vertices.reserve(segments * 3);
  for (auto i = 0; i < segments; ++i) {
    const auto a0 = 6.2831853f * static_cast<float>(i) / segments;
    const auto a1 = 6.2831853f * static_cast<float>(i + 1) / segments;
    vertices.push_back({{center.x, center.y}, color, {0.0f, 0.0f}});
    vertices.push_back({{center.x + radius * std::cos(a0), center.y + radius * std::sin(a0)}, color, {0.0f, 0.0f}});
    vertices.push_back({{center.x + radius * std::cos(a1), center.y + radius * std::sin(a1)}, color, {0.0f, 0.0f}});
  }
  SDL_RenderGeometry(renderer()->sdl_renderer(), nullptr, vertices.data(), static_cast<int>(vertices.size()),
                     nullptr, 0);
}

void TweenerScene::text(
    const std::string &label, const float x, const float y, const std::uint32_t rgb, const bool centered) {
  auto key = std::make_pair(label, rgb);
  auto it = labels_.find(key);
  if (it == labels_.end()) {
    const auto color = SDL_Color{static_cast<std::uint8_t>((rgb >> 16u) & 0xffu),
                                 static_cast<std::uint8_t>((rgb >> 8u) & 0xffu), static_cast<std::uint8_t>(rgb & 0xffu),
                                 255};
    const auto surface = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>{
        TTF_RenderText_Blended(font_.get(), label.c_str(), 0u, color), &SDL_DestroySurface};
    if (!surface) {
      return;
    }
    auto texture =
        TexturePtr{SDL_CreateTextureFromSurface(renderer()->sdl_renderer(), surface.get()), &SDL_DestroyTexture};
    if (!texture) {
      return;
    }
    it = labels_.emplace(std::move(key), std::move(texture)).first;
  }
  auto w = 0.0f;
  auto h = 0.0f;
  SDL_GetTextureSize(it->second.get(), &w, &h);
  const auto target = SDL_FRect{centered ? x - w / 2.0f : x, y, w, h};
  SDL_RenderTexture(renderer()->sdl_renderer(), it->second.get(), nullptr, &target);
}
} // namespace tweener_demo
