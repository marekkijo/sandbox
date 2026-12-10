#ifndef __CHESSBOARD__
#define __CHESSBOARD__ 1

class CHESS;

/*
klasa zajmujaca sie wiekszoscia spraw dotyczacych rozstawienia figor,
ktore z nich sa zbite itp
*/
class CHESSBOARD
{
public:
    CHESS *wchess[16];
    CHESS *bchess[16];
    CHESS *wtrunc[16];
    CHESS *btrunc[16];
    CHESS *pools[8][8];
    int wtcount;
    int btcount;

    CHESSBOARD(void);
    ~CHESSBOARD(void);
    void resetAll(void);
    void toWTrunc(signed char pX, signed char pY);
    void toBTrunc(signed char pX, signed char pY);
    void fromWTrunc(signed char pX, signed char pY);
    void fromBTrunc(signed char pX, signed char pY);
};

#endif /* __CHESSBOARD__ */
