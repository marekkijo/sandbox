#include "tweener.h"

#include <chrono>

namespace tweener
{
    /*
    Port: clock() counts processor time outside Windows, so the animations measure
    wall time in milliseconds since the first call instead.
    In double: a float of milliseconds keeps whole milliseconds only for the first 4.6 hours,
    and after a day it steps by 8 ms, which makes the animations judder
    */
    static double nowMs()
    {
        static const std::chrono::steady_clock::time_point origin = std::chrono::steady_clock::now();
        return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - origin).count();
    }

    template<class TYPE>
    TYPE abs(const TYPE &data)
    {
        if(data < TYPE(0)) return data * TYPE(-1);
        return data;
    }

    float TWEENER::pi = (float)((4.0 * atan(1.0 / 5.0) - atan(1.0 / 239.0)) * 4.0);

    TWEENER::TWEENER()
    {
        srand((unsigned int)time(0));
    }

    TWEENER::~TWEENER()
    {
    }

    TWEENid TWEENER::addTween(TWEEN &tw)
    {
        return addTween(tw, genUnique());
    }

    TWEENid TWEENER::addTween(TWEEN &tw, TWEENid id)
    {
        if(idList.count(id)) id = genUnique();
        idList.insert(tw.id = id);
        tw.start = nowMs() + tw.delay;
        tw.end = tw.start + tw.time;
        twList.push_back(tw);
        return id;
    }

    void TWEENER::makeStep()
    {
        if(!twList.empty())
        {
            timeact = nowMs();
            for(list<TWEEN>::iterator it(twList.begin()); it != twList.end();)
            {
                if(!stepTween(*it))
                    it = removeTween(it);
                else
                    it ++;
            }
        }
    }

    list<TWEEN>::iterator TWEENER::removeTween(list<TWEEN>::iterator it)
    {
        if(it->cbFun != 0) it->cbFun(it->id, it->cbObj);
        idList.erase(it->id);
        return twList.erase(it);
    }

    TWEENid TWEENER::genUnique()
    {
        TWEENid id = rand();
        while(idList.count(id))
            id = rand();
        return id;
    }

    bool TWEENER::stepTween(TWEEN &tw)
    {
        TWEENDATA b;
        TWEENDATA c;
        float t = (float)(timeact - tw.start);
        float d = (float)(tw.end - tw.start);
        float a = tw.extra1;
        float p = tw.extra2;
        float s = tw.extra1;
        if(tw.start >= timeact)
            return true;
        if(timeact >= tw.end)
        {
            for(list<TWEENPROP>::iterator it(tw.propList.begin()); it != tw.propList.end(); it ++)
            {
                switch(it->type)
                {
                case INT: *(int*)it->dst = it->end.i; break;
                case FLOAT: *(float*)it->dst = it->end.f; break;
                case DOUBLE: *(double*)it->dst = it->end.d; break;
                }
            }
            return false;
        }
        else
        {
            for(list<TWEENPROP>::iterator it(tw.propList.begin()); it != tw.propList.end(); it ++)
            {
                b = it->begin;
                c = it->end;
                switch(tw.type)
                {
                case LINEAR:
                    switch(it->type)
                    {
                    case INT:          funLinear(it->dst, b.i, c.i - b.i, t, d); break;
                    case FLOAT:        funLinear(it->dst, b.f, c.f - b.f, t, d); break;
                    case DOUBLE:       funLinear(it->dst, b.d, c.d - b.d, t, d); break;
                    }
                    break;
                        case IN_QUAD:
                    switch(it->type)
                    {
                    case INT:          funInQuad(it->dst, b.i, c.i - b.i, t, d); break;
                    case FLOAT:        funInQuad(it->dst, b.f, c.f - b.f, t, d); break;
                    case DOUBLE:       funInQuad(it->dst, b.d, c.d - b.d, t, d); break;
                    }
                    break;
                        case OUT_QUAD:
                    switch(it->type)
                    {
                    case INT:          funOutQuad(it->dst, b.i, c.i - b.i, t, d); break;
                    case FLOAT:        funOutQuad(it->dst, b.f, c.f - b.f, t, d); break;
                    case DOUBLE:       funOutQuad(it->dst, b.d, c.d - b.d, t, d); break;
                    }
                    break;
                        case INOUT_QUAD:
                    switch(it->type)
                    {
                    case INT:          funInOutQuad(it->dst, b.i, c.i - b.i, t, d); break;
                    case FLOAT:        funInOutQuad(it->dst, b.f, c.f - b.f, t, d); break;
                    case DOUBLE:       funInOutQuad(it->dst, b.d, c.d - b.d, t, d); break;
                    }
                    break;
                        case IN_CUBIC:
                    switch(it->type)
                    {
                    case INT:          funInCubic(it->dst, b.i, c.i - b.i, t, d); break;
                    case FLOAT:        funInCubic(it->dst, b.f, c.f - b.f, t, d); break;
                    case DOUBLE:       funInCubic(it->dst, b.d, c.d - b.d, t, d); break;
                    }
                    break;
                        case OUT_CUBIC:
                    switch(it->type)
                    {
                    case INT:          funOutCubic(it->dst, b.i, c.i - b.i, t, d); break;
                    case FLOAT:        funOutCubic(it->dst, b.f, c.f - b.f, t, d); break;
                    case DOUBLE:       funOutCubic(it->dst, b.d, c.d - b.d, t, d); break;
                    }
                    break;
                        case INOUT_CUBIC:
                    switch(it->type)
                    {
                    case INT:          funInOutCubic(it->dst, b.i, c.i - b.i, t, d); break;
                    case FLOAT:        funInOutCubic(it->dst, b.f, c.f - b.f, t, d); break;
                    case DOUBLE:       funInOutCubic(it->dst, b.d, c.d - b.d, t, d); break;
                    }
                    break;
                        case IN_QUART:
                    switch(it->type)
                    {
                    case INT:          funInQuart(it->dst, b.i, c.i - b.i, t, d); break;
                    case FLOAT:        funInQuart(it->dst, b.f, c.f - b.f, t, d); break;
                    case DOUBLE:       funInQuart(it->dst, b.d, c.d - b.d, t, d); break;
                    }
                    break;
                        case OUT_QUART:
                    switch(it->type)
                    {
                    case INT:          funOutQuart(it->dst, b.i, c.i - b.i, t, d); break;
                    case FLOAT:        funOutQuart(it->dst, b.f, c.f - b.f, t, d); break;
                    case DOUBLE:       funOutQuart(it->dst, b.d, c.d - b.d, t, d); break;
                    }
                    break;
                        case INOUT_QUART:
                    switch(it->type)
                    {
                    case INT:          funInOutQuart(it->dst, b.i, c.i - b.i, t, d); break;
                    case FLOAT:        funInOutQuart(it->dst, b.f, c.f - b.f, t, d); break;
                    case DOUBLE:       funInOutQuart(it->dst, b.d, c.d - b.d, t, d); break;
                    }
                    break;
                        case IN_QUINT:
                    switch(it->type)
                    {
                    case INT:          funInQuint(it->dst, b.i, c.i - b.i, t, d); break;
                    case FLOAT:        funInQuint(it->dst, b.f, c.f - b.f, t, d); break;
                    case DOUBLE:       funInQuint(it->dst, b.d, c.d - b.d, t, d); break;
                    }
                    break;
                        case OUT_QUINT:
                    switch(it->type)
                    {
                    case INT:          funOutQuint(it->dst, b.i, c.i - b.i, t, d); break;
                    case FLOAT:        funOutQuint(it->dst, b.f, c.f - b.f, t, d); break;
                    case DOUBLE:       funOutQuint(it->dst, b.d, c.d - b.d, t, d); break;
                    }
                    break;
                        case INOUT_QUINT:
                    switch(it->type)
                    {
                    case INT:          funInOutQuint(it->dst, b.i, c.i - b.i, t, d); break;
                    case FLOAT:        funInOutQuint(it->dst, b.f, c.f - b.f, t, d); break;
                    case DOUBLE:       funInOutQuint(it->dst, b.d, c.d - b.d, t, d); break;
                    }
                    break;
                        case IN_SINE:
                    switch(it->type)
                    {
                    case INT:          funInSine(it->dst, b.i, c.i - b.i, t, d); break;
                    case FLOAT:        funInSine(it->dst, b.f, c.f - b.f, t, d); break;
                    case DOUBLE:       funInSine(it->dst, b.d, c.d - b.d, t, d); break;
                    }
                    break;
                        case OUT_SINE:
                    switch(it->type)
                    {
                    case INT:          funOutSine(it->dst, b.i, c.i - b.i, t, d); break;
                    case FLOAT:        funOutSine(it->dst, b.f, c.f - b.f, t, d); break;
                    case DOUBLE:       funOutSine(it->dst, b.d, c.d - b.d, t, d); break;
                    }
                    break;
                        case INOUT_SINE:
                    switch(it->type)
                    {
                    case INT:          funInOutSine(it->dst, b.i, c.i - b.i, t, d); break;
                    case FLOAT:        funInOutSine(it->dst, b.f, c.f - b.f, t, d); break;
                    case DOUBLE:       funInOutSine(it->dst, b.d, c.d - b.d, t, d); break;
                    }
                    break;
                        case IN_EXPO:
                    switch(it->type)
                    {
                    case INT:          funInExpo(it->dst, b.i, c.i - b.i, t, d); break;
                    case FLOAT:        funInExpo(it->dst, b.f, c.f - b.f, t, d); break;
                    case DOUBLE:       funInExpo(it->dst, b.d, c.d - b.d, t, d); break;
                    }
                    break;
                        case OUT_EXPO:
                    switch(it->type)
                    {
                    case INT:          funOutExpo(it->dst, b.i, c.i - b.i, t, d); break;
                    case FLOAT:        funOutExpo(it->dst, b.f, c.f - b.f, t, d); break;
                    case DOUBLE:       funOutExpo(it->dst, b.d, c.d - b.d, t, d); break;
                    }
                    break;
                        case INOUT_EXPO:
                    switch(it->type)
                    {
                    case INT:          funInOutExpo(it->dst, b.i, c.i - b.i, t, d); break;
                    case FLOAT:        funInOutExpo(it->dst, b.f, c.f - b.f, t, d); break;
                    case DOUBLE:       funInOutExpo(it->dst, b.d, c.d - b.d, t, d); break;
                    }
                    break;
                        case IN_CIRC:
                    switch(it->type)
                    {
                    case INT:          funInCirc(it->dst, b.i, c.i - b.i, t, d); break;
                    case FLOAT:        funInCirc(it->dst, b.f, c.f - b.f, t, d); break;
                    case DOUBLE:       funInCirc(it->dst, b.d, c.d - b.d, t, d); break;
                    }
                    break;
                        case OUT_CIRC:
                    switch(it->type)
                    {
                    case INT:          funOutCirc(it->dst, b.i, c.i - b.i, t, d); break;
                    case FLOAT:        funOutCirc(it->dst, b.f, c.f - b.f, t, d); break;
                    case DOUBLE:       funOutCirc(it->dst, b.d, c.d - b.d, t, d); break;
                    }
                    break;
                        case INOUT_CIRC:
                    switch(it->type)
                    {
                    case INT:          funInOutCirc(it->dst, b.i, c.i - b.i, t, d); break;
                    case FLOAT:        funInOutCirc(it->dst, b.f, c.f - b.f, t, d); break;
                    case DOUBLE:       funInOutCirc(it->dst, b.d, c.d - b.d, t, d); break;
                    }
                    break;
                        case IN_ELASTIC:
                    switch(it->type)
                    {
                    case INT:          funInElastic(it->dst, b.i, c.i - b.i, p, a, t, d); break;
                    case FLOAT:        funInElastic(it->dst, b.f, c.f - b.f, p, a, t, d); break;
                    case DOUBLE:       funInElastic(it->dst, b.d, c.d - b.d, p, a, t, d); break;
                    }
                    break;
                        case OUT_ELASTIC:
                    switch(it->type)
                    {
                    case INT:          funOutElastic(it->dst, b.i, c.i - b.i, p, a, t, d); break;
                    case FLOAT:        funOutElastic(it->dst, b.f, c.f - b.f, p, a, t, d); break;
                    case DOUBLE:       funOutElastic(it->dst, b.d, c.d - b.d, p, a, t, d); break;
                    }
                    break;
                        case INOUT_ELASTIC:
                    switch(it->type)
                    {
                    case INT:          funInOutElastic(it->dst, b.i, c.i - b.i, p, a, t, d); break;
                    case FLOAT:        funInOutElastic(it->dst, b.f, c.f - b.f, p, a, t, d); break;
                    case DOUBLE:       funInOutElastic(it->dst, b.d, c.d - b.d, p, a, t, d); break;
                    }
                    break;
                        case IN_BACK:
                    switch(it->type)
                    {
                    case INT:          funInBack(it->dst, b.i, c.i - b.i, s, t, d); break;
                    case FLOAT:        funInBack(it->dst, b.f, c.f - b.f, s, t, d); break;
                    case DOUBLE:       funInBack(it->dst, b.d, c.d - b.d, s, t, d); break;
                    }
                    break;
                        case OUT_BACK:
                    switch(it->type)
                    {
                    case INT:          funOutBack(it->dst, b.i, c.i - b.i, s, t, d); break;
                    case FLOAT:        funOutBack(it->dst, b.f, c.f - b.f, s, t, d); break;
                    case DOUBLE:       funOutBack(it->dst, b.d, c.d - b.d, s, t, d); break;
                    }
                    break;
                        case INOUT_BACK:
                    switch(it->type)
                    {
                    case INT:          funInOutBack(it->dst, b.i, c.i - b.i, s, t, d); break;
                    case FLOAT:        funInOutBack(it->dst, b.f, c.f - b.f, s, t, d); break;
                    case DOUBLE:       funInOutBack(it->dst, b.d, c.d - b.d, s, t, d); break;
                    }
                    break;
                        case IN_BOUNCE:
                    switch(it->type)
                    {
                    case INT:          funInBounce(it->dst, b.i, c.i - b.i, t, d); break;
                    case FLOAT:        funInBounce(it->dst, b.f, c.f - b.f, t, d); break;
                    case DOUBLE:       funInBounce(it->dst, b.d, c.d - b.d, t, d); break;
                    }
                    break;
                        case OUT_BOUNCE:
                    switch(it->type)
                    {
                    case INT:          funOutBounce(it->dst, b.i, c.i - b.i, t, d); break;
                    case FLOAT:        funOutBounce(it->dst, b.f, c.f - b.f, t, d); break;
                    case DOUBLE:       funOutBounce(it->dst, b.d, c.d - b.d, t, d); break;
                    }
                    break;
                        case INOUT_BOUNCE:
                    switch(it->type)
                    {
                    case INT:          funInOutBounce(it->dst, b.i, c.i - b.i, t, d); break;
                    case FLOAT:        funInOutBounce(it->dst, b.f, c.f - b.f, t, d); break;
                    case DOUBLE:       funInOutBounce(it->dst, b.d, c.d - b.d, t, d); break;
                    }
                    break;
                }
            }
            return true;
        }
    }

    template<class actType>
    void TWEENER::funLinear(void *dst, actType b, actType c, float t, float d)
    {
        *(actType*)dst = (actType)(c * t / d + b);
    }

    template<class actType>
    void TWEENER::funInQuad(void *dst, actType b, actType c, float t, float d)
    {
        *(actType*)dst = (actType)(c * (t /= d) * t + b);
    }

    template<class actType>
    void TWEENER::funOutQuad(void *dst, actType b, actType c, float t, float d)
    {
        *(actType*)dst = (actType)(-c * (t /= d) * (t - 2.0f) + b);
    }

    template<class actType>
    void TWEENER::funInOutQuad(void *dst, actType b, actType c, float t, float d)
    {
        if((t /= d / 2.0f) < 1.0f)
            *(actType*)dst = (actType)(c / 2.0f * t * t + b);
        else
            *(actType*)dst = (actType)(-c / 2.0f * ((--t) * (t - 2.0f) - 1.0f) + b);
    }

    template<class actType>
    void TWEENER::funInCubic(void *dst, actType b, actType c, float t, float d)
    {
        *(actType*)dst = (actType)(c * (t /= d) * t * t + b);
    }

    template<class actType>
    void TWEENER::funOutCubic(void *dst, actType b, actType c, float t, float d)
    {
        *(actType*)dst = (actType)(c * ((t = t / d - 1.0f) * t * t + 1.0f) + b);
    }

    template<class actType>
    void TWEENER::funInOutCubic(void *dst, actType b, actType c, float t, float d)
    {
        if((t /= d / 2.0f) < 1.0f)
            *(actType*)dst = (actType)(c / 2.0f * t * t * t + b);
        else
            *(actType*)dst = (actType)(c / 2.0f * ((t -= 2.0f) * t * t + 2.0f) + b);
    }

    template<class actType>
    void TWEENER::funInQuart(void *dst, actType b, actType c, float t, float d)
    {
        *(actType*)dst = (actType)(c * (t /= d) * t * t * t + b);
    }

    template<class actType>
    void TWEENER::funOutQuart(void *dst, actType b, actType c, float t, float d)
    {
        *(actType*)dst = (actType)(-c * ((t = t / d - 1.0f) * t * t * t - 1.0f) + b);
    }

    template<class actType>
    void TWEENER::funInOutQuart(void *dst, actType b, actType c, float t, float d)
    {
        if((t /= d / 2.0f) < 1.0f)
            *(actType*)dst = (actType)(c / 2.0f * t * t * t * t + b);
        else
            *(actType*)dst = (actType)(-c / 2.0f * ((t -= 2.0f) * t * t * t - 2.0f) + b);
    }

    template<class actType>
    void TWEENER::funInQuint(void *dst, actType b, actType c, float t, float d)
    {
        *(actType*)dst = (actType)(c * (t /= d) * t * t * t * t + b);
    }

    template<class actType>
    void TWEENER::funOutQuint(void *dst, actType b, actType c, float t, float d)
    {
        *(actType*)dst = (actType)(c * ((t = t / d - 1.0f) * t * t * t * t + 1.0f) + b);
    }

    template<class actType>
    void TWEENER::funInOutQuint(void *dst, actType b, actType c, float t, float d)
    {
        if((t /= d / 2.0f) < 1.0f)
            *(actType*)dst = (actType)(c / 2.0f * t * t * t * t * t + b);
        else
            *(actType*)dst = (actType)(c / 2.0f * ((t -= 2.0f) * t * t * t * t + 2.0f) + b);
    }

    template<class actType>
    void TWEENER::funInSine(void *dst, actType b, actType c, float t, float d)
    {
        *(actType*)dst = (actType)(-c * cos(t / d * (pi / 2.0f)) + c + b);
    }

    template<class actType>
    void TWEENER::funOutSine(void *dst, actType b, actType c, float t, float d)
    {
        *(actType*)dst = (actType)(c * sin(t / d * (pi / 2.0f)) + b);
    }

    template<class actType>
    void TWEENER::funInOutSine(void *dst, actType b, actType c, float t, float d)
    {
        *(actType*)dst = (actType)(-c / 2.0f * (cos(pi * t / d) - 1.0f) + b);
    }

    template<class actType>
    void TWEENER::funInExpo(void *dst, actType b, actType c, float t, float d)
    {
        *(actType*)dst = (actType)(t == 0.0f ? b : (c * pow(2.0f, 10.0f * (t / d - 1.0f)) + b));
    }

    template<class actType>
    void TWEENER::funOutExpo(void *dst, actType b, actType c, float t, float d)
    {
        *(actType*)dst = (actType)(t == d ? (b + c) : (c * (-pow(2.0f, -10.0f * t / d) + 1.0f) + b));
    }

    template<class actType>
    void TWEENER::funInOutExpo(void *dst, actType b, actType c, float t, float d)
    {
        if(t == 0.0f)
            *(actType*)dst = (actType)(b);
        else if(t == d)
            *(actType*)dst = (actType)(b + c);
        else if((t /= d / 2.0f) < 1.0f)
            *(actType*)dst = (actType)(c / 2.0f * pow(2.0f, 10.0f * (t - 1.0f)) + b);
        else
            *(actType*)dst = (actType)(c / 2.0f * (-pow(2.0f, -10.0f * --t) + 2.0f) + b);
    }

    template<class actType>
    void TWEENER::funInCirc(void *dst, actType b, actType c, float t, float d)
    {
        *(actType*)dst = (actType)(-c * (sqrt(1.0f - (t /= d) * t) - 1.0f) + b);
    }

    template<class actType>
    void TWEENER::funOutCirc(void *dst, actType b, actType c, float t, float d)
    {
        *(actType*)dst = (actType)(c * sqrt(1.0f - (t = t / d - 1.0f) * t) + b);
    }

    template<class actType>
    void TWEENER::funInOutCirc(void *dst, actType b, actType c, float t, float d)
    {
        if((t /= d / 2.0f) < 1.0f)
            *(actType*)dst = (actType)(-c / 2.0f * (sqrt(1.0f - t * t) - 1.0f) + b);
        else
            *(actType*)dst = (actType)(c / 2.0f * (sqrt(1.0f - (t -= 2.0f) * t) + 1.0f) + b);
    }

    template<class actType>
    void TWEENER::funInElastic(void *dst, actType b, actType c, float p, float a, float t, float d)
    {
        if(t == 0.0f)
            *(actType*)dst = (actType)(b);
        else if((t /= d) == 1.0f)
            *(actType*)dst = (actType)(b + c);
        else
        {
            float s;
            if(p == 0.0f)
                p = d * 0.3f;
            if(a == 0.0f || a < abs(c))
            {
                a = (float)c;
                s = p / 4.0f;
            }
            else
                s = (float)(p / (2.0f * pi) * asin(c / a));
            *(actType*)dst = (actType)(-(a * pow(2.0f, 10.0f * (t -= 1)) * sin((t * d - s) * (2.0f * pi) / p)) + b);
        }
    }

    template<class actType>
    void TWEENER::funOutElastic(void *dst, actType b, actType c, float p, float a, float t, float d)
    {
        if(t == 0.0f)
            *(actType*)dst = (actType)(b);
        else if((t /= d) == 1.0f)
            *(actType*)dst = (actType)(b + c);
        else
        {
            float s;
            if(p == 0.0f)
                p = d * 0.3f;
            if(a == 0.0f || a < abs(c))
            {
                a = (float)c;
                s = p / 4.0f;
            }
            else
                s = (float)(p / (2.0f * pi) * asin(c / a));
            *(actType*)dst = (actType)(a * pow(2.0f, -10.0f * t) * sin((t * d - s) * (2.0f * pi) / p) + c + b);
        }
    }

    template<class actType>
    void TWEENER::funInOutElastic(void *dst, actType b, actType c, float p, float a, float t, float d)
    {
        if(t == 0.0f)
            *(actType*)dst = (actType)(b);
        else if((t /= d / 2.0f) == 2.0f)
            *(actType*)dst = (actType)(b + c);
        else
        {
            float s;
            if(p == 0.0f)
                p = d * (0.3f * 1.5f);
            if(a == 0.0f || a < abs(c))
            {
                a = (float)c;
                s = p / 4.0f;
            }
            else
                s = (float)(p / (2.0f * pi) * asin(c / a));
            if(t < 1.0f)
                *(actType*)dst = (actType)(-0.5f * (a * pow(2.0f, 10.0f * (t -= 1.0f)) * sin((t * d - s) * (2.0f * pi) / p)) + b);
            else
                *(actType*)dst = (actType)(a * pow(2.0f, -10.0f * (t -= 1.0f)) * sin((t * d - s) * (2.0f * pi) / p) * 0.5f + c + b);
        }
    }

    template<class actType>
    void TWEENER::funInBack(void *dst, actType b, actType c, float s, float t, float d)
    {
        if(s == 0.0f) s = 1.70158f;
        *(actType*)dst = (actType)(c * (t /= d) * t * ((s + 1.0f) * t - s) + b);
    }

    template<class actType>
    void TWEENER::funOutBack(void *dst, actType b, actType c, float s, float t, float d)
    {
        if(s == 0.0f) s = 1.70158f;
        *(actType*)dst = (actType)(c * ((t = t / d - 1.0f) * t * ((s + 1.0f) * t + s) + 1.0f) + b);
    }

    template<class actType>
    void TWEENER::funInOutBack(void *dst, actType b, actType c, float s, float t, float d)
    {
        if(s == 0.0f) s = 1.70158f;
        if((t /= d / 2.0f) < 1.0f)
            *(actType*)dst = (actType)(c / 2.0f * (t * t * (((s *= (1.525f)) + 1.0f) * t - s)) + b);
        else
            *(actType*)dst = (actType)(c / 2.0f * ((t -= 2.0f) * t * (((s *= (1.525f)) + 1.0f) * t + s) + 2.0f) + b);
    }

    template<class actType>
    void TWEENER::funInBounce(void *dst, actType b, actType c, float t, float d)
    {
        actType tmp;
        funOutBounce(&tmp, (actType)0, (actType)c, d - t, d);
        *(actType*)dst = (actType)(c - tmp + b);
    }

    template<class actType>
    void TWEENER::funOutBounce(void *dst, actType b, actType c, float t, float d)
    {
        if((t /= d) < (1.0f / 2.75f))
            *(actType*)dst = (actType)(c * (7.5625f * t * t) + b);
        else if (t < (2.0f / 2.75f))
            *(actType*)dst = (actType)(c * (7.5625f * (t -= (1.5f / 2.75f)) * t + 0.75f) + b);
        else if (t < (2.5f / 2.75f))
            *(actType*)dst = (actType)(c * (7.5625f * (t -= (2.25f / 2.75f)) * t + 0.9375f) + b);
        else
            *(actType*)dst = (actType)(c * (7.5625f * (t -= (2.625f / 2.75f)) * t + 0.984375f) + b);
    }

    template<class actType>
    void TWEENER::funInOutBounce(void *dst, actType b, actType c, float t, float d)
    {
        actType tmp;
        if(t < d / 2.0f)
        {
            funInBounce(&tmp, (actType)0, (actType)c, t * 2.0f, d);
            *(actType*)dst = (actType)(tmp * 0.5f + b);
        }
        else
        {
            funOutBounce(&tmp, (actType)0, (actType)c, t * 2.0f - d, d);
            *(actType*)dst = (actType)(tmp * 0.5f + c * 0.5f + b);
        }
    }
}
