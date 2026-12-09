//------------------------------------------------------------------------------

#ifndef OGLSCENE_H
#define OGLSCENE_H

#include <windows.h>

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
      bool _RotateX;
      bool _RotateY;
      bool _RotateZ;
      UINT _WhatDraw;
      float
         a,
         q1,
         q2,
         r,
         h,
         r1,
         r2,
         X2,
         X,
         Y2,
         Y,
         free,
         Ck,
         Ca,
         Cb;

   private:
      void DrawBox();
      void DrawCylinder();
      void DrawSphere();
      void DrawSpecial();
      void DrawFun();
      void DrawChair();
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
};

//------------------------------------------------------------------------------

#endif

//------------------------------------------------------------------------------
