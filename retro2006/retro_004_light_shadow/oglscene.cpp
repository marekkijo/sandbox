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
   //glEnable(GL_COLOR_MATERIAL);
   //glColorMaterial(GL_FRONT, GL_AMBIENT_AND_DIFFUSE);
   */
   glClearAccum(0.0f, 0.0f, 0.0f, 1.0f);

   glEnable(GL_CULL_FACE);
   glEnable(GL_DEPTH_TEST);
   glEnable(GL_NORMALIZE);
   glShadeModel(GL_FLAT);
   glCullFace(GL_BACK);
   glClearColor(0.0f, 0.0, 0.0f, 1.0f);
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
   glScalef(1.0f, 1.0f, 1.0f);
   glColor3ub(255, 255, 255);
   switch(_WhatDraw)
   {
      case 1:
         glColor3ub(255, 127, 0);
         DrawSphere(40.0f, 50.0f);
         break;
      case 2:
         glColor3ub(127, 255, 0);
         DrawFan(30.0f, 80.0f, 50.0f);
         break;
      case 3:
         glColor3ub(0, 127, 255);
         DrawBox(60.0f);
         break;
      case 4:
         glColor3ub(0, 255, 127);
         DrawCylinder(30.0f, 80.0f, 50.0f);
         break;
      default:
         break;
   }
   if(_MotionBlur)
   {/*
      glAccum(GL_ACCUM, (1.0f/_AccumPasses));
      glAccum(GL_RETURN, 1.0f);
      glAccum(GL_ACCUM, -(1.0f/_AccumPasses));*/
      glAccum(GL_MULT,0.66);
     glAccum(GL_ACCUM,0.34);
     glAccum(GL_RETURN,1.0);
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
   _Lines=false;
   _xRot=false;
   _yRot=false;
   _zRot=false;
   _MotionBlur=false;
   _Smooth=false;
   glShadeModel(GL_FLAT);
   _WhatDraw=0;
   _xMainRot=0.0f;
   _yMainRot=0.0f;
   _zMainRot=0.0f;
   _MainZoom=-150.0f;
   _MainSpeed=1.0f;
   _AccumPasses=4.0f;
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

void OGLSCENE::DrawSphere(float R, float Q)
{
   if(Q<4.0f)
      Q=4.0f;
   float r1, r2;
   float cStep=(2.0f*OGL_PI)/Q, cStep2=OGL_PI/Q;
   float cEnd=(OGL_PI*2.0f);
   OGLvector a, b, c, d, n;
   r1=sin(cStep2)*R;
   a.fX=0.0f;
   a.fY=R;
   a.fZ=0.0f;
   b.fY=c.fY=cos(cStep2)*R;
   glBegin(GL_TRIANGLES);
      for(float angle=0.0f; angle<=cEnd; angle+=cStep)
      {
         b.fX=sin(angle)*r1;
         c.fX=sin(angle+cStep)*r1;
         b.fZ=cos(angle)*r1;
         c.fZ=cos(angle+cStep)*r1;
         NormalizeFormLong(c, &n);
         glNormal3f(n.fX, n.fY, n.fZ);
         glVertex3f(c.fX, c.fY, c.fZ);
         NormalizeFormLong(a, &n);
         glNormal3f(n.fX, n.fY, n.fZ);
         glVertex3f(a.fX, a.fY, a.fZ);
         NormalizeFormLong(b, &n);
         glNormal3f(n.fX, n.fY, n.fZ);
         glVertex3f(b.fX, b.fY, b.fZ);
      }
   glEnd();
   a.fY=-R;
   b.fY=c.fY=cos(OGL_PI-(cStep2))*R;
   glBegin(GL_TRIANGLES);
      for(float angle=0.0f; angle<=cEnd; angle+=cStep)
      {
         c.fX=sin(angle)*r1;
         b.fX=sin(angle+cStep)*r1;
         c.fZ=cos(angle)*r1;
         b.fZ=cos(angle+cStep)*r1;
         NormalizeFormLong(a, &n);
         glNormal3f(n.fX, n.fY, n.fZ);
         glVertex3f(a.fX, a.fY, a.fZ);
         NormalizeFormLong(b, &n);
         glNormal3f(n.fX, n.fY, n.fZ);
         glVertex3f(b.fX, b.fY, b.fZ);
         NormalizeFormLong(c, &n);
         glNormal3f(n.fX, n.fY, n.fZ);
         glVertex3f(c.fX, c.fY, c.fZ);
      }
   glEnd();
   for(float aR1=cStep2, aR2=(cStep2)*2.0f; aR2<=OGL_PI-cStep2; aR1+=cStep2, aR2+=cStep2)
   {
      r1=sin(aR1)*R;
      r2=sin(aR2)*R;
      a.fY=b.fY=cos(aR1)*R;
      c.fY=d.fY=cos(aR2)*R;
      glBegin(GL_TRIANGLES);
         for(float angle=0.0f; angle<=cEnd; angle+=cStep)
         {
            a.fX=sin(angle)*r1;
            b.fX=sin(angle+cStep)*r1;
            c.fX=sin(angle)*r2;
            d.fX=sin(angle+cStep)*r2;
            a.fZ=cos(angle)*r1;
            b.fZ=cos(angle+cStep)*r1;
            c.fZ=cos(angle)*r2;
            d.fZ=cos(angle+cStep)*r2;
            NormalizeFormLong(a, &n);
            glNormal3f(n.fX, n.fY, n.fZ);
            glVertex3f(a.fX, a.fY, a.fZ);
            NormalizeFormLong(c, &n);
            glNormal3f(n.fX, n.fY, n.fZ);
            glVertex3f(c.fX, c.fY, c.fZ);
            NormalizeFormLong(b, &n);
            glNormal3f(n.fX, n.fY, n.fZ);
            glVertex3f(b.fX, b.fY, b.fZ);
            NormalizeFormLong(c, &n);
            glNormal3f(n.fX, n.fY, n.fZ);
            glVertex3f(c.fX, c.fY, c.fZ);
            NormalizeFormLong(d, &n);
            glNormal3f(n.fX, n.fY, n.fZ);
            glVertex3f(d.fX, d.fY, d.fZ);
            NormalizeFormLong(b, &n);
            glNormal3f(n.fX, n.fY, n.fZ);
            glVertex3f(b.fX, b.fY, b.fZ);
         }
      glEnd();
   }
}

void OGLSCENE::DrawFan(float r, float h, float Q)
{
   if(Q<3.0f)
      Q=3.0f;
   h/=2.0f;
   float cStep=(2.0f*OGL_PI)/Q;
   float cEnd=(OGL_PI*2.0f)-cStep;
   OGLvector a, b, c, ZZ, n;
   a.fX=a.fZ=ZZ.fX=ZZ.fZ=0.0f;
   a.fY=h;
   b.fY=c.fY=ZZ.fY=-h;
   glBegin(GL_TRIANGLES);
      for(float angle=0.0f; angle<=cEnd; angle+=cStep)
      {
         b.fX=sin(angle)*r;
         c.fX=sin(angle+cStep)*r;
         b.fZ=cos(angle)*r;
         c.fZ=cos(angle+cStep)*r;
         GetNormal(a, b, c, &n);
         glNormal3f(n.fX, n.fY, n.fZ);
         glVertex3f(a.fX, a.fY, a.fZ);
         NormalizeFormLong(GetVector(ZZ, b), &n);
         glNormal3f(n.fX, n.fY, n.fZ);
         glVertex3f(b.fX, b.fY, b.fZ);
         NormalizeFormLong(GetVector(ZZ, c), &n);
         glNormal3f(n.fX, n.fY, n.fZ);
         glVertex3f(c.fX, c.fY, c.fZ);
      }
   glEnd();
   a.fY=-h;
   c.fX=0.0f;
   b.fX=sin(cStep)*r;
   c.fZ=r;
   b.fZ=cos(cStep)*r;
   GetNormal(a, b, c, &n);
   glBegin(GL_TRIANGLES);
      for(float angle=0.0f; angle<=cEnd; angle+=cStep)
      {
         c.fX=sin(angle)*r;
         b.fX=sin(angle+cStep)*r;
         c.fZ=cos(angle)*r;
         b.fZ=cos(angle+cStep)*r;
         glNormal3f(n.fX, n.fY, n.fZ);
         glVertex3f(a.fX, a.fY, a.fZ);
         glVertex3f(b.fX, b.fY, b.fZ);
         glVertex3f(c.fX, c.fY, c.fZ);
      }
   glEnd();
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

void OGLSCENE::DrawCylinder(float r, float h, float Q)
{
   if(Q<3.0f)
      Q=3.0f;
   h/=2.0f;
   float cStep=(2.0f*OGL_PI)/Q;
   float cEnd=(OGL_PI*2.0f);
   OGLvector a, b, c, ZZUp, ZZDown, n;
   ZZUp.fY=h;
   ZZDown.fY=-h;
   a.fX=a.fZ=c.fX=ZZUp.fX=ZZUp.fZ=ZZDown.fX=ZZDown.fZ=0.0f;
   b.fY=c.fY=a.fY=-h;
   c.fZ=r;
   b.fX=sin(cStep)*r;
   b.fZ=cos(cStep)*r;
   GetNormal(a, b, c, &n);
   glBegin(GL_TRIANGLES);
      for(float angle=0.0f; angle<=cEnd; angle+=cStep)
      {
         c.fX=sin(angle)*r;
         b.fX=sin(angle+cStep)*r;
         c.fZ=cos(angle)*r;
         b.fZ=cos(angle+cStep)*r;
         glNormal3f(n.fX, n.fY, n.fZ);
         glVertex3f(a.fX, a.fY, a.fZ);
         glVertex3f(b.fX, b.fY, b.fZ);
         glVertex3f(c.fX, c.fY, c.fZ);
      }
   glEnd();
   b.fY=c.fY=a.fY=h;
   GetNormal(a, c, b, &n);
   glBegin(GL_TRIANGLES);
      for(float angle=0.0f; angle<=cEnd; angle+=cStep)
      {
         c.fX=sin(angle)*r;
         b.fX=sin(angle+cStep)*r;
         c.fZ=cos(angle)*r;
         b.fZ=cos(angle+cStep)*r;
         glNormal3f(n.fX, n.fY, n.fZ);
         glVertex3f(a.fX, a.fY, a.fZ);
         glVertex3f(c.fX, c.fY, c.fZ);
         glVertex3f(b.fX, b.fY, b.fZ);
      }
   glEnd();
   b.fY=h;
   c.fY=-h;
   glBegin(GL_TRIANGLE_STRIP);
      for(float angle=0.0f; angle<=cEnd+cStep; angle+=cStep)
      {
         c.fX=b.fX=sin(angle)*r;
         c.fZ=b.fZ=cos(angle)*r;
         NormalizeFormLong(GetVector(ZZUp, b), &n);
         glNormal3f(n.fX, n.fY, n.fZ);
         glVertex3f(b.fX, b.fY, b.fZ);
         NormalizeFormLong(GetVector(ZZDown, c), &n);
         glNormal3f(n.fX, n.fY, n.fZ);
         glVertex3f(c.fX, c.fY, c.fZ);
      }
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
