//------------------------------------------------------------------------------

#include <windows.h>
#include <math.h>
#include <GL/gl.h>
#include <GL/glu.h>
#include "oglscene.h"

//------------------------------------------------------------------------------
//Public:

OGLSCENE::OGLSCENE():_hDC(NULL), _hRC(NULL)
{
}

OGLSCENE::~OGLSCENE()
{
}

void OGLSCENE::Create(HWND hwnd)
{
   _hDC=GetDC(hwnd);
   PIXELFORMATDESCRIPTOR pfd={sizeof(PIXELFORMATDESCRIPTOR), 1, PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER, PFD_TYPE_RGBA, 24,0,0,0,0,0,0,0,0,32,8,8,8,8,32,0,0, PFD_MAIN_PLANE, 0,0,0};
   int index=ChoosePixelFormat(_hDC, &pfd);
   SetPixelFormat(_hDC, index, &pfd);
   _hRC=wglCreateContext(_hDC);
   if(!_hRC)
      throw "ERROR: wglCreateContext()";
   if(wglMakeCurrent(_hDC, _hRC)==false)
      throw "ERROR: MakeCurrent()";
   SetupOpenGL();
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

void OGLSCENE::SetupOpenGL()
{
   GLfloat ambientLight[]={0.3f, 0.3f, 0.3f, 1.0f};
   GLfloat diffuseLight[]={0.7f, 0.7f, 0.7f, 1.0f};
   GLfloat specularLight[]={1.0f, 1.0f, 1.0f, 1.0f};
   glEnable(GL_LIGHTING);
   glLightfv(GL_LIGHT0, GL_AMBIENT, ambientLight);
   glLightfv(GL_LIGHT0, GL_DIFFUSE, diffuseLight);
   glLightfv(GL_LIGHT0, GL_SPECULAR, specularLight);
   glEnable(GL_LIGHT0);

   glEnable(GL_COLOR_MATERIAL);
   glColorMaterial(GL_FRONT, GL_AMBIENT_AND_DIFFUSE);
   GLfloat specularMaterial[]={1.0f, 1.0f, 1.0f, 1.0f};
   glMaterialfv(GL_FRONT, GL_SPECULAR, specularMaterial);
   glMateriali(GL_FRONT, GL_SHININESS, 128);
   /*
   GLfloat ambientMaterial[]={0.0215, 0.1745, 0.0215, 0.55};
   GLfloat diffuseMaterial[]={0.07568, 0.61424, 0.07568, 0.55};
   GLfloat specularMaterial[]={0.633, 0.727811, 0.633, 0.55};
   GLfloat shininessMaterial=76.8f;
   glMaterialfv(GL_FRONT, GL_AMBIENT, ambientMaterial);
   glMaterialfv(GL_FRONT, GL_DIFFUSE, diffuseMaterial);
   glMaterialfv(GL_FRONT, GL_SPECULAR, specularMaterial);
   glMaterialf(GL_FRONT, GL_SHININESS, shininessMaterial);
   */
   glClearAccum(0.0f, 0.0f, 0.0f, 1.0f);

   glEnable(GL_CULL_FACE);
   glEnable(GL_DEPTH_TEST);
   glShadeModel(GL_FLAT);
   glCullFace(GL_BACK);
   glClearColor(0.0f, 0.0, 0.0f, 1.0f);
   glPolygonMode(GL_FRONT, GL_LINE);
}

void OGLSCENE::Resize(float w, float h)
{
   if(h==0.0f)
      h=1.0f;
   glViewport(0, 0, (int)w, (int)h);
   glMatrixMode(GL_PROJECTION);
   glLoadIdentity();
   _aspectRatio=w/h;
   gluPerspective(45.0, _aspectRatio, 1.0f, 50000.0f);
   glClear(GL_ACCUM_BUFFER_BIT);
}

void OGLSCENE::Redraw()
{
   glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
   glMatrixMode(GL_MODELVIEW);
   glLoadIdentity();
   glTranslatef(0.0f, 0.0f, _MainZoom);
   GLfloat lightPos[]={100.0f, 100.0f, 100.0f, 0.0f};
   glLightfv(GL_LIGHT0, GL_POSITION, lightPos);
   glRotatef(_xMainRot, 1.0f, 0.0f, 0.0f);
   glRotatef(_yMainRot, 0.0f, 1.0f, 0.0f);
   glRotatef(_zMainRot, 0.0f, 0.0f, 1.0f);
   for(float k=-35.0f; k<=35.0f; k+=10.0f)
   {
      for(float i=-35.0f; i<=35.0f; i+=10.0f)
      {
         for(float j=-35.0f; j<=35.0f; j+=10.0f)
         {
            glPushMatrix();
            glTranslatef(i, j, k);
            if(col)
               glColor3ub(120, 75, 75);
            else
               glColor3ub(215, 190, 190);
            DrawBox(10.0f);
            glPopMatrix();
            col=col?false:true;
         }
         col=col?false:true;
      }
      col=col?false:true;
   }
   if(_MotionBlur)
   {
      glAccum(GL_ACCUM, (1.0f/_AccumPasses));
      glAccum(GL_RETURN, 1.0f);
      glAccum(GL_ACCUM, -(1.0f/_AccumPasses));
   }
   SwapBuffers(_hDC);
}

void OGLSCENE::Timer()
{
   if(_xRot)
      _xMainRot+=1.0f;
   if(_yRot)
      _yMainRot+=1.0f;
   if(_zRot)
      _zMainRot+=1.0f;
   Redraw();
}

void OGLSCENE::Move1(float a, float b)
{
   _yMainRot+=a*0.3f;
   _xMainRot+=b*0.3f;
}

void OGLSCENE::Move2(float a, float b)
{
   _zMainRot+=a*0.3f;
   _xMainRot+=b*0.3f;
}

void OGLSCENE::Move3(float a, float b)
{
}

void OGLSCENE::Wheel(bool side)
{
   if(side)
      _MainZoom+=10.0f;
   else
      _MainZoom-=10.0f;
}

void OGLSCENE::ResetValues()
{
   col=true;
   _Lines=false;
   _xRot=true;
   _yRot=true;
   _zRot=true;
   _MotionBlur=true;
   _Smooth=false;
   glShadeModel(GL_FLAT);
   _WhatDraw=0;
   _xMainRot=0.0f;
   _yMainRot=0.0f;
   _zMainRot=0.0f;
   _MainZoom=-150.0f;
   _MainSpeed=1.0f;
   _AccumPasses=100.0f;
}

void OGLSCENE::MotionBlur()
{
   _MotionBlur=_MotionBlur?false:true;
   glClear(GL_ACCUM_BUFFER_BIT);
}

void OGLSCENE::Smooth()
{
   _Smooth=_Smooth?false:true;
   if(_Smooth)
      glShadeModel(GL_SMOOTH);
   else
      glShadeModel(GL_FLAT);
}

void OGLSCENE::SetAPasses(float passes)
{
   _AccumPasses=passes;
}

void OGLSCENE::DrawBox(float A)
{
   A/=2.0f;
   OGLvector a1, b1, c1, d1, a2, b2, c2, d2, n;
   a1.fX=a1.fY=a1.fZ=b1.fY=b1.fZ=c1.fX=c1.fZ=d1.fZ=a2.fX=a2.fY=b2.fY=c2.fX=A;
   b1.fX=c1.fY=d1.fX=d1.fY=a2.fZ=b2.fX=b2.fZ=c2.fY=c2.fZ=d2.fX=d2.fY=d2.fZ=-A;
   glBegin(GL_TRIANGLE_FAN); //Front
      GetNormal(a1, b1, d1, &n);
      glNormal3f(n.fX, n.fY, n.fZ);
      glVertex3f(a1.fX, a1.fY, a1.fZ);
      glVertex3f(b1.fX, b1.fY, b1.fZ);
      glVertex3f(d1.fX, d1.fY, d1.fZ);
      glVertex3f(c1.fX, c1.fY, c1.fZ);
   glEnd();
   glBegin(GL_TRIANGLE_FAN); //Rear
      GetNormal(d2, b2, a2, &n);
      glNormal3f(n.fX, n.fY, n.fZ);
      glVertex3f(d2.fX, d2.fY, d2.fZ);
      glVertex3f(b2.fX, b2.fY, b2.fZ);
      glVertex3f(a2.fX, a2.fY, a2.fZ);
      glVertex3f(c2.fX, c2.fY, c2.fZ);
   glEnd();
   glBegin(GL_TRIANGLE_FAN); //Left
      GetNormal(d2, d1, b1, &n);
      glNormal3f(n.fX, n.fY, n.fZ);
      glVertex3f(d2.fX, d2.fY, d2.fZ);
      glVertex3f(d1.fX, d1.fY, d1.fZ);
      glVertex3f(b1.fX, b1.fY, b1.fZ);
      glVertex3f(b2.fX, b2.fY, b2.fZ);
   glEnd();
   glBegin(GL_TRIANGLE_FAN); //Right
      GetNormal(a1, c1, c2, &n);
      glNormal3f(n.fX, n.fY, n.fZ);
      glVertex3f(a1.fX, a1.fY, a1.fZ);
      glVertex3f(c1.fX, c1.fY, c1.fZ);
      glVertex3f(c2.fX, c2.fY, c2.fZ);
      glVertex3f(a2.fX, a2.fY, a2.fZ);
   glEnd();
   glBegin(GL_TRIANGLE_FAN); //Top
      GetNormal(a1, a2, b2, &n);
      glNormal3f(n.fX, n.fY, n.fZ);
      glVertex3f(a1.fX, a1.fY, a1.fZ);
      glVertex3f(a2.fX, a2.fY, a2.fZ);
      glVertex3f(b2.fX, b2.fY, b2.fZ);
      glVertex3f(b1.fX, b1.fY, b1.fZ);
   glEnd();
   glBegin(GL_TRIANGLE_FAN); //Bottom
      GetNormal(d2, c2, c1, &n);
      glNormal3f(n.fX, n.fY, n.fZ);
      glVertex3f(d2.fX, d2.fY, d2.fZ);
      glVertex3f(c2.fX, c2.fY, c2.fZ);
      glVertex3f(c1.fX, c1.fY, c1.fZ);
      glVertex3f(d1.fX, d1.fY, d1.fZ);
   glEnd();
}

void OGLSCENE::GetNormal(OGLvector A, OGLvector B, OGLvector C, OGLvector *N)
{
   OGLvector V1, V2;
   V1.fX=B.fX-A.fX;
   V1.fY=B.fY-A.fY;
   V1.fZ=B.fZ-A.fZ;
   V2.fX=C.fX-A.fX;
   V2.fY=C.fY-A.fY;
   V2.fZ=C.fZ-A.fZ;
   N->fX=(V1.fY*V2.fZ)-(V1.fZ*V2.fY);
   N->fY=(V1.fZ*V2.fX)-(V1.fX*V2.fZ);
   N->fZ=(V1.fX*V2.fY)-(V1.fY*V2.fX);
   Normalize(N);
}

void OGLSCENE::Normalize(OGLvector *N)
{
    GLfloat length=1.0f/GetLenght(*N);
    N->fX*=length;
    N->fY*=length;
    N->fZ*=length;
}

void OGLSCENE::NormalizeFormLong(OGLvector V, OGLvector *N)
{
    GLfloat lenght=1.0f/GetLenght(V);
    float pilenght=(OGL_PI*0.5f)*lenght;
    //N->fX=sinEX(V.fX*lenght);
    N->fX=V.fX*lenght;
    //N->fY=sinEX(V.fY*lenght);
    N->fY=V.fY*lenght;
    N->fZ=V.fZ*lenght;
}

OGLvector OGLSCENE::GetVector(OGLvector S, OGLvector E)
{
   OGLvector V;
   V.fX=E.fX-S.fX;
   V.fY=E.fY-S.fY;
   V.fZ=E.fZ-S.fZ;
   return V;
}

GLfloat OGLSCENE::GetLenght(OGLvector N)
{
   return (GLfloat)sqrt((N.fX*N.fX)+(N.fY*N.fY)+(N.fZ*N.fZ));
}

float OGLSCENE::Absolute(float val)
{
   if(val>=0)
      return val;
   else
      return (-1.0f*val);
}

float OGLSCENE::sinEX(float val)
{
   val*=(OGL_PI*2.0f);
   return Absolute(sin(val));
}

float OGLSCENE::cosEX(float val)
{
   val*=(OGL_PI*2.0f);
   return Absolute(cos(val));
}

//------------------------------------------------------------------------------
