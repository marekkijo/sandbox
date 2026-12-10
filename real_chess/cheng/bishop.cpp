#include "bishop.h"

BISHOP::BISHOP(void)
{
}

BISHOP::BISHOP(CHESS_COLOR c, signed char pX, signed char pY)
{
    color = c;
    type = TYPE_BISHOP;
    setPos(pX, pY);
}

BISHOP::~BISHOP(void)
{
}

void BISHOP::genMoves(void)
{
    if(live)
    {
        for(signed char cx = x + 1, cy = y + 1; cx <= 7 && cy <= 7; cx ++, cy ++)
        {
            if(chboard->pools[cx][cy] != 0)
            {
                if(chboard->pools[cx][cy]->color != color)
                    mlist->push_back(CHESSMOVE(TYPE_KILL, x, y, cx, cy));
                break;
            }
            else
                mlist->push_back(CHESSMOVE(TYPE_NORMAL, x, y, cx, cy));
        }
        for(signed char cx = x + 1, cy = y - 1; cx <= 7 && cy >= 0; cx ++, cy --)
        {
            if(chboard->pools[cx][cy] != 0)
            {
                if(chboard->pools[cx][cy]->color != color)
                    mlist->push_back(CHESSMOVE(TYPE_KILL, x, y, cx, cy));
                break;
            }
            else
                mlist->push_back(CHESSMOVE(TYPE_NORMAL, x, y, cx, cy));
        }
        for(signed char cx = x - 1, cy = y + 1; cx >= 0 && cy <= 7; cx --, cy ++)
        {
            if(chboard->pools[cx][cy] != 0)
            {
                if(chboard->pools[cx][cy]->color != color)
                    mlist->push_back(CHESSMOVE(TYPE_KILL, x, y, cx, cy));
                break;
            }
            else
                mlist->push_back(CHESSMOVE(TYPE_NORMAL, x, y, cx, cy));
        }
        for(signed char cx = x - 1, cy = y - 1; cx >= 0 && cy >= 0; cx --, cy --)
        {
            if(chboard->pools[cx][cy] != 0)
            {
                if(chboard->pools[cx][cy]->color != color)
                    mlist->push_back(CHESSMOVE(TYPE_KILL, x, y, cx, cy));
                break;
            }
            else
                mlist->push_back(CHESSMOVE(TYPE_NORMAL, x, y, cx, cy));
        }
    }
}

bool BISHOP::isAttacking(signed char pX, signed char pY)
{
    if(live)
    {
        for(signed char cx = x + 1, cy = y + 1; cx <= 7 && cy <= 7; cx ++, cy ++)
        {
            if(pX == cx && pY == cy)
                return true;
            if(chboard->pools[cx][cy] != 0)
                break;
        }
        for(signed char cx = x + 1, cy = y - 1; cx <= 7 && cy >= 0; cx ++, cy --)
        {
            if(pX == cx && pY == cy)
                return true;
            if(chboard->pools[cx][cy] != 0)
                break;
        }
        for(signed char cx = x - 1, cy = y + 1; cx >= 0 && cy <= 7; cx --, cy ++)
        {
            if(pX == cx && pY == cy)
                return true;
            if(chboard->pools[cx][cy] != 0)
                break;
        }
        for(signed char cx = x - 1, cy = y - 1; cx >= 0 && cy >= 0; cx --, cy --)
        {
            if(pX == cx && pY == cy)
                return true;
            if(chboard->pools[cx][cy] != 0)
                break;
        }
    }
    return false;
}
