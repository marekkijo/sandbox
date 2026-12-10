#include "real_chess_scene.hpp"

#include <gp/gl/misc.hpp>

#include <SDL3/SDL.h>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <stdexcept>
#include <string>
#include <vector>

namespace real_chess {
namespace {
// The scene spans -6..6 in both directions, as glOrtho in rescaleSceneMap did.
constexpr auto scene_half_size = 6.0f;

bool inside(const glm::vec2 pt, const float x, const float y, const float w, const float h) {
  return pt.x >= x - w / 2.0f && pt.x <= x + w / 2.0f && pt.y >= y - h / 2.0f && pt.y <= y + h / 2.0f;
}

glm::vec4 move_color(const MOVE_TYPE type, const float alpha) {
  switch (type) {
  case TYPE_KILL:
  case TYPE_EN_PASSANT:
    return {0.75f, 0.25f, 0.25f, alpha};
  case TYPE_PROMOTION_QUEEN:
  case TYPE_PROMOTION_KNIGHT:
    return {0.75f, 0.75f, 0.25f, alpha};
  case TYPE_KILL_PROMOTION_QUEEN:
  case TYPE_KILL_PROMOTION_KNIGHT:
    return {1.0f, 0.75f, 0.25f, alpha};
  case TYPE_SHORT_CASTLING:
  case TYPE_LONG_CASTLING:
    return {0.25f, 0.25f, 0.75f, alpha};
  default:
    return {0.75f, 0.75f, 0.75f, alpha};
  }
}
} // namespace

// Called by the engine when the moves are generated: the computer plays its move right away.
void afterGen(void *pt) {
  auto *gui = static_cast<RealChessScene *>(pt);
  gui->isGen = true;
  if (!gui->isYourTurn()) {
    gui->engine.useBestMove();
    gui->playGame();
  }
}

// Called by the tweener when the pieces stop moving.
void afterTween(const tweener::TWEENid id, void *obj) {
  auto *gui = static_cast<RealChessScene *>(obj);
  if (id == gui->tweenIDs[0]) {
    gui->isInit = true;
    gui->isGen = false;
    gui->gfxList.clear();
    switch (gui->engine.actState) {
    case STATE_NOTHING:
      gui->genPending = true;
      break;
    case STATE_CHECK:
      gui->gfxList.push_back(gui->gfxTab[GFXID_CHECK]);
      gui->genPending = true;
      break;
    case STATE_PAT:
      gui->gfxList.push_back(gui->gfxTab[GFXID_PAT]);
      gui->buttList.push_back(gui->buttTab[BID_AGAIN]);
      break;
    case STATE_CHECKMATE:
      gui->gfxList.push_back(gui->gfxTab[GFXID_CHECKMATE]);
      if (gui->engine.actMoveColor == COLOR_WHITE) {
        gui->gfxList.push_back(gui->gfxTab[GFXID_BLACKWIN]);
      } else {
        gui->gfxList.push_back(gui->gfxTab[GFXID_WHITEWIN]);
      }
      gui->buttList.push_back(gui->buttTab[BID_AGAIN]);
      break;
    }
  }
}

RealChessScene::RealChessScene() = default;

void RealChessScene::loop(const gp::misc::Event &event) {
  using gp::misc::Event;
  switch (event.type()) {
  case Event::Type::Init:
    initialize(event.init().width, event.init().height);
    break;
  case Event::Type::Quit:
    finalize();
    break;
  case Event::Type::Resize:
    resize(event.resize().width, event.resize().height);
    break;
  case Event::Type::Redraw:
    redraw();
    swap_buffers();
    // The Qt version generated the moves in a thread; here they are generated after the frame is shown.
    if (genPending) {
      genPending = false;
      engine.genMoves();
    }
    break;
  case Event::Type::MouseMove:
    lastPos = {event.mouse_move().x, event.mouse_move().y};
    break;
  case Event::Type::MouseButton:
    if (event.mouse_button().button == Event::MouseButton::Left) {
      if (event.mouse_button().action == Event::Action::Pressed) {
        mouse_press();
      } else if (event.mouse_button().action == Event::Action::Released) {
        mouse_release();
      }
    }
    break;
  case Event::Type::Key:
    if (event.key().action == Event::Action::Pressed && event.key().scan_code == Event::ScanCode::Escape) {
      request_close();
    }
    break;
  default:
    break;
  }
}

void RealChessScene::initialize(const int width, const int height) {
  engine.setGenCallback(&afterGen, this);

  glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
  glEnable(GL_DEPTH_TEST);
  glDepthFunc(GL_LEQUAL);
  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

  // A unit quad, stretched over each rectangle by the vertex shader.
  const std::array<GLfloat, 8> corners{0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f};
  vao_ = std::make_unique<gp::gl::VertexArrayObject>();
  vao_->bind();
  vbo_ = std::make_unique<gp::gl::BufferObject>(GL_ARRAY_BUFFER);
  vbo_->bind();
  vbo_->set_data(sizeof(corners), corners.data(), GL_STATIC_DRAW);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(GLfloat), nullptr);
  glEnableVertexAttribArray(0);

  program_ = gp::gl::create_shader_program("shaders/quad");
  program_->use();
  program_->set_uniform("tex", 0);
  program_->set_uniform(
      "proj",
      glm::ortho(-scene_half_size, scene_half_size, -scene_half_size, scene_half_size, -100.0f, 100.0f));

  loadTextures();
  initObjects();
  resize(width, height);

  glButtonEvent(BID_AGAIN);
}

void RealChessScene::finalize() {
  program_.reset();
  vbo_.reset();
  vao_.reset();
  for (auto &texture : textures_) {
    texture.reset();
  }
}

void RealChessScene::resize(const int width, const int height) {
  width_ = width;
  height_ = height;
  const auto side = std::min(width, height);
  glViewport((width - side) / 2, (height - side) / 2, side, side);
}

void RealChessScene::redraw() {
  tw.makeStep();
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
  vao_->bind();
  program_->use();
  glActiveTexture(GL_TEXTURE0);
  setTexturing(true);

  drawBoard();
  if (isInit) {
    if (buttList.empty() && isGen && isYourTurn()) {
      drawChessHiLight();
    }
    drawChess();
  }
  if (!buttList.empty()) {
    drawCurtain();
    drawButts();
  }
  if (!gfxList.empty()) {
    drawGFX();
  }
}

void RealChessScene::mouse_press() { lastPress = lastPos; }

void RealChessScene::mouse_release() {
  const auto lastRelease = lastPos;
  if (!buttList.empty()) {
    const auto idP = selectionButts(lastPress);
    if (idP != BID_NOTHING) {
      const auto idR = selectionButts(lastRelease);
      if (idR != BID_NOTHING && idP == idR) {
        glButtonEvent(idP);
      }
    }
  } else if (isGen && isYourTurn()) {
    signed char poolP[2];
    selectionPools(lastPress, poolP);
    if (poolP[0] != -1 && poolP[1] != -1) {
      signed char poolR[2];
      selectionPools(lastRelease, poolR);
      if (poolR[0] != -1 && poolR[1] != -1 && poolP[0] == poolR[0] && poolP[1] == poolR[1]) {
        if (poolR[0] >= 8) {
          poolR[0] -= 8;
          poolR[1] -= 8;
          selMovesList.clear();
          for (const auto &move : engine.chboard.pools[selPool[0]][selPool[1]]->prvmlist) {
            if (move.srcx == selPool[0] && move.srcy == selPool[1] && move.dstx == poolR[0] && move.dsty == poolR[1]) {
              selMovesList.push_back(move);
            }
          }
          if (selMovesList.size() != 1) {
            // A promotion: ask for the piece.
            if (engine.actMoveColor == COLOR_WHITE) {
              buttList.push_back(buttTab[BID_TO_QUEEN_WHITE]);
              buttList.push_back(buttTab[BID_TO_KNIGHT_WHITE]);
            } else {
              buttList.push_back(buttTab[BID_TO_QUEEN_BLACK]);
              buttList.push_back(buttTab[BID_TO_KNIGHT_BLACK]);
            }
          } else {
            selPool[0] = selPool[1] = -1;
            engine.useMove(selMovesList.begin());
            playGame();
          }
        } else {
          if (selPool[0] == poolR[0] && selPool[1] == poolR[1]) {
            selPool[0] = selPool[1] = -1;
          } else if (engine.chboard.pools[poolR[0]][poolR[1]]->prvmlist.empty()) {
            selPool[0] = selPool[1] = -1;
          } else {
            selPool[0] = poolR[0];
            selPool[1] = poolR[1];
          }
        }
      }
    }
  }
}

void RealChessScene::glButtonEvent(const GLButton_ID id) {
  buttList.clear();
  // Search depth of the computer player for easy, normal and hard.
  const auto set_levels = [this](const unsigned int level) {
    engine.wIterCount = playMode == BID_PLAYER_VS_CPU ? 0 : level;
    engine.bIterCount = playMode == BID_CPU_VS_PLAYER ? 0 : level;
  };
  switch (id) {
  case BID_AGAIN:
    gfxList.clear();
    selPool[0] = selPool[1] = -1;
    isInit = false;
    engine.init();
    buttList.push_back(buttTab[BID_CPU_VS_CPU]);
    buttList.push_back(buttTab[BID_PLAYER_VS_CPU]);
    buttList.push_back(buttTab[BID_CPU_VS_PLAYER]);
    buttList.push_back(buttTab[BID_PLAYER_VS_PLAYER]);
    break;
  case BID_CPU_VS_CPU:
  case BID_PLAYER_VS_CPU:
  case BID_CPU_VS_PLAYER:
    playMode = id;
    buttList.push_back(buttTab[BID_EASY]);
    buttList.push_back(buttTab[BID_NORMAL]);
    buttList.push_back(buttTab[BID_HARD]);
    break;
  case BID_PLAYER_VS_PLAYER:
    playMode = id;
    engine.wIterCount = 0;
    engine.bIterCount = 0;
    playGame(true);
    break;
  case BID_EASY:
    set_levels(1);
    playGame(true);
    break;
  case BID_NORMAL:
    set_levels(2);
    playGame(true);
    break;
  case BID_HARD:
    set_levels(4);
    playGame(true);
    break;
  case BID_TO_QUEEN_WHITE:
  case BID_TO_QUEEN_BLACK:
  case BID_TO_KNIGHT_WHITE:
  case BID_TO_KNIGHT_BLACK: {
    const auto queen = id == BID_TO_QUEEN_WHITE || id == BID_TO_QUEEN_BLACK;
    for (auto it = selMovesList.begin(); it != selMovesList.end(); ++it) {
      const auto match = queen ? (it->type == TYPE_PROMOTION_QUEEN || it->type == TYPE_KILL_PROMOTION_QUEEN)
                               : (it->type == TYPE_PROMOTION_KNIGHT || it->type == TYPE_KILL_PROMOTION_KNIGHT);
      if (match) {
        selPool[0] = selPool[1] = -1;
        engine.useMove(it);
        playGame();
        break;
      }
    }
  } break;
  default:
    break;
  }
}

void RealChessScene::playGame(const bool firstSet) {
  isInit = true;
  isGen = false;
  if (firstSet) {
    for (auto i = 0; i < 32; ++i) {
      auto &figure = chTab[i];
      figure.ch = i < 16 ? engine.chboard.wchess[i] : engine.chboard.bchess[i - 16];
      figure.live = figure.ch->live;
      figure.color = figure.ch->color;
      figure.type = figure.ch->type;
      figure.x = figure.ch->x;
      figure.y = figure.ch->y;
      figure.fz = 3.0f;
      figure.fx = float(figure.x) - 3.5f;
      figure.fy = float(figure.y) - 3.5f;
      figure.fs = 1.0f;
    }
    genPending = true;
  } else {
    updateChess();
  }
}

void RealChessScene::updateChess() {
  tweener::TWEEN tween(500, tweener::OUT_CUBIC, 0, afterTween, this);
  for (auto i = 0; i < 32; ++i) {
    const auto white = i < 16;
    auto &figure = chTab[i];
    figure.ch = white ? engine.chboard.wchess[i] : engine.chboard.bchess[i - 16];
    figure.color = figure.ch->color;
    figure.type = figure.ch->type;
    figure.x = figure.ch->x;
    figure.y = figure.ch->y;
    figure.fz = 3.0f;
    if (figure.live == figure.ch->live) {
      if (figure.ch->live) {
        auto tmp = float(figure.x) - 3.5f;
        if (figure.fx != tmp) {
          tween.addParam(&figure.fx, tmp);
          figure.fz = 5.0f;
        }
        tmp = float(figure.y) - 3.5f;
        if (figure.fy != tmp) {
          tween.addParam(&figure.fy, tmp);
          figure.fz = 5.0f;
        }
      }
    } else {
      // A captured piece goes to the side of the board, in two columns.
      if (white) {
        tween.addParam(&figure.fx, engine.chboard.wtcount % 2 ? 5.5f : 4.5f);
        tween.addParam(&figure.fy, float(-std::floor((engine.chboard.wtcount - 1) / 2.0f) + 3.5));
      } else {
        tween.addParam(&figure.fx, engine.chboard.btcount % 2 ? -5.5f : -4.5f);
        tween.addParam(&figure.fy, float(std::floor((engine.chboard.btcount - 1) / 2.0f) - 3.5));
      }
      tween.addParam(&figure.fs, 0.75f);
      figure.fz = 4.0f;
    }
    figure.live = figure.ch->live;
  }
  tweenIDs[0] = tw.addTween(tween);
}

bool RealChessScene::isYourTurn() const {
  switch (playMode) {
  case BID_PLAYER_VS_CPU:
    return engine.actMoveColor == COLOR_WHITE;
  case BID_CPU_VS_PLAYER:
    return engine.actMoveColor == COLOR_BLACK;
  case BID_PLAYER_VS_PLAYER:
    return true;
  default:
    return false;
  }
}

void RealChessScene::loadTextures() {
  static constexpr std::array<const char *, 29> names{
      "whiteKing", "whiteQueen",  "whiteRook",   "whiteKnight", "whiteBishop", "whitePawn", "blackKing", "blackQueen",
      "blackRook", "blackKnight", "blackBishop", "blackPawn",   "board",       "border1",   "border2",   "border3",
      "check",     "checkmate",   "pat",         "whiteWin",    "blackWin",    "CvC",       "PvC",       "CvP",
      "PvP",       "easy",        "normal",      "hard",        "again"};

  using SurfacePtr = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>;
  for (std::size_t i = 0; i < names.size(); ++i) {
    const auto path = std::string{"data/"} + names[i] + ".png";
    const auto loaded = SurfacePtr{SDL_LoadSurface(path.c_str()), &SDL_DestroySurface};
    if (!loaded) {
      throw std::runtime_error("Couldn't load " + path + ": " + SDL_GetError());
    }
    const auto rgba = SurfacePtr{SDL_ConvertSurface(loaded.get(), SDL_PIXELFORMAT_RGBA32), &SDL_DestroySurface};
    if (!rgba) {
      throw std::runtime_error("Couldn't convert " + path + ": " + SDL_GetError());
    }

    // OpenGL expects the bottom row first, as QGLWidget::convertToGLFormat gave it.
    const auto row_size = static_cast<std::size_t>(rgba->w) * 4;
    std::vector<std::uint8_t> pixels(row_size * static_cast<std::size_t>(rgba->h));
    for (auto row = 0; row < rgba->h; ++row) {
      std::memcpy(pixels.data() + static_cast<std::size_t>(row) * row_size,
                  static_cast<const std::uint8_t *>(rgba->pixels) +
                      static_cast<std::size_t>(rgba->h - 1 - row) * static_cast<std::size_t>(rgba->pitch),
                  row_size);
    }

    auto texture = std::make_unique<gp::gl::TextureObject>(GL_TEXTURE_2D);
    texture->bind();
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    texture->set_image(0, GL_RGBA8, rgba->w, rgba->h, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    glGenerateMipmap(GL_TEXTURE_2D);
    texture->set_parameter(GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    texture->set_parameter(GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_NEAREST);
    texture->set_parameter(GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    texture->set_parameter(GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    textures_[i] = std::move(texture);
  }
}

void RealChessScene::initObjects() {
  buttTab[BID_AGAIN] = {BID_AGAIN, 28, 4.0f, -5.5f, 4.0f, 1.0f};
  buttTab[BID_CPU_VS_CPU] = {BID_CPU_VS_CPU, 21, 0.0f, 1.5f, 6.0f, 1.0f};
  buttTab[BID_PLAYER_VS_CPU] = {BID_PLAYER_VS_CPU, 22, 0.0f, 0.5f, 6.0f, 1.0f};
  buttTab[BID_CPU_VS_PLAYER] = {BID_CPU_VS_PLAYER, 23, 0.0f, -0.5f, 6.0f, 1.0f};
  buttTab[BID_PLAYER_VS_PLAYER] = {BID_PLAYER_VS_PLAYER, 24, 0.0f, -1.5f, 6.0f, 1.0f};
  buttTab[BID_EASY] = {BID_EASY, 25, 0.0f, 1.0f, 4.0f, 1.0f};
  buttTab[BID_NORMAL] = {BID_NORMAL, 26, 0.0f, 0.0f, 4.0f, 1.0f};
  buttTab[BID_HARD] = {BID_HARD, 27, 0.0f, -1.0f, 4.0f, 1.0f};
  buttTab[BID_TO_QUEEN_WHITE] = {BID_TO_QUEEN_WHITE, 1, -1.0f, 0.0f, 2.0f, 2.0f};
  buttTab[BID_TO_KNIGHT_WHITE] = {BID_TO_KNIGHT_WHITE, 3, 1.0f, 0.0f, 2.0f, 2.0f};
  buttTab[BID_TO_QUEEN_BLACK] = {BID_TO_QUEEN_BLACK, 7, -1.0f, 0.0f, 2.0f, 2.0f};
  buttTab[BID_TO_KNIGHT_BLACK] = {BID_TO_KNIGHT_BLACK, 9, 1.0f, 0.0f, 2.0f, 2.0f};

  gfxTab[GFXID_CHECK] = {16, -4.8f, -5.5f, 4.0f, 1.0f};
  gfxTab[GFXID_CHECKMATE] = {17, -4.0f, -4.5f, 4.0f, 1.0f};
  gfxTab[GFXID_PAT] = {18, -5.1f, -5.5f, 4.0f, 1.0f};
  gfxTab[GFXID_WHITEWIN] = {19, -4.0f, -5.5f, 4.0f, 1.0f};
  gfxTab[GFXID_BLACKWIN] = {20, -4.0f, -5.5f, 4.0f, 1.0f};
}

glm::vec2 RealChessScene::to_scene(const glm::vec2 point) const {
  const auto side = static_cast<float>(std::max(1, std::min(width_, height_)));
  const auto x = (point.x - static_cast<float>(width_ - std::min(width_, height_)) / 2.0f) / side;
  const auto y = (point.y - static_cast<float>(height_ - std::min(width_, height_)) / 2.0f) / side;
  return {(x * 2.0f - 1.0f) * scene_half_size, (1.0f - y * 2.0f) * scene_half_size};
}

GLButton_ID RealChessScene::selectionButts(const glm::vec2 pt) const {
  const auto p = to_scene(pt);
  for (const auto &butt : buttList) {
    if (inside(p, butt.x, butt.y, butt.w, butt.h)) {
      return butt.id;
    }
  }
  return BID_NOTHING;
}

// The square of a piece of the side to move under pt, or else (as the Qt version did, from the current mouse
// position) a target square of the selected piece, shifted by 8.
void RealChessScene::selectionPools(const glm::vec2 pt, signed char *pool) const {
  pool[0] = pool[1] = -1;
  const auto p = to_scene(pt);
  const auto from = engine.actMoveColor == COLOR_WHITE ? 0 : 16;
  for (auto i = from; i < from + 16; ++i) {
    if (chTab[i].live && inside(p, chTab[i].fx, chTab[i].fy, 1.0f, 1.0f)) {
      pool[0] = chTab[i].x;
      pool[1] = chTab[i].y;
      return;
    }
  }
  selectionMoves(lastPos, pool);
}

void RealChessScene::selectionMoves(const glm::vec2 pt, signed char *pool) const {
  pool[0] = pool[1] = -1;
  if (selPool[0] == -1 || selPool[1] == -1) {
    return;
  }
  const auto p = to_scene(pt);
  for (const auto &move : engine.chboard.pools[selPool[0]][selPool[1]]->prvmlist) {
    if (inside(p, float(move.dstx) - 3.5f, float(move.dsty) - 3.5f, 1.0f, 1.0f)) {
      pool[0] = move.dstx + 8;
      pool[1] = move.dsty + 8;
      return;
    }
  }
}

void RealChessScene::drawBoard() {
  bindTexture(12);
  setColor(1.0f, 1.0f, 1.0f, 1.0f);
  drawBlock(0.0f, 0.0f, 0.0f, 12.0f);
}

void RealChessScene::drawChessHiLight() {
  signed char pool[2];
  selectionPools(lastPos, pool);
  if (pool[0] != -1 && pool[1] != -1 && pool[0] < 8 && pool[1] < 8 &&
      (pool[0] != selPool[0] || pool[1] != selPool[1])) {
    // A piece under the mouse, and its moves when nothing is selected.
    bindTexture(13);
    const auto &moves = engine.chboard.pools[pool[0]][pool[1]]->prvmlist;
    if (moves.empty()) {
      setColor(0.0f, 0.5f, 0.0f, 0.5f);
    } else {
      setColor(0.0f, 0.75f, 0.0f, 0.75f);
    }
    drawBlock(float(pool[0]) - 3.5f, float(pool[1]) - 3.5f, 1.0f);
    if (selPool[0] == -1 || selPool[1] == -1) {
      for (const auto &move : moves) {
        const auto color = move_color(move.type, 0.75f);
        setColor(color.r, color.g, color.b, color.a);
        drawBlock(float(move.dstx) - 3.5f, float(move.dsty) - 3.5f, 1.0f);
      }
    }
  } else if (pool[0] != -1 && pool[1] != -1 && pool[0] >= 8 && pool[1] >= 8 &&
             (pool[0] != selPool[0] || pool[1] != selPool[1])) {
    // A target square of the selected piece under the mouse.
    pool[0] -= 8;
    pool[1] -= 8;
    for (const auto &move : engine.chboard.pools[selPool[0]][selPool[1]]->prvmlist) {
      if (move.srcx == selPool[0] && move.srcy == selPool[1] && move.dstx == pool[0] && move.dsty == pool[1]) {
        bindTexture(14);
        const auto color = move_color(move.type, 0.5f);
        setColor(color.r, color.g, color.b, color.a);
        drawBlock(float(pool[0]) - 3.5f, float(pool[1]) - 3.5f, 1.0f);
        break;
      }
    }
  }
  if (selPool[0] != -1 && selPool[1] != -1) {
    // The selected piece and its moves.
    bindTexture(15);
    setColor(0.25f, 1.0f, 0.0f, 0.75f);
    drawBlock(float(selPool[0]) - 3.5f, float(selPool[1]) - 3.5f, 1.0f);
    bindTexture(13);
    for (const auto &move : engine.chboard.pools[selPool[0]][selPool[1]]->prvmlist) {
      const auto color = move_color(move.type, 0.75f);
      setColor(color.r, color.g, color.b, color.a);
      drawBlock(float(move.dstx) - 3.5f, float(move.dsty) - 3.5f, 1.0f);
    }
  }
}

void RealChessScene::drawChess() {
  for (const auto &figure : chTab) {
    bindTexture(figure.color == COLOR_WHITE ? figure.type : figure.type + 6);
    setColor(1.0f, 1.0f, 1.0f, 1.0f);
    drawBlock(figure.fx, figure.fy, figure.fz, figure.fs);
  }
}

void RealChessScene::drawCurtain() {
  setTexturing(false);
  setColor(0.0f, 0.0f, 0.0f, 0.75f);
  drawBlock(0.0f, 0.0f, 10.0f, 12.0f);
  setTexturing(true);
}

void RealChessScene::drawButts() {
  const auto id = selectionButts(lastPos);
  for (const auto &butt : buttList) {
    if (id == butt.id) {
      bindTexture(13);
      setColor(0.0f, 0.75f, 0.0f, 0.75f);
      drawButtHiLight(butt);
    }
    bindTexture(butt.texid);
    setColor(1.0f, 1.0f, 1.0f, 1.0f);
    drawBlock(butt.x, butt.y, 21.0f, butt.w, butt.h);
  }
}

void RealChessScene::drawGFX() {
  for (const auto &gfx : gfxList) {
    bindTexture(gfx.texid);
    setColor(1.0f, 1.0f, 1.0f, 1.0f);
    drawBlock(gfx.x, gfx.y, 30.0f, gfx.w, gfx.h);
  }
}

void RealChessScene::drawBlock(const float x, const float y, const float z, const float w, float h) {
  if (h <= 0.0f) {
    h = w;
  }
  drawQuad({x - w / 2.0f, y - h / 2.0f, x + w / 2.0f, y + h / 2.0f}, z, {0.0f, 0.0f, 1.0f, 1.0f});
}

// The highlight of a button: the border texture split into a left end, a stretched middle and a right end.
void RealChessScene::drawButtHiLight(const GLButton &butt) {
  const auto left = butt.x - butt.w / 2.0f;
  const auto right = butt.x + butt.w / 2.0f;
  const auto bottom = butt.y - butt.h / 2.0f;
  const auto top = butt.y + butt.h / 2.0f;
  const auto cap = butt.h / 2.0f;
  drawQuad({left, bottom, left + cap, top}, 20.0f, {0.0f, 0.0f, 0.5f, 1.0f});
  drawQuad({left + cap, bottom, right - cap, top}, 20.0f, {0.25f, 0.0f, 0.75f, 1.0f});
  drawQuad({right - cap, bottom, right, top}, 20.0f, {0.5f, 0.0f, 1.0f, 1.0f});
}

void RealChessScene::drawQuad(const glm::vec4 rect, const float z, const glm::vec4 uv) {
  program_->set_uniform("rect", rect);
  program_->set_uniform("depth", z);
  program_->set_uniform("uv_rect", uv);
  glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
}

void RealChessScene::bindTexture(const int texid) { textures_[static_cast<std::size_t>(texid)]->bind(); }

void RealChessScene::setColor(const float r, const float g, const float b, const float a) {
  program_->set_uniform("color", glm::vec4{r, g, b, a});
}

void RealChessScene::setTexturing(const bool enabled) { program_->set_uniform("use_texture", enabled ? 1 : 0); }
} // namespace real_chess
