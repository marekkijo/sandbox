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
   PIXELFORMATDESCRIPTOR pfd={sizeof(PIXELFORMATDESCRIPTOR), 1, PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER, PFD_TYPE_RGBA, 24, 0,0,0,0,0,0,0,0,32,8,8,8,8, 32, 0,0, PFD_MAIN_PLANE, 0,0,0};
   int index=ChoosePixelFormat(_hDC, &pfd);
   SetPixelFormat(_hDC, index, &pfd);
   _hRC=wglCreateContext(_hDC);
   if(!_hRC)
      throw "ERROR: wglCreateContext()";
   if(wglMakeCurrent(_hDC, _hRC)==false)
      throw "ERROR: MakeCurrent()";
   SetupOpenGL();
  ResetValues();
   SetPlanetInfo();
   SetMoonInfo();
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
   GLfloat ambientLight[]={0.15f, 0.15f, 0.15f, 1.0f};
   GLfloat diffuseLight[]={1.0f, 1.0f, 1.0f, 1.0f};
   glEnable(GL_LIGHTING);
   glLightfv(GL_LIGHT0, GL_AMBIENT, ambientLight);
   glLightfv(GL_LIGHT0, GL_DIFFUSE, diffuseLight);
   glEnable(GL_LIGHT0);
   glEnable(GL_COLOR_MATERIAL);
   glEnable(GL_CULL_FACE);
   glEnable(GL_DEPTH_TEST);
   glCullFace(GL_BACK);
   glShadeModel(GL_SMOOTH);
   glClearAccum(0.0f, 0.0f, 0.0f, 1.0f);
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
   glRotatef(_xMainRot, 1.0f, 0.0f, 0.0f);
   glRotatef(_yMainRot, 0.0f, 1.0f, 0.0f);
   glRotatef(_zMainRot, 0.0f, 0.0f, 1.0f);
   glTranslatef(_xMainMove, _yMainMove, 0.0f);
   GLfloat lightPos[]={0.0f, 0.0f, 0.0f, 1.0f};
   glLightfv(GL_LIGHT0, GL_POSITION, lightPos);
   for(unsigned int i=0; i<10; i++)
      DrawPlanet(i);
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
   if(_Start)
   {
      for(int i=0; i<10; i++)
      {
         _PlanetInfo[i]._fPos+=_PlanetInfo[i]._fSpeed*_MainSpeed;
         if(_PlanetInfo[i]._fPos>=360.0f)
            _PlanetInfo[i]._fPos-=360.0f;
      }
      for(int i=0; i<23; i++)
      {
         _MoonInfo[i]._fPos+=_MoonInfo[i]._fSpeed*_MainSpeed;
         if(_MoonInfo[i]._fPos>=360.0f)
            _MoonInfo[i]._fPos-=360.0f;
      }
   }
   Redraw();
}

void OGLSCENE::Move1(float a, float b)
{
   _yMainRot+=a*0.3f;
   _xMainRot+=b*0.3f;
}

void OGLSCENE::Move2(float a, float b)
{
   _xMainMove+=a*1.0f;
   _yMainMove-=b*1.0f;
}

void OGLSCENE::Move3(float a, float b)
{
}

void OGLSCENE::Wheel(bool side)
{
   if(side)
      _MainZoom+=200.0f;
   else
      _MainZoom-=200.0f;
}

void OGLSCENE::ResetValues()
{
   _Start=false;
   _DrawPlanetOrbits=false;
   _DrawMoonOrbits=false;
   _MotionBlur=false;
   _xMainRot=15.0f;
   _yMainRot=0.0f;
   _zMainRot=-10.0f;
   _xMainMove=0.0f;
   _yMainMove=0.0f;
   _MainZoom=-10000.0f;
   _MainSpeed=0.1f;
   _AccumPasses=4.0f;
}

void OGLSCENE::MotionBlur()
{
   _MotionBlur=_MotionBlur?false:true;
   glClear(GL_ACCUM_BUFFER_BIT);
}

//------------------------------------------------------------------------------
//Private:

void OGLSCENE::DrawPlanet(unsigned int n)
{
   glPushMatrix();
   glRotatef(_PlanetInfo[n]._fInclination, 0.0f, 0.0f, 1.0f);
   if(_DrawPlanetOrbits)
   {
      glColor3ub(83, 83, 127);
      glDisable(GL_LIGHTING);
      DrawOrbit(_PlanetInfo[n]._fOrbitR, 50.0f);
      glEnable(GL_LIGHTING);
   }
   glRotatef(_PlanetInfo[n]._fPos, 0.0f, 1.0f, 0.0f);
   glTranslatef(_PlanetInfo[n]._fOrbitR, 0.0f, 0.0f);
   glColor3ub(_PlanetInfo[n]._ubR, _PlanetInfo[n]._ubG, _PlanetInfo[n]._ubB);
   if(n==0)
   {
      glDisable(GL_LIGHTING);
      DrawSphereEx(_PlanetInfo[n]._fPlanetR, 15.0f);
      glEnable(GL_LIGHTING);
   }
   else
      DrawSphereEx(_PlanetInfo[n]._fPlanetR, 25.0f);
   for(GLint x=_PlanetInfo[n]._iMoonNum; x<_PlanetInfo[n]._iMoonEnd; x++)
      DrawMoon(x);
   glPopMatrix();
}

void OGLSCENE::DrawMoon(unsigned int n)
{
   glPushMatrix();
   glRotatef(_MoonInfo[n]._fInclination, 1.0f, 0.0f, 0.0f);
   if(_DrawMoonOrbits)
   {
      glColor3ub(83, 127, 83);
      glDisable(GL_LIGHTING);
      DrawOrbit(_MoonInfo[n]._fOrbitR, 50.0f);
      glEnable(GL_LIGHTING);
   }
   glRotatef(_MoonInfo[n]._fPos, 0.0f, 1.0f, 0.0f);
   glTranslatef(_MoonInfo[n]._fOrbitR, 0.0f, 0.0f);
   glColor3ub(127, 127, 127);
   DrawSphereEx(_MoonInfo[n]._fMoonR, 10.0f);
   glPopMatrix();
}

void OGLSCENE::DrawSphereEx(float R, float Q)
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

void OGLSCENE::DrawOrbit(float R, float Q)
{
   glBegin(GL_LINE_STRIP);
      for(float angle=0.0f; angle<=2.0f*OGL_PI; angle+=(2.0f*OGL_PI)/Q)
      {
         glVertex3f(sin(angle)*R, 0.0f, cos(angle)*R);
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
    GLfloat length=1.0f/GetLenght(V);
    N->fX=V.fX*length;
    N->fY=V.fY*length;
    N->fZ=V.fZ*length;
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

//------------------------------------------------------------------------------
