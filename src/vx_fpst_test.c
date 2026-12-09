/* VXFPST v1.1 (driver .893): the program's x87 state across calls into the driver. .889's S142 (a short x87 save) lost on the VX855 (T890)
 * and is deleted: the callbacks save with FNSAVE / FRSTOR again, and this test now runs once, with no switch.
 * A Direct3D 8 device with FPU_PRESERVE (the runtime leaves the program's x87 state alone), then for each of 48 x87 states (three
 * precisions, four roundings, the zero-divide and precision flags set or clear; every exception masked) set just before EndScene and again
 * before Present (the calls that reach DrawPrimitives2), the control, status and tag words read straight after each: each must be the
 * control word set and the tag word all empty. Writes VXFPST.LOG beside the program; the last line says PASSED or FAILED. */
#include <windows.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

typedef unsigned long U32;
#define VT(o,i) (((void**)(*(void***)(o)))[i])
enum {D3D_REL=2,D3D_MODE=8,D3D_CREATEDEV=15};
enum {DEV_PRESENT=15,DEV_BEGIN=34,DEV_END=35,DEV_CLEAR=36,DEV_SETRS=50,DEV_DRAWUP=72,DEV_SETVS=76};
typedef struct {U32 w,h,refresh,format;} MODE;
typedef struct {U32 bw,bh,bfmt,bcount,ms,swap;HWND wnd;U32 windowed,autoz,zfmt,flags,rate,interval;} PP;
typedef struct {float x,y,z,rhw;U32 c;} VC;

static FILE *logf;static int fails;
static void say(const char *f,...) {va_list a;va_start(a,f);vprintf(f,a);va_end(a);if(logf){va_start(a,f);vfprintf(logf,f,a);va_end(a);fflush(logf);}}
static void rel(void *o) {if(o)((U32(__stdcall*)(void*))VT(o,D3D_REL))(o);}

/* the x87 state, by hand: FNINIT then the control word; the sticky flags made by a masked zero divide (1 / 0) and a masked inexact (1 / 3) */
static void fp_set(const unsigned short *cw);
#pragma aux fp_set = "fninit" "fldcw word ptr [eax]" parm [eax] modify exact [];
static void fp_ze(void);
#pragma aux fp_ze = "fld1" "fldz" "fdivp st(1),st" "fstp st(0)" modify exact [];
static void fp_pe(void);
#pragma aux fp_pe = "fld1" "fld1" "fld1" "faddp st(1),st" "faddp st(1),st" "fld1" "fdivrp st(1),st" "fstp st(0)" modify exact [];
static void fp_env(void *p);
#pragma aux fp_env = "fnstenv [eax]" "fldenv [eax]" parm [eax] modify exact [];
static void fp_clean(void);
#pragma aux fp_clean = "fninit" modify exact [];

#define NCASE 48
static U32 got[NCASE][2][3]; /* [case][after EndScene, after Present][control, status, tag] */
static unsigned short case_cw(int k,int *flags) { /* every exception masked: the runtime's own x87 code runs in the program's state too */
 static const unsigned short pc[3]={0x0000,0x0200,0x0300},rc[4]={0x0000,0x0400,0x0800,0x0C00};
 *flags=(k/12)&3;return (unsigned short)(0x007F|pc[k%3]|rc[(k/3)%4]);}

static int one_run(void *(__stdcall *create)(U32)) {
 void *d3d,*dev=0;MODE mode;PP pp;HWND wnd;WNDCLASS wc;HRESULT hr;int k,j;U32 e[7];
 d3d=create(220);if(!d3d)d3d=create(120);
 if(!d3d){say("Direct3DCreate8 failed WRONG\n");fails++;return 0;}
 memset(&mode,0,sizeof(mode));((HRESULT(__stdcall*)(void*,U32,void*))VT(d3d,D3D_MODE))(d3d,0,&mode);
 memset(&wc,0,sizeof(wc));wc.lpfnWndProc=DefWindowProc;wc.hInstance=GetModuleHandle(0);wc.lpszClassName="VXFPST";wc.hbrBackground=(HBRUSH)GetStockObject(BLACK_BRUSH);RegisterClass(&wc);
 wnd=CreateWindow("VXFPST","VXFPST",WS_OVERLAPPED|WS_CAPTION|WS_VISIBLE,40,40,200,220,0,0,wc.hInstance,0);
 memset(&pp,0,sizeof(pp));pp.bw=64;pp.bh=64;pp.bfmt=mode.format;pp.bcount=1;pp.swap=1;pp.wnd=wnd;pp.windowed=1;
 hr=((HRESULT(__stdcall*)(void*,U32,U32,HWND,U32,PP*,void**))VT(d3d,D3D_CREATEDEV))(d3d,0,1,wnd,0x40|0x02,&pp,&dev); /* HARDWARE_VERTEXPROCESSING | FPU_PRESERVE */
 if(hr||!dev)hr=((HRESULT(__stdcall*)(void*,U32,U32,HWND,U32,PP*,void**))VT(d3d,D3D_CREATEDEV))(d3d,0,1,wnd,0x20|0x02,&pp,&dev); /* SOFTWARE_VERTEXPROCESSING | FPU_PRESERVE */
 if(hr||!dev){say("CreateDevice %08lX WRONG\n",(U32)hr);fails++;DestroyWindow(wnd);rel(d3d);return 0;}
 ((HRESULT(__stdcall*)(void*,U32,U32))VT(dev,DEV_SETRS))(dev,7,0);((HRESULT(__stdcall*)(void*,U32,U32))VT(dev,DEV_SETRS))(dev,22,1);((HRESULT(__stdcall*)(void*,U32,U32))VT(dev,DEV_SETRS))(dev,137,0);
 ((HRESULT(__stdcall*)(void*,U32))VT(dev,DEV_SETVS))(dev,0x44);
 for(k=0;k<NCASE;k++){VC q[3];int fl;const unsigned short cw=case_cw(k,&fl);
  for(j=0;j<3;j++){q[j].x=(j==1)?60.0f:4.0f;q[j].y=(j==2)?60.0f:4.0f;q[j].z=0.5f;q[j].rhw=1.0f;q[j].c=0xFF000000UL|(U32)(k*0x020406UL);}
  ((HRESULT(__stdcall*)(void*,U32,void*,U32,U32,float,U32))VT(dev,DEV_CLEAR))(dev,0,0,1,0xFF203040UL,1.0f,0);
  ((HRESULT(__stdcall*)(void*))VT(dev,DEV_BEGIN))(dev);
  ((HRESULT(__stdcall*)(void*,U32,U32,const void*,U32))VT(dev,DEV_DRAWUP))(dev,4,1,q,sizeof(VC));
  fp_set(&cw);if(fl&1)fp_ze();if(fl&2)fp_pe();
  ((HRESULT(__stdcall*)(void*))VT(dev,DEV_END))(dev);
  fp_env(e);got[k][0][0]=e[0]&0xFFFF;got[k][0][1]=e[1]&0xFFFF;got[k][0][2]=e[2]&0xFFFF;
  fp_set(&cw);if(fl&1)fp_ze();if(fl&2)fp_pe();
  ((HRESULT(__stdcall*)(void*,const void*,const void*,HWND,const void*))VT(dev,DEV_PRESENT))(dev,0,0,0,0);
  fp_env(e);got[k][1][0]=e[0]&0xFFFF;got[k][1][1]=e[1]&0xFFFF;got[k][1][2]=e[2]&0xFFFF;
  fp_clean();
  for(j=0;j<2;j++){const U32 c=got[k][j][0],t=got[k][j][2];
   if(c!=cw||t!=0xFFFFUL){say("  state %d (control %04X, flags %d), after %s: control %04lX tag %04lX WRONG\n",k,cw,fl,j?"Present":"EndScene",c,t);fails++;}}}
 say("%d x87 states, each after EndScene and after Present\n",NCASE);
 rel(dev);DestroyWindow(wnd);rel(d3d);
 return 1;
}

int main(void) {
 char path[MAX_PATH],*p;HMODULE d8;void *(__stdcall *create)(U32);
 GetModuleFileName(0,path,MAX_PATH);p=strrchr(path,'\\');strcpy(p?p+1:path,"VXFPST.LOG");logf=fopen(path,"w");
 say("VXFPST v1.1 (driver .893): the program's x87 control, status and tag words across EndScene and Present\n");
 d8=LoadLibrary("d3d8.dll");create=d8?(void*(__stdcall*)(U32))GetProcAddress(d8,"Direct3DCreate8"):0;
 if(!create){say("d3d8.dll / Direct3DCreate8 not found (DirectX 8 or later is needed)\nFAILED\n");if(logf)fclose(logf);return 1;}
 one_run(create);
 say("%s (%d WRONG)\n",fails?"FAILED":"PASSED",fails);
 if(logf)fclose(logf);return fails?1:0;
}
