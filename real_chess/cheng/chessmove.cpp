#include "chessmove.h"

CHESSMOVE::CHESSMOVE(void)
{
}

CHESSMOVE::CHESSMOVE(MOVE_TYPE t, signed char sx, signed char sy, signed char dx, signed char dy) :
  type(t),
  srcx(sx),
  srcy(sy),
  dstx(dx),
  dsty(dy),
  wag(0.0)
{
}

CHESSMOVE::~CHESSMOVE(void)
{
}
