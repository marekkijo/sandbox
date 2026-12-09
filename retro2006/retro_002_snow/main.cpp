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
   glenvinit.lpstrHeader="OpenGL Environment - Snow";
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
         AddButton("Snow On/Off", 100);
         AddButton("Rotate", 111);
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
               GLScene._Falling=GLScene._Falling?false:true;
               break;
            case 110:
               GLScene._RotateX=GLScene._RotateX?false:true;
               break;
            case 111:
               GLScene._RotateY=GLScene._RotateY?false:true;
               break;
            case 112:
               GLScene._RotateZ=GLScene._RotateZ?false:true;
               break;
            default:
               break;
         }
         break;
      default:
         break;
   }
}
