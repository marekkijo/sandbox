#pragma once

#include <tweener/tweener.h>

#include <demo_kit/scene_2d.hpp>

#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>

#include <glm/vec2.hpp>

#include <array>
#include <list>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace tweener_demo {
/**
 * @brief Shows tweener, the easing library written for RealChess in 2010.
 *
 * Curves: each of the 31 easings animates a value from 0 to 1 while a linear tween animates the time axis; the plot is
 * what the library wrote into the two values, frame by frame. Point: a tap sends a point to that place, its x and y
 * animated by the library with the chosen easing.
 */
class TweenerScene : public demo::Scene2D {
public:
  TweenerScene();
  ~TweenerScene() override;

  TweenerScene(const TweenerScene &) = delete;
  TweenerScene &operator=(const TweenerScene &) = delete;
  TweenerScene(TweenerScene &&) = delete;
  TweenerScene &operator=(TweenerScene &&) = delete;

  static constexpr int easing_count = 31;

private:
  // One easing in the Curves view.
  struct Curve {
    float value{};
    std::vector<glm::vec2> samples{}; // (time, value) of the current run
    std::vector<glm::vec2> previous{}; // the last complete run, drawn faintly behind the current one
  };

  // One trip of the point. Every tap starts a new one from where the point is; the old one keeps running on its own
  // values until it ends, so two tweens never write to the same variable.
  struct Trip {
    glm::vec2 position{};
    glm::vec2 linear{}; // the same trip with LINEAR, for comparison
    tweener::TWEENid id{};
    tweener::TWEENid linear_id{};
    bool done{};
    bool linear_done{};
  };

  using TexturePtr = std::unique_ptr<SDL_Texture, decltype(&SDL_DestroyTexture)>;
  using FontPtr = std::unique_ptr<TTF_Font, decltype(&TTF_CloseFont)>;

  static void tween_finished(tweener::TWEENid id, void *obj);

  void setup() override;
  void teardown() override;
  void update(float seconds) override;
  void draw() override;
  void pointer_pressed(const glm::vec2 &position) override;
  void pointer_hovered(const glm::vec2 &position) override;

  void start_curves();
  void sample_curves();
  void send_point(glm::vec2 target);
  int duration_ms() const;

  SDL_FRect curve_cell(int easing) const;
  void draw_curves();
  void draw_point();
  void draw_plot(const SDL_FRect &box, const Curve &curve, int easing, bool show_label, float time,
                 std::uint32_t fill);
  SDL_FRect point_area() const;
  // The curve of the chosen easing in the corner of the Point view; a tap on it goes back to the Curves view.
  SDL_FRect corner_plot() const;
  // The easing under the pointer in the Curves view, or -1.
  int curve_at(glm::vec2 position) const;
  void frame(const SDL_FRect &box, float thickness) const;

  void set_color(std::uint32_t rgb, std::uint8_t alpha = 255) const;
  void polyline(const std::vector<glm::vec2> &points, const SDL_FRect &box) const;
  void disc(glm::vec2 center, float radius) const;
  void text(const std::string &label, float x, float y, std::uint32_t rgb, bool centered = false);

  tweener::TWEENER tw_{};

  int view_{};      // 0 curves, 1 point
  int easing_{6};   // OUT_CUBIC, as RealChess moves its pieces
  float duration_{1.5f};
  bool compare_{true};

  std::array<Curve, easing_count> curves_{};
  float time_{};                       // the time axis of the curves, 0..1
  tweener::TWEENid time_id_{};
  float pause_{};                      // seconds left before the curves start again
  bool curves_running_{};

  std::list<Trip> trips_{};
  glm::vec2 point_{0.5f, 0.5f};        // in 0..1 of the point area
  glm::vec2 point_linear_{0.5f, 0.5f};
  glm::vec2 target_{0.5f, 0.5f};
  glm::vec2 pointer_{-1.0f, -1.0f};   // where the mouse is, for the highlight of what a tap would do
  std::vector<glm::vec2> trail_{};
  float idle_{};                       // seconds since the point stopped

  FontPtr font_{nullptr, &TTF_CloseFont};
  std::map<std::pair<std::string, std::uint32_t>, TexturePtr> labels_{};
};
} // namespace tweener_demo
