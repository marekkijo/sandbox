//------------------------------------------------------------------------------

#include <windows.h>
#include <time.h>
#include <GL/gl.h>
#include <GL/glu.h>
#include "oglscene.h"
#include "snow.h"

//------------------------------------------------------------------------------

OGLSCENE::OGLSCENE():_hDC(NULL), _hRC(NULL), _Width(1), _Height(1), _nRange(300.0)
{
}

OGLSCENE::~OGLSCENE()
{
}

void OGLSCENE::Create(HWND hwnd)
{
   _hDC=GetDC(hwnd);
   PIXELFORMATDESCRIPTOR pfd={sizeof(PIXELFORMATDESCRIPTOR), 1, PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER, PFD_TYPE_RGBA, 24, 0,0,0,0,0,0,0,0,0,0,0,0,0, 32, 0,0, PFD_MAIN_PLANE, 0,0,0};
   int index=ChoosePixelFormat(_hDC, &pfd);
   SetPixelFormat(_hDC, index, &pfd);
   _hRC=wglCreateContext(_hDC);
   if(!_hRC)
      throw "ERROR: wglCreateContext()";
   if(wglMakeCurrent(_hDC, _hRC)==false)
      throw "ERROR: MakeCurrent()";

   glEnable(GL_CULL_FACE);
   glEnable(GL_DEPTH_TEST);
  glFrontFace(GL_CW);
   glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
  ResetValues();
  _Snow.SetSnowFlakesParams(0, 2, 1.0f);
}

void OGLSCENE::Destroy(HWND hwnd)
{
   if(_hRC==NULL)
      return;
   wglMakeCurrent(_hDC, NULL);
   wglDeleteContext(_hRC);
   ReleaseDC( hwnd, _hDC );
   _hDC = NULL;
   _hRC = NULL;
}

void OGLSCENE::Resize(float w, float h)
{
   _Width=(w==0)?1:w;
   _Height=(h==0)?1:h;
   glViewport(0, 0, (int)_Width, (int)_Height);
   glMatrixMode(GL_PROJECTION);
   glLoadIdentity();
   _aspectRatio=(GLfloat)_Width/(GLfloat)_Height;
   gluPerspective(45.0, _aspectRatio, 0.1, 1000.0);
}

void OGLSCENE::Redraw()
{
   glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
   glMatrixMode(GL_MODELVIEW);
   glPushMatrix();
   glTranslatef(0.0f, 0.0f, -200.0f);
   glRotatef(_xRot, 1.0f, 0.0f, 0.0f);
   glRotatef(_yRot, 0.0f, 1.0f, 0.0f);
   glRotatef(_zRot, 0.0f, 0.0f, 1.0f);
   glColor3f(1.0f, 1.0f, 1.0f);
   _Snow.DrawSnowFlakes();
   glPopMatrix();
   SwapBuffers(_hDC);
}

void OGLSCENE::Timer()
{
   _Snow.MoveSnowFlakes();
   if(_Falling)
      _Snow.GenerateSnowFlakes();
   if(_RotateX)
      _xRot+=0.25f;
   if(_RotateY)
      _yRot+=0.25f;
   if(_RotateZ)
      _zRot+=0.25f;
   Redraw();
}

void OGLSCENE::Move1(float a, float b)
{
   _yRot+=a*0.3f;
   _xRot+=b*0.3f;
}

void OGLSCENE::Move2(float a, float b)
{
   _zRot+=a*0.3f;
   _xRot+=b*0.3f;
}

void OGLSCENE::Move3(float a, float b)
{
}

void OGLSCENE::ResetValues()
{
   _xRot=0.0f;
   _yRot=0.0f;
   _zRot=0.0f;
   _Falling=false;
   _RotateX=false;
   _RotateY=false;
   _RotateZ=false;
}

//------------------------------------------------------------------------------
