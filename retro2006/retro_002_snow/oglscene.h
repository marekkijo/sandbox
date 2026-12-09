//------------------------------------------------------------------------------

#ifndef OGLSCENE_H
#define OGLSCENE_H

#include <windows.h>
#include "list.h"
#include "snow.h"

#define OGL_PI 3.1416f

//------------------------------------------------------------------------------

class OGLSCENE
{
   public:
      OGLSCENE();
      ~OGLSCENE();
      void Create(HWND);
      void Destroy(HWND);
      void Resize(float, float);
      void Redraw();
      void Timer();
      void Move1(float, float);
      void Move2(float, float);
      void Move3(float, float);
      void ResetValues();
      bool
         _RotateX,
         _RotateY,
         _RotateZ,
         _Falling;

   private:
      HDC
         _hDC;
      HGLRC
         _hRC;
      float
         _Width,
         _Height,
         _nRange,
         _aspectRatio,
         _xRot,
         _yRot,
         _zRot;
      SNOW
         _Snow;
};

//------------------------------------------------------------------------------

#endif

//------------------------------------------------------------------------------
