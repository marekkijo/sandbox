// OpenGL 1.1 for the 2006 programs: the fixed-function calls they use (immediate mode, matrix stacks, lighting, fog,
// polygon mode, the accumulation buffer, glDrawPixels) emulated on OpenGL 3 / OpenGL ES 3 (WebGL 2) by legacy_gl.cpp.
// Core functions whose behavior differs in the fixed-function pipeline are redirected there by macros.
#pragma once

#include <gp/gl/gl.hpp>

#ifdef __EMSCRIPTEN__
typedef double GLdouble; // OpenGL ES has no double type
#endif

// clang-format off
#ifndef GL_QUADS
# define GL_QUADS 0x0007
#endif
#ifndef GL_QUAD_STRIP
# define GL_QUAD_STRIP 0x0008
#endif
#ifndef GL_POLYGON
# define GL_POLYGON 0x0009
#endif
#ifndef GL_ACCUM
# define GL_ACCUM 0x0100
#endif
#ifndef GL_LOAD
# define GL_LOAD 0x0101
#endif
#ifndef GL_RETURN
# define GL_RETURN 0x0102
#endif
#ifndef GL_MULT
# define GL_MULT 0x0103
#endif
#ifndef GL_ADD
# define GL_ADD 0x0104
#endif
#ifndef GL_ACCUM_BUFFER_BIT
# define GL_ACCUM_BUFFER_BIT 0x00000200
#endif
#ifndef GL_EXP
# define GL_EXP 0x0800
#endif
#ifndef GL_EXP2
# define GL_EXP2 0x0801
#endif
#ifndef GL_POINT_SMOOTH
# define GL_POINT_SMOOTH 0x0B10
#endif
#ifndef GL_LINE_SMOOTH
# define GL_LINE_SMOOTH 0x0B20
#endif
#ifndef GL_LIGHTING
# define GL_LIGHTING 0x0B50
#endif
#ifndef GL_LIGHT_MODEL_LOCAL_VIEWER
# define GL_LIGHT_MODEL_LOCAL_VIEWER 0x0B51
#endif
#ifndef GL_LIGHT_MODEL_TWO_SIDE
# define GL_LIGHT_MODEL_TWO_SIDE 0x0B52
#endif
#ifndef GL_LIGHT_MODEL_AMBIENT
# define GL_LIGHT_MODEL_AMBIENT 0x0B53
#endif
#ifndef GL_SHADE_MODEL
# define GL_SHADE_MODEL 0x0B54
#endif
#ifndef GL_COLOR_MATERIAL
# define GL_COLOR_MATERIAL 0x0B57
#endif
#ifndef GL_FOG
# define GL_FOG 0x0B60
#endif
#ifndef GL_FOG_DENSITY
# define GL_FOG_DENSITY 0x0B62
#endif
#ifndef GL_FOG_START
# define GL_FOG_START 0x0B63
#endif
#ifndef GL_FOG_END
# define GL_FOG_END 0x0B64
#endif
#ifndef GL_FOG_MODE
# define GL_FOG_MODE 0x0B65
#endif
#ifndef GL_FOG_COLOR
# define GL_FOG_COLOR 0x0B66
#endif
#ifndef GL_NORMALIZE
# define GL_NORMALIZE 0x0BA1
#endif
#ifndef GL_AMBIENT
# define GL_AMBIENT 0x1200
#endif
#ifndef GL_DIFFUSE
# define GL_DIFFUSE 0x1201
#endif
#ifndef GL_SPECULAR
# define GL_SPECULAR 0x1202
#endif
#ifndef GL_POSITION
# define GL_POSITION 0x1203
#endif
#ifndef GL_SPOT_DIRECTION
# define GL_SPOT_DIRECTION 0x1204
#endif
#ifndef GL_SPOT_EXPONENT
# define GL_SPOT_EXPONENT 0x1205
#endif
#ifndef GL_SPOT_CUTOFF
# define GL_SPOT_CUTOFF 0x1206
#endif
#ifndef GL_CONSTANT_ATTENUATION
# define GL_CONSTANT_ATTENUATION 0x1207
#endif
#ifndef GL_LINEAR_ATTENUATION
# define GL_LINEAR_ATTENUATION 0x1208
#endif
#ifndef GL_QUADRATIC_ATTENUATION
# define GL_QUADRATIC_ATTENUATION 0x1209
#endif
#ifndef GL_EMISSION
# define GL_EMISSION 0x1600
#endif
#ifndef GL_SHININESS
# define GL_SHININESS 0x1601
#endif
#ifndef GL_AMBIENT_AND_DIFFUSE
# define GL_AMBIENT_AND_DIFFUSE 0x1602
#endif
#ifndef GL_MODELVIEW
# define GL_MODELVIEW 0x1700
#endif
#ifndef GL_PROJECTION
# define GL_PROJECTION 0x1701
#endif
#ifndef GL_POINT
# define GL_POINT 0x1B00
#endif
#ifndef GL_LINE
# define GL_LINE 0x1B01
#endif
#ifndef GL_FILL
# define GL_FILL 0x1B02
#endif
#ifndef GL_FLAT
# define GL_FLAT 0x1D00
#endif
#ifndef GL_SMOOTH
# define GL_SMOOTH 0x1D01
#endif
#ifndef GL_LIGHT0
# define GL_LIGHT0 0x4000
#endif
#ifndef GL_LIGHT1
# define GL_LIGHT1 0x4001
#endif
#ifndef GL_LIGHT2
# define GL_LIGHT2 0x4002
#endif
#ifndef GL_LIGHT3
# define GL_LIGHT3 0x4003
#endif
#ifndef GL_LIGHT4
# define GL_LIGHT4 0x4004
#endif
#ifndef GL_LIGHT5
# define GL_LIGHT5 0x4005
#endif
#ifndef GL_LIGHT6
# define GL_LIGHT6 0x4006
#endif
#ifndef GL_LIGHT7
# define GL_LIGHT7 0x4007
#endif
// clang-format on

// Core functions that also handle fixed-function state.
#undef glEnable
#undef glDisable
#undef glIsEnabled
#undef glClear
#undef glViewport
#undef glPolygonMode
#undef glColorMask
#undef glFlush
#define glEnable retro_glEnable
#define glDisable retro_glDisable
#define glIsEnabled retro_glIsEnabled
#define glClear retro_glClear
#define glViewport retro_glViewport
#define glPolygonMode retro_glPolygonMode
#define glColorMask retro_glColorMask
#define glFlush retro_glFlush

void retro_glEnable(GLenum cap);
void retro_glDisable(GLenum cap);
GLboolean retro_glIsEnabled(GLenum cap);
void retro_glClear(GLbitfield mask);
void retro_glViewport(GLint x, GLint y, GLsizei width, GLsizei height);
void retro_glPolygonMode(GLenum face, GLenum mode);
void retro_glColorMask(GLboolean red, GLboolean green, GLboolean blue, GLboolean alpha);
void retro_glFlush();

// Desktop glad may expose the compatibility profile as macros; these names are ours.
#undef glMatrixMode
#undef glLoadIdentity
#undef glPushMatrix
#undef glPopMatrix
#undef glLoadMatrixf
#undef glMultMatrixf
#undef glRotatef
#undef glTranslatef
#undef glScalef
#undef glOrtho
#undef glFrustum
#undef glBegin
#undef glEnd
#undef glVertex2f
#undef glVertex2i
#undef glVertex3f
#undef glVertex3fv
#undef glNormal3f
#undef glNormal3fv
#undef glColor3f
#undef glColor4f
#undef glColor3fv
#undef glColor3ub
#undef glColor4ub
#undef glShadeModel
#undef glLightf
#undef glLighti
#undef glLightfv
#undef glLightModelfv
#undef glMaterialf
#undef glMateriali
#undef glMaterialfv
#undef glColorMaterial
#undef glFogf
#undef glFogi
#undef glFogfv
#undef glClearAccum
#undef glAccum
#undef glRasterPos2i
#undef glDrawPixels

// Matrices
void glMatrixMode(GLenum mode);
void glLoadIdentity();
void glPushMatrix();
void glPopMatrix();
void glLoadMatrixf(const GLfloat *m);
void glMultMatrixf(const GLfloat *m);
void glRotatef(GLfloat angle, GLfloat x, GLfloat y, GLfloat z);
void glTranslatef(GLfloat x, GLfloat y, GLfloat z);
void glScalef(GLfloat x, GLfloat y, GLfloat z);
void glOrtho(GLdouble left, GLdouble right, GLdouble bottom, GLdouble top, GLdouble z_near, GLdouble z_far);
void glFrustum(GLdouble left, GLdouble right, GLdouble bottom, GLdouble top, GLdouble z_near, GLdouble z_far);

// Immediate mode
void glBegin(GLenum mode);
void glEnd();
void glVertex2f(GLfloat x, GLfloat y);
void glVertex2i(GLint x, GLint y);
void glVertex3f(GLfloat x, GLfloat y, GLfloat z);
void glVertex3fv(const GLfloat *v);
void glNormal3f(GLfloat x, GLfloat y, GLfloat z);
void glNormal3fv(const GLfloat *v);
void glColor3f(GLfloat r, GLfloat g, GLfloat b);
void glColor4f(GLfloat r, GLfloat g, GLfloat b, GLfloat a);
void glColor3fv(const GLfloat *v);
void glColor3ub(GLubyte r, GLubyte g, GLubyte b);
void glColor4ub(GLubyte r, GLubyte g, GLubyte b, GLubyte a);

// Lighting and materials
void glShadeModel(GLenum mode);
void glLightf(GLenum light, GLenum pname, GLfloat param);
void glLighti(GLenum light, GLenum pname, GLint param);
void glLightfv(GLenum light, GLenum pname, const GLfloat *params);
void glLightModelfv(GLenum pname, const GLfloat *params);
void glMaterialf(GLenum face, GLenum pname, GLfloat param);
void glMateriali(GLenum face, GLenum pname, GLint param);
void glMaterialfv(GLenum face, GLenum pname, const GLfloat *params);
void glColorMaterial(GLenum face, GLenum mode);

// Fog
void glFogf(GLenum pname, GLfloat param);
void glFogi(GLenum pname, GLint param);
void glFogfv(GLenum pname, const GLfloat *params);

// Accumulation buffer
void glClearAccum(GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha);
void glAccum(GLenum op, GLfloat value);

// Pixels
void glRasterPos2i(GLint x, GLint y);
void glDrawPixels(GLsizei width, GLsizei height, GLenum format, GLenum type, const void *pixels);
