/* VXOBJ v1.0 (driver .900A, SPEED_MW_899 section 5): Morrowind's pattern with no game, for the live A/Bs of S168, S169 and S181 (and the
 * items after them). A Direct3D 8 HAL device, 640x480x32 full screen, hardware vertex processing:
 *   - 300 objects drawn from seven static vertex buffers (no Locks after they are filled): indexed lists of 40 - 400 vertices and four
 *     meshes of over 2,000; several objects share a buffer, and each object sets its stream and index buffer (SetStreamSource per object);
 *   - 8 point lights with linear attenuation and finite ranges, moved each frame (SetLight); each object switches on its 1 - 4 nearest
 *     (LightEnable, only the lights that change), with its own world matrix and material;
 *   - each object's texture from a pool of 64 (managed);
 *   - a ground grid that the camera's near plane cuts in every frame;
 *   - each frame 6 render-to-texture passes (SetRenderTarget, Clear, five objects, back), and 2 managed textures locked and written again.
 * Every frame is a function of its number alone (the camera stands still; objects turn and lights move by the frame number), so frame k of
 * any run draws the same picture. Reported: ms a frame (VXO_01.CSV, "frame,ms", the probe frames left out: VXREG ABREPORT reads it as it
 * reads VXTLP's), frames of 100 ms or more, and four probe pixels (a lit object, the near-clipped ground, a render-target result, a
 * textured quad) read on every 50th frame. The first run writes them to VXOBJ.REF; a run that finds VXOBJ.REF compares (an A/B's later
 * rounds against its first: the switches must not change a pixel). Usage: VXOBJ [frames] (default 300, after 10 not timed). Log VXOBJ.LOG. */
#include <windows.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <math.h>

typedef unsigned long U32;
#define VT(o,i) (((void**)(*(void***)(o)))[i])
typedef HRESULT (__stdcall *F0)(void*);
typedef HRESULT (__stdcall *F1)(void*,U32);
typedef HRESULT (__stdcall *F2)(void*,U32,U32);
typedef HRESULT (__stdcall *F2P)(void*,U32,void*);
typedef HRESULT (__stdcall *F3)(void*,U32,U32,U32);
enum {D3D_REL=2,D3D_MODE=8,D3D_FMTCHECK=10,D3D_CREATEDEV=15};
enum {DEV_PRESENT=15,DEV_BACKBUF=16,DEV_CREATETEX=20,DEV_CREATEVB=23,DEV_CREATEIB=24,DEV_CREATEDS=26,DEV_SETRT=31,DEV_GETRT=32,DEV_GETDS=33,
      DEV_BEGIN=34,DEV_END=35,DEV_CLEAR=36,DEV_SETTRANSFORM=37,DEV_SETMAT=42,DEV_SETLIGHT=44,DEV_LIGHTENABLE=46,DEV_SETRS=50,DEV_SETTEX=61,
      DEV_SETTSS=63,DEV_DRAWIX=71,DEV_DRAWUP=72,DEV_SETVS=76,DEV_SETSTREAM=83,DEV_SETINDICES=85};
enum {BUF_LOCK=11,BUF_UNLOCK=12,TEX_SURF=15,TEX_LOCK=16,TEX_UNLOCK=17,SURF_LOCK=9,SURF_UNLOCK=10};
typedef struct {U32 w,h,refresh,format;} MODE;
typedef struct {U32 bw,bh,bfmt,bcount,ms,swap;HWND wnd;U32 windowed,autoz,zfmt,flags,rate,interval;} PP;
typedef struct {long pitch;void *bits;} LR;
typedef struct {float x,y,z,nx,ny,nz,u,v;} VX;          /* FVF XYZ | NORMAL | TEX1 (0x112), 32 bytes */
typedef struct {float x,y,z,w,u,v;} VQ;                /* FVF XYZRHW | TEX1 (0x104) */
typedef struct {U32 type;float dif[4],spe[4],amb[4],pos[3],dir[3],range,falloff,a0,a1,a2,theta,phi;} LIGHT8;
typedef struct {float dif[4],amb[4],spe[4],emi[4],pow;} MAT8;
typedef struct {U32 vb,vbase,nv,ib0,ntri;} MESH;

#define W 640
#define H 480
#define NOBJ 300
#define NMESH 24
#define NVB 6
#define NTEX 64
#define NRT 6
#define NL 8
#define PROBE_EVERY 50
static FILE *logf;static void *d3d,*dev,*vb[NVB+1],*ib[NVB+1],*tex[NTEX],*rt[NRT],*rts[NRT],*rtz,*bbs,*bbz;static MESH mesh[NMESH+1];
static float view[16],proj[16],rproj[16];static LIGHT8 lt[NL];static MAT8 mat[16];static U32 lon,ln_set,le_calls,slow,fails;
static void say(const char *f,...) {static char b[1024];va_list a;va_start(a,f);_vsnprintf(b,sizeof(b)-1,f,a);b[sizeof(b)-1]=0;va_end(a);fputs(b,stdout);if(logf){fputs(b,logf);fflush(logf);}}
static void rel(void *o) {if(o)((F0)VT(o,D3D_REL))(o);}
static void rs(U32 s,U32 v) {((F2)VT(dev,DEV_SETRS))(dev,s,v);}
static void tss(U32 st,U32 s,U32 v) {((F3)VT(dev,DEV_SETTSS))(dev,st,s,v);}
static void xform(U32 t,const float *m) {((F2P)VT(dev,DEV_SETTRANSFORM))(dev,t,(void*)m);}
static void settex(void *t) {((F2)VT(dev,DEV_SETTEX))(dev,0,(U32)t);}
static void clear(U32 c) {((HRESULT(__stdcall*)(void*,U32,void*,U32,U32,float,U32))VT(dev,DEV_CLEAR))(dev,0,0,3,c,1.0f,0);}
static void setmat(const MAT8 *m) {((HRESULT(__stdcall*)(void*,const void*))VT(dev,DEV_SETMAT))(dev,m);}
static void lenable(U32 j,U32 on) {((F2)VT(dev,DEV_LIGHTENABLE))(dev,j,on);le_calls++;}
/* matrices, Direct3D's row vectors */
static void m_ident(float *m) {memset(m,0,64);m[0]=m[5]=m[10]=m[15]=1.0f;}
static void m_world(float *m,float a,float x,float y,float z,float s) {const float c=(float)cos(a)*s,n=(float)sin(a)*s;m_ident(m);m[0]=c;m[2]=-n;m[5]=s;m[8]=n;m[10]=c;m[12]=x;m[13]=y;m[14]=z;}
static void m_look(float *m,const float *e,const float *t) {float z[3],x[3],y[3],l;int k;
 for(k=0;k<3;k++)z[k]=t[k]-e[k];l=(float)sqrt(z[0]*z[0]+z[1]*z[1]+z[2]*z[2]);for(k=0;k<3;k++)z[k]/=l;
 x[0]=z[2];x[1]=0;x[2]=-z[0];l=(float)sqrt(x[0]*x[0]+x[2]*x[2]);x[0]/=l;x[2]/=l; /* up (0, 1, 0) x z */
 y[0]=z[1]*x[2]-z[2]*x[1];y[1]=z[2]*x[0]-z[0]*x[2];y[2]=z[0]*x[1]-z[1]*x[0];
 m_ident(m);for(k=0;k<3;k++){m[k*4]=x[k];m[k*4+1]=y[k];m[k*4+2]=z[k];}
 m[12]=-(x[0]*e[0]+x[1]*e[1]+x[2]*e[2]);m[13]=-(y[0]*e[0]+y[1]*e[1]+y[2]*e[2]);m[14]=-(z[0]*e[0]+z[1]*e[1]+z[2]*e[2]);}
static void m_persp(float *m,float fov,float asp,float zn,float zf) {const float ys=1.0f/(float)tan(fov*0.5f);memset(m,0,64);m[0]=ys/asp;m[5]=ys;m[10]=zf/(zf-zn);m[11]=1.0f;m[14]=-zn*zf/(zf-zn);}
static void project(const float *p,int *sx,int *sy) {float v[4],c[4];int k;
 for(k=0;k<4;k++)v[k]=p[0]*view[k]+p[1]*view[4+k]+p[2]*view[8+k]+view[12+k];
 for(k=0;k<4;k++)c[k]=v[0]*proj[k]+v[1]*proj[4+k]+v[2]*proj[8+k]+v[3]*proj[12+k];
 *sx=(int)((c[0]/c[3]*0.5f+0.5f)*W);*sy=(int)((0.5f-c[1]/c[3]*0.5f)*H);}
/* the meshes: spheres of seg x rings, 40 - 400 vertices; the last four over 2,000 */
static const int SEG[NMESH][2]={{7,4},{9,5},{11,7},{15,9},{19,11},{23,13},{24,15},{8,5},{10,6},{13,8},{16,10},{20,12},{12,6},{14,7},{17,9},{21,10},
 {6,5},{18,8},{22,11},{9,9},{48,48},{56,40},{50,44},{60,36}};
static U32 vb_n[NVB+1],ib_n[NVB+1];
static int fill_buffers(void) {
 static VX vv[NVB][16384];static unsigned short ii[NVB][98304];int m;U32 b;
 for(m=0;m<NMESH;m++){const int sg=SEG[m][0],rg=SEG[m][1];const U32 bb=(U32)m%NVB;MESH *me=&mesh[m];int i,j;
  me->vb=bb;me->vbase=vb_n[bb];me->nv=(U32)((sg+1)*(rg+1));me->ib0=ib_n[bb];me->ntri=(U32)(sg*rg*2);
  if(vb_n[bb]+me->nv>16384||ib_n[bb]+me->ntri*3>98304){say("mesh %d does not fit\n",m);return 0;}
  for(j=0;j<=rg;j++)for(i=0;i<=sg;i++){const float th=3.14159265f*j/rg,ph=6.2831853f*i/sg;VX *v=&vv[bb][vb_n[bb]+j*(sg+1)+i];
   v->nx=(float)(sin(th)*cos(ph));v->ny=(float)cos(th);v->nz=(float)(sin(th)*sin(ph));v->x=v->nx;v->y=v->ny;v->z=v->nz;v->u=(float)i/sg*2.0f;v->v=(float)j/rg;}
  for(j=0;j<rg;j++)for(i=0;i<sg;i++){const U32 a=me->vbase+j*(sg+1)+i,c=a+(U32)sg+1;unsigned short *o=&ii[bb][ib_n[bb]+(j*sg+i)*6];
   o[0]=(unsigned short)a;o[1]=(unsigned short)(a+1);o[2]=(unsigned short)c;o[3]=(unsigned short)(a+1);o[4]=(unsigned short)(c+1);o[5]=(unsigned short)c;}
  vb_n[bb]+=me->nv;ib_n[bb]+=me->ntri*3;}
 /* the ground: 33 x 33 vertices, x -64 .. 64, z -20 .. 108 (the camera stands at z -8: the grid runs under and behind it) */
 {MESH *g=&mesh[NMESH];static VX gv[33*33];static unsigned short gi[32*32*6];int i,j;
  for(j=0;j<33;j++)for(i=0;i<33;i++){VX *v=&gv[j*33+i];v->x=-64.0f+4.0f*i;v->y=0.0f;v->z=-20.0f+4.0f*j;v->nx=0;v->ny=1;v->nz=0;v->u=(float)i*0.5f;v->v=(float)j*0.5f;}
  for(j=0;j<32;j++)for(i=0;i<32;i++){const unsigned short a=(unsigned short)(j*33+i),c=(unsigned short)(a+33);unsigned short *o=&gi[(j*32+i)*6];o[0]=a;o[1]=c;o[2]=(unsigned short)(a+1);o[3]=(unsigned short)(a+1);o[4]=c;o[5]=(unsigned short)(c+1);}
  g->vb=NVB;g->vbase=0;g->nv=33*33;g->ib0=0;g->ntri=32*32*2;vb_n[NVB]=33*33;ib_n[NVB]=32*32*6;
  for(b=0;b<=NVB;b++){unsigned char *p=0;HRESULT hr=((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,void**))VT(dev,DEV_CREATEVB))(dev,vb_n[b]*32,8,0x112,0,&vb[b]);
   if(hr||!vb[b]){say("CreateVertexBuffer %lu: %08lX\n",b,(U32)hr);return 0;}
   hr=((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,void**))VT(dev,DEV_CREATEIB))(dev,ib_n[b]*2,8,101,0,&ib[b]);
   if(hr||!ib[b]){say("CreateIndexBuffer %lu: %08lX\n",b,(U32)hr);return 0;}
   if(((HRESULT(__stdcall*)(void*,U32,U32,unsigned char**,U32))VT(vb[b],BUF_LOCK))(vb[b],0,0,&p,0)||!p)return 0;
   memcpy(p,b<NVB?(void*)vv[b]:(void*)gv,vb_n[b]*32);((F0)VT(vb[b],BUF_UNLOCK))(vb[b]);p=0;
   if(((HRESULT(__stdcall*)(void*,U32,U32,unsigned char**,U32))VT(ib[b],BUF_LOCK))(ib[b],0,0,&p,0)||!p)return 0;
   memcpy(p,b<NVB?(void*)ii[b]:(void*)gi,ib_n[b]*2);((F0)VT(ib[b],BUF_UNLOCK))(ib[b]);}}
 return 1;
}
static void tex_texels(void *t,U32 seed,U32 frame,int rows) { /* a checker of the texture's two colours; rows > 0: only that many rows, shifted by the frame */
 LR lr;int x,y;const U32 c0=0xFF000000UL|((seed*0x9E3779B1UL)&0x00FFFFFFUL)|0x00404040UL,c1=0xFF000000UL|((seed*0x85EBCA77UL)&0x007F7F7FUL);
 if(((HRESULT(__stdcall*)(void*,U32,LR*,void*,U32))VT(t,TEX_LOCK))(t,0,&lr,0,0))return;
 for(y=0;y<(rows>0?rows:64);y++){U32 *r=(U32*)((unsigned char*)lr.bits+(long)((rows>0?(int)((frame+y)&63):y))*lr.pitch);for(x=0;x<64;x++)r[x]=(((x>>3)^(y>>3)^(rows>0?(int)frame>>2:0))&1)?c1:c0;}
 ((F1)VT(t,TEX_UNLOCK))(t,0);
}
static int make_textures(void) {
 U32 k;HRESULT hr;
 for(k=0;k<NTEX;k++){hr=((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32,U32,void**))VT(dev,DEV_CREATETEX))(dev,64,64,1,0,21,1,&tex[k]);
  if(hr||!tex[k]){say("CreateTexture (managed) %lu: %08lX\n",k,(U32)hr);return 0;}tex_texels(tex[k],k+1,0,0);}
 for(k=0;k<NRT;k++){hr=((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32,U32,void**))VT(dev,DEV_CREATETEX))(dev,128,128,1,1,22,0,&rt[k]);
  if(hr||!rt[k]){say("CreateTexture (render target) %lu: %08lX\n",k,(U32)hr);return 0;}
  if(((HRESULT(__stdcall*)(void*,U32,void**))VT(rt[k],TEX_SURF))(rt[k],0,&rts[k])||!rts[k])return 0;}
 hr=((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,void**))VT(dev,DEV_CREATEDS))(dev,128,128,80,0,&rtz);
 if(hr||!rtz){say("CreateDepthStencilSurface: %08lX\n",(U32)hr);return 0;}
 ((HRESULT(__stdcall*)(void*,void**))VT(dev,DEV_GETRT))(dev,&bbs);((HRESULT(__stdcall*)(void*,void**))VT(dev,DEV_GETDS))(dev,&bbz);
 return bbs&&bbz;
}
static void lights_for(U32 f) {U32 j;
 for(j=0;j<NL;j++){LIGHT8 *l=&lt[j];const float a=(float)f*0.013f+(float)j*0.79f;
  l->pos[0]=-28.0f+8.0f*(float)j+4.0f*(float)sin(a);l->pos[1]=2.5f+(float)(j&1);l->pos[2]=8.0f+6.0f*(float)(j&3)+5.0f*(float)cos(a);
  ((HRESULT(__stdcall*)(void*,U32,const void*))VT(dev,DEV_SETLIGHT))(dev,j,l);}}
static void obj_pos(U32 i,float *p) {if(!i){p[0]=0.0f;p[1]=1.4f;p[2]=3.0f;return;}p[0]=-38.0f+4.0f*(float)(i%20);p[1]=1.3f;p[2]=2.0f+4.0f*(float)(i/20);}
/* object i's 1 - 4 nearest lights, switched by the changes from the set in force */
static void obj_lights(U32 i,const float *p) {
 U32 want=0,n=1+(i&3),k,j;float d[NL];for(j=0;j<NL;j++){const float x=lt[j].pos[0]-p[0],z=lt[j].pos[2]-p[2];d[j]=x*x+z*z;}
 for(k=0;k<n;k++){U32 b=NL;for(j=0;j<NL;j++)if(!(want>>j&1)&&(b==NL||d[j]<d[b]))b=j;want|=1UL<<b;}
 for(j=0;j<NL;j++)if((want^lon)>>j&1)lenable(j,want>>j&1);lon=want;}
static void obj_draw(U32 i,U32 f) {float w[16],p[3];const MESH *me=&mesh[(i%75)==0&&i?NMESH-4+(i/75)%4:i%(NMESH-4)];
 obj_pos(i,p);m_world(w,(float)f*0.02f+(float)i*0.37f,p[0],p[1],p[2],me->nv>2000?2.0f:1.2f);xform(256,w);
 setmat(&mat[i&15]);obj_lights(i,p);settex(tex[i%NTEX]);
 ((F3)VT(dev,DEV_SETSTREAM))(dev,0,(U32)vb[me->vb],32);((F2)VT(dev,DEV_SETINDICES))(dev,(U32)ib[me->vb],0);
 ((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32))VT(dev,DEV_DRAWIX))(dev,4,me->vbase,me->nv,me->ib0,me->ntri);}
static void quad(int x0,int y0,int x1,int y1,void *t) {VQ q[4];int k;
 for(k=0;k<4;k++){q[k].x=(float)((k&1)?x1:x0)-0.5f;q[k].y=(float)((k&2)?y1:y0)-0.5f;q[k].z=0.0f;q[k].w=1.0f;q[k].u=(k&1)?1.0f:0.0f;q[k].v=(k&2)?1.0f:0.0f;}
 settex(t);((F1)VT(dev,DEV_SETVS))(dev,0x104);((HRESULT(__stdcall*)(void*,U32,U32,const void*,U32))VT(dev,DEV_DRAWUP))(dev,5,2,q,sizeof(VQ));((F1)VT(dev,DEV_SETVS))(dev,0x112);}
static void frame(U32 f) {
 U32 p,k;float id[16];m_ident(id);
 ((F0)VT(dev,DEV_BEGIN))(dev);
 lights_for(f);
 for(p=0;p<NRT;p++){ /* the render-to-texture passes: five objects each */
  ((HRESULT(__stdcall*)(void*,void*,void*))VT(dev,DEV_SETRT))(dev,rts[p],rtz);clear(0xFF101828UL+p*0x080808UL);xform(3,rproj);
  for(k=0;k<5;k++)obj_draw(p*5+k,f);}
 ((HRESULT(__stdcall*)(void*,void*,void*))VT(dev,DEV_SETRT))(dev,bbs,bbz);clear(0xFF203040UL);xform(3,proj);
 xform(256,id);setmat(&mat[0]);settex(tex[1]); /* the ground, lit, cut by the near plane */
 ((F3)VT(dev,DEV_SETSTREAM))(dev,0,(U32)vb[NVB],32);((F2)VT(dev,DEV_SETINDICES))(dev,(U32)ib[NVB],0);
 ((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32))VT(dev,DEV_DRAWIX))(dev,4,0,mesh[NMESH].nv,0,mesh[NMESH].ntri);
 for(k=0;k<NOBJ;k++)obj_draw(k,f);
 quad(480,20,620,160,rt[0]);quad(480,180,620,320,tex[5]); /* the render target's result; a textured quad */
 ((F0)VT(dev,DEV_END))(dev);
 tex_texels(tex[62],63,f,2);tex_texels(tex[63],64,f,2); /* two managed textures written again (two rows each) */
}
static U32 bb_pixel(int x,int y) {void *bb=0;LR lr;U32 v=0xFFFFFFFFUL;
 if(((HRESULT(__stdcall*)(void*,U32,U32,void**))VT(dev,DEV_BACKBUF))(dev,0,0,&bb)||!bb)return v;
 if(!((HRESULT(__stdcall*)(void*,LR*,void*,U32))VT(bb,SURF_LOCK))(bb,&lr,0,0x10)){v=((U32*)((unsigned char*)lr.bits+y*lr.pitch))[x]&0xFFFFFFUL;((F0)VT(bb,SURF_UNLOCK))(bb);}
 rel(bb);return v;}
static LRESULT CALLBACK wp(HWND h,UINT m,WPARAM w,LPARAM l) {if(m==WM_SETCURSOR){SetCursor(0);return 1;}return DefWindowProc(h,m,w,l);}
int main(int argc,char **argv) {
 static U32 prb[64][5];static double ms[4096];int np=0,nm=0;U32 nfr=argc>1?(U32)atoi(argv[1]):300,f,k;MODE mode;PP pp;WNDCLASS wc;HWND wnd;HRESULT hr;
 void *(__stdcall *create)(U32);HMODULE d8;LARGE_INTEGER fq,t0,t1;int px[4],py[4];double tot=0,worst=0;FILE *cf;
 logf=fopen("VXOBJ.LOG","w");if(nfr<20)nfr=20;if(nfr>4000)nfr=4000;
 say("VXOBJ v1.0 (driver .900A): 300 objects, 8 point lights switched per object, 64 textures, 6 render-to-texture passes, a near-clipped ground; %lu frames\n",nfr);
 {HANDLE v=CreateFileA("\\\\.\\VX85598",0,0,0,OPEN_EXISTING,0,0);if(v!=INVALID_HANDLE_VALUE){DWORD in=0x74,o[8],got=0;memset(o,0,sizeof(o));DeviceIoControl(v,0x85500022UL,&in,4,o,32,&got,0);
  if(o[0]==0x74){if(o[2])say("driver build .%lu%c\n",o[1],(char)('A'+o[2]-1));else say("driver build .%lu\n",o[1]);}
  {DWORD i2[2];i2[0]=0xBC;i2[1]=0x4DF0003UL;memset(o,0,sizeof(o));DeviceIoControl(v,0x85500022UL,i2,8,o,32,&got,0);if((o[0]&0xFF)==0xBC)say("the sixth speed word %05lX\n",o[3]);}CloseHandle(v);}}
 d8=LoadLibrary("d3d8.dll");create=d8?(void*(__stdcall*)(U32))GetProcAddress(d8,"Direct3DCreate8"):0;
 if(!create){say("d3d8.dll not found (DirectX 8 is needed)\n");return 1;}
 d3d=create(220);if(!d3d)d3d=create(120);if(!d3d){say("Direct3DCreate8 failed\n");return 1;}
 memset(&mode,0,sizeof(mode));((F2P)VT(d3d,D3D_MODE))(d3d,0,&mode);
 memset(&wc,0,sizeof(wc));wc.lpfnWndProc=wp;wc.hInstance=GetModuleHandle(0);wc.lpszClassName="VXOBJ";wc.hbrBackground=(HBRUSH)GetStockObject(BLACK_BRUSH);RegisterClass(&wc);
 wnd=CreateWindow("VXOBJ","VXOBJ",WS_POPUP|WS_VISIBLE,0,0,W,H,0,0,wc.hInstance,0);
 memset(&pp,0,sizeof(pp));pp.bw=W;pp.bh=H;pp.bfmt=22;pp.bcount=1;pp.swap=1;pp.wnd=wnd;pp.windowed=0;pp.autoz=1;pp.zfmt=80;pp.flags=1;pp.interval=0x80000000UL;
 hr=((HRESULT(__stdcall*)(void*,U32,U32,HWND,U32,PP*,void**))VT(d3d,D3D_CREATEDEV))(d3d,0,1,wnd,0x40,&pp,&dev);
 say("CreateDevice (640x480x32, hardware vertex processing): %08lX\n",(U32)hr);
 if(hr||!dev){rel(d3d);if(logf)fclose(logf);return 1;}
 if(!fill_buffers()||!make_textures()){say("set-up failed\n");rel(dev);rel(d3d);if(logf)fclose(logf);return 1;}
 for(k=0;k<16;k++){MAT8 *m=&mat[k];memset(m,0,sizeof(*m));m->dif[0]=0.4f+0.04f*(float)k;m->dif[1]=0.9f-0.03f*(float)k;m->dif[2]=0.5f+0.02f*(float)(k&7);m->dif[3]=1.0f;m->amb[0]=m->amb[1]=m->amb[2]=0.3f;m->amb[3]=1.0f;}
 for(k=0;k<NL;k++){LIGHT8 *l=&lt[k];memset(l,0,sizeof(*l));l->type=1;l->dif[0]=0.6f+0.05f*(float)k;l->dif[1]=0.9f-0.08f*(float)k;l->dif[2]=0.5f+0.06f*(float)(k&3);l->dif[3]=1.0f;
  l->amb[0]=l->amb[1]=l->amb[2]=0.05f;l->range=24.0f;l->a0=0.0f;l->a1=0.09f;l->a2=0.0f;lenable(k,0);}
 lon=0;le_calls=0;
 {const float e[3]={0.0f,2.2f,-8.0f},t[3]={0.0f,0.5f,10.0f};m_look(view,e,t);}m_persp(proj,1.0472f,(float)W/H,1.0f,200.0f);m_persp(rproj,1.0472f,1.0f,1.0f,200.0f);
 xform(2,view);xform(3,proj);
 rs(7,1);rs(14,1);rs(22,2);rs(137,1);rs(139,0x00303030UL);rs(29,0);rs(28,0);
 tss(0,1,4);tss(0,2,2);tss(0,3,0);tss(0,4,2);tss(0,5,2);tss(0,16,2);tss(0,17,2);tss(1,1,1);tss(1,4,1);
 ((F1)VT(dev,DEV_SETVS))(dev,0x112);
 {const float o0[3]={0.0f,1.4f,3.0f};project(o0,&px[0],&py[0]);}px[1]=320;py[1]=470;px[2]=550;py[2]=90;px[3]=550;py[3]=250;
 for(k=0;k<4;k++){if(px[k]<0)px[k]=0;if(px[k]>=W)px[k]=W-1;if(py[k]<0)py[k]=0;if(py[k]>=H)py[k]=H-1;}
 say("probe pixels: a lit object (%d, %d), the near-clipped ground (%d, %d), a render-target result (%d, %d), a textured quad (%d, %d)\n",px[0],py[0],px[1],py[1],px[2],py[2],px[3],py[3]);
 QueryPerformanceFrequency(&fq);
 for(f=0;f<10;f++){frame(f);if(((HRESULT(__stdcall*)(void*,void*,void*,HWND,void*))VT(dev,DEV_PRESENT))(dev,0,0,0,0)){say("Present failed in the warm-up\n");fails++;break;}}
 QueryPerformanceCounter(&t0);le_calls=0;
 for(f=0;f<nfr&&!fails;f++){const U32 fn=f+10;const int pr=(f%PROBE_EVERY)==PROBE_EVERY/2&&np<64;double d;
  frame(fn);
  if(pr){prb[np][0]=fn;for(k=0;k<4;k++)prb[np][k+1]=bb_pixel(px[k],py[k]);np++;}
  hr=((HRESULT(__stdcall*)(void*,void*,void*,HWND,void*))VT(dev,DEV_PRESENT))(dev,0,0,0,0);
  QueryPerformanceCounter(&t1);d=(double)(t1.QuadPart-t0.QuadPart)*1000.0/(double)fq.QuadPart;t0=t1;
  if(hr){say("Present: %08lX at frame %lu (the device lost?)\n",(U32)hr,fn);fails++;break;}
  if(!pr&&nm<4096){ms[nm++]=d;tot+=d;if(d>worst)worst=d;if(d>=100.0)slow++;}}
 cf=fopen("VXO_01.CSV","w");if(cf){for(k=0;k<(U32)nm;k++)fprintf(cf,"%lu,%.3f\n",k,ms[k]);fclose(cf);}
 if(nm){static double s[4096];int i,j;memcpy(s,ms,nm*sizeof(double));for(i=1;i<nm;i++){double x=s[i];for(j=i;j>0&&s[j-1]>x;j--)s[j]=s[j-1];s[j]=x;}
  say("frames timed %d: mean %.3f ms, median %.3f ms, the longest %.3f ms; frames of 100 ms or more %lu; LightEnable calls %.1f a frame\n",nm,tot/nm,nm&1?s[nm/2]:(s[nm/2-1]+s[nm/2])/2,worst,slow,(double)le_calls/(double)(f?f:1));}
 {FILE *r=fopen("VXOBJ.REF","r");int i,bad=0,cmp=0;
  if(r){U32 a[5];while(fscanf(r,"%lu %lx %lx %lx %lx",&a[0],&a[1],&a[2],&a[3],&a[4])==5)for(i=0;i<np;i++)if(prb[i][0]==a[0]){cmp++;for(k=0;k<4;k++)if(prb[i][k+1]!=a[k+1]){bad++;
    say("   probe %lu at frame %lu: %06lX, the reference %06lX: DIFFERENT\n",k,a[0],prb[i][k+1],a[k+1]);}}
   fclose(r);say("probe pixels against VXOBJ.REF: %d frames compared, %s\n",cmp,!cmp?"NONE (a different frame count?)":bad?"DIFFERENT":"the same");if(bad||!cmp)fails++;}
  else{r=fopen("VXOBJ.REF","w");if(r){for(i=0;i<np;i++)fprintf(r,"%lu %06lX %06lX %06lX %06lX\n",prb[i][0],prb[i][1],prb[i][2],prb[i][3],prb[i][4]);fclose(r);}say("probe pixels: %d frames written to VXOBJ.REF (the reference for the runs after this one)\n",np);}
  for(i=0;i<np&&i<4;i++)say("   frame %lu: %06lX %06lX %06lX %06lX\n",prb[i][0],prb[i][1],prb[i][2],prb[i][3],prb[i][4]);}
 for(k=0;k<NRT;k++){rel(rts[k]);rel(rt[k]);}rel(rtz);rel(bbs);rel(bbz);for(k=0;k<NTEX;k++)rel(tex[k]);for(k=0;k<=NVB;k++){rel(vb[k]);rel(ib[k]);}
 rel(dev);rel(d3d);DestroyWindow(wnd);
 say("%s\n",fails?"VXOBJ: FAILED":"VXOBJ: done");if(logf)fclose(logf);return fails?1:0;
}
