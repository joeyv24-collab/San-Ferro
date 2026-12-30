// Thin GL 1.x fixed-function surface. On Vita this is vitaGL; on the Linux
// test build we declare the handful of entry points we use ourselves so no
// GL dev headers are needed.
#pragma once
#ifdef __vita__
#include <vitaGL.h>
#else
#include <stddef.h>
typedef unsigned int GLenum; typedef unsigned char GLboolean; typedef unsigned int GLbitfield;
typedef int GLint; typedef int GLsizei; typedef unsigned int GLuint; typedef float GLfloat;
typedef unsigned char GLubyte; typedef ptrdiff_t GLsizeiptr; typedef void GLvoid;
#define GL_FALSE 0
#define GL_TRUE 1
#define GL_DEPTH_BUFFER_BIT 0x0100
#define GL_COLOR_BUFFER_BIT 0x4000
#define GL_STENCIL_BUFFER_BIT 0x0400
#define GL_STENCIL_TEST 0x0B90
#define GL_EQUAL 0x0202
#define GL_NOTEQUAL 0x0205
#define GL_KEEP 0x1E00
#define GL_REPLACE 0x1E01
#define GL_TRIANGLES 0x0004
#define GL_LESS 0x0201
#define GL_LEQUAL 0x0203
#define GL_GREATER 0x0204
#define GL_ALWAYS 0x0207
#define GL_ZERO 0
#define GL_ONE 1
#define GL_SRC_ALPHA 0x0302
#define GL_ONE_MINUS_SRC_ALPHA 0x0303
#define GL_DST_COLOR 0x0306
#define GL_CULL_FACE 0x0B44
#define GL_DEPTH_TEST 0x0B71
#define GL_ALPHA_TEST 0x0BC0
#define GL_BLEND 0x0BE2
#define GL_TEXTURE_2D 0x0DE1
#define GL_BACK 0x0405
#define GL_CCW 0x0901
#define GL_UNSIGNED_BYTE 0x1401
#define GL_FLOAT 0x1406
#define GL_UNSIGNED_SHORT 0x1403
#define GL_MODELVIEW 0x1700
#define GL_PROJECTION 0x1701
#define GL_RGBA 0x1908
#define GL_RGB 0x1907
#define GL_NEAREST 0x2600
#define GL_LINEAR 0x2601
#define GL_TEXTURE_MAG_FILTER 0x2800
#define GL_TEXTURE_MIN_FILTER 0x2801
#define GL_TEXTURE_WRAP_S 0x2802
#define GL_TEXTURE_WRAP_T 0x2803
#define GL_REPEAT 0x2901
#define GL_CLAMP_TO_EDGE 0x812F
#define GL_VERTEX_ARRAY 0x8074
#define GL_COLOR_ARRAY 0x8076
#define GL_TEXTURE_COORD_ARRAY 0x8078
#define GL_ARRAY_BUFFER 0x8892
#define GL_STATIC_DRAW 0x88E4
#define GL_PACK_ALIGNMENT 0x0D05
#define GL_UNPACK_ALIGNMENT 0x0CF5
extern "C" {
void glStencilFunc(GLenum,GLint,GLuint); void glStencilMask(GLuint); void glStencilOp(GLenum,GLenum,GLenum);
void glClear(GLbitfield); void glClearColor(GLfloat,GLfloat,GLfloat,GLfloat);
void glViewport(GLint,GLint,GLsizei,GLsizei); void glEnable(GLenum); void glDisable(GLenum);
void glBlendFunc(GLenum,GLenum); void glDepthMask(GLboolean); void glDepthFunc(GLenum);
void glAlphaFunc(GLenum,GLfloat); void glMatrixMode(GLenum); void glLoadMatrixf(const GLfloat*);
void glLoadIdentity(void); void glMultMatrixf(const GLfloat*); void glPushMatrix(void); void glPopMatrix(void);
void glColor4f(GLfloat,GLfloat,GLfloat,GLfloat); void glColor4ub(GLubyte,GLubyte,GLubyte,GLubyte);
void glEnableClientState(GLenum); void glDisableClientState(GLenum);
void glVertexPointer(GLint,GLenum,GLsizei,const void*); void glTexCoordPointer(GLint,GLenum,GLsizei,const void*);
void glColorPointer(GLint,GLenum,GLsizei,const void*); void glDrawArrays(GLenum,GLint,GLsizei); void glDrawElements(GLenum,GLsizei,GLenum,const void*);
void glGenTextures(GLsizei,GLuint*); void glBindTexture(GLenum,GLuint); void glDeleteTextures(GLsizei,const GLuint*);
void glTexImage2D(GLenum,GLint,GLint,GLsizei,GLsizei,GLint,GLenum,GLenum,const void*);
void glTexSubImage2D(GLenum,GLint,GLint,GLint,GLsizei,GLsizei,GLenum,GLenum,const void*);
void glTexParameteri(GLenum,GLenum,GLint); void glGenBuffers(GLsizei,GLuint*); void glBindBuffer(GLenum,GLuint);
void glBufferData(GLenum,GLsizeiptr,const void*,GLenum); void glDeleteBuffers(GLsizei,const GLuint*);
void glCullFace(GLenum); void glFrontFace(GLenum); void glFinish(void); void glPixelStorei(GLenum,GLint);
void glReadPixels(GLint,GLint,GLsizei,GLsizei,GLenum,GLenum,void*);
}
#endif
#ifndef GL_FRONT
#define GL_FRONT 0x0404
#endif
