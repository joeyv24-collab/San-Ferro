#include <string.h>
typedef unsigned int u; typedef float f; typedef double d;
void glDrawArrays(u a,int b,int c){} void glDrawElements(u a,int b,u c,const void*p){} void glFinish(void){} void glClear(u a){} void glEnable(u a){} void glDisable(u a){} void glDepthMask(unsigned char a){} void glBlendFunc(u a,u b){}
void glBindTexture(u a,u b){} void glPushMatrix(void){} void glPopMatrix(void){} void glMultMatrixf(const f*m){} void glMatrixMode(u a){} void glLoadMatrixf(const f*m){} void glDepthFunc(u a){} void glCullFace(u a){} void glViewport(int a,int b,int c,int e){} void glAlphaFunc(u a,f b){}
void glTexParameteri(u a,u b,int c){} void glLoadIdentity(void){} void glBindBuffer(u a,u b){} void glDeleteTextures(int n,const u*p){} void glClearColor(f a,f b,f c,f e){} void glTexImage2D(u a,int b,int c,int e,int g,int h,u i,u j,const void*p){} void glEnableClientState(u a){} void glDisableClientState(u a){} void glColor4f(f a,f b,f c,f e){} void glColor4ub(unsigned char a,unsigned char b,unsigned char c,unsigned char e){}
void glPixelStorei(u a,int b){} void glFrontFace(u a){} void glFogfv(u a,const f*p){} void glFogf(u a,f b){} void glFogi(u a,int b){} void glVertexPointer(int a,u b,int c,const void*p){} void glTexCoordPointer(int a,u b,int c,const void*p){} void glColorPointer(int a,u b,int c,const void*p){}
static u n=1; void glGenTextures(int k,u*p){while(k--)*p++=n++;} void glGenBuffers(int k,u*p){while(k--)*p++=n++;} void glDeleteBuffers(int k,const u*p){} void glBufferData(u a,long s,const void*p,u b){}
void glXSwapBuffers(void*a,unsigned long b){}
