// RealChess (2010): a chess game with its own engine (cheng) and animation library (tweener), first written with Qt 4
// and OpenGL 1.x. Ported to SDL3 and OpenGL ES 3 / WebGL 2.

#include "real_chess_scene.hpp"

int main(int, char *[]) {
  real_chess::RealChessScene scene;
  return scene.run(800, 800);
}
