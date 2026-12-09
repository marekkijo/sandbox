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

struct PLANETINFO
{
   GLfloat _fInclination;
   GLint _iMoonNum;
   GLint _iMoonEnd;
   GLfloat _fPlanetR;
   GLfloat _fOrbitR;
   GLfloat _fSpeed;
   GLfloat _fPos;
   GLubyte _ubR;
   GLubyte _ubG;
   GLubyte _ubB;
};

struct MOONINFO
{
   GLfloat _fInclination;
   GLfloat _fMoonR;
   GLfloat _fOrbitR;
   GLfloat _fSpeed;
   GLfloat _fPos;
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
      bool
         _Start,
         _DrawPlanetOrbits,
         _DrawMoonOrbits,
         _MotionBlur;

   private:
      void SetPlanetInfo();
      void SetMoonInfo();
      void DrawPlanet(unsigned int);
      void DrawMoon(unsigned int);
      void DrawSphereEx(float, float);
      void DrawOrbit(float, float);
      void GetNormal(OGLvector, OGLvector, OGLvector, OGLvector *);
      void Normalize(OGLvector *);
      void NormalizeFormLong(OGLvector, OGLvector *);
      OGLvector GetVector(OGLvector, OGLvector);
      GLfloat GetLenght(OGLvector);
      PLANETINFO
         _PlanetInfo[10];
      MOONINFO
         _MoonInfo[23];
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
         _MainZoom,
         _MainSpeed,
         _AccumPasses;
};

//------------------------------------------------------------------------------

#endif

//------------------------------------------------------------------------------
