//------------------------------------------------------------------------------

#ifndef KOCHFRACTAL_H
#define KOCHFRACTAL_H

#define OGL_PI 3.1416f

//------------------------------------------------------------------------------

struct KARPOINT
{
   float fX;
   float fY;
};

class KOCHFRACTAL
{
   public:
      KOCHFRACTAL();
      ~KOCHFRACTAL();
      bool MakePoints(unsigned int, unsigned int);
      void DrawFractal(float);

   private:
      void GenerateBasePoints(unsigned int);
      void GenerateKochPoints(unsigned int *, unsigned int, KARPOINT, KARPOINT);
      KARPOINT GetLenght(KARPOINT, KARPOINT);
      KARPOINT GetNormal(KARPOINT, KARPOINT, float *);
      void Normalize(KARPOINT *);
      float GetRealLenght(KARPOINT);
      KARPOINT *_PointTab;
      unsigned int
         _FigurePoints,
         _Size;
};

//------------------------------------------------------------------------------

#endif

//------------------------------------------------------------------------------
