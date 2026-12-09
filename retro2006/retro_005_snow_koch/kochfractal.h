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
      bool MakePoints(unsigned int, unsigned int, bool);
      void DrawFractal(float);

   private:
      void GenerateBasePoints(unsigned int, unsigned int);
      void GenerateKochPoints(unsigned int *, unsigned int, KARPOINT, KARPOINT);
      KARPOINT GetLenghtV(KARPOINT, KARPOINT);
      float GetLenghtS(KARPOINT);
      KARPOINT GetNormal(KARPOINT, KARPOINT, float *);
      void Normalize(KARPOINT *);
      KARPOINT
         *_PointTab;
      float
         *_FactorSize;
      unsigned int
         _FigurePoints,
         _TabSize,
         _FactorTabSize;
      bool
         _Factor;
};

//------------------------------------------------------------------------------

#endif

//------------------------------------------------------------------------------
