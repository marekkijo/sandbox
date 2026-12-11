#pragma once

#include "game.hpp"
#include "meshes.hpp"

#include <demo_kit/orbit_camera.hpp>
#include <demo_kit/scene.hpp>

#include <gp/gl/buffer_object.hpp>
#include <gp/gl/shader_program.hpp>
#include <gp/gl/texture_object.hpp>
#include <gp/gl/vertex_array_object.hpp>

#include <SDL3_ttf/SDL_ttf.h>

#include <glm/glm.hpp>

#include <map>
#include <memory>
#include <string>
#include <vector>

namespace tictactoe3d {
/**
 * @brief TicTacToe 3D: noughts and crosses in a cube, rebuilt from a video of the original. On the left the boards:
 * every plane of the cube that holds a line, laid out flat; a click on one opens it large, and a click on a cell
 * there places the mark. On the right, the cube in 3D (turned with the mouse) and the score.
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
   * @brief One quad of the 2D view, a shape drawn by the fragment shader (see the kinds there).
   */
  struct Quad {
    glm::vec4 rect;
    glm::vec4 color;
    float kind;
    float width;
  };

  /**
   * @brief A plane of the cube: its cells, row by row, as indices of the game.
   */
  struct Plane {
    std::vector<int> cells;
  };

  struct Label {
    std::unique_ptr<gp::gl::TextureObject> texture;
    glm::vec2 size{};
  };

  using FontPtr = std::unique_ptr<TTF_Font, decltype(&TTF_CloseFont)>;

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
  void make_planes();

  void layout();
  void open_fonts();
  Rect board_rect(const int plane) const;
  /**
   * @brief The cell under a point of the large board, as an index of the game, or -1.
   */
  int cell_at(const glm::vec2 &point) const;
  int plane_at(const glm::vec2 &point) const;
  glm::vec3 cell_center(const int cell) const;

  void draw_cube();
  void draw_mark(const Mark mark, const glm::mat4 &model, const float glow);
  void count_result();
  void draw_boards(std::vector<Quad> &quads);
  void draw_board(std::vector<Quad> &quads, const int plane, const Rect &rect, const bool large);
  void draw_info();
  void draw_quads(const std::vector<Quad> &quads);
  const Label &label(const std::string &text, const int font);
  void draw_text(const std::string &text, const int font, const glm::vec2 &position, const glm::vec4 &color);

  Game game_{3};
  Computer computer_{};
  demo::OrbitCamera camera_{};

  int size_choice_{};
  int players_{};
  int level_{1};
  bool center_rule_{true};
  bool show_info_{true};

  struct Score {
    int x_wins{};
    int o_wins{};
    int draws{};
  };

  Score score_{};
  bool counted_{};                  /**< The result of this game is in the score */
  Mark counted_winner_{Mark::None}; /**< and which result that was */

  std::vector<Plane> planes_{};
  int open_plane_{-1}; /**< The plane shown large, or -1 for all of them */

  Rect boards_rect_{};
  Rect cube_rect_{};
  Rect info_rect_{};
  std::vector<Rect> separators_{};
  float board_pitch_{};
  float board_size_{};
  glm::vec2 boards_origin_{};

  int hovered_cell_{-1};
  int hovered_plane_{-1};
  glm::vec2 pointer_{};
  glm::vec2 press_position_{};
  bool pressed_{};
  bool cube_press_{};    /**< The press began on the cube */
  bool dragging_cube_{}; /**< The cube is being turned: its trackball circle shows */

  float computer_delay_{};
  float time_{};
  std::vector<float> placed_at_{}; /**< When each cell got its mark, for the animation */

  std::unique_ptr<gp::gl::ShaderProgram> lit_program_{};
  std::unique_ptr<gp::gl::ShaderProgram> flat_program_{};
  std::unique_ptr<gp::gl::ShaderProgram> shape_program_{};
  std::unique_ptr<gp::gl::ShaderProgram> text_program_{};
  std::unique_ptr<Mesh> rod_{};
  std::unique_ptr<Mesh> torus_{};
  std::unique_ptr<Mesh> capsule_{};
  std::unique_ptr<Mesh> box_{};
  std::unique_ptr<gp::gl::VertexArrayObject> shape_vao_{};
  std::unique_ptr<gp::gl::BufferObject> shape_corners_{};
  std::unique_ptr<gp::gl::BufferObject> shape_quads_{};
  std::unique_ptr<gp::gl::VertexArrayObject> text_vao_{};

  std::vector<FontPtr> fonts_{};
  std::vector<float> font_sizes_{};
  std::map<std::pair<int, std::string>, Label> labels_{};
};
} // namespace tictactoe3d
