#pragma once

#include "cheng/chessengine.h"
#include "tweener/tweener.h"

#include <gp/gl/buffer_object.hpp>
#include <gp/gl/shader_program.hpp>
#include <gp/gl/texture_object.hpp>
#include <gp/gl/vertex_array_object.hpp>
#include <gp/sdl/scene_3d.hpp>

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
  GFXID_BLACKWIN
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

// RealChess (2010): the GLWidget of the Qt version, on gp::sdl::Scene3D. The game logic is the original one; the
// selection buffer is replaced with coordinate math and the move generation thread with work done between frames.
class RealChessScene : public gp::sdl::Scene3D {
public:
  RealChessScene();

  friend void afterGen(void *pt);
  friend void afterTween(tweener::TWEENid id, void *obj);

protected:
  void loop(const gp::misc::Event &event) override;

private:
  void initialize(int width, int height);
  void finalize();
  void resize(int width, int height);
  void redraw();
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
  std::array<GLGfx, 5> gfxTab{};
  std::array<CHESSFigure, 32> chTab{};
  GLButton_ID playMode{BID_NOTHING};
  bool isInit{};
  bool isGen{};
  bool genPending{};
  signed char selPool[2]{-1, -1};
  glm::vec2 lastPos{};
  glm::vec2 lastPress{};

  int width_{};
  int height_{};
  std::array<std::unique_ptr<gp::gl::TextureObject>, 29> textures_{};
  std::unique_ptr<gp::gl::VertexArrayObject> vao_{};
  std::unique_ptr<gp::gl::BufferObject> vbo_{};
  std::unique_ptr<gp::gl::ShaderProgram> program_{};
};
} // namespace real_chess
