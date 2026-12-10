#ifndef __CHESS__
#define __CHESS__ 1

#include <iostream>
#include <list>
using namespace std;

#include "chessboard.h"
#include "chessmove.h"

enum CHESS_COLOR
{
    COLOR_WHITE,
    COLOR_BLACK
};

enum CHESS_TYPE
{
    TYPE_KING,
    TYPE_QUEEN,
    TYPE_ROOK,
    TYPE_KNIGHT,
    TYPE_BISHOP,
    TYPE_PAWN
};

/*
czysto-wirtualna klasa trzymajaca podstawowe parametry dotyczące zarowno poszczegolnych
jak i wszystkich figur (wskazniki na kilka istotnych dla prawidlowego dzialania obiektow)
*/
class CHESS
{
public:
    static CHESSBOARD *chboard;
    static list<CHESSMOVE> *mhist;
    static list<CHESSMOVE> *mlist;
    list<CHESSMOVE> prvmlist;
    CHESS_COLOR color;
    CHESS_TYPE type;
    signed char x;
    signed char y;
    unsigned int mnum;
    bool live;

    CHESS(void);
    virtual ~CHESS(void);
    /*
    czysto-wirtualna funkcje specyficzne dla kazdego typu figury, czyli obliczanie
    mozliwych dla danego polozenia ruchow, czy sprawdzenie czy dana figora moze bic
    wskazane pole - istotne dla roszady i podobnych ruchow
    */
    virtual void genMoves(void) = 0;
    virtual bool isAttacking(signed char pX, signed char pY) = 0;
    static void setChessBoard(CHESSBOARD *chb)
    {
        chboard = chb;
    }
    static void setMovesHistory(list<CHESSMOVE> *mh)
    {
        mhist = mh;
    }
    static void setMovesList(list<CHESSMOVE> *ml)
    {
        mlist = ml;
    }
    bool isNotUnderAttack();
    bool isNotUnderAttack(signed char pX, signed char pY);
    bool isUnderAttack();
    bool isUnderAttack(signed char pX, signed char pY);
    void setPos(signed char pX, signed char pY);
    void chPos(signed char pX, signed char pY);
};

#endif /* __CHESS__ */
