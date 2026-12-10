#ifndef __CHESSENGINE__
#define __CHESSENGINE__ 1

#include <iostream>
#include <list>
#include <stdlib.h>
#include <math.h>
#include <time.h>
using namespace std;

#include "chess.h"
#include "pawn.h"
#include "rook.h"
#include "knight.h"
#include "bishop.h"
#include "queen.h"
#include "king.h"
#include "chessboard.h"
#include "chessmove.h"

/*
opis stanu w jakim znajduje sie gra
*/
enum CHESS_STATE
{
    STATE_NOTHING,
    STATE_PAT,
    STATE_CHECK,
    STATE_CHECKMATE
};

/*
klasa zajmujaca sie wszelaka logika gry
*/
class CHESSENGINE
{
public:
    static CHESSBOARD chboard;
    list<CHESSMOVE> mhist;
    list<CHESSMOVE> wBestMoves;
    list<CHESSMOVE> bBestMoves;
    CHESS_COLOR actMoveColor;
    CHESS_COLOR actCalcColor;
    CHESS_STATE actState;
    unsigned int wIterCount;
    unsigned int bIterCount;
    unsigned int iterCount;
    unsigned int actIterCount;
    double *countingWag;
    void (*genCallback)(void *pt);
    void *genCallbackObject;

    CHESSENGINE(void);
    ~CHESSENGINE(void);
    /*
    ustawienie funkcji zwrotnej wywolywanej po obliczeniu mozliwych
    lub rozsadnych dla komputera ruchow
    */
    void setGenCallback(void (*cbfun)(void *pt), void *cbobj);
    /*
    przywrocenie poczatkowego stanu gry
    */
    void resetAll(void);
    /*
    zainicjowanie nowej gry - stworzenie figur, rozstawienie ich itp
    */
    void init(void);
    /*
    generowanie mozliwych rochow
    */
    void genMoves(void);
    /*
    wykonanie ruchu najrozsadniejszego dla komputera
    */
    CHESSMOVE useBestMove();
    /*
    wykonanie wskazanego ruchu
    */
    void useMove(list<CHESSMOVE>::iterator move);
    /*
    sprawdzenie stanu gry (checkmate, check, pat)
    */
    void checkState();
    /*
    obliczanie wartosci dla rochow (ich oplacalnosci dla komputerowego gracza)
    */
    void calcMoves(void);
    /*
    potwierdzenie ruchu, czyli sprawdzenie czy dany roch nie spowoduje ze
    krol stanie sie szachowany
    true - gdy bedzie szachowany - odrzucenie ruchu
    */
    bool confirmMove(list<CHESSMOVE>::iterator move);
    /*
    symulowanie ruchow, niezbedne przy obliczaniu wartosci
    */
    void simMove(list<CHESSMOVE>::iterator move);
    /*
    sortowanie i odrzucanie bezwartosciowych rochow
    */
    void sortMoves(list<CHESSMOVE> *mlist);
    /*
    wykonanie ruchu - ustawienie odpowiednich stanow dal figur
    */
    void makeMove(list<CHESSMOVE>::iterator move);
    /*
    cofniecie ostatniego ruchu - uzywane przy symulacji
    */
    void undoMove();
    /*
    pobranie wartosci dla aktualnie przetwarzanego ruchu
    na minus lub na plus - w zaleznosci czy to jest przetwarzany ruch
    dla przeciwnika czy aktualnego gracza
    */
    void getPoints(list<CHESSMOVE>::iterator move);
    void getCheckPoints(list<CHESSMOVE>::iterator move);
};

/*
kilka operatorow dla cout'a dla uatwienia przy w stępnym testowaniu
*/
ostream & operator<<(ostream &out, const CHESSMOVE &move);
ostream & operator<<(ostream &out, const CHESSBOARD &cb);

#endif /* __CHESSENGINE__ */
