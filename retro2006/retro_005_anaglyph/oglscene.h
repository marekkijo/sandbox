//------------------------------------------------------------------------------

#ifndef OGLSCENE_H
#define OGLSCENE_H

#include <windows.h>
#include <GL/gl.h>
#include <GL/glu.h>
#include "snow.h"

#define OGL_PI 3.1416f

//------------------------------------------------------------------------------

struct OGLvector
{
   GLfloat fX;
   GLfloat fY;
   GLfloat fZ;
};

class OGLSCENE
{
   public:
      OGLSCENE();
      ~OGLSCENE();
      void Create(HWND);
      void Destroy(HWND);
      void SetupOpenGL();
      void Resize(float, float);
      void Redraw();
      void Timer();
      void Move1(float, float);
      void Move2(float, float);
      void Move3(float, float);
      void Wheel(bool);
      void ResetValues();
      void Random();
      void Classic();
      void MotionBlur();
      void Fog();
      void Lighting();
      void SelectSnow();
      void SelectFractal();
      void SetFigure(int);
      void SetSteps(int);
      bool
         _xRot,
         _yRot,
         _zRot,
         _Color3D,
         _Falling,
         _Randomize,
         _MotionBlur,
         _Fog,
         _Lighting;
      unsigned int
         _Fig,
         _Qual,
         _WhatDraw;

   private:
      void GetNormal(OGLvector, OGLvector, OGLvector, OGLvector *);
      void Normalize(OGLvector *);
      void NormalizeFormLong(OGLvector, OGLvector *);
      OGLvector GetVector(OGLvector, OGLvector);
      GLfloat GetLenght(OGLvector);
      HDC
         _hDC;
      HGLRC
         _hRC;
      float
         _aspectRatio,
         _xMainRot,
         _yMainRot,
         _zMainRot,
         _xMainMove,
         _yMainMove,
         _AccumPasses,
         _Size,
         _Move;
      SNOW
         _Snow;
};

//------------------------------------------------------------------------------

#endif

//------------------------------------------------------------------------------
