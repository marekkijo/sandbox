#ifndef __ROOK__
#define __ROOK__ 1

#include "chess.h"

class ROOK  :
  virtual public CHESS
{
public:
    ROOK(void);
    ROOK(CHESS_COLOR c, signed char pX, signed char pY);
    ~ROOK(void);
    void genMoves(void);
    bool isAttacking(signed char pX, signed char pY);
};

#endif /* __ROOK__ */
