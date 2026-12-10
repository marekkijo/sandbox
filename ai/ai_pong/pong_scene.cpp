#include "pong_scene.hpp"

#include "core/evolution_trainer.hpp"
#include "core/q_learning_trainer.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <format>

namespace ai::pong {
namespace {
constexpr auto background = SDL_Color{14, 17, 23, 255};
constexpr auto field_color = SDL_Color{21, 25, 35, 255};
constexpr auto border_color = SDL_Color{52, 60, 78, 255};
constexpr auto text_color = SDL_Color{230, 233, 240, 255};
constexpr auto muted_color = SDL_Color{140, 148, 165, 255};
constexpr auto agent_color = SDL_Color{76, 201, 240, 255};
constexpr auto player_color = SDL_Color{255, 159, 67, 255};
constexpr auto button_color = SDL_Color{34, 40, 54, 255};
constexpr auto button_hover_color = SDL_Color{46, 54, 72, 255};
constexpr std::array<SDL_Color, 2u> series_colors{
    agent_color,
    SDL_Color{180, 140, 255, 255}
};

constexpr auto margin = 16.0f;
constexpr auto button_height = 32.0f;
constexpr auto gap = 6.0f;
constexpr auto max_steps_per_frame = 40'000.0;
constexpr auto max_speed_budget = std::chrono::milliseconds{10};

bool contains(const SDL_FRect &rect, const float x, const float y) {
  return x >= rect.x && x < rect.x + rect.w && y >= rect.y && y < rect.y + rect.h;
}

std::string speed_label(const int speed) { return speed == 0 ? "max" : std::format("{}x", speed); }
} // namespace

PongScene::PongScene()
    : rng_{std::random_device{}()} {
  trainers_[0] = std::make_unique<QLearningTrainer>(static_cast<std::uint32_t>(rng_()));
  trainers_[1] = std::make_unique<EvolutionTrainer>(static_cast<std::uint32_t>(rng_()));
  match_.serve(rng_);
}

PongScene::~PongScene() = default;

void PongScene::loop(const gp::misc::Event &event) {
  switch (event.type()) {
  case gp::misc::Event::Type::Init:
    width_ = static_cast<float>(event.init().width);
    height_ = static_cast<float>(event.init().height);
    text_ = std::make_unique<TextCache>(r().sdl_renderer(), "data/JetBrainsMono-Regular.ttf");
    SDL_SetRenderDrawBlendMode(r().sdl_renderer(), SDL_BLENDMODE_BLEND);
    last_timestamp_ms_ = event.timestamp();
    break;
  case gp::misc::Event::Type::Quit:
    text_.reset();
    break;
  case gp::misc::Event::Type::Resize:
    width_ = static_cast<float>(event.resize().width);
    height_ = static_cast<float>(event.resize().height);
    break;
  case gp::misc::Event::Type::Key:
    on_key(event.key());
    break;
  case gp::misc::Event::Type::MouseButton:
    on_mouse_button(event.mouse_button());
    break;
  case gp::misc::Event::Type::MouseMove:
    on_mouse_move(event.mouse_move());
    break;
  case gp::misc::Event::Type::Redraw:
    animate(std::min(event.timestamp() - last_timestamp_ms_, max_frame_ms));
    last_timestamp_ms_ = event.timestamp();
    redraw();
    break;
  default:
    break;
  }
}

void PongScene::on_key(const gp::misc::Event::KeyData &key) {
  using ScanCode = gp::misc::Event::ScanCode;
  if (key.action != gp::misc::Event::Action::Pressed) {
    return;
  }
  switch (key.scan_code) {
  case ScanCode::Tab:
    select_trainer((trainer_index_ + 1u) % trainers_.size());
    break;
  case ScanCode::Number1:
  case ScanCode::Number2:
  case ScanCode::Number3:
  case ScanCode::Number4:
    select_speed(static_cast<std::size_t>(key.scan_code) - static_cast<std::size_t>(ScanCode::Number1));
    break;
  case ScanCode::P:
    set_mode(mode_ == Mode::Train ? Mode::Play : Mode::Train);
    break;
  case ScanCode::Space:
    paused_ = !paused_;
    break;
  case ScanCode::R:
    reset_trainer();
    break;
  case ScanCode::Left:
  case ScanCode::Right:
  case ScanCode::A:
  case ScanCode::D:
    pointer_target_.reset(); // the keyboard takes over the paddle from the mouse
    break;
#ifndef __EMSCRIPTEN__
  case ScanCode::Escape:
    request_close();
    break;
#endif
  default:
    break;
  }
}

void PongScene::on_mouse_button(const gp::misc::Event::MouseButtonData &button) {
  if (button.action != gp::misc::Event::Action::Pressed || button.button != gp::misc::Event::MouseButton::Left) {
    return;
  }
  for (const auto &candidate : buttons_) {
    if (contains(candidate.rect, mouse_x_, mouse_y_)) {
      candidate.on_click();
      return;
    }
  }
  if (mode_ == Mode::Play) {
    pointer_target_ = field_x(mouse_x_, mouse_y_);
  }
}

void PongScene::on_mouse_move(const gp::misc::Event::MouseMoveData &move) {
  mouse_x_ = move.x;
  mouse_y_ = move.y;
  if (mode_ != Mode::Play) {
    return;
  }
  // Hovering over the field with the mouse, or dragging a finger anywhere, steers the paddle.
  if (const auto x = field_x(move.x, move.y); x) {
    pointer_target_ = x;
  } else if (move.left_is_down()) {
    const auto field = layout().field;
    pointer_target_ = std::clamp((move.x - field.x) / field.w, 0.0f, 1.0f);
  }
}

void PongScene::select_trainer(const std::size_t index) {
  if (index == trainer_index_) {
    return;
  }
  trainer_index_ = index;
  pending_steps_ = 0.0;
  agent_score_ = 0;
  player_score_ = 0;
}

void PongScene::select_speed(const std::size_t index) {
  speed_index_ = std::min(index, speeds.size() - 1u);
  pending_steps_ = 0.0;
}

void PongScene::set_mode(const Mode mode) {
  mode_ = mode;
  paused_ = false;
  pending_steps_ = 0.0;
  pointer_target_.reset();
  if (mode_ == Mode::Play) {
    match_ = PongEnv{true};
    match_.serve(rng_, false);
    agent_score_ = 0;
    player_score_ = 0;
  }
}

void PongScene::reset_trainer() {
  trainer().reset(static_cast<std::uint32_t>(rng_()));
  pending_steps_ = 0.0;
}

void PongScene::animate(const std::uint64_t time_elapsed_ms) {
  if (paused_) {
    return;
  }
  if (mode_ == Mode::Train) {
    train(time_elapsed_ms);
  } else {
    play(time_elapsed_ms);
  }
}

void PongScene::train(const std::uint64_t time_elapsed_ms) {
  const auto speed = speeds[speed_index_];
  if (speed == 0) {
    // As fast as possible: train in small chunks until the time budget of this frame is used up.
    const auto start = std::chrono::steady_clock::now();
    while (std::chrono::steady_clock::now() - start < max_speed_budget) {
      trainer().train(500u);
    }
    return;
  }

  pending_steps_ += static_cast<double>(time_elapsed_ms) / 1000.0 / PongEnv::time_step * speed;
  pending_steps_ = std::min(pending_steps_, max_steps_per_frame);
  const auto steps = static_cast<std::size_t>(pending_steps_);
  pending_steps_ -= static_cast<double>(steps);
  trainer().train(steps);
}

void PongScene::play(const std::uint64_t time_elapsed_ms) {
  pending_steps_ += static_cast<double>(time_elapsed_ms) / 1000.0 / PongEnv::time_step;
  while (pending_steps_ >= 1.0) {
    pending_steps_ -= 1.0;

    auto top_action = player_action();
    if (pointer_target_) {
      match_.steer_top_paddle_to(*pointer_target_);
      top_action = Action::Stay;
    }
    const auto result = match_.step(trainer().act(match_), top_action);
    if (result.bottom_miss) {
      player_score_++;
      match_.serve(rng_, true);
    } else if (result.top_miss) {
      agent_score_++;
      match_.serve(rng_, false);
    }
  }
}

Action PongScene::player_action() const {
  using ScanCode = gp::misc::Event::ScanCode;
  const auto &keys = *keyboard_state();
  const auto left = keys.is_down(ScanCode::Left) || keys.is_down(ScanCode::A);
  const auto right = keys.is_down(ScanCode::Right) || keys.is_down(ScanCode::D);
  if (left == right) {
    return Action::Stay;
  }
  return left ? Action::Left : Action::Right;
}

PongScene::Layout PongScene::layout() const {
  if (width_ >= height_ * 1.15f) {
    const auto side = std::max(100.0f, std::min(height_ - 2.0f * margin, width_ - 3.0f * margin - 300.0f));
    const auto field = SDL_FRect{margin, (height_ - side) / 2.0f, side, side};
    const auto panel_x = field.x + side + 2.0f * margin;
    return {
        field,
        SDL_FRect{panel_x, margin, width_ - panel_x - margin, height_ - 2.0f * margin},
        true
    };
  }
  const auto side = std::max(100.0f, std::min(width_ - 2.0f * margin, height_ * 0.55f));
  const auto field = SDL_FRect{(width_ - side) / 2.0f, margin, side, side};
  const auto panel_y = field.y + side + margin;
  const auto panel = SDL_FRect{margin, panel_y, width_ - 2.0f * margin, height_ - panel_y - margin};
  return {field, panel, panel.h > 460.0f};
}

std::optional<float> PongScene::field_x(const float window_x, const float window_y) const {
  const auto field = layout().field;
  if (!contains(field, window_x, window_y)) {
    return std::nullopt;
  }
  return (window_x - field.x) / field.w;
}

Trainer &PongScene::trainer() const { return *trainers_[trainer_index_]; }

void PongScene::redraw() {
  r().set_color(background.r, background.g, background.b);
  r().clear();

  const auto current_layout = layout();
  draw_field(current_layout.field);
  draw_panel(current_layout.panel, current_layout.show_keys);

  r().present();
}

void PongScene::draw_field(const SDL_FRect &field) {
  r().set_color(field_color.r, field_color.g, field_color.b);
  r().fill_rect(field);
  r().set_color(border_color.r, border_color.g, border_color.b);
  r().draw_rect(field);
  for (auto x = field.x + 4.0f; x < field.x + field.w; x += 24.0f) {
    r().draw_line(x, field.y + field.h / 2.0f, std::min(x + 12.0f, field.x + field.w), field.y + field.h / 2.0f);
  }

  if (mode_ == Mode::Play) {
    draw_game(field, match_, 255u, true);
    return;
  }

  const auto games = trainer().games();
  const auto best = trainer().best_game();
  const auto faint = static_cast<std::uint8_t>(games.size() > 1u ? 45u : 255u);
  for (auto i = std::size_t{0u}; i < games.size(); i++) {
    if (i != best) {
      draw_game(field, games[i], faint, false);
    }
  }
  draw_game(field, games[best], 255u, true);
}

void PongScene::draw_game(const SDL_FRect &field,
                          const PongEnv &game,
                          const std::uint8_t alpha,
                          const bool highlighted) {
  const auto to_x = [&field](const float x) { return field.x + x * field.w; };
  const auto to_y = [&field](const float y) { return field.y + y * field.h; };

  const auto ball = game.ball_position();
  if (ball.y >= -PongEnv::ball_radius && ball.y <= 1.0f + PongEnv::ball_radius) {
    const auto size = 2.0f * PongEnv::ball_radius * field.w;
    r().set_color(text_color.r, text_color.g, text_color.b, alpha);
    r().fill_rect(SDL_FRect{to_x(ball.x) - size / 2.0f, to_y(ball.y) - size / 2.0f, size, size});
  }

  const auto paddle_w = PongEnv::paddle_width * field.w;
  const auto paddle_h = PongEnv::paddle_height * field.h;
  const auto agent = highlighted ? agent_color : muted_color;
  r().set_color(agent.r, agent.g, agent.b, alpha);
  r().fill_rect(
      SDL_FRect{to_x(game.bottom_paddle()) - paddle_w / 2.0f, field.y + field.h - paddle_h, paddle_w, paddle_h});

  if (game.two_players()) {
    r().set_color(player_color.r, player_color.g, player_color.b, alpha);
    r().fill_rect(SDL_FRect{to_x(game.top_paddle()) - paddle_w / 2.0f, field.y, paddle_w, paddle_h});
  }
}

float PongScene::draw_buttons(const std::vector<Button> &row, const float x, const float y, const float width) {
  const auto count = static_cast<float>(row.size());
  const auto button_width = (width - gap * (count - 1.0f)) / count;
  auto button_x = x;
  for (const auto &button : row) {
    auto placed = button;
    placed.rect = SDL_FRect{button_x, y, button_width, button_height};
    const auto hovered = contains(placed.rect, mouse_x_, mouse_y_);
    const auto fill = placed.active ? agent_color : (hovered ? button_hover_color : button_color);
    r().set_color(fill.r, fill.g, fill.b);
    r().fill_rect(placed.rect);

    const auto label_color = placed.active ? background : text_color;
    const auto size = text_->measure(placed.label, TextCache::Size::Normal);
    text_->draw(placed.label,
                std::round(placed.rect.x + (placed.rect.w - size.x) / 2.0f),
                std::round(placed.rect.y + (placed.rect.h - size.y) / 2.0f),
                label_color,
                TextCache::Size::Normal);

    buttons_.push_back(std::move(placed));
    button_x += button_width + gap;
  }
  return y + button_height + gap;
}

float PongScene::draw_panel(const SDL_FRect &panel, const bool show_keys) {
  buttons_.clear();
  auto y = panel.y;

  y += text_->draw("AI Pong", panel.x, y, text_color, TextCache::Size::Large).y;
  y += text_
           ->draw(mode_ == Mode::Train ? "Watch a paddle learn to play" : "You (top) against the trained agent",
                  panel.x,
                  y,
                  muted_color,
                  TextCache::Size::Small)
           .y +
       margin;

  auto trainer_row = std::vector<Button>{};
  for (auto i = std::size_t{0u}; i < trainers_.size(); i++) {
    trainer_row.push_back(
        {{}, std::string{trainers_[i]->name()}, i == trainer_index_, [this, i] { select_trainer(i); }});
  }
  y = draw_buttons(trainer_row, panel.x, y, panel.w);

  y = draw_buttons(
      {
          {{},      "Train", mode_ == Mode::Train, [this] { set_mode(Mode::Train); }},
          {{}, "Play vs AI",  mode_ == Mode::Play,  [this] { set_mode(Mode::Play); }}
  },
      panel.x,
      y,
      panel.w);

  if (mode_ == Mode::Train) {
    auto speed_row = std::vector<Button>{};
    for (auto i = std::size_t{0u}; i < speeds.size(); i++) {
      speed_row.push_back({{}, speed_label(speeds[i]), i == speed_index_, [this, i] { select_speed(i); }});
    }
    y = draw_buttons(speed_row, panel.x, y, panel.w);
  }

  y = draw_buttons(
      {
          {{}, paused_ ? "Resume" : "Pause", paused_, [this] { paused_ = !paused_; }},
          {{},             "Reset learning",   false,    [this] { reset_trainer(); }}
  },
      panel.x,
      y,
      panel.w);
  y += margin - gap;

  if (mode_ == Mode::Play) {
    const auto agent = text_->draw(std::format("AI {}", agent_score_), panel.x, y, agent_color, TextCache::Size::Large);
    const auto colon = text_->draw(" : ", panel.x + agent.x, y, muted_color, TextCache::Size::Large);
    text_->draw(std::format("{} You", player_score_),
                panel.x + agent.x + colon.x,
                y,
                player_color,
                TextCache::Size::Large);
    y += agent.y + gap;
    y += text_
             ->draw(std::format("Agent: best of {} so far", trainer().name()),
                    panel.x,
                    y,
                    muted_color,
                    TextCache::Size::Small)
             .y;
    y += text_
             ->draw("Move: drag or point on the field, or \xe2\x86\x90 \xe2\x86\x92 / A D",
                    panel.x,
                    y,
                    muted_color,
                    TextCache::Size::Small)
             .y;
  } else {
    for (const auto &line : trainer().stats()) {
      y += text_->draw(line, panel.x, y, text_color, TextCache::Size::Normal).y;
    }
  }
  y += margin;

  const auto keys = std::vector<std::string>{
      "Tab        switch learner",
      "1 2 3 4    training speed",
      "P          train / play",
      "Space      pause    R  reset",
      "\xe2\x86\x90 \xe2\x86\x92 / A D  your paddle (or mouse, touch)",
  };
  const auto line_height = text_->measure("Ag", TextCache::Size::Small).y;
  const auto keys_height = show_keys ? static_cast<float>(keys.size()) * line_height + margin : 0.0f;

  const auto chart_height = panel.y + panel.h - keys_height - y;
  if (mode_ == Mode::Train && chart_height > 90.0f) {
    draw_chart(SDL_FRect{panel.x, y, panel.w, chart_height - margin});
  }

  if (show_keys) {
    auto key_y = panel.y + panel.h - static_cast<float>(keys.size()) * line_height;
    for (const auto &line : keys) {
      key_y += text_->draw(line, panel.x, key_y, muted_color, TextCache::Size::Small).y;
    }
  }
  return y;
}

void PongScene::draw_chart(const SDL_FRect &rect) {
  const auto series = trainer().chart();
  const auto title_height =
      text_->draw("Hits per game over time", rect.x, rect.y, muted_color, TextCache::Size::Small).y + gap;

  auto legend_x = rect.x;
  const auto legend_y = rect.y + title_height;
  for (auto i = std::size_t{0u}; i < series.size(); i++) {
    const auto color = series_colors[i % series_colors.size()];
    legend_x += text_
                    ->draw(std::format("\xe2\x96\xa0 {}   ", series[i].label),
                           legend_x,
                           legend_y,
                           color,
                           TextCache::Size::Small)
                    .x;
  }

  const auto plot = SDL_FRect{rect.x, legend_y + title_height, rect.w, rect.h - 2.0f * title_height};
  if (plot.h < 30.0f) {
    return;
  }
  r().set_color(field_color.r, field_color.g, field_color.b);
  r().fill_rect(plot);
  r().set_color(border_color.r, border_color.g, border_color.b);
  r().draw_rect(plot);

  auto top = 1.0f;
  for (const auto &line : series) {
    for (const auto value : line.values) {
      top = std::max(top, value);
    }
  }
  top = std::ceil(top / 5.0f) * 5.0f;
  text_->draw(std::format("{:.0f}", top), plot.x + 4.0f, plot.y + 2.0f, muted_color, TextCache::Size::Small);

  for (auto i = std::size_t{0u}; i < series.size(); i++) {
    const auto &values = series[i].values;
    if (values.size() < 2u) {
      continue;
    }
    auto points = std::vector<SDL_FPoint>(values.size());
    for (auto p = std::size_t{0u}; p < values.size(); p++) {
      points[p] = SDL_FPoint{
          plot.x + plot.w * static_cast<float>(p) / static_cast<float>(values.size() - 1u),
          plot.y + plot.h - plot.h * values[p] / top,
      };
    }
    const auto color = series_colors[i % series_colors.size()];
    SDL_SetRenderDrawColor(r().sdl_renderer(), color.r, color.g, color.b, color.a);
    SDL_RenderLines(r().sdl_renderer(), points.data(), static_cast<int>(points.size()));
  }
}
} // namespace ai::pong
