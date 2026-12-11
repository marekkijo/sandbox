#pragma once

#include "painter.hpp"
#include "passes.hpp"
#include "som.hpp"

#include <demo_kit/orbit_camera.hpp>
#include <demo_kit/scene.hpp>

#include <glm/glm.hpp>

#include <deque>
#include <memory>
#include <optional>
#include <random>
#include <string>
#include <vector>

namespace tsp {
/**
 * @brief The travelling salesman problem solved by a self-organizing map: a ring of neurons stretches over the cities
 * until it passes through all of them. Next to it the tour of nearest neighbour and 2-opt, to compare.
 */
class TspScene : public demo::Scene {
public:
  TspScene();
  ~TspScene() override;

  TspScene(const TspScene &) = delete;
  TspScene &operator=(const TspScene &) = delete;

private:
  void setup() override;
  void teardown() override;
  void update(const float seconds) override;
  void draw() override;

  void pointer_pressed(const glm::vec2 &position) override;
  void pointer_released(const glm::vec2 &position) override;
  void pointer_hovered(const glm::vec2 &position) override;
  void pointer_dragged(const glm::vec2 &delta) override;
  void pointer_zoomed(const float factor) override;

  void new_cities();
  void restart();
  void cities_changed();
  SomParameters parameters() const;
  bool sphere() const;

  glm::mat4 view_projection() const;
  /**
   * @brief The point of the plane or the sphere under a position of the window, if there is one.
   */
  std::optional<glm::vec3> pick(const glm::vec2 &position) const;
  /**
   * @brief The city drawn nearest to a position of the window, within a few points, or -1.
   */
  int city_near(const glm::vec2 &position) const;
  glm::vec2 to_window(const glm::vec3 &point) const;

  /**
   * @brief Puts back every effect as it was in the original.
   */
  void apply_look();
  void set_blending(const int blending) const;
  Stroke stroke(const glm::mat4 &matrix) const;
  /**
   * @brief The segments of a closed path through the points, each point with its colour; on the sphere along great
   * circles.
   */
  std::vector<Segment> path(const std::vector<glm::vec3> &points, const std::vector<glm::vec4> &colors) const;
  std::vector<Segment> path(const std::vector<glm::vec3> &points, const glm::vec4 &color) const;
  std::vector<glm::vec4> ring_colors() const;
  std::vector<Segment> globe_grid() const;
  /**
   * @brief The winner of the city under the pointer (or of the last iteration when stepping) and the neighbours it
   * pulls.
   */
  void winner_parts(std::vector<Segment> &segments, std::vector<Dot> &dots) const;
  void draw_trails(const glm::mat4 &matrix, const float seconds);
  void draw_text(const std::vector<std::string> &lines, const glm::vec2 &origin);
  void draw_chart();

  std::vector<glm::vec3> cities_{};
  Som som_{};
  std::vector<int> som_tour_{};
  std::vector<int> two_opt_tour_{};
  float som_length_{};
  float two_opt_length_{};
  std::deque<float> history_{};
  float history_timer_{};
  std::mt19937 random_{2016};

  int surface_{};
  int layout_{};
  int city_count_{100};
  int click_mode_{};
  float neurons_per_city_{2.5f};
  float learning_rate_{0.8f};
  float rate_half_life_{20000.0f};
  float start_radius_{0.1f};
  float radius_half_life_{2500.0f};
  int iterations_per_frame_{30};
  bool paused_{};
  bool show_ring_{true};
  bool show_som_tour_{};
  bool show_two_opt_{};
  bool show_winner_{true};
  bool show_chart_{true};
  bool show_numbers_{true};
  bool turning_{true};

  demo::OrbitCamera camera_{};
  float zoom_{1.0f};
  int hovered_city_{-1};
  int dragged_city_{-1};
  glm::vec2 pointer_{};
  glm::vec2 press_position_{};
  float press_travel_{};
  bool pressed_{};

  // The panel of effects.
  int panel_{};
  int look_{};
  int trails_{};
  float trail_seconds_{1.5f};
  int trail_colors_{};
  float trail_brightness_{1.0f};
  int blending_{};
  int ring_coloring_{};
  float line_width_{1.0f};
  float neuron_size_{2.5f};
  float city_size_{5.0f};
  bool glow_{};
  float glow_strength_{0.6f};
  float glow_width_{10.0f};
  bool flashes_{};
  int background_{};
  bool solid_globe_{};
  int meridians_{12};
  int parallels_{5};
  float grid_brightness_{0.25f};

  std::vector<glm::vec3> previous_neurons_{};
  std::vector<float> neuron_speeds_{};
  std::vector<float> city_flashes_{};
  glm::mat4 previous_view_projection_{1.0f};
  float frame_seconds_{};

  Painter painter_{};
  Trails trail_image_{};
  Backdrop backdrop_{};
};
} // namespace tsp
