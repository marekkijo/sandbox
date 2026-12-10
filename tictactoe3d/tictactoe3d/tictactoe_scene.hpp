#pragma once

#include "game.hpp"
#include "meshes.hpp"

#include <demo_kit/orbit_camera.hpp>
#include <demo_kit/scene.hpp>

#include <gp/gl/buffer_object.hpp>
#include <gp/gl/shader_program.hpp>
#include <gp/gl/vertex_array_object.hpp>

#include <glm/glm.hpp>

#include <memory>
#include <optional>
#include <vector>

namespace tictactoe3d {
/**
 * @brief TicTacToe 3D: noughts and crosses in a cube. The cube is only looked at, turned with the mouse; a move is
 * chosen in the helper view beside it, where every slice of the cube lies flat. The slice and the cell under the
 * pointer light up in the cube.
 */
class TicTacToeScene : public demo::Scene {
public:
  TicTacToeScene();
  ~TicTacToeScene() override;

  TicTacToeScene(const TicTacToeScene &) = delete;
  TicTacToeScene &operator=(const TicTacToeScene &) = delete;

private:
  struct Rect {
    float x{};
    float y{};
    float width{};
    float height{};

    bool contains(const glm::vec2 &point) const {
      return point.x >= x && point.y >= y && point.x < x + width && point.y < y + height;
    }
  };

  /**
   * @brief One quad of the helper view: a filled cell, a cross or a ring.
   */
  struct Quad {
    glm::vec4 rect;
    glm::vec4 color;
    float kind;
  };

  void setup() override;
  void teardown() override;
  void resized(const int width, const int height) override;
  void update(const float seconds) override;
  void draw() override;

  void pointer_pressed(const glm::vec2 &position) override;
  void pointer_released(const glm::vec2 &position) override;
  void pointer_hovered(const glm::vec2 &position) override;
  void pointer_dragged(const glm::vec2 &delta) override;
  void pointer_zoomed(const float factor) override;

  void new_game();
  void undo();
  bool computer_to_move() const;
  void place(const int cell);

  void layout();
  /**
   * @brief The cell under a point of the helper view, as an index of the game, or -1.
   */
  int cell_at(const glm::vec2 &point) const;
  /**
   * @brief The cell of the game at a row and column of a slice of the helper view.
   */
  int cell_of(const int slice, const int row, const int column) const;
  int slice_of(const int cell) const;
  glm::vec3 cell_center(const int cell) const;

  void draw_cube(const Rect &viewport);
  void draw_helper();
  void draw_mark(const Mark mark, const glm::mat4 &model, const glm::vec3 &color, const float glow);

  Game game_{3};
  Computer computer_{};
  demo::OrbitCamera camera_{};

  int size_choice_{};
  int players_{};
  int level_{1};
  bool center_rule_{true};
  int slice_axis_{};
  bool show_lines_{true};

  Rect cube_rect_{};
  Rect helper_rect_{};
  Rect status_rect_{};
  float cell_pixels_{};
  int slice_columns_{1};
  std::vector<Rect> slice_rects_{};

  int hovered_cell_{-1};
  int hovered_slice_{-1};
  glm::vec2 pointer_{};
  glm::vec2 press_position_{};
  float press_travel_{};
  bool pressed_{};

  float computer_delay_{};
  float time_{};
  std::vector<float> placed_at_{}; /**< When each cell got its mark, for the animation */

  std::unique_ptr<gp::gl::ShaderProgram> lit_program_{};
  std::unique_ptr<gp::gl::ShaderProgram> flat_program_{};
  std::unique_ptr<gp::gl::ShaderProgram> helper_program_{};
  std::unique_ptr<Mesh> torus_{};
  std::unique_ptr<Mesh> capsule_{};
  std::unique_ptr<Mesh> box_{};
  std::unique_ptr<Lines> lattice_{};
  std::unique_ptr<Lines> highlight_lines_{};
  std::unique_ptr<gp::gl::VertexArrayObject> helper_vao_{};
  std::unique_ptr<gp::gl::BufferObject> helper_corners_{};
  std::unique_ptr<gp::gl::BufferObject> helper_quads_{};
};
} // namespace tictactoe3d
