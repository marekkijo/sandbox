# RealChess

A chess game I wrote in 2010 with Qt 4 and OpenGL: a player against the computer, the computer against itself or two
players at one board, on three levels, with animated moves.

- [`cheng`](cheng) is the chess engine: the rules, the generation of moves and the search for the move of the
  computer. It is the code of 2010, with the draws added in 2026: threefold repetition, the fifty-move rule and
  insufficient material end the game, and the computer avoids moves that repeat a position (unless it is behind and
  the draw saves it), so two computers no longer go round in circles.
- [`tweener`](../tweener) is the animation library that moves the pieces and the menus, also from 2010; it is a library
  of its own now, with a demo.
- The window, which was Qt, is now a scene on [`demo_kit`](../demo_kit), and the drawing, which was fixed function
  OpenGL, uses shaders. So the game also runs in the browser and on a phone.

Click or tap a piece and then the square it should go to. `N` starts a new game.
