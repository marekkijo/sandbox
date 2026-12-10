#ifndef __KING__
#define __KING__ 1

#include "chess.h"

class KING :
  public CHESS
{
public:
    KING(void);
    KING(CHESS_COLOR c, signed char pX, signed char pY);
    ~KING(void);
    void genMoves(void);
    bool isAttacking(signed char pX, signed char pY);
};

#endif /* __KING__ */
