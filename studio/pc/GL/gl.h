/* The part of OpenGL 1.1 that the PC front ends use, drawn by sx_gl.c. A name that is missing here stops the build and is
 * then added there. Numbers are OpenGL's own. SPDX-License-Identifier: MIT */
#ifndef SX_GL_H
#define SX_GL_H
#include <stdint.h>
typedef unsigned int GLenum, GLuint, GLbitfield;
typedef int GLint, GLsizei;
typedef float GLfloat, GLclampf;
typedef double GLdouble;
typedef unsigned char GLubyte, GLboolean;
enum { GL_FALSE, GL_TRUE };
enum { GL_LINES = 1, GL_TRIANGLES = 4, GL_TRIANGLE_FAN = 6, GL_QUADS = 7, GL_GREATER = 0x204, GL_ONE = 1, GL_SRC_ALPHA = 0x302, GL_ONE_MINUS_SRC_ALPHA = 0x303,
       GL_DEPTH_BUFFER_BIT = 0x100, GL_COLOR_BUFFER_BIT = 0x4000, GL_CULL_FACE = 0xB44, GL_FOG = 0xB60, GL_FOG_START = 0xB63, GL_FOG_END = 0xB64,
       GL_FOG_MODE = 0xB65, GL_FOG_COLOR = 0xB66, GL_DEPTH_TEST = 0xB71, GL_ALPHA_TEST = 0xBC0, GL_BLEND = 0xBE2, GL_TEXTURE_2D = 0xDE1,
       GL_COMPILE = 0x1300, GL_UNSIGNED_BYTE = 0x1401, GL_MODELVIEW = 0x1700, GL_PROJECTION = 0x1701, GL_RGBA = 0x1908, GL_NEAREST = 0x2600,
       GL_LINEAR = 0x2601, GL_TEXTURE_MAG_FILTER = 0x2800, GL_TEXTURE_MIN_FILTER = 0x2801, GL_TEXTURE_WRAP_S = 0x2802, GL_TEXTURE_WRAP_T = 0x2803,
       GL_REPEAT = 0x2901, GL_POLYGON_OFFSET_FILL = 0x8037 };
void glEnable(GLenum what);
void glDisable(GLenum what);
void glAlphaFunc(GLenum f, GLclampf ref);
void glBlendFunc(GLenum s, GLenum d);
void glDepthMask(GLboolean on);
void glPolygonOffset(GLfloat factor, GLfloat units);
void glLineWidth(GLfloat w);
void glFogf(GLenum p, GLfloat v);
void glFogi(GLenum p, GLint v);
void glFogfv(GLenum p, const GLfloat *v);
void glClearColor(GLclampf r, GLclampf g, GLclampf b, GLclampf a);
void glClear(GLbitfield mask);
void glViewport(GLint x, GLint y, GLsizei w, GLsizei h);
void glMatrixMode(GLenum m);
void glLoadIdentity(void);
void glPushMatrix(void);
void glPopMatrix(void);
void glTranslatef(GLfloat x, GLfloat y, GLfloat z);
void glScalef(GLfloat x, GLfloat y, GLfloat z);
void glRotatef(GLfloat a, GLfloat x, GLfloat y, GLfloat z);
void glFrustum(GLdouble l, GLdouble r, GLdouble b, GLdouble t, GLdouble n, GLdouble f);
void glGenTextures(GLsizei n, GLuint *t);
void glDeleteTextures(GLsizei n, const GLuint *t);
void glBindTexture(GLenum what, GLuint t);
void glTexParameteri(GLenum what, GLenum p, GLint v);
void glTexImage2D(GLenum what, GLint level, GLint inner, GLsizei w, GLsizei h, GLint border, GLenum fmt, GLenum type, const void *px);
void glTexSubImage2D(GLenum what, GLint level, GLint x, GLint y, GLsizei w, GLsizei h, GLenum fmt, GLenum type, const void *px);
GLuint glGenLists(GLsizei n);
void glNewList(GLuint l, GLenum mode);
void glEndList(void);
void glCallList(GLuint l);
void glBegin(GLenum mode);
void glEnd(void);
void glVertex2f(GLfloat x, GLfloat y);
void glVertex3f(GLfloat x, GLfloat y, GLfloat z);
void glTexCoord2f(GLfloat u, GLfloat v);
void glColor3f(GLfloat r, GLfloat g, GLfloat b);
void glColor4f(GLfloat r, GLfloat g, GLfloat b, GLfloat a);
void glColor3ub(GLubyte r, GLubyte g, GLubyte b);
#endif
