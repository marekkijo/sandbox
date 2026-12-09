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
   glenvinit.lpstrHeader="OpenGL Environment - Snow & Koch Fractal - 3D-Red&Green";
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
         GLScene.ResetValues();
         AddButton("Snow", 100);
         AddButton("Fractal", 101);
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
                  GLScene.SetFigure((int)*value);
                  break;
               case 101:
                  GLScene.SetSteps((int)*value);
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
               AddButton("Back", 102);
               AddButton("Snow On/Off", 110);
               AddButton("Rotate", 111);
               AddButton("MotionBlur", 112);
               AddButton("Fog", 113);
               AddButton("Light", 114);
               AddButton("Classic", 117);
               AddButton("Random", 115);
               AddButton("3D", 118);
               AddButton("Reset", 116);
               GLScene.SelectSnow();
               break;
            case 101:
               DelAllButtons();
               DelAllEdits();
               AddButton("Back", 102);
               AddButton("MotionBlur", 120);
               AddButton("Classic", 117);
               AddButton("Random", 115);
               AddButton("3D", 118);
               AddEdit("Figure :", 100);
               AddEdit("Steps :", 101);
               GLScene.SelectFractal();
               SetValued((double)GLScene._Fig, 100);
               SetValued((double)GLScene._Qual, 101);
               break;
            case 102:
               DelAllButtons();
               DelAllEdits();
               GLScene.ResetValues();
               AddButton("Snow", 100);
               AddButton("Fractal", 101);
               break;
            case 110:
               GLScene._Falling=GLScene._Falling?false:true;
               break;
            case 111:
               GLScene._yRot=GLScene._yRot?false:true;
               break;
            case 112:
               GLScene.MotionBlur();
               break;
            case 113:
               GLScene.Fog();
               break;
            case 114:
               GLScene.Lighting();
               break;
            case 115:
               GLScene.Random();
               break;
            case 116:
               GLScene.ResetValues();
               GLScene.SelectSnow();
               break;
            case 117:
               GLScene.Classic();
               break;
            case 118:
               GLScene._Color3D=GLScene._Color3D?false:true;
               break;
            case 120:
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
