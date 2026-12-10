#ifndef __KNIGHT__
#define __KNIGHT__ 1

#include "chess.h"

class KNIGHT :
  virtual public CHESS
{
public:
    KNIGHT(void);
    KNIGHT(CHESS_COLOR c, signed char pX, signed char pY);
    ~KNIGHT(void);
    void genMoves(void);
    bool isAttacking(signed char pX, signed char pY);
};

#endif /* __KNIGHT__ */
