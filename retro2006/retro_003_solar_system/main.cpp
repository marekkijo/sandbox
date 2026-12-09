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
   glenvinit.lpstrHeader="OpenGL Environment - Solar System";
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
         AddButton("Start/Stop", 100);
         AddButton("P Orbits", 101);
         AddButton("M Orbits", 102);
         AddButton("MotionBlur", 103);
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
               default:
                  break;
            }
         }
         break;
      case GLENV_MAIN_BUTTONPUSHED:
         switch(id)
         {
            case 100:
               GLScene._Start=GLScene._Start?false:true;
               break;
            case 101:
               GLScene._DrawPlanetOrbits=GLScene._DrawPlanetOrbits?false:true;
               break;
            case 102:
               GLScene._DrawMoonOrbits=GLScene._DrawMoonOrbits?false:true;
               break;
            case 103:
               GLScene.MotionBlur();
               break;
            default:
               break;
         }
         break;
      default:
         break;
   }
}
