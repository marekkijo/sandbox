//------------------------------------------------------------------------------

#include <math.h>
#include <time.h>
#include <stdlib.h>
#include <GL/gl.h>
#include "kochfractal.h"

//------------------------------------------------------------------------------
//Public:

KOCHFRACTAL::KOCHFRACTAL()
:_PointTab(0), _FigurePoints(0), _TabSize(0), _FactorSize(0), _FactorTabSize(0), _Factor(false)
{
   srand(time(0));
}

KOCHFRACTAL::~KOCHFRACTAL()
{
   if(_PointTab!=0)
      delete [] _PointTab;
   if(_FactorSize!=0)
      delete [] _FactorSize;
}

bool KOCHFRACTAL::MakePoints(unsigned int a, unsigned int q, bool factor)
{
   _Factor=factor;
   if(a<2)
      a=2;
   if(q<0)
      q=0;
   _FigurePoints=a;
   if(_PointTab!=0)
      delete [] _PointTab;
   _TabSize=(int)(_FigurePoints*pow(4, q));
   _PointTab=new KARPOINT[_TabSize];
   if(_PointTab==0)
      return false;
   GenerateBasePoints(_FigurePoints, q);
   if(q)
   {
      float exsize1=((rand()%31)/10.0f);
      for(int i=0, j=0; i<_FigurePoints; i++)
      {
         j=i+1;
         if(j==_FigurePoints)
            j=0;
         GenerateKochPoints(&a, q, _PointTab[i], _PointTab[j]);
      }
   }
   return true;
}

void KOCHFRACTAL::DrawFractal(float size)
{
   if(_TabSize)
   {
      glBegin(GL_TRIANGLE_FAN);
         glVertex2f(0.0f, 0.0f);
         for(int i=_FigurePoints-1; i>=0; i--)
         {
            glVertex2f(_PointTab[i].fX*size, _PointTab[i].fY*size);
         }
         glVertex2f(_PointTab[_FigurePoints-1].fX*size, _PointTab[_FigurePoints-1].fY*size);
      glEnd();
      glBegin(GL_TRIANGLES);
         for(int i=_FigurePoints; i<_TabSize; i+=3)
         {
            glVertex2f(_PointTab[i].fX*size, _PointTab[i].fY*size);
            glVertex2f(_PointTab[i+2].fX*size, _PointTab[i+2].fY*size);
            glVertex2f(_PointTab[i+1].fX*size, _PointTab[i+1].fY*size);
         }
      glEnd();
   }
}

//------------------------------------------------------------------------------
//Private:

void KOCHFRACTAL::GenerateBasePoints(unsigned int a, unsigned int q)
{
   if(_Factor)
   {
      if(_FactorSize!=0)
         delete [] _FactorSize;
      _FactorTabSize=q;
      _FactorSize=new float[_FactorTabSize];
      if(q)
      {
         for(int i=0; i<_FactorTabSize; i++)
         {
               _FactorSize[i]=((rand()%21)/10.0f);
         }
      }
   }
   int i=0;
   float step=(OGL_PI*2.0f)/(float)a;
   for(float angle=0.0f; angle<step*(float)a; angle+=step)
   {
      _PointTab[i].fX=sin(angle);
      _PointTab[i++].fY=cos(angle);
   }
}

void KOCHFRACTAL::GenerateKochPoints(unsigned int *a, unsigned int q, KARPOINT s, KARPOINT e)
{
   q--;
   float len;
   KARPOINT lenght=GetLenghtV(s, e);
   lenght.fX/=3.0f;
   lenght.fY/=3.0f;
   _PointTab[*a].fX=s.fX+lenght.fX;
   _PointTab[*a].fY=s.fY+lenght.fY;
   _PointTab[*a+2].fX=s.fX+(lenght.fX*2.0f);
   _PointTab[*a+2].fY=s.fY+(lenght.fY*2.0f);
   KARPOINT hlenght=GetLenghtV(_PointTab[*a], _PointTab[*a+2]);
   KARPOINT normal=GetNormal(s, _PointTab[*a], &len);
   hlenght.fX/=2.0f;
   hlenght.fY/=2.0f;
   if(_Factor)
   {
      _PointTab[*a+1].fX=(_PointTab[*a].fX+hlenght.fX)+(len*normal.fX)*_FactorSize[q];
      _PointTab[*a+1].fY=(_PointTab[*a].fY+hlenght.fY)+(len*normal.fY)*_FactorSize[q];
   }
   else
   {
      _PointTab[*a+1].fX=(_PointTab[*a].fX+hlenght.fX)+(len*normal.fX);
      _PointTab[*a+1].fY=(_PointTab[*a].fY+hlenght.fY)+(len*normal.fY);
   }
   int b=*a;
   *a+=3;
   if(q)
   {
      GenerateKochPoints(a, q, s, _PointTab[b]);
      GenerateKochPoints(a, q, _PointTab[b], _PointTab[b+1]);
      GenerateKochPoints(a, q, _PointTab[b+1], _PointTab[b+2]);
      GenerateKochPoints(a, q, _PointTab[b+2], e);
   }
}

KARPOINT KOCHFRACTAL::GetLenghtV(KARPOINT s, KARPOINT e)
{
   KARPOINT V;
   V.fX=(e.fX-s.fX);
   V.fY=(e.fY-s.fY);
   return V;
}

float KOCHFRACTAL::GetLenghtS(KARPOINT V)
{
   return (float)sqrt((V.fX*V.fX)+(V.fY*V.fY));
}

KARPOINT KOCHFRACTAL::GetNormal(KARPOINT a, KARPOINT b, float *len)
{
   KARPOINT V;
   V.fX=-(b.fY-a.fY);
   V.fY=b.fX-a.fX;
   *len=GetLenghtS(V);
   Normalize(&V);
   return V;
}

void KOCHFRACTAL::Normalize(KARPOINT *V)
{
   float length=1.0f/GetLenghtS(*V);
   V->fX*=length;
   V->fY*=length;
}

//------------------------------------------------------------------------------
