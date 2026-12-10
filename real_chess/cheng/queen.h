#ifndef __QUEEN__
#define __QUEEN__ 1

#include "chess.h"
#include "bishop.h"
#include "rook.h"

class QUEEN :
  virtual public CHESS,
  public BISHOP,
  public ROOK
{
public:
    QUEEN(void);
    QUEEN(CHESS_COLOR c, signed char pX, signed char pY);
    ~QUEEN(void);
    void genMoves(void);
    bool isAttacking(signed char pX, signed char pY);
};

#endif /* __QUEEN__ */
