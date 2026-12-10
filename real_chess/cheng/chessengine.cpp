#include "chessengine.h"

CHESSBOARD CHESSENGINE::chboard;

CHESSENGINE::CHESSENGINE(void)
{
    genCallback = 0;
    genCallbackObject = 0;
    srand((unsigned int)(time(0)));
    CHESS::setChessBoard(&chboard);
    CHESS::setMovesHistory(&mhist);
    resetAll();
}

CHESSENGINE::~CHESSENGINE(void)
{
    chboard.resetAll();
    for(int i = 0; i < 16; i ++)
    {
        delete chboard.wchess[i];
        delete chboard.bchess[i];
        chboard.wchess[i] = chboard.bchess[i] = 0;
    }
}

void CHESSENGINE::setGenCallback(void (*cbfun)(void *pt), void *cbobj)
{
    genCallback = cbfun;
    genCallbackObject = cbobj;
}

void CHESSENGINE::resetAll(void)
{
    chboard.resetAll();
    for(int i = 0; i < 16; i ++)
    {
        delete chboard.wchess[i];
        delete chboard.bchess[i];
        chboard.wchess[i] = chboard.bchess[i] = 0;
    }

    mhist.clear();
    wBestMoves.clear();
    bBestMoves.clear();
    actState = STATE_NOTHING;

    /* 0, 2 or 4 */
    wIterCount = 0;
    bIterCount = 0;

    iterCount = 0;
    actIterCount = 0;
    countingWag = 0;
}

void CHESSENGINE::init(void)
{
    resetAll();
    actMoveColor = COLOR_WHITE;

    chboard.wchess[ 0] = new PAWN(  COLOR_WHITE, 0, 1);
    chboard.wchess[ 1] = new PAWN(  COLOR_WHITE, 1, 1);
    chboard.wchess[ 2] = new PAWN(  COLOR_WHITE, 2, 1);
    chboard.wchess[ 3] = new PAWN(  COLOR_WHITE, 3, 1);
    chboard.wchess[ 4] = new PAWN(  COLOR_WHITE, 4, 1);
    chboard.wchess[ 5] = new PAWN(  COLOR_WHITE, 5, 1);
    chboard.wchess[ 6] = new PAWN(  COLOR_WHITE, 6, 1);
    chboard.wchess[ 7] = new PAWN(  COLOR_WHITE, 7, 1);
    chboard.wchess[ 8] = new ROOK(  COLOR_WHITE, 0, 0);
    chboard.wchess[ 9] = new KNIGHT(COLOR_WHITE, 1, 0);
    chboard.wchess[10] = new BISHOP(COLOR_WHITE, 2, 0);
    chboard.wchess[11] = new QUEEN( COLOR_WHITE, 3, 0);
    chboard.wchess[12] = new KING(  COLOR_WHITE, 4, 0);
    chboard.wchess[13] = new BISHOP(COLOR_WHITE, 5, 0);
    chboard.wchess[14] = new KNIGHT(COLOR_WHITE, 6, 0);
    chboard.wchess[15] = new ROOK(  COLOR_WHITE, 7, 0);

    chboard.bchess[ 0] = new PAWN(  COLOR_BLACK, 0, 6);
    chboard.bchess[ 1] = new PAWN(  COLOR_BLACK, 1, 6);
    chboard.bchess[ 2] = new PAWN(  COLOR_BLACK, 2, 6);
    chboard.bchess[ 3] = new PAWN(  COLOR_BLACK, 3, 6);
    chboard.bchess[ 4] = new PAWN(  COLOR_BLACK, 4, 6);
    chboard.bchess[ 5] = new PAWN(  COLOR_BLACK, 5, 6);
    chboard.bchess[ 6] = new PAWN(  COLOR_BLACK, 6, 6);
    chboard.bchess[ 7] = new PAWN(  COLOR_BLACK, 7, 6);
    chboard.bchess[ 8] = new ROOK(  COLOR_BLACK, 0, 7);
    chboard.bchess[ 9] = new KNIGHT(COLOR_BLACK, 1, 7);
    chboard.bchess[10] = new BISHOP(COLOR_BLACK, 2, 7);
    chboard.bchess[11] = new QUEEN( COLOR_BLACK, 3, 7);
    chboard.bchess[12] = new KING(  COLOR_BLACK, 4, 7);
    chboard.bchess[13] = new BISHOP(COLOR_BLACK, 5, 7);
    chboard.bchess[14] = new KNIGHT(COLOR_BLACK, 6, 7);
    chboard.bchess[15] = new ROOK(  COLOR_BLACK, 7, 7);
}

void CHESSENGINE::genMoves(void)
{
    if(actMoveColor == COLOR_WHITE)
        iterCount = wIterCount;
    else
        iterCount = bIterCount;
    actCalcColor = actMoveColor;
    actIterCount = 0;
    calcMoves();
}

CHESSMOVE CHESSENGINE::useBestMove()
{
    int rNum;
    list<CHESSMOVE>::iterator it;
    if(actMoveColor == COLOR_WHITE)
    {
        cerr << wBestMoves.size();
        if(!wBestMoves.empty())
        {
            rNum = rand() % wBestMoves.size();
            it = wBestMoves.begin();
            for(int i = 0; i < rNum; i ++, it ++);
            useMove(it);
        }
    }
    else
    {
        cerr << bBestMoves.size();
        if(!bBestMoves.empty())
        {
            rNum = rand() % bBestMoves.size();
            it = bBestMoves.begin();
            for(int i = 0; i < rNum; i ++, it ++);
            useMove(it);
        }
    }
    return *it;
}

void CHESSENGINE::useMove(list<CHESSMOVE>::iterator move)
{
    makeMove(move);
    checkState();
}

void CHESSENGINE::checkState()
{
    actState = STATE_NOTHING;
    list<CHESSMOVE> mlist;
    CHESS::setMovesList(&mlist);
    if(actMoveColor == COLOR_WHITE)
    {
        if(chboard.wchess[12]->isUnderAttack())
            actState = STATE_CHECK;
        for(int i = 0; i < 16; i ++)
            chboard.wchess[i]->genMoves();
    }
    else
    {
        if(chboard.bchess[12]->isUnderAttack())
            actState = STATE_CHECK;
        for(int i = 0; i < 16; i ++)
            chboard.bchess[i]->genMoves();
    }
    for(list<CHESSMOVE>::iterator it(mlist.begin()); it != mlist.end();)
    {
        if(confirmMove(it))
            it = mlist.erase(it);
        else
            it ++;
    }
    if(mlist.empty())
        actState = actState == STATE_CHECK ? STATE_CHECKMATE : STATE_PAT;
}

void CHESSENGINE::calcMoves(void)
{
    list<CHESSMOVE> mlist;
    CHESS::setMovesList(&mlist);

    if(actMoveColor == COLOR_WHITE)
        for(int i = 0; i < 16; i ++)
            chboard.wchess[i]->genMoves();
    else
        for(int i = 0; i < 16; i ++)
            chboard.bchess[i]->genMoves();

    for(list<CHESSMOVE>::iterator it(mlist.begin()); it != mlist.end();)
    {
        if(confirmMove(it))
            it = mlist.erase(it);
        else
            it ++;
    }

    if(mlist.empty())
    {
        if(countingWag != 0)
        {
            if(actMoveColor == COLOR_WHITE)
            {
                if(chboard.wchess[12]->isUnderAttack())
                    *countingWag += (actCalcColor != actMoveColor ? 1500.0 : -6000.0) / pow(double(actIterCount), 3);
            }
            else
            {
                if(chboard.bchess[12]->isUnderAttack())
                    *countingWag += (actCalcColor != actMoveColor ? 1500.0 : -6000.0) / pow(double(actIterCount), 3);
            }
        }
    }

    if(actIterCount < iterCount)
    {
        actIterCount ++;
        double *lastWag = countingWag;
        double tmpWagValue = 0.0;

        if(lastWag != 0)
        {
            for(list<CHESSMOVE>::iterator it(mlist.begin()); it != mlist.end();)
            {
                countingWag = &(it->wag);
                simMove(it ++);
                tmpWagValue += *countingWag;
            }
            *lastWag += tmpWagValue / double(actIterCount);
        }
        else
        {
            for(list<CHESSMOVE>::iterator it(mlist.begin()); it != mlist.end();)
            {
                countingWag = &(it->wag);
                simMove(it ++);
            }
        }

        countingWag = lastWag;
        actIterCount --;
    }

    if(actIterCount == 0)
    {
        sortMoves(&mlist);
        if(genCallback != 0)
            genCallback(genCallbackObject);
    }
}

bool CHESSENGINE::confirmMove(list<CHESSMOVE>::iterator move)
{
    bool toDump = false;
    makeMove(move);
    if(chboard.pools[move->dstx][move->dsty]->color == COLOR_WHITE)
    {
        if(chboard.wchess[12]->isUnderAttack())
            toDump = true;
    }
    else
    {
        if(chboard.bchess[12]->isUnderAttack())
            toDump = true;
    }
    undoMove();
    return toDump;
}

void CHESSENGINE::simMove(list<CHESSMOVE>::iterator move)
{
    getPoints(move);
    makeMove(move);
    //getCheckPoints(move);
    calcMoves();
    undoMove();
}

void CHESSENGINE::sortMoves(list<CHESSMOVE> *mlist)
{
    if(!mlist->empty())
    {
        if(actMoveColor == COLOR_WHITE)
            for(int i = 0; i < 16; i ++)
                chboard.wchess[i]->prvmlist.clear();
        else
            for(int i = 0; i < 16; i ++)
                chboard.bchess[i]->prvmlist.clear();
        for(list<CHESSMOVE>::iterator it(mlist->begin()); it != mlist->end(); it ++)
            chboard.pools[it->srcx][it->srcy]->prvmlist.push_back(*it);
        mlist->sort();
        double hiWag = (--mlist->end())->wag;
        wBestMoves.clear();
        bBestMoves.clear();
        if(actMoveColor == COLOR_WHITE)
        {
            for(list<CHESSMOVE>::iterator it(mlist->begin()); it != mlist->end(); it ++)
                if(it->wag == hiWag) wBestMoves.push_back(*it);
        }
        else
        {
            for(list<CHESSMOVE>::iterator it(mlist->begin()); it != mlist->end(); it ++)
                if(it->wag == hiWag) bBestMoves.push_back(*it);
        }
    }
}

void CHESSENGINE::makeMove(list<CHESSMOVE>::iterator move)
{
    mhist.push_back(*move);
    chboard.pools[move->srcx][move->srcy]->mnum ++;
    switch(move->type)
    {
    case TYPE_NORMAL:
    case TYPE_JUMP:
        chboard.pools[move->srcx][move->srcy]->chPos(move->dstx, move->dsty);
        break;
  case TYPE_KILL:
        chboard.pools[move->dstx][move->dsty]->live = false;
        if(chboard.pools[move->srcx][move->srcy]->color == COLOR_WHITE)
            chboard.toBTrunc(move->dstx, move->dsty);
        else
            chboard.toWTrunc(move->dstx, move->dsty);
        chboard.pools[move->srcx][move->srcy]->chPos(move->dstx, move->dsty);
        break;
  case TYPE_PROMOTION_QUEEN:
        chboard.pools[move->srcx][move->srcy]->chPos(move->dstx, move->dsty);
        chboard.pools[move->dstx][move->dsty]->type = TYPE_QUEEN;
        break;
  case TYPE_PROMOTION_KNIGHT:
        chboard.pools[move->srcx][move->srcy]->chPos(move->dstx, move->dsty);
        chboard.pools[move->dstx][move->dsty]->type = TYPE_KNIGHT;
        break;
  case TYPE_KILL_PROMOTION_QUEEN:
        chboard.pools[move->dstx][move->dsty]->live = false;
        if(chboard.pools[move->srcx][move->srcy]->color == COLOR_WHITE)
            chboard.toBTrunc(move->dstx, move->dsty);
        else
            chboard.toWTrunc(move->dstx, move->dsty);
        chboard.pools[move->srcx][move->srcy]->chPos(move->dstx, move->dsty);
        chboard.pools[move->dstx][move->dsty]->type = TYPE_QUEEN;
        break;
  case TYPE_KILL_PROMOTION_KNIGHT:
        chboard.pools[move->dstx][move->dsty]->live = false;
        if(chboard.pools[move->srcx][move->srcy]->color == COLOR_WHITE)
            chboard.toBTrunc(move->dstx, move->dsty);
        else
            chboard.toWTrunc(move->dstx, move->dsty);
        chboard.pools[move->srcx][move->srcy]->chPos(move->dstx, move->dsty);
        chboard.pools[move->dstx][move->dsty]->type = TYPE_KNIGHT;
        break;
  case TYPE_EN_PASSANT:
        chboard.pools[move->dstx][move->srcy]->live = false;
        if(chboard.pools[move->srcx][move->srcy]->color == COLOR_WHITE)
            chboard.toBTrunc(move->dstx, move->srcy);
        else
            chboard.toWTrunc(move->dstx, move->srcy);
        chboard.pools[move->srcx][move->srcy]->chPos(move->dstx, move->dsty);
        break;
  case TYPE_SHORT_CASTLING:
        chboard.pools[4][move->srcy]->chPos(6, move->dsty);
        chboard.pools[7][move->srcy]->mnum ++;
        chboard.pools[7][move->srcy]->chPos(5, move->dsty);
        break;
  case TYPE_LONG_CASTLING:
        chboard.pools[4][move->srcy]->chPos(2, move->dsty);
        chboard.pools[0][move->srcy]->mnum ++;
        chboard.pools[0][move->srcy]->chPos(3, move->dsty);
        break;
    }
    actMoveColor = actMoveColor == COLOR_WHITE ? COLOR_BLACK : COLOR_WHITE;
}

void CHESSENGINE::undoMove()
{
    actMoveColor = actMoveColor == COLOR_WHITE ? COLOR_BLACK : COLOR_WHITE;
    if(!mhist.empty())
    {
        list<CHESSMOVE>::iterator move(--mhist.end());
        chboard.pools[move->dstx][move->dsty]->mnum --;
        switch(move->type)
        {
        case TYPE_NORMAL:
        case TYPE_JUMP:
            chboard.pools[move->dstx][move->dsty]->chPos(move->srcx, move->srcy);
            break;
    case TYPE_KILL:
            chboard.pools[move->dstx][move->dsty]->chPos(move->srcx, move->srcy);
            if(chboard.pools[move->srcx][move->srcy]->color == COLOR_WHITE)
                chboard.fromBTrunc(move->dstx, move->dsty);
            else
                chboard.fromWTrunc(move->dstx, move->dsty);
            chboard.pools[move->dstx][move->dsty]->live = true;
            break;
    case TYPE_PROMOTION_QUEEN:
    case TYPE_PROMOTION_KNIGHT:
            chboard.pools[move->dstx][move->dsty]->type = TYPE_PAWN;
            chboard.pools[move->dstx][move->dsty]->chPos(move->srcx, move->srcy);
            break;
    case TYPE_KILL_PROMOTION_QUEEN:
    case TYPE_KILL_PROMOTION_KNIGHT:
            chboard.pools[move->dstx][move->dsty]->type = TYPE_PAWN;
            chboard.pools[move->dstx][move->dsty]->chPos(move->srcx, move->srcy);
            if(chboard.pools[move->srcx][move->srcy]->color == COLOR_WHITE)
                chboard.fromBTrunc(move->dstx, move->dsty);
            else
                chboard.fromWTrunc(move->dstx, move->dsty);
            chboard.pools[move->dstx][move->dsty]->live = true;
            break;
    case TYPE_EN_PASSANT:
            chboard.pools[move->dstx][move->dsty]->chPos(move->srcx, move->srcy);
            if(chboard.pools[move->srcx][move->srcy]->color == COLOR_WHITE)
                chboard.fromBTrunc(move->dstx, move->srcy);
            else
                chboard.fromWTrunc(move->dstx, move->srcy);
            chboard.pools[move->dstx][move->srcy]->live = true;
            break;
    case TYPE_SHORT_CASTLING:
            chboard.pools[6][move->dsty]->chPos(4, move->srcy);
            chboard.pools[5][move->dsty]->mnum --;
            chboard.pools[5][move->dsty]->chPos(7, move->srcy);
            break;
    case TYPE_LONG_CASTLING:
            chboard.pools[2][move->dsty]->chPos(4, move->srcy);
            chboard.pools[3][move->dsty]->mnum --;
            chboard.pools[3][move->dsty]->chPos(0, move->srcy);
            break;
        }
        mhist.erase(move);
    }
}

void CHESSENGINE::getPoints(list<CHESSMOVE>::iterator move)
{
    double tmpPoints = 0.0;
    switch(move->type)
    {
    case TYPE_KILL:
    case TYPE_KILL_PROMOTION_QUEEN:
    case TYPE_KILL_PROMOTION_KNIGHT:
        switch(chboard.pools[move->dstx][move->dsty]->type)
        {
        case TYPE_PAWN:
            tmpPoints += 1.0;
            break;
        case TYPE_ROOK:
        case TYPE_BISHOP:
        case TYPE_KNIGHT:
            tmpPoints += 3.5;
            break;
        case TYPE_QUEEN:
            tmpPoints += 8.0;
            break;
        default: break;
        }
        break;
  case TYPE_EN_PASSANT:
        tmpPoints += 1.1;
        break;
        default: break;
  }
    switch(move->type)
    {
    case TYPE_PROMOTION_QUEEN:
    case TYPE_KILL_PROMOTION_QUEEN:
        tmpPoints += 3.5;
        break;
    case TYPE_PROMOTION_KNIGHT:
    case TYPE_KILL_PROMOTION_KNIGHT:
        tmpPoints += 3.0;
        break;
    default: break;
    }
    *countingWag += actCalcColor == actMoveColor ? tmpPoints : -(tmpPoints * 1.25);
}

void CHESSENGINE::getCheckPoints(list<CHESSMOVE>::iterator move)
{
    if(chboard.pools[move->dstx][move->dsty]->color == COLOR_WHITE)
    {
        if(chboard.bchess[12]->isUnderAttack())
            *countingWag += actCalcColor != actMoveColor ? 20 : -80;
    }
    else
    {
        if(chboard.wchess[12]->isUnderAttack())
            *countingWag += actCalcColor != actMoveColor ? 20 : -80;
    }
}

ostream & operator<<(ostream &out, const CHESSMOVE &move)
{
    switch(move.type)
    {
    case TYPE_NORMAL:
        out << "TYPE_NORMAL                : ";
        break;
    case TYPE_JUMP:
        out << "TYPE_JUMP                  : ";
        break;
    case TYPE_KILL:
        out << "TYPE_KILL                  : ";
        break;
    case TYPE_PROMOTION_QUEEN:
        out << "TYPE_PROMOTION_QUEEN       : ";
        break;
    case TYPE_PROMOTION_KNIGHT:
        out << "TYPE_PROMOTION_KNIGHT      : ";
        break;
    case TYPE_KILL_PROMOTION_QUEEN:
        out << "TYPE_KILL_PROMOTION_QUEEN  : ";
        break;
    case TYPE_KILL_PROMOTION_KNIGHT:
        out << "TYPE_KILL_PROMOTION_KNIGHT : ";
        break;
    case TYPE_EN_PASSANT:
        out << "TYPE_EN_PASSANT            : ";
        break;
    case TYPE_SHORT_CASTLING:
        out << "TYPE_SHORT_CASTLING        : ";
        break;
    case TYPE_LONG_CASTLING:
        out << "TYPE_LONG_CASTLING         : ";
        break;
    }
    switch(CHESSENGINE::chboard.pools[move.srcx][move.srcy]->color)
    {
    case COLOR_WHITE:
        out << "WHITE_";
        break;
    case COLOR_BLACK:
        out << "BLACK_";
        break;
    }
    switch(CHESSENGINE::chboard.pools[move.srcx][move.srcy]->type)
    {
    case TYPE_KING:
        out << "KING   ";
        break;
    case TYPE_QUEEN:
        out << "QUEEN  ";
        break;
    case TYPE_ROOK:
        out << "ROOK   ";
        break;
    case TYPE_KNIGHT:
        out << "KNIGHT ";
        break;
    case TYPE_BISHOP:
        out << "BISHOP ";
        break;
    case TYPE_PAWN:
        out << "PAWN   ";
        break;
    }
    out << char('A' + move.srcx);
    out << int(move.srcy + 1) << "->";
    out << char('A' + move.dstx);
    out << int(move.dsty + 1);
    out << " WAG = " << move.wag;
    return out;
}

ostream & operator<<(ostream &out, const CHESSBOARD &cb)
{
    for(int y = 7; y >= 0; y --)
    {
        for(int x = 0; x <= 7; x ++)
        {
            if(cb.pools[x][y] != 0)
            {
                switch(cb.pools[x][y]->color)
                {
                case COLOR_WHITE:
                    out << "w";
                    break;
                case COLOR_BLACK:
                    out << "b";
                    break;
                }
                switch(cb.pools[x][y]->type)
                {
                case TYPE_KING:
                    out << "K";
                    break;
                case TYPE_QUEEN:
                    out << "Q";
                    break;
                case TYPE_ROOK:
                    out << "R";
                    break;
                case TYPE_KNIGHT:
                    out << "N";
                    break;
                case TYPE_BISHOP:
                    out << "B";
                    break;
                case TYPE_PAWN:
                    out << "P";
                    break;
                }
            }
            else
                out << "__";
        }
        if(y != 0) out << endl;
    }
    return out;
}
