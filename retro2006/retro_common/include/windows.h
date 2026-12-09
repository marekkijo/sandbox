// The few Windows API names the 2006 programs use, so their sources compile unchanged on other platforms. Window and
// context handles are dummies: glenv owns the window and the OpenGL context.
#pragma once

#include <cstdint>

using UINT = unsigned int;
using LONG = long; // wide enough for the pointers glenv passes in its messages
using DWORD = std::uint32_t;
using WORD = std::uint16_t;
using BYTE = std::uint8_t;
using BOOL = int;
using COLORREF = DWORD;

struct RetroHandle {};

using HWND = RetroHandle *;
using HDC = RetroHandle *;
using HGLRC = RetroHandle *;

#ifndef TRUE
# define TRUE 1
#endif
#ifndef FALSE
# define FALSE 0
#endif
#ifndef NULL
# define NULL nullptr
#endif

#define RGB(r, g, b)                                                                             \
  (static_cast<COLORREF>(static_cast<BYTE>(r) | (static_cast<WORD>(static_cast<BYTE>(g)) << 8) | \
                         (static_cast<DWORD>(static_cast<BYTE>(b)) << 16)))
#define GetRValue(rgb) (static_cast<BYTE>(rgb))
#define GetGValue(rgb) (static_cast<BYTE>(static_cast<WORD>(rgb) >> 8))
#define GetBValue(rgb) (static_cast<BYTE>((rgb) >> 16))
#define LOWORD(l) (static_cast<WORD>(static_cast<std::uintptr_t>(l) & 0xffff))
#define HIWORD(l) (static_cast<WORD>((static_cast<std::uintptr_t>(l) >> 16) & 0xffff))

#define WM_USER 0x0400
#define COLOR_BTNFACE 15

inline COLORREF GetSysColor(int) { return RGB(212, 208, 200); } // the classic Windows 2000 button face

// Pixel format and WGL: glenv already created the context, so these only report success.
struct PIXELFORMATDESCRIPTOR {
  WORD nSize, nVersion;
  DWORD dwFlags;
  BYTE iPixelType, cColorBits, cRedBits, cRedShift, cGreenBits, cGreenShift, cBlueBits, cBlueShift, cAlphaBits,
      cAlphaShift, cAccumBits, cAccumRedBits, cAccumGreenBits, cAccumBlueBits, cAccumAlphaBits, cDepthBits,
      cStencilBits, cAuxBuffers, iLayerType, bReserved;
  DWORD dwLayerMask, dwVisibleMask, dwDamageMask;
};

#define PFD_DOUBLEBUFFER 0x00000001
#define PFD_DRAW_TO_WINDOW 0x00000004
#define PFD_SUPPORT_OPENGL 0x00000020
#define PFD_TYPE_RGBA 0
#define PFD_MAIN_PLANE 0

HDC GetDC(HWND hwnd);
int ReleaseDC(HWND hwnd, HDC hdc);
int ChoosePixelFormat(HDC hdc, const PIXELFORMATDESCRIPTOR *pfd);
BOOL SetPixelFormat(HDC hdc, int format, const PIXELFORMATDESCRIPTOR *pfd);
BOOL SwapBuffers(HDC hdc);
HGLRC wglCreateContext(HDC hdc);
BOOL wglMakeCurrent(HDC hdc, HGLRC hglrc);
BOOL wglDeleteContext(HGLRC hglrc);
