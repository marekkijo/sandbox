#include "oglscene.h"
#include "glenv.h"

using namespace std;

OGLSCENE GLScene;

void GLEnvProc(UINT, UINT, LONG);

int main(int argc, char *argv[])
{
   GLENVINIT glenvinit;
   glenvinit.crBaseColor=GLENV_COL_SYSTEM;
   glenvinit.lpfnProcFun=GLEnvProc;
   glenvinit.uiSceneType=GLENV_ST_NORMAL;
   glenvinit.lpstrHeader="OpenGL Environment - Light&Shadow&MotionBlur";
   glenvinit.bGraphic=true;
   glenvinit.uiTimerMS=33;
   glenvinit.uiSizeX=800;
   glenvinit.uiSizeY=600;
   InitEnvironment(&glenvinit);
}

void GLEnvProc(UINT id, UINT message, LONG param)
{
   switch(message)
   {
      case GLENV_MAIN_CREATE:
         DelAllButtons();
         GLScene.ResetValues();
         AddButton("Draw Sphere", 100);
         AddButton("Draw Cone", 101);
         AddButton("Draw Box", 102);
         AddButton("Draw Cylinder", 103);
         break;
      case GLENV_SCENE_CREATESCENE:
         GLScene.Create((HWND)param);
         break;
      case GLENV_SCENE_SIZE:
         {
            SCSIZE *scsize=(SCSIZE*)param;
            GLScene.Resize(scsize->cX, scsize->cY);
         }
         break;
      case GLENV_SCENE_TIMER:
         GLScene.Timer();
         break;
      case GLENV_SCENE_MOUSEMOVE:
         {
            MMOVEPT *MMove=(MMOVEPT *)param;
            switch(MMove->uiButt)
            {
               case GLENV_MB_LEFT:
                  GLScene.Move1(MMove->fX, MMove->fY);
                  break;
               case GLENV_MB_RIGHT:
                  GLScene.Move2(MMove->fX, MMove->fY);
                  break;
               case GLENV_MB_MIDDLE:
                  GLScene.Move3(MMove->fX, MMove->fY);
                  break;
               default:
                  break;
            }
         }
         break;
      case GLENV_SCENE_MWHEELMOVE:
         switch(LOWORD(param))
         {
            case GLENV_WHEEL_UP:
               GLScene.Wheel(true);
               break;
            case GLENV_WHEEL_DOWN:
               GLScene.Wheel(false);
               break;
            default:
               break;
         }
         break;
      case GLENV_SCENE_PAINT:
         GLScene.Redraw();
         break;
      case GLENV_MAIN_DESTROY:
         GLScene.Destroy((HWND)param);
         break;
      case GLENV_MAIN_VALUECHANGE:
         {
            double *value=(double *)param;
            switch(id)
            {
               case 100:
                  GLScene.SetAPasses((float)*value);
                  break;
               default:
                  break;
            }
         }
         break;
      case GLENV_MAIN_BUTTONPUSHED:
         switch(id)
         {
            case 100:
               DelAllButtons();
               DelAllEdits();
               AddButton("Back", 110);
               AddButton("Rotate X", 120);
               AddButton("Rotate Y", 121);
               AddButton("Rotate Z", 122);
               AddButton("MotionBlur", 130);
               AddButton("Smooth/Flat", 131);
               AddEdit("MotionBlur :", 100);
               SetValued((double)GLScene._AccumPasses, 100);
               GLScene._WhatDraw=1;
               break;
            case 101:
               DelAllButtons();
               DelAllEdits();
               AddButton("Back", 110);
               AddButton("Rotate X", 120);
               AddButton("Rotate Y", 121);
               AddButton("Rotate Z", 122);
               AddButton("MotionBlur", 130);
               AddButton("Smooth/Flat", 131);
               AddEdit("MotionBlur :", 100);
               SetValued((double)GLScene._AccumPasses, 100);
               GLScene._WhatDraw=2;
               break;
            case 102:
               DelAllButtons();
               DelAllEdits();
               AddButton("Back", 110);
               AddButton("Rotate X", 120);
               AddButton("Rotate Y", 121);
               AddButton("Rotate Z", 122);
               AddButton("MotionBlur", 130);
               AddEdit("MotionBlur :", 100);
               SetValued((double)GLScene._AccumPasses, 100);
               GLScene._WhatDraw=3;
               break;
            case 103:
               DelAllButtons();
               DelAllEdits();
               AddButton("Back", 110);
               AddButton("Rotate X", 120);
               AddButton("Rotate Y", 121);
               AddButton("Rotate Z", 122);
               AddButton("MotionBlur", 130);
               AddButton("Smooth/Flat", 131);
               AddEdit("MotionBlur :", 100);
               SetValued((double)GLScene._AccumPasses, 100);
               GLScene._WhatDraw=4;
               break;
            case 110:
               DelAllButtons();
               DelAllEdits();
               GLScene.ResetValues();
               AddButton("Draw Sphere", 100);
               AddButton("Draw Cone", 101);
               AddButton("Draw Box", 102);
               AddButton("Draw Cylinder", 103);
               break;
            case 120:
               GLScene._xRot=GLScene._xRot?false:true;
               break;
            case 121:
               GLScene._yRot=GLScene._yRot?false:true;
               break;
            case 122:
               GLScene._zRot=GLScene._zRot?false:true;
               break;
            case 130:
               GLScene.MotionBlur();
               break;
            case 131:
               GLScene.Smooth();
               break;
            default:
               break;
         }
         break;
      default:
         break;
   }
}
