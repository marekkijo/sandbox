#pragma once

#include "core/pong_env.hpp"
#include "core/trainer.hpp"
#include "text_cache.hpp"

#include <gp/sdl/scene_2d.hpp>

#include <array>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <random>
#include <string>
#include <vector>

namespace ai::pong {
/**
 * @brief Watch two learning methods teach a paddle to play Pong, then play against the result.
 *
 * Train mode runs the selected trainer at the selected speed and shows its games and progress. Play mode puts the
 * best agent of the selected trainer at the bottom and the player at the top.
 */
class PongScene : public gp::sdl::Scene2D {
public:
  PongScene();
  ~PongScene() override;

  PongScene(const PongScene &) = delete;
  PongScene &operator=(const PongScene &) = delete;
  PongScene(PongScene &&) = delete;
  PongScene &operator=(PongScene &&) = delete;

private:
  enum class Mode : std::uint8_t {
    Train,
    Play,
  };

  struct Button {
    SDL_FRect rect;
    std::string label;
    bool active;
    std::function<void()> on_click;
  };

  struct Layout {
    SDL_FRect field;
    SDL_FRect panel;
    bool show_keys;
  };

  static constexpr std::array<int, 4u> speeds{1, 10, 100, 0}; // 0 = as fast as possible
  static constexpr std::uint64_t max_frame_ms{250u};

  void loop(const gp::misc::Event &event) override;

  void on_key(const gp::misc::Event::KeyData &key);
  void on_mouse_button(const gp::misc::Event::MouseButtonData &button);
  void on_mouse_move(const gp::misc::Event::MouseMoveData &move);

  void select_trainer(const std::size_t index);
  void select_speed(const std::size_t index);
  void set_mode(const Mode mode);
  void reset_trainer();

  void animate(const std::uint64_t time_elapsed_ms);
  void train(const std::uint64_t time_elapsed_ms);
  void play(const std::uint64_t time_elapsed_ms);
  [[nodiscard]] Action player_action() const;

  [[nodiscard]] Layout layout() const;
  void redraw();
  void draw_field(const SDL_FRect &field);
  void draw_game(const SDL_FRect &field, const PongEnv &game, const std::uint8_t alpha, const bool highlighted);
  float draw_panel(const SDL_FRect &panel, const bool show_keys);
  float draw_buttons(const std::vector<Button> &row, const float x, const float y, const float width);
  void draw_chart(const SDL_FRect &rect);
  [[nodiscard]] std::optional<float> field_x(const float window_x, const float window_y) const;

  Trainer &trainer() const;

  std::unique_ptr<TextCache> text_;
  std::array<std::unique_ptr<Trainer>, 2u> trainers_;
  std::size_t trainer_index_{0u};
  std::size_t speed_index_{1u};
  Mode mode_{Mode::Train};
  bool paused_{false};
  double pending_steps_{0.0};

  std::mt19937 rng_;
  PongEnv match_{true};
  int agent_score_{0};
  int player_score_{0};
  std::optional<float> pointer_target_;

  float width_{};
  float height_{};
  float mouse_x_{};
  float mouse_y_{};
  std::uint64_t last_timestamp_ms_{};
  std::vector<Button> buttons_;
};
} // namespace ai::pong
