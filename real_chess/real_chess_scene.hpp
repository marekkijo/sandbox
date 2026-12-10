#pragma once

#include "cheng/chessengine.h"
#include "tweener/tweener.h"

#include <demo_kit/scene.hpp>

#include <gp/gl/buffer_object.hpp>
#include <gp/gl/shader_program.hpp>
#include <gp/gl/texture_object.hpp>
#include <gp/gl/vertex_array_object.hpp>

#include <glm/glm.hpp>

#include <array>
#include <list>
#include <memory>

namespace real_chess {
// Identifiers of the buttons drawn on the scene.
enum GLButton_ID {
  BID_NOTHING = -1,
  BID_AGAIN,
  BID_CPU_VS_CPU,
  BID_PLAYER_VS_CPU,
  BID_CPU_VS_PLAYER,
  BID_PLAYER_VS_PLAYER,
  BID_EASY,
  BID_NORMAL,
  BID_HARD,
  BID_TO_QUEEN_WHITE,
  BID_TO_KNIGHT_WHITE,
  BID_TO_QUEEN_BLACK,
  BID_TO_KNIGHT_BLACK
};

// Identifiers of the captions (check, checkmate and so on).
enum GLGfx_ID {
  GFXID_CHECK,
  GFXID_CHECKMATE,
  GFXID_PAT,
  GFXID_WHITEWIN,
  GFXID_BLACKWIN,
  GFXID_DRAW // added with the draw rules
};

struct GLButton {
  GLButton_ID id{BID_NOTHING};
  int texid{};
  float x{};
  float y{};
  float w{};
  float h{};
};

struct GLGfx {
  int texid{};
  float x{};
  float y{};
  float w{};
  float h{};
};

// The drawn state of one chess piece, animated by the tweener.
struct CHESSFigure {
  CHESS *ch{};
  bool live{};
  CHESS_COLOR color{};
  CHESS_TYPE type{};
  signed char x{};
  signed char y{};
  float fx{};
  float fy{};
  float fz{};
  float fs{};
};

// RealChess (2010): the GLWidget of the Qt version, on demo::Scene. The game logic is the original one; the
// selection buffer is replaced with coordinate math and the move generation thread with work done between frames.
class RealChessScene : public demo::Scene {
public:
  RealChessScene();

  friend void afterGen(void *pt);
  friend void afterTween(tweener::TWEENid id, void *obj);

private:
  void setup() override;
  void teardown() override;
  void update(float seconds) override;
  void draw() override;

  void pointer_pressed(const glm::vec2 &position) override;
  void pointer_released(const glm::vec2 &position) override;
  void pointer_hovered(const glm::vec2 &position) override;
  void pointer_dragged(const glm::vec2 &delta) override;

  void mouse_press();
  void mouse_release();
  void glButtonEvent(GLButton_ID id);

  void playGame(bool firstSet = false);
  void updateChess();
  bool isYourTurn() const;
  void loadTextures();
  void initObjects();

  glm::vec2 to_scene(glm::vec2 point) const;
  GLButton_ID selectionButts(glm::vec2 pt) const;
  void selectionPools(glm::vec2 pt, signed char *pool) const;
  void selectionMoves(glm::vec2 pt, signed char *pool) const;

  void drawBoard();
  void drawChessHiLight();
  void drawChess();
  void drawCurtain();
  void drawButts();
  void drawGFX();
  void drawBlock(float x, float y, float z = 0.0f, float w = 1.0f, float h = 0.0f);
  void drawButtHiLight(const GLButton &butt);
  void drawQuad(glm::vec4 rect, float z, glm::vec4 uv);
  void bindTexture(int texid);
  void setColor(float r, float g, float b, float a);
  void setTexturing(bool enabled);

  CHESSENGINE engine;
  tweener::TWEENER tw;
  std::array<tweener::TWEENid, 10> tweenIDs{};
  std::list<CHESSMOVE> selMovesList;
  std::list<GLButton> buttList;
  std::list<GLGfx> gfxList;
  std::array<GLButton, 12> buttTab{};
  std::array<GLGfx, 6> gfxTab{};
  std::array<CHESSFigure, 32> chTab{};
  GLButton_ID playMode{BID_NOTHING};
  bool isInit{};
  bool isGen{};
  bool genPending{};
  signed char selPool[2]{-1, -1};
  glm::vec2 lastPos{}; // of the mouse or the finger, in pixels of the window
  glm::vec2 lastPress{};

  std::array<std::unique_ptr<gp::gl::TextureObject>, 30> textures_{};
  std::unique_ptr<gp::gl::VertexArrayObject> vao_{};
  std::unique_ptr<gp::gl::BufferObject> vbo_{};
  std::unique_ptr<gp::gl::ShaderProgram> program_{};
};
} // namespace real_chess
