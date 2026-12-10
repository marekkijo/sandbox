#ifndef __PAWN__
#define __PAWN__ 1

#include "chess.h"
#include "knight.h"
#include "bishop.h"
#include "rook.h"

class PAWN  :
  virtual public CHESS,
  public KNIGHT,
  public BISHOP,
  public ROOK
{
public:
    PAWN(void);
    PAWN(CHESS_COLOR c, signed char pX, signed char pY);
    ~PAWN(void);
    void genMoves(void);
    bool isAttacking(signed char pX, signed char pY);
protected:
    void genPawnMoves(void);
    bool isPawnAttacking(signed char pX, signed char pY);
};

#endif /* __PAWN__ */
