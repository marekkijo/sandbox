//------------------------------------------------------------------------------

#include <windows.h>
#include <math.h>
#include <GL/gl.h>
#include <GL/glu.h>
#include "oglscene.h"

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

   glEnable(GL_DEPTH_TEST);
   glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
  glFrontFace(GL_CW);
  ResetValues();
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
   glLoadIdentity();/*
   if(w<=h)
   {
      _aspectRatio=(GLfloat)_Height/(GLfloat)_Width;
      glOrtho(-_nRange, -_nRange, -_nRange*_aspectRatio, _nRange*_aspectRatio, _nRange, -_nRange);
   }
   else
   {
      _aspectRatio=(GLfloat)_Width/(GLfloat)_Height;
      glOrtho(-_nRange*_aspectRatio, _nRange*_aspectRatio, -_nRange, _nRange, _nRange, -_nRange);
   }*/
   _aspectRatio=(GLfloat)_Width/(GLfloat)_Height;
   gluPerspective(45.0, _aspectRatio, 0.1, 1000.0);
   glMatrixMode(GL_MODELVIEW);
   glLoadIdentity();
}

void OGLSCENE::Redraw()
{
   glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
   glMatrixMode(GL_MODELVIEW);
   glPushMatrix();
   glTranslatef(0.0f, 0.0f, -250.0f);
   glRotatef(_xRot, 1.0f, 0.0f, 0.0f);
   glRotatef(_yRot, 0.0f, 1.0f, 0.0f);
   glRotatef(_zRot, 0.0f, 0.0f, 1.0f);
   glColor3f(1.0f, 1.0f, 1.0f);
   switch(_WhatDraw)
   {
      case 1:
         DrawBox();
         break;
      case 2:
         DrawSphere();
         break;
      case 3:
         DrawCylinder();
         break;
      case 4:
         DrawSpecial();
         break;
      case 5:
         DrawFun();
         break;
      case 6:
         DrawChair();
         break;
      default:
         break;
   }
   glPopMatrix();
   glFlush();
   SwapBuffers(_hDC);
}

void OGLSCENE::Timer()
{
   if(_RotateX)
      _xRot+=1.0f;
   if(_RotateY)
      _yRot+=1.0f;
   if(_RotateZ)
      _zRot+=1.0f;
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
   _RotateX=false;
   _RotateY=false;
   _RotateZ=false;
   a=100.0f;
   q1=25.0f;
   q2=25.0f;
   r=50.0f;
   h=100.0f;
   r1=50.0f;
   r2=50.0f;
   X2=0.5f;
   X=0.0f;
   Y2=0.5f;
   Y=0.0f;
   free=-50.0f;
   Ck=5.0f;
   Ca=0.95f;
   Cb=0.8f;
   _WhatDraw=0;
}

void OGLSCENE::DrawBox()
{
   float begin=-(a/2.0f), end=(a/2.0f);
   glBegin(GL_POINTS);
   for(float y=begin; y<=end; y+=a/q1)
   {
      for(float z=begin; z<=end; z+=a/q2)
      {
            glVertex3f(begin, y, z);
            glVertex3f(end, y, z);
      }
   }
   for(float x=begin; x<=end; x+=a/q1)
   {
      for(float z=begin; z<=end; z+=a/q2)
      {
            glVertex3f(x, begin, z);
            glVertex3f(x, end, z);
      }
   }
   for(float x=begin; x<=end; x+=a/q1)
   {
      for(float y=begin; y<=end; y+=a/q1)
      {
         glVertex3f(x, y, begin);
         glVertex3f(x, y, end);
      }
   }
   glEnd();
}

void OGLSCENE::DrawCylinder()
{
   float begin=-(h/2.0f), end=(h/2.0f);
   glBegin(GL_POINTS);
   for(float z=begin; z<=end; z+=h/q1)
   {
      for(float angle=0.0f; angle<=2*OGL_PI; angle+=(2.0f*OGL_PI)/q2)
      {
         float x=sin(angle)*r;
         float y=cos(angle)*r;
         glVertex3f(x, y, z);
      }
   }
   for(float rT=0.0; rT<=r; rT+=r/q1)
   {
      for(float angle=0.0f; angle<=2*OGL_PI; angle+=(2.0f*OGL_PI)/q2)
      {
         float x=sin(angle)*rT;
         float y=cos(angle)*rT;
         glVertex3f(x, y, begin);
         glVertex3f(x, y, end);
      }
   }
   glEnd();
}

void OGLSCENE::DrawSphere()
{
   for(float angleR=0.0f; angleR<=OGL_PI; angleR+=OGL_PI/q1)
   {
      float r=sin(angleR)*r1;
      float z=cos(angleR)*r2;
   glBegin(GL_LINE_STRIP);
      for(float angle=0.0f; angle<=2.0f*OGL_PI; angle+=(2.0f*OGL_PI)/q2)
      {
         float x=sin(angle)*r;
         float y=cos(angle)*r;
         glVertex3f(x, y, z);
      }
   glEnd();
   }
}

void OGLSCENE::DrawSpecial()
{
   float begin=-r, end=r;
   glBegin(GL_POINTS);
   for(float angleR=0.0f; angleR<=4.0f*OGL_PI; angleR+=OGL_PI/q1)
   {
      float r=((cos(angleR)+3.0f)/4.0f)*r1;
      float z=angleR*(((end-begin)/4.0f)/OGL_PI)+begin;
      for(float angle=0.0f; angle<=2*OGL_PI; angle+=(2.0f*OGL_PI)/q2)
      {
         float x=sin(angle)*r;
         float y=cos(angle)*r;
         glVertex3f(x, y, z);
      }
   }
   for(float rT=0.0; rT<=r1; rT+=r1/q1)
   {
      for(float angle=0.0f; angle<=2*OGL_PI; angle+=(2.0f*OGL_PI)/q2)
      {
         float x=sin(angle)*rT;
         float y=cos(angle)*rT;
         glVertex3f(x, y, begin);
         glVertex3f(x, y, end);
      }
   }
   glEnd();
}

void OGLSCENE::DrawFun()
{
   float begin=-(_nRange), end=(_nRange);
   glBegin(GL_POINTS);
   for(float x=begin; x<=end; x+=_nRange/q1)
   {
      for(float y=begin; y<=end; y+=_nRange/q1)
      {
         float z=X2*(x*x)+X*x+Y2*(y*y)+Y*y;
         z=(z/25.0f)+free;
         glVertex3f(x, y, z);
      }
   }
   glEnd();
}

void OGLSCENE::DrawChair()
{
   float begin=-(_nRange), end=(_nRange);
   glBegin(GL_POINTS);
   for(float x=begin; x<=end; x+=_nRange/q1)
   {
      for(float y=begin; y<=end; y+=_nRange/q1)
      {
         float z=X2*(x*x)+X*x+Y2*(y*y)+Y*y;
         z=(z/25.0f)+free;
         glVertex3f(x, y, z);
      }
   }
   glEnd();
}

//------------------------------------------------------------------------------
