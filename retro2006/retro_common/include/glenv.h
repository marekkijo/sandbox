// Same API as glenv.dll, the small WinAPI window toolkit the 2006 programs were built on. This implementation draws
// the button and edit panel with Dear ImGui next to the OpenGL scene; see glenv.cpp.
#ifndef GLENV_H
#define GLENV_H

#include <windows.h>

struct GLENVINIT {
  COLORREF crBaseColor;
  void (*lpfnProcFun)(UINT, UINT, LONG);
  UINT uiSceneType;
  const char *lpstrHeader;
  bool bGraphic;
  UINT uiTimerMS;
  UINT uiSizeX;
  UINT uiSizeY;
};

struct SCSIZE {
  float cX;
  float cY;
};

struct MMOVEPT {
  UINT uiButt;
  float fX;
  float fY;
};

void InitEnvironment(GLENVINIT *);
void AddButton(const char *, UINT);
void AddEdit(const char *, UINT);
void DelButton(UINT);
void DelEdit(UINT);
void DelAllButtons();
void DelAllEdits();
void SetValuei(int, UINT);
void SetValued(double, UINT);

#define GLENV_MAIN_CREATE WM_USER + 5500
#define GLENV_MAIN_DESTROY WM_USER + 5501
#define GLENV_MAIN_VALUECHANGE WM_USER + 5510
#define GLENV_MAIN_BUTTONPUSHED WM_USER + 5520

#define GLENV_SCENE_CREATESCENE WM_USER + 5600
#define GLENV_SCENE_PAINT WM_USER + 5601
#define GLENV_SCENE_SIZE WM_USER + 5602
#define GLENV_SCENE_TIMER WM_USER + 5603
#define GLENV_SCENE_MOUSEMOVE WM_USER + 5604
#define GLENV_SCENE_MWHEELMOVE WM_USER + 5605

#define GLENV_COL_RED RGB(100, 30, 30)
#define GLENV_COL_GREEN RGB(30, 100, 30)
#define GLENV_COL_BLUE RGB(30, 30, 100)
#define GLENV_COL_YELLOW RGB(100, 100, 30)
#define GLENV_COL_PURPLE RGB(100, 30, 100)
#define GLENV_COL_AQUA RGB(30, 100, 100)
#define GLENV_COL_GREY RGB(100, 100, 100)
#define GLENV_COL_BLACK RGB(50, 50, 50)
#define GLENV_COL_SYSTEM GetSysColor(COLOR_BTNFACE)

#define GLENV_ST_FULL 0
#define GLENV_ST_NORMAL 1
#define GLENV_ST_PANORAMIC 2

#define GLENV_MB_LEFT 0
#define GLENV_MB_RIGHT 1
#define GLENV_MB_MIDDLE 2

#define GLENV_WHEEL_UP 0
#define GLENV_WHEEL_DOWN 1

#endif
