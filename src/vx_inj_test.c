/* VXINJ v1.0 (driver .890, CRITIQUE_R15D_888 R10-313): the VxD's one-shot test injections fire only for the process that armed them.
 * Before .890 a one-shot (VXDDFIX's refusal of the next exclusive-mode disable, VXFLIPF's lost flip and flip without a blank) armed and
 * never taken, the tester gone, failed the next program's call once. The run, no screen change:
 *  1. this process arms two: the refusal (2D_CTRL FFFFFD20) and the lost flip (BC 4B90000);
 *  2. a child (VXINJ CHILD, another process) sends an exclusive-mode disable (2D_CTRL FD000000) and a flip reset (VXF_RESET): both must
 *     succeed (the one-shots are not its own);
 *  3. this process sends the same two: the disable is refused once (error 31) and the reset answers LOST once; each again succeeds.
 * Writes VXINJ.LOG beside the program; the last line says PASSED or FAILED. */
#include <windows.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <stdint.h>
#include "vx855_flip.h"
#define VX_IOCTL_2D_CTRL 0x85500012UL

static FILE *logf;static int fails;
static void say(const char *f,...) {va_list a;va_start(a,f);vprintf(f,a);va_end(a);if(logf){va_start(a,f);vfprintf(logf,f,a);va_end(a);fflush(logf);}}
static HANDLE vxd(void) {return CreateFileA("\\\\.\\VX85598",0,0,0,OPEN_EXISTING,0,0);}
/* the exclusive-mode disable: 1 taken, 0 refused (error 31), -1 another failure */
static int disable(HANDLE v,DWORD *err) {DWORD in=0xFD000000UL,o[4],g=0;BOOL ok;memset(o,0,sizeof(o));ok=DeviceIoControl(v,VX_IOCTL_2D_CTRL,&in,4,o,16,&g,0);*err=ok?0:GetLastError();return ok?1:*err==31?0:-1;}
static DWORD reset(HANDLE v) {vxf_request rq;DWORD r[VXF_REPLY_DWORDS],g=0;memset(&rq,0,sizeof(rq));rq.cb=sizeof(rq);rq.cmd=VXF_RESET;memset(r,0xFF,sizeof(r));
 if(!DeviceIoControl(v,VX_IOCTL_FLIP,&rq,sizeof(rq),r,sizeof(r),&g,0))return 0xFFFFFFFFUL;return r[VXF_R_RESULT];}

int main(int argc,char **argv) {
 char path[MAX_PATH],*p;HANDLE v;DWORD e=0,in[2],o[8],g=0,rr;int d;
 if(argc>1&&!lstrcmpiA(argv[1],"CHILD")){int bad=0;v=vxd();if(v==INVALID_HANDLE_VALUE)return 8;
  if(disable(v,&e)!=1)bad|=1;if(reset(v)!=VXF_OK)bad|=2;CloseHandle(v);return bad;}
 GetModuleFileName(0,path,MAX_PATH);p=strrchr(path,'\\');strcpy(p?p+1:path,"VXINJ.LOG");logf=fopen(path,"w");
 say("VXINJ v1.0 (driver .890, R10-313): the VxD's one-shot injections fire only for the process that armed them\n");
 v=vxd();if(v==INVALID_HANDLE_VALUE){say("the VxD does not open\nFAILED\n");if(logf)fclose(logf);return 1;}
 in[0]=0xFFFFFD20UL;memset(o,0,sizeof(o));if(!DeviceIoControl(v,VX_IOCTL_2D_CTRL,in,4,o,16,&g,0)||o[0]!=1){say("arming the refusal failed WRONG\n");fails++;}
 in[0]=0xBC;in[1]=0x4B90000UL;memset(o,0,sizeof(o));if(!DeviceIoControl(v,0x85500022UL,in,8,o,32,&g,0)||(o[0]&0xFF)!=0xBC){say("arming the lost flip failed WRONG\n");fails++;}
 say("armed in this process: the exclusive-mode disable's refusal and the lost flip\n");
 {STARTUPINFOA si;PROCESS_INFORMATION pi;char cmd[MAX_PATH+16];DWORD code=99;
  GetModuleFileNameA(0,cmd,MAX_PATH);strcat(cmd," CHILD");memset(&si,0,sizeof(si));si.cb=sizeof(si);
  if(CreateProcessA(0,cmd,0,0,FALSE,0,0,0,&si,&pi)){WaitForSingleObject(pi.hProcess,20000);GetExitCodeProcess(pi.hProcess,&code);CloseHandle(pi.hThread);CloseHandle(pi.hProcess);}
  say("another process: its disable %s, its flip reset %s: %s\n",code&1?"refused":"taken",code&2?"not OK (LOST)":"OK",code==0?"ok":"WRONG (it took this process's one-shot)");if(code)fails++;}
 d=disable(v,&e);say("this process: the disable %s (want refused, error 31): %s\n",d==1?"taken":d==0?"refused":"failed otherwise",d==0?"ok":"WRONG");if(d!=0)fails++;
 d=disable(v,&e);say("this process again: the disable %s (want taken): %s\n",d==1?"taken":d==0?"refused":"failed otherwise",d==1?"ok":"WRONG");if(d!=1)fails++;
 rr=reset(v);say("this process: the flip reset answers %lu (want %d, LOST): %s\n",rr,VXF_LOST,rr==VXF_LOST?"ok":"WRONG");if(rr!=VXF_LOST)fails++;
 rr=reset(v);say("this process again: the flip reset answers %lu (want %d, OK): %s\n",rr,VXF_OK,rr==VXF_OK?"ok":"WRONG");if(rr!=VXF_OK)fails++;
 CloseHandle(v);
 say("%s (%d WRONG)\n",fails?"FAILED":"PASSED",fails);if(logf)fclose(logf);return fails?1:0;
}
