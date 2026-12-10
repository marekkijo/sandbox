#include "chessboard.h"

CHESSBOARD::CHESSBOARD(void) :
  wtcount(0),
  btcount(0)
{
    for(int i = 0; i < 16; i ++)
        wchess[i] = bchess[i] = 0;
    resetAll();
}

CHESSBOARD::~CHESSBOARD(void)
{
    resetAll();
}

void CHESSBOARD::resetAll(void)
{
    for(int i = 0; i < 16; i ++)
        wtrunc[i] = btrunc[i] = 0;
    for(int x = 0; x < 8; x ++)
        for(int y = 0; y < 8; y ++)
            pools[x][y] = 0;
    wtcount = btcount = 0;
}

void CHESSBOARD::toWTrunc(signed char pX, signed char pY)
{
    wtrunc[wtcount ++] = pools[pX][pY];
    pools[pX][pY] = 0;
}

void CHESSBOARD::toBTrunc(signed char pX, signed char pY)
{
    btrunc[btcount ++] = pools[pX][pY];
    pools[pX][pY] = 0;
}


void CHESSBOARD::fromWTrunc(signed char pX, signed char pY)
{
    pools[pX][pY] = wtrunc[-- wtcount];
}

void CHESSBOARD::fromBTrunc(signed char pX, signed char pY)
{
    pools[pX][pY] = btrunc[-- btcount];
}
