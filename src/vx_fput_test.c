/* VXFPUT v1.0 (driver .875, REVIEW_874B 87c): the false "emulated FPU" verdict after a registry write (VX800, attempt 3).
 * 100 rounds of: write a registry value and flush it (as VXREG does), then at once
 *   a) the driver's own x87 timing, copied here (400 multiply-adds under control word 027F, slow above 200,000 clocks): each single
 *      timing over the limit is counted, the slowest printed;
 *   b) a new Direct3D 8 object's caps: HWTRANSFORMANDLIGHT expected (the driver times the process at the caps query, .875: a fast
 *      timing removes an earlier slow verdict); a round whose caps lack it is a verdict standing at that moment.
 * The driver's own counts read before and after (QueryPhases 710-716, 1104-1121: checks, verdicts, the last slow verdict's timings, slow
 * verdicts timed again, removed by a fast timing).
 * Then a hardware-vertex-processing device is made and its caps read: it must be made, with T&L (the verdict cleared after any stall).
 * The value written is HKLM\Software\VX85598\VXFPUT, deleted at the end. Log: VXFPUT.LOG. VXFPUT [rounds] */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
typedef unsigned long U32;
#define VT(o,i) (((void**)(*(void***)(o)))[i])
typedef HRESULT (__stdcall *F0)(void*);
enum {D3D_REL=2,D3D_MODE=8,D3D_CAPS=13,D3D_CREATEDEV=15};
typedef struct {U32 w,h,refresh,format;} MODE;
typedef struct {U32 bw,bh,bfmt,bcount,ms,swap;HWND wnd;U32 windowed,autoz,zfmt,flags,rate,interval;} PP;
static FILE *logf;static int fails;
static void say(const char *f,...) {static char b[2048];va_list a;va_start(a,f);_vsnprintf(b,sizeof(b)-1,f,a);b[sizeof(b)-1]=0;va_end(a);fputs(b,stdout);if(logf){fputs(b,logf);fflush(logf);}}
static void wrong(const char *s) {say("   WRONG: %s\n",s);fails++;}
static unsigned rdtsc_(void);
#pragma aux rdtsc_ = ".586" "rdtsc" value [eax] modify exact [eax edx];
static unsigned getcw_(void);
#pragma aux getcw_ = "push eax" "fnstcw [esp]" "pop eax" "movzx eax,ax" value [eax] modify exact [eax];
static void setcw_(unsigned cw);
#pragma aux setcw_ = "fnclex" "push eax" "fldcw [esp]" "pop eax" parm [eax] modify exact [];
static unsigned x87_time(void) {volatile double x=1.0;int k;const unsigned cw=getcw_();unsigned t0,d;setcw_(0x027FU);t0=rdtsc_();
 for(k=0;k<400;k++)x=x*1.0000001+1e-9;d=rdtsc_()-t0;setcw_(cw);return d;}
#define QN 1122
static DWORD (WINAPI *qp)(DWORD*,DWORD);static DWORD q0[QN],q1[QN];
static int phases(DWORD *o) {memset(o,0,QN*4);return qp&&qp(o,QN)==QN;}
static int caps_tnl(void *d3d,U32 *dc) {unsigned char caps[512];memset(caps,0,sizeof(caps));
 if(((HRESULT(__stdcall*)(void*,U32,U32,void*))VT(d3d,D3D_CAPS))(d3d,0,1,caps))return -1;*dc=*(U32*)(caps+28);return (*dc&0x10000UL)!=0;}
int main(int argc,char **argv) {
 HMODULE d8=LoadLibrary("d3d8.dll");void *(__stdcall *create)(U32);HKEY k=0;int rounds=argc>1?atoi(argv[1]):100,r,slow1=0,notnl=0,capfail=0,have;unsigned worst=0;
 logf=fopen("VXFPUT.LOG","w");
 say("VXFPUT v1.0 (driver .875, REVIEW_874B 87c): a registry write and flush, then the FPU check and the DX8 caps, %d times\n",rounds);
 {char dl[MAX_PATH];UINT n=GetSystemDirectoryA(dl,MAX_PATH-16);HMODULE hm=0;if(n&&n<MAX_PATH-16){strcpy(dl+n,dl[n-1]=='\\'?"VXDDRAW.DLL":"\\VXDDRAW.DLL");hm=LoadLibraryA(dl);}
  qp=hm?(DWORD (WINAPI*)(DWORD*,DWORD))GetProcAddress(hm,"VX_D3D_QueryPhases"):0;}
 have=phases(q0);if(!have)say("   (VX_D3D_QueryPhases not read: the driver's counts are not printed; an older VXDDRAW.DLL?)\n");
 create=d8?(void*(__stdcall*)(U32))GetProcAddress(d8,"Direct3DCreate8"):0;
 if(!create){say("d3d8.dll / Direct3DCreate8 not found: not run\n");if(logf)fclose(logf);return 1;}
 if(RegCreateKeyExA(HKEY_LOCAL_MACHINE,"Software\\VX85598",0,0,0,KEY_SET_VALUE,0,&k,0)!=ERROR_SUCCESS){say("HKLM\\Software\\VX85598 not opened for writing: not run\n");if(logf)fclose(logf);return 1;}
 for(r=0;r<rounds;r++){DWORD v=(DWORD)r;unsigned t;void *d3d;U32 dc=0;int c;
  RegSetValueExA(k,"VXFPUT",0,REG_DWORD,(const BYTE*)&v,4);RegFlushKey(k);
  t=x87_time();if(t>200000U)slow1++;if(t>worst)worst=t;
  d3d=create(220);if(!d3d){say("   round %d: Direct3DCreate8 failed\n",r);capfail++;continue;}
  c=caps_tnl(d3d,&dc);((F0)VT(d3d,D3D_REL))(d3d);
  if(c<0)capfail++;else if(!c){notnl++;say("   round %d: the caps lack T&L (DevCaps %08lX; the timing here %u clocks)\n",r,dc,t);}}
 RegDeleteValueA(k,"VXFPUT");RegCloseKey(k);
 say("rounds %d: single timings over 200,000 clocks %d (the slowest %u); caps without T&L %d; caps not read %d\n",rounds,slow1,worst,notnl,capfail);
 if(have&&phases(q1)){int j;
  say("the driver: verdicts %lu (the last reason %lu: 1 CR0.EM, 2 x87 slow, 4 STMXCSR); slow verdicts timed again %lu, removed by a fast timing %lu\n",
   q1[711]-q0[711],q1[714]&0xFF,q1[1120]-q0[1120],q1[1121]-q0[1121]); /* (710 / 715 count Creates only: the rounds make no device) */
  if(q1[1104]){say("   the last slow verdict's %lu timings:",q1[1104]);for(j=0;j<15&&j<(int)q1[1104];j++)say(" %lu",q1[1105+j]);say("\n");}}
 if(capfail)wrong("the caps were not read in every round");
 /* the device: hardware vertex processing must be made, with T&L */
 {void *d3d=create(220),*dev=0;MODE mode;PP pp;WNDCLASS wc;HWND wnd;HRESULT hr;U32 dc=0;int c;
  if(!d3d){wrong("Direct3DCreate8 failed");}
  else{memset(&mode,0,sizeof(mode));((HRESULT(__stdcall*)(void*,U32,MODE*))VT(d3d,D3D_MODE))(d3d,0,&mode);
   memset(&wc,0,sizeof(wc));wc.lpfnWndProc=DefWindowProc;wc.hInstance=GetModuleHandle(0);wc.lpszClassName="VXFPUT";RegisterClass(&wc);
   wnd=CreateWindow("VXFPUT","VXFPUT",WS_OVERLAPPED|WS_CAPTION|WS_VISIBLE,40,40,136,156,0,0,wc.hInstance,0);
   memset(&pp,0,sizeof(pp));pp.bw=128;pp.bh=128;pp.bfmt=mode.format;pp.bcount=1;pp.swap=1;pp.wnd=wnd;pp.windowed=1;
   c=caps_tnl(d3d,&dc);
   hr=((HRESULT(__stdcall*)(void*,U32,U32,HWND,U32,PP*,void**))VT(d3d,D3D_CREATEDEV))(d3d,0,1,wnd,0x40,&pp,&dev);
   say("the hardware-processing device: CreateDevice %08lX; the caps before it: DevCaps %08lX (%s)\n",(U32)hr,dc,c>0?"T&L":"no T&L");
   if(c<=0)wrong("the caps show no hardware T&L after the rounds (a verdict left standing)");
   if(hr||!dev)wrong("the hardware-vertex-processing device was refused");
   if(dev)((F0)VT(dev,D3D_REL))(dev);
   ((F0)VT(d3d,D3D_REL))(d3d);DestroyWindow(wnd);}}
 if(notnl)say("   (%d round(s) saw a verdict standing at their caps query: the stall outlasted the check's five rounds there)\n",notnl);
 say("\nSUMMARY: %s (%d wrong)\n",fails?"WRONG":"PASSED",fails);
 if(logf)fclose(logf);return fails?1:0;
}
