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
   glenvinit.lpstrHeader="OpenGL Environment - STL";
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
         DelAllEdits();
         GLScene.ResetValues();
         AddButton("Rotate X", 120);
         AddButton("Rotate Y", 121);
         AddButton("Rotate Z", 122);
         AddButton("MotionBlur", 130);
         AddButton("Line/Flat", 132);
         AddButton("Box", 300);
         AddButton("Boat", 301);
         AddButton("Creature", 302);
         AddButton("Crazy Guy", 303);
         AddButton("Fish", 304);
         AddButton("Goblet", 305);
         AddButton("Head", 306);
         AddButton("Insect", 307);
         AddButton("Mountains", 308);
         AddButton("Rock", 309);
         AddButton("Rose", 310);
         AddButton("Shark", 311);
         AddButton("Sphere", 312);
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
            case 132:
               GLScene.Line();
               break;
            case 300:
            case 301:
            case 302:
            case 303:
            case 304:
            case 305:
            case 306:
            case 307:
            case 308:
            case 309:
            case 310:
            case 311:
            case 312:
               GLScene.LoadObject(id-300);
               break;
            default:
               break;
         }
         break;
      default:
         break;
   }
}
