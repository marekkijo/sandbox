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
   glenvinit.lpstrHeader="OpenGL Environment";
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
         AddButton("Box", 101);
         AddButton("Sphere", 102);
         AddButton("Cylinder", 103);
         AddButton("Special", 104);
         AddButton("Function", 105);
         //AddButton("Chair", 106);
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
               case 210:
                  GLScene.a=*value;
                  break;
               case 211:
                  GLScene.r1=*value;
                  break;
               case 212:
                  GLScene.r2=*value;
                  break;
               case 213:
                  GLScene.r=*value;
                  break;
               case 214:
                  GLScene.h=*value;
                  break;
               case 215:
                  GLScene.q1=*value;
                  break;
               case 216:
                  GLScene.q2=*value;
                  break;
               case 220:
                  GLScene.X2=*value;
                  break;
               case 221:
                  GLScene.X=*value;
                  break;
               case 222:
                  GLScene.Y2=*value;
                  break;
               case 223:
                  GLScene.Y=*value;
                  break;
               case 224:
                  GLScene.free=*value;
                  break;
               case 230:
                  GLScene.Ck=*value;
                  break;
               case 321:
                  GLScene.Ca=*value;
                  break;
               case 322:
                  GLScene.Cb=*value;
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
               DelAllEdits();
               DelAllButtons();
               AddButton("Box", 101);
               AddButton("Sphere", 102);
               AddButton("Cylinder", 103);
               AddButton("Special", 104);
               AddButton("Function", 105);
               //AddButton("Chair", 106);
               GLScene.ResetValues();
               break;
            case 101:
               DelAllButtons();
               AddButton("Back", 100);
               AddButton("Rotate X", 110);
               AddButton("Rotate Y", 111);
               AddButton("Rotate Z", 112);
               AddEdit("Size :", 210);
               AddEdit("Quality1 :", 215);
               AddEdit("Quality2 :", 216);
               SetValued(GLScene.a, 210);
               SetValued(GLScene.q1, 215);
               SetValued(GLScene.q2, 216);
               GLScene._WhatDraw=1;
               break;
            case 102:
               DelAllButtons();
               AddButton("Back", 100);
               AddButton("Rotate X", 110);
               AddButton("Rotate Y", 111);
               AddButton("Rotate Z", 112);
               AddEdit("R1 :", 211);
               AddEdit("R2 :", 212);
               AddEdit("Quality1 :", 215);
               AddEdit("Quality2 :", 216);
               SetValued(GLScene.r1, 211);
               SetValued(GLScene.r2, 212);
               SetValued(GLScene.q1, 215);
               SetValued(GLScene.q2, 216);
               GLScene._WhatDraw=2;
               break;
            case 103:
               DelAllButtons();
               AddButton("Back", 100);
               AddButton("Rotate X", 110);
               AddButton("Rotate Y", 111);
               AddButton("Rotate Z", 112);
               AddEdit("R :", 213);
               AddEdit("h :", 214);
               AddEdit("Quality1 :", 215);
               AddEdit("Quality2 :", 216);
               SetValued(GLScene.r, 213);
               SetValued(GLScene.h, 214);
               SetValued(GLScene.q1, 215);
               SetValued(GLScene.q2, 216);
               GLScene._WhatDraw=3;
               break;
            case 104:
               DelAllButtons();
               AddButton("Back", 100);
               AddButton("Rotate X", 110);
               AddButton("Rotate Y", 111);
               AddButton("Rotate Z", 112);
               AddEdit("R :", 211);
               AddEdit("h :", 213);
               AddEdit("Quality1 :", 215);
               AddEdit("Quality2 :", 216);
               SetValued(GLScene.r1, 211);
               SetValued(GLScene.r, 213);
               SetValued(GLScene.q1, 215);
               SetValued(GLScene.q2, 216);
               GLScene._WhatDraw=4;
               break;
            case 105:
               DelAllButtons();
               AddButton("Back", 100);
               AddButton("Rotate X", 110);
               AddButton("Rotate Y", 111);
               AddButton("Rotate Z", 112);
               AddEdit("Quality :", 215);
               AddEdit("a*X2 :", 220);
               AddEdit("a*X :", 221);
               AddEdit("a*Y2 :", 222);
               AddEdit("a*Y :", 223);
               AddEdit("a :", 224);
               SetValued(GLScene.q1, 215);
               SetValued(GLScene.X2, 220);
               SetValued(GLScene.X, 221);
               SetValued(GLScene.Y2, 222);
               SetValued(GLScene.Y, 223);
               SetValued(GLScene.free, 224);
               GLScene._WhatDraw=5;
               break;
            case 106:
               DelAllButtons();
               AddButton("Back", 100);
               AddButton("Rotate X", 110);
               AddButton("Rotate Y", 111);
               AddButton("Rotate Z", 112);
               AddEdit("K :", 230);
               AddEdit("A :", 231);
               AddEdit("B :", 232);
               SetValued(GLScene.Ck, 230);
               SetValued(GLScene.Ca, 231);
               SetValued(GLScene.Cb, 232);
               GLScene._WhatDraw=6;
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
