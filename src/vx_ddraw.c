/* VX855 Win9x DirectDraw HAL. Synchronous native video-to-video blits only. */
#define COBJMACROS
#define DIRECTDRAW_VERSION 0x0700
#include <windows.h>
#include <ddraw.h>
#include "ddhal32/ddrawi.h"
#define VXD32
#include "ddhal32/vmdahal32.h"
#include "vx85598.h"
#include "vx855_2d.h"
#include "vx855_flip.h"
#include <stddef.h>
#include <string.h>
#include <stdarg.h>
#include "vx_d3d_hal.h"
int VX_D3D_forget_surface(DDRAWI_DDRAWSURFACE_LCL *);
static VMDAHAL_t *hal;
static HINSTANCE instance;
static volatile DWORD reopened,last_ioctl_error; /* v10.230: handles opened again after a failed call (VX_DD_Reopened) */
DWORD WINAPI VX_DD_Reopened(void) {return reopened;}
/* v10.385 (board, GTA3 v10.384: 500 frames of 75 ms and more, the longest 600-1150 ms, almost none of it inside Flip): the time between
 * flips by callback (TSC cycles / 256): 0 DrawPrimitives2, 1 Lock, 2 Unlock, 3 Blt, 4 surface create and destroy, 5 Flip; the rest of a
 * frame is outside the driver's callbacks. Frames of 75 ms and more are summed apart; the 8 longest are kept with their parts and their
 * Lock, Unlock and surface-create counts. TSC cycles per ms from GetTickCount over 1 s (.851). VX_DD_QueryFrames (VXD3DMON) reads them. */
unsigned long VX_dd_tsc(void);
#pragma aux VX_dd_tsc = 0x0F 0x31 value [eax] modify exact [eax edx];
#define FT_CATS 6
static volatile DWORD ft_last,ft_last_tick,ft_cur[FT_CATS],ft_cnt[4],ft_frames,ft_long,ft_all[FT_CATS+1],ft_lsum[FT_CATS+1],ft_worst[8][FT_CATS+6],ft_cpms=1000000UL,ft_cal_t,ft_cal_c,ft_cal_ok,ft_dp2,ft_run_last,ft_run_all,ft_run_long;
#define VX_GBL_ISCLIENTMEM 0x00000100UL /* .880 (R10-125): DDRAWISURFGBL_ISCLIENTMEM (ddrawi.h): the application gave the memory (DDSD_LPSURFACE) */
static int ioctl(DWORD code,const void *in,DWORD n,void *out,DWORD z);
/* v10.389: the flipping thread's run time (ms, the VxD's _GetThreadExecTime through TEXDBG 0xBD 0x81): a long frame whose thread ran little was waiting on something else, not running */
static DWORD ft_run_ms(void) {DWORD in[2],o[8];in[0]=0xBD;in[1]=0x81;o[0]=0;o[2]=0;return ioctl(0x85500022UL,in,8,o,32)&&o[0]==0xBD?o[2]:0xFFFFFFFFUL;}
/* v10.432: this DLL's image (code, data, the core's packets and queue) locked in memory through the VxD while a Direct3D process holds it
 * (VX_IOCTL_LOCKMEM; the VxD releases a process's hold when its handle closes). Asked at each Direct3D context create; the last answer is
 * kept for VXD3DMON: pages locked, base, handles holding it, the VxD's status (.849: 1 held by this handle, 2 another range held, 3 too
 * many pages, 4 no semaphore, 5 a page would not lock, 6 holders full, 7 a bad request). */
DWORD vx_lock_result[4];static DWORD lock_pid[8];static LONG lock_tok[8]; /* the processes that asked (shared data; a reopened handle asks again only for them) */
static HANDLE dev_for_t(DWORD pid,int *temporary);
extern LONG VX_D3D_proc_token(void);
static void lks_enter(void);static void lks_leave(void);static int lock_wanted_l(DWORD pid);static int pid_dead_t(DWORD pid,LONG tok);extern DWORD vx_dd_excl[3]; /* (below) */
/* .869 (third review of .869, 3): this process's own entry, by ID and token (an ended process's entry under a reused ID counted as this
 * one's: never recorded under its own token, and cleared later as the ended one's); token 1 either side: by the ID alone */
/* .869 (fifth review of .869): one test of "the same process's token" for every table: equal, or 1 on either side (a process that used
 * the HAL before this DLL attached in it has token 1 until then; exact tests freed or missed its live entries once it had its own) */
#define TOK_SAME(a,b) ((a)==(b)||(a)==1||(b)==1)
static int lock_wanted(DWORD pid) {const LONG t=VX_D3D_proc_token();int i;for(i=0;i<8;i++)if(lock_pid[i]==pid&&TOK_SAME(lock_tok[i],t))return 1;return 0;}
/* v10.435: the request goes on this process's kept handle only (the VxD ties the hold to the handle): never on ioctl()'s temporary one
 * (all 8 slots in use; closed at once, which released the hold), and again on a handle that takes the slot's place (lock_again) */
static void lock_on(HANDLE h) {
 /* .849 (REVIEW_848C 15b): the core's packet block (vx_d3d_packets_range: every packet the VxD reads), not the whole image (15.7 MB, past
  * the VxD's 2,048 pages: every request was refused). The reply's word 3 is the VxD's status (.849, 23c): 1 this handle holds it */
 DWORD in[3],o[4],got=0,a,n;extern void vx_d3d_packets_range(uint32_t *,uint32_t *);
 if(h==INVALID_HANDLE_VALUE)return;vx_d3d_packets_range((uint32_t*)&a,(uint32_t*)&n);
 in[0]=1;in[1]=a;in[2]=n;
 memset(o,0,sizeof(o));if(DeviceIoControl(h,0x85500028UL,in,12,o,16,&got,NULL)&&got==16){vx_lock_result[0]=o[0];vx_lock_result[1]=o[1];vx_lock_result[2]=o[2];vx_lock_result[3]=o[3];}
 else {vx_lock_result[0]=0xFFFFFFFFUL;vx_lock_result[1]=GetLastError();vx_lock_result[2]=got;vx_lock_result[3]=0;} /* .851 (REVIEW_850B 38s, Cd1 35): a failed call shows as failed (the last good reply was kept) */
}
DWORD vx_dd_lock_later; /* .885 (R10-219, VXDDFIX 11): lock intents recorded under a temporary handle */
static volatile LONG lock_force_temp;static volatile DWORD lock_force_pid; /* .885 (VX_D3D_TestSet 0x101) */
void VX_DD_lock_image(void) {
 int temp;HANDLE h;
 if(lock_force_temp&&lock_force_pid==GetCurrentProcessId()&&InterlockedExchange((LONG*)&lock_force_temp,0)){h=CreateFileA("\\\\.\\VX85598",0,0,NULL,OPEN_EXISTING,0,NULL);temp=h!=INVALID_HANDLE_VALUE;} /* .885 (VXDDFIX 11): this process's next lock as under a temporary handle (review of .885 #3: read here only) */
 else h=dev_for_t(GetCurrentProcessId(),&temp);
 /* .885 (CRITIQUE_884 R10-219): the intent is recorded whatever handle came back (a temporary one returned before the table, so the
  * process's own handle, made later, never got the lock: line 245 re-applies it only for the processes recorded); only lock_on waits for
  * a handle of the process's own */
 {DWORD me=GetCurrentProcessId();int i,f=-1;
  DWORD dp[8];LONG dt[8];int nd=0;
  /* .869 (CRITIQUE_R8_866_U2 12; fresh review of .869, 4): claimed under the table lock, a live entry never overwritten (a full table:
   * this process not recorded); ended processes' entries looked for outside the lock (OpenProcess), freed under it where owner and
   * token still match */
  lks_enter();if(!lock_wanted(me))for(i=0;i<8;i++)if(lock_pid[i]==me)lock_pid[i]=0; /* an ended process's under this ID */
  if(!lock_wanted(me)){for(i=0;i<8&&f<0;i++)if(!lock_pid[i])f=i;if(f>=0){lock_tok[f]=VX_D3D_proc_token();lock_pid[f]=me;}else for(i=0;i<8;i++){dp[nd]=lock_pid[i];dt[nd]=lock_tok[i];nd++;}}lks_leave();
  if(nd){int k;for(k=0;k<nd;k++)if(!pid_dead_t(dp[k],dt[k]))dp[k]=0;
   lks_enter();for(k=0;k<nd;k++)if(dp[k])for(i=0;i<8;i++)if(lock_pid[i]==dp[k]&&lock_tok[i]==dt[k])lock_pid[i]=0;
   if(!lock_wanted(me)){for(i=0;i<8&&f<0;i++)if(!lock_pid[i])f=i;if(f>=0){lock_tok[f]=VX_D3D_proc_token();lock_pid[f]=me;}}lks_leave();}}
 if(temp){CloseHandle(h);vx_dd_lock_later++;return;} /* .885: applied when the process's own handle is made (245) */
 lock_on(h);
}
DWORD VX_dd_cpms(void) {return ft_cpms;} /* v10.431: TSC cycles a millisecond (1000000 until calibrated) */
void VX_frame_add(DWORD cat,DWORD cycles) {if(cat<FT_CATS)ft_cur[cat]+=cycles>>8;if(!cat){ft_cnt[3]++;ft_dp2++;}} /* v10.386: DrawPrimitives2 calls counted */
/* v10.407 (board: up to 5 million Locks counted in a half-second frame): only the flipping process's calls are counted in the frame;
 * other processes' (VXDDRAW.DLL's data is shared) go to ft_other, reported apart */
static volatile DWORD ft_pid,ft_other[3];
static void ft_count(DWORD k) {if(k<3){if(!ft_pid||GetCurrentProcessId()==ft_pid)ft_cnt[k]++;else ft_other[k]++;}}
/* .737: the .511 thread sampler (ACCEL_D3D_SAMPLE, an off-by-default diagnostic with a cross-process race, review audit #18) removed:
 * no test run used it; VXD3DMON's sampler in the VxD (VX_IOCTL_SAMPLE) does the profiling */
/* .883 (T882AB): S66 dumped (no gain): ft_q_tick gone */
static void ft_flip(void) {
 DWORD now=VX_dd_tsc(),tick=GetTickCount(),d,k,lo=0,d8,run,rd;
 /* .880 (CRITIQUE_R12_878 S66, live A/B S66): the thread's run time (a ring-0 call every flip) only while a monitor reads it */
 run=ft_run_ms(); /* .883 (T882AB): S66 dumped (no gain) */
 ft_pid=GetCurrentProcessId();
 {static DWORD ft_run_tid;DWORD tid=GetCurrentThreadId(); /* .687 (T686 VXD3DMON: "the flipping thread ran 4294950676 ms"): the last reading was another thread's (a new device or process): no difference taken */
  rd=(run!=0xFFFFFFFFUL&&ft_run_last!=0xFFFFFFFFUL&&ft_last&&tid==ft_run_tid&&run>=ft_run_last)?run-ft_run_last:0;ft_run_last=run;ft_run_tid=tid;}
 /* .533 (board, GTA3 on .532: VXD3DMON's HAL figures 24 times too big, "42 TSC cycles a microsecond"): a calibration outside 100 MHz to
  * 4 GHz is not taken; it starts again from this flip (the TSC's 32 bits and the tick were read where they do not belong together) */
 /* .851 (REVIEW_850B 38s, Cd3 18): over 1 s (the TSC's low 32 bits wrap in 3.6 s at 1.2 GHz: the 3 s window was rejected or wrong) */
 if(!ft_cal_ok){if(!ft_cal_t||tick-ft_cal_t>1100UL){ft_cal_t=tick;ft_cal_c=now;}else if(tick-ft_cal_t>=1000UL){DWORD c=(now-ft_cal_c)/(tick-ft_cal_t);
  if(c>=100000UL&&c<=4000000UL){ft_cpms=c;ft_cal_ok=1;}else{ft_cal_t=tick;ft_cal_c=now;}}}
 d=now-ft_last;
 {const DWORD lim=0xF0000000UL/ft_cpms; /* .881 (CRITIQUE_R12_880 R10-153): the TSC's low 32 bits wrap in 3,579 ms at 1.2 GHz: the guard is what they hold at this clock (4,000 ms only when smaller) */
 if(!ft_last||tick-ft_last_tick>(lim<4000UL?lim:4000UL)){ft_last=now;ft_last_tick=tick;for(k=0;k<FT_CATS;k++)ft_cur[k]=0;for(k=0;k<4;k++)ft_cnt[k]=0;return;} /* the first, or longer than the TSC's 32 bits hold */}
 ft_last=now;ft_last_tick=tick;d8=d>>8;ft_frames++;ft_run_all+=rd;
 for(k=0;k<FT_CATS;k++)ft_all[k]+=ft_cur[k];ft_all[FT_CATS]+=d8;
 if(d>=75UL*ft_cpms){ft_long++;ft_run_long+=rd;for(k=0;k<FT_CATS;k++)ft_lsum[k]+=ft_cur[k];ft_lsum[FT_CATS]+=d8;}
 for(k=1;k<8;k++)if(ft_worst[k][0]<ft_worst[lo][0])lo=k;
 if(d8>ft_worst[lo][0]){ft_worst[lo][0]=d8;for(k=0;k<FT_CATS;k++)ft_worst[lo][1+k]=ft_cur[k];for(k=0;k<4;k++)ft_worst[lo][1+FT_CATS+k]=ft_cnt[k];ft_worst[lo][FT_CATS+5]=rd;}
 for(k=0;k<FT_CATS;k++)ft_cur[k]=0;for(k=0;k<4;k++)ft_cnt[k]=0;
}
/* out: [0] cycles per ms, [1] frames, [2] frames of 75 ms and more, [3-9] all frames' parts and their whole, [10-16] the long ones',
 * [17-96] the 8 longest (whole, 6 parts, Locks, Unlocks, creates); n | 0x80000000 clears after the copy */
/* v10.386: [17-104] 11 values a long frame (the DrawPrimitives2 calls last), [105] DrawPrimitives2 calls in all;
 * v10.389: 12 values a long frame (+ the thread's run ms), [17-112], [113] DrawPrimitives2 calls, [114] / [115] run ms in all / in long frames */
DWORD WINAPI VX_DD_QueryFrames(DWORD *out,DWORD n) {
 DWORD k,j,m=n&0x7FFFFFFFUL;
 if(!out||m<20+8*(FT_CATS+6))return 0;
 out[0]=ft_cpms;out[1]=ft_frames;out[2]=ft_long;
 for(k=0;k<=FT_CATS;k++){out[3+k]=ft_all[k];out[10+k]=ft_lsum[k];}
 for(k=0;k<8;k++)for(j=0;j<FT_CATS+6;j++)out[17+k*(FT_CATS+6)+j]=ft_worst[k][j];
 out[17+8*(FT_CATS+6)]=ft_dp2;out[18+8*(FT_CATS+6)]=ft_run_all;out[19+8*(FT_CATS+6)]=ft_run_long;
 if(m>=23+8*(FT_CATS+6))for(k=0;k<3;k++)out[20+8*(FT_CATS+6)+k]=ft_other[k]; /* v10.407 */
 if(n&0x80000000UL){for(k=0;k<3;k++)ft_other[k]=0;ft_frames=0;ft_long=0;ft_dp2=0;ft_run_all=0;ft_run_long=0;for(k=0;k<=FT_CATS;k++){ft_all[k]=0;ft_lsum[k]=0;}for(k=0;k<8;k++)for(j=0;j<FT_CATS+6;j++)ft_worst[k][j]=0;}
 return m>=23+8*(FT_CATS+6)?23+8*(FT_CATS+6):20+8*(FT_CATS+6);
}
/* v10.239: the frame buffer's linear address and size, for the OpenGL ICD (VXGL.DLL: a DirectDraw surface's offset = its lock address - base) */
DWORD WINAPI VX_DD_Vram(DWORD *linear,DWORD *size) {if(!hal||!linear||!size)return 0;*linear=hal->vramLinear;*size=hal->vramSize;return 1;}
/* v10.241: a surface's offset in video memory and pitch, from DirectDraw's own record of it (fpVidMem). A lock gives a different address on
 * Windows 98: DirectDraw hands out an alias of video memory (fpAliasedVidMem) so a lock can be held without the Win16 lock, and v10.240's
 * ICD, which took lock address - VX_DD_Vram's base, found its surfaces outside video memory (board: "back buffer not in usable video
 * memory") and drew everything with swrast. The argument is the application's IDirectDrawSurface interface (DDRAWI_DDRAWSURFACE_INT). */
DWORD WINAPI VX_DD_Surface(void *surface,DWORD *offset,DWORD *pitch) {
 LPDDRAWI_DDRAWSURFACE_INT i=(LPDDRAWI_DDRAWSURFACE_INT)surface;LPDDRAWI_DDRAWSURFACE_GBL g;
 if(!hal||!i||!offset||!pitch||IsBadReadPtr(i,sizeof(*i))||!i->lpLcl||IsBadReadPtr(i->lpLcl,sizeof(*i->lpLcl)))return 0;
 g=i->lpLcl->lpGbl;
 if(!g||IsBadReadPtr(g,sizeof(*g))||!(i->lpLcl->ddsCaps.dwCaps&DDSCAPS_VIDEOMEMORY)||g->lPitch<=0)return 0;
 if(i->lpLcl->dwFlags&DDRAWISURF_INVALID)return 0; /* .851 (REVIEW_850B 38n): a lost surface refused, as every other descriptor helper (an OpenGL program after Alt+Tab drew at its old offset) */
 if(g->fpVidMem<hal->vramLinear||g->fpVidMem-hal->vramLinear>=hal->vramSize)return 0;
 /* v10.330 (review #155): the whole surface (pitch x height) inside video memory, not only its start; a FOURCC surface (DXT: lPitch is its
  * linear size; YUV) its lPitch bytes */
 {DWORD rows=(DWORD)g->wHeight;
  if((i->lpLcl->dwFlags&DDRAWISURF_HASPIXELFORMAT)&&(g->ddpfSurface.dwFlags&DDPF_FOURCC)){const DWORD fc=g->ddpfSurface.dwFourCC; /* .880 (R10-103): one row for DXT only (lPitch its linear size); a packed YUV surface its height; a planar 4:2:0 one (YV12, I420, IYUV) its height and a half */
   if((fc&0x00FFFFFFUL)==0x00545844UL)rows=1UL;else if(fc==0x32315659UL||fc==0x30323449UL||fc==0x56555949UL)rows=((DWORD)g->wHeight*3UL+1UL)/2UL;}
  if(!rows||rows>(hal->vramSize-(g->fpVidMem-hal->vramLinear))/(DWORD)g->lPitch)return 0;}
 *offset=g->fpVidMem-hal->vramLinear;*pitch=(DWORD)g->lPitch;return 1;
}
/* v10.139 (review F11): the DLL's data is shared by every process but a handle belongs to one: keep one handle per process (8 slots) instead of
 * forgetting the last process's handle each time another process calls in; each process closes its own at detach. */
#define DEV_SLOTS 8
static HANDLE dev_h[DEV_SLOTS]; static DWORD dev_pid[DEV_SLOTS];
#define DEV_BUSY 0xFFFFFFFFUL /* .851 (38k): a slot being claimed */
static int dead_slot(DWORD *judged) {int i; for(i=0;i<DEV_SLOTS;i++) {DWORD code=0; HANDLE p; int dead; const DWORD o=dev_pid[i]; if(o==DEV_BUSY) continue; *judged=o; p=OpenProcess(PROCESS_QUERY_INFORMATION,FALSE,o); dead=!p||!GetExitCodeProcess(p,&code)||code!=STILL_ACTIVE; if(p) CloseHandle(p); if(dead) return i;} return -1;}
/* .818 (findings after VXCRACK on .816, F9): which slot's handle this process opened. The DLL's data is shared and Windows 98 gives an
 * ended process's ID again, so a slot under this ID may hold another (ended) process's number. Each handle a process opens is marked with
 * a cookie kept beside it in the slot and in the process's own environment (VXDDRAW_DEV = ID:cookie, private to the process): a slot whose
 * cookie this process does not hold is an ended one's (forgotten, never used or closed), and a handle replaced on a retry is closed when
 * it is this process's own (it stayed open for the life of the process, in DDHELP for the whole session) */
static DWORD dev_ck[DEV_SLOTS];static volatile LONG dev_ck_n;
/* .819: the environment read on every call to the VxD (every submit, Lock, Blt) is now made once a thread: dev_tid holds the thread that
 * last proved the slot its process's (its cookie, or it marked the slot). A thread's ID belongs to one process while that process lives, so
 * the same thread under the same process ID finds the slot its own without asking again; any other thread asks once */
static DWORD dev_tid[DEV_SLOTS];
static void dev_hex(char *b,DWORD pid,DWORD c) {static const char hx[]="0123456789ABCDEF";int k;for(k=0;k<8;k++){b[k]=hx[(pid>>(28-4*k))&15];b[9+k]=hx[(c>>(28-4*k))&15];}b[8]=':';b[17]=0;}
static void dev_mark(int i,DWORD pid) {char b[20];DWORD c=((DWORD)InterlockedIncrement((LPLONG)&dev_ck_n)<<16)^GetTickCount();if(!c)c=1;dev_ck[i]=c;dev_tid[i]=GetCurrentThreadId();dev_hex(b,pid,c);SetEnvironmentVariableA("VXDDRAW_DEV",b);}
long vx_cas(volatile LONG *p,long nv,long old); /* .851: *p = nv if *p == old; the old *p (as vx_d3d_hal.c) */
#pragma aux vx_cas = "lock cmpxchg [edx],ecx" parm [edx] [ecx] [eax] value [eax] modify exact [eax];
/* .851 (REVIEW_850B 38k): the slot's cookie against this process's environment, without the thread shortcut (which can match a dead
 * process's thread ID under a reused process ID): what decides closing an old value */
static int dev_mine_env(int i) {char b[24],w[20];DWORD n=GetEnvironmentVariableA("VXDDRAW_DEV",b,sizeof(b));if(!n||n>=sizeof(b)||!dev_ck[i])return 0;dev_hex(w,dev_pid[i],dev_ck[i]);return !strcmp(b,w);}
static int dev_mine(int i) {char b[24],w[20];const DWORD me=GetCurrentThreadId();DWORD n;if(dev_ck[i]&&dev_tid[i]==me)return 1;
 n=GetEnvironmentVariableA("VXDDRAW_DEV",b,sizeof(b));if(!n||n>=sizeof(b)||!dev_ck[i])return 0;dev_hex(w,dev_pid[i],dev_ck[i]);if(strcmp(b,w))return 0;dev_tid[i]=me;return 1;}
/* .863 (REVIEW_862_QUICK 68c): a process's claim serialized by a mutex named for its ID (.862's 67p rescan still let a thread that looked
 * while another was between its claim and publishing its handle keep a second slot, which that other's rescan then forgot with its handle
 * in use: a bracket opened on it was closed through the other handle and refused). Under the mutex the slots are looked at again, so a
 * second first call finds the handle the first one published. A held slot is found without the mutex. */
static HANDLE dev_for_t_l(DWORD pid,int *temporary);
static HANDLE dev_for_t(DWORD pid,int *temporary) {
 int i;HANDLE h,mx;char nm[16];static const char hx[]="0123456789ABCDEF";
 if(temporary) *temporary=0;
 for(i=0;i<DEV_SLOTS;i++)if(dev_pid[i]==pid&&dev_h[i]&&dev_h[i]!=INVALID_HANDLE_VALUE&&dev_mine(i))return dev_h[i];
 memcpy(nm,"VXDDEV_",7);for(i=0;i<8;i++)nm[7+i]=hx[(pid>>(28-4*i))&15];nm[15]=0;
 {DWORD w=WAIT_FAILED;mx=CreateMutexA(NULL,FALSE,nm);if(mx)w=WaitForSingleObject(mx,10000); /* an ended holder's mutex is abandoned: ours then */
  if(w!=WAIT_OBJECT_0&&w!=WAIT_ABANDONED){ /* .869 (CRITIQUE_R8_866_U2 11): no mutex, or not ours in 10 s: a temporary handle (the caller closes it), no slot touched unserialized */
   if(mx)CloseHandle(mx);h=CreateFileA("\\\\.\\VX85598",0,0,NULL,OPEN_EXISTING,0,NULL);if(h!=INVALID_HANDLE_VALUE&&temporary)*temporary=1;return h;}}
 h=dev_for_t_l(pid,temporary);
 ReleaseMutex(mx);CloseHandle(mx);
 return h;
}
static HANDLE dev_for_t_l(DWORD pid,int *temporary) {
 int i,free_i=-1;
 if(temporary) *temporary=0;
 for(i=0;i<DEV_SLOTS;i++) {if(dev_pid[i]==pid&&dev_h[i]&&dev_h[i]!=INVALID_HANDLE_VALUE){if(dev_mine(i))return dev_h[i];dev_h[i]=NULL;dev_ck[i]=0;dev_tid[i]=0;InterlockedExchange((LONG*)&dev_pid[i],0); /* .869 (U2-10): the process ID last */} /* .818 (F9): an ended process's number: forgotten */
  if(free_i<0&&!dev_pid[i]) free_i=i;}
 {HANDLE h=CreateFileA("\\\\.\\VX85598",0,0,NULL,OPEN_EXISTING,0,NULL); int tries; if(h==INVALID_HANDLE_VALUE) return h;
  /* .851 (REVIEW_850B 38k): the slot claimed by a CAS on its process field (two processes took one free slot), marked, and only then its
   * handle published (a second thread of this process found the handle before the cookie and wiped the slot, the handle leaked) */
  /* the claim takes the slot to DEV_BUSY first (matched by no process, never free, never taken as dead), clears it, then names this process */
  for(tries=0;tries<DEV_SLOTS+1;tries++) {DWORD o=0;
   if(free_i<0) {for(i=0;i<DEV_SLOTS;i++) if(!dev_pid[i]) {free_i=i; break;}}
   if(free_i<0) {free_i=dead_slot(&o); if(free_i<0) break;} /* o: the process found dead (a slot taken since by a live one fails the CAS below) */ /* v10.140: full: reuse only a slot whose process has ended (its handle ended with it) */
   if(o!=DEV_BUSY&&(DWORD)vx_cas((volatile LONG*)&dev_pid[free_i],(LONG)DEV_BUSY,(LONG)o)==o) break;
   free_i=-1;}
  if(free_i<0) {if(temporary) *temporary=1; return h;} /* all 8 alive: not stored (v10.234: the caller closes it) */
  dev_h[free_i]=NULL; dev_ck[free_i]=0; dev_tid[free_i]=0; InterlockedExchange((LONG*)&dev_pid[free_i],(LONG)pid);
  dev_mark(free_i,pid); dev_h[free_i]=h;
  if(lock_wanted_l(pid)) lock_on(h); /* .885 (CRITIQUE_884 R10-219): the process's own handle, made after a lock asked for under a temporary one, holds the lock */
  /* .862 (REVIEW_860F 67p): two first calls of one process's threads can each claim a slot; the process's cookie is one (the second mark
   * wins), so the other slot was later wiped as not this process's with its handle open. The lowest slot of this process is kept: a lower
   * one found, this handle is closed and its slot given back; a higher one (another thread's, its handle maybe in use) is forgotten, not
   * closed (it ends with the process); the kept slot marked again (the process's cookie its) */
  for(i=0;i<DEV_SLOTS;i++)if(i!=free_i&&dev_pid[i]==pid&&dev_h[i]&&dev_h[i]!=INVALID_HANDLE_VALUE){
   if(i<free_i){HANDLE k=dev_h[i];dev_h[free_i]=NULL;dev_ck[free_i]=0;dev_tid[free_i]=0;InterlockedExchange((LONG*)&dev_pid[free_i],0);CloseHandle(h);dev_mark(i,pid);return k;}
   dev_h[i]=NULL;dev_ck[i]=0;dev_tid[i]=0;InterlockedExchange((LONG*)&dev_pid[i],0);dev_mark(free_i,pid);}
  return h;}
}
/* v10.322: at this process's attach, a slot under its ID is an ended process's (Windows 98 gives an ended process's ID again, v10.230): its
 * handle ended with that process; the slot is forgotten (not closed: the value is not a handle of this process) */
static void dev_attach(DWORD pid) {int i; for(i=0;i<DEV_SLOTS;i++) if(dev_pid[i]==pid) {dev_h[i]=NULL;dev_ck[i]=0;dev_tid[i]=0;InterlockedExchange((LONG*)&dev_pid[i],0); /* .869 (U2-10): the process ID last */}}
static void dev_close(DWORD pid) {int i; for(i=0;i<DEV_SLOTS;i++) if(dev_pid[i]==pid) {if(dev_h[i]&&dev_h[i]!=INVALID_HANDLE_VALUE) CloseHandle(dev_h[i]); dev_h[i]=NULL;dev_ck[i]=0;dev_tid[i]=0;InterlockedExchange((LONG*)&dev_pid[i],0); /* .869 (U2-10): the process ID last */}}
/* .885 (VXDDFIX 11): 0x101 the next handle lookup temporary; 0x102 this process's slot closed (its next call makes its own handle again) */
DWORD VX_DD_test_dev(DWORD id) {if(id==0x101){lock_force_pid=GetCurrentProcessId();InterlockedExchange((LONG*)&lock_force_temp,1);return 1;}if(id==0x102){dev_close(GetCurrentProcessId());return 1;}if(id==0x103)return vx_dd_lock_later;return 0;}
static DWORD pal_pid;static LONG pal_tok; /* v10.140: process that attached the active palette; only it puts the desktop palette back when it exits */
static DWORD flip_pid;static LONG flip_tok; /* process that moved the display start away from the desktop; it resets it on exit */
/* Also exported by the Win16 DRV; verification compares the binary constants. */
const DWORD VXDDABI[]={sizeof(VMDAHAL_t),offsetof(VMDAHAL_t,cb32),offsetof(VMDAHAL_t,modes),
 sizeof(DDHALINFO),sizeof(DDHALMODEINFO2_t),sizeof(DDPIXELFORMAT),sizeof(vx2d_request)};
/* v10.230: Windows 98 gives a new process the ID of one that has just ended (Tunnel run twice: the same ID), and a slot can outlive its
 * process; the second process then found the first one's handle under its own ID, every DeviceIoControl failed and each Lock and Blt
 * answered DDERR_SURFACELOST until reboot. A failed call is tried once more on a new handle (v10.319: which replaces the slot's only when
 * it works; see ioctl). */
/* v10.234: the handle comes from this process's slot on every call (the shared device/device_pid pair could be overwritten by another
 * process between two lines); the Direct3D HAL uses this too (VX_DD_call) instead of opening and closing a handle per call. */
static DWORD stale_kept; /* .707: slot values found not to be this driver's handle: dropped, not closed */
/* .888 (CRITIQUE_R15A_887 R10-285): the threads whose last call ran in the VxD but answered short, one entry a thread (one word for all let
 * thread B's short reply hide thread A's, and A's later ordinary failure read A's old mark); each ioctl clears its own thread's entry first.
 * A table of thread IDs, not a TLS slot: the DLL's data is one segment for every process (vx_d3d_hal.c, cbm_*) */
static volatile LONG sh_tid[16],sh_n,sh_tok[16];static volatile DWORD sh_pid[16]; /* (sh_pid, sh_tok: the entry's process and its token, for its detach and for a killed one's) */
static void sh_clear_me(void) {if(sh_n){const LONG me=(LONG)GetCurrentThreadId();int k;for(k=0;k<16;k++)if(sh_tid[k]==me&&vx_cas(&sh_tid[k],0,me)==me)InterlockedDecrement((LONG*)&sh_n);}}
/* .888 (CRITIQUE_888B R10-298): the table full: the entries of ended processes given back (a program ended by TerminateProcess has no
 * detach: End Task on a hung game, a crash), then one more try */
static void sh_mark(void) {const LONG me=(LONG)GetCurrentThreadId();int k,pass;
 for(pass=0;pass<2;pass++){
  for(k=0;k<16;k++)if(vx_cas(&sh_tid[k],-1,0)==0){sh_pid[k]=GetCurrentProcessId();sh_tok[k]=VX_D3D_proc_token();InterlockedIncrement((LONG*)&sh_n);InterlockedExchange((LONG*)&sh_tid[k],me);return;} /* .900A (R10-389): claimed with -1, the process and token written, then the thread ID published (a reclaim read the previous owner's) */
  if(!pass)for(k=0;k<16;k++){const LONG t=sh_tid[k];if(t&&t!=-1&&pid_dead_t(sh_pid[k],sh_tok[k])&&vx_cas(&sh_tid[k],0,t)==t)InterlockedDecrement((LONG*)&sh_n);}}}
/* .888 (fresh review of R10-285): a thread or process that ends with its mark unread gives the entry back (a thread's detach; a process's
 * detach for its threads ended without one: ExitProcess, TerminateThread); else 16 such ends filled the table for good */
static void sh_proc_gone(void) {const DWORD me=GetCurrentProcessId();int k;if(sh_n)for(k=0;k<16;k++){const LONG t=sh_tid[k];if(t&&t!=-1&&sh_pid[k]==me&&vx_cas(&sh_tid[k],0,t)==t)InterlockedDecrement((LONG*)&sh_n);}} /* .900A (R10-389): a claim in progress (-1) skipped */ /* (16 threads at once with a short reply unread: the 17th is not marked: it is not replayed, as before .875) */
static int ioctl(DWORD code,const void *in,DWORD n,void *out,DWORD z) {
 DWORD got=0,pid=GetCurrentProcessId();int temp;HANDLE h;BOOL ok;
 /* v10.58n: the DLL may sit in the shared arena (one copy for DDHELP and every application),
  * but file handles are per process. */
 BOOL called;
 sh_clear_me(); /* .888 (R10-285): this thread's earlier mark goes with a new call */
 h=dev_for_t(pid,&temp);
 called=h!=INVALID_HANDLE_VALUE&&DeviceIoControl(h,code,(void*)in,n,out,z,&got,NULL);ok=called&&got==z;
 {const DWORD e1=GetLastError(); /* .900A (R10-390): the refusal's error, before CloseHandle replaces it */
 if(temp) CloseHandle(h); /* (.855, REVIEW_853B 47f: a Lock's access begin never goes on a temporary handle: access_begin answers SKIP for one since .851) */
 if(ok) return 1;
 /* v10.367 (audit): the VxD ran the control and answered (a short reply): it is not sent again on a new handle (a ROP, a blit or a packet
  * would run twice); only a call DeviceIoControl refused is tried on a new handle */
 if(called){last_ioctl_error=0x20000UL|got;sh_mark();return 0;} /* .875 (CRITIQUE_R10_872 R10-62): ran, a short reply (VX_DD_short) */
 /* v10.319 (audit H3): the call again on a new handle, the slot's kept until the new one works: when it does, the slot's was not this
  * process's (v10.230) and the new one takes its place; when it fails too, the call itself failed, the new handle is closed and the
  * slot's stays (it was dropped and a handle leaked at every failing call, a refused control code for one) */
 if(h==INVALID_HANDLE_VALUE||temp){last_ioctl_error=e1|(h==INVALID_HANDLE_VALUE?0x10000UL:0);return 0;}}
 got=0;h=CreateFileA("\\\\.\\VX85598",0,0,NULL,OPEN_EXISTING,0,NULL);
 if(h==INVALID_HANDLE_VALUE){last_ioctl_error=GetLastError()|0x10000UL;return 0;}
 {const BOOL called2=DeviceIoControl(h,code,(void*)in,n,out,z,&got,NULL);ok=called2&&got==z; /* .880 (R10-131): ran and answered short on the retry: recorded as the first try records it (not as GetLastError) */
  if(!ok){if(called2){last_ioctl_error=0x20000UL|got;sh_mark();}else last_ioctl_error=GetLastError();CloseHandle(h);return 0;}}
 if(code!=0x85500028UL&&lock_wanted_l(pid))lock_on(h); /* .873 (CRITIQUE_R10_869_U2 R10-25): the table read under its lock (lock_wanted_l); never across the DeviceIoControl */ /* v10.435: the new handle holds the lock too before the old one's close drops its hold */
 /* v10.322 (review: five retries, six opens and no close): the slot's handle is this process's own (a slot left under this ID by an ended
  * process is forgotten when this process attaches, dev_attach), so it is closed as the new one takes its place */
 /* .707 (board, T700, T702, T706: VXNOSYNC run after 3DMark lost its log after its first line, though every pass ran): the slot can hold
  * an ended process's value under a reused ID (DirectDraw calls the HAL in a process this DLL was never attached to, so dev_attach did
  * not forget it). In this process that number may be one of the program's own handles (VXNOSYNC's log file), and closing it broke the
  * program. The old value is closed only when it answers the VxD's identity query (0xFFFFFE50: 'VXD3') as our device: then it is a
  * handle to this driver (v10.322's rule: no handle leaked a retry); anything else is dropped, never closed. */
 {int i;for(i=0;i<DEV_SLOTS;i++)if(dev_pid[i]==pid){HANDLE old=dev_h[i];dev_h[i]=h;
   /* .725 (review of .723): the identity query went to whatever the old number is now; if this program opened another driver's device
    * under it, that driver got our request. VXDDRAW.DLL's data is shared, so nothing tells this process's own handles apart: the old
    * value is never closed. A retry in a live process leaves its old handle open until the process ends (closed then by Windows), the
    * cheaper error than closing a handle that is not ours */
   {const int mine=dev_mine_env(i); /* .818 (F9): this process's own number (its cookie): closed now; an ended one's never; .851 (38k): the cookie, not the thread shortcut */
    dev_mark(i,pid);
    if(old&&old!=INVALID_HANDLE_VALUE&&old!=h){if(mine)CloseHandle(old);else stale_kept++;}}
   reopened++;return 1;}}
 CloseHandle(h);return 1; /* the slot went meanwhile: not kept */
}
int VX_DD_call(DWORD code,const void *in,DWORD n,void *out,DWORD z) {return ioctl(code,in,n,out,z);}
/* .875 (R10-62): whether this thread's last failed VX_DD_call ran in the VxD (a short reply) rather than being refused: asked once, cleared */
int VX_DD_short(void) {const LONG me=(LONG)GetCurrentThreadId();int k;if(!sh_n)return 0;for(k=0;k<16;k++)if(sh_tid[k]==me&&vx_cas(&sh_tid[k],0,me)==me){InterlockedDecrement((LONG*)&sh_n);return 1;}return 0;} /* .888 (R10-285) */
/* v10.229: access_why: the VxD's answer, or 80000000 | the DeviceIoControl error << 8 | 1 (handle missing: 2) when the call failed;
 * Lock and Unlock failures log it (C:\VXD3D.LOG, HAL event ring) in place of the surface address */
static DWORD access_why;
static DWORD access(DWORD action) {
 DWORD rc=VX2D_LOST;
 if(!ioctl(VX_IOCTL_2D_ACCESS,&action,4,&rc,4)) {access_why=0x80000000UL|((last_ioctl_error&0xFFFFUL)<<8)|((last_ioctl_error&0x10000UL)?2UL:1UL); return VX2D_LOST;}
 access_why=rc; return rc;
}
/* v10.295: the same wait, naming a depth surface's memory: the VxD stops trusting its Coarse Z records (vx_native3d_hw.c) */
static DWORD access_z(DWORD action,LPDDRAWI_DDRAWSURFACE_LCL s) {
 vx3dn_surface d;DWORD in[3],rc=VX2D_LOST;
 if(!s||!(s->ddsCaps.dwCaps&DDSCAPS_ZBUFFER)||!VX_D3D_surface(s,&d))return access(action);
 in[0]=action;in[1]=d.offset;in[2]=VX3DN_CZ_FORMAT(d.format)?VX3DN_CZ_END(&d):d.offset+d.pitch*d.height;
 if(!ioctl(VX_IOCTL_2D_ACCESS,in,12,&rc,4)) {access_why=0x80000000UL|((last_ioctl_error&0xFFFFUL)<<8)|((last_ioctl_error&0x10000UL)?2UL:1UL); return VX2D_LOST;}
 access_why=rc; return rc;
}
/* DirectDraw carries DriverInit's shared context in dwReserved3 (DX5+).
 * A callback may run in a process whose private DLL data was never initialized. */
static int vx_bind_hal(LPDDRAWI_DIRECTDRAW_GBL dd) {
 VMDAHAL_t *p;
 if(dd && dd->dwReserved3>=0x80000000UL) {
  p=(VMDAHAL_t*)dd->dwReserved3;
  if(p->dwSize!=sizeof(*p)) return 0;
  hal=p;
 }
 return hal&&hal->pFBHDA32;
}
static int format(const DDPIXELFORMAT *f,DWORD bpp) {
 if(bpp==8) return f->dwRGBBitCount==8&&f->dwFlags==(DDPF_RGB|DDPF_PALETTEINDEXED8)&&!f->dwRGBAlphaBitMask; /* v10.71 */
 return (bpp==16||bpp==32)&&f->dwRGBBitCount==bpp&&f->dwFlags==DDPF_RGB&&
  f->dwRBitMask==(bpp==16?0xF800UL:0xFF0000UL)&&
  f->dwGBitMask==(bpp==16?0x7E0UL:0xFF00UL)&&
  f->dwBBitMask==(bpp==16?0x1FUL:0xFFUL)&&!f->dwRGBAlphaBitMask;
}
extern void VX_D3D_trace2(DWORD cb,DWORD hr,DWORD why,DWORD a,DWORD b,DWORD c); /* v10.422 */
static int describe(LPDDRAWI_DDRAWSURFACE_LCL s,vx2d_surface *out) {
 LPDDRAWI_DDRAWSURFACE_GBL g; DWORD offset,limit,bytes;
 if(!s||!hal||!hal->pFBHDA32) return 0;
 g=s->lpGbl;
 if(!g||!(s->ddsCaps.dwCaps&DDSCAPS_VIDEOMEMORY)||s->ddsCaps.dwCaps&(DDSCAPS_SYSTEMMEMORY|DDSCAPS_NONLOCALVIDMEM|DDSCAPS_OVERLAY|DDSCAPS_ZBUFFER)) return 0;
 /* v10.304 (review: a Blt from a video-memory texture to a plain surface was NOTHANDLED, DirectDraw's own code): a texture in the desktop's
  * pixel format (checked below) whose rows are a multiple of 16 bytes (the 2D engine's pitch unit; the sampler's rows are width x bytes,
  * so narrow textures stay with DirectDraw) is a 2D surface like any other (ACCEL_D3D_TEXBLT) */
 if((s->ddsCaps.dwCaps&DDSCAPS_TEXTURE)&&(g->lPitch&15)) return 0; /* v10.309 (review): DirectDraw sets no HASPIXELFORMAT on a surface in the
  * primary's own format, the textures this is for (v10.304 required it, so it never ran); other formats carry it and are refused below */
 if(s->dwFlags&DDRAWISURF_INVALID) return 0;
 if((s->dwFlags&DDRAWISURF_HASPIXELFORMAT)&&!format(&g->ddpfSurface,hal->pFBHDA32->bpp)) return 0;
 if(g->fpVidMem<hal->vramLinear||g->lPitch<=0) return 0;
 offset=g->fpVidMem-hal->vramLinear; limit=hal->vramSize;
 {DWORD pitch=(DWORD)g->lPitch,w=g->wWidth,h=g->wHeight;
  /* v10.422 (v10.423; board v10.422, WinTune GL -> D3D -> GL: every present of the second GL run refused by the VxD, check 0x14, and done on the CPU,
   * 32 ms a swap and banded): a primary made before another DirectDraw object changed the mode and changed it back keeps the size it
   * was given; the primary is the display, so its rows are the display's (the values the VxD checks a descriptor at offset 0 against).
   * The first disagreement is logged (cb 98: the record's pitch, width << 16 | height, the display's pitch, width << 16 | height). */
  if((s->ddsCaps.dwCaps&DDSCAPS_PRIMARYSURFACE)&&!offset&&hal->pFBHDA32->pitch&&hal->pFBHDA32->width&&hal->pFBHDA32->height&&
     (pitch!=hal->pFBHDA32->pitch||w!=hal->pFBHDA32->width||h!=hal->pFBHDA32->height)) {
   /* .552: trace2 takes six arguments. Put the old pitch in why so all
    * four geometry words fit its ABI (the old seven-argument call warned
    * and discarded the final word). */
   static int said;if(!said++)VX_D3D_trace2(98,0,pitch,w<<16|(h&0xFFFF),hal->pFBHDA32->pitch,hal->pFBHDA32->width<<16|(hal->pFBHDA32->height&0xFFFF));
   pitch=hal->pFBHDA32->pitch;w=hal->pFBHDA32->width;h=hal->pFBHDA32->height;
  }
 if(offset>=limit||!h||!w||pitch>0x3FF8UL||(pitch&15)||(offset&7)) return 0; /* v10.309 (review): 16-byte rows, as the VxD takes them (v10.277) */
 bytes=hal->pFBHDA32->bpp/8;
 if(((w*bytes>pitch||h*pitch>limit-offset))) return 0; /* .870 (SPD870, CRITIQUE_R9_868 S4): w > p / b exactly when w * b > p (w and h below 2^16, the pitch below 2^14: no wrap) */
 out->offset=offset; out->pitch=pitch; out->width=w; out->height=h;}
 return 1;
}
/* .737 (review audit #56): rect() removed (no caller) */
static DWORD result(DWORD rc,HRESULT *hr) {
 if(rc==VX2D_SKIP) return DDHAL_DRIVER_NOTHANDLED;
 *hr=rc==VX2D_DONE?DD_OK:DDERR_SURFACELOST;
 return DDHAL_DRIVER_HANDLED;
}
/* v10.58zb: CPU path for the same fill/copy request when the engine declines it (ACCEL_2D off, ACCEL_DDRAW off,
 * 3D busy, ...). A HAL that returns NOT HANDLED leaves DirectDraw to its own code, which cannot touch these video
 * surfaces (it failed with E_NOTIMPL), so the driver has to finish the blit itself. No CRT: plain loops.
 * v10.59: the same CPU path now also does what the engine cannot: stretching, mirroring and system-memory surfaces
 * (video <-> system, which DDCAPS_CANBLTSYSMEM promises). Stretch is point sampled at pixel centres. */
typedef struct {BYTE *p; DWORD pitch,w,h,off; int vram;} sview;
#include "vx_alpha.h"
#include "vx_spd880.h" /* .885: the fifth speed word (S105) */
extern volatile uint32_t vx_d3d_rs_epoch; /* .885: a surface callback bumps it (S115's rs_resync skip reads it; S114, which it was made for, gone .888); .891: renamed from vx_d3d_tpl_epoch */
#define RS_BUMP() (vx_d3d_rs_epoch++) /* .891: a Lock, Unlock or Blt (a windowed Present): S115's skip looks at the runtime's array again */
typedef struct {sview d,s; DWORD op,flags,key,fg,bpp,alpha,rop; RECT dr,sr; int mirx,miry,alpha_on;} swq; /* review: rop, a ROP3 without a pattern (0: none) */
/* review: a ROP3 that reads no pattern, from its four (source, destination) bits (index S << 1 | D) */
static DWORD rop_sd(DWORD r,DWORD s,DWORD d) {DWORD v=0; if(r&1)v|=~s&~d; if(r&2)v|=~s&d; if(r&4)v|=s&~d; if(r&8)v|=s&d; return v;}
/* v10.368 (audit N14): a system-memory surface is one block (DirectDraw's allocation): its first and last bytes are probed, not every page of it
 * (IsBadReadPtr / IsBadWritePtr touch each page: about 512 for a 1024 x 1024 16-bit sprite sheet, on every Blt) */
static int sys_ok(const BYTE *p,DWORD n,int write) {
 if(!p||!n) return 0;
 return write?!IsBadWritePtr((void*)p,1)&&!IsBadWritePtr((void*)(p+n-1),1):!IsBadReadPtr(p,1)&&!IsBadReadPtr(p+n-1,1);
}
static int view(LPDDRAWI_DDRAWSURFACE_LCL s,sview *v) {
 LPDDRAWI_DDRAWSURFACE_GBL g; vx2d_surface vs; DWORD caps,by;
 if(!s||!hal||!hal->pFBHDA32) return 0;
 g=s->lpGbl; if(!g) return 0;
 caps=s->ddsCaps.dwCaps;
 if(caps&DDSCAPS_VIDEOMEMORY) {
  if(!describe(s,&vs)) return 0;
  v->p=(BYTE*)(hal->vramLinear+vs.offset); v->pitch=vs.pitch; v->w=vs.width; v->h=vs.height; v->off=vs.offset; v->vram=1;
  return 1;
 }
 if(!(caps&DDSCAPS_SYSTEMMEMORY)||(caps&(DDSCAPS_OVERLAY|DDSCAPS_ZBUFFER|DDSCAPS_TEXTURE|DDSCAPS_NONLOCALVIDMEM))) return 0;
 if(s->dwFlags&DDRAWISURF_INVALID) return 0;
 by=hal->pFBHDA32->bpp/8;
 if((s->dwFlags&DDRAWISURF_HASPIXELFORMAT)&&!format(&g->ddpfSurface,hal->pFBHDA32->bpp)) return 0;
 if(!g->fpVidMem||g->lPitch<=0||!g->wWidth||!g->wHeight||(DWORD)g->lPitch>0x7FFF0UL||((((DWORD)g->wWidth*by>(DWORD)g->lPitch||(unsigned __int64)g->wHeight*(DWORD)g->lPitch>0x40000000UL)))) return 0; /* .870 (SPD870, S4): by multiply (the height's product in 64 bits) */ /* v10.139 (review F18): pitch x height stays far below 4 GB */
 v->p=(BYTE*)g->fpVidMem; v->pitch=(DWORD)g->lPitch; v->w=g->wWidth; v->h=g->wHeight; v->off=0; v->vram=0;
 return sys_ok(v->p,v->pitch*(v->h-1)+v->w*by,0);
}
/* v10.70: CPU reads of the video memory run at 30 MB/s with dword code and at 61 MB/s with 64-bit MMX loads (VX2READ, VIA C7, write-combining
 * mapping); a cached mapping is faster but not coherent with the 2D engine, so reads stay uncached and use MMX. MMX is used in a callee and the
 * x87 stack is empty across calls, so the application's floating-point state is not touched; the routine ends with EMMS. */
static void rep_movsd(void *d,const void *s,unsigned long n);
#pragma aux rep_movsd = "cld" "rep movsd" parm [edi] [esi] [ecx] modify exact [edi esi ecx];
static void mmx_copy(void *d,const void *s,unsigned long blocks);
#pragma aux mmx_copy = 0x0F 0x6F 0x06 0x0F 0x6F 0x4E 0x08 0x0F 0x6F 0x56 0x10 0x0F 0x6F 0x5E 0x18 \
 0x0F 0x7F 0x07 0x0F 0x7F 0x4F 0x08 0x0F 0x7F 0x57 0x10 0x0F 0x7F 0x5F 0x18 \
 0x83 0xC6 0x20 0x83 0xC7 0x20 0x49 0x75 0xD9 0x0F 0x77 parm [edi] [esi] [ecx] modify exact [edi esi ecx];
static unsigned long cpuid_present(void);
#pragma aux cpuid_present = 0x9C 0x58 0x89 0xC1 0x35 0x00 0x00 0x20 0x00 0x50 0x9D 0x9C 0x58 0x31 0xC8 0x25 0x00 0x00 0x20 0x00 0x51 0x9D value [eax] modify exact [eax ecx];
static void cpuid_leaf1(unsigned long *out);
#pragma aux cpuid_leaf1 = 0x53 0xB8 0x01 0x00 0x00 0x00 0x0F 0xA2 0x89 0x06 0x89 0x5E 0x04 0x89 0x4E 0x08 0x89 0x56 0x0C 0x5B parm [esi] modify exact [eax ecx edx];
static int has_mmx(void) {
 static int known,ok;
 if(!known) {unsigned long r[4]; known=1; if(cpuid_present()) {cpuid_leaf1(r); ok=(r[3]>>23)&1;}}
 return ok;
}
/* copy n bytes forward (the caller walks backwards itself when it must); src_vram selects MMX for the reads */
static void fast_copy(BYTE *d,const BYTE *s,DWORD n,int src_vram) {
 if(src_vram&&n>=32&&has_mmx()) {DWORD b=n>>5; mmx_copy(d,s,b); d+=b<<5; s+=b<<5; n&=31;}
 if(n>=4) {DWORD q=n>>2; rep_movsd(d,s,q); d+=q<<2; s+=q<<2; n&=3;}
 while(n--) *d++=*s++;
}
/* one pixel of 1, 2 or 4 bytes (8bpp indices, 16bpp, 32bpp) */
#define PXL(p,i) (by==4?((DWORD*)(p))[i]:by==2?(DWORD)((WORD*)(p))[i]:(DWORD)((BYTE*)(p))[i])
#define PXS(p,i,v) do{if(by==4)((DWORD*)(p))[i]=(v);else if(by==2)((WORD*)(p))[i]=(WORD)(v);else((BYTE*)(p))[i]=(BYTE)(v);}while(0)
/* destination rectangle [x0,x1) x [y0,y1) inside q->dr */
static void sw_rect(const swq *q,LONG x0,LONG y0,LONG x1,LONG y1) {
 DWORD by=q->bpp/8,mask=q->bpp==8?0xFFUL:q->bpp==16?0xFFFFUL:0xFFFFFFFFUL,kmask=q->bpp==32?0x00FFFFFFUL:mask,key=q->key&kmask,fg=q->fg&mask; /* v10.139 (review F07): at 32bpp the engine compares keys without the top byte; so does the CPU path now */
 LONG dw=q->dr.right-q->dr.left,dh=q->dr.bottom-q->dr.top,sw=q->sr.right-q->sr.left,sh=q->sr.bottom-q->sr.top;
 LONG w=x1-x0,h=y1-y0,r,c; BYTE *d,*sp; DWORD sv,dv;const int dvn=(q->flags&VX2D_DST_KEY)||q->alpha_on||q->rop; /* .870 (S8) */
 if(w<=0||h<=0) return;
 if(q->op==VX2D_FILL) {
  for(r=0;r<h;r++) {
   d=q->d.p+(DWORD)(y0+r)*q->d.pitch+(DWORD)x0*by;
   if(q->rop) {for(c=0;c<w;c++) PXS(d,c,rop_sd(q->rop,0,PXL(d,c))&mask); continue;} /* review: BLACKNESS, WHITENESS, DSTINVERT */
   if(by==4) for(c=0;c<w;c++) ((DWORD*)d)[c]=fg; else if(by==2) for(c=0;c<w;c++) ((WORD*)d)[c]=(WORD)fg; else memset(d,(int)fg,(size_t)w);
  }
  return;
 }
 if(dw==sw&&dh==sh&&!q->mirx&&!q->miry) {
  /* 1:1 copy: walk backwards when source and destination are the same surface and the destination is later */
  LONG sx0=q->sr.left+(x0-q->dr.left),sy0=q->sr.top+(y0-q->dr.top),r0,r1,rs,c0,c1,cs; int back;
  back=q->s.p==q->d.p&&(sy0<y0||(sy0==y0&&sx0<x0));
  if(back) {r0=h-1; r1=-1; rs=-1; c0=w-1; c1=-1; cs=-1;} else {r0=0; r1=h; rs=1; c0=0; c1=w; cs=1;}
  for(r=r0;r!=r1;r+=rs) {
   d=q->d.p+(DWORD)(y0+r)*q->d.pitch+(DWORD)x0*by;
   sp=q->s.p+(DWORD)(sy0+r)*q->s.pitch+(DWORD)sx0*by;
   if(!q->alpha_on&&!q->rop&&!(q->flags&(VX2D_SRC_KEY|VX2D_DST_KEY))&&!back) {
    fast_copy(d,sp,(DWORD)w*by,q->s.vram); /* v10.70 */
    continue;
   }
   for(c=c0;c!=c1;c+=cs) {
    sv=PXL(sp,c);
    if(q->flags&VX2D_SRC_KEY) if((sv&kmask)==key) continue;
    if(dvn){dv=PXL(d,c);if((q->flags&VX2D_DST_KEY)&&(dv&kmask)!=key)continue;if(q->alpha_on)sv=vx_alpha_pixel2(sv,dv,q->alpha,q->bpp);if(q->rop)sv=rop_sd(q->rop,sv,dv)&mask;} /* .870 (CRITIQUE_R9_868 S8): the destination read once (uncached video memory); .872: SPD870 hard-coded (T870 flat, REVIEW_870A 81b) */
    PXS(d,c,sv);
   }
  }
  return;
 }
 {
  /* stretch and/or mirror: source index of destination pixel n is ((2n+1)*src)/(2*dst), counted from the far edge when mirrored.
   * The index advances without a division per pixel. */
  DWORD den_x=2UL*(DWORD)dw,den_y=2UL*(DWORD)dh,sqx=(2UL*(DWORD)sw)/den_x,srx=(2UL*(DWORD)sw)%den_x,sqy=(2UL*(DWORD)sh)/den_y,sry=(2UL*(DWORD)sh)%den_y;
  /* v10.285 (review): the starting numerators (2n+1)*src in 64 bits: a tall clipped stretch overflowed 32 bits (row 60001 of a 65535-row
   * source read as 27232); the per-pixel steps stay 32-bit (quotient and remainder below the denominators) */
  unsigned __int64 n64=(unsigned __int64)(2UL*(DWORD)(y0-q->dr.top)+1)*(DWORD)sh;
  DWORD yq=(DWORD)(n64/den_y),yr=(DWORD)(n64%den_y),xq,xr,sy,sx,xq0,xr0;
  n64=(unsigned __int64)(2UL*(DWORD)(x0-q->dr.left)+1)*(DWORD)sw; xq0=(DWORD)(n64/den_x); xr0=(DWORD)(n64%den_x); /* v10.367 (audit): the same for every row */
  for(r=0;r<h;r++) {
   sy=q->miry?(DWORD)sh-1-yq:yq;
   d=q->d.p+(DWORD)(y0+r)*q->d.pitch+(DWORD)x0*by;
   sp=q->s.p+(DWORD)(q->sr.top+(LONG)sy)*q->s.pitch+(DWORD)q->sr.left*by;
   xq=xq0; xr=xr0;
   for(c=0;c<w;c++) {
    sx=q->mirx?(DWORD)sw-1-xq:xq;
    sv=PXL(sp,sx);
    xq+=sqx; xr+=srx; if(xr>=den_x) {xr-=den_x; xq++;}
    if(q->flags&VX2D_SRC_KEY) if((sv&kmask)==key) continue;
    if(dvn){dv=PXL(d,c);if((q->flags&VX2D_DST_KEY)&&(dv&kmask)!=key)continue;if(q->alpha_on)sv=vx_alpha_pixel2(sv,dv,q->alpha,q->bpp);if(q->rop)sv=rop_sd(q->rop,sv,dv)&mask;} /* .870 (CRITIQUE_R9_868 S8): the destination read once (uncached video memory); .872: SPD870 hard-coded (T870 flat, REVIEW_870A 81b) */
    PXS(d,c,sv);
   }
   yq+=sqy; yr+=sry; if(yr>=den_y) {yr-=den_y; yq++;}
  }
 }
}
/* v10.368 (audits: a GlobalAlloc and GlobalFree each stretch): the staging block is kept for the next blit when it is 1 MB or less
 * (the process's own memory, as before; a larger one is freed after the blit) */
static int overlap(const swq *q);
/* v10.465 (review): the DLL's data is shared by every process (fixlink -shared) and a GlobalAlloc block is the allocating process's
 * own memory: one kept block let another process's stretched Blt write at an address of the first one's. Kept per process (8 slots,
 * by process id); a process without a slot gets a block for the one blit. */
#define STAGE_SLOTS 8
/* .659 (board, .654-.658: VXTLP's windowed Present, a stretched Blt done by the CPU through this block, faulted in every frame of a run (the
 * MMX copy cut off: the x87 tags left in use, the primary's cursor bracket left open) or wrote into the program's heap (D3D8 and KERNEL32
 * then faulted on its corrupted blocks): Windows 98 gives a new process an ended one's ID, and the slot kept under that ID (never given up
 * at the exit) handed the new process the old one's block address. A slot is now the process's by ID and token (VX_D3D_proc_token, new at
 * every attach), dropped (not freed: its memory went with its process) when the token differs, freed at the process's detach; a process
 * this DLL never attached in (token 1) gets a block for the one blit */
extern LONG VX_D3D_proc_token(void);
static HGLOBAL stage_hs[STAGE_SLOTS]; static DWORD stage_ns[STAGE_SLOTS],stage_pid[STAGE_SLOTS]; static LONG stage_tok[STAGE_SLOTS];
/* .851 (REVIEW_850B 38j): a slot in use by a blit (CAS 0 -> 1): a second thread of the process gets a block of its own (it freed the first's
 * block under it when it needed a larger one); and a free slot claimed by a CAS on its process field */
static volatile LONG stage_use[STAGE_SLOTS];
/* *slot: the slot used, -1 when the block is this blit's alone (no slot free); nothing but the slot's own entries is shared */
static BYTE *stage_get(DWORD n,int *slot) {
 DWORD pid=GetCurrentProcessId();int i,f=-1;HGLOBAL h;LONG tok=VX_D3D_proc_token();
 if(tok<2){*slot=-1;return (BYTE*)GlobalAlloc(GMEM_FIXED,n);} /* .659: no token: no kept block */
 /* .870 (CRITIQUE_R9_868 R9-8): claimed under the layout slots' table lock (lock-free, a slot found ended by OpenProcess was then taken
  * from the live process that claimed it meanwhile); ended processes looked for outside the lock, freed under it where owner and token
  * still match */
 lks_enter();
 for(i=0;i<STAGE_SLOTS;i++)if(stage_pid[i]==pid&&!TOK_SAME(stage_tok[i],tok)){stage_hs[i]=NULL;stage_ns[i]=0;stage_tok[i]=0;stage_pid[i]=0;} /* .659: an ended process's under this ID */
 for(i=0;i<STAGE_SLOTS;i++){if(stage_pid[i]==pid)break;if(f<0&&!stage_pid[i])f=i;}
 if(i==STAGE_SLOTS&&f<0){DWORD op[STAGE_SLOTS];LONG ot[STAGE_SLOTS];int k;
  for(k=0;k<STAGE_SLOTS;k++){op[k]=stage_pid[k];ot[k]=stage_tok[k];}
  lks_leave();
  for(k=0;k<STAGE_SLOTS;k++)if(op[k]&&!pid_dead_t(op[k],ot[k]))op[k]=0; /* (OpenProcess outside the lock) */
  lks_enter();
  for(k=0;k<STAGE_SLOTS&&f<0;k++)if(op[k]&&stage_pid[k]==op[k]&&stage_tok[k]==ot[k])f=k; /* a slot of a process that ended (its memory went with it) */
  for(i=0;i<STAGE_SLOTS;i++)if(stage_pid[i]==pid)break;} /* (this process's, claimed by another of its threads meanwhile) */
 if(i==STAGE_SLOTS){
  if(f<0){lks_leave();*slot=-1;return (BYTE*)GlobalAlloc(GMEM_FIXED,n);}
  i=f;stage_hs[i]=NULL;stage_ns[i]=0;stage_tok[i]=tok;stage_use[i]=1;stage_pid[i]=pid;lks_leave();} /* in use by this blit from the claim on */
 else{const int busy=vx_cas(&stage_use[i],1,0)!=0;lks_leave();if(busy){*slot=-1;return (BYTE*)GlobalAlloc(GMEM_FIXED,n);}} /* .875 (CRITIQUE_R10_872 R10-76): claimed under the lock (a slot freed between the leave and the claim was another process's by then) */
 *slot=i;
 if(!(stage_hs[i]&&stage_ns[i]>=n)){if(stage_hs[i]){GlobalFree(stage_hs[i]);stage_hs[i]=NULL;stage_ns[i]=0;}
  if((h=GlobalAlloc(GMEM_FIXED,n))!=NULL){stage_hs[i]=h;stage_ns[i]=n;}}
 if(!stage_hs[i]){InterlockedExchange((LONG*)&stage_use[i],0);*slot=-1;return NULL;} /* .862 (REVIEW_860F 67d): no memory: the slot released (it stayed taken for the process's life) */
 return (BYTE*)stage_hs[i];
}
static void stage_done(int slot,BYTE *buf) { /* the slot's block is kept when it is 1 MB or less */
 HGLOBAL h=NULL;
 if(slot<0){if(buf)GlobalFree((HGLOBAL)buf);return;}
 /* .875 (CRITIQUE_R10_872 R10-76): released under the table lock and only while the slot is still this process's (a slot given to another
  * process meanwhile was marked free under its blit); a large block freed after the lock is left */
 lks_enter();
 if(stage_pid[slot]==GetCurrentProcessId()&&TOK_SAME(stage_tok[slot],VX_D3D_proc_token())){
  if(stage_hs[slot]&&stage_ns[slot]>0x100000UL){h=stage_hs[slot];stage_hs[slot]=NULL;stage_ns[slot]=0;}
  InterlockedExchange((LONG*)&stage_use[slot],0);}
 lks_leave();
 if(h)GlobalFree(h);
}
static DWORD blt_nh_line,blt_sw;DWORD blt_sw_n; /* .671: blt_sw_n the CPU blits since the driver loaded (QueryPhases 433) */ /* v10.387: a slow Blt's path: the NOTHANDLED line, the CPU blits */
static HRESULT sw_blit_impl(LPDDHAL_BLTDATA p,const swq *q0,DWORD first,DWORD count);
static HRESULT sw_blit(LPDDHAL_BLTDATA p,const swq *q0,DWORD first,DWORD count) {blt_sw++;blt_sw_n++;return sw_blit_impl(p,q0,first,count);}
/* .657: the cursor bracket of a primary Lock (VX2D_access action 1) is ended only when the VxD did it (it answers VX2D_DONE; it skips it while
 * the engine is busy) and then always (vx855_2d.c: the skipped half of a pair left the cursor frozen for good). pa_gbl/pa_pid/pa_n: the
 * primary surfaces locked with the bracket open, by process (the DLL's data is shared); a process gone with one open is ended for it at
 * the next primary Lock or Unlock (pa_reap: OpenProcess no longer opens it) */
#define PA_N 16
static DWORD pa_gbl[PA_N],pa_pid[PA_N],pa_n[PA_N],pa_reaped;static LONG pa_tok[PA_N]; /* .659: and the process's token (an ID given again) */
static volatile LONG pa_live; /* .888 (CRITIQUE_R15B_888 S130): records in use, every process's (changed under the lock; read without it by pa_uncount) */
/* .869 (CRITIQUE_R8_866_U2 1, 9; the lock-free layout slots' four reviews): the table under the layout slots' table lock (lks_enter):
 * pa_count finds this process's record of the surface or claims a free one and counts the bracket; pa_uncount counts one down (1: the
 * caller ends the bracket); pa_take empties a record and gives its count (the caller ends that many, outside the lock). Lock-free, a found
 * record was counted twice (U2-1), and a failed 1 -> 0 put back a process ID over a new owner's (U2-9) */
static int pa_at_l(DWORD g) {const DWORD pid=GetCurrentProcessId();const LONG tok=VX_D3D_proc_token();int i;for(i=0;i<PA_N;i++)if(pa_n[i]&&pa_gbl[i]==g&&pa_pid[i]==pid&&TOK_SAME(pa_tok[i],tok))return i;return -1;}
static int pa_count(LPDDRAWI_DDRAWSURFACE_LCL s) {const DWORD g=(s&&s->lpGbl)?(DWORD)s->lpGbl:0;int i;if(!g)return 0;
 lks_enter();i=pa_at_l(g);
 if(i<0)for(i=0;i<PA_N;i++)if(!pa_n[i]){pa_gbl[i]=g;pa_pid[i]=GetCurrentProcessId();pa_tok[i]=VX_D3D_proc_token();pa_live++;break;}
 if(i<PA_N)pa_n[i]++;lks_leave();return i<PA_N;}
static int pa_uncount(LPDDRAWI_DDRAWSURFACE_LCL s) {const DWORD g=(s&&s->lpGbl)?(DWORD)s->lpGbl:0;int i;if(!g)return 0;
 if(!pa_live)return 0; /* .893: S130 won (T890, VX855: HW +0.20%, six rows faster): hard-coded; .888 (CRITIQUE_R15B_888 S130): no record anywhere, so none of this process's for this surface (its own Lock made it before this Unlock): no lock taken (every Unlock took it: vertex and index buffers every draw) */
 lks_enter();i=pa_at_l(g);if(i>=0&&!--pa_n[i]){pa_gbl[i]=0;pa_pid[i]=0;pa_live--;}lks_leave();return i>=0;}
static DWORD pa_take_l(int i) {const DWORD c=pa_n[i];if(c)pa_live--;pa_n[i]=0;pa_gbl[i]=0;pa_pid[i]=0;pa_reaped+=c;return c;} /* (under the lock) */
static DWORD pa_take(LPDDRAWI_DDRAWSURFACE_LCL s) {const DWORD g=(s&&s->lpGbl)?(DWORD)s->lpGbl:0;DWORD c=0;int i;if(!g)return 0;lks_enter();i=pa_at_l(g);if(i>=0)c=pa_take_l(i);lks_leave();return c;}
/* .737 (review audit #2), .851 (REVIEW_850B 38a): an ended process's records are only forgotten (its handle's close ended them in the
 * VxD, VX2D_access_close: an end sent from this handle closed a live program's bracket); this process's own, at its detach, are ended */
static void pa_reap(void) {
 int i;const DWORD me=GetCurrentProcessId();const LONG tok=VX_D3D_proc_token();DWORD other[PA_N];LONG otok[PA_N];int no=0;
 lks_enter();for(i=0;i<PA_N;i++)if(pa_n[i]){if(pa_pid[i]==me){if(!TOK_SAME(pa_tok[i],tok))(void)pa_take_l(i);}else{other[no]=pa_pid[i];otok[no]=pa_tok[i];no++;}} /* .659: an ended process's under this ID */
 lks_leave();
 for(i=0;i<no;i++){HANDLE h=OpenProcess(PROCESS_QUERY_INFORMATION,FALSE,other[i]);DWORD code=0;int k; /* (OpenProcess outside the lock) */
  if(h&&GetExitCodeProcess(h,&code)&&code==STILL_ACTIVE){CloseHandle(h);continue;}
  if(h)CloseHandle(h);
  lks_enter();for(k=0;k<PA_N;k++)if(pa_n[k]&&pa_pid[k]==other[i]&&pa_tok[k]==otok[i])(void)pa_take_l(k);lks_leave();} /* .869 (fresh review of .869, 3): owner and token (an ID given again to a new process locking the primary meanwhile) */
}
/* Keep a late surface loss distinct from a skipped cursor bracket. */
/* .851 (REVIEW_850B 38a): a begin only from this process's kept handle: on a temporary one (all 8 slots live) the handle's close ended it
 * at once, and the Lock ran with the cursor drawn: answered as a skipped begin */
static DWORD access_begin(void) {int t;HANDLE h=dev_for_t(GetCurrentProcessId(),&t);if(h==INVALID_HANDLE_VALUE){const DWORD r=access(0);return r==VX2D_LOST?VX2D_LOST:VX2D_SKIP;} /* .885 (CRITIQUE_884 R10-220): no handle is the temporary case (access opens one and closes it at once, ending the bracket before the CPU's work): the wait alone and SKIP */if(t){DWORD r;CloseHandle(h);r=access(0);return r==VX2D_LOST?VX2D_LOST:VX2D_SKIP;}return access(1);} /* .857 (REVIEW_854C an outside review C02-2, 856A): with a temporary handle the bracket is skipped (it could not be closed through it), not the engine wait and the loss test: access(0) */
static DWORD pa_begin(void) {pa_reap();return access_begin();}
static void pa_end(int begun) {if(begun)(void)access(2);}
static HRESULT sw_blit_impl(LPDDHAL_BLTDATA p,const swq *q0,DWORD first,DWORD count) {
 DWORD i; swq w=*q0; const swq *q=&w; int prim=(w.d.vram&&!w.d.off)||(w.op==VX2D_COPY&&w.s.vram&&!w.s.off),staged=0,must,sslot=-1,begun;BYTE *sbuf=NULL;
 int scaled=w.sr.right-w.sr.left!=w.dr.right-w.dr.left||w.sr.bottom-w.sr.top!=w.dr.bottom-w.dr.top||w.mirx||w.miry;
 /* v10.368 (audit N6): a source that overlaps the destination is read whole first when the blit is not a plain 1:1 copy of one
  * rectangle (sw_rect walks those backwards): a stretch or mirror, or several clip rectangles, would read pixels already written */
 must=w.op==VX2D_COPY&&overlap(&w)&&(scaled||count-first>1);
 begun=0;
 if(prim) {
  DWORD status=pa_begin();
  if(status==VX2D_LOST)return DDERR_SURFACELOST;
  begun=(status==VX2D_DONE);
 }
 /* v10.59: video memory reads cost ~30 MB/s and a stretch reads each source pixel several times: read the source rectangle once
  * (sequentially) into system memory and stretch from there. */
 if(w.op==VX2D_COPY&&(must||(w.s.vram&&scaled))) {
  DWORD by=w.bpp/8,rw=(DWORD)(w.sr.right-w.sr.left),rh=(DWORD)(w.sr.bottom-w.sr.top),y;BYTE *buf;
  if(rw&&rh&&by&&rw<=0x800000UL/by/rh&&(buf=stage_get(rw*by*rh,&sslot))!=NULL) { /* v10.330 (review #52): the size checked by division (the product could wrap) */
   for(y=0;y<rh;y++) {
    BYTE *sp=w.s.p+(DWORD)(w.sr.top+(LONG)y)*w.s.pitch+(DWORD)w.sr.left*by;
    fast_copy(buf+y*rw*by,sp,rw*by,w.s.vram); /* v10.70: MMX reads of the video memory */
   }
   w.s.p=buf; w.s.pitch=rw*by; w.s.vram=0; w.sr.right-=w.sr.left; w.sr.left=0; w.sr.bottom-=w.sr.top; w.sr.top=0; staged=1; sbuf=buf;
  }
 }
 if(must&&!staged) {pa_end(begun); return DDERR_OUTOFMEMORY;}
 for(i=first;i<count;i++) {
  if(p->IsClipped) sw_rect(q,p->prDestRects[i].left,p->prDestRects[i].top,p->prDestRects[i].right,p->prDestRects[i].bottom);
  else sw_rect(q,p->rDest.left,p->rDest.top,p->rDest.right,p->rDest.bottom);
 }
 if(staged) stage_done(sslot,sbuf);
 pa_end(begun);
 return DD_OK;
}
#define nh(line) (blt_nh_line=(line),DDHAL_DRIVER_NOTHANDLED)
static int overlap(const swq *q) { /* source and destination rectangles of one surface intersect */
 return q->s.p==q->d.p&&q->sr.left<q->dr.right&&q->dr.left<q->sr.right&&q->sr.top<q->dr.bottom&&q->dr.top<q->sr.bottom;
}
static int rectv(const RECT *r,const sview *s) {
 return r->left>=0&&r->top>=0&&r->right>r->left&&r->bottom>r->top&&(DWORD)r->right<=s->w&&(DWORD)r->bottom<=s->h;
}
static int rop_us(DWORD r) {int i; for(i=0;i<8;i++) if(((r>>i)&1)!=((r>>(i^2))&1)) return 1; return 0;}
static int rop_up(DWORD r) {int i; for(i=0;i<8;i++) if(((r>>i)&1)!=((r>>(i^4))&1)) return 1; return 0;}
/* v10.146: what the last keyed blit was handed (VX2DKEY reads it through GetProcAddress): [0] count, [1] dwFlags, [2] destination LCL dwFlags, [3]/[4] its ddckCKDestBlt,
 * [5]/[6] its ddckCKSrcBlt, [7]/[8] bltFX.ddckDestColorkey, [9]/[10] bltFX.ddckSrcColorkey, [11] the key used, [12] destination LCL address, [13] source LCL address,
 * [14]/[15] the source LCL's ddckCKSrcBlt */
DWORD VXDBGKEY[24];
/* .737 (review audit #17): vx_heap_round (ACCEL_HEAP_ALIGN 0: blocks not rounded, a DXT spread copy overran) removed: always rounded */
/* v10.333 (VXPROBE ovkey, review #157): the overlay colour keys applications hand the HAL, kept only while VXOVKEYON is nonzero (VXPROBE
 * sets it through GetProcAddress; off by default). VXOVKEY[0] the count; entry k (k = count - 1 mod 16) at 1 + 6k: kind (1 UpdateOverlay
 * DDOVER_KEYDESTOVERRIDE, 2 UpdateOverlay DDOVER_KEYDEST (the surface's key), 3 SetColorKey DDCKEY_DESTOVERLAY, 4 UpdateOverlay source key),
 * the call's flags, the key's low and high values, the HAL's answer (ddRVal), the process id */
DWORD VXOVKEY[1+16*6],VXOVKEYON;
static void ovkey_note(DWORD kind,DWORD flags,const DDCOLORKEY *k,HRESULT hr) {
 DWORD *e;
 if(!VXOVKEYON||!k)return;
 e=VXOVKEY+1+(VXOVKEY[0]%16)*6;e[0]=kind;e[1]=flags;e[2]=k->dwColorSpaceLowValue;e[3]=k->dwColorSpaceHighValue;e[4]=(DWORD)hr;e[5]=GetCurrentProcessId();VXOVKEY[0]++;
}
DWORD VXDBGKEYON; /* v10.148: the record is kept only while this is nonzero (VX2DKEY sets it through GetProcAddress); off by default */ /* v10.147: [16] bltFX.dwSize, [17]/[18] destination LCL ddckCKDestOverlay, [19]/[20] source LCL dwFlags / ddckCKSrcOverlay low, [21] bltFX.dwDDFX */
/* v10.169: blits into a video-memory texture (DirectX 7 texture loads: system-memory copy -> video texture, colour fills). Textures are 32-bit
 * whatever the desktop depth, outside the 2D engine's surfaces, and DirectDraw's own code cannot reach video memory (E_NOTIMPL), so the CPU path
 * does them with 4-byte pixels. A source is a video texture or any 32-bit system-memory surface of the same pixel layout. */
static int tex_view(LPDDRAWI_DDRAWSURFACE_LCL s,sview *v,int dest,uint32_t *raw) {
 LPDDRAWI_DDRAWSURFACE_GBL g; vx3dn_surface d; uint32_t f,by; const DDPIXELFORMAT *pf;
 if(!s||!(g=s->lpGbl)||(s->dwFlags&DDRAWISURF_INVALID)) return 0;
 pf=(s->dwFlags&DDRAWISURF_HASPIXELFORMAT)?&g->ddpfSurface:&hal->ddpf;
 if(!VX_D3D_format(pf,&f)||!VX_D3D_texture_format(f)) return 0;
 *raw=f;by=VX_D3D_format_bytes(f);
 if(s->ddsCaps.dwCaps&DDSCAPS_VIDEOMEMORY) {
  if(!(s->ddsCaps.dwCaps&DDSCAPS_TEXTURE)||!VX_D3D_surface(s,&d)) return 0;
  v->p=(BYTE*)(hal->vramLinear+d.offset); v->pitch=d.pitch; v->w=d.width; v->h=d.height; v->off=d.offset; v->vram=1; return 1;
 }
 if(dest||!(s->ddsCaps.dwCaps&DDSCAPS_SYSTEMMEMORY)) return 0;
 if(!g->fpVidMem||g->lPitch<=0||!g->wWidth||!g->wHeight||(DWORD)g->lPitch>0x7FFF0UL||((((DWORD)g->wWidth*by>(DWORD)g->lPitch||(unsigned __int64)g->wHeight*(DWORD)g->lPitch>0x40000000UL)))) return 0; /* .870 (SPD870, S4): by multiply (the height's product in 64 bits) */
 v->p=(BYTE*)g->fpVidMem; v->pitch=(DWORD)g->lPitch; v->w=g->wWidth; v->h=g->wHeight; v->off=0; v->vram=0;
 return sys_ok(v->p,v->pitch*(v->h-1)+v->w*by,0);
}
/* v10.200: the sampler steps rows at least 32 bytes apart. A DXT surface is written as packed block rows (its lPitch is the linear size),
 * so block rows narrower than 32 bytes (DXT1 up to 8 wide, DXT3/5 up to 4 wide) are spread out to 32 bytes on Unlock and Blt and packed
 * again on Lock; dwReserved1 (the driver's) marks a spread surface. The block is allocated at the spread size.
 * .810 (review of .809, first audit #4): the mark is the PACKED state now (VX_PACKED, set by the first Lock, cleared when the last Unlock
 * spreads the rows again): every other writer leaves the rows spread (a TEXBLT, which never set the old mark, so the next Lock read the
 * spread rows as packed and its Unlock spread them a second time; a Blt), and a surface with no mark is spread. A lower level of a
 * marked chain (its own memory the CPU's packed copy, the sampler's copy in the chain's block) is never packed or spread in place. */
#define VX_PACKED 0x4B435056UL
static int dxt_rows(LPDDRAWI_DDRAWSURFACE_LCL s,DWORD *packed,DWORD *padded,DWORD *rows) {
 LPDDRAWI_DDRAWSURFACE_GBL g;uint32_t f;
 if(!s||!(g=s->lpGbl)||!g->fpVidMem||!(s->ddsCaps.dwCaps&DDSCAPS_TEXTURE)||!(s->ddsCaps.dwCaps&DDSCAPS_VIDEOMEMORY)||!(s->dwFlags&DDRAWISURF_HASPIXELFORMAT)||
    !VX_D3D_format(&g->ddpfSurface,&f)||!VX_RAW_IS_DXT(f))return 0;
 *packed=VX_D3D_texture_packed(f,g->wWidth);*padded=VX_D3D_texture_pitch(f,g->wWidth);*rows=VX_D3D_texture_rows(f,g->wHeight);
 return *packed<*padded&&*rows>1;
}
/* v10.310 (board, VXDX7 v2.79): the sampler finds a DXT chain's levels itself, each right after the one before at its row size (rows at
 * least 32 bytes) times its block rows, from level 0, whatever the level offsets sent (block 10030000): with every level in its own
 * 256-byte-aligned block, levels 2 and 3 of a 32x32 DXT1 chain were read from level 1's unused bytes (painted magenta and dark green there:
 * +280 and +2C0 from level 0, the 32-byte row rule; packed by linear sizes level 3 would have been at +2A0). So a DXT chain's top level is
 * given a block that holds every level that way (CreateSurface, ACCEL_D3D_DXTCHAIN), and each lower level, which keeps its own block as
 * the CPU's copy (packed, as written), is copied there spread to the sampler's rows on Unlock and Blt. The top level is spread in place,
 * as before. The level offsets the core sends stay those of the levels' own blocks (the sampler does not take them for DXT). */
static DWORD dxt_level_bytes(uint32_t f,DWORD w,DWORD h) {if(!w)w=1;if(!h)h=1;return VX_D3D_texture_pitch(f,w)*VX_D3D_texture_rows(f,h);}
static LPDDRAWI_DDRAWSURFACE_LCL dxt_chain_top(LPDDRAWI_DDRAWSURFACE_LCL s,DWORD *level) {
 DWORD n=0;
 while(s&&(s->ddsCaps.dwCaps&DDSCAPS_MIPMAP)&&s->lpAttachListFrom&&s->lpAttachListFrom->lpAttached&&n<16){s=s->lpAttachListFrom->lpAttached;n++;}
 if(!s||s->dwReserved1!=VX_DXTCHAIN)return 0;
 *level=n;return s;
}
/* .853 (REVIEW_852A 42d): a lower level of a chain that is not DXT, whose levels the heap put where the engine's level offsets cannot reach
 * (the chain is drawn from its top level's block, vx_d3d_hal.c): copied there, row for row (the same pitch), at Unlock and after a Blt
 * into it (wait: the engine's work finished first). 1: s is such a level (copied), 0: anything else. vx_dd_chain_copies counts the copies */
DWORD vx_dd_chain_copies;
static int chain_publish(LPDDRAWI_DDRAWSURFACE_LCL s,int wait) {
 extern uint32_t VX_D3D_chain_level(uint32_t,uint32_t,uint32_t,uint32_t);extern int VX_D3D_chain_moved(LPDDRAWI_DDRAWSURFACE_LCL,uint32_t *);
 extern int VX_D3D_dxt_chain_of(uint32_t,uint32_t *,uint32_t *,uint32_t *,uint32_t *,uint32_t *,uint32_t *);
 LPDDRAWI_DDRAWSURFACE_GBL g;uint32_t f,top=0,lv=0,w0=0,h0=0,raw=0,nm=0,w,h,off,all,bytes;DWORD n=0;LPDDRAWI_DDRAWSURFACE_LCL t;
 if(!s||!(g=s->lpGbl)||!g->fpVidMem||(s->ddsCaps.dwCaps&(DDSCAPS_TEXTURE|DDSCAPS_MIPMAP|DDSCAPS_VIDEOMEMORY))!=(DDSCAPS_TEXTURE|DDSCAPS_MIPMAP|DDSCAPS_VIDEOMEMORY)||
    !VX_D3D_format((s->dwFlags&DDRAWISURF_HASPIXELFORMAT)?&g->ddpfSurface:&hal->ddpf,&f)||VX_RAW_IS_DXT(f)||(DWORD)g->fpVidMem<hal->vramLinear)return 0; /* .856 (REVIEW_854C 53i): a surface in the desktop's own format has no HASPIXELFORMAT (its format is the desktop's): R5G6B5 on a 16-bit desktop, X8R8G8B8 on a 32-bit one were skipped */
 if((t=dxt_chain_top(s,&n))!=0&&n){ /* DirectX 7: through the attachments to the marked top level */
  if(!t->lpGbl||!t->lpGbl->fpVidMem||(DWORD)t->lpGbl->fpVidMem<hal->vramLinear||((t->dwFlags|s->dwFlags)&DDRAWISURF_INVALID)||!VX_D3D_chain_moved(t,&nm))return 1;
  top=(uint32_t)((DWORD)t->lpGbl->fpVidMem-hal->vramLinear);lv=n;w0=t->lpGbl->wWidth;h0=t->lpGbl->wHeight;raw=f;}
 else if(!VX_D3D_dxt_chain_of((uint32_t)((DWORD)g->fpVidMem-hal->vramLinear),&top,&lv,&w0,&h0,&raw,&nm)||raw!=f||VX_RAW_IS_DXT(raw))return 0; /* Direct3D 8: by its place (only a moved chain's levels are recorded) */
 else if(s->dwFlags&DDRAWISURF_INVALID)return 1; /* .856 (REVIEW_854C 53j): a chain level after a mode change: its block may be another surface's or the desktop now (no copy) */
 w=w0>>lv;h=h0>>lv;if(!w)w=1;if(!h)h=1;
 if(lv<1||lv>=nm||g->wWidth!=w||g->wHeight!=h||(uint32_t)g->lPitch!=VX_D3D_texture_pitch(f,w))return 1;
 off=VX_D3D_chain_level(f,w0,h0,lv);all=VX_D3D_chain_level(f,w0,h0,nm);bytes=(uint32_t)g->lPitch*h;
 if(off+bytes>all||top>hal->vramSize||all>hal->vramSize-top)return 1;
 if(wait&&access(0)==VX2D_LOST)return 1;
 memcpy((BYTE*)(hal->vramLinear+top)+off,(const void*)g->fpVidMem,bytes);vx_dd_chain_copies++;
 return 1;
}
/* 1: s is a lower level of a marked chain (copied to where the sampler reads it, never spread in place); 0: anything else */
static int dxt_publish(LPDDRAWI_DDRAWSURFACE_LCL s) {
 LPDDRAWI_DDRAWSURFACE_LCL t;LPDDRAWI_DDRAWSURFACE_GBL g,tg;DWORD n=0,k,off=0,a,b,rows,r,w,h;uint32_t f;BYTE *d;const BYTE *src;
 if(chain_publish(s,0))return 1; /* .853 (42d): a chain that is not DXT (at Unlock: the CPU's writes are done) */
 if(!s||!(g=s->lpGbl))return 0;
 if(!(t=dxt_chain_top(s,&n))||!n) { /* .803: a Direct3D 8 level (no way back to its top level through the surface): by its place in video memory (vx_d3d_hal.c) */
  extern int VX_D3D_dxt_chain_of(uint32_t,uint32_t *,uint32_t *,uint32_t *,uint32_t *,uint32_t *,uint32_t *);uint32_t top=0,lv=0,w0=0,h0=0,raw=0,nm=0;
  /* .810: a texture only (every Unlock comes here: a vertex buffer's searched the texture records for nothing) */
  if(!g->fpVidMem||(s->ddsCaps.dwCaps&(DDSCAPS_VIDEOMEMORY|DDSCAPS_TEXTURE))!=(DDSCAPS_VIDEOMEMORY|DDSCAPS_TEXTURE)||(DWORD)g->fpVidMem<hal->vramLinear||
     !(s->dwFlags&DDRAWISURF_HASPIXELFORMAT)||!VX_D3D_format(&g->ddpfSurface,&f)||!VX_RAW_IS_DXT(f)|| /* .830 (advisor O6): a DXT surface only, before the records are searched (as dxt_rows asks) */
     !VX_D3D_dxt_chain_of((uint32_t)((DWORD)g->fpVidMem-hal->vramLinear),&top,&lv,&w0,&h0,&raw,&nm))return 0;
  if(s->dwFlags&DDRAWISURF_INVALID)return 1; /* .856 (REVIEW_854C 53j): a chain level after a mode change: its block may be another surface's or the desktop now (no copy) */
  w=w0>>lv;h=h0>>lv;if(!w)w=1;if(!h)h=1;if(g->wWidth!=w||g->wHeight!=h||!VX_RAW_IS_DXT(raw)||lv>=nm)return 1;
  for(k=0;k<lv;k++)off+=dxt_level_bytes(raw,w0>>k,h0>>k);
  a=VX_D3D_texture_packed(raw,w);b=VX_D3D_texture_pitch(raw,w);rows=VX_D3D_texture_rows(raw,h);
  /* .843 (REVIEW_841K 9a B1): the copy only inside the chain's own block (every level's bytes from the top), and that inside video memory */
  {DWORD all=0;for(k=0;k<nm;k++)all+=dxt_level_bytes(raw,w0>>k,h0>>k);if(a>b||off+rows*b>all||(DWORD)top>hal->vramSize||all>hal->vramSize-(DWORD)top)return 1;}
  d=(BYTE*)(hal->vramLinear+top)+off;src=(const BYTE*)g->fpVidMem;
  if(a==b)memcpy(d,src,a*rows);else for(r=0;r<rows;r++){memcpy(d+r*b,src+r*a,a);memset(d+r*b+a,0,b-a);} /* .843 (REVIEW_841K 10e): the rows in one copy when the pitches are the same */
  return 1;
 }
 tg=t->lpGbl;if(!tg||!tg->fpVidMem||!g->fpVidMem||!VX_D3D_format(&tg->ddpfSurface,&f)||!VX_RAW_IS_DXT(f))return 1;
 /* .851 (REVIEW_850B 38i): the Direct3D 8 branch's three checks: neither surface lost (after Alt+Tab the marker still said chain), the
  * top inside video memory, and the copy inside the levels 0..n the chain's block holds */
 if((t->dwFlags|s->dwFlags)&DDRAWISURF_INVALID)return 1;
 w=tg->wWidth>>n;h=tg->wHeight>>n;if(!w)w=1;if(!h)h=1;if(g->wWidth!=w||g->wHeight!=h)return 1;
 for(k=0;k<n;k++)off+=dxt_level_bytes(f,tg->wWidth>>k,tg->wHeight>>k);
 a=VX_D3D_texture_packed(f,w);b=VX_D3D_texture_pitch(f,w);rows=VX_D3D_texture_rows(f,h);
 {const DWORD top=(DWORD)tg->fpVidMem-hal->vramLinear;DWORD all=0,m=0;LPDDRAWI_DDRAWSURFACE_LCL l=t;
  /* the chain's block: every level from the top, counted down its attachments (the review of .851: one level's bytes bounded nothing) */
  while(l&&m<16){all+=dxt_level_bytes(f,tg->wWidth>>m,tg->wHeight>>m);m++;if(!(l->lpAttachList&&l->lpAttachList->lpAttached&&(l->lpAttachList->lpAttached->ddsCaps.dwCaps&DDSCAPS_MIPMAP)))break;l=l->lpAttachList->lpAttached;}
  if((DWORD)tg->fpVidMem<hal->vramLinear||a>b||n>=m||off>all||rows*b>all-off||top>hal->vramSize||all>hal->vramSize-top)return 1;}
 d=(BYTE*)tg->fpVidMem+off;src=(const BYTE*)g->fpVidMem;
 if(a==b)memcpy(d,src,a*rows);else for(r=0;r<rows;r++){memcpy(d+r*b,src+r*a,a);memset(d+r*b+a,0,b-a);} /* .843 (10e) */
 return 1;
}
/* .810: 1 when s is a lower level of a marked chain (as dxt_publish finds it, without copying anything) */
static int dxt_level(LPDDRAWI_DDRAWSURFACE_LCL s) {
 DWORD n=0;LPDDRAWI_DDRAWSURFACE_GBL g;
 if(!s||!(g=s->lpGbl))return 0;
 if(dxt_chain_top(s,&n)&&n)return 1;
 {extern int VX_D3D_dxt_chain_of(uint32_t,uint32_t *,uint32_t *,uint32_t *,uint32_t *,uint32_t *,uint32_t *);uint32_t top=0,lv=0,w0=0,h0=0,raw=0,nm=0;
  return g->fpVidMem&&(s->ddsCaps.dwCaps&DDSCAPS_VIDEOMEMORY)&&(DWORD)g->fpVidMem>=hal->vramLinear&&VX_D3D_dxt_chain_of((uint32_t)((DWORD)g->fpVidMem-hal->vramLinear),&top,&lv,&w0,&h0,&raw,&nm);}
}
static void dxt_spread(LPDDRAWI_DDRAWSURFACE_LCL s) {
 DWORD a,b,n,r;BYTE *m;
 if(s&&s->lpGbl&&(s->dwFlags&DDRAWISURF_INVALID)){if(s->lpGbl->dwReserved1==VX_PACKED)s->lpGbl->dwReserved1=0;return;} /* .861 (REVIEW_860A 62m): a lost surface's memory may be another surface's now: nothing moved, the mark cleared (not in dxt_rows: lks_needs pairs Lock and Unlock by it) */
 if(dxt_publish(s))return; /* v10.310 */
 if(!dxt_rows(s,&a,&b,&n)||s->lpGbl->dwReserved1!=VX_PACKED)return; /* .810: spread unless marked packed */
 m=(BYTE*)s->lpGbl->fpVidMem;for(r=n;r-->1;){memmove(m+r*b,m+r*a,a);memset(m+r*b+a,0,b-a);}memset(m+a,0,b-a);
 s->lpGbl->dwReserved1=0;
}
static void dxt_pack(LPDDRAWI_DDRAWSURFACE_LCL s) {
 DWORD a,b,n,r;BYTE *m;
 if(s&&s->lpGbl&&(s->dwFlags&DDRAWISURF_INVALID)){if(s->lpGbl->dwReserved1==VX_PACKED)s->lpGbl->dwReserved1=0;return;} /* .861 (62m) */
 if(!dxt_rows(s,&a,&b,&n)||s->lpGbl->dwReserved1==VX_PACKED||dxt_level(s))return; /* .810 */
 m=(BYTE*)s->lpGbl->fpVidMem;for(r=1;r<n;r++)memmove(m+r*a,m+r*b,a);
 s->lpGbl->dwReserved1=VX_PACKED;
}
/* .883 (T882AB): S53 (a DISCARDCONTENTS Lock not packed) dumped: slower on the VX855 */
/* v10.245: a D24S8 depth buffer's stencil lives in its own plane after the Z words (vx_native3d.h VX3DN_SPLANE_*), as on XP; the engine
 * never looks at the Z words' low byte. A CPU lock still sees standard D24S8: Lock copies the plane into the low bytes, Unlock copies them
 * back (not after a read-only lock). A surface the OpenGL ICD reads and writes through the plane itself (VX_DD_StencilPlane) is left alone. */
#define VX_SPL_OWNED 0x4E4C5053UL /* the ICD handles the plane */
static int splane(LPDDRAWI_DDRAWSURFACE_LCL s,vx3dn_surface *d) {
 return s&&s->lpGbl&&(s->ddsCaps.dwCaps&DDSCAPS_ZBUFFER)&&VX_D3D_surface(s,d)&&d->format==VX3DN_D24S8;
}
/* v10.246: the plane is tiled (vx_native3d.h VX3DN_SPLANE_AT); 4 pixels from a multiple of 4 are one dword of a tile row */
static void splane_merge(LPDDRAWI_DDRAWSURFACE_LCL s) {
 vx3dn_surface d;DWORD x,y,sp;const BYTE *pl;BYTE *z;
 if(!splane(s,&d)||s->lpGbl->dwReserved1==VX_SPL_OWNED)return;
 pl=(const BYTE*)(hal->vramLinear+VX3DN_SPLANE_OFF(&d));z=(BYTE*)(hal->vramLinear+d.offset);sp=VX3DN_SPLANE_PITCH(d.width);
 for(y=0;y<d.height;y++){BYTE *r=z+y*d.pitch;
  for(x=0;x<d.width;x+=4){DWORD v=*(const DWORD*)(pl+VX3DN_SPLANE_AT(sp,x,y)),k;for(k=0;k<4&&x+k<d.width;k++)r[(x+k)*4]=(BYTE)(v>>(8*k));}}
}
static void splane_split(LPDDRAWI_DDRAWSURFACE_LCL s) {
 vx3dn_surface d;DWORD x,y,sp;BYTE *pl;const BYTE *z;
 if(!splane(s,&d)||s->lpGbl->dwReserved1==VX_SPL_OWNED)return;
 pl=(BYTE*)(hal->vramLinear+VX3DN_SPLANE_OFF(&d));z=(const BYTE*)(hal->vramLinear+d.offset);sp=VX3DN_SPLANE_PITCH(d.width);
 for(y=0;y<d.height;y++){const DWORD *r=(const DWORD*)(z+y*d.pitch);
  for(x=0;x<d.width;x+=4){DWORD v=0,k;for(k=0;k<4&&x+k<d.width;k++)v|=(r[x+k]&255UL)<<(8*k);*(DWORD*)(pl+VX3DN_SPLANE_AT(sp,x,y))=v;}}
}
/* v10.245: for VXGL.DLL: the stencil plane's offset and pitch; from then on the HAL's Lock and Unlock leave the surface's plane to the
 * caller. The argument is the application's IDirectDrawSurface interface, as VX_DD_Surface. */
DWORD WINAPI VX_DD_StencilPlane(void *surface,DWORD *offset,DWORD *pitch) {
 LPDDRAWI_DDRAWSURFACE_INT i=(LPDDRAWI_DDRAWSURFACE_INT)surface;vx3dn_surface d;
 if(!hal||!i||!offset||!pitch||IsBadReadPtr(i,sizeof(*i))||!i->lpLcl||IsBadReadPtr(i->lpLcl,sizeof(*i->lpLcl))||
    !i->lpLcl->lpGbl||IsBadReadPtr(i->lpLcl->lpGbl,sizeof(*i->lpLcl->lpGbl))||!splane(i->lpLcl,&d))return 0;
 i->lpLcl->lpGbl->dwReserved1=VX_SPL_OWNED;*offset=VX3DN_SPLANE_OFF(&d);*pitch=VX3DN_SPLANE_PITCH(d.width);return 1;
}
/* v10.199: a DXT texture load: the whole surface, same format and size, copied as its linear bytes (DXT sub-rectangles, fills, keys and
 * effects are refused) */
/* .837 (the advisor's MASTER_836D G6): DDBLT_PRESENTATION and DDBLT_LAST_PRESENTATION (DirectX 8 marks a Present's Blts with them; markers
 * only) in every Blt path's flag mask: the DXT, render-target and texture copies refused a Present into them (.820 added them to the main path) */
#define VX_DDBLT_PRES 0x30000000UL
/* .851 (REVIEW_850B 38b): the flags that only say how to wait, taken by every blit path (DDBLT_DONOTWAIT 0x08000000 was in the main mask
 * only: a DirectDraw 7 colour fill or texture copy with it went back to DirectDraw or answered UNSUPPORTED) */
#define VX_DDBLT_WAIT (DDBLT_WAIT|0x08000000UL|DDBLT_ASYNC|VX_DDBLT_PRES)
static int dxt_blit(LPDDHAL_BLTDATA p) {
 LPDDRAWI_DDRAWSURFACE_LCL d=p->lpDDDestSurface,s=p->lpDDSrcSurface;LPDDRAWI_DDRAWSURFACE_GBL dg,sg;uint32_t df,sf;DWORD bytes;vx3dn_surface dv;
 const DDPIXELFORMAT *dp,*sp;
 if(!d||!(dg=d->lpGbl)||!(d->dwFlags&DDRAWISURF_HASPIXELFORMAT))return 0;
 dp=&dg->ddpfSurface;if(!VX_D3D_format(dp,&df)||!VX_RAW_IS_DXT(df))return 0;
 if((d->dwFlags&DDRAWISURF_INVALID)||(s&&(s->dwFlags&DDRAWISURF_INVALID))){p->ddRVal=DDERR_SURFACELOST;return 1;} /* .880 (R10-100, R10-124): a lost destination or source answered as lost (the destination was refused as UNSUPPORTED by VX_D3D_surface; the source not tested) */
 p->ddRVal=DDERR_UNSUPPORTED;
 if(!s||!(sg=s->lpGbl)||!(s->dwFlags&DDRAWISURF_HASPIXELFORMAT)||(p->dwFlags&~(VX_DDBLT_WAIT|DDBLT_ROP))||((p->dwFlags&DDBLT_ROP)&&p->bltFX.dwROP!=SRCCOPY))return 1;
 sp=&sg->ddpfSurface;if(!VX_D3D_format(sp,&sf)||sf!=df||sg->wWidth!=dg->wWidth||sg->wHeight!=dg->wHeight||!VX_D3D_surface(d,&dv))return 1;
 if(p->rDest.left||p->rDest.top||(DWORD)p->rDest.right!=dg->wWidth||(DWORD)p->rDest.bottom!=dg->wHeight||
    p->rSrc.left||p->rSrc.top||(DWORD)p->rSrc.right!=sg->wWidth||(DWORD)p->rSrc.bottom!=sg->wHeight)return 1;
 /* v10.319 (audit H1): the clip list: none drawn (DD_OK, nothing touched), the whole surface (as unclipped), anything else refused (a DXT
  * copy is whole surfaces only); the whole surface was copied whatever the list held */
 if(p->IsClipped){if(!p->dwRectCnt){p->ddRVal=DD_OK;return 1;}
  if(p->dwRectCnt!=1||!p->prDestRects||p->prDestRects[0].left>0||p->prDestRects[0].top>0||p->prDestRects[0].right<(LONG)dg->wWidth||p->prDestRects[0].bottom<(LONG)dg->wHeight)return 1;}
 bytes=VX_D3D_texture_packed(df,dg->wWidth)*VX_D3D_texture_rows(df,dg->wHeight);
 /* v10.288 (review): a video-memory source may be spread itself (v10.200): its block rows are read at their spread pitch (as packed
  * bytes, only block row 0 was right) */
 {DWORD a=0,b=0,n=0,r;int spread=sg->dwReserved1!=VX_PACKED&&dxt_rows(s,&a,&b,&n)&&!dxt_level(s); /* .810: spread unless marked packed (a lower level of a chain: its packed copy) */
  if(!sg->fpVidMem||IsBadReadPtr((void*)sg->fpVidMem,spread?n*b:bytes))return 1;
  if(access(0)==VX2D_LOST){p->ddRVal=DDERR_SURFACELOST;return 1;}
  if(sg==dg){p->ddRVal=DD_OK;return 1;} /* .880 (R10-124): one GBL (DuplicateSurface's two LCLs share it): the same memory, nothing to copy (s==d missed it: a spread source copied onto itself at another pitch scrambled the texture) */
  if(spread)for(r=0;r<n;r++)memcpy((BYTE*)(hal->vramLinear+dv.offset)+r*a,(const BYTE*)sg->fpVidMem+r*b,a);
  else memcpy((BYTE*)(hal->vramLinear+dv.offset),(const void*)sg->fpVidMem,bytes);}
 dg->dwReserved1=VX_PACKED;dxt_spread(d); /* .810: written packed, spread now (a lower level stays the packed copy, published) */
 p->ddRVal=DD_OK;return 1;
}
/* v10.367 (board, GTA3: VXD3D.LOG cb=20 hr=80004001, destination a texture, source caps 1000601C = the 3D back buffer, DDBLT_ROP SRCCOPY,
 * hundreds a minute): a copy from a render target or the back buffer (video memory, not a texture) into a texture of the same format, as
 * Direct3D 8's CopyRects asks (its formats must match). The source is described as the 2D engine sees the display's surfaces; the copy is
 * the engine's screen-to-screen copy into the texture's offset and pitch (the CPU copy when the engine declines). Same size, no key or
 * mirror; anything else stays unsupported. Board-unproven: the texture's rows are the sampler's pitch, as for every texture copy. */
extern void VX_D3D_log(DWORD cb,DWORD hr,DWORD why,DWORD a,DWORD b,DWORD c);
DWORD vx_dd_rt_seen[4]; /* copies tried, last source and texture formats, copies taken */
static int rt_source(LPDDHAL_BLTDATA p,swq *w,uint32_t df) {
 LPDDRAWI_DDRAWSURFACE_LCL s=p->lpDDSrcSurface;uint32_t sf=0;
 if(!s||!s->lpGbl||!(s->ddsCaps.dwCaps&DDSCAPS_VIDEOMEMORY)||(s->ddsCaps.dwCaps&(DDSCAPS_TEXTURE|DDSCAPS_ZBUFFER|DDSCAPS_OVERLAY|DDSCAPS_NONLOCALVIDMEM)))return 0;
 if(!VX_D3D_format((s->dwFlags&DDRAWISURF_HASPIXELFORMAT)?&s->lpGbl->ddpfSurface:&hal->ddpf,&sf))return 0;
 vx_dd_rt_seen[0]++;vx_dd_rt_seen[1]=sf;vx_dd_rt_seen[2]=df;
 if(sf!=df||(sf!=VX3DN_XRGB8888&&sf!=VX3DN_RGB565)||VX_D3D_format_bytes(sf)*8!=hal->pFBHDA32->bpp){static int n;if(n++<4)VX_D3D_log(31,0x80004001UL,0x01,sf,df,hal->pFBHDA32->bpp);return 0;} /* C:\VXD3D.LOG cb=31: the formats that did not match */
 if((p->dwFlags&~(VX_DDBLT_WAIT|DDBLT_ROP))||((p->dwFlags&DDBLT_ROP)&&p->bltFX.dwROP!=SRCCOPY))return 0;
 if(!view(s,&w->s)||!w->s.vram||!rectv((RECT*)&p->rSrc,&w->s))return 0;
 if(p->rSrc.right-p->rSrc.left!=p->rDest.right-p->rDest.left||p->rSrc.bottom-p->rSrc.top!=p->rDest.bottom-p->rDest.top)return 0;
 w->sr=*(RECT*)&p->rSrc;w->op=VX2D_COPY;vx_dd_rt_seen[3]++;
 return 1;
}
extern uint32_t vx_d3d_rtnowait; /* v10.477 (vx_d3d_hal.c) */
DWORD vx_dd_blt_ans[3]; /* .885 (R10-221, VXDDFIX 12): Blts answered SURFACELOST for a lost texture, WASSTILLDRAWING for DONOTWAIT, NOTEARING copies started in the blank */
static DWORD tex_blit(LPDDHAL_BLTDATA p) {
 swq w; DWORD i,count,fx; RECT c; uint32_t df=0,sf=0;int rt=0;
 /* .885 (CRITIQUE_884 R10-221a): a lost texture (DDRAWISURF_INVALID) answers SURFACELOST, the answer DirectDraw's restore waits for (it was
  * UNSUPPORTED from tex_view) */
 /* (.894 R10-329: the lost test moved up into VXBlit_impl, before every path) */
 if(dxt_blit(p))return DDHAL_DRIVER_HANDLED;
 /* v10.456: the engine's draws into a render-target texture finished before the CPU copies. v10.477 (ACCEL_D3D_RTNOWAIT, default 1; 0 =
  * as before; board, GTA3 v10.476: the back buffer copied into a render-target texture every gameplay frame, 2.94 ms in the Blt, nearly all
  * of it this wait though the copy goes into XP's ring after the draws): not here: every path below orders itself after the draws: the
  * ring's copy by the ring, the 2D engine's by the VxD's wait before it (VX3D_busy), each CPU copy by its own access() before sw_blit */
 if(!vx_d3d_rtnowait&&(VX_D3D_rt_texture(p->lpDDDestSurface)||VX_D3D_rt_texture(p->lpDDSrcSurface))&&access(0)==VX2D_LOST){p->ddRVal=DDERR_SURFACELOST;return DDHAL_DRIVER_HANDLED;}
 memset(&w,0,sizeof(w));
 if(!tex_view(p->lpDDDestSurface,&w.d,1,&df)||!rectv((RECT*)&p->rDest,&w.d)) {p->ddRVal=DDERR_UNSUPPORTED; return DDHAL_DRIVER_HANDLED;}
 w.bpp=VX_D3D_format_bytes(df)*8; /* v10.172: 2- or 4-byte texels */
 w.dr=*(RECT*)&p->rDest;
 if(p->dwFlags&DDBLT_COLORFILL) {
  if((p->dwFlags&~(VX_DDBLT_WAIT|DDBLT_COLORFILL|DDBLT_DDFX))||((p->dwFlags&DDBLT_DDFX)&&p->bltFX.dwDDFX)) {p->ddRVal=DDERR_UNSUPPORTED; return DDHAL_DRIVER_HANDLED;} /* .851 (38b): an effect on a fill refused */
  w.op=VX2D_FILL; w.fg=p->bltFX.dwFillColor;
 } else {
  if((p->dwFlags&~(VX_DDBLT_WAIT|DDBLT_ROP|DDBLT_KEYSRC|DDBLT_KEYSRCOVERRIDE|DDBLT_DDFX))||((p->dwFlags&DDBLT_ROP)&&p->bltFX.dwROP!=SRCCOPY)) {p->ddRVal=DDERR_UNSUPPORTED; return DDHAL_DRIVER_HANDLED;}
  if(!tex_view(p->lpDDSrcSurface,&w.s,0,&sf)) {if(!rt_source(p,&w,df)) {p->ddRVal=DDERR_UNSUPPORTED; return DDHAL_DRIVER_HANDLED;} rt=1;} /* v10.367 */
  else if(sf!=df||!rectv((RECT*)&p->rSrc,&w.s)) {p->ddRVal=DDERR_UNSUPPORTED; return DDHAL_DRIVER_HANDLED;}
  if(!rt) {w.sr=*(RECT*)&p->rSrc; w.op=VX2D_COPY;}
  if(!rt&&(p->dwFlags&DDBLT_DDFX)) {
   fx=p->bltFX.dwDDFX;
   if(fx&~(DDBLTFX_ARITHSTRETCHY|DDBLTFX_MIRRORLEFTRIGHT|DDBLTFX_MIRRORUPDOWN|DDBLTFX_NOTEARING)) {p->ddRVal=DDERR_UNSUPPORTED; return DDHAL_DRIVER_HANDLED;}
   w.mirx=(fx&DDBLTFX_MIRRORLEFTRIGHT)!=0; w.miry=(fx&DDBLTFX_MIRRORUPDOWN)!=0;
  }
  if(!rt&&(p->dwFlags&(DDBLT_KEYSRC|DDBLT_KEYSRCOVERRIDE))) {
   DDCOLORKEY *k=(p->dwFlags&DDBLT_KEYSRCOVERRIDE)?&p->bltFX.ddckSrcColorkey:&p->lpDDSrcSurface->ddckCKSrcBlt;
   if(k->dwColorSpaceHighValue>k->dwColorSpaceLowValue) {p->ddRVal=DDERR_UNSUPPORTED; return DDHAL_DRIVER_HANDLED;} /* .894 (CRITIQUE_R16A_890 R10-330): high <= low is one key (a program that sets only low leaves high 0); only a range refused */
   w.flags|=VX2D_SRC_KEY; w.key=k->dwColorSpaceLowValue;
  }
  /* v10.368 (audit N6): an overlapping stretch or mirror is done from a staged copy of the source (sw_blit); it was refused */
 }
 count=p->IsClipped?p->dwRectCnt:1;
 if(count>4096||(p->IsClipped&&count&&!p->prDestRects)) {p->ddRVal=DDERR_INVALIDPARAMS; return DDHAL_DRIVER_HANDLED;}
 if(p->IsClipped) for(i=0;i<count;i++) {
  c=p->prDestRects[i];
  if(!rectv(&c,&w.d)||c.left<p->rDest.left||c.top<p->rDest.top||c.right>p->rDest.right||c.bottom>p->rDest.bottom) {p->ddRVal=DDERR_INVALIDPARAMS; return DDHAL_DRIVER_HANDLED;}
 }
 if(rt) { /* v10.367: the 2D engine's copy from the render target into the texture, a rectangle at a time; the CPU finishes what it declines */
  vx2d_request q;DWORD rc=VX2D_LOST;
  memset(&q,0,sizeof(q));q.cb=sizeof(q);q.abi=VX2D_ABI;q.flags=VX2D_DDRAW|VX2D_RT;q.bpp=w.bpp;q.op=VX2D_COPY;q.rop=0xCC; /* v10.453: VX2D_RT, the VxD may put it in its ring */
  q.dx=p->rDest.left;q.dy=p->rDest.top;q.width=p->rDest.right-p->rDest.left;q.height=p->rDest.bottom-p->rDest.top;
  q.dst.offset=w.d.off;q.dst.pitch=w.d.pitch;q.dst.width=w.d.w;q.dst.height=w.d.h;
  q.sx=p->rSrc.left;q.sy=p->rSrc.top;q.src.offset=w.s.off;q.src.pitch=w.s.pitch;q.src.width=w.s.w;q.src.height=w.s.h;
  for(i=0;i<count;i++) {
   if(p->IsClipped){c=p->prDestRects[i];q.flags|=VX2D_CLIP;q.left=c.left;q.top=c.top;q.right=c.right;q.bottom=c.bottom;}
   if(!ioctl(VX_IOCTL_2D_SUBMIT,&q,sizeof(q),&rc,4)){p->ddRVal=DDERR_SURFACELOST;return DDHAL_DRIVER_HANDLED;}
   if(rc==VX2D_SKIP)break;
   if(rc!=VX2D_DONE)return result(rc,&p->ddRVal);
  }
  if(i==count){p->ddRVal=DD_OK;return DDHAL_DRIVER_HANDLED;}
  if(access(0)==VX2D_LOST){p->ddRVal=DDERR_SURFACELOST;return DDHAL_DRIVER_HANDLED;}
  p->ddRVal=sw_blit(p,&w,i,count);return DDHAL_DRIVER_HANDLED; /* .677: sw_blit answers the HRESULT (the review of .673 made it one and left this test, which turned every success into DDERR_OUTOFMEMORY) */
 }
 if(access(0)==VX2D_LOST) {p->ddRVal=DDERR_SURFACELOST; return DDHAL_DRIVER_HANDLED;}
 p->ddRVal=count?sw_blit(p,&w,0,count):DD_OK; return DDHAL_DRIVER_HANDLED; /* .677: (the review's form gave 1, not DD_OK, for no rectangles, and 1 for any failure) */
}

/* v10.195: DirectDraw 2D callbacks that fail (any error in ddRVal, DDERR_WASSTILLDRAWING included) go to the HAL event log and
 * C:\VXD3D.LOG: callback 20 Blt, 21 Flip, 22 Lock, 23 Unlock, 24 GetBltStatus, 25 GetFlipStatus, 26 CreateSurface, 27 CanCreateSurface,
 * 28 WaitForVerticalBlank, 29 SetExclusiveMode, 30 DestroySurface; why = the callback's own return; a = surface caps, b = flags, c = surface
 * or source caps / size (v10.229: Lock/Unlock: access_why). Per callback the first 8 failures and then every power-of-two count are written (a retry loop shows its count). */
extern void VX_D3D_log(DWORD cb,DWORD hr,DWORD why,DWORD a,DWORD b,DWORD c);
static DWORD fail2d[16];
extern void VX_D3D_trace(DWORD cb,DWORD hr,DWORD why,DWORD a,DWORD b,DWORD c); /* v10.420 (diagnostic, ACCEL_D3D_LOG): Lock 93, Unlock 94, Blt 95 */
extern void VX_D3D_trace2(DWORD cb,DWORD hr,DWORD why,DWORD a,DWORD b,DWORD c);extern DWORD VX_D3D_trace_on(void);
static DWORD tr_off(LPDDRAWI_DDRAWSURFACE_LCL s) {return s&&s->lpGbl&&hal&&s->lpGbl->fpVidMem>=hal->vramLinear?s->lpGbl->fpVidMem-hal->vramLinear:0xFFFFFFFFUL;}
static void note2d(DWORD cb,HRESULT hr,DWORD rc,DWORD a,DWORD b,DWORD c) {
 DWORD n;if(!FAILED(hr))return;n=++fail2d[cb&15];
 if(n<=8||!(n&(n-1)))VX_D3D_log(cb,(DWORD)hr,rc|(n<<8),a,b,c);
}
static DWORD VXBlit_impl(LPDDHAL_BLTDATA p);
static int front_wait(LPDDRAWI_DDRAWSURFACE_LCL s,int nowait); /* v10.384; v10.479: 0 = the VxD did not answer; .900A (R10-386): 2 = still shown (nowait) */
/* v10.387: Blts of 10 ms and more: the 8 longest (time / 256, flags, destination caps, w << 16 | h, source caps, w << 16 | h, the answer
 * (rc << 31 | ddRVal & 0x7FFFFFFF), the NOTHANDLED line << 16 | CPU blits); VX_DD_QuerySlowBlt */
static volatile DWORD sb_worst[8][8],sb_count;
DWORD WINAPI VX_DD_QuerySlowBlt(DWORD *out,DWORD n) {
 DWORD k,j;if(!out||(n&0x7FFFFFFFUL)<65)return 0;
 out[0]=sb_count;for(k=0;k<8;k++)for(j=0;j<8;j++)out[1+k*8+j]=sb_worst[k][j];
 if(n&0x80000000UL){sb_count=0;for(k=0;k<8;k++)for(j=0;j<8;j++)sb_worst[k][j]=0;}
 return 65;
}
static void sb_note(LPDDHAL_BLTDATA p,DWORD d,DWORD rc) {
 DWORD k,lo=0,d8=d>>8;if(d<10UL*ft_cpms||!p)return;sb_count++;
 for(k=1;k<8;k++)if(sb_worst[k][0]<sb_worst[lo][0])lo=k;
 if(d8<=sb_worst[lo][0])return;
 sb_worst[lo][0]=d8;sb_worst[lo][1]=p->dwFlags;sb_worst[lo][2]=p->lpDDDestSurface?p->lpDDDestSurface->ddsCaps.dwCaps:0;
 sb_worst[lo][3]=((DWORD)(p->rDest.right-p->rDest.left)<<16)|((DWORD)(p->rDest.bottom-p->rDest.top)&0xFFFF);
 sb_worst[lo][4]=p->lpDDSrcSurface?p->lpDDSrcSurface->ddsCaps.dwCaps:0;
 sb_worst[lo][5]=p->lpDDSrcSurface?(((DWORD)(p->rSrc.right-p->rSrc.left)<<16)|((DWORD)(p->rSrc.bottom-p->rSrc.top)&0xFFFF)):0;
 sb_worst[lo][6]=(rc==DDHAL_DRIVER_HANDLED?0x80000000UL:0)|((DWORD)p->ddRVal&0x7FFFFFFFUL);sb_worst[lo][7]=(blt_nh_line<<16)|(blt_sw&0xFFFF);
}
/* v10.424: VXGL's swap marks its blits to the primary (VX_DD_Present(1) before, (0) after; this thread of this process only: the DLL's
 * data is shared); the Blt then arms the VxD (control 0xFFFFFE21) so the engine copy runs asynchronously, and disarms it (0xFFFFFE20)
 * when it returns. The arm and the disarm are a word in the VxD, not a wait (vx855_2d.c). */
static volatile DWORD pr_tid,pr_pid;static DWORD blt_armed; /* .862 (REVIEW_860F 67c): the thread that armed it (the DLL's data is every process's: another program's Blt disarmed a present in flight); thread IDs are unique across processes */
DWORD WINAPI VX_DD_Present(DWORD on) {pr_tid=on?GetCurrentThreadId():0;pr_pid=on?GetCurrentProcessId():0;return 1;}
static void present_arm(DWORD on) {DWORD v=on?0xFFFFFE21UL:0xFFFFFE20UL,o[4];(void)ioctl(VX_IOCTL_2D_CTRL,&v,4,o,16);blt_armed=on?GetCurrentThreadId():0;}
/* v10.422 (diagnostic, ACCEL_D3D_LOG): a Blt to the primary: cb 96 hr, why = NOTHANDLED line << 16 | CPU blits, destination offset,
 * source offset, dwFlags; for each one that went to the CPU or NOTHANDLED, cb 97: the 2D engine's last result (0x3NN in bits 8-19: the
 * check validate refused), rDest left << 16 | top, right << 16 | bottom, the clip rectangle count. The first 8 from each new source and
 * every one not done by the engines are logged. */
static void blt_log(LPDDHAL_BLTDATA p,DWORD rc) {
 static DWORD last_src=0xFFFFFFFEUL,same;DWORD so;vx2d_stats st;
 if(!p||!p->lpDDDestSurface||!(p->lpDDDestSurface->ddsCaps.dwCaps&DDSCAPS_PRIMARYSURFACE)||!VX_D3D_trace_on())return;
 so=tr_off(p->lpDDSrcSurface);if(so!=last_src){last_src=so;same=0;}
 if(same++>=8&&!blt_sw&&!blt_nh_line)return;
 VX_D3D_trace2(96,(DWORD)p->ddRVal,blt_nh_line<<16|(blt_sw&0xFFFF),tr_off(p->lpDDDestSurface),so,p->dwFlags);
 if(blt_sw||blt_nh_line){memset(&st,0,sizeof(st));if(!ioctl(VX_IOCTL_2D_STATS,NULL,0,&st,sizeof(st)))st.last_result=0xFFFFFFFFUL;
  VX_D3D_trace2(97,rc,st.last_result,(DWORD)p->rDest.left<<16|((DWORD)p->rDest.top&0xFFFF),(DWORD)p->rDest.right<<16|((DWORD)p->rDest.bottom&0xFFFF),p->IsClipped?p->dwRectCnt:0);}
}
/* v10.473: the Blts by kind and destination (board, GTA3 v10.472: Blt 2.3 ms a frame and about one retire of the 3D work in flight a frame,
 * 2.2 ms each): kind 0 colour fill, 1 depth fill, 2 copy, 3 other; destination 0 the front (primary), 1 a back buffer or render target
 * (BACKBUFFER, FLIP or 3DDEVICE), 2 a texture, 3 anything else; per class (kind * 4 + destination) the calls, their time (TSC / 256) and
 * the destination rectangles' pixels / 256; the copies by their source's class; those finished on the CPU (n >= 69: words 53-68).
 * VX_DD_QueryBlts reads, n | 0x80000000 clears after. */
static DWORD bk_n[16],bk_t[16],bk_px[16],bk_src[4],bk_sw[16]; /* bk_sw: of them finished on the CPU (sw_blit) */
static DWORD bk_class(DWORD c) {return (c&0x220UL)?0:(c&0x2014UL)?1:(c&0x1000UL)?2:3;} /* PRIMARYSURFACE|FRONTBUFFER; BACKBUFFER|FLIP|3DDEVICE; TEXTURE */
static void bk_note(LPDDHAL_BLTDATA p,DWORD cyc) {
 DWORD f,k,i;LONG w,h;
 if(!p||!p->lpDDDestSurface)return;
 f=p->dwFlags;k=(f&0x400UL)?0:(f&0x02000000UL)?1:p->lpDDSrcSurface?2:3; /* DDBLT_COLORFILL, DDBLT_DEPTHFILL */
 i=k*4+bk_class(p->lpDDDestSurface->ddsCaps.dwCaps);
 bk_n[i]++;bk_t[i]+=(cyc+128)>>8;w=p->rDest.right-p->rDest.left;h=p->rDest.bottom-p->rDest.top;if(w>0&&h>0&&w<65536&&h<65536)bk_px[i]+=((DWORD)w*(DWORD)h+128)>>8;
 if(k==2)bk_src[bk_class(p->lpDDSrcSurface->ddsCaps.dwCaps)]++;
 if(blt_sw)bk_sw[i]++;
}
DWORD WINAPI VX_DD_QueryBlts(DWORD *out,DWORD n) {
 DWORD k,m=n&0x7FFFFFFFUL;
 if(!out||m<53)return 0;
 out[0]=ft_cpms;for(k=0;k<16;k++){out[1+k]=bk_n[k];out[17+k]=bk_t[k];out[33+k]=bk_px[k];}for(k=0;k<4;k++)out[49+k]=bk_src[k];
 if(m>=69)for(k=0;k<16;k++)out[53+k]=bk_sw[k]; /* [53-68] the CPU blits by class */
 if(n&0x80000000UL){for(k=0;k<16;k++)bk_n[k]=bk_t[k]=bk_px[k]=bk_sw[k]=0;for(k=0;k<4;k++)bk_src[k]=0;}
 return m>=69?69:53;
}
/* v10.474: the Blts by signature (board, GTA3 v10.473: one copy a gameplay frame, 640 x 480, back buffer or render target to the same
 * class, 2.53 ms each, the two retires of the 3D work inside it): up to 8 kinds told apart by flags, both surfaces' caps, both rectangles'
 * sizes and whether source and destination are one surface; per kind the calls, their time (TSC / 256), those finished on the CPU, those
 * DirectDraw finished (NOTHANDLED), and at the first call the return addresses above it on the stack (a dword whose bytes before it are a
 * CALL: E8 rel32, FF 15 / FF 95 indirect, FF D0-D7 register; v10.475: up to 16, from the callback's frame up 4 KB, none in this DLL),
 * named by VXD3DMON with the game process's modules. VX_DD_QueryBltSigs: [0] kinds kept, [1] calls of kinds not kept, then 28 words a kind
 * (v10.475; 20 in v10.474): flags, caps, caps, sizes, sizes, one surface, calls, time, CPU, DirectDraw, 16 return addresses, offsets. */
typedef struct {DWORD flags,dcaps,scaps,dsz,ssz,same,n,t,cpu,nh,ret[16],dst,src;} bsig; /* v10.475: 16 return addresses (8 were all DDRAW's and KERNEL32's thunks in VXFETCH) */
static bsig bs[8];static DWORD bs_n,bs_over;
static int bs_is_call(DWORD v) {
 const BYTE *q=(const BYTE*)v;
 if(v<0x10000UL||IsBadReadPtr(q-6,6))return 0;
 return q[-5]==0xE8||(q[-6]==0xFF&&(q[-5]==0x15||q[-5]==0x95))||(q[-2]==0xFF&&q[-1]>=0xD0&&q[-1]<=0xD7)||(q[-3]==0xFF&&(q[-2]&0xF8)==0x50);
}
static void bs_note(LPDDHAL_BLTDATA p,DWORD cyc,DWORD rc,const DWORD *sp) {
 DWORD f,dc,sc,dsz,ssz,same,k;bsig *b=0;
 if(!p||!p->lpDDDestSurface)return;
 f=p->dwFlags;dc=p->lpDDDestSurface->ddsCaps.dwCaps;sc=p->lpDDSrcSurface?p->lpDDSrcSurface->ddsCaps.dwCaps:0;
 dsz=((DWORD)(p->rDest.right-p->rDest.left)<<16)|((DWORD)(p->rDest.bottom-p->rDest.top)&0xFFFFUL);
 ssz=p->lpDDSrcSurface?(((DWORD)(p->rSrc.right-p->rSrc.left)<<16)|((DWORD)(p->rSrc.bottom-p->rSrc.top)&0xFFFFUL)):0;
 same=p->lpDDSrcSurface&&p->lpDDSrcSurface->lpGbl==p->lpDDDestSurface->lpGbl;
 for(k=0;k<bs_n&&k<8;k++)if(bs[k].flags==f&&bs[k].dcaps==dc&&bs[k].scaps==sc&&bs[k].dsz==dsz&&bs[k].ssz==ssz&&bs[k].same==same){b=&bs[k];break;}
 if(!b){DWORD m=0,j;
  if(bs_n>=8){bs_over++;return;} /* .823B (S7): the table full: no interlocked claim and give-back for every such Blt */
  {LONG n=InterlockedIncrement((LONG*)&bs_n)-1;if(n>=8){InterlockedDecrement((LONG*)&bs_n);bs_over++;return;} /* .737 (review audit #38): the slot claimed atomically (two callers both passed the test) */
  b=&bs[n];}memset(b,0,sizeof(*b));b->flags=f;b->dcaps=dc;b->scaps=sc;b->dsz=dsz;b->ssz=ssz;b->same=same;
  b->dst=p->lpDDDestSurface->lpGbl?(DWORD)p->lpDDDestSurface->lpGbl->fpVidMem:0;b->src=p->lpDDSrcSurface&&p->lpDDSrcSurface->lpGbl?(DWORD)p->lpDDSrcSurface->lpGbl->fpVidMem:0;
  {DWORD lo=(DWORD)instance,hi=lo; /* v10.475: this DLL's own image left out (its frames are known), 4 KB of stack scanned */
   if(lo&&!IsBadReadPtr((void*)lo,0x40)){const BYTE *pe=(const BYTE*)lo+*(const DWORD*)((const BYTE*)lo+0x3C);if(!IsBadReadPtr(pe,0x58))hi=lo+*(const DWORD*)(pe+0x50);}
   for(j=0;j<1024&&m<16;j++){if(IsBadReadPtr(sp+j,4))break;if(sp[j]-lo>=hi-lo&&bs_is_call(sp[j]))b->ret[m++]=sp[j];}}}
 b->n++;b->t+=(cyc+128)>>8;if(blt_sw)b->cpu++;if(rc!=DDHAL_DRIVER_HANDLED)b->nh++;
}
DWORD WINAPI VX_DD_QueryBltSigs(DWORD *out,DWORD n) {
 DWORD k,j,m=n&0x7FFFFFFFUL;
 if(!out||m<2+8*28)return 0;
 out[0]=bs_n>8?8:bs_n;out[1]=bs_over;
 for(k=0;k<8;k++){DWORD *o=out+2+k*28;const bsig *b=&bs[k];
  o[0]=b->flags;o[1]=b->dcaps;o[2]=b->scaps;o[3]=b->dsz;o[4]=b->ssz;o[5]=b->same;o[6]=b->n;o[7]=b->t;o[8]=b->cpu;o[9]=b->nh;for(j=0;j<16;j++)o[10+j]=b->ret[j];o[26]=b->dst;o[27]=b->src;}
 if(n&0x80000000UL){memset(bs,0,sizeof(bs));bs_n=0;bs_over=0;}
 return 2+8*28;
}
/* .550: the Direct3D HAL's held draw packets (vx_d3d_hal.c) sent first: they draw into what these callbacks read, write or move; a lock of
 * an execute buffer (a DrawPrimitives2 command or vertex buffer: the packets are copies) needs nothing */
int VX_D3D_hold_sync(DWORD why,DWORD lcl);
/* .818 (findings F7): the caller's DirectDraw object, from the surface the callback names (held draws of a dead predecessor under this ID are dropped) */
#define SURF_LCL(sf) ((sf)&&(sf)->lpSurfMore?(DWORD)(sf)->lpSurfMore->lpDD_lcl:0UL)
#define HOLD_SYNC(why,sf) VX_D3D_hold_sync(why,SURF_LCL(sf))
static int flip_call(DWORD cmd,DWORD arg,DWORD flags,DWORD *r); /* .661 */
static DWORD vx_vsyncoff; /* .888 (R10-295): VSYNCOFF in effect for this process (asked of the VxD at its start: the user's registry setting) */
DWORD vx_pres_seen[4]; /* .809: Blts the runtime marks as part of a Present (DX8 DDI): [0] DDBLT_PRESENTATION, [1] DDBLT_LAST_PRESENTATION, [2] answered WASSTILLDRAWING among them, [3] the last one's flags (QueryPhases 497-500) */
static DWORD WINAPI VXBlit_o(LPDDHAL_BLTDATA p) {DWORD t=VX_dd_tsc(),rc;if(p&&(p->dwFlags&0x30000000UL)){if(p->dwFlags&0x10000000UL)vx_pres_seen[0]++;if(p->dwFlags&0x20000000UL)vx_pres_seen[1]++;vx_pres_seen[3]=p->dwFlags;}{int hs;if((hs=HOLD_SYNC(1,p?p->lpDDDestSurface:0))!=0){if(p){p->ddRVal=hs==2?DDERR_SURFACELOST:DDERR_WASSTILLDRAWING;if(p->dwFlags&0x30000000UL)vx_pres_seen[2]++;}return DDHAL_DRIVER_HANDLED;}} /* .575; .851 (38s, Cd3 17): counted among the presentation blits answered WASSTILLDRAWING */blt_nh_line=0;blt_sw=0;rc=VXBlit_impl(p);if(rc==DDHAL_DRIVER_HANDLED&&p&&!p->ddRVal&&p->lpDDDestSurface&&(p->lpDDDestSurface->ddsCaps.dwCaps&(DDSCAPS_TEXTURE|DDSCAPS_MIPMAP))==(DDSCAPS_TEXTURE|DDSCAPS_MIPMAP))(void)chain_publish(p->lpDDDestSurface,1);
 if(rc==DDHAL_DRIVER_HANDLED&&p&&!p->ddRVal&&p->lpDDDestSurface&&(p->lpDDDestSurface->ddsCaps.dwCaps&DDSCAPS_PRIMARYSURFACE))lr_after(p->lpDDDestSurface,&p->rDest,5); /* .900CC: a scaled low-resolution mode: the Blt onto the primary shown */
 /* .853 (42d): a moved chain's level, copied after the Blt */if(p&&(p->dwFlags&0x30000000UL)&&p->ddRVal==DDERR_WASSTILLDRAWING)vx_pres_seen[2]++;if(blt_armed&&blt_armed==GetCurrentThreadId())present_arm(0);
 if(rc==DDHAL_DRIVER_HANDLED&&p&&!p->ddRVal&&(!p->IsClipped||p->dwRectCnt)&&
    p->lpDDDestSurface&&p->lpDDSrcSurface&&p->lpDDSrcSurface!=p->lpDDDestSurface&&(p->lpDDDestSurface->ddsCaps.dwCaps&DDSCAPS_PRIMARYSURFACE)&&!(p->lpDDSrcSurface->ddsCaps.dwCaps&DDSCAPS_PRIMARYSURFACE)){static DWORD last_pres;DWORD now=GetTickCount();if(now!=last_pres){last_pres=now;(void)flip_call(VXF_PRESENT,0,0,NULL);}} /* .816 (review): once a millisecond at most (a windowed sprite game paid one VxD call a Blt; the VxD keeps one a second) */ /* .661: a windowed frame shown: VXD3DMON's sampler ends a frame */blt_log(p,rc);{const DWORD dt=VX_dd_tsc()-t; /* .823B (S7): one time stamp for the counters (it was read four times) */VX_frame_add(3,dt);{extern uint32_t vx_d3d_ftprof;if(vx_d3d_ftprof){bk_note(p,dt);bs_note(p,dt,rc,(const DWORD*)&t);}} /* .887 (S118; T887 noise, kept: .888): the Blt kind and signature tables only while a monitor profiles */if(p)VX_D3D_trace(95,(DWORD)p->ddRVal,rc,tr_off(p->lpDDDestSurface),tr_off(p->lpDDSrcSurface),p->dwFlags);sb_note(p,dt,rc);if(p)note2d(20,p->ddRVal,rc,p->lpDDDestSurface?p->lpDDDestSurface->ddsCaps.dwCaps:0,p->dwFlags,p->lpDDSrcSurface?p->lpDDSrcSurface->ddsCaps.dwCaps:0);}return rc;}
int VX_D3D_stretch_n(const vx3dn_surface *,const RECT *,const vx3dn_surface *,const RECT *,const RECT *,DWORD);
/* .900CC (the owner: "stretch and scale", no timing changes): a scaled low-resolution mode (320x200, 320x240, 400x300, 512x384, 640x400;
 * vxd_vesa.c VX_lowres_scale) runs the monitor on the BIOS's 640x480, 800x600 or 1024x768 and shows one of two scan-out buffers in the
 * present block; the game's surfaces (its primary at offset 0, its flip chain) are never scanned out. The HAL enlarges the game's picture
 * into a buffer: the whole frame at each Flip (into the buffer not shown, then a flip to it), the changed rectangle at the Unlock of the
 * primary and after a Blt onto it (into the buffer shown). 16 / 32 bits: the 3D engine's nearest-pixel stretch (one quad; a rectangle is
 * that quad clipped, so it meets the frame exactly); 8 bits, or a stretch the engine declines: the VxD's CPU copy (VX_probe 10, the same
 * pixels). vx_lr_stat: [0] 3D presents, [1] CPU presents, [2] failed, [3] flips, [4] Unlock presents, [5] Blt presents, [6] the last
 * stretch answer, [7] presents of a flip that failed (the flip refused) */
DWORD vx_lr_stat[8];
typedef struct {DWORD tw,th,p0,p1,tp,gen;} lr_state;
static int lr_size(DWORD w,DWORD h) {return (w==320&&(h==200||h==240))||(w==400&&h==300)||(w==512&&h==384)||(w==640&&h==400);}
/* .900J (CRITIQUE_900CC S217); .900L hard-coded (T900J, VXLOWRES step h: +2.6 to +11% on 1,000 small primary Locks, every mode, four
 * boards): the scaled state kept against the mode's size, depth, pitch and the VxD's reserve (overlays_size: the scan-out buffers' place is
 * worked out from these alone, vxd_vesa.c lr_place), not asked of the VxD at every Flip, primary Unlock and Blt onto the primary. Its first
 * answer in a mode is asked as before */
static lr_state lr_c;static DWORD lr_ckey[5];static int lr_c_ok;
static int lr_get(lr_state *L) { /* 1 in a scaled mode (VX_probe 9); no VxD call in any other size */
 DWORD in[2],o[64],key[5];int ok;
 if(!hal||!hal->pFBHDA32||!lr_size(hal->pFBHDA32->width,hal->pFBHDA32->height)) return 0;
 key[0]=hal->pFBHDA32->width;key[1]=hal->pFBHDA32->height;key[2]=hal->pFBHDA32->bpp;key[3]=hal->pFBHDA32->pitch;key[4]=hal->pFBHDA32->overlays_size;
 if(lr_c_ok&&!memcmp(key,lr_ckey,sizeof(key))){*L=lr_c;return 1;}
 in[0]=9;in[1]=0;
 if(!ioctl(VX_IOCTL_PROBE,in,8,o,sizeof(o))||o[0]!=VX_MAGIC||o[1]!=9||!o[2]) return 0;
 L->tw=o[3]&0xFFFFUL;L->th=o[3]>>16;L->p0=o[4];L->p1=o[5];L->tp=o[6];L->gen=o[7];
 ok=L->tw&&L->th&&L->tp&&L->p0&&L->p1;
 if(ok){lr_c=*L;memcpy(lr_ckey,key,sizeof(key));lr_c_ok=1;}
 return ok;
}
static DWORD lr_map(DWORD n,DWORD g,DWORD t) {return ((2UL*n+1UL)*g)/(2UL*t);} /* the source index target n shows (VX_D3D_stretch_n's) */
static DWORD lr_first(DWORD v,DWORD g,DWORD t) {DWORD n=v*t/g;while(n>0&&lr_map(n-1,g,t)>=v)n--;while(n<t&&lr_map(n,g,t)<v)n++;return n;} /* the first target index showing a source index >= v */
/* the game's surface at src, rectangle [l, r) x [t, b) of it, onto scan-out buffer dst; 1 drawn, 0 not (-1 the engine lost) */
static int lr_present(const lr_state *L,DWORD src,DWORD dst,LONG l,LONG t,LONG r,LONG b) {
 const DWORD gw=hal->pFBHDA32->width,gh=hal->pFBHDA32->height,bpp=hal->pFBHDA32->bpp,gp=hal->pFBHDA32->pitch;
 if(l<0)l=0;if(t<0)t=0;if(r>(LONG)gw)r=(LONG)gw;if(b>(LONG)gh)b=(LONG)gh;
 if(l>=r||t>=b) return 1;
 if(bpp==16||bpp==32) {
  vx3dn_surface td,ts;RECT dr,sr,c;int rc;const int full=!l&&!t&&r==(LONG)gw&&b==(LONG)gh;
  td.offset=dst;td.pitch=L->tp;td.width=L->tw;td.height=L->th;td.format=bpp==16?VX3DN_RGB565:VX3DN_XRGB8888;
  ts.offset=src;ts.pitch=gp;ts.width=gw;ts.height=gh;ts.format=td.format;
  dr.left=0;dr.top=0;dr.right=(LONG)L->tw;dr.bottom=(LONG)L->th;sr.left=0;sr.top=0;sr.right=(LONG)gw;sr.bottom=(LONG)gh;
  c.left=(LONG)lr_first((DWORD)l,gw,L->tw);c.right=(LONG)lr_first((DWORD)r,gw,L->tw);c.top=(LONG)lr_first((DWORD)t,gh,L->th);c.bottom=(LONG)lr_first((DWORD)b,gh,L->th);
  if(c.left>=c.right||c.top>=c.bottom) return 1;
  rc=VX_D3D_stretch_n(&td,&dr,&ts,&sr,full?0:&c,full?0:1);vx_lr_stat[6]=(DWORD)rc;
  if(rc==VX2D_DONE){vx_lr_stat[0]++;return 1;}
  if(rc==VX2D_LOST){vx_lr_stat[2]++;return -1;}
 }
 {DWORD in[7],o[64];in[0]=10;in[1]=src;in[2]=dst;in[3]=(DWORD)l;in[4]=(DWORD)t;in[5]=(DWORD)r;in[6]=(DWORD)b;
  if(ioctl(VX_IOCTL_PROBE,in,sizeof(in),o,sizeof(o))&&o[0]==VX_MAGIC&&o[1]==10&&o[2]){vx_lr_stat[1]++;return 1;}}
 vx_lr_stat[2]++;return 0;
}
/* a rectangle of surface s (the primary) onto the buffer shown now (an Unlock, a Blt); k the counter */
static void lr_after(LPDDRAWI_DDRAWSURFACE_LCL s,const RECT *rc,int k) {
 lr_state L;vx2d_surface d;DWORD q[VXF_REPLY_DWORDS],disp;
 if(!s||!(s->ddsCaps.dwCaps&DDSCAPS_PRIMARYSURFACE)||!lr_get(&L)||!describe(s,&d)) return;
 if(d.pitch!=hal->pFBHDA32->pitch||d.width!=hal->pFBHDA32->width||d.height!=hal->pFBHDA32->height) return;
 memset(q,0,sizeof(q));if(!flip_call(VXF_FRONT,0xFFFFFFFFUL,0,q)) return;
 disp=q[VXF_R_DISPLAY];if(disp!=L.p0&&disp!=L.p1) return;
 if(lr_present(&L,d.offset,disp,rc?rc->left:0,rc?rc->top:0,rc?rc->right:(LONG)d.width,rc?rc->bottom:(LONG)d.height)>0) vx_lr_stat[k]++;
}
static RECT lr_lock_rc;static int lr_lock_n; /* the primary's written Lock rectangles since its last Unlock (their union; n 0: none, -1: the whole surface) */
static int lr_lock_open; /* .900I (CRITIQUE_R18B R10-450): the primary's Locks still open (DirectDraw allows several at once): the union is shown at
                          * every Unlock and forgotten only at the last (the first Unlock zeroed it, and a second Lock's later writes were never shown) */
DWORD blt_3d,blt_3d_no,blt_3d_clip,blt_3d_rects; /* .667: blt_3d_clip the clipped ones (a window's stretched Present); .670: blt_3d_rects their clip rectangles */
/* .850 (REVIEW_849A 29a): stretch3d_mode (an IOCTL to the VxD at every stretching Blt) deleted: ACCEL_STRETCH3D settled on .632 at 1,
 * the engine with the nearest source pixel; hard-coded */
/* .843 (REVIEW_841K 8b): a bit depth DirectDraw passes either as a number or as a DDBD_ mask (DDBD_1 4000h ... DDBD_32 100h) */
static DWORD ddbd_to_bits(DWORD v) {switch(v){case 0x4000UL:return 1;case 0x2000UL:return 2;case 0x1000UL:return 4;case 0x800UL:return 8;case 0x400UL:return 16;case 0x200UL:return 24;case 0x100UL:return 32;default:return v;}}
#define NTW_WAIT() do{if(ntw){DWORD r_[VXF_REPLY_DWORDS];ntw=0;if(flip_call(VXF_WAITVB,1,0,r_)&&r_[VXF_R_RESULT]==VXF_OK)vx_dd_blt_ans[2]++;}}while(0) /* .900A (R10-387) */
static DWORD VXBlit_impl(LPDDHAL_BLTDATA p) {
 DWORD fxrop=0xCC; int ropfx=0;
 vx2d_request q; swq w; DWORD allowed,rc=VX2D_LOST,i,count,fx; RECT c; int engine,ntw=0; /* .900A (R10-387): ntw, a NOTEARING blank wait asked for, made once the blit is known to draw */
 if(p) p->ddRVal=DD_OK; /* v10.58t: DDraw pre-sets WASSTILLDRAWING; NOTHANDLED needs DD_OK */
 if(!p||!vx_bind_hal(p->lpDD)) return nh(__LINE__);
 /* .894 (CRITIQUE_R16A_890 R10-329): a lost destination or source (any surface, not only a texture: view() refused it, and nh() sent a
  * video-memory Blt to the HEL) answers SURFACELOST, as tex_blit, Flip and the overlay calls do: the answer a program's Restore waits for */
 if((p->lpDDDestSurface&&(p->lpDDDestSurface->dwFlags&DDRAWISURF_INVALID))||(p->lpDDSrcSurface&&(p->lpDDSrcSurface->dwFlags&DDRAWISURF_INVALID))){p->ddRVal=DDERR_SURFACELOST;vx_dd_blt_ans[0]++;return DDHAL_DRIVER_HANDLED;}
 /* .885 (CRITIQUE_884 R10-221b): DDBLT_DONOTWAIT with the engine still busy (an asynchronous blit, a 3D draw in flight: GetBltStatus's
  * query, which never waits) answers WASSTILLDRAWING; every path below would wait */
 if((p->dwFlags&0x08000000UL)&&access(3)==VX2D_BUSY){p->ddRVal=DDERR_WASSTILLDRAWING;vx_dd_blt_ans[1]++;return DDHAL_DRIVER_HANDLED;}
 {const int fw=front_wait(p->lpDDDestSurface,(p->dwFlags&0x08000000UL)!=0);if(fw==2){p->ddRVal=DDERR_WASSTILLDRAWING;vx_dd_blt_ans[1]++;return DDHAL_DRIVER_HANDLED;}if(!fw){p->ddRVal=DDERR_SURFACELOST;return DDHAL_DRIVER_HANDLED;}} /* .900A (R10-386): DDBLT_DONOTWAIT never waits for the flip */ /* v10.384; v10.479 (review): not drawn into a surface that may still be shown */
 if(hal->d3dhal_global&&p->lpDDDestSurface&&(p->lpDDDestSurface->ddsCaps.dwCaps&(DDSCAPS_TEXTURE|DDSCAPS_VIDEOMEMORY))==(DDSCAPS_TEXTURE|DDSCAPS_VIDEOMEMORY)) return tex_blit(p); /* v10.169 */
 memset(&q,0,sizeof(q)); q.cb=sizeof(q); q.abi=VX2D_ABI; q.flags=VX2D_DDRAW|VX2D_ASYNC; /* .885 (S105; T887 noise, kept: .888): the request (372 bytes) cleared after the texture path, which never reads it; v10.95: the VxD runs it asynchronously only inside an exclusive mode with ACCEL_ASYNC on */
 memset(&w,0,sizeof(w)); w.bpp=q.bpp=hal->pFBHDA32->bpp;
 if(!view(p->lpDDDestSurface,&w.d)||!rectv((RECT*)&p->rDest,&w.d)) return nh(__LINE__);
 if(!w.d.vram&&!sys_ok(w.d.p,w.d.pitch*(w.d.h-1)+w.d.w*(w.bpp/8),1)) return nh(__LINE__);
 allowed=VX_DDBLT_WAIT /* .843 (REVIEW_841K 8b): DDBLT_DONOTWAIT taken; .820: the presentation hints; .851 (38b): one macro for every path */|DDBLT_ROP|DDBLT_COLORFILL|DDBLT_KEYSRC|DDBLT_KEYDEST|DDBLT_KEYSRCOVERRIDE|DDBLT_KEYDESTOVERRIDE|DDBLT_DDFX|DDBLT_ALPHASRCCONSTOVERRIDE; /* .820 (outside review of 818B, B5): + DDBLT_PRESENTATION and DDBLT_LAST_PRESENTATION, hints on an ordinary blit (DX8 DDI): a windowed Direct3D 8 Present's blits were all NOTHANDLED and copied by DirectDraw's emulation on the CPU (vx_pres_seen counted them) */
 if(p->dwFlags&~allowed) return nh(__LINE__);
 if(p->dwFlags&DDBLT_ALPHASRCCONSTOVERRIDE){DWORD bd=ddbd_to_bits(p->bltFX.dwAlphaSrcConstBitDepth),mx;
  if((w.bpp!=16&&w.bpp!=32)||(p->dwFlags&DDBLT_COLORFILL)||((p->dwFlags&DDBLT_ROP)&&p->bltFX.dwROP!=SRCCOPY))return nh(__LINE__);
  if(!bd||bd>32){p->ddRVal=DDERR_INVALIDPARAMS;return DDHAL_DRIVER_HANDLED;}
  mx=bd==32?0xFFFFFFFFUL:(1UL<<bd)-1;if(p->bltFX.dwAlphaSrcConst>mx){p->ddRVal=DDERR_INVALIDPARAMS;return DDHAL_DRIVER_HANDLED;}
  w.alpha=(DWORD)(((unsigned __int64)p->bltFX.dwAlphaSrcConst*255UL+mx/2)/mx);w.alpha_on=1;}
 w.dr=*(RECT*)&p->rDest;
 q.dx=p->rDest.left; q.dy=p->rDest.top; q.width=p->rDest.right-p->rDest.left; q.height=p->rDest.bottom-p->rDest.top;
 q.dst.offset=w.d.off; q.dst.pitch=w.d.pitch; q.dst.width=w.d.w; q.dst.height=w.d.h;
 /* v10.84 (VX2ROP, hardware: every ROP3 exact): DDBLT_ROP with a ROP other than SRCCOPY. The engine takes the ROPs that need no pattern: source ROPs
  * between video surfaces (below), and BLACKNESS, WHITENESS and DSTINVERT as fills. Everything else goes back to the runtime (NOTHANDLED, before anything is drawn). */
 if((p->dwFlags&DDBLT_ROP)&&!(p->dwFlags&DDBLT_COLORFILL)&&p->bltFX.dwROP!=SRCCOPY) {
  if((p->bltFX.dwROP>>24)!=0) return nh(__LINE__);
  fxrop=(p->bltFX.dwROP>>16)&0xFF;
  if(rop_up(fxrop)) return nh(__LINE__);
  if(p->dwFlags&(DDBLT_KEYSRC|DDBLT_KEYDEST|DDBLT_KEYSRCOVERRIDE|DDBLT_KEYDESTOVERRIDE|DDBLT_DDFX)) return nh(__LINE__);
  ropfx=1; w.rop=fxrop&0x0F; /* review: the ROP's (S, D) bits for the CPU */
 }
 if(ropfx&&!rop_us(fxrop)) {
  if(fxrop==0xAA) {p->ddRVal=DD_OK; return DDHAL_DRIVER_HANDLED;} /* destination unchanged */
  q.op=VX2D_FILL; q.rop=(BYTE)fxrop; q.fg=0; w.op=VX2D_FILL;
  engine=w.d.vram; /* review: a system-memory destination on the CPU */
 } else
 if(p->dwFlags&DDBLT_COLORFILL) {
  if((p->dwFlags&~(VX_DDBLT_WAIT|DDBLT_COLORFILL|DDBLT_DDFX))||((p->dwFlags&DDBLT_DDFX)&&p->bltFX.dwDDFX)) return nh(__LINE__); /* .851 (REVIEW_850B 38b): a fill with an effect (dwDDFX) not taken as a plain fill */
  q.op=VX2D_FILL; q.rop=0xF0; q.fg=p->bltFX.dwFillColor; w.op=VX2D_FILL; w.fg=q.fg;
  engine=w.d.vram;
 } else {
  if((p->dwFlags&DDBLT_ROP)&&p->bltFX.dwROP!=SRCCOPY&&!ropfx) return nh(__LINE__);
  if(!view(p->lpDDSrcSurface,&w.s)||!rectv((RECT*)&p->rSrc,&w.s)) return nh(__LINE__);
  if(!w.d.vram&&!w.s.vram) return nh(__LINE__); /* system to system: the runtime's own code handles it */
  w.sr=*(RECT*)&p->rSrc; w.op=VX2D_COPY;
  if(p->dwFlags&DDBLT_DDFX) {
   fx=p->bltFX.dwDDFX;
   if(fx&~(DDBLTFX_ARITHSTRETCHY|DDBLTFX_MIRRORLEFTRIGHT|DDBLTFX_MIRRORUPDOWN|DDBLTFX_NOTEARING)) return nh(__LINE__);
   w.mirx=(fx&DDBLTFX_MIRRORLEFTRIGHT)!=0; w.miry=(fx&DDBLTFX_MIRRORUPDOWN)!=0;
   /* .885 (CRITIQUE_884 R10-221c): NOTEARING on a copy into the primary starts at the start of the blank (the flip's wait); elsewhere it means
    * nothing and stays accepted */
   /* .888 (R10-295): with VSYNCOFF no wait (a windowed DirectX 8 Present's copy to the screen asks for it: presentation, not the program's own
    * question for the blank) */
   if(!vx_vsyncoff&&(fx&DDBLTFX_NOTEARING)&&(p->lpDDDestSurface->ddsCaps.dwCaps&DDSCAPS_PRIMARYSURFACE)&&!(p->dwFlags&0x08000000UL))ntw=1; /* .900A (R10-387): noted here, waited for below (not under DONOTWAIT, nor for a blit that draws nothing or is declined) */
  }
  q.op=VX2D_COPY; q.rop=(BYTE)fxrop; q.sx=p->rSrc.left; q.sy=p->rSrc.top;
  q.src.offset=w.s.off; q.src.pitch=w.s.pitch; q.src.width=w.s.w; q.src.height=w.s.h;
  if((p->dwFlags&(DDBLT_KEYSRC|DDBLT_KEYSRCOVERRIDE))&&(p->dwFlags&(DDBLT_KEYDEST|DDBLT_KEYDESTOVERRIDE))) return nh(__LINE__);
  if(p->dwFlags&(DDBLT_KEYSRC|DDBLT_KEYSRCOVERRIDE)) {
   DDCOLORKEY *k=(p->dwFlags&DDBLT_KEYSRCOVERRIDE)?&p->bltFX.ddckSrcColorkey:&p->lpDDSrcSurface->ddckCKSrcBlt;
   if(k->dwColorSpaceHighValue>k->dwColorSpaceLowValue) return nh(__LINE__); /* .894 (R10-330): high <= low is one key */
   q.flags|=VX2D_SRC_KEY; q.key=k->dwColorSpaceLowValue; w.flags|=VX2D_SRC_KEY; w.key=q.key;
  }
  if(VXDBGKEYON&&(p->dwFlags&(DDBLT_KEYSRC|DDBLT_KEYSRCOVERRIDE|DDBLT_KEYDEST|DDBLT_KEYDESTOVERRIDE))) {
   LPDDRAWI_DDRAWSURFACE_LCL dl=p->lpDDDestSurface,sl=p->lpDDSrcSurface;
   VXDBGKEY[0]++; VXDBGKEY[1]=p->dwFlags; VXDBGKEY[2]=dl?dl->dwFlags:0; VXDBGKEY[3]=dl?dl->ddckCKDestBlt.dwColorSpaceLowValue:0; VXDBGKEY[4]=dl?dl->ddckCKDestBlt.dwColorSpaceHighValue:0;
   VXDBGKEY[5]=dl?dl->ddckCKSrcBlt.dwColorSpaceLowValue:0; VXDBGKEY[6]=dl?dl->ddckCKSrcBlt.dwColorSpaceHighValue:0;
   VXDBGKEY[7]=p->bltFX.ddckDestColorkey.dwColorSpaceLowValue; VXDBGKEY[8]=p->bltFX.ddckDestColorkey.dwColorSpaceHighValue;
   VXDBGKEY[9]=p->bltFX.ddckSrcColorkey.dwColorSpaceLowValue; VXDBGKEY[10]=p->bltFX.ddckSrcColorkey.dwColorSpaceHighValue;
   VXDBGKEY[12]=(DWORD)dl; VXDBGKEY[13]=(DWORD)sl; VXDBGKEY[14]=sl?sl->ddckCKSrcBlt.dwColorSpaceLowValue:0; VXDBGKEY[15]=sl?sl->ddckCKSrcBlt.dwColorSpaceHighValue:0;
   VXDBGKEY[16]=p->bltFX.dwSize; VXDBGKEY[17]=dl?dl->ddckCKDestOverlay.dwColorSpaceLowValue:0; VXDBGKEY[18]=dl?dl->ddckCKDestOverlay.dwColorSpaceHighValue:0; VXDBGKEY[19]=sl?sl->dwFlags:0; VXDBGKEY[20]=sl?sl->ddckCKSrcOverlay.dwColorSpaceLowValue:0; VXDBGKEY[21]=p->bltFX.dwDDFX;
  }
  if(p->dwFlags&(DDBLT_KEYDEST|DDBLT_KEYDESTOVERRIDE)) {
   DDCOLORKEY *k=(p->dwFlags&DDBLT_KEYDESTOVERRIDE)?&p->bltFX.ddckDestColorkey:&p->lpDDDestSurface->ddckCKDestBlt;
   /* v10.147 (VX2DKEY v1.2): the Windows 98 runtime hands DDBLT_KEYDEST over as DDBLT_KEYDESTOVERRIDE with bltFX's destination key left 0..0, while the
    * destination surface holds the key set by SetColorKey(DDCKEY_DESTBLT) (flag DDRAWISURF_HASCKEYDESTBLT). Then the surface's key is the one meant.
    * (Misread only when an application overrides with key 0 on a surface that also has a different destination key of its own.) */
   if((p->dwFlags&DDBLT_KEYDESTOVERRIDE)&&!k->dwColorSpaceLowValue&&!k->dwColorSpaceHighValue&&p->lpDDDestSurface&&(p->lpDDDestSurface->dwFlags&DDRAWISURF_HASCKEYDESTBLT)) k=&p->lpDDDestSurface->ddckCKDestBlt;
   if(VXDBGKEYON) VXDBGKEY[11]=k->dwColorSpaceLowValue;
   if(k->dwColorSpaceHighValue>k->dwColorSpaceLowValue) return nh(__LINE__); /* .894 (R10-330): high <= low is one key */
   q.flags|=VX2D_DST_KEY; q.key=k->dwColorSpaceLowValue; w.flags|=VX2D_DST_KEY; w.key=q.key;
  }
  /* the engine copies same-size rectangles between video surfaces; everything else is done on the CPU */
  engine=!w.alpha_on&&w.d.vram&&w.s.vram&&!w.mirx&&!w.miry&&w.sr.right-w.sr.left==w.dr.right-w.dr.left&&w.sr.bottom-w.sr.top==w.dr.bottom-w.dr.top;
  /* v10.368 (audit N6): an overlapping stretch or mirror goes to the CPU from a staged copy of the source (sw_blit); it was NOTHANDLED,
   * which for video surfaces is E_NOTIMPL for the application */
 }
 /* .628: a stretch between two video surfaces by the 3D engine with the nearest source pixel (.850: hard-coded; ACCEL_STRETCH3D's CPU and
  * bilinear choices deleted, 29a). One
  * rectangle, plain copy: no key, no mirror, no ROP, no constant alpha. Not taken (a surface the engine cannot use): the CPU as before. */
 if(q.op==VX2D_COPY&&!engine&&!ropfx&&!w.alpha_on&&w.d.vram&&w.s.vram&&!w.mirx&&!w.miry&&(!p->IsClipped||(p->dwRectCnt>=1&&p->dwRectCnt<=64&&p->prDestRects))&&!(q.flags&(VX2D_SRC_KEY|VX2D_DST_KEY))&&
    p->lpDDSrcSurface!=p->lpDDDestSurface&&!overlap(&w)&&(w.bpp==16||w.bpp==32)) { /* .872 (CRITIQUE_R10_869 R10-10): and not the same memory
    * overlapping (two interfaces of one surface from DuplicateSurface: the stretch read pixels it had written) */
  vx3dn_surface td,ts;
  td.offset=w.d.off;td.pitch=w.d.pitch;td.width=w.d.w;td.height=w.d.h;td.format=w.bpp==16?VX3DN_RGB565:VX3DN_XRGB8888;
  ts.offset=w.s.off;ts.pitch=w.s.pitch;ts.width=w.s.w;ts.height=w.s.h;ts.format=td.format;
  /* .667: a clipped stretch (a window's Present) too, each clip rectangle checked inside the destination rectangle and the surface (as the
   * engine copies below check them); one that is not goes the CPU's way below */
  {DWORD ci,cn=p->IsClipped?p->dwRectCnt:0;int cok=1;
  for(ci=0;ci<cn&&cok;ci++){RECT c=p->prDestRects[ci];if(!rectv(&c,&w.d)||c.left<p->rDest.left||c.top<p->rDest.top||c.right>p->rDest.right||c.bottom>p->rDest.bottom)cok=0;}
  if(cok){int sr3;NTW_WAIT();sr3=VX_D3D_stretch_n(&td,&w.dr,&ts,&w.sr,cn?(const RECT*)p->prDestRects:0,cn);
   if(sr3==VX2D_DONE){blt_3d++;if(cn){blt_3d_clip++;blt_3d_rects+=cn;}p->ddRVal=DD_OK;return DDHAL_DRIVER_HANDLED;}
   if(sr3==VX2D_LOST){p->ddRVal=DDERR_SURFACELOST;return DDHAL_DRIVER_HANDLED;}}} /* .677 (review of .673, 1): partly drawn, not replayed by the CPU */
  blt_3d_no++;
 }
/* review: a ROP the engine does not take (a clip list, system memory, a stretch or mirror, a size under ACCEL_COPY_MIN / ACCEL_FILL_MIN, the
 * engine busy) is done on the CPU (sw_rect, w.rop): it was NOTHANDLED, DDERR_UNSUPPORTED for a video surface, though dwRops advertises it */
 /* Validate the entire clip list before the first command: a later rejection
  * must not ask the runtime to replay a partially drawn operation. */
 count=p->IsClipped?p->dwRectCnt:1;
 if(count>4096||(p->IsClipped&&count&&!p->prDestRects)) return nh(__LINE__);
 if(p->IsClipped) for(i=0;i<count;i++) {
  c=p->prDestRects[i];
  if(!rectv(&c,&w.d)||c.left<p->rDest.left||c.top<p->rDest.top||c.right>p->rDest.right||c.bottom>p->rDest.bottom) return nh(__LINE__);
 }
 if(!count) {p->ddRVal=DD_OK; return DDHAL_DRIVER_HANDLED;}
 NTW_WAIT(); /* .900A (R10-387) */
 /* Native overlap direction and key validation must happen before a list.
  * Runtime clips of overlapping self copies are left to its software path. */
 /* v10.368 (audit N6): a clipped copy within one surface: the engine when source and destination rectangles are apart (the order of the
  * pieces does not matter then), otherwise the CPU from a staged copy of the source; both were NOTHANDLED */
 if(count>1&&q.op==VX2D_COPY&&overlap(&w)) engine=0;
 if(ropfx&&count>1) engine=0; /* review: a ROP through a clip list on the CPU (VX2ROP proved the engine's ROPs on one rectangle) */
 if(!engine) {
  /* v10.75: CPU paths (stretch, mirror, system memory) touch the frame buffer too: never while the engine is lost and may still be writing to it */
  if((w.d.vram||w.s.vram)&&access(0)==VX2D_LOST) {p->ddRVal=DDERR_SURFACELOST; return DDHAL_DRIVER_HANDLED;}
  p->ddRVal=sw_blit(p,&w,0,count); return DDHAL_DRIVER_HANDLED;
 }
 if(q.op==VX2D_COPY&&pr_tid&&pr_tid==GetCurrentThreadId()&&pr_pid==GetCurrentProcessId()&&(p->lpDDDestSurface->ddsCaps.dwCaps&DDSCAPS_PRIMARYSURFACE))present_arm(1); /* v10.424 */
 for(i=0;i<count;i++) {
  if(p->IsClipped) {c=p->prDestRects[i]; q.flags|=VX2D_CLIP; q.left=c.left; q.top=c.top; q.right=c.right; q.bottom=c.bottom;}
  if(!ioctl(VX_IOCTL_2D_SUBMIT,&q,sizeof(q),&rc,4)) {p->ddRVal=DDERR_SURFACELOST; return DDHAL_DRIVER_HANDLED;}
   if(rc==VX2D_SKIP) {
   /* engine declined (disabled, busy, ...): finish this and any remaining rectangles on the CPU. v10.368 (audit N1): after the wait for
    * the engine, as the CPU path above (a 3D draw in flight could still be writing the destination) */
   if(access(0)==VX2D_LOST) {p->ddRVal=DDERR_SURFACELOST; return DDHAL_DRIVER_HANDLED;}
   p->ddRVal=sw_blit(p,&w,i,count); return DDHAL_DRIVER_HANDLED;
  }
  if(rc!=VX2D_DONE) return result(rc,&p->ddRVal);
 }
 p->ddRVal=DD_OK; return DDHAL_DRIVER_HANDLED;
}
static int flip_ok(void);
/* ---- v10.106: video overlay (VxD request VX_IOCTL_OVL). Offered only when the VxD's ACCEL_OVERLAY mask is set (DriverInit then sets cb32.UpdateOverlay). ---- */
#define VX_FOURCC_YUY2 0x32595559UL
static int ov_call(vx_ovl_req *q,DWORD *r) {
 q->cb=sizeof(*q); q->abi=VXO_ABI;
 return ioctl(VX_IOCTL_OVL,q,sizeof(*q),r,4*VXO_REPLY_DWORDS);
}
static int ov_m; /* .880 (review of .880, R10-130): the VxD's overlay mask as DriverInit read it (fixed at 961 since .880; 0: the VxD did not answer): asked once, not at every surface call */
static int ov_mask(void) { /* the VxD's overlay mask, 0 when it does not answer */
 vx_ovl_req q; DWORD r[VXO_REPLY_DWORDS];
 memset(&q,0,sizeof(q)); q.cmd=VXO_QUERY;
 if(!ov_call(&q,r)) return 0;
 return (int)r[VXO_R_MASK];
}
/* 0 unsupported, else 1 + VXO_FMT_* (v10.108: planar YUV with mask bit 7, RGB with mask bit 6) */
#define VX_FOURCC_YV12 0x32315659UL
#define VX_FOURCC_I420 0x30323449UL
#define VX_FOURCC_IYUV 0x56555949UL
static int ov_fmt(const DDPIXELFORMAT *f,int mask) {
 if(!f||!(mask&3)) return 0; /* .880: the overlay present (the VxD answered) */
 if(f->dwFlags&DDPF_FOURCC) {
  if(f->dwFlags&(DDPF_RGB|DDPF_PALETTEINDEXED8)) return 0;
  if(f->dwFourCC==VX_FOURCC_YUY2) return 1+VXO_FMT_YUY2;
  if(f->dwFourCC==VX_FOURCC_YV12) return 1+VXO_FMT_YV12; /* .880 (R10-130): planar and RGB always in the fixed mask */
  if(f->dwFourCC==VX_FOURCC_I420||f->dwFourCC==VX_FOURCC_IYUV) return 1+VXO_FMT_I420;
  return 0;
 }
 if(f->dwFlags==DDPF_RGB&&!f->dwRGBAlphaBitMask) {
  if(f->dwRGBBitCount==16&&f->dwRBitMask==0xF800UL&&f->dwGBitMask==0x7E0UL&&f->dwBBitMask==0x1FUL) return 1+VXO_FMT_RGB16;
  if(f->dwRGBBitCount==16&&f->dwRBitMask==0x7C00UL&&f->dwGBitMask==0x3E0UL&&f->dwBBitMask==0x1FUL) return 1+VXO_FMT_RGB15;
  if(f->dwRGBBitCount==32&&f->dwRBitMask==0xFF0000UL&&f->dwGBitMask==0xFF00UL&&f->dwBBitMask==0xFFUL) return 1+VXO_FMT_RGB32;
 }
 return 0;
}
/* pitch of an overlay surface row and total bytes of its memory for a format, 0 pitch = not possible */
static DWORD ov_pitch(int f,DWORD w) {
 DWORD p;
 if(f==1+VXO_FMT_YV12||f==1+VXO_FMT_I420) p=(w+31)&~31UL;
 else if(f==1+VXO_FMT_RGB32) p=((w*4)+31)&~31UL;
 else p=((w*2)+31)&~31UL;
 return p;
}
/* v10.114: a surface made in the desktop's own pixel format has no HASPIXELFORMAT flag (DirectDraw leaves ddpfSurface unset): its format is the desktop's. An RGB32 overlay on a 32 bit desktop is exactly that case. */
static int ov_sfmt(LPDDRAWI_DDRAWSURFACE_LCL s,LPDDRAWI_DDRAWSURFACE_GBL g,int mask) {
 DDPIXELFORMAT pf; DWORD bpp;
 if(s->dwFlags&DDRAWISURF_HASPIXELFORMAT) return ov_fmt(&g->ddpfSurface,mask);
 bpp=hal->pFBHDA32->bpp;
 memset(&pf,0,sizeof(pf)); pf.dwSize=sizeof(pf); pf.dwFlags=DDPF_RGB; pf.dwRGBBitCount=bpp;
 if(bpp==32) {pf.dwRBitMask=0xFF0000UL; pf.dwGBitMask=0xFF00UL; pf.dwBBitMask=0xFFUL;}
 else if(bpp==16) {pf.dwRBitMask=0xF800UL; pf.dwGBitMask=0x7E0UL; pf.dwBBitMask=0x1FUL;}
 else return 0;
 return ov_fmt(&pf,mask);
}
/* The 3D-flag fix (after 0.800): a surface the 3D engine renders to or depth-tests with: a depth buffer, or DDSCAPS_3DDEVICE in a render format (X8R8G8B8 or R5G6B5).
 * DDSCAPS_3DDEVICE only says Direct3D may draw on the surface. At 8 bits a pixel (no render format of ours; the HAL device is offered for 16 and
 * 32 bits only) a program's Direct3D software device draws through Lock, and the surface is an ordinary 2D one. Every 3D-flagged surface used to
 * be held to the render-target rules: Jedi Knight's screen (caps 0x2218, a flip chain with the 3D flag, 640x480x8) was refused, DirectDraw
 * emulated it in system memory (it reported caps 0xAA38), and its every Lock failed with DDERR_CANTLOCKSURFACE (VXCUT8 v1.2 T7-T9). The game
 * decodes its cutscene frames into the locked screen, so only the frames with a new palette were drawn (VXSMKLOG: buffer 0). */
static int vx_rt3d(DWORD cap,const DDPIXELFORMAT *pf) {uint32_t f; if(cap&DDSCAPS_SYSTEMMEMORY) return 0; /* .810 (review of .809): a system-memory surface is never the engine's target or depth */ if(cap&DDSCAPS_ZBUFFER) return 1; return (cap&DDSCAPS_3DDEVICE)&&VX_D3D_format(pf,&f)&&(f==VX3DN_XRGB8888||f==VX3DN_RGB565||(f==VX3DN_TEX_ARGB8888&&!(cap&DDSCAPS_PRIMARYSURFACE)));} /* .852 (849I 36h): an A8R8G8B8 render target (CreateRenderTarget; GETFORMAT offers it) */
static const DDPIXELFORMAT *vx_pf(LPDDRAWI_DDRAWSURFACE_LCL l) {return (l->dwFlags&DDRAWISURF_HASPIXELFORMAT)?&l->lpGbl->ddpfSurface:&hal->ddpf;}
/* .810 (review of .809, B6): a surface description (DirectDraw 7's DDSURFACEDESC2) that asks for a cube map */
static int dd_cube(const DDSURFACEDESC *d) {return d&&d->dwSize>=sizeof(DDSURFACEDESC2)&&(((const DDSURFACEDESC2*)d)->ddsCaps.dwCaps2&DDSCAPS2_CUBEMAP);}
static DWORD VXCanCreate_impl(LPDDHAL_CANCREATESURFACEDATA p);
static DWORD WINAPI VXCanCreate_o(LPDDHAL_CANCREATESURFACEDATA p) {DWORD rc=VXCanCreate_impl(p);if(p)note2d(27,p->ddRVal,rc,p->lpDDSurfaceDesc?p->lpDDSurfaceDesc->ddsCaps.dwCaps:0,p->lpDDSurfaceDesc?p->lpDDSurfaceDesc->dwFlags:0,p->lpDDSurfaceDesc?(p->lpDDSurfaceDesc->dwWidth<<16|(p->lpDDSurfaceDesc->dwHeight&0xFFFF)):0);return rc;}
static DWORD VXCanCreate_impl(LPDDHAL_CANCREATESURFACEDATA p) {
 DWORD cap;
 if(p) p->ddRVal=DD_OK; /* v10.58t: DDraw pre-sets WASSTILLDRAWING; NOTHANDLED needs DD_OK */
 if(!p||!vx_bind_hal(p->lpDD)) return DDHAL_DRIVER_NOTHANDLED;
 if(!p->lpDDSurfaceDesc) return DDHAL_DRIVER_NOTHANDLED; /* E775 (outside audit, HAL-17) */
 cap=p->lpDDSurfaceDesc->ddsCaps.dwCaps;
 /* .818 (findings after VXCRACK on .816, lower items): an execute buffer (a vertex or index buffer) in video memory came down the 2D
  * surface path: accepted after a pixel-format check that means nothing for it, then given rows of its byte size times the desktop's bytes
  * a pixel (lPitch is its dwLinearSize: surface_bytes and every BUFFERBLT range read it), refused past 4 KB at 32 bpp. Now its own case: a
  * plain buffer of a size, nothing else asked of it, one block of that size (VXCreate) */
 if(cap&DDSCAPS_EXECUTEBUFFER) {
  if(cap&DDSCAPS_SYSTEMMEMORY) {p->ddRVal=DD_OK; return DDHAL_DRIVER_NOTHANDLED;}
  p->ddRVal=(!(cap&(DDSCAPS_TEXTURE|DDSCAPS_ZBUFFER|DDSCAPS_OVERLAY|DDSCAPS_PRIMARYSURFACE|DDSCAPS_FLIP|DDSCAPS_COMPLEX|DDSCAPS_3DDEVICE|DDSCAPS_NONLOCALVIDMEM))&&
             (p->lpDDSurfaceDesc->dwFlags&DDSD_WIDTH)&&p->lpDDSurfaceDesc->dwWidth)?DD_OK:DDERR_UNSUPPORTED;
  return DDHAL_DRIVER_HANDLED;
 }
 /* v10.169: a texture in video memory: 32-bit A8R8G8B8 or X8R8G8B8, power-of-two sides up to 1024, one level (no mipmaps). A system-memory
  * texture (a managed texture's copy) is the runtime's own. */
 if(hal->d3dhal_global&&(cap&DDSCAPS_TEXTURE)&&!(cap&DDSCAPS_SYSTEMMEMORY)) {
  uint32_t f;const DDPIXELFORMAT *pf=(p->lpDDSurfaceDesc->dwFlags&DDSD_PIXELFORMAT)?&p->lpDDSurfaceDesc->ddpfPixelFormat:&hal->ddpf;
  p->ddRVal=DDERR_UNSUPPORTED;
  /* v10.199: mipmapped textures (a complex chain of DDSCAPS_MIPMAP levels), L8, DXT1/3/5, up to 2048 */
  /* v10.456: ACCEL_D3D_RTTEX: + DDSCAPS_3DDEVICE (a render-target texture): X8R8G8B8 or R5G6B5, one level, not a cube map */
  if(!(cap&(DDSCAPS_ZBUFFER|DDSCAPS_OVERLAY|DDSCAPS_NONLOCALVIDMEM|DDSCAPS_PRIMARYSURFACE|DDSCAPS_FLIP))&&
     (!(cap&DDSCAPS_3DDEVICE)||(!(cap&DDSCAPS_MIPMAP)&&(!(cap&DDSCAPS_COMPLEX)||dd_cube(p->lpDDSurfaceDesc))&&VX_D3D_format(pf,&f)&&(f==VX3DN_XRGB8888||f==VX3DN_RGB565||f==VX3DN_TEX_ARGB8888)))&& /* .810 (B6): a cube map of render-target faces (COMPLEX: its six faces) */
     VX_D3D_format(pf,&f)&&VX_D3D_texture_ok(f,p->lpDDSurfaceDesc->dwWidth,p->lpDDSurfaceDesc->dwHeight)) p->ddRVal=DD_OK; /* v10.459: + A8R8G8B8 */
  else if(!VX_D3D_format(pf,&f)) p->ddRVal=DDERR_INVALIDPIXELFORMAT;
  /* v10.459: a render-target texture refused goes to the HAL event log with what it asked for (callback 32: caps; pixel format flags,
   * bits, red mask, alpha mask; w << 16 | h; mip count), the first 16 */
  /* E790 (board, E789: with the DirectX 8 interface on the textured draws of VXDX8 draw nothing and no texture load reaches the driver): any
   * texture refused here, the first 16 (callback 34: caps; pixel format flags | bits << 24; red mask or FOURCC; w << 16 | h) */
  if(p->ddRVal!=DD_OK&&!(cap&DDSCAPS_3DDEVICE)){static int n2;if(n2++<16)VX_D3D_log(34,(DWORD)p->ddRVal,cap,pf->dwFlags|(pf->dwRGBBitCount<<24),(pf->dwFlags&(DDPF_FOURCC|DDPF_D3DFORMAT))?pf->dwFourCC:pf->dwRBitMask,(p->lpDDSurfaceDesc->dwWidth<<16)|(p->lpDDSurfaceDesc->dwHeight&0xFFFF));}
  if(p->ddRVal!=DD_OK&&(cap&DDSCAPS_3DDEVICE)){static int n;if(n++<16){VX_D3D_log(32,(DWORD)p->ddRVal,cap,pf->dwFlags|(pf->dwRGBBitCount<<24),pf->dwRBitMask,pf->dwRGBAlphaBitMask);
   VX_D3D_log(33,(DWORD)p->ddRVal,p->lpDDSurfaceDesc->dwFlags,(p->lpDDSurfaceDesc->dwWidth<<16)|(p->lpDDSurfaceDesc->dwHeight&0xFFFF),(p->lpDDSurfaceDesc->dwFlags&DDSD_MIPMAPCOUNT)?p->lpDDSurfaceDesc->dwMipMapCount:0,0);}}
  return DDHAL_DRIVER_HANDLED;
 }
 if(hal->d3dhal_global&&vx_rt3d(cap,(p->lpDDSurfaceDesc->dwFlags&DDSD_PIXELFORMAT)?&p->lpDDSurfaceDesc->ddpfPixelFormat:&hal->ddpf)) { /* The 3D-flag fix (after 0.800): render formats and depth buffers only */
  uint32_t f;const DDPIXELFORMAT *pf=(p->lpDDSurfaceDesc->dwFlags&DDSD_PIXELFORMAT)?&p->lpDDSurfaceDesc->ddpfPixelFormat:&hal->ddpf;
  DWORD w=p->lpDDSurfaceDesc->dwWidth,h=p->lpDDSurfaceDesc->dwHeight;
  p->ddRVal=DDERR_UNSUPPORTED;
  /* v10.166: the primary (alone, or with its flip chain) as a render target: display size and format; a chain needs the display start to move.
   * Its surface description carries no width or height. Other targets stay single local surfaces. */
  if(cap&DDSCAPS_PRIMARYSURFACE) {w=hal->pFBHDA32->width;h=hal->pFBHDA32->height;}
  if((cap&(DDSCAPS_FLIP|DDSCAPS_COMPLEX))&&(!(cap&DDSCAPS_PRIMARYSURFACE)||(cap&DDSCAPS_ZBUFFER)||!flip_ok())) return DDHAL_DRIVER_HANDLED;
  if((cap&DDSCAPS_PRIMARYSURFACE)&&(hal->pFBHDA32->pitch&31)) return DDHAL_DRIVER_HANDLED; /* .900A (R10-391): CreateSurface refuses this primary as a target (pitch not a multiple of 32): so does CanCreateSurface */
  if(!(cap&(DDSCAPS_OVERLAY|DDSCAPS_TEXTURE|DDSCAPS_SYSTEMMEMORY|DDSCAPS_NONLOCALVIDMEM))&&
     VX_D3D_format(pf,&f)&&((cap&DDSCAPS_ZBUFFER)?VX3DN_IS_DEPTH(f):(f==1||f==2||(f==VX3DN_TEX_ARGB8888&&!(cap&DDSCAPS_PRIMARYSURFACE))))&&w&&w<=2048&&h&&h<=2048)p->ddRVal=DD_OK; /* .852 (36h): + A8R8G8B8 offscreen */
  return DDHAL_DRIVER_HANDLED;
 }
 /* v10.59: system-memory surfaces are the runtime's own business (their blits are handled in VXBlit) */
 if(cap&DDSCAPS_SYSTEMMEMORY) {p->ddRVal=DD_OK; return DDHAL_DRIVER_NOTHANDLED;}
 if((cap&DDSCAPS_OVERLAY)&&!(cap&(DDSCAPS_TEXTURE|DDSCAPS_ZBUFFER|DDSCAPS_NONLOCALVIDMEM|DDSCAPS_PRIMARYSURFACE))&&hal->cb32.UpdateOverlay) {
  /* v10.106: overlay surfaces (and their flip chains: the overlay flips by its own start address, not the display's) */
  int m=ov_m,f; DWORD w=p->lpDDSurfaceDesc->dwWidth,pitch;
  if(!(m&3)) {p->ddRVal=DDERR_UNSUPPORTED; return DDHAL_DRIVER_HANDLED;}
  if(!(f=ov_fmt((p->lpDDSurfaceDesc->dwFlags&DDSD_PIXELFORMAT)?&p->lpDDSurfaceDesc->ddpfPixelFormat:&hal->ddpf,m))) {p->ddRVal=DDERR_INVALIDPIXELFORMAT; return DDHAL_DRIVER_HANDLED;} /* .862 (REVIEW_860F 67e): no pixel format given: the desktop's, as the texture and 3D tests (ov_sfmt allows it) */
  pitch=ov_pitch(f,w);
  if(!w||(w&1)||w>2048||!p->lpDDSurfaceDesc->dwHeight||(DWORD)p->lpDDSurfaceDesc->dwHeight>2048|| /* .706 (a review of .703): and not 0 rows */ pitch>0x1FFFUL||((f==1+VXO_FMT_YV12||f==1+VXO_FMT_I420)&&((DWORD)p->lpDDSurfaceDesc->dwHeight&1))) {p->ddRVal=DDERR_INVALIDPARAMS; return DDHAL_DRIVER_HANDLED;}
  p->ddRVal=DD_OK; return DDHAL_DRIVER_HANDLED;
 }
 if(cap&(DDSCAPS_OVERLAY|DDSCAPS_TEXTURE|DDSCAPS_ZBUFFER|DDSCAPS_NONLOCALVIDMEM)) {p->ddRVal=DDERR_UNSUPPORTED; return DDHAL_DRIVER_HANDLED;}
 /* v10.59: a flip chain (primary + back buffers) is allowed when the display start address can be moved */
 if(cap&(DDSCAPS_FLIP|DDSCAPS_COMPLEX)) if(!flip_ok()) {p->ddRVal=(cap&DDSCAPS_FLIP)?DDERR_NOFLIPHW:DDERR_UNSUPPORTED; return DDHAL_DRIVER_HANDLED;}
 if(p->bIsDifferentPixelFormat&&!format(&p->lpDDSurfaceDesc->ddpfPixelFormat,hal->pFBHDA32->bpp)) {p->ddRVal=DDERR_INVALIDPIXELFORMAT; return DDHAL_DRIVER_HANDLED;}
 /* .880 (R10-135): CreateSurface's pitch rule here too (rows a multiple of 16 bytes, at most 0x3FF0): DirectDraw committed a too-wide
  * offscreen surface to video memory and CreateSurface then failed it (INVALIDPARAMS) instead of DirectDraw falling back to system memory */
 {const DWORD bb=hal->pFBHDA32->bpp>=8?hal->pFBHDA32->bpp/8:1;
  if(!(cap&(DDSCAPS_SYSTEMMEMORY|DDSCAPS_PRIMARYSURFACE|DDSCAPS_EXECUTEBUFFER))&&(p->lpDDSurfaceDesc->dwFlags&DDSD_WIDTH)&&p->lpDDSurfaceDesc->dwWidth>0x3FF0UL/bb) {p->ddRVal=DDERR_UNSUPPORTED; return DDHAL_DRIVER_HANDLED;}}
 p->ddRVal=DD_OK; return DDHAL_DRIVER_HANDLED;
}
static DWORD VXCreate_impl(LPDDHAL_CREATESURFACEDATA p);
static DWORD WINAPI VXCreate_o(LPDDHAL_CREATESURFACEDATA p) {DWORD t=VX_dd_tsc(),rc;if(p&&p->lpDDSurfaceDesc&&(p->lpDDSurfaceDesc->ddsCaps.dwCaps&DDSCAPS_PRIMARYSURFACE)){lr_lock_open=0;lr_lock_n=0;} /* .900K (the review of .900I, R10-450): a new primary has no Lock open (a count leaked by a failed Unlock or a killed process stopped the union being forgotten for good) */rc=VXCreate_impl(p);VX_frame_add(4,VX_dd_tsc()-t);ft_count(2);if(p)note2d(26,p->ddRVal,rc,(p->dwSCnt&&p->lplpSList&&p->lplpSList[0])?p->lplpSList[0]->ddsCaps.dwCaps:0,p->dwSCnt,(p->dwSCnt&&p->lplpSList&&p->lplpSList[0]&&p->lplpSList[0]->lpGbl)?((DWORD)p->lplpSList[0]->lpGbl->wWidth<<16|p->lplpSList[0]->lpGbl->wHeight):0);return rc;}
static DWORD VXCreate_impl(LPDDHAL_CREATESURFACEDATA p) {
 DWORD i,pitch;
 if(p) p->ddRVal=DD_OK; /* v10.58t: DDraw pre-sets WASSTILLDRAWING; NOTHANDLED needs DD_OK */
 if(!p||!vx_bind_hal(p->lpDD)) return DDHAL_DRIVER_NOTHANDLED;
 if(p->dwSCnt&&!p->lplpSList) return DDHAL_DRIVER_NOTHANDLED; /* E775 (outside audit, HAL-17): the list and every entry tested before any is read */
 for(i=0;i<p->dwSCnt;i++)if(!p->lplpSList[i]||!p->lplpSList[i]->lpGbl) return DDHAL_DRIVER_NOTHANDLED;
 for(i=0;i<p->dwSCnt;i++) {
  LPDDRAWI_DDRAWSURFACE_GBL g=p->lplpSList[i]->lpGbl;
  if(p->lplpSList[i]->ddsCaps.dwCaps&DDSCAPS_EXECUTEBUFFER) { /* .818: a buffer: a size and nothing else (VXCanCreate) */
   if(!(p->lplpSList[i]->ddsCaps.dwCaps&DDSCAPS_SYSTEMMEMORY)&&!(g->dwLinearSize?g->dwLinearSize:(DWORD)g->wWidth)){p->ddRVal=DDERR_INVALIDPARAMS;return DDHAL_DRIVER_HANDLED;}
   continue;
  }
  if(hal->d3dhal_global&&vx_rt3d(p->lplpSList[i]->ddsCaps.dwCaps,vx_pf(p->lplpSList[i]))&&!VX_D3D_rt_texture(p->lplpSList[i])) { /* the 3D-flag fix */ /* v10.456: a render-target texture is checked as a texture */
   uint32_t f;const DDPIXELFORMAT *pf=(p->lplpSList[i]->dwFlags&DDRAWISURF_HASPIXELFORMAT)?&g->ddpfSurface:&hal->ddpf;
   if(!VX_D3D_format(pf,&f)||!g->wWidth||g->wWidth>2048||!g->wHeight||g->wHeight>2048){p->ddRVal=DDERR_INVALIDPIXELFORMAT;return DDHAL_DRIVER_HANDLED;}
   if(p->lplpSList[i]->ddsCaps.dwCaps&(DDSCAPS_OVERLAY|DDSCAPS_TEXTURE|DDSCAPS_SYSTEMMEMORY|DDSCAPS_NONLOCALVIDMEM)){p->ddRVal=DDERR_UNSUPPORTED;return DDHAL_DRIVER_HANDLED;}
   if((p->lplpSList[i]->ddsCaps.dwCaps&(DDSCAPS_FLIP|DDSCAPS_COMPLEX))&&((p->lplpSList[i]->ddsCaps.dwCaps&DDSCAPS_ZBUFFER)||(!(p->lplpSList[i]->ddsCaps.dwCaps&DDSCAPS_PRIMARYSURFACE)&&((DWORD)g->wWidth!=hal->pFBHDA32->width||(DWORD)g->wHeight!=hal->pFBHDA32->height))||!flip_ok())){p->ddRVal=DDERR_UNSUPPORTED;return DDHAL_DRIVER_HANDLED;} /* v10.166: 3D flip chains are display-sized */
   if((p->lplpSList[i]->ddsCaps.dwCaps&DDSCAPS_ZBUFFER)?!VX3DN_IS_DEPTH(f):(f!=1&&f!=2&&!(f==VX3DN_TEX_ARGB8888&&!(p->lplpSList[i]->ddsCaps.dwCaps&DDSCAPS_PRIMARYSURFACE)))){p->ddRVal=DDERR_INVALIDPIXELFORMAT;return DDHAL_DRIVER_HANDLED;} /* .852 (36h, its review): an A8R8G8B8 render target made too, as CanCreateSurface offers it */
   if((p->lplpSList[i]->ddsCaps.dwCaps&DDSCAPS_PRIMARYSURFACE)&&(hal->pFBHDA32->pitch&31)){p->ddRVal=DDERR_UNSUPPORTED;return DDHAL_DRIVER_HANDLED;}
  }
  if(hal->d3dhal_global&&(p->lplpSList[i]->ddsCaps.dwCaps&(DDSCAPS_TEXTURE|DDSCAPS_SYSTEMMEMORY))==DDSCAPS_TEXTURE) { /* v10.169 */
   uint32_t f;const DDPIXELFORMAT *pf=(p->lplpSList[i]->dwFlags&DDRAWISURF_HASPIXELFORMAT)?&g->ddpfSurface:&hal->ddpf;
   if(!VX_D3D_format(pf,&f)||!VX_D3D_texture_ok(f,g->wWidth,g->wHeight)||(p->lplpSList[i]->ddsCaps.dwCaps&(DDSCAPS_ZBUFFER|DDSCAPS_OVERLAY|DDSCAPS_NONLOCALVIDMEM|DDSCAPS_PRIMARYSURFACE))||
      ((p->lplpSList[i]->ddsCaps.dwCaps&DDSCAPS_3DDEVICE)&&!VX_D3D_rt_texture(p->lplpSList[i]))){p->ddRVal=DDERR_UNSUPPORTED;return DDHAL_DRIVER_HANDLED;} /* v10.199: mip levels allowed; v10.456: a render-target texture */
   continue;
  }
  if(p->lplpSList[i]->ddsCaps.dwCaps&DDSCAPS_OVERLAY) continue; /* v10.106 */
  /* v10.279 (review): a system-memory surface is not limited by the engine's pitch (the VxD declines it; the CPU copies it): it was
   * refused here with the desktop's bytes per pixel, not its own (a 5000-pixel 565 surface on a 32 bpp desktop counted 20000 bytes) */
  if(p->lplpSList[i]->ddsCaps.dwCaps&DDSCAPS_SYSTEMMEMORY) continue;
  pitch=(((DWORD)g->wWidth*(hal->pFBHDA32->bpp/8))+15)&~15UL; /* v10.277: rows a multiple of 16 bytes (the 2D engine's pitch, VXKEY) */
  if(pitch>0x3FF0UL) {p->ddRVal=DDERR_INVALIDPARAMS; return DDHAL_DRIVER_HANDLED;}
 }
 for(i=0;i<p->dwSCnt;i++) {
  LPDDRAWI_DDRAWSURFACE_GBL g=p->lplpSList[i]->lpGbl;
  if(p->lplpSList[i]->ddsCaps.dwCaps&DDSCAPS_EXECUTEBUFFER) { /* .818: its dwLinearSize kept (it shares lPitch's place); one block of it, 256-byte rounded */
   if(!(p->lplpSList[i]->ddsCaps.dwCaps&DDSCAPS_SYSTEMMEMORY)&&!g->fpVidMem){DWORD n=g->dwLinearSize?g->dwLinearSize:(DWORD)g->wWidth;
    if(n>hal->vramSize){p->ddRVal=DDERR_INVALIDPARAMS;return DDHAL_DRIVER_HANDLED;} /* .880 (R10-101): refused before the rounding (near 4 GB it wrapped to 0 with dwLinearSize still huge) */
    g->dwLinearSize=n;g->fpVidMem=DDHAL_PLEASEALLOC_BLOCKSIZE;g->dwBlockSizeX=(n+255UL)&~255UL;g->dwBlockSizeY=1;p->lplpSList[i]->dwReserved1=0;}
   continue;
  }
  if(hal->d3dhal_global&&vx_rt3d(p->lplpSList[i]->ddsCaps.dwCaps,vx_pf(p->lplpSList[i]))&&!VX_D3D_rt_texture(p->lplpSList[i])) { /* the 3D-flag fix */ /* v10.456: a render-target texture gets the texture's rows (below) */
   uint32_t f;const DDPIXELFORMAT *pf=(p->lplpSList[i]->dwFlags&DDRAWISURF_HASPIXELFORMAT)?&g->ddpfSurface:&hal->ddpf;
   VX_D3D_format(pf,&f);
   if(g->dwGlobalFlags&VX_GBL_ISCLIENTMEM) continue; /* .885 (CRITIQUE_R14C_884 R10-226): the application's memory keeps its own pitch */
   if((p->lplpSList[i]->ddsCaps.dwCaps&(DDSCAPS_FLIP|DDSCAPS_BACKBUFFER))&&(DWORD)g->wWidth==hal->pFBHDA32->width&&(DWORD)g->wHeight==hal->pFBHDA32->height&&VX_D3D_format_bytes(f)*8UL==hal->pFBHDA32->bpp) {if(!(p->lplpSList[i]->ddsCaps.dwCaps&DDSCAPS_PRIMARYSURFACE))g->lPitch=hal->pFBHDA32->pitch;} /* .885 (R10-226): the scanout pitch only for a chain member the display could show (its size and pixel size); a windowed DirectX 8 back buffer wider than the desktop or of another depth gets its own rows below */ /* v10.166: a 3D back buffer has the scanout pitch (the display start moves between whole screens) */
   else if(!(p->lplpSList[i]->ddsCaps.dwCaps&DDSCAPS_PRIMARYSURFACE))g->lPitch=((DWORD)g->wWidth*VX_D3D_format_bytes(f)+31)&~31UL;
   continue;
  }
  if(hal->d3dhal_global&&(p->lplpSList[i]->ddsCaps.dwCaps&(DDSCAPS_TEXTURE|DDSCAPS_SYSTEMMEMORY))==DDSCAPS_TEXTURE) { /* v10.169: the sampler takes rows of width*bytes per texel */
   uint32_t f=VX3DN_XRGB8888;const DDPIXELFORMAT *pf=(p->lplpSList[i]->dwFlags&DDRAWISURF_HASPIXELFORMAT)?&g->ddpfSurface:&hal->ddpf;VX_D3D_format(pf,&f);
   /* v10.199: a DXT surface reports its linear size in lPitch (dwLinearSize), as XP's driver does. v10.200: other rows at least 32 bytes */
   g->lPitch=VX_RAW_IS_DXT(f)?VX_D3D_texture_packed(f,g->wWidth)*VX_D3D_texture_rows(f,g->wHeight):VX_D3D_texture_pitch(f,g->wWidth);g->dwReserved1=0;continue;}
  if(p->lplpSList[i]->ddsCaps.dwCaps&DDSCAPS_OVERLAY) { /* v10.106: QWORD-pair aligned rows; v10.108: planar surfaces (Y plane, then two quarter-size planes) ask DirectDraw for a block of the whole size */
   int f=ov_sfmt(p->lplpSList[i],g,ov_m);
   g->lPitch=f?ov_pitch(f,(DWORD)g->wWidth):(((DWORD)g->wWidth*2)+31)&~31UL;
   if(f==1+VXO_FMT_YV12||f==1+VXO_FMT_I420) {g->fpVidMem=DDHAL_PLEASEALLOC_BLOCKSIZE; g->dwBlockSizeX=((DWORD)g->lPitch*(DWORD)g->wHeight*3UL/2UL+255UL)&~255UL; g->dwBlockSizeY=1;}
   continue;
  }
  if(!(p->lplpSList[i]->ddsCaps.dwCaps&DDSCAPS_PRIMARYSURFACE)) {
   /* back buffers must have the scanout pitch (the display start address moves between whole screens) */
   if(g->dwGlobalFlags&VX_GBL_ISCLIENTMEM) ; /* .885 (R10-226): the application's memory keeps its own pitch (decided first) */
   else if((p->lplpSList[i]->ddsCaps.dwCaps&(DDSCAPS_FLIP|DDSCAPS_BACKBUFFER))&&!(p->lplpSList[i]->ddsCaps.dwCaps&DDSCAPS_SYSTEMMEMORY)&&(DWORD)g->wWidth==hal->pFBHDA32->width&&(DWORD)g->wHeight==hal->pFBHDA32->height&&
           (!(p->lplpSList[i]->dwFlags&DDRAWISURF_HASPIXELFORMAT)||g->ddpfSurface.dwRGBBitCount==hal->pFBHDA32->bpp)) g->lPitch=hal->pFBHDA32->pitch; /* .885 (R10-226): video memory, the display's size and depth */
   else if((p->lplpSList[i]->ddsCaps.dwCaps&DDSCAPS_SYSTEMMEMORY)&&(p->lplpSList[i]->dwFlags&DDRAWISURF_HASPIXELFORMAT)&&(g->ddpfSurface.dwFlags&DDPF_RGB)&&
           (g->ddpfSurface.dwRGBBitCount==16||g->ddpfSurface.dwRGBBitCount==32)&&!g->fpVidMem&&!(g->dwGlobalFlags&VX_GBL_ISCLIENTMEM)) g->lPitch= /* .880 (R10-125): not the application's own memory (DDSD_LPSURFACE | DDSD_PITCH: its pitch is its rows') */(((DWORD)g->wWidth*(g->ddpfSurface.dwRGBBitCount/8))+15)&~15UL; /* v10.169: a 32-bit texture copy on a 16-bit desktop */
   /* .810 (review of .809, second pass #17): any other system-memory surface (8 or 24 bits, L8, DXT, ...) keeps the pitch DirectDraw gave it:
    * the line below gave it the desktop's bytes a pixel */
   else if(p->lplpSList[i]->ddsCaps.dwCaps&DDSCAPS_SYSTEMMEMORY) ;
   /* v10.277 (VXKEY, board): the 2D engine takes a pitch in 16-byte steps (its pitch field's low bit is not used): a surface whose rows
    * were rounded to 8 bytes only (an odd width at 32 bpp, a width of 4n+1..4n+3 at 16 bpp) was filled and copied with the next lower
    * multiple of 16, so a keyed copy of the sample framework's text surfaces came out sheared (Tunnel's statistics line) and a fill left
    * the end of the last row. Rows are now a multiple of 16 bytes; the VxD declines any other pitch (DirectDraw's software does it). */
   else g->lPitch=(((DWORD)g->wWidth*(hal->pFBHDA32->bpp/8))+15)&~15UL;
  }
 }
 /* v10.179: every video-memory block a multiple of 256 bytes. DirectDraw's linear heap packs blocks end to end and does not apply
  * dwZBufferAlign / dwOffscreenAlign, so a surface whose size is not a multiple of 256 put the next one off the 3D engine's 256-byte
  * base alignment (VXDX7 --wintune, v10.178: a 292x223 X8R8G8B8 back buffer of 264032 bytes, then the Z buffer after it refused by
  * CreateSurfaceEx with DDERR_UNSUPPORTED). The heap starts on a 256-byte boundary (dddrv.c), so with every block rounded every block
  * starts on one. Overlays keep their own block size, system memory and the primary are not from the heap. */
 for(i=0;i<p->dwSCnt;i++) {
  LPDDRAWI_DDRAWSURFACE_GBL g=p->lplpSList[i]->lpGbl;DWORD c=p->lplpSList[i]->ddsCaps.dwCaps;
  /* v10.245: a D24S8 depth buffer's block holds its stencil plane too, whatever VX_HEAP_ROUND says */
  if((c&DDSCAPS_ZBUFFER)&&!(c&(DDSCAPS_SYSTEMMEMORY|DDSCAPS_NONLOCALVIDMEM))&&!g->fpVidMem&&g->lPitch>0) {
   uint32_t f;const DDPIXELFORMAT *pf=(p->lplpSList[i]->dwFlags&DDRAWISURF_HASPIXELFORMAT)?&g->ddpfSurface:&hal->ddpf;
   if(VX_D3D_format(pf,&f)&&f==VX3DN_D24S8){g->fpVidMem=DDHAL_PLEASEALLOC_BLOCKSIZE;g->dwBlockSizeX=VX3DN_SPLANE_BLOCK(g->lPitch,g->wWidth,g->wHeight);g->dwBlockSizeY=1;g->dwReserved1=0;continue;}
   if(VX_D3D_format(pf,&f)&&f==VX3DN_D16){g->fpVidMem=DDHAL_PLEASEALLOC_BLOCKSIZE;g->dwBlockSizeX=VX3DN_Z16_BLOCK(g->lPitch,g->wWidth,g->wHeight);g->dwBlockSizeY=1;g->dwReserved1=0;continue;} /* v10.295: and its Coarse Z storage */
  }
  /* review: overlays and 2D flip chains rounded too (a 1680x1050x16 back buffer is 3528000 bytes, a 360x270 YUY2 overlay 198720: 64 past a
   * 256 multiple, so every block after them was off the 3D engine's alignment); a planar overlay's whole block is rounded where it is set */
  if((c&(DDSCAPS_PRIMARYSURFACE|DDSCAPS_SYSTEMMEMORY|DDSCAPS_NONLOCALVIDMEM))||g->fpVidMem||g->lPitch<=0) continue;
  {DWORD bytes=(DWORD)g->lPitch*(DWORD)g->wHeight;uint32_t f;const DDPIXELFORMAT *pf=(p->lplpSList[i]->dwFlags&DDRAWISURF_HASPIXELFORMAT)?&g->ddpfSurface:&hal->ddpf;
   if((c&DDSCAPS_TEXTURE)&&VX_D3D_format(pf,&f)&&VX_RAW_IS_DXT(f))bytes=VX_D3D_texture_pitch(f,g->wWidth)*VX_D3D_texture_rows(f,g->wHeight); /* v10.199: the linear size; v10.200: spread rows */
   p->lplpSList[i]->dwReserved1=0;
   /* v10.310: a DXT mip chain's top level (the list's first, each next one half the size): a block for every level, laid out as the
    * sampler reads them (dxt_publish) */
   /* .853 (REVIEW_852A 42d, the 40d decision; VXDX8 16): any texture's mip chain (not a cube map's) gets that block, not only a DXT one:
    * its other levels are copied there when the heap put them where the engine's level offsets cannot reach (vx_d3d_hal.c chain_placed) */
   if(!i&&p->dwSCnt>1&&(c&DDSCAPS_TEXTURE)&&(c&DDSCAPS_MIPMAP)&&VX_D3D_format(pf,&f)&&(VX_RAW_IS_DXT(f)||!(c&DDSCAPS_3DDEVICE))&& /* (.853 review: not a render-target texture: the engine's drawing into a lower level would never reach the block) */
      !(p->lplpSList[0]->lpSurfMore&&(p->lplpSList[0]->lpSurfMore->ddsCapsEx.dwCaps2&DDSCAPS2_CUBEMAP))) {
    DWORD j;int ok=1;extern uint32_t VX_D3D_chain_level(uint32_t,uint32_t,uint32_t,uint32_t);
    for(j=0;j<p->dwSCnt&&ok;j++){LPDDRAWI_DDRAWSURFACE_LCL l=p->lplpSList[j];LPDDRAWI_DDRAWSURFACE_GBL lg=l->lpGbl;uint32_t lf;DWORD w=g->wWidth>>j,h=g->wHeight>>j;if(!w)w=1;if(!h)h=1;
     if(!(l->ddsCaps.dwCaps&DDSCAPS_MIPMAP)||!(l->ddsCaps.dwCaps&DDSCAPS_TEXTURE)||!VX_D3D_format(vx_pf(l),&lf)||lf!=f|| /* .856 (REVIEW_854C 53i): a level in the desktop's own format has no HASPIXELFORMAT */lg->wWidth!=w||lg->wHeight!=h||j>=12)ok=0;}
    if(ok){bytes=VX_D3D_chain_level(f,g->wWidth,g->wHeight,p->dwSCnt);p->lplpSList[0]->dwReserved1=VX_DXTCHAIN;}}
   g->fpVidMem=DDHAL_PLEASEALLOC_BLOCKSIZE;g->dwBlockSizeX=(bytes+255UL)&~255UL;g->dwBlockSizeY=1;}
 }
 return DDHAL_DRIVER_NOTHANDLED; /* DirectDraw allocates the advertised heap. */
}
/* v10.466 (review): a surface can be locked again before it is unlocked (rectangles, other threads): the layout changes for the CPU
 * (DXT block rows packed, D24S8's depth and stencil merged) are made at the first Lock and undone at the last Unlock, not at each: a
 * second Lock packed packed rows again and the first Unlock spread them under the second. Outstanding Locks by surface (64; with the
 * table full a surface converts at each Lock and Unlock as before). */
#define LK_SURF 64
/* .869 (CRITIQUE_R8_866_U2 2-4, the fourth fresh review of .868): the layout slots under one table lock (lks_enter), not lock-free. Four
 * reviews in a row found another interleaving of the lock-free claim, count, reclaim and clear (fields of several words written apart
 * from the count: a stale writer, a late clearer, a sweeper against a live freer). Every look and change is now made under the lock,
 * which is held for a scan of 64 entries at most; a holder whose process ended is taken over after 2 s, any holder after 10 s (counted:
 * vx_lks_stat[0]). States: 0 free; LKS_INIT, claimed by a first Lock that is converting (dxt_pack, splane_merge) until lks_ready;
 * 1..LKS_MAXN Locks counted; LKS_UNL, its last Unlock converting back (dxt_spread, splane_split) until lks_done. A Lock or Unlock that
 * finds its surface's slot in LKS_INIT or LKS_UNL waits outside the lock and looks again (U2-3: a second first Lock claimed a second
 * slot; U2-4: a Lock between the last Unlock's free and its conversion packed again or skipped the pack); a slot left in either state
 * for 5 s is freed (its converter died: vx_lks_stat[1]). lks_seq: each claim's number, in the handle lks_ready / lks_done take, so a
 * converter whose slot was freed and claimed again touches nothing. The write mark is read when the last count goes (U2-2: it was read
 * before the count settled, so a read-only last Unlock after a writer's came and went skipped the publish) */
static DWORD lks_gbl[LK_SURF],lks_pid[LK_SURF],lks_wr[LK_SURF],lks_n[LK_SURF],lks_t[LK_SURF],lks_seq[LK_SURF];static LONG lks_tok[LK_SURF]; /* .659: and the process's token (an ID given again) */
#define LKS_INIT 0xFFFFFFFEUL
#define LKS_UNL 0xFFFFFFFFUL
#define LKS_MAXN 0xFFF0UL
#define LKS_BUSY(n) ((n)==LKS_INIT||(n)==LKS_UNL)
/* .869 (fresh review of .869, 1 and 4): the owner's thread in the word; its process and thread written after it (lks_lk_tid last), and
 * a takeover only when lks_lk_tid names the word's owner (a waiter read a dead holder's process beside a live new owner's word); leaving
 * by a compare-exchange from its own thread (a holder taken over and then leaving freed the lock under the new owner). lks_enter_x(1):
 * this process ends (DLL_PROCESS_DETACH at process exit runs alone in it): a holder of this process is taken over at once (its thread was
 * ended inside) */
static volatile LONG lks_lk,lks_lk_gen,lks_lk_pub;static volatile DWORD lks_lk_pid,lks_lk_tid; /* lks_lk_gen: each hold's number (fourth review of .869: one thread taking and leaving over and over looked like one hold 10 s long) */ /* (third review of .869, 2: the detach mark is lks_enter_x's argument, not shared data) */uint32_t vx_lks_stat[4]; /* [0] the table lock taken over, [1] a converting slot freed after 5 s, [2] waits for a converting slot */
/* .869 (second review of .869): the thread read before the process (the owner writes them the other way round, so a thread that names
 * the word's owner means the process read after it is that owner's: read the other way, a stale ended process beside a new live owner's
 * thread took the lock from it); the wait timed from when the present owner was first seen (losing to several short holders added up
 * to a takeover of a live one) */
static void lks_enter_x(int detach) {const LONG me=(LONG)GetCurrentThreadId();const DWORD mp=GetCurrentProcessId();DWORD t0=0;LONG seen=0,seen_gen=0;int n=0;
 for(;;){const LONG o=vx_cas(&lks_lk,me,0);
  if(!o){{const LONG g=InterlockedIncrement((LONG*)&lks_lk_gen);lks_lk_pid=mp;lks_lk_tid=(DWORD)me;lks_lk_pub=g;}return;}
  {const LONG gn=lks_lk_gen; /* timed per hold */
  if(!t0||o!=seen||gn!=seen_gen){t0=GetTickCount();seen=o;seen_gen=gn;}
  else{const LONG pb=lks_lk_pub;const DWORD el=GetTickCount()-t0,ot=lks_lk_tid,op=lks_lk_pid;const LONG g2=lks_lk_gen; /* (fifth review of .869: a hold publishes its number (lks_lk_pub) after its process and thread; read as published and unchanged around them, they are this hold's. A holder killed before publishing is taken over at 10 s only) */
   if(el>10000UL||(pb==gn&&g2==gn&&ot==(DWORD)o&&((el>2000UL&&op&&op!=mp&&pid_dead_t(op,1))||(detach&&op==mp)))){ /* (third review of .869, 1: 10 s whatever the thread names: a holder killed before writing it held the lock for good) */
    if(vx_cas(&lks_lk,me,o)==o){{const LONG g=InterlockedIncrement((LONG*)&lks_lk_gen);lks_lk_pid=mp;lks_lk_tid=(DWORD)me;lks_lk_pub=g;}vx_lks_stat[0]++;return;}t0=0;}}}
  if(++n<16)Sleep(0);else Sleep(1);}}
static void lks_enter(void) {lks_enter_x(0);}
static void lks_leave(void) {(void)vx_cas(&lks_lk,0,(LONG)GetCurrentThreadId());}
/* .873 (R10-25): lock_wanted under the table lock (a torn read of lock_pid / lock_tok skipped lock_on); this thread holding it already
 * reads as it stands (the lock does not nest) */
static int lock_wanted_l(DWORD pid) {int r;if(lks_lk==(LONG)GetCurrentThreadId())return lock_wanted(pid);lks_enter();r=lock_wanted(pid);lks_leave();return r;}
static volatile LONG lks_live; /* .886 (CRITIQUE_R14C_884 S110, live A/B S110): the slots in use (lks_n != 0), changed under the table lock, read without it */
static void lks_free_l(int i) {if(lks_n[i])lks_live--;lks_n[i]=0;lks_gbl[i]=0;lks_pid[i]=0;lks_wr[i]=0;} /* (under the lock) */
static void lks_reap_l(void) { /* (under the lock) this process ID's slots from an ended process given the same ID */
 const DWORD pid=GetCurrentProcessId();const LONG tok=VX_D3D_proc_token();int i;
 for(i=0;i<LK_SURF;i++)if(lks_n[i]&&lks_pid[i]==pid&&!TOK_SAME(lks_tok[i],tok))lks_free_l(i);}
/* .869 (fresh review of .869, 4): the ended processes' slots (a full table), looked for outside the lock (OpenProcess under it held every
 * other caller): the owners read under it, tested, then freed under it where owner and token still match */
static void lks_reap_others(void) {DWORD op[LK_SURF];LONG ot[LK_SURF];int i,k,no=0;const DWORD me=GetCurrentProcessId();
 lks_enter();for(i=0;i<LK_SURF;i++)if(lks_n[i]&&lks_pid[i]!=me){for(k=0;k<no;k++)if(op[k]==lks_pid[i]&&ot[k]==lks_tok[i])break;if(k==no){op[no]=lks_pid[i];ot[no]=lks_tok[i];no++;}}lks_leave();
 for(k=0;k<no;k++)if(pid_dead_t(op[k],ot[k])){lks_enter();for(i=0;i<LK_SURF;i++)if(lks_n[i]&&lks_pid[i]==op[k]&&lks_tok[i]==ot[k])lks_free_l(i);lks_leave();}}
static int lks_at_l(DWORD g,DWORD pid) {const LONG t=VX_D3D_proc_token();int i;for(i=0;i<LK_SURF;i++)if(lks_n[i]&&lks_gbl[i]==g&&lks_pid[i]==pid&&TOK_SAME(lks_tok[i],t))return i;return -1;} /* (fourth review: and token, as pa_at_l) */
/* a converting slot found: 1 wait and look again, 0 freed (left 5 s) */
static int lks_wait_l(int i) {if(GetTickCount()-lks_t[i]>5000UL){lks_free_l(i);vx_lks_stat[1]++;return 0;}vx_lks_stat[2]++;return 1;}
static void lks_drop(DWORD pid,int detach) {int i;lks_enter_x(detach);for(i=0;i<LK_SURF;i++)if(lks_n[i]&&lks_pid[i]==pid)lks_free_l(i);lks_leave();}
/* .518 (audit): only the surfaces whose layout a Lock changes are counted (DXT rows packed, a D24S8's planes merged): ordinary video
 * surfaces no longer fill the table, and one that needs the count and finds the table full is refused (SURFACEBUSY) before anything is
 * converted (a full table converted at each Lock and Unlock: the first Unlock spread the rows under a mapping still open) */
static int dxt_level(LPDDRAWI_DDRAWSURFACE_LCL s);
/* .843 (REVIEW_841K 10e): a DXT chain's lower level counted too (its Unlock publishes it into the chain: with two Locks the first Unlock
 * published while the second was still writing); a DXT surface's format looked at first, so no other texture searches the chains */
static int dxt_is(LPDDRAWI_DDRAWSURFACE_LCL s) {uint32_t f;return s&&s->lpGbl&&(s->ddsCaps.dwCaps&DDSCAPS_TEXTURE)&&(s->dwFlags&DDRAWISURF_HASPIXELFORMAT)&&VX_D3D_format(&s->lpGbl->ddpfSurface,&f)&&VX_RAW_IS_DXT(f);}
static int lks_needs(DDRAWI_DDRAWSURFACE_LCL *s) {DWORD a,b,n;if(!s||!s->lpGbl)return 0;if(dxt_rows(s,&a,&b,&n))return 1;if((dxt_is(s)||(s->ddsCaps.dwCaps&(DDSCAPS_TEXTURE|DDSCAPS_MIPMAP|DDSCAPS_VIDEOMEMORY))==(DDSCAPS_TEXTURE|DDSCAPS_MIPMAP|DDSCAPS_VIDEOMEMORY))&&dxt_level(s))return 1; /* .862 (REVIEW_860F 67b): any video-memory mip level a chain publishes (RGB565 / XRGB8888 since .853), not only DXT: two Locks, or a read-only one, republished it */{vx3dn_surface d;return splane(s,&d)&&s->lpGbl->dwReserved1!=VX_SPL_OWNED;}} /* E771 (outside audit of E768, item 10): a D24S8 surface only (splane): Z16 and D32 have no planes to merge, and 64 of them locked at once filled the table, so a DXT or D24S8 Lock after them was refused */
/* 1: this Lock is the surface's first (convert, then lks_ready(*h)), 0: another is outstanding (counted), -1: the table full (refuse),
 * -2: another thread's conversion running and the Lock asked not to wait (.873, CRITIQUE_R10_869_U2 R10-28: busy, the slot unchanged) */
static int lks_lock(DDRAWI_DDRAWSURFACE_LCL *s,int wr,int nowait,int *h) {DWORD g,pid;int i,pass=0;*h=-1;if(!lks_needs(s))return 1;
 g=(DWORD)s->lpGbl;pid=GetCurrentProcessId();
 for(;;){lks_enter();lks_reap_l();i=lks_at_l(g,pid);
  if(i>=0&&LKS_BUSY(lks_n[i])&&lks_wait_l(i)){lks_leave();if(nowait)return -2;Sleep(1);continue;}
  if(i>=0&&lks_n[i]){if(lks_n[i]>=LKS_MAXN){lks_leave();return -1;}lks_n[i]++;if(wr)lks_wr[i]=1;lks_leave();return 0;}
  for(i=0;i<LK_SURF;i++)if(!lks_n[i]){
    lks_t[i]=GetTickCount();lks_seq[i]=(lks_seq[i]+1UL)&0xFFFFFFUL;lks_wr[i]=wr!=0;lks_tok[i]=VX_D3D_proc_token();lks_gbl[i]=g;lks_pid[i]=pid;lks_live++;lks_n[i]=LKS_INIT; /* .869 (second review): the state last (a claimer ended between the stores left an INIT slot with no owner, never freed) */
    *h=(int)(lks_seq[i]<<7|(DWORD)i);lks_leave();return 1;}
  lks_leave();
  if(pass++)return -1; /* full after the ended processes' slots were given back */
  lks_reap_others();}}
/* h: lks_lock's or lks_unlock's handle (-1: none); the conversion done: LKS_INIT counts the first Lock, LKS_UNL frees the slot */
static void lks_conv_done(int h,DWORD from) {int i;if(h<0)return;i=h&127;lks_enter();if(lks_seq[i]==((DWORD)h>>7)&&lks_n[i]==from){if(from==LKS_INIT)lks_n[i]=1;else lks_free_l(i);}lks_leave();}
#define lks_ready(h) lks_conv_done((h),LKS_INIT)
#define lks_done(h) lks_conv_done((h),LKS_UNL)
/* 1: this Unlock is the surface's last (convert back, then lks_done(*h)), 0: another Lock is still outstanding */
static int lks_unlock(DDRAWI_DDRAWSURFACE_LCL *s,int *wr,int *trk,int *h) {DWORD g,pid;int i;*h=-1;if(wr)*wr=1;if(trk)*trk=0;if(!s||!s->lpGbl)return 1;
 if(!lks_live)return 1; /* .886 (S110; T887 noise, kept: .888): no slot in use: none can be this surface's (its own Lock would have made it, and DirectDraw does not run this surface's Lock and Unlock at once): the answer of i < 0 below, without the table lock and its scan */
 g=(DWORD)s->lpGbl;pid=GetCurrentProcessId();
 for(;;){lks_enter();i=lks_at_l(g,pid);if(i<0){lks_leave();return 1;}
  if(LKS_BUSY(lks_n[i])&&lks_wait_l(i)){lks_leave();Sleep(1);continue;}
  if(!lks_n[i]){lks_leave();return 1;}
  if(trk)*trk=1; /* .863 (REVIEW_862A 68a): trk, the surface has a layout slot (its Unlock may write: dxt_spread) */
  if(lks_n[i]>1UL){lks_n[i]--;lks_leave();return 0;}
  if(wr)*wr=lks_wr[i]!=0; /* .843: 0 when every Lock was read-only; .869 (U2-2): read as the last count goes */
  lks_n[i]=LKS_UNL;lks_t[i]=GetTickCount();*h=(int)(lks_seq[i]<<7|(DWORD)i);lks_leave();return 1;}}
/* .863 (REVIEW_862A 68e): a read-only Lock of a video-memory texture with no layout slot, recorded by thread and surface, so its Unlock
 * skips the texture strobe (only tracked surfaces knew they were read-only: every other texture's read-only Lock strobed). A writing
 * Lock of the surface by any thread clears its records (its Unlock then strobes); a full table records nothing (the Unlock strobes) */
#define RO_N 16
static LONG ro_tid[RO_N],ro_s[RO_N],ro_tok[RO_N];static DWORD ro_pid[RO_N];static volatile LONG ro_cnt; /* .870: under the layout slots' table lock (two words written apart, as the slots were); CRITIQUE_R9_868 M9: a thread's own freed at its end.
 * .875 (CRITIQUE_R10_872 R10-78): each record's process and token too: its process's detach clears them (Windows 98's ExitProcess sends no
 * thread detach for the other threads; a crash none), and a full table takes back ended processes' records. S47: ro_cnt, the records
 * there are: with none (games lock textures for writing) a writing Lock's clear and an Unlock's take skip the table lock */
static void ro_free_l(int k) {ro_s[k]=0;ro_tid[k]=0;ro_pid[k]=0;ro_tok[k]=0;InterlockedDecrement(&ro_cnt);}
static void ro_put(DDRAWI_DDRAWSURFACE_LCL *s) {const LONG t=(LONG)GetCurrentThreadId();const DWORD me=GetCurrentProcessId();const LONG tk=VX_D3D_proc_token();int k,pass;
 for(pass=0;pass<2;pass++){DWORD op[RO_N];LONG ot[RO_N];
  lks_enter();for(k=0;k<RO_N;k++)if(!ro_tid[k]){ro_tid[k]=t;ro_s[k]=(LONG)s;ro_pid[k]=me;ro_tok[k]=tk;InterlockedIncrement(&ro_cnt);lks_leave();return;}
  if(pass){lks_leave();return;}
  for(k=0;k<RO_N;k++){op[k]=ro_pid[k];ot[k]=ro_tok[k];}lks_leave();
  for(k=0;k<RO_N;k++)if(op[k]&&!pid_dead_t(op[k],ot[k]))op[k]=0; /* (OpenProcess outside the lock) */
  lks_enter();for(k=0;k<RO_N;k++)if(op[k]&&ro_tid[k]&&ro_pid[k]==op[k]&&ro_tok[k]==ot[k])ro_free_l(k);lks_leave();}}
static void ro_clear(DDRAWI_DDRAWSURFACE_LCL *s) {int k;if(!ro_cnt)return;lks_enter();for(k=0;k<RO_N;k++)if(ro_tid[k]&&ro_s[k]==(LONG)s)ro_free_l(k);lks_leave();}
static int ro_take(DDRAWI_DDRAWSURFACE_LCL *s) {const LONG t=(LONG)GetCurrentThreadId();int k,r=0;if(!ro_cnt)return 0;lks_enter();for(k=0;k<RO_N;k++)if(ro_tid[k]==t&&ro_s[k]==(LONG)s){ro_free_l(k);r=1;break;}lks_leave();return r;}
static void ro_thread_gone(void) {const LONG t=(LONG)GetCurrentThreadId();int k;if(!ro_cnt)return;lks_enter();for(k=0;k<RO_N;k++)if(ro_tid[k]==t)ro_free_l(k);lks_leave();}
static void ro_proc_gone(DWORD me,LONG tok,int force) {int k;lks_enter_x(force);for(k=0;k<RO_N;k++)if(ro_tid[k]&&ro_pid[k]==me&&TOK_SAME(ro_tok[k],tok))ro_free_l(k);lks_leave();} /* .875 (R10-78): at the process's detach */
static int ro_tex(DDRAWI_DDRAWSURFACE_LCL *s) {return s&&(s->ddsCaps.dwCaps&(DDSCAPS_VIDEOMEMORY|DDSCAPS_TEXTURE))==(DDSCAPS_VIDEOMEMORY|DDSCAPS_TEXTURE);}
static DWORD VXLock_impl(LPDDHAL_LOCKDATA p);
uint32_t vx_dd_buflock[3]; /* .814: Locks of buffers (execute-buffer surfaces: Direct3D's vertex and index buffers) [0], with DISCARDCONTENTS [1], with NOOVERWRITE [2] (QueryPhases 690-692) */
static DWORD WINAPI VXLock_o(LPDDHAL_LOCKDATA p) {DWORD rc,t=VX_dd_tsc();if(p&&p->lpDDSurface&&(p->lpDDSurface->ddsCaps.dwCaps&DDSCAPS_EXECUTEBUFFER)){vx_dd_buflock[0]++;if(p->dwFlags&0x2000UL)vx_dd_buflock[1]++;if(p->dwFlags&0x1000UL)vx_dd_buflock[2]++;}{int hs=0;if((!p||!p->lpDDSurface||!(p->lpDDSurface->ddsCaps.dwCaps&DDSCAPS_EXECUTEBUFFER))&&(hs=HOLD_SYNC(0,p?p->lpDDSurface:0))!=0){if(p)p->ddRVal=hs==2?DDERR_SURFACELOST:DDERR_WASSTILLDRAWING;return DDHAL_DRIVER_HANDLED;}} /* .575 */access_why=0xFFFFFFFFUL;rc=VXLock_impl(p);
 if(p&&!p->ddRVal&&p->lpDDSurface&&(p->lpDDSurface->ddsCaps.dwCaps&DDSCAPS_PRIMARYSURFACE)&&hal&&hal->pFBHDA32&&lr_size(hal->pFBHDA32->width,hal->pFBHDA32->height)){ /* .900CC: what the Unlock shows; .900I: a read-only Lock counted, not recorded */
  if(lr_lock_open<64)lr_lock_open++;
  if(p->dwFlags&DDLOCK_READONLY);else if(!p->bHasRect)lr_lock_n=-1;else if(lr_lock_n>=0){if(!lr_lock_n)lr_lock_rc=p->rArea;else{if(p->rArea.left<lr_lock_rc.left)lr_lock_rc.left=p->rArea.left;if(p->rArea.top<lr_lock_rc.top)lr_lock_rc.top=p->rArea.top;if(p->rArea.right>lr_lock_rc.right)lr_lock_rc.right=p->rArea.right;if(p->rArea.bottom>lr_lock_rc.bottom)lr_lock_rc.bottom=p->rArea.bottom;}lr_lock_n=1;}}
 VX_frame_add(1,VX_dd_tsc()-t);if(p)VX_D3D_trace(93,(DWORD)p->ddRVal,rc,tr_off(p->lpDDSurface),p->dwFlags,p->lpDDSurface?p->lpDDSurface->ddsCaps.dwCaps:0);ft_count(0);if(p)note2d(22,p->ddRVal,rc,p->lpDDSurface?p->lpDDSurface->ddsCaps.dwCaps:0,p->dwFlags,access_why);return rc;}
static DWORD VXLock_impl(LPDDHAL_LOCKDATA p) {
 vx2d_surface s; DWORD rc; int pa_opened=0; /* E776 (outside audit, HAL-15): this Lock opened a cursor bracket */
 if(p) p->ddRVal=DD_OK; /* v10.58t: DDraw pre-sets WASSTILLDRAWING; NOTHANDLED needs DD_OK */
 if(!p||!vx_bind_hal(p->lpDD)) return DDHAL_DRIVER_NOTHANDLED;
 /* .883 (T882AB): S61 (a buffer Lock without the waits) dumped (no gain) */
 if(!(p->dwFlags&DDLOCK_READONLY)){const int fw=front_wait(p->lpDDSurface,(p->dwFlags&DDLOCK_DONOTWAIT)!=0);if(fw==2){p->ddRVal=DDERR_WASSTILLDRAWING;vx_dd_blt_ans[1]++;return DDHAL_DRIVER_HANDLED;}if(!fw){p->ddRVal=DDERR_SURFACELOST;return DDHAL_DRIVER_HANDLED;}} /* .900A (R10-386): DDLOCK_DONOTWAIT never waits for the flip */ /* v10.384; v10.479 (review): as Blt */
 /* .885 (R10-221b, T884 VXDDFIX case 8: 0 "still drawing" in 1,500 no-wait Locks): DDLOCK_DONOTWAIT on a video surface while the engine is
  * busy answers WASSTILLDRAWING, as Blt's DONOTWAIT (the status query never waits) */
 if((p->dwFlags&DDLOCK_DONOTWAIT)&&p->lpDDSurface&&(p->lpDDSurface->ddsCaps.dwCaps&DDSCAPS_VIDEOMEMORY)&&access(3)==VX2D_BUSY){p->ddRVal=DDERR_WASSTILLDRAWING;vx_dd_blt_ans[1]++;return DDHAL_DRIVER_HANDLED;}
 if(!describe(p->lpDDSurface,&s)) {
  /* D32 and offscreen colour formats unlike the desktop are outside the
   * 2D descriptor helper. They still require the shared-engine loss fence
   * before the runtime can return a CPU mapping. */
  if(!p->lpDDSurface||!(p->lpDDSurface->ddsCaps.dwCaps&DDSCAPS_VIDEOMEMORY))return DDHAL_DRIVER_NOTHANDLED;
  /* v10.283 (review H1): every video surface's Lock waits for the engine (an asynchronous clear or blit, a 3D draw in flight), not only 3D ones;
   * v10.295: a depth surface locked for writing loses its Coarse Z records */
  rc=(p->dwFlags&DDLOCK_READONLY)?access(5):access_z(0,p->lpDDSurface); /* .862 (REVIEW_860F 67a): 5, the wait without the texture-strobe flag (nothing written) */
  if(!(p->lpDDSurface->ddsCaps.dwCaps&(DDSCAPS_3DDEVICE|DDSCAPS_ZBUFFER|DDSCAPS_TEXTURE))) {
   if(rc==VX2D_LOST) {p->ddRVal=DDERR_SURFACELOST; return DDHAL_DRIVER_HANDLED;}
   return DDHAL_DRIVER_NOTHANDLED;
  }
 } else if(s.offset) rc=access((p->dwFlags&DDLOCK_READONLY)?5:0); /* .868 (CRITIQUE_R8_866 R8-12): a read-only Lock of a described video surface: the wait without the texture strobe too */
 else {pa_reap();rc=access_begin();if(rc==VX2D_DONE){if(pa_count(p->lpDDSurface))pa_opened=1;else {(void)access(2);p->ddRVal=DDERR_WASSTILLDRAWING;return DDHAL_DRIVER_HANDLED;}}} /* .888 (CRITIQUE_R15A_887 R10-287): a bracket that cannot be recorded (16 slots in use) is ended and the Lock refused (it went ahead with the cursor free to draw into the primary the program was writing) */ /* .657: recorded, ended by its Unlock (a full table: ended now); .869 (U2-1): counted once, under the table lock */
 /* v10.58v: rc 0 is VX2D_SKIP (engine not in desktop mode; nothing is in flight, ops are synchronous). It used to be
  * reported as WASSTILLDRAWING, which made DirectDraw retry Lock forever. Only a lost engine blocks CPU access. */
 if(rc==VX2D_LOST) {p->ddRVal=DDERR_SURFACELOST; return DDHAL_DRIVER_HANDLED;}
 {int lh,first=lks_lock(p->lpDDSurface,!(p->dwFlags&DDLOCK_READONLY),(p->dwFlags&DDLOCK_DONOTWAIT)!=0,&lh); /* v10.466; .869: lh, the slot's handle until its conversion is done */
 if(first<0){if(pa_opened&&pa_uncount(p->lpDDSurface))(void)access(2);p->ddRVal=first==-2?DDERR_WASSTILLDRAWING:DDERR_SURFACEBUSY;return DDHAL_DRIVER_HANDLED;} /* .873 (R10-28): -2 busy */ /* .657: the refused Lock's bracket ended */ /* .518: no room to count it: refused before any conversion */
 if(first){dxt_pack(p->lpDDSurface);} /* v10.200; .880 (S53): DDLOCK_DISCARDCONTENTS of the whole surface, written (review of .880: a rectangle promises only that part is rewritten: the rest must be packed and kept; a read-only Lock writes nothing) */
 if(p->lpDDSurface&&(p->lpDDSurface->ddsCaps.dwCaps&DDSCAPS_ZBUFFER)&&p->lpDDSurface->lpGbl->dwReserved1!=VX_SPL_OWNED) { /* v10.245 */
  if(first)splane_merge(p->lpDDSurface);} /* .870 (CRITIQUE_R9_868 R9-6): no read-only marker (a read-only first Lock's late store hid a writer's: its stencil was not split back); the last Unlock splits on the slot's write mark */
 lks_ready(lh);} /* a writing Lock among them: split at the last Unlock; .869 (U2-3): the slot counted once its first Lock's conversion is done */
 if(ro_tex(p->lpDDSurface)){if(p->dwFlags&DDLOCK_READONLY)ro_put(p->lpDDSurface);else ro_clear(p->lpDDSurface);} /* .863 (68e) */
 return DDHAL_DRIVER_NOTHANDLED; /* runtime computes pointer and rect offset */
}
static DWORD VXUnlock_impl(LPDDHAL_UNLOCKDATA p,int *lh);
void VX_D3D_cka_touch(const void *); /* .900HA (S234): a keyed texture's copy remade after a write (vx_d3d_cka.inc) */
static DWORD WINAPI VXUnlock_o(LPDDHAL_UNLOCKDATA p) {DWORD rc,t=VX_dd_tsc();int lh=-1;access_why=0xFFFFFFFFUL;rc=VXUnlock_impl(p,&lh);lks_done(lh);if(p)VX_D3D_cka_touch(p->lpDDSurface); /* .900HA (S234) */ /* .869 (U2-4): the slot freed once the last Unlock's conversion is done, on every return */
 if(p&&p->lpDDSurface&&(p->lpDDSurface->ddsCaps.dwCaps&DDSCAPS_PRIMARYSURFACE)){if(lr_lock_open>0)lr_lock_open--; /* .900K: counted down on every Unlock (DirectDraw ends the Lock even when the answer is SURFACELOST) */if(p->ddRVal){if(!lr_lock_open)lr_lock_n=0;}else if(lr_lock_n){const RECT r0=lr_lock_rc;const int whole=lr_lock_n<0;if(!lr_lock_open)lr_lock_n=0;lr_after(p->lpDDSurface,whole?0:&r0,4);}} /* .900CC: the primary's writes shown; .900I (R10-450): the union kept while a Lock is open */
VX_frame_add(2,VX_dd_tsc()-t);if(p)VX_D3D_trace(94,(DWORD)p->ddRVal,rc,tr_off(p->lpDDSurface),0,p->lpDDSurface?p->lpDDSurface->ddsCaps.dwCaps:0);ft_count(1);if(p)note2d(23,p->ddRVal,rc,p->lpDDSurface?p->lpDDSurface->ddsCaps.dwCaps:0,0,access_why);return rc;}
static DWORD VXUnlock_impl(LPDDHAL_UNLOCKDATA p,int *lh) {
 if(p) p->ddRVal=DD_OK; /* v10.58t: DDraw pre-sets WASSTILLDRAWING; NOTHANDLED needs DD_OK */
 if(!p||!vx_bind_hal(p->lpDD)) return DDHAL_DRIVER_NOTHANDLED;
 {const int had=pa_uncount(p->lpDDSurface);if(had){(void)access(2);pa_reap();}} /* .871: SPD869 hard-coded */ /* .869 (SPD869, CRITIQUE_R8_866_U2 speed): the ended processes' records looked at by primary Unlocks (and Locks) only, not every surface's (an OpenProcess for each other process's record) */ /* .657: the bracket this surface's Lock opened, before
  * anything can return (a flip chain's front buffer is a 3D surface at offset 0: the loss return below skipped it); it was: describe
  * again, which a surface made invalid since the Lock refused */
 {int wr=1,trk=0;const int last=lks_unlock(p->lpDDSurface,&wr,&trk,lh),ro=ro_tex(p->lpDDSurface)&&ro_take(p->lpDDSurface); /* .518 (audit): the Lock's count retired with the surface lost too */
 int tch;
 if(!trk&&ro)wr=0; /* .863 (REVIEW_862A 68e): this thread's read-only Lock of an untracked texture */
 tch=last&&wr&&ro_tex(p->lpDDSurface);
 if(p->lpDDSurface&&(p->lpDDSurface->ddsCaps.dwCaps&DDSCAPS_VIDEOMEMORY)&&(p->lpDDSurface->ddsCaps.dwCaps&(DDSCAPS_3DDEVICE|DDSCAPS_ZBUFFER|DDSCAPS_TEXTURE))) {
  /* v10.368 (audit N11): the loss check only (status, action 3): Lock already waited for the engine, and the CPU's writes are done.
   * .862 (REVIEW_860F 67a): the last writing Unlock of a texture strobes it at the next same-state draw. .863 (REVIEW_862_QUICK 68e):
   * a texture with no layout slot (its Unlock writes nothing more) in the same call: action 6, the strobe flag with the status query */
  if(access(tch&&!trk?6:3)==VX2D_LOST){p->ddRVal=DDERR_SURFACELOST;
   /* .875 (CRITIQUE_R10_872 R10-80): the layout put back all the same when this was the last Lock (CPU work on mapped memory): the slot
    * already took the surface for linear (lks_unlock), and a DXT texture left packed or a depth surface left merged had the program's
    * reload after Restore written linear into the packed layout */
   if(last){if(wr||!dxt_level(p->lpDDSurface))dxt_spread(p->lpDDSurface);
    if((p->lpDDSurface->ddsCaps.dwCaps&DDSCAPS_ZBUFFER)&&p->lpDDSurface->lpGbl->dwReserved1!=VX_SPL_OWNED&&wr)splane_split(p->lpDDSurface);}
   return DDHAL_DRIVER_HANDLED;}}
 if(!last)return DDHAL_DRIVER_NOTHANDLED; /* v10.466: another Lock outstanding: converted back at the last */
 /* .843 (REVIEW_841K 10e): after read-only Locks only, a lower level is not published again (nothing changed); a level the Lock packed is still spread */
 if(wr||!dxt_level(p->lpDDSurface))dxt_spread(p->lpDDSurface);
 if(tch&&trk)(void)access(4); /* v10.200; .863 (REVIEW_862A 68a): a tracked texture's strobe after dxt_spread, the Unlock's own last writes (the spread rows, a moved level's copy into its chain): set before them, a draw between used it up on the old bytes */
 if(p->lpDDSurface&&(p->lpDDSurface->ddsCaps.dwCaps&DDSCAPS_ZBUFFER)&&p->lpDDSurface->lpGbl->dwReserved1!=VX_SPL_OWNED) { /* v10.245 */
  if(wr)splane_split(p->lpDDSurface);} /* .870 (R9-6): wr, any writing Lock among them (read as the last count went, U2-2) */
 } /* (.870: the depth split inside the block: it reads wr) */
 return DDHAL_DRIVER_NOTHANDLED;
}
static DWORD VXGetBltStatus_impl(LPDDHAL_GETBLTSTATUSDATA p);
static DWORD WINAPI VXGetBltStatus_o(LPDDHAL_GETBLTSTATUSDATA p) {DWORD rc=VXGetBltStatus_impl(p);if(p)note2d(24,p->ddRVal,rc,p->lpDDSurface?p->lpDDSurface->ddsCaps.dwCaps:0,p->dwFlags,(DWORD)p->lpDDSurface);return rc;}
static DWORD VXGetBltStatus_impl(LPDDHAL_GETBLTSTATUSDATA p) {
 DWORD rc;
 if(p) p->ddRVal=DD_OK; /* v10.58t: DDraw pre-sets WASSTILLDRAWING; NOTHANDLED needs DD_OK */
 if(!p||!vx_bind_hal(p->lpDD)) return DDHAL_DRIVER_NOTHANDLED;
 rc=access(3); /* v10.142 (review O16, known bug P02): status only; the VxD answers BUSY instead of waiting while an asynchronous blit runs (an older VxD answers SKIP = idle) */
 p->ddRVal=rc==VX2D_LOST?DDERR_SURFACELOST:rc==VX2D_BUSY?DDERR_WASSTILLDRAWING:DD_OK; /* .888 (CRITIQUE_R15A_887 R10-286): CANBLT asks whether a blit can be queued now without waiting: the driver's Blt waits for the running one, so busy answers WASSTILLDRAWING for both flags */ /* v10.58v: SKIP means idle, not busy; CANBLT: a new blit can always be issued (it waits for the running one itself) */
 return DDHAL_DRIVER_HANDLED;
}
static DWORD vx_color_key(LPDDHAL_SETCOLORKEYDATA p);
static DWORD WINAPI VXColorKey_o(LPDDHAL_SETCOLORKEYDATA p) { /* v10.333: the key noted (VXOVKEYON) with the answer */
 DWORD r=vx_color_key(p);
 if(p&&(p->dwFlags&DDCKEY_DESTOVERLAY))ovkey_note(3,p->dwFlags,&p->ckNew,p->ddRVal);
 return r;
}
static DWORD vx_color_key(LPDDHAL_SETCOLORKEYDATA p) {
 if(p) p->ddRVal=DD_OK; /* v10.58t: DDraw pre-sets WASSTILLDRAWING; NOTHANDLED needs DD_OK */
 if(!p||!vx_bind_hal(p->lpDD)) return DDHAL_DRIVER_NOTHANDLED;
 if((p->dwFlags&~(DDCKEY_SRCBLT|DDCKEY_DESTBLT|DDCKEY_DESTOVERLAY|DDCKEY_SRCOVERLAY))||((p->dwFlags&(DDCKEY_DESTOVERLAY|DDCKEY_SRCOVERLAY))&&!hal->cb32.UpdateOverlay)|| /* review: DDCKEY_SRCOVERLAY (DDCKEYCAPS_SRCOVERLAY is advertised; UpdateOverlay DDOVER_KEYSRC reads the surface's key) */p->ckNew.dwColorSpaceHighValue>p->ckNew.dwColorSpaceLowValue) {p->ddRVal=DDERR_UNSUPPORTED; return DDHAL_DRIVER_HANDLED;} /* .894 (R10-330): high <= low is one key */
 p->ddRVal=DD_OK; return DDHAL_DRIVER_HANDLED;
}

/* ---- v10.71: 8bpp. DirectDraw hands the HAL its palette objects; the entries are kept in the shared context (any process may call the HAL) and are
 * loaded into the DAC when a palette is attached to the primary surface. At 16 and 32bpp every palette callback declines (NOTHANDLED, DD_OK) and
 * DirectDraw keeps its own software palette. ---- */
static int pal_slot(DWORD key) {
 int i; for(i=0;i<8;i++) if(hal->paletteSlots[i].key==key) return i;
 return -1;
}
static int pal_upload(int slot,DWORD first,DWORD count) {
 vx_dac_req q; DWORD i,ok=0;
 memset(&q,0,sizeof(q)); q.cb=sizeof(q); q.abi=VX_DAC_ABI; q.first=first; q.count=count;
 for(i=0;i<count;i++) q.rgb[i]=hal->paletteSlots[slot].rgb[first+i];
 return ioctl(VX_IOCTL_DAC,&q,sizeof(q),&ok,4)&&ok;
}
static void pal_desktop(void) { /* the GDI palette goes back into the DAC */
 vx_dac_req q; DWORD ok=0;
 if(hal&&hal->pFBHDA32&&hal->pFBHDA32->bpp!=8){pal_pid=0;hal->activePalette=0;return;} /* .737 (audit #13): no palette outside 8 bits a pixel: nothing to give back; .851 (REVIEW_850B 38g): and no palette attached (SetEntries at 16/32 bits matched it and answered SURFACELOST; back at 8 bits a new palette at that address counted as attached) */
 if(!hal||!hal->pFBHDA32||!hal->activePalette) return;
 memset(&q,0,sizeof(q)); q.cb=sizeof(q); q.abi=VX_DAC_ABI; q.first=0xFFFFFFFFUL;
 if(ioctl(VX_IOCTL_DAC,&q,sizeof(q),&ok,4)&&ok) {hal->activePalette=0; pal_pid=0;} /* v10.330 (review #158): the palette counts as given back only when the VxD put the GDI palette back; otherwise the next exit, detach or detach of the palette tries again */
}
static DWORD pal_slot_pid[8];static LONG pal_slot_tok[8];DWORD vx_dd_pal_reclaimed; /* .885 (U103): each slot's owner; slots taken back from ended owners */
DWORD VX_DD_pal_slots(void) {int k;DWORD n=0;if(!hal)return 0;for(k=0;k<8;k++)if(hal->paletteSlots[k].key)n++;return n|(vx_dd_pal_reclaimed<<8);} /* .885 (VXDDPAL): slots in use | taken back << 8 */
DWORD WINAPI VXCreatePalette(LPDDHAL_CREATEPALETTEDATA p) {
 int i; DWORD j; 
 if(p) p->ddRVal=DD_OK;
 if(!p||!vx_bind_hal(p->lpDD)) return DDHAL_DRIVER_NOTHANDLED;
 if(hal->pFBHDA32->bpp!=8||!p->lpDDPalette||!p->lpColorTable||!(p->lpDDPalette->dwFlags&DDRAWIPAL_256)||(p->lpDDPalette->dwFlags&(DDRAWIPAL_STORED_8INDEX|DDRAWIPAL_ALPHA))) return DDHAL_DRIVER_NOTHANDLED;
 i=pal_slot((DWORD)p->lpDDPalette);
 if(i<0) for(i=0;i<8;i++) if(!hal->paletteSlots[i].key) break;
 /* .885 (CRITIQUE_884 U103): all eight taken: the slots of processes that ended without DestroyPalette (a crashed 8-bit game) are taken
  * back (owner and token both: an ID Windows 98 gave again is not the owner); VXDDPAL decides whether DirectDraw's clean-up already does it */
 if(i>=8) {int k;for(k=0;k<8;k++)if(hal->paletteSlots[k].key&&pal_slot_pid[k]&&pid_dead_t(pal_slot_pid[k],pal_slot_tok[k])){if(hal->activePalette==hal->paletteSlots[k].key){pal_desktop();if(hal->activePalette)hal->activePalette=1;}hal->paletteSlots[k].key=0;pal_slot_pid[k]=0;vx_dd_pal_reclaimed++;if(i>=8)i=k;}}
 if(i>=8) return DDHAL_DRIVER_NOTHANDLED; /* no free slot: DirectDraw keeps a software palette */
 pal_slot_pid[i]=GetCurrentProcessId();pal_slot_tok[i]=VX_D3D_proc_token();
 for(j=0;j<256;j++) hal->paletteSlots[i].rgb[j]=((DWORD)p->lpColorTable[j].peRed<<16)|((DWORD)p->lpColorTable[j].peGreen<<8)|p->lpColorTable[j].peBlue;
 hal->paletteSlots[i].key=(DWORD)p->lpDDPalette;
 return DDHAL_DRIVER_HANDLED;
}
DWORD WINAPI VXDestroyPalette(LPDDHAL_DESTROYPALETTEDATA p) {
 int i; 
 if(p) p->ddRVal=DD_OK;
 if(!p||!vx_bind_hal(p->lpDD)) return DDHAL_DRIVER_NOTHANDLED;
 i=pal_slot((DWORD)p->lpDDPalette);
 if(i<0) return DDHAL_DRIVER_NOTHANDLED;
 if(hal->activePalette==hal->paletteSlots[i].key) {pal_desktop(); if(hal->activePalette) hal->activePalette=1;} /* v10.330: a failed put-back stays pending (1: no palette object has that address), but the freed palette's address is not kept: a new palette there would count as attached */
 hal->paletteSlots[i].key=0;pal_slot_pid[i]=0;
 return DDHAL_DRIVER_HANDLED;
}
DWORD WINAPI VXSetEntries(LPDDHAL_SETENTRIESDATA p) {
 int i; DWORD j; 
 (void)HOLD_SYNC(4,(LPDDRAWI_DDRAWSURFACE_LCL)0);
 if(p) p->ddRVal=DD_OK;
 if(!p||!vx_bind_hal(p->lpDD)) return DDHAL_DRIVER_NOTHANDLED;
 i=pal_slot((DWORD)p->lpDDPalette);
 if(i<0) return DDHAL_DRIVER_NOTHANDLED;
 if(p->dwBase>256||p->dwNumEntries>256-p->dwBase||(!p->lpEntries&&p->dwNumEntries)) {p->ddRVal=DDERR_INVALIDPARAMS; return DDHAL_DRIVER_HANDLED;}
 for(j=0;j<p->dwNumEntries;j++) hal->paletteSlots[i].rgb[p->dwBase+j]=((DWORD)p->lpEntries[j].peRed<<16)|((DWORD)p->lpEntries[j].peGreen<<8)|p->lpEntries[j].peBlue;
 if(p->dwNumEntries&&hal->activePalette==hal->paletteSlots[i].key&&hal->pFBHDA32&&hal->pFBHDA32->bpp==8&&!pal_upload(i,p->dwBase,p->dwNumEntries)) p->ddRVal=DDERR_SURFACELOST; /* .851 (38g): uploaded only at 8 bits */
 return DDHAL_DRIVER_HANDLED;
}
DWORD WINAPI VXSetPalette(LPDDHAL_SETPALETTEDATA p) {
 int i; 
 if(p) p->ddRVal=DD_OK;
 if(!p||!vx_bind_hal(p->lpDD)) return DDHAL_DRIVER_NOTHANDLED;
 if(hal->pFBHDA32->bpp!=8||!p->lpDDSurface||!(p->lpDDSurface->ddsCaps.dwCaps&DDSCAPS_PRIMARYSURFACE)) return DDHAL_DRIVER_NOTHANDLED;
 if(!p->Attach||!p->lpDDPalette) {pal_desktop(); return DDHAL_DRIVER_HANDLED;}
 i=pal_slot((DWORD)p->lpDDPalette);
 if(i<0) return DDHAL_DRIVER_NOTHANDLED;
 if(!pal_upload(i,0,256)) {p->ddRVal=DDERR_SURFACELOST; return DDHAL_DRIVER_HANDLED;}
 hal->activePalette=hal->paletteSlots[i].key; pal_pid=GetCurrentProcessId(); pal_tok=VX_D3D_proc_token();
 return DDHAL_DRIVER_HANDLED;
}
/* ---- v10.59: page flipping and vertical blank. The VxD calibrates the display start address against the BIOS the first time
 * a flip chain is asked for; when that fails the HAL says "no flip hardware" and applications use blits instead. ---- */
static int flip_call(DWORD cmd,DWORD arg,DWORD flags,DWORD *r) {
 vxf_request q; DWORD local[VXF_REPLY_DWORDS];
 if(!r) r=local;
 q.cb=sizeof(q); q.cmd=cmd; q.arg=arg; q.flags=flags;
 if(!ioctl(VX_IOCTL_FLIP,&q,sizeof(q),r,4*VXF_REPLY_DWORDS)) return 0;
 return 1;
}
/* .737 (fourth review #6): flip_call says only that the request reached the VxD. A reset of the display start (and an overlay hide) is
 * counted done only when the reply says so; a refused one keeps its record for the next reclaim */
static volatile LONG hal_flip_pend,hal_flip_n;
static int flip_reset_ok(void) {DWORD r[VXF_REPLY_DWORDS];memset(r,0,sizeof(r));if(!(flip_call(VXF_RESET,0,0,r)&&r[VXF_R_RESULT]==VXF_OK))return 0;InterlockedExchange((LONG*)&hal_flip_pend,0);return 1;} /* .900A (R10-388): the display back at the desktop: no flip pending */
static int ov_hide_ok(void) {vx_ovl_req q;DWORD r[VXO_REPLY_DWORDS];memset(&q,0,sizeof(q));memset(r,0,sizeof(r));q.cmd=VXO_HIDE;return ov_call(&q,r)&&r[VXO_R_RESULT]!=1&&r[VXO_R_RESULT]!=3;} /* .861 (62p): pending is not hidden */
/* v10.384: the flip returns before the display takes it (FLIP_ASYNC): a Lock or Blt into the surface it flipped away from waits in the
 * VxD until the display has moved on (VXF_FRONT); only asked while a flip may still be pending */
/* (hal_flip_pend, hal_flip_n: declared above flip_reset_ok) */ /* .870 (CRITIQUE_R9_868 M6): the flip's number (not 0), cleared only by an exchange from the number read before the VxD was asked (a NOSYSLOCK Lock's front wait cleared a newer flip's) */
/* v10.479 (review): returns 0 when a flip may be pending and the VxD did not answer (the wait not made): the caller fails with SURFACELOST
 * instead of writing into a surface the display may still show */
/* .900A (CRITIQUE_R17C R10-386): nowait (DDLOCK_DONOTWAIT, DDBLT_DONOTWAIT): the VxD only looks (VXF_FRONT 0xFFFFFFFF, as the DONOTWAIT
 * flip does); 2 while the flip is not taken and s is the surface it flipped away from (VXF_R_OLDFRONT): the caller answers still drawing */
static int front_wait(LPDDRAWI_DDRAWSURFACE_LCL s,int nowait) {
 DWORD r[VXF_REPLY_DWORDS];
 const LONG fp=hal_flip_pend;
 if(!fp||!s||!s->lpGbl||!hal||!(s->ddsCaps.dwCaps&DDSCAPS_VIDEOMEMORY)||s->lpGbl->fpVidMem<hal->vramLinear) return 1;
 if(nowait){memset(r,0,sizeof(r));if(!flip_call(VXF_FRONT,0xFFFFFFFFUL,0,r)) return 0;
  if(!r[VXF_R_IN_VB]){(void)vx_cas(&hal_flip_pend,0,fp);return 1;}
  return r[VXF_R_OLDFRONT]==(DWORD)(s->lpGbl->fpVidMem-hal->vramLinear)?2:1;}
 if(!flip_call(VXF_FRONT,s->lpGbl->fpVidMem-hal->vramLinear,0,r)) return 0;
 if(!r[VXF_R_IN_VB]) (void)vx_cas(&hal_flip_pend,0,fp);
 return 1;
}
static int flip_ok(void) {
 DWORD r[VXF_REPLY_DWORDS];
 if(!flip_call(VXF_QUERY,0,0,r)) return 0;
 return r[VXF_R_RESULT]==VXF_OK&&r[VXF_R_STATE]==VXF_ST_DIRECT;
}
#define VX_DDOVER_BOBHARDWARE 0x01000000UL /* flags the runtime may pass with BOB; the V1 bob is hardware anyway */
#define VX_DDOVER_OVERRIDEBOBWEAVE 0x00400000UL
static int ov_surface(LPDDRAWI_DDRAWSURFACE_LCL s,vx_ovl_req *q);
static DWORD VXFlip_impl(LPDDHAL_FLIPDATA p);
static DWORD ov_src,ov_off; /* .532: defined with the overlay calls below */
static DWORD ov_pid; /* .880 (R10-132): declared here too, for the flip's clear (defined below) */
void VX_rec_flip(void); /* .517 (vx_d3d_rec.inc) */
/* .575 (peer review of .572, finding 9; read by VXFLIPF through VX_D3D_QueryPhases words 356-361): what the runtime hands the Flip callback:
 * [0] calls, [1] with DDFLIP_DONOTWAIT (0x20), [2] with DDFLIP_NOVSYNC (0x08), [3] with DDFLIP_WAIT (0x01), [4] the flags of the last call,
 * [5] the last call's answer (ddRVal), [6] below */
DWORD vx_flip_seen[7]; /* .576: [6] flips that must not wait refused with the flip before still pending */
static DWORD WINAPI VXFlip_o(LPDDHAL_FLIPDATA p) {DWORD t=VX_dd_tsc(),rc;{int hs;if((hs=HOLD_SYNC(2,p?p->lpSurfCurr:0))!=0){if(p)p->ddRVal=hs==2?DDERR_SURFACELOST:DDERR_WASSTILLDRAWING;return DDHAL_DRIVER_HANDLED;}} /* .575 */if(p){vx_flip_seen[0]++;if(p->dwFlags&0x20UL)vx_flip_seen[1]++;if(p->dwFlags&0x08UL)vx_flip_seen[2]++;if(p->dwFlags&0x01UL)vx_flip_seen[3]++;vx_flip_seen[4]=p->dwFlags;}rc=VXFlip_impl(p);if(p)vx_flip_seen[5]=(DWORD)p->ddRVal;VX_frame_add(5,VX_dd_tsc()-t);if(p&&rc==DDHAL_DRIVER_HANDLED&&p->ddRVal==DD_OK&&!(p->lpSurfTarg&&(p->lpSurfTarg->ddsCaps.dwCaps&DDSCAPS_OVERLAY))){VX_rec_flip();ft_flip();} /* .885 (CRITIQUE_R14C_884 R10-228d): only a handled flip */ /* review: a refused flip (WASSTILLDRAWING retries) is no frame; .851 (38s, Cd1 34): nor an overlay flip */if(p)note2d(21,p->ddRVal,rc,p->lpSurfCurr?p->lpSurfCurr->ddsCaps.dwCaps:0,p->dwFlags,(DWORD)p->lpSurfCurr);return rc;}
static DWORD VXFlip_impl(LPDDHAL_FLIPDATA p) {
 vx2d_surface s; DWORD r[VXF_REPLY_DWORDS];
 if(p) p->ddRVal=DD_OK;
 if(!p||!vx_bind_hal(p->lpDD)) return DDHAL_DRIVER_NOTHANDLED;
 if(p->lpSurfTarg&&(p->lpSurfTarg->ddsCaps.dwCaps&DDSCAPS_OVERLAY)) { /* v10.106: overlay flip = the overlay's start address */
  vx_ovl_req q; DWORD o[VXO_REPLY_DWORDS];
  memset(&q,0,sizeof(q));
  if(p->lpSurfTarg->dwFlags&DDRAWISURF_INVALID) {p->ddRVal=DDERR_SURFACELOST; return DDHAL_DRIVER_HANDLED;} /* .881 (CRITIQUE_R12_880 R10-152): lost, so the program runs its Restore (NOTFLIPPABLE stopped it) */
  if(!ov_surface(p->lpSurfTarg,&q)) {p->ddRVal=DDERR_NOTFLIPPABLE; return DDHAL_DRIVER_HANDLED;}
  q.cmd=VXO_FLIP;
  if(p->dwFlags&DDFLIP_ODD) q.flags|=VXO_FLD_ODD; else if(p->dwFlags&DDFLIP_EVEN) q.flags|=VXO_FLD_EVEN; /* v10.115: bob without a video port (DDCAPS2_CANFLIPODDEVEN) */
  if(!ov_call(&q,o)) {p->ddRVal=DDERR_SURFACELOST; return DDHAL_DRIVER_HANDLED;}
  p->ddRVal=o[VXO_R_RESULT]==1?DDERR_GENERIC:o[VXO_R_RESULT]==3?DDERR_WASSTILLDRAWING:DD_OK; /* .861 (62p): busy (the HQV's last flip not taken yet): the frame shown stays */
  /* .532 (review of .530, B5): the offset shown is now the target's (DestroySurface tests it); a refused flip hid the overlay */
  /* .851 (REVIEW_850B 38c): a refused flip leaves the frame shown (the VxD keeps the current one): ov_src and ov_off kept unless the reply
   * says the overlay is off (a later DestroySurface of the shown surface found no match and left freed memory on the screen) */
  if(o[VXO_R_RESULT]==1){if(!o[VXO_R_ON]){ov_pid=0;ov_src=0;ov_off=0xFFFFFFFFUL;}} /* .880 (R10-132) */else if(o[VXO_R_RESULT]!=3&&ov_src)ov_off=q.offset;
  return DDHAL_DRIVER_HANDLED;
 }
 /* .888 (R10-295): VSYNCOFF 1: every display flip as a one-frame DDFLIP_NOVSYNC one (DDFLIP_INTERVAL2-4 dropped), so the tear flip, the
  * busy test and DONOTWAIT do exactly what they do for a program's own NOVSYNC flip. WaitForVerticalBlank, GetScanLine and
  * GetVerticalBlankStatus are left alone (a program that asks for the blank still gets it) */
 if(vx_vsyncoff) p->dwFlags=(p->dwFlags&~0x0F000000UL)|DDFLIP_NOVSYNC;
 if((p->lpSurfTarg&&(p->lpSurfTarg->dwFlags&DDRAWISURF_INVALID))||(p->lpSurfCurr&&(p->lpSurfCurr->dwFlags&DDRAWISURF_INVALID))) {p->ddRVal=DDERR_SURFACELOST; return DDHAL_DRIVER_HANDLED;} /* .885 (R10-228b): a lost chain answers SURFACELOST (describe refused it as NOTFLIPPABLE) */
 if(!describe(p->lpSurfTarg,&s)||s.pitch!=hal->pFBHDA32->pitch||s.width!=hal->pFBHDA32->width||s.height!=hal->pFBHDA32->height) {p->ddRVal=DDERR_NOTFLIPPABLE; return DDHAL_DRIVER_HANDLED;}
 /* .576 (peer review of .572, finding 9; board, VXFLIPF v1.0: the runtime hands DDFLIP_DONOTWAIT (0x20) to this callback and never DDFLIP_WAIT):
  * a flip that must not wait, asked while the display has not taken the flip before, answers DDERR_WASSTILLDRAWING and changes nothing (the
  * VxD waited for the flip before, up to a refresh); the same question GetFlipStatus asks */
 /* .809 (DirectX 8 DDI presentation, five outside answers): a flip without vsync (DDFLIP_NOVSYNC) is never refused because the flip
  * before is still waiting for its blank: it is shown from the next scan line (or, with the tear flip off, the VxD waits for the flip
  * before as for any flip). Before, DirectDraw's DONOTWAIT made every DirectX 7 NOVSYNC flip met while one was pending a retry at the blank. */
 /* .830 (advisor B8): a NOVSYNC flip is a tear flip only when the VxD says one can be made now (VXF_R_TEAR); otherwise it waits for the
  * flip before like any other, and DONOTWAIT is answered as for a synced flip */
 {if((p->dwFlags&0x20UL)&&hal_flip_pend){DWORD q[VXF_REPLY_DWORDS]; /* (.886's S111, the test inside VXF_FLIP: T887 a loss, gone .888) */
  if(!flip_call(VXF_FRONT,0xFFFFFFFFUL,0,q)){p->ddRVal=DDERR_SURFACELOST;return DDHAL_DRIVER_HANDLED;}
  /* .851 (REVIEW_850B 38d): hal_flip_pend no longer cleared here (a failed VXF_FLIP left the flip before pending with the flag off: the
   * next Lock skipped front_wait); and NOVSYNC with DDFLIP_INTERVAL2-4 is no tear flip in the VxD (it tears only one-frame flips) */
  if(q[VXF_R_IN_VB]&&(!(p->dwFlags&8UL)||((p->dwFlags>>24)&15UL)>1||!q[VXF_R_TEAR])){vx_flip_seen[6]++;p->ddRVal=DDERR_WASSTILLDRAWING;return DDHAL_DRIVER_HANDLED;}}
 {lr_state L;if(lr_get(&L)){DWORD q2[VXF_REPLY_DWORDS],back;int pr; /* .900CC: a scaled low-resolution mode: the frame enlarged into the buffer not shown, then the flip to it */
  memset(q2,0,sizeof(q2));if(!flip_call(VXF_FRONT,0xFFFFFFFFUL,0,q2)){p->ddRVal=DDERR_SURFACELOST;return DDHAL_DRIVER_HANDLED;}
  back=q2[VXF_R_DISPLAY]==L.p0?L.p1:L.p0;
  if(!flip_call(VXF_FRONT,back,0,q2)){p->ddRVal=DDERR_SURFACELOST;return DDHAL_DRIVER_HANDLED;} /* the flip before (away from it) taken */
  pr=lr_present(&L,s.offset,back,0,0,(LONG)s.width,(LONG)s.height);
  if(pr<=0){vx_lr_stat[7]++;p->ddRVal=pr<0?DDERR_SURFACELOST:DDERR_GENERIC;return DDHAL_DRIVER_HANDLED;}
  s.offset=back;vx_lr_stat[3]++;}}
 if(!flip_call(VXF_FLIP,s.offset,p->dwFlags,r)) {p->ddRVal=DDERR_SURFACELOST; return DDHAL_DRIVER_HANDLED;}}
 if(r[VXF_R_RESULT]==VXF_LOST) {p->ddRVal=DDERR_SURFACELOST; return DDHAL_DRIVER_HANDLED;} /* v10.105 */
 if(r[VXF_R_RESULT]==VXF_OK||r[VXF_R_RESULT]==VXF_TIMEOUT) {
  flip_pid=GetCurrentProcessId(); flip_tok=VX_D3D_proc_token(); /* .810 (review of .809, second pass #12): recorded on every display flip; a last flip back to offset 0 cleared it, and a program that then ended at the desktop's own mode left the flip state (ring, real-time flipping) for no one to reset */ p->ddRVal=DD_OK; {LONG v=InterlockedIncrement((LONG*)&hal_flip_n);if(!v)v=InterlockedIncrement((LONG*)&hal_flip_n);InterlockedExchange((LONG*)&hal_flip_pend,v);} /* v10.384 */
 } else p->ddRVal=r[VXF_R_RESULT]==VXF_UNSUPPORTED?DDERR_NOTFLIPPABLE:DDERR_GENERIC;
 return DDHAL_DRIVER_HANDLED;
}
static DWORD VXGetFlipStatus_impl(LPDDHAL_GETFLIPSTATUSDATA p);
static DWORD WINAPI VXGetFlipStatus_o(LPDDHAL_GETFLIPSTATUSDATA p) {DWORD rc=VXGetFlipStatus_impl(p);if(p)note2d(25,p->ddRVal,rc,p->lpDDSurface?p->lpDDSurface->ddsCaps.dwCaps:0,p->dwFlags,(DWORD)p->lpDDSurface);return rc;}
static DWORD VXGetFlipStatus_impl(LPDDHAL_GETFLIPSTATUSDATA p) {
 if(p) p->ddRVal=DD_OK; /* a flip is finished when Flip returns */
 if(!p||!vx_bind_hal(p->lpDD)) return DDHAL_DRIVER_NOTHANDLED;
 /* .518 (audit): CANFLIP too: a flip can finish at once only when the display has taken the last one (Flip with the last still pending
  * waits for it); asked for the flip chains' surfaces (not an overlay's, whose flips are their own) */
 if(p->lpDDSurface&&(p->lpDDSurface->dwFlags&DDRAWISURF_INVALID)) {p->ddRVal=DDERR_SURFACELOST; return DDHAL_DRIVER_HANDLED;} /* .885 (R10-228b): a lost surface, either kind */
 if(hal_flip_pend&&(p->dwFlags&(DDGFS_ISFLIPDONE|DDGFS_CANFLIP))&&!(p->lpDDSurface&&(p->lpDDSurface->ddsCaps.dwCaps&DDSCAPS_OVERLAY))){DWORD r[VXF_REPLY_DWORDS];const LONG fp=hal_flip_pend; /* v10.384: the display has not taken the last flip yet */
  if(!flip_call(VXF_FRONT,0xFFFFFFFFUL,0,r)){p->ddRVal=DDERR_SURFACELOST;return DDHAL_DRIVER_HANDLED;} /* v10.479 (review): the VxD did not answer; was DD_OK */
  if(r[VXF_R_IN_VB]){p->ddRVal=DDERR_WASSTILLDRAWING;return DDHAL_DRIVER_HANDLED;}(void)vx_cas(&hal_flip_pend,0,fp);}
 /* .881 (CRITIQUE_R12_880 R10-151): an overlay's flip is done when the unit has taken it: the HQV's flip bit (0x3D0 bit 4) when the
  * picture goes through the HQV, else the V1 unit's update bits (0x298 bits 31:30), as VXO_FLIP tests before it answers busy (3) */
 if(p->lpDDSurface&&(p->lpDDSurface->ddsCaps.dwCaps&DDSCAPS_OVERLAY)&&(p->dwFlags&(DDGFS_ISFLIPDONE|DDGFS_CANFLIP))) {
  vx_ovl_req q; DWORD r[VXO_REPLY_DWORDS];
  if(p->lpDDSurface->dwFlags&DDRAWISURF_INVALID) {p->ddRVal=DDERR_SURFACELOST; return DDHAL_DRIVER_HANDLED;}
  memset(&q,0,sizeof(q)); memset(r,0,sizeof(r)); q.cmd=VXO_QUERY;
  if(!ov_call(&q,r)) {p->ddRVal=DDERR_SURFACELOST; return DDHAL_DRIVER_HANDLED;} /* .885 (R10-228a): the VxD did not answer: not "flip finished" */
  if(r[VXO_R_ON]&&(r[VXO_R_HQV]?(r[VXO_R_HQVCTL]&0x10UL)!=0:(r[VXO_R_COMPOSE]&0xC0000000UL)!=0)) {p->ddRVal=DDERR_WASSTILLDRAWING; return DDHAL_DRIVER_HANDLED;}}
 if(access(3)==VX2D_LOST) p->ddRVal=DDERR_SURFACELOST; /* v10.105: the engine is lost: a pending command may never finish. v10.368 (audit N10):
  * the status only (action 3): Flip returns when the flip is done, so there is nothing to wait for; it waited for every blit and draw in
  * flight (DirectDraw asks before Blt and Lock on a flip chain's surfaces). An engine still busy is not lost. */
 return DDHAL_DRIVER_HANDLED;
}
static DWORD ov_pid;static LONG ov_tok; /* process that showed the overlay: it hides it on exit (.880: a tentative definition, declared above too) */
static DWORD ov_src,ov_off=0xFFFFFFFFUL; /* v10.466: the surface shown and its offset (DestroySurface hides only that one) */
static int ov_surface(LPDDRAWI_DDRAWSURFACE_LCL s,vx_ovl_req *q) {
 LPDDRAWI_DDRAWSURFACE_GBL g; DWORD offset; int f;
 if(!s||!hal||!hal->pFBHDA32) return 0;
 g=s->lpGbl;
 if(!g||!(s->ddsCaps.dwCaps&DDSCAPS_OVERLAY)||!(s->ddsCaps.dwCaps&DDSCAPS_VIDEOMEMORY)||(s->dwFlags&DDRAWISURF_INVALID)) return 0;
 f=ov_sfmt(s,g,ov_m); if(!f) return 0;
 if(g->fpVidMem<hal->vramLinear||g->lPitch<=0||!g->wWidth||!g->wHeight) return 0;
 offset=g->fpVidMem-hal->vramLinear;
 if(offset>=hal->vramSize) return 0;
 q->fmt=(DWORD)(f-1); q->offset=offset; q->pitch=(DWORD)g->lPitch; q->sw=g->wWidth; q->sh=g->wHeight;
 return 1;
}
static DWORD vx_update_overlay(LPDDHAL_UPDATEOVERLAYDATA p);
DWORD WINAPI VXUpdateOverlay(LPDDHAL_UPDATEOVERLAYDATA p) { /* v10.333: the keys noted (VXOVKEYON) with the answer */
 DWORD r=vx_update_overlay(p);
 if(p&&VXOVKEYON&&!(p->dwFlags&DDOVER_HIDE)) {
  if(p->dwFlags&DDOVER_KEYDESTOVERRIDE)ovkey_note(1,p->dwFlags,&p->overlayFX.dckDestColorkey,p->ddRVal);
  else if((p->dwFlags&DDOVER_KEYDEST)&&p->lpDDDestSurface)ovkey_note(2,p->dwFlags,&p->lpDDDestSurface->ddckCKDestOverlay,p->ddRVal);
  if(p->dwFlags&DDOVER_KEYSRCOVERRIDE)ovkey_note(4,p->dwFlags,&p->overlayFX.dckSrcColorkey,p->ddRVal);
  else if((p->dwFlags&DDOVER_KEYSRC)&&p->lpDDSrcSurface)ovkey_note(4,p->dwFlags,&p->lpDDSrcSurface->ddckCKSrcOverlay,p->ddRVal);
 }
 return r;
}
static DWORD vx_update_overlay(LPDDHAL_UPDATEOVERLAYDATA p) {
 vx_ovl_req q; DWORD r[VXO_REPLY_DWORDS]; const DDCOLORKEY *ck=NULL;
 if(p) p->ddRVal=DD_OK;
 if(!p||!vx_bind_hal(p->lpDD)) return DDHAL_DRIVER_NOTHANDLED;
 memset(&q,0,sizeof(q));
 if(p->dwFlags&DDOVER_HIDE) {
  if(ov_src&&ov_src!=(DWORD)p->lpDDSrcSurface) {p->ddRVal=DD_OK; return DDHAL_DRIVER_HANDLED;} /* .851 (38c): hiding a surface not shown hides nothing (it hid the one shown) */
  q.cmd=VXO_HIDE; memset(r,0,sizeof(r)); p->ddRVal=ov_call(&q,r)&&r[VXO_R_RESULT]!=1?(r[VXO_R_RESULT]==3?DDERR_WASSTILLDRAWING:DD_OK):DDERR_GENERIC; /* .861 (62p): a pending hide keeps the overlay known (ov_src) */ if(p->ddRVal==DD_OK){ov_pid=0;ov_src=0;ov_off=0xFFFFFFFFUL;} return DDHAL_DRIVER_HANDLED; /* .880 (R10-132): the owner with the other two ("the three together", .851 38c) */ /* v10.330 (review #156): a failed call or a refusal is said */
 }
 /* no source key, alpha, automatic flip, bob/weave, effects (mirror, deinterlace, arithmetic stretch) */
 if(p->dwFlags&~(DDOVER_SHOW|DDOVER_KEYDEST|DDOVER_KEYDESTOVERRIDE|DDOVER_KEYSRC|DDOVER_KEYSRCOVERRIDE|DDOVER_BOB|DDOVER_INTERLEAVED|VX_DDOVER_BOBHARDWARE|VX_DDOVER_OVERRIDEBOBWEAVE|DDOVER_ADDDIRTYRECT|DDOVER_REFRESHDIRTYRECTS|DDOVER_REFRESHALL|DDOVER_DDFX|DDOVER_ALPHASRCCONSTOVERRIDE)) {p->ddRVal=DDERR_UNSUPPORTED; return DDHAL_DRIVER_HANDLED;}
 if((p->dwFlags&DDOVER_DDFX)&&p->overlayFX.dwDDFX) {p->ddRVal=DDERR_UNSUPPORTED; return DDHAL_DRIVER_HANDLED;}
 if((p->lpDDSrcSurface&&(p->lpDDSrcSurface->dwFlags&DDRAWISURF_INVALID))||(p->lpDDDestSurface&&(p->lpDDDestSurface->dwFlags&DDRAWISURF_INVALID))) {p->ddRVal=DDERR_SURFACELOST; return DDHAL_DRIVER_HANDLED;} /* .885 (R10-228c): the destination (the primary) too */ /* .881 (R10-152): a lost source answers lost, not unsupported */
 if(!ov_surface(p->lpDDSrcSurface,&q)) {p->ddRVal=DDERR_UNSUPPORTED; return DDHAL_DRIVER_HANDLED;}
 /* review (DDK UpdateOverlay): without DDOVER_SHOW (or HIDE) the overlay's visibility does not change: a hidden overlay stays hidden (the
  * runtime sends the whole state again with SHOW); VXO_UPDATE always shows */
 if(!(p->dwFlags&DDOVER_SHOW)&&ov_src!=(DWORD)p->lpDDSrcSurface) {p->ddRVal=DD_OK; return DDHAL_DRIVER_HANDLED;}
 if((p->dwFlags&DDOVER_KEYDESTOVERRIDE)) ck=&p->overlayFX.dckDestColorkey;
 else if(p->dwFlags&DDOVER_KEYDEST) {if(!p->lpDDDestSurface) {p->ddRVal=DDERR_UNSUPPORTED; return DDHAL_DRIVER_HANDLED;} ck=&p->lpDDDestSurface->ddckCKDestOverlay;}
 if(ck&&ck->dwColorSpaceHighValue>ck->dwColorSpaceLowValue) {p->ddRVal=DDERR_NOCOLORKEYHW; return DDHAL_DRIVER_HANDLED;} /* .830 (advisor, seventh review): a destination key range (DDCKEYCAPS_DESTOVERLAYCLRSPACE is not offered) is refused, not shown as its low colour; high <= low is one key (programs leave high at 0) */
 if(ck) {q.flags|=VXO_KEY; q.key=ck->dwColorSpaceLowValue;}
 if((p->dwFlags&(DDOVER_KEYSRC|DDOVER_KEYSRCOVERRIDE))) { /* source key: a YUV pixel value; the YUY2 pixel is Y0 U Y1 V (low byte first) */
  const DDCOLORKEY *sk=(p->dwFlags&DDOVER_KEYSRCOVERRIDE)?&p->overlayFX.dckSrcColorkey:&p->lpDDSrcSurface->ddckCKSrcOverlay;
  DWORD lo=sk->dwColorSpaceLowValue,hi=sk->dwColorSpaceHighValue;
  if(hi<lo)hi=lo; /* .894 (CRITIQUE_R16A_890 R10-330): high left 0 is one key (as ckh < ckl it matched nothing) */
  if(q.fmt==VXO_FMT_YUY2) {lo=((lo&0xFFUL)<<16)|(lo&0xFF00UL)|((lo>>24)&0xFFUL); hi=((hi&0xFFUL)<<16)|(hi&0xFF00UL)|((hi>>24)&0xFFUL);}
  q.flags|=VXO_SRCKEY; q.ckl=lo&0xFFFFFFUL; q.ckh=hi&0xFFFFFFUL;
 }
 if(p->dwFlags&DDOVER_ALPHASRCCONSTOVERRIDE) {p->ddRVal=DDERR_UNSUPPORTED; return DDHAL_DRIVER_HANDLED;} /* .880 (R10-130): constant overlay alpha (mask bit 10) was off on every board; its path deleted with the bit (the VxD refuses VXO_ALPHA, reason 15) */
 if(p->dwFlags&DDOVER_BOB) {q.flags|=VXO_BOB; if(p->dwFlags&DDOVER_INTERLEAVED) q.flags|=VXO_INTERLEAVED;}
 q.cmd=VXO_UPDATE;
 q.sl=p->rSrc.left; q.st=p->rSrc.top; q.sr=p->rSrc.right; q.sb=p->rSrc.bottom;
 q.dl=p->rDest.left; q.dt=p->rDest.top; q.dr=p->rDest.right; q.db=p->rDest.bottom;
 if(!ov_call(&q,r)) {p->ddRVal=DDERR_SURFACELOST; return DDHAL_DRIVER_HANDLED;}
 if(r[VXO_R_RESULT]==1) {p->ddRVal=(r[VXO_R_REASON]==8||r[VXO_R_REASON]==9)?DDERR_INVALIDRECT:DDERR_UNSUPPORTED; return DDHAL_DRIVER_HANDLED;}
 if(r[VXO_R_RESULT]==3) {p->ddRVal=DDERR_WASSTILLDRAWING; return DDHAL_DRIVER_HANDLED;} /* .873 (R10-27): the V1 unit busy: nothing changed (it fell through to DD_OK) */
 ov_pid=GetCurrentProcessId(); ov_tok=VX_D3D_proc_token(); ov_src=(DWORD)p->lpDDSrcSurface; ov_off=q.offset; p->ddRVal=DD_OK; return DDHAL_DRIVER_HANDLED;
}
DWORD WINAPI VXSetOverlayPosition(LPDDHAL_SETOVERLAYPOSITIONDATA p) {
 vx_ovl_req q; DWORD r[VXO_REPLY_DWORDS];
 if(p) p->ddRVal=DD_OK;
 if(!p||!vx_bind_hal(p->lpDD)) return DDHAL_DRIVER_NOTHANDLED;
 if((p->lpDDSrcSurface&&(p->lpDDSrcSurface->dwFlags&DDRAWISURF_INVALID))||(p->lpDDDestSurface&&(p->lpDDDestSurface->dwFlags&DDRAWISURF_INVALID))) {p->ddRVal=DDERR_SURFACELOST; return DDHAL_DRIVER_HANDLED;} /* .885 (R10-228c) */
 if(ov_src&&ov_src!=(DWORD)p->lpDDSrcSurface) {p->ddRVal=DD_OK; return DDHAL_DRIVER_HANDLED;} /* .851 (REVIEW_850B 38c): only the overlay shown is moved */
 memset(&q,0,sizeof(q)); q.cmd=VXO_MOVE; q.dl=p->lXPos; q.dt=p->lYPos;
 if(!ov_call(&q,r)) {p->ddRVal=DDERR_SURFACELOST; return DDHAL_DRIVER_HANDLED;}
 p->ddRVal=r[VXO_R_RESULT]==1?DDERR_UNSUPPORTED:r[VXO_R_RESULT]==3?DDERR_WASSTILLDRAWING:DD_OK; /* .873 (R10-27): busy */
 return DDHAL_DRIVER_HANDLED;
}
/* an overlay surface that goes away must not stay on the screen */
static DWORD VXDestroySurface_impl(LPDDHAL_DESTROYSURFACEDATA p);
static DWORD WINAPI VXDestroySurface_o(LPDDHAL_DESTROYSURFACEDATA p) {DWORD t=VX_dd_tsc(),rc;(void)HOLD_SYNC(3,p?p->lpDDSurface:0);rc=VXDestroySurface_impl(p);VX_frame_add(4,VX_dd_tsc()-t);if(p)note2d(30,p->ddRVal,rc,p->lpDDSurface?p->lpDDSurface->ddsCaps.dwCaps:0,0,(DWORD)p->lpDDSurface);return rc;}
static DWORD VXDestroySurface_impl(LPDDHAL_DESTROYSURFACEDATA p) {
 if(!p)return DDHAL_DRIVER_NOTHANDLED;
 if(ro_tex(p->lpDDSurface))ro_clear(p->lpDDSurface); /* .863 (68e): a read-only Lock's record goes with its surface (room in the table) */
 p->ddRVal=DD_OK;
 if(!vx_bind_hal(p->lpDD))return DDHAL_DRIVER_NOTHANDLED;
 /* v10.279 (review): the memory goes back to DirectDraw's heap when this returns: a 3D draw still in flight on it (a render target, a
  * texture) is retired first, so nothing the engine does lands in memory that is no longer the surface's. v10.426 (review M02): retired
  * while the surface is still known to the HAL, then forgotten (it was forgotten first) */
 if(p->lpDDSurface&&!(p->lpDDSurface->ddsCaps.dwCaps&DDSCAPS_SYSTEMMEMORY)) (void)access_z(0,p->lpDDSurface); /* v10.295: a depth surface's Coarse Z records go with it */
 (void)VX_D3D_forget_surface(p->lpDDSurface); /* .816 (review): never refused now (DirectDraw frees the surface whatever the answer) */
 /* .851 (REVIEW_850B 38e): a flipping primary or back buffer of the flipping process goes: the display start put back first (the CRTC kept
  * scanning the freed block until the next Flip or the end of exclusive mode: a game that released its chain and made a plain primary) */
 if(flip_pid&&flip_pid==GetCurrentProcessId()&&TOK_SAME(flip_tok,VX_D3D_proc_token()) /* .872 (CRITIQUE_R10_869 R10-11): 1 on either side (after the DLL's detach the token is 1) */&&p->lpDDSurface&&(p->lpDDSurface->ddsCaps.dwCaps&DDSCAPS_FLIP)&&(p->lpDDSurface->ddsCaps.dwCaps&(DDSCAPS_PRIMARYSURFACE|DDSCAPS_BACKBUFFER|DDSCAPS_FRONTBUFFER))&&!(p->lpDDSurface->ddsCaps.dwCaps&DDSCAPS_OVERLAY)&&flip_reset_ok()) {flip_pid=0;} /* .900A (R10-388): flip_reset_ok clears hal_flip_pend itself */ /* .880 (R10-123): not a flipping overlay's chain (the display's start snapped to 0 under a game still flipping its own; VXFlip and VXGetFlipStatus keep the overlay apart already) */
 else if(flip_pid&&flip_pid!=GetCurrentProcessId()&&p->lpDDSurface&&(p->lpDDSurface->ddsCaps.dwCaps&DDSCAPS_FLIP)&&!(p->lpDDSurface->ddsCaps.dwCaps&DDSCAPS_OVERLAY)&&pid_dead_t(flip_pid,flip_tok)&&flip_reset_ok()) {flip_pid=0;vx_dd_excl[2]++;} /* .881 (CRITIQUE_R12_880 U83): a dead flipping process's chain freed by DDHELP: the reset its DllMain could not make is tried here (it waited for the next exclusive-mode change) */
 if(p->lpDDSurface&&p->lpDDSurface->lpGbl){int i;lks_enter();for(i=0;i<LK_SURF;i++)if(lks_n[i]&&lks_gbl[i]==(DWORD)p->lpDDSurface->lpGbl)lks_free_l(i);lks_leave();} /* .869: under the table lock */ /* .851 (review): the count cleared last (a claimer's new record was wiped) */ /* v10.466: its outstanding Locks go with it */
 if(p->lpDDSurface&&p->lpDDSurface->dwReserved1==VX_DXTCHAIN)p->lpDDSurface->dwReserved1=0; /* .851 (REVIEW_850B 38i): the chain mark goes with its top level */
 {DWORD c=pa_take(p->lpDDSurface);while(c--)(void)access(2);}
 {const DWORD g=p->lpDDSurface&&p->lpDDSurface->lpGbl?(DWORD)p->lpDDSurface->lpGbl:0;int i;if(g){lks_enter();for(i=0;i<PA_N;i++)if(pa_n[i]&&pa_gbl[i]==g)(void)pa_take_l(i);lks_leave();}} /* .869 (sixth review of .869): any other process's record of the surface forgotten too (not ended: its handle's close ends it), as the layout slots are freed by surface */ /* .706 (a review of .703): a primary destroyed while locked closes
  * its Lock's cursor bracket (it stayed open until the process ended: the cursor hidden, asynchronous blits off) */
 if(p->lpDDSurface&&(p->lpDDSurface->ddsCaps.dwCaps&DDSCAPS_OVERLAY)) { /* v10.466 (review): only the overlay being shown (it hid
  * whatever overlay was up when any overlay surface went, another program's or a back buffer's) */
  DWORD off=p->lpDDSurface->lpGbl&&p->lpDDSurface->lpGbl->fpVidMem>=hal->vramLinear?(DWORD)(p->lpDDSurface->lpGbl->fpVidMem-hal->vramLinear):0xFFFFFFFEUL;
  if((DWORD)p->lpDDSurface==ov_src||off==ov_off) {DWORD t0=GetTickCount();int hid;
   /* .869 (CRITIQUE_R8_866_U2 5): the hide's answer kept: a pending hide (3) is asked again until done (500 ms at most: the overlay must
    * not scan memory DirectDraw gives to another surface); the record forgotten only once hidden (a refused one stays for the next hide) */
   while(!(hid=ov_hide_ok())&&GetTickCount()-t0<500UL)Sleep(1);
   if(!hid){vx_ovl_req q;DWORD r[VXO_REPLY_DWORDS];memset(&q,0,sizeof(q));memset(r,0,sizeof(r));q.cmd=VXO_HIDE;q.flags=VXO_FORCE;hid=ov_call(&q,r)&&r[VXO_R_RESULT]==0;} /* .885 (CRITIQUE_R14C_884 R10-227): still pending after 500 ms: hidden by force before the memory is freed */
   if(hid){ov_pid=0;ov_src=0;ov_off=0xFFFFFFFFUL;}} /* .880 (R10-132): the three together */
 }
 return DDHAL_DRIVER_NOTHANDLED;
}
static DWORD VXWaitVB_impl(LPDDHAL_WAITFORVERTICALBLANKDATA p);
static DWORD WINAPI VXWaitVB_o(LPDDHAL_WAITFORVERTICALBLANKDATA p) {DWORD rc=VXWaitVB_impl(p);if(p)note2d(28,p->ddRVal,rc,0,p->dwFlags,0);return rc;}
static DWORD VXWaitVB_impl(LPDDHAL_WAITFORVERTICALBLANKDATA p) {
 DWORD r[VXF_REPLY_DWORDS],arg;
 if(p) p->ddRVal=DD_OK;
 if(!p||!vx_bind_hal(p->lpDD)) return DDHAL_DRIVER_NOTHANDLED;
 if(p->dwFlags==DDWAITVB_I_TESTVB) arg=0; else if(p->dwFlags&DDWAITVB_BLOCKEND) arg=2; else if(p->dwFlags&DDWAITVB_BLOCKBEGIN) arg=1; else return DDHAL_DRIVER_NOTHANDLED;
 if(!flip_call(VXF_WAITVB,arg,0,r)||r[VXF_R_RESULT]==VXF_UNSUPPORTED) return DDHAL_DRIVER_NOTHANDLED;
 if(!arg) p->bIsInVB=r[VXF_R_IN_VB];
 p->ddRVal=r[VXF_R_RESULT]==VXF_OK?DD_OK:DDERR_GENERIC; /* .705 (a review of .703): a wait that timed out or failed in the VxD is not a blank reached (it answered DD_OK) */
 return DDHAL_DRIVER_HANDLED;
}
/* v10.73: GetScanLine from the scan line counter; offered only when the registry gate SCANLINE=1 is set and the counter answers. */
DWORD WINAPI VXGetScanLine(LPDDHAL_GETSCANLINEDATA p) {
 DWORD r[VXF_REPLY_DWORDS],i;
 if(p) p->ddRVal=DD_OK;
 if(!p||!vx_bind_hal(p->lpDD)) return DDHAL_DRIVER_NOTHANDLED;
 for(i=0;i<3;i++) {
  if(!flip_call(VXF_SCAN,0,0,r)||r[VXF_R_RESULT]!=VXF_OK) return DDHAL_DRIVER_NOTHANDLED;
  if(r[VXF_S_STATUS]==1) {p->dwScanLine=r[VXF_S_LINE]; p->ddRVal=DD_OK; return DDHAL_DRIVER_HANDLED;}
  if(r[VXF_S_STATUS]==4) return DDHAL_DRIVER_NOTHANDLED; /* .737: no line for IGA2: DirectDraw answers it */
  if(r[VXF_S_STATUS]==2||r[VXF_S_STATUS]==3) {p->dwScanLine=0; /* 3: the counter is past the last visible line, i.e. in the vertical blank interval (the status port bit covers only part of it) */ p->ddRVal=DDERR_VERTICALBLANKINPROGRESS; return DDHAL_DRIVER_HANDLED;}
 }
 return DDHAL_DRIVER_NOTHANDLED;
}
/* Leaving exclusive mode: show the desktop again whatever the application did. The runtime still carries on afterwards. */
static DWORD VXSetExclusive_impl(LPDDHAL_SETEXCLUSIVEMODEDATA p);
static DWORD WINAPI VXSetExclusive_o(LPDDHAL_SETEXCLUSIVEMODEDATA p) {DWORD rc=VXSetExclusive_impl(p);if(p)note2d(29,p->ddRVal,rc,0,p->dwEnterExcl,0);return rc;}
/* .736 (the crash write-up of .733, fix 6): what a program leaves behind at a normal exit (DLL_PROCESS_DETACH) or when DirectDraw leaves
 * exclusive mode for it (SetExclusiveMode 0), which a crashed program may never reach: the display start (flip_pid), the palette (pal_pid),
 * the overlay (ov_pid), its "primary locked" records (lock_pid) and the VxD's exclusive flag (excl_pid). Given back when the next program
 * enters or leaves exclusive mode and the one that set them is no longer running (by its process, not its token: v10.470). Counts:
 * vx_dd_excl [0] enters, [1] leaves, [2] leftovers given back; vx_dd_excl_pid [0] the last enter's process, [1] the last leave's. */
static DWORD excl_pid;static LONG excl_tok;DWORD vx_dd_excl[3],vx_dd_excl_pid[2],vx_dd_excl_ref; /* .885: refused disables */
DWORD VX_DD_excl_owner(void) {return excl_pid;} /* .885 (R10-209, VXDDFIX 10) */
/* .737 (review audit #13): each leftover's process token beside its ID (VX_D3D_proc_token: new at each attach). pid_dead said alive for
 * the caller's own ID, so a program given a dead one's ID skipped the clean-up: the same ID under another token is an ended process's */
DWORD VX_DD_flip_pid(void) {return flip_pid;}
static int pid_dead(DWORD pid) {HANDLE h;DWORD code=0;if(!pid||pid==GetCurrentProcessId())return 0;h=OpenProcess(PROCESS_QUERY_INFORMATION,FALSE,pid);if(!h)return 1;if(!GetExitCodeProcess(h,&code))code=STILL_ACTIVE;CloseHandle(h);return code!=STILL_ACTIVE;}
static int pid_dead_t(DWORD pid,LONG tok) {LONG t;if(pid&&pid==GetCurrentProcessId()){t=VX_D3D_proc_token();return tok!=t&&tok!=1&&t!=1;}return pid_dead(pid);} /* token 1 either side (v10.470): by the ID alone */
static void excl_reclaim(void) {int i;
 if(flip_pid&&pid_dead_t(flip_pid,flip_tok)&&flip_reset_ok()){flip_pid=0;vx_dd_excl[2]++;}
 if(pal_pid&&pid_dead_t(pal_pid,pal_tok)){pal_desktop();vx_dd_excl[2]++;}
 if(ov_pid&&pid_dead_t(ov_pid,ov_tok)&&ov_hide_ok()){ov_pid=0;ov_src=0;ov_off=0xFFFFFFFFUL;vx_dd_excl[2]++;} /* .851 (38c): the three together */
 for(i=0;i<8;i++){const DWORD lp=lock_pid[i];const LONG lt=lock_tok[i];if(lp&&pid_dead_t(lp,lt)){lks_enter();if(lock_pid[i]==lp&&lock_tok[i]==lt){lock_pid[i]=0;vx_dd_excl[2]++;}lks_leave();}} /* .869 (fresh review of .869, 2): cleared under the table lock only while the entry is still the ended one (VX_DD_lock_image may have given it to a live process meanwhile) */
 if(excl_pid&&pid_dead_t(excl_pid,excl_tok)){DWORD v=0xFD000000UL,o[4];if(ioctl(VX_IOCTL_2D_CTRL,&v,4,o,16)){excl_pid=0;excl_tok=0;vx_dd_excl[2]++;}else vx_dd_excl_ref++;} /* .885 (CRITIQUE_884 R10-209): the owner kept when the VxD refused the disable (the next reclaim tries again), as VXSetExclusive_impl */
}
static DWORD VXSetExclusive_impl(LPDDHAL_SETEXCLUSIVEMODEDATA p) {
 if(p) p->ddRVal=DD_OK;
 if(p&&p->lpDD) (void)vx_bind_hal(p->lpDD); /* E775 (outside audit, HAL-16): pal_desktop below reads hal, which this callback never bound in a process that made no other call first */
 if(p){excl_reclaim();if(p->dwEnterExcl){vx_dd_excl[0]++;vx_dd_excl_pid[0]=GetCurrentProcessId();excl_pid=GetCurrentProcessId();excl_tok=VX_D3D_proc_token();}else{vx_dd_excl[1]++;vx_dd_excl_pid[1]=GetCurrentProcessId();}}
 if(p) {DWORD v=0xFD000000UL|(p->dwEnterExcl?1UL:0UL),o[4];const int ok=ioctl(VX_IOCTL_2D_CTRL,&v,4,o,16); /* v10.95: the VxD may run blits asynchronously while a DirectDraw exclusive mode lasts */
  if(!p->dwEnterExcl&&ok){excl_pid=0;excl_tok=0;}else if(!p->dwEnterExcl)vx_dd_excl_ref++;} /* .885: a refused leave counted with R10-209's */ /* .880 (R10-102): the owner cleared only once the VxD took the disable (a refused one is left for excl_reclaim) */
 if(p&&!p->dwEnterExcl&&flip_pid&&flip_reset_ok()) flip_pid=0; /* .737: kept when the reset was refused */
 if(p&&!p->dwEnterExcl) pal_desktop(); /* v10.71 */
 return DDHAL_DRIVER_NOTHANDLED;
}
DWORD vx_init_seen[3];
/* E771: every DirectDraw callback through a mark of its own (the callback's name is this wrapper; its body is NAME_o) (VXHANG, QueryPhases 642-643): vx_dd_cbid the callback entered (| 0x100 once it
 * has returned), vx_dd_cbn the entries. 1 Blt 2 CanCreate 3 Create 4 Lock 5 Unlock 6 GetBltStatus 7 Flip 8 GetFlipStatus 9 DestroySurface
 * 10 WaitForVerticalBlank 11 SetExclusiveMode 12 SetColorKey; 13-17 the vertex-buffer callbacks (vx_d3d_hal.c) */
volatile DWORD vx_dd_cbid,vx_dd_cbn;
volatile DWORD vx_dd_flips_n; /* .885 (S115): Flip calls (a new frame: rs_resync looks again) */
void VX_D3D_cka_touch(const void *); /* .900HA (S234): a keyed texture's copy remade after a write (vx_d3d_cka.inc) */
DWORD WINAPI VXBlit(LPDDHAL_BLTDATA p) {DWORD r;vx_dd_cbid=1;vx_dd_cbn++;RS_BUMP();r=VXBlit_o(p);RS_BUMP();if(p)VX_D3D_cka_touch(p->lpDDDestSurface); /* (review of S114 #2: and after the change) */vx_dd_cbid=1|0x100;return r;}
DWORD WINAPI VXCanCreate(LPDDHAL_CANCREATESURFACEDATA p) {DWORD r;vx_dd_cbid=2;vx_dd_cbn++;r=VXCanCreate_o(p);vx_dd_cbid=2|0x100;return r;}
DWORD WINAPI VXCreate(LPDDHAL_CREATESURFACEDATA p) {DWORD r;vx_dd_cbid=3;vx_dd_cbn++;r=VXCreate_o(p);vx_dd_cbid=3|0x100;return r;}
DWORD WINAPI VXLock(LPDDHAL_LOCKDATA p) {DWORD r;const int eb=p&&p->lpDDSurface&&(p->lpDDSurface->ddsCaps.dwCaps&DDSCAPS_EXECUTEBUFFER);vx_dd_cbid=4;vx_dd_cbn++;if(!eb)RS_BUMP();r=VXLock_o(p);if(!eb)RS_BUMP(); /* .896 (S144 fixed on: no bump for an execute buffer); (.888's S129 gone with S114: the epoch now serves S115's skip, vx_d3d_hal.c rs_resync); .891 (S144): a vertex or index buffer's lock changes no render state (R10-296's keep bits adopt what a call set) */vx_dd_cbid=4|0x100;return r;}
DWORD WINAPI VXUnlock(LPDDHAL_UNLOCKDATA p) {DWORD r;const int eb=p&&p->lpDDSurface&&(p->lpDDSurface->ddsCaps.dwCaps&DDSCAPS_EXECUTEBUFFER);vx_dd_cbid=5;vx_dd_cbn++;if(!eb)RS_BUMP();r=VXUnlock_o(p);if(!eb)RS_BUMP(); /* .891 (S144; .896 fixed on: no bump for an execute buffer) */vx_dd_cbid=5|0x100;return r;}
DWORD WINAPI VXGetBltStatus(LPDDHAL_GETBLTSTATUSDATA p) {DWORD r;vx_dd_cbid=6;vx_dd_cbn++;r=VXGetBltStatus_o(p);vx_dd_cbid=6|0x100;return r;}
DWORD WINAPI VXFlip(LPDDHAL_FLIPDATA p) {DWORD r;vx_dd_cbid=7;vx_dd_cbn++;vx_dd_flips_n++;r=VXFlip_o(p);vx_dd_cbid=7|0x100;return r;}
DWORD WINAPI VXGetFlipStatus(LPDDHAL_GETFLIPSTATUSDATA p) {DWORD r;vx_dd_cbid=8;vx_dd_cbn++;r=VXGetFlipStatus_o(p);vx_dd_cbid=8|0x100;return r;}
void VX_D3D_cka_gone(const void *); /* .900HB (S234) */
DWORD WINAPI VXDestroySurface(LPDDHAL_DESTROYSURFACEDATA p) {DWORD r;vx_dd_cbid=9;vx_dd_cbn++;if(p)VX_D3D_cka_gone(p->lpDDSurface);r=VXDestroySurface_o(p);vx_dd_cbid=9|0x100;return r;}
DWORD WINAPI VXWaitVB(LPDDHAL_WAITFORVERTICALBLANKDATA p) {DWORD r;vx_dd_cbid=10;vx_dd_cbn++;r=VXWaitVB_o(p);vx_dd_cbid=10|0x100;return r;}
DWORD WINAPI VXSetExclusive(LPDDHAL_SETEXCLUSIVEMODEDATA p) {DWORD r;vx_dd_cbid=11;vx_dd_cbn++;r=VXSetExclusive_o(p);vx_dd_cbid=11|0x100;return r;}
DWORD WINAPI VXColorKey(LPDDHAL_SETCOLORKEYDATA p) {DWORD r;vx_dd_cbid=12;vx_dd_cbn++;r=VXColorKey_o(p);vx_dd_cbid=12|0x100;return r;}
/* .818 (findings after VXCRACK on .816, lower items): a mode change runs DriverInit again while other programs call through the same
 * shared tables: the callbacks were zeroed and filled in place, the mode list cut to 0 and refilled. Both are now built aside (cb_n,
 * modes_n) and written over the live ones once: each field goes from its old value to its new one (the same value when nothing changed).
 * The bits VX_D3D_init sets (GETDRIVERINFO2, GetDriverInfo, the D3D DestroySurface) keep their values until it sets them exactly. */
static VMDAHALCB32_t cb_n;static DDHALMODEINFO2_t modes_n[DISP_MODES_MAX];
DWORD WINAPI DriverInit(LPVOID ptr) {
 DWORD i,nm; DEVMODEA dm; vx_status_t s; vx2d_stats st; int ov;
 /* .581 (VX800 board: DirectDraw ran without the HAL and no log said why): vx_init_seen[0] calls, [1] where the last one ended (1-7 the
  * check that refused it, 0x100 accepted), [2] the VxD's stage | failure << 8 | VGA mode << 16 | depth << 24 at that call; VXREG prints them */
 vx_init_seen[0]++; vx_init_seen[2]=0;
 if(!ptr) {vx_init_seen[1]=1; return 0;}
 hal=ptr;
 if(hal->dwSize!=sizeof(*hal)||!hal->pFBHDA32) {vx_init_seen[1]=2; return 0;}
 if(!ioctl(VX_IOCTL_STATUS,NULL,0,&s,sizeof(s))||s.magic!=VX_MAGIC) {vx_init_seen[1]=3; return 0;}
 vx_init_seen[2]=(s.stage&0xFFUL)|((s.failure&0xFFUL)<<8)|((s.vga_mode?1UL:0UL)<<16)|((s.bpp&0xFFUL)<<24);
 if(s.stage!=6||s.failure||s.vga_mode) {vx_init_seen[1]=4; return 0;}
 if(!ioctl(VX_IOCTL_2D_STATS,NULL,0,&st,sizeof(st))||st.abi!=VX2D_ABI) {vx_init_seen[1]=5; return 0;}
 if(s.bpp!=8&&s.bpp!=16&&s.bpp!=32) {vx_init_seen[1]=6; return 0;}
 if((DWORD)hal->pFBHDA32->vram_pm32!=s.fb_linear) {vx_init_seen[1]=7; return 0;}
 vx_init_seen[1]=0x100;
 hal->hInstance=(DWORD)instance;
 memset(&cb_n,0,sizeof(cb_n));
 cb_n.Blt=VXBlit; cb_n.CanCreateSurface=VXCanCreate; cb_n.CreateSurface=VXCreate;
 cb_n.Lock=VXLock; cb_n.Unlock=VXUnlock; cb_n.GetBltStatus=VXGetBltStatus; cb_n.SetColorKey=VXColorKey;
 cb_n.flags=DDHALINFO_ISPRIMARYDISPLAY|DDHALINFO_MODEXILLEGAL;
 hal->createPalette32=VXCreatePalette; hal->destroyPalette32=VXDestroyPalette; hal->setEntries32=VXSetEntries; hal->setPalette32=VXSetPalette; /* v10.71: set at every depth, each declines outside 8bpp (a game may switch to 8bpp later) */
 /* v10.59: flip chain and vertical blank, only when the VxD verified them (the DRV advertises DDSCAPS_FLIP from cb32.Flip) */
 {
  DWORD r[VXF_REPLY_DWORDS]; int ok; ok=flip_call(VXF_QUERY,0,0,r);
  if(ok&&r[VXF_R_RESULT]==VXF_OK&&r[VXF_R_STATE]==VXF_ST_DIRECT) {
   cb_n.Flip=VXFlip; cb_n.GetFlipStatus=VXGetFlipStatus; cb_n.flags|=VX_CB32_DISPFLIP;
  }
  /* .851 (REVIEW_850B 38f): SetExclusiveMode always (registered only with display flipping, leaving exclusive mode never ran it: an 8-bit
   * game's palette stayed on the desktop and excl_reclaim never ran) */
  cb_n.SetExclusiveMode=VXSetExclusive;
  if(ok&&r[VXF_R_VBLANK]==1) cb_n.WaitForVerticalBlank=VXWaitVB;
 }
 /* v10.106: overlay, only when ACCEL_OVERLAY is set in the VxD (the DRV then advertises the overlay capabilities from these pointers). Flip is needed for overlay chains even when the display cannot flip. */
 cb_n.UpdateOverlay=NULL; cb_n.SetOverlayPosition=NULL; cb_n.DestroySurface=NULL;
 ov_m=ov_mask(); ov=(ov_m&3)!=0;
 if(ov) {
  cb_n.UpdateOverlay=VXUpdateOverlay; cb_n.SetOverlayPosition=VXSetOverlayPosition; cb_n.DestroySurface=VXDestroySurface;
  if(!cb_n.Flip) {cb_n.Flip=VXFlip; cb_n.GetFlipStatus=VXGetFlipStatus;}
 }
 {
  DWORD r[VXF_REPLY_DWORDS];int sl=0,k_;
  /* .894 (CRITIQUE_R16A_890 R10-340): status 3 (the counter in a porch, outside the picture) is part of every frame of a working counter:
   * sampled again up to three times, a millisecond apart, before the call is withdrawn; 4 (not handled) withdraws it at once */
  for(k_=0;k_<4;k_++){if(!flip_call(VXF_SCAN,0,0,r)||r[VXF_R_RESULT]!=VXF_OK)break;if(r[VXF_S_STATUS]==1||r[VXF_S_STATUS]==2){sl=1;break;}if(r[VXF_S_STATUS]!=3)break;Sleep(1);} /* .885 (R10-213): offered when the counter answers (the SCANLINE gate is gone); (R14C R10-230) a line or the blank: not 3 or 4 (IGA2-only: no line to read) */
  hal->getScanLine32=sl?VXGetScanLine:NULL; /* v10.73; .880 (R10-133): worked out first and stored once (another process reads it: never NULL in between, the .818 rule) */
 }
 cb_n.flags|=hal->cb32.flags&DDHALINFO_GETDRIVERINFO2; cb_n.GetDriverInfo=hal->cb32.GetDriverInfo; /* (.818: VX_D3D_init sets both exactly) */
 if(!cb_n.DestroySurface&&hal->d3dhal_global) cb_n.DestroySurface=hal->cb32.DestroySurface;
 if(!cb_n.DestroySurface) cb_n.DestroySurface=VXDestroySurface; /* .880 (R10-134): always (with 3D, the overlay and display flipping all off, a primary destroyed while locked kept its cursor bracket and an offscreen surface's memory went back without the engine wait) */ /* .875 (CRITIQUE_R10_872 R10-77): display flipping without overlay or 3D: set before the copy (it published NULL until the line below put it back; .818: a rebuild never makes a callback NULL in between) */
 memcpy(&hal->cb32,&cb_n,sizeof(cb_n));
 VX_D3D_init(hal);
 if(hal->d3dhal_global)hal->cb32.DestroySurface=VXDestroySurface;
 else hal->cb32.DestroySurface=VXDestroySurface; /* .880 (R10-134) */ /* .818: the kept value, when D3D is off now; .875: the display-flipping case is set before the copy (R10-77), .870's (R9-10) line here gone */
 nm=0;
 for(i=0;i<4096&&nm<DISP_MODES_MAX;i++) {
  DDHALMODEINFO2_t *m;
  memset(&dm,0,sizeof(dm)); dm.dmSize=sizeof(dm);
  if(!EnumDisplaySettingsA(NULL,i,&dm)) break;
  if(dm.dmBitsPerPel!=8&&dm.dmBitsPerPel!=16&&dm.dmBitsPerPel!=32) continue;
  m=&modes_n[nm++]; memset(m,0,sizeof(*m));
  m->dwWidth=dm.dmPelsWidth; m->dwHeight=dm.dmPelsHeight; m->dwBPP=dm.dmBitsPerPel;
  m->lPitch=((m->dwWidth*(m->dwBPP/8))+7)&~7UL; m->wRefreshRate=0;
  if(m->dwBPP==8) m->wFlags=DDMODEINFO_PALETTIZED;
  else {m->dwRBitMask=m->dwBPP==16?0xF800:0xFF0000; m->dwGBitMask=m->dwBPP==16?0x7E0:0xFF00; m->dwBBitMask=m->dwBPP==16?31:255;}
 }
 /* .900B (R10-418): the DirectDraw-only low-resolution modes (320x200, 320x240, 400x300, 512x384, 640x400 at 8, 16 and 32 bits), from the
  * VxD's own list (VX_probe sub 8: only the ones it can set, each with its real pitch); not in the registry, so EnumDisplaySettings above
  * never gives them and Display Properties never lists them */
 {DWORD in[2],o[64],k,j;in[0]=8;in[1]=0;
  if(ioctl(VX_IOCTL_PROBE,in,8,o,sizeof(o))&&o[0]==VX_MAGIC&&o[1]==8)for(k=0;k<o[2]&&k<18&&nm<DISP_MODES_MAX;k++){
   const DWORD w=o[3+k*2]&0xFFFUL,h=(o[3+k*2]>>12)&0xFFFUL,b=o[3+k*2]>>24;DDHALMODEINFO2_t *m;
   for(j=0;j<nm;j++)if(modes_n[j].dwWidth==w&&modes_n[j].dwHeight==h&&modes_n[j].dwBPP==b)break;
   if(j<nm||(b!=8&&b!=16&&b!=32))continue;
   m=&modes_n[nm++];memset(m,0,sizeof(*m));
   m->dwWidth=w;m->dwHeight=h;m->dwBPP=b;m->lPitch=(LONG)o[4+k*2];m->wRefreshRate=0;
   if(b==8)m->wFlags=DDMODEINFO_PALETTIZED;
   else {m->dwRBitMask=b==16?0xF800:0xFF0000;m->dwGBitMask=b==16?0x7E0:0xFF00;m->dwBBitMask=b==16?31:255;}}}
 /* Ensure the current mode is represented even with a sparse registry. */
 for(i=0;i<nm;i++) if(modes_n[i].dwWidth==s.width&&modes_n[i].dwHeight==s.height&&modes_n[i].dwBPP==s.bpp) break;
 if(i<nm&&s.video_pitch) modes_n[i].lPitch=s.video_pitch; /* .885 (CRITIQUE_R14C_884 R10-231): the current mode's real pitch, not the guess (the others' are the BIOS's, known only once set) */
 if(i==nm&&i<DISP_MODES_MAX) {
  DDHALMODEINFO2_t *m=&modes_n[nm++]; memset(m,0,sizeof(*m));
  m->dwWidth=s.width; m->dwHeight=s.height; m->dwBPP=s.bpp; m->lPitch=s.video_pitch;
  if(s.bpp==8) m->wFlags=DDMODEINFO_PALETTIZED;
  else {m->dwRBitMask=s.bpp==16?0xF800:0xFF0000; m->dwGBitMask=s.bpp==16?0x7E0:0xFF00; m->dwBBitMask=s.bpp==16?31:255;}
 }
 memcpy(hal->modes,modes_n,nm*sizeof(modes_n[0]));if(hal->modes_count!=nm)hal->modes_count=nm; /* .818: in one copy (the list was cut to 0 and refilled) */
 return 1;
}
/* .851 (REVIEW_850B 38l): det_tok is DllMain's own (a shared static: two processes detaching at once compared against each other's token) */
#define TOK_MINE(t) ((t)==det_tok||(t)==1||det_tok==1) /* token 1 either side: as pid_dead_t */
BOOL WINAPI DllMain(HINSTANCE h,DWORD why,LPVOID reserved) {
 LONG det_tok=0;
 (void)reserved;
 if(why==DLL_THREAD_DETACH) {extern void VX_D3D_thread_gone(void);VX_D3D_thread_gone();ro_thread_gone();sh_clear_me();return TRUE;} /* .888 (R10-285 review): its short-reply mark */
 if(why==DLL_PROCESS_DETACH) sh_proc_gone(); /* .888 (R10-285 review) */ /* .843 (REVIEW_841K 9a B2): thread calls kept (DisableThreadLibraryCalls dropped) */
 if(why==DLL_PROCESS_ATTACH) {instance=h; dev_attach(GetCurrentProcessId()); VX_D3D_attach(1);
  {DWORD in[2],o[8];in[0]=0xBC;in[1]=0x44B;memset(o,0,sizeof(o)); /* .676: ACCEL_D3D_PRECULL and ACCEL_D3D_IXSKIP as the registry holds them now (TEXDBG BC 44B), so each program run takes the values set before it: the A/B needs no restart */
   if(ioctl(0x85500022UL,in,8,o,32)&&(o[0]&0xFF)==0xBC&&o[1]==0x44B){extern void VX_D3D_switches(const DWORD *o);VX_D3D_switches(o);}
   in[1]=0x4E10000UL;memset(o,0,sizeof(o));vx_vsyncoff=(ioctl(0x85500022UL,in,8,o,32)&&(o[0]&0xFF)==0xBC&&o[1]==0x4E10000UL)?(o[2]!=0):0; /* .888 (R10-295): VSYNCOFF */ /* .846: in one place (vx_d3d_hal.c), read again at each context made */ /* .698: o[3] ACCEL_D3D_GUARDBAND (each program as it starts: the A/B needs no restart) */ /* .682: o[2] ACCEL_D3D_TNFASTIX, the one switch left */}} /* v10.319: this process's callback-lock token (vx_d3d_hal.c) */
 if(why==DLL_PROCESS_DETACH) {int i;DWORD me=GetCurrentProcessId();LONG tok=VX_D3D_proc_token();det_tok=tok; /* E776 (outside audit, HAL-18): kept for the checks below (VX_D3D_attach(0) gives the token up first) */ /* .659: this process's staging block and open primary brackets given up */
  {HGLOBAL fr[STAGE_SLOTS];int nf=0;lks_enter_x(reserved!=0);for(i=0;i<STAGE_SLOTS;i++)if(stage_pid[i]==me&&TOK_SAME(stage_tok[i],tok)){if(stage_hs[i])fr[nf++]=stage_hs[i];stage_hs[i]=NULL;stage_ns[i]=0;stage_tok[i]=0;stage_pid[i]=0;stage_use[i]=0;}lks_leave(); /* .870 (R9-8): under the table lock */
   if(!reserved)while(nf)GlobalFree(fr[--nf]);} /* .875 (R10-76): freed after the lock is left (GlobalFree under it held every process's table); .880 (R10-129): not at ExitProcess (reserved != 0: a killed thread may hold the heap's lock, and the process never exited; the memory goes with the process) */
  {DWORD c=0;lks_enter_x(reserved!=0);for(i=0;i<PA_N;i++)if(pa_n[i]&&pa_pid[i]==me&&TOK_SAME(pa_tok[i],tok))c+=pa_take_l(i);lks_leave();while(c--)(void)access(2);}
  ro_proc_gone(me,tok,reserved!=0);} /* .875 (R10-78): its read-only Lock records */
 if(why==DLL_PROCESS_DETACH) {int i;VX_D3D_attach(0);lks_enter_x(reserved!=0);for(i=0;i<8;i++)if(lock_pid[i]==GetCurrentProcessId())lock_pid[i]=0;lks_leave();lks_drop(GetCurrentProcessId(),reserved!=0);} /* v10.435; .851 (38h): its layout-lock slots; .869: under the table lock, a holder of this process taken over at once on process exit (reserved: its other threads already ended; on FreeLibrary they still run) */
 if(why==DLL_PROCESS_DETACH&&flip_pid==GetCurrentProcessId()&&TOK_MINE(flip_tok)&&flip_reset_ok()) flip_pid=0; /* E776 (HAL-18): this process's, not an ended one's under the same ID */
 if(why==DLL_PROCESS_DETACH&&ov_pid&&ov_pid==GetCurrentProcessId()&&TOK_MINE(ov_tok)&&ov_hide_ok()) {ov_pid=0; ov_src=0; ov_off=0xFFFFFFFFUL;} /* v10.106; .737: kept when the hide was refused; .851 (38c): with ov_src and ov_off */
 /* .851 (REVIEW_850B 38m): a process ending in exclusive mode without SetExclusiveMode(0): the VxD's asynchronous-blit gate closed now (it
  * stayed on until another exclusive program or a GDI call) */
 if(why==DLL_PROCESS_DETACH&&excl_pid&&excl_pid==GetCurrentProcessId()&&TOK_MINE(excl_tok)) {DWORD v=0xFD000000UL,o[4]; if(ioctl(VX_IOCTL_2D_CTRL,&v,4,o,16)){excl_pid=0;excl_tok=0;}else vx_dd_excl_ref++;} /* .885 (R10-209): kept on a refusal: excl_reclaim from another process takes it */
 if(why==DLL_PROCESS_DETACH) {DWORD me=GetCurrentProcessId(); int i,mine=0; for(i=0;i<DEV_SLOTS;i++) if(dev_pid[i]==me) mine=1; if(pal_pid==me&&TOK_MINE(pal_tok)) mine=2; /* .737 (review audit #55): its palette given back even without a device slot of its own (one is opened for it) */ if(mine) {if(pal_pid==me&&TOK_MINE(pal_tok)) pal_desktop(); /* .885 (CRITIQUE_R14C_884 R10-229): the token too (a dead program's ID given again) */ /* v10.140: not on every exit (DDHELP and other HAL callers have slots too) */ dev_close(me);}} /* .851 (REVIEW_850B 38s): the old device / device_pid pair (set, cleared, never read; its dev_for could open a handle nothing closed) deleted */ /* v10.139 (review F11) */
 return TRUE;
}
