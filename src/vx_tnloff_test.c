/* VXTNLOFF v1.0 (driver .888, CRITIQUE_R15C_888 R10-299): DirectX 8 and pixel shaders with the driver's T&L off.
 * Before .888 the HAL asked the VxD for the DirectX 8 DDI and the pixel and vertex shaders only when its T&L was on: with T&L off
 * (a processor without SSE2) DirectX 8 games got no DirectX 8 DDI and no pixel shaders, though neither needs the driver's T&L.
 * The run, twice: T&L forced off through the VxD (BC 4E20002, a tester's override), then the board as it is (4E20004 clears it).
 * Each pass sets 640 x 480 x 32, then x 16 (always a mode change: the HAL is set up again and reads the override), then checks through Direct3D 8:
 * the DirectX 8 DDI on (VX_D3D_QueryPhases word 560), PixelShaderVersion 1.x offered; with T&L off, D3DDEVCAPS_HWTRANSFORMANDLIGHT and
 * the vertex shaders not offered (R10-290). The desktop and the override are put back at the end. Writes VXTNLOFF.LOG beside the program;
 * the last line says PASSED or FAILED. */
#include <windows.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

typedef unsigned long U32;
#define VT(o,i) (((void**)(*(void***)(o)))[i])
enum {D3D_REL=2,D3D_CAPS=13};
static FILE *logf;static int fails,skips;
static void say(const char *f,...) {va_list a;va_start(a,f);vprintf(f,a);va_end(a);if(logf){va_start(a,f);vfprintf(logf,f,a);va_end(a);fflush(logf);}}
static int vxd_bc(DWORD code,DWORD *o8) {HANDLE v=CreateFileA("\\\\.\\VX85598",0,0,0,OPEN_EXISTING,0,0);DWORD in[2],got=0;int ok;
 if(v==INVALID_HANDLE_VALUE)return 0;in[0]=0xBC;in[1]=code;memset(o8,0,32);ok=DeviceIoControl(v,0x85500022UL,in,8,o8,32,&got,0)&&(o8[0]&0xFF)==0xBC&&o8[1]==code;CloseHandle(v);return ok;}

static void one_pass(void *(__stdcall *create)(U32),DWORD (WINAPI *qp)(DWORD*,DWORD),int off) {
 static U32 caps[80];static DWORD ph[1200];DEVMODE dm;void *d3d;HRESULT hr;U32 vs,ps;DWORD o[8];
 if(!vxd_bc(off?0x4E20002UL:0x4E20004UL,o)||o[2]!=(DWORD)(off?1:0)){say("== T&L %s: the VxD does not take the override (not driver .888?) WRONG\n",off?"forced off":"as the board has it");fails++;return;}
 memset(&dm,0,sizeof(dm));dm.dmSize=sizeof(dm);dm.dmPelsWidth=640;dm.dmPelsHeight=480;dm.dmBitsPerPel=32;dm.dmFields=DM_PELSWIDTH|DM_PELSHEIGHT|DM_BITSPERPEL;
 ChangeDisplaySettings(&dm,CDS_FULLSCREEN);Sleep(500);dm.dmBitsPerPel=16; /* through 32 bits to 16: always a real mode change, whatever the desktop was */
 if(ChangeDisplaySettings(&dm,CDS_FULLSCREEN)!=DISP_CHANGE_SUCCESSFUL){say("== T&L %s: 640x480x%d could not be set: not run\n",off?"forced off":"on",(int)dm.dmBitsPerPel);skips++;return;}
 Sleep(1500);
 d3d=create(220);if(!d3d)d3d=create(120);
 if(!d3d){say("== T&L %s: Direct3DCreate8 failed WRONG\n",off?"forced off":"on");fails++;return;}
 memset(caps,0,sizeof(caps));hr=((HRESULT(__stdcall*)(void*,U32,U32,U32*))VT(d3d,D3D_CAPS))(d3d,0,1,caps);
 vs=caps[49]&0xFFFF;ps=caps[51]&0xFFFF;
 say("== T&L %s (%lu-bit desktop): GetDeviceCaps %08lX, DevCaps %08lX (hardware T&L %s), vertex shaders %lX, pixel shaders %lX\n",off?"forced off":"as the board has it",(U32)dm.dmBitsPerPel,(U32)hr,caps[7],(caps[7]&0x10000UL)?"offered":"not offered",vs,ps);
 if(hr){fails++;say("  GetDeviceCaps failed WRONG\n");}
 {const int dx8=qp&&qp(ph,1200)>560?(int)ph[560]:-1;
  say("  the DirectX 8 DDI: %s\n",dx8<0?"not known (VXDDRAW.DLL does not answer)":dx8?"on: ok":"OFF WRONG");if(!dx8)fails++;}
 {const int ok=ps>=0x101&&ps<0x200;say("  pixel shaders 1.x offered: %s\n",ok?"ok":"WRONG");if(!ok)fails++;}
 if(off){const int ok=!(caps[7]&0x10000UL)&&!vs;say("  hardware T&L and vertex shaders not offered with T&L off: %s\n",ok?"ok":"WRONG");if(!ok)fails++;}
 ((U32(__stdcall*)(void*))VT(d3d,D3D_REL))(d3d);
}

int main(void) {
 char path[MAX_PATH],*p;HMODULE d8,h=0;void *(__stdcall *create)(U32);DWORD (WINAPI *qp)(DWORD*,DWORD)=0;DWORD o[8];
 GetModuleFileName(0,path,MAX_PATH);p=strrchr(path,'\\');strcpy(p?p+1:path,"VXTNLOFF.LOG");logf=fopen(path,"w");
 say("VXTNLOFF v1.0 (driver .888, R10-299): the DirectX 8 DDI and pixel shaders with the driver's T&L off\n");
 {char dll[MAX_PATH];UINT n=GetSystemDirectoryA(dll,MAX_PATH-16);if(n&&n<MAX_PATH-16){strcpy(dll+n,dll[n-1]=='\\'?"VXDDRAW.DLL":"\\VXDDRAW.DLL");h=LoadLibraryA(dll);}
  qp=h?(DWORD (WINAPI *)(DWORD*,DWORD))GetProcAddress(h,"VX_D3D_QueryPhases"):0;}
 d8=LoadLibrary("d3d8.dll");create=d8?(void*(__stdcall*)(U32))GetProcAddress(d8,"Direct3DCreate8"):0;
 if(!create){say("d3d8.dll / Direct3DCreate8 not found (DirectX 8 or later is needed)\nFAILED\n");if(logf)fclose(logf);return 1;}
 one_pass(create,qp,1);one_pass(create,qp,0);
 vxd_bc(0x4E20004UL,o); /* the override cleared whatever happened */
 ChangeDisplaySettings(0,0); /* the desktop as it was (the HAL set up again with the board's T&L) */
 say("%s (%d WRONG, %d passes not run)\n",fails?"FAILED":skips?"PASSED (in part)":"PASSED",fails,skips);
 if(logf)fclose(logf);return fails?1:0;
}
