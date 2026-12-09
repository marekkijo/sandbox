//------------------------------------------------------------------------------

#ifndef SNOW_H
#define SNOW_H

#include "list.h"
#include "kochfractal.h"

#define OGL_PI 3.1416f

//------------------------------------------------------------------------------

struct COORDS
{
   float fX;
   float fY;
   float fZ;
   unsigned int fMove;
   float fRotX;
   float fRotY;
   float fRotZ;
};

class SNOW : public KOCHFRACTAL
{
   public:
      SNOW();
      ~SNOW();
      void SetUpAndDown(float, float);
      void SetSpaceSize(float);
      void SetSize(float);
      void DeleteList();
      void DrawOneSnowFlake();
      void DrawSnowFlakes();
      void MoveSnowFlakes();
      void GenerateSnowFlakes();

   private:
      LIST<COORDS>
         _SnowFlakes;
      float
         _tSize,
         _sfSize,
         _Up,
         _Down;
};

//------------------------------------------------------------------------------

#endif

//------------------------------------------------------------------------------
