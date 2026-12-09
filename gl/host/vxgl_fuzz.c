/* vxgl_fuzz.c (.802): the host test's random states and draws for the fused vertex stage (gl/host/vxgl_host.c VXGL_FUSEFUZZ). A case
 * is made from its seed alone and sets every state it varies, so two runs of one seed ask OpenGL for exactly the same things. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
/* The board test VXFUSE (src/vx_fuse_test.c) includes this file too, to draw the same cases on the board: FZ_BOARD there (windows.h
 * before it; the extension entry points are APIENTRY; no store hash). */
#ifdef FZ_BOARD
#include <stdint.h>
#define FZ_API APIENTRY
#define vxgl_fuzz_arm() ((void)0)
#else
#include "GL/gl.h"
#include "GL/glext.h"
#define FZ_API
extern void vxgl_fuzz_arm(void); /* vxgl_host.c: the vertex store hashed at each draw's end */
#endif
#ifndef GL_TEXTURE0
#define GL_TEXTURE0 0x84C0
#endif
#ifndef GL_RESCALE_NORMAL
#define GL_RESCALE_NORMAL 0x803A
#endif
#ifndef GL_COLOR_SUM
#define GL_COLOR_SUM 0x8458
#endif
#ifndef GL_SECONDARY_COLOR_ARRAY
#define GL_SECONDARY_COLOR_ARRAY 0x845E
#endif
#ifndef GL_LIGHT_MODEL_COLOR_CONTROL
#define GL_LIGHT_MODEL_COLOR_CONTROL 0x81F8
#define GL_SINGLE_COLOR 0x81F9
#define GL_SEPARATE_SPECULAR_COLOR 0x81FA
#endif
static uint32_t rs;
static uint32_t rnd(void) {rs^=rs<<13;rs^=rs>>17;rs^=rs<<5;return rs;}
static uint32_t ri(uint32_t n) {return rnd()%n;}                  /* 0 .. n - 1 */
static int pct(uint32_t p) {return ri(100)<p;}
static GLfloat rf(GLfloat lo,GLfloat hi) {return lo+(hi-lo)*(GLfloat)(rnd()&0xFFFFFF)/16777215.0f;}
typedef void (FZ_API *fz_lock_fn)(GLint,GLsizei);typedef void (FZ_API *fz_void_fn)(void);typedef void (FZ_API *fz_enum_fn)(GLenum);
typedef void (FZ_API *fz_ptr_fn)(GLint,GLenum,GLsizei,const GLvoid*);typedef void (FZ_API *fz_3f_fn)(GLfloat,GLfloat,GLfloat);
static fz_lock_fn fz_lock;static fz_void_fn fz_unlock;static fz_enum_fn fz_active,fz_client;static fz_ptr_fn fz_secptr;static fz_3f_fn fz_sec3f;
static GLuint tex[2];
void vxgl_fuzz_init(void *(*gp)(const char*)) {
 static GLubyte img[16*16*4];int i,u;
 fz_lock=(fz_lock_fn)gp("glLockArraysEXT");fz_unlock=(fz_void_fn)gp("glUnlockArraysEXT");if(!fz_unlock)fz_lock=0;
 fz_active=(fz_enum_fn)gp("glActiveTextureARB");fz_client=(fz_enum_fn)gp("glClientActiveTextureARB");
 fz_secptr=(fz_ptr_fn)gp("glSecondaryColorPointerEXT");
 fz_sec3f=(fz_3f_fn)gp("glSecondaryColor3fEXT");
 for(i=0;i<16*16*4;i++)img[i]=(GLubyte)(i*37+11);
 glGenTextures(2,tex);
 for(u=0;u<2;u++){glBindTexture(GL_TEXTURE_2D,tex[u]);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
  glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,16,16,0,GL_RGBA,GL_UNSIGNED_BYTE,img);}
}
#define NV 96
static GLfloat vf[NV][8];static GLdouble vd[NV][4];static GLshort vsh[NV][4];
static GLfloat nf[NV][5];static GLbyte nb[NV][4];static GLshort ns[NV][4];
static GLubyte cub[NV][8];static GLfloat cf[NV][6],sf[NV][4],tf[2][NV][6];
static GLubyte ixb[3*NV];static GLushort ixs[3*NV];static GLuint ixi[3*NV];
static void col4(GLfloat *c,GLfloat lo,GLfloat hi) {c[0]=rf(lo,hi);c[1]=rf(lo,hi);c[2]=rf(lo,hi);c[3]=pct(70)?1.0f:rf(0,1);}
/* Every state a case may set back at its default, then one fixed draw. The back end sends a register only when its value changes, so
 * a case's packets depend on the state the draw before it left: both runs of a seed must start from the same one. The caller starts
 * its hash after this. */
void vxgl_fuzz_reset(void) {
 int i,u;static const GLfloat z4[4]={0,0,0,1},d4[4]={0.8f,0.8f,0.8f,1},a4[4]={0.2f,0.2f,0.2f,1},w4[4]={1,1,1,1},pz[4]={0,0,1,0};
 glDisableClientState(GL_VERTEX_ARRAY);glDisableClientState(GL_NORMAL_ARRAY);glDisableClientState(GL_COLOR_ARRAY);glDisableClientState(GL_SECONDARY_COLOR_ARRAY);
 for(u=0;u<2;u++){fz_client(GL_TEXTURE0+u);glDisableClientState(GL_TEXTURE_COORD_ARRAY);fz_active(GL_TEXTURE0+u);glDisable(GL_TEXTURE_2D);glDisable(GL_TEXTURE_GEN_S);glDisable(GL_TEXTURE_GEN_T);
  glMatrixMode(GL_TEXTURE);glLoadIdentity();glBindTexture(GL_TEXTURE_2D,tex[u]);glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_MODULATE);}
 fz_client(GL_TEXTURE0);fz_active(GL_TEXTURE0);
 glDisable(GL_LIGHTING);glDisable(GL_COLOR_MATERIAL);glDisable(GL_FOG);glDisable(GL_NORMALIZE);glDisable(GL_RESCALE_NORMAL);glDisable(GL_CULL_FACE);glDisable(GL_CLIP_PLANE0);
 glDisable(GL_COLOR_SUM);glDisable(GL_POLYGON_OFFSET_FILL);glPolygonMode(GL_FRONT_AND_BACK,GL_FILL);glShadeModel(GL_SMOOTH);glEnable(GL_DEPTH_TEST);glFrontFace(GL_CCW);
 for(i=0;i<8;i++)glDisable(GL_LIGHT0+i);
 glHint(GL_FOG_HINT,GL_DONT_CARE);glFogi(GL_FOG_MODE,GL_EXP);glFogf(GL_FOG_START,0);glFogf(GL_FOG_END,1);glFogf(GL_FOG_DENSITY,1);glFogfv(GL_FOG_COLOR,z4);glCullFace(GL_BACK);glPolygonOffset(0,0);
 glLightModeli(GL_LIGHT_MODEL_LOCAL_VIEWER,0);glLightModeli(GL_LIGHT_MODEL_TWO_SIDE,0);glLightModeli(GL_LIGHT_MODEL_COLOR_CONTROL,GL_SINGLE_COLOR);glLightModelfv(GL_LIGHT_MODEL_AMBIENT,a4);
 glColorMaterial(GL_FRONT_AND_BACK,GL_AMBIENT_AND_DIFFUSE);
 glMaterialfv(GL_FRONT_AND_BACK,GL_AMBIENT,a4);glMaterialfv(GL_FRONT_AND_BACK,GL_DIFFUSE,d4);glMaterialfv(GL_FRONT_AND_BACK,GL_SPECULAR,z4);glMaterialfv(GL_FRONT_AND_BACK,GL_EMISSION,z4);glMaterialf(GL_FRONT_AND_BACK,GL_SHININESS,0);
 glMatrixMode(GL_PROJECTION);glLoadIdentity();glMatrixMode(GL_MODELVIEW);glLoadIdentity();
 for(i=0;i<8;i++){GLenum L=GL_LIGHT0+(GLenum)i;static const GLfloat dn[3]={0,0,-1};
  glLightfv(L,GL_POSITION,pz);glLightfv(L,GL_AMBIENT,z4);glLightfv(L,GL_DIFFUSE,i?z4:w4);glLightfv(L,GL_SPECULAR,i?z4:w4);glLightfv(L,GL_SPOT_DIRECTION,dn);
  glLightf(L,GL_CONSTANT_ATTENUATION,1);glLightf(L,GL_LINEAR_ATTENUATION,0);glLightf(L,GL_QUADRATIC_ATTENUATION,0);glLightf(L,GL_SPOT_CUTOFF,180);glLightf(L,GL_SPOT_EXPONENT,0);}
 glColor4f(1,1,1,1);glNormal3f(0,0,1);
 for(u=1;u>=0;u--){fz_active(GL_TEXTURE0+u);glTexCoord4f(0,0,0,1);}
 if(fz_sec3f)fz_sec3f(0,0,0);
 glViewport(0,0,256,256);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
 glBegin(GL_TRIANGLES);glVertex3f(-0.5f,-0.5f,0);glVertex3f(0.5f,-0.5f,0);glVertex3f(0,0.5f,0);glEnd();glFinish();
}
/* the case's display lists: vxgl_fuzz_lists(0) before its first run (which compiles them), (1) before the others, (2) deletes them */
static GLuint fz_list[8];static int fz_nlist,fz_lists,fz_made;
void vxgl_fuzz_lists(int what) {
 if(what==0){fz_lists=0;fz_made=0;}
 else if(what==1){if(!fz_lists){fz_lists=1;fz_made=fz_nlist;}}
 else{int k;for(k=0;k<fz_made;k++)glDeleteLists(fz_list[k],1);fz_lists=0;fz_made=0;}
}
/* one case; returns a hash of the materials it leaves (a colour array under GL_COLOR_MATERIAL leaves its last vertex's colour in them) */
uint32_t vxgl_fuzz_case(uint32_t seed,int say) {
 int lit,nl,i,j,k,u,ntex,ndraw,vsize,vkind,nkind,ckind,cm,fog,sep,two,flat,texarr[2],tsize[2],sec;GLfloat c[4];uint32_t h=2166136261U;
 static const GLenum prims[]={GL_TRIANGLES,GL_TRIANGLES,GL_TRIANGLE_STRIP,GL_TRIANGLE_STRIP,GL_TRIANGLE_FAN,GL_QUADS,GL_QUAD_STRIP,GL_POLYGON,GL_LINES,GL_LINE_STRIP,GL_POINTS};
 rs=seed*2654435761U+0x9E3779B9U;if(!rs)rs=1;for(i=0;i<8;i++)rnd();
 fz_nlist=0;
 /* the matrices */
 glMatrixMode(GL_PROJECTION);glLoadIdentity();
 if(pct(75))glFrustum(-1,1,-0.75,0.75,1,pct(50)?100:20);else glOrtho(-6,6,-4.5,4.5,pct(50)?-20:1,40);
 glMatrixMode(GL_MODELVIEW);glLoadIdentity();
 k=ri(6);
 if(k){glTranslatef(rf(-1,1),rf(-1,1),rf(-9,-3));
  if(k>1)glRotatef(rf(0,360),rf(-1,1),rf(-1,1),rf(0.1f,1));
  if(k==3){GLfloat s=rf(0.3f,2.5f);glScalef(s,s,s);}
  if(k==4)glScalef(rf(0.3f,2),rf(0.3f,2),rf(0.3f,2));
  if(k==5){GLfloat m[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};m[4]=rf(-0.5f,0.5f);m[9]=rf(-0.5f,0.5f);m[3]=pct(30)?rf(-0.05f,0.05f):0;glMultMatrixf(m);}}
 else if(pct(50))glTranslatef(0,0,-5);
 /* lighting */
 lit=pct(70);nl=lit?(int)ri(5):0;sep=lit&&pct(15);two=lit&&pct(5);flat=pct(15);
 if(lit){glEnable(GL_LIGHTING);
  glLightModeli(GL_LIGHT_MODEL_LOCAL_VIEWER,pct(20));glLightModeli(GL_LIGHT_MODEL_TWO_SIDE,two);glLightModeli(GL_LIGHT_MODEL_COLOR_CONTROL,sep?GL_SEPARATE_SPECULAR_COLOR:GL_SINGLE_COLOR);
  col4(c,0,0.5f);glLightModelfv(GL_LIGHT_MODEL_AMBIENT,c);
  for(i=0;i<nl;i++){GLenum L=GL_LIGHT0+(GLenum)(pct(80)?i:i+3);GLfloat p[4],d[3];int positional=pct(40),spot=positional&&pct(40);
   glEnable(L);
   p[0]=rf(-6,6);p[1]=rf(-6,6);p[2]=rf(-2,8);p[3]=positional?1.0f:0.0f;glLightfv(L,GL_POSITION,p);
   col4(c,0,0.4f);glLightfv(L,GL_AMBIENT,c);col4(c,0,1);glLightfv(L,GL_DIFFUSE,c);
   if(pct(50)){c[0]=c[1]=c[2]=0;c[3]=1;}else col4(c,0,1);
   glLightfv(L,GL_SPECULAR,c);
   glLightf(L,GL_CONSTANT_ATTENUATION,pct(60)?1.0f:rf(0.3f,2));glLightf(L,GL_LINEAR_ATTENUATION,pct(60)?0.0f:rf(0,0.2f));glLightf(L,GL_QUADRATIC_ATTENUATION,pct(70)?0.0f:rf(0,0.05f));
   d[0]=rf(-1,1);d[1]=rf(-1,1);d[2]=rf(-1,-0.2f);glLightfv(L,GL_SPOT_DIRECTION,d);
   glLightf(L,GL_SPOT_CUTOFF,spot?rf(10,89):180.0f);glLightf(L,GL_SPOT_EXPONENT,spot&&pct(50)?rf(0,30):0.0f);}
  if(pct(40))glEnable(GL_NORMALIZE);else if(pct(15))glEnable(GL_RESCALE_NORMAL);}
 {GLenum face=pct(80)?GL_FRONT_AND_BACK:pct(50)?GL_FRONT:GL_BACK;
  col4(c,0,1);glMaterialfv(GL_FRONT_AND_BACK,GL_AMBIENT,c);col4(c,0,1);glMaterialfv(GL_FRONT_AND_BACK,GL_DIFFUSE,c);
  if(pct(55)){c[0]=c[1]=c[2]=0;c[3]=1;}else col4(c,0,1);
  glMaterialfv(GL_FRONT_AND_BACK,GL_SPECULAR,c);
  if(pct(75)){c[0]=c[1]=c[2]=0;c[3]=1;}else col4(c,0,0.4f);
  glMaterialfv(GL_FRONT_AND_BACK,GL_EMISSION,c);
  glMaterialf(GL_FRONT_AND_BACK,GL_SHININESS,pct(40)?0.0f:rf(1,100));
  cm=pct(45);
  if(cm){static const GLenum modes[]={GL_AMBIENT_AND_DIFFUSE,GL_AMBIENT_AND_DIFFUSE,GL_DIFFUSE,GL_AMBIENT,GL_SPECULAR,GL_EMISSION};glColorMaterial(face,modes[ri(6)]);glEnable(GL_COLOR_MATERIAL);}
  else glColorMaterial(GL_FRONT_AND_BACK,GL_AMBIENT_AND_DIFFUSE);}
 col4(c,0,1);glColor4fv(c);glNormal3f(rf(-1,1),rf(-1,1),rf(0.2f,1));
 fog=pct(40);
 if(fog){static const GLenum fm[]={GL_LINEAR,GL_EXP,GL_EXP2};glEnable(GL_FOG);glFogi(GL_FOG_MODE,(GLint)fm[ri(3)]);glFogf(GL_FOG_START,rf(0,4));glFogf(GL_FOG_END,pct(5)?0.0f:rf(5,30));
  glFogf(GL_FOG_DENSITY,rf(0.01f,0.4f));col4(c,0,1);glFogfv(GL_FOG_COLOR,c);glHint(GL_FOG_HINT,pct(8)?GL_NICEST:GL_DONT_CARE);}
 if(flat)glShadeModel(GL_FLAT);
 if(pct(50)){glEnable(GL_CULL_FACE);glCullFace(pct(80)?GL_BACK:GL_FRONT);glFrontFace(pct(50)?GL_CCW:GL_CW);}
 {const int cp=pct(5),pm=pct(4)?(pct(50)?1:2):0,po=pct(4);
  if(cp){GLdouble eq[4]={0.3,0.1,1.0,6.0};glClipPlane(GL_CLIP_PLANE0,eq);glEnable(GL_CLIP_PLANE0);}
  if(pm)glPolygonMode(GL_FRONT_AND_BACK,pm==1?GL_LINE:GL_POINT);
  if(po){glEnable(GL_POLYGON_OFFSET_FILL);glPolygonOffset(1,1);}
  if(say)printf("seed %u: clip plane %d, polygon mode %d (1 line, 2 point), offset %d\n",seed,cp,pm,po);}
 /* texture units */
 ntex=(int)ri(3);
 for(u=0;u<2;u++){texarr[u]=0;tsize[u]=2;}
 for(u=0;u<ntex;u++){fz_active(GL_TEXTURE0+u);glEnable(GL_TEXTURE_2D);
  if(pct(4)){glTexGeni(GL_S,GL_TEXTURE_GEN_MODE,GL_OBJECT_LINEAR);glEnable(GL_TEXTURE_GEN_S);}
  if(pct(4)){glMatrixMode(GL_TEXTURE);glTranslatef(0.25f,0,0);}
  texarr[u]=pct(85);tsize[u]=1+(int)ri(4);if(pct(60))tsize[u]=2;}
 fz_active(GL_TEXTURE0);glMatrixMode(GL_MODELVIEW);
 /* the vertices: a patch in front of the eye, some of it past the planes */
 for(i=0;i<NV;i++){GLfloat x=rf(-4,4),y=rf(-3,3),z=rf(-3,3),w=1.0f;
  if(pct(3))z+=12;
  vf[i][0]=x;vf[i][1]=y;vf[i][2]=z;vf[i][3]=pct(10)?rf(0.5f,2):w;vd[i][0]=x;vd[i][1]=y;vd[i][2]=z;vd[i][3]=1;vsh[i][0]=(GLshort)(x*2);vsh[i][1]=(GLshort)(y*2);vsh[i][2]=(GLshort)(z*2);vsh[i][3]=1;
  nf[i][0]=rf(-1,1);nf[i][1]=rf(-1,1);nf[i][2]=rf(-1,1);if(pct(60)){GLfloat l=(GLfloat)sqrt(nf[i][0]*nf[i][0]+nf[i][1]*nf[i][1]+nf[i][2]*nf[i][2]);if(l>0){nf[i][0]/=l;nf[i][1]/=l;nf[i][2]/=l;}}
  for(j=0;j<3;j++){nb[i][j]=(GLbyte)(nf[i][j]*127);ns[i][j]=(GLshort)(nf[i][j]*32767);}
  for(j=0;j<4;j++){cub[i][j]=(GLubyte)rnd();cf[i][j]=pct(5)?rf(-0.3f,1.4f):rf(0,1);sf[i][j]=rf(0,1);}
  for(u=0;u<2;u++)for(j=0;j<4;j++)tf[u][i][j]=j<2?rf(-2,3):j==2?rf(0,1):pct(90)?1.0f:rf(0.5f,2);}
 /* the arrays */
 vsize=2+(int)ri(3);if(pct(60))vsize=3;
 vkind=pct(85)?0:pct(50)?1:2;
 if(vkind==0){GLsizei vst=pct(50)?0:(GLsizei)sizeof(vf[0]);
  /* four components always from their own rows: read packed, every second vertex would be the rows' unused floats, (0, 0, 0, 0), a
   * position OpenGL gives no meaning (w 0 with nothing to divide), and what is drawn for it is whatever the vertex store held */
  if(vsize==4&&!getenv("VXGL_FUZZ_W0"))vst=(GLsizei)sizeof(vf[0]); /* (VXGL_FUZZ_W0: the packed read all the same, to see what such vertices do) */
  glVertexPointer(vsize,GL_FLOAT,vst,vf);}
 else if(vkind==1)glVertexPointer(vsize,GL_DOUBLE,0,vd);else glVertexPointer(vsize,GL_SHORT,0,vsh);
 glEnableClientState(GL_VERTEX_ARRAY);
 nkind=pct(80)?0:(int)ri(4); /* 0 float, 1 byte, 2 short, 3 no array */
 if(nkind==0)glNormalPointer(GL_FLOAT,pct(50)?(GLsizei)sizeof(nf[0]):3*(GLsizei)sizeof(GLfloat)+8,nf);else if(nkind==1)glNormalPointer(GL_BYTE,(GLsizei)sizeof(nb[0]),nb);else if(nkind==2)glNormalPointer(GL_SHORT,(GLsizei)sizeof(ns[0]),ns);
 if(nkind!=3)glEnableClientState(GL_NORMAL_ARRAY);
 ckind=(int)ri(6); /* 0 none, 1 4 bytes, 2 3 bytes, 3 4 floats, 4 3 floats, 5 4 bytes at a stride */
 if(ckind==1)glColorPointer(4,GL_UNSIGNED_BYTE,(GLsizei)sizeof(cub[0]),cub);else if(ckind==2)glColorPointer(3,GL_UNSIGNED_BYTE,(GLsizei)sizeof(cub[0]),cub);
 else if(ckind==3)glColorPointer(4,GL_FLOAT,(GLsizei)sizeof(cf[0]),cf);else if(ckind==4)glColorPointer(3,GL_FLOAT,(GLsizei)sizeof(cf[0]),cf);else if(ckind==5)glColorPointer(4,GL_UNSIGNED_BYTE,4,cub);
 if(ckind)glEnableClientState(GL_COLOR_ARRAY);
 sec=pct(6);
 if(sec){glEnable(GL_COLOR_SUM);if(fz_secptr&&pct(70)){fz_secptr(3,GL_FLOAT,(GLsizei)sizeof(sf[0]),sf);glEnableClientState(GL_SECONDARY_COLOR_ARRAY);}}
 for(u=0;u<ntex;u++)if(texarr[u]){fz_client(GL_TEXTURE0+u);glTexCoordPointer(tsize[u],GL_FLOAT,(GLsizei)sizeof(tf[u][0]),tf[u]);glEnableClientState(GL_TEXTURE_COORD_ARRAY);}
 fz_client(GL_TEXTURE0);
 if(say)printf("seed %u: lit %d (%d lights, separate %d, two sides %d) colour material %d fog %d flat %d units %d (arrays %d %d, sizes %d %d) vertex size %d kind %d normals %d colours %d secondary %d\n",
  seed,lit,nl,sep,two,cm,fog,flat,ntex,texarr[0],texarr[1],tsize[0],tsize[1],vsize,vkind,nkind,ckind,sec);
 /* the draws */
 ndraw=1+(int)ri(5);
 for(k=0;k<ndraw;k++){GLenum mode=prims[ri(sizeof(prims)/sizeof(prims[0]))];int kind=(int)ri(10),first=(int)ri(12),count=3+(int)ri(60),locked=fz_lock&&pct(30);
  if(first+count>NV)count=NV-first;
  if(say)printf("  draw %d: mode %X kind %d (0-3 arrays, 4-7 elements, 8 begin/end, 9 list) first %d count %d locked %d\n",k,(unsigned)mode,kind,first,count,locked);
  if(k&&pct(40)){col4(c,0,1);glColor4fv(c);}
  if(k&&pct(25)){col4(c,0,1);glMaterialfv(GL_FRONT_AND_BACK,pct(50)?GL_DIFFUSE:GL_AMBIENT,c);}
  if(k&&pct(25))glTranslatef(rf(-0.5f,0.5f),0,rf(-0.5f,0.5f));
  vxgl_fuzz_arm();
  if(locked)fz_lock(0,NV);
  if(kind<4)glDrawArrays(mode,first,count);
  else if(kind<8){int t=(int)ri(3),n=count;
   for(i=0;i<n;i++){int v=first+(int)ri((uint32_t)count);if(pct(70))v=first+(i%count);ixb[i]=(GLubyte)v;ixs[i]=(GLushort)v;ixi[i]=(GLuint)v;}
   if(t==0)glDrawElements(mode,n,GL_UNSIGNED_BYTE,ixb);else if(t==1)glDrawElements(mode,n,GL_UNSIGNED_SHORT,ixs);else glDrawElements(mode,n,GL_UNSIGNED_INT,ixi);
   if(locked&&pct(50)){n=n>12?12:n;glDrawElements(mode,n,GL_UNSIGNED_SHORT,ixs);}} /* a second draw from the same lock */
  else if(kind==8){glBegin(mode); /* glBegin / glEnd with what the arrays would give */
   for(i=first;i<first+count&&i<first+24;i++){if(nkind!=3)glNormal3fv(nf[i]);if(ckind==1||ckind==5)glColor4ubv(cub[i]);else if(ckind)glColor3fv(cf[i]);
    if(ntex)glTexCoord2fv(tf[0][i]);
    if(vsize==2)glVertex2fv(vf[i]);else if(vsize==3)glVertex3fv(vf[i]);else glVertex4fv(vf[i]);}
   glEnd();}
  else{const int make=!fz_lists; /* a display list: compiled in the case's first run, called in each (the same nodes in the runs compared:
    * a list compiled again lies elsewhere in Mesa's vertex store and is cut in two where the store ends) */
   if(make){fz_list[fz_nlist]=glGenLists(1);glNewList(fz_list[fz_nlist],GL_COMPILE);glBegin(mode);}
   for(i=first;i<first+count&&i<first+24;i++){const int col=ckind&&pct(50);
    if(make){if(nkind!=3)glNormal3fv(nf[i]);if(col)glColor3fv(cf[i]);if(ntex)glTexCoord2fv(tf[0][i]);glVertex3fv(vf[i]);}}
   if(make){glEnd();glEndList();}
   glCallList(fz_list[fz_nlist++]);}
  if(locked)fz_unlock();}
 glFlush();
 /* the materials left behind */
 {static const GLenum pn[]={GL_AMBIENT,GL_DIFFUSE,GL_SPECULAR,GL_EMISSION};GLenum f2[2]={GL_FRONT,GL_BACK};
  for(i=0;i<2;i++)for(j=0;j<4;j++){GLfloat m[4];const GLubyte *b=(const GLubyte*)m;glGetMaterialfv(f2[i],pn[j],m);for(k=0;k<16;k++)h=(h^b[k])*16777619U;}}
 return h;
}
