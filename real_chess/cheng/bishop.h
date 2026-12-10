#ifndef __BISHOP__
#define __BISHOP__ 1

#include "chess.h"

class BISHOP :
  virtual public CHESS
{
public:
    BISHOP(void);
    BISHOP(CHESS_COLOR c, signed char pX, signed char pY);
    ~BISHOP(void);
    void genMoves(void);
    bool isAttacking(signed char pX, signed char pY);
};

#endif /* __BISHOP__ */
