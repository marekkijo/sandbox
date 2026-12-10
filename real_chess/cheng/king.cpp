#include "king.h"

KING::KING(void)
{
}

KING::KING(CHESS_COLOR c, signed char pX, signed char pY)
{
    color = c;
    type = TYPE_KING;
    setPos(pX, pY);
}

KING::~KING(void)
{
}

void KING::genMoves(void)
{
    if(live)
    {
        signed char
                xTab[] = {x    , x + 1, x + 1, x + 1, x    , x - 1, x - 1, x - 1},
                yTab[] = {y + 1, y + 1, y    , y - 1, y - 1, y - 1, y    , y + 1};
        signed char
                *cx = xTab,
                *cy = yTab;
        for(int i = 0; i < 8; i ++, cx ++, cy ++)
        {
            if(*cx <= 7 && *cx >= 0 && *cy <= 7 && *cy >= 0)
            {
                if(chboard->pools[*cx][*cy] != 0)
                {
                    if(chboard->pools[*cx][*cy]->color != color)
                        mlist->push_back(CHESSMOVE(TYPE_KILL, x, y, *cx, *cy));
                }
                else
                    mlist->push_back(CHESSMOVE(TYPE_NORMAL, x, y, *cx, *cy));
            }
        }
        bool
                sCastling = mnum == 0 && chboard->pools[7][y] != 0 && chboard->pools[7][y]->mnum == 0 &&
                            chboard->pools[6][y] == 0 && chboard->pools[5][y] == 0,
                            lCastling = mnum == 0 && chboard->pools[0][y] != 0 && chboard->pools[0][y]->mnum == 0 &&
                                        chboard->pools[1][y] == 0 && chboard->pools[2][y] == 0 && chboard->pools[3][y] == 0;
        if(sCastling || lCastling)
        {
            if(isNotUnderAttack())
            {
                if(sCastling && isNotUnderAttack(5, y))
                {
                    mlist->push_back(CHESSMOVE(TYPE_SHORT_CASTLING, x, y, 6, y));
                }
                if(lCastling && isNotUnderAttack(3, y))
                {
                    mlist->push_back(CHESSMOVE(TYPE_LONG_CASTLING, x, y, 2, y));
                }
            }
        }
    }
}

bool KING::isAttacking(signed char pX, signed char pY)
{
    if(live)
    {
        signed char
                xTab[] = {x    , x + 1, x + 1, x + 1, x    , x - 1, x - 1, x - 1},
                yTab[] = {y + 1, y + 1, y    , y - 1, y - 1, y - 1, y    , y + 1};
        signed char
                *cx = xTab,
                *cy = yTab;
        for(int i = 0; i < 8; i ++, cx ++, cy ++)
        {
            if(pX == *cx && pY == *cy)
                return true;
        }
    }
    return false;
}
