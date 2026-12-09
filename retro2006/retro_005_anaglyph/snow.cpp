//------------------------------------------------------------------------------

#include <time.h>
#include <stdlib.h>
#include <GL/gl.h>
#include "snow.h"
#include "list.h"
#include "kochfractal.h"

//------------------------------------------------------------------------------
//Public:

SNOW::SNOW()
{
   _tSize=200.0f;
   _sfSize=1.0f;
   _Up=150.0f;
   _Down=-150.0f;
   srand(time(0));
}

SNOW::~SNOW()
{
}

void SNOW::SetUpAndDown(float up, float down)
{
   _Up=up;
   _Down=down;
}

void SNOW::SetSpaceSize(float space)
{
   _tSize=space;
}

void SNOW::SetSize(float size)
{
   _sfSize=size;
}

void SNOW::DeleteList()
{
   _SnowFlakes.DelList();
}

void SNOW::DrawOneSnowFlake()
{
   for(float a=0.0f; a<360.0f; a+=180.0f)
   {
      glPushMatrix();
      glRotatef(a, 0.0f, 1.0f, 0.0f);
      glNormal3f(0.0f, 0.0f, 1.0f);
      DrawFractal(_sfSize);
      glPopMatrix();
   }
}

void SNOW::DrawSnowFlakes()
{
   COORDS cr;
   if(_SnowFlakes.Rewind())
   {
      do
      {
         _SnowFlakes.GetNode(&cr);
         for(float a=0.0f; a<360.0f; a+=180.0f)
         {
            glPushMatrix();
            glTranslatef(cr.fX, cr.fY, cr.fZ);
            glRotatef(cr.fRotX, 1.0f, 0.0f, 0.0f);
            glRotatef(cr.fRotY, 0.0f, 1.0f, 0.0f);
            glRotatef(cr.fRotZ, 0.0f, 0.0f, 1.0f);
            glRotatef(a, 0.0f, 1.0f, 0.0f);
            glNormal3f(0.0f, 0.0f, 1.0f);
            DrawFractal(_sfSize);
            glPopMatrix();
         }
      }while(_SnowFlakes.Next());
   }
}

void SNOW::MoveSnowFlakes()
{
   COORDS cr;
   if(_SnowFlakes.Rewind())
   {
      do
      {
         _SnowFlakes.GetNode(&cr);
         switch(cr.fMove)
         {
            case 0:
               switch(rand()%8)
               {
                  case 0:
                     cr.fX-=0.125f;
                     cr.fMove=1;
                     break;
                  case 1:
                     cr.fX+=0.125f;
                     cr.fMove=2;
                     break;
                  case 2:
                     cr.fZ-=0.125f;
                     cr.fMove=3;
                     break;
                  case 3:
                     cr.fZ+=0.125f;
                     cr.fMove=4;
                     break;
                  default:
                     break;
               }
               cr.fY-=0.25f;
               break;
            case 1:
               if(rand()%5)
               {
                  cr.fX-=0.25f;
                  cr.fY-=0.125f;
               }
               else
               {
                  cr.fX-=0.125f;
                  cr.fY-=0.25f;
                  cr.fMove=0;
               }
               break;
            case 2:
               if(rand()%5)
               {
                  cr.fX+=0.25f;
                  cr.fY-=0.125f;
               }
               else
               {
                  cr.fX+=0.125f;
                  cr.fY-=0.25f;
                  cr.fMove=0;
               }
               break;
            case 3:
               if(rand()%5)
               {
                  cr.fZ-=0.25f;
                  cr.fY-=0.125f;
               }
               else
               {
                  cr.fZ-=0.125f;
                  cr.fY-=0.25f;
                  cr.fMove=0;
               }
               break;
            case 4:
               if(rand()%5)
               {
                  cr.fZ+=0.25f;
                  cr.fY-=0.125f;
               }
               else
               {
                  cr.fZ+=0.125f;
                  cr.fY-=0.25f;
                  cr.fMove=0;
               }
               break;
            default:
               break;
         }
         switch(rand()%7)
         {
            case 1:
               cr.fRotX+=3.0f;
               break;
            case 2:
               cr.fRotX-=3.0f;
               break;
            case 3:
               cr.fRotY+=3.0f;
               break;
            case 4:
               cr.fRotY-=3.0f;
               break;
            case 5:
               cr.fRotZ+=3.0f;
               break;
            case 6:
               cr.fRotZ-=3.0f;
               break;
            default:
               break;
         }
         _SnowFlakes.SetNode(cr);
      }while(_SnowFlakes.Next());
   }
}

void SNOW::GenerateSnowFlakes()
{
  COORDS sfCoord;
  sfCoord.fY=_Up;
  sfCoord.fRotX=0.0f;
  sfCoord.fRotY=0.0f;
  sfCoord.fRotZ=0.0f;
   sfCoord.fMove=0;
  for(float z=-_tSize; z<=_tSize; z+=(2.0f*_tSize)/40.0f)
  {
      for(float x=-_tSize; x<=_tSize; x+=(2.0f*_tSize)/40.0f)
      {
         if(!(rand()%2000))
         {
            sfCoord.fZ=z;
            sfCoord.fX=x;
            _SnowFlakes.AddNode(sfCoord);
         }
      }
   }
}

//------------------------------------------------------------------------------
