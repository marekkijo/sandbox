//------------------------------------------------------------------------------

#ifndef OGLSCENE_H
#define OGLSCENE_H

#include <windows.h>
#include <GL/gl.h>
#include <GL/glu.h>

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
      void MotionBlur();
      void Smooth();
      void SetAPasses(float);
      bool
         _Lines,
         _xRot,
         _yRot,
         _zRot,
         _MotionBlur,
         _Smooth;
      unsigned int
         _WhatDraw;
      float
         _AccumPasses;

   private:
      void DrawSphere(float, float);
      void DrawFan(float, float, float);
      void DrawBox(float);
      void DrawCylinder(float, float, float);
      void GetNormal(OGLvector, OGLvector, OGLvector, OGLvector *);
      void Normalize(OGLvector *);
      void NormalizeFormLong(OGLvector, OGLvector *);
      float Absolute(float);
      float sinEX(float);
      float cosEX(float);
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
         _MainZoom,
         _MainSpeed;
};

//------------------------------------------------------------------------------

#endif

//------------------------------------------------------------------------------
