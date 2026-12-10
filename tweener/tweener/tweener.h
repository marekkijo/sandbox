#ifndef __TWEENER__
#define __TWEENER__ 1

#include <set>
#include <list>
#include <cstdlib>
#include <time.h>
#include <math.h>
using namespace std;

/*
biblioteka obslogujaca animacje, stworzylem ja z przeznaczeniem dla OpenGL
*/
namespace tweener
{
    union TWEENDATA;
    class TWEENPROP;
    class TWEEN;
    class TWEENER;

    template<class TYPE>
    TYPE abs(const TYPE &data);

    typedef unsigned int TWEENid;
    typedef void(*TWEENcb)(TWEENid id, void *obj);

    /*
    identyfikatory wskazujace na funkcje animacji
    */
    enum TWEENtype
    {
        LINEAR,
        IN_QUAD,
        OUT_QUAD,
        INOUT_QUAD,
        IN_CUBIC,
        OUT_CUBIC,
        INOUT_CUBIC,
        IN_QUART,
        OUT_QUART,
        INOUT_QUART,
        IN_QUINT,
        OUT_QUINT,
        INOUT_QUINT,
        IN_SINE,
        OUT_SINE,
        INOUT_SINE,
        IN_EXPO,
        OUT_EXPO,
        INOUT_EXPO,
        IN_CIRC,
        OUT_CIRC,
        INOUT_CIRC,
        IN_ELASTIC,
        OUT_ELASTIC,
        INOUT_ELASTIC,
        IN_BACK,
        OUT_BACK,
        INOUT_BACK,
        IN_BOUNCE,
        OUT_BOUNCE,
        INOUT_BOUNCE
    };

    /*
    typ danych ktorego dotyczy animacja
    */
    enum TWEENDATAtype
    {
        INT,
        FLOAT,
        DOUBLE
    };

    /*
    unia wstrzymujaca parametry animacji - wartosc poczatkowa, koncowa itp.
    unia dla oszczednosci pamieci
    */
    union TWEENDATA
    {
        int i;
        float f;
        double d;
    };

    /*
    wlasciwosci dotyczace jednej animowanej wartosci
    */
    class TWEENPROP
    {
    public:
        void *dst;
        TWEENDATA begin;
        TWEENDATA end;
        TWEENDATAtype type;
    };

    /*
    pojedyncza animacjia wrzucana na liste animacji, trzyma ona parametry takich jak:
    funkcja zwrotna, czas, opoznienie, parametry dodatkowe dla funkcji animacji
    */
    class TWEEN
    {
        friend class TWEENER;
    public:
        float time;
        TWEENtype type;
        float delay;
        TWEENcb cbFun;
        void *cbObj;
        float extra1;
        float extra2;

        TWEEN(unsigned int itime = 1000,
              TWEENtype itype = LINEAR,
              unsigned int idelay = 0,
              TWEENcb icbFun = 0,
              void *icbObj = 0,
              float iextra1 = 0.0f,
              float iextra2 = 0.0f);
        ~TWEEN();
        void setTween(unsigned int itime = 1000,
                      TWEENtype itype = LINEAR,
                      unsigned int idelay = 0,
                      TWEENcb icbFun = 0,
                      void *icbObj = 0,
                      float iextra1 = 0.0f,
                      float iextra2 = 0.0f);
        /*
        dodawanie parametrow do konkretnej animacji - dodaje to obiekty typu TWEENPROP
        na liste parametrow
        */
        void addParam(int *val, int endVal);
        void addParam(float *val, float endVal);
        void addParam(double *val, double endVal);
    private:
        list<TWEENPROP> propList;
        TWEENid id;
        double start;
        double end;
    };

    /*
    glowna klasa zajmujaca sie przetwarzaniem
    poprzednia wersja tej klasy wprzeliczala wartosci wprowadzonych parametrow
    co jakis czas w oddzielnych watkach, jednak metoda ta byla zalezna od platformy
    z czego ostatecznie zrezygnowalem gdy chcialem wykozystac te klase w QT
    */
    class TWEENER
    {
        friend long tweenerLoop(long lParam);
    public:
        TWEENER();
        ~TWEENER();
        /*
        dodawanie animacji na liste - pobieranie aktualnego czasu itp.
        */
        TWEENid addTween(TWEEN &tw);
        TWEENid addTween(TWEEN &tw, TWEENid id);
        /*
        reczne odswierzenie wartosci wskazanych do animacji zmiennych
        */
        void makeStep();
    private:
        static float pi;
        set<TWEENid> idList;
        list<TWEEN> twList;
        double timeact;

        list<TWEEN>::iterator removeTween(list<TWEEN>::iterator it);
        TWEENid genUnique();
        bool stepTween(TWEEN &tw);

        /*
        funkcje animacji
        */
        template<class actType> void funLinear(void *dst, actType b, actType c, float t, float d);
        template<class actType> void funInQuad(void *dst, actType b, actType c, float t, float d);
        template<class actType> void funOutQuad(void *dst, actType b, actType c, float t, float d);
        template<class actType> void funInOutQuad(void *dst, actType b, actType c, float t, float d);
        template<class actType> void funInCubic(void *dst, actType b, actType c, float t, float d);
        template<class actType> void funOutCubic(void *dst, actType b, actType c, float t, float d);
        template<class actType> void funInOutCubic(void *dst, actType b, actType c, float t, float d);
        template<class actType> void funInQuart(void *dst, actType b, actType c, float t, float d);
        template<class actType> void funOutQuart(void *dst, actType b, actType c, float t, float d);
        template<class actType> void funInOutQuart(void *dst, actType b, actType c, float t, float d);
        template<class actType> void funInQuint(void *dst, actType b, actType c, float t, float d);
        template<class actType> void funOutQuint(void *dst, actType b, actType c, float t, float d);
        template<class actType> void funInOutQuint(void *dst, actType b, actType c, float t, float d);
        template<class actType> void funInSine(void *dst, actType b, actType c, float t, float d);
        template<class actType> void funOutSine(void *dst, actType b, actType c, float t, float d);
        template<class actType> void funInOutSine(void *dst, actType b, actType c, float t, float d);
        template<class actType> void funInExpo(void *dst, actType b, actType c, float t, float d);
        template<class actType> void funOutExpo(void *dst, actType b, actType c, float t, float d);
        template<class actType> void funInOutExpo(void *dst, actType b, actType c, float t, float d);
        template<class actType> void funInCirc(void *dst, actType b, actType c, float t, float d);
        template<class actType> void funOutCirc(void *dst, actType b, actType c, float t, float d);
        template<class actType> void funInOutCirc(void *dst, actType b, actType c, float t, float d);
        template<class actType> void funInElastic(void *dst, actType b, actType c, float p, float a, float t, float d);
        template<class actType> void funOutElastic(void *dst, actType b, actType c, float p, float a, float t, float d);
        template<class actType> void funInOutElastic(void *dst, actType b, actType c, float p, float a, float t, float d);
        template<class actType> void funInBack(void *dst, actType b, actType c, float s, float t, float d);
        template<class actType> void funOutBack(void *dst, actType b, actType c, float s, float t, float d);
        template<class actType> void funInOutBack(void *dst, actType b, actType c, float s, float t, float d);
        template<class actType> void funInBounce(void *dst, actType b, actType c, float t, float d);
        template<class actType> void funOutBounce(void *dst, actType b, actType c, float t, float d);
        template<class actType> void funInOutBounce(void *dst, actType b, actType c, float t, float d);
    };
}

#endif /* __TWEENER__ */
