//------------------------------------------------------------------------------

#include <windows.h>
#include <math.h>
#include <GL/gl.h>
#include <GL/glu.h>
#include "oglscene.h"
#include "stlreader.h"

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
   GLfloat specular[]={1.0f, 1.0f, 1.0f, 1.0f};
   GLfloat specref[]={1.0f, 1.0f, 1.0f, 1.0f};
   glEnable(GL_LIGHTING);
   glLightfv(GL_LIGHT0, GL_AMBIENT, ambientLight);
   glLightfv(GL_LIGHT0, GL_DIFFUSE, diffuseLight);
   glLightfv(GL_LIGHT0, GL_SPECULAR, specular);
   glEnable(GL_LIGHT0);
   glEnable(GL_COLOR_MATERIAL);
   glColorMaterial(GL_FRONT, GL_AMBIENT_AND_DIFFUSE);
   glMaterialfv(GL_FRONT, GL_SPECULAR, specref);
   glMateriali(GL_FRONT, GL_SHININESS, 64);

   glClearAccum(0.0f, 0.0f, 0.0f, 1.0f);

   glEnable(GL_CULL_FACE);
   glEnable(GL_DEPTH_TEST);
   glEnable(GL_NORMALIZE);
   glPolygonMode(GL_FRONT, GL_FILL);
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
   gluPerspective(45.0, _aspectRatio, 1.0f, 100000.0f);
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
   glScalef(5.0f, 5.0f, 5.0f);
   glColor3ub(127, 127, 127);
   STLFile.DrawObject();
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
      _MainZoom+=5.25f;
   else
      _MainZoom-=5.25f;
}

void OGLSCENE::ResetValues()
{
   _Lines=true;
   glPolygonMode(GL_FRONT, GL_FILL);
   _xRot=false;
   _yRot=false;
   _zRot=false;
   _MotionBlur=false;
   glShadeModel(GL_FLAT);
   _xMainRot=0.0f;
   _yMainRot=0.0f;
   _zMainRot=0.0f;
   _MainZoom=-500.0f;
   _MainSpeed=1.0f;
   _AccumPasses=4.0f;
}

void OGLSCENE::Line()
{
   _Lines=_Lines?false:true;
   if(_Lines)
      glPolygonMode(GL_FRONT, GL_FILL);
   else
      glPolygonMode(GL_FRONT, GL_LINE);
}

void OGLSCENE::MotionBlur()
{
   _MotionBlur=_MotionBlur?false:true;
   glClear(GL_ACCUM_BUFFER_BIT);
}

void OGLSCENE::SetAPasses(float passes)
{
   _AccumPasses=passes;
}

void OGLSCENE::LoadObject(unsigned int witch)
{
   switch(witch)
   {
      case 0:
         STLFile.ReadSTLFile("models/box.stl");
         _MainZoom=-250.0f;
         break;
      case 1:
         STLFile.ReadSTLFile("models/boat.stl");
         _MainZoom=-75.0f;
         break;
      case 2:
         STLFile.ReadSTLFile("models/creature.stl");
         _MainZoom=-6250.0f;
         break;
      case 3:
         STLFile.ReadSTLFile("models/crazyguy.stl");
         _MainZoom=-2000.0f;
         break;
      case 4:
         STLFile.ReadSTLFile("models/fish.stl");
         _MainZoom=-3.0f;
         break;
      case 5:
         STLFile.ReadSTLFile("models/goblet.stl");
         _MainZoom=-2000.0f;
         break;
      case 6:
         STLFile.ReadSTLFile("models/head.stl");
         _MainZoom=-1250.0f;
         break;
      case 7:
         STLFile.ReadSTLFile("models/insect.stl");
         _MainZoom=-3.0f;
         break;
      case 8:
         STLFile.ReadSTLFile("models/mount.stl");
         _MainZoom=-2000.0f;
         break;
      case 9:
         STLFile.ReadSTLFile("models/rock.stl");
         _MainZoom=-1250.0f;
         break;
      case 10:
         STLFile.ReadSTLFile("models/rose.stl");
         _MainZoom=-4.0f;
         break;
      case 11:
         STLFile.ReadSTLFile("models/shark.stl");
         _MainZoom=-2.5f;
         break;
      case 12:
         STLFile.ReadSTLFile("models/sphere.stl");
         _MainZoom=-2500.0f;
         break;
   }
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
    N->fX=V.fX*lenght;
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
