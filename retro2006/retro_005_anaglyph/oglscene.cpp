//------------------------------------------------------------------------------

#include <windows.h>
#include <math.h>
#include <GL/gl.h>
#include <GL/glu.h>
#include "oglscene.h"
#include "snow.h"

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

   glClearAccum(0.0f, 0.0f, 0.0f, 1.0f);

   glEnable(GL_CULL_FACE);
   glEnable(GL_DEPTH_TEST);
   glShadeModel(GL_FLAT);
   glCullFace(GL_BACK);
   glPolygonMode(GL_FRONT, GL_FILL);
   glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

   GLfloat FogColor[]={0.0f, 0.0f, 0.0f, 1.0f};
   glFogfv(GL_FOG_COLOR, FogColor);
   glFogf(GL_FOG_START, 150.0f);
   glFogf(GL_FOG_END, 400.0f);
   glFogi(GL_FOG_MODE, GL_LINEAR);
}

void OGLSCENE::Resize(float w, float h)
{
   if(h==0.0f)
      h=1.0f;
   glViewport(0, 0, (int)w, (int)h);
   glMatrixMode(GL_PROJECTION);
   glLoadIdentity();
   _aspectRatio=w/h;
   gluPerspective(45.0, _aspectRatio, 1.0f, 5000.0f);
   glClear(GL_ACCUM_BUFFER_BIT);
}

void OGLSCENE::Redraw()
{
   glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
   glColor3ub(255, 255, 255);
   glMatrixMode(GL_MODELVIEW);
   glLoadIdentity();
   GLfloat lightPos[]={1.0f, 1.0f, 1.0f, 0.0f};
   glLightfv(GL_LIGHT0, GL_POSITION, lightPos);
   if(_Color3D)
   {
      glPushMatrix();
      glColorMask(GL_FALSE, GL_TRUE, GL_FALSE, GL_TRUE);
      glTranslatef(2.0f, 0.0f, 0.0f);
      glRotatef(0.3f, 0.0f, 1.0f, 0.0f);
      glTranslatef(_xMainMove, _yMainMove, _Move);
      glRotatef(_xMainRot, 1.0f, 0.0f, 0.0f);
      glRotatef(_yMainRot, 0.0f, 1.0f, 0.0f);
      glRotatef(_zMainRot, 0.0f, 0.0f, 1.0f);
      switch(_WhatDraw)
      {
         case 1:
            _Snow.DrawSnowFlakes();
            break;
         case 2:
            _Snow.DrawOneSnowFlake();
            break;
         default:
            break;
      }
      glPopMatrix();
      glClear(GL_DEPTH_BUFFER_BIT);
      glPushMatrix();
      glColorMask(GL_TRUE, GL_FALSE, GL_FALSE, GL_TRUE);
      glTranslatef(-2.0f, 0.0f, 0.0f);
      glRotatef(-0.3f, 0.0f, 1.0f, 0.0f);
      glTranslatef(_xMainMove, _yMainMove, _Move);
      glRotatef(_xMainRot, 1.0f, 0.0f, 0.0f);
      glRotatef(_yMainRot, 0.0f, 1.0f, 0.0f);
      glRotatef(_zMainRot, 0.0f, 0.0f, 1.0f);
      switch(_WhatDraw)
      {
         case 1:
            _Snow.DrawSnowFlakes();
            break;
         case 2:
            _Snow.DrawOneSnowFlake();
            break;
         default:
            break;
      }
      glPopMatrix();
      glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
   }
   else
   {
      glPushMatrix();
      glTranslatef(_xMainMove, _yMainMove, _Move);
      glRotatef(_xMainRot, 1.0f, 0.0f, 0.0f);
      glRotatef(_yMainRot, 0.0f, 1.0f, 0.0f);
      glRotatef(_zMainRot, 0.0f, 0.0f, 1.0f);
      switch(_WhatDraw)
      {
         case 1:
            _Snow.DrawSnowFlakes();
            break;
         case 2:
            _Snow.DrawOneSnowFlake();
            break;
         default:
            break;
      }
      glPopMatrix();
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
   _Snow.MoveSnowFlakes();
   if(_Falling)
      _Snow.GenerateSnowFlakes();
   if(_xRot)
      _xMainRot+=0.25f;
   if(_yRot)
      _yMainRot+=0.25f;
   if(_zRot)
      _zMainRot+=0.25f;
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
   _xMainMove+=a*0.1f;
   _yMainMove-=b*0.1f;
}

void OGLSCENE::Wheel(bool side)
{
   if(side)
      _Move+=1.0f;
   else
      _Move-=1.0f;
}

void OGLSCENE::ResetValues()
{
   _xRot=false;
   _yRot=false;
   _zRot=false;
   _Color3D=false;
   _Falling=false;
   _Randomize=false;
   _MotionBlur=false;
   _Fog=false;
   glDisable(GL_FOG);
   _Lighting=false;
   glDisable(GL_LIGHTING);
   _WhatDraw=0;
   _xMainRot=0.0f;
   _yMainRot=0.0f;
   _zMainRot=0.0f;
   _xMainMove=0.0f;
   _yMainMove=0.0f;
   _Fig=3;
   _Qual=2;
   _Size=1.0f;
   _Move=-150.0f;
   _AccumPasses=10.0f;
   _Snow.DeleteList();
}

void OGLSCENE::Random()
{
   _Randomize=true;
  _Snow.MakePoints(_Fig, _Qual, _Randomize);
}

void OGLSCENE::Classic()
{
   _Randomize=false;
  _Snow.MakePoints(_Fig, _Qual, _Randomize);
}

void OGLSCENE::MotionBlur()
{
   _MotionBlur=_MotionBlur?false:true;
   glClear(GL_ACCUM_BUFFER_BIT);
}

void OGLSCENE::Fog()
{
   _Fog=_Fog?false:true;
   if(_Fog)
      glEnable(GL_FOG);
   else
      glDisable(GL_FOG);
}

void OGLSCENE::Lighting()
{
   _Lighting=_Lighting?false:true;
   if(_Lighting)
      glEnable(GL_LIGHTING);
   else
      glDisable(GL_LIGHTING);
}

void OGLSCENE::SelectSnow()
{
   _Falling=true;
  _Move=-250.0f;
  _WhatDraw=1;
   Fog();
   Lighting();
   glPolygonMode(GL_FRONT, GL_FILL);
  _Snow.MakePoints(_Fig, _Qual, _Randomize);
  _Snow.SetSize(_Size);
}

void OGLSCENE::SelectFractal()
{
   _Fig=3;
   _Qual=0;
   _Size=50.0f;
  _WhatDraw=2;
   Lighting();
   glPolygonMode(GL_FRONT, GL_FILL);
  _Snow.MakePoints(_Fig, _Qual, _Randomize);
  _Snow.SetSize(_Size);
}

void  OGLSCENE::SetFigure(int a)
{
   if(a<0)
      a=0;
   unsigned int old=_Fig;
   _Fig=a;
   if(!_Snow.MakePoints(_Fig, _Qual, _Randomize))
      _Snow.MakePoints(old, _Qual, _Randomize);
}

void  OGLSCENE::SetSteps(int a)
{
   if(a<0)
      a=0;
   unsigned int old=_Qual;
   _Qual=a;
   if(!_Snow.MakePoints(_Fig, _Qual, _Randomize))
      _Snow.MakePoints(_Fig, old, _Randomize);
}

//------------------------------------------------------------------------------
//Private:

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
