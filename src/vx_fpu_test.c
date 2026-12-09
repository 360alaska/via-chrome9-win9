/* VXFPU v1.0 (driver .818): is a new program's floating point the processor's own, or Windows' emulator?
 * After a long VXCRACK run on .816 every new program failed: Direct3D 8 would not load (LoadLibrary("d3d8.dll"): ERROR_DLL_INIT_FAILED) and
 * the OpenGL screensavers crashed in KERNEL32 (bffae1c2): the x87 emulator was running the new programs' floating point and read the
 * driver's STMXCSR as an FILD. This program, started fresh each time, shows what a new program gets:
 *   1. CR0.EM, MP and TS (SMSW): EM set means every x87 instruction goes to the emulator;
 *   2. the x87's speed: 4000 multiply-adds timed with RDTSC (the processor's own: about 3 to 10 clocks each; the emulator: hundreds);
 *   3. the x87 control and status words and MXCSR as the program starts;
 *   4. STMXCSR, LDMXCSR and an SSE add, each under an exception handler (a fault is reported, not fatal);
 *   5. LoadLibrary("d3d8.dll") and its error code.
 * Use: run it after a restart (VXFPU BOOT), then after VXCRACK (VXFPU AFTER). If AFTER says EMULATED, restart, and run VXCRACK one section
 * at a time (7, 8, G, W), VXFPU after each, to find the section that leaves it so.
 * Log: VXFPU.LOG beside the program (each run appended, with its label). Exit code: 0 the processor's own and everything loaded, 1 anything else.
 * Copyright (c) 2026 360ALASKA. MIT; see LICENSE. */
#include <windows.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

static FILE *logf;
static void say(const char *f,...) {char b[1024];va_list a;va_start(a,f);_vsnprintf(b,sizeof(b)-1,f,a);b[sizeof(b)-1]=0;va_end(a);fputs(b,stdout);if(logf){fputs(b,logf);fflush(logf);}}

unsigned long fp_smsw(void);
#pragma aux fp_smsw="smsw ax" "movzx eax,ax" value [eax];
void fp_rdtsc(unsigned long *lo,unsigned long *hi);
#pragma aux fp_rdtsc=".586" "rdtsc" "mov [esi],eax" "mov [edi],edx" parm [esi] [edi] modify [eax edx];
unsigned long fp_cw(void);
#pragma aux fp_cw="sub esp,4" "fnstcw [esp]" "pop eax" "and eax,0FFFFh" value [eax];
unsigned long fp_sw(void);
#pragma aux fp_sw="fnstsw ax" "and eax,0FFFFh" value [eax];
unsigned long fp_stmx(void);
#pragma aux fp_stmx=".686" ".xmm2" "sub esp,4" "stmxcsr [esp]" "pop eax" value [eax];
void fp_ldmx(unsigned long v);
#pragma aux fp_ldmx=".686" ".xmm2" "push eax" "ldmxcsr [esp]" "add esp,4" parm [eax];
void fp_addps(float *v);
#pragma aux fp_addps=".686" ".xmm2" "movups xmm0,[eax]" "addps xmm0,xmm0" "movups [eax],xmm0" parm [eax];
void fp_cpuid(unsigned long leaf,unsigned long *r);
#pragma aux fp_cpuid=".586" "push ebx" "push edi" "mov edi,esi" "cpuid" "mov [edi],eax" "mov [edi+4],ebx" "mov [edi+8],ecx" "mov [edi+12],edx" "pop edi" "pop ebx" parm [eax] [esi] modify [eax ecx edx];

static unsigned long long tsc(void) {unsigned long lo,hi;fp_rdtsc(&lo,&hi);return ((unsigned long long)hi<<32)|lo;}

int main(int argc,char **argv) {
 char path[MAX_PATH],*sl;unsigned long cr0,cw,sw,mx=0,r[4],ln,i;unsigned long long t0,t1,c0,c1;DWORD k0,k1,mhz;
 volatile double a=1.0000001,b=0.9999999,s=0.0;int sse=0,sse2=0,bad=0,emu=0,v;float f4[4]={1.0f,2.0f,3.0f,4.0f};HMODULE h;DWORD err;
 GetModuleFileNameA(0,path,sizeof(path));sl=strrchr(path,'\\');if(sl)strcpy(sl+1,"VXFPU.LOG");else strcpy(path,"VXFPU.LOG");logf=fopen(path,"a");
 {SYSTEMTIME st;GetLocalTime(&st);say("\nVXFPU v1.0 (driver .818) %s, %04u-%02u-%02u %02u:%02u:%02u, up %lu s\n",argc>1?argv[1]:"(no label)",st.wYear,st.wMonth,st.wDay,st.wHour,st.wMinute,st.wSecond,GetTickCount()/1000UL);}
 /* what the program started with, before it does any floating point of its own */
 cw=fp_cw();sw=fp_sw();
 fp_cpuid(0,r);if(r[0]>=1){fp_cpuid(1,r);sse=(r[3]>>25)&1;sse2=(r[3]>>26)&1;}
 cr0=fp_smsw();
 say("1. CR0: EM %lu, MP %lu, TS %lu (%s)\n",(cr0>>2)&1,(cr0>>1)&1,(cr0>>3)&1,(cr0&4)?"EMULATED: every x87 instruction goes to Windows' emulator":"the processor's own x87");
 if(cr0&4)emu=1;
 /* the processor's clock, to put the timing in clocks a multiply-add */
 k0=GetTickCount();while((k1=GetTickCount())==k0);c0=tsc();while(GetTickCount()-k1<200);c1=tsc();mhz=(DWORD)((c1-c0)/200000ULL);
 t0=tsc();for(i=0;i<4000;i++)s=s*a+b;t1=tsc();ln=(unsigned long)(t1-t0);
 say("2. x87: 4000 multiply-adds in %lu clocks (%lu.%lu a multiply-add, at %lu MHz): %s\n",ln,ln/4000UL,(ln%4000UL)/400UL,mhz,ln>2000000UL?"EMULATED (the processor's own takes under 100,000)":"the processor's own");
 if(ln>2000000UL)emu=1;
 say("3. at main (after the C library's start-up): x87 control word %04lX (%s), status word %04lX\n",cw,cw==0x027F?"Windows' default":cw==0x037F?"the FNINIT default":"other",sw);
 say("   CPUID: SSE %d, SSE2 %d\n",sse,sse2);
 if(sse){
  v=0;_try{mx=fp_stmx();v=1;}_except(EXCEPTION_EXECUTE_HANDLER){say("4. STMXCSR: EXCEPTION %08lX (an SSE instruction faulted: the operating system has not enabled SSE, or the emulator took it)\n",(unsigned long)GetExceptionCode());bad=1;}
  if(v){say("4. STMXCSR: %08lX (%s)\n",mx,mx==0x1F80UL?"the default":"not the default 1F80");
   v=0;_try{fp_ldmx(0x1F80UL);fp_ldmx(mx);v=1;}_except(EXCEPTION_EXECUTE_HANDLER){say("   LDMXCSR: EXCEPTION %08lX\n",(unsigned long)GetExceptionCode());bad=1;}
   if(v)say("   LDMXCSR: works\n");
   v=0;_try{fp_addps(f4);v=1;}_except(EXCEPTION_EXECUTE_HANDLER){say("   ADDPS: EXCEPTION %08lX\n",(unsigned long)GetExceptionCode());bad=1;}
   if(v)say("   ADDPS: %s (%g %g %g %g)\n",f4[0]==2.0f&&f4[1]==4.0f&&f4[2]==6.0f&&f4[3]==8.0f?"right":"WRONG",f4[0],f4[1],f4[2],f4[3]);
   if(v&&!(f4[0]==2.0f&&f4[1]==4.0f&&f4[2]==6.0f&&f4[3]==8.0f))bad=1;}
 } else say("4. no SSE on this processor: STMXCSR not tried\n");
 SetLastError(0);h=LoadLibraryA("d3d8.dll");err=GetLastError();
 if(h){say("5. LoadLibrary(\"d3d8.dll\"): loaded\n");FreeLibrary(h);}
 else{say("5. LoadLibrary(\"d3d8.dll\"): FAILED, error %lu%s\n",err,err==ERROR_DLL_INIT_FAILED?" (ERROR_DLL_INIT_FAILED: a DLL's start-up failed)":err==ERROR_MOD_NOT_FOUND?" (not installed: DirectX 8 or later is needed)":"");if(err!=ERROR_MOD_NOT_FOUND)bad=1;}
 say("   x87 control word now %04lX, status word %04lX\n",fp_cw(),fp_sw());
 say("RESULT: %s\n",emu?"EMULATED: new programs' floating point runs in Windows' emulator":bad?"the processor's own floating point, but something above failed":"the processor's own floating point; everything loaded");
 (void)s;if(logf)fclose(logf);
 return emu||bad;
}
