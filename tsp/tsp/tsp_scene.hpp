#pragma once

#include "som.hpp"

#include <demo_kit/orbit_camera.hpp>
#include <demo_kit/scene.hpp>

#include <gp/gl/buffer_object.hpp>
#include <gp/gl/shader_program.hpp>
#include <gp/gl/vertex_array_object.hpp>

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
  struct Dot {
    glm::vec3 position;
    float size;
    glm::vec4 color;
  };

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

  void
  draw_lines(const std::vector<glm::vec3> &points, const GLenum mode, const glm::mat4 &matrix, const glm::vec4 &color);
  void draw_dots(const std::vector<Dot> &dots, const glm::mat4 &matrix);
  void draw_text(const std::vector<std::string> &lines, const glm::vec2 &origin);
  void draw_chart();
  std::vector<glm::vec3> on_sphere_path(const std::vector<glm::vec3> &points, const bool closed) const;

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

  std::unique_ptr<gp::gl::ShaderProgram> line_program_{};
  std::unique_ptr<gp::gl::ShaderProgram> dot_program_{};
  std::unique_ptr<gp::gl::VertexArrayObject> line_vao_{};
  std::unique_ptr<gp::gl::BufferObject> line_buffer_{};
  std::unique_ptr<gp::gl::VertexArrayObject> dot_vao_{};
  std::unique_ptr<gp::gl::BufferObject> dot_corners_{};
  std::unique_ptr<gp::gl::BufferObject> dot_buffer_{};
};
} // namespace tsp
