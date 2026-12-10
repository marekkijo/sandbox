# TicTacToe 3D

Noughts and crosses in a cube, which I wrote in OpenGL as a student, sometime between 2006 and 2009. Only
[a video](https://www.youtube.com/watch?v=dIpI1zB4uWA) is left, so this is a rebuild from it and from what I remember.

The cube is only looked at: the mouse turns it. A move is chosen in the helper view beside it, where every slice of the
cube lies flat. The slice under the pointer lights up in the cube, and so does the cell, with the lines through it that
can still be won. The marks are solid: O is three rings, seen from the front, from above and from the side; X is a cross
in each of those three planes, six bars along the diagonals of the faces.

- **Rules**: a full line of one mark wins, in any of the 13 directions, through the center and across the diagonals of
  the whole cube too: 49 lines in 3 × 3 × 3, 76 in 4 × 4 × 4, 109 in 5 × 5 × 5.
- In 3 × 3 × 3 the first player who takes the center cannot lose; a switch forbids it as the first move.
- **Players**: against the computer (either side), two players, or the computer against itself.
- **The computer**: minimax with alpha-beta pruning over the most promising moves, deepened step by step while a
  budget of positions lasts. A position is scored by the lines still open to one player only, the fuller the better.
  Easy picks among the better half of the moves by chance; every level takes a win and blocks a loss.
- The slices can be laid out as layers from the top, from the back or from the left. A move can be taken back.
