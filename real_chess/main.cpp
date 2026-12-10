// RealChess (2010): a chess game with its own engine (cheng) and animation library (tweener), first written with Qt 4
// and OpenGL 1.x. Ported to SDL3 and OpenGL ES 3 / WebGL 2.

#include "real_chess_scene.hpp"

#include <gp/utils/utils.hpp>

int main(int, char *[]) {
  gp::utils::set_working_directory();

  real_chess::RealChessScene scene;
  scene.init(800, 800, "RealChess");
  return scene.exec();
}
