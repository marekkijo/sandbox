#include "rook.h"

ROOK::ROOK(void)
{
}

ROOK::ROOK(CHESS_COLOR c, signed char pX, signed char pY)
{
    color = c;
    type = TYPE_ROOK;
    setPos(pX, pY);
}

ROOK::~ROOK(void)
{
}

void ROOK::genMoves(void)
{
    if(live)
    {
        for(signed char cx = x + 1, cy = y; cx <= 7; cx ++)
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
        for(signed char cx = x - 1, cy = y; cx >= 0; cx --)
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
        for(signed char cx = x, cy = y + 1; cy <= 7; cy ++)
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
        for(signed char cx = x, cy = y - 1; cy >= 0; cy --)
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

bool ROOK::isAttacking(signed char pX, signed char pY)
{
    if(live)
    {
        for(signed char cx = x + 1, cy = y; cx <= 7; cx ++)
        {
            if(pX == cx && pY == cy)
                return true;
            if(chboard->pools[cx][cy] != 0)
                break;
        }
        for(signed char cx = x - 1, cy = y; cx >= 0; cx --)
        {
            if(pX == cx && pY == cy)
                return true;
            if(chboard->pools[cx][cy] != 0)
                break;
        }
        for(signed char cx = x, cy = y + 1; cy <= 7; cy ++)
        {
            if(pX == cx && pY == cy)
                return true;
            if(chboard->pools[cx][cy] != 0)
                break;
        }
        for(signed char cx = x, cy = y - 1; cy >= 0; cy --)
        {
            if(pX == cx && pY == cy)
                return true;
            if(chboard->pools[cx][cy] != 0)
                break;
        }
    }
    return false;
}
