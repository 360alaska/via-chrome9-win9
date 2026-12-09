/* .816: no longer built as VXFUSE.EXE (ACCEL_OPENGL_FUSE gone); gl/host/vxgl_fusetool.c includes these scenes for the host check */
/* vx_fuse_test.c: VXFUSE.EXE, the board test of build .802's OpenGL changes.
 *
 * .802: ACCEL_OPENGL_FUSE (gl/vxgl_fuse.c), the ICD's fused vertex stage: a draw of vertex arrays (glDrawElements, glDrawArrays, with or
 * without glLockArraysEXT) or of glBegin/glEnd that the SSE pass leaves is lit, fogged and written into the vertex store by one SSE2
 * kernel in place of Mesa's lighting, fog and emit stages (the compiler's x87). 3 (the default) lit and unlit draws, 1 lit only, 2 unlit
 * only, 0 off: Mesa's stages as in .801.
 *
 * The program runs itself four times (off, on, off again, on again: the ICD reads an ACCEL_OPENGL_* key from an environment variable
 * of the same name first), each child drawing the scenes below for the given number of frames three times and writing the last
 * picture of each; the parent prints each scene's time a frame both ways, the pixels that differ between off and on (a channel one or
 * two steps apart is the x87's rounding against SSE2's, in the colour and in the fog factor; more is a fault), and what the stage took
 * (VXGL_FuseStats).
 *
 * Scenes (a field of 400 small meshes, each under its own glLoadMatrixf, 49 vertices and 72 triangles: the shape of a city or harbour
 * scene from vertex arrays): 0 lit, one directional light, fog, a texture, glDrawElements; 1 the same with a colour array under
 * GL_COLOR_MATERIAL; 2 with a second, positional light; 3 unlit, coloured; 4 lit, strips by glDrawArrays; 5 lit, two draws from each
 * glLockArraysEXT; 6 separate specular colour and a spotlight.
 *
 * Then five checks of faults .802 ends, each drawn by every child:
 *   black   a lit quad whose normals are 4 long, shininess 128, specular material 0: .801 made such vertices black (a power past a
 *           float's range times 0)
 *   2side   a fogged strip under two-sided lighting, all its triangles back-facing, against the same triangles drawn apart: .801
 *           wrote the stack's contents over the shared vertices' fog
 *   list    display lists of long blended strips, one of them cut where Mesa's vertex store ends: .801 drew a triangle twice there
 *   fog2    a fogged, lit quad from two-component vertices against the same with z 0 given: .801 took the next vertex's x for z
 *   one     the host test's case 149636: under one glLockArraysEXT, a lit draw that names one vertex, then a draw of many: .801's
 *           VXGL.DLL ended the program there ("Assertion Failed")
 *
 * Last, the host test's random states (gl/host/vxgl_fuzz.c: lighting of every kind, materials, fog, texture units, arrays of every type
 * and stride, indexed, locked, glBegin/glEnd, display lists), cases 1 to 100, drawn by the first off and the first on run and their
 * pictures compared.
 *
 * VXFUSE [frames] [cases]   (60 frames and 100 cases by default; 0 cases leaves the random states out); the report is printed and
 * written to VXFUSE.TXT. */
#ifdef VXFUSE_HOST /* gl/host/vxgl_fusetool.c: the scenes and the checks on the host's model of the engine (tests/gl_host.py) */
#include "GL/gl.h"
#undef APIENTRY
#define APIENTRY
#else
#include <windows.h>
#include <GL/gl.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdint.h>

#define W 320
#define H 240
#define NCFG 4
#define NSCENE 7
#define NCHECK 5
#define G 7
#define NOBJ 400
#ifndef GL_LIGHT_MODEL_COLOR_CONTROL
#define GL_LIGHT_MODEL_COLOR_CONTROL 0x81F8
#define GL_SEPARATE_SPECULAR_COLOR 0x81FA
#define GL_SINGLE_COLOR 0x81F9
#endif
#ifndef VXFUSE_HOST
typedef unsigned long (__stdcall *stat_fn)(unsigned long *,unsigned long);
#endif
typedef void (APIENTRY *lock_fn)(GLint,GLsizei);
typedef void (APIENTRY *unlock_fn)(void);
static const struct {const char *name,*val;} cfg[NCFG]={{"off","0"},{"on","3"},{"off again","0"},{"on again","3"}};
static const char *scene_name[NSCENE]={"lit, fog, texture","lit, colour array","two lights","unlit, coloured","lit strips, glDrawArrays","lit, locked arrays","separate specular, spot"};
static const char *check_name[NCHECK]={"black","2side","list","fog2","one"};
static lock_fn lock_arrays;static unlock_fn unlock_arrays;
/* the host test's random states and draws (gl/host/vxgl_fuzz.c: a case is made from its seed alone), drawn here on the board */
#ifdef VXFUSE_HOST
extern void vxgl_fuzz_init(void *(*gp)(const char*));extern void vxgl_fuzz_reset(void);extern void vxgl_fuzz_lists(int what);extern uint32_t vxgl_fuzz_case(uint32_t seed,int say);
#else
#define FZ_BOARD
#include "../gl/host/vxgl_fuzz.c"
#endif
#ifndef VXFUSE_HOST
static FILE *logf;static HDC dc;static HWND win;
static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){return DefWindowProcA(h,m,w,l);}
static double now_ms(void){static LARGE_INTEGER f;LARGE_INTEGER t;if(!f.QuadPart)QueryPerformanceFrequency(&f);QueryPerformanceCounter(&t);return (double)t.QuadPart*1000.0/(double)f.QuadPart;}
#endif

/* ------------------------------------------------------------------ the field of meshes */
static GLfloat gv[G*G][3],gn[G*G][3],gt[G*G][2];static GLubyte gc[G*G][4];static GLushort gi[(G-1)*(G-1)*6];
static GLfloat sv[(G-1)*2*G][3],sn[(G-1)*2*G][3],st[(G-1)*2*G][2]; /* the same mesh as a strip a row */
static float hgt(float x,float z){return 0.15f*(float)sin(x*6.0)*(float)cos(z*5.0);}
static void mesh_init(void) {
 int x,y,n=0,k;
 for(y=0;y<G;y++)for(x=0;x<G;x++){float fx=(float)x/(G-1)-0.5f,fz=(float)y/(G-1)-0.5f,dx,dz,l;k=y*G+x;
  gv[k][0]=fx;gv[k][1]=hgt(fx,fz);gv[k][2]=fz;
  dx=(hgt(fx+0.01f,fz)-hgt(fx-0.01f,fz))/0.02f;dz=(hgt(fx,fz+0.01f)-hgt(fx,fz-0.01f))/0.02f;l=(float)sqrt(dx*dx+1.0+dz*dz);
  gn[k][0]=-dx/l;gn[k][1]=1.0f/l;gn[k][2]=-dz/l;gt[k][0]=2.0f*x/(G-1);gt[k][1]=2.0f*y/(G-1);
  gc[k][0]=(GLubyte)(120+(x*37)%130);gc[k][1]=(GLubyte)(110+(y*53)%140);gc[k][2]=(GLubyte)(90+((x+y)*29)%160);gc[k][3]=255;}
 for(y=0;y<G-1;y++)for(x=0;x<G-1;x++){GLushort a=(GLushort)(y*G+x),b=(GLushort)(a+1),c=(GLushort)(a+G),d=(GLushort)(c+1);
  gi[n++]=a;gi[n++]=c;gi[n++]=b;gi[n++]=b;gi[n++]=c;gi[n++]=d;}
 for(y=0,n=0;y<G-1;y++)for(x=0;x<G;x++){int r;for(r=0;r<2;r++,n++){k=(y+r)*G+x;memcpy(sv[n],gv[k],sizeof(sv[n]));memcpy(sn[n],gn[k],sizeof(sn[n]));memcpy(st[n],gt[k],sizeof(st[n]));}}
}
static void reset_state(void) {
 static const GLfloat white[4]={1,1,1,1},black[4]={0,0,0,1},amb[4]={0.2f,0.2f,0.2f,1},mdif[4]={0.8f,0.8f,0.8f,1},mamb[4]={0.2f,0.2f,0.2f,1};int i;
 glDisable(GL_LIGHTING);glDisable(GL_FOG);glDisable(GL_TEXTURE_2D);glDisable(GL_COLOR_MATERIAL);glDisable(GL_BLEND);glDisable(GL_CULL_FACE);glDisable(GL_NORMALIZE);glEnable(GL_DEPTH_TEST);
 for(i=0;i<3;i++)glDisable(GL_LIGHT0+i);
 glDisableClientState(GL_VERTEX_ARRAY);glDisableClientState(GL_NORMAL_ARRAY);glDisableClientState(GL_COLOR_ARRAY);glDisableClientState(GL_TEXTURE_COORD_ARRAY);
 glLightModeli(GL_LIGHT_MODEL_TWO_SIDE,0);glLightModeli(GL_LIGHT_MODEL_LOCAL_VIEWER,0);glLightModeli(GL_LIGHT_MODEL_COLOR_CONTROL,GL_SINGLE_COLOR);glLightModelfv(GL_LIGHT_MODEL_AMBIENT,amb);
 glMaterialfv(GL_FRONT_AND_BACK,GL_AMBIENT,mamb);glMaterialfv(GL_FRONT_AND_BACK,GL_DIFFUSE,mdif);glMaterialfv(GL_FRONT_AND_BACK,GL_SPECULAR,black);glMaterialfv(GL_FRONT_AND_BACK,GL_EMISSION,black);
 glMaterialf(GL_FRONT_AND_BACK,GL_SHININESS,0);glColor4fv(white);glNormal3f(0,0,1);glShadeModel(GL_SMOOTH);glFrontFace(GL_CCW);glDepthFunc(GL_LESS);
 glMatrixMode(GL_PROJECTION);glLoadIdentity();glMatrixMode(GL_MODELVIEW);glLoadIdentity();glViewport(0,0,W,H);glClearColor(0.25f,0.35f,0.45f,1);
}
static void flat_view(void) {reset_state();glDisable(GL_DEPTH_TEST);glMatrixMode(GL_PROJECTION);glOrtho(0,W,0,H,-1,1);glMatrixMode(GL_MODELVIEW);glClearColor(0,0,0,1);}
static void scene(int s,int f) {
 static const GLfloat fogc[4]={0.25f,0.35f,0.45f,1},dir0[4]={0.4f,1.0f,0.5f,0},white[4]={1,1,1,1},warm[4]={1.0f,0.8f,0.5f,1},pos1[4]={0,2.5f,-14,1},spec[4]={0.6f,0.6f,0.6f,1},sdir[3]={0,-1,0};
 const float ca=(float)cos(0.45),sa=(float)sin(0.45);int i;
 reset_state();glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
 glMatrixMode(GL_PROJECTION);glFrustum(-0.5,0.5,-0.375,0.375,1.0,60.0);glMatrixMode(GL_MODELVIEW);
 glEnable(GL_TEXTURE_2D);glEnable(GL_FOG);glFogi(GL_FOG_MODE,GL_LINEAR);glFogf(GL_FOG_START,6);glFogf(GL_FOG_END,34);glFogfv(GL_FOG_COLOR,fogc);
 if(s!=3){glEnable(GL_LIGHTING);glEnable(GL_LIGHT0);glLightfv(GL_LIGHT0,GL_POSITION,dir0);glLightfv(GL_LIGHT0,GL_DIFFUSE,white);glLightfv(GL_LIGHT0,GL_SPECULAR,white);}
 if(s==2||s==6){glEnable(GL_LIGHT1);glLightfv(GL_LIGHT1,GL_POSITION,pos1);glLightfv(GL_LIGHT1,GL_DIFFUSE,warm);glLightfv(GL_LIGHT1,GL_SPECULAR,warm);glLightf(GL_LIGHT1,GL_LINEAR_ATTENUATION,0.05f);
  glLightf(GL_LIGHT1,GL_SPOT_CUTOFF,s==6?50.0f:180.0f);glLightf(GL_LIGHT1,GL_SPOT_EXPONENT,s==6?4.0f:0.0f);glLightfv(GL_LIGHT1,GL_SPOT_DIRECTION,sdir);}
 if(s==6){glLightModeli(GL_LIGHT_MODEL_COLOR_CONTROL,GL_SEPARATE_SPECULAR_COLOR);glMaterialfv(GL_FRONT_AND_BACK,GL_SPECULAR,spec);glMaterialf(GL_FRONT_AND_BACK,GL_SHININESS,32);}
 if(s==1||s==3){glEnableClientState(GL_COLOR_ARRAY);glColorPointer(4,GL_UNSIGNED_BYTE,0,gc);if(s==1){glColorMaterial(GL_FRONT_AND_BACK,GL_AMBIENT_AND_DIFFUSE);glEnable(GL_COLOR_MATERIAL);}}
 glEnableClientState(GL_VERTEX_ARRAY);glEnableClientState(GL_TEXTURE_COORD_ARRAY);if(s!=3)glEnableClientState(GL_NORMAL_ARRAY);
 if(s==4){glVertexPointer(3,GL_FLOAT,0,sv);glNormalPointer(GL_FLOAT,0,sn);glTexCoordPointer(2,GL_FLOAT,0,st);}
 else{glVertexPointer(3,GL_FLOAT,0,gv);glNormalPointer(GL_FLOAT,0,gn);glTexCoordPointer(2,GL_FLOAT,0,gt);}
 for(i=0;i<NOBJ;i++){GLfloat m[16];const float a=(float)i*0.37f+(float)f*0.02f,c=(float)cos(a),sn_=(float)sin(a),ox=((float)(i%20)-9.5f)*1.25f,oz=-4.0f-(float)(i/20)*1.25f,sc=1.1f;
  /* view (down by 0.45 rad, back and up) times model (turned about y at its place): the application's own matrix, as glLoadMatrixf takes it */
  const float tx=ox,ty=-3.0f,tz=oz;
  m[0]=sc*c;m[1]=sc*sn_*sa;m[2]=-sc*sn_*ca;m[3]=0;
  m[4]=0;m[5]=sc*ca;m[6]=sc*sa;m[7]=0;
  m[8]=sc*sn_;m[9]=-sc*c*sa;m[10]=sc*c*ca;m[11]=0;
  m[12]=tx;m[13]=ty*ca-tz*sa;m[14]=ty*sa+tz*ca;m[15]=1;
  glLoadMatrixf(m);
  if(s==4){int r;for(r=0;r<G-1;r++)glDrawArrays(GL_TRIANGLE_STRIP,r*2*G,2*G);}
  else if(s==5&&lock_arrays){lock_arrays(0,G*G);glDrawElements(GL_TRIANGLES,(G-1)*(G-1)*3,GL_UNSIGNED_SHORT,gi);glDrawElements(GL_TRIANGLES,(G-1)*(G-1)*3,GL_UNSIGNED_SHORT,gi+(G-1)*(G-1)*3);unlock_arrays();}
  else glDrawElements(GL_TRIANGLES,(G-1)*(G-1)*6,GL_UNSIGNED_SHORT,gi);}
}

/* ------------------------------------------------------------------ the checks: each returns its count (0 passes) */
static GLubyte img_a[W*H*4],img_b[W*H*4];
static long differ(const GLubyte *a,const GLubyte *b,int tol) {long n=0;int i;for(i=0;i<W*H;i++)if(abs(a[i*4]-b[i*4])>tol||abs(a[i*4+1]-b[i*4+1])>tol||abs(a[i*4+2]-b[i*4+2])>tol)n++;return n;}
static long check_black(void) { /* black pixels inside a lit quad whose normals are 4 long (array, then glBegin) */
 static const GLfloat v[4][3]={{40,40,0},{280,40,0},{40,200,0},{280,200,0}},n[4][3]={{0,0,4},{0,0,4},{0,0,4},{0,0,4}},dir[4]={0,0,1,0},white[4]={1,1,1,1};long bad=0;int pass,x,y;
 for(pass=0;pass<2;pass++){flat_view();glEnable(GL_LIGHTING);glEnable(GL_LIGHT0);glLightfv(GL_LIGHT0,GL_POSITION,dir);glLightfv(GL_LIGHT0,GL_SPECULAR,white);glMaterialf(GL_FRONT_AND_BACK,GL_SHININESS,128);
  glClear(GL_COLOR_BUFFER_BIT);
  if(!pass){glEnableClientState(GL_VERTEX_ARRAY);glEnableClientState(GL_NORMAL_ARRAY);glVertexPointer(3,GL_FLOAT,0,v);glNormalPointer(GL_FLOAT,0,n);glDrawArrays(GL_TRIANGLE_STRIP,0,4);}
  else{int k;glBegin(GL_TRIANGLE_STRIP);for(k=0;k<4;k++){glNormal3fv(n[k]);glVertex3fv(v[k]);}glEnd();}
  glFinish();glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,img_a);
  for(y=60;y<180;y++)for(x=60;x<260;x++)if(!(img_a[(y*W+x)*4]|img_a[(y*W+x)*4+1]|img_a[(y*W+x)*4+2]))bad++;}
 return bad;
}
static long check_2side(void) { /* a fogged two-sided strip of back-facing triangles against its triangles drawn apart */
 static GLfloat v[12][3],n[12][3],tv[30][3],tn[30][3];static const GLfloat dir[4]={0.3f,0.2f,1,0},fogc[4]={0.9f,0.2f,0.1f,1};int k,pass;
 for(k=0;k<12;k++){v[k][0]=20.0f+(float)(k/2)*56.0f;v[k][1]=(k&1)?200.0f:40.0f;v[k][2]=-0.9f+(float)k*0.16f;n[k][0]=0.3f*(float)sin(k*0.9);n[k][1]=0.2f*(float)cos(k*0.7);n[k][2]=1;}
 for(k=0;k<10;k++){int j;for(j=0;j<3;j++){const int q=(k&1)?(j==0?k+1:j==1?k:k+2):k+j; /* the strip's winding kept */
   memcpy(tv[k*3+j],v[q],sizeof(v[0]));memcpy(tn[k*3+j],n[q],sizeof(n[0]));}}
 for(pass=0;pass<2;pass++){flat_view();glEnable(GL_LIGHTING);glEnable(GL_LIGHT0);glLightfv(GL_LIGHT0,GL_POSITION,dir);glLightModeli(GL_LIGHT_MODEL_TWO_SIDE,1);glEnable(GL_NORMALIZE);
  glEnable(GL_FOG);glFogi(GL_FOG_MODE,GL_LINEAR);glFogf(GL_FOG_START,-1);glFogf(GL_FOG_END,1);glFogfv(GL_FOG_COLOR,fogc); /* (the strip runs clockwise: back-facing) */
  glClear(GL_COLOR_BUFFER_BIT);glEnableClientState(GL_VERTEX_ARRAY);glEnableClientState(GL_NORMAL_ARRAY);
  if(!pass){glVertexPointer(3,GL_FLOAT,0,v);glNormalPointer(GL_FLOAT,0,n);glDrawArrays(GL_TRIANGLE_STRIP,0,12);}
  else{glVertexPointer(3,GL_FLOAT,0,tv);glNormalPointer(GL_FLOAT,0,tn);glDrawArrays(GL_TRIANGLES,0,30);}
  glFinish();glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,pass?img_b:img_a);}
 return differ(img_a,img_b,1);
}
static long check_list(void) { /* pixels blended twice in display lists of long strips (three lengths, so that one list is cut at an odd vertex) */
 static const int len[3]={199,201,203};long bad=0;int set,r,k,i;
 for(set=0;set<3;set++){GLuint base=glGenLists(14);
  for(r=0;r<14;r++){glNewList(base+r,GL_COMPILE);glBegin(GL_TRIANGLE_STRIP);
   for(k=0;k<len[set];k++)glVertex3f(4.0f+(float)(k/2)*(312.0f/(float)(len[set]/2)),(float)(4+r*16)+((k&1)?12.0f:0.0f),0);
   glEnd();glEndList();}
  flat_view();glEnable(GL_BLEND);glBlendFunc(GL_ONE,GL_ONE);glColor3f(0.5f,0.5f,0.5f);glClear(GL_COLOR_BUFFER_BIT);
  for(r=0;r<14;r++)glCallList(base+r);
  glFinish();glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,img_a);
  for(i=0;i<W*H;i++)if(img_a[i*4]>200)bad++;
  glDeleteLists(base,14);}
 return bad;
}
static long check_fog2(void) { /* a fogged, lit quad from two-component vertices against the same with z given as 0 */
 static const GLfloat v2[4][2]={{40,40},{280,40},{40,200},{280,200}},v3[4][3]={{40,40,0},{280,40,0},{40,200,0},{280,200,0}},pos[4]={160,120,300,1},fogc[4]={0.1f,0.9f,0.2f,1};int pass;
 for(pass=0;pass<2;pass++){flat_view();glEnable(GL_LIGHTING);glEnable(GL_LIGHT0);glLightfv(GL_LIGHT0,GL_POSITION,pos);glLightModeli(GL_LIGHT_MODEL_LOCAL_VIEWER,1);
  glEnable(GL_FOG);glFogi(GL_FOG_MODE,GL_LINEAR);glFogf(GL_FOG_START,0);glFogf(GL_FOG_END,600);glFogfv(GL_FOG_COLOR,fogc);
  glClear(GL_COLOR_BUFFER_BIT);glEnableClientState(GL_VERTEX_ARRAY);
  if(!pass)glVertexPointer(2,GL_FLOAT,0,v2);else glVertexPointer(3,GL_FLOAT,0,v3);
  glDrawArrays(GL_TRIANGLE_STRIP,0,4);
  glFinish();glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,pass?img_b:img_a);}
 return differ(img_a,img_b,1);
}
/* Random states: fuzz_ok when the ICD has the entry points the cases use. A case drawn: the state reset, its lists compiled, drawn, deleted. */
static int fuzz_ok;
static void fuzz_init(void *(*gp)(const char*)) {fuzz_ok=gp("glActiveTextureARB")&&gp("glClientActiveTextureARB");if(fuzz_ok)vxgl_fuzz_init(gp);}
static void fuzz_draw(uint32_t seed) {vxgl_fuzz_reset();vxgl_fuzz_lists(0);(void)vxgl_fuzz_case(seed,0);glFinish();vxgl_fuzz_lists(2);}
/* the case's picture as 64 x 48 cells (each the mean of 5 x 5 pixels: a channel a step or two apart between the x87 and SSE2 stays one) */
#define CW 64
#define CH 48
static void cells_read(GLubyte *cells) {
 int cx,cy,x,y,ch;
 glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,img_a);
 for(cy=0;cy<CH;cy++)for(cx=0;cx<CW;cx++)for(ch=0;ch<3;ch++){int sum=0;for(y=0;y<5;y++)for(x=0;x<5;x++)sum+=img_a[((cy*5+y)*W+cx*5+x)*4+ch];cells[(cy*CW+cx)*3+ch]=(GLubyte)((sum+12)/25);}
}
static void fuzz_picture(uint32_t seed,GLubyte *cells) {fuzz_draw(seed);cells_read(cells);}
static long check_one(void) { /* the host test's case 149636: three indexed draws, then two from one glLockArraysEXT whose first names a single vertex.
 * The lit colour of a one-vertex draw has stride 0, the emit is chosen for it, and the next draw's colours have stride 16 with no state
 * validated between: .801's VXGL.DLL stopped there ("Assertion Failed"). 0 when the case is drawn; -1 without the entry points. */
 if(!fuzz_ok)return -1;
 fuzz_draw(149636U);
 return 0;
}
static void tex_init(void) {
 static GLubyte tex[64*64*3];int i;
 for(i=0;i<64*64;i++){const int on=((i>>3)^(i>>9))&1;tex[i*3]=(GLubyte)(on?255:150);tex[i*3+1]=(GLubyte)(on?255:170);tex[i*3+2]=(GLubyte)(on?255:190);}
 glPixelStorei(GL_UNPACK_ALIGNMENT,1);glPixelStorei(GL_PACK_ALIGNMENT,1);
 glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,64,64,0,GL_RGB,GL_UNSIGNED_BYTE,tex);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
}
#ifdef VXFUSE_HOST
void vxfuse_host_init(void *(*gp)(const char*)) {lock_arrays=(lock_fn)gp("glLockArraysEXT");unlock_arrays=(unlock_fn)gp("glUnlockArraysEXT");if(!unlock_arrays)lock_arrays=0;mesh_init();tex_init();}
void vxfuse_host_fuzz_init(void *(*gp)(const char*)) {fuzz_init(gp);} /* after the scenes: the cases bind their own textures */
/* a case's picture with the stage off, then on (*sw is the ICD's switch), from the same compiled lists: the board's two runs are two
 * processes that compile them at the same place in Mesa's vertex store, the host's one process would not (a list cut in two where the
 * store ends is other triangles of the same polygon) */
void vxfuse_host_fuzz(uint32_t seed,GLubyte *off,GLubyte *on,int *sw) {
 *sw=0;vxgl_fuzz_reset();vxgl_fuzz_lists(0);(void)vxgl_fuzz_case(seed,0);glFinish();cells_read(off);
 *sw=3;vxgl_fuzz_reset();vxgl_fuzz_lists(1);(void)vxgl_fuzz_case(seed,0);glFinish();cells_read(on);
 vxgl_fuzz_lists(2);
}
void vxfuse_host_scene(int s,GLubyte *img) {scene(s,7);glFinish();glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,img);}
long vxfuse_host_check(int k) {return k==0?check_black():k==1?check_2side():k==2?check_list():k==3?check_fog2():check_one();}
#else
/* ------------------------------------------------------------------ one configuration (a child process) */
static void *fz_gp(const char *n) {return (void*)wglGetProcAddress(n);}
static int child(int ci,int frames,int cases) {
 WNDCLASSA wc;HGLRC rc;PIXELFORMATDESCRIPTOR p;int pf=0,s,i,n,run;RECT r;stat_fn stats;unsigned long o[8];char fn[32];FILE *fo;
 memset(&wc,0,sizeof(wc));wc.lpfnWndProc=proc;wc.hInstance=GetModuleHandleA(0);wc.lpszClassName="VXFUSE";wc.style=CS_OWNDC;RegisterClassA(&wc);
 r.left=0;r.top=0;r.right=W;r.bottom=H;AdjustWindowRect(&r,WS_OVERLAPPEDWINDOW,FALSE);
 win=CreateWindowA("VXFUSE",cfg[ci].name,WS_OVERLAPPEDWINDOW|WS_VISIBLE,60,60,r.right-r.left,r.bottom-r.top,0,0,wc.hInstance,0);
 if(!win){fprintf(logf,"X %d no window\n",ci);return 1;}
 dc=GetDC(win);n=DescribePixelFormat(dc,1,sizeof(p),&p);
 for(i=1;i<=n&&!pf;i++){DescribePixelFormat(dc,i,sizeof(p),&p);if((p.dwFlags&PFD_SUPPORT_OPENGL)&&(p.dwFlags&PFD_DOUBLEBUFFER)&&!(p.dwFlags&PFD_GENERIC_FORMAT)&&p.cDepthBits>=16)pf=i;}
 if(!pf){fprintf(logf,"X %d no ICD pixel format\n",ci);return 1;}
 DescribePixelFormat(dc,pf,sizeof(p),&p);if(!SetPixelFormat(dc,pf,&p)){fprintf(logf,"X %d SetPixelFormat failed\n",ci);return 1;}
 rc=wglCreateContext(dc);if(!rc||!wglMakeCurrent(dc,rc)){fprintf(logf,"X %d no context\n",ci);return 1;}
 {PROC si_=wglGetProcAddress("wglSwapIntervalEXT");if(si_)((BOOL (WINAPI*)(int))si_)(0);} /* .883: interval 0 for our own timings (the ICD's default is adaptive now: CRITIQUE_882_RESULTS A5) */
 stats=(stat_fn)GetProcAddress(GetModuleHandleA("VXGL.DLL"),"VXGL_FuseStats");
 fprintf(logf,"S %d %ld\n",ci,stats?(long)stats(0,1):-1L); /* ACCEL_OPENGL_FUSE as the ICD has it (-1: a VXGL.DLL before .802) */
 lock_arrays=(lock_fn)wglGetProcAddress("glLockArraysEXT");unlock_arrays=(unlock_fn)wglGetProcAddress("glUnlockArraysEXT");if(!unlock_arrays)lock_arrays=0;
 mesh_init();tex_init();
 for(s=0;s<NSCENE;s++){double ms[3];int f;MSG m;
  while(PeekMessageA(&m,0,0,0,PM_REMOVE))DispatchMessageA(&m);
  scene(s,0);SwapBuffers(dc);glFinish(); /* the textures, programs and tables made before the clock starts */
  if(stats)stats(0,1);
  for(run=0;run<3;run++){double t0=now_ms();for(f=0;f<frames;f++){scene(s,f);SwapBuffers(dc);}glFinish();ms[run]=(now_ms()-t0)/(double)frames;}
  memset(o,0,sizeof(o));if(stats)stats(o,1);
  fprintf(logf,"T %d %d %.3f %.3f %.3f %lu %lu %lu %lu %lX %lu\n",ci,s,ms[0],ms[1],ms[2],o[0],o[1],o[2],o[3],o[4],o[5]);fflush(logf);
  scene(s,7);glFinish();glReadBuffer(GL_BACK);glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,img_a);
  sprintf(fn,"VXFU%d%d.RAW",ci,s);fo=fopen(fn,"wb");if(fo){fwrite(img_a,1,sizeof(img_a),fo);fclose(fo);}
  SwapBuffers(dc);}
 glReadBuffer(GL_BACK);
 fprintf(logf,"C %d 0 %ld\n",ci,check_black());fflush(logf);
 fprintf(logf,"C %d 1 %ld\n",ci,check_2side());fflush(logf);
 fprintf(logf,"C %d 2 %ld\n",ci,check_list());fflush(logf);
 fprintf(logf,"C %d 3 %ld\n",ci,check_fog2());fflush(logf);
 fuzz_init(fz_gp); /* from here the cases' own textures and state */
 fprintf(logf,"B %d\n",ci);fflush(logf); /* the next check ended the program in .801: the line after it tells */
 fprintf(logf,"C %d 4 %ld\n",ci,check_one());fflush(logf);
 if(fuzz_ok&&cases>0){static GLubyte cells[CW*CH*3];sprintf(fn,"VXFZ%d.RAW",ci);fo=fopen(fn,"wb");
  for(i=0;i<cases&&fo;i++){fprintf(logf,"F %d %d\n",ci,i+1);fflush(logf);fuzz_picture((uint32_t)(i+1),cells);fwrite(cells,1,sizeof(cells),fo);
   if(!(i&7))SwapBuffers(dc);}
  if(fo)fclose(fo);
  fprintf(logf,"G %d %d\n",ci,i);fflush(logf);}
 wglMakeCurrent(0,0);wglDeleteContext(rc);ReleaseDC(win,dc);DestroyWindow(win);
 fprintf(logf,"E %d\n",ci);
 return 0;
}

/* ------------------------------------------------------------------ the parent */
static int dcmp(const void *a,const void *b){const double x=*(const double*)a,y=*(const double*)b;return x<y?-1:x>y;}
static int load(int ci,int s,GLubyte *d) {char fn[32];FILE *f;size_t n;sprintf(fn,"VXFU%d%d.RAW",ci,s);f=fopen(fn,"rb");if(!f)return 0;n=fread(d,1,W*H*4,f);fclose(f);return n==W*H*4;}
int main(int argc,char **argv) {
 static double ms[NCFG][NSCENE];static unsigned long st[NCFG][NSCENE][6];static int have[NCFG][NSCENE],began[NCFG],ended[NCFG],have_c[NCFG][NCHECK];static long sw[NCFG],chk[NCFG][NCHECK];
 static int fz_at[NCFG],fz_n[NCFG];int frames=60,cases=100,ci,s,k,bad=0;char self[MAX_PATH],line[256];FILE *out,*l;long fz_apart=-1,fz_worst=0,fz_seed=0,fz_cmp=0;
 if(argc>2&&!strcmp(argv[1],"/child")){ci=atoi(argv[2]);if(argc>3)frames=atoi(argv[3]);if(argc>4)cases=atoi(argv[4]);logf=fopen("VXFUSE.LOG","a");if(!logf)return 1;s=child(ci,frames,cases);fclose(logf);return s;}
 if(argc>1)frames=atoi(argv[1]);if(frames<5)frames=5;
 if(argc>2)cases=atoi(argv[2]);if(cases<0)cases=0;if(cases>2000)cases=2000;
 remove("VXFUSE.LOG");GetModuleFileNameA(0,self,sizeof(self));
 for(ci=0;ci<NCFG;ci++){char cmd[MAX_PATH+40];STARTUPINFOA si;PROCESS_INFORMATION pi;
  SetEnvironmentVariableA("ACCEL_OPENGL_FUSE",cfg[ci].val);SetEnvironmentVariableA("ACCEL_OPENGL_SWAPINTERVAL","0");
  SetEnvironmentVariableA("VXGL_LOG","0");SetEnvironmentVariableA("VXGL_FRAMELOG","0"); /* the ICD's own logging off for the timing */
  sprintf(cmd,"\"%s\" /child %d %d %d",self,ci,frames,ci<2?cases:0);memset(&si,0,sizeof(si));si.cb=sizeof(si);sw[ci]=-2;
  if(CreateProcessA(0,cmd,0,0,FALSE,0,0,0,&si,&pi)){WaitForSingleObject(pi.hProcess,INFINITE);CloseHandle(pi.hProcess);CloseHandle(pi.hThread);}}
 l=fopen("VXFUSE.LOG","r");
 if(l){while(fgets(line,sizeof(line),l)){int a,b;double r[3];unsigned long x[6];long v;
   if(sscanf(line,"T %d %d %lf %lf %lf %lu %lu %lu %lu %lX %lu",&a,&b,&r[0],&r[1],&r[2],&x[0],&x[1],&x[2],&x[3],&x[4],&x[5])==11&&a>=0&&a<NCFG&&b>=0&&b<NSCENE){
    qsort(r,3,sizeof(r[0]),dcmp);ms[a][b]=r[1];for(k=0;k<6;k++)st[a][b][k]=x[k];have[a][b]=1;}
   else if(sscanf(line,"C %d %d %ld",&a,&b,&v)==3&&a>=0&&a<NCFG&&b>=0&&b<NCHECK){chk[a][b]=v;have_c[a][b]=1;}
   else if(sscanf(line,"S %d %ld",&a,&v)==2&&a>=0&&a<NCFG)sw[a]=v;
   else if(sscanf(line,"B %d",&a)==1&&a>=0&&a<NCFG)began[a]=1;
   else if(sscanf(line,"F %d %d",&a,&b)==2&&a>=0&&a<NCFG)fz_at[a]=b;
   else if(sscanf(line,"G %d %d",&a,&b)==2&&a>=0&&a<NCFG){fz_n[a]=b;fz_at[a]=0;}
   else if(sscanf(line,"E %d",&a)==1&&a>=0&&a<NCFG)ended[a]=1;
   else if(line[0]=='X')fputs(line,stdout);}
  fclose(l);}
 {FILE *fa=fopen("VXFZ0.RAW","rb"),*fb=fopen("VXFZ1.RAW","rb"); /* the random states' pictures, off against on, cell by cell */
  if(fa&&fb){static GLubyte ca[CW*CH*3],cb[CW*CH*3];long n=0;fz_apart=0;
   while(fread(ca,1,sizeof(ca),fa)==sizeof(ca)&&fread(cb,1,sizeof(cb),fb)==sizeof(cb)){long worst=0;int i;n++;
    for(i=0;i<CW*CH*3;i++){const long d=labs((long)ca[i]-(long)cb[i]);if(d>worst)worst=d;}
    if(worst>3)fz_apart++;
    if(worst>fz_worst){fz_worst=worst;fz_seed=n;}}
   fz_cmp=n;}
  if(fa)fclose(fa);if(fb)fclose(fb);}
 out=fopen("VXFUSE.TXT","w");
 {FILE *dst[2];int d;dst[0]=stdout;dst[1]=out;
  for(d=0;d<2;d++){FILE *o=dst[d];if(!o)continue;
   fprintf(o,"VXFUSE (.802): the OpenGL fused vertex stage, %d frames a run (the median of three); ms a frame\n",frames);
   fprintf(o,"ACCEL_OPENGL_FUSE as the ICD has it: off %ld, on %ld%s\n\n",sw[0],sw[1],sw[1]==-1?" (this VXGL.DLL has no VXGL_FuseStats: it is older than .802)":"");
   fprintf(o,"%-26s %8s %8s %8s %8s %7s  %-18s %s\n","scene","off","on","off 2","on 2","gain","pixels apart >2 / 1-2","the stage: draws taken, left (reason bits), vertices by the reference");
   for(s=0;s<NSCENE;s++){double off,on;long d2=-1,d1=-1;
    if(!have[0][s]||!have[1][s]){fprintf(o,"%-26s not run\n",scene_name[s]);continue;}
    off=have[2][s]&&ms[2][s]<ms[0][s]?ms[2][s]:ms[0][s];on=have[3][s]&&ms[3][s]<ms[1][s]?ms[3][s]:ms[1][s]; /* .803: the faster of the two runs each (was their mean: on the VX855 the first run of the first scene took 59.5 ms against 37.3 for its repeat and the gain read +46% for 11%) */
    if(load(0,s,img_a)&&load(1,s,img_b)){d2=differ(img_a,img_b,2);d1=differ(img_a,img_b,0)-d2;}
    fprintf(o,"%-26s %8.2f %8.2f %8.2f %8.2f %+6.1f%%  %8ld / %-7ld %lu, %lu (%lX), %lu\n",scene_name[s],ms[0][s],ms[1][s],have[2][s]?ms[2][s]:0.0,have[3][s]?ms[3][s]:0.0,
     on>0?(off/on-1.0)*100.0:0.0,d2,d1,st[1][s][0],st[1][s][3],st[1][s][4],st[1][s][5]);
    if(!d&&(d2!=0||(sw[1]>0&&!st[1][s][0])))bad++;}
   fprintf(o,"\nchecks (0 passes)          %8s %8s\n","off","on");
   for(k=0;k<NCHECK;k++){char a[24],b[24];
    if(have_c[0][k])sprintf(a,"%ld",chk[0][k]);else strcpy(a,k==4&&began[0]?"ENDED":"-");
    if(have_c[1][k])sprintf(b,"%ld",chk[1][k]);else strcpy(b,k==4&&began[1]?"ENDED":"-");
    fprintf(o,"%-26s %8s %8s\n",check_name[k],a,b);
    if(!d&&(!have_c[0][k]||!have_c[1][k]||chk[0][k]||chk[1][k]))bad++;}
   if(fz_apart>=0)fprintf(o,"\nrandom states (the host test's cases 1 to %ld, off against on, 64 x 48 cells a picture): %ld apart by more than 3 steps; the widest %ld steps, case %ld\n",fz_cmp,fz_apart,fz_worst,fz_seed);
   else fprintf(o,"\nrandom states: not compared\n");
   if(!d&&(fz_apart>0||(cases>0&&fz_apart<0)))bad++;
   for(ci=0;ci<NCFG;ci++)if(!ended[ci]){
    if(began[ci]&&!have_c[ci][4])fprintf(o,"the %s run ended in the one-vertex check (the .801 fault)\n",cfg[ci].name);
    else if(fz_at[ci])fprintf(o,"the %s run ended in random state %d\n",cfg[ci].name,fz_at[ci]);
    else fprintf(o,"the %s run did not finish\n",cfg[ci].name);
    if(!d)bad++;}
   fprintf(o,"\n%s\n",bad?"FAIL":"PASS");}}
 if(out)fclose(out);
 for(ci=0;ci<NCFG;ci++)for(s=0;s<NSCENE;s++){char fn[32];sprintf(fn,"VXFU%d%d.RAW",ci,s);remove(fn);}
 remove("VXFZ0.RAW");remove("VXFZ1.RAW");
 return bad!=0;
}
#endif
