#include "chess.h"

CHESSBOARD *CHESS::chboard = 0;
list<CHESSMOVE> *CHESS::mhist = 0;
list<CHESSMOVE> *CHESS::mlist = 0;

CHESS::CHESS(void) :
  color(COLOR_WHITE),
  type(TYPE_PAWN),
  x(-1),
  y(-1),
  mnum(0),
  live(true)
{
}

CHESS::~CHESS(void)
{
}

bool CHESS::isNotUnderAttack()
{
    return !isUnderAttack(x, y);
}

bool CHESS::isNotUnderAttack(signed char pX, signed char pY)
{
    return !isUnderAttack(pX, pY);
}

bool CHESS::isUnderAttack()
{
    return isUnderAttack(x, y);
}

bool CHESS::isUnderAttack(signed char pX, signed char pY)
{
    if(color == COLOR_WHITE)
    {
        for(int i = 0; i < 16; i ++)
        {
            if(chboard->bchess[i]->isAttacking(pX, pY))
                return true;
        }
    }
    else
    {
        for(int i = 0; i < 16; i ++)
        {
            if(chboard->wchess[i]->isAttacking(pX, pY))
                return true;
        }
    }
    return false;
}

void CHESS::setPos(signed char pX, signed char pY)
{
    x = pX;
    y = pY;
    chboard->pools[x][y] = this;
}

void CHESS::chPos(signed char pX, signed char pY)
{
    chboard->pools[x][y] = 0;
    setPos(pX, pY);
}
