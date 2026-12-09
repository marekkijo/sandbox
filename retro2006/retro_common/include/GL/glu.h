// The GLU calls the 2006 programs use, on the matrix stacks of legacy_gl.cpp.
#pragma once

#include <GL/gl.h>

void gluPerspective(GLdouble fovy, GLdouble aspect, GLdouble z_near, GLdouble z_far);
void gluOrtho2D(GLdouble left, GLdouble right, GLdouble bottom, GLdouble top);
void gluLookAt(GLdouble eye_x,
               GLdouble eye_y,
               GLdouble eye_z,
               GLdouble center_x,
               GLdouble center_y,
               GLdouble center_z,
               GLdouble up_x,
               GLdouble up_y,
               GLdouble up_z);
