#ifndef __CHESSMOVE__
#define __CHESSMOVE__ 1

enum MOVE_TYPE
{
    TYPE_NORMAL,
    TYPE_JUMP,
    TYPE_KILL,
    TYPE_PROMOTION_QUEEN,
    TYPE_PROMOTION_KNIGHT,
    TYPE_KILL_PROMOTION_QUEEN,
    TYPE_KILL_PROMOTION_KNIGHT,
    TYPE_EN_PASSANT,
    TYPE_SHORT_CASTLING,
    TYPE_LONG_CASTLING
};

/*
klasa ta opisuje szczegolowo ruch dla danej fugury
*/
class CHESSMOVE
{
public:
    MOVE_TYPE type;
    signed char srcx;
    signed char srcy;
    signed char dstx;
    signed char dsty;
    double wag;

    CHESSMOVE(void);
    CHESSMOVE(MOVE_TYPE type, signed char srcx, signed char srcy, signed char dstx, signed char dsty);
    ~CHESSMOVE(void);
    /*
    dodatkowe przeciazenie operatora bylo konieczne dla latwego sortowania
    ruchow umieszczonych na liscie STL
    */
    bool operator<(const CHESSMOVE &move) const
    {
        return wag < move.wag;
    }

};

#endif /* __CHESSMOVE__ */
