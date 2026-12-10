#include "tweener.h"

namespace tweener
{
    TWEEN::TWEEN(unsigned int itime,
                 TWEENtype itype,
                 unsigned int idelay,
                 TWEENcb icbFun,
                 void *icbObj,
                 float iextra1,
                 float iextra2):
    time((float)itime),
    type(itype),
    delay((float)idelay),
    cbFun(icbFun),
    cbObj(icbObj),
    extra1(iextra1),
    extra2(iextra2)
    {
    }

    TWEEN::~TWEEN()
    {
    }
    void TWEEN::setTween(unsigned int itime,
                         TWEENtype itype,
                         unsigned int idelay,
                         TWEENcb icbFun,
                         void *icbObj,
                         float iextra1,
                         float iextra2)
    {
        time = (float)itime;
        type = itype;
        delay = (float)idelay;
        cbFun = icbFun;
        cbObj = icbObj;
        extra1 = iextra1;
        extra2 = iextra2;
    }

    void TWEEN::addParam(int *val, int endVal)
    {
        TWEENPROP prop;
        prop.dst = val;
        prop.begin.i = *val;
        prop.end.i = endVal;
        prop.type = INT;
        propList.push_back(prop);
    }

    void TWEEN::addParam(float *val, float endVal)
    {
        TWEENPROP prop;
        prop.dst = val;
        prop.begin.f = *val;
        prop.end.f = endVal;
        prop.type = FLOAT;
        propList.push_back(prop);
    }

    void TWEEN::addParam(double *val, double endVal)
    {
        TWEENPROP prop;
        prop.dst = val;
        prop.begin.d = *val;
        prop.end.d = endVal;
        prop.type = DOUBLE;
        propList.push_back(prop);
    }
}
