#include "queen.h"

QUEEN::QUEEN(void)
{
}

QUEEN::QUEEN(CHESS_COLOR c, signed char pX, signed char pY)
{
    color = c;
    type = TYPE_QUEEN;
    setPos(pX, pY);
}

QUEEN::~QUEEN(void)
{
}

void QUEEN::genMoves(void)
{
    BISHOP::genMoves();
    ROOK::genMoves();
}

bool QUEEN::isAttacking(signed char pX, signed char pY)
{
    if(BISHOP::isAttacking(pX, pY))
        return true;
    return ROOK::isAttacking(pX, pY);
}
