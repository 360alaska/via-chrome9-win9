/* VXGL.DLL: the ICD entry points (Drv*), pixel formats, the VxD and DirectDraw objects, the window buffers and the swap (v10.239).
 * Windows 98's opengl32.dll asks the display driver for the ICD's name (escape OPENGL_GETINFO: "VX855GL"), finds the DLL under
 * HKLM\Software\Microsoft\Windows\CurrentVersion\OpenGLdrivers, value VX855GL = VXGL.DLL, and calls the Drv* functions here.
 * .530: HKLM\Software\VX85598 holds only VXGL_LOG and VXGL_FRAMELOG (.817: VXGL_SAMPLE removed; .816: ACCEL_OPENGL_TSCPROF) for this DLL (ACCEL_OPENGL and
 * ACCEL_OPENGL_HW were removed: the ICD always loads and always draws with the hardware). */
#include "vxgl.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include "glapi.h"
#include "context.h"

static const GUID iid_dd7={0x15e65ec0,0x3b9c,0x11d2,{0xb9,0x2f,0x00,0x60,0x97,0x97,0xea,0x5b}}; /* IID_IDirectDraw7 (not in Watcom's dxguid.lib) */
HANDLE vxgl_vxd=INVALID_HANDLE_VALUE;
LPDIRECTDRAW7 vxgl_dd;
static LPDIRECTDRAWSURFACE7 primary;
static LPDIRECTDRAWCLIPPER clipper;
DWORD vxgl_vram_linear,vxgl_vram_size;
static DWORD (WINAPI *dd_surface)(void*,DWORD*,DWORD*); /* VXDDRAW.DLL VX_DD_Surface (v10.241) */
static DWORD (WINAPI *dd_splane)(void*,DWORD*,DWORD*);  /* VX_DD_StencilPlane (v10.245) */
static DWORD (WINAPI *dd_present)(DWORD); /* VX_DD_Present (v10.424): the swap's blits to the screen run asynchronously; 0 with an older VXDDRAW */
int vxgl_hw_enabled=1;
int vxgl_sse_ok=0;unsigned long vxgl_sse_cr4,vxgl_sse_edx; /* v10.359 */
static int log_on;
static CRITICAL_SECTION lock,engine;
/* .821 (VXREV v1.0 test 3: two threads with shared lists hung on the VX900 and faulted on the VX855, the logs saying neither which thread
 * nor where): who holds each lock and who waits for which, for VXGL_LockState (VXREV v1.1 prints it when a thread does not finish).
 * Mesa's locks hold their owner's thread id (glthread.h); the engine and list locks keep theirs here. Waiters: a thread id, then what it
 * waits for (1 the engine lock, 2 the list lock, else the Mesa lock's address). Writes only on the way into a wait and out of it. */
#define LK_WAITERS 8
static volatile LONG lk_tid[LK_WAITERS],lk_on[LK_WAITERS],lk_self,lk_waits;
static volatile LONG engine_owner,engine_depth,list_owner,list_depth;
static int lk_enter(LONG me,LONG on) {int k;for(k=0;k<LK_WAITERS;k++)if(!_glthread_vx_cas(&lk_tid[k],me)){lk_on[k]=on;InterlockedIncrement((LPLONG)&lk_waits);return k;}return -1;}
static void lk_leave(int k) {if(k>=0){lk_on[k]=0;InterlockedExchange((LPLONG)&lk_tid[k],0);}}
void vxgl_spin_wait(volatile LONG *m) {
 const LONG me=(LONG)GetCurrentThreadId();int k;
 if(*m==me)InterlockedIncrement((LPLONG)&lk_self); /* this thread holds it already: the wait below never ends */
 k=lk_enter(me,(LONG)m);
 /* .822 (Mesa patches for .821, 3b): Sleep(0) gives the time slice only to a thread of the same priority; a waiter above the holder's
  * priority (a foreground boost, a raised game thread) never let it run. After 16 tries a tick's sleep, which lets any thread run */
 {int tries=0;while(_glthread_vx_cas(m,me))Sleep(++tries>16?1:0);}
 lk_leave(k);
}
static void list_lock(void) {const LONG me=(LONG)GetCurrentThreadId();int k=-1;if(list_owner&&list_owner!=me)k=lk_enter(me,2);EnterCriticalSection(&lock);lk_leave(k);list_owner=me;list_depth++;}
static void list_unlock(void) {if(--list_depth==0)list_owner=0;LeaveCriticalSection(&lock);}
static vxgl_fb *fbs;
static int desktop_bpp; /* read again at each DescribePixelFormat/SetPixelFormat: a game may change the mode after loading the ICD */
void vxgl_screen_bpp(void);

/* ---------------------------------------------------------------- log (HKLM\Software\VX85598 VXGL_LOG = 1: C:\VXGL.LOG) */
/* v10.330 (review #42): a line's end-of-file seek and write as one: a critical section between this process's threads (logcs_ok once
 * DLL attach made it) and a lock of one byte far past the end between processes (a screen saver's preview and settings), a few tries,
 * the line written anyway after them */
static CRITICAL_SECTION logcs;static int logcs_ok;
extern int vxgl_ftrace; /* .591 (vxgl_mesa.c) */
static HANDLE log_f=INVALID_HANDLE_VALUE;
static void log_close(void) {if(log_f!=INVALID_HANDLE_VALUE){CloseHandle(log_f);log_f=INVALID_HANDLE_VALUE;}} /* .817 (H7) */
void vxgl_log(const char *fmt,...) {
#define f log_f
 char b[512];va_list a;DWORD n;int k,locked=0;
 if(!log_on)return;
 if(logcs_ok)EnterCriticalSection(&logcs);
 if(f==INVALID_HANDLE_VALUE){f=CreateFileA("C:\\VXGL.LOG",GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,0,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,0);if(f==INVALID_HANDLE_VALUE){log_on=0;goto out;}}
 /* v10.259: every line with its process and thread, appended at the end each time (a screen saver's preview and its settings are two processes sharing the file) */
 k=_snprintf(b,40,"[%lX:%lX] ",(unsigned long)GetCurrentProcessId(),(unsigned long)GetCurrentThreadId());
 va_start(a,fmt);n=(DWORD)_vsnprintf(b+k,sizeof(b)-2-k,fmt,a);va_end(a);if(n>sizeof(b)-2-k)n=sizeof(b)-2-k;n+=k;
 for(k=0;k<100&&!(locked=LockFile(f,0x7FFFFFF0UL,0,1,0)!=0);k++)Sleep(k<4?0:1);
 if(!locked)goto out; /* .900L (R18_900K Q01 B12): not written without the lock (another process's line could be cut into); about 100 ms tried first */
 /* v10.271: at most 4 MB (VXGL_LOG was left on through a session: 80 MB, the engine/software switches of every draw) */
 {DWORD at=SetFilePointer(f,0,0,FILE_END);if(at!=0xFFFFFFFFUL&&at>=(4UL<<20)){static int said;if(!said++){static const char full[]="(VXGL.LOG at 4 MB: no more lines this time)\r\n";WriteFile(f,full,sizeof(full)-1,&n,0);}}
  else WriteFile(f,b,n,&n,0);}
 if(locked)UnlockFile(f,0x7FFFFFF0UL,0,1,0);
out:
 if(logcs_ok)LeaveCriticalSection(&logcs);
}
#undef f
/* .847 (outside VXGL review 2c): a value too long for the buffer: GetEnvironmentVariableA returns the size it needs and leaves the buffer
 * unterminated (strtoul read past it); used only when it fits */
static int env_ok(DWORD r,DWORD size) {return r>0&&r<size;}
static void glcompat_log(unsigned y,unsigned n,unsigned len) {static LONG said;if(InterlockedExchange(&said,1))return; /* .870 (R9-19): once, between threads too */{const unsigned e=(!y||y>=2010U)?0U:y<1995U?1999U:y; /* .871 (CRITIQUE_R9_868_B R9-31): the year that applies, beside the value given (ext_listed's rule) */
 if(e)vxgl_log("GLCOMPAT %u (in effect: %u): %u extensions, %u characters\n",y,e,n,len);else vxgl_log("GLCOMPAT %u (off): %u extensions, %u characters\n",y,n,len);}} /* .867: one line, the first string built */
/* .871 (CRITIQUE_R9_868_B R9-31): a number in an environment variable: decimal digits only, or 0x followed by hexadecimal digits; the whole
 * string, nothing after it, no overflow past 32 bits */
static int env_num(const char *s,DWORD *out) {DWORD v=0;int n=0;
 if(s[0]=='0'&&(s[1]=='x'||s[1]=='X')){for(s+=2;*s;s++,n++){const int d=*s>='0'&&*s<='9'?*s-'0':*s>='a'&&*s<='f'?*s-'a'+10:*s>='A'&&*s<='F'?*s-'A'+10:-1;if(d<0||v>0x0FFFFFFFUL)return 0;v=(v<<4)|(DWORD)d;}}
 else for(;*s;s++,n++){if(*s<'0'||*s>'9'||v>429496729UL||(v==429496729UL&&*s>'5'))return 0;v=v*10+(DWORD)(*s-'0');}
 if(!n)return 0;*out=v;return 1;}
static DWORD reg_dword(const char *name,DWORD def) {
 HKEY k;DWORD v=def,t,n=4;char e[16];
 /* v10.358: an environment variable of the same name (decimal, or hexadecimal after 0x) wins over the registry, for this process only:
  * test programs (VXGAME) compare settings without changing the machine's (as VXGL_HW, v10.310) */
 if(env_ok(GetEnvironmentVariableA(name,e,sizeof(e)),sizeof(e))&&e[0]){DWORD x;if(env_num(e,&x))return x;} /* .871 (R9-31): the whole string, decimal or 0x hex, no
  * overflow; "02000" is decimal 2000; anything else ("-1", "1999xyz", octal never) ignored: the registry's value */
 if(RegOpenKeyExA(HKEY_LOCAL_MACHINE,"Software\\VX85598",0,KEY_READ,&k)==ERROR_SUCCESS){if(RegQueryValueExA(k,name,0,&t,(BYTE*)&v,&n)!=ERROR_SUCCESS||t!=REG_DWORD||n!=4)v=def;RegCloseKey(k);} /* .890 (CRITIQUE_R15D_888 R10-320a): a REG_DWORD shorter than 4 bytes (part of v written) is the default */
 return v;
}

/* ---------------------------------------------------------------- the VxD */
static int vxd_open(void) {
 /* .729 (review of .723, #10): opened under the lock, so two threads cannot both open it (one handle leaked) */
 if(vxgl_vxd==INVALID_HANDLE_VALUE){list_lock();if(vxgl_vxd==INVALID_HANDLE_VALUE)vxgl_vxd=CreateFileA("\\\\.\\VX85598",0,0,NULL,OPEN_EXISTING,0,NULL);list_unlock();}
 return vxgl_vxd!=INVALID_HANDLE_VALUE;
}
#pragma aux tsc_low = 0x0F 0x31 value [eax] modify [edx];
unsigned long tsc_low(void);
#pragma aux tsc64 = 0x0F 0x31 value [edx eax] modify [];
unsigned __int64 tsc64(void);
/* v10.497 (board, VXFLAT v2.4: one 30 ms frame at the same frame every run): each VxD call timed (TSC, always), the longest kept with its code,
 * the busy retries and the waits of a millisecond counted (VXGL_StallStats; VXFLAT reads it after every frame) */
static volatile int st_want; /* .888 (S124): set by the first VXGL_StallStats (a monitor reads them) */
static unsigned long st_max,st_code,st_calls,st_busy,st_sleep;static unsigned __int64 st_total64; /* .881 (S77; .883 hard-coded): the total as an integer (no FPU load and store a call); read as the sum of both */
/* .900L (R18_900K Q01 B6): vxd_call_n also gives the reply's length (a short reply is zero-filled, and VX3DN_OK is 0) */
static int vxd_call_n(DWORD code,const void *in,DWORD n,void *out,DWORD z,DWORD *gotp) {
 DWORD got=0;unsigned long t0,d;BOOL r;HANDLE used;
 if(!vxd_open())return 0;
 used=vxgl_vxd;
 if(!st_want&&!log_on)r=DeviceIoControl(used,code,(void*)in,n,out,z,&got,0); /* .888 (S124; .896 fixed on, T893 noise): no timing and no log lock while no monitor has asked (VXGL_StallStats) and the log is off */
 else{
 t0=tsc_low();r=DeviceIoControl(used,code,(void*)in,n,out,z,&got,0);d=tsc_low()-t0;
 if(logcs_ok)EnterCriticalSection(&logcs);st_calls++;st_total64+=d; /* .883: S77 hard-coded */if(d>st_max){st_max=d;st_code=code;}if(logcs_ok)LeaveCriticalSection(&logcs);} /* .837 (E17): the log's call timers under the log lock */
 /* .837 (the advisor's MASTER_836D L12): a failed call no longer closes the handle (another thread read vxgl_vxd unlocked and could use a
  * closed value Windows 98 had given again); it stays open until the process detaches */
 if(gotp)*gotp=r?got:0;
 if(r&&out&&got<z)memset((char*)out+got,0,z-got); /* .846 (outside VXGL review 3k): a shorter answer leaves no stale words behind it */
 return r?1:0;
}
static int vxd_call(DWORD code,const void *in,DWORD n,void *out,DWORD z) {return vxd_call_n(code,in,n,out,z,0);}
int vxgl_vxd_info(vx3dn_info *i) {memset(i,0,sizeof(*i));if(!vxd_call(VX_IOCTL_3DN_INFO,0,0,i,sizeof(*i))||!i->ready)return 0;return 1;} /* .870 (R9-21): the live switch followed */
/* v10.296: VX_IOCTL_2D_ACCESS (vx855_2d.h) action 0 (a wait) with the depth surface's memory, its Coarse Z storage included */
int vxgl_z_written(vxgl_fb *fb) {return vxgl_z_written_at(&fb->sdepth);}
int vxgl_z_written_at(const vx3dn_surface *d) { /* v10.321: any depth surface (a framebuffer object's too) */
 DWORD in[3],rc=0;
 if(!d->format||!d->pitch)return 1; /* no depth surface the engine uses: nothing to tell */
 in[0]=0;in[1]=d->offset;in[2]=VX3DN_CZ_FORMAT(d->format)?VX3DN_CZ_END(d):d->offset+d->pitch*d->height;
 return vxd_call(0x85500017UL,in,12,&rc,4)&&rc!=3; /* v10.301 (review): a failed call is tried again (the flag stays set); .843 (REVIEW_841K 9a B3): VX2D_LOST (3) is a failure too, as vxgl_engine_wait has it */
}
int vxgl_vxd_query(uint32_t op,uint32_t owner,uint32_t *count) { /* v10.315; v10.316: a failure logged with its reason (the call's error, or the VxD's answer); v10.322: the owner */
 DWORD in[2],out[2],t0=0;int ok,tries=0;in[0]=op;in[1]=owner;out[0]=1;out[1]=0;*count=0;
 /* .849 (REVIEW_848C 22b): a query's end answered BUSY (the 2D engine running: any blit from any program) is asked again for up to 500 ms,
  * as the batch send does; the VxD keeps the query open for it. It was taken as "count unavailable": GL_OUT_OF_MEMORY and the object visible */
 for(;;){out[0]=1;out[1]=0;
  if(!(ok=vxd_call(VX_IOCTL_3DN_QUERY,in,8,out,8))||op!=1||out[0]!=VX3DN_BUSY)break;
  if(!t0)t0=GetTickCount();else if(GetTickCount()-t0>500UL)break;Sleep(++tries>8?1:0);} /* .881 (CRITIQUE_R12_880 R10-161): Sleep(0) never yields to a lower-priority thread holding the engine: the lock waits' backoff */
 if(!ok){static int k;if(k++<8)vxgl_log("occlusion query %lu: the VxD call failed, error %lu\n",(unsigned long)op,(unsigned long)GetLastError());return 0;}
 if(out[0]){static int k;if(k++<8)vxgl_log("occlusion query %lu: the VxD answered %08lX%s\n",(unsigned long)op,(unsigned long)out[0],!op&&out[0]==VX3DN_BUSY?" (another context's query counts: this one in software)":"");return 0;}
 *count=out[1];return 1;}
/* v10.302: VX_IOCTL_2D_ACCESS action 0. v10.330 (review #19): 1 only when the VxD answered and did not answer VX2D_LOST (3: the engine
 * could not be reached); the callers then take their own fallback (glFinish locks the surfaces) or try again (rtt_done) */
int vxgl_engine_wait(void) {DWORD in=0,rc=0;const uint32_t m=vxgl_seq_mark();int ok=vxd_call(0x85500017UL,&in,4,&rc,4)&&rc!=3;if(ok)vxgl_seq_idle_to(m);return ok;} /* .848 (REVIEW_847A 1a): only what was given before the wait is finished by it (another thread's packets sent during the wait are not) */ /* v10.366: everything given is finished */
#define vxd_info vxgl_vxd_info
/* the core keeps its batch, template and clip buffers in statics and the engine is one: every use of them is under this recursive
 * lock (a second thread drawing with its own context waits; the swap's SetHWnd and Blt on the shared clipper too) */
void vxgl_engine_lock(void) {const LONG me=(LONG)GetCurrentThreadId();int k=-1;if(engine_owner&&engine_owner!=me)k=lk_enter(me,1);EnterCriticalSection(&engine);lk_leave(k);engine_owner=me;engine_depth++;}
/* .849 (REVIEW_847A 3d, REVIEW_848C 21): while any context's occlusion query counts on the engine, each thread sends what it queued before it
 * lets the engine lock go. The VxD counts a query's draws by its thread (q_before_draw), and a second thread's flush sent the first's
 * queued draws as another thread's: put aside, and the query missed them (or counted the other thread's) */
volatile LONG vxgl_q_active;
/* .900L (R18_900K Q01 B4): the core's open batch too, when it holds this thread's context's draws (the next thread's flush sent them as its
 * own, and the query missed them): sent into the queue first (vxgl_hw_flush, recursive under this hold), then the queue */
extern vxgl_ctx *vxgl_batch_ctx;
void vxgl_engine_unlock(void) {if(engine_depth==1&&vxgl_q_active){if(vxgl_batch_ctx&&vxgl_batch_ctx->owner==(DWORD)engine_owner)vxgl_hw_flush(0);if(vxgl_batch_queued())vxgl_batch_flush();}if(--engine_depth==0)engine_owner=0;LeaveCriticalSection(&engine);}
/* v10.270: the cost of a submit, for VXGL.LOG (VXGL_LOG = 1): the time each takes here (QueryPerformanceCounter: the call into the VxD
 * and back), and at a context's end the VxD's own profile of its draw packets (TEXDBG 77: draws and their TSC cycles; AD: the cycles
 * in four parts: the entry checks, copy, validation and mapping; the sequencer open and clock check; the draw; the close) */
static double q_freq;static double sub_us[2],sub_max[2];static unsigned long sub_n[2],sub_retry;
/* .837 (the advisor's MASTER_836D E17): the counter's rate set once at load (vxgl_dll_main), not by whichever thread timed first; the clock
 * rate made in a local and published once */
static void qpc_init(void){LARGE_INTEGER f;q_freq=QueryPerformanceFrequency(&f)&&f.QuadPart?(double)f.QuadPart:1;}
static double qpc_us(void){LARGE_INTEGER c;if(!QueryPerformanceCounter(&c))return (double)GetTickCount()*1000.0;return (double)c.QuadPart*1e6/q_freq;} /* .900L (R18_900K Q01 B10): a refused read gives the tick count (not an uninitialised value) */
unsigned long vxgl_cycles(void) {return tsc_low();}
int vxgl_tsc_on;double vxgl_tsc[8];unsigned long vxgl_tsc_n[8]; /* .506 */
int vxgl_prof_on(void) {return log_on;}
static int texdbg(uint32_t code,uint32_t *out8) {uint32_t in[1];in[0]=code;memset(out8,0,32);return vxd_call(VX_IOCTL_3DN_TEXDBG,in,4,out8,32);}
double vxgl_prof_us[16];unsigned long vxgl_prof_n[16];double vxgl_prof_texels[2]; /* v10.271: VXGL's own parts (vxgl_mesa.c, vxgl_state.c, vxgl_tris.c): 0 state translations, 1 pipeline runs, 2 the core's primitives, 3 flushes */
/* v10.273: the 2D engine's state as the VxD sees it (VX_IOCTL_2D_STATS 0x85500016, VX_IOCTL_2D_CTRL 0x85500012 query FFFFFE10: the DRV's
 * binding), at each context's start and end: a desktop that draws slowly after an OpenGL program shows here which side stopped using the engine */
static void log_2d(const char *when) {
 uint32_t s[20],b[4],m[4],in=0xFFFFFE10UL;
 if(!log_on)return;
 memset(s,0,sizeof(s));memset(b,0,sizeof(b));
 if(!vxd_call(0x85500016UL,0,0,s,sizeof(s))){vxgl_log("2D engine %s: no answer\n",when);return;}
 (void)vxd_call(0x85500012UL,&in,4,b,16);
 memset(m,0,sizeof(m));in=0xFFFFFE1CUL;(void)vxd_call(0x85500012UL,&in,4,m,16); /* v10.273 */
 vxgl_log("2D engine %s: state %lu, ops %lu, fallbacks %lu, timeouts %lu, resets %lu, last result %08lX; the display driver: bound %lu, enabled %s, BUSY %s, moved in memory %lu times\n",
  when,(unsigned long)s[2],(unsigned long)s[4],(unsigned long)s[5],(unsigned long)s[14],(unsigned long)s[15],(unsigned long)s[19],(unsigned long)(b[0]&1),(b[0]&2)?"no":"yes",(b[0]&4)?"set":"clear",(unsigned long)m[0]);
}
/* .817 (first audit M1): the sampler (VXGL_SAMPLE, an off-by-default diagnostic) removed */
static HINSTANCE vxgl_inst;
static double pf_wall,pf_us[16],pf_sub,pf_tsc[8];static unsigned long pf_n[16]; /* v10.347: prof_frames' last report */
static double prof_wall0; /* v10.347: when the context's profile began (QueryPerformanceCounter microseconds) */
static unsigned __int64 pf_c0; /* v10.497: the TSC at the profile's start (its clock rate from the first report's elapsed time, no wait) */
static void prof_clear(void) {uint32_t o[8];if(!log_on)return;prof_wall0=qpc_us();pf_c0=tsc64();pf_wall=0;{int k;for(k=0;k<16;k++){pf_us[k]=0;pf_n[k]=0;}for(k=0;k<8;k++)pf_tsc[k]=vxgl_tsc[k];}pf_sub=0;memset(vx_d3d_vhist,0,sizeof(vx_d3d_vhist));memset(vx_d3d_cut,0,sizeof(vx_d3d_cut));log_2d("at the start");texdbg(0x77,o);texdbg(0xAD,o);texdbg(0xA4,o);texdbg(0xA9,o);memset(vxgl_prof_us,0,sizeof(vxgl_prof_us));memset(vxgl_prof_n,0,sizeof(vxgl_prof_n));vxgl_prof_texels[0]=vxgl_prof_texels[1]=0;{extern unsigned long vxgl_slow_tx[3][64][2];memset(vxgl_slow_tx,0,sizeof(vxgl_slow_tx));}memset(vxgl_ring_stat,0,sizeof(vxgl_ring_stat));sub_us[0]=sub_us[1]=sub_max[0]=sub_max[1]=0;sub_n[0]=sub_n[1]=0;sub_retry=0;vxgl_batch_calls=vxgl_batch_packets=0;memset(vxgl_batch_flushes,0,sizeof(vxgl_batch_flushes));texdbg(0xC1,o);texdbg(0xC3,o);texdbg(0xC9,o);}
/* v10.347: where a frame's time goes, for VXGL.LOG: every 200 swaps (the steady state: a timedemo, a level) and at the context's end, the
 * wall time against VXGL's own parts: pipeline runs (they hold the state translations, the core's primitives and the VxD's submits),
 * clears, the swap's blit; the rest is outside VXGL (the application, Mesa's front end: glVertex and the like, glTexImage's own copy) */
/* v10.497 (board, VXFLAT v2.4: a 30 ms frame at the 200th swap, every run with VXGL.LOG on): the clock rate from the TSC and the counter since
 * prof_clear, not a 20 ms busy wait in the frame that reports first (the wait only when the profile began too recently to measure).
 * .817 (first audit M2): measured once for every user (prof_report waited 20 ms at every DeleteContext, VXGL_StallStats once more) */
static double mhz_;
static double tsc_mhz(void) {
 if(mhz_<=0){double m=0,dq=qpc_us()-prof_wall0;if(prof_wall0>0&&dq>100000)m=(double)(__int64)(tsc64()-pf_c0)/dq;
  if(m<=0){double t0=qpc_us(),t1;unsigned long c0=tsc_low(),c1;const DWORD g0=GetTickCount(); /* .900L (R18_900K Q01 B10): bounded by the tick count too (a counter that does not move or fails no longer spins for ever) */
   while((t1=qpc_us())-t0<20000&&GetTickCount()-g0<100);c1=tsc_low();m=t1>t0?(double)(c1-c0)/(t1-t0):0;}
  if(m<=0)m=1;mhz_=m;}
 return mhz_;
}
static void prof_frames(int end) {
 double now,mhz,fr,wall,pl,cl,sw,sb;int k;
 if(!log_on)return;
 mhz=tsc_mhz();
 now=qpc_us();if(pf_wall<=0)pf_wall=prof_wall0;
 fr=(double)(vxgl_prof_n[7]-pf_n[7]);wall=now-pf_wall;pl=(vxgl_prof_us[1]-pf_us[1])/mhz;cl=(vxgl_prof_us[6]-pf_us[6])/mhz;sw=(vxgl_prof_us[7]-pf_us[7])/mhz;sb=(sub_us[0]+sub_us[1]-pf_sub)/mhz;
 if(fr>0&&wall>0){
  vxgl_log("frames%s: %.0f in %.2f s (%.1f a second); a frame %.2f ms: pipeline runs %.2f (%.0f%%; the VxD's submits in them %.2f), clears %.2f, the swap %.2f, outside VXGL (the application, Mesa's front end) %.2f (%.0f%%); a frame has %.0f pipeline runs, %.0f primitive calls, %.1f state translations, %.1f texture uploads\n",
   end?" (to the end)":"",fr,wall/1e6,fr*1e6/wall,wall/fr/1000,pl/fr/1000,100*pl/wall,sb/fr/1000,cl/fr/1000,sw/fr/1000,(wall-pl-cl-sw)/fr/1000,100*(wall-pl-cl-sw)/wall,
   (vxgl_prof_n[1]-pf_n[1])/fr,(vxgl_prof_n[2]-pf_n[2])/fr,(vxgl_prof_n[0]-pf_n[0])/fr,(vxgl_prof_n[4]-pf_n[4])/fr);
  /* v10.363: the swap in its parts: settling the buffers (the queued packets sent to the VxD, each after the draw before it), the blit */
  vxgl_log("  the swap's parts a frame: settling the buffers (the queue sent) %.2f ms, the blit %.2f ms, the rest %.2f ms\n",(vxgl_prof_us[13]-pf_us[13])/mhz/fr/1000,
   (vxgl_prof_us[14]-pf_us[14])/mhz/fr/1000,(sw-(vxgl_prof_us[13]-pf_us[13])/mhz-(vxgl_prof_us[14]-pf_us[14])/mhz)/fr/1000);
  /* .511: with ACCEL_OPENGL_TSCPROF the ICD's parts too, as VXFLAT shows them (a real game's frame, not only the synthetic scenes) */
  if(vxgl_tsc_on)vxgl_log("  the ICD's parts a frame (ACCEL_OPENGL_TSCPROF), ms: pipeline runs %.2f; in them triangle-list runs %.2f, strips/polygons/fans %.2f, the SSE pass's transform and lighting %.2f, Mesa's vertex emit %.2f, packets to the VxD %.2f; swaps %.2f\n",
   (vxgl_tsc[0]-pf_tsc[0])/mhz/fr/1000,(vxgl_tsc[1]-pf_tsc[1])/mhz/fr/1000,(vxgl_tsc[2]-pf_tsc[2])/mhz/fr/1000,(vxgl_tsc[3]-pf_tsc[3])/mhz/fr/1000,
   (vxgl_tsc[4]-pf_tsc[4])/mhz/fr/1000,(vxgl_tsc[5]-pf_tsc[5])/mhz/fr/1000,(vxgl_tsc[6]-pf_tsc[6])/mhz/fr/1000);}
 pf_wall=now;for(k=0;k<16;k++){pf_us[k]=vxgl_prof_us[k];pf_n[k]=vxgl_prof_n[k];}pf_sub=sub_us[0]+sub_us[1];for(k=0;k<8;k++)pf_tsc[k]=vxgl_tsc[k];
 if(end)pf_wall=0;
}
void vxgl_prof_swap(void) {if(log_on&&vxgl_prof_n[7]&&vxgl_prof_n[7]%200==0)prof_frames(0);} /* v10.347 */
static void prof_report(void) {
 uint32_t o[8],s[8];double mhz;
 if(!log_on)return;
 log_2d("at the end");
 mhz=tsc_mhz(); /* .817 (M2) */
 vxgl_log("submits: %lu draw packets, %.1f microseconds each here (max %.0f); %lu clears, %.1f each; %lu busy retries\n",
  sub_n[0],sub_n[0]?sub_us[0]/sub_n[0]/mhz:0,sub_max[0]/mhz,sub_n[1],sub_n[1]?sub_us[1]/sub_n[1]/mhz:0,sub_retry);
 if(texdbg(0x77,o)&&o[0]==0x77&&o[1]) {
  vxgl_log("VxD: %lu draw packets, %.1f microseconds each in VX3DN_submit (CPU %.0f MHz); %lu engine writes, %lu status reads, %lu other reads a packet\n",
   (unsigned long)o[1],o[2]*256.0/mhz/o[1],mhz,(unsigned long)(o[3]/o[1]),(unsigned long)(o[4]/o[1]),(unsigned long)(o[5]/o[1]));
  if(texdbg(0xAD,s)&&s[0]==0xAC)vxgl_log("VxD: each draw packet's parts: checks, copy, validation, mapping %.1f; open and clock %.1f; the draw %.1f; the close %.1f microseconds\n",
   s[1]*256.0/mhz/o[1],s[2]*256.0/mhz/o[1],s[3]*256.0/mhz/o[1],s[4]*256.0/mhz/o[1]);
 }
 { /* v10.271: the command fetcher's counters (TEXDBG A4: packets fetched, words, packets through the registers, fetches not finished, the
    * most words; A9: draws sent without state (the same state as the one before), cycles building the words, waiting for the draw before,
    * in all) */
  uint32_t f[8],k[8];
  if(texdbg(0xA4,f)&&f[1])vxgl_log("VxD fetcher: %lu packets, %.0f command words each (most %lu), %lu through the registers, %lu not finished\n",
   (unsigned long)f[1],(double)f[2]/f[1],(unsigned long)f[5],(unsigned long)f[3],(unsigned long)f[4]);
  if(texdbg(0xA9,k)&&f[1])vxgl_log("VxD fetcher: %lu of them without state; a packet: building its words %.1f, waiting for the draw before %.1f, in all %.1f microseconds\n",
   (unsigned long)k[2],k[3]*256.0/mhz/f[1],k[4]*256.0/mhz/f[1],k[5]*256.0/mhz/f[1]); /* v10.272: A8's [1] is the switch, the counters [2..5] */
  if(f[1]&&texdbg(0xC9,k)&&k[0]==0xC8)vxgl_log("VxD building a packet's words (microseconds): the state-cache compare %.1f, the emitter %.1f (state set-up %.1f, texture set-up %.1f, program %.1f, primitive set-up and vertices %.1f), keeping the state %.1f\n",
   k[1]*256.0/mhz/f[1],k[2]*256.0/mhz/f[1],k[4]*256.0/mhz/f[1],k[5]*256.0/mhz/f[1],k[6]*256.0/mhz/f[1],k[7]*256.0/mhz/f[1],k[3]*256.0/mhz/f[1]); /* v10.286 */
 }
 {uint32_t d[8];static const char *tn[8]={"uncached","write-combining","?","?","write-through","write-protect","write-back","?"}; /* v10.283 */
  if(texdbg(0xC7,d)&&d[0]==0xC7&&d[1])vxgl_log("VxD command block at %08lX (physical %08lX): %s (the frame buffer's start: %s), page bits %03lX; 16 KB of CPU writes: %lu cycles (%.0f MB/s), to cached memory %lu cycles\n",
   (unsigned long)d[1],(unsigned long)d[2],d[3]<8?tn[d[3]]:"MTRRs not read",d[4]<8?tn[d[4]]:"MTRRs not read",(unsigned long)d[5],(unsigned long)d[6],d[6]?16384.0*mhz/d[6]:0.0,(unsigned long)d[7]);}
 {uint32_t d[8];if(texdbg(0xC3,d)&&d[0]==0xC2&&(d[2]||d[3]))vxgl_log("VxD state diff (mode %lu): %lu state writes left out, %lu sent (%.0f%% left out)\n",(unsigned long)d[1],(unsigned long)d[2],(unsigned long)d[3],100.0*d[2]/(d[2]+d[3]));} /* v10.276 */
 if(vxgl_batch_calls){uint32_t b[8];
  vxgl_log("queue: %lu packets in %lu calls (%.1f a call); sent for a full queue %lu, a packet going alone %lu, the rest %lu times\n",vxgl_batch_packets,vxgl_batch_calls,(double)vxgl_batch_packets/vxgl_batch_calls,
   vxgl_batch_flushes[0],vxgl_batch_flushes[1],vxgl_batch_flushes[2]);
  if(texdbg(0xC1,b)&&b[0]==0xC0)vxgl_log("VxD batches: %lu calls, %lu packets, %lu fetch starts (%.1f packets a start, most %lu)%s\n",(unsigned long)b[1],(unsigned long)b[2],(unsigned long)b[3],
   b[3]?(double)b[2]/b[3]:0.0,(unsigned long)b[4],b[5]?", XP's batch end between packets":"");}
 prof_frames(1); /* v10.347 */
 /* v10.363: the batches the core sent, by size and by what ended them */
 {uint32_t t=0,k;static const char *why[10]={"not named","a state change (new template)","another primitive kind","the vertex limit","the run limit","another flush of VXGL's","a state translation","a swap, glFlush or glFinish","a clear","a texture upload"};
  char b[600];int o=0;for(k=0;k<6;k++)t+=vx_d3d_vhist[k];
  if(t){vxgl_log("batches: %lu; vertices 1-16 %lu, 17-48 %lu, 49-96 %lu, 97-144 %lu, 145-191 %lu, 192 (full) %lu\n",(unsigned long)t,(unsigned long)vx_d3d_vhist[0],(unsigned long)vx_d3d_vhist[1],
    (unsigned long)vx_d3d_vhist[2],(unsigned long)vx_d3d_vhist[3],(unsigned long)vx_d3d_vhist[4],(unsigned long)vx_d3d_vhist[5]);
   for(k=0;k<10;k++)if(vx_d3d_cut[k])o+=sprintf(b+o,"%s%s %lu",o?", ":"",why[k],(unsigned long)vx_d3d_cut[k]);
   vxgl_log("batches ended by: %s\n",b);}}
 {DWORD q=0xFFFFFE36UL,o[4]={0,0,0,0}; /* v10.363: ACCEL_3D_ZFIX's count at the end */
  if(vxd_call(0x85500012UL,&q,4,o,16)&&o[2]==0x4F464946UL&&(o[3]&255))vxgl_log("ACCEL_3D_ZFIX %lu: sent by %lu draws (since the VxD loaded)\n",o[3]&255,o[3]>>8);}
 {static const char *nm[4]={"state translations","pipeline runs","the core's primitives","flushes"};int k;
  for(k=0;k<4;k++)if(vxgl_prof_n[k])vxgl_log("VXGL: %lu %s, %.1f microseconds each (%.0f ms in all)\n",vxgl_prof_n[k],nm[k],vxgl_prof_us[k]/mhz/vxgl_prof_n[k],vxgl_prof_us[k]/mhz/1000);
  /* v10.289: a translation's parts: the texture copies it made, its send of the batch drawn with the old state (the VxD's submit), the rest
   * VXGL's own (Mesa's state to the core's) */
  if(vxgl_prof_n[0]){double n=(double)vxgl_prof_n[0],up=vxgl_prof_us[4],sd=vxgl_prof_us[5],own=vxgl_prof_us[0]-up-sd;
   vxgl_log("VXGL: a state translation's parts (microseconds): texture uploads %.1f (%lu uploads, %.1f each), sending the batch %.1f (%lu sends), its own work %.1f\n",
    up/mhz/n,vxgl_prof_n[4],vxgl_prof_n[4]?up/mhz/vxgl_prof_n[4]:0.0,sd/mhz/n,vxgl_prof_n[5],own/mhz/n);}
  /* v10.303: an upload's parts, in all: the video memory made (CreateSurface), the batch sent before the copy, each level's Lock, the copy, the Unlock */
  if(vxgl_prof_n[4]){static const char *pn[5]={"made","batch sent","Lock","copy","Unlock"};char b[320];int o=0;
   for(k=8;k<13;k++)o+=sprintf(b+o,"%s%s %.1f ms (%lu)",k>8?", ":"",pn[k-8],vxgl_prof_us[k]/mhz/1000,vxgl_prof_n[k]);
   vxgl_log("VXGL: the texture uploads' parts in all: %s; %.0f texels read directly, %.0f by FetchTexelc (%.3f microseconds a texel copied)\n",b,vxgl_prof_texels[0],vxgl_prof_texels[1],
    vxgl_prof_texels[0]+vxgl_prof_texels[1]>0?vxgl_prof_us[11]/mhz/(vxgl_prof_texels[0]+vxgl_prof_texels[1]):0.0);
   {extern unsigned long vxgl_slow_tx[3][64][2];int pa,mf,z; /* .817 (P9): what FetchTexelc still read, by path and Mesa format */
    for(pa=0;pa<3;pa++)for(mf=0;mf<64;mf++)for(z=0;z<2;z++)if(vxgl_slow_tx[pa][mf][z])
     vxgl_log("VXGL: FetchTexelc texels, %s, Mesa format %d%s: %lu\n",pa==0?"16-bit copy":pa==1?"32-bit copy":"padded or converted copy",mf,z?" (compressed)":"",vxgl_slow_tx[pa][mf][z]);}
   vxgl_log("VXGL: texture ring (ACCEL_OPENGL_TEXRING %d, TEX16 %d): %lu uploads into a free copy, %lu after sending the queue, %lu into a new copy, %lu waited for the engine\n",
    vxgl_gl_texring,vxgl_gl_tex16,vxgl_ring_stat[0],vxgl_ring_stat[1],vxgl_ring_stat[2],vxgl_ring_stat[3]);}}
}
/* the core's submit service: busy means the engine is still on another client's work; try again for half a second (as the HAL) */
static void fb_settle_only(vxgl_fb *fb);
/* v10.275: the queue's send (vxgl_batch.c): n packets in one call; busy is tried again for half a second, as a single packet */
uint32_t vxgl_batch_send(const vx3dn_packet *p,uint32_t n,uint32_t *done) {
 uint32_t out[2],tries=0;DWORD start=0;
 *done=0;
 for(;;) {
  unsigned long t0=log_on?tsc_low():0;int ok;
  {DWORD got=0;out[0]=VX3DN_LOST;out[1]=0;ok=vxd_call_n(VX_IOCTL_3DN_SUBMITN,p,n*sizeof(*p),out,8,&got)&&got>=8;} /* .900L (Q01 B6): a short reply (zero-filled: VX3DN_OK) is no answer */
  if(log_on){double d=(double)(unsigned long)(tsc_low()-t0);sub_us[0]+=d;sub_n[0]+=out[1];if(d>sub_max[0])sub_max[0]=d;if(ok&&out[0]==VX3DN_BUSY)sub_retry++;}
  if(!ok)return VX3DN_LOST;
  *done=out[1];
  if(out[0]!=VX3DN_BUSY||out[1])return out[0];
  if(!tries)start=GetTickCount();
  if(GetTickCount()-start>500)return out[0];
  tries++;if(logcs_ok)EnterCriticalSection(&logcs);st_busy++;if(tries>=8)st_sleep++;if(logcs_ok)LeaveCriticalSection(&logcs);Sleep(tries<8?0:1); /* .837 (E17) */
 }
}
/* v10.366: the part of a window's surface drawn since it was last shown (vxgl_fb dmg) */
/* .900L (R18_900K Q03 B13): up to VXGL_DMG_N rectangles a buffer. A new one that meets one kept is merged into it (and the merged one
 * into any it now meets); a fifth separate one is merged into the kept one whose union grows least. One bounding rectangle showed the
 * gap between two separate draws too, over what GDI had drawn there in a single-buffered window */
static long dmg_area(long l,long t,long r,long b) {return (r-l)*(b-t);}
static void fb_damage(vxgl_fb *fb,int k,long l,long t,long r,long b) {
 RECT *d=fb->dmg[k];int n=fb->dmg_on[k],i,j,best=0;long grow=0x7FFFFFFFL;
 if(l<0)l=0;if(t<0)t=0;if(r>(long)fb->w)r=(long)fb->w;if(b>(long)fb->h)b=(long)fb->h;if(l>=r||t>=b)return;
 if(n<0||n>VXGL_DMG_N)n=0;
 for(i=0;i<n;i++)if(l<=d[i].right&&r>=d[i].left&&t<=d[i].bottom&&b>=d[i].top)break; /* meets (or touches) a kept one */
 if(i==n&&n<VXGL_DMG_N){d[n].left=l;d[n].top=t;d[n].right=r;d[n].bottom=b;fb->dmg_on[k]=n+1;return;}
 if(i==n)for(j=0;j<n;j++){const long ul=l<d[j].left?l:d[j].left,ut=t<d[j].top?t:d[j].top,ur=r>d[j].right?r:d[j].right,ub=b>d[j].bottom?b:d[j].bottom,
  g=dmg_area(ul,ut,ur,ub)-dmg_area(d[j].left,d[j].top,d[j].right,d[j].bottom);if(g<grow){grow=g;best=j;}}
 else best=i;
 if(l<d[best].left)d[best].left=l;if(t<d[best].top)d[best].top=t;if(r>d[best].right)d[best].right=r;if(b>d[best].bottom)d[best].bottom=b;
 for(i=0;i<n;)if(i!=best&&d[i].left<=d[best].right&&d[i].right>=d[best].left&&d[i].top<=d[best].bottom&&d[i].bottom>=d[best].top){ /* the grown one now meets another: one */
  if(d[i].left<d[best].left)d[best].left=d[i].left;if(d[i].top<d[best].top)d[best].top=d[i].top;if(d[i].right>d[best].right)d[best].right=d[i].right;if(d[i].bottom>d[best].bottom)d[best].bottom=d[i].bottom;
  d[i]=d[n-1];if(best==n-1)best=i;n--;i=0;}
  else i++;
 fb->dmg_on[k]=n;
}
static void fb_damage_all(vxgl_fb *fb) {fb_damage(fb,0,0,0,(long)fb->w,(long)fb->h);fb_damage(fb,1,0,0,(long)fb->w,(long)fb->h);}
static uint32_t vxgl_submit_t(void *ctx,const vx3dn_packet *p);
static int ctx_live(const vxgl_ctx *c);
/* .900L (R18_900K Q04 B6): a queued packet refused by the VxD (its draw dropped, as a lone refused packet's is): its context counts it
 * (refused) and the log names it, as the lone path answers its caller (the queue's packets were answered OK when queued). Under the
 * engine lock (the queue's send); the context checked live in the table first */
void vxgl_batch_refused(void *ctx,uint32_t rc) {
 vxgl_ctx *c=(vxgl_ctx*)ctx;static int n;
 if(c&&ctx_live(c))c->refused++;
 if(n<32){n++;vxgl_log("batch: a packet of context %p refused (%lu): dropped\n",ctx,(unsigned long)rc);}
}
static int fb_is_db(const vxgl_fb *fb); /* .881 (S77): a double-buffered window (below pf_tab) */
uint32_t vxgl_submit(void *ctx,const vx3dn_packet *p) {uint32_t r;VXT_BEGIN;r=vxgl_submit_t(ctx,p);VXT_END(5);return r;} /* .506 */
static int submit_lost(vxgl_ctx *c) {
 if(!c||c->batch_lost==vxgl_batch_lost)return 0;
 c->batch_lost=vxgl_batch_lost;
 return 1;
}
static uint32_t vxgl_submit_t(void *ctx,const vx3dn_packet *p) {
 uint32_t rc=VX3DN_LOST,tries=0;DWORD start=0;vxgl_ctx *c=(vxgl_ctx*)ctx;int queued;
 if(c)fb_settle_only(c->fb); /* v10.267: the engine draws into the surfaces swrast may still hold */
 if(c&&c->fb&&((p->op==VX3DN_DRAW&&(p->write_mask&15))||(p->clear_flags&1))){vxgl_fb *f=c->fb; /* v10.366: colour written */
  if(f->sback.format&&p->target.offset==f->sback.offset){if(!fb_is_db(f))fb_damage(f,0, /* .881 (S77): a double-buffered window's back buffer is shown whole at a swap: its damage is never read (blit_to_window) */(long)p->clip.left,(long)p->clip.top,(long)p->clip.right,(long)p->clip.bottom);}
  else if(f->sfront.format&&p->target.offset==f->sfront.offset)fb_damage(f,1,(long)p->clip.left,(long)p->clip.top,(long)p->clip.right,(long)p->clip.bottom);}
 {static int n;if(n<24){n++;vxgl_log("packet %d: op %lu target %08lX pitch %lu %lux%lu format %lu, depth %08lX format %lu, clip %ld,%ld-%ld,%ld, %lu vertices, clear %04lX\n",n,
  (unsigned long)p->op,(unsigned long)p->target.offset,(unsigned long)p->target.pitch,(unsigned long)p->target.width,(unsigned long)p->target.height,(unsigned long)p->target.format,
  (unsigned long)p->depth.offset,(unsigned long)p->depth.format,(long)p->clip.left,(long)p->clip.top,(long)p->clip.right,(long)p->clip.bottom,(unsigned long)p->vertex_count,(unsigned long)p->clear_flags);}} /* v1.3: the desktop artifact */
 if(submit_lost(c))return VX3DN_LOST;
 queued=vxgl_batch_add(c,p); /* .573 (peer review): a full queue is sent here and the queue before a packet that goes alone below: a loss found by either is answered now (it waited for the context's next packet, and the lone packet was still sent) */
 if(queued<0){submit_lost(c);return VX3DN_LOST;} /* .900L (R18_900K Q01 B5): not queued: the loss answered */
 if(!queued)vxgl_batch_flush_why(1); /* A standalone packet follows the queued ones. */
 if(submit_lost(c))return VX3DN_LOST;
 if(queued){if(c)c->stats[4]++;return VX3DN_OK;}
 for(;;) {
  unsigned long t0=log_on?tsc_low():0;int ok=vxd_call(VX_IOCTL_3DN_SUBMIT,p,sizeof(*p),&rc,4);
  if(log_on){double d=(double)(unsigned long)(tsc_low()-t0); /* cycles: converted in the report */int k=p->op==VX3DN_CLEAR;sub_us[k]+=d;sub_n[k]++;if(d>sub_max[k])sub_max[k]=d;if(ok&&rc==VX3DN_BUSY)sub_retry++;}
  if(!ok){vxgl_seq_alone(VX3DN_LOST);return VX3DN_LOST;}
  if(rc!=VX3DN_BUSY)break;
  if(!tries)start=GetTickCount();
  if(GetTickCount()-start>500)break;
  tries++;if(logcs_ok)EnterCriticalSection(&logcs);st_busy++;if(tries>=8)st_sleep++;if(logcs_ok)LeaveCriticalSection(&logcs);Sleep(tries<8?0:1); /* .837 (E17) */
 }
 vxgl_seq_alone(rc); /* v10.366 */
 if(!rc&&c)c->stats[4]++;
 if(rc&&rc!=VX3DN_RECOVERED){static int n;if(n++<64)vxgl_log("submit: op %lu rc %lu\n",(unsigned long)p->op,(unsigned long)rc);}
 return rc;
}

/* ---------------------------------------------------------------- DirectDraw */
/* the primary: Restore fails (DDERR_WRONGMODE) once the display mode differs from the one it was made in, so it is made again then */
static unsigned long vxgl_mode_gen; /* .817 (H6): display mode changes seen (a pbuffer made before one is lost) */
static int primary_ok(void) {
 DDSURFACEDESC2 sd;
 if(!vxgl_dd)return 0;
 if(primary&&IDirectDrawSurface7_IsLost(primary)!=DD_OK){vxgl_mode_gen++; /* .873 (CRITIQUE_R10_869_U2 R10-33): every loss of the primary counted, restored or not (a pbuffer's contents went with it) */
  if(IDirectDrawSurface7_Restore(primary)!=DD_OK){vxgl_log("primary made again (mode change)\n");IDirectDrawSurface7_Release(primary);primary=0;vxgl_screen_bpp();}} /* .817 (first audit H3): the desktop's depth again (block_alloc sizes by it) */
 if(!primary) {
  memset(&sd,0,sizeof(sd));sd.dwSize=sizeof(sd);sd.dwFlags=DDSD_CAPS;sd.ddsCaps.dwCaps=DDSCAPS_PRIMARYSURFACE;
  if(IDirectDraw7_CreateSurface(vxgl_dd,&sd,&primary,0)!=DD_OK){vxgl_log("primary failed\n");primary=0;return 0;}
  /* v10.321: a clipper that does not attach is logged; clip_ok attaches it again before each blit to the screen, or the frame goes through GDI */
  if(clipper){HRESULT r=IDirectDrawSurface7_SetClipper(primary,clipper);if(r!=DD_OK)vxgl_log("primary: SetClipper %08lX\n",(unsigned long)r);}
 }
 return 1;
}
/* v10.321: a blit to the primary only with the clipper on it and on this window: without it DirectDraw writes the rectangle over whatever
 * covers the window, or anywhere on the screen. 0: the frame goes through GDI instead (which clips to the window itself). */
static int clip_ok(HWND w) {
 LPDIRECTDRAWCLIPPER cur=0;HRESULT r;static int logged;static DWORD retry_at;
 /* .855 (REVIEW_853C 49c): a clipper that failed once was never made again, so every frame went through GDI for good: tried again, at
  * most once a second, and kept when made */
 if(!clipper&&vxgl_dd&&primary&&GetTickCount()-retry_at>=1000UL){LPDIRECTDRAWCLIPPER n=0;retry_at=GetTickCount();
  if(IDirectDraw7_CreateClipper(vxgl_dd,0,&n,0)==DD_OK&&n){if(!_glthread_vx_cas((volatile LONG*)&clipper,(LONG)n))n=0;if(n)IDirectDrawClipper_Release(n);vxgl_log("swap: the clipper made again\n");}} /* (no lock taken here: the swap may hold the engine's; two threads racing: the CAS keeps one, the other released) */
 if(!clipper||!primary){if(logged++<4)vxgl_log("swap: no clipper (%p): through GDI\n",(void*)clipper);return 0;}
 r=IDirectDrawSurface7_GetClipper(primary,&cur);if(cur)IDirectDrawClipper_Release(cur);
 if(r!=DD_OK||cur!=clipper){r=IDirectDrawSurface7_SetClipper(primary,clipper);if(r!=DD_OK){if(logged++<4)vxgl_log("swap: SetClipper %08lX: through GDI\n",(unsigned long)r);return 0;}}
 r=IDirectDrawClipper_SetHWnd(clipper,0,w);if(r!=DD_OK){if(logged++<4)vxgl_log("swap: SetHWnd %08lX: through GDI\n",(unsigned long)r);return 0;}
 return 1;
}
/* .820 (outside review of 818B, B8): DDRAW.DLL and VXDDRAW.DLL loaded before any of the ICD's locks is taken (at context creation): dd_init
 * ran LoadLibraryA holding lock with its callers holding engine, while a thread's detach (DllMain, the loader lock held) takes engine */
static HMODULE dd_mod_ddraw,dd_mod_hal;
/* .832 (design check A2): every DDRAW and VXDDRAW entry point looked up here, once, before any lock (GetProcAddress takes the loader
 * lock, which a thread's detach holds while it waits for ours: dd_init under the engine lock and the FPU guard under big_lock looked
 * them up there) */
static FARPROC dd_p_create,dd_p_vram,dd_p_surface,dd_p_splane,dd_p_present,dd_p_fpunote;
static void dd_modules_once(void);
/* .837 (the advisor's MASTER_836D L16): once, whichever thread's first context comes first (two threads' first contexts both looked the
 * entry points up, unlocked; InterlockedExchange: Windows 95's too); the other waits for the first to finish */
static void dd_modules(void) {
 static volatile LONG st;
 if(st==2)return;
 /* .855 (REVIEW_853B 47j): done only when the entry points it needs were found (a failed load is tried again by the next context: the
  * lookups fill only what is missing); the other thread waits with the lock waits' backoff (Sleep(0) alone never let a lower-priority
  * first thread run on Windows 98) */
 {LONG was=InterlockedExchange((LONG*)&st,1);if(was==0){dd_modules_once();st=dd_p_create&&dd_p_vram?2:0;return;}if(was==2){st=2;return;}} /* (2 met: put back) */
 {int tries=0;while(st==1)Sleep(++tries>16?1:0);}
}
static UINT (WINAPI *vs_tbp)(UINT);static UINT (WINAPI *vs_tep)(UINT);static int vs_tbp_on; /* .900L (R18_900K Q03 B19): timeEndPeriod too, to give the 1 ms period back at FreeLibrary */ /* .888 (CRITIQUE_R14D_886 R10-244): WINMM's timeBeginPeriod, resolved here before any ICD lock (vs_sleep_to ran LoadLibrary / GetProcAddress under the engine lock: the loader lock against a thread ending in DllMain, AB-BA) */
static void dd_modules_once(void) {
 if(!vs_tbp){HMODULE wm=LoadLibraryA("WINMM.DLL");vs_tbp=wm?(UINT (WINAPI*)(UINT))GetProcAddress(wm,"timeBeginPeriod"):0;vs_tep=wm?(UINT (WINAPI*)(UINT))GetProcAddress(wm,"timeEndPeriod"):0;}
 if(!dd_mod_ddraw)dd_mod_ddraw=LoadLibraryA("DDRAW.DLL");
 if(!dd_mod_hal){HMODULE m=GetModuleHandleA("VXDDRAW.DLL");dd_mod_hal=m?m:LoadLibraryA("VXDDRAW.DLL");}
 if(dd_mod_ddraw&&!dd_p_create)dd_p_create=GetProcAddress(dd_mod_ddraw,"DirectDrawCreateEx");
 if(dd_mod_hal&&!dd_p_vram){dd_p_surface=GetProcAddress(dd_mod_hal,"VX_DD_Surface");dd_p_splane=GetProcAddress(dd_mod_hal,"VX_DD_StencilPlane");
  dd_p_present=GetProcAddress(dd_mod_hal,"VX_DD_Present");dd_p_fpunote=GetProcAddress(dd_mod_hal,"VX_D3D_FpuNote");dd_p_vram=GetProcAddress(dd_mod_hal,"VX_DD_Vram");}
}
static int dd_init(void) {
 HMODULE m;HRESULT (WINAPI *create)(GUID*,LPVOID*,REFIID,IUnknown*);
 DWORD (WINAPI *vram)(DWORD*,DWORD*);
 LPDIRECTDRAW7 d=0;LPDIRECTDRAWSURFACE7 pr=0;LPDIRECTDRAWCLIPPER cl=0;DWORD vl=0,vs=0;
 /* .900L (R18_900K Q01 B11): a failed VX_DD_Vram tried again at the next call (DirectDraw stays published; the mapping was 0 for the
  * process's life): the size written before the address (a reader tests the address) */
 if(vxgl_dd){if(!vxgl_vram_linear&&dd_p_vram){vram=(DWORD (WINAPI *)(DWORD*,DWORD*))dd_p_vram;
   if(vram(&vl,&vs)&&vl){list_lock();if(!vxgl_vram_linear){vxgl_vram_size=vs;vxgl_vram_linear=vl;vxgl_log("VX_DD_Vram: video memory %08lX + %lu KB (a later try)\n",(unsigned long)vl,(unsigned long)(vs>>10));}list_unlock();}}
  return 1;}
 /* .817 (first audit H2): published last (vxgl_dd set once the clipper, the primary and the HAL's entry points are there): another thread
  * that saw vxgl_dd set used a half-made state. .837 (the advisor's MASTER_836D C-12): the DirectDraw objects are made outside the list
  * lock (DirectDrawCreateEx under it broke the rule that no DirectDraw call runs under our locks; its retries ran it under engine and list)
  * and published under it; a thread that lost the race gives its own objects back */
 m=dd_mod_ddraw;if(!m)return 0; /* .820 (B8): loaded at context creation */
 create=(HRESULT (WINAPI *)(GUID*,LPVOID*,REFIID,IUnknown*))dd_p_create; /* .832 (A2): looked up in dd_modules */
 if(!create||create(NULL,(LPVOID*)&d,&iid_dd7,NULL)!=DD_OK){vxgl_log("DirectDrawCreateEx failed\n");return 0;} /* .820 (B8): the module kept (dd_modules') */
 if(IDirectDraw7_SetCooperativeLevel(d,NULL,DDSCL_NORMAL)!=DD_OK){vxgl_log("SetCooperativeLevel failed: the next context tries again\n");IDirectDraw7_Release(d);return 0;} /* .855 (47j): not published half made */
 if(IDirectDraw7_CreateClipper(d,0,&cl,0)!=DD_OK)cl=0;
 {DDSURFACEDESC2 sd;memset(&sd,0,sizeof(sd));sd.dwSize=sizeof(sd);sd.dwFlags=DDSD_CAPS;sd.ddsCaps.dwCaps=DDSCAPS_PRIMARYSURFACE; /* (primary_ok's, with d) */
  if(IDirectDraw7_CreateSurface(d,&sd,&pr,0)!=DD_OK){vxgl_log("primary failed\n");pr=0;}
  else if(cl){HRESULT r=IDirectDrawSurface7_SetClipper(pr,cl);if(r!=DD_OK)vxgl_log("primary: SetClipper %08lX\n",(unsigned long)r);}}
 /* DirectDraw maps the HAL in the shared arena without putting it in this process's module list (board, v10.149): GetModuleHandle
  * finds nothing, LoadLibrary gives the same (already initialised) copy */
 m=dd_mod_hal;vram=m?(DWORD (WINAPI *)(DWORD*,DWORD*))dd_p_vram:0; /* .832 (A2): these four from dd_modules */
 if(!vram||!vram(&vl,&vs)){vxgl_log("VXDDRAW.DLL VX_DD_Vram missing: no hardware drawing\n");vl=0;}
 list_lock();
 if(vxgl_dd){list_unlock(); /* another thread published first: ours given back */
  if(pr)IDirectDrawSurface7_Release(pr);if(cl)IDirectDrawClipper_Release(cl);IDirectDraw7_Release(d);return 1;}
 primary=pr;clipper=cl;vxgl_vram_size=vs;vxgl_vram_linear=vl;
 dd_surface=m?(DWORD (WINAPI *)(void*,DWORD*,DWORD*))dd_p_surface:0;
 dd_splane=m?(DWORD (WINAPI *)(void*,DWORD*,DWORD*))dd_p_splane:0;
 dd_present=m?(DWORD (WINAPI *)(DWORD))dd_p_present:0;
 if(!dd_surface)vxgl_log("VXDDRAW.DLL has no VX_DD_Surface (older than v10.241): no hardware drawing\n");
 vxgl_log("DirectDraw ready: primary %p, video memory %08lX + %lu KB\n",(void*)primary,(unsigned long)vxgl_vram_linear,(unsigned long)(vxgl_vram_size>>10));
 {DWORD off=0,pitch=0;if(primary&&dd_surface&&dd_surface(primary,&off,&pitch))vxgl_log("primary: offset %08lX pitch %lu\n",(unsigned long)off,(unsigned long)pitch);}
 vxgl_dd=d; /* .817 (H2): published last */
 list_unlock();
 return 1;
}
unsigned long vxgl_texmem_freed; /* v10.287 */
static void dd_release_surface(LPDIRECTDRAWSURFACE7 *s) {if(*s){IDirectDrawSurface7_Release(*s);*s=0;vxgl_texmem_freed++;}}
/* a surface's size, pitch and CPU address (from a lock), and its video-memory offset (from the HAL: the lock's address is DirectDraw's
 * alias of video memory on Windows 98, not the frame buffer's own address; board, v10.240) */
/* .668: the largest buffer the ICD makes (8192 x 8192 at 4 bytes and a 64 KB pitch x 8192 rows stay below 2^32; the engine itself takes
 * 2048) */
#define VXGL_FB_MAX 8192U
static int surface_where(LPDIRECTDRAWSURFACE7 s,vx3dn_surface *d,GLubyte **cpu) {
 DDSURFACEDESC2 sd;HRESULT r;DWORD off=0,pitch=0;
 vxgl_batch_flush(); /* v10.275 */
 memset(&sd,0,sizeof(sd));sd.dwSize=sizeof(sd);
 r=IDirectDrawSurface7_Lock(s,NULL,&sd,DDLOCK_WAIT|DDLOCK_NOSYSLOCK,NULL);if(r!=DD_OK){vxgl_log("lock for the offset failed %08lX\n",(unsigned long)r);return 0;}
 IDirectDrawSurface7_Unlock(s,NULL);
 *cpu=(GLubyte*)sd.lpSurface;d->pitch=(uint32_t)sd.lPitch;d->width=sd.dwWidth;d->height=sd.dwHeight;
 if(!sd.lpSurface||!sd.dwWidth||!sd.dwHeight||sd.lPitch<=0||sd.lPitch>0x10000L||sd.dwWidth>VXGL_FB_MAX||sd.dwHeight>VXGL_FB_MAX){ /* .900L (R18_900K Q01 B7): no address, or an empty size, refused too */vxgl_log("surface %p: pitch %ld, %lux%lu: outside the sizes this ICD takes\n",(void*)s,(long)sd.lPitch,(unsigned long)sd.dwWidth,(unsigned long)sd.dwHeight);d->pitch=0;return 0;} /* .668 (review of .667, finding 7): the products below stay inside 32 bits */
 if(!dd_surface||!dd_surface(s,&off,&pitch)){vxgl_log("surface %p (lock %p): the HAL has no video memory offset for it\n",(void*)s,sd.lpSurface);return 0;}
 if(pitch!=(DWORD)sd.lPitch){vxgl_log("surface %p: the HAL's pitch %lu, the lock's %ld\n",(void*)s,(unsigned long)pitch,(long)sd.lPitch);return 0;}
 d->offset=off;
 if(off&255){vxgl_log("surface %p: offset %08lX not on 256 bytes\n",(void*)s,(unsigned long)off);return 0;}
 vxgl_log("surface %p: offset %08lX pitch %lu (lock %p)\n",(void*)s,(unsigned long)off,(unsigned long)pitch,sd.lpSurface);
 return 1;
}
static void soft_front_free(vxgl_fb *fb);
static void fb_unlock_now(vxgl_fb *fb);

/* .881 (CRITIQUE_R12_880 R10-149): a window's front surface given up outside fb_free_surfaces (lost, an unusable pitch, a pbuffer copy it
 * cannot take): the context that draws into it by the engine (front_hw: core.target is fb->sfront) has its open core batch dropped, not
 * sent (it targets the freed offset), and the window counts as changed (made), so that context's targets are made again before it draws */
static void fb_front_gone(vxgl_fb *fb) {extern vxgl_ctx *vxgl_batch_ctx;extern void vx_d3d_gl_drop(void);
 if(vxgl_batch_ctx&&vxgl_batch_ctx->fb==fb&&vxgl_batch_ctx->front_hw){vx_d3d_gl_drop();vxgl_batch_ctx=0;}
 dd_release_surface(&fb->front);fb->cfront=0;memset(&fb->sfront,0,sizeof(fb->sfront));vxgl_surf_freed++;fb->made++;}
static void fb_free_surfaces(vxgl_fb *fb) {vxgl_batch_flush();if(fb->back||fb->depth||fb->front){vxgl_surf_freed++;fb->made++;} /* .874 (review B of .873 #2): freed counts as changed (a remake that then failed left made as it was: another thread's context kept drawing into the freed memory; core_targets now finds no back and goes to software) */if(fb->held||fb->hold)fb_unlock_now(fb);dd_release_surface(&fb->front);memset(&fb->sfront,0,sizeof(fb->sfront));soft_front_free(fb);fb->pfront=0;fb->fstate=0;dd_release_surface(&fb->depth);dd_release_surface(&fb->back);fb->w=fb->h=0;memset(&fb->sback,0,sizeof(fb->sback));memset(&fb->sdepth,0,sizeof(fb->sdepth));fb->pback=fb->pdepth=fb->pstencil=0;fb->cback=fb->cdepth=fb->cfront=0;fb->cfront_pitch=0; /* .900L (R18_900K Q01 B3): the cached CPU aliases of the freed surfaces too */fb->soff=fb->spitch=0;fb->zdirty=0;} /* .817 (first audit L2): a notice owed for a depth surface that is gone is not owed */
static void fb_free_mem(vxgl_fb *fb) {if(fb->fmem)_mesa_free(fb->fmem);fb->fmem=0;fb->fmem_size=0;if(fb->cmem)_mesa_free(fb->cmem);if(fb->zmem)_mesa_free(fb->zmem);if(fb->smem)_mesa_free(fb->smem);fb->cmem=fb->zmem=fb->smem=0;fb->cmem_size=fb->zmem_size=fb->smem_size=0;}
/* system memory for a buffer swrast must write when its surface is missing or cannot be locked (kept, grown when needed) */
static GLubyte *fb_mem(GLubyte **m,DWORD *size,DWORD need) {
 if(!need)need=4;
 if(*size<need){if(*m)_mesa_free(*m);*m=(GLubyte*)_mesa_calloc(need);*size=*m?need:0;}
 return *m;
}
/* v10.261 (review): a double-buffered window's front buffer in system memory when its surface cannot be made or locked. Before, the span
 * functions then used the back buffer's memory: a front clear came out in the back. A DIB section of the back's pitch and format in a
 * memory DC, so GDI fills it from the window and shows it there (the surface path does the same with DirectDraw blits); if no DIB can be
 * made, plain memory (kept apart from the back, not shown). */
static void soft_front_free(vxgl_fb *fb) {
 if(fb->fdc){if(fb->fold)SelectObject((HDC)fb->fdc,(HGDIOBJ)fb->fold);DeleteDC((HDC)fb->fdc);}
 if(fb->fbmp)DeleteObject((HGDIOBJ)fb->fbmp);
 fb->fdc=fb->fbmp=fb->fold=0;fb->fbits=0;fb->fsoft=0;
}
static GLubyte *soft_front(vxgl_fb *fb) {
 struct {BITMAPINFOHEADER h;DWORD m[3];} bi;void *bits=0;DWORD bytes=fb->cb==16?2:4;
 if(fb->fbits)return fb->fbits;
 if(!fb->w||!fb->h||!fb->sback.pitch)return 0;
 if(!(fb->sback.pitch%bytes)&&!(fb->sback.pitch&3)) { /* a DIB's rows are dword aligned: its width in pixels gives the back's pitch */
  memset(&bi,0,sizeof(bi));bi.h.biSize=sizeof(bi.h);bi.h.biWidth=(LONG)(fb->sback.pitch/bytes);bi.h.biHeight=-(LONG)fb->h;bi.h.biPlanes=1;
  bi.h.biBitCount=(WORD)(bytes*8);bi.h.biCompression=BI_BITFIELDS;
  if(bytes==2){bi.m[0]=0xF800UL;bi.m[1]=0x07E0UL;bi.m[2]=0x001FUL;}else{bi.m[0]=0xFF0000UL;bi.m[1]=0xFF00UL;bi.m[2]=0xFFUL;}
  fb->fbmp=(void*)CreateDIBSection(0,(BITMAPINFO*)&bi,DIB_RGB_COLORS,&bits,0,0);
  if(fb->fbmp&&bits&&(fb->fdc=(void*)CreateCompatibleDC(0))!=0) {
   fb->fold=(void*)SelectObject((HDC)fb->fdc,(HGDIOBJ)fb->fbmp);
   if(fb->fold&&fb->fold!=(void*)HGDI_ERROR){fb->fbits=(GLubyte*)bits;
    vxgl_log("front buffer %ux%u in system memory (a DIB section)\n",fb->w,fb->h);return fb->fbits;}
   /* .900L (R18_900K Q01 B9): the section not selected: the DC would blit its default bitmap; the DC dropped, plain memory below */
   fb->fold=0;DeleteDC((HDC)fb->fdc);fb->fdc=0;
  }
  if(fb->fbmp)DeleteObject((HGDIOBJ)fb->fbmp);fb->fbmp=0;
 }
 fb->fbits=fb_mem(&fb->fmem,&fb->fmem_size,fb->sback.pitch*fb->h);
 vxgl_log("front buffer %ux%u in plain memory (not shown in the window)\n",fb->w,fb->h);
 return fb->fbits;
}
static int fb_alive(vxgl_fb *f); /* .862 */
static void soft_front_fill(vxgl_fb *fb) {HDC w;if(!fb->fdc||!fb_alive(fb)||!(w=GetDC(fb->hwnd)))return; /* .862 (REVIEW_860F 67j): not a dead window's handle (another window's now, maybe) */BitBlt((HDC)fb->fdc,0,0,(int)fb->w,(int)fb->h,w,0,0,SRCCOPY);ReleaseDC(fb->hwnd,w);GdiFlush();}
/* .705 (a review of .703): 1 when shown (or nothing can show it: plain memory, no DIB), 0 when GetDC or BitBlt failed: the front stays
 * marked drawn and is shown at the next glFlush / glFinish, as the surface path keeps it */
static int soft_front_show(vxgl_fb *fb) {HDC w;BOOL ok;if(!fb->fdc)return 1;if(!fb_alive(fb)||!(w=GetDC(fb->hwnd)))return 0; /* .862 (67j) */GdiFlush();ok=BitBlt(w,0,0,(int)fb->w,(int)fb->h,(HDC)fb->fdc,0,0,SRCCOPY);ReleaseDC(fb->hwnd,w);return ok!=0;}
/* the engine may still be drawing into the surfaces (packets sent, not finished): a lock waits for it (the HAL's Lock retires 3D work),
 * so their video memory is not handed to a new surface while it is written */
static volatile int vxgl_gone; /* v10.260: set at DLL_PROCESS_DETACH: every Drv* entry returns at once */
static void fb_wait(vxgl_fb *fb) {
 DDSURFACEDESC2 sd;memset(&sd,0,sizeof(sd));sd.dwSize=sizeof(sd);
 if(!vxgl_gone)vxgl_hw_flush_all(); /* v10.287: the core's batch may still draw into these surfaces (a window found dead while its context's draws wait) */
 vxgl_fb_settle(fb);
 if(fb->back){if(IDirectDrawSurface7_Lock(fb->back,NULL,&sd,DDLOCK_WAIT|DDLOCK_NOSYSLOCK,NULL)==DD_OK)IDirectDrawSurface7_Unlock(fb->back,NULL);
  else (void)vxgl_engine_wait();} /* .900L (R18_900K Q01 B1): a Lock that failed (a lost surface) waited for nothing: the engine's own wait then, before the caller frees the surfaces it may still draw into */
}
static int window_rects(vxgl_fb *fb,RECT *dst,RECT *src,int *screen);
/* v10.366 (board: 3D Pipes after Quake 2 showed Quake's menu through its opening dissolve, in the preview too, Quake not running): a new
 * colour surface held whatever video memory last had there. Pipes draws single-buffered and starts with scissored clears of small tiles,
 * a glFlush after each; every flush showed the whole surface (present_single), the tiles not yet cleared the old pixels. A single-buffered
 * window's surface (and a double-buffered window's front, vxgl_front_load) now starts as what the screen shows in the window, as drawing
 * into the window itself would; when that copy cannot be made (another desktop depth, the window not on the primary, a failed blit) it
 * starts black. A double-buffered window's back buffer starts black (its contents are undefined until drawn; the old frame was a leak). */
/* .817 (second audit E-L2): the part of a window's rectangle on the screen (the primary holds only that: a copy from beyond its edges
 * failed with DDERR_INVALIDRECT and the whole surface started black); src shifted to match, *cut when some of it was off the screen */
static int screen_part(RECT *dst,RECT *src,int *cut) {
 const LONG cx=GetSystemMetrics(SM_CXSCREEN),cy=GetSystemMetrics(SM_CYSCREEN);LONG d;
 *cut=0;
 if(cx<=0||cy<=0)return 1;
 if(dst->left<0){d=-dst->left;dst->left=0;src->left+=d;*cut=1;}
 if(dst->top<0){d=-dst->top;dst->top=0;src->top+=d;*cut=1;}
 if(dst->right>cx){d=dst->right-cx;dst->right=cx;src->right-=d;*cut=1;}
 if(dst->bottom>cy){d=dst->bottom-cy;dst->bottom=cy;src->bottom-=d;*cut=1;}
 return dst->right>dst->left&&dst->bottom>dst->top&&src->right>src->left&&src->bottom>src->top;
}
static int fb_black(vxgl_fb *fb,LPDIRECTDRAWSURFACE7 s);
static int fb_seed(vxgl_fb *fb,LPDIRECTDRAWSURFACE7 s,int from_window) {
 RECT dst,src;int scr,cut;HRESULT r;
 if(!s)return 0;
 if(from_window&&fb->cb==desktop_bpp&&primary_ok()&&window_rects(fb,&dst,&src,&scr)&&scr&&screen_part(&dst,&src,&cut)&&(!cut||fb_black(fb,s))){ /* .817 (E-L2): the part off the screen black, the rest copied */
  r=IDirectDrawSurface7_Blt(s,&src,primary,&dst,DDBLT_WAIT,NULL);if(r==DD_OK)return 1;
  {static int logged;if(logged++<4)vxgl_log("surface %ux%u: the window's pixels not copied %08lX: black\n",fb->w,fb->h,(unsigned long)r);}}
 return fb_black(fb,s);
}
static int fb_black(vxgl_fb *fb,LPDIRECTDRAWSURFACE7 s) {
 HRESULT r;DDBLTFX fx;
 memset(&fx,0,sizeof(fx));fx.dwSize=sizeof(fx);fx.dwFillColor=0;
 r=IDirectDrawSurface7_Blt(s,NULL,NULL,NULL,DDBLT_COLORFILL|DDBLT_WAIT,&fx);
 if(r!=DD_OK){ /* .532 (review of .530, B6): the CPU clears it then; only a surface that cannot even be locked is left as it was */
  DDSURFACEDESC2 sd;GLuint y,bytes=fb->cb==16?2:4;
  memset(&sd,0,sizeof(sd));sd.dwSize=sizeof(sd);
  if(IDirectDrawSurface7_Lock(s,NULL,&sd,DDLOCK_WAIT|DDLOCK_NOSYSLOCK|DDLOCK_WRITEONLY,NULL)==DD_OK){
   const int usable=sd.lpSurface&&sd.lPitch>0&&sd.lPitch<=0x10000L&&
                    sd.dwWidth==fb->w&&sd.dwHeight==fb->h&&sd.dwWidth<=(DWORD)sd.lPitch/bytes;
   if(usable)for(y=0;y<sd.dwHeight;y++)memset((GLubyte*)sd.lpSurface+y*(DWORD)sd.lPitch,0,sd.dwWidth*bytes);
   IDirectDrawSurface7_Unlock(s,NULL);if(usable)return 1;}
  {static int logged;if(logged++<4)vxgl_log("surface %ux%u: not cleared either %08lX\n",fb->w,fb->h,(unsigned long)r);return 0;}}
 return 1;
}
static int fb_make_surfaces(vxgl_fb *fb,GLuint w,GLuint h) {
 DDSURFACEDESC2 sd;int db,zb,sb,cb;
 fb_wait(fb);fb_free_surfaces(fb);
 if(!w)w=1;if(!h)h=1;
 if(w>VXGL_FB_MAX||h>VXGL_FB_MAX){vxgl_log("buffers %ux%u: larger than %u x %u, not made\n",w,h,VXGL_FB_MAX,VXGL_FB_MAX);return 0;} /* .668 (review of .667, finding 7): w x 4 x h, the stencil plane's size and pitch x h stay inside 32 bits */
 if(!vxgl_dd)return 0; /* .837B (a review of .837): never made here (under the engine lock): DirectDraw is made at context creation (dd_init there, before the locks); its failure there means software surfaces until the next context */
 vxgl_pf_info(fb->pf,&db,&zb,&sb,&cb);cb=fb->cb;
 memset(&sd,0,sizeof(sd));sd.dwSize=sizeof(sd);sd.dwFlags=DDSD_CAPS|DDSD_WIDTH|DDSD_HEIGHT|DDSD_PIXELFORMAT;sd.dwWidth=w;sd.dwHeight=h;
 sd.ddsCaps.dwCaps=DDSCAPS_OFFSCREENPLAIN|DDSCAPS_VIDEOMEMORY|DDSCAPS_3DDEVICE;
 sd.ddpfPixelFormat.dwSize=sizeof(DDPIXELFORMAT);sd.ddpfPixelFormat.dwFlags=DDPF_RGB;
 if(cb==16){sd.ddpfPixelFormat.dwRGBBitCount=16;sd.ddpfPixelFormat.dwRBitMask=0xF800;sd.ddpfPixelFormat.dwGBitMask=0x07E0;sd.ddpfPixelFormat.dwBBitMask=0x001F;}
 else {sd.ddpfPixelFormat.dwRGBBitCount=32;sd.ddpfPixelFormat.dwRBitMask=0xFF0000;sd.ddpfPixelFormat.dwGBitMask=0xFF00;sd.ddpfPixelFormat.dwBBitMask=0xFF;}
 if(IDirectDraw7_CreateSurface(vxgl_dd,&sd,&fb->back,0)!=DD_OK){vxgl_log("back buffer %ux%u failed\n",w,h);fb->back=0;return 0;}
 fb->sback.format=cb==16?VX3DN_RGB565:VX3DN_XRGB8888;
 if(!surface_where(fb->back,&fb->sback,&fb->pback)){vxgl_log("back buffer not in usable video memory\n");fb->sback.format=0;
  if(!fb->sback.pitch){dd_release_surface(&fb->back);return 0;}} /* not even lockable */
 fb->cback=fb->pback; /* .825: swrast's address of it (vxgl_fb_lock) */
 /* v10.366: the window's pixels (single-buffered) or black, not old video memory (window_rects sizes by fb->w, fb->h); .573 (peer review): a buffer that could be neither filled nor locked is let go (it was used with its old video memory); the next validate makes it again */
 fb->w=w;fb->h=h;
 if(!fb_seed(fb,fb->back,!db)){fb_free_surfaces(fb);return 0;}
 fb->w=fb->h=0;fb->dmg_on[0]=fb->dmg_on[1]=0;
 if(zb) {
  GLuint zbytes=zb==16?2:4;
  memset(&sd,0,sizeof(sd));sd.dwSize=sizeof(sd);sd.dwFlags=DDSD_CAPS|DDSD_WIDTH|DDSD_HEIGHT|DDSD_PIXELFORMAT;sd.dwWidth=w;sd.dwHeight=h;
  sd.ddsCaps.dwCaps=DDSCAPS_ZBUFFER|DDSCAPS_VIDEOMEMORY;
  sd.ddpfPixelFormat.dwSize=sizeof(DDPIXELFORMAT);
  if(zb==16){sd.ddpfPixelFormat.dwFlags=DDPF_ZBUFFER;sd.ddpfPixelFormat.dwZBufferBitDepth=16;sd.ddpfPixelFormat.dwZBitMask=0xFFFF;}
  else {sd.ddpfPixelFormat.dwFlags=DDPF_ZBUFFER|DDPF_STENCILBUFFER;sd.ddpfPixelFormat.dwZBufferBitDepth=32;sd.ddpfPixelFormat.dwStencilBitDepth=8;
   sd.ddpfPixelFormat.dwZBitMask=0xFFFFFF00UL;sd.ddpfPixelFormat.dwStencilBitMask=0xFF;}
  if(IDirectDraw7_CreateSurface(vxgl_dd,&sd,&fb->depth,0)!=DD_OK){vxgl_log("depth buffer %ux%u (%d) failed\n",w,h,zb);fb->depth=0;}
  else {fb->sdepth.format=zb==16?VX3DN_D16:VX3DN_D24S8;fb->cdepth=0;
   if(!surface_where(fb->depth,&fb->sdepth,&fb->pdepth)||(fb->cdepth=fb->pdepth,0)){vxgl_log("depth not in usable video memory\n");fb->sdepth.format=0;dd_release_surface(&fb->depth);} /* .825: cdepth, swrast's address of it */
   /* v10.245: the stencil plane (the engine's place for D24S8 stencil); swrast reads and writes it there too */
   else if(zb!=16&&(!dd_splane||!dd_splane(fb->depth,&fb->soff,&fb->spitch)||fb->soff!=VX3DN_SPLANE_OFF(&fb->sdepth)||fb->spitch!=VX3DN_SPLANE_PITCH(w)||
     !vxgl_vram_size||fb->soff>vxgl_vram_size||VX3DN_SPLANE_SIZE(w,h)>vxgl_vram_size-fb->soff)){ /* .818 (findings after VXCRACK, lower items): the plane exactly where the engine keeps it (VX3DN_SPLANE_OFF, its pitch) and inside video memory: swrast writes it through vram + soff (only its start was checked) */
    vxgl_log("depth buffer: the HAL has no stencil plane for it (VXDDRAW.DLL older than v10.245?)\n");fb->sdepth.format=0;fb->soff=fb->spitch=0;dd_release_surface(&fb->depth);}
   else if(zb!=16)vxgl_log("stencil plane %08lX pitch %lu\n",(unsigned long)fb->soff,(unsigned long)fb->spitch);}
  /* no depth surface the engine can use: the depth buffer is in system memory and swrast draws everything (vxgl_mesa.c core_targets);
   * Mesa has the depth renderbuffer either way */
  if(!fb->depth){memset(&fb->sdepth,0,sizeof(fb->sdepth));fb->sdepth.pitch=w*zbytes;fb->pdepth=fb_mem(&fb->zmem,&fb->zmem_size,w*zbytes*h);if(!fb->pdepth){fb_free_surfaces(fb);return 0;}
   fb->soff=0;fb->spitch=zb==16?0:VX3DN_SPLANE_PITCH(w);}
  if(fb->spitch&&!fb_mem(&fb->smem,&fb->smem_size,VX3DN_SPLANE_SIZE(w,h))){fb_free_surfaces(fb);return 0;} /* the plane's stand-in when a lock fails */
 }
 fb->w=w;fb->h=h;fb->made++; /* v10.288 */
 vxgl_log("buffers %ux%u: back %08lX pitch %lu, depth %08lX pitch %lu format %lu\n",w,h,(unsigned long)fb->sback.offset,(unsigned long)fb->sback.pitch,
  (unsigned long)fb->sdepth.offset,(unsigned long)fb->sdepth.pitch,(unsigned long)fb->sdepth.format);
 return fb->back!=0;
}
/* the window's client size; the surfaces are made again when it changed or DirectDraw lost them (a mode change) */
static ATOM pb_class; /* (the pbuffer window class, below) */
#define VX_PB_LARGEST 0x4C504256L /* .873 (R10-34): the pbuffer window's user data when made with WGL_PBUFFER_LARGEST_ARB */
static int fb_alive(vxgl_fb *f);
/* .873 (CRITIQUE_R10_869_U2 R10-34): a WGL_PBUFFER_LARGEST_ARB pbuffer's surfaces: the longer side halved until the back and depth fit; the
 * size kept (pb_fit_w / h, which WGL_PBUFFER_WIDTH / HEIGHT report). .874 (review B of .873): until the depth surface is in video memory
 * too (a back that fitted with the depth in system memory drew everything in software). .900L (R18_900K Q03 B4): also run at the
 * pbuffer's creation, so the size it reports then is the size it draws at (made first at the first make-current, it could be smaller) */
static int pb_fit_make(vxgl_fb *fb,GLuint *pw,GLuint *ph,int ok) {
 GLuint w=*pw,h=*ph;int db,zb,sb,cb;vxgl_pf_info(fb->pf,&db,&zb,&sb,&cb);
 while((!ok||(zb&&!fb->depth))&&(w>16||h>16)){if(w>=h)w=(w+1)/2;else h=(h+1)/2;ok=fb_make_surfaces(fb,w,h);}
 if(ok){fb->pb_fit_w=w;fb->pb_fit_h=h;*pw=w;*ph=h;vxgl_log("pbuffer: made at %ux%u (the largest that fits)\n",w,h);}
 return ok;
}
int vxgl_fb_validate(vxgl_ctx *c,vxgl_fb *fb) {
 RECT r;GLuint w,h;
 vxgl_fb_settle(fb);
 if(!fb_alive(fb)||!GetClientRect(fb->hwnd,&r)){ /* .894 (CRITIQUE_R16C_890 R10-367a): a window destroyed after fb_alive takes this branch too; .862 (REVIEW_860F 67g): the lost tests still run (a context current on a dead window kept descriptors of memory a mode change gave to another surface) */
  int lost=0;if(fb->back&&IDirectDrawSurface7_IsLost(fb->back)!=DD_OK){fb->w=0;lost=1;}if(fb->depth&&IDirectDrawSurface7_IsLost(fb->depth)!=DD_OK){fb->w=0;lost=1;}
  if(lost)fb->sf_lost=1; /* .873 (R10-33) */
  if(fb->front&&IDirectDrawSurface7_IsLost(fb->front)!=DD_OK){fb_front_gone(fb);fb->fstate=0;} /* .881 (R10-149) */
  if(lost){extern vxgl_ctx *vxgl_batch_ctx;extern void vx_d3d_gl_drop(void);if(vxgl_batch_ctx&&(vxgl_batch_ctx==c||vxgl_batch_ctx->fb==fb)){vx_d3d_gl_drop();vxgl_batch_ctx=0;} /* .888 (CRITIQUE_R14D_886 R10-246): any context's batch on this window (another context, or a swap with none current, left it open into surfaces freed below), as fb_front_gone tests */} /* .872 (CRITIQUE_R10_869 R10-12): the
   * context's open core batch dropped, not sent: its targets are lost (resize_locked flushed it into memory DirectDraw had handed on) */
  if(lost)fb_free_surfaces(fb); /* .869 (CRITIQUE_R8_866_U2 8): the lost surfaces given up (flushed first): resize_locked then made the targets from the stale descriptors, took the new generation and drew into memory the mode change gave to another surface */
  return !lost&&fb->back!=0;}
 /* (.855, REVIEW_853C 49a: a window gone (its handle maybe another window's now, Windows 98 reuses them): the off-screen storage kept, the window not read */
 w=r.right-r.left;h=r.bottom-r.top;if(!w)w=1;if(!h)h=1;
 if(fb->pb_fit_w){w=fb->pb_fit_w;h=fb->pb_fit_h;} /* .873 (R10-34): the size a largest pbuffer was made at (its window does not change) */
 {int lost=0;if(fb->back&&IDirectDrawSurface7_IsLost(fb->back)!=DD_OK){fb->w=0;lost=1;}
 if(fb->depth&&IDirectDrawSurface7_IsLost(fb->depth)!=DD_OK){fb->w=0;lost=1;}
 if(lost){extern vxgl_ctx *vxgl_batch_ctx;extern void vx_d3d_gl_drop(void);fb->sf_lost=1; /* .873 (R10-33) */if(vxgl_batch_ctx&&(vxgl_batch_ctx==c||vxgl_batch_ctx->fb==fb)){vx_d3d_gl_drop();vxgl_batch_ctx=0;} /* .888 (CRITIQUE_R14D_886 R10-246): any context's batch on this window (another context, or a swap with none current, left it open into surfaces freed below), as fb_front_gone tests */fb_free_surfaces(fb);}} /* .872 (review of .872
  * #3): a live window's lost surfaces too: the open batch dropped and the surfaces given up before the flush below (it sent the batch into memory
  * DirectDraw had handed on) */
 if(fb->front&&IDirectDrawSurface7_IsLost(fb->front)!=DD_OK){fb_front_gone(fb);fb->fstate=0;} /* v10.249: made again when next used; .881 (R10-149) */
 if(vxgl_dd)primary_ok();
 if(w==fb->w&&h==fb->h&&fb->back)return 1;
 if(c)vxgl_hw_flush(c);
 {int ok=fb_make_surfaces(fb,w,h);
  /* .873 (CRITIQUE_R10_869_U2 R10-34): WGL_PBUFFER_LARGEST_ARB honoured when the surfaces are made (the size was fitted to the free memory
   * at create only): the longer side halved until the back and depth fit; the size kept (pb_fit_w / h, which WGL_PBUFFER_WIDTH / HEIGHT report) */
  if(pb_class&&GetClassWord(fb->hwnd,GCW_ATOM)==(WORD)pb_class&&GetWindowLongA(fb->hwnd,GWL_USERDATA)==VX_PB_LARGEST)ok=pb_fit_make(fb,&w,&h,ok);
  return ok;}
}
/* v10.268: a texture's copy for the engine: a DirectDraw texture surface in video memory (a mip chain for more than one level), as the
 * HAL makes Direct3D's; each level's offset from the HAL (VX_DD_Surface), which must be 256-byte aligned with the sampler's pitch */
/* v10.288 (review): a copy that could not be made gives back what it took without counting it as memory given back (vxgl_texmem_freed):
 * two textures that both failed so tried each other again at every state change */
/* v10.307: a level's pitch as the HAL reports it (a DXT surface: its linear size, packed block rows) and as the sampler reads it (rows of
 * at least 32 bytes; the HAL spreads narrow DXT block rows to 32 on Unlock, v10.200) */
static int texmem_dxt(uint32_t f) {return f>=VX3DN_TEX_DXT1&&f<=VX3DN_TEX_DXT5;}
static DWORD texmem_packed(uint32_t f,DWORD w) {return texmem_dxt(f)?(w<4?1:(w+3)/4)*(f==VX3DN_TEX_DXT1?8UL:16UL):w*(f==VX3DN_TEX_RGB565?2UL:4UL);} /* v10.366: R5G6B5 (ACCEL_OPENGL_TEX16) */
static DWORD texmem_rows(uint32_t f,DWORD h) {return texmem_dxt(f)?(h<4?1:(h+3)/4):h;} /* .848 (8b): blocks rounded up, as the HAL */
static int texmem_pitch(const vxgl_texmem *m,GLuint l,DWORD hal,DWORD *sampler) {
 DWORD lw=m->w>>l,lh=m->h>>l,p;if(!lw)lw=1;if(!lh)lh=1;p=texmem_packed(m->format,lw);*sampler=p<32?32:p;
 return texmem_dxt(m->format)?hal==p*texmem_rows(m->format,lh):hal==*sampler;
}
static void alloc_undo(vxgl_texmem *m) {unsigned long f=vxgl_texmem_freed;vxgl_texmem_free(m);vxgl_texmem_freed=f;}
/* v10.317: a block copy (vxgl_texmem_layout: a cube map's face with its mip chain, a 3D texture's slices): one offscreen surface of the
 * desktop's format holding m->block bytes (rows of P = 256 x k bytes, at most 2048 of them), its levels at their offsets from its start */
static DWORD block_pitch(DWORD bytes) {DWORD k=(bytes+256UL*2048UL-1)/(256UL*2048UL);return 256UL*(k?k:1);}
static int block_where(vxgl_texmem *m) {
 DWORD off=0,pitch=0;GLuint l;
 if(!dd_surface((LPDIRECTDRAWSURFACE7)m->surf[0],&off,&pitch)||(off&255)||pitch!=block_pitch(m->block))return 0;
 for(l=0;l<m->levels;l++)m->off[l]=off+m->rel[l];
 return 1;
}
static int block_alloc(vxgl_texmem *m) {
 DDSURFACEDESC2 sd;HRESULT r;DWORD P=block_pitch(m->block),bpp=desktop_bpp==16?2:4;static int logged;
 if(desktop_bpp!=16&&desktop_bpp!=32)return 0;
 memset(&sd,0,sizeof(sd));sd.dwSize=sizeof(sd);sd.dwFlags=DDSD_CAPS|DDSD_WIDTH|DDSD_HEIGHT;
 sd.dwWidth=P/bpp;sd.dwHeight=(m->block+P-1)/P;sd.ddsCaps.dwCaps=DDSCAPS_OFFSCREENPLAIN|DDSCAPS_VIDEOMEMORY;
 if((r=IDirectDraw7_CreateSurface(vxgl_dd,&sd,(LPDIRECTDRAWSURFACE7*)&m->surf[0],0))!=DD_OK){m->surf[0]=0;vxgl_texmem_err=(uint32_t)r;if(r==(HRESULT)0x8007000EUL)vxgl_texmem_full++;if(logged++<8)vxgl_log("texture block %lu bytes: CreateSurface %08lX\n",(unsigned long)m->block,(unsigned long)r);return 0;}
 if(!block_where(m)){if(logged++<8)vxgl_log("texture block %lu bytes: not where the engine can read it\n",(unsigned long)m->block);alloc_undo(m);return 0;}
 {static int n2;if(n2++<16)vxgl_log("texture %ux%u, %u levels, depth %u (block %lu bytes): video memory %08lX\n",m->w,m->h,m->levels,m->depth,(unsigned long)m->block,(unsigned long)m->off[0]);}
 return 1;
}
unsigned long vxgl_texmem_full; /* .817 (vxgl.h) */
int vxgl_texmem_alloc(vxgl_texmem *m) {
 DDSURFACEDESC2 sd;LPDIRECTDRAWSURFACE7 n;DDSCAPS2 caps;GLuint l;DWORD off,pitch;HRESULT r;static int logged;
 vxgl_texmem_err=1; /* .815: DirectDraw's answer when CreateSurface fails (below), 1 for every other failure */
 if(!m->levels||m->levels>VXGL_TEXLEVELS||!vxgl_dd||!dd_surface)return 0; /* .837B: as above */
 if(m->block)return block_alloc(m); /* v10.317 */
 memset(&sd,0,sizeof(sd));sd.dwSize=sizeof(sd);sd.dwFlags=DDSD_CAPS|DDSD_WIDTH|DDSD_HEIGHT|DDSD_PIXELFORMAT|(m->levels>1?DDSD_MIPMAPCOUNT:0);
 sd.dwWidth=m->w;sd.dwHeight=m->h;sd.dwMipMapCount=m->levels;
 sd.ddsCaps.dwCaps=DDSCAPS_TEXTURE|DDSCAPS_VIDEOMEMORY|(m->levels>1?DDSCAPS_MIPMAP|DDSCAPS_COMPLEX:0);
 sd.ddpfPixelFormat.dwSize=sizeof(DDPIXELFORMAT);sd.ddpfPixelFormat.dwFlags=DDPF_RGB|(m->format==VX3DN_TEX_ARGB8888?DDPF_ALPHAPIXELS:0);
 sd.ddpfPixelFormat.dwRGBBitCount=32;sd.ddpfPixelFormat.dwRBitMask=0xFF0000;sd.ddpfPixelFormat.dwGBitMask=0xFF00;sd.ddpfPixelFormat.dwBBitMask=0xFF;
 sd.ddpfPixelFormat.dwRGBAlphaBitMask=m->format==VX3DN_TEX_ARGB8888?0xFF000000UL:0;
 if(m->format==VX3DN_TEX_RGB565){sd.ddpfPixelFormat.dwRGBBitCount=16;sd.ddpfPixelFormat.dwRBitMask=0xF800;sd.ddpfPixelFormat.dwGBitMask=0x7E0;sd.ddpfPixelFormat.dwBBitMask=0x1F;} /* v10.366: the HAL's R5G6B5 texture (vx_d3d_hal.c VX_D3D_format) */
 if(texmem_dxt(m->format)){memset(&sd.ddpfPixelFormat,0,sizeof(sd.ddpfPixelFormat));sd.ddpfPixelFormat.dwSize=sizeof(DDPIXELFORMAT);sd.ddpfPixelFormat.dwFlags=DDPF_FOURCC;
  sd.ddpfPixelFormat.dwFourCC=m->format==VX3DN_TEX_DXT1?0x31545844UL:m->format==VX3DN_TEX_DXT3?0x33545844UL:0x35545844UL;} /* v10.307: DXT1 / DXT3 / DXT5 */
 if((r=IDirectDraw7_CreateSurface(vxgl_dd,&sd,(LPDIRECTDRAWSURFACE7*)&m->surf[0],0))!=DD_OK){m->surf[0]=0;vxgl_texmem_err=(uint32_t)r;if(r==(HRESULT)0x8007000EUL)vxgl_texmem_full++;if(logged++<8)vxgl_log("texture %ux%u, %u levels: CreateSurface %08lX\n",m->w,m->h,m->levels,(unsigned long)r);return 0;}
 for(l=1;l<m->levels;l++){memset(&caps,0,sizeof(caps));caps.dwCaps=DDSCAPS_TEXTURE|DDSCAPS_MIPMAP;
  if(IDirectDrawSurface7_GetAttachedSurface((LPDIRECTDRAWSURFACE7)m->surf[l-1],&caps,&n)!=DD_OK){if(logged++<8)vxgl_log("texture %ux%u: level %u not in the chain\n",m->w,m->h,l);alloc_undo(m);return 0;}
  m->surf[l]=n;}
 for(l=0;l<m->levels;l++){DWORD sp;
  off=0;pitch=0; /* .900L (R18_900K Q02 B5): the log's values when dd_surface failed */
  if(!dd_surface((LPDIRECTDRAWSURFACE7)m->surf[l],&off,&pitch)||(off&255)||!texmem_pitch(m,l,pitch,&sp)){
   if(logged++<8)vxgl_log("texture %ux%u level %u: offset %08lX pitch %lu, not the sampler's\n",m->w,m->h,l,(unsigned long)off,(unsigned long)pitch);alloc_undo(m);return 0;}
  m->off[l]=off;m->pitch[l]=sp;}
 {static int n2;if(n2++<16)vxgl_log("texture %ux%u, %u levels, format %u: video memory %08lX\n",m->w,m->h,m->levels,m->format,(unsigned long)m->off[0]);}
 return 1;
}
void vxgl_texmem_free(vxgl_texmem *m) {
 GLuint l;
 if(m->surf[0])vxgl_texmem_freed++; /* v10.287: a failed copy is tried again */
 for(l=m->levels;l-->1;)if(m->surf[l])IDirectDrawSurface7_Release((LPDIRECTDRAWSURFACE7)m->surf[l]); /* GetAttachedSurface's references */
 if(m->surf[0])IDirectDrawSurface7_Release((LPDIRECTDRAWSURFACE7)m->surf[0]);
 memset(m,0,sizeof(*m));
}
GLubyte *vxgl_texmem_lock(vxgl_texmem *m,GLuint l,uint32_t *pitch) {
 DDSURFACEDESC2 sd;HRESULT r;void *s;uint32_t mk;
 if(l>=m->levels||!(s=m->block?m->surf[0]:m->surf[l]))return 0;
 memset(&sd,0,sizeof(sd));sd.dwSize=sizeof(sd);mk=vxgl_seq_mark(); /* .849 (REVIEW_848C 20b): the packets given before the Lock's own wait */
 if((r=IDirectDrawSurface7_Lock((LPDIRECTDRAWSURFACE7)s,NULL,&sd,DDLOCK_WAIT|DDLOCK_NOSYSLOCK|DDLOCK_WRITEONLY,NULL))!=DD_OK){
  static int logged;if(logged++<8)vxgl_log("texture level %u: lock %08lX\n",l,(unsigned long)r);return 0;}
 vxgl_seq_idle_to(mk); /* v10.366: the HAL's Lock waited for the engine (vx_ddraw.c VXLock); .849: only for what was given before it (another thread's later packets are not finished) */
 if(m->block){*pitch=m->pitch[l];return (GLubyte*)sd.lpSurface+m->rel[l];} /* v10.317: the level in the block, the sampler's pitch */
 *pitch=(uint32_t)sd.lPitch;return (GLubyte*)sd.lpSurface;
}
/* v10.321: the same lock for reading too (a copy drawn into by the engine read back, a framebuffer object's renderbuffer read and written by swrast) */
GLubyte *vxgl_texmem_map(vxgl_texmem *m,GLuint l,uint32_t *pitch) {
 DDSURFACEDESC2 sd;HRESULT r;void *s;uint32_t mk;
 if(l>=m->levels||!(s=m->block?m->surf[0]:m->surf[l]))return 0;
 memset(&sd,0,sizeof(sd));sd.dwSize=sizeof(sd);mk=vxgl_seq_mark(); /* .849 (20b) */
 if((r=IDirectDrawSurface7_Lock((LPDIRECTDRAWSURFACE7)s,NULL,&sd,DDLOCK_WAIT|DDLOCK_NOSYSLOCK,NULL))!=DD_OK){
  static int logged;if(logged++<8)vxgl_log("video memory level %u: lock %08lX\n",l,(unsigned long)r);return 0;}
 vxgl_seq_idle_to(mk); /* .706 (a review of .703): this Lock waited for the engine too (as vxgl_texmem_lock's): the texture ring sees its spares free */
 if(m->block){*pitch=m->pitch[l];return (GLubyte*)sd.lpSurface+m->rel[l];}
 *pitch=(uint32_t)sd.lPitch;return (GLubyte*)sd.lpSurface;
}
/* v10.366: a level's memory without DirectDraw's Lock, which waits for the engine to finish everything (VXLock): the video memory's linear
 * address (VX_DD_Vram, the address the HAL's Lock returns from) at the level's offset, rows of the sampler's pitch (the HAL's for these
 * formats). For a copy no packet still in the engine or the queue reads (vxgl_tex.c's ring, fenced by vxgl_seq_done). Not a block, DXT
 * (the HAL packs and spreads its rows at Lock and Unlock) or lost copy: 0, the caller locks it */
GLubyte *vxgl_texmem_direct(vxgl_texmem *m,GLuint l,uint32_t *pitch) {
 uint32_t lh;
 if(!vxgl_vram_linear||m->block||texmem_dxt(m->format)||l>=m->levels||!m->surf[l]||!m->pitch[l])return 0;
 if(IDirectDrawSurface7_IsLost((LPDIRECTDRAWSURFACE7)m->surf[0])!=DD_OK)return 0;
 lh=m->h>>l;if(!lh)lh=1;
 if(m->off[l]>=vxgl_vram_size||lh>(vxgl_vram_size-m->off[l])/m->pitch[l])return 0;
 *pitch=m->pitch[l];return (GLubyte*)vxgl_vram_linear+m->off[l];
}
void vxgl_texmem_unlock(vxgl_texmem *m,GLuint l) {void *s;if(l>=m->levels)return;s=m->block?m->surf[0]:m->surf[l];if(s)IDirectDrawSurface7_Unlock((LPDIRECTDRAWSURFACE7)s,NULL);} /* .890 (CRITIQUE_R15D_888 R10-320b): the level tested before surf[l] is read */
int vxgl_texmem_lost(vxgl_texmem *m) {
 LPDIRECTDRAWSURFACE7 s=(LPDIRECTDRAWSURFACE7)m->surf[0];
 return s&&IDirectDrawSurface7_IsLost(s)!=DD_OK;
}
/* v10.287 (review): Restore gives the chain memory again, not necessarily where it was (v10.268 kept the old offsets, which the engine
 * then sampled: other surfaces' memory after a mode change). Each level is checked restored and its offset and pitch read from the HAL
 * again, as vxgl_texmem_alloc takes them; anything wrong and the copy is freed (the caller makes a new one). The contents are not back:
 * the caller uploads again. */
int vxgl_texmem_restore(vxgl_texmem *m) {
 LPDIRECTDRAWSURFACE7 s=(LPDIRECTDRAWSURFACE7)m->surf[0];GLuint l;DWORD off=0,pitch=0;HRESULT r;static int logged;
 if(!s)return 0;
 if((r=IDirectDrawSurface7_Restore(s))!=DD_OK){if(logged++<8)vxgl_log("texture %ux%u: restore %08lX, made again\n",m->w,m->h,(unsigned long)r);vxgl_texmem_free(m);return 0;}
 if(m->block){if(!block_where(m)){if(logged++<8)vxgl_log("texture block restored: not usable, made again\n");vxgl_texmem_free(m);return 0;}return 1;} /* v10.317 */
 for(l=0;l<m->levels;l++){DWORD sp=0;
  s=(LPDIRECTDRAWSURFACE7)m->surf[l];
  if(!s||(IDirectDrawSurface7_IsLost(s)!=DD_OK&&IDirectDrawSurface7_Restore(s)!=DD_OK)||!dd_surface(s,&off,&pitch)||(off&255)||!texmem_pitch(m,l,pitch,&sp)){
   if(logged++<8)vxgl_log("texture %ux%u level %u restored: offset %08lX pitch %lu, made again\n",m->w,m->h,l,(unsigned long)off,(unsigned long)pitch);
   vxgl_texmem_free(m);return 0;}
  m->off[l]=off;m->pitch[l]=sp;}
 if(logged++<8)vxgl_log("texture %ux%u, %u levels restored: video memory %08lX\n",m->w,m->h,m->levels,(unsigned long)m->off[0]);
 return 1;
}
/* swrast's access. .825 (VXGL_LOCK_FIX, the owner's investigation, 2026-11-27: OpenGL programs on the VX855 stopped for good about
 * 20 s after DirectDraw was created, at a SwapBuffers after a glReadPixels): v10.267 kept swrast's DirectDraw locks after a batch and
 * returned to the program holding them; GDI32's SwapBuffers then waits for the process's loader lock (GetProcAddress of wglSwapBuffers,
 * before VXGL is reached), which the thread DirectDraw's driver-certification check leaves behind holds while it unloads its DLLs
 * (~20 s on the VX855's storage), and that thread waits for the DirectDraw locks: neither moves. So no DirectDraw lock is taken here
 * at all: swrast writes through each surface's CPU address (cback, cdepth, cfront: DirectDraw's video memory alias, taken once by
 * surface_where's lock and unlock), after what the lock did for it: the queued packets sent, the engines idle (vxgl_engine_wait: every
 * 2D and 3D operation given, the swap's asynchronous present included, finished) and each surface checked not lost (a mode change).
 * v10.267's saving stays, without a lock: after a batch nothing else has used the surfaces until vxgl_fb_settle (an engine packet, a
 * blit to or from them, a context switch, glFinish, the surfaces made again or freed), so the next batch reuses the access with no wait.
 * A surface that cannot be reached (lost, or no address) is not written: swrast gets system memory and the window's size is forgotten,
 * so the next validate makes the surfaces again. */
static void fb_unlock_now(vxgl_fb *fb);
static int fb_alive_all(const vxgl_fb *fb) {
 return !(fb->back&&IDirectDrawSurface7_IsLost(fb->back)!=DD_OK)&&!(fb->depth&&IDirectDrawSurface7_IsLost(fb->depth)!=DD_OK)&&!(fb->front&&IDirectDrawSurface7_IsLost(fb->front)!=DD_OK);
}
int vxgl_fb_lock(vxgl_fb *fb) {
 int ok=1;
 if(fb->locked)return fb->locked++,fb->hold_ok; /* .900L (R18_900K Q02 B4, Q01ge B3): a nested lock answers the outer one's result (it answered 1 after a failed one) */
 if(vxgl_batch_flush())fb->hold=0; /* v10.275: the queued packets drawn first: the access is taken again, after the engine finishes them */
 fb->locked++;
 if(fb->hold) { /* v10.267: swrast's last batch's access: nothing else touched the surfaces since */
  fb->hold=0;
  if(fb_alive_all(fb))return fb->hold_ok;
 }
 fb->held=0;
 fb_damage_all(fb); /* v10.366: swrast may write anywhere */
 /* what the HAL's Lock (VXLock) waited for: the engines idle, the front's asynchronous present done; a lost engine or a surface lost
  * since (a mode change) refused the Lock: neither is written */
 if(!vxgl_engine_wait()||!fb_alive_all(fb))ok=0;
 if(fb->back){if(ok&&fb->cback){fb->pback=fb->cback;fb->held|=1;}else ok=0;}
 if(!(fb->held&1))fb->pback=fb_mem(&fb->cmem,&fb->cmem_size,fb->sback.pitch*fb->h);
 if(fb->depth){if(ok&&fb->cdepth){fb->pdepth=fb->cdepth;fb->held|=2;}else ok=0;}
 if(!(fb->held&2))fb->pdepth=fb_mem(&fb->zmem,&fb->zmem_size,fb->sdepth.pitch*fb->h);
 fb->pfront=0; /* v10.249: the front surface when there is one; v10.261: else the system-memory front (never the back's memory) */
 if(fb->front){
  if(ok&&fb->cfront&&fb->cfront_pitch==fb->sback.pitch){fb->pfront=fb->cfront;fb->held|=4;}
  else {static int logged;
   if(logged++<4)vxgl_log("front buffer surface not reachable (pitch %lu): system memory instead\n",(unsigned long)fb->cfront_pitch);
   fb_front_gone(fb);fb->fsoft=1;if(soft_front(fb))soft_front_fill(fb);}} /* .881 (R10-149) */
 if(!fb->pfront&&fb->fsoft)fb->pfront=soft_front(fb);
 /* v10.245: the plane is in the same block as the Z words, so it is at the same distance from them in the depth surface's mapping */
 fb->pstencil=!fb->spitch?0:(fb->held&2)&&fb->soff?fb->pdepth+(fb->soff-fb->sdepth.offset):fb_mem(&fb->smem,&fb->smem_size,VX3DN_SPLANE_SIZE(fb->w,fb->h));
 /* v10.342 (review): no memory for a stand-in either: the width 0 makes every span (colour, depth, stencil, vxgl_mesa.c HW_CLIPLOOP) write
  * and read nothing, so swrast never reaches a missing buffer; the surfaces are made again at the next validate */
 if(!ok||!fb->pback||!fb->pdepth||(fb->spitch&&!fb->pstencil)||(fb->fsoft&&!fb->pfront)){static int logged;if(logged++<8)vxgl_log("surfaces not reachable (lost): swrast writes nothing until they are made again\n");fb->w=0;ok=0;} /* .900L (Q02 B4): the stand-in missing too is a failure */
 fb->hold_ok=ok;
 return ok;
}
/* v10.267 / .825: the access is forgotten (no DirectDraw lock to let go: none is held) */
static void fb_unlock_now(vxgl_fb *fb) {fb->held=0;fb->hold=0;}
void vxgl_fb_unlock(vxgl_fb *fb) {
 if(!fb->locked||--fb->locked)return;
 fb->hold=1; /* the next batch may reuse the access while nothing else uses the surfaces (vxgl_fb_settle forgets it) */
}
static void fb_settle_only(vxgl_fb *fb) {if(fb&&!fb->locked&&fb->hold)fb_unlock_now(fb);}
void vxgl_fb_settle(vxgl_fb *fb) {vxgl_batch_flush();fb_settle_only(fb);} /* v10.275: and the queued packets sent (everything that settles is about to use the surfaces) */
/* Windows 98 gives a new window the handle of a destroyed one, so a window is known by its handle and a property set on it at
 * SetPixelFormat (a window's properties go with it) */
static const char fb_prop[]="VXGL.fb";
static int fb_alive(vxgl_fb *f) {return IsWindow(f->hwnd)&&GetPropA(f->hwnd,fb_prop)==(HANDLE)f;}
static vxgl_fb *fb_find(HWND w) {vxgl_fb *f;for(f=fbs;f;f=f->next)if(f->hwnd==w&&fb_alive(f))return f;return 0;}
static void fb_forget_dead(void) {
 vxgl_fb **pp=&fbs,*f;
 while((f=*pp)!=0){if(!fb_alive(f)){*pp=f->next;vxgl_fb_release(f);}else pp=&f->next;}
}
void vxgl_fb_destroy(vxgl_fb *f) {fb_wait(f);fb_free_surfaces(f);fb_free_mem(f);_mesa_free(f);}

/* ---------------------------------------------------------------- pixel formats */
/* index: 1 double z16, 2 double z24 s8, 3 double no z, 4 single z16, 5 single z24 s8 */
static const struct {int db,zb,sb;} pf_tab[5]={{1,16,0},{1,24,8},{1,0,0},{0,16,0},{0,24,8}};
static int fb_is_db(const vxgl_fb *fb) {return fb->pf>=1&&fb->pf<=5&&pf_tab[fb->pf-1].db;} /* .881 (S77): pf_tab's five formats (PF_COUNT, below) */
#define PF_COUNT 5
static int pf_count(void) {return (desktop_bpp==16||desktop_bpp==32)?PF_COUNT:0;}
int vxgl_pf_info(int pf,int *db,int *zbits,int *sbits,int *cbits) {
 if(pf<1||pf>PF_COUNT)return 0;
 *db=pf_tab[pf-1].db;*zbits=pf_tab[pf-1].zb;*sbits=pf_tab[pf-1].sb;*cbits=desktop_bpp;return 1;
}
static void pf_describe(int pf,PIXELFORMATDESCRIPTOR *d) {
 int db,zb,sb,cb;vxgl_pf_info(pf,&db,&zb,&sb,&cb);
 memset(d,0,sizeof(*d));d->nSize=sizeof(*d);d->nVersion=1;
 d->dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|(db?PFD_DOUBLEBUFFER|PFD_SWAP_COPY:0);
 d->iPixelType=PFD_TYPE_RGBA;
 if(cb==16){d->cColorBits=16;d->cRedBits=5;d->cRedShift=11;d->cGreenBits=6;d->cGreenShift=5;d->cBlueBits=5;d->cBlueShift=0;}
 else {d->cColorBits=32;d->cRedBits=8;d->cRedShift=16;d->cGreenBits=8;d->cGreenShift=8;d->cBlueBits=8;d->cBlueShift=0;}
 d->cAccumBits=64;d->cAccumRedBits=16;d->cAccumGreenBits=16;d->cAccumBlueBits=16;d->cAccumAlphaBits=16; /* swrast's accumulation buffer */
 d->cDepthBits=(BYTE)zb;d->cStencilBits=(BYTE)sb;d->iLayerType=PFD_MAIN_PLANE;
}
static int window_pf(HWND w) {vxgl_fb *f=fb_find(w);return f?f->pf:0;}

/* ---------------------------------------------------------------- the dispatch table opengl32 calls */
typedef struct {DWORD size;PROC table[336];} ICDTABLE;
static ICDTABLE icd_table={336,{
#define ICD_ENTRY(func) (PROC)gl##func,
#include "icdlist.h"
#undef ICD_ENTRY
}};

/* ---------------------------------------------------------------- contexts */
#define MAX_CTX 32
static vxgl_ctx *ctx_tab[MAX_CTX];
static int ctx_slot(HGLRC h) {int i=(int)(DWORD)h-1;return i>=0&&i<MAX_CTX&&ctx_tab[i]?i:-1;}

BOOL APIENTRY DrvValidateVersion(DWORD v) {
 vx3dn_info i;(void)v;
 if(vxgl_gone)return FALSE;
 if(!vxd_info(&i)){vxgl_log("DrvValidateVersion: the VxD is not ready\n");return FALSE;}
 /* v10.458 (board: VXGL.LOG showed VXGL 3.73 of v10.422 loaded from C:\VXGL.DLL in a screen saver's preview, every packet answered LOST
  * by the newer VxD): this ICD and the VxD must be one build; another build's ICD found first on the search path (the registry held
  * the bare name VXGL.DLL, searched in the program's and the current directory before the system directory) says no, and opengl32
  * draws with Microsoft's own renderer instead */
 {uint32_t o[8];if(!texdbg(0x75,o)||o[0]!=0x75||o[1]!=(uint32_t)DRV_VER_BUILD){char m[MAX_PATH];m[0]=0;GetModuleFileNameA(vxgl_inst,m,sizeof(m));
   vxgl_log("DrvValidateVersion: %s is driver v10.%d, the VxD is v10.%lu: not this ICD's VxD, refused\n",m,DRV_VER_BUILD,o[0]==0x75?(unsigned long)o[1]:0UL);return FALSE;}}
 /* .900L (R18_900K Q02 B7): the letter and its second letter too (TEXDBG 74: .900's builds are all 900, lettered A - Z): an ICD and a VxD of
  * different letters were accepted. A VxD that does not answer 74 (before .900A) is refused by its build number above */
 {uint32_t o[8];if(!texdbg(0x74,o)||o[0]!=0x74||o[1]!=(uint32_t)DRV_VER_BUILD||o[2]!=(uint32_t)DRV_VER_LETTER||o[3]!=(uint32_t)DRV_VER_SUB){char m[MAX_PATH];m[0]=0;GetModuleFileNameA(vxgl_inst,m,sizeof(m));
   vxgl_log("DrvValidateVersion: %s is driver v10.%d letter %d.%d, the VxD is letter %lu.%lu: not this ICD's VxD, refused\n",m,DRV_VER_BUILD,DRV_VER_LETTER,DRV_VER_SUB,o[0]==0x74?(unsigned long)o[2]:0UL,o[0]==0x74?(unsigned long)o[3]:0UL);return FALSE;}}
 /* .588 (VX800 board on DirectX 6.1: OpenGL programs could not start): this ICD keeps its buffers and textures as DirectDraw 7 surfaces.
  * On a DirectDraw without DirectDrawCreateEx it says no here, as for a wrong VxD, and opengl32 draws with Microsoft's own renderer: the
  * program runs, in software, until DirectX 7 or later is installed. Only the export is looked for; nothing is created at this point. */
 {HMODULE m=LoadLibraryA("DDRAW.DLL");int ok=m&&GetProcAddress(m,"DirectDrawCreateEx");if(m)FreeLibrary(m);
  if(!ok){vxgl_log("DrvValidateVersion: DDRAW.DLL has no DirectDrawCreateEx (DirectX older than 7): refused, opengl32 draws in software\n");return FALSE;}}
 return TRUE;
}
int APIENTRY DrvDescribePixelFormat(HDC hdc,int pf,UINT n,PIXELFORMATDESCRIPTOR *d) {
 if(vxgl_gone)return 0;
 (void)hdc;vxgl_screen_bpp();
 if(!d)return pf_count();
 if(pf<1||pf>pf_count()||n<sizeof(PIXELFORMATDESCRIPTOR)){SetLastError(ERROR_INVALID_PARAMETER);return 0;}
 pf_describe(pf,d);return pf_count();
}
/* lock order: the engine lock, then the list lock (MakeCurrent and the swap hold the engine and look windows up; creating and deleting a
 * context hold the list and flush the engine) */
static void big_lock(void) {vxgl_engine_lock();list_lock();}
static void big_unlock(void) {list_unlock();vxgl_engine_unlock();}
BOOL APIENTRY DrvSetPixelFormat(HDC hdc,int pf) {
 HWND w;vxgl_fb *f;
 if(vxgl_gone)return FALSE;
 w=WindowFromDC(hdc);
 vxgl_screen_bpp();
 if(!w||pf<1||pf>pf_count())return FALSE;
 big_lock();fb_forget_dead();
 f=fb_find(w);
 if(!f) {
  f=(vxgl_fb*)_mesa_calloc(sizeof(vxgl_fb));if(!f){big_unlock();return FALSE;}
  if(!SetPropA(w,fb_prop,(HANDLE)f)){_mesa_free(f);big_unlock();return FALSE;}
  f->hwnd=w;f->cb=desktop_bpp;f->next=fbs;fbs=f;
 }
 if(f->pf&&f->pf!=pf){big_unlock();return FALSE;} /* once per window, as GDI */
 f->pf=pf;big_unlock();
 vxgl_log("SetPixelFormat %d on %p\n",pf,(void*)w);
 return TRUE;
}
/* .818 (findings after VXCRACK on .816, F1): the creating thread's FPU and SSE checked (vx_d3d_fpu_check: CR0.EM, the x87's speed, one
 * STMXCSR in an exception handler). Found emulated, every SSE path of the process goes off for good (Mesa's own transform and clip test
 * back, the SSE pass, the fused stage, the SSE2 index scan and span kernels, the SSE lighting helpers, MXCSR no longer touched) and
 * VXGL.LOG says so: OpenGL then draws, slowly, where it died at its first frame */
/* .857 (REVIEW_856A 54a): the timing before big_lock (its rounds sleep 50 ms apart), the verdict applied under it (vxgl_fpu_guard). The
 * ICD's check runs on the thread's own x87 state (no fnsave): .856's fixed control word (027F) matters here and stays */
/* .883 (CRITIQUE_R12_880C R10-193): the clock count and CR0 are the caller's locals (two threads creating contexts at once wrote one
 * static each, before the lock: one thread's verdict printed with the other's numbers) */
/* .861 (REVIEW_860A 62v): the check bracketed by fnsave / frstor: fpu_setcw's fnclex cleared the program's own pending exception flags
 * (once per context: no speed cost) */
#ifdef __WATCOMC__
static void vxgl_fnsave(void *p);
#pragma aux vxgl_fnsave = "fnsave [edi]" parm [edi] modify exact [];
static void vxgl_frstor(const void *p);
#pragma aux vxgl_frstor = "frstor [edi]" parm [edi] modify exact [];
#else
static void vxgl_fnsave(void *p) {(void)p;}
static void vxgl_frstor(const void *p) {(void)p;}
#endif
static uint32_t vxgl_fpu_time(uint32_t *clk_out,uint32_t *cr0_out) {extern uint32_t vx_d3d_fpu_check_r(int,int,uint32_t *);uint32_t clk=0,why,fs[28];vxgl_fnsave(fs);vxgl_frstor(fs);why=vx_d3d_fpu_check_r(vxgl_sse_ok,3,&clk);vxgl_frstor(fs);*clk_out=clk;*cr0_out=0xFFFFFFFFUL;
 if(why==2){DWORD in2[2],o2[8];memset(o2,0,sizeof(o2));in2[0]=0xBC;in2[1]=0x46D0003UL;*cr0_out=vxd_call(0x85500022UL,in2,8,o2,32)&&(o2[0]&0xFF)==0xBC?o2[2]:0xFFFFFFFEUL;} /* (CR0: EM bit 2 a real trap, clear a stall) */
 return why;}
static void vxgl_fpu_guard(uint32_t why,uint32_t vxgl_fpu_clk,uint32_t vxgl_fpu_cr0) {
 extern uint32_t vx_d3d_sse2;extern void vxgl_sse_uninstall(void);
 extern int vxgl_ssepass_on,vxgl_ssepass_sse2,_vbo_vx855_minmax2,_mesa_vx855_rsqrt,vxgl_gl_storesnap;
 {DWORD (WINAPI *note)(DWORD,DWORD)=(DWORD (WINAPI*)(DWORD,DWORD))dd_p_fpunote;if(note)note(why,vxgl_fpu_clk);} /* .832 (A2): looked up in dd_modules, before big_lock */ /* .819: VXREG reports it */
 if(!why){static int said;if(!said++)vxgl_log("FPU: the processor's own (400 x87 operations in %lu clocks, .856)%s\n",(unsigned long)vxgl_fpu_clk,vxgl_sse_ok?", STMXCSR runs":"");return;}
 vxgl_log("FPU: this thread's FPU is EMULATED (%s; CR0 %08lX): every SSE path off for this process\n",why==1?"CR0.EM set":why==2?"x87 operations a hundred times too slow":"STMXCSR faulted",(unsigned long)vxgl_fpu_cr0);
 vxgl_sse_ok=0;vxgl_fuse_on=0;vxgl_ssepass_on=0;vxgl_ssepass_sse2=0;_vbo_vx855_minmax2=0;_mesa_vx855_rsqrt=0;vx_d3d_sse2=0;vxgl_gl_storesnap=0;vxgl_sse_uninstall(); /* .856 (53n): the store-time snap too (SSE) */
}
HGLRC APIENTRY DrvCreateContext(HDC hdc) {
 HWND w;int pf,i;vxgl_ctx *c;
 if(vxgl_gone)return 0;
 dd_modules(); /* .820 (B8): before any lock */
 (void)dd_init(); /* .832 (design check A2): DirectDraw made here, before big_lock and the engine lock (DirectDrawCreateEx loads and calls into DLLs: the loader lock), not first at fb_make_surfaces under the engine lock */
 {uint32_t fclk,fcr0;const uint32_t fw=vxgl_fpu_time(&fclk,&fcr0); /* .857 (54a): timed before the lock; .883 (R10-193): its numbers in locals */
 big_lock(); /* v10.330 (review #20): before the window list is read (another thread's call can free a dead window's entry under it) */
 vxgl_fpu_guard(fw,fclk,fcr0);} /* .818 (F1) */
 w=WindowFromDC(hdc);pf=w?window_pf(w):0;
 if(!pf){big_unlock();vxgl_log("CreateContext: no pixel format set\n");SetLastError(ERROR_INVALID_PIXEL_FORMAT);return 0;}
 for(i=0;i<MAX_CTX&&ctx_tab[i];i++);
 if(i==MAX_CTX){big_unlock();return 0;}
 vxgl_hw_enabled=(1)!=0; /* per context (v10.241): VXGL.EXE draws with the engine off in the same process */
 {char e[4];if(env_ok(GetEnvironmentVariableA("VXGL_HW",e,sizeof(e)),sizeof(e)))vxgl_hw_enabled=e[0]!='0';} /* v10.310: the test programs' engine-off run (process-local: nothing left behind when a run stops) */
 c=vxgl_create_context(pf,hdc,0);
 if(c)prof_clear(); /* v10.270 */
 if(c)ctx_tab[i]=c;
 big_unlock();
 vxgl_log("CreateContext %d -> %p\n",i+1,(void*)c);
 return c?(HGLRC)(DWORD)(i+1):0;
}
HGLRC APIENTRY DrvCreateLayerContext(HDC hdc,int layer) {if(layer){SetLastError(ERROR_INVALID_PARAMETER);return 0;}return DrvCreateContext(hdc);}
BOOL APIENTRY DrvDeleteContext(HGLRC h) {
 int i;
 if(vxgl_gone)return TRUE; /* v10.260: process exit: the memory goes with the process */
 big_lock();i=ctx_slot(h);
 vxgl_log("DeleteContext %lu -> %p\n",(unsigned long)(DWORD)h,i<0?(void*)0:(void*)ctx_tab[i]);
 if(i<0){big_unlock();return FALSE;}
 /* v10.259: a context current in another thread is not deleted (wglDeleteContext documents it as an error): that thread would go on with freed memory */
 vxgl_orphan_reap(ctx_tab[i]); /* .830 (advisor j): a context whose thread ended current is free again */
 if(ctx_tab[i]->owner&&ctx_tab[i]->owner!=GetCurrentThreadId()){vxgl_log("DeleteContext: %p is current in thread %lX: refused\n",(void*)ctx_tab[i],(unsigned long)ctx_tab[i]->owner);big_unlock();SetLastError(ERROR_BUSY);return FALSE;}
 {int freed;prof_report(); /* v10.270 */
  freed=vxgl_destroy_context(ctx_tab[i]);
  ctx_tab[i]=0; /* the handle is retired either way: a broken context (v10.261: detached, quarantined, not freed) is never handed out again */
  fb_forget_dead();big_unlock(); /* a window destroyed before its context: freed now */
  if(!freed){SetLastError(ERROR_INVALID_HANDLE);return FALSE;}
  return TRUE;}
}
/* v10.259: the slot table under the lock in every entry that reads it (a context deleted by another thread meanwhile was used after it was freed) */
BOOL APIENTRY DrvCopyContext(HGLRC a,HGLRC b,UINT mask) {
 int i,j;BOOL r=FALSE;if(vxgl_gone)return FALSE;big_lock();i=ctx_slot(a);j=ctx_slot(b);
 if(i>=0&&j>=0){vxgl_orphan_reap(ctx_tab[i]);vxgl_orphan_reap(ctx_tab[j]);} /* .830 */
 if(i>=0&&j>=0&&ctx_tab[j]->owner&&ctx_tab[j]->owner!=GetCurrentThreadId()){vxgl_log("CopyContext: %p is current in thread %lX: refused\n",(void*)ctx_tab[j],(unsigned long)ctx_tab[j]->owner);big_unlock();SetLastError(ERROR_BUSY);return FALSE;} /* .817 (first audit H4) */
 if(i>=0&&j>=0&&ctx_tab[i]->owner&&ctx_tab[i]->owner!=GetCurrentThreadId()){vxgl_log("CopyContext: source %p is current in thread %lX: refused\n",(void*)ctx_tab[i],(unsigned long)ctx_tab[i]->owner);big_unlock();SetLastError(ERROR_BUSY);return FALSE;} /* .843 (REVIEW_841K 8e): the source too (Mesa's copy read a context another thread was changing) */
 if(i>=0&&j>=0){
  /* .837 (the advisor's MASTER_836D L3): the source's current values made current first when it is this thread's (Mesa's copy reads
   * ctx->Current, which the vertex code may still hold back), and the copy's viewport made the ICD's (ViewportMatrix is worked out only on
   * a flip or height change) */
  if((mask&GL_CURRENT_BIT)&&ctx_tab[i]->owner==GetCurrentThreadId()){GLcontext *sc=&ctx_tab[i]->gl;FLUSH_CURRENT(sc,0);}
  if(ctx_tab[j]->owner==GetCurrentThreadId()){GET_CURRENT_CONTEXT(cur);if(cur==&ctx_tab[j]->gl)FLUSH_VERTICES(cur,0);vxgl_hw_flush(ctx_tab[j]);} /* .894 (CRITIQUE_R16C_890 R10-358): the destination's own pending vertices drawn before the copy changes its state (DrvShareLists does this first) */
  _mesa_copy_context(&ctx_tab[i]->gl,&ctx_tab[j]->gl,mask);ctx_tab[j]->new_state=~0U;
  if(mask&GL_VIEWPORT_BIT)vxgl_calc_viewport(&ctx_tab[j]->gl);
  r=TRUE;}big_unlock();return r;
}
/* .765 (outside audit of .757, item 1): _mesa_share_state drops context b's shared state (freed when b held its last reference) and points
 * b at a's. Before: wglShareLists(h, h) freed the state it then used; and b's texture units and current programs still pointed at the
 * objects of the state just freed (its defaults always), and its held batch at its textures. Now: the same context or the same state
 * already shared is a success with nothing done; b's batch is drawn first; b's texture units and current programs are bound to the
 * new state's defaults (the references the old state's objects held given back first, while that state still exists); everything
 * of b's derived state built again. */
#include "texobj.h"
#include "atifragshader.h" /* .881 (R10-160): _mesa_delete_ati_fragment_shader */
static void share_buffers(GLcontext *g);
static void share_rebind(GLcontext *g,struct gl_shared_state *ns) {
 GLuint u;
 for(u=0;u<MAX_TEXTURE_UNITS;u++){struct gl_texture_unit *t=&g->Texture.Unit[u];
  _mesa_reference_texobj(&t->Current1D,ns->Default1D);_mesa_reference_texobj(&t->Current2D,ns->Default2D);_mesa_reference_texobj(&t->Current3D,ns->Default3D);
  _mesa_reference_texobj(&t->CurrentCubeMap,ns->DefaultCubeMap);_mesa_reference_texobj(&t->CurrentRect,ns->DefaultRect);t->_Current=NULL;}
 /* the programs: the reference only (each is owned by its state's table or is the state's default, freed with the state) */
 /* .881 (CRITIQUE_R12_880 R10-160): a program whose last reference was Current (the application deleted it while bound) is deleted here, as
  * Mesa's unbinding and buf_null do (Id 0: a state's default, freed with its state) */
 {struct gl_vertex_program *o=g->VertexProgram.Current;
  g->VertexProgram.Current=(struct gl_vertex_program*)ns->DefaultVertexProgram;if(g->VertexProgram.Current)g->VertexProgram.Current->Base.RefCount++;
  if(o&&--o->Base.RefCount<=0&&o->Base.Id)(*g->Driver.DeleteProgram)(g,&o->Base);}
 {struct gl_fragment_program *o=g->FragmentProgram.Current;
  g->FragmentProgram.Current=(struct gl_fragment_program*)ns->DefaultFragmentProgram;if(g->FragmentProgram.Current)g->FragmentProgram.Current->Base.RefCount++;
  if(o&&--o->Base.RefCount<=0&&o->Base.Id)(*g->Driver.DeleteProgram)(g,&o->Base);}
 {struct ati_fragment_shader *o=g->ATIFragmentShader.Current;
  g->ATIFragmentShader.Current=ns->DefaultFragmentShader;if(g->ATIFragmentShader.Current)g->ATIFragmentShader.Current->RefCount++;
  if(o&&--o->RefCount<=0&&o->Id)_mesa_delete_ati_fragment_shader(g,o);}
 share_buffers(g); /* .817 (C4) */
}
/* .817 (first audit C4): b's other bindings into the state it leaves. Buffer objects go back to the null buffer (their references
 * given back while that state still holds them, as glDeleteBuffers does); a framebuffer object, renderbuffer, vertex array object or
 * GLSL program of that state bound in b refuses the share (they would be freed with it while b still used them) */
static void buf_null(GLcontext *g,struct gl_buffer_object **b) {struct gl_buffer_object *o=*b,*n=g->Array.NullBufferObj;if(!o||!n||o==n)return;o->RefCount--;*b=n;n->RefCount++;
 if(o->RefCount<=0&&o->Name)(*g->Driver.DeleteBuffer)(g,o);} /* .837 (the advisor's MASTER_836D L13): the last reference given back deletes it (a leak), as glDeleteBuffers' own unbinding does */
/* .900L (R18_900K Q02 B9): an enabled array that reads from a buffer object refuses the share too: share_buffers puts the null buffer
 * in its place but leaves its pointer (an offset into the buffer) and its enable, so the next draw read the offset as a client address */
static int arr_vbo(const struct gl_client_array *a) {return a->Enabled&&a->BufferObj&&a->BufferObj->Name;}
static int share_arrays_vbo(GLcontext *g) {
 const struct gl_array_object *o=g->Array.ArrayObj;GLuint k;if(!o)return 0;
 if(arr_vbo(&o->Vertex)||arr_vbo(&o->Normal)||arr_vbo(&o->Color)||arr_vbo(&o->SecondaryColor)||arr_vbo(&o->FogCoord)||arr_vbo(&o->Index)||arr_vbo(&o->EdgeFlag))return 1;
 for(k=0;k<MAX_TEXTURE_COORD_UNITS;k++)if(arr_vbo(&o->TexCoord[k]))return 1;
 for(k=0;k<VERT_ATTRIB_MAX;k++)if(arr_vbo(&o->VertexAttrib[k]))return 1;
 return 0;
}
static int share_movable(GLcontext *g) {
 return !(g->DrawBuffer&&g->DrawBuffer->Name)&&!(g->ReadBuffer&&g->ReadBuffer->Name)&&!g->CurrentRenderbuffer&&g->Array.ArrayObj==g->Array.DefaultArrayObj&&!g->Shader.CurrentProgram&&!share_arrays_vbo(g);
}
static void share_buffers(GLcontext *g) {
 struct gl_array_object *o=g->Array.ArrayObj;GLuint k;
 buf_null(g,&g->Array.ArrayBufferObj);buf_null(g,&g->Array.ElementArrayBufferObj);buf_null(g,&g->Pack.BufferObj);buf_null(g,&g->Unpack.BufferObj);
 if(!o)return;
 buf_null(g,&o->Vertex.BufferObj);buf_null(g,&o->Normal.BufferObj);buf_null(g,&o->Color.BufferObj);buf_null(g,&o->SecondaryColor.BufferObj);
 buf_null(g,&o->FogCoord.BufferObj);buf_null(g,&o->Index.BufferObj);buf_null(g,&o->EdgeFlag.BufferObj);
 for(k=0;k<MAX_TEXTURE_COORD_UNITS;k++)buf_null(g,&o->TexCoord[k].BufferObj);
 for(k=0;k<VERT_ATTRIB_MAX;k++)buf_null(g,&o->VertexAttrib[k].BufferObj);
}
/* .900L (R18_900K Q01ge B1, Q02 B10, Q02ge B1): share_rebind and Mesa's _mesa_share_state change the reference counts of both namespaces'
 * objects (the defaults, the bound programs and buffers) with no lock of Mesa's own; a third context sharing either namespace and
 * current in another thread could change the same counts at once (its binds). The share is refused then, as for the two named
 * contexts (.817 C4, .894 R10-355): only contexts current in no thread or in this one share either state while it runs */
static int share_busy(const vxgl_ctx *x,const vxgl_ctx *y) {
 int k;const DWORD me=GetCurrentThreadId();const struct gl_shared_state *sa=x->gl.Shared,*sb=y->gl.Shared;
 for(k=0;k<MAX_CTX;k++){const vxgl_ctx *c=ctx_tab[k];if(!c||c==x||c==y||!c->owner||c->owner==me)continue;
  if((sa&&c->gl.Shared==sa)||(sb&&c->gl.Shared==sb))return 1;}
 return 0;
}
BOOL APIENTRY DrvShareLists(HGLRC a,HGLRC b) {
 int i,j;BOOL r=FALSE;if(vxgl_gone)return FALSE;big_lock();i=ctx_slot(a);j=ctx_slot(b);
 if(i>=0&&j>=0){vxgl_orphan_reap(ctx_tab[j]);if(i!=j)vxgl_orphan_reap(ctx_tab[i]);} /* .830 (advisor j); .847 (outside VXGL review 2b): the source too, as DrvCopyContext */
 if(i>=0&&j>=0){GLcontext *gb=&ctx_tab[j]->gl,*ga=&ctx_tab[i]->gl;
  if(i==j||(ga->Shared&&ga->Shared==gb->Shared))r=TRUE;
  else if(ctx_tab[j]->owner&&ctx_tab[j]->owner!=GetCurrentThreadId()){vxgl_log("ShareLists: %p is current in thread %lX: refused\n",(void*)ctx_tab[j],(unsigned long)ctx_tab[j]->owner);big_unlock();SetLastError(ERROR_BUSY);return FALSE;} /* .817 (first audit C4): as DeleteContext */
  else if(ctx_tab[i]->owner&&ctx_tab[i]->owner!=GetCurrentThreadId()){vxgl_log("ShareLists: source %p is current in thread %lX: refused\n",(void*)ctx_tab[i],(unsigned long)ctx_tab[i]->owner);big_unlock();SetLastError(ERROR_BUSY);return FALSE;} /* .894 (CRITIQUE_R16C_890 R10-355): as DrvCopyContext: share_rebind changes the shared default programs' counts under big_lock only, and a thread with the source current changes them under the state's mutex */
  else if(share_busy(ctx_tab[i],ctx_tab[j])){vxgl_log("ShareLists: another context sharing %p's or %p's objects is current in another thread: refused\n",(void*)ctx_tab[i],(void*)ctx_tab[j]);big_unlock();SetLastError(ERROR_BUSY);return FALSE;} /* .900L (R18_900K Q01ge B1, Q02 B10, Q02ge B1) */
  else if(!share_movable(gb)){vxgl_log("ShareLists: %p has its own framebuffer object, renderbuffer, vertex array object or GLSL program bound: refused\n",(void*)ctx_tab[j]);big_unlock();SetLastError(ERROR_BUSY);return FALSE;}
  else if(ga->Shared&&gb->Shared){{GET_CURRENT_CONTEXT(cur);if(cur==gb)FLUSH_VERTICES(gb,0);} /* .847 (2a): Mesa's own pending vertices first, as make_current does */vxgl_hw_flush(ctx_tab[j]);share_rebind(gb,ga->Shared);r=_mesa_share_state(gb,ga)?TRUE:FALSE;gb->NewState=_NEW_ALL;ctx_tab[j]->new_state=~0U;vxgl_tex_cur_clear(ctx_tab[j]);}} /* .900L (R18_900K Q01ge B4, Q02ge B2): the context's kept textures (protected from eviction) were the old namespace's, which the share may have freed: forgotten; the next translation takes the new ones */
 big_unlock();return r;
}
void *APIENTRY DrvSetContext(HDC hdc,HGLRC h,void *callback) {
 int i,ok;(void)callback;
 if(vxgl_gone)return 0;
 if(!hdc||!h){vxgl_make_current(0,0);return 0;}
 big_lock();i=ctx_slot(h);ok=i>=0&&vxgl_make_current(ctx_tab[i],hdc);big_unlock();
 return ok?&icd_table:0;
}
BOOL APIENTRY DrvReleaseContext(HGLRC h) {(void)h;if(!vxgl_gone)vxgl_make_current(0,0);return TRUE;}
static int ctx_live(const vxgl_ctx *c) {int i;if(!c)return 0;for(i=0;i<MAX_CTX;i++)if(ctx_tab[i]==c)return 1;return 0;} /* .883 (R10-186): a context still in the table */
BOOL APIENTRY DrvSwapBuffers(HDC hdc) {
 GLcontext *gl;BOOL r;
 if(vxgl_gone)return FALSE;
 vxgl_engine_lock();
 {GET_CURRENT_CONTEXT(g0);gl=g0;} /* .883 (R10-186): the context read under the engine lock, and only one still in ctx_tab (another thread's DeleteContext freed it between the read and the lock) */
 if(gl&&!ctx_live(VXGL_CTX(gl)))gl=0;
 if(gl&&(VXGL_CTX(gl)->owner!=GetCurrentThreadId()||VXGL_CTX(gl)->orphan))gl=0; /* .830: or an orphan. v10.309 (review): the process-wide current context of another thread is not this caller's */
 {extern uint32_t vxgl_frame;vxgl_frame++;} /* .815: textures' last use by frame (vxgl_tex.c tex_evict) */
 /* .883 (R10-189): the once-a-second INFO call at a swap deleted (its answer was thrown away; the switch words are read when the ICD starts) */
 if(gl)r=vxgl_swap(VXGL_CTX(gl),hdc)?TRUE:FALSE;
 else {vxgl_fb *f=vxgl_fb_for(hdc);vxgl_hw_flush_all();r=f&&vxgl_swap_blit(f)?TRUE:FALSE;if(f){f->fstate=f->pb_keep?1:0;f->pb_keep=0;(void)vxgl_fb_validate(0,f);}} /* E776 (outside audit, GL-9): as the swap with a context: the front read again when next used, lost surfaces made again */ /* SwapBuffers needs no current context: what the window's back buffer holds; v10.288 (review): with the core's batch drawn first */
 if(!r){static int logged;if(logged++<8)vxgl_log("SwapBuffers(%p) failed: window %p, %s\n",(void*)hdc,(void*)WindowFromDC(hdc),vxgl_fb_for(hdc)?"its buffers not shown":"no pixel format of ours on it");}
 vxgl_engine_unlock();
 return r;
}
BOOL APIENTRY DrvSwapLayerBuffers(HDC hdc,UINT planes) {if(planes&WGL_SWAP_MAIN_PLANE)return DrvSwapBuffers(hdc);return TRUE;}
/* v10.354: WGL extensions are resolved by the ICD, separately from Mesa's GL dispatch. */
static vxgl_ctx *wgl_current(void) {GET_CURRENT_CONTEXT(g);vxgl_ctx *c=g?VXGL_CTX(g):0;
 return c&&ctx_live(c)&&c->owner==GetCurrentThreadId()&&!c->orphan?c:0;} /* .830: not an orphan; .894 (CRITIQUE_R16C_890 R10-354): ctx_live first (another thread's DeleteContext may have freed c before owner and orphan are read) */
static BOOL APIENTRY vx_wgl_swap_interval(int n) { /* .883 (R10-186): the context read under the engine lock; .883 (A3): a negative interval is adaptive (WGL_EXT_swap_control_tear), -4 the least */
 vxgl_ctx *c;
 if(n<-4){SetLastError(ERROR_INVALID_DATA);return FALSE;}
 if(n>4)n=4;
 vxgl_engine_lock();c=wgl_current();
 if(!c||!c->fb){vxgl_engine_unlock();SetLastError(ERROR_DC_NOT_FOUND);return FALSE;}
 c->fb->swap_interval=n;c->fb->swap_interval_set=1;vxgl_engine_unlock();return TRUE;
}
int vxgl_swap_default=-1; /* .883 (CRITIQUE_882_RESULTS A2): adaptive (a frame ready before the blank waits for it, a late one is shown at once: 45 fps of work is not shown as 30); a value, not a switch. v10.358: ACCEL_OPENGL_SWAPINTERVAL, a window's interval until the application sets one; v10.362: default 0 (WinTune's OpenGL fill test 17 MPixels/s with 1, 106 with 0: a benchmark swapping often waited a blank each time; programs that want vsync ask, as Quake 2's gl_swapinterval) */
static int APIENTRY vx_wgl_get_swap_interval(void) {vxgl_ctx *c;int n=0;
 vxgl_engine_lock();c=wgl_current(); /* .883 (R10-186) */
 if(!c||!c->fb){vxgl_engine_unlock();SetLastError(ERROR_DC_NOT_FOUND);return 0;}
 n=c->fb->swap_interval_set?c->fb->swap_interval:vxgl_swap_default;vxgl_engine_unlock();return n;
}
static const char *APIENTRY vx_wgl_extensions(void) {return "WGL_EXT_swap_control WGL_EXT_swap_control_tear WGL_EXT_extensions_string WGL_ARB_extensions_string WGL_ARB_pixel_format WGL_ARB_pbuffer";}
static const char *APIENTRY vx_wgl_extensions_arb(HDC dc) {(void)dc;return vx_wgl_extensions();}

/* v10.357: WGL_ARB_pixel_format. The five formats of pf_tab, by attribute: minimum criteria for the bit counts (the format's at least the
 * one asked for), exact match for everything else; an attribute this ICD has no such thing for (stereo, alpha, aux buffers, multisampling,
 * overlays, colour index, GDI or bitmap drawing, palettes) matches only when 0 / FALSE is asked for */
#define WGLA_NUMBER_PIXEL_FORMATS 0x2000
#define WGLA_DRAW_TO_WINDOW 0x2001
#define WGLA_DRAW_TO_BITMAP 0x2002
#define WGLA_ACCELERATION 0x2003
#define WGLA_NEED_PALETTE 0x2004
#define WGLA_NEED_SYSTEM_PALETTE 0x2005
#define WGLA_SWAP_LAYER_BUFFERS 0x2006
#define WGLA_SWAP_METHOD 0x2007
#define WGLA_NUMBER_OVERLAYS 0x2008
#define WGLA_NUMBER_UNDERLAYS 0x2009
#define WGLA_TRANSPARENT 0x200A
#define WGLA_SHARE_DEPTH 0x200C
#define WGLA_SHARE_STENCIL 0x200D
#define WGLA_SHARE_ACCUM 0x200E
#define WGLA_SUPPORT_GDI 0x200F
#define WGLA_SUPPORT_OPENGL 0x2010
#define WGLA_DOUBLE_BUFFER 0x2011
#define WGLA_STEREO 0x2012
#define WGLA_PIXEL_TYPE 0x2013
#define WGLA_COLOR_BITS 0x2014
#define WGLA_RED_BITS 0x2015
#define WGLA_RED_SHIFT 0x2016
#define WGLA_GREEN_BITS 0x2017
#define WGLA_GREEN_SHIFT 0x2018
#define WGLA_BLUE_BITS 0x2019
#define WGLA_BLUE_SHIFT 0x201A
#define WGLA_ALPHA_BITS 0x201B
#define WGLA_ALPHA_SHIFT 0x201C
#define WGLA_ACCUM_BITS 0x201D
#define WGLA_ACCUM_RED_BITS 0x201E
#define WGLA_ACCUM_GREEN_BITS 0x201F
#define WGLA_ACCUM_BLUE_BITS 0x2020
#define WGLA_ACCUM_ALPHA_BITS 0x2021
#define WGLA_DEPTH_BITS 0x2022
#define WGLA_STENCIL_BITS 0x2023
#define WGLA_AUX_BUFFERS 0x2024
#define WGLA_FULL_ACCELERATION 0x2027
#define WGLA_SWAP_COPY 0x2029
#define WGLA_SWAP_UNDEFINED 0x202A
#define WGLA_TYPE_RGBA 0x202B
#define WGLA_DRAW_TO_PBUFFER 0x202D
#define WGLA_MAX_PBUFFER_PIXELS 0x202E
#define WGLA_MAX_PBUFFER_WIDTH 0x202F
#define WGLA_MAX_PBUFFER_HEIGHT 0x2030
#define WGLA_PBUFFER_LARGEST 0x2033
#define WGLA_PBUFFER_WIDTH 0x2034
#define WGLA_PBUFFER_HEIGHT 0x2035
#define WGLA_PBUFFER_LOST 0x2036
#define WGLA_SAMPLE_BUFFERS 0x2041
#define WGLA_SAMPLES 0x2042
#define WGLA_ERROR_INVALID_PIXEL_TYPE 0x2043
#define VXGL_PBUFFER_MAX 2048
/* the value of attribute a for format pf (1-based); 0 with *ok = 0 for an attribute this ICD does not know */
static int pf_attrib(int pf,int a,int *ok) {
 PIXELFORMATDESCRIPTOR d;pf_describe(pf,&d);*ok=1;
 switch(a){
 case WGLA_NUMBER_PIXEL_FORMATS:return pf_count();
 case WGLA_DRAW_TO_WINDOW:case WGLA_SUPPORT_OPENGL:case WGLA_DRAW_TO_PBUFFER:return 1;
 case WGLA_SHARE_DEPTH:case WGLA_SHARE_STENCIL:case WGLA_SHARE_ACCUM:return 1; /* .846 (outside VXGL review 3j): the main plane shares them with itself (WGL_ARB_pixel_format: always TRUE for layer 0) */
 case WGLA_DRAW_TO_BITMAP:case WGLA_NEED_PALETTE:case WGLA_NEED_SYSTEM_PALETTE:case WGLA_SWAP_LAYER_BUFFERS:case WGLA_NUMBER_OVERLAYS:case WGLA_NUMBER_UNDERLAYS:
 case WGLA_TRANSPARENT:case WGLA_SUPPORT_GDI:case WGLA_STEREO:case WGLA_AUX_BUFFERS:
 case WGLA_ALPHA_BITS:case WGLA_ALPHA_SHIFT:case WGLA_SAMPLE_BUFFERS:case WGLA_SAMPLES:return 0;
 case 0x2037:case 0x2038:case 0x2039:case 0x203A:case 0x203B:return 0; /* E781 (outside audit, GL-15): WGL_TRANSPARENT_*_VALUE_ARB: no transparency, as WGLA_TRANSPARENT says (they were refused as unknown attributes) */
 case WGLA_ACCELERATION:return WGLA_FULL_ACCELERATION;
 case WGLA_SWAP_METHOD:return (d.dwFlags&PFD_DOUBLEBUFFER)?WGLA_SWAP_COPY:WGLA_SWAP_UNDEFINED;
 case WGLA_DOUBLE_BUFFER:return (d.dwFlags&PFD_DOUBLEBUFFER)?1:0;
 case WGLA_PIXEL_TYPE:return WGLA_TYPE_RGBA;
 case WGLA_COLOR_BITS:return d.cColorBits==32?24:d.cColorBits; /* X8R8G8B8: 24 bits of colour, no alpha */
 case WGLA_RED_BITS:return d.cRedBits;case WGLA_RED_SHIFT:return d.cRedShift;
 case WGLA_GREEN_BITS:return d.cGreenBits;case WGLA_GREEN_SHIFT:return d.cGreenShift;
 case WGLA_BLUE_BITS:return d.cBlueBits;case WGLA_BLUE_SHIFT:return d.cBlueShift;
 case WGLA_ACCUM_BITS:return d.cAccumBits;case WGLA_ACCUM_RED_BITS:return d.cAccumRedBits;case WGLA_ACCUM_GREEN_BITS:return d.cAccumGreenBits;
 case WGLA_ACCUM_BLUE_BITS:return d.cAccumBlueBits;case WGLA_ACCUM_ALPHA_BITS:return d.cAccumAlphaBits;
 case WGLA_DEPTH_BITS:return d.cDepthBits;case WGLA_STENCIL_BITS:return d.cStencilBits;
 case WGLA_MAX_PBUFFER_WIDTH:case WGLA_MAX_PBUFFER_HEIGHT:return VXGL_PBUFFER_MAX;
 case WGLA_MAX_PBUFFER_PIXELS:return VXGL_PBUFFER_MAX*VXGL_PBUFFER_MAX;
 case 0x2070:case 0x2071:case 0x20A9:case 0x20B0:return 0; /* .575: attributes of extensions this driver does not have (BIND_TO_TEXTURE_RGB / RGBA, FRAMEBUFFER_SRGB_CAPABLE,
  * FLOAT_COMPONENTS): known, and no format has them (a request for one matches nothing; a request for none is met) */
 }
 *ok=0;return 0;
}
static int pf_minimum(int a) {return (a>=WGLA_COLOR_BITS&&a<=WGLA_AUX_BUFFERS&&a!=WGLA_RED_SHIFT&&a!=WGLA_GREEN_SHIFT&&a!=WGLA_BLUE_SHIFT&&a!=WGLA_ALPHA_SHIFT)||a==WGLA_SAMPLES||a==WGLA_SAMPLE_BUFFERS;}
/* .837 (the advisor's MASTER_836D E12): the attributes WGL_ARB_pixel_format's chooser ignores: the count and pbuffer limits (as before), the four
 * *_SHIFT and the transparent values (a request naming them found nothing). WGL_TRANSPARENT_ARB itself is an exact match in the spec's
 * table and stays one */
static int pf_ignored(int a) {return a==WGLA_NUMBER_PIXEL_FORMATS||a==WGLA_MAX_PBUFFER_WIDTH||a==WGLA_MAX_PBUFFER_HEIGHT||a==WGLA_MAX_PBUFFER_PIXELS||
 a==WGLA_RED_SHIFT||a==WGLA_GREEN_SHIFT||a==WGLA_BLUE_SHIFT||a==WGLA_ALPHA_SHIFT||(a>=0x2037&&a<=0x203B);}
static int pf_matches(int pf,const int *ia,const FLOAT *fa) {
 int k,ok,v;
 for(k=0;ia&&ia[k];k+=2){v=pf_attrib(pf,ia[k],&ok);if(!ok)continue; /* unknown: no constraint */
  /* .832 (design check A4): a program asking for 32 colour bits (programs count the X byte: the old GL-H4) is given the X8R8G8B8 formats,
   * in the chooser alone; the format still reports 24 (the spec's count, alpha excluded) */
  if(ia[k]==WGLA_COLOR_BITS&&v==24&&ia[k+1]==32){PIXELFORMATDESCRIPTOR d;pf_describe(pf,&d);if(d.cColorBits==32)v=32;}
  if(pf_ignored(ia[k]))continue;
  if(pf_minimum(ia[k])?v<ia[k+1]:(v!=ia[k+1]&&!(ia[k+1]&&v&&(ia[k]==WGLA_DRAW_TO_WINDOW||ia[k]==WGLA_SUPPORT_OPENGL||ia[k]==WGLA_DRAW_TO_PBUFFER||ia[k]==WGLA_DOUBLE_BUFFER))))return 0;}
 for(k=0;fa&&fa[k]!=0.0F;k+=2){int a=(int)fa[k];v=pf_attrib(pf,a,&ok);if(!ok)continue; /* E781 (GL-15): the float list by the integer list's rules (what is not a constraint; any true value for the yes / no attributes) */
  if(pf_ignored(a))continue;
  if(a==WGLA_COLOR_BITS&&v==24&&fa[k+1]==32.0F){PIXELFORMATDESCRIPTOR d;pf_describe(pf,&d);if(d.cColorBits==32)v=32;} /* .832 (A4): as above */
  if(pf_minimum(a)?(FLOAT)v<fa[k+1]:((FLOAT)v!=fa[k+1]&&!(fa[k+1]!=0.0F&&v&&(a==WGLA_DRAW_TO_WINDOW||a==WGLA_SUPPORT_OPENGL||a==WGLA_DRAW_TO_PBUFFER||a==WGLA_DOUBLE_BUFFER))))return 0;}
 return 1;
}
static BOOL APIENTRY vx_wgl_choose_pf(HDC dc,const int *ia,const FLOAT *fa,UINT max,int *fmts,UINT *num) {
 int pf,n=pf_count();UINT got=0;(void)dc;
 if(!num){SetLastError(ERROR_INVALID_PARAMETER);return FALSE;}
 vxgl_screen_bpp();n=pf_count();
 /* .575 (peer review of .572, finding 13): an attribute that is not one is an error (WGL_ARB_pixel_format), not "no constraint": the
  * call answered TRUE with formats for a list it had not understood */
 {int k,ok;for(k=0;ia&&ia[k];k+=2){(void)pf_attrib(1,ia[k],&ok);if(!ok){SetLastError(ERROR_INVALID_DATA);return FALSE;}}
  for(k=0;fa&&fa[k]!=0.0F;k+=2){(void)pf_attrib(1,(int)fa[k],&ok);if(!ok){SetLastError(ERROR_INVALID_DATA);return FALSE;}}}
 for(pf=1;pf<=n;pf++)if(pf_matches(pf,ia,fa)){if(fmts&&got<max)fmts[got]=pf;got++;}
 *num=!max?got:got<max?got:max;return TRUE; /* .765 (audit GL-H4): with no room asked for (max 0) the count of matching formats; else at most max, the formats written */
}
static BOOL APIENTRY vx_wgl_get_pf_iv(HDC dc,int pf,int layer,UINT n,const int *a,int *v) {
 UINT k;int ok;(void)dc;vxgl_screen_bpp();
 if(!a||!v){SetLastError(ERROR_INVALID_PARAMETER);return FALSE;}
 for(k=0;k<n;k++){if(layer&&(a[k]<WGLA_NUMBER_PIXEL_FORMATS||a[k]>WGLA_NUMBER_UNDERLAYS)){SetLastError(ERROR_INVALID_PARAMETER);return FALSE;} /* .873 (CRITIQUE_R10_869_U2 R10-35): WGL_ARB_pixel_format ignores the layer for 2000-2009 (the count, draw to window / bitmap, acceleration, the palettes, swap layer buffers, swap method, overlays, underlays); the rest refused for a layer (there are none) */ /* .846 (3j): per attribute: the count ignores the layer (WGL_ARB_pixel_format) */
  if(a[k]!=WGLA_NUMBER_PIXEL_FORMATS&&(pf<1||pf>pf_count())){SetLastError(ERROR_INVALID_PIXEL_FORMAT);return FALSE;}
  v[k]=pf_attrib(a[k]==WGLA_NUMBER_PIXEL_FORMATS?1:pf,a[k],&ok);if(!ok){SetLastError(ERROR_INVALID_PARAMETER);return FALSE;}}
 return TRUE;
}
static BOOL APIENTRY vx_wgl_get_pf_fv(HDC dc,int pf,int layer,UINT n,const int *a,FLOAT *v) {
 UINT k,m;int t[64];
 if(!a||!v){SetLastError(ERROR_INVALID_PARAMETER);return FALSE;}
 for(k=0;k<n;k+=m){m=n-k>64?64:n-k; /* .765: any number of attributes, 64 at a time (more than 64 was refused) */
  if(!vx_wgl_get_pf_iv(dc,pf,layer,m,a+k,t))return FALSE;
  {UINT q;for(q=0;q<m;q++)v[k+q]=(FLOAT)t[q];}}
 return TRUE;
}

/* v10.357: WGL_ARB_pbuffer. A pbuffer is a hidden window of its size with the pixel format set through GDI (so opengl32 knows the format of
 * its DC, as it checks at wglMakeCurrent): the ICD gives it the same video-memory back buffer, depth and stencil as any window, and drawing
 * into it never reaches the screen (the window is never shown; its swap blits through a clipper with nothing visible). Its DC is the class's
 * own (CS_OWNDC) and stays valid until the pbuffer goes. The window may be larger than the screen (WM_GETMINMAXINFO). */
typedef struct {DWORD magic;HWND w;HDC dc;int pf,width,height;unsigned long mode0;} vx_pbuffer; /* .817 (first audit H6): mode0, the display-mode count at its creation */
#define VX_PB_MAGIC 0x50425856UL
static LRESULT CALLBACK pb_proc(HWND w,UINT m,WPARAM wp,LPARAM lp) {
 if(m==WM_GETMINMAXINFO){MINMAXINFO *mm=(MINMAXINFO*)lp;mm->ptMaxSize.x=mm->ptMaxTrackSize.x=VXGL_PBUFFER_MAX+64;mm->ptMaxSize.y=mm->ptMaxTrackSize.y=VXGL_PBUFFER_MAX+64;return 0;}
 if(m==WM_ERASEBKGND)return 1;
 return DefWindowProcA(w,m,wp,lp);
}
/* .832 (design check A3): pbuffers by a handle table (an index and a generation), not by the record's address checked with IsBadReadPtr
 * and a magic number (a freed record could be read, or reused memory could carry the number). A handle is 0x50000000 | gen << 8 | index. */
#define PB_N 64
static vx_pbuffer *pb_tab[PB_N];static uint32_t pb_gen[PB_N];
/* .900L (R18_900K Q03 B2, B14): pb_hold, a slot taken by a destroy that has not finished (no new pbuffer gets it, so a failed post puts the
 * record back: it was freed and the window lost when the slot had been reused); pb_closing, another thread's pbuffer windows sent
 * WM_CLOSE, still checked at unload (their window procedure is in this DLL) */
static uint8_t pb_hold[PB_N];static HWND pb_closing[PB_N];
/* .869 (CRITIQUE_R8_866_U2 17): a copy of the record taken under the list lock (the pointer was read after the lock while another thread's
 * destroy freed it): 1 found */
static int pb_of(HANDLE h,vx_pbuffer *out) {const uint32_t v=(uint32_t)(uintptr_t)h,i=v&0xFFU;int ok=0;
 list_lock();if((v&0xFF000000UL)==0x50000000UL&&i<PB_N&&pb_tab[i]&&((v>>8)&0xFFFFU)==(pb_gen[i]&0xFFFFU)&&pb_tab[i]->magic==VX_PB_MAGIC){*out=*pb_tab[i];ok=1;}list_unlock();
 if(!ok)SetLastError(ERROR_INVALID_HANDLE);return ok;}
static HANDLE pb_put(vx_pbuffer *p) {uint32_t i;HANDLE h=0;list_lock();for(i=0;i<PB_N;i++)if(!pb_tab[i]&&!pb_hold[i]){pb_tab[i]=p;pb_gen[i]++;h=(HANDLE)(uintptr_t)(0x50000000UL|((pb_gen[i]&0xFFFFU)<<8)|i);break;}list_unlock();return h;}
/* .843 (REVIEW_841K 8e): the pbuffer taken out of the table under the list lock at the start of its destroy: a second destroy of the
 * handle (another thread) then finds nothing, instead of both freeing it; pb_back puts it back when the destroy cannot go on */
static vx_pbuffer *pb_take(HANDLE h) {const uint32_t v=(uint32_t)(uintptr_t)h,i=v&0xFFU;vx_pbuffer *p=0;
 list_lock();if((v&0xFF000000UL)==0x50000000UL&&i<PB_N&&pb_tab[i]&&((v>>8)&0xFFFFU)==(pb_gen[i]&0xFFFFU)&&pb_tab[i]->magic==VX_PB_MAGIC){p=pb_tab[i];pb_tab[i]=0;pb_hold[i]=1;}list_unlock();if(!p)SetLastError(ERROR_INVALID_HANDLE);return p;} /* .900L: held until pb_back or pb_done */ /* .869 (U2-17): the error set */
static int pb_back(HANDLE h,vx_pbuffer *p) {const uint32_t v=(uint32_t)(uintptr_t)h,i=v&0xFFU;int ok=0;list_lock();if(i<PB_N&&!pb_tab[i]&&((v>>8)&0xFFFFU)==(pb_gen[i]&0xFFFFU)){pb_tab[i]=p;ok=1;}if(i<PB_N)pb_hold[i]=0;list_unlock();return ok;}
/* .900L: the destroy finished: the slot free again; w (another thread's window sent WM_CLOSE) kept for the unload's check */
static void pb_done(HANDLE h,HWND w) {const uint32_t i=(uint32_t)(uintptr_t)h&0xFFU;uint32_t k;list_lock();if(i<PB_N)pb_hold[i]=0;
 if(w){for(k=0;k<PB_N;k++)if(!pb_closing[k]||!IsWindow(pb_closing[k])){pb_closing[k]=w;break;}}list_unlock();} /* .894 (CRITIQUE_R16C_890 R10-367c): whether it was put back */
static HANDLE APIENTRY vx_wgl_create_pbuffer(HDC dc,int pf,int w,int h,const int *attr) {
 vx_pbuffer *p;PIXELFORMATDESCRIPTOR d;int k,largest=0;(void)dc;
 vxgl_screen_bpp();
 if(pf<1||pf>pf_count()){SetLastError(ERROR_INVALID_PIXEL_FORMAT);return 0;}
 for(k=0;attr&&attr[k];k+=2){if(attr[k]==WGLA_PBUFFER_LARGEST)largest=attr[k+1]!=0;else{SetLastError(ERROR_INVALID_DATA);return 0;}}
 if(w<=0||h<=0){SetLastError(ERROR_INVALID_DATA);return 0;}
 if(w>VXGL_PBUFFER_MAX||h>VXGL_PBUFFER_MAX){if(!largest){SetLastError(ERROR_NO_SYSTEM_RESOURCES);return 0;}if(w>VXGL_PBUFFER_MAX)w=VXGL_PBUFFER_MAX;if(h>VXGL_PBUFFER_MAX)h=VXGL_PBUFFER_MAX;}
 /* .846 (outside VXGL review 3l): WGL_PBUFFER_LARGEST_ARB: the largest that fits the free video memory now (the surfaces are made at
  * make-current; a size that did not fit then had no smaller retry): the longer side halved until its colour (twice when double
  * buffered) and depth fit */
 if(largest){PIXELFORMATDESCRIPTOR pd;DDSCAPS2 cp;DWORD tot=0,fr=0;
  pf_describe(pf,&pd);memset(&cp,0,sizeof(cp));cp.dwCaps=DDSCAPS_VIDEOMEMORY|DDSCAPS_LOCALVIDMEM;
  if(dd_init()&&vxgl_dd&&IDirectDraw7_GetAvailableVidMem(vxgl_dd,&cp,&tot,&fr)==DD_OK)
   for(;;){const DWORD cb=(pd.cColorBits>16?4UL:2UL)*((pd.dwFlags&PFD_DOUBLEBUFFER)?2UL:1UL)+(pd.cDepthBits>16?4UL:pd.cDepthBits?2UL:0UL);
    if((DWORD)w*(DWORD)h*cb+65536UL<=fr||(w<=16&&h<=16))break;if(w>=h)w=(w+1)/2;else h=(h+1)/2;}}
 if(largest&&!vxgl_dd)dd_init(); /* .900L (R18_900K Q03 B4): DirectDraw for the surfaces made below (outside our locks) */
 list_lock(); /* .729 (review of .723, #10): the class registered once, whichever thread comes first */
 if(!pb_class){WNDCLASSA wc;memset(&wc,0,sizeof(wc));wc.style=CS_OWNDC;wc.lpfnWndProc=pb_proc;wc.hInstance=vxgl_inst;wc.lpszClassName="VXGLPbuffer";
  pb_class=RegisterClassA(&wc);}
 list_unlock();
 if(!pb_class){SetLastError(ERROR_NO_SYSTEM_RESOURCES);return 0;}
 p=(vx_pbuffer*)_mesa_calloc(sizeof(*p));if(!p){SetLastError(ERROR_NOT_ENOUGH_MEMORY);return 0;}
 p->w=CreateWindowExA(WS_EX_TOOLWINDOW,"VXGLPbuffer","",WS_POPUP|WS_DISABLED,-32000,-32000,w,h,NULL,NULL,vxgl_inst,NULL);
 if(!p->w){_mesa_free(p);SetLastError(ERROR_NO_SYSTEM_RESOURCES);return 0;}
 SetWindowPos(p->w,NULL,-32000,-32000,w,h,SWP_NOZORDER|SWP_NOACTIVATE|SWP_NOREDRAW); /* past any clamp at creation */
 {RECT r;if(GetClientRect(p->w,&r)){int gw=r.right-r.left,gh=r.bottom-r.top;
   if(!largest&&(gw!=w||gh!=h)){DestroyWindow(p->w);_mesa_free(p);SetLastError(ERROR_NO_SYSTEM_RESOURCES);return 0;} /* .830 (advisor, seventh review): without WGL_PBUFFER_LARGEST_ARB the size asked for or nothing */
   w=gw;h=gh;}}
 if(largest)SetWindowLongA(p->w,GWL_USERDATA,VX_PB_LARGEST); /* .873 (R10-34): its surfaces fitted again when they are made */
 p->dc=GetDC(p->w);pf_describe(pf,&d);
 if(!p->dc||!SetPixelFormat(p->dc,pf,&d)){if(p->dc)ReleaseDC(p->w,p->dc);DestroyWindow(p->w);_mesa_free(p);SetLastError(ERROR_INVALID_PIXEL_FORMAT);return 0;}
 vxgl_engine_lock();primary_ok();p->mode0=vxgl_mode_gen;vxgl_engine_unlock(); /* .832 (design check A6): under the engine lock (after a mode change it releases the shared primary, which another thread may be blitting through); .900L (R18_900K Q03 B6): the mode count read under it too, with the primary it was checked against */
 /* .900L (R18_900K Q03 B4): a largest pbuffer's surfaces made now, at the size it then reports (the first make-current made them before,
  * and a size that no longer fitted there was halved after the program had read this one) */
 if(largest&&vxgl_dd){vxgl_fb *f;big_lock();f=fb_find(p->w);
  if(f&&f->pf==pf){GLuint fw=(GLuint)w,fh=(GLuint)h;if(pb_fit_make(f,&fw,&fh,fb_make_surfaces(f,fw,fh))){w=(int)fw;h=(int)fh;}}big_unlock();}
 p->pf=pf;p->width=w;p->height=h;p->magic=VX_PB_MAGIC;
 vxgl_log("pbuffer %dx%d format %d: window %p\n",w,h,pf,(void*)p->w);
 {HANDLE hp=pb_put(p);if(!hp){p->magic=0;ReleaseDC(p->w,p->dc);DestroyWindow(p->w);_mesa_free(p);SetLastError(ERROR_NO_SYSTEM_RESOURCES);return 0;}return hp;} /* .832 (A3): a handle from the table */
}
static HDC APIENTRY vx_wgl_get_pbuffer_dc(HANDLE h) {vx_pbuffer c;return pb_of(h,&c)?c.dc:0;}
static int APIENTRY vx_wgl_release_pbuffer_dc(HANDLE h,HDC dc) {vx_pbuffer c,*p=&c;if(!pb_of(h,&c))return 0;if(dc!=p->dc){SetLastError(ERROR_DC_NOT_FOUND);return 0;}return 1;}
static BOOL APIENTRY vx_wgl_destroy_pbuffer(HANDLE h) {
 vx_pbuffer *p=pb_take(h);if(!p)return FALSE;
 p->magic=0;ReleaseDC(p->w,p->dc);
 if(GetWindowThreadProcessId(p->w,NULL)==GetCurrentThreadId()){DestroyWindow(p->w);pb_done(h,0);} /* the window's buffers go with it (fb_forget_dead, at the next context or format call) */
 else{int k,bound=0;vxgl_fb *f;
  if(!PostMessageA(p->w,WM_CLOSE,0,0)){p->magic=VX_PB_MAGIC;p->dc=GetDC(p->w);if(!pb_back(h,p)){p->magic=0;if(p->dc)ReleaseDC(p->w,p->dc);_mesa_free(p);}return FALSE;} /* .894 (R10-367c): its slot reused: not leaked */ /* (.843: its DC taken again: it was released above) */ /* .830 (advisor, seventh review): not posted: the pbuffer stays whole (its own DC, CS_OWNDC) and the call fails */
  /* .832 (design check A3): another thread's window: its video memory freed now under the engine lock (a thread that never pumps messages
   * kept it until its WM_CLOSE ran), unless a context has it current: then with the window, as before. .837 (the advisor's MASTER_836D
   * C-13): after the post succeeded (freed before it, a failed post returned FALSE with the contents gone) */
  pb_done(h,p->w); /* .900L (Q03 B2, B14): posted: the slot free, the window remembered until it is gone */
  big_lock();f=fb_find(p->w);
  for(k=0;f&&k<MAX_CTX;k++)if(ctx_tab[k]&&ctx_tab[k]->fb==f&&ctx_tab[k]->owner)bound=1;
  if(f&&!bound){fb_wait(f);fb_free_surfaces(f);}big_unlock();} /* .846 (outside VXGL review 3d): the engine's work on it finished first, as vxgl_fb_destroy does */
 big_lock();fb_forget_dead();big_unlock();
 _mesa_free(p);return TRUE; /* (.843: already out of the table, pb_take) */
}
static BOOL APIENTRY vx_wgl_query_pbuffer(HANDLE h,int a,int *v) {
 vx_pbuffer c,*p=&c;if(!pb_of(h,&c))return FALSE;if(!v){SetLastError(ERROR_INVALID_DATA);return FALSE;}
 if(a==WGLA_PBUFFER_WIDTH||a==WGLA_PBUFFER_HEIGHT){vxgl_fb *f;*v=a==WGLA_PBUFFER_WIDTH?p->width:p->height;
  big_lock();f=fb_find(p->w);if(f&&f->pb_fit_w)*v=a==WGLA_PBUFFER_WIDTH?(int)f->pb_fit_w:(int)f->pb_fit_h;big_unlock();} /* .873 (R10-34): the size made */else if(a==WGLA_PBUFFER_LOST){vxgl_fb *f;vxgl_engine_lock();primary_ok();*v=vxgl_mode_gen!=p->mode0;vxgl_engine_unlock(); /* .900L (Q03 B6): under the lock */
  big_lock();f=fb_find(p->w);if(f&&(f->sf_lost||(f->back&&IDirectDrawSurface7_IsLost(f->back)!=DD_OK)||(f->depth&&IDirectDrawSurface7_IsLost(f->depth)!=DD_OK)||(f->front&&IDirectDrawSurface7_IsLost(f->front)!=DD_OK))){f->sf_lost=1;*v=1;}big_unlock();} /* .900L (R18_900K Q03 B7): its front surface too (made apart) */ /* .873 (R10-33): its own back or depth lost too (sticky) */ /* .832 (A6): under the engine lock */ /* .817 (H6): lost after a display mode change (the window's surfaces are made again) */
 else{SetLastError(ERROR_INVALID_DATA);return FALSE;}
 return TRUE;
}
PROC APIENTRY DrvGetProcAddress(LPCSTR name) {
 if(vxgl_gone||!name)return 0;
 if(!strcmp(name,"wglChoosePixelFormatARB"))return (PROC)vx_wgl_choose_pf; /* v10.357 */
 if(!strcmp(name,"wglGetPixelFormatAttribivARB"))return (PROC)vx_wgl_get_pf_iv;
 if(!strcmp(name,"wglGetPixelFormatAttribfvARB"))return (PROC)vx_wgl_get_pf_fv;
 if(!strcmp(name,"wglCreatePbufferARB"))return (PROC)vx_wgl_create_pbuffer;
 if(!strcmp(name,"wglGetPbufferDCARB"))return (PROC)vx_wgl_get_pbuffer_dc;
 if(!strcmp(name,"wglReleasePbufferDCARB"))return (PROC)vx_wgl_release_pbuffer_dc;
 if(!strcmp(name,"wglDestroyPbufferARB"))return (PROC)vx_wgl_destroy_pbuffer;
 if(!strcmp(name,"wglQueryPbufferARB"))return (PROC)vx_wgl_query_pbuffer;
 if(!strcmp(name,"wglSwapIntervalEXT"))return (PROC)vx_wgl_swap_interval;
 if(!strcmp(name,"wglGetSwapIntervalEXT"))return (PROC)vx_wgl_get_swap_interval;
 if(!strcmp(name,"wglGetExtensionsStringEXT"))return (PROC)vx_wgl_extensions;
 if(!strcmp(name,"wglGetExtensionsStringARB"))return (PROC)vx_wgl_extensions_arb;
 return (PROC)_glapi_get_proc_address(name);
}
BOOL APIENTRY DrvDescribeLayerPlane(HDC hdc,int pf,int layer,UINT n,LPLAYERPLANEDESCRIPTOR d) {(void)hdc;(void)pf;(void)layer;(void)n;(void)d;return FALSE;}
int APIENTRY DrvSetLayerPaletteEntries(HDC hdc,int layer,int start,int n,CONST COLORREF *p) {(void)hdc;(void)layer;(void)start;(void)n;(void)p;return 0;}
int APIENTRY DrvGetLayerPaletteEntries(HDC hdc,int layer,int start,int n,COLORREF *p) {(void)hdc;(void)layer;(void)start;(void)n;(void)p;return 0;}
BOOL APIENTRY DrvRealizeLayerPalette(HDC hdc,int layer,BOOL r) {(void)hdc;(void)layer;(void)r;return FALSE;}

/* ---------------------------------------------------------------- the swap: back buffer -> the window, through DirectDraw's blit */
/* the window's client rectangle on the screen and the part of a w x h buffer that fits it. v10.321: *screen = 0 when ClientToScreen fails:
 * dst is then the client rectangle only and must not be used on the primary (it would be the desktop's top left) */
static int window_rects(vxgl_fb *fb,RECT *dst,RECT *src,int *screen) {
 POINT o;
 *screen=0;
 if(!fb_alive(fb))return 0; /* .855 (49a) */
 if(!GetClientRect(fb->hwnd,dst))return 0;
 o.x=0;o.y=0;
 if(ClientToScreen(fb->hwnd,&o)){OffsetRect(dst,o.x,o.y);*screen=1;}
 else{static int logged;if(logged++<4)vxgl_log("window %p: ClientToScreen failed: not on the primary\n",(void*)fb->hwnd);}
 src->left=0;src->top=0;src->right=fb->w<(GLuint)(dst->right-dst->left)?fb->w:dst->right-dst->left;src->bottom=fb->h<(GLuint)(dst->bottom-dst->top)?fb->h:dst->bottom-dst->top;
 dst->right=dst->left+src->right;dst->bottom=dst->top+src->bottom;
 return src->right>0&&src->bottom>0;
}
/* v10.249: the front buffer of a double-buffered window: a surface like the back buffer, made the first time it is drawn or read, and
 * filled from the window (what the screen shows there) the first time after each swap */
/* .590 (VX800 board, VXGL v5.0 / v5.1: a front buffer cleared right after a swap read back as the swapped picture, one to seven tries in
 * 30, only while the swap's copy runs asynchronously): whatever draws into the front marks it loaded as well as drawn (fstate |= 3 in
 * vxgl_mesa.c and vxgl_tris.c). A load that did not happen before the draw (it failed, or was not tried because the surfaces were
 * locked) was otherwise done at the next use, over what had been drawn. The failures are logged (VXGL_LOG). */
int vxgl_front_load(vxgl_fb *fb) {
 DDSURFACEDESC2 sd;RECT dst,src;HRESULT r;int scr,cut;
 if(vxgl_ftrace)vxgl_log("ftrace: load: fstate %d, front %p, soft %d, locked %d, hold %d, held %d\n",fb->fstate,(void*)fb->front,fb->fsoft,fb->locked,fb->hold,fb->held);
 if(fb->fstate&1)return fb->front||fb->fbits; /* .847 (outside VXGL review 2g): before the settle (it dropped the kept access, and the next lock waited for the engine again) */
 vxgl_fb_settle(fb);
 if(!fb->front&&!fb->fsoft&&fb->back){
  memset(&sd,0,sizeof(sd));sd.dwSize=sizeof(sd);
  if(IDirectDrawSurface7_GetSurfaceDesc(fb->back,&sd)!=DD_OK)return 0;
  sd.dwFlags=DDSD_CAPS|DDSD_WIDTH|DDSD_HEIGHT|DDSD_PIXELFORMAT;sd.ddsCaps.dwCaps=DDSCAPS_OFFSCREENPLAIN|DDSCAPS_VIDEOMEMORY|DDSCAPS_3DDEVICE; /* as the back buffer: the same pitch */
  if(IDirectDraw7_CreateSurface(vxgl_dd,&sd,&fb->front,0)!=DD_OK){static int logged;if(logged++<4)vxgl_log("front buffer surface %ux%u failed: system memory instead\n",fb->w,fb->h);fb->front=0;}
  else {GLubyte *cpu=0;vxgl_log("front buffer %ux%u made\n",fb->w,fb->h);
   /* v10.317: where the engine can draw into it (ACCEL_OPENGL_FRONT): its video memory offset, the back buffer's pitch and format */
   memset(&fb->sfront,0,sizeof(fb->sfront));
   {const int where=surface_where(fb->front,&fb->sfront,&cpu);fb->cfront=cpu;fb->cfront_pitch=fb->sfront.pitch; /* .825: swrast's address of it, and its pitch */
   if(where&&fb->sfront.pitch==fb->sback.pitch&&fb->sfront.width==fb->w&&fb->sfront.height==fb->h)fb->sfront.format=fb->sback.format;
   else memset(&fb->sfront,0,sizeof(fb->sfront));}}
 }
 if(!fb->front) { /* v10.261: no surface (or no back surface to model it on): the system-memory front, filled from the window */
  fb->fsoft=1;
  if(!soft_front(fb))return 0; /* .705 (a review of .703): marked loaded only once its memory is there (it was marked first: after a failed
   * allocation every later call returned 0 at once, never trying again) */
  fb->fstate=(fb->fstate|1)&~2;
  soft_front_fill(fb);return 1;
 }
 if(fb->cb==desktop_bpp&&primary_ok()&&window_rects(fb,&dst,&src,&scr)&&scr&&screen_part(&dst,&src,&cut)&&(!cut||fb_black(fb,fb->front))){ /* .817 (E-L2) */
  r=IDirectDrawSurface7_Blt(fb->front,&src,primary,&dst,DDBLT_WAIT,NULL);
  if(vxgl_ftrace)vxgl_log("ftrace: load: copied from the window %ld,%ld-%ld,%ld: %08lX\n",(long)dst.left,(long)dst.top,(long)dst.right,(long)dst.bottom,(unsigned long)r);
  if(r!=DD_OK){static int logged;if(logged++<24)vxgl_log("front buffer: the window's pixels not copied %08lX\n",(unsigned long)r);if(!fb_seed(fb,fb->front,0)){static int l2;if(l2++<24)vxgl_log("front buffer: not loaded (the copy %08lX and the fill failed)\n",(unsigned long)r);return 0;}} /* v10.366: black, not old video memory; .532 (B6): a front that could not be seeded is not marked loaded */
 }
 else if(!fb_seed(fb,fb->front,0)){static int l3;if(l3++<24)vxgl_log("front buffer: not loaded (no copy possible and the fill failed)\n");return 0;} /* v10.366: no copy possible (another desktop depth, off the primary): black; .532 (B6): not marked loaded otherwise */
 fb->dmg_on[1]=0; /* v10.366: what the window shows (or black: then shown where drawn) */
 fb->fstate=(fb->fstate|1)&~2;
 return 1;
}
static int blit_to_window(vxgl_fb *fb,LPDIRECTDRAWSURFACE7 from,int *shown);
/* v10.287: a front buffer not shown (neither DirectDraw nor GDI took it) stays to be shown at the next glFlush / glFinish */
void vxgl_front_present(vxgl_fb *fb) {int shown=0;vxgl_fb_settle(fb);if(fb->fsoft){if(soft_front_show(fb))fb->fstate&=~2;}else if(fb->front&&blit_to_window(fb,fb->front,&shown)&&shown)fb->fstate&=~2;
 if(vxgl_ftrace)vxgl_log("ftrace: present: shown %d, fstate now %d\n",shown,fb->fstate);}
/* .873 (R10-32): a pbuffer's back into its front by the CPU: the front surface when there is one, else the system-memory front (fsoft) */
static int pb_copy_front(vxgl_fb *fb) {DDSURFACEDESC2 sb,sf;const DWORD bytes=fb->cb==16?2:4,row=fb->w*bytes;GLubyte *dst;DWORD dp,y;int ok=0;
 if(!fb->back||!fb->w||!fb->h)return 0;
 memset(&sb,0,sizeof(sb));sb.dwSize=sizeof(sb);
 if(IDirectDrawSurface7_Lock(fb->back,NULL,&sb,DDLOCK_WAIT|DDLOCK_NOSYSLOCK|DDLOCK_READONLY,NULL)!=DD_OK)return 0;
 if(!sb.lpSurface||sb.lPitch<=0||(DWORD)sb.lPitch<row||sb.dwHeight<fb->h){IDirectDrawSurface7_Unlock(fb->back,NULL);return 0;} /* .894 (CRITIQUE_R16C_890 R10-367d): the pointer and the pitch's sign tested before the cast, as surface_where does */
 if(fb->front){memset(&sf,0,sizeof(sf));sf.dwSize=sizeof(sf);
  if(IDirectDrawSurface7_Lock(fb->front,NULL,&sf,DDLOCK_WAIT|DDLOCK_NOSYSLOCK|DDLOCK_WRITEONLY,NULL)==DD_OK){
   if(sf.lpSurface&&sf.lPitch>0&&(DWORD)sf.lPitch>=row&&sf.dwHeight>=fb->h){ /* .894 (R10-367d) */for(y=0;y<fb->h;y++)memcpy((GLubyte*)sf.lpSurface+y*sf.lPitch,(const GLubyte*)sb.lpSurface+y*sb.lPitch,row);ok=1;}
   IDirectDrawSurface7_Unlock(fb->front,NULL);}
  if(!ok)fb_front_gone(fb);} /* .881 (R10-149); .874 (review B of .873): a video front that cannot take the copy is given up for the system-memory front below */
 if(!ok&&!fb->front&&(dst=soft_front(fb))!=0&&(dp=fb->sback.pitch)>=row){for(y=0;y<fb->h;y++)memcpy(dst+y*dp,(const GLubyte*)sb.lpSurface+y*sb.lPitch,row);fb->fsoft=1;ok=1;}
 IDirectDrawSurface7_Unlock(fb->back,NULL);return ok;}
/* .883 (CRITIQUE_882_RESULTS A1, A4; the review of .883 G1-G6): adaptive vsync. vs_now: QueryPerformanceCounter; vs_period: the refresh
 * period in its ticks, measured over four periods (five blank waits), again when the screen's size, depth or refresh changes (DirectDraw's monitor
 * frequency); a measurement that failed is tried again a second later, not at every swap. fb->vs_tb: the window's blank grid, the time of
 * the last blank waited for (a late blit moves it on by whole periods: it stays on the blanks). vs_margin: what a window blit takes (a
 * frame later than the blank less this is shown at once). vs_sleep_to: Sleep until about a millisecond before the blank
 * (timeBeginPeriod(1) through WINMM.DLL when it is there), less the recent wake-up lateness (vs_late: the worst of the last ones, decaying
 * by an eighth a sleep, at most 3 ms), so the polling wait that follows is short. All under the engine lock (the callers hold it).
 * vs_stat: [0] swaps that waited, [1] shown at once (late), [2] sleeps, [3] the worst wake-up lateness (ticks) */
unsigned long vs_stat[4];static __int64 vs_freq,vs_per,vs_margin,vs_late;static int vs_w,vs_h,vs_bpp;static DWORD vs_hz,vs_fail_t;static int vs_failed;
/* .900L (R18_900K Q03 B10): no performance counter (its frequency or a read refused): vs_noclk, and no period is measured (vs_period answers
 * 0: the plain wait for the blank); a failed read answers 0, never an uninitialised value */
static int vs_noclk;static unsigned long vs_epoch; /* .900L (Q03 B11): the period measured again (a mode change) */
static __int64 vs_now(void) {LARGE_INTEGER c;if(!vs_freq){LARGE_INTEGER f;if(QueryPerformanceFrequency(&f)&&f.QuadPart>0)vs_freq=f.QuadPart;else{vs_freq=1;vs_noclk=1;}}
 if(vs_noclk||!QueryPerformanceCounter(&c)){vs_noclk=1;return 0;}return c.QuadPart;}
static unsigned long vs_gen;static int vs_gen_ok; /* .888 (CRITIQUE_R14D_886 S123, live A/B S123): the period kept with vxgl_mode_gen (every primary loss, so every mode change) */
/* (S123) a / per with the quotients 0 and 1 first (the swap's are nearly always 0 or 1: the 64-bit divide is a helper call) */
static __int64 vs_q(__int64 a,__int64 per) {if(a>=0){if(a<per)return 0;if(a<per+per)return 1;}return a/per;}
static __int64 vs_period(void) {
 if(vs_noclk){vs_per=0;return 0;} /* .900L (Q03 B10) */
 if(vs_per&&vs_gen_ok&&vs_gen==vxgl_mode_gen)return vs_per; /* .888 (S123; .896 fixed on, T893 noise): no mode change since the period was measured: none of the six queries below */
 {const int w=GetSystemMetrics(SM_CXSCREEN),h=GetSystemMetrics(SM_CYSCREEN);HDC d=GetDC(0);const int b=d?GetDeviceCaps(d,BITSPIXEL):0;DWORD hz=0;
 if(d)ReleaseDC(0,d);
 if(vxgl_dd&&IDirectDraw7_GetMonitorFrequency(vxgl_dd,&hz)!=DD_OK)hz=0;
 if(w==vs_w&&h==vs_h&&b==vs_bpp&&hz==vs_hz){if(vs_per){vs_gen=vxgl_mode_gen;vs_gen_ok=1;return vs_per;} /* .888 (S123) */if(vs_failed&&GetTickCount()-vs_fail_t<1000UL)return 0;} /* G4, G5 */
 vs_per=0;vs_w=w;vs_h=h;vs_bpp=b;vs_hz=hz;vs_epoch++;(void)vs_now(); /* .900L (Q03 B11): every window's grid starts again */
 if(!vs_noclk&&vxgl_dd&&IDirectDraw7_WaitForVerticalBlank(vxgl_dd,DDWAITVB_BLOCKBEGIN,NULL)==DD_OK){const __int64 t0=vs_now();
  int q;for(q=0;q<4&&IDirectDraw7_WaitForVerticalBlank(vxgl_dd,DDWAITVB_BLOCKBEGIN,NULL)==DD_OK;q++);
  if(q==4){const __int64 d1=(vs_now()-t0)/4;if(!vs_noclk&&d1>vs_freq/240&&d1<vs_freq/20)vs_per=d1;}} /* four periods (the wake-up's jitter a quarter); 20-240 Hz, else none (the plain wait) */
 vs_failed=!vs_per;vs_fail_t=GetTickCount();
 if(!vs_margin)vs_margin=vs_freq/1000; /* about 1 ms: the window blit (A1) */
 vs_gen=vxgl_mode_gen;vs_gen_ok=vs_per!=0; /* .888 (S123) */
 return vs_per;}}
static void vs_sleep_to(__int64 at) {
 static int tp;__int64 now=vs_now(),lead=vs_freq/1000+vs_late; /* wake a millisecond, plus the recent lateness, before the blank */
 if(!tp){tp=1;if(vs_tbp&&vs_tbp(1)==0)vs_tbp_on=1;} /* .900L: TIMERR_NOERROR noted */ /* (kept for the process: the 1 ms timer); .888 (R10-244): through the pointer dd_modules_once resolved, no loader call here */
 if(at-now>2*(vs_freq/1000)+vs_late){const DWORD ms=(DWORD)((at-lead-now)*1000/vs_freq);__int64 got;Sleep(ms);vs_stat[2]++;
  got=vs_now()-(now+(__int64)ms*vs_freq/1000);if(got<0)got=0;
  vs_late-=vs_late>>3;if(got>vs_late)vs_late=got;if(vs_late>3*(vs_freq/1000))vs_late=3*(vs_freq/1000); /* G6: decays, capped at 3 ms */
  if((unsigned long)vs_late>vs_stat[3])vs_stat[3]=(unsigned long)vs_late;}}
unsigned vxgl_vsyncoff; /* .888 (R10-295): VSYNCOFF (the user's setting, asked of the VxD at each context made): the swap never waits for the blank */
int vxgl_swap_blit(vxgl_fb *fb) {int shown,k,n=vxgl_vsyncoff?0:fb->swap_interval_set?fb->swap_interval:vxgl_swap_default; /* .888 (R10-295): VSYNCOFF, whatever interval the program set */
 vxgl_fb_settle(fb);
 if(!fb_alive(fb))return 0; /* .862 (REVIEW_860F 67j): a dead window's handle not used (GetClassWord, IsIconic, GetDC) */
 /* .846 (outside VXGL review 3m): a double-buffered pbuffer's swap copies its back buffer into its own front (it was blitted to its
  * off-screen window, and the front, filled from that window when next read, came out black); the front then stays loaded (pb_keep) */
 if(pb_class&&fb->back&&fb->pf>=1&&fb->pf<=PF_COUNT&&pf_tab[fb->pf-1].db&&GetClassWord(fb->hwnd,GCW_ATOM)==(WORD)pb_class){
  fb->fstate|=1; /* (no load from the window: the copy below fills it) */
  if(!fb->front){fb->fstate&=~1;(void)vxgl_front_load(fb);}
  if(fb->front&&IDirectDrawSurface7_Blt(fb->front,NULL,fb->back,NULL,DDBLT_WAIT,NULL)==DD_OK){fb->pb_keep=1;fb->fstate=(fb->fstate|1)&~2;return 1;}
  /* .873 (CRITIQUE_R10_869_U2 R10-32): no video front, or its blit failed: the back copied by the CPU into the front (the video one, or the
   * system-memory front when there is none); FALSE only when neither copy can be made (it went on to the hidden window, whose black
   * pixels were later read as the front) */
  if(pb_copy_front(fb)){fb->pb_keep=1;fb->fstate=(fb->fstate|1)&~2;return 1;}
  fb->fstate&=~1; /* .900L (R18_900K Q03 B8): neither copy made: the front is not loaded (set above only to keep the load from the window) */
  return 0;} /* .817 (first audit H5): the queue sent before the waits (the swap without a current context reached them with it unsent) */
 /* Interval zero keeps the unthrottled path. Single-buffer/front presentations do not wait. */
 if(n&&fb->pf>=1&&fb->pf<=PF_COUNT&&pf_tab[fb->pf-1].db&&!IsIconic(fb->hwnd)&&vxgl_dd){
  /* v10.360 (VXGAME: 29 fps at 60 Hz in every scene; Quake 2's timedemo 15): one wait for the start of a blank an interval. The end of
   * the next blank and then the start of the one after made every swap wait for the second blank after the frame (half the refresh, a
   * quarter when the frame took longer than one). The VxD's start-of-blank wait leaves a blank already running first. */
  const int m=n<0?-n:n;
  if(vxgl_engine_wait()){ /* G2: the frame finished first, then judged late or early */
   const __int64 per=vs_period();int waits=m;
   if(fb->vs_ep!=vs_epoch){fb->vs_ep=vs_epoch;fb->vs_tb=0;} /* .900L (R18_900K Q03 B11): a grid from before the period was measured again is not this mode's */
   if(per&&fb->vs_tb){const __int64 now=vs_now(),d=now-fb->vs_tb;
    if(d<0||d>per*64){fb->vs_tb=0;} /* the grid is stale (a long pause): the next wait sets it again */
    else if(n<0&&now>=fb->vs_tb+(__int64)m*per-vs_margin&&fb->vs_late_n<120){vs_stat[1]++;fb->vs_late_n++; /* A1: late: shown at once (this frame may tear); G1: the grid moved on by whole periods */
     fb->vs_tb+=vs_q(d+vs_margin,per)*per;return blit_to_window(fb,fb->back,&shown);} /* .888 (CRITIQUE_R14D_886 R10-245): past the blank just missed (a frame late by less than the margin moved the grid by 0, and every on-time frame after it was judged late: no vsync for two seconds) */ /* (after 120 late frames in a row, one blank waited: the grid set again, the measured period's error not left to add up) */
    else if(n<0){waits=m-(int)vs_q(d,per);if(waits<1)waits=1;}} /* G3: -2 .. -4 wait for the m-th blank after the last shown, not m more */
   for(k=0;k<waits;k++){
    if(per&&fb->vs_tb){const __int64 d=vs_now()-fb->vs_tb;if(d>=0)vs_sleep_to(fb->vs_tb+(vs_q(d,per)+1)*per);} /* A4: asleep until just before the next blank on the grid, not polling in ring 0 */
    if(IDirectDraw7_WaitForVerticalBlank(vxgl_dd,DDWAITVB_BLOCKBEGIN,NULL)!=DD_OK)break;fb->vs_tb=vs_now();fb->vs_late_n=0;}
   vs_stat[0]++;}}
 return blit_to_window(fb,fb->back,&shown);}
/* v10.265: the picture through GDI when DirectDraw's blit cannot show it (a blit error, the window's format not the desktop's: GDI converts).
 * The surface is read through a lock; a lost surface shows nothing this time (vxgl_swap's resize makes it again). */
static DWORD gdi_error; /* v10.287: GetLastError after a failed StretchDIBits, for the log */
/* .532 (review of .530, B6): dmg, when not NULL, is the part to show (a single-buffered surface's or the front's damage): GDI copies
 * only it, as the DirectDraw blit does; the rows from its top as a DIB of its own height (no source y in a top-down DIB) */
static int gdi_present(vxgl_fb *fb,LPDIRECTDRAWSURFACE7 from,const RECT *src,const RECT *dmg) {
 DDSURFACEDESC2 sd;struct {BITMAPINFOHEADER h;DWORD m[3];} bi;HDC w;DWORD bytes=fb->cb==16?2:4;int ok=0;
 if(!from||fb->locked)return 0;
 vxgl_batch_flush(); /* v10.275 */
 memset(&sd,0,sizeof(sd));sd.dwSize=sizeof(sd);
 if(IDirectDrawSurface7_Lock(from,NULL,&sd,DDLOCK_WAIT|DDLOCK_NOSYSLOCK|DDLOCK_READONLY,NULL)!=DD_OK)return 0;
 if(sd.lpSurface&&sd.lPitch>0&&!(sd.lPitch&3)&&(w=GetDC(fb->hwnd))!=0) {
  memset(&bi,0,sizeof(bi));bi.h.biSize=sizeof(bi.h);bi.h.biWidth=(LONG)((DWORD)sd.lPitch/bytes);bi.h.biHeight=-(LONG)fb->h;bi.h.biPlanes=1;
  bi.h.biBitCount=(WORD)(bytes*8);bi.h.biCompression=BI_BITFIELDS;
  if(bytes==2){bi.m[0]=0xF800UL;bi.m[1]=0x07E0UL;bi.m[2]=0x001FUL;}else{bi.m[0]=0xFF0000UL;bi.m[1]=0xFF00UL;bi.m[2]=0xFFUL;}
  /* the whole image as the source rows (a top-down DIB), the visible part as the rectangle */
  /* v10.287 (review): the scan lines copied; 0 is a failure as much as GDI_ERROR (it was taken as shown) */
  {int n;
   if(dmg){int dw=(int)(dmg->right-dmg->left),dh=(int)(dmg->bottom-dmg->top);bi.h.biHeight=-(LONG)dh;
    n=StretchDIBits(w,(int)dmg->left,(int)dmg->top,dw,dh,(int)dmg->left,0,dw,dh,(GLubyte*)sd.lpSurface+(DWORD)dmg->top*(DWORD)sd.lPitch,(BITMAPINFO*)&bi,DIB_RGB_COLORS,SRCCOPY);}
   else n=StretchDIBits(w,0,0,(int)src->right,(int)fb->h,0,0,(int)src->right,(int)fb->h,sd.lpSurface,(BITMAPINFO*)&bi,DIB_RGB_COLORS,SRCCOPY);
   ok=n!=0&&n!=GDI_ERROR;if(!ok)gdi_error=GetLastError();}
  ReleaseDC(fb->hwnd,w);
 }
 IDirectDrawSurface7_Unlock(from,NULL);
 return ok;
}
/* v10.265: 1 the picture is in the window, or this frame could not be shown for a reason that passes (a lost surface: a mode change, the
 * engine reset; no primary for now; a minimised window), 0 only when there is no window or no buffer at all. A failed SwapBuffers
 * is fatal to games (Quake 2: "GLimp_EndFrame() - SwapBuffers() failed!"); a frame that is not shown is not. */
static int blit_to_window(vxgl_fb *fb,LPDIRECTDRAWSURFACE7 from,int *shown) {
 RECT dst,src;HRESULT r=DD_OK;int how=0,scr,part=-1;static int fails;
 *shown=0;
 {VXGL_PROF_BEGIN;vxgl_fb_settle(fb);VXGL_PROF_END(13);} /* v10.363: the swap in its parts (VXGL.LOG): 13 settling the buffers (the queue sent), 14 the blit */
 if(!fb_alive(fb)){vxgl_log("swap: the window is gone\n");return 0;} /* .855 (49a): its identity too (a reused handle is another window) */
 if(!from){if(fails++<8)vxgl_log("swap: no back buffer surface (%ux%u)\n",fb->w,fb->h);return fb->pf?1:0;} /* E776 (outside audit, GL-8): a window of ours whose surfaces are lost for now (Alt+Tab, a mode change): this frame is not shown, the swap does not fail (it ended Quake 2) */
 if(!window_rects(fb,&dst,&src,&scr)){*shown=1;return 1;} /* a minimised window: nothing to show */
 /* v10.366 (3D Pipes: its dissolve showed black, or old video memory, over the desktop GDI had put in the window): a single-buffered
  * window's surface and a front buffer show only what was drawn into them since they were last shown, as drawing into the window
  * itself would leave the rest; a swap shows the whole back buffer */
 {int k=from==fb->front?1:(from==fb->back&&!(fb->pf>=1&&fb->pf<=PF_COUNT&&pf_tab[fb->pf-1].db))?0:-1;RECT pr[VXGL_DMG_N];int np=1,q,hq;const RECT dst0=dst,src0=src;
  if(k>=0){int n=fb->dmg_on[k],i;np=0;
   if(n<=0||n>VXGL_DMG_N){fb->dmg_on[k]=0;*shown=1;return 1;} /* nothing new */
   for(i=0;i<n;i++){RECT d=fb->dmg[k][i]; /* .900L (R18_900K Q03 B13): each damage rectangle shown by itself (the gaps between them left as GDI drew them) */
    if(d.right>src0.right)d.right=src0.right;if(d.bottom>src0.bottom)d.bottom=src0.bottom;
    if(d.left<d.right&&d.top<d.bottom)pr[np++]=d;}
   if(!np){fb->dmg_on[k]=0;*shown=1;return 1;}} /* outside the window's visible part */
  part=k;
  if(fb->cb!=desktop_bpp)vxgl_screen_bpp();
  hq=-1; /* the worst way any rectangle was shown (0 not shown) */
  for(q=0;q<np;q++){int hw=0;
   dst=dst0;src=src0;
   if(part>=0){const RECT d=pr[q];dst.left+=d.left;dst.top+=d.top;dst.right=dst.left+(d.right-d.left);dst.bottom=dst.top+(d.bottom-d.top);src=d;}
   /* v10.321: DirectDraw only with the window's screen position and the clipper on the primary and this window (clip_ok); the primary
    * made again after a lost surface has its clipper checked again too */
   if(scr&&fb->cb==desktop_bpp&&primary_ok()&&clip_ok(fb->hwnd)) {
    /* v10.424: the blit runs asynchronously (VXDDRAW and the VxD, ACCEL_ASYNC_PRESENT): the next frame's first packet, a lock, or any
     * 2D call finishes it */
    if(dd_present)dd_present(1);
    {VXGL_PROF_BEGIN;r=IDirectDrawSurface7_Blt(primary,&dst,from,&src,DDBLT_WAIT,NULL);VXGL_PROF_END(14);}
    if(r==DDERR_SURFACELOST&&primary_ok()&&clip_ok(fb->hwnd))r=IDirectDrawSurface7_Blt(primary,&dst,from,&src,DDBLT_WAIT,NULL);
    if(dd_present)dd_present(0);
    if(r==DD_OK)hw=1;
   }
   if(!q)gdi_error=0;
   if(!hw&&IDirectDrawSurface7_IsLost(from)==DD_OK&&part<0&&gdi_present(fb,from,&src,NULL))hw=2;
   if(!hw&&part>=0&&IDirectDrawSurface7_IsLost(from)==DD_OK){RECT whole,w2;int s2;RECT d=src;if(window_rects(fb,&w2,&whole,&s2)&&gdi_present(fb,from,&whole,&d))hw=2;} /* .532 (B6): GDI shows only the damage, as DirectDraw does (it showed the whole surface) */
   if(hq<0||!hw||(hq&&hw>hq))hq=hw;}
  how=hq<0?0:hq;}
 if(how&&part>=0)fb->dmg_on[part]=0;
 *shown=how!=0;
 if(fb->swap_logged<8||(!how&&fails<8)) { /* v10.422: per window (WinTune runs its GL test again in the same process) */
  if(fb->swap_logged<8)fb->swap_logged++;if(!how)fails++;
  vxgl_log("swap: window %p, %ld,%ld-%ld,%ld from %ld,%ld-%ld,%ld: %s (blit %08lX, GDI error %lu, desktop %d bpp, window %d bpp, back %s)\n",(void*)fb->hwnd,
   (long)dst.left,(long)dst.top,(long)dst.right,(long)dst.bottom,(long)src.left,(long)src.top,(long)src.right,(long)src.bottom,
   how==1?"DirectDraw":how==2?"GDI":"not shown",(unsigned long)r,(unsigned long)gdi_error,desktop_bpp,fb->cb,IDirectDrawSurface7_IsLost(from)==DD_OK?"there":"lost");
 }
 return 1;
}
vxgl_fb *vxgl_fb_for(HDC hdc) {
 HWND w=WindowFromDC(hdc);vxgl_fb *f;
 list_lock();f=w?fb_find(w):0;list_unlock();return f;
}
void vxgl_screen_bpp(void) {HDC d=GetDC(0);if(!d)return; /* .817 (first audit L1): no screen DC, the depth as last read */desktop_bpp=GetDeviceCaps(d,BITSPIXEL)*GetDeviceCaps(d,PLANES);ReleaseDC(0,d);}

extern void (*_mesa_out_hook)(const char *s);
static void mesa_out(const char *m) {static int n;if(n<64){n++;vxgl_log("%s%s\n",m,n==64?" (Mesa's messages: no more logged)":"");}} /* v10.260: Mesa's warnings and errors into VXGL.LOG, not stderr */
BOOL WINAPI DllMain(HINSTANCE h,DWORD why,LPVOID r) {
 vxgl_inst=h; /* v10.349: the sampler's base */
 if(why==DLL_PROCESS_ATTACH) {
  InitializeCriticalSection(&lock);InitializeCriticalSection(&engine);InitializeCriticalSection(&logcs);logcs_ok=1; /* v10.330 */
  qpc_init(); /* .837 (E17) */
  /* .506: ACCEL_OPENGL_ALIGNHEAP removed */
  {extern unsigned vxgl_glcompat;extern void (*vxgl_glcompat_log)(unsigned,unsigned,unsigned);vxgl_glcompat=(unsigned)reg_dword("GLCOMPAT",0);vxgl_glcompat_log=glcompat_log;} /* .867 (NOTE_GLCOMPAT): a year, or 0 (the registry value or this program's environment) */
  log_on=reg_dword("VXGL_LOG",0)!=0;vxgl_ftrace=reg_dword("VXGL_FTRACE",0)!=0; /* .591: the front buffer's steps in VXGL.LOG (logging) */if(vxgl_ftrace)log_on=1;vxgl_framelog=reg_dword("VXGL_FRAMELOG",0)!=0;if(vxgl_framelog)log_on=1;vxgl_hw_enabled=(1)!=0;
  vxgl_batch_max=(32); /* v10.275: packets a VxD call (0/1 = one) */
  /* .530: ACCEL_OPENGL_SWAPINTERVAL fixed at 0 (vxgl_swap_default), ACCEL_OPENGL_FASTPOINTS (default 0) removed */
  vx_d3d_gl_hwflat=1; /* v10.481: SHADEMODE flat on the engine: the core's mark of the ICD's own contexts (the HAL leaves it 0). .894 (CRITIQUE_R16C_890 R10-368a): STRIPS, FLATSTRIP,
   * FLATBATCH, EMIT, HWFLATSTRIP, FASTINT, SNAP, NOCOLOR, CLIPSTRIP, LIGHTFAST, the SSE pass's parts (SSEBOX ... SSEDEFER), CULLRUN, CULLRUN2, FASTBIND,
   * LISTBIND, UBCOLOR, FASTINDEX, GLLIST, GLWORDS, GLFAN, SSERANGE, PLAN, TRILIST, CVACACHE, FASTVTX, GLAPIONE and FRONT fixed on: their variables and off paths deleted */
  /* v10.317 */
  /* .884 (R10-195): combine, cube, projected, logicop, colormask, wide, lines, points, blendenv, qvertex, longmip, unitmip, border, lerp, blendop, npot, fxt1, depthtex, ctable, dot3rgb, cubemip and SSEOUTSIDE folded (no tester sets them) */

  /* (zclear3d: vxgl_mesa.c) */ /* v10.345; v10.346 default 1; v10.362: 1 the depth (and stencil) by the engine, the colour by the 2D fill; 2 the colour in the engine's quad too (v10.346-v10.361) */
  /* .892 (CRITIQUE_R16B_890 R10-353): the guard band always on (the VxD's control 0xFFFFFE32 and the feature word gone) */
  /* .816 (crack check 2: the ICD never had the guard band, so a vertex Mesa cut a hair past the window edge was cut again at -0.5): the band
   * as the HAL takes it, TEXDBG BC 44B word 3 (the VxD's vx3dn_gband, on for every chip since .725) */
  {extern uint32_t vx_d3d_gband;DWORD in2[2],o2[8];memset(o2,0,sizeof(o2));in2[0]=0xBC;in2[1]=0x44B;vx_d3d_gband=0;if(vxd_call(0x85500022UL,in2,8,o2,32)&&(o2[0]&0xFF)==0xBC&&o2[1]==0x44B){vx_d3d_gband=(o2[3]&1UL)?1:0;{{DWORD i5[2],o5[8];i5[0]=0xBC;{extern uint32_t vx_d3d_spd888;memset(o5,0,sizeof(o5)); /* .888: the fifth word gone (T887's verdicts hard-coded) */i5[1]=0x4DF0003UL;if(vxd_call(0x85500022UL,i5,8,o5,32)&&(o5[0]&0xFF)==0xBC)vx_d3d_spd888=o5[3];}
  {extern unsigned vxgl_vsyncoff;memset(o5,0,sizeof(o5));i5[1]=0x4E10000UL;vxgl_vsyncoff=(vxd_call(0x85500022UL,i5,8,o5,32)&&(o5[0]&0xFF)==0xBC&&o5[1]==0x4E10000UL&&o5[2])?1U:0U;}}} /* .888 (R10-295): VSYNCOFF */ /* .888: and the sixth word (BC 4DF0003) */ /* .885: the fifth word whole (BC 4CF0003), the core's S93 / S99 / S100 / S114 in the ICD's copy */ /* .882: bits 1-7 the third word */ /* .881: bits 22-31 the second word (S73-S75 in the ICD's core, S77 here) */}} /* .880: word 3 bit 0 the band (it is no longer the whole word: bits 8-21 hold the speed items' switches, which the ICD's own core takes too, so VXREG AB SPD880 / S53 .. S67 switch it as well) */ /* .871: SPD870 (bit 21); SPD869 hard-coded */ /* .868 (third review of .868): and SPD868, word 7 bit 21, so the live A/B switches the ICD too */ /* .856: GLFAST hard-coded on (T854), its read of 44B word 7 bit 20 deleted */ /* .850 (REVIEW_849A 29a): the B speed items' off mask (VXPKT GL, .835) deleted: the items won (T835 / T836), hard-coded on */ /* .834: the packet limit, as the HAL takes it (word 2; VXPKT's A/B) */
  /* v10.359: ACCEL_OPENGL_SSE (default 1): Mesa's vertex transform and clip test by SSE (vxgl_sse.c) when the processor has SSE and FXSR
   * (CPUID 1 EDX bits 25, 24) and the system saves the XMM registers (CR4 OSFXSR, bit 9: the VxD's control 0xFFFFFE34) */
  {DWORD q=0xFFFFFE34UL,o[4]={0,0,0,0};vxgl_sse_cr4=0;vxgl_sse_edx=0;
   if(vxd_call(0x85500012UL,&q,4,o,16)&&o[1]==0x31455353UL){vxgl_sse_cr4=o[0];vxgl_sse_edx=o[2];}
   vxgl_sse_ok=(vxgl_sse_edx&0x03000000UL)==0x03000000UL&&(vxgl_sse_cr4&0x200UL);}
  {extern int _mesa_vx855_rsqrt;_mesa_vx855_rsqrt=vxgl_sse_ok;} /* v10.484: the lighting's square roots and divisions by SSE */
  vxgl_fuse_on=vxgl_sse_ok&&(vxgl_sse_edx&0x04000000UL)?3 /* .816: ACCEL_OPENGL_FUSE removed (default 3) */:0; /* .802: the fused vertex stage (vxgl_fuse.c): the feature under test; bit 0 lit draws, bit 1 unlit draws; SSE2 by CPUID 1 EDX bit 26 */
  {extern int vxgl_ssepass_on;vxgl_ssepass_on=vxgl_sse_ok?5:0;} /* v10.487: a display list's draw in one SSE pass (vxgl_ssepass.c); v10.488: 4 draws not from a list */
  {extern uint32_t vx_d3d_prepack,vx_d3d_indexed;DWORD q=0xFFFFFE50UL,o[4]={0,0,0,0};int area=0,pre=0; /* v10.501 */
   vxgl_tsc_on=0; /* .816: ACCEL_OPENGL_TSCPROF removed (default 0) */ /* .506; .530: kept for development (VXFLAT turns it on itself): DELETE WHEN DEVELOPMENT IS FINISHED */
   {extern int _vbo_vx855_minmax2;_vbo_vx855_minmax2=vxgl_sse_ok&&(vxgl_sse_edx&0x04000000UL);} /* .506 */
   {extern int vxgl_ssepass_sse2;vxgl_ssepass_sse2=vxgl_sse_ok&&(vxgl_sse_edx&0x04000000UL);} /* .503: SSE2 by CPUID 1 EDX bit 26 */
   {extern uint32_t vx_d3d_sse2;vx_d3d_sse2=vxgl_sse_ok&&(vxgl_sse_edx&0x04000000UL);} /* .767: the core's span kernels for this DLL's copy of it (vx_hal_sse.obj is linked here: the indexed draws' vertex checks and records, vx_d3d_core.c gl_range_ok / gl_run_conv; the HAL sets its own copy from the same answer) */
   /* the packets in the Direct3D side's prepacked form (10 words a vertex) and, where the VxD has its vertex area, indexed */
   /* (the VxD's answer to the Direct3D HAL: o[3] bit 26 ACCEL_D3D_PREPACK as the VxD takes it, o[2] bit 7 its vertex area; an older VxD: neither) */
   if(vxd_call(0x85500012UL,&q,4,o,16)&&o[1]==0x56584433UL){if(o[2]&0x800UL)area=(o[2]>>7)&1;if(o[3]&0x80000000UL)pre=(o[3]>>26)&1;}
   vx_d3d_prepack=pre;vx_d3d_indexed=vx_d3d_prepack&&area;} /* .573 (.574: permanent, the switch VXGL_Indexed and VXGLIX removed; board, VXGLIX v1.1: Quake 2's scene -7.0%, Quake 3's -19.0%, a clipped grid -9.7%, the pictures the same): indexed packets where the VxD has its vertex area, every primitive kind by index (vx_d3d_core.c gl_ix_emit) */
  {extern int vxgl_gl_storesnap; /* v10.500 */
   vxgl_gl_storesnap=vxgl_sse_ok!=0;} /* .856 (REVIEW_854C 53n): the store-time snap only with SSE on (it ran after the FPU guard turned it off) */
  /* .674: ACCEL_OPENGL_LOCKDRAW removed, always on (board, .673, HarborBench OpenGL: draw2000 88.1 -> 32.1 ms a frame, draw1000 47.7 -> 19.9,
   * draw500 30.2 -> 14.0, draw100 10.7 -> 7.7; the city scenes and particles within 0.3%) */
  /* .506: ACCEL_OPENGL_CLIPINT removed */ /* v10.485: the clip test's compares in integer registers; v10.486: 0 by default (board: VXFLAT v1.5, 2-7% slower; Lattice: the clip test 7.7%) */
  /* .883 (CRITIQUE_R13_882 R10-195): smoothatest, mirrorclamp, tex3d, query, lodclamp, units3 (and its VXGL_UNITS3 environment switch),
   * pstipple, smooth, fprog, npotwrap, unit3d, rtt, s3tc and zclear3d folded to their value 1 */
  vxgl_gl_tex16=1;{char e[8];if(env_ok(GetEnvironmentVariableA("VXGL_TEX16",e,sizeof(e)),sizeof(e)))vxgl_gl_tex16=e[0]=='1';} /* (VXTEX turns it off for its own run: kept, a tester's) */{DWORD r=(3);vxgl_gl_texring=r>3?3:(int)r;} /* v10.366 *//* .848 (REVIEW_847A 3a): the VxD's ring is always on: vxgl_seq_ring and its ring-off branches gone (a failed 0xBA query read as "off" and marked groups done the engine could still read) */
  _mesa_out_hook=mesa_out; /* .837 (the advisor's MASTER_836D L11): vxgl_screen_bpp (GetDC, USER) no longer here under the loader lock: every user reads it again before use */
  vxgl_log("VXGL %s (driver v10.%d) loaded in process %lu: desktop %d bpp, hardware %d\n",VXGL_VERSION,DRV_VER_BUILD,(unsigned long)GetCurrentProcessId(),desktop_bpp,vxgl_hw_enabled);
  vxgl_log("SSE transform %s (CPUID 1 EDX %08lX, CR4 %08lX)\n",vxgl_sse_ok?"on":"off",vxgl_sse_edx,vxgl_sse_cr4);
  {DWORD q=0xFFFFFE36UL,o[4]={0,0,0,0}; /* v10.363: the display FIFO's registers, ACCEL_3D_ZFIX */
   if(vxd_call(0x85500012UL,&q,4,o,16)&&o[2]==0x4F464946UL)vxgl_log("display FIFO: SR16 %02lX SR17 %02lX SR18 %02lX SR22 %02lX SR21 %02lX CR68 %02lX CR94 %02lX CR95 %02lX; ACCEL_3D_ZFIX %lu (sent by %lu draws so far)\n",
    o[0]&255,(o[0]>>8)&255,(o[0]>>16)&255,o[0]>>24,o[1]>>24,o[1]&255,(o[1]>>8)&255,(o[1]>>16)&255,o[3]&255,o[3]>>8);}
 } else if(why==DLL_THREAD_DETACH) {
  if(!vxgl_gone)vxgl_thread_gone(); /* v10.259 */
 } else if(why==DLL_PROCESS_DETACH&&r) { /* v10.260: process exit: the C runtime is shut down after this returns; opengl32's own clean-up may
                                           * still call Drv* (DeleteContext, ReleaseContext): they do nothing from now on (3D Pipes faulted in
                                           * KERNEL32 under fprintf, the runtime's stdio lock gone) */
  vxgl_log("process exit: VXGL entry points off\n");vxgl_gone=1;_mesa_out_hook=0;
 } else if(why==DLL_PROCESS_DETACH&&!r) { /* FreeLibrary; at process exit DirectDraw may be gone already */
  vxgl_fb *f,*fn;vxgl_gone=1;
  for(f=fbs;f;f=fn){fn=f->next;fb_free_surfaces(f);fb_free_mem(f); /* .900L (R18_900K Q02ge B3): the window records, their memory and their window property go too (a FreeLibrary leaked them) */
   if(IsWindow(f->hwnd)&&GetPropA(f->hwnd,fb_prop)==(HANDLE)f)RemovePropA(f->hwnd,fb_prop);_mesa_free(f);}
  fbs=0;
  if(clipper)IDirectDrawClipper_Release(clipper);
  if(primary)IDirectDrawSurface7_Release(primary);
  if(vxgl_dd)IDirectDraw7_Release(vxgl_dd);
  if(vxgl_vxd!=INVALID_HANDLE_VALUE)CloseHandle(vxgl_vxd);
  /* .817 (first audit H7): the pbuffer window class goes (its window procedure is in this DLL: a reload failed to register it, and a
   * window of it left over called into unloaded code), the log closed, the critical sections deleted */
  /* .837 (the advisor's MASTER_836D L15): pbuffers still alive: this thread's windows destroyed, another thread's given DefWindowProc (their
   * window procedure is in this DLL), before the class goes (UnregisterClass fails while windows of it exist) */
  {uint32_t i;for(i=0;i<PB_N;i++){vx_pbuffer *pp=pb_tab[i];if(!pp||pp->magic!=VX_PB_MAGIC)continue;
    if(IsWindow(pp->w)){if(GetWindowThreadProcessId(pp->w,NULL)==GetCurrentThreadId())DestroyWindow(pp->w);else SetWindowLongA(pp->w,GWL_WNDPROC,(LONG)DefWindowProcA);}
    pp->magic=0;pb_tab[i]=0;_mesa_free(pp);} /* .837B (a review of .837): the record freed, and one whose window is already gone cleared too */
   for(i=0;i<PB_N;i++)if(pb_closing[i]&&IsWindow(pb_closing[i])){SetWindowLongA(pb_closing[i],GWL_WNDPROC,(LONG)DefWindowProcA);pb_closing[i]=0;}} /* .900L (R18_900K Q03 B14): windows sent WM_CLOSE and not gone yet: off this DLL's window procedure before the class goes */
  if(pb_class){UnregisterClassA("VXGLPbuffer",vxgl_inst);pb_class=0;}
  if(vs_tbp_on&&vs_tep){vs_tep(1);vs_tbp_on=0;} /* .900L (Q03 B19): the period raised for the adaptive vsync given back */
  log_close();logcs_ok=0;DeleteCriticalSection(&logcs);DeleteCriticalSection(&lock);DeleteCriticalSection(&engine);
 }
 return TRUE;
}
/* v10.497: o[0] the longest VxD call since the last clear (microseconds), o[1] its control code, o[2] the calls, o[3] their microseconds,
 * o[4] busy answers tried again, o[5] of them after a 1 ms Sleep; clear: the counts start again; returns the TSC's MHz */
/* .883 (CRITIQUE_882_RESULTS, VXVSYNC v1.0): the adaptive vsync's counts: [0] swaps that waited, [1] shown at once (late), [2] sleeps before
 * a wait, [3] the worst wake-up lateness (microseconds), [4] the refresh period (microseconds; 0 not measured), [5] the default interval */
uint32_t __stdcall VXGL_VsyncStats(uint32_t *o,uint32_t clear) {
 uint32_t r[6];
 vxgl_engine_lock(); /* .900L (R18_900K Q03 B17): read and cleared under the engine lock the swaps count under (64-bit values whole, no count lost between) */
 r[0]=vs_stat[0];r[1]=vs_stat[1];r[2]=vs_stat[2];r[3]=vs_freq?(uint32_t)((__int64)vs_stat[3]*1000000/vs_freq):0;r[4]=vs_freq?(uint32_t)(vs_per*1000000/vs_freq):0;r[5]=(uint32_t)vxgl_swap_default;
 if(clear){vs_stat[0]=vs_stat[1]=vs_stat[2]=vs_stat[3]=0;}
 vxgl_engine_unlock();
 if(o)memcpy(o,r,sizeof(r));
 return 6;}
uint32_t __stdcall VXGL_StallStats(uint32_t *o,uint32_t clear) {
 const double mhz=tsc_mhz(); /* .817 (M2) */
 st_want=1; /* .888 (S124): from now on the calls are timed */
 if(logcs_ok)EnterCriticalSection(&logcs); /* .847 (outside VXGL review 2f): read and cleared under the log lock together */
 if(o){o[0]=(uint32_t)((double)st_max/mhz);o[1]=(uint32_t)st_code;o[2]=(uint32_t)st_calls;o[3]=(uint32_t)((double)(__int64)st_total64/mhz);o[4]=(uint32_t)st_busy;o[5]=(uint32_t)st_sleep;}
 if(clear){st_max=st_code=st_calls=st_busy=st_sleep=0;st_total64=0;} /* .837B: under the log lock, as the counts are raised */
 if(logcs_ok)LeaveCriticalSection(&logcs);
 return (uint32_t)mhz;
}
/* .821: the locks now (see lk_enter): [0] 'LK01'; [1] the engine lock's owner (a thread id, 0 free), [2] its depth; [3] the list lock's
 * owner, [4] its depth; [5] Mesa's GenTexturesLock, [6] the shared state's Mutex, [7] its TexMutex (each its owner's thread id, 0 free;
 * the shared state of the first live context); [8] waits begun since the load, [9] takes by a thread of a Mesa lock it already held;
 * [10..33] up to 8 waiters: thread id, what (1 the engine lock, 2 the list lock, 3 GenTexturesLock, 4 Mutex, 5 TexMutex, 6 another Mesa
 * lock: a texture object's or a hash table's), the lock's address. Read without a lock: a picture of the moment, for a hung program */
extern _glthread_Mutex GenTexturesLock;
uint32_t __stdcall VXGL_LockState(uint32_t *o,uint32_t n) {
 uint32_t w[34];int k,i;struct gl_shared_state *sh=0;
 /* .900L (R18_900K Q03 B16): still no lock taken (a hung program may hold them), but each pointer tried before it is read (IsBadReadPtr):
  * a context deleted meanwhile no longer faults the report itself */
 for(i=0;i<MAX_CTX&&!sh;i++){vxgl_ctx *const c=ctx_tab[i];struct gl_shared_state *s2;
  if(!c||IsBadReadPtr(c,sizeof(*c))||c->magic!=VXGL_MAGIC)continue;s2=c->gl.Shared;if(s2&&!IsBadReadPtr(s2,sizeof(*s2)))sh=s2;}
 memset(w,0,sizeof(w));w[0]=0x4C4B3031UL;
 w[1]=(uint32_t)engine_owner;w[2]=(uint32_t)engine_depth;w[3]=(uint32_t)list_owner;w[4]=(uint32_t)list_depth;
 w[5]=(uint32_t)GenTexturesLock;if(sh){w[6]=(uint32_t)sh->Mutex;w[7]=(uint32_t)sh->TexMutex;}
 w[8]=(uint32_t)lk_waits;w[9]=(uint32_t)lk_self;
 for(k=0;k<LK_WAITERS;k++){uint32_t t=(uint32_t)lk_tid[k],on=(uint32_t)lk_on[k],what;
  if(!t)continue;
  what=on==1||on==2?on:on==(uint32_t)&GenTexturesLock?3:sh&&on==(uint32_t)&sh->Mutex?4:sh&&on==(uint32_t)&sh->TexMutex?5:6;
  w[10+k*3]=t;w[11+k*3]=what;w[12+k*3]=on;}
 if(o)memcpy(o,w,(n<34?n:34)*4);
 return 34;
}
