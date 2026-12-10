// The easing library of RealChess (2010) on its own: its curves drawn as it animates values, and a point moved with
// any of its easings.

#include "tweener_scene.hpp"

int main(int, char *[]) {
  tweener_demo::TweenerScene scene;
  return scene.run(1280, 800);
}
