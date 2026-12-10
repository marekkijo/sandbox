#include "knight.h"

KNIGHT::KNIGHT(void)
{
}

KNIGHT::KNIGHT(CHESS_COLOR c, signed char pX, signed char pY)
{
    color = c;
    type = TYPE_KNIGHT;
    setPos(pX, pY);
}

KNIGHT::~KNIGHT(void)
{
}

void KNIGHT::genMoves(void)
{
    if(live)
    {
        signed char
                xTab[] = {x + 1, x + 2, x + 1, x + 2, x - 1, x - 2, x - 1, x - 2},
                yTab[] = {y + 2, y + 1, y - 2, y - 1, y + 2, y + 1, y - 2, y - 1};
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
    }
}

bool KNIGHT::isAttacking(signed char pX, signed char pY)
{
    if(live)
    {
        signed char
                xTab[] = {x + 1, x + 2, x + 1, x + 2, x - 1, x - 2, x - 1, x - 2},
                yTab[] = {y + 2, y + 1, y - 2, y - 1, y + 2, y + 1, y - 2, y - 1};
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
