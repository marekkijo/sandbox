#include "pawn.h"

PAWN::PAWN(void)
{
}

PAWN::PAWN(CHESS_COLOR c, signed char pX, signed char pY)
{
    color = c;
    type = TYPE_PAWN;
    setPos(pX, pY);
}

PAWN::~PAWN(void)
{
}

void PAWN::genMoves(void)
{
    if(live)
    {
        switch(type)
        {
        case TYPE_PAWN:
            genPawnMoves();
            break;
        case TYPE_QUEEN:
            BISHOP::genMoves();
            ROOK::genMoves();
            break;
        case TYPE_KNIGHT:
            KNIGHT::genMoves();
            break;
        case TYPE_BISHOP:
            BISHOP::genMoves();
            break;
        case TYPE_ROOK:
            ROOK::genMoves();
            break;
        default: break;
        }
    }
}

bool PAWN::isAttacking(signed char pX, signed char pY)
{
    if(live)
    {
        switch(type)
        {
        case TYPE_PAWN:
            return isPawnAttacking(pX, pY);
        case TYPE_QUEEN:
            if(BISHOP::isAttacking(pX, pY))
                return true;
            return ROOK::isAttacking(pX, pY);
        case TYPE_KNIGHT:
            return KNIGHT::isAttacking(pX, pY);
        case TYPE_BISHOP:
            return BISHOP::isAttacking(pX, pY);
        case TYPE_ROOK:
            return ROOK::isAttacking(pX, pY);
        default: break;
        }
    }
    return false;
}

void PAWN::genPawnMoves(void)
{
    switch(color)
    {
    case COLOR_WHITE:
        if(y == 6)
        {
            if(chboard->pools[x][7] == 0)
            {
                mlist->push_back(CHESSMOVE(TYPE_PROMOTION_QUEEN,  x, y, x, 7));
                mlist->push_back(CHESSMOVE(TYPE_PROMOTION_KNIGHT, x, y, x, 7));
            }
            if(x > 0 && chboard->pools[x - 1][7] != 0 && chboard->pools[x - 1][7]->color == COLOR_BLACK)
            {
                mlist->push_back(CHESSMOVE(TYPE_KILL_PROMOTION_QUEEN,  x, y, x - 1, 7));
                mlist->push_back(CHESSMOVE(TYPE_KILL_PROMOTION_KNIGHT, x, y, x - 1, 7));
            }
            if(x < 7 && chboard->pools[x + 1][7] != 0 && chboard->pools[x + 1][7]->color == COLOR_BLACK)
            {
                mlist->push_back(CHESSMOVE(TYPE_KILL_PROMOTION_QUEEN,  x, y, x + 1, 7));
                mlist->push_back(CHESSMOVE(TYPE_KILL_PROMOTION_KNIGHT, x, y, x + 1, 7));
            }
        }
        else
        {
            if(chboard->pools[x][y + 1] == 0)
            {
                mlist->push_back(CHESSMOVE(TYPE_NORMAL, x, y, x, y + 1));
                if(mnum == 0 && chboard->pools[x][y + 2] == 0)
                {
                    mlist->push_back(CHESSMOVE(TYPE_JUMP, x, y, x, y + 2));
                }
            }
            if(x > 0 && chboard->pools[x - 1][y + 1] != 0 && chboard->pools[x - 1][y + 1]->color == COLOR_BLACK)
            {
                mlist->push_back(CHESSMOVE(TYPE_KILL, x, y, x - 1, y + 1));
            }
            if(x < 7 && chboard->pools[x + 1][y + 1] != 0 && chboard->pools[x + 1][y + 1]->color == COLOR_BLACK)
            {
                mlist->push_back(CHESSMOVE(TYPE_KILL, x, y, x + 1, y + 1));
            }
            if(!mhist->empty() && mhist->back().type == TYPE_JUMP)
            {
                if(mhist->back().dstx == x - 1 && mhist->back().dsty == y)
                {
                    mlist->push_back(CHESSMOVE(TYPE_EN_PASSANT, x, y, mhist->back().dstx, y + 1));
                }
                if(mhist->back().dstx == x + 1 && mhist->back().dsty == y)
                {
                    mlist->push_back(CHESSMOVE(TYPE_EN_PASSANT, x, y, mhist->back().dstx, y + 1));
                }
            }
        }
        break;
  case COLOR_BLACK:
        if(y == 1)
        {
            if(chboard->pools[x][0] == 0)
            {
                mlist->push_back(CHESSMOVE(TYPE_PROMOTION_QUEEN,  x, y, x, 0));
                mlist->push_back(CHESSMOVE(TYPE_PROMOTION_KNIGHT, x, y, x, 0));
            }
            if(x > 0 && chboard->pools[x - 1][0] != 0 && chboard->pools[x - 1][0]->color == COLOR_WHITE)
            {
                mlist->push_back(CHESSMOVE(TYPE_KILL_PROMOTION_QUEEN,  x, y, x - 1, 0));
                mlist->push_back(CHESSMOVE(TYPE_KILL_PROMOTION_KNIGHT, x, y, x - 1, 0));
            }
            if(x < 7 && chboard->pools[x + 1][0] != 0 && chboard->pools[x + 1][0]->color == COLOR_WHITE)
            {
                mlist->push_back(CHESSMOVE(TYPE_KILL_PROMOTION_QUEEN,  x, y, x + 1, 0));
                mlist->push_back(CHESSMOVE(TYPE_KILL_PROMOTION_KNIGHT, x, y, x + 1, 0));
            }
        }
        else
        {
            if(chboard->pools[x][y - 1] == 0)
            {
                mlist->push_back(CHESSMOVE(TYPE_NORMAL, x, y, x, y - 1));
                if(mnum == 0 && chboard->pools[x][y - 2] == 0)
                {
                    mlist->push_back(CHESSMOVE(TYPE_JUMP, x, y, x, y - 2));
                }
            }
            if(x > 0 && chboard->pools[x - 1][y - 1] != 0 && chboard->pools[x - 1][y - 1]->color == COLOR_WHITE)
            {
                mlist->push_back(CHESSMOVE(TYPE_KILL, x, y, x - 1, y - 1));
            }
            if(x < 7 && chboard->pools[x + 1][y - 1] != 0 && chboard->pools[x + 1][y - 1]->color == COLOR_WHITE)
            {
                mlist->push_back(CHESSMOVE(TYPE_KILL, x, y, x + 1, y - 1));
            }
            if(!mhist->empty() && mhist->back().type == TYPE_JUMP)
            {
                if(mhist->back().dstx == x - 1 && mhist->back().dsty == y)
                {
                    mlist->push_back(CHESSMOVE(TYPE_EN_PASSANT, x, y, mhist->back().dstx, y - 1));
                }
                if(mhist->back().dstx == x + 1 && mhist->back().dsty == y)
                {
                    mlist->push_back(CHESSMOVE(TYPE_EN_PASSANT, x, y, mhist->back().dstx, y - 1));
                }
            }
        }
        break;
    }
}

bool PAWN::isPawnAttacking(signed char pX, signed char pY)
{
    switch(color)
    {
    case COLOR_WHITE:
        {
            signed char
                    xTab[] = {x + 1, x - 1},
                    yTab[] = {y + 1, y + 1};
            if(pX == xTab[0] && pY == yTab[0])
                return true;
            if(pX == xTab[1] && pY == yTab[1])
                return true;
        }
        // a white pawn attacks forward only: without this break it also "attacked" the squares behind it
        break;
    case COLOR_BLACK:
        {
            signed char
                    xTab[] = {x + 1, x - 1},
                    yTab[] = {y - 1, y - 1};
            if(pX == xTab[0] && pY == yTab[0])
                return true;
            if(pX == xTab[1] && pY == yTab[1])
                return true;
        }
    }
    return false;
}
