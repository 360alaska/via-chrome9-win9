/* Win98 VxD owner for native 3D requests. Copyright 2026, MIT. */
#include "winhack.h"
#include "vmm.h"
#include "vxd_lib.h"
#include "vx85598.h"
#include "3d_accel.h"
#include "vx_native3d.h"
#include <stddef.h>
#include "vx855_2d.h"
#include "vx_smp.h" /* .520: the sampler's phases (vx_smp_ph) */
volatile uint32_t vx_smp_ph; /* .520: the step the VxD is at (VX_SMP_PH_*), for the sampler */
#define SMP_PH(x) do{vx_smp_ph=(x);}while(0)
#define IO_IN8
#define IO_OUT8
#define IO_IN32
#define IO_OUT32 /* .843: dev_gone's PCI read */
#include "io32.h"
extern FBHDA_t *hda;
int VX2D_busy(void);
int VX2D_lost(void);
int VX3D_busy(void);
int VX3D_lab_busy(void);
void VX2D_sync(void);
void VX2D_3d_reset(void); /* v10.281 */
void vx_lock(void);void vx_unlock(void); /* .515 (vx855_2d.c) */
int VX_setmode_busy(void); /* .888 (R10-267b): vxd_vesa.c */
unsigned long VX_irq_save(void);
void VX_irq_restore(unsigned long);
#pragma aux VX_irq_save = "pushfd" "pop eax" "cli" value [eax] modify exact [eax];
#pragma aux VX_irq_restore = "push eax" "popfd" parm [eax] modify exact [];
static uint32_t mapped,running,fault,submitted,triangles,clears,last_status,last_result;
static uint32_t publication_word;
/* v10.218: why the last submit was refused as BUSY (nothing was sent to the engine), in last_result bits 8 and up: 1 = the 3D or 2D side
 * was running (bit 16 = 3D, bit 17 = 2D); 2 = SR1A bit 6/1 or SR4E bits 5:4 set (SR1A in bits 23:16, SR4E in 31:24); 3 = the engine clock
 * was not locked (SR3C in bits 23:16). */
static uint32_t busy_why;
/* v10.210: registry ACCEL_D3D_RECOVER (default 1). A draw that times out no longer fences 3D and 2D until reboot: the engine is reset
 * the way v9.40 recovered it on the board (SR4E bits 5:4 = 01 pulsed, then SR1A bit 6 pulsed if still busy, 5 ms each way), then given
 * 250 ms to read idle (0x400 & 1FF7 = 0). Idle: the draw is dropped (never replayed) and VX3DN_RECOVERED returned; the device stays
 * usable. Not idle: the old fence. vx3dn_rec[]: recoveries, failures, status before, status after, last step (1 SR4E, 2 SR4E + SR1A). */
/* .831: vx3dn_recover (ACCEL_D3D_RECOVER, hard-coded 1 since the registry rule) deleted with its never-taken 0 path */
/* .689 (T688 board A: after a ring hang the engine was reset and drawing went on through one-shot fetches, which hung again and again: 41
 * hangs and 41 resets of up to 250 ms each in one VXNOSYNC run, the machine stalled for seconds, and each reset's SR1A pulse is the one
 * suspected of breaking the cursor): the engine is reset once a session. A second hang loses the device (fault, VX2D_device_lost: no 3D,
 * the 2D side by the CPU) instead of another reset. VXREG's capture tests (rh_capture) keep their own reset. vx3dn_rec[0] stays the
 * recoveries (at most 1 now), vx3dn_rec[1] the hangs that lost the device. */
void VX2D_device_lost(void);
static uint32_t rec_tries,rec_good,rec_good_at,rec_hung_resets;uint32_t vx3dn_rec_run,vx3dn_rec_runmax,vx3dn_rec_limit=8,vx3dn_rec_off,vx3dn_gave_up,vx3dn_xr_late,vx3dn_fr_late;static int rec_ring_hung,rec_refused;
/* .689: resets in a row with no group finished between them (rec_good unchanged) are counted; past vx3dn_rec_limit (8; the emulator's
 * no-vertex-area check needs 4) the device is lost instead, and after a ring hang (rec_ring_hung, fx_ring_hang) past 1: T688 had 41 in a
 * row after one, each up to 250 ms, then the cursor fault and a crash at the restart.
 * .695 (review of .694): after a ring hang the limit is a total, not a run: one reset (the hang's own) in the session, rec_hung_resets.
 * A run would start over at every group that finished between two hangs, so T688's 41 hangs could come back with good groups between
 * them. Before any ring hang the run limit (8) stays: one-shot hangs with work done between them are recovered as before. */
static int recover_once(void) {
 if(rec_tries&&rec_good==rec_good_at)vx3dn_rec_run++;else vx3dn_rec_run=1;
 if(vx3dn_rec_run>vx3dn_rec_runmax)vx3dn_rec_runmax=vx3dn_rec_run;
 if(rec_ring_hung?rec_hung_resets>=1:vx3dn_rec_run>vx3dn_rec_limit){rec_refused=1;return 0;}
 if(rec_ring_hung)rec_hung_resets++;
 rec_tries++;rec_good_at=rec_good;return 1;
}
uint32_t vx3dn_rec[5];
static void publish(void) {
 /* Drain CPU/WC framebuffer stores before GPU use and after CPU clears,
  * without requiring SSE/SFENCE in a 486-targeted VxD. */
 _asm {xor eax,eax
       xchg [publication_word],eax}
}
/* v10.390 (advice: the Linux VIA DRM flushes write combining and reads the ring's last word back before every kick; a locked
 * instruction drains WC buffers on Intel, the board's CPU is a VIA C7): before a fetcher start or kick, SFENCE when the CPU has SSE
 * (CPUID 1 EDX bit 25, looked up once) and a read of the last word written (ACCEL_D3D_WCFLUSH, default 1) */
unsigned long fx_cpuid_ok(void); /* EFLAGS.ID toggles */
#pragma aux fx_cpuid_ok = 0x9C 0x58 0x89 0xC1 0x35 0x00 0x00 0x20 0x00 0x50 0x9D 0x9C 0x58 0x51 0x9D 0x31 0xC8 value [eax] modify exact [eax ecx];
unsigned long fx_cpuid1_edx(void);
#pragma aux fx_cpuid1_edx = 0xB8 0x01 0x00 0x00 0x00 0x0F 0xA2 0x89 0xD0 value [eax] modify exact [eax ebx ecx edx];
void fx_sfence(void);
#pragma aux fx_sfence = 0x0F 0xAE 0xF8 modify exact [];
static int fx_sse=-1; /* .737: vx3dn_wc_stat removed (its only reader was a shadowed TEXDBG branch) */
static void fx_wc_flush(uint32_t last_off) {
 if(fx_sse<0)fx_sse=fx_cpuid_ok()?(int)((fx_cpuid1_edx()>>25)&1):0;
 if(fx_sse)fx_sfence();
 if(last_off>=4)(void)*(volatile uint32_t*)(vx_status.fb_linear+last_off-4);
}
int VESA_draw_needs_exclusion(unsigned long off,unsigned long bytes); /* vxd_vesa.c, v10.371 */
static vx3dn_packet request_copy;
/* v10.220: ACCEL_D3D_POSTED (default 1): engine writes are posted. Every write used to be followed by a read of 0x400 (status), about
 * 600 extra reads per 48-vertex packet. x86 uncached writes stay in order and the next read (the idle wait's) flushes them, as VIA's
 * DRM writes its PCI command stream. 0 = the read after every write, as before. TEXDBG 0x78 on, 0x79 off, 0x7A reads.
 * vx3dn_prof: draw packets, TSC cycles / 256 in VX3DN_submit for them, engine writes, status reads, other reads, clears, their cycles (TEXDBG 0x76 reads,
 * 0x77 reads and clears). */
/* .738: vx3dn_posted removed (always 1: posted engine writes) */
uint32_t vx3dn_prof[8];
unsigned long VX_tsc(void);
#pragma aux VX_tsc = 0x0F 0x31 value [eax] modify exact [eax edx];
#include "vx_lat.h"
/* v10.329: the profile (the TSC readings, the latency distributions, the register-access counts) only while vx_prof is set: registry
 * ACCEL_PROFILE (default 0), TEXDBG 0x6C on / 0x6D off / 0x6E reads, and on at a request that clears a profile (the test programs and
 * VXGL_LOG clear before they measure). Off, a reading is 0 and nothing is added: the recovery and hang records stay as they were */
volatile uint32_t vx_prof;
static unsigned long PT(void) {return vx_prof?VX_tsc():0UL;}
#define LAT(l,v) do{if(vx_prof){const unsigned long f_=VX_irq_save();vx_lat_add(l,v);VX_irq_restore(f_);}}while(0) /* .900L (R18_900K M01 B9): a sample added whole (VX3DN_lat reads and clears with interrupts off too) */
/* v10.321: latency distributions (TSC cycles; TEXDBG 0x64-0x67 read one, 0x68 clears them): [0] the 3D critical section held (entry to
 * exit, every 3D call), [1] fetch_idle (the wait for the engine to read idle), [2] the wait for the draw before (fx_retire with a draw in
 * flight), [3] a whole draw submit or batch call */
vx_lat vx3dn_lat[4];
static uint32_t cs_t0,cs_depth;
/* TEXDBG 0x64-0x67: [0] the code, [1] samples, [2] p50, [3] p95, [4] p99, [5] max (TSC cycles), [6] sum (cycles / 256); 0x68 clears them */
void VX3DN_lat(uint32_t code,uint32_t *o) {
 uint32_t k,i;o[0]=code;
 if(code>=0x64&&code<0x68){vx_lat s;{const unsigned long f=VX_irq_save();s=vx3dn_lat[code-0x64];VX_irq_restore(f);}vx_lat_out(&s,o+1);} /* .900L (M01 B9): a snapshot, then worked out */
 else if(code==0x68){const unsigned long f=VX_irq_save();for(k=0;k<4;k++){vx3dn_lat[k].n=vx3dn_lat[k].sum=vx3dn_lat[k].max=0;for(i=0;i<VX_LAT_B;i++)vx3dn_lat[k].h[i]=0;}VX_irq_restore(f);}
}
unsigned long cs_tsc(void);
#pragma aux cs_tsc = 0x0F 0x31 value [eax] modify exact [eax edx];
static uint32_t cs_wt; /* v10.393: TSC / 256 waited for the critical section (the slow-call records) */
/* .512: the thread waiting in cs_enter for the system critical section (the sampler, while it is on, records what runs meanwhile: the
 * holder; board, GTA3 .511: clears waited 86-194 ms for it). */
volatile uint32_t vx_cs_waiter;
uint32_t vx_smp_active(void);
static void cs_enter(void) {const int tw=vx_prof!=0;uint32_t a=tw?cs_tsc():0;const int s=vx_smp_active()!=0;if(s)vx_cs_waiter=(uint32_t)Get_Cur_Thread_Handle();vx_lock();if(s)vx_cs_waiter=0;if(tw)cs_wt+=(cs_tsc()-a)>>8; /* .862 (SPD861, REVIEW_860F 67t): the wait's two time stamps only under the profile (the slow-call records' wait column is 0 without it) */if(!cs_depth++)cs_t0=PT();} /* .820 (S1): the waiter (only the sampler reads it) only while it runs */
/* .818 (findings after VXCRACK on .816, lower items): vx3dn_vsrc points into the caller's packet (its process's memory) and vx3dn_vsrc_pkt at
 * request_copy, which every caller reuses: they were left set when a call ended, so a later call that reached request_copy without the copy
 * that sets them (bad_note, the emitter's p==vx3dn_vsrc_pkt tests) read the last caller's address in another process. Cleared as the
 * outermost call leaves */
extern const uint32_t *vx3dn_vsrc;extern const vx3dn_packet *vx3dn_vsrc_pkt;
static void cs_leave(void) {if(cs_depth&&!--cs_depth){if(cs_t0)LAT(&vx3dn_lat[0],PT()-cs_t0);cs_t0=0; /* .900L (R18_900K M01 B8): only a hold whose start was measured (the profile turned on inside it had cs_t0 0) */vx3dn_vsrc=0;vx3dn_vsrc_pkt=0;}vx_unlock();}
static uint32_t read_mmio(void *ctx,uint32_t r) {(void)ctx;if(vx_prof){if(r==0x400)vx3dn_prof[3]++;else vx3dn_prof[4]++;}return *(volatile uint32_t*)(mapped+r);}
static void write_mmio(void *ctx,uint32_t r,uint32_t v) {(void)ctx;*(volatile uint32_t*)(mapped+r)=v;if(vx_prof)vx3dn_prof[2]++;}
static uint32_t read_fb(void *ctx,uint32_t r) {(void)ctx;return *(volatile uint32_t*)(vx_status.fb_linear+r);}
static void write_fb(void *ctx,uint32_t r,uint32_t v) {(void)ctx;*(volatile uint32_t*)(vx_status.fb_linear+r)=v;}
static uint32_t ticks(void *ctx) {(void)ctx;return Get_System_Time();}
static unsigned char sr(unsigned char i) {outp(0x3C4,i);return inp(0x3C5);}
static void sw(unsigned char i,unsigned char v) {outp(0x3C4,i);outp(0x3C5,v);}
static void wait5(void) {uint32_t s=Get_System_Time();while((uint32_t)(Get_System_Time()-s)<5)(void)read_mmio(0,0x400);}
static void pulse(unsigned char i,unsigned char on,unsigned char clear) {
 unsigned long f;unsigned char old,v;
 f=VX_irq_save();old=inp(0x3C4);v=sr(i);sw(i,(unsigned char)((v&~clear)|on));outp(0x3C4,old);VX_irq_restore(f);wait5();
 f=VX_irq_save();old=inp(0x3C4);v=sr(i);sw(i,(unsigned char)(v&~clear&~on));outp(0x3C4,old);VX_irq_restore(f);wait5(); /* .900L (R18_900K M01 B5): the register read again for the second phase (not the value from before the 5 ms wait) */
}
/* called with SR10 unlocked (inside the submit's sequencer window); returns 1 when the engine reads idle again */
extern volatile uint32_t vx2d_reset_epoch;
/* v10.382 (board, VXRING v2.1 op 9): the fetcher's read pointer stays where its last words ended after the stop (68 = 0A0000). Writing
 * the pause (64/65) for a new start kicks it from there before 68 = 0A0001 moves it to the new start: the words after the old position
 * ran for about the time of the register writes in between (2-6 trap cells of 256 bytes; written after the stop or before it alike;
 * none when they were no-op blocks, none when the new start was the old position). fx_pend: the GPU offset where the words the fetcher
 * last ran end (0xFFFFFFFF not known: after a reset or VXRING) */
static uint32_t fx_pend=0xFFFFFFFFUL;uint32_t vx3dn_gap_stat[3]; /* starts with a gap written over, its words, starts with the old position not known */
static void fx_park_forget(void); /* v10.391 */
/* v10.402: XP's ring in GART-mapped system memory (the xr_ functions below). xr_state: -1 off for good (vx3dn_xr_stat[1]
 * says why), 0 not set up, 1 the page table set and the ring not running, 2 the ring running */
/* .625: the ring's size, a tuning value under test (ACCEL_D3D_RINGKB: 256, 512 or 1024; 256 as before). Board, .623-.624, GTA3: 36 MB of
 * command words a second through a 256 KB ring is 152 wraps a second, and the writer met the fetcher 11,383 times in 120 s; each time
 * it waits for everything kicked (about 0.5 ms). A longer ring holds more of a frame's 1.8 MB, so the CPU builds on while the engine
 * draws. Read once, before the ring's memory is allocated. */
/* .626: 2048 and 4096 KB too (the page table has 16384 entries; the ring takes 0x100 onward). When the pages cannot be had the size is
 * halved down to 256 KB before the ring is given up. */
uint32_t vx3dn_xr_pages=64;
#define XR_PAGES_MAX 1024UL
#define XR_PAGES ((uint32_t)vx3dn_xr_pages)
#define XR_BYTES (XR_PAGES*4096UL)
#define XR_IDX0 0x100UL
#define XR_GPU (XR_IDX0<<12)
#define XR_END (XR_GPU+XR_BYTES-0x10UL)
#define XR_WRAP (XR_BYTES-256UL) /* v10.404: the wrap point, a block before the ring's end (62/63) as XP's always is */
#define XR_ENTRIES 16384UL
volatile uint32_t vx3dn_xr=1;
volatile unsigned long vx3dn_gart_off;
volatile uint32_t vx3dn_xr_cr_pause; /* the command regulator's busy bit (0x400 bit 4) seen set with the fetcher at its pause (vx855_2d.c) */
uint32_t vx3dn_xr_stat[72]={1};
static int xr_state,xr_ran,xr_tested,xr_after_wrap,xr_wrapgrp,xr_lap;extern uint32_t vx3dn_chip900;
/* v10.410: [0] wraps, [1] space checks, [2] waits they took, [3-5] 43C, 444, 400 when the last post-wrap kick was written again
 * (TEXDBG 0xBC 0x95) */
uint32_t vx3dn_xr_stat2[6];static uint32_t xr_lin,xr_next,xr_pend;
/* v10.407: where XP's ring spends the CPU's time (TSC / 256; TEXDBG 0xBC 0x92-0x93 reads, 0x94 clears): [0] opening groups (wraps,
 * starts), [1] the fence and the group's tail words, [2] the cache flush, [3] the 2D registers read again before a kick, [4] the kick's
 * register writes, [5] the recorder after a kick, [6] retire waits, [7] the 2D registers put back after one; counts: [8] 2D re-reads,
 * [9] put-backs, [10] kicks, [11] retires */
uint32_t vx3dn_xr_prof[12];
#define XP_ADD(i,t) (vx3dn_xr_prof[i]+=(PT()-(t)+128)>>8)
static int fx_in_ring(uint32_t a) {return xr_lin&&a>=XR_GPU&&a<XR_GPU+XR_BYTES;}
static uint32_t fx_rd(uint32_t a) {return fx_in_ring(a)?*(volatile uint32_t*)(xr_lin+a-XR_GPU):*(volatile uint32_t*)(vx_status.fb_linear+a);}
#define RESET_IDLE_MASK VX3DN_IDLE_MASK /* v10.391 (review): the reset's idle check also waits for bit 20, which fetch_idle and XP's wait (0x101FF3) test */
/* .688 (T686 board A: after the reset below that follows a ring hang, the screen from the pointer's row down repeats one line wherever the
 * hardware cursor is shown, and is right with the pointer off the screen; the registers read the same before and after (.619, VX900: the
 * pointer then followed y only)): the display's request and FIFO registers (SR16-18, SR21-22, SR1C-1D) and the icon unit's FIFO word
 * (MMIO 2E8) are read before the pulses and written again after them, so the display side takes its settings again. vx3dn_dq_stat:
 * [0] restores, [1] registers that read different after the pulses (before the write) */
#define DQ_N 7
static const unsigned char dq_reg[DQ_N]={0x16,0x17,0x18,0x21,0x22,0x1C,0x1D};
static unsigned char dq_save[DQ_N];static uint32_t dq_hi;uint32_t vx3dn_dq_stat[2]; /* .694 (review of .693): CR60-61 taken out again: they are IGA2's scan status, a live line counter (VXDOS logs show CR60 moving), read-only; T688's 'AF -> 11' was the scan moving on */
static void dq_restore(void) {
 unsigned long f;unsigned char o,u;uint32_t k;
 f=VX_irq_save();o=inp(0x3C4);u=sr(0x10);sw(0x10,(unsigned char)(u|1));
 for(k=0;k<DQ_N;k++){if(sr(dq_reg[k])!=dq_save[k])vx3dn_dq_stat[1]++;sw(dq_reg[k],dq_save[k]);}
 sw(0x10,u);outp(0x3C4,o);VX_irq_restore(f);
 if(dq_hi!=0xFFFFFFFFUL)write_mmio(0,0x2E8,dq_hi);
 vx3dn_dq_stat[0]++;
}
static int ring_map(void);
/* the occlusion query's state (VX3DN_query, below); here so that a reset marks an open query (.849, REVIEW_848C 24b) */
static uint32_t q_owner,q_acc,q_aside,q_away,q_bad;static void *q_thread;
static uint32_t fx_owner,fx_powner,fail_owner,fail_owner_set; /* .875 (CRITIQUE_R10_872 R10-66): fail_owner_set, fail_owner was recorded (0 then means a mixed group: nobody) */ /* .849 (22f, at gave_owner below); .852 (REVIEW_850C 39h): fx_powner the group being built's sender, fx_owner the one in flight's (set at the kick) */
static int engine_reset_x(void);
/* .849 (24b, 16f): a reset that worked marks an open query (the engine's count restarted or is garbage): its end answers UNSUPPORTED */
static int engine_reset(void) {const int r=engine_reset_x();if(r){if(q_owner)q_bad=1;fail_owner=0;fail_owner_set=0;}return r;} /* .849 (22f): a recovery that worked strikes nobody */
static int engine_reset_x(void) {
 uint32_t st,s;
 /* .837 (the advisor's MASTER_836D G4): the registers mapped first (a failed 2D-path clear before the first mapping read linear 400h here
  * and dq_restore wrote linear 2E8h, the real-mode interrupt table): not mapped, no reset (not idle) */
 if(!mapped&&!ring_map())return 0;
 fx_pend=0xFFFFFFFFUL;fx_park_forget();
 vx2d_reset_epoch++; /* v10.252: the cursor is programmed again at its next show */
 vx3dn_rec[2]=read_mmio(0,0x400);vx3dn_rec[4]=1;
 if(vx3dn_rec[2]==0xFFFFFFFFUL)return 0;
 /* v10.292 (board, VXDX7 v2.74 at 16 and 32 bpp): SR4E bit 4 alone brought the engine back to idle, but the next textured draw hung
  * again, every time (6 of 6, with bits 5:4 or bit 4 twice too); SR4E bit 4 then SR1A bit 6 drew it right (2 of 2). The engine left
  * like that also hung VXTEX's first 12 groups after VXDX7 ran. Both now, always (.530: the TEXDBG F0-F2 forms removed) */
 {unsigned long f;unsigned char o,u;uint32_t k;f=VX_irq_save();o=inp(0x3C4);u=sr(0x10);sw(0x10,(unsigned char)(u|1));for(k=0;k<DQ_N;k++)dq_save[k]=sr(dq_reg[k]);sw(0x10,u);outp(0x3C4,o);VX_irq_restore(f);dq_hi=read_mmio(0,0x2E8);}
 pulse(0x4E,0x10,0x30);
 pulse(0x1A,0x40,0);vx3dn_rec[4]=2;
 dq_restore();
 s=Get_System_Time();
 do st=read_mmio(0,0x400); while((st&RESET_IDLE_MASK)&&st!=0xFFFFFFFFUL&&(uint32_t)(Get_System_Time()-s)<250);
 vx3dn_rec[3]=st;
 vx2d_reset_epoch++; /* v10.326 (review): again after the pulses, so the cursor is programmed after the last of them */
 VX2D_3d_reset(); /* v10.281: the 2D side sets the engine up again before its next operation */
 return !(st&RESET_IDLE_MASK)&&st!=0xFFFFFFFFUL;
}
/* .689: a recovery refused by recover_once's limit: one last reset only to leave the engine idle, then 3D off for the session and GDI by
 * the CPU with the display running (VX2D_accel_off); a reset that fails (or a refusal for another reason) loses the device as before */
/* .740 (speed list AD, the owner's suggestion after .735: GTA3 would not start until a restart once VXPSP had hung the engine): a give-up
 * (rec_fail below: the engine reset once more to leave it idle, 3D off) is no longer for the rest of the boot. The handle that was in the
 * VxD when the give-up came (vx3dn_ioctl_hdev, set by every IOCTL) is its owner; when that handle is closed (its program ended or died:
 * VX3DN_owner_close at DIOC_CLOSEHANDLE) and nothing else of the engine moves (3D is off: no group can be sent), the next readiness
 * question (VX3DN_info, a program starting) resets the engine again; idle after it, 3D is given back with its recovery counters cleared
 * (the reset ration is per program, not per boot), and GDI proves the 2D engine before it uses it again (VX2D_3d_reset). Not idle: 3D stays
 * off as before. At most vx3dn_lift_limit lifts a boot (16: T688's storm was 41 resets in seconds; a lift costs a program's lifetime).
 * vx3dn_lift[4]: owners closed, lifts made, lifts whose reset failed, lifts refused by the limit. */
/* .831 (the advisor's reading of T830, VXCRACK v3.5 N19 on the VX855 and VX800: every 3D device refused for the rest of the boot). Three
 * ways a give-up stayed for good: (1) rec_fail with a reset that did not leave the engine idle took VX2D_device_lost with fault set and
 * no give-up, which nothing lifts; (2) a lift whose reset failed counted against vx3dn_lift_limit, and the limit, once met, refused
 * every lift after it; (3) the give-up waited for its owner's handle to close, so the program that met it had no 3D for the rest of its
 * run. Now every 3D failure is a give-up (GDI on the CPU, VX2D_accel_off); a lift is tried at each readiness question once the owner has
 * gone, or VX3DN_LIFT_MS after the give-up for the owner itself; a failed reset is tried again at the next question; only lifts that
 * worked count, and the limit is a storm guard (vx3dn_lift_limit lifts within VX3DN_LIFT_WIN ms), not a boot's allowance. (.831B: that
 * guard replaced by the strike, bench and backstop rule below.) */
#define VX3DN_LIFT_MS 2000UL
/* .831B (the advisor's GIVEUP_GUARD_831B, the rule chosen from three outside opinions): .831's guard (4 lifts that worked within 10 s)
 * could not trip: a program that hangs the engine every time cycles in 6 s or more (4 s to find the hang, 2 s to its own lift), so at
 * most two lifts fit the window and it looped for good. The rule now:
 *  1. strike: a give-up counts against its owner (the program's own VxD handle) only within VX3DN_STRIKE_MS of that owner's last lift;
 *     after that long without one the owner's count goes back to 0;
 *  2. bench: at VX3DN_BENCH_AT strikes the owner gets no 3D (its submits refused, its readiness 0) until its handle closes, which
 *     deletes its entry;
 *  3. everyone else lifts on the VX3DN_LIFT_MS timer as before, the benched program running or not (the give-up itself is global; the
 *     bench is by handle);
 *  4. owner 0 (no 3D program known) is never benched: its lift delay doubles at each give-up within VX3DN_STRIKE_MS of its last lift
 *     (2, 4, 8 ... s, at most VX3DN_DELAY_MAX) and goes back to VX3DN_LIFT_MS after VX3DN_STRIKE_MS without one;
 *  5. backstop: past VX3DN_STORM_N give-ups from all owners within VX3DN_STORM_WIN, the same doubling delay for every lift (a program
 *     that exits and starts again, a new handle each time, or a give-up blamed on the wrong handle); back to VX3DN_LIFT_MS after
 *     VX3DN_STRIKE_MS without a give-up.
 * Nothing is off until a restart: a bench ends at its handle's close and every delay is at most VX3DN_DELAY_MAX.
 * vx3dn_giveup_guard (.832: was vx3dn_guard in .831B, a name vx_native3d_hw.c already had for the guard band switch: the linker
 * kept that one and these counters wrote over it and the five switches after it): [0] handles benched now, [1] the backstop's delay (ms), [2] give-ups in the last VX3DN_STORM_WIN, [3] owner 0's delay
 * (ms), [4] submits and readiness questions refused for a bench, [5] lifts held by a delay (TEXDBG BC 451, VXD3DMON, VXREG) */
#define VX3DN_STRIKE_MS 30000UL
#define VX3DN_BENCH_AT 2U
#define VX3DN_DELAY_MAX 60000UL
#define VX3DN_STORM_WIN 60000UL
#define VX3DN_STORM_N 4U
#define GB_N 8
typedef struct {uint32_t h,strikes,lift_at,benched;} gb_ent;
static gb_ent gb[GB_N];static uint32_t gu_t[8],gu_i,z_delay=VX3DN_LIFT_MS,z_lift_at,s_delay=VX3DN_LIFT_MS,last_gu_at;
uint32_t vx3dn_lift[4],vx3dn_giveup_guard[6]={0,VX3DN_LIFT_MS,0,VX3DN_LIFT_MS,0,0}; /* lift: [0] owners closed, [1] lifts made, [2] lifts whose reset failed, [3] unused from .831B (the old limit's refusals) */static uint32_t gave_hdev,gave_at;static int gave_owner_gone;
static gb_ent *gb_find(uint32_t h,int add) {
 uint32_t k,now;gb_ent *f=0,*old=0;if(!h)return 0;
 now=Get_System_Time(); /* .900L (R18_900K M01 B10): the oldest by age (now - lift_at), right across the 49.7-day wrap of the millisecond clock */
 for(k=0;k<GB_N;k++){if(gb[k].h==h)return &gb[k];if(!gb[k].h&&!f)f=&gb[k];if(gb[k].h&&!gb[k].benched&&(!old||(uint32_t)(now-gb[k].lift_at)>(uint32_t)(now-old->lift_at)))old=&gb[k];}
 if(!add)return 0;
 if(!f)f=old;if(!f)return 0; /* every entry benched: the backstop alone */
 f->h=h;f->strikes=0;f->lift_at=0;f->benched=0;return f;
}
static void gb_recount(void) {uint32_t k,n=0;for(k=0;k<GB_N;k++)if(gb[k].h&&gb[k].benched)n++;vx3dn_giveup_guard[0]=n;}
static int gb_benched(uint32_t h) {const gb_ent *e=gb_find(h,0);return e&&e->benched;}
static int gb_benched_l(uint32_t h) {int r;cs_enter();r=gb_benched(h);cs_leave();return r;} /* .849 (17 small): gb[] read under the engine lock (VX3DN_owner_close changes it), only when something is benched */
#define GB_BENCHED_ME() (vx3dn_giveup_guard[0]&&gb_benched_l(hdev_cur())) /* .832 (advisor): nothing benched, nothing looked up (one load a submit) */
static uint32_t dbl(uint32_t d) {d=d<VX3DN_LIFT_MS?VX3DN_LIFT_MS*2:d*2;return d>VX3DN_DELAY_MAX?VX3DN_DELAY_MAX:d;}
static void gave_count(uint32_t h) { /* at each give-up, h its owner */
 const uint32_t now=Get_System_Time();uint32_t k,n=0;gb_ent *e;
 if(last_gu_at&&(uint32_t)(now-last_gu_at)>=VX3DN_STRIKE_MS)s_delay=VX3DN_LIFT_MS; /* 5: quiet long enough */
 last_gu_at=now;gu_t[gu_i++&7]=now;
 for(k=0;k<8;k++)if(gu_t[k]&&(uint32_t)(now-gu_t[k])<VX3DN_STORM_WIN)n++;
 vx3dn_giveup_guard[2]=n;if(n>VX3DN_STORM_N)s_delay=dbl(s_delay);vx3dn_giveup_guard[1]=s_delay;
 if(h&&(e=gb_find(h,1))!=0){
  if(e->strikes&&(uint32_t)(now-e->lift_at)<VX3DN_STRIKE_MS)e->strikes++;else e->strikes=1; /* 1; .832 (advisor): the first give-up is strike 1 (no lift
   * before it counts as "just lifted"), so the bench comes at the second hang; one more than VX3DN_STRIKE_MS after its last lift starts again at 1 */
  if(e->strikes>=VX3DN_BENCH_AT)e->benched=1;gb_recount();} /* 2 */
 else if(!h){z_delay=z_lift_at&&(uint32_t)(now-z_lift_at)<VX3DN_STRIKE_MS?dbl(z_delay):VX3DN_LIFT_MS;vx3dn_giveup_guard[3]=z_delay;} /* 4 */
}
/* E776 (outside audit of E768, VXD-7): the handle of the request this thread is in. It was one word written by every request before any
 * lock: two programs' requests at once and a give-up or a query was recorded under the other one's handle, so closing the right handle
 * no longer cleared it. A small table by thread, written with interrupts off. */
#define HD_N 16
static uint32_t hd_t[HD_N],hd_h[HD_N],hd_over; /* .861: hd_over the requests inside that found the table full */
uint32_t VX_hdev_set(uint32_t h) {uint32_t t=(uint32_t)Get_Cur_Thread_Handle(),k,f=HD_N;unsigned long fl=VX_irq_save();
 for(k=0;k<HD_N;k++){if(hd_t[k]==t){f=k;break;}if(!hd_t[k]&&f==HD_N)f=k;}
 if(f<HD_N){hd_t[f]=t;hd_h[f]=h;}else hd_over++; /* .861 (REVIEW_860C 64c): a request with no entry counted (VX_hdev_unknown) */ /* .849 (REVIEW_848C 22h): full (16 threads inside at once): nothing recorded for this caller (a live
  * entry was evicted: that thread's later hdev_cur() was 0) */
 VX_irq_restore(fl);return f;} /* .869 (SPD869, CRITIQUE_R8_866_U2 speed): the entry, so the clear needs no thread look-up or scan */
void VX_hdev_clear(uint32_t f) {unsigned long fl;
 fl=VX_irq_save();if(f<HD_N){hd_t[f]=0;hd_h[f]=0;}else if(hd_over)hd_over--;VX_irq_restore(fl);} /* .871: SPD869 hard-coded on (T869: neutral on all three boards, exact; REVIEW_869A 80b), the thread scan gone */
/* .861 (64c): requests inside with no entry: a handle of 0 may then be one of them (not the VxD's own caller) */
int VX_hdev_unknown(void) {return hd_over!=0;}
static uint32_t hdev_cur(void) {uint32_t t=(uint32_t)Get_Cur_Thread_Handle(),k,h=0;unsigned long fl=VX_irq_save();for(k=0;k<HD_N;k++)if(hd_t[k]==t){h=hd_h[k];break;}VX_irq_restore(fl);return h;}
/* .818 (findings after VXCRACK on .816, F3): a give-up found outside a request (GDI through the DRV, a mode set, VX2D_sync) had owner 0,
 * which VX3DN_owner_close never matches: 3D off until a restart. hd_last3d, the last handle that made a 3D request (submit, query, page
 * lock: VX3DN_note3d), owns it then; with none (no 3D program yet) the give-up is ownerless and the next program's query lifts it */
static uint32_t hd_last3d;
uint32_t VX_hdev_now(void) {return hdev_cur();} /* .818 (F8): the request's handle, for the 2D side's Lock brackets */
void VX3DN_note3d(void) {const uint32_t h=hdev_cur();if(h){cs_enter();hd_last3d=h;cs_leave();}} /* .900L (R18_900K M02ge B3): under the engine lock, as VX3DN_owner_close clears it */
/* .849 (REVIEW_848C 22f): the handle that sent the group in flight (fx_owner: set at the group's open); a hang found by a retire (another
 * program's Lock or blit retiring it) strikes that program, not the caller (fail_owner, taken by rec_fail) */
static uint32_t gave_owner(void) {uint32_t h=fail_owner;const uint32_t set=fail_owner_set;fail_owner=0;fail_owner_set=0;if(set)return h; /* .875 (R10-66): as recorded, 0 for a group of two programs (U8: nobody struck) */if(!h)h=hdev_cur();return h?h:hd_last3d;}
void VX3DN_owner_close(uint32_t h) {cs_enter(); /* .837 (C-8): under the lock, as the bench and the lift (a close racing a bench could leave the count at 0) */
 if(h&&h==hd_last3d)hd_last3d=0; /* .818 (F3): a closed handle owns nothing later */
 if(h&&h==fx_owner)fx_owner=0;if(h&&h==fx_powner)fx_powner=0; /* .852 (39h) */
 if(vx3dn_gave_up&&gave_hdev&&h==gave_hdev){gave_owner_gone=1;vx3dn_lift[0]++;}
 {gb_ent *e=gb_find(h,0);if(e){e->h=0;e->strikes=0;e->lift_at=0;e->benched=0;gb_recount();}} /* .831B: its entry deleted (a bench ends) */
 cs_leave();}
static int engine_reset(void);
static void lift_try(void) {
 unsigned long f;unsigned char old,unlock;int idle;
 uint32_t now;
 if(vx3dn_gave_up&&!gave_hdev&&!gave_owner_gone&&hdev_cur())gave_owner_gone=1; /* .818 (F3): an ownerless give-up, lifted by a program's query */
 if(!vx3dn_gave_up||running)return;
 if(VX_setmode_busy())return; /* .900L (R18_900K M01 B1, M01ge B1): no engine reset (SR10 unlocked, the sequencer written) while a mode set runs under the BIOS: the next query lifts it */
 if(!mapped&&!ring_map())return; /* .820 (B2): never with the registers unmapped; .843 (REVIEW_841K 8a 5): mapped here when they are not (a give-up taken with the mapping failed, .837 G4, was never lifted) */
 now=Get_System_Time();
 {uint32_t d=gave_hdev?VX3DN_LIFT_MS:z_delay; /* 3, 4: the owner's own delay (its owner gone: none) */
  if(gave_owner_gone&&gave_hdev)d=0; /* .837 (MASTER_836D C-7): an owned give-up whose owner closed; an ownerless one keeps owner 0's doubling delay (the shortcut above set gave_owner_gone for it at any query, so rule 4 never applied) */
  if(s_delay>VX3DN_LIFT_MS&&s_delay>d)d=s_delay; /* 5: the backstop's, for every lift */
  if((uint32_t)(now-gave_at)<d){vx3dn_giveup_guard[5]++;return;}}
 f=VX_irq_save();old=inp(0x3C4);unlock=sr(0x10);sw(0x10,(unsigned char)(unlock|1));outp(0x3C4,old);VX_irq_restore(f);
 idle=engine_reset();
 f=VX_irq_save();old=inp(0x3C4);sw(0x10,unlock);outp(0x3C4,old);VX_irq_restore(f);
 if(!idle){vx3dn_lift[2]++;gave_owner_gone=0;gave_at=Get_System_Time();return;} /* .870 (CRITIQUE_R9_868 R9-2): the owner's delay again after a failed reset (with its owner gone the delay was 0: a reset at every INFO query, 250 ms each under vx_lock) */ /* .849 (22i): the time after the reset (up to 250 ms after now) */ /* .831: tried again at a question after the delay */
 {gb_ent *e=gave_hdev?gb_find(gave_hdev,0):0;if(e)e->lift_at=now;else if(!gave_hdev)z_lift_at=now;} /* .831B: the strike clock */
 gave_owner_gone=0;
 vx3dn_lift[1]++;vx3dn_gave_up=0;fault=0;gave_hdev=0;
 rec_tries=0;rec_good_at=rec_good;rec_hung_resets=0;rec_ring_hung=0;rec_refused=0;vx3dn_rec_run=0;
 {extern void VX2D_accel_retry(void);VX2D_accel_retry();} /* GDI on the engine again, after its proof */
 vx3dn_forget();
}
/* .740: test only (TEXDBG BC 4500000): a give-up owned by the calling handle, as rec_fail makes one after a refused recovery, without a
 * hang (VXCRASH run e: its child takes it and dies; the next programs must have 3D again) */
static int fx_retire_stop(int reset);
void VX3DN_test_giveup(void) {extern void VX2D_accel_off(void);cs_enter();if(running){cs_leave();return;}(void)fx_retire_stop(1); /* .849 (REVIEW_848C 17e): under the engine lock, the work in flight retired first */
 fault=1;vx3dn_gave_up=1;vx3dn_rec_off++;gave_hdev=gave_owner();gave_count(gave_hdev);gave_owner_gone=0;gave_at=Get_System_Time();VX2D_accel_off();cs_leave();}
/* .853 (REVIEW_852B 43a, VXCRASH run h; TEXDBG BC 4500001): test only: a give-up owned as one found outside a request is (GDI, a mode set):
 * by the last handle that made a 3D request, not by the caller's */
void VX3DN_test_giveup_out(void) {extern void VX2D_accel_off(void);cs_enter();if(running){cs_leave();return;}(void)fx_retire_stop(1);
 fault=1;vx3dn_gave_up=1;vx3dn_rec_off++;fail_owner=0;fail_owner_set=0;gave_hdev=hd_last3d;gave_count(gave_hdev);gave_owner_gone=0;gave_at=Get_System_Time();VX2D_accel_off();cs_leave();}
/* .843 (REVIEW_841K 10b 1): one read of 400h as all ones lost the device for good (GDI and 3D fenced until a restart); now 400h is read
 * again over about 10 ms and the PCI vendor ID from configuration space: only if both still answer all ones is the device gone, else the
 * ordinary give-up, which lift_try lifts */
uint32_t vx3dn_lost_saved;
static int dev_gone(void) {
 uint32_t s=Get_System_Time(),v;unsigned long f,saved;
 do{if(read_mmio(0,0x400)!=0xFFFFFFFFUL){vx3dn_lost_saved++;return 0;}}while((uint32_t)(Get_System_Time()-s)<10);
 f=VX_irq_save();saved=inpd(0xCF8);outpd(0xCF8,vx_status.pci_address);v=inpd(0xCFC);outpd(0xCF8,saved);VX_irq_restore(f);
 if((v&0xFFFFUL)==0x1106UL){vx3dn_lost_saved++;return 0;}
 return 1;
}
static void rec_fail(void) {
 extern void VX2D_accel_off(void);unsigned long f;unsigned char old,unlock;int idle=0;
 const uint32_t own=gave_owner(); /* .849 (22f): taken before the reset below (a reset that works forgets fail_owner) */
 const int m=mapped||ring_map(); /* .837 (G4): no register read or reset before the registers are mapped */
 if(rec_refused&&m){f=VX_irq_save();old=inp(0x3C4);unlock=sr(0x10);sw(0x10,(unsigned char)(unlock|1));outp(0x3C4,old);VX_irq_restore(f);
  idle=engine_reset();f=VX_irq_save();old=inp(0x3C4);sw(0x10,unlock);outp(0x3C4,old);VX_irq_restore(f);}
 rec_refused=0;fault=1;(void)idle;
 /* .831: a give-up (its owner: .740; .818 F3), the engine idle or not: GDI goes to the CPU (VX2D_accel_off) and lift_try resets the engine
  * again later. Before, a reset that left the engine busy took VX2D_device_lost, which nothing ever lifted (3D off until a restart). Only an
  * engine that cannot be read at all (400h all ones: the device gone from the bus) still loses the device, GDI and the display fenced */
 if(m&&read_mmio(0,0x400)==0xFFFFFFFFUL&&dev_gone()){VX2D_device_lost();return;} /* .843: dev_gone, not one read */
 vx3dn_rec_off++;vx3dn_gave_up=1;gave_hdev=own;gave_count(gave_hdev);gave_owner_gone=0;gave_at=Get_System_Time();VX2D_accel_off();
}

/* .820 (outside review of 818B, B2): the INFO request (vxd_main.c) ran VX3DN_info with no lock: its lift_try can reset the engine and
 * write SR10, and only the running flag stood between it and a submit starting on another thread. The request now takes the 3D lock for
 * the call and fills a copy, written to the caller's buffer after the lock (B1's rule: no page-in of the caller's memory under vx_lock).
 * Inside a submit (the lock held) VX3DN_info is called as before */
void VX3DN_info_request(vx3dn_info *out) {vx3dn_info t;cs_enter();VX3DN_info(&t);if(GB_BENCHED_ME()){t.ready=0;vx3dn_giveup_guard[4]++;}cs_leave();memcpy(out,&t,sizeof(t));} /* .831B: a benched program is told 3D is not ready */
int VX3DN_benched_me(void) {return GB_BENCHED_ME();} /* .831B: TEXDBG BC 450 word 7 */
/* .867 (REVIEW_866B 75c, T866: the VX800's 3D stayed given up for every later program): TEXDBG BC 452, the lift's inputs: [0] the give-up's
 * owner handle, [1] its owner gone, [2] running, [3] mapped, [4] ms since the give-up, [5] the asking handle */
void VX3DN_giveup_state(uint32_t *o) {uint32_t u[6]; /* .870 (CRITIQUE_R9_868 R9-1): no lock (a snapshot; it must answer while a stuck submission holds vx_lock), and the caller's buffer written from locals (no page-in of caller memory under vx_lock, B1) */
 u[0]=gave_hdev;u[1]=(uint32_t)gave_owner_gone;u[2]=running;u[3]=mapped;u[4]=vx3dn_gave_up?(uint32_t)(Get_System_Time()-gave_at):0;u[5]=hdev_cur();
 o[0]=u[0];o[1]=u[1];o[2]=u[2];o[3]=u[3];o[4]=u[4];o[5]=u[5];}
/* info_x(i, note): note, the program noted as the last 3D one (.883: always 1 again, S72 dumped) */
static uint32_t prim_bound(void) { /* .883 (T882AB): S72 dumped (its kept bound and single note gone) */
 /* .892 (S147; .896 fixed on, T893 noise on all three boards): the FBHDA's volatile fields read once, one remainder (none for a power-of-two
  * pitch): VX_MONO_CURSOR_OFF's bound, word for word */
 const uint32_t st=hda->stride,pi=hda->pitch,fl=hda->flags,ss=hda->system_surface;uint32_t b=st;
 if((fl&FB_VESA_MODES)&&pi){const uint32_t r=VX_PRIM_ROUND(st),m=(pi&(pi-1UL))?r%pi:(r&(pi-1UL));b=r+(m?pi-m:0UL);}
 return ((ss+b+1023UL)&~1023UL)+VX_MONO_CURSOR_BYTES;}
static void info_x(vx3dn_info *i,int note);
void VX3DN_info(vx3dn_info *i) {info_x(i,1);}
static void info_x(vx3dn_info *i,int note) {
 uint32_t limit;
 if(note)VX3DN_note3d(); /* .818 (F3) */
 lift_try(); /* .740: a give-up whose owner has gone */
 memset(i,0,sizeof(*i));i->cb=sizeof(*i);i->abi=VX3DN_ABI;i->speed=0; /* .872: bit 1 free (SPD870 hard-coded) */ /* .870 (R9-21): bit 1 SPD870; .871: bit 2 SPD871, bit 0 free (SPD869 hard-coded) */
 i->generation=vx_status.set_successes;i->fault=fault;
 i->submitted=submitted;i->triangles=triangles;i->clears=clears;i->last_status=last_status;i->last_result=last_result;
 if(!hda) return;
 i->width=hda->width;i->height=hda->height;i->pitch=hda->pitch;i->bpp=hda->bpp;i->primary_bytes=prim_bound(); /* .850 (REVIEW_849A 26a): the protected bound is DirectDraw's heap start (dddrv.c: the primary rounded to pages and lines, then the mono cursor's 1 KB), not the primary's raw size: a target or depth surface in the gap drew over the cursor pattern; a primary draw still keeps the primary's own width / height / pitch (surface()) */
 limit=hda->vram_size_virt;if(limit>vx_status.fb_bytes)limit=vx_status.fb_bytes;
 if(limit>VX_FB_LIMIT)limit=VX_FB_LIMIT;
 if(hda->overlays_size<=limit) i->fb_bytes=limit-hda->overlays_size;
 /* .900CC: the low-resolution present block (the lowest reserved block, vxd_main.c) is the 3D engine's too: the HAL stretches a scaled
  * mode's frames into its two scan-out buffers (DirectDraw never places a surface there) */
 {extern DWORD vx_lowres_pres_off,vx_lowres_pres_size;if(vx_lowres_pres_off&&i->fb_bytes==vx_lowres_pres_off&&vx_lowres_pres_size<=limit-vx_lowres_pres_off)i->fb_bytes+=vx_lowres_pres_size;}
 {extern int VX_chip_accel(void);if(!VX_chip_accel())return;} /* .579: VX900: no 3D yet (ready 0: Direct3D is not offered, OpenGL draws in software) */
 {extern int VX2D_unproved(void);i->ready=!fault&&!VX2D_lost()&&!VX2D_unproved()&&vx_status.stage==6&&!vx_status.failure&&!vx_status.vga_mode&&!vx_native_display_hold&&
  !hda->surface&&!hda->system_surface&&hda->vram_pm32&&
  (uint32_t)hda->vram_pm32==vx_status.fb_linear&&hda->pitch==vx_status.video_pitch&&
  hda->width==vx_status.width&&hda->height==vx_status.height&&hda->bpp==vx_status.bpp&&
  (i->bpp==16||i->bpp==32)&&i->fb_bytes>=i->primary_bytes;} /* .683: VX2D_unproved */
}
/* v10.177: Direct3D clears go to the 2D engine as solid fills (XP's driver clears with 2D command F0002001 too). The engine works at the
 * desktop depth only, so a surface of the other depth is filled as that depth when its value allows: a 16-bit surface on the 32-bit
 * desktop as pixel pairs (even left and right edges), a 32-bit one on the 16-bit desktop when both halves are equal. Anything else, and
 * whatever the 2D side declines (ACCEL_FILL_MIN, busy), is cleared by the CPU as before. Registry ACCEL_3D_CLEAR = 0: CPU clears only.
 * The 2D wait reads the same status word (0x400 & 1FF7) as the 3D emitter, so a draw still running finishes before the fill starts. */

volatile unsigned long vx_d3d_log=0; /* v10.202: registry ACCEL_D3D_LOG (default 0): the HAL's C:\VXD3D.LOG */
volatile uint32_t vx3dn_clear2d_masked=1; /* v10.179: registry ACCEL_3D_CLEAR bit 1 = 0 sends partial D24S8 clears to the CPU */
volatile uint32_t vx3dn_clear2d=1,vx3dn_clear2d_done,vx3dn_clear2d_cpu;
static uint32_t rgb565(uint32_t c) {return ((c>>8)&0xF800)|((c>>5)&0x7E0)|((c>>3)&31);}
/* v10.179: c = the word in the surface's format, m = the bits it replaces. A partial mask (D24S8 Z-only or stencil-only) is two engine
 * fills with ROPs that read the destination: D & ~m (ROP A0, P AND D), then D | c (ROP FA, P OR D). If the second is declined after the
 * first ran, the CPU clear finishes the job; its read-merge-write gives the same result either way. */
/* v10.282: ACCEL_3D_CLEAR_ASYNC (default 1): the last fill of a clear of an offscreen target is left running on the 2D engine (VX2D_ASYNC
 * with vx2d_own3d): the clear returns while the engine fills, and whatever touches that memory next waits for it (complete_pending: the
 * next 3D submit through VX2D_busy, a Lock through VX2D_access, every 2D call). The depth is cleared first and the target last (the
 * larger fill at 32 bpp), so most of the fill overlaps the application's work on the next frame (board, v10.280: a 634x455 clear of
 * colour and Z took 354 microseconds of the VxD's time, every frame). 0 = every fill waits, as before. */
volatile uint32_t vx3dn_clear_async=1;
extern volatile uint32_t vx2d_own3d;
int VX2D_pending(void);
uint32_t vx3dn_clear_async_n; /* clears left running */
static uint32_t fill_one(const vx3dn_rect *clip,const vx3dn_surface *s,uint32_t c,uint32_t rop,int async) {
 vx2d_request r;uint32_t two=s->format==VX3DN_RGB565||s->format==VX3DN_D16,bpp=hda?hda->bpp:0,l=(uint32_t)clip->left,rt=(uint32_t)clip->right,w=s->width;
 if(two&&bpp==32){if((l|rt)&1)return VX2D_SKIP;c=(c&0xFFFFUL)|(c<<16);l>>=1;rt>>=1;w>>=1;}
 else if(!two&&bpp==16){if((c>>16)!=(c&0xFFFFUL))return VX2D_SKIP;c&=0xFFFFUL;l<<=1;rt<<=1;w<<=1;}
 else if((two?16UL:32UL)!=bpp)return VX2D_SKIP;
 memset(&r,0,sizeof(r));r.cb=sizeof(r);r.abi=VX2D_ABI;r.op=VX2D_FILL;r.flags=VX2D_DDRAW|(async?VX2D_ASYNC:0);r.bpp=bpp;r.rop=rop;r.fg=c;
 r.dst.offset=s->offset;r.dst.pitch=s->pitch;r.dst.width=w;r.dst.height=s->height;
 r.dx=l;r.dy=(uint32_t)clip->top;r.width=rt-l;r.height=(uint32_t)clip->bottom-(uint32_t)clip->top;
 {uint32_t rc;vx2d_own3d=async?1UL:0UL;rc=(uint32_t)VX2D_submit(&r);vx2d_own3d=0;return rc;}
}
static uint32_t fill2d(const vx3dn_packet *p,const vx3dn_surface *s,uint32_t c,uint32_t m,int async) {
 uint32_t rc,two=s->format==VX3DN_RGB565||s->format==VX3DN_D16;
 if(two||m==0xFFFFFFFFUL)return fill_one(&p->clip,s,c,0xF0,async);
 if(!vx3dn_clear2d_masked)return VX2D_SKIP;
 rc=fill_one(&p->clip,s,~m,0xA0,0);if(rc!=VX2D_DONE)return rc;
 return fill_one(&p->clip,s,c&m,0xFA,async);
}
uint32_t vx3dn_plane_fill2d; /* v10.248: the stencil plane cleared by the 2D engine (count) */
static uint32_t submit_impl(const vx3dn_packet *p,uint32_t *cons,uint32_t wo);
/* v10.228: ACCEL_D3D_FETCH (default 1): draw packets go to the engine through the command fetcher (cookbook 16.17) from the command
 * block in video memory (vx3dn_cmd_off, VX3DN_CMD_BYTES, reserved by vxd_main.c below the save block; 0 = none: register path).
 * 0 = every packet through the 0x43C/0x440 registers as before. TEXDBG 0xA1 on, 0xA2 off, 0xA3 reads, 0xA4 reads and clears
 * vx3dn_fetch_stat: packets fetched, words, packets sent through the registers instead (capture did not fit), fetches that did not
 * finish, the most words in one packet. */
volatile uint32_t vx3dn_fetch=1;
volatile unsigned long vx3dn_cmd_off;
uint32_t vx3dn_fetch_stat[6]; /* v10.231: [5] draws left running (async) */
#define FETCH_DECLINED 0xFFFFFFFFUL
#define FX_REBUILD 0xFFFFFFFEUL /* v10.281: fx_start found the draw before it hung and reset the engine: the group was built on its state and is built again */
static uint32_t fetch_draw(const vx3dn_packet *p,uint32_t *last,int async);
/* v10.231: ACCEL_D3D_ASYNC (default 1): a fetched draw returns as soon as the fetcher is started; the engine works while the HAL builds
 * the next packet. The draw still in flight is retired (idle wait, then the stop 68 = 0A0000) before anything else touches the engine,
 * the render target or the display: the next fetched draw just before its start, every other 3D submit, VX3DN_busy (the 2D engine
 * paths, Lock/Unlock and GetBltStatus through VX2D_access, flips, mode sets and VXRING all ask it), VX2D_sync (DOS boxes, exit).
 * Only for an offscreen target, and only when SR1A bit 3 and SR1E bit 0 were already set (the submit's close does not gate the
 * engine under the draw). A retire that does not see idle within 100 ms resets the engine as a failed draw does. 0 = every draw waits
 * for idle before it returns, as v10.228. TEXDBG 0xA6 on, 0xA7 off. */
volatile uint32_t vx3dn_async=1;
/* v10.232: ACCEL_D3D_STATE_CACHE (default 1): a fetched draw whose state (everything in the packet but the vertex count and the
 * per-vertex arrays) equals the last fetched draw's, with nothing in between that can change the engine's 3D state (vx3dn_state_gen:
 * vx3dn_forget, a register-path draw, an engine reset, VXRING, TEXDBG, the 3D lab), sends only the primitive set-up and its vertices,
 * as XP sends state only when it changes (VXRING 12/13: vertex blocks alone drew on the state already in the engine). 0 = the whole
 * state with every draw. TEXDBG 0xAA on, 0xAB off; 0xA8 reads, 0xA9 reads and clears vx3dn_cache_stat: draws sent without state,
 * then TSC cycles / 256 in the VxD's fetch path for building the packet, waiting for the draw before, and in all. */
volatile uint32_t vx3dn_state_cache=1;
uint32_t vx3dn_cache_stat[4];
extern uint32_t vx3dn_state_gen,vx3dn_vertices_only;
static vx3dn_packet fx_prev;static uint32_t fx_prev_ok,fx_prev_gen;
#define FXO(f) offsetof(vx3dn_packet,f)
static const uint32_t fx_ranges[7][2]=VX3DN_STATE_RANGES; /* v10.236: the runs are geometry, not state; v10.321: nor r1[]; v10.308: the stipple; .524: the table in vx_native3d.h (the HAL's state deltas) */
/* v10.236: the packet copied without the per-vertex arrays' unused tails (a 6-vertex packet was copied whole, 9140 bytes): every range
 * outside the arrays, then the first n entries of each, n = the vertex count read once and clamped (the copy's own count is that n) */
/* v10.236: rep movsd / repe cmpsd (the C loops were about six instructions a dword) */
void vx_movsd(void *d,const void *s,uint32_t n);
#pragma aux vx_movsd = "cld" "rep movsd" parm [edi] [esi] [ecx] modify exact [edi esi ecx];
int vx_cmpsd(const void *a,const void *b,uint32_t n);
#pragma aux vx_cmpsd = "cld" "xor eax,eax" "repe cmpsd" "setne al" parm [esi] [edi] [ecx] value [eax] modify exact [eax esi edi ecx];
static void copy_words(void *d,const void *s,uint32_t bytes) {vx_movsd(d,s,bytes>>2);}
void vx_stosd(void *d,uint32_t v,uint32_t n);
#pragma aux vx_stosd = "cld" "rep stosd" parm [edi] [eax] [ecx] modify exact [edi ecx];
/* v10.412 (board, v10.411: copying a batch's packets in 5.6 microseconds a packet, the HAL's packets no longer in the CPU's caches when
 * the VxD reads them): ACCEL_D3D_PREFETCH (default 1, needs SSE): while a batch's packet is built, the next packet's ranges that
 * copy_packet will read are asked for (PREFETCHT0, a hint: nothing is read or changed by it, and it never faults). 0 = none. */
volatile uint32_t vx3dn_prefetch=1;uint32_t vx3dn_pf_stat[2]; /* packets, lines */
void vx_prefetch(const void *a);
#pragma aux vx_prefetch = 0x0F 0x18 0x08 parm [eax] modify exact [];
static void pf_range(const void *a,uint32_t bytes) {
 uint32_t q=(uint32_t)a&~63UL,e=(uint32_t)a+bytes;
 vx3dn_pf_stat[1]+=(e-q+63)>>6;for(;q<e;q+=64)vx_prefetch((const void*)q);
}
uint32_t vx3dn_pre_stat[4]; /* v10.441: prepacked packets copied as they are, unpacked into the arrays; [2] v10.449: their vertices left to the
 * emitter (ACCEL_D3D_ONECOPY); [3] bytes copied in (16-byte units) */
static uint32_t fx_state_bytes;
/* v10.449 (ACCEL_D3D_ONECOPY, default 1; 0 = as before): in a batch through the fetcher (cp_defer), a prepacked packet's vertex block is not
 * copied into request_copy: the emitter copies the words from the caller's packet straight into the command block (rep movsd) and checks
 * them there, the words the engine will read, with the validation's tests (vx3dn_vsrc, vx3dn_vsrc_pkt; vx3dn_validate leaves those tests
 * to it). A word that fails refuses the packet before its group is started (fx_build puts the group back as it was), as the validation
 * would have. One copy of the vertices instead of two, and no separate pass over them. */
/* .849 (REVIEW_848C 24c): vx3dn_onecopy, vx3dn_ringblt, vx3dn_delta, vx3dn_shadow, vx3dn_texonly, vx3dn_fastclock and vx3dn_ixfuse
 * (constants 1 since .524-.733) deleted with their off paths */
static int cp_defer;
/* (.732's ACCEL_D3D_IXFUSE: an indexed packet's words copied and tested in one pass; 0.3-0.9% faster on the VX855, 0.5-1.5% on the VX800,
 * the VX900 0.3-0.5% slower in the tori: on, the VX900 excepted. .849: its word deleted, 24c) */
extern const uint32_t *vx3dn_vsrc;extern const vx3dn_packet *vx3dn_vsrc_pkt;
/* .524 (ACCEL_D3D_DELTA, vx_native3d.h): delta 1 = the caller's state-delta word is honoured (d holds the previous packet of the same
 * batch call, validated); cp_same = the ranges kept (bits 0-5 = ranges 1-6), cp_sbytes the state bytes read. vx3dn_delta_stat: [0]
 * packets with the word honoured, [1] ranges kept, [2] state bytes not read (16-byte units), [3] packets whose state's checks were not
 * done again, [4] tagged packets copied whole (the first of a call, alone, rebuilt) */
uint32_t vx3dn_delta_stat[5];static uint32_t cp_same;
static void copy_packet_d(vx3dn_packet *d,const vx3dn_packet *s,int delta) {
 uint32_t k,n=s->vertex_count,sb=0,same=0,cd;const uint32_t po=s->pre.on,lim=VX3DN_IS_IX(po)?VX3DN_IX_VERTICES:VX3DN_MAX_VERTICES; /* .529: pre.on read once: an
  * indexed packet's limit (384) only for the copy that goes the indexed way */
 vx3dn_vsrc_pkt=0;vx3dn_vsrc=0; /* v10.449 */
 if(n>lim)n=lim+1; /* still refused by the validation; only lim entries are copied */
 copy_words(d,s,fx_ranges[0][1]);sb=fx_ranges[0][1]; /* the header: always */
 cd=d->clear_depth; /* read once, from the copy */
 if(d->op==VX3DN_DRAW&&VX3DN_IS_SAME(cd)){d->clear_depth=0;if(delta)same=cd&VX3DN_SAME_MASK;else vx3dn_delta_stat[4]++;}
 if(same==VX3DN_SAME_MASK)vx3dn_delta_stat[1]+=6; /* .849 (REVIEW_848C 24h, 14i): every range kept (the usual batched packet): no walk */
 else for(k=1;k<7;k++)if(!((same>>(k-1))&1)){copy_words((char*)d+fx_ranges[k][0],(const char*)s+fx_ranges[k][0],fx_ranges[k][1]-fx_ranges[k][0]);sb+=fx_ranges[k][1]-fx_ranges[k][0];}
  else vx3dn_delta_stat[1]++;
 if(same){vx3dn_delta_stat[0]++;if(!fx_state_bytes)for(k=0;k<7;k++)fx_state_bytes+=fx_ranges[k][1]-fx_ranges[k][0];vx3dn_delta_stat[2]+=(fx_state_bytes-sb+15)>>4;}
 cp_same=same;
 d->vertex_count=n;if(n>lim)n=lim;
 /* v10.315: the per-vertex arrays only where the validation and the emitter read them (their tests, on the state just copied): the texture
  * coordinates of a textured draw, the specular of an XP program, the second set of more than one unit, q of a projected layout. An
  * untextured draw copied 2.4 KB of zeros a packet of 100 vertices. */
 /* .532 (review of .530, B8): the bursts first, read once from the caller: the indexed copy below takes its stride and index count from
  * this copy, as the validation and the emitter do (they were read twice: a word changed between the reads left a copy of one layout
  * validated as the other, with words of an earlier packet in it) */
 {uint32_t nb=s->bursts.n;d->bursts.n=nb;if(nb>VX3DN_MAX_BURSTS)nb=VX3DN_MAX_BURSTS; /* v10.236 (a count above 32 is refused by the validation) */
  copy_words(d->bursts.b,s->bursts.b,nb*4);}
 d->pre.on=0;
 /* .849 (REVIEW_848C 14d): a form above 2 kept as it came (the validation refuses it; it was copied as 1); a prepacked packet this
  * emitter cannot send as prepacked is refused too (marked 3), not unpacked with q and r1 = 0 (no driver sends it, and it drew wrong) */
 if(po==VX3DN_PRE_SLOT){ /* .878 (SPD878): the HAL's slot form: its slot number and its indices (the vertices are in video memory already) */
  uint32_t ni=d->bursts.n?d->bursts.b[0]&0xFFFFUL:0;if(ni>VX3DN_MAX_INDICES)ni=VX3DN_MAX_INDICES;
  d->pre.on=po;d->pre.w[0]=s->pre.w[0];copy_words(d->vertices,s->vertices,(ni*2+3)&~3UL);vx3dn_pre_stat[3]+=(sb+ni*2+4+15)>>4;goto runs;}
 if(po>2){d->pre.on=po;
  if(po==VX3DN_PRE_WIDE){uint32_t m=n*VX3DN_WIDE_STRIDE(d->stages.s3);if(m>VX3DN_IX_VERTICES*10UL)m=VX3DN_IX_VERTICES*10UL; /* .856: the wide form's words (the copy's s3 and count: the validation and the emitter read the copy) */
   copy_words(d->pre.w,s->pre.w,m*4);sb+=m*4;}
  vx3dn_pre_stat[3]+=(sb+15)>>4;goto runs;}
 if(po==2){ /* v10.470: an indexed packet: its vertices and indices copied (vx3dn_validate tests the copy; the emitter uploads it) */
  uint32_t ni=d->bursts.n?d->bursts.b[0]&0xFFFFUL:0;const uint32_t vb=40UL; /* .848: 40 bytes a vertex (the 8-word form deleted). .524: (was 40 for both: a
   * fifth more read than sent; the stride read once here, the validation and the emitter go by the copy's word, so a word changed meanwhile
   * only leaves this copy's own words there) */
  if(ni>VX3DN_MAX_INDICES)ni=VX3DN_MAX_INDICES;
  d->pre.on=2;
  /* .732 (ACCEL_D3D_IXFUSE, default 1; 0 = as before): in a batch (cp_defer) the vertex words stay in the caller's packet; vx3dn_validate
   * copies them here and tests the copy in one pass (vx3dn_vsrc, vx3dn_vsrc_pkt); the indices are copied as before (tested there too) */
  if(cp_defer&&!vx3dn_chip900&&n<=VX3DN_IX_VERTICES){vx3dn_vsrc=s->pre.w;vx3dn_vsrc_pkt=d;} /* .852 (39m): vb == 40 always since the 8-word form went */
  else copy_words(d->pre.w,s->pre.w,n*vb);
  copy_words(d->vertices,s->vertices,(ni*2+3)&~3UL);
  vx3dn_pre_stat[3]+=(sb+(vx3dn_vsrc_pkt==d?0:n*vb)+ni*2+15)>>4;goto runs;}
 if(po){ /* v10.441: prepacked vertices: the 10-word form copied when this emitter sends it, else unpacked into the arrays */
  extern int vx3dn_pre_ok(const vx3dn_packet *);
  if(vx3dn_pre_ok(d)){d->pre.on=1;vx3dn_pre_stat[0]++;
   if(cp_defer&&n<=VX3DN_MAX_VERTICES){vx3dn_vsrc=s->pre.w;vx3dn_vsrc_pkt=d;vx3dn_pre_stat[2]++;} /* v10.449: the emitter copies and checks them */
   else copy_words(d->pre.w,s->pre.w,n*40);}
  else{vx3dn_pre_stat[1]++;d->pre.on=3;} /* .849 (14d): refused (pre.on > 2) */
  vx3dn_pre_stat[3]+=(sb+(vx3dn_vsrc_pkt==d?0:n*40)+15)>>4;
  goto runs;}
 copy_words(d->vertices,s->vertices,n*sizeof(vx3dn_vertex));
 vx3dn_pre_stat[3]+=(sb+n*(20+(d->tex.enable?8:0)+(d->shader.count?4:0)+(d->tex.enable&&d->stages.units>1?8:0))+15)>>4; /* v10.443 (q, r1 not counted) */
 if(d->tex.enable)copy_words(d->tex.uv,s->tex.uv,n*8);
 if(d->shader.count)copy_words(d->shader.spec,s->shader.spec,n*4);
 if(d->tex.enable&&d->stages.units>1)copy_words(d->stages.uv1,s->stages.uv1,n*8);
 if(d->stages.layout||(d->stages.s3&1)||VX3DN_C3(d))copy_words(d->stages.q,s->stages.q,n*4); /* .731: VX3DN_C3's S */
 if((d->stages.s3&2)||VX3DN_C3(d))copy_words(d->stages.r1,s->stages.r1,n*4); /* .731: and its T */ /* v10.321: TextureB's third coordinate */
runs: /* .532: the bursts were copied above */
 n=s->runs.n;d->runs.n=n;if(n>VX3DN_TEXRUNS_MAX)n=VX3DN_TEXRUNS_MAX; /* .528: the texture runs (the count read once; above the most, refused by the validation) */
 if(n)copy_words(d->runs.r,s->runs.r,n*sizeof(vx3dn_texrun));
}
static void copy_packet(vx3dn_packet *d,const vx3dn_packet *s) {copy_packet_d(d,s,0);}
static void fx_prefetch_packet(const vx3dn_packet *s) { /* v10.412: what copy_packet reads (the flags read here are only hints) */
 uint32_t k;const uint32_t vc=((const volatile vx3dn_packet*)s)->vertex_count;uint32_t n=vc; /* .849 (REVIEW_848C 14k): read once */
 if(n>VX3DN_MAX_VERTICES)n=VX3DN_MAX_VERTICES;
 vx3dn_pf_stat[0]++;
 { /* .900J (FINDINGS_SINCE_900B S211); .900L hard-coded (T900J: +0.07 to +0.28%, 9-19 of 29 scenes faster and none slower on four boards): the state ranges a batched packet marks unchanged (clear_depth's
                            * VX3DN_SAME bits: copy_packet_d skips them) not prefetched; an indexed or slot packet's index words and its
                            * texture runs prefetched (they returned with nothing of either read ahead). Hints only: nothing else changes */
  const uint32_t cd=s->clear_depth,po=s->pre.on;const uint32_t same=(s->op==VX3DN_DRAW&&VX3DN_IS_SAME(cd))?(cd&VX3DN_SAME_MASK):0;
  pf_range(s,fx_ranges[0][1]);
  for(k=1;k<7;k++)if(!((same>>(k-1))&1))pf_range((const char*)s+fx_ranges[k][0],fx_ranges[k][1]-fx_ranges[k][0]);
  if(po==2||po==VX3DN_PRE_SLOT){uint32_t ni=s->bursts.n?s->bursts.b[0]&0xFFFFUL:0,nr=s->runs.n;if(ni>VX3DN_MAX_INDICES)ni=VX3DN_MAX_INDICES;if(nr>VX3DN_TEXRUNS_MAX)nr=VX3DN_TEXRUNS_MAX;
   if(po==2){if(vc<=VX3DN_IX_VERTICES)n=vc;pf_range(s->pre.w,n*40UL);}
   pf_range(&s->bursts,8);pf_range(s->vertices,ni*2);if(nr)pf_range(s->runs.r,nr*sizeof(vx3dn_texrun));return;}}
 if(s->pre.on){const uint32_t vb=40UL; /* .848: the 8-word form deleted */
  if(vc<=VX3DN_IX_VERTICES)n=vc;if(s->pre.on!=VX3DN_PRE_SLOT)pf_range(s->pre.w,n*vb); /* .878: the slot form's vertices are not in the packet */k=s->bursts.n;if(k>VX3DN_MAX_BURSTS)k=VX3DN_MAX_BURSTS;pf_range(&s->bursts,4+k*4);return;} /* v10.441 */
 pf_range(s->vertices,n*sizeof(vx3dn_vertex));
 if(s->tex.enable)pf_range(s->tex.uv,n*8);
 if(s->shader.count)pf_range(s->shader.spec,n*4);
 if(s->tex.enable&&s->stages.units>1)pf_range(s->stages.uv1,n*8);
 if(s->stages.layout||(s->stages.s3&1)||VX3DN_C3(s))pf_range(s->stages.q,n*4);
 if((s->stages.s3&2)||VX3DN_C3(s))pf_range(s->stages.r1,n*4);
 k=s->bursts.n;if(k>VX3DN_MAX_BURSTS)k=VX3DN_MAX_BURSTS;pf_range(&s->bursts,4+k*4);
}
/* .850 (REVIEW_848C 14l, a live A/B: VXREG AB SAMEPASS, TEXDBG BC 465000x): when batch_impl found packet k's whole state equal to
 * packet k - 1's (geo) and k - 1's build left fx_prev equal to its state (fx_mirror: built or matched, not empty, no texture runs that
 * moved fx_prev on), fx_build_b takes "the same" without comparing the 243 words again (repe cmpsd, about 300 cycles a packet on the
 * C7); the cache's own conditions (on, primed, the generation) still hold. 1 the pass-through (the default), 0 the compare as .849 */
static int fx_hint_same,fx_mirror; /* .852 (REVIEW_850C 40b: SAMEPASS on won on every board): always passed through, the switch deleted */
/* .868 (SPD868, a live A/B): fx_equal, the ranges before the first that differed (all 7 when none did) of the last fx_same_state, whose
 * copy into fx_prev is skipped (they hold the same bytes); 0 when the cache was not valid. Exact: only ranges found equal are skipped */
static uint32_t fx_equal;uint32_t vx3dn_spd868_n[2]; /* .870: SPD868 hard-coded on (T868: neutral to +0.1%, exact); the counters kept for VXREG */
static int fx_same_state(const vx3dn_packet *p) {
 uint32_t k;
 fx_equal=0;
 if(!vx3dn_state_cache||!fx_prev_ok||fx_prev_gen!=vx3dn_state_gen)return 0;
 for(k=0;k<7;k++) /* v10.234: dword compare (the library memcmp went byte by byte); v10.236: repe cmpsd */
  if(vx_cmpsd((const char*)p+fx_ranges[k][0],(const char*)&fx_prev+fx_ranges[k][0],(fx_ranges[k][1]-fx_ranges[k][0])>>2)){fx_equal=k;return 0;}
 fx_equal=7;return 1;
}
/* v10.429 (diagnostic, for a per-group state cache): what differed from the last packet when the whole-state cache missed, every 8th miss:
 * [mask] counts by which groups differed (bit 0 T textures: the units' surfaces, filters, addressing, mip chains, cube faces, borders;
 * bit 1 G target, depth, clip; bit 2 R raster: Z, blend, alpha test, write mask, fog, stencil, dither, stipple; bit 3 P program and
 * layout: shader words, the texture-unit headers, units, coordinate sets); [16] the state was forgotten (an engine event, a clear in the
 * ring, a Lock: everything goes again); [17] misses sampled. TEXDBG BC 9B-9D (VXD3DMON). */
uint32_t vx3dn_miss_stat[18],vx3dn_miss_n;
#define FXF(a) {offsetof(vx3dn_packet,a),sizeof(((vx3dn_packet*)0)->a)}
static const uint16_t fx_cls_t[][2]={FXF(tex.surface),FXF(tex.filter),FXF(tex.address_u),FXF(tex.address_v),FXF(tex.mode),FXF(mip),FXF(stages.unit),FXF(stages.face),
 FXF(stages.umip),FXF(stages.ubias),FXF(stages.ulevel),FXF(stages.border),FXF(stages.uface)};
static const uint16_t fx_cls_g[][2]={FXF(generation),FXF(target),FXF(depth),FXF(clip),FXF(op)};
static const uint16_t fx_cls_r[][2]={FXF(z_enable),FXF(z_write),FXF(z_func),FXF(blend),FXF(write_mask),FXF(raster),FXF(fog),FXF(ext),FXF(stipple)};
static const uint16_t fx_cls_p[][2]={FXF(tex.enable),FXF(shader.count),FXF(shader.words),FXF(shader.konst),FXF(shader.kflags),FXF(shader.key),FXF(stages.units),FXF(stages.set),
 FXF(stages.c22),FXF(stages.ps),FXF(stages.h90),FXF(stages.h91),FXF(stages.h93),FXF(stages.h95),FXF(stages.ntau),FXF(stages.tau),FXF(stages.nkc),FXF(stages.kc_reg),FXF(stages.kc),
 FXF(stages.layout),FXF(stages.ulayout),FXF(stages.s3)};
uint32_t vx3dn_miss_field[54]; /* .762 */
static int fx_cls_diff(const vx3dn_packet *p,const uint16_t (*f)[2],uint32_t n) {
 uint32_t k;for(k=0;k<n;k++)if(vx_cmpsd((const char*)p+f[k][0],(const char*)&fx_prev+f[k][0],f[k][1]>>2))return 1;return 0;}
static void fx_classify(const vx3dn_packet *p) {
 uint32_t m;vx3dn_miss_stat[17]++;
 if(!fx_prev_ok||fx_prev_gen!=vx3dn_state_gen){vx3dn_miss_stat[16]++;return;}
 m=(fx_cls_diff(p,fx_cls_t,sizeof(fx_cls_t)/4)?1:0)|(fx_cls_diff(p,fx_cls_g,sizeof(fx_cls_g)/4)?2:0)|(fx_cls_diff(p,fx_cls_r,sizeof(fx_cls_r)/4)?4:0)|(fx_cls_diff(p,fx_cls_p,sizeof(fx_cls_p)/4)?8:0);
 vx3dn_miss_stat[m]++;
 {uint32_t k,b=0; /* .762: which fields differed (the same sampled misses), in the tables' order: textures 0-12, target 13-17, raster 18-26, program 27-48 */
  for(k=0;k<sizeof(fx_cls_t)/4;k++,b++)if((m&1)&&fx_cls_diff(p,fx_cls_t+k,1))vx3dn_miss_field[b]++;
  for(k=0;k<sizeof(fx_cls_g)/4;k++,b++)if((m&2)&&fx_cls_diff(p,fx_cls_g+k,1))vx3dn_miss_field[b]++;
  for(k=0;k<sizeof(fx_cls_r)/4;k++,b++)if((m&4)&&fx_cls_diff(p,fx_cls_r+k,1))vx3dn_miss_field[b]++;
  for(k=0;k<sizeof(fx_cls_p)/4;k++,b++)if((m&8)&&fx_cls_diff(p,fx_cls_p+k,1))vx3dn_miss_field[b]++;}
}
/* v10.450 (ACCEL_D3D_TEXONLY, default 1; 0 = as before): a state-cache miss whose packet differs from the last packet only in its textures
 * (the fields of fx_cls_t: the units' surfaces, filters, addressing, mip chains, cube faces, borders; board, GTA3 v10.449: 60% of the
 * misses) sends the texture cache strobe and the texture units' words only (vx3dn_tex_only): setup()'s other words, the program and the
 * layout depend on none of those fields, and the engine holds the last packet's. The compare covers every byte the whole-state cache
 * compares (fx_ranges) but the texture fields' (fx_rest, worked out once). vx3dn_texonly_stat: [0] packets sent so, [1] misses seen. */
uint32_t vx3dn_texonly_stat[2];
extern uint32_t vx3dn_tex_only;
static uint16_t fx_rest[48][2];static int fx_rest_n=-1;
static void fx_rest_make(void) {
 uint32_t r,k,n=sizeof(fx_cls_t)/4;fx_rest_n=0;
 for(r=0;r<7;r++){uint32_t cur=fx_ranges[r][0],end=fx_ranges[r][1];
  for(;;){uint32_t best=end,bend=end;
   for(k=0;k<n;k++){uint32_t a=fx_cls_t[k][0],b=a+fx_cls_t[k][1];if(b>cur&&a<best){best=a<cur?cur:a;bend=b;}} /* the next texture field at or after cur */
   if(best>end)best=end;
   if(best>cur&&fx_rest_n<48){fx_rest[fx_rest_n][0]=(uint16_t)cur;fx_rest[fx_rest_n][1]=(uint16_t)(best-cur);fx_rest_n++;}
   if(best>=end)break;
   cur=bend>end?end:bend;if(cur>=end)break;}}
}
/* .762: the texture + program tier (vx3dn_tp_only, vx_native3d_hw.c): every byte the whole-state cache compares but the texture fields'
 * and the program fields' the same as the last packet's (fx_rest2, worked out once as fx_rest is) */
extern uint32_t vx3dn_tp_only,vx3dn_tp_stat[3];extern volatile uint32_t vx3dn_setup_lvl;
static uint16_t fx_rest2[64][2];static int fx_rest2_n=-1;
static uint16_t fx_rest3[64][2];static int fx_rest3_n=-1; /* .763: and Z write, blend on, the blend factors / alpha test */
static const uint16_t fx_cls_z[][2]={FXF(z_write),FXF(blend),FXF(raster)};
static void fx_rest2_make(void) {
 uint32_t r,k;const uint32_t nt=sizeof(fx_cls_t)/4,n=nt+sizeof(fx_cls_p)/4;fx_rest2_n=0;
 for(r=0;r<7;r++){uint32_t cur=fx_ranges[r][0],end=fx_ranges[r][1];
  for(;;){uint32_t best=end,bend=end;
   for(k=0;k<n;k++){const uint16_t *f=k<nt?fx_cls_t[k]:fx_cls_p[k-nt];uint32_t a=f[0],b=a+f[1];if(b>cur&&a<best){best=a<cur?cur:a;bend=b;}}
   if(best>end)best=end;
   if(best>cur){if(fx_rest2_n>=64){fx_rest2_n=-2;return;}fx_rest2[fx_rest2_n][0]=(uint16_t)cur;fx_rest2[fx_rest2_n][1]=(uint16_t)(best-cur);fx_rest2_n++;} /* -2: the table too small: the tier off */
   if(best>=end)break;
   cur=bend>end?end:bend;if(cur>=end)break;}}
}
static void fx_rest3_make(void) {
 uint32_t r,k;const uint32_t nt=sizeof(fx_cls_t)/4,np=nt+sizeof(fx_cls_p)/4,n=np+sizeof(fx_cls_z)/4;fx_rest3_n=0;
 for(r=0;r<7;r++){uint32_t cur=fx_ranges[r][0],end=fx_ranges[r][1];
  for(;;){uint32_t best=end,bend=end;
   for(k=0;k<n;k++){const uint16_t *f=k<nt?fx_cls_t[k]:k<np?fx_cls_p[k-nt]:fx_cls_z[k-np];uint32_t a=f[0],b=a+f[1];if(b>cur&&a<best){best=a<cur?cur:a;bend=b;}}
   if(best>end)best=end;
   if(best>cur){if(fx_rest3_n>=64){fx_rest3_n=-2;return;}fx_rest3[fx_rest3_n][0]=(uint16_t)cur;fx_rest3[fx_rest3_n][1]=(uint16_t)(best-cur);fx_rest3_n++;} /* -2: the table too small: the tier off */
   if(best>=end)break;
   cur=bend>end?end:bend;if(cur>=end)break;}}
}
static int fx_tp_only(const vx3dn_packet *p) { /* .763: 1 textures and program only, 2 and Z write / blend (the raster tier), 0 */
 int k,r=1;
 if(!(vx3dn_setup_lvl&1)||!vx3dn_state_cache||!fx_prev_ok||fx_prev_gen!=vx3dn_state_gen)return 0;
 if(p->cb!=sizeof(*p)||p->op!=VX3DN_DRAW||!p->tex.enable||!p->shader.count)return 0;
 if(fx_rest2_n==-1)fx_rest2_make();
 if(fx_rest3_n==-1)fx_rest3_make();
 if(fx_rest2_n<0)return 0;
 vx3dn_tp_stat[1]++;
 if(fx_rest3_n>=0){ /* .900J (FINDINGS_SINCE_900B S212); .900L hard-coded (T900J: noise on four boards, on as they ran): rest3 (rest2 less Z write, blend, raster) first, then
  * those three fields: the same answers (rest2 is exactly rest3 and fx_cls_z, which shares no byte with the texture and program classes),
  * and a packet that misses in rest3 is not scanned twice */
  for(k=0;k<fx_rest3_n;k++)if(vx_cmpsd((const char*)p+fx_rest3[k][0],(const char*)&fx_prev+fx_rest3[k][0],fx_rest3[k][1]>>2))return 0;
  for(k=0;k<(int)(sizeof(fx_cls_z)/4);k++)if(vx_cmpsd((const char*)p+fx_cls_z[k][0],(const char*)&fx_prev+fx_cls_z[k][0],fx_cls_z[k][1]>>2))return (vx3dn_setup_lvl&8)?2:0;
  return 1;}
 for(k=0;k<fx_rest2_n;k++)if(vx_cmpsd((const char*)p+fx_rest2[k][0],(const char*)&fx_prev+fx_rest2[k][0],fx_rest2[k][1]>>2)){r=0;break;}
 if(r)return 1;
 if(!(vx3dn_setup_lvl&8)||fx_rest3_n<0)return 0;
 for(k=0;k<fx_rest3_n;k++)if(vx_cmpsd((const char*)p+fx_rest3[k][0],(const char*)&fx_prev+fx_rest3[k][0],fx_rest3[k][1]>>2))return 0;
 return 2;
}
static int fx_tex_only(const vx3dn_packet *p) {
 int k;
 if(!vx3dn_state_cache||!fx_prev_ok||fx_prev_gen!=vx3dn_state_gen)return 0;
 if(p->cb!=sizeof(*p)||p->op!=VX3DN_DRAW||!p->tex.enable)return 0;
 if(fx_rest_n<0)fx_rest_make();
 vx3dn_texonly_stat[1]++;
 for(k=0;k<fx_rest_n;k++)if(vx_cmpsd((const char*)p+fx_rest[k][0],(const char*)&fx_prev+fx_rest[k][0],fx_rest[k][1]>>2))return 0;
 return 1;
}
static uint32_t fx_inflight,fx_t0; /* v10.285: fx_t0 = when the draw in flight was started */
/* v10.448 (ACCEL_D3D_FASTCLOCK, default 1; 0 = Get_System_Time as before): the kick's time stamp (the recorder's entry and fx_t0, the in-flight
 * group's start for the 100 ms limits) read from the VMM's own system-time word (Get_System_Time_Address, the address taken once), not
 * through Get_System_Time, which on Windows 98 also reads the timer chip for the time since the last tick (port I/O, microseconds). The
 * word is the time at the last tick: at most a tick early, so a limit counted from it lasts at most a tick longer. */
static volatile DWORD *xr_stp;
static uint32_t xr_now(void) {{if(!xr_stp)xr_stp=Get_System_Time_Address();if(xr_stp)return *xr_stp;}return Get_System_Time();}
/* v10.291 (board, v10.290 at 16 bpp: VXSTEN's run lost about 32 stencil draws with 2 groups not finished, and VXDX7's draw after the
 * hang recovery hung too): what each packet of a group was, kept for the group in flight, and for the last group that did not finish
 * (vx3dn_hang, TEXDBG 0xE0 + n reads packet n). Per packet: [0] op | target format << 8 | depth format << 16 | vertices (255 at most)
 * << 24; [1] z enable | z write << 1 | z func << 4 | blend << 8 | textured << 9 | units << 10 | primitive << 12 | dither << 16 |
 * stencil << 17 | four units << 19 (.877) | alpha func << 20 | program instructions << 24; [2] stencil word 1; [3] stencil word 2; [4] write mask; [5] its words */
static uint32_t fx_sum[32][6],fx_nsum,fx_fly[32][6],fx_nfly; /* v10.365: 32 (a batch's packets) */
uint32_t vx3dn_hang[16][6],vx3dn_hang_n,vx3dn_hang_count,vx3dn_hang_status;
static void fx_note(const vx3dn_packet *p,uint32_t words) {
 uint32_t *d;if(fx_nsum>=32)return;d=fx_sum[fx_nsum++];
 d[0]=(p->op&0xFF)|((p->target.format&0xFF)<<8)|((p->depth.format&0xFF)<<16)|((p->vertex_count>255?255:p->vertex_count)<<24);
 d[1]=(p->z_enable&1)|((p->z_write&1)<<1)|((p->z_func&15)<<4)|((p->blend&1)<<8)|((p->tex.enable&1)<<9)|((p->stages.units>3?3UL:p->stages.units&3)<<10)|(p->stages.units>3?0x80000UL:0) /* .877 (REVIEW_877A 2): four units: 3 and bit 19 */|((p->ext.prim&15)<<12)|
  ((p->ext.dither&1)<<16)|((p->ext.stencil&3)<<17)|((p->raster.alpha_func&15)<<20)|((p->shader.count&0xFF)<<24);
 d[2]=p->ext.stencil_w1;d[3]=p->ext.stencil_w2;d[4]=p->write_mask;d[5]=words;
}
/* .612 (board, .610 and .611 on the VX900: fetches that hang in the middle of a group with the engine busy, in the ring and one-shot,
 * 237 in 80 s of GTA3; the ring's record keeps a group's first words, not the place): where the fetcher stood at each of the first
 * four hangs of any kind, and the words there. vx3dn_stall[k]: status 400, the position (43C, two reads agreeing), 444, 440, the
 * time, 1 when the position is in XP's ring, the count of all hangs; vx3dn_stall_w[k]: STALL_BEFORE words before the position (the
 * VX900's fetcher reads in 64-byte steps and has been seen AC0h past the word the engine was on) and the rest after it; a word
 * outside the ring or the command block reads DEADDEAD. TEXDBG BC 500h + k (the record), 600h + k * 100h + n (six words a read). */
#define STALL_N 4
#define STALL_W 1024UL
#define STALL_BEFORE 896UL
uint32_t vx3dn_stall[STALL_N][8],vx3dn_stall_w[STALL_N][STALL_W],vx3dn_stall_n;
static void stall_note(uint32_t st) {
 uint32_t n=vx3dn_stall_n++,a=read_mmio(0,0x43C),b,k,base;int ring;
 if(n>=STALL_N)return;
 for(k=0;k<8;k++){b=read_mmio(0,0x43C);if(a==b)break;a=b;}
 ring=fx_in_ring(a);
 vx3dn_stall[n][0]=st;vx3dn_stall[n][1]=a;vx3dn_stall[n][2]=read_mmio(0,0x444);vx3dn_stall[n][3]=read_mmio(0,0x440);
 vx3dn_stall[n][4]=Get_System_Time();vx3dn_stall[n][5]=(uint32_t)ring;vx3dn_stall[n][6]=vx3dn_stall_n;vx3dn_stall[n][7]=fx_pend;
 base=(a&~3UL)-STALL_BEFORE*4UL;
 for(k=0;k<STALL_W;k++){uint32_t w=base+k*4;
  /* .849 (REVIEW_848C 22a): the window's test without a wrap (a 43C under 3,584 or of FFFFFFFF wrapped base and w + 4: fx_rd read the page
   * before the frame buffer's mapping, in ring 0, on the hang path); no window for a fetcher that reads FFFFFFFF (off the bus) */
  vx3dn_stall_w[n][k]=(a!=0xFFFFFFFFUL&&(ring?fx_in_ring(w):(vx3dn_cmd_off&&vx_status.fb_linear&&w>=vx3dn_cmd_off&&w-vx3dn_cmd_off<=VX3DN_CMD_BYTES-256UL-4UL)))?fx_rd(w):0xDEADDEADUL;}
}
static int ring_map(void);
uint32_t VX3DN_peek(uint32_t reg) {if((reg&3UL)||reg>0x1FFCUL)return 0;if(!mapped&&!ring_map())return 0xEEEEEEEEUL;return read_mmio(0,reg);} /* .612: a register read for VXREG's list (TEXDBG BC 400h); .613: the registers mapped first (the .612 list on a clean start read address 0, the 3D layer not yet used) */
static void hang_note(uint32_t st,uint32_t (*from)[6],uint32_t n) {
 uint32_t k,j;stall_note(st);vx3dn_hang_count++;vx3dn_hang_status=st;vx3dn_hang_n=n>16?16:n;
 for(k=0;k<vx3dn_hang_n;k++)for(j=0;j<6;j++)vx3dn_hang[k][j]=from[k][j];
}
static int fetch_idle(uint32_t *last);
/* v10.406: groups go to XP's ring in system memory (xr_ below, ACCEL_D3D_XPRING); without it, or after a hang in it, each group is
 * fetched one-shot from the command block in video memory. The ring kept in video memory (v10.374-v10.405) and its workarounds are
 * gone: it never ran GTA3 without hanging. vx3dn_gap_wipe (ACCEL_D3D_GAPWIPE, default 1): before a one-shot start the words between
 * the fetcher's last position and the start are written over with no-ops (a start runs from the old position first, VXRING 43). */
/* .738: vx3dn_gap_wipe's switch removed (always on) */
static int fx_ring,fx_gring;uint32_t vx3dn_ring_stat[3]; /* XP's ring: starts, kicks, wraps */
/* v10.383 (board, v10.382 ring on: 85 groups never idle in 98 s; advice: the first hang matters, the later ones may follow from it):
 * the ring's fence and its recorder. Each ring group ends with a 1-pixel 2D fill (VXRING: 2D fills in the ring draw, mixed with 3D) into
 * the command block's last 256 bytes (kept out of the ring), colour = the group's sequence number (16 bits): the last group the
 * fetcher consumed. fx_retire in the ring waits for the engine idle and the fence at the last group kicked (ACCEL_D3D_RINGFENCE, default
 * 1); the 2D registers the fences write are put back after each stop. The last 64 groups kicked are kept; at the first hang the
 * status, register 440, the fence, the groups and the first 48 words of the group after the fence are kept (TEXDBG 0xBC). After a
 * hang in the ring the ring is off until restart: the one-shot path goes on. */
#define FX_BLOCK_BYTES (VX3DN_CMD_BYTES-256UL)
#define FX_FENCE_OFF (vx3dn_cmd_off+FX_BLOCK_BYTES)
/* .738: vx3dn_ring_fence removed (always on) */
uint32_t vx3dn_rf_stat[6]; /* v10.387: [4] kicks written again, [5] of them the fence then came */ /* fences put; retires with the engine idle before the fence came (then waited for); hangs in the ring; ring turned off after a hang */
static int fx_ring_dead,fx_rfenced;uint32_t fx_seq; /* .532: public (the emulator's B1 test reads it) */static uint32_t fx_rkicks,fx_rreason,fx_2d[14],fx_trace[64][10],fx_tn,fx_gtgt,fx_gdep;
static const uint32_t fx_2d_reg[14]={0x04,0x08,0x14,0x1C,0x30,0x48,0x58,0x5C,0x20,0x4C,0x0C,0x10,0x40,0x18}; /* v10.453: + 18, the source position of the ring's copies (ACCEL_D3D_RINGBLT) */
extern uint32_t vx3dn_fr_stat[8];extern int vx3dn_fr_pend;uint32_t vx3dn_rhang_disp[18];
uint32_t vx3dn_rhang[2][6],vx3dn_rhang_trace[64][10],vx3dn_rhang_words[1024],vx3dn_rhang_wn[4],vx3dn_rhang_ok; /* v10.386: [0-511] the group after the fence, [512-1023] the fence's group; wn: their words and starts */
static uint32_t fx_fence_read(void) {uint32_t a=vx_status.fb_linear+FX_FENCE_OFF;return hda&&hda->bpp==16?*(volatile uint16_t*)a:(*(volatile uint32_t*)a&0xFFFFUL);}
static void fx_2d_back(void) {uint32_t k;if(!fx_rfenced)return;for(k=0;k<14;k++)write_mmio(0,fx_2d_reg[k],fx_2d[k]);fx_rfenced=0;}
static int fx_2d_dirty;
static void fx_2d_restore(void) {uint32_t k;if(!fx_rfenced)return;for(k=0;k<14;k++)write_mmio(0,fx_2d_reg[k],fx_2d[k]);fx_2d_dirty=1;}
static void fx_park_forget(void) {fx_ring=0;fx_2d_dirty=0;xr_lap=0;if(xr_state==2)xr_state=1;} /* .849 (17 small): xr_lap cleared after a reset (a needless room check and retire) */
#include "vx_ring.h"
uint32_t vx3dn_xr_unit[VX_XR_UNIT_N]; /* .504: the ring's cache work by unit (vx_ring.h) */
/* v10.393: the ring tape (vx_ring.h): the hung ring's words and groups, kept at the first hang for VXRING's replay (op 11) */
static vx_tape tape;
/* v10.394: what the driver did around the ring, the last 128 events (kept in the tape at the first hang): 1 kick (fence number), 2 ring
 * start, 3 park, 4 kick from a park, 5 VX3DN_busy, 6 VX3DN_poll that retired, 7 single submit (op), 8 batch (packets), 9 stop, 10 fence
 * late, 11 the fences' 2D registers put back, 12 flip (vx855_flip.c), 13 2D submit (op, vx855_2d.c), 14 cursor move, 15 Lock or CPU
 * access (VX2D_access), 16 the engine idle wait done (polls / 16) */
static uint32_t ev_ring[128][2],ev_n;
static uint32_t ev_take(volatile uint32_t *p); /* .885 (CRITIQUE_884 R10-224f): lock xadd (two threads took one slot) */
#pragma aux ev_take = "mov eax,1" "lock xadd [edx],eax" parm [edx] value [eax] modify exact [eax];
void VX3DN_ev(uint32_t type,uint32_t arg) {const unsigned long f=VX_irq_save();const uint32_t k=ev_take(&ev_n)&127;ev_ring[k][0]=cs_tsc();ev_ring[k][1]=type|(arg<<8);VX_irq_restore(f);} /* .900L (R18_900K M02 B6): the slot taken and both words written with interrupts off: a reader with them off (tape_capture) sees whole entries */
static void tape_capture(uint32_t st,uint32_t f) {
 uint32_t n=fx_rkicks<64?fx_rkicks:64,k,first,end,s0,j;
 if(n>fx_tn)n=fx_tn;if(!n||!vx_status.fb_linear)return;
 end=fx_trace[(fx_tn-1)&63][2]+0x10;
 /* .900L (R18_900K M02 B5): only the latest groups of the ring's current lap (each one's start above the one before's): a group from
  * the lap before can lie inside the range by its address while its words have been written over */
 {uint32_t lap=1;while(lap<n&&fx_trace[(fx_tn-1-lap)&63][1]<fx_trace[(fx_tn-lap)&63][1])lap++; /* (strictly below: a group that began where a later one begins was written over by it) */if(lap<n){k=n-lap;}else k=0;}
 for(;k<n;k++){uint32_t *e=fx_trace[(fx_tn-n+k)&63];if(end-e[1]<=VX_TAPE_WORDS*4UL&&(fx_in_ring(e[1])?fx_in_ring(end-4):e[1]>=vx3dn_cmd_off+256UL))break;} /* the earliest group that fits */
 if(k==n)return;first=fx_tn-n+k;n-=k;s0=fx_trace[first&63][1];
 memset(&tape,0,sizeof(tape));tape.magic=VX_TAPE_MAGIC;tape.version=3; /* .850 (26b): 3, the structure's third form (events v2.4, mode v2.5) */tape.captured=1;tape.cmd_off=vx3dn_cmd_off;tape.block_end=vx3dn_cmd_off+FX_BLOCK_BYTES;
 if(fx_in_ring(s0)){tape.cmd_off=XR_GPU;tape.block_end=XR_GPU+XR_BYTES;} /* v10.402: XP's ring (flags 8): its GPU addresses */
 tape.start=s0;tape.words=(end-s0)/4;tape.ngroups=n;tape.bpp=hda?hda->bpp:0;tape.status=st;tape.r440=read_mmio(0,0x440);tape.fence=f;tape.boot_ms=Get_System_Time();
 tape.ring_kicks=fx_rkicks;tape.flags=(k?1UL:0)|(fx_rkicks>n?2UL:0)|(fx_rfenced?4UL:0)|(fx_in_ring(s0)?8UL:0);tape.fence_off=FX_FENCE_OFF; /* 1: not from the first group kept, 2: not from the ring's first group, 4: fenced */
 for(j=0;j<n;j++){uint32_t *e=fx_trace[(first+j)&63];tape.group[j][0]=e[1];tape.group[j][1]=e[2];tape.group[j][2]=e[3];tape.group[j][3]=e[0]&0xFFFFUL;}
 for(j=0;j<tape.words;j++)tape.w[j]=fx_rd(s0+j*4);
 if(hda){tape.mode_w=hda->width;tape.mode_h=hda->height;tape.mode_pitch=hda->pitch;}
 {const unsigned long fl=VX_irq_save();const uint32_t en=ev_n;uint32_t m=en<128?en:128;tape.nev=m;tape.ev_tsc_hang=cs_tsc();for(j=0;j<m;j++){tape.ev[j][0]=ev_ring[(en-m+j)&127][0];tape.ev[j][1]=ev_ring[(en-m+j)&127][1];}VX_irq_restore(fl);} /* .900L (M02 B6): one count, read with interrupts off */
}
/* .816 (review): op 1 (put a tape back) deleted: nothing read a put-back tape (the replay, VXRING op 11, is refused), and it read the
 * caller's memory twice. op 0 copies the tape under the lock into a snapshot and gives it out after (the caller's memory may page in) */
uint32_t VX3DN_tape(uint32_t op,const void *in,uint32_t in_bytes,void *out,uint32_t out_bytes) { /* 0 read (out: vx_tape) */
 static vx_tape snap;static volatile int snap_busy;(void)in;(void)in_bytes;
 if(op==0){uint32_t n=out_bytes<sizeof(tape)?out_bytes:sizeof(tape);if(!out||n<(uint32_t)((char*)&tape.nev-(char*)&tape))return 87;
  {unsigned long f0=VX_irq_save();const int was=snap_busy;snap_busy=1;VX_irq_restore(f0);if(was)return 170;} /* .849 (18b B13): one reader of the snapshot at a time (it is copied out after the lock is let go) */
  cs_enter();memcpy(&snap,&tape,n);cs_leave();memcpy(out,&snap,n);snap_busy=0;return 0;} /* v10.396: an older program's shorter tape too */
 return 1;
}
static void fx_ring_hang(uint32_t st) {
 uint32_t k,f=fx_rfenced?fx_fence_read():0xFFFFFFFFUL;
 rec_ring_hung=1; /* .689: recover_once */
 vx3dn_rf_stat[2]++;
 if(!vx3dn_rhang_ok){uint32_t n=fx_tn<64?fx_tn:64,first=fx_tn-n,start=0xFFFFFFFFUL;
  vx3dn_rhang_ok=1;
  vx3dn_rhang[0][0]=st;vx3dn_rhang[0][1]=read_mmio(0,0x440);vx3dn_rhang[0][2]=f;vx3dn_rhang[0][3]=fx_seq&0xFFFFUL;vx3dn_rhang[0][4]=Get_System_Time()-fx_t0;vx3dn_rhang[0][5]=fx_rkicks;
  {extern uint32_t VX2D_mmio_read(uint32_t);unsigned long fl=VX_irq_save();unsigned char o4=inp(0x3D4);uint32_t t0,l0;outp(0x3D4,0x32);vx3dn_rhang_disp[0]=inp(0x3D5);outp(0x3D4,o4);VX_irq_restore(fl); /* .686: the display at the first hang: CR32, IGA1's line twice 2 ms apart, the ring-flip arm */
   l0=(uint32_t)VX2D_mmio_read(0x1290UL);t0=Get_System_Time();{uint32_t i;for(i=0;i<20000UL&&(uint32_t)(Get_System_Time()-t0)<2UL;i++)(void)inp(0x3DA);}
   vx3dn_rhang_disp[1]=l0;vx3dn_rhang_disp[2]=(uint32_t)VX2D_mmio_read(0x1290UL);vx3dn_rhang_disp[3]=1;vx3dn_rhang_disp[4]=vx3dn_fr_stat[0];vx3dn_rhang_disp[5]=vx3dn_fr_pend;
   /* .686 (second opinion: which of the flip's two blank waits holds the regulator; are the blank pulses still coming): over up to 100 ms,
    * before the retire: IGA1's blank (3DA bit 3) changes counted, the address-flip status (MMIO 204h) and the fence before and after;
    * and the flip side's CR32 counters (set, cleared, CPU flips after ring flips). The loop is also bounded by its count of port reads. */
   {extern uint32_t vx_flip_ring_stat[4];uint32_t n,tog=0,lb=inp(0x3DA)&8,t1=Get_System_Time();
    vx3dn_rhang_disp[8]=(uint32_t)VX2D_mmio_read(0x204UL);vx3dn_rhang_disp[10]=fx_rfenced?fx_fence_read():0xFFFFFFFFUL;
    for(n=0;n<400000UL&&(uint32_t)(Get_System_Time()-t1)<100UL;n++){uint32_t b=inp(0x3DA)&8;if(b!=lb){tog++;lb=b;}}
    vx3dn_rhang_disp[6]=tog;vx3dn_rhang_disp[7]=Get_System_Time()-t1;vx3dn_rhang_disp[9]=(uint32_t)VX2D_mmio_read(0x204UL);
    vx3dn_rhang_disp[11]=fx_rfenced?fx_fence_read():0xFFFFFFFFUL;vx3dn_rhang_disp[12]=vx_flip_ring_stat[0];vx3dn_rhang_disp[13]=vx_flip_ring_stat[1];vx3dn_rhang_disp[14]=vx_flip_ring_stat[2];vx3dn_rhang_disp[15]=read_mmio(0,0x400);}}
  vx3dn_rhang[1][0]=vx3dn_ring_stat[0];vx3dn_rhang[1][1]=vx3dn_ring_stat[2];vx3dn_rhang[1][2]=Get_System_Time();vx3dn_rhang[1][3]=fx_rreason;vx3dn_rhang[1][4]=vx3dn_rf_stat[1];vx3dn_rhang[1][5]=fx_tn;
  memset(vx3dn_rhang_trace,0,sizeof(vx3dn_rhang_trace));memset(vx3dn_rhang_words,0,sizeof(vx3dn_rhang_words));memset(vx3dn_rhang_wn,0,sizeof(vx3dn_rhang_wn));
  {uint32_t hw=0,ps=0xFFFFFFFFUL,pw=0;
  for(k=0;k<n;k++){uint32_t j,*e=fx_trace[(first+k)&63];for(j=0;j<10;j++)vx3dn_rhang_trace[k][j]=e[j];
   if(f!=0xFFFFFFFFUL&&(e[0]&0xFFFFUL)==((f+1)&0xFFFFUL)){start=e[1];hw=e[3];}
   if(f!=0xFFFFFFFFUL&&(e[0]&0xFFFFUL)==(f&0xFFFFUL)){ps=e[1];pw=e[3];}}
  if(start==0xFFFFFFFFUL&&n){start=fx_trace[(fx_tn-1)&63][1];hw=fx_trace[(fx_tn-1)&63][3];}
  if(hw>512)hw=512;if(pw>512)pw=512;
  for(k=0;k<hw;k++)if(fx_in_ring(start)?fx_in_ring(start+k*4):start+k*4+4<=FX_FENCE_OFF)vx3dn_rhang_words[k]=fx_rd(start+k*4);
  for(k=0;k<pw;k++)if(ps!=0xFFFFFFFFUL&&(fx_in_ring(ps)?fx_in_ring(ps+k*4):ps+k*4+4<=FX_FENCE_OFF))vx3dn_rhang_words[512+k]=fx_rd(ps+k*4);
  vx3dn_rhang_wn[0]=hw;vx3dn_rhang_wn[1]=start;vx3dn_rhang_wn[2]=pw;vx3dn_rhang_wn[3]=ps;}
  tape_capture(st,f);} /* v10.393 */
 if(!fx_ring_dead){fx_ring_dead=1;vx3dn_rf_stat[3]++;}
}
/* v10.402 (the VRAM ring's hang never reproduced and the engine reset does not bring the chip all the way back; XP runs its ring in
 * system memory, CLXP3D: register 60 bit 0 set, 43C/444 live, the page table in video memory): XP's ring interface, rebuilt from
 * s3ginv.dll and S3gIGPm.sys. ACCEL_D3D_XPRING (default 1); 0 = the ring in video memory as before.
 * - The page table (S3gIGPm.sys 0x320A0, 0x31E60): 64 KB at vx3dn_gart_off in video memory (vxd_main.c), SR6A = offset >> 12, SR6B =
 *   offset >> 20, SR6C bit 0 = offset >> 28, entries page frame | 0x01000000, unused entries 0x80000000, SR6F |= 0x80 after the entries
 *   change. Entries 0x100-0x13F: 64 fixed pages of system memory (256 KB ring at GPU address 0x100000); 0xFF and 0x140-0x143 a guard
 *   page of no-op blocks.
 * - The start (s3ginv 0xBB370): with the fetcher left paused in the ring (444 bit 31) its read position (43C) gets XP's batch end and
 *   CCC00001/DDD00001 pairs to 256 bytes, run with the 0x200 pause and waited for; then the start block (batch end, CCC00002/DDD00002
 *   pairs to 256 bytes) at the ring's start, 60 = start | 1, 61, 62/63 = the ring's end - 0x10, 64/65 = the block's end - 0x10, 66/67 =
 *   FFFFF0/FF, 68 = 0A0001. The first start checks the fetcher reached its pause in the ring (43C); if not, the ring goes back to video memory.
 * - The kick (0xBC6CE): batch end, CCC00004 padding to 256 bytes, 0x41C, 64/65 = the end - 0x10.
 * - The wrap (0xBBC10): batch end and CCC00003 to the wrap point a block before the ring's end, 66/67 = that point - 0x10, 64/65 = the
 *   ring's start - 0x10.
 * - The ring is not stopped between groups, nor at a wrap: only before the fetcher is driven otherwise (one-shot, register path, queries,
 *   VXRING, a mode set) and after a hang (68 = 0A0000, as XP's engine initialisation 0x110EA0); the next group starts it again as above.
 * - The CPU's writes reach memory before each register write that lets the fetcher read them (CLFLUSH, else WBINVD).
 * vx3dn_xr_stat (TEXDBG 0xBC 0x86-0x91): [0] state + 1, [1] why off (VX_XR_OFF_*, vx_ring.h: 1 no table block, 2 allocation, 3 page
 * entries, 4 no pause in the ring at the first start, 5 the translation-cache flush failed), [2] starts, [3] of them from a paused fetcher (43C), [4] those not idle after it, [5] kicks, [6] wraps,
 * [7] stops, [8] the fetcher found stopped (444 bit 31 clear) with nothing in flight, [9] table or SR6A-6C written again, [10] not
 * written since .504 (it held CLFLUSH lines, WBINVD calls or MOVNTI words by mode: now vx3dn_xr_unit, vx_ring.h), [11] flush form (1 CLFLUSH + MFENCE, 2 WBINVD, 3 CLFLUSH) | line size << 8, [12] waits done with 0x400
 * bit 4 set at the pause, [13] hangs, [14] 43C, [15] 444 at the last hang, [16] SR68 | SR6A << 8 | SR6B << 16 | SR6C << 24 before,
 * [17] SR6D | SR6E << 8 | SR6F << 16 before, [18] SR6A | SR6B << 8 | SR6C << 16 | SR6F << 24 after, [19] polls for SR6F bit 7 to clear
 * (0xFFFFFFFF: it stayed set), [20] 400, [21] 43C, [22] 444 at the first start's pause, [23] the table's offset, [24] 440, [25] 45C
 * (pause read back), [26] 464 (start read back) at the first start's pause, [27] 440, [28] 45C at the last hang, [29] where its group
 * ended; [30-59] the first start's forms, 5 each: 400 | form << 28, 43C, 444, 45C, 464; [60] the form kept (0xFF none), [61] forms
 * tried; [62-67] 43C twice, 444, 45C, 464, 400 before the last first kick after a wrap; [68] such groups done without a restart,
 * [69] their kicks written again, [70] those never done, [71] done after the kick was written again. [8] counts 444 bit 31 read clear
 * with nothing in flight (v10.405: no longer a restart, XP has none). 43C is read until two reads agree (VIA's Linux driver: a single read is sometimes wrong). A first start
 * that does not reach its pause in the ring is tried once more with SR6C bit 7 (the table's write protection) set after the entries. */
extern uint32_t sv_wait_pub; /* .849: sv_wait (the batch's own, reset per call) gone: sv_wait_pub */
unsigned long fx_cpuid1_ebx(void);
#pragma aux fx_cpuid1_ebx = 0xB8 0x01 0x00 0x00 0x00 0x0F 0xA2 0x89 0xD8 value [eax] modify exact [eax ebx ecx edx];
void xr_clflush(unsigned long a);
#pragma aux xr_clflush = 0x0F 0xAE 0x38 parm [eax] modify exact [];
void xr_mfence(void);
#pragma aux xr_mfence = 0x0F 0xAE 0xF0 modify exact [];
void xr_wbinvd(void);
#pragma aux xr_wbinvd = 0x0F 0x09 modify exact [];
static uint32_t xr_alloc,xr_pte[XR_PAGES_MAX+1],xr_ls=64;static int xr_flushmode;
/* v10.466 (review): xr_rp_ok says whether two reads agreed; after 8 that did not, the value is not taken as the fetcher's position */
static uint32_t xr_rp_ok(int *ok) {uint32_t a=read_mmio(0,0x43C),b,n;*ok=0;for(n=0;n<8;n++){b=read_mmio(0,0x43C);if(a==b){*ok=1;break;}a=b;}return a;}
static uint32_t xr_rp(void) {int ok;return xr_rp_ok(&ok);}
/* .900L (R18_900K M02 B3): for a progress test: a reading whose reads never agreed is no movement (the last position kept), so an unstable
 * fetcher no longer counts as progress (the 100 ms test took the 4 s path) */
static uint32_t xr_rp_st(uint32_t last) {int ok;const uint32_t v=xr_rp_ok(&ok);return ok?v:last;}
static void xr_off(uint32_t why) {xr_state=-1;vx3dn_xr_stat[0]=0;vx3dn_xr_stat[1]=why;}
/* The ring's entries keep bit 25 (snoop) clear: the engine reads memory, not the CPU's caches (board, v10.408). */
/* v10.411 (board, v10.410: the flush 7.5 of 60 microseconds a packet, 15.4 a kick): ACCEL_D3D_XPRING_NT (default 1, needs SSE2): a group
 * is built in a cached staging buffer (xr_stage) and copied into the ring with MOVNTI (non-temporal stores, past the CPU's caches), then
 * one SFENCE before the kick's register writes; no ring line is written both ways (the wrap padding, start block and restart pad keep
 * their stores and the flush, in lines of their own). 0 = groups written in the ring and flushed (CLFLUSH) as in v10.410. */
volatile uint32_t vx3dn_xr_nt=1;
static int xr_nt_ok=-1; /* -1 not known, 0 no SSE2, 1 */
static uint32_t xr_stage[80UL*1024UL/4UL+64UL];
void xr_nt_copy(void *d,const void *s,uint32_t n);
#pragma aux xr_nt_copy = 0x8B 0x06 0x0F 0xC3 0x07 0x83 0xC6 0x04 0x83 0xC7 0x04 0x49 0x75 0xF2 parm [edi] [esi] [ecx] modify exact [eax esi edi ecx];
/* v10.412: the copy four words a step (MOVNTI [edi + 4k]) */
void xr_nt4(void *d,const void *s,uint32_t n4);
#pragma aux xr_nt4 = 0x8B 0x06 0x0F 0xC3 0x07 0x8B 0x46 0x04 0x0F 0xC3 0x47 0x04 0x8B 0x46 0x08 0x0F 0xC3 0x47 0x08 0x8B 0x46 0x0C 0x0F 0xC3 0x47 0x0C \
 0x83 0xC6 0x10 0x83 0xC7 0x10 0x49 0x75 0xDD parm [edi] [esi] [ecx] modify exact [eax esi edi ecx];
static void xr_copy(uint32_t *d,const uint32_t *s,uint32_t n) {
 if(n>=4){xr_nt4(d,s,n>>2);d+=n&~3UL;s+=n&~3UL;n&=3;}
 if(n)xr_nt_copy(d,s,n);
}
static int xr_use_nt(void) {
 if(xr_nt_ok<0)xr_nt_ok=fx_cpuid_ok()&&((fx_cpuid1_edx()>>26)&1)?1:0;
 return vx3dn_xr_nt&&xr_nt_ok;
}
static void xr_flush(uint32_t lo,uint32_t hi) { /* ring offsets lo..hi out of the CPU's caches */
 if(!xr_flushmode){unsigned long d=fx_cpuid_ok()?fx_cpuid1_edx():0;
  if(d&(1UL<<19)){xr_ls=((fx_cpuid1_ebx()>>8)&0xFFUL)*8UL;if(xr_ls<32||xr_ls>256||(xr_ls&(xr_ls-1)))xr_ls=32;xr_flushmode=(d&(1UL<<26))?1:3;}else xr_flushmode=2;
  vx3dn_xr_stat[11]=(uint32_t)xr_flushmode|(xr_ls<<8);}
 if(xr_flushmode==2){unsigned long f=VX_irq_save();xr_wbinvd();VX_irq_restore(f);vx3dn_xr_unit[VX_XR_UNIT_WBINVD]++;return;}
 {uint32_t a=(xr_lin+lo)&~(xr_ls-1),e=xr_lin+hi,nl=0;for(;a<e;a+=xr_ls){xr_clflush(a);nl++;}vx3dn_xr_unit[VX_XR_UNIT_LINES]+=nl;} /* .849 (22n): the line count added once */
 if(xr_flushmode==1)xr_mfence();else publish();
}
/* v10.403 (board, v10.402: both first starts stayed idle, 43C 0, 444 000801FF): the first start tries the forms below in turn until
 * one reaches its pause in the ring, and keeps it; xr_variant bits: 1 entries without bit 24 (the 3D lab's form), 2 SR6C bit 7 set
 * (the lab's), 4 the command regulator's virtual queue on in XP's AGP form (s3ginv 0x110EF0: 70-73 a 64 KB queue in video memory above
 * the table, 74 = 101005), 8 the lab's regulator claim (type 10: 74 = 301000, 7C, 00, 02, 07 = 0, 68 = 0A0000; type 11: 00 = 248).
 * Every start is preceded by XP's engine initialisation writes (0x110E86: 68 = 0A0000, then 02 = 0). */
#define XR_VQ_BYTES 0x10000UL
static const unsigned char xr_forms[6]={0,4,0x0B,7,1,2};static uint32_t xr_variant,xr_try;
static uint32_t xr_entry(uint32_t k) {return ((xr_pte[k]>>12)&0xFFFFFUL)|((xr_variant&1)?0:0x01000000UL);}
static void xr_cr(uint32_t type,const uint32_t *w,uint32_t n) {uint32_t k;write_mmio(0,0x41C,type<<16);for(k=0;k<n;k++)write_mmio(0,0x420,w[k]);}
static void xr_vq(int on) {
 uint32_t a=vx3dn_gart_off+0x10000UL,e=a+XR_VQ_BYTES-1,w[6];
 if(on){w[0]=0x70000000UL|(a&0xFFFFFFUL);w[1]=0x71000000UL|(e&0xFFFFFFUL);w[2]=0x72000000UL|(a>>24)|((e>>24)<<8);w[3]=0x73000000UL|((XR_VQ_BYTES-0x400UL)>>4);w[4]=0x74101005UL;w[5]=0;xr_cr(0x10,w,6);}
 else {w[0]=0x74301000UL;w[1]=0;xr_cr(0x10,w,2);}
}
static void xr_claim(void) {static const uint32_t a[6]={0x74301000UL,0x7C000000UL,0,0x02000000UL,0x07000000UL,0x680A0000UL},b[1]={0x00000248UL};xr_cr(0x10,a,6);xr_cr(0x11,b,1);}
static void xr_table(void) { /* SR6C bit 7 (the table's write protection, VIA's Linux driver clears it while it writes entries) clear first */
 volatile uint32_t *t=(volatile uint32_t*)(vx_status.fb_linear+vx3dn_gart_off);uint32_t k;
 {unsigned long f=VX_irq_save();unsigned char old=inp(0x3C4),unlock=sr(0x10),v;sw(0x10,(unsigned char)(unlock|1));v=sr(0x6C);if(v&0x80)sw(0x6C,(unsigned char)(v&0x7F));sw(0x10,unlock);outp(0x3C4,old);VX_irq_restore(f);}
 for(k=0;k<XR_ENTRIES;k++)t[k]=0x80000000UL;
 t[XR_IDX0-1]=xr_entry(XR_PAGES);for(k=0;k<XR_PAGES;k++)t[XR_IDX0+k]=xr_entry(k);for(k=0;k<4;k++)t[XR_IDX0+XR_PAGES+k]=xr_entry(XR_PAGES);
 publish();(void)t[XR_ENTRIES-1];
}
static int xr_table_ok(void) {volatile uint32_t *t=(volatile uint32_t*)(vx_status.fb_linear+vx3dn_gart_off);uint32_t k; /* .816 (review): every entry, not the first and last (a table written over in the middle passed) */
 for(k=0;k<XR_PAGES;k++)if(t[XR_IDX0+k]!=xr_entry(k))return 0;return 1;}
static int xr_srs_ok(void) {
 unsigned long f=VX_irq_save();unsigned char old=inp(0x3C4),a,b,c;
 a=sr(0x6A);b=sr(0x6B);c=sr(0x6C);outp(0x3C4,old);VX_irq_restore(f);
 return a==((vx3dn_gart_off>>12)&0xFF)&&b==((vx3dn_gart_off>>20)&0xFF)&&(c&1)==((vx3dn_gart_off>>28)&1);
}
/* v10.426 (review M08 / A1): 1 when the TLB flush finished (SR6F bit 7 cleared within 10 ms), 0 when it timed out: the fetcher could read
 * through stale translations, so the callers do not start (or keep) the ring then (ring off, reason 5: the one-shot path) */
static int xr_srs(void) { /* S3gIGPm.sys 0x32217-0x3230E, then the TLB flush of 0x32006 */
 unsigned long f=VX_irq_save();unsigned char old=inp(0x3C4),unlock=sr(0x10),v;uint32_t t,n=0,o=vx3dn_gart_off;
 sw(0x10,(unsigned char)(unlock|1));
 sw(0x6A,(unsigned char)((o>>12)&0xFF));sw(0x6B,(unsigned char)((o>>20)&0xFF));v=sr(0x6C);sw(0x6C,(unsigned char)((v&0x7E)|((o>>28)&1)|((xr_variant&2)?0x80:0)));
 v=sr(0x6F);sw(0x6F,(unsigned char)(v|0x80));
 sw(0x10,unlock);outp(0x3C4,old);VX_irq_restore(f);
 t=Get_System_Time();
 for(;;){f=VX_irq_save();old=inp(0x3C4);v=sr(0x6F);outp(0x3C4,old);VX_irq_restore(f);n++;
  if(!(v&0x80)){vx3dn_xr_stat[19]=n;break;}
  if((uint32_t)(Get_System_Time()-t)>=10){vx3dn_xr_stat[19]=0xFFFFFFFFUL;break;}}
 f=VX_irq_save();old=inp(0x3C4);vx3dn_xr_stat[18]=(uint32_t)sr(0x6A)|((uint32_t)sr(0x6B)<<8)|((uint32_t)sr(0x6C)<<16)|((uint32_t)sr(0x6F)<<24);outp(0x3C4,old);VX_irq_restore(f);
 return !(v&0x80);
}
static void xr_noops(uint32_t from,uint32_t to) { /* 256-byte no-op blocks (the kick's padding form) */
 volatile uint32_t *w=(volatile uint32_t*)xr_lin;uint32_t p,k;
 for(p=from;p<to;p+=256){w[p/4]=0xFE020420UL;w[p/4+1]=0x41C;w[p/4+2]=0x00300000UL;w[p/4+3]=0xCC000000UL;for(k=4;k<64;k++)w[p/4+k]=0xCCC00004UL;}
}
/* .713 (review: _PageAllocate under the engine lock): the ring's pages are allocated by xr_prealloc, which the submit entries call before
 * they take the engine lock (cs_enter), not by xr_setup under it: _PageAllocate can block (fixed, aligned pages found by moving others)
 * while the engine lock is held, the order .515 forbids (whatever the allocation waits for, then the engine lock). xr_pre: 0 not tried,
 * 1 a thread allocating, 3 ready, 4 no pages (VX_XR_OFF_ALLOC), 5 pages not usable (VX_XR_OFF_PAGES); xr_setup under the lock only
 * maps the table. One thread allocates (claimed with interrupts off); the others take one-shot groups until it is done. */
static volatile uint32_t xr_pre;
static void xr_prealloc(void) {
 uint32_t k,j,r;unsigned long phys=0,f;
 if(xr_pre||xr_state||!vx3dn_xr||fx_ring_dead)return;
 if(!vx3dn_gart_off||!vx3dn_cmd_off||!vx_status.fb_linear||(vx3dn_gart_off&0xFFFUL))return; /* xr_setup says why (VX_XR_OFF_NOTABLE) */
 f=VX_irq_save();if(xr_pre){VX_irq_restore(f);return;}xr_pre=1;VX_irq_restore(f);
 if(vx3dn_xr_pages>XR_PAGES_MAX)vx3dn_xr_pages=XR_PAGES_MAX;if(vx3dn_xr_pages<64UL)vx3dn_xr_pages=64UL;
 for(r=3;;){xr_alloc=_PageAllocate(XR_PAGES+1,PG_SYS,0,0,0x100,0xFFFFF,&phys,PAGEFIXED|PAGEUSEALIGN); /* .626: a smaller ring when the pages cannot be had */
  if(xr_alloc&&xr_alloc!=0xFFFFFFFFUL&&!(xr_alloc&4095UL))break;
  xr_alloc=0;if(vx3dn_xr_pages<=64UL){r=4;break;}
  vx3dn_xr_pages>>=1;}
 if(r==3){_CopyPageTable(xr_alloc>>12,XR_PAGES+1,(DWORD*)xr_pte,0);
  for(k=0;k<=XR_PAGES;k++){if(!(xr_pte[k]&1)||(xr_pte[k]&0xFFFFF000UL)<0x100000UL)break;for(j=0;j<k;j++)if(!((xr_pte[k]^xr_pte[j])&0xFFFFF000UL))break;if(j<k)break;}
  if(k<=XR_PAGES){_PageFree((void*)xr_alloc,0);xr_alloc=0;r=5;}}
 xr_pre=r;
}
static int xr_setup(void) {
 if(xr_state)return xr_state>0;
 vx3dn_xr_stat[23]=vx3dn_gart_off;
 if(!vx3dn_gart_off||!vx3dn_cmd_off||!vx_status.fb_linear||(vx3dn_gart_off&0xFFFUL)){xr_off(VX_XR_OFF_NOTABLE);return 0;}
 if(xr_pre!=3){if(xr_pre==4)xr_off(VX_XR_OFF_ALLOC);else if(xr_pre==5)xr_off(VX_XR_OFF_PAGES);return 0;} /* .713: the pages come from
  * xr_prealloc, outside the engine lock; not yet (another thread allocating, or no submit entry since): one-shot groups this time */
 xr_lin=xr_alloc;xr_noops(0,XR_BYTES+4096UL);xr_flush(0,XR_BYTES+4096UL);
 {unsigned long f=VX_irq_save();unsigned char old=inp(0x3C4);
  vx3dn_xr_stat[16]=(uint32_t)sr(0x68)|((uint32_t)sr(0x6A)<<8)|((uint32_t)sr(0x6B)<<16)|((uint32_t)sr(0x6C)<<24);vx3dn_xr_stat[17]=(uint32_t)sr(0x6D)|((uint32_t)sr(0x6E)<<8)|((uint32_t)sr(0x6F)<<16);
  outp(0x3C4,old);VX_irq_restore(f);}
 xr_table();if(!xr_srs()){xr_off(VX_XR_OFF_TLBFLUSH);return 0;} /* v10.426 (review M08): the pages stay allocated (the table points at them) */
 xr_state=1;vx3dn_xr_stat[0]=2;return 1;
}
/* the fetcher at its pause with every engine idle: 1, 2 the same with 0x400 bit 4 still set (444 bit 31: paused), 0 not yet, -1 gone */
static int xr_quiet(uint32_t *st) {
 uint32_t s=read_mmio(0,0x400);*st=s;
 if(s==0xFFFFFFFFUL)return -1;
 if(s&0x101FE3UL)return 0;
 if(!(s&0x10UL))return 1;
 return (read_mmio(0,0x444)&0x80000000UL)?2:0;
}
/* v10.465 (review): ACCEL_D3D_RINGPROG (default 1; 0 = as before): a wait gave up 100 ms after it began, however much fetched work
 * the ring held (groups are kicked without waiting): a busy engine was taken for hung, the ring turned off and the engine reset. Now
 * it gives up after 100 ms with neither the fetcher's position (43C) nor the fence moving, and after 2 s in all. vx3dn_rp_stat: [0]
 * waits that went past 100 ms on progress, [1] the longest wait (ms). */
volatile uint32_t vx3dn_ringprog=1;uint32_t vx3dn_rp_stat[2],vx3dn_rp_hist[6]; /* v10.467: the waits by length: 0-1, 2-10, 11-50, 51-100, 101-500, 501+ ms */
/* .831 (board, N19MON on .830: VXCRACK v3.5 N19's 300 full-screen layers in one group; the VX800's first "ring hang" came 600 ms after its
 * only kick, and its fence then MOVED ON BY ITSELF, as the VX855's did 401 ms after: the engine was still drawing). The waits judged
 * progress by the fetcher's position (43C) and the fence only: once a group's words are read the fetcher stands still while the engine
 * fills, and after 100 ms (or 2 s in all) a live draw was taken for a hang, reset, and 3D given up (the cursor band came with the reset).
 * Now the drawing units' busy bits (400h & 0x101FE3: every unit but the fetcher, xr_quiet) count as progress too, up to VX3DN_BUSY_MS
 * in all; the 100 ms rule stays for a fetcher stopped with the units idle (a lost kick). A real hang is now found after VX3DN_BUSY_MS. */
/* (VX3DN_BUSY_MS, VX3DN_DRAWING: vx_native3d.h since .849) */
uint32_t vx3dn_busy_ext[3]; /* .831: waits carried past 100 ms by the drawing units' busy bits alone: [0] the ring, [1] the one-shot idle wait, [2] ring flips */
static int xr_wait_b(uint32_t *st);
static int xr_wait(uint32_t *st) {uint32_t o=vx_smp_ph;int r;vx_smp_ph=VX_SMP_PH_WAIT;r=xr_wait_b(st);vx_smp_ph=o;return r;} /* .520 */
/* .900L (S238, R18_900K M01ge S2; fixed on .900M: T900L noise on every row, T900G's rule): the wait's clock from VMM's time word (xr_now: a
 * memory read) instead of Get_System_Time (the timer chip by port reads); the 3 ms kick retry compared on the same clock its start was
 * read on (t0 is xr_now's then: whole milliseconds, so 3 to 4 ms) */
#define XRW_NOW() xr_now()
static int xr_wait_b(uint32_t *st) { /* the last group kicked done: the fence at it (or no fence) and the fetcher paused */
 /* .900J (FINDINGS_SINCE_900B S210, live A/B): the clock, the read pointer and the fence taken only at the first timeout check (poll
  * 15), not before the first polls: a fast retire (most of them) paid three Get_System_Time calls and two MMIO reads. The limits count
  * from that check (16 quiet-register polls later: microseconds) */
 uint32_t t0=0,want=fx_seq&0xFFFFUL,n,stable=0,t2=VX_tsc(),dw,rk=0,tp=t0,lrp=0,lfe=0,ext=0;int q,r=0,tset=0; /* .900J (S210); .900L hard-coded (T900J: noise on four boards, on as they ran) */
 for(n=0;;n++){q=xr_quiet(st);if(q<0)break;
  if(q>0&&(!fx_rfenced||fx_fence_read()==want)){if(++stable>=2){if(q==2){vx3dn_xr_stat[12]++;vx3dn_xr_cr_pause=1;}r=1;break;}}else stable=0;
  /* v10.405: a group after a wrap whose fence does not come with every engine idle: its kick written again once (the count tells) */
  /* .610 (board, .609 on the VX900, Quake 2: 2556 wraps, 33 of these kicks, the last written with the fetcher at its pause and every
   * engine idle; it then read on past the pause into the last lap's words, 43C = pause + AC0h, and the ring hung): two faults. The
   * test never looked at the fence, so the kick was also written again for a group already done (the first of the two quiet reads
   * that end the wait); the fence is tested now. And on the VX900 a pause address written again lets a fetcher standing at that
   * pause go on (there the pause holds until the next pause write and is only met by reading up to it; the VX800 and VX855 compare
   * the position), so on the VX900 a kick is never written twice. */
  if(xr_wrapgrp&&!rk&&q>0&&fx_rfenced&&!vx3dn_chip900&&tset&&fx_fence_read()!=want&&(uint32_t)(XRW_NOW()-t0)>=3){uint32_t pz=xr_pend-0x10;rk=1;vx3dn_xr_stat[69]++;
   vx3dn_xr_stat2[3]=xr_rp();vx3dn_xr_stat2[4]=read_mmio(0,0x444);vx3dn_xr_stat2[5]=read_mmio(0,0x400);
   write_mmio(0,0x41C,0x00100000UL);write_mmio(0,0x420,0x64000000UL|(pz&0xFFFFFFUL));write_mmio(0,0x420,0x65000000UL|(pz>>24));}
  if(!tset){if((n&15)==15){t0=tp=XRW_NOW();tset=1;if(vx3dn_ringprog){lrp=xr_rp();lfe=fx_rfenced?fx_fence_read():0;}}continue;} /* .900J (S210) */
  if(!(n&15)){uint32_t now=XRW_NOW();
   if(!vx3dn_ringprog){if((uint32_t)(now-t0)>=100)break;}
   else if((uint32_t)(now-tp)>=100){uint32_t rp=xr_rp_st(lrp),fe=fx_rfenced?fx_fence_read():0;
    if((uint32_t)(now-t0)<VX3DN_BUSY_MS&&(rp!=lrp||fe!=lfe||VX3DN_DRAWING(*st))){if(!ext){ext=1;vx3dn_rp_stat[0]++;}if(rp==lrp&&fe==lfe)vx3dn_busy_ext[0]++;lrp=rp;lfe=fe;tp=now;}else break;}}} /* .831: the units' busy bits too, VX3DN_BUSY_MS in all (was 2 s) */
 {uint32_t ms=tset?XRW_NOW()-t0:0;if(ms>vx3dn_rp_stat[1])vx3dn_rp_stat[1]=ms;vx3dn_rp_hist[ms<=1?0:ms<=10?1:ms<=50?2:ms<=100?3:ms<=500?4:5]++;}
 if(xr_wrapgrp){xr_wrapgrp=0;if(r)vx3dn_xr_stat[rk?71:68]++;else vx3dn_xr_stat[70]++;}
 dw=(VX_tsc()-t2)>>8;sv_wait_pub+=dw;
 return r;
}
static void xr_stop(void) {
 write_mmio(0,0x41C,0x00100000UL);write_mmio(0,0x420,0x680A0000UL);
 if(xr_state==2)xr_state=1;fx_ring=0;
 if(!fx_2d_dirty)fx_2d_back();fx_rfenced=0;fx_2d_dirty=0;vx3dn_xr_stat[7]++;VX3DN_ev(9,1);
}
static void xr_reset_engine(void) {
 unsigned long f;unsigned char old,unlock;int ok;
 f=VX_irq_save();old=inp(0x3C4);unlock=sr(0x10);sw(0x10,(unsigned char)(unlock|1));outp(0x3C4,old);VX_irq_restore(f);
 ok=recover_once()&&engine_reset();
 f=VX_irq_save();old=inp(0x3C4);sw(0x10,unlock);outp(0x3C4,old);VX_irq_restore(f);
 if(ok){vx3dn_rec[0]++;vx3dn_forget();}else{vx3dn_rec[1]++;rec_fail();}
}
static void fr_gone(void); /* .532 (B1, below) */
static uint32_t vbw_epoch; /* .900L (M03 B4): defined below (its 0xFFFFFFFF start) */
static int xr_start(void) { /* s3ginv 0xBB370 */
 volatile uint32_t *w=(volatile uint32_t*)xr_lin;uint32_t p,pause,k,st=0;unsigned long f;
 fr_gone(); vbw_epoch=0xFFFFFFFFUL; /* .900L (R18_900K M03 B4): a blank-wait block queued before this start is gone with the ring's words: the flip it was for waits again (the next packet queues it again or the CPU waits); it counted as done */
 /* .532 (review of .530, B1): a ring flip queued before this start whose fence never came is lost, not run (the ring is rebuilt
  * from its start, its words discarded; newer fences would pass its number) */
 if(!xr_srs_ok()||!xr_table_ok()){xr_table();vx3dn_xr_stat[9]++;
  if(!xr_srs()){write_mmio(0,0x41C,0x00100000UL);write_mmio(0,0x420,0x680A0000UL);fx_ring=0;fx_rfenced=0;fx_pend=0xFFFFFFFFUL;xr_off(VX_XR_OFF_TLBFLUSH);return 0;}} /* v10.426 (review M08): as a failed start */
 if(xr_ran&&(read_mmio(0,0x444)&0x80000000UL)){int rok;uint32_t r=xr_rp_ok(&rok); /* 0xBB46B: the fetcher left paused in the ring */
  /* .514 (audit of .509): the position taken only from two reads that agree, inside the ring with 512 bytes after it, compared before any
   * sum (an all-ones read aligned to FFFFFFFC wrapped r + 512 to 1FC and passed: the first padding store went 0xFFEFFFFC past the
   * mapping); otherwise the fetcher is stopped and the engine reset before the fresh start writes the ring */
  if(!rok||r==0xFFFFFFFFUL||r<XR_GPU||r>XR_GPU+XR_BYTES-512UL){vx3dn_xr_stat[4]++;write_mmio(0,0x41C,0x00100000UL);write_mmio(0,0x420,0x680A0000UL);xr_reset_engine();if(fault)return 0;}
  else{uint32_t a=(r&~3UL)-XR_GPU;p=a;
   while(p&15){w[p/4]=0xCC000000UL;p+=4;}
   w[p/4]=0xFE020420UL;w[p/4+1]=0x41C;w[p/4+2]=0x00300000UL;w[p/4+3]=0xCC000000UL;p+=16;
   while(p&0xFFUL){w[p/4]=0xCCC00001UL;w[p/4+1]=0xDDD00001UL;p+=8;}
   xr_flush(a,p);pause=XR_GPU+p-0x10;
   f=VX_irq_save();
   write_mmio(0,0x41C,0x00100000UL);write_mmio(0,0x420,0x64000000UL|(pause&0xFFFFFFUL));write_mmio(0,0x420,0x65000000UL|(pause>>24)|0x200UL);
   VX_irq_restore(f);
   vx3dn_xr_stat[3]++;
   if(!fetch_idle(&st)){vx3dn_xr_stat[4]++;write_mmio(0,0x41C,0x00100000UL);write_mmio(0,0x420,0x680A0000UL);xr_reset_engine();if(fault)return 0;}}}
 w[0]=0xFE020420UL;w[1]=0x41C;w[2]=0x00300000UL;w[3]=0xCC000000UL;for(k=4;k<64;k+=2){w[k]=0xCCC00002UL;w[k+1]=0xDDD00002UL;}
 xr_flush(0,256);pause=XR_GPU+256UL-0x10;
 fx_rfenced=hda&&(hda->bpp==16||hda->bpp==32);fx_rkicks=0;fx_rreason=0;
 if(fx_rfenced){uint32_t a=vx_status.fb_linear+FX_FENCE_OFF;for(k=0;k<14;k++)fx_2d[k]=read_mmio(0,fx_2d_reg[k]); /* the 2D registers the fences change */
  if(hda->bpp==16)*(volatile uint16_t*)a=(uint16_t)fx_seq;else *(volatile uint32_t*)a=fx_seq&0xFFFFUL;publish();(void)*(volatile uint32_t*)a;}
 f=VX_irq_save();
 write_mmio(0,0x41C,0x00100000UL);write_mmio(0,0x420,0x680A0000UL);write_mmio(0,0x41C,0x00100000UL);write_mmio(0,0x420,0x02000000UL); /* XP's engine initialisation (0x110E86) */
 if(xr_variant&4)xr_vq(1);
 write_mmio(0,0x41C,0x00100000UL);
 write_mmio(0,0x420,0x60000000UL|((XR_GPU|1UL)&0xFFFFFFUL));write_mmio(0,0x420,0x61000000UL|(XR_GPU>>24));
 write_mmio(0,0x420,0x62000000UL|(XR_END&0xFFFFFFUL));write_mmio(0,0x420,0x63000000UL|(XR_END>>24));
 write_mmio(0,0x420,0x64000000UL|(pause&0xFFFFFFUL));write_mmio(0,0x420,0x65000000UL|(pause>>24));
 write_mmio(0,0x420,0x66FFFFF0UL);write_mmio(0,0x420,0x670000FFUL);write_mmio(0,0x420,0x680A0001UL);
 VX_irq_restore(f);
 xr_next=256;xr_pend=pause+0x10;xr_state=2;xr_ran=1;fx_ring=1;fx_2d_dirty=0;vx3dn_xr_stat[0]=3;vx3dn_xr_stat[2]++;
 VX3DN_ev(2,XR_GPU>>8);vx3dn_ring_stat[0]++;
 if(!xr_tested){ /* the first start: the fetcher must reach its pause in the ring (43C there); else GART fetches do not work here */
  uint32_t t0=Get_System_Time(),c=0,q=0,s=0;int ok=0;
  for(;;){int z=xr_quiet(&s);c=xr_rp();q=read_mmio(0,0x444);
   {int rok;c=xr_rp_ok(&rok);if(z>0&&rok&&c>=XR_GPU&&c<=XR_GPU+256UL){ok=1;break;}} /* .514 (audit): a stable position in the first block, where the published pause is (any position in the ring was taken) */
   if(z<0||(uint32_t)(Get_System_Time()-t0)>=100)break;}
  vx3dn_xr_stat[20]=s;vx3dn_xr_stat[21]=c;vx3dn_xr_stat[22]=q;vx3dn_xr_stat[24]=read_mmio(0,0x440);vx3dn_xr_stat[25]=read_mmio(0,0x45C);vx3dn_xr_stat[26]=read_mmio(0,0x464);xr_tested=1;
  if(xr_try<6){uint32_t *r=&vx3dn_xr_stat[30+5*xr_try];r[0]=s|(xr_variant<<28);r[1]=c;r[2]=q;r[3]=vx3dn_xr_stat[25];r[4]=vx3dn_xr_stat[26];vx3dn_xr_stat[61]=xr_try+1;}
  if(!ok){write_mmio(0,0x41C,0x00100000UL);write_mmio(0,0x420,0x680A0000UL);fx_ring=0;fx_rfenced=0;xr_state=1;
   if(s&RESET_IDLE_MASK)xr_reset_engine(); /* .853 (REVIEW_852B 43b): the reset's full mask (bit 2, the 2D engine, too) */
   if(xr_variant&4)xr_vq(0);
   fx_pend=0xFFFFFFFFUL;
   if(++xr_try<6&&!fault){xr_variant=xr_forms[xr_try];xr_table();if(!xr_srs()){xr_variant=0;vx3dn_xr_stat[60]=0xFF;xr_off(VX_XR_OFF_TLBFLUSH);return 0;}if(xr_variant&8)xr_claim(); /* v10.426 (review M08) */xr_tested=0;xr_ran=0;return xr_start();} /* the next form */
   xr_variant=0;xr_table();xr_srs();vx3dn_xr_stat[60]=0xFF;xr_off(VX_XR_OFF_NOPAUSE);return 0;}
  vx3dn_xr_stat[60]=xr_variant;}
 return 1;
}
/* fx_retire_x for XP's ring: the wait, no stop unless asked */
static int xr_retire(int reset,int stop) {
 uint32_t st=0,t;int idle;
 xr_lap=0; /* every group kicked is done (or the ring stops): nothing of the last lap is still read */
 if(!fx_inflight){if(stop)xr_stop();return 1;}
 fx_inflight=0;
 t=PT();idle=xr_wait(&st);LAT(&vx3dn_lat[2],PT()-t);XP_ADD(6,t);vx3dn_xr_prof[11]++;
 if(!idle){
  vx3dn_fetch_stat[3]++;last_status=st;fail_owner=fx_owner;fail_owner_set=1; /* .849 (22f): the group's sender */hang_note(st,fx_fly,fx_nfly);vx3dn_xr_stat[13]++;vx3dn_xr_stat[14]=xr_rp();vx3dn_xr_stat[15]=read_mmio(0,0x444);vx3dn_xr_stat[27]=read_mmio(0,0x440);vx3dn_xr_stat[28]=read_mmio(0,0x45C);vx3dn_xr_stat[29]=xr_pend;
  {int was=rec_ring_hung; /* .695: a late finish puts back the mark as it was (an earlier real hang keeps it) */
  fx_ring_hang(st);
  if(fx_rfenced&&fx_fence_read()==(fx_seq&0xFFFFUL)&&read_mmio(0,0x400)!=0xFFFFFFFFUL&&xr_quiet(&st)>0){ /* .849 (REVIEW_848C 16c): quiet too, as the normal wait (the fence alone let the 2D restore and a stop run under the fetcher's tail) */ /* .694 (review of .693): the work finished while the hang record sampled (up to
   * about 200 ms): a slow group, not a hang. The ring stays on; the record stays for VXD3DMON (vx3dn_xr_late counts these) */
   fx_ring_dead=0;rec_ring_hung=was;vx3dn_xr_late++;fail_owner=0;fail_owner_set=0; /* .849 (review): a late finish strikes nobody */
   if(fx_rfenced){fx_2d_restore();vx3dn_xr_prof[9]++;}
   if(stop)xr_stop();
   last_status=st;rec_good++;return 1;}}
  write_mmio(0,0x41C,0x00100000UL);write_mmio(0,0x420,0x680A0000UL);xr_state=1;fx_ring=0;
  if(reset){xr_reset_engine();if(!fault)fx_2d_back();}
  fx_rfenced=0;fx_2d_dirty=0;return 0;}
 rec_good++; /* .694: a group in flight finished (recover_once) */
 if(fx_rfenced){t=PT();fx_2d_restore();XP_ADD(7,t);vx3dn_xr_prof[9]++;}
 if(stop)xr_stop();
 last_status=st;return 1;
}
static int fx_retire_x(int reset,int stop);
static int fx_retire(int reset) {return fx_retire_x(reset,0);}
static int fx_retire_stop(int reset) {return fx_retire_x(reset,1);}
static int fx_retire_xb(int reset,int stop);
static int fx_retire_x(int reset,int stop) {return fx_retire_xb(reset,stop);} /* .694: the good retires are counted where the work is seen done (xr_retire, fx_retire_xb, a synchronous one-shot start) */
static int fx_retire_xb(int reset,int stop) { /* XP's ring: xr_retire; a one-shot group: idle, then the stop */
 uint32_t st=0,t;int idle;
 if(xr_state==2)return xr_retire(reset,stop); /* v10.402 */
 if(!fx_inflight)return 1;
 fx_inflight=0;
 t=PT();idle=fetch_idle(&st);LAT(&vx3dn_lat[2],PT()-t); /* v10.321 */
 write_mmio(0,0x41C,0x00100000UL);write_mmio(0,0x420,0x680A0000UL);
 if(!idle) {
  vx3dn_fetch_stat[3]++;last_status=st;fail_owner=fx_owner;fail_owner_set=1; /* .849 (22f): the group's sender */hang_note(st,fx_fly,fx_nfly); /* v10.291 */
  if(reset) {
   unsigned long f;unsigned char old,unlock;int ok;
   f=VX_irq_save();old=inp(0x3C4);unlock=sr(0x10);sw(0x10,(unsigned char)(unlock|1));outp(0x3C4,old);VX_irq_restore(f);
   ok=recover_once()&&engine_reset();
   f=VX_irq_save();old=inp(0x3C4);sw(0x10,unlock);outp(0x3C4,old);VX_irq_restore(f);
   if(ok){vx3dn_rec[0]++;vx3dn_forget();}else{vx3dn_rec[1]++;rec_fail();}
  }
  return 0;
 }
 last_status=st;rec_good++;return 1; /* .694: rec_good */
}
/* v10.232: and the state cache starts over: whoever asks may change memory the engine reads (a texture by Lock or Blt; the texture
 * cache is only known to be refreshed when the sampler state is written again) */
uint32_t vx3dn_rt_stat[4]; /* v10.418: retires of work in flight: [0] for a CPU access (VX3DN_busy: Lock, 2D, flip), [1] their time, [2] by a
 * submit outside the ring (a clear by the 2D engine), [3] their time (TSC / 256) */
/* v10.426 (review M12): a 3D draw still in flight is retired, the state cache kept (nothing in flight: nothing done); for the declined GDI
 * requests the display driver then draws with DIBENG */
/* v10.473: the retires for a CPU access by their caller (board, GTA3 v10.472: 5,430 in 5,257 frames, 2.2 ms each): vx3dn_rt_why, set by the
 * caller just before (0 when none did): 1 a DirectDraw blit (the 2D path's check, or one it declined), 2 a GDI or other 2D request, 3 a
 * Lock, Unlock or software blit (VX2D_access), 4 a flip, 5 VX2D_sync (an asynchronous blit completed: a flip's, a clear's, a query's), 6
 * the old 3D path or a mode change; read and cleared by every VX3DN_busy and VX3DN_retire_inflight. vx3dn_rt_cause[cause]: the retires and
 * their time (TSC / 256). TEXDBG BC CA reads causes 0-5's counts, CB their times. */
volatile uint32_t vx3dn_rt_why;uint32_t vx3dn_rt_cause[8][2];
static void rt_note(uint32_t t) {uint32_t w=vx3dn_rt_why<8?vx3dn_rt_why:0;vx3dn_rt_stat[0]++;vx3dn_rt_stat[1]+=(PT()-t+128)>>8;vx3dn_rt_cause[w][0]++;vx3dn_rt_cause[w][1]+=(PT()-t+128)>>8;}
void VX3DN_retire_inflight(void) {if(fx_inflight){uint32_t t=PT();VX3DN_ev(5,0);(void)fx_retire(1);rt_note(t);}vx3dn_rt_why=0;} /* .849 (22j): no answer (its one caller ignored it) */
int VX3DN_busy(void) {if(fx_inflight){uint32_t t=PT();VX3DN_ev(5,0);(void)fx_retire(1);rt_note(t);}vx3dn_rt_why=0;vx3dn_forget();return running||(fault&&!vx3dn_gave_up);} /* .694 (review of .693): an engine given up idle (rec_fail) is not busy: mode sets and the flip reset go on */
/* .575 (peer review of .572, finding 10): what VX3DN_busy answers when nothing is in flight, without its retire and without starting the
 * state cache over (VX2D_access's status query after VX3DN_poll: it touched no register) */
int VX3DN_stopped(void) {return running||(fault&&!vx3dn_gave_up);} /* .694: as VX3DN_busy */
/* .856 (REVIEW_853B 48a, LOCKFAST): VX2D_access's wait for a draw in flight before the CPU touches video memory: retired as VX3DN_busy
 * retires it, the state cache forgotten only when the retire failed (the reset), as VX3DN_poll; answers as VX3DN_busy */
static uint32_t fx_cpu_touch; /* .856: set by VX3DN_settle: the CPU may have written a texture the next packet's same state would not strobe */
int VX3DN_settle(void) {if(fx_inflight){uint32_t t=PT();VX3DN_ev(5,0);if(!fx_retire(1))vx3dn_forget();rt_note(t);}vx3dn_rt_why=0;fx_cpu_touch=1;return VX3DN_stopped();}
/* .862 (REVIEW_860F 67a): a read-only Lock's wait leaves the strobe flag alone (nothing written); a texture's writing Unlock sets it again
 * (a draw between the Lock and the Unlock, another thread's or program's, had used it up while the CPU was still writing) */
int VX3DN_settle_ro(void) {if(fx_inflight){uint32_t t=PT();VX3DN_ev(5,0);if(!fx_retire(1))vx3dn_forget();rt_note(t);}vx3dn_rt_why=0;return VX3DN_stopped();}
void VX3DN_touch(void) {fx_cpu_touch=1;}
/* (the CPU's write into a texture the next draw binds again: the state cache kept, the engine's texture cache is not: a packet the cache
 * finds the same state is sent as one whose textures changed, the strobe and the texture units, or the whole set-up where that form is
 * not taken; VX3DN_busy's forget did that by sending the whole state) */
void VX3DN_ring_stop(void) {cs_enter();(void)fx_retire_stop(1);cs_leave();} /* v10.391: before a mode set */
/* v10.285: the status query's look at a draw in flight: 1 while the engine still works on it (and for less than 100 ms since its start),
 * else it is retired as VX3DN_busy would (a hung one reset after its 100 ms) and 0; the state cache is left alone when nothing changed */
int VX3DN_poll(void) {
 uint32_t st;
 if(!fx_inflight) return 0;
 /* .849 (REVIEW_848C 16b): busy while the drawing units work, up to VX3DN_BUSY_MS (the 100 ms cut fell into a blocking retire) */
 if(xr_state==2){int q=xr_quiet(&st);const uint32_t el=(uint32_t)(xr_now()-fx_t0);if(q>=0&&!(q>0&&(!fx_rfenced||fx_fence_read()==(fx_seq&0xFFFFUL)))&&(el<100UL||(VX3DN_DRAWING(st)&&el<VX3DN_BUSY_MS)))return 1;} /* v10.402; v10.449: xr_now */
 else {const uint32_t el=(uint32_t)(xr_now()-fx_t0);
 st=read_mmio(0,0x400);
 if(st!=0xFFFFFFFFUL&&(st&0x101FF3UL)&&(el<100UL||(VX3DN_DRAWING(st)&&el<VX3DN_BUSY_MS))) return 1;}
 VX3DN_ev(6,0);if(!fx_retire(1)) vx3dn_forget();
 return 0;
}
/* v10.236: the triangles in a draw packet (a strip run of n vertices holds n - 2) */
/* .849 (REVIEW_848C 14a): the burst count read once (a caller's buffer raised between the check and the loop sent k past the packet in
 * ring 0); points and lines (ext.prim) are not triangles (22j); / 3 as a multiply (exact below 2^16 / 3 times 3: counts are 16 bits) */
#define DIV3(x) ((uint32_t)(((x)*0xAAABUL)>>17))
static uint32_t packet_triangles(const vx3dn_packet *p) {
 uint32_t k,t=0;const volatile vx3dn_packet *v=p;const uint32_t n=v->bursts.n;
 if(v->ext.prim)return 0;
 if(v->cb!=sizeof(*p)||!n||n>VX3DN_MAX_BURSTS){const uint32_t vc=v->vertex_count;return vc<0x10000UL?DIV3(vc):vc/3;}
 for(k=0;k<n;k++){const uint32_t w=v->bursts.b[k],c=w&0xFFFFUL,tp=w>>16;t+=tp==VX3DN_TOPO_STRIP?(c>=2?c-2:0):DIV3(c);} /* v10.470: an indexed run's count is indices */
 return t;
}
uint32_t vx3dn_reg_draws; /* v10.227: register-path draws since the VxD loaded (VXRING) */
static uint32_t q_before_draw(void);
static uint32_t q_before_clear(void);
extern volatile uint32_t vx_flip_old_front;void VX_flip_front_wait(uint32_t off); /* v10.384 (vx855_flip.c) */
/* .620: the wait for the vertical blank in the ring after a CPU flip on the VX900. Board (.619, VXRING vblank): a 2D block with register
 * 6C = 1 in a fetched stream holds the fetcher until the first display unit's blank begins (60 of 60 fills done at scan line 601 of a
 * 600-line mode, 0.02 to 16.5 ms after the start; 6C = 0, 00800000 and 00FC0000 do not hold; 6C = 2 never ends with the second unit
 * off). Since .616 the VX900 flips from the CPU, and the first colour draw on the old front then waited in the CPU for the flip to be
 * taken: 4.2 to 4.9 ms a frame in GTA3 (9.8 s of 120). That wait now goes into the ring: one such block in a group of its own, kicked
 * at once, once a flip (vbw_epoch); everything sent after it runs behind it, and the CPU goes on building. A packet sent by the
 * registers or a clear outside the ring retires the ring first, the block with it. Written the moment the draw would have waited, so
 * the fetcher reads it within microseconds: a block read after the blank it was meant for would hold for a whole frame.
 * Only while the ring runs and the picture is the first unit's (VX_flip_word_ok: a CPU flip pending, not a panel on the second unit
 * alone); otherwise the CPU waits as before. vx3dn_vbw: [0] packets that did not wait in the CPU, [1] blocks kicked, [2] not queued
 * (the CPU waited), [3] the last reason (1 ring not running, 2 engine busy, 3 clocks off, 4 no room, 5 kick). */
extern volatile uint32_t vx_flip_epoch;int VX_flip_word_ok(void);
static uint32_t vbw_epoch=0xFFFFFFFFUL;uint32_t vx3dn_vbw[4];
static int vbw_queue(void);
uint32_t vx3dn_ss_worst[8][8],vx3dn_ss_count; /* v10.393: VX3DN_submit calls of 10 ms and more, the 8 longest: whole, critical-section wait,
 * engine wait (TSC / 256), op | clear flags << 8, triangles, thread run ms, wall ms, target offset */
static uint32_t submit_x(const vx3dn_packet *p,uint32_t *cons);
static uint32_t packet_triangles(const vx3dn_packet *p);
extern uint32_t sv_wait_pub;
/* v10.470 (ACCEL_D3D_INDEXED): the vertex area of indexed packets: VX3DN_VA_SLOTS slots of one packet's vertices (192 x 40 bytes) in video
 * memory below the page table block (vxd_main.c reserves it: vx3dn_va_off, 0 = none, every indexed packet expanded inline). The slots are
 * taken in turn; each keeps the group that read it: in XP's ring the fence sequence its group will be kicked with (fx_seq + 1), else the
 * one-shot group's number. A slot is given again only once that group is done: nothing in flight, the ring's fence past it, or another
 * one-shot group started since (one-shot groups run one at a time); the group being built never gets its own slot back. Without a free
 * slot the packet is drawn by its indices expanded inline (the emitter), never waited for. vx3dn_va_stat: [0] slots given, [1] refused
 * (still read by a group in flight), [2] refused (the group being built), [3] the slots. */
#define VX3DN_VA_SLOT 7680UL
#define VX3DN_VA_SLOTS 136UL
uint32_t vx3dn_va_off,vx3dn_va_stat[4],vx3dn_va_nslots=VX3DN_VA_SLOTS; /* (the slots used: the linked checks lower it) */static uint32_t va_tag[VX3DN_VA_SLOTS],va_next,va_gid=1,va_started;
extern uint32_t (*vx3dn_varena)(uint32_t);extern void (*vx3dn_vwrite)(uint32_t,const uint32_t *,uint32_t);
extern void (*vx3dn_write_n)(const uint32_t *w,uint32_t n);
#define VA_RING 0x80000000UL
/* .529: an indexed packet of more than 192 vertices takes two slots side by side (384 x 40 bytes); both must be free, the run of slots
 * starts again at slot 0 when it would pass the last */
static uint32_t va_seq[VX3DN_VA_SLOTS]; /* .726 (outside review of .723): each slot's whole ring sequence beside its 16-bit tag */
/* .849 (REVIEW_848C 22g): the age test first, and a ring tag equal to the group being built only with its whole sequence (cur holds 16
 * bits: a slot last used a multiple of 65,536 kicks ago was refused as the current group's); 22r: the fence read once an allocation (fr,
 * 0xFFFFFFFF when there is none to read): an older value only refuses a slot that just finished */
static uint32_t va_busy(uint32_t t,uint32_t cur,uint32_t k,uint32_t fr) { /* 1 refused for the group being built, 2 for a group in flight, else 0 */
 if(!t||!cur)return 0;
 if((t&VA_RING)&&(int32_t)(fx_seq+1-va_seq[k])>0x4000)return 0; /* .726: more than 16,384 kicks old: done */
 if(t==cur&&(!(t&VA_RING)||va_seq[k]==fx_seq+1))return 1;
 if(fx_inflight){
  if(t&VA_RING){if(fx_gring==2&&!(fr!=0xFFFFFFFFUL&&(int16_t)(uint16_t)(fr-(t&0xFFFFUL))>=0))return 2;}
  else if(fx_gring!=2&&t==va_started)return 2;}
 return 0;
}
static int va_pre; /* .873: va_prealloc running */
/* (.900L's S237, va_filled's index kept from va_alloc: dumped .900M, T900L two rows slower and none faster) */
static uint32_t va_alloc(uint32_t bytes) {
 uint32_t k=va_next,cur,m,j,b,fr;
 if(!vx3dn_va_off||!bytes||bytes>3UL*VX3DN_VA_SLOT)return 0xFFFFFFFFUL;
 m=1+(bytes>VX3DN_VA_SLOT)+(bytes>2UL*VX3DN_VA_SLOT); /* .849 (24g): no DIV for an answer of 1 to 3 (.559: three slots at most) */
 if(!vx3dn_va_nslots||vx3dn_va_nslots>VX3DN_VA_SLOTS)vx3dn_va_nslots=VX3DN_VA_SLOTS;vx3dn_va_stat[3]=vx3dn_va_nslots;
 if(m>vx3dn_va_nslots)return 0xFFFFFFFFUL;
 if(k+m>vx3dn_va_nslots)k=va_next=0;
 /* the register path (no capture: vx3dn_write_n unset) draws synchronously after every group was retired: every slot is free and this one
  * is done when the draw returns */
 cur=!vx3dn_write_n&&!va_pre?0:fx_gring==2?VA_RING|((fx_seq+1)&0xFFFFUL):(va_gid&0x7FFFFFFFUL); /* .873 (SPD873): validate_x's slot (va_pre) is checked as the group being built would check it (the capture is not on yet there: cur 0 took every slot as free, those in flight too) */
 fr=fx_inflight&&fx_gring==2&&fx_rfenced?fx_fence_read():0xFFFFFFFFUL;
 for(j=0;j<m;j++)if((b=va_busy(va_tag[k+j],cur,k+j,fr))!=0){if(!va_pre)vx3dn_va_stat[b==1?2:1]++;return 0xFFFFFFFFUL;} /* .873: validate_x's try not counted (the emitter tries again and counts it: SPD873's own [1] counts these) */
 for(j=0;j<m;j++){va_tag[k+j]=cur;va_seq[k+j]=fx_seq+1;}
 va_next=k+m>=vx3dn_va_nslots?0:k+m;vx3dn_va_stat[0]++;
 return vx3dn_va_off+k*VX3DN_VA_SLOT;
}
static void va_write(uint32_t off,const uint32_t *w,uint32_t n) {
 uint32_t bytes=n*4;if(!vx_status.fb_linear||off>vx_status.fb_bytes||bytes>vx_status.fb_bytes-off)return;
 vx_movsd((void*)(vx_status.fb_linear+off),w,n);
 if(!vx3dn_write_n)publish(); /* .849 (REVIEW_848C 22l): the register path programs the fetch at once: the written vertices drained first */
}
/* .873 (SPD873, S43): validate_x's direct fill. va_ptr: the slot's address in the frame buffer's linear mapping (0 outside it); va_filled:
 * the emitter drawing from a slot validate_x filled: tagged again as va_alloc tags a slot now (a group may have been opened or ended
 * since validate_x took it) and, on the register path, the written vertices drained, as va_write does */
static uint32_t *va_ptr(uint32_t off,uint32_t bytes) {if(!vx_status.fb_linear||off>vx_status.fb_bytes||bytes>vx_status.fb_bytes-off)return 0;return (uint32_t*)(vx_status.fb_linear+off);}
static void va_filled(uint32_t off,uint32_t bytes) {uint32_t k,m,j,cur;
 if(vx3dn_va_off&&off>=vx3dn_va_off&&bytes&&bytes<=3UL*VX3DN_VA_SLOT){const uint32_t x=off-vx3dn_va_off;
  k=x/VX3DN_VA_SLOT; /* .883: S72 dumped */m=1+(bytes>VX3DN_VA_SLOT)+(bytes>2UL*VX3DN_VA_SLOT);
  cur=!vx3dn_write_n?0:fx_gring==2?VA_RING|((fx_seq+1)&0xFFFFUL):(va_gid&0x7FFFFFFFUL);
  for(j=0;j<m&&k+j<VX3DN_VA_SLOTS;j++){va_tag[k+j]=cur;va_seq[k+j]=fx_seq+1;}}
 if(!vx3dn_write_n)publish();}
static uint32_t va_prealloc(uint32_t bytes) {uint32_t r;va_pre=1;r=va_alloc(bytes);va_pre=0;return r;}
/* .878 (SPD878, RESPONSE_878 94f): the HAL's slots (vx3dn_hs_off, VX3DN_HS_SLOTS of VX3DN_HS_SLOT bytes): a slot a packet draws from is
 * tagged with its group as va_filled tags the VxD's own (hs_done, through vx3dn_hdone); VX3DN_hs_busy gives the HAL, at the end of each
 * VX_IOCTL_3DN_SUBMITN, bit k set for a slot still read by a group in flight or the group being built (va_busy's test). The HAL takes
 * the slots in turn and only one not set: no slot is written while the engine may read it. vx3dn_hs_stat: [0] slot packets drawn,
 * [1] masks given, [2] slots busy in the last mask */
extern uint32_t vx3dn_hs_off,vx3dn_chip900; /* (vx_native3d_hw.c) */
static uint32_t hs_tag[VX3DN_HS_SLOTS],hs_seq[VX3DN_HS_SLOTS];uint32_t vx3dn_hs_stat[3];
static void hs_done(uint32_t k) {
 if(k>=VX3DN_HS_SLOTS)return;
 hs_tag[k]=!vx3dn_write_n?0:fx_gring==2?VA_RING|((fx_seq+1)&0xFFFFUL):(va_gid&0x7FFFFFFFUL);hs_seq[k]=fx_seq+1;vx3dn_hs_stat[0]++;
 if(!vx3dn_write_n)publish();}
static uint32_t hs_busy1(uint32_t t,uint32_t sq,uint32_t cur,uint32_t fr) { /* va_busy's test on a HAL slot's tag and sequence */
 if(!t)return 0;
 if((t&VA_RING)&&(int32_t)(fx_seq+1-sq)>0x4000)return 0;
 if(cur&&t==cur&&(!(t&VA_RING)||sq==fx_seq+1))return 1;
 if(fx_inflight){
  if(t&VA_RING){if(fx_gring==2&&!(fr!=0xFFFFFFFFUL&&(int16_t)(uint16_t)(fr-(t&0xFFFFUL))>=0))return 2;}
  else if(fx_gring!=2&&t==va_started)return 2;}
 return 0;
}
void VX3DN_hs_busy(uint32_t *m) {
 uint32_t k,cur,fr,n=0,t[2];
 m[0]=m[1]=0xFFFFFFFFUL;if(!vx3dn_hs_off||vx3dn_chip900)return;
 /* .881 (CRITIQUE_R12_880 R10-147): worked out under the engine lock (a submit from another process moved fx_seq / fx_inflight midway and
  * a slot still being read came back free); the caller's buffer written after (the call runs outside vx_lock) */
 t[0]=t[1]=0;cs_enter();
 if(!vx3dn_hs_off){cs_leave();return;} /* .900L (R18_900K M03 B14): tested again under the lock (a mode set between the test above and here gave the slots up): every slot busy, as above */
 cur=fx_gring==2?VA_RING|((fx_seq+1)&0xFFFFUL):(va_gid&0x7FFFFFFFUL); /* (as va_prealloc: the group being built, whether a packet is in the emitter or not) */
 fr=fx_inflight&&fx_gring==2&&fx_rfenced?fx_fence_read():0xFFFFFFFFUL;
 for(k=0;k<VX3DN_HS_SLOTS;k++) /* (.885's S109: T887 a loss, gone .888) */if(hs_busy1(hs_tag[k],hs_seq[k],cur,fr)){t[k>>5]|=1UL<<(k&31);n++;}
 vx3dn_hs_stat[1]++;vx3dn_hs_stat[2]=n;cs_leave();
 m[0]=t[0];m[1]=t[1];
}
static void va_hooks(void) {if(!vx3dn_varena){extern uint32_t *(*vx3dn_vptr)(uint32_t,uint32_t);extern void (*vx3dn_vdone)(uint32_t,uint32_t);extern uint32_t (*vx3dn_vpre)(uint32_t);vx3dn_vwrite=va_write;vx3dn_vptr=va_ptr;vx3dn_vdone=va_filled;vx3dn_vpre=va_prealloc;{extern void (*vx3dn_hdone)(uint32_t);vx3dn_hdone=hs_done;}vx3dn_varena=va_alloc;}} /* .880 (R10-119): the hooks first, vx3dn_varena (the emitter's test that they are there) last */
/* .816 (review): packets in a process's own memory (below 2 GB: the OpenGL ICD's queue and contexts; the HAL's are in its locked shared
 * image) brought in, a read a page, before the lock: a page-in under cs_enter / vx_lock waits for the system critical section, which GDI
 * and the mode set take before vx_lock (AB-BA). The copy under the lock follows at once. */
/* .849 (REVIEW_848C 14f): skipped only for a range inside the HAL's locked one (VX_lock_covers); a shared-arena packet outside it (a lock
 * refused, or not asked) is touched as any other, below the system arena (0xC0000000) */
extern int VX_lock_covers(uint32_t a,uint32_t n);
/* .900L (R18_900K M03 B1, S235; fixed on .900M): touched pages can go out again before the copy under the lock (memory pressure): with
 * S235 the range is locked for the call (one _LinPageLock of its pages, with no lock held: it may wait for a page) and let go by
 * untouch_user once the call is done; a refused lock falls back to the touch. Returns the pages locked (*pg the first), 0 if none */
static int user_range(const void *p,uint32_t bytes) {return p&&bytes&&(uint32_t)p<0xC0000000UL&&bytes<=0xC0000000UL-(uint32_t)p;} /* .900L (M03 B2): a program's memory (below the system arena), not null, no wrap */
static uint32_t touch_user(const void *p,uint32_t bytes,uint32_t *pg) {
 const volatile unsigned char *b=(const volatile unsigned char *)p;uint32_t o;unsigned char x=0;
 *pg=0;
 if(!p||!bytes||(uint32_t)p>=0xC0000000UL||bytes>0xC0000000UL-(uint32_t)p)return 0;
 if((uint32_t)p>=0x80000000UL&&VX_lock_covers((uint32_t)p,bytes))return 0;
 {const uint32_t a=(uint32_t)p,first=a>>12,np=((a+bytes-1UL)>>12)-first+1UL; /* .900L (S235, M03 B1): fixed on .900M (a fix: T900L -0.67% on pitlane within a 0.56% spread) */
  if(np<=512UL&&_LinPageLock(first,np,0)){*pg=first;return np;} /* (a batch is at most 32 packets: 257 pages) */
  }
 for(o=0;o<bytes;o+=4096U)x^=b[o];x^=b[bytes-1];(void)x;
 return 0;
}
static void untouch_user(uint32_t pg,uint32_t np) {if(np)_LinPageUnLock(pg,np,0);}
static uint32_t submit_c(const vx3dn_packet *p,uint32_t *cons);
uint32_t VX3DN_submit(const vx3dn_packet *p) {return submit_c(p,0);}
static uint32_t submit_c(const vx3dn_packet *p,uint32_t *cons) { /* .871 (R9-30): VX3DN_submit, with whether the packet was used */
 uint32_t t=VX_tsc(),c0=cs_wt,w0,rc,d,k,lo=0,ppg,pnp;uint32_t m0=xr_now(); /* .849 (24c): no thread run time (the fast clock is the only clock). .820 (S1): the thread only for its run time (not with the fast clock) */
 if(!user_range(p,sizeof(*p))){if(cons)*cons=0;return VX3DN_BAD_PACKET;} /* .900L (R18_900K M03 B2): a packet outside a program's memory refused before anything reads it (touch_user's own test answered nothing, and the submit read it anyway) */
 pnp=touch_user(p,sizeof(*p),&ppg); /* v10.449: no thread time with FASTCLOCK (another timer-chip read) */
 if(GB_BENCHED_ME()){untouch_user(ppg,pnp);vx3dn_giveup_guard[4]++;if(cons)*cons=0;return VX3DN_LOST;} /* .831B: a benched program's draws refused, as under a give-up */
 /* .900L (R18_900K M02ge B3): no unlocked VX3DN_note3d here: info_x notes the program under the lock on every path that sends */
 /* .900L (R18_900K M03 B15): the slow-call record's words from the packet as it came, read before the call (not after: the program can
  * change its packet meanwhile); the pages touched or locked above */
 {const volatile vx3dn_packet *pv=(const volatile vx3dn_packet *)p;const uint32_t op0=p?pv->op:0xFFUL,opcf=p?(op0|(pv->clear_flags&0xFFFFFFUL)<<8):0,tri=p&&op0==VX3DN_DRAW?packet_triangles(p):0,toff=p?pv->target.offset:0;
 VX3DN_ev(7,op0);w0=sv_wait_pub;va_hooks(); /* v10.470 */
 rc=submit_x(p,cons);d=(VX_tsc()-t)>>8;
 if((uint32_t)(xr_now()-m0)>=10UL){ /* .900L (R18_900K N02 B9): 10 ms by the millisecond clock (39,062 x 256 cycles is 10 ms only at 1 GHz: 8.3 ms on the 1.2 GHz Nano) */ /* .892 (CRITIQUE_R16B_890 R10-342): the caller's packet read before vx_lock (its pages may have gone out during a 10 ms call: a page-in under vx_lock can deadlock against a GDI call or mode set holding the system critical section) */
  cs_enter();vx3dn_ss_count++;for(k=1;k<8;k++)if(vx3dn_ss_worst[k][0]<vx3dn_ss_worst[lo][0])lo=k; /* .885 (R10-224f): the worst list under cs_enter (two threads updated it at once) */
  if(d>vx3dn_ss_worst[lo][0]){vx3dn_ss_worst[lo][0]=d;vx3dn_ss_worst[lo][1]=cs_wt-c0;vx3dn_ss_worst[lo][2]=sv_wait_pub-w0;
   vx3dn_ss_worst[lo][3]=opcf;vx3dn_ss_worst[lo][4]=tri;
   vx3dn_ss_worst[lo][5]=0xFFFFFFFFUL;vx3dn_ss_worst[lo][6]=xr_now()-m0;vx3dn_ss_worst[lo][7]=toff;}cs_leave();}}
 untouch_user(ppg,pnp); /* .900L (S235) */
 return rc;
}
/* v10.416 (board, GTA3 v10.414: 185 single submits of 14.6 ms each were depth-only clears of the back buffer waiting for the flip away
 * from it; 315 waits, 2902 ms in a session): ACCEL_D3D_FRONTZ (default 1): only a packet that writes the target's colour waits for the old
 * front to leave the screen; a depth/stencil-only clear, or a draw with no colour channel written, goes at once (it touches the depth
 * surface, the stencil plane and Coarse Z storage, never the shown pixels). 0 = every packet on the old front waits, as v10.384-v10.415. */
uint32_t vx3dn_frontz_n; /* waits not taken */
uint32_t vx3dn_fw_busy[2]; /* .900L: BUSY answered for a front wait found only under the lock: [0] single submits, [1] batches */
/* .900L (R18_900K M02ge B2, M03 B3, N01 B1, N02 B3): front_wait_off: the old front's offset the packet must wait for (FW_NONE: none). The
 * caller's packet read once (the decision and the wait on the same target: a second thread could change it between them); a packet that
 * will be refused (its size, or a generation from before the mode set: STALE) waits for nothing. st: counted (0: the check again under
 * the engine lock, submit_impl and batch_impl, after which a flip made meanwhile on that target, or a packet changed since, answers BUSY:
 * nothing was sent, the program sends it again and the wait is taken then, outside the lock) */
#define FW_NONE 0xFFFFFFFFUL
static uint32_t front_wait_off(const vx3dn_packet *p,int st) {
 const volatile vx3dn_packet *v=(const volatile vx3dn_packet *)p;
 const uint32_t cb=v->cb,gen=v->generation,op=v->op,toff=v->target.offset,cf=v->clear_flags,wm=v->write_mask,of=vx_flip_old_front;
 if(cb!=sizeof(vx3dn_packet)||gen!=vx_status.set_successes)return FW_NONE;
 if(of==0xFFFFFFFFUL||toff!=of)return FW_NONE;
 if((op==VX3DN_CLEAR?!(cf&VX3DN_CLEAR_TARGET):(op==VX3DN_DRAW&&!(wm&15UL)))){if(st)vx3dn_frontz_n++;return FW_NONE;}
 {extern int vx_flip_ring_pend;extern uint32_t vx3dn_fr_stat[8]; /* v10.417: after a ring flip a fetched draw runs after the flip in the ring */
  if(vx_flip_ring_pend&&(op==VX3DN_DRAW||op==VX3DN_CLEAR)&&xr_state==2&&vx3dn_fetch&&vx3dn_cmd_off&&!fault){if(st)vx3dn_fr_stat[6]++;return FW_NONE;}}
 /* v10.418: a clear too: in the ring it runs after the flip; a clear that is not is done after a retire of the ring (the flip with it) */
 if(vx3dn_chip900&&(op==VX3DN_DRAW||op==VX3DN_CLEAR)&&VX_flip_word_ok()){ /* .620 */
  if(vx_flip_old_front==0xFFFFFFFFUL)return FW_NONE; /* taken meanwhile (VX_flip_word_ok looks) */
  {int q;cs_enter();q=vbw_epoch==vx_flip_epoch||vbw_queue();if(q){vbw_epoch=vx_flip_epoch;if(st)vx3dn_vbw[0]++;}cs_leave();if(q)return FW_NONE;}} /* .849 (16 small): tested and set under the engine lock (two threads queued two blank waits) */
 return toff;
}
/* .527: the last packet refused as BAD_PACKET, for the HAL's event log on both paths (it had the VxD's reason only for single submits,
 * and not even there which check refused) and for VXD3DMON: TEXDBG BC EC reads [0]-[5], ED [6]-[11], EE clears. [0] refusals counted;
 * [1] path << 24 (1 single submit, 2 batch) | where: 1 << 16 | the source line in vx_native3d_hw.c (vx3dn_bad_line: the validation or
 * the emitter), or 2 << 16 | the line in this file; [2] the packet's index in the batch, [3] the batch's packets; [4] op << 24 | texture
 * on << 20 | texture format << 12 | depth format << 4 | target format; [5] vertex count | pre.on << 16 | bursts << 20 | validated by its
 * geometry alone (state deltas, .524) << 31; [6] the state ranges the HAL marked the same (cp_same); [7] the target's offset, [8] its
 * width << 16 | height, [9] the texture's offset, [10] [11] the first vertex's x and y words. Written only on a refusal. */
uint32_t vx3dn_bad[12];extern uint32_t vx3dn_bad_line;static uint32_t bad_vline;
static void bad_note(uint32_t path,uint32_t k,uint32_t n,const vx3dn_packet *q,uint32_t geo) {
 const uint32_t *w;
 vx3dn_bad[0]++;vx3dn_bad[1]=path<<24|(bad_vline?0x20000UL|(bad_vline&0xFFFFUL):0x10000UL|(vx3dn_bad_line&0xFFFFUL));vx3dn_bad[2]=k;vx3dn_bad[3]=n;
 if(!q){uint32_t j;for(j=4;j<12;j++)vx3dn_bad[j]=0;return;}
 vx3dn_bad[4]=q->op<<24|(q->tex.enable?1UL:0)<<20|(q->tex.surface.format&255)<<12|(q->depth.format&255)<<4|(q->target.format&15);
 vx3dn_bad[5]=(q->vertex_count&0xFFFFUL)|(q->pre.on&15)<<16|(q->bursts.n&255)<<20|(geo?0x80000000UL:0);
 vx3dn_bad[6]=cp_same;vx3dn_bad[7]=q->target.offset;vx3dn_bad[8]=q->target.width<<16|(q->target.height&0xFFFFUL);
 vx3dn_bad[9]=q->tex.enable?q->tex.surface.offset:0;
 w=q==vx3dn_vsrc_pkt&&vx3dn_vsrc?vx3dn_vsrc:q->pre.w; /* the words the validation tested (v10.449: the caller's, copied by the emitter) */
 if(!q->vertex_count){vx3dn_bad[10]=vx3dn_bad[11]=0;} /* .849 (14h): no vertex: 0 (the previous packet's words were shown) */
 else if(q->pre.on==VX3DN_PRE_SLOT&&w==q->pre.w){vx3dn_bad[10]=w[0];vx3dn_bad[11]=0;} /* .881 (CRITIQUE_R12_880 R10-155): a slot packet copies pre.w[0] only (the slot) */
 else if(q->pre.on==3UL||q->pre.on>VX3DN_PRE_SLOT){vx3dn_bad[10]=vx3dn_bad[11]=0;} /* (.881: neither word copied for these forms) */
 else if(q->pre.on){vx3dn_bad[10]=w[0];vx3dn_bad[11]=w[1];}else{vx3dn_bad[10]=q->vertices[0].x;vx3dn_bad[11]=q->vertices[0].y;}
}
static uint32_t submit_x(const vx3dn_packet *p,uint32_t *cons) {
 uint32_t t0,rc;const uint32_t wo=p?front_wait_off(p,1):FW_NONE,op0=p?((const volatile vx3dn_packet*)p)->op:0; /* .900L (R18_900K M02ge B1): the op for the counts read once, before the call (not the caller's packet after it) */
 if(wo!=FW_NONE)VX_flip_front_wait(wo); /* v10.384: the old front still shown; v10.416: only for colour */
 /* .849 (REVIEW_848C 16e, 24a): the query step is taken inside submit_impl's lock, with the draw it is for */ /* v10.456 (XP RE, finding B): a clear is never counted into an occlusion query */
 t0=PT();rc=submit_impl(p,cons,wo); /* .900L: wo, the target waited for */
 LAT(&vx3dn_lat[3],PT()-t0); /* v10.321 */
 {const uint32_t dt=vx_prof?(PT()-t0+128)>>8:0;const unsigned long f=VX_irq_save(); /* .900L (M02ge B1): the counts added whole (two threads count here) */
  if(p&&op0==VX3DN_DRAW){vx3dn_prof[0]++;vx3dn_prof[1]+=dt;}else if(p&&op0==VX3DN_CLEAR){vx3dn_prof[5]++;vx3dn_prof[6]+=dt;}VX_irq_restore(f);} /* .849 (22o) */
 return rc;
}
/* v10.232: vx3dn_sub_stat: TSC cycles / 256 of draw submits in their parts: entry checks, copy, validation and mapping; the sequencer
 * open and clock check; the draw (fetch or registers); the close (TEXDBG 0xAC reads, 0xAD reads and clears) */
/* .849 (REVIEW_848C 22k): a reset made by the 2D side (vx855_2d.c reset(), SR4E bit 2) is not told to the 3D side: the state is forgotten
 * when the reset count has moved since the last submit (one compare a call) */
static uint32_t ep_seen;
static void epoch_check(void) {const uint32_t e=vx2d_reset_epoch;if(e!=ep_seen){ep_seen=e;vx3dn_forget();}}
uint32_t vx3dn_sub_stat[4]; /* .849 (REVIEW_848C 22j): sub_t is each call's own (one static array was overwritten by a second thread's entry before its cs_enter) */
static uint32_t ring_clear(const vx3dn_packet *p);
extern uint32_t vx3dn_seq_stat[3]; /* .823: counted by the single submit too (defined with the batch, below) */
extern uint32_t vx3dn_stage; /* (vx_native3d_hw.c) */
/* .900L (R18_900K N01 B7): the four phases' times added with interrupts off (added after the lock goes, two threads' adds could lose one) */
static void sub_stat_add(const uint32_t *st,uint32_t t) {const unsigned long f=VX_irq_save();
 vx3dn_sub_stat[0]+=(st[1]-st[0]+128)>>8;vx3dn_sub_stat[1]+=(st[2]-st[1]+128)>>8;vx3dn_sub_stat[2]+=(st[3]-st[2]+128)>>8;vx3dn_sub_stat[3]+=(t-st[3]+128)>>8;VX_irq_restore(f);}
static uint32_t submit_impl(const vx3dn_packet *p,uint32_t *cons,uint32_t wo) { /* .871 (CRITIQUE_R9_868_B R9-30): cons, whether the packet was used (a recovery
 * after the engine started its primitives, stage 3 and up, as batch_impl's rule); a recovery before that is to be sent again */
 vx3dn_info i;vx3dn_io io;uint32_t rc,base,sub_t[4];unsigned long f;unsigned char old,unlock,a,b,locked;
 int excluded=0,opened=0,again=0; /* .873 (R10-24): again, it is sent once more after the reset (.875: from either path, regp gone) */
 if(cons)*cons=1;
 sub_t[0]=PT();sub_t[1]=sub_t[2]=sub_t[3]=0;
 xr_prealloc(); /* .713: before the engine lock */
 cs_enter();epoch_check();if(VX_setmode_busy()){cs_leave();return VX3DN_BUSY;} /* .888 (CRITIQUE_R14D_886 R10-267b): a mode set is running: busy (the program retries) */
 if(GB_BENCHED_ME()){vx3dn_giveup_guard[4]++;cs_leave();return VX3DN_LOST;} /* .871 (CRITIQUE_R9_868_B R9-29): again under the lock (a program
  * given its last strike while this call waited for it went in unbenched); one load when nothing is benched */
 /* .849 (REVIEW_848C 14e): copied once, under the lock, and every op decision taken from the copy: a second thread could turn the
  * caller's CLEAR into a DRAW between the decision and the copy, the copy was then validated as a draw (the depth surface unchecked)
  * and the clear paths filled through it: an arbitrary write by the 2D engine or the CPU */
 if(p){copy_packet(&request_copy,p);p=&request_copy;
  {const uint32_t need=front_wait_off(p,0);if(need!=FW_NONE&&need!=wo){vx3dn_fw_busy[0]++;last_result=VX3DN_BUSY|1UL<<8|4UL<<16;cs_leave();return VX3DN_BUSY;}}} /* .900L (M03 B3, N01 B1): the copy's own wait, under the lock (flips are made under it): one not taken outside answers BUSY */
 /* .849 (REVIEW_848C 16e, 24a): the occlusion count put aside or taken back under the same hold of the engine lock as the draw it is for
  * (cs is recursive): between two holds another program's draw could put the count aside, and the owner's draw went uncounted. A clear
  * is never counted (v10.456) */
 if(p&&q_owner){const uint32_t qr=(p->op==VX3DN_CLEAR||(p->op==VX3DN_DRAW&&(p->clear_flags&VX3DN_DRAW_CLEAR)))?q_before_clear():q_before_draw();if(qr){if(cons&&qr==VX3DN_RECOVERED)*cons=0;cs_leave();return qr;}} /* .871 (review of .871 #1): a recovery in the query step: nothing of this packet was sent (R9-30) */
 if(p&&p->op==VX3DN_CLEAR){uint32_t r=ring_clear(p);if(r!=0xFFFFFFFFUL){cs_leave();return r;}} /* v10.418 */
 if(!(p&&p->op==VX3DN_DRAW&&vx3dn_fetch&&vx3dn_cmd_off)){uint32_t t=PT();if(fx_inflight){(void)fx_retire(1);vx3dn_rt_stat[2]++;vx3dn_rt_stat[3]+=(PT()-t+128)>>8;}else(void)fx_retire(1);} /* v10.231: a fetched draw retires the one before at its start */
 /* VX3D_busy includes this module (VX3DN_busy, which would retire the draw in flight). Check before setting our own latch. */
 {int b3=VX3D_lab_busy()||(int)fault,b2=b3?0:VX2D_busy();
  if(b3||b2) {rc=(fault||VX2D_lost())?VX3DN_LOST:VX3DN_BUSY;if(rc==VX3DN_BUSY)last_result=VX3DN_BUSY|1UL<<8|(b3?1UL:2UL)<<16;cs_leave();return rc;}}
 epoch_check(); /* .855 (REVIEW_853B 47e): VX2D_busy can itself reset the engine (a pending async blit timed out): the state cache forgotten after it too */
 if(p&&p->op==VX3DN_CLEAR&&vx3dn_clear2d) {
  uint32_t k,kk,r2,did=0,zdone=0;int async;info_x(&i,1); /* (p is the copy: .849 14e) */
  rc=vx3dn_validate(p,&i);if(rc){if(rc==VX3DN_BAD_PACKET)bad_note(1,0,1,p,0);last_result=rc;cs_leave();return rc;} /* .849 (14h): the clear's refusal noted too */
  if(p->clip.right>p->clip.left&&p->clip.bottom>p->clip.top) for(kk=0;kk<2;kk++) {
   uint32_t bits,cv,cm;
   k=kk?0:1; /* v10.282: the depth first, the target last */
   bits=k?(VX3DN_CLEAR_Z|VX3DN_CLEAR_STENCIL):VX3DN_CLEAR_TARGET;
   if(!(request_copy.clear_flags&bits))continue;
   if(k)vx3dn_depth_word(p,&cv,&cm);else{cv=p->target.format==VX3DN_RGB565?rgb565(p->clear_color):p->clear_color;cm=0xFFFFFFFFUL;}
   /* v10.282: the target's fill may be left running when nothing comes after it (the depth done by the 2D engine or not asked, no plane) */
   async=!k&&vx3dn_clear_async&&p->target.offset&&!zdone&&!(request_copy.clear_flags&(VX3DN_CLEAR_Z|VX3DN_CLEAR_STENCIL));
   r2=cm?fill2d(p,k?&p->depth:&p->target,cv,cm,async):VX2D_DONE;
   if(r2==VX2D_DONE){if(k&&(request_copy.clear_flags&VX3DN_CLEAR_STENCIL))zdone=1;
    request_copy.clear_flags&=~bits;vx3dn_clear2d_done++;did=1;}
   else if(r2==VX2D_FAILED){vx3dn_forget();last_result=VX3DN_RECOVERED;cs_leave();return VX3DN_RECOVERED;} /* .849 (17c): the reset's registers forgotten */ /* .818 (findings F2): the 2D side has reset itself: the clear is dropped (the command fired: never replay it), nothing latched */
   else if(r2!=VX2D_SKIP){rec_refused=1;rec_fail();last_result=VX3DN_LOST;cs_leave();return VX3DN_LOST;} /* .818 (F2): lost: a give-up with an owner (rec_fail), which a later program lifts; fault was set with no give-up, so nothing ever cleared it (no 3D, every mode set refused, until a restart) */
  }
  /* v10.248: a stencil clear of the whole surface fills the plane with the 2D engine too (XP clears it with an 8bpp fill, T52), as a
   * 32bpp surface of pitch / 4 pixels by the rows rounded to 8: the tiling does not matter when every byte gets the value. A partial
   * clear is CPU writes over the tiles (vx3dn_plane_clear). */
  if(zdone&&p->depth.format==VX3DN_D24S8&&p->clip.left<=0&&p->clip.top<=0&&(uint32_t)p->clip.right>=p->depth.width&&(uint32_t)p->clip.bottom>=p->depth.height) {
   vx3dn_rect q;vx3dn_surface ps;uint32_t v=VX3DN_CLEAR_SVAL(p->clear_flags)&255UL;
   /* v10.249: the plane as a surface of the desktop's depth (fill_one converts nothing then), the value in every byte */
   uint32_t bpp=hda?hda->bpp:0,r3;
   ps.offset=VX3DN_SPLANE_OFF(&p->depth);ps.pitch=VX3DN_SPLANE_PITCH(p->depth.width);ps.height=VX3DN_SPLANE_ROWS(p->depth.height);
   ps.format=bpp==16?VX3DN_RGB565:VX3DN_XRGB8888;ps.width=bpp==16?ps.pitch>>1:ps.pitch>>2;v|=v<<8;if(bpp!=16)v|=v<<16;
   q.left=0;q.top=0;q.right=(int32_t)ps.width;q.bottom=(int32_t)ps.height;
   r3=(bpp==16||bpp==32)?fill_one(&q,&ps,v,0xF0,0):VX2D_SKIP;
   if(r3==VX2D_DONE){zdone=0;did=1;vx3dn_plane_fill2d++;}
   else if(r3==VX2D_FAILED){vx3dn_forget();last_result=VX3DN_RECOVERED;cs_leave();return VX3DN_RECOVERED;} /* .849 (17c) */ /* .818 (F2), as the fills above */
   else if(r3!=VX2D_SKIP){rec_refused=1;rec_fail();last_result=VX3DN_LOST;cs_leave();return VX3DN_LOST;} /* v10.249: the command fired: never replay it (as the fills above) */
  }
  if(did){if(VX2D_pending())vx3dn_clear_async_n++;else VX2D_sync();vx3dn_forget();} /* v10.282: a fill left running is completed by whoever comes next */
  if(zdone){vx3dn_io pio;vx3dn_packet *q=&request_copy;uint32_t f=q->clear_flags;memset(&pio,0,sizeof(pio));pio.read_fb=read_fb;pio.write_fb=write_fb;
   q->clear_flags|=VX3DN_CLEAR_STENCIL;vx3dn_plane_clear(q,&pio);q->clear_flags=f;publish();} /* v10.391 (review): the CPU's stencil writes drained before the return */ /* v10.245: the stencil plane after a 2D Z/stencil fill */ /* hand the kept 2D context back: the sequencer is locked again when a 3D submit returns; v10.232: the next draw sends its whole state */
  if(!VX3DN_CLEAR_WHAT(request_copy.clear_flags)){submitted++;clears++;last_result=VX3DN_OK;cs_leave();return VX3DN_OK;}
  if(!(request_copy.clear_flags&VX3DN_CLEAR_STENCIL))request_copy.clear_flags&=7UL; /* the stencil value goes with its flag */
  vx3dn_clear2d_cpu++;
 }
 running=1;info_x(&i,1);
 if(!p) {rc=VX3DN_BAD_PACKET;bad_vline=__LINE__;goto done;}
 rc=vx3dn_validate(p,&i); /* (p is the copy since .849: 14e) */if(rc){bad_vline=0;goto done;} /* .527: bad_vline cleared: the line is vx_native3d_hw.c's */
 base=vx_status.bar1&0xFFFFFFF0UL;
 if((vx_status.bar1&15)||base<0x100000UL||base>0xFFC00000UL) {rc=VX3DN_LOST;goto done;}
 if(!mapped) {const uint32_t m_=_MapPhysToLinear(base,0x400000UL,0);if(m_&&m_!=0xFFFFFFFFUL)mapped=m_;} /* E776 (outside audit, VXD-8): never a failed mapping in the shared word, not for a moment */
 if(!mapped||mapped==0xFFFFFFFFUL) {mapped=0;rc=VX3DN_LOST;goto done;}
 sub_t[1]=PT();
 /* .823 (outside review of 818B, S2): as the batch's open (.528): a register already holding what is written is left alone, and the
  * clock check is read in the same section (two sections and up to six sequencer writes a submit before) */
 f=VX_irq_save();old=inp(0x3C4);unlock=sr(0x10);vx3dn_seq_stat[0]++;
 if(!(unlock&1))sw(0x10,(unsigned char)(unlock|1));else vx3dn_seq_stat[1]++;
 a=sr(0x1A);b=sr(0x1E);
 if((a&0x42)||(sr(0x4E)&0x30)) {busy_why=2UL<<8|(uint32_t)a<<16|(uint32_t)sr(0x4E)<<24;if(!(unlock&1))sw(0x10,unlock);outp(0x3C4,old);VX_irq_restore(f);rc=VX3DN_BUSY;goto done;}
 if(!(a&8))sw(0x1A,(unsigned char)(a|8));else vx3dn_seq_stat[1]++;
 if(!(b&1))sw(0x1E,(unsigned char)(b|1));else vx3dn_seq_stat[1]++;
 opened=1;
 /* The clock must already be locked by the working display/2D path. */
 locked=sr(0x3C);outp(0x3C4,old);VX_irq_restore(f);
 if(!(locked&0x10)) {busy_why=3UL<<8|(uint32_t)locked<<16;rc=VX3DN_BUSY;goto finish;}
 if(VESA_draw_needs_exclusion(p->target.offset,p->target.pitch*p->target.height)) {FBHDA_access_begin(0);excluded=1;} /* v10.371: only when the cursor may be on it (was: offset 0) */
 io.context=0;io.read=read_mmio;io.write=write_mmio;io.read_fb=read_fb;io.write_fb=write_fb;io.milliseconds=ticks;
 sub_t[2]=PT();
 publish();rc=FETCH_DECLINED;vx3dn_stage=1; /* .870 (M2): tried (0: lost before) */
 if(p->op==VX3DN_DRAW&&vx3dn_fetch&&vx3dn_cmd_off)rc=fetch_draw(p,&last_status,vx3dn_async&&!excluded&&(a&8)&&(b&1)); /* v10.228: through the command fetcher */
 if(rc==FETCH_DECLINED){if(!fx_retire_stop(0)){rc=VX3DN_LOST;vx3dn_stage=0;}else{ /* .870 (CRITIQUE_R9_868 M2): lost before the engine saw it (stage 0: not counted sent) */if(p->op==VX3DN_DRAW){vx3dn_reg_draws++;vx3dn_forget();}rc=vx3dn_execute(p,&io,&last_status);}}
 if(rc==VX3DN_LOST) {
  /* Never replay a partially submitted primitive or race a hung engine
   * with DIBENG, cursor pixels, mode changes or a CPU fallback. */
  if(fault) ; /* v10.281: fx_start's reset already failed and lost the device */
  else if(recover_once()&&engine_reset()){vx3dn_rec[0]++;vx3dn_forget();rc=VX3DN_RECOVERED;again=p->op==VX3DN_DRAW&&vx3dn_stage<3;if(vx3dn_stage>=3)submitted++; /* .892 (CRITIQUE_R16B_890 R10-343): stage 0 too (lost on an earlier group's hang before this packet was touched: it was dropped; SUBMITN already counts it unconsumed) */ /* .875 (CRITIQUE_R10_872 R10-65): resent from the fetch path too (nothing of it kicked: stage 1), counted sent only from stage 3 */if(cons&&vx3dn_stage<3)*cons=0;} /* .870 (M2): not counted when lost before the engine saw it */
  else{vx3dn_rec[1]++;rec_fail();}
 } else if(rc==VX3DN_RECOVERED) submitted++; /* v10.465: the ring's retire reset the engine already */
 /* .873 (CRITIQUE_R10_869_U2 R10-24): a packet lost at stage 1 (the idle check) or 2 (state, before any primitive word) on the register
  * path is sent once more after a good reset, as the batch path does (the core dropped it: a missing primitive). Stage 3 on is never replayed */
 if(again){vx3dn_reg_draws++;rc=fx_retire_stop(0)?vx3dn_execute(p,&io,&last_status):VX3DN_LOST;
  if(rc==VX3DN_LOST){if(fault);else if(recover_once()&&engine_reset()){vx3dn_rec[0]++;vx3dn_forget();rc=VX3DN_RECOVERED;if(vx3dn_stage>=3)submitted++;}else{vx3dn_rec[1]++;rec_fail();}if(cons)*cons=vx3dn_stage>=3;} /* lost again: used only if a primitive word went out */
  else if(cons&&!rc)*cons=1;}
 if(!rc) {publish();submitted++;if(p->op==VX3DN_DRAW)triangles+=packet_triangles(p);else clears++;}
 sub_t[3]=PT();
finish:
 /* Relock sequencer access even on failure. Do not gate the engine's
  * clocks, restore 3D registers or redraw the cursor while it is lost. */
 if(excluded){if(!fault&&fx_inflight&&!fx_retire(1)&&!fault&&rc!=VX3DN_LOST)rc=VX3DN_RECOVERED;if(fault)rc=VX3DN_LOST;} /* .883 (R10-183): the excluded retire before the sequencer / SR10 restore (a retire with the clocks gated under it); FBHDA_access_end after it */
 if(opened&&(!(a&8)||!(b&1)||!(unlock&1))) { /* .823 (S2): as the batch's close: nothing to put back when every register held what the open wrote */
  f=VX_irq_save();old=inp(0x3C4);
  if(!fault){if(!(b&1))sw(0x1E,b);if(!(a&8))sw(0x1A,a);}
  if(!(unlock&1))sw(0x10,unlock);outp(0x3C4,old);VX_irq_restore(f);
 } else if(opened)vx3dn_seq_stat[2]++;
 if(excluded)FBHDA_access_end(0); /* .849 (REVIEW_848C 22e): a retire that found a hang and reset the engine answers RECOVERED (its group was thrown away), not OK */ /* .678: the bracket is always closed (a fault left fb_lock_cnt raised for good: no pointer, no async blits; cursor_show draws nothing while lost) */ /* v10.466: nothing of ours still drawing under the cursor */
done:
 if(!rc&&p&&p->op==VX3DN_CLEAR)vx3dn_forget(); /* .849 (REVIEW_848C 23b): a clear the CPU wrote (the 2D engine could not): the next draw sends its texture strobe again (the sampler cache held the old texels), as the 2D fill path does */
 if(rc==VX3DN_BAD_PACKET)bad_note(1,0,1,p,0); /* .527 */
 bad_vline=0; /* .852 (39b): always */
 {extern uint32_t vx3dn_stage;last_result=rc==VX3DN_LOST?rc|(vx3dn_stage&255)<<8:rc==VX3DN_BUSY?rc|busy_why:rc;busy_why=0;} /* v10.192: + which wait timed out; v10.218: + why busy */
 {const int isd=p&&p->op==VX3DN_DRAW; /* .852 (39k): read before the lock goes (p is the shared request_copy) */
 running=0;cs_leave();
 if(sub_t[3]&&isd)sub_stat_add(sub_t,PT()); /* .900L (R18_900K N01 B7) */
 }
 return rc;
}
/* ---- v10.223: VXRING, the command-fetcher probe (vx_ring.h, cookbook 16.17). Test code: nothing in the draw path uses it. ---- */

static const unsigned char ring_sr_idx[16]={0x68,0x6A,0x6B,0x6C,0x6D,0x6E,0x6F,0x39,0x3F,0x1A,0x1E,0x4E,0x10,0x3C,0x1B,0x2D};
static uint32_t ring_wordp,ring_2d[13]; /* .849 (REVIEW_848C 22m): ring_count (written per word, read only by VXRING's reply, which takes ring_wordp now) deleted */static volatile uint32_t *ring_cpu;
static void ring_put(uint32_t w) {ring_cpu[ring_wordp++]=w;}
static void ring_pre(vx_ring_reply *r,uint32_t k,uint32_t w) {write_mmio(0,0x420,w);if(k<10)r->prec[k]=w;}
static int ring_map(void) {
 uint32_t base=vx_status.bar1&0xFFFFFFF0UL;
 if((vx_status.bar1&15)||base<0x100000UL||base>0xFFC00000UL)return 0;
 if(!mapped){const uint32_t m_=_MapPhysToLinear(base,0x400000UL,0);if(m_&&m_!=0xFFFFFFFFUL)mapped=m_;} /* E776 (outside audit, VXD-8): never a failed mapping in the shared word, not for a moment */
 if(!mapped||mapped==0xFFFFFFFFUL){mapped=0;return 0;}
 return 1;
}
static uint32_t ring_table_entry(vx_ring_reply *r,uint32_t page) {
 uint32_t at=r->table_offset+page*4;
 if(!r->table_readable||page>=0x4000UL||at+4>vx_status.fb_bytes)return 0xEEEEEEEEUL; /* .849 (REVIEW_848C 18b B07): the index bounded by the table (64 KB, 16,384 entries) */
 return *(volatile uint32_t*)(vx_status.fb_linear+at);
}
/* the 2D solid fill as a fetched 2D packet: FE000000 n 00000000 CC000000, then n (register, value) pairs (cookbook 16.2) */
static void ring_fill_packet(const vx_ring_reply *r,const vx_ring_req *q) {
 uint32_t depth=r->bpp==16?0x100UL:0x300UL,mask=r->bpp==16?0xFFFFUL:0xFFFFFFFFUL;
 static const uint32_t reg[13]={0x04,0x08,0x14,0x1C,0x30,0x48,0x58,0x5C,0x20,0x4C,0x0C,0x10,0x00};
 uint32_t val[13],k;
 val[0]=depth;val[1]=(q->tgt_pitch>>3)<<16;val[2]=r->tgt_offset>>3;val[3]=0;val[4]=0;val[5]=0;val[6]=q->color&mask;val[7]=0;val[8]=0;
 val[9]=q->color&mask;val[10]=((q->height-1)<<16)|(q->width-1);val[11]=0;val[12]=0xF0002001UL;
 ring_put(0xFE000000UL);ring_put(13);ring_put(0);ring_put(0xCC000000UL);
 for(k=0;k<13;k++){ring_put(reg[k]);ring_put(val[k]);}
}
static uint32_t ring_gpu(const vx_ring_reply *r) {return r->buf_offset+ring_wordp*4;}
/* XP's batch end: CC000000 to 16 bytes, FE020420 0000041C 00300000 CC000000, then fill words up to the mask */
static void ring_pad(uint32_t mask,uint32_t w1,uint32_t w2) {
 while(ring_wordp&3)ring_put(0xCC000000UL);
 ring_put(0xFE020420UL);ring_put(0x41C);ring_put(0x00300000UL);ring_put(0xCC000000UL);
 while((ring_wordp*4)&mask){ring_put(w1);if(w2&&((ring_wordp*4)&mask))ring_put(w2);}
}
/* v1.2: the 3D emitter's register writes captured as fetched blocks (cookbook 16.2). Types 0x10 and 0x11 configure the command
 * regulator itself (setup() writes 68 = 0A0000 there, which would switch the fetcher off in the middle of its own buffer): left out.
 * v1.3 forms (request flags): none: every block FE03043C n header CC000000 (v1.2, drew nothing on the board);
 * 0x10: XP's two forms: a data header (type byte 03, or 0 = vertices) FE03043C n header CC000000 + n words, a register header
 *   FE020440 0000043C header CC000000 + its words; 0x20: FE03 only for the vertex header 0, FE02 for the rest;
 * 0x40: the type 0x11 block kept (as FE02); 0x80: everything before the vertex loop (vx3dn_stage < 2) written through the
 *   registers as test 6 does, only the vertex blocks fetched. Every block padded to 16 bytes with CC000000. Status reads see idle.
 * v1.4: 0x100: the type 0x10 and 0x11 blocks written through the registers during the capture (not left out). */
static uint32_t cap_hdr,cap_cnt,cap_err,cap_blocks,cap_max,cap_skip,cap_form,cap_flags;
extern uint32_t vx3dn_stage;
/* v10.282: the emitter's direct sink (vx_native3d_hw.c reg/dat): while a block is open for it (vx3dn_wform), the emitter stores the words
 * at vx3dn_wp; cap_sync takes them into ring_wordp and cap_cnt before anything here looks at those. */
extern uint32_t *vx3dn_wp,*vx3dn_wend,vx3dn_wform,vx3dn_cgroups;
static void cap_sync(void) {
 if(vx3dn_wform){
  uint32_t *base=(uint32_t*)ring_cpu+ring_wordp,n;
  /* v10.283 (review H2): every path that moves ring_wordp puts vx3dn_wp back (or closes the sink first), so the pointer is never below
   * the count; checked anyway: a pointer out of [base, end] refuses the packet (cap_err 1) instead of moving the count by it */
  if(vx3dn_wp<base||vx3dn_wp>vx3dn_wend){cap_err|=1;vx3dn_wform=0;vx3dn_wend=0;return;}
  n=(uint32_t)(vx3dn_wp-base);ring_wordp+=n;cap_cnt+=n;
 }
}
static void cap_sink_off(void) {cap_sync();vx3dn_wform=0;vx3dn_wend=0;} /* v10.287: wend 0 = no room (the inline REG/DAT test) */
volatile uint32_t vx3dn_sink=1; /* v10.282: ACCEL_D3D_SINK (default 1); 0 = every word through cap_write as before (the same words) */
static void cap_sink_on(void) {if(!vx3dn_sink)return;vx3dn_wp=(uint32_t*)ring_cpu+ring_wordp;vx3dn_wend=(uint32_t*)ring_cpu+(cap_max>7?cap_max-7:0);vx3dn_wform=cap_form;}
static void cap_close(void) {cap_sink_off();if(cap_form==3)ring_cpu[cap_hdr]=cap_cnt;if(cap_form)while(ring_wordp&3)ring_put(0xCC000000UL);cap_form=0;}
static int cap_data(uint32_t v) {if(!(cap_flags&0x30))return 1;if(cap_flags&0x20)return v==0;return v==0||((v>>16)&0xFF)==3;}
static int cap_direct(void) {return (cap_flags&0x80)&&vx3dn_stage<2;}
volatile uint32_t vx3dn_cgroup=1; /* v10.282: ACCEL_D3D_CGROUPS (default 1; 0 = the constant runs sent with every set-up) */
static uint32_t sd_gen=0xFFFFFFFFUL,sd_primed;
/* v10.412 (board, v10.411: a packet with its state set-up opens about 40 blocks, each through cap_sync, cap_close, cap_sink_off, cap_sync,
 * four ring_put, cap_data and cap_sink_on: about 180 instructions a block, more than the set-up's own words): cap_write's 0x43C path
 * in one pass with the positions in locals. The same steps in the same order, the same words. ACCEL_D3D_FASTBLK 0 = the steps as before. */
volatile uint32_t vx3dn_fastblk=1;
static void cap_block(uint32_t v) {
 volatile uint32_t *rc=ring_cpu;uint32_t wp=ring_wordp,skip; /* .886 (CRITIQUE_R14C_884 S113 #3): n, counted and never read, deleted */
 if(vx3dn_wform){uint32_t *base=(uint32_t*)rc+wp; /* cap_sync */
  if(vx3dn_wp<base||vx3dn_wp>vx3dn_wend)cap_err|=1;else{uint32_t m=(uint32_t)(vx3dn_wp-base);wp+=m;cap_cnt+=m;}}
 vx3dn_wform=0;vx3dn_wend=0; /* cap_close */
 if(cap_form==3)rc[cap_hdr]=cap_cnt;
 if(cap_form)while(wp&3)rc[wp++]=0xCC000000UL;
 cap_form=0;
 skip=v==0x00100000UL||(v==0x00110000UL&&!(cap_flags&0x40));cap_skip=skip;
 if(skip||wp+8>cap_max){ring_wordp=wp;
  if(skip&&(cap_flags&0x100)){cap_skip=2;write_mmio(0,0x43C,v);}
  else if(!skip)cap_err|=1;
  return;}
 if(!(cap_flags&0x30)||((cap_flags&0x20)?v==0:(v==0||((v>>16)&0xFF)==3))){rc[wp]=0xFE03043CUL;cap_hdr=wp+1;rc[wp+1]=0;rc[wp+2]=v;rc[wp+3]=0xCC000000UL;cap_form=3;}
 else{rc[wp]=0xFE020440UL;rc[wp+1]=0x43C;rc[wp+2]=v;rc[wp+3]=0xCC000000UL;cap_form=2;}
 wp+=4;ring_wordp=wp;cap_cnt=0;cap_blocks++;
 if(vx3dn_sink){vx3dn_wp=(uint32_t*)rc+wp;vx3dn_wend=(uint32_t*)rc+(cap_max>7?cap_max-7:0);vx3dn_wform=cap_form;} /* cap_sink_on */
}
static void cap_write(void *ctx,uint32_t reg,uint32_t v) {
 (void)ctx;
 if(reg==0x43C&&vx3dn_fastblk&&!(cap_flags&0x80)){cap_block(v);return;}
 cap_sync();
 if(cap_direct()){vx3dn_wform=0;write_mmio(0,reg,v);return;}
 if(reg==0x43C){cap_close();cap_skip=v==0x00100000UL||(v==0x00110000UL&&!(cap_flags&0x40));
  if(cap_skip&&(cap_flags&0x100)){cap_skip=2;write_mmio(0,reg,v);return;}
  if(cap_skip)return;
  if(ring_wordp+8>cap_max){cap_err|=1;return;}
  if(cap_data(v)){ring_put(0xFE03043CUL);cap_hdr=ring_wordp;ring_put(0);ring_put(v);ring_put(0xCC000000UL);cap_form=3;}
  else{ring_put(0xFE020440UL);ring_put(0x43C);ring_put(v);ring_put(0xCC000000UL);cap_form=2;}
  cap_cnt=0;cap_blocks++;
  cap_sink_on();} /* v10.282 */
 else if(reg==0x440){if(cap_skip==2){write_mmio(0,reg,v);return;}if(cap_skip)return;
  if(!cap_form){cap_err|=2;return;}if(ring_wordp+8>cap_max){cap_err|=1;return;}
  if(cap_form==2&&((v>>24)==0xFEUL||(v>>24)==0xCCUL))cap_err|=8; /* would end the FE02 block */
  ring_put(v);cap_cnt++;
  if(vx3dn_wform)vx3dn_wp=(uint32_t*)ring_cpu+ring_wordp;}
 else cap_err|=4;
}
/* .614 (board, .612: GTA3's fetches hang on the VX900 in the middle of long runs of bursts, the same packet again after a reset; the
 * triangles there sent alone through the lab all draw, VX93D HANG on .613). VIA's CE driver ends every VX900 draw with a block it calls
 * VX900_WAITPATCH (DDI_VIA.dll 10066438; the VX800 and VX855 path has none): eight 2D blocks FE000000 1 0 CC000000 with register 6C =
 * 00800000 (wait for the 3D engine) and a ninth with 6C = 00FC0000. A draw there is one burst of vertices; here the block follows every
 * burst of a fetched packet (the emitter's wait call, which reads idle at once under the capture), so no burst head, texture switch
 * or state set-up reaches the engine while a burst is in it.
 * vx3dn_v900_waits: blocks sent. (.617: always sent on the VX900; the switch that left them out is gone.) */
/* .623 (board, .617, Quake 2: the wait blocks are half of every packet, 1505 words against 1355 of vertices; GTA3 450): how much of the
 * block is needed is not known, only that none at all hangs the engine (583 hangs in 144 s). ACCEL_VX900_WAITS, under test:
 * 0 the whole block after every burst (as .614); 1 its last block only (6C = 00FC0000: 8 words for 72); 2 its last two (00800000,
 * 00FC0000); 3 the whole block after every second burst. VXD3DMON's hang counts in GTA3 say which hold. */
/* .632: the block's last part only (6C = 00FC0000, 8 words), always; ACCEL_VX900_WAITS is gone. Board, .631, VX900: GTA3 twice
 * (1.3 and 3.6 million sent) and the Quake 2 demo (75 fps) with no hang, no fetch unfinished, no ring given up. */
extern void (*vx3dn_v900_wait)(void);uint32_t vx3dn_v900_waits;
static void cap_v900_wait(void) {
 cap_sync();cap_close();
 if(ring_wordp+8UL>cap_max){cap_err|=1;return;}
 ring_put(0xFE000000UL);ring_put(1);ring_put(0);ring_put(0xCC000000UL);ring_put(0x6C);ring_put(0x00FC0000UL);ring_put(0xCC000000UL);ring_put(0xCC000000UL);
 vx3dn_v900_waits++;
}
static uint32_t cap_read(void *ctx,uint32_t reg) {(void)ctx;return cap_direct()?read_mmio(0,reg):0;}
/* v10.232: a vertex's words in one call (vx3dn_write_n): the checks once, then a plain copy into the block */
extern void (*vx3dn_write_n)(const uint32_t *w,uint32_t n);
static void cap_write_n(const uint32_t *w,uint32_t n) {
 uint32_t j;volatile uint32_t *d;
 cap_sync();
 if(cap_skip)return;
 if(!cap_form){cap_err|=2;return;}
 if(ring_wordp+n+8>cap_max){cap_err|=1;return;}
 if(cap_form==2)for(j=0;j<n;j++)if((w[j]>>24)==0xFEUL||(w[j]>>24)==0xCCUL)cap_err|=8;
 d=ring_cpu+ring_wordp;vx_movsd((void*)d,w,n);
 ring_wordp+=n;cap_cnt+=n;
 if(vx3dn_wform)vx3dn_wp=(uint32_t*)ring_cpu+ring_wordp;
}
/* v10.238: room for n vertex words in the open data block, the vertices then built straight into the command block; NULL (the caller
 * sends a vertex at a time through cap_write_n) unless a data block is open with room */
extern uint32_t *(*vx3dn_reserve)(uint32_t n);
static uint32_t *cap_reserve(uint32_t n) {
 uint32_t *d;
 cap_sync();
 if(cap_skip||cap_form!=3||ring_wordp+n+8>cap_max)return 0;
 d=(uint32_t*)(ring_cpu+ring_wordp);ring_wordp+=n;cap_cnt+=n;
 if(vx3dn_wform)vx3dn_wp=(uint32_t*)ring_cpu+ring_wordp;
 return d;
}
/* v10.228: one draw packet through the fetcher, in the form VXRING v1.4 test 15 drew on the board (v10.227): the command-regulator
 * blocks (types 0x10/0x11) through the registers, everything else captured into the command block in XP's forms (FE02 register
 * blocks, FE03 data blocks), XP's batch end, then the one-shot start (0x41C = 00100000 again first, 60-65 with 65 | 0x200, 68 =
 * 0A0001), the wait for idle (0x400 & 101FF3 = 0, ACCEL_D3D_IDLE_READS reads in a row, 100 ms), the stop (68 = 0A0000). Packets
 * start 256-aligned and move through the block. FETCH_DECLINED: nothing was sent (a capture that does not fit): the caller uses the
 * register path. */
/* v10.365: ACCEL_D3D_FETCH_KB (VxD registry, default 32; 16 to 80): the most a fetch group holds. A group is started when another packet
 * might not fit; the next group is built in the block while it runs, and a group that would pass the block's end starts again at its
 * beginning: the group in flight then began after 256 KB - 2 x the size, so the new one cannot reach it while the size is at most a
 * third of the block (80 KB). A batch call
 * (VXGL's queue) returns once its last group is started: with larger groups more of the engine's drawing runs while the application goes on.
 * Board, v10.364: Quake 2's batches of about 17 packets went as 2.6 packets a start, the CPU waiting in the VxD for each group before. */
volatile uint32_t vx3dn_fetch_kb=32;
#define FETCH_MAX_BYTES ((vx3dn_fetch_kb<16UL?16UL:vx3dn_fetch_kb>80UL?80UL:vx3dn_fetch_kb&~3UL)*1024UL)
static uint32_t fx_next;
static int fetch_idle_impl(uint32_t *last) {
 uint32_t n,t0=Get_System_Time(),stable=0,ext=0;extern uint32_t vx3dn_idle_stable;uint32_t need=vx3dn_idle_stable<1?1:vx3dn_idle_stable;
 for(n=0;;n++) { /* .831: timed only (the 1,000,000 reads also ended a long draw's wait, about 1-2 s) */
  *last=read_mmio(0,0x400);
  if(*last==0xFFFFFFFFUL)return 0;
  if(!(*last&0x101FF3UL)||(xr_state==2&&(*last&0x101FF3UL)==0x10UL&&(read_mmio(0,0x444)&0x80000000UL))){if(++stable>=need)return 1;}else stable=0; /* v10.402: XP's ring paused with bit 4 set */
  if(!(n&15)){const uint32_t ms=(uint32_t)(Get_System_Time()-t0);
   if(ms>=100){if(ms<VX3DN_BUSY_MS&&VX3DN_DRAWING(*last)){if(!ext){ext=1;vx3dn_busy_ext[1]++;}}else break;}} /* .831: a drawing unit busy: up to VX3DN_BUSY_MS (was 100 ms in all) */
 }
 return 0;
}
/* v10.388 (board, v10.387: a DrawPrimitives2 call spent 594 ms in one VxD call): VX3DN_submit_batch calls of 10 ms and more, the 8
 * longest (TSC / 256): the whole, the engine waits in it (fetch_idle), packets, triangles, fetch starts, engine resets, late fences and
 * kicks written again in it (TEXDBG 0xBD, index 0-8; 0xBD with index 0x80 clears) */
uint32_t vx3dn_sv_worst[8][10],vx3dn_sv_count; /* v10.389: [8] the calling thread's run time in it (ms), [9] the wall time (ms) */
uint32_t sv_wait_pub; /* v10.393: every engine wait (the single-submit record) */
int VX_smp_wait_begin(void);void VX_smp_wait_end(int);
uint32_t vx_smp_active(void);
static int fetch_idle(uint32_t *last) {uint32_t t=PT(),t2=VX_tsc(),dw,o=vx_smp_ph;int r,w=VX_smp_wait_begin();vx_smp_ph=VX_SMP_PH_WAIT;r=fetch_idle_impl(last);vx_smp_ph=o;VX_smp_wait_end(w); /* v10.434; v10.439: this thread's own entry */LAT(&vx3dn_lat[1],PT()-t);dw=(VX_tsc()-t2)>>8;sv_wait_pub+=dw;return r;} /* v10.321 */
/* v10.275: a fetch is a group of packets: their words one after another in the block, XP's batch end once, one start (VX3DN_submit_batch,
 * VX_IOCTL_3DN_SUBMITN). fx_open_group starts a group at fx_next, fx_build adds a packet, fx_start sends the group. A single draw is a
 * group of one, as before. */
uint32_t vx3dn_batch_stat[4]; /* v10.275: batch calls, packets in them, fetch starts for them, the most packets in one start */
/* v10.369: a batch's parts not in the fetcher's other counters (TSC cycles / 256; TEXDBG 0xB8 reads, 0xB9 reads and clears): [0] copying the
 * packets in, [1] their validation, [2] the wait for a synchronous last group (a batch with a draw on the primary), [3] fetch starts */
uint32_t vx3dn_bat_prof[4];
static uint32_t fx_gstart,fx_gpackets;
#define FX_PACKET_WORDS 3200UL /* room kept for one more packet in a group (the most seen: 2248 words) */
#define FX_RUN_WORDS 100UL /* .528: and for each texture run (the vertex-fetch registers set back, the strobe, a unit's words: about 85) */
/* v10.402: a group in XP's ring (xr_ above): the wrap when the next group might not fit, the ring started when it is not running */
/* v10.404 (board, v10.403: the fetcher read stopped (444 bit 31 clear) after every one of 4855 wraps, each then a new start): the wrap
 * point was the ring's end (62/63); XP's is always before it. Now the last block is left out: the padding runs to XR_WRAP and 66/67 =
 * XR_WRAP - 0x10 (the same point every time, so a later lap never meets an older one) */
static void xr_wrap(void) { /* s3ginv 0xBBC10 */
 volatile uint32_t *w=(volatile uint32_t*)xr_lin;uint32_t p=xr_next,a=xr_next,pause=XR_GPU-0x10;unsigned long f;
 while(p&15){w[p/4]=0xCC000000UL;p+=4;}
 w[p/4]=0xFE020420UL;w[p/4+1]=0x41C;w[p/4+2]=0x00300000UL;w[p/4+3]=0xCC000000UL;p+=16;
 if(p<XR_WRAP){vx_stosd((void*)(w+p/4),0xCCC00003UL,(XR_WRAP-p)/4);p=XR_WRAP;} /* v10.412: rep stosd, the same words */
 xr_flush(a,XR_WRAP);
 /* .609 (board, .608 on the VX900: 7 wraps good, then the fetcher was at ring + AC0h with the engine busy before the new lap's first
  * kick, the fence went back from DEh to D1h and the ring hung at ring + 13C0h): on the VX900 the fetcher does not stop at the ring's
  * start for a pause of start - 10h after its jump, as the VX800 and VX855 do; it ran on into the last lap's words. The pause has to
  * be one it reaches by reading. XP's VX900 driver has that form (s3ginvA.dll BFC2B: a batch end at the ring's start, padded with
  * CCC00004, the pause at its end - 10h) and CE always pads the start (80h bytes) and pauses after it. Here: one 256-byte block, the
  * kick's own form, so the groups stay on 256-byte bounds; the pause is start + F0h and the lap's groups begin at start + 100h.
  * .611: the ring's first 256 bytes never hold a group (xr_start puts its own block there and begins at 100h), so the block is
  * written without a wait; .609 waited once for everything kicked before the first wrap, for nothing. */
 if(vx3dn_chip900){uint32_t k;w[0]=0xFE020420UL;w[1]=0x41C;w[2]=0x00300000UL;w[3]=0xCC000000UL;for(k=4;k<64;k++)w[k]=0xCCC00004UL;xr_flush(0,0x100);pause=XR_GPU+0xF0UL;}
 f=VX_irq_save();
 write_mmio(0,0x41C,0x00100000UL);
 /* .608: on the VX900 the jump address is 40h before the padded end, not 10h (CE's DDI_VIA.dll wrap routine, CE 7 at 100B4E72: "sub 40h"
  * for 7122, "sub 10h" for 1122 and 5122; it also pads to 64 bytes there and to 256 on the others). Board, .608: 8 jumps taken with
  * it (.607, 10h: 2). CE also takes the jump address away after the jump (66/67 = FFFFFFF0); not done: CE's wrap point moves from
  * lap to lap, this one is the same every lap. XP's VX900 driver writes end - 10h (s3ginvA.dll BFBF1), its padding unit not read. */
 {uint32_t j=XR_GPU+XR_WRAP-(vx3dn_chip900?0x40UL:0x10UL);
 write_mmio(0,0x420,0x66000000UL|(j&0xFFFFFFUL));write_mmio(0,0x420,0x67000000UL|(j>>24));}
 write_mmio(0,0x420,0x64000000UL|(pause&0xFFFFFFUL));write_mmio(0,0x420,0x65000000UL|(pause>>24));
 VX_irq_restore(f);
 xr_pend=pause+0x10UL;xr_next=xr_pend-XR_GPU;vx3dn_xr_stat[6]++;vx3dn_ring_stat[2]++;xr_after_wrap=1;
}
uint32_t vx3dn_v900_lapwait; /* .616: wraps on the VX900 that first waited for the fetcher to reach the writer's lap */
/* .837 (ring room, the owner: measure before growing the ring): the writer's waits for ring room, timed always (rare, and a TSC read):
 * [0] waits before a wrap for the fetcher's lap, [1] their time in TSC/256, [2] waits for room after a wrap (the fetcher a lap behind or
 * its position unreadable), [3] their time, [4] the longest wait (TSC/256). TEXDBG BE 12 reads them, BF clears them with the frame counts
 * (VXD3DMON: count, ms and the share of the time between flips) */
uint32_t vx3dn_rw[6];
static void rw_add(int k,unsigned long t0) {uint32_t d=(uint32_t)((VX_tsc()-t0+128)>>8);vx3dn_rw[k]++;vx3dn_rw[k+1]+=d;if(d>vx3dn_rw[4])vx3dn_rw[4]=d;}
static int xr_open_x(void);
static int xr_open(void) {uint32_t t=PT();int r;fx_powner=hdev_cur();r=xr_open_x();XP_ADD(0,t);return r;} /* .852 (39h, its review): every group opened in the ring names its sender (a clear, copy, flip or the VB wait open one without fx_open_group) */
static int xr_open_x(void) { /* 1: the group opened in the ring, 0: XP's ring cannot run (off for good) */
 /* v10.410 (XP's space check, s3ginv 0xBBF3D-0xBC16B: the writes kept clear of 43C; v10.405-v10.409 waited for every group before a
  * wrap, 5.3 microseconds a packet): the wrap is written at once (its padding lies past every word kicked). After it, while groups
  * of the last lap may still be read (xr_lap, until a retire), each new group's room, with 1 KB for the fetcher's read-ahead, is
  * checked against the fetcher's read position (43C, two reads agreeing): the engine is waited for only when it is still there or
  * the position is not in the ring. */
 if(xr_state==2&&xr_next+FETCH_MAX_BYTES+512UL>XR_WRAP){
  /* .616 (board, .614 and .615 on the VX900, GTA3: one ring given up after 3975 and after 18543 wraps, every engine idle, the fetcher
   * paused at ring start + 100h and the groups of the whole lap before it unread; the last thing written was a wrap, xr_pend = start
   * + 100h): the writer wrapped a second time while the fetcher was still in the lap before. The wrap's pause, start + F0h, was then
   * the pause in force when the fetcher came round to the start, and it stopped there, in front of the lap it had yet to read. The
   * VX800 and VX855 take a pause behind them as passed; the VX900 stops at whatever pause is in force when it reads up to it. So on
   * the VX900 a wrap is written only once the fetcher is in the writer's lap (xr_lap clear: seen behind the writes, or everything
   * retired); if it is not, everything kicked is waited for first. */
  /* E769 (outside review of E768, item 2): on every chip, not the VX900 alone. The wrap pads from xr_next to XR_WRAP; the last lap's
   * groups end wherever that lap's wrap began, which can be past this xr_next (each lap wraps at the first group boundary beyond
   * XR_WRAP - FETCH_MAX_BYTES - 512). With the fetcher still in that lap (xr_lap set, the engine a whole ring behind) the padding went
   * over groups it had not read: their draws and their fence were gone, and it could be in the middle of one. The room check below
   * keeps a new group clear of the fetcher; nothing kept the wrap's padding clear of it on the VX800 and VX855. */
  if(xr_lap&&fx_inflight){int rok;uint32_t rp=xr_rp_ok(&rok),off=rp-XR_GPU;
   if(rok&&rp>=XR_GPU&&rp<=XR_GPU+XR_BYTES&&(off>0x100UL||xr_next>0x100UL)&&off<=xr_next)xr_lap=0; /* .837 (the advisor's MASTER_836D B2/G7): off > 100h: right after a wrap
    * xr_next is 0 (VX800, VX855) or 100h (VX900), and a fetcher still at the start of the lap before passed off <= xr_next and cleared the lap
    * early (the hangs .632-.635 saw after a wrap with the fetcher a lap behind); now it waits as a fetcher a lap behind does. .837B (a review
    * of .837): only while xr_next is still within the first 100h: past it, the room check has kept the writer behind any fetcher of the lap before,
    * so a position at or below xr_next is this lap's (no drain for a fetcher in the new lap's first block) */
   else{unsigned long t0=VX_tsc();int ok;vx3dn_v900_lapwait++;ok=fx_retire(1);rw_add(0,t0);if(!ok)return (fx_ring_dead||fault)?0:xr_open_x();if(xr_state!=2)return xr_open_x();}}
  xr_wrap();xr_lap=fx_inflight;vx3dn_xr_stat2[0]++;}
 if(xr_state==2&&xr_lap&&fx_inflight){int rok;uint32_t rp=xr_rp_ok(&rok),off=rp-XR_GPU;vx3dn_xr_stat2[1]++;
  if(rok&&rp>=XR_GPU&&rp<=XR_GPU+XR_BYTES&&(off>0x100UL||xr_next>0x100UL)&&off<=xr_next)xr_lap=0; /* the fetcher is in this lap, behind the writes; .837 (B2/G7): off > 100h, as above */
  else if(!rok||rp<XR_GPU||rp>XR_GPU+XR_BYTES||xr_next+FETCH_MAX_BYTES+512UL+0x400UL>off){unsigned long t0=VX_tsc();int ok;vx3dn_xr_stat2[2]++;ok=fx_retire(1);rw_add(2,t0);if(!ok)return (fx_ring_dead||fault)?0:xr_open_x();}} /* v10.465 (review): a ring that hung in this wait is not started again (the group goes one-shot) */
 /* v10.405 (XP binary audit: XP never restarts on 444 bit 31; board, v10.404: it read clear after every wrap): counted only */
 /* v10.408: no longer read every group (opening groups took 5.3 microseconds a packet) */
 if(xr_state==1){if(fx_inflight&&!fx_retire_stop(1))return 0;if(fault||!xr_start())return 0;} /* .900L (R18_900K N01 B4): no ring start after a retire that failed (or an engine given up): the caller falls back as for a failed start */
 if(xr_state!=2)return 0;
 fx_gstart=XR_GPU+xr_next;
 {extern uint32_t vx3dn_ring_cached;vx3dn_ring_cached=xr_use_nt()?1UL:0UL;} /* .854 (43g) */
 ring_cpu=xr_use_nt()?(volatile uint32_t*)xr_stage:(volatile uint32_t*)(xr_lin+xr_next);ring_wordp=0;fx_gpackets=0;fx_nsum=0; /* v10.411: staged for MOVNTI */
 cap_max=FETCH_MAX_BYTES/4-128;fx_gring=2;
 return 1;
}
static void fx_open_group(void) {
 int ring;fx_powner=hdev_cur(); /* .849 (22f); .852 (39h): the sender of this group, its owner once kicked (the group in flight before it is retired first: a hang it shows is its own sender's) */
 ring=vx3dn_xr&&!fx_ring_dead; /* v10.383: not after a hang in the ring */
 if(ring&&xr_state>=0&&xr_setup()&&xr_open())return; /* v10.402: XP's ring */
 if(xr_state==2&&!fx_retire_stop(1)&&fault)return; /* XP's ring left for a one-shot group; .900L (R18_900K N01 B5): a retire that gave the engine up opens no group (the caller tests fault after the open) */
 if(fx_next+FETCH_MAX_BYTES>FX_BLOCK_BYTES)fx_next=0; /* v10.383: the block's last 256 bytes hold the fence */
 fx_gstart=vx3dn_cmd_off+fx_next;
 {extern uint32_t vx3dn_ring_cached;vx3dn_ring_cached=0;} ring_cpu=(volatile uint32_t*)(vx_status.fb_linear+fx_gstart);ring_wordp=0;fx_gpackets=0;fx_nsum=0; /* v10.291 */
 cap_max=FETCH_MAX_BYTES/4-16;fx_gring=0;
 if(!++va_gid||va_gid>0x7FFFFFFFUL)va_gid=1; /* v10.470: the one-shot group's number (vertex area slots) */
}
static void fx_batch_end(void) {
 while(ring_wordp&3)ring_put(0xCC000000UL);
 ring_put(0xFE020420UL);ring_put(0x41C);ring_put(0x00300000UL);ring_put(0xCC000000UL);
}
/* one packet's words at the group's end: 0, the emitter's refusal, or FETCH_DECLINED (it did not fit); on either the group is as before */
/* v10.286: fx_build's parts (TSC cycles / 256): [0] the state-cache compare, [1] the emitter, [2] keeping the state for the next compare,
 * [3] packets; TEXDBG 0xC8 reads them and the emitter's (vx3dn_eprof), 0xC9 reads and clears */
uint32_t vx3dn_bprof[4];
/* v10.473: indexed packets' time in the VxD, TSC cycles / 256 (vx3dn_ixp, vx_native3d_hw.c): [0] packets copied and validated in a batch,
 * [1] their copy-in, [2] their validation, [3] the emitter of those counted in [7] (the state, texture and program set-up, the vertices and indices), [4] the
 * vertex area's slot and the vertices written into it, [5] the index bursts, [6] the registers set back after, [7] packets drawn by index
 * with the profile on (vx3dn_tsc). TEXDBG BC CC reads [0..5], CD [6..7] and the retire causes 6 and 7, CE clears. */
extern uint32_t vx3dn_ixp[8];
static uint32_t tsc_fn(void) {return VX_tsc();}
static void movsd_fn(uint32_t *d,const uint32_t *s,uint32_t n) {vx_movsd(d,s,n);} /* v10.449: the emitter's block copy */
extern void (*vx3dn_copyw)(uint32_t *,const uint32_t *,uint32_t);
extern uint32_t (*vx3dn_tsc)(void),vx3dn_eprof[4];
/* v10.440: the command words by part (TEXDBG BC 9E-A1 read 6 words each, A2 clears and turns it on, A3 turns it off): [0] packets,
 * [1] those with their state set-up, [2] words in all, [3] state set-up, [4] texture set-up, [5] program set-up, [6] vertex words,
 * [7] the rest of the vertex part (burst heads, block headers, padding), [8] words before the set-up, [9] vertices, [10] triangles,
 * [11] strip vertices; a part the same words as that part of the last packet that had it: [12]/[13] set-ups and their words, [14]/[15]
 * texture set-ups, [16]/[17] program set-ups; [18] packets compared (the ring staged in cached memory: the words read back), [19]
 * packets with texture words, [20] with program words. */
uint32_t vx3dn_wstat[24];volatile uint32_t vx3dn_wprof;
static uint32_t wp_mk[4],wp_h[3],wp_n[3],wp_ok[3],wp_g0[4];
extern void (*vx3dn_mark)(uint32_t k);extern uint32_t vx3dn_geo[4];
static uint32_t wp_pos(void) {return ring_wordp+(vx3dn_wform&&vx3dn_wp>=(uint32_t*)ring_cpu+ring_wordp?(uint32_t)(vx3dn_wp-((uint32_t*)ring_cpu+ring_wordp)):0);}
static void wp_mark(uint32_t k) {if(k<4)wp_mk[k]=wp_pos();}
static void wp_part(uint32_t k,uint32_t a,uint32_t b,int readable) {
 uint32_t n=b-a,h=0x811C9DC5UL,j;
 vx3dn_wstat[3+k]+=n;if(!n||!readable)return;
 for(j=a;j<b;j++)h=((h<<5)|(h>>27))^ring_cpu[j];
 if(wp_ok[k]&&wp_n[k]==n&&wp_h[k]==h){vx3dn_wstat[12+2*k]++;vx3dn_wstat[13+2*k]+=n;}
 wp_ok[k]=1;wp_n[k]=n;wp_h[k]=h;
}
static void wp_packet(uint32_t at,const uint32_t *g0) {
 uint32_t total=ring_wordp-at,vstart=at,vw=vx3dn_geo[0]-g0[0];int readable=ring_cpu==(volatile uint32_t*)xr_stage;
 vx3dn_wstat[0]++;vx3dn_wstat[2]+=total;
 if(wp_mk[0]!=0xFFFFFFFFUL&&wp_mk[1]!=0xFFFFFFFFUL&&wp_mk[2]!=0xFFFFFFFFUL&&wp_mk[3]!=0xFFFFFFFFUL&&wp_mk[0]>=at&&wp_mk[0]<=wp_mk[1]&&wp_mk[1]<=wp_mk[2]&&wp_mk[2]<=wp_mk[3]&&wp_mk[3]<=ring_wordp) { /* .900L (R18_900K N01 B6): every marker set and in order (a path that left marker 1 or 2 unset hashed outside the packet) */
  vx3dn_wstat[1]++;vx3dn_wstat[8]+=wp_mk[0]-at;
  wp_part(0,wp_mk[0],wp_mk[1],readable);wp_part(1,wp_mk[1],wp_mk[2],readable);wp_part(2,wp_mk[2],wp_mk[3],readable);
  if(wp_mk[2]>wp_mk[1])vx3dn_wstat[19]++;if(wp_mk[3]>wp_mk[2])vx3dn_wstat[20]++;if(readable)vx3dn_wstat[18]++;
  vstart=wp_mk[3];}
 vx3dn_wstat[6]+=vw;{uint32_t vp=ring_wordp-vstart;vx3dn_wstat[7]+=vp>vw?vp-vw:0;}
 vx3dn_wstat[9]+=vx3dn_geo[1]-g0[1];vx3dn_wstat[10]+=vx3dn_geo[2]-g0[2];vx3dn_wstat[11]+=vx3dn_geo[3]-g0[3];
}
void vx3dn_wprof_set(int on) {uint32_t k;if(on){for(k=0;k<24;k++)vx3dn_wstat[k]=0;for(k=0;k<3;k++)wp_ok[k]=0;}vx3dn_wprof=on?1:0;}
volatile uint32_t vx3dn_ringcap=1;
static uint32_t fx_build_b(const vx3dn_packet *p,uint32_t *last);
static uint32_t fx_build(const vx3dn_packet *p,uint32_t *last) {uint32_t o=vx_smp_ph,r;vx_smp_ph=VX_SMP_PH_BUILD;r=fx_build_b(p,last);vx_smp_ph=o;return r;} /* .520 */
static uint32_t fx_build_b(const vx3dn_packet *p,uint32_t *last) {
 vx3dn_io io;uint32_t rc,at=ring_wordp,t0=PT(),tb;int same;
 extern uint32_t vx3dn_ix_stat[6],vx3dn_geo[4],vx3dn_ix16_stat[3],vx3dn_ix_res;const uint32_t ix1=vx3dn_ix_stat[1],ix2=vx3dn_ix_stat[2],ix3=vx3dn_ix_stat[3],g0=vx3dn_geo[0],g1=vx3dn_geo[1],g2=vx3dn_geo[2],g3=vx3dn_geo[3],
  h0=vx3dn_ix16_stat[0],h1=vx3dn_ix16_stat[1],h2=vx3dn_ix16_stat[2],ir=vx3dn_ix_res; /* .900L (R18_900K L04 B7): the index bursts' counts and the resident vertices too */ /* .849 (22j): the geometry counts too */ /* .564: a build that is not kept leaves the indexed counts as they were (an expansion that did not fit was counted as a packet drawn expanded) */
 cap_hdr=0;cap_err=0;cap_blocks=0;cap_skip=0;cap_form=0;
 vx3dn_wform=0;vx3dn_wend=0;vx3dn_cgroups=0; /* v10.282 */
 /* v10.287: the constant groups need only that a whole state set-up went to the engine in this state generation (the engine holds what
  * it was sent; vx3dn_state_gen counts everything that could change that), not the diff table */
 if(sd_gen!=vx3dn_state_gen){sd_gen=vx3dn_state_gen;sd_primed=0;} /* the engine's state is not known: start over */
 if(sd_primed&&vx3dn_cgroup)vx3dn_cgroups=3;
 {extern volatile uint32_t vx3dn_shadow;extern uint32_t vx3dn_sh_ok;vx3dn_sh_ok=sd_primed&&vx3dn_shadow?1UL:0UL;} /* (vx3dn_shadow: the linked tests' hook, .849) */ /* .525: the set-up's register shadow, only while primed in this generation */
 cap_flags=(fx_inflight||ring_wordp||(fx_gring==2&&vx3dn_ringcap))?0x10:0x110; /* v10.466 (review): ACCEL_D3D_RINGCAP (default 1; 0 = as before): in XP's ring the
  * first packet's command-regulator blocks go into the group's words as every later packet's do, not to 43C/440 directly while the ring
  * holds its paused fetcher (the group then ran only by the v10.382 quirk, and a lost kick only came back by the hang path). v10.231: no register writes under a draw in flight; v10.275: nor after another packet of the group (they would come before its words run) */
 io.context=0;io.read=cap_read;io.write=cap_write;io.read_fb=read_fb;io.write_fb=write_fb;io.milliseconds=ticks;
 fx_equal=0; /* .868 (SPD868): set only by a compare of this packet */
 tb=PT();same=fx_hint_same?(vx3dn_state_cache&&fx_prev_ok&&fx_prev_gen==vx3dn_state_gen):fx_same_state(p);fx_hint_same=0;fx_mirror=0;if(same)fx_equal=7; /* .872: SPD870 hard-coded */ /* .870 (SPD870, CRITIQUE_R9_868 S9a): proved equal (the hint or the compare): a miss forced after this (the CPU's touch, a draw that was not vertices-only) copies no range (the 1,220-byte copy) */ /* .850 (14l) */if(fx_cpu_touch&&same&&p->tex.enable)same=0; /* .856 (48a); .861 (REVIEW_860A 62q): cleared below once this packet put words in the ring (an empty draw left the next same-state packet without its strobe) */vx3dn_vertices_only=(uint32_t)same;if(!same&&vx_prof&&vx3dn_state_cache&&!(++vx3dn_miss_n&7))fx_classify(p); /* v10.429; .816 (review): only while profiling (2-3 us a call, every 8th miss) */vx3dn_tex_only=!same&&fx_tex_only(p)?1UL:0; /* v10.450; .877: SPD875V's merged classifier gone */vx3dn_tp_only=!same&&!vx3dn_tex_only?(uint32_t)fx_tp_only(p):0UL; /* .762; .763: 2 the raster tier */vx3dn_write_n=cap_write_n;vx3dn_reserve=cap_reserve;vx3dn_copyw=movsd_fn;vx3dn_v900_wait=vx3dn_chip900?cap_v900_wait:0;
 if(vx_prof){uint32_t t1=PT();vx3dn_bprof[0]+=(t1-tb+128)>>8;tb=t1;} /* .849 (REVIEW_848C 14i, 22o): the profile's sums only with it on */
 vx3dn_tsc=vx_prof?tsc_fn:0;{const int pf=vx_prof!=0;uint32_t e0=0,i7=0;if(pf){e0=vx3dn_eprof[0]+vx3dn_eprof[1]+vx3dn_eprof[2];i7=vx3dn_ixp[7];} /* .871 (SPD871, S18): read only for the profile */
 if(vx3dn_wprof){uint32_t k;for(k=0;k<4;k++){wp_mk[k]=0xFFFFFFFFUL;wp_g0[k]=vx3dn_geo[k];}vx3dn_mark=wp_mark;} /* v10.440 */
 rc=vx3dn_execute(p,&io,last);cap_close();vx3dn_mark=0;{extern uint32_t vx3dn_sh_ok;vx3dn_sh_ok=0;}if(same&&!vx3dn_vertices_only)same=0;vx3dn_vertices_only=0;if(vx3dn_tex_only&&!rc)vx3dn_texonly_stat[0]++;vx3dn_tex_only=0; /* v10.450 */if(vx3dn_tp_only&&!rc)vx3dn_tp_stat[0]++;vx3dn_tp_only=0; /* .762 */ /* v10.296: the emitter sent the whole state (Coarse Z) */vx3dn_write_n=0;vx3dn_reserve=0;vx3dn_copyw=0;vx3dn_v900_wait=0;vx3dn_cgroups=0;vx3dn_tsc=0;
 if(pf){uint32_t t1=PT(),d=(t1-tb+128)>>8,e=vx3dn_eprof[0]+vx3dn_eprof[1]+vx3dn_eprof[2]-e0;vx3dn_bprof[1]+=d;vx3dn_eprof[3]+=d>e?d-e:0;tb=t1;if(VX3DN_IS_IX(p->pre.on)&&vx3dn_ixp[7]!=i7)vx3dn_ixp[3]+=d;}} /* .881 (CRITIQUE_R12_880 R10-156): the slot form (PRE_SLOT) counted too, as hw counts ixp[7] */ /* v10.473; v10.476: only the packets whose parts were timed ([7]: drawn from a slot with the profile on), so the set-up is their emitter less their parts (an expanded packet counted in [3] but not in [4..6] made it wrong) */
 if(!rc&&!cap_err&&ring_wordp!=at)fx_cpu_touch=0; /* .861 (62q) */
 {extern uint32_t vx3dn_ix_voff;if(!rc&&!cap_err)vx3dn_ix_voff=0xFFFFFFFFUL;} /* .880 (R10-88): the slot's mark handed over once the capture is kept; a declined one keeps it for the register path's retry */
 if(rc||cap_err){ring_wordp=at;vx3dn_forget();vx3dn_ix_stat[1]=ix1;vx3dn_ix_stat[2]=ix2;vx3dn_ix_stat[3]=ix3;vx3dn_geo[0]=g0;vx3dn_geo[1]=g1;vx3dn_geo[2]=g2;vx3dn_geo[3]=g3;
  vx3dn_ix16_stat[0]=h0;vx3dn_ix16_stat[1]=h1;vx3dn_ix16_stat[2]=h2;vx3dn_ix_res=ir;return rc?rc:FETCH_DECLINED;} /* .900L (L04 B7) */
 /* v10.391 (review): an empty draw (clip of no area: vx3dn_execute returns before the state set-up) sends nothing: the state it
  * carried is not the engine's, so it neither primes the constant groups nor becomes the state the next draw is compared with */
 if(!same&&ring_wordp!=at&&sd_gen==vx3dn_state_gen)sd_primed=1;
 if(same)vx3dn_cache_stat[0]++;
 else if(ring_wordp!=at){uint32_t k=fx_prev_ok&&fx_prev_gen==vx3dn_state_gen?fx_equal:0;vx3dn_spd868_n[0]++;vx3dn_spd868_n[1]+=k; /* .868 (SPD868): the ranges found equal not copied again */for(;k<7;k++)copy_words((char*)&fx_prev+fx_ranges[k][0],(const char*)p+fx_ranges[k][0],fx_ranges[k][1]-fx_ranges[k][0]);fx_prev_gen=vx3dn_state_gen;fx_prev_ok=1;} /* v10.237: only the compared ranges; v10.232: the state the engine will hold */
 if(p->runs.n&&ring_wordp!=at&&fx_prev_ok){const vx3dn_texrun *r=&p->runs.r[p->runs.n-1]; /* .528: after texture runs the engine holds the last run's texture */
  fx_prev.tex.surface=r->surface;fx_prev.tex.filter=r->filter;fx_prev.tex.address_u=r->address_u;fx_prev.tex.address_v=r->address_v;fx_prev.mip=r->mip;}
 fx_mirror=fx_prev_ok&&fx_prev_gen==vx3dn_state_gen&&(same||ring_wordp!=at)&&!(p->runs.n&&ring_wordp!=at); /* .850 (14l): fx_prev is this packet's state */
 if(vx_prof){uint32_t t1=PT();vx3dn_bprof[2]+=(t1-tb+128)>>8;vx3dn_bprof[3]++;}
 if(!fx_gpackets){fx_gtgt=p->target.offset;fx_gdep=(p->z_enable||p->z_write)?p->depth.offset:0xFFFFFFFFUL;} /* v10.386 */
 fx_gpackets++;if(vx_prof)vx3dn_cache_stat[1]+=(PT()-t0+128)>>8;fx_note(p,ring_wordp-at); /* v10.291 */
 if(vx3dn_wprof)wp_packet(at,wp_g0); /* v10.440 */
 return 0;
}
/* v10.382: before a start at s, the words between where the fetcher's last ones ended and s (at a wrap: the block's end) are written over
 * with no-op words as the board ran them (VXRING 43): the ring's kick padding blocks after a ring, the one-shot padding pairs after a
 * one-shot group; at most 8 KB (the writes from 64/65 to 68 run with interrupts off, about 1 microsecond: 1.5 KB at most on the board) */
static uint32_t fx_wipe_gap(uint32_t s) { /* v10.383: 0 nothing to write over, 1 written over, 2 the old position not known, 3 off */
 uint32_t p=fx_pend,blk=vx3dn_cmd_off,end=vx3dn_cmd_off+FX_BLOCK_BYTES,to;volatile uint32_t *w;
 if(p==0xFFFFFFFFUL||p<blk||p>=end){vx3dn_gap_stat[2]++;return 2;}
 to=p<=s?s:end;if(to-p>8192UL)to=p+8192UL;
 p=(p+7)&~7UL;if(to<=p)return 0;w=(volatile uint32_t*)(vx_status.fb_linear+p);vx3dn_gap_stat[0]++;
 for(;p+8<=to;p+=8){*w++=0xCCCCCCC0UL;*w++=0xDDD00000UL;vx3dn_gap_stat[1]+=2;}
 publish();fx_wc_flush(p);return 1;
}
/* v10.383: the fence: a 1x1 2D solid fill at FX_FENCE_OFF in the colour seq (as VXRING's fill packet) */
static void fx_fill_put(uint32_t seq,uint32_t at) {
 uint32_t depth=hda->bpp==16?0x100UL:0x300UL,k;
 static const uint32_t reg[13]={0x04,0x08,0x14,0x1C,0x30,0x48,0x58,0x5C,0x20,0x4C,0x0C,0x10,0x00};uint32_t val[13];
 val[0]=depth;val[1]=(256UL>>3)<<16;val[2]=at>>3;val[3]=0;val[4]=0;val[5]=0;val[6]=seq&0xFFFFUL;val[7]=0;val[8]=0;
 val[9]=seq&0xFFFFUL;val[10]=0;val[11]=0;val[12]=0xF0002001UL;
 /* .885 (T884): S89's local-pointer form dumped (-0.02%, 3 rows slower on the VX855) */
 while(ring_wordp&3)ring_put(0xCC000000UL);
 ring_put(0xFE000000UL);ring_put(13);ring_put(0);ring_put(0xCC000000UL);
 for(k=0;k<13;k++){ring_put(reg[k]);ring_put(val[k]);}
}
static void fx_fence_put(uint32_t seq) {fx_fill_put(seq,FX_FENCE_OFF);vx3dn_rf_stat[0]++;}

static uint32_t xr_tick;

static uint32_t xr_kick(int async,uint32_t *last) { /* s3ginv 0xBC60A-0xBC74F */
 uint32_t k,seq,start=fx_gstart,pause,rc,t=PT();unsigned long f;
 seq=fx_seq+1;if(fx_rfenced)fx_fence_put(seq);
 fx_batch_end();
 for(k=0;k<4;k++)ring_put(0xCCC00004UL);while((ring_wordp*4)&0xFF)ring_put(0xCCC00004UL); /* .885 (T884): S89's rep stosd dumped */
 pause=start+ring_wordp*4-0x10;
 XP_ADD(1,t);t=PT();
 if(ring_cpu==(volatile uint32_t*)xr_stage){if(ring_wordp)xr_copy((uint32_t*)(xr_lin+start-XR_GPU),xr_stage,ring_wordp);fx_sfence();vx3dn_xr_stat[11]=5;vx3dn_xr_unit[VX_XR_UNIT_NTWORDS]+=ring_wordp;} /* v10.411 */
 else xr_flush(start-XR_GPU,pause+0x10-XR_GPU);
 XP_ADD(2,t);t=PT();
 if(fx_rfenced&&fx_2d_dirty){for(k=0;k<14;k++)fx_2d[k]=read_mmio(0,fx_2d_reg[k]);vx3dn_xr_prof[8]++;} /* the 2D registers as they are now are what the next fence puts back */
 fx_2d_dirty=0;
 XP_ADD(3,t);t=PT();
 VX3DN_ev(1,seq&0xFFFFUL);
 if(xr_after_wrap){uint32_t *r=&vx3dn_xr_stat[62];xr_after_wrap=0;xr_wrapgrp=1; /* v10.405: the fetcher before the first kick after a wrap (the last one's) */
  r[0]=read_mmio(0,0x43C);r[1]=read_mmio(0,0x43C);r[2]=read_mmio(0,0x444);r[3]=read_mmio(0,0x45C);r[4]=read_mmio(0,0x464);r[5]=read_mmio(0,0x400);}
 vx3dn_stage=3; /* .875 (R10-65): the ring's kick */
 f=VX_irq_save();
 write_mmio(0,0x41C,0x00100000UL);write_mmio(0,0x420,0x64000000UL|(pause&0xFFFFFFUL));write_mmio(0,0x420,0x65000000UL|(pause>>24));
 VX_irq_restore(f);
 XP_ADD(4,t);t=PT();vx3dn_xr_prof[10]++;
 xr_pend=pause+0x10;vx3dn_xr_stat[5]++;vx3dn_ring_stat[1]++;
 {uint32_t *e=fx_trace[fx_tn&63],v=0,k2;fx_seq=seq;xr_tick=xr_now(); /* the recorder, as the ring in video memory; v10.448: xr_now */
  for(k2=0;k2<fx_nsum;k2++)v+=fx_sum[k2][0]>>24;
  e[0]=(seq&0xFFFFUL)|((fx_rkicks?0UL:1UL)<<16)|((async?0UL:1UL)<<19)|((uint32_t)fx_rfenced<<20)|((fx_gpackets>255?255UL:fx_gpackets)<<24);
  e[1]=start;e[2]=pause;e[3]=ring_wordp;e[4]=(v&0xFFFFUL)|((xr_tick&0xFFFFUL)<<16);e[5]=0; /* v10.408: one clock call and no register read a kick (the recorder took 5.6 microseconds a packet) */
  e[6]=fx_nsum?fx_sum[0][0]:0;e[7]=fx_nsum?fx_sum[0][1]:0;e[8]=fx_gtgt;e[9]=fx_gdep;fx_tn++;fx_rkicks++;}
 {fx_owner=fx_inflight&&fx_owner!=fx_powner?0:fx_powner;fx_inflight=1;fx_t0=xr_tick; /* .871 (CRITIQUE_R9_868_B U8, checked: XP's ring kicks a group
  * while earlier ones are still in flight): groups of two programs in flight name no owner, so a hang strikes nobody (gave_owner's
  * ownerless path), not the last sender */fx_nfly=fx_nsum;if(fx_nsum)copy_words(fx_fly,fx_sum,fx_nsum*24);} /* .872: SPD871 hard-coded */ /* .871 (SPD871, S20): one REP MOVSD (the same layout) */
 rc=VX3DN_OK;XP_ADD(5,t);
 xr_next=(xr_next+ring_wordp*4+255)&~255UL;
 if(async)vx3dn_fetch_stat[5]++;
 else {uint32_t t2=PT();rc=xr_retire(1,0)?VX3DN_OK:fault?VX3DN_LOST:VX3DN_RECOVERED;vx3dn_bat_prof[2]+=(PT()-t2+128)>>8;*last=last_status;} /* v10.465 (review): xr_retire reset the engine for a hung group (or lost the device); RECOVERED, not LOST, so the caller does not reset it a second time */
 vx3dn_bat_prof[3]++;vx3dn_fetch_stat[0]+=fx_gpackets;vx3dn_fetch_stat[1]+=ring_wordp;if(ring_wordp>vx3dn_fetch_stat[4])vx3dn_fetch_stat[4]=ring_wordp;
 if(fx_gpackets>vx3dn_batch_stat[3])vx3dn_batch_stat[3]=fx_gpackets;
 if(rc)vx3dn_forget();
 fx_gpackets=0;
 return rc;
}
static uint32_t fx_start_b(int async,uint32_t *last);
static uint32_t fx_start(int async,uint32_t *last) {uint32_t o=vx_smp_ph,r;vx_smp_ph=VX_SMP_PH_KICK;r=fx_start_b(async,last);vx_smp_ph=o;return r;} /* .520 */
static uint32_t fx_start_b(int async,uint32_t *last) {
 uint32_t rc,start=fx_gstart,end=vx3dn_cmd_off+FX_BLOCK_BYTES,pause,t1;
 if(fx_gring==2)return xr_kick(async,last); /* v10.402 */
 fx_batch_end();
 while((ring_wordp*4)&0x1F){ring_put(0xCCCCCCC0UL);ring_put(0xDDD00000UL);}
 pause=start+ring_wordp*4-4;
 publish(); /* the captured words out of the CPU's write-combining buffers */
 fx_wc_flush(pause+4); /* v10.390 */
 t1=PT();
 /* v10.281 (board, VXDX7 --texture): the draw before is retired here; when it hung, this group was lost with it (the caller reset the
  * engine and the packets it had counted as taken were never drawn: the draw after VXDX7's hang test read black, the hang itself was
  * only seen one draw late). The engine is reset here and the caller builds the group again on the reset engine (FX_REBUILD): the
  * group was built for the engine state the hung draw left (its command-regulator blocks left out, the state cache). A reset that
  * fails loses the device here (fault: the caller does not reset again). */
 if(!fx_retire_stop(0)) {
  vx3dn_forget();
  if(recover_once()&&engine_reset()){vx3dn_rec[0]++;vx3dn_forget();return FX_REBUILD;}
  vx3dn_rec[1]++;rec_fail();return VX3DN_LOST;
 }
 vx3dn_cache_stat[2]+=(PT()-t1+128)>>8;
 fx_wipe_gap(start); /* v10.382 */
 vx3dn_stage=3; /* .875 (CRITIQUE_R10_872 R10-65): the group goes to the engine now: its packets count as sent from here */
 {unsigned long f=VX_irq_save();
 write_mmio(0,0x41C,0x00100000UL);
 write_mmio(0,0x420,0x60000000UL|(start&0xFFFFFFUL));write_mmio(0,0x420,0x61000000UL|(start>>24));
 write_mmio(0,0x420,0x62000000UL|(end&0xFFFFFFUL));write_mmio(0,0x420,0x63000000UL|(end>>24));
 write_mmio(0,0x420,0x64000000UL|(pause&0xFFFFFFUL));write_mmio(0,0x420,0x65000000UL|(pause>>24)|0x200UL);
 write_mmio(0,0x420,0x680A0001UL);
 VX_irq_restore(f);}
 fx_pend=pause+4;
 if(async){fx_owner=fx_inflight&&fx_owner!=fx_powner?0:fx_powner;fx_inflight=1;va_started=va_gid&0x7FFFFFFFUL;fx_t0=xr_now();rc=VX3DN_OK;vx3dn_fetch_stat[5]++;fx_nfly=fx_nsum;if(fx_nsum)copy_words(fx_fly,fx_sum,fx_nsum*24);} /* .871 (SPD871, S20) */
 else {uint32_t t2=PT();
  rc=fetch_idle(last)?VX3DN_OK:VX3DN_LOST;if(rc==VX3DN_OK)rec_good++; /* .694: a synchronous one-shot group finished (recover_once) */vx3dn_bat_prof[2]+=(PT()-t2+128)>>8;
  write_mmio(0,0x41C,0x00100000UL);write_mmio(0,0x420,0x680A0000UL);
  if(rc){vx3dn_fetch_stat[3]++;hang_note(*last,fx_sum,fx_nsum);}}
 vx3dn_bat_prof[3]++; vx3dn_fetch_stat[0]+=fx_gpackets;vx3dn_fetch_stat[1]+=ring_wordp;if(ring_wordp>vx3dn_fetch_stat[4])vx3dn_fetch_stat[4]=ring_wordp;
 if(fx_gpackets>vx3dn_batch_stat[3])vx3dn_batch_stat[3]=fx_gpackets;
 if(rc)vx3dn_forget();
 fx_next=(fx_next+ring_wordp*4+255)&~255UL;fx_gpackets=0;
 return rc;
}
/* .564: an indexed packet that found no free slot in the vertex area is drawn with its indices expanded inline; one of more than some
 * 790 indices is then more words than a fetch group holds, even alone, and went through the registers after the ring was stopped
 * (correct, and many times slower). The slots were busy only because the groups that read them are in flight: the work in flight is
 * waited for, every slot is free, and the packet is built again by index. vx3dn_ix_wait: [0] packets drawn so, [1] of them still too
 * large after it (through the registers as before). */
uint32_t vx3dn_ix_wait[2];
static uint32_t fx_build(const vx3dn_packet *p,uint32_t *last);
static uint32_t fx_ix_again(const vx3dn_packet *p,uint32_t *last) {
 uint32_t rc;
 /* .611 (board, .609 on the VX900, Quake 2, 120 s: 1076 packets waited here and all 1076 then went through the registers, about 12 ms
  * each): the VX900 has no vertex area (vx_native3d_hw.c: its indexed packets are always expanded), so the wait frees nothing and the
  * second build is the first again. There the packet gets a group of the largest size instead (80 KB, what the staging buffer and
  * the command block hold; 1920 indices expanded are about 20,000 words): in the ring no wait at all, in a one-shot group the wait
  * a one-shot start makes anyway. */
 /* .726 (outside review of .723): since .627 the VX900 draws by index from the vertex area too, so the wait frees slots there as on the
  * other chips: the same retire and second build first; only a packet that still does not fit (expanded, larger than a group) takes
  * the 80 KB group as .611 did */
 if(!fx_retire(0))return VX3DN_LOST;
 if(vx3dn_chip900){uint32_t kb=vx3dn_fetch_kb;
  fx_open_group();if(fault)return VX3DN_LOST;rc=fx_build(p,last);if(rc!=FETCH_DECLINED){vx3dn_ix_wait[0]++;return rc;}
  vx3dn_fetch_kb=80UL;fx_open_group();vx3dn_fetch_kb=kb;if(fault)return VX3DN_LOST; /* .694: the ring's start gave the engine up (rec_fail) */
  vx3dn_ix_wait[0]++;rc=fx_build(p,last);if(rc==FETCH_DECLINED)vx3dn_ix_wait[1]++;
  return rc;}
 vx3dn_ix_wait[0]++;fx_open_group();if(fault)return VX3DN_LOST;rc=fx_build(p,last);if(rc==FETCH_DECLINED)vx3dn_ix_wait[1]++;
 return rc;
}
static uint32_t fetch_draw(const vx3dn_packet *p,uint32_t *last,int async) {
 uint32_t rc,t0=PT(),vo_keep,vn_keep;
 if(!fx_inflight&&!fetch_idle(last))return VX3DN_LOST; /* what the register path's first wait does (with a draw in flight: before the start) */
 fx_open_group();if(fault)return VX3DN_LOST; /* .694 (review of .693): a ring start that hit the reset limit set fault; no one-shot group after it */
 {extern uint32_t vx3dn_ix_voff,vx3dn_ix_vn;vo_keep=vx3dn_ix_voff;vn_keep=vx3dn_ix_vn;} /* .880 (review of .880, R10-88): the slot's mark as validate_x left it, for a rebuild */
 rc=fx_build(p,last);
 if(rc==FETCH_DECLINED&&VX3DN_IS_IX(p->pre.on)&&(fx_inflight||vx3dn_chip900))rc=fx_ix_again(p,last); /* .564; .611: the VX900 */
 if(rc==FETCH_DECLINED){vx3dn_fetch_stat[2]++;return rc;}
 if(rc)return rc; /* the emitter's own refusals (its waits read idle here) */
 rc=fx_start(async,last);
 if(rc==FX_REBUILD) { /* v10.281: the draw before hung; the engine was reset: this draw again, whole, on the reset engine */
  {extern uint32_t vx3dn_ix_voff,vx3dn_ix_vn;vx3dn_ix_voff=vo_keep;vx3dn_ix_vn=vn_keep;} /* .880 (review of .880, R10-88): the build kept the capture and handed the mark over, but nothing was kicked: the rebuild (no new validation) must find the same slot (its vertices are still there: a reset leaves video memory), not pre.w, which holds vertex 0 only */
  fx_open_group();if(fault)return VX3DN_LOST;rc=fx_build(p,last);
  if(rc==FETCH_DECLINED){vx3dn_fetch_stat[2]++;return rc;}
  if(rc)return rc;
  rc=fx_start(async,last);if(rc==FX_REBUILD)rc=VX3DN_LOST; /* nothing is in flight now */
 }
 vx3dn_cache_stat[3]+=(PT()-t0+128)>>8;
 return rc;
}
/* v10.275: several draw packets in one call (VX_IOCTL_3DN_SUBMITN): one entry, one sequencer open and close, the packets' words built
 * one after another into fetch groups (FX_PACKET_WORDS kept free for the next one; a group that is full is started and the next one
 * is built while it runs), one start a group. Offscreen draw packets only (VXGL queues nothing else). *done = the packets taken (a
 * refused one stops the batch: the ones before it are sent, its result is returned). Without the fetcher every packet goes alone. */
static uint32_t fx_vhdr[27]; /* .524: the header (range 0) of the last packet validated in a batch call */
typedef char fx_vhdr_size_check[sizeof(fx_vhdr)==offsetof(vx3dn_packet,vertex_count)?1:-1]; /* .524: the header compare covers range 0 exactly */
/* .528 (.529: always; TEXDBG BC FA reads the counts): the batch call's open and close of the sequencer (SR10 bit 0, SR1A bit 3,
 * SR1E bit 0: the 3D engine ungated) write a register only when it does not already hold the value, and the clock check (SR3C) shares the
 * open's interrupts-off section; with all three already set (the common case: async draws depend on it) the close does nothing. Every
 * VGA sequencer access is two port I/Os (the open and close made up to 27, about 23 us a call with the dispatch, cookbook 31.3).
 * vx3dn_seq_stat: [0] batch calls opened, [1] writes left out at the open, [2] closes with nothing to put back */
uint32_t vx3dn_seq_stat[3];
static const vx3dn_packet *bad_src; /* .527 */
static uint32_t batch_impl(const vx3dn_packet *ps,uint32_t n,uint32_t *done,const uint32_t *wo,uint32_t nwo) {
 vx3dn_info i;vx3dn_io io;uint32_t sub_t[4],rc=VX3DN_OK,r2,base,k,gfirst=0,gdone=0,gsub=0,gtri=0,cp_k=0xFFFFFFFFUL,mirror_k=0xFFFFFFFFUL;int geo_k=0; /* .850 (14l) */ /* .524: cp_k = the packet request_copy holds, validated */unsigned long f;unsigned char old,unlock,a,b,locked;int opened=0,async=0,grp=0,excluded=0;
 int ex_hdr_ok=0; /* .883 (S88) */
 *done=0;sub_t[0]=PT();sub_t[1]=sub_t[2]=sub_t[3]=0;SMP_PH(VX_SMP_PH_B_ENTER); /* .526 */
 xr_prealloc(); /* .713: before the engine lock */
 cs_enter();epoch_check();if(VX_setmode_busy()){cs_leave();return VX3DN_BUSY;} /* .888 (CRITIQUE_R14D_886 R10-267b): a mode set is running: busy (the program retries) */
 if(GB_BENCHED_ME()){vx3dn_giveup_guard[4]++;cs_leave();return VX3DN_LOST;} /* .871 (R9-29): as submit_impl */
 if(q_owner){const uint32_t qr=q_before_draw();if(qr){cs_leave();return qr;}} /* .849 (16e, 24a): under this lock (no clear in a batch here) */
 {int b3=VX3D_lab_busy()||(int)fault,b2=b3?0:VX2D_busy();
  if(b3||b2) {rc=(fault||VX2D_lost())?VX3DN_LOST:VX3DN_BUSY;if(rc==VX3DN_BUSY)last_result=VX3DN_BUSY|1UL<<8|(b3?1UL:2UL)<<16;cs_leave();return rc;}}
 epoch_check(); /* .855 (REVIEW_853B 47e): VX2D_busy can itself reset the engine (a pending async blit timed out): the state cache forgotten after it too */
 if(vx_flip_old_front!=0xFFFFFFFFUL){uint32_t k2,j; /* .900L (R18_900K N02 B3): under the lock (flips are made under it) each packet's wait checked again: one
  * not taken before the lock (a flip made meanwhile) answers BUSY, nothing sent; the program sends the batch again and waits then */
  for(k2=0;k2<n;k2++){const uint32_t need=front_wait_off(&ps[k2],0);if(need==FW_NONE)continue;for(j=0;j<nwo&&wo[j]!=need;j++);
   if(j==nwo){vx3dn_fw_busy[1]++;last_result=VX3DN_BUSY|2UL<<8|4UL<<16;cs_leave();return VX3DN_BUSY;}}}
 running=1;info_x(&i,1);
 base=vx_status.bar1&0xFFFFFFF0UL;
 if((vx_status.bar1&15)||base<0x100000UL||base>0xFFC00000UL) {rc=VX3DN_LOST;goto done;}
 if(!mapped) {const uint32_t m_=_MapPhysToLinear(base,0x400000UL,0);if(m_&&m_!=0xFFFFFFFFUL)mapped=m_;} /* E776 (outside audit, VXD-8): never a failed mapping in the shared word, not for a moment */
 if(!mapped||mapped==0xFFFFFFFFUL) {mapped=0;rc=VX3DN_LOST;goto done;}
 sub_t[1]=PT();SMP_PH(VX_SMP_PH_B_OPEN); /* .526 */
 f=VX_irq_save();old=inp(0x3C4);unlock=sr(0x10);vx3dn_seq_stat[0]++;
 if(!(unlock&1))sw(0x10,(unsigned char)(unlock|1));else vx3dn_seq_stat[1]++; /* .528: a write of the value the register holds is left out */
 a=sr(0x1A);b=sr(0x1E);
 if((a&0x42)||(sr(0x4E)&0x30)) {busy_why=2UL<<8|(uint32_t)a<<16|(uint32_t)sr(0x4E)<<24;if(!(unlock&1))sw(0x10,unlock);outp(0x3C4,old);VX_irq_restore(f);rc=VX3DN_BUSY;goto done;}
 if(!(a&8))sw(0x1A,(unsigned char)(a|8));else vx3dn_seq_stat[1]++;
 if(!(b&1))sw(0x1E,(unsigned char)(b|1));else vx3dn_seq_stat[1]++;
 opened=1;
 locked=sr(0x3C);outp(0x3C4,old);VX_irq_restore(f); /* .528: the clock check in the same section */
 if(!(locked&0x10)) {busy_why=3UL<<8|(uint32_t)locked<<16;rc=VX3DN_BUSY;goto finish;}
 async=vx3dn_async&&(a&8)&&(b&1);
 io.context=0;io.read=read_mmio;io.write=write_mmio;io.read_fb=read_fb;io.write_fb=write_fb;io.milliseconds=ticks;
 sub_t[2]=PT();
 publish();
 if(!fx_inflight&&!fetch_idle(&last_status)){rc=VX3DN_LOST;goto lost;}
 vx3dn_batch_stat[0]++;SMP_PH(VX_SMP_PH_B_LOOP); /* .526 */
 /* v10.281: a start that finds the draw before hung (FX_REBUILD: the engine was reset) builds its group again from the group's first
  * packet: gfirst, and what was counted for the group (gdone, gsub, gtri) taken back */
 k=0;
again:
 mirror_k=0xFFFFFFFFUL; /* .850 (14l): a rebuild starts over */
 for(;k<n;k++) {
  const vx3dn_packet *p=(const vx3dn_packet*)((const char*)ps+k*sizeof(vx3dn_packet));
  if(p->cb!=sizeof(*p)||p->op!=VX3DN_DRAW){rc=VX3DN_BAD_PACKET;bad_vline=__LINE__;bad_src=p;break;} /* .527: bad_src, the caller's packet (not copied) */
  {uint32_t t0=PT(),t1;int geo;SMP_PH(VX_SMP_PH_COPY);cp_defer=1;copy_packet_d(&request_copy,p,k&&cp_k==k-1);cp_defer=0;t1=PT();if(vx_prof)vx3dn_bat_prof[0]+=(t1-t0+128)>>8; /* .883 (CRITIQUE_R12_880C S87, live A/B S87): the per-packet sums only while profiling (PT() is 0 then: they added 0) */
   SMP_PH(VX_SMP_PH_VALID);cp_k=0xFFFFFFFFUL;if(request_copy.cb!=sizeof(request_copy)||request_copy.op!=VX3DN_DRAW||(request_copy.clear_flags&VX3DN_DRAW_CLEAR)){rc=VX3DN_BAD_PACKET; /* .706 (a review of .703): a draw with a clear is not a batch's (batch_entry sends those alone, reading the caller's packet; the copy is checked again) */ bad_vline=__LINE__;SMP_PH(VX_SMP_PH_B_LOOP);break;} /* .524: cb and op checked again on the copy (the check above reads the caller's memory: a packet changed meanwhile could bring a V1 or clear packet into the batch path) */ /* .524: the state deltas (copy_packet_d); every range kept and the header unchanged: the state's checks not again */
   geo=cp_same==VX3DN_SAME_MASK&&!vx_cmpsd(&request_copy,fx_vhdr,sizeof(fx_vhdr)>>2);if(geo)vx3dn_delta_stat[3]++;geo_k=geo;
   rc=geo?vx3dn_validate_geo(&request_copy,&i):vx3dn_validate(&request_copy,&i);if(!rc){cp_k=k;if(!geo)copy_words(fx_vhdr,&request_copy,sizeof(fx_vhdr));}SMP_PH(VX_SMP_PH_B_LOOP);if(vx_prof){uint32_t t2=PT();vx3dn_bat_prof[1]+=(t2-t1+128)>>8;
   if(VX3DN_IS_IX(request_copy.pre.on)){vx3dn_ixp[1]+=(t1-t0+128)>>8;vx3dn_ixp[2]+=(t2-t1+128)>>8;}}if(VX3DN_IS_IX(request_copy.pre.on))vx3dn_ixp[0]++;}if(rc)break; /* (ixp[0], the indexed packets' count, kept either way) */ /* v10.473 */
  if(vx3dn_prefetch&&k+1<n){if(fx_sse<0)fx_sse=fx_cpuid_ok()?(int)((fx_cpuid1_edx()>>25)&1):0;if(fx_sse)fx_prefetch_packet((const vx3dn_packet*)((const char*)p+sizeof(vx3dn_packet)));} /* v10.412 */
  /* v10.368 (audit N8): a draw on the primary's memory (every other frame of a flip chain) is taken too: the cursor is excluded from
   * the first such packet to the end of the batch, and the batch's last group is then started synchronously (as a single draw there:
   * the cursor is drawn again only once the engine is done). It was refused (BAD_PACKET; the HAL sent the primary's packets alone). */
  if(!geo_k)ex_hdr_ok=0; /* .883 (CRITIQUE_R12_880C S88; .884 hard-coded, T883 a win on both boards): a packet whose header (target included) is the last checked one's (geo_k) and found no cursor is not asked again */
  if(!excluded&&!(geo_k&&ex_hdr_ok)){if(VESA_draw_needs_exclusion(request_copy.target.offset,request_copy.target.pitch*request_copy.target.height)){FBHDA_access_begin(0);excluded=1;}else ex_hdr_ok=1;} /* v10.371: only when the cursor may be on it (was: offset 0) */
  if(!grp){fx_open_group();if(fault){rc=VX3DN_LOST;break;} /* .694: no one-shot group after a ring start gave the engine up */grp=1;gfirst=k;gdone=*done;gsub=submitted;gtri=triangles;}
  else if(fx_gpackets&&ring_wordp+FX_PACKET_WORDS+request_copy.runs.n*FX_RUN_WORDS>cap_max){vx3dn_batch_stat[2]++;rc=fx_start(1,&last_status);grp=0;
   if(rc==FX_REBUILD){k=gfirst;*done=gdone;submitted=gsub;triangles=gtri;rc=VX3DN_OK;bad_src=0;bad_vline=0;goto again;} /* .849 (14h): an earlier packet's refusal marks cleared */
   if(rc)break;fx_open_group();if(fault){rc=VX3DN_LOST;break;}grp=1;gfirst=k;gdone=*done;gsub=submitted;gtri=triangles;}
  fx_hint_same=geo_k&&k&&mirror_k==k-1&&fx_mirror; /* .850 (14l) */
  rc=fx_build(&request_copy,&last_status);
  if(rc==FETCH_DECLINED&&fx_gpackets){vx3dn_batch_stat[2]++;rc=fx_start(1,&last_status);grp=0;
   if(rc==FX_REBUILD){k=gfirst;*done=gdone;submitted=gsub;triangles=gtri;rc=VX3DN_OK;bad_src=0;bad_vline=0;goto again;} /* .849 (14h): an earlier packet's refusal marks cleared */
   if(rc)break;fx_open_group();if(fault){rc=VX3DN_LOST;break;}grp=1;gfirst=k;gdone=*done;gsub=submitted;gtri=triangles;rc=fx_build(&request_copy,&last_status);}
  if(rc==FETCH_DECLINED&&VX3DN_IS_IX(request_copy.pre.on)&&(fx_inflight||vx3dn_chip900)){rc=fx_ix_again(&request_copy,&last_status);grp=rc==VX3DN_OK;if(grp){gfirst=k;gdone=*done;gsub=submitted;gtri=triangles;}} /* .564: by index once the slots are free (fx_ix_again) */
  if(rc==FETCH_DECLINED) { /* too many words for a fetch even alone (the group is empty): through the registers, as a single draw */
   vx3dn_fetch_stat[2]++;grp=0;
   /* .704 (review by another model of .703): a prepacked packet whose words were left in the caller's memory (ONECOPY: the emitter
    * copies and checks them into the fetch block) is checked by the emitter as it writes them; on the registers that is a vertex at a
    * time after the burst's head, so a failing vertex left a burst short of its words and the engine waiting for them. Here they are
    * copied into the packet first and checked whole, before any register is written. */
   if(vx3dn_vsrc_pkt==&request_copy){const uint32_t lim=VX3DN_IS_IX(request_copy.pre.on)?VX3DN_IX_VERTICES:VX3DN_MAX_VERTICES,nv=request_copy.vertex_count<=lim?request_copy.vertex_count:lim; /* .881 (CRITIQUE_R12_880 R10-146): an indexed packet's deferred words are up to 512 vertices (copy_packet_d defers them to VX3DN_IX_VERTICES): clamped to 192, vertices 192 and up were an earlier packet's */
    copy_words(request_copy.pre.w,vx3dn_vsrc,nv*40);vx3dn_vsrc_pkt=0;vx3dn_vsrc=0;
    if(vx3dn_validate(&request_copy,&i)){rc=VX3DN_BAD_PACKET;bad_vline=__LINE__;break;}}
   if(!fx_retire_stop(0))rc=VX3DN_LOST;else{vx3dn_reg_draws++;vx3dn_forget();rc=vx3dn_execute(&request_copy,&io,&last_status);
    {extern uint32_t vx3dn_stage;if(rc==VX3DN_LOST&&vx3dn_stage>=3){submitted++;(*done)++;}}} /* .869 (CRITIQUE_R8_866_U2 6): stage 2 is the register path's state, before any primitive: sent again */ /* .861 (REVIEW_860C 64f): only a packet past stage 1's idle check (the first thing vx3dn_execute does, before any word) wrote to the engine; one that failed there is sent again after the reset */ /* .856 (REVIEW_854C 53f): the packet that hung the engine is counted done, as the single draw's is: the reset's RECOVERED no longer has the caller send it again (it hung again) */
  }
  mirror_k=!rc&&fx_mirror?k:0xFFFFFFFFUL; /* .850 (14l) */
  if(rc)break;
  submitted++;triangles+=packet_triangles(&request_copy);(*done)++;vx3dn_batch_stat[1]++;
 }
 SMP_PH(VX_SMP_PH_B_CLOSE); /* .526 (the last group's start sets its own phase) */
 if(grp&&fx_gpackets){vx3dn_batch_stat[2]++;r2=fx_start(async&&!excluded,&last_status);
  if(r2==FX_REBUILD){grp=0;k=gfirst;*done=gdone;submitted=gsub;triangles=gtri;rc=VX3DN_OK;bad_src=0;bad_vline=0;goto again;} /* .849 (14h): an earlier packet's refusal marks cleared */
  if(r2==VX3DN_LOST||r2==VX3DN_RECOVERED||!rc)rc=r2;} /* .900L (R18_900K N02 B5): an engine recovery in the last group's start wins over a packet's refusal (the program learns its state is gone; the refused packet is past *done and comes back refused again) */
 vx3dn_cache_stat[3]+=(PT()-sub_t[2]+128)>>8; /* v10.276: the fetcher log's "in all" for batches too */
lost:
 if(rc==VX3DN_LOST) {
  /* as a single draw: never replay, never race a hung engine */
  if(fault) ; /* v10.281: fx_start's reset already failed and lost the device */
  else if(recover_once()&&engine_reset()){vx3dn_rec[0]++;vx3dn_forget();rc=VX3DN_RECOVERED;}
  else{vx3dn_rec[1]++;rec_fail();}
 } else publish();
 sub_t[3]=PT();
finish:
 /* .849 (REVIEW_848C 22d): with the clocks off at entry (async 0) an intermediate group may still run (a batch that broke right after a
  * split); it is retired before the restore below gates the clocks under it */
 if(opened&&!async&&fx_inflight&&!fault&&!fx_retire(1)&&rc!=VX3DN_LOST)rc=fault?VX3DN_LOST:VX3DN_RECOVERED; /* (review: a retire that failed into fault answers LOST, as the excluded block does) */
 if(excluded){if(!fault&&fx_inflight&&!fx_retire(1)&&!fault&&rc!=VX3DN_LOST)rc=VX3DN_RECOVERED;if(fault)rc=VX3DN_LOST;} /* .883 (R10-183): the excluded retire before the sequencer / SR10 restore (a retire with the clocks gated under it); FBHDA_access_end after it */
 if(opened&&(!(a&8)||!(b&1)||!(unlock&1))) { /* .528: nothing to put back when every register already held what the open wrote */
  f=VX_irq_save();old=inp(0x3C4);
  if(!fault){if(!(b&1))sw(0x1E,b);if(!(a&8))sw(0x1A,a);}
  if(!(unlock&1))sw(0x10,unlock);outp(0x3C4,old);VX_irq_restore(f);
 } else if(opened)vx3dn_seq_stat[2]++;
 if(excluded)FBHDA_access_end(0); /* .849 (REVIEW_848C 22e): a retire that found a hang and reset the engine answers RECOVERED (its group was thrown away), not OK */ /* .678: the bracket is always closed (a fault left fb_lock_cnt raised for good: no pointer, no async blits; cursor_show draws nothing while lost) */ /* v10.368: as a single draw on the primary. v10.466 (review): a group started
  * asynchronously within the batch (a group split) is finished before the cursor is drawn again: a batch that ended early (a bad
  * packet after a split) left one running */
done:
 if(rc==VX3DN_BAD_PACKET){const vx3dn_packet *q=bad_src?bad_src:&request_copy; /* .527: the packet refused, with its index */
  bad_note(2,k,n,q,!bad_src&&cp_same==VX3DN_SAME_MASK&&!vx_cmpsd(&request_copy,fx_vhdr,sizeof(fx_vhdr)>>2));}
 bad_vline=0;bad_src=0; /* .852 (REVIEW_850C 39b): on every way out (a refusal followed by a LOST or RECOVERED kept the caller's pointer for a later call's bad_note to read in ring 0) */
 {extern uint32_t vx3dn_stage;last_result=rc==VX3DN_LOST?rc|(vx3dn_stage&255)<<8:rc==VX3DN_BUSY?rc|busy_why:rc;busy_why=0;}
 running=0;cs_leave();
 if(sub_t[3])sub_stat_add(sub_t,PT()); /* .900L (N01 B7) */
 return rc;
}
/* v10.283: why does building a packet cost about 57 ns a command word on the board when the VxD's instructions for it halved (v10.282:
 * 30.6 -> 25.3 microseconds a packet, 438 words)? The command block is the top of the video memory the driver found (256 KB below the
 * save block); the write-combining range may cover less (the MTRR set for the size VBE reported, or the BIOS's). TEXDBG 0xC7: [1] the
 * block's offset, [2] its physical address, [3] its MTRR memory type, [4] the frame buffer start's, [5] the block's page-table entry,
 * [6] TSC cycles for 16 KB of CPU dword writes into the block (after the draw in flight is retired; nothing reads the block then),
 * [7] the same for 16 KB of dword writes to a cached buffer (the CPU's own speed). */
unsigned long VX_cache_type_at(unsigned long phys);
static uint32_t probe_buf[4096];
void VX3DN_cmd_probe(uint32_t *o) {
 uint32_t k,t0,phys,e=0;volatile uint32_t *d;
 o[1]=vx3dn_cmd_off;phys=vx_status.fb_phys+vx3dn_cmd_off;o[2]=vx3dn_cmd_off?phys:0;
 o[3]=vx3dn_cmd_off?VX_cache_type_at(phys):0xFFUL;o[4]=VX_cache_type_at(vx_status.fb_phys);
 if(!vx3dn_cmd_off||!vx_status.fb_linear){o[5]=o[6]=o[7]=0;return;}
 cs_enter();
 if(VX_setmode_busy()){o[5]=o[6]=o[7]=0;cs_leave();return;} /* .900L (R18_900K N02ge B1): not during a mode set (.888's rule) */
 if(!fx_retire_stop(1)){o[5]=o[6]=o[7]=0;cs_leave();return;} /* v10.330 (review #159): no write into the command block unless the draw before was retired idle */
 _CopyPageTable((vx_status.fb_linear+vx3dn_cmd_off)>>12,1,(DWORD*)&e,0);o[5]=e&0xFFFUL;
 d=(volatile uint32_t*)(vx_status.fb_linear+vx3dn_cmd_off);
 t0=VX_tsc();for(k=0;k<4096;k++)d[k]=0xCC000000UL;(void)d[4095];o[6]=VX_tsc()-t0;
 t0=VX_tsc();for(k=0;k<4096;k++)((volatile uint32_t*)probe_buf)[k]=k;o[7]=VX_tsc()-t0;
 vx3dn_forget();
 cs_leave();
}
static uint32_t batch_entry(const vx3dn_packet *ps,uint32_t n,uint32_t *done);
/* v10.414 (board, v10.413: 300-475 DrawPrimitives2 calls a session of 10 ms and more, about 23 ms of each in its 1-3 submit calls, while
 * no VxD batch or single submit took 10 ms): a submit IOCTL's entry and exit as the VxD saw them, for the HAL's slow-call records:
 * o[0] TSC at entry, o[1] TSC at exit, o[2] the calling thread's run time at entry, o[3] at exit (ms, Get_Thread_Exec_Time) */
void VX3DN_io_mark(uint32_t *o,int at_exit) {
 void *th=Get_Cur_Thread_Handle();
 if(!at_exit){o[0]=VX_tsc();o[2]=Get_Thread_Exec_Time(th);}else{o[1]=VX_tsc();o[3]=Get_Thread_Exec_Time(th);}
}
uint32_t VX3DN_submit_batch(const vx3dn_packet *ps,uint32_t n,uint32_t *done) { /* v10.388: the slow calls kept */
 uint32_t t,w0,b0=vx3dn_batch_stat[2],r0=vx3dn_rec[0],l0=vx3dn_rf_stat[1],k0=vx3dn_rf_stat[4],rc,d,k,lo=0,ppg,pnp;
 uint32_t m0=xr_now(); /* .849 (24c). v10.449; .820 (S1): as VX3DN_submit */
 if(!n||n>VX3DN_BATCH_MAX||!user_range(ps,n*(uint32_t)sizeof(*ps))){if(done)*done=0;return VX3DN_BAD_PACKET;} /* .900L (R18_900K M03 B2): as VX3DN_submit */
 pnp=touch_user(ps,n*(uint32_t)sizeof(*ps),&ppg);t=VX_tsc(); /* .816 */
 if(GB_BENCHED_ME()){untouch_user(ppg,pnp);vx3dn_giveup_guard[4]++;if(done)*done=0;return VX3DN_LOST;} /* .831B: as VX3DN_submit */
 /* .853 (REVIEW_852B 43a): a program that draws by SUBMITN alone owns a give-up found outside a request: .900L (M02ge B3) noted by info_x under the lock (batch_impl), not here unlocked */
 VX3DN_ev(8,n);w0=sv_wait_pub;rc=batch_entry(ps,n,done); /* .849 (REVIEW_848C 22j): sv_wait_pub, no reset (w0 was always 0, and another batch's reset wiped the first's) */d=(VX_tsc()-t)>>8;
 if((uint32_t)(xr_now()-m0)>=10UL){ /* .900L (N02 B9): 10 ms by the millisecond clock (was 39,062 x 256 cycles: 10 ms at 1000 MHz only) */vx3dn_sv_count++;for(k=1;k<8;k++)if(vx3dn_sv_worst[k][0]<vx3dn_sv_worst[lo][0])lo=k;
  if(d>vx3dn_sv_worst[lo][0]){uint32_t tri=0,j;for(j=0;j<*done&&j<n;j++)tri+=packet_triangles((const vx3dn_packet*)((const char*)ps+j*sizeof(vx3dn_packet)));
   vx3dn_sv_worst[lo][0]=d;vx3dn_sv_worst[lo][1]=sv_wait_pub-w0;vx3dn_sv_worst[lo][2]=*done;vx3dn_sv_worst[lo][3]=tri;vx3dn_sv_worst[lo][4]=vx3dn_batch_stat[2]-b0;
   vx3dn_sv_worst[lo][5]=vx3dn_rec[0]-r0;vx3dn_sv_worst[lo][6]=vx3dn_rf_stat[1]-l0;vx3dn_sv_worst[lo][7]=vx3dn_rf_stat[4]-k0;
   vx3dn_sv_worst[lo][8]=0xFFFFFFFFUL;vx3dn_sv_worst[lo][9]=xr_now()-m0;}}
 untouch_user(ppg,pnp); /* .900L (S235) */
 return rc;
}
static uint32_t batch_entry(const vx3dn_packet *ps,uint32_t n,uint32_t *done) {
 uint32_t t0=PT(),rc,k,has_clear=0,wo[4],nwo=0;const int fw=vx_flip_old_front!=0xFFFFFFFFUL; /* (.866: SPD861 hard-coded on, REVIEW_865B 71a) */
 *done=0;
 if(!ps||!n){bad_vline=__LINE__;bad_note(2,0,n,0,0);bad_vline=0;return VX3DN_BAD_PACKET;}
 va_hooks(); /* v10.470 */
 for(k=0;k<n;k++){
  if(ps[k].op==VX3DN_CLEAR||(ps[k].clear_flags&VX3DN_DRAW_CLEAR))has_clear=1; /* v10.456: a clear in a batch too */
  if(fw){const uint32_t w=front_wait_off(&ps[k],1);if(w!=FW_NONE){uint32_t j;VX_flip_front_wait(w);for(j=0;j<nwo&&wo[j]!=w;j++);if(j==nwo&&nwo<4)wo[nwo++]=w;}}} /* .900L: the targets waited for, for batch_impl's check under the lock */ /* v10.384; v10.416: only for colour; .862 (SPD861, 67t): fw, no flip pending when the batch came in (a flip made after this test is one made after the loop) */
 if(!vx3dn_fetch||!vx3dn_cmd_off||has_clear) { /* internal clears also suspend the occlusion count */
  for(k=0;k<n;k++){uint32_t cons=1;rc=submit_c((const vx3dn_packet*)((const char*)ps+k*sizeof(vx3dn_packet)),&cons);if(rc&&rc!=VX3DN_RECOVERED)return rc;if(!rc||cons)(*done)++;if(rc)return rc;} /* .871 (R9-30): a recovered packet the engine never started is not done: the caller sends it again (vxgl_batch.c) */
  return VX3DN_OK;
 }
 rc=batch_impl(ps,n,done,wo,nwo); /* .849 (16e, 24a): the query step inside batch_impl's lock */
 LAT(&vx3dn_lat[3],PT()-t0); /* v10.321 */
 vx3dn_prof[0]+=*done;if(vx_prof)vx3dn_prof[1]+=(PT()-t0+128)>>8; /* .849 (22o) */
 return rc;
}
/* v10.315: GL_ARB_occlusion_query on the engine (HCM p83-84). 01/1C (low 24 bits) and 01/1D (high 8) are the count of pixels that passed
 * the Z and stencil tests; writing them sets it. 01/21 (low 24 bits) and 01/22 (bits 7:0 high, bits 23:22 = 00 the local frame buffer) are
 * an address in 4-byte units: an address that is not 0 makes the engine write the count there. op 0: the count set to 0 (a query begins);
 * op 1: the count written to the command block's last 16 bytes (nothing in flight uses them: the draw before is retired first) and read
 * back. Outside any packet: the in-flight group retired, the sequencer opened as for a draw, the engine idle before and after. */
uint32_t vx3dn_query_stat[4]; /* resets, reads, reads with no answer, the last count */
static uint32_t q_hw(uint32_t op,uint32_t *count) {
 uint32_t rc=VX3DN_OK,base,st=0,s;unsigned long f;unsigned char old,unlock,a,b,locked;int opened=0,stuck=0,rlost=0;
 *count=0;
 if(op>1)return VX3DN_BAD_PACKET;
 cs_enter();
 if(VX_setmode_busy()){cs_leave();return VX3DN_BUSY;} /* .900L (R18_900K N01ge B1): a mode set is running: busy, as submit_impl and batch_impl (.888 R10-267b); the query
                                                       * retired the fetcher and programmed the engine under the BIOS */
 if(!vx3dn_cmd_off){cs_leave();return VX3DN_UNSUPPORTED;}
 if(!fx_retire_stop(1)){rlost=1;if(q_owner)q_bad=1;} /* v10.391: the query's register writes with the fetcher stopped; .849 (24b): a failed retire spoils an open count */
 {int b3=VX3D_lab_busy()||(int)fault,b2=b3?0:VX2D_busy();
  if(b3||b2){rc=(fault||VX2D_lost())?VX3DN_LOST:rlost?VX3DN_RECOVERED:VX3DN_BUSY;cs_leave();return rc;}}
 epoch_check(); /* .855 (47e) */
 running=1;
 base=vx_status.bar1&0xFFFFFFF0UL;
 if((vx_status.bar1&15)||base<0x100000UL||base>0xFFC00000UL){rc=VX3DN_LOST;goto done;}
 if(!mapped){const uint32_t m_=_MapPhysToLinear(base,0x400000UL,0);if(m_&&m_!=0xFFFFFFFFUL)mapped=m_;} /* E776 (outside audit, VXD-8): never a failed mapping in the shared word, not for a moment */
 if(!mapped||mapped==0xFFFFFFFFUL){mapped=0;rc=VX3DN_LOST;goto done;}
 f=VX_irq_save();old=inp(0x3C4);unlock=sr(0x10);sw(0x10,(unsigned char)(unlock|1));
 a=sr(0x1A);b=sr(0x1E);
 if((a&0x42)||(sr(0x4E)&0x30)){sw(0x10,unlock);outp(0x3C4,old);VX_irq_restore(f);rc=VX3DN_BUSY;goto done;}
 sw(0x1A,(unsigned char)(a|8));sw(0x1E,(unsigned char)(b|1));
 opened=1;outp(0x3C4,old);VX_irq_restore(f);
 f=VX_irq_save();old=inp(0x3C4);locked=sr(0x3C);outp(0x3C4,old);VX_irq_restore(f);
 if(!(locked&0x10)){rc=VX3DN_BUSY;goto finish;}
 if(!fetch_idle(&st)){rc=VX3DN_LOST;stuck=1;goto finish;}
 s=vx3dn_cmd_off+VX3DN_CMD_BYTES-16UL;
 {extern void vx3dn_sh_forget(void);vx3dn_sh_forget();} /* .525: type-01 registers written here: the set-up's shadow starts over */
 write_mmio(0,0x43C,0x00010000UL);
 if(!op){write_mmio(0,0x440,0x1C000000UL);write_mmio(0,0x440,0x1D000000UL);vx3dn_query_stat[0]++;}
 else {
  uint32_t v=0xFFFFFFFFUL,t0;
  write_fb(0,s,0xFFFFFFFFUL);(void)read_fb(0,s); /* a marker no count reaches; the read drains the write-combining buffer */
  write_mmio(0,0x440,0x21000000UL|((s>>2)&0xFFFFFFUL));write_mmio(0,0x440,0x22000000UL|((s>>26)&0xFFUL));
  if(!fetch_idle(&st)){write_mmio(0,0x440,0x21000000UL);write_mmio(0,0x440,0x22000000UL);rc=VX3DN_LOST;stuck=1;goto finish;} /* .754 (outside review): the count's address disarmed on this way out too */
  t0=Get_System_Time();
  do v=read_fb(0,s);while(v==0xFFFFFFFFUL&&(uint32_t)(Get_System_Time()-t0)<5UL);
  write_mmio(0,0x440,0x21000000UL);write_mmio(0,0x440,0x22000000UL);
  vx3dn_query_stat[1]++;
  if(v==0xFFFFFFFFUL){vx3dn_query_stat[2]++;rc=VX3DN_UNSUPPORTED;}else{*count=v;vx3dn_query_stat[3]=v;}
 }
finish:
 /* .849 (REVIEW_848C 22c): the 3D clocks left alone under an engine that did not go idle (submit_impl's rule) */
 /* .849 (16f): a wait that failed goes into the common recovery, as a draw's LOST does (it returned LOST with no fault and no reset: the
  * next call found the same stuck engine). .852 (REVIEW_850C 39c): while SR10 is still unlocked (engine_reset needs it: SR10 was locked
  * first, the reset's writes were ignored and 3D given up), then SR1E, SR1A and SR10 put back, as submit_impl orders it */
 if(stuck&&!fault){if(q_owner)q_bad=1;if(recover_once()&&engine_reset()){vx3dn_rec[0]++;vx3dn_forget();rc=VX3DN_RECOVERED;}else{vx3dn_rec[1]++;rec_fail();rc=VX3DN_LOST;}}
 if(opened){f=VX_irq_save();old=inp(0x3C4);if(!fault){sw(0x1E,b);sw(0x1A,a);}sw(0x10,unlock);outp(0x3C4,old);VX_irq_restore(f);}
done:
 if(rlost&&(rc==VX3DN_OK||rc==VX3DN_BUSY||rc==VX3DN_UNSUPPORTED))rc=VX3DN_RECOVERED; /* .900L (R18_900K N02 B1): the retire failed and reset the engine: the
  * work sent before is gone, said to the caller (q_put_aside / q_take_back pass RECOVERED on, as the draw's answer) */
 running=0;cs_leave();
 return rc;
}
/* v10.322 (review: another context's drawing was counted into a query, and its query set the one count to 0 under the first): the count is
 * one context's at a time. VX3DN_query(op, owner): 0 a query begins (the count set to 0; BUSY while another owner's query counts: that one
 * counts in software), 1 it ends (its samples: what was put aside plus the count), 2 its context stops being current (the count put aside),
 * 3 current again (the count set to 0, adding from there), 4 its context is deleted (given up). A draw from another thread while a query
 * counts (another context, another process, Direct3D) puts the count aside first; the owner's next draw sets it to 0 again, so the others'
 * samples are not in it. q_away: the owner's context is not current (op 2): its own thread's draws are not its own then either. */
/* (q_owner, q_acc, q_aside, q_away, q_bad, q_thread: declared with engine_reset, .849 24b) */
uint32_t vx3dn_query_switch[2]; /* the times the count was put aside for another thread's draw; begins refused (another owner's query) */
/* q_bad: a put-aside or take-back failed: the count is not the owner's alone, its end answers UNSUPPORTED (not a wrong number). BUSY (the
 * 2D side running) is answered to the draw's caller, which sends it again (nothing was sent), as the draw's own BUSY */
/* .849: a query already bad is left alone (REVIEW_848C 18a: it was put aside again before every other context's draw, each time retiring,
 * stopping and restarting the ring); a LOST (the engine reset or given up, 16f / 22c) is the draw's answer too, not OK into that engine */
static uint32_t q_put_aside(void) {uint32_t v=0,rc;if(q_aside||q_bad)return VX3DN_OK;rc=q_hw(1,&v);if(rc==VX3DN_BUSY)return rc;if(rc){q_bad=1;return rc==VX3DN_LOST||rc==VX3DN_RECOVERED?rc:VX3DN_OK;}q_acc+=v;q_aside=1;return VX3DN_OK;}
static uint32_t q_take_back(void) {uint32_t v,rc;if(!q_aside||q_bad)return VX3DN_OK;rc=q_hw(0,&v);if(rc==VX3DN_BUSY)return rc;if(rc){q_bad=1;return rc==VX3DN_LOST||rc==VX3DN_RECOVERED?rc:VX3DN_OK;}q_aside=0;return VX3DN_OK;}
static uint32_t q_before_clear(void) {uint32_t rc=VX3DN_OK;
 cs_enter();if(q_owner)rc=q_put_aside();cs_leave();return rc;}
/* before a draw (VX3DN_submit, VX3DN_submit_batch): another thread's puts the count aside; the owner's takes it back */
static uint32_t q_before_draw(void) {
 uint32_t rc=VX3DN_OK;
 if(!q_owner)return rc;
 cs_enter();
 if(q_owner){void *t=Get_Cur_Thread_Handle();
  if(t!=q_thread||q_away){if(!q_aside){rc=q_put_aside();if(!rc)vx3dn_query_switch[0]++;}}
  else rc=q_take_back();}
 cs_leave();
 return rc;
}
/* .737 (fourth review #10): the handle a query was begun on (vx3dn_q_hdev, set by the IOCTL before the call); closing that handle with the
 * query still open (a program ended mid-query) frees it: other programs' queries got BUSY until a restart */
static uint32_t q_hdev;
void VX3DN_query_close(uint32_t h) {cs_enter();if(q_owner&&q_hdev==h){uint32_t v=0;if(!q_aside&&!q_bad)(void)q_hw(1,&v); /* the engine's count stopped */
 q_aside=0;q_away=0;q_owner=0;q_hdev=0;}cs_leave();}
/* .849 (REVIEW_848C 16d): the owner is the caller's value and its handle (two programs' GL contexts at one address in their own heaps
 * shared one query) */
#define Q_IS(o) (q_owner==(o)&&q_hdev==hdev_cur())
uint32_t VX3DN_query(uint32_t op,uint32_t owner,uint32_t *count) {
 uint32_t rc=VX3DN_OK,v=0;
 *count=0;
 if(op>4||!owner)return VX3DN_BAD_PACKET;
 VX3DN_note3d(); /* .853 (43a) */
 /* .606: no engine count on the VX900 yet. Its manual has the count (01/1C-1D) but not the write-back address (01/21-22 are absent there),
  * and the board gave no answer to the VX855's read (VXGL v5.7 on .605: the query ended with no count, 4294967295 samples). A query is
  * refused when it begins, so the ICD counts it in software as it does when another context's query holds the count. */
 {extern uint32_t vx3dn_chip900;if(vx3dn_chip900)return VX3DN_UNSUPPORTED;}
 cs_enter();
 if(op<4&&GB_BENCHED_ME()){vx3dn_giveup_guard[4]++;cs_leave();return VX3DN_LOST;} /* .892 (CRITIQUE_R16B_890 R10-352): a benched program drives no query (q_hw stops the ring, writes 43C / 440 and can reset the engine); op 4, the close, still frees one */
 if(op==0){
  if(q_owner&&!Q_IS(owner)){vx3dn_query_switch[1]++;rc=VX3DN_BUSY;}
  else if(!hdev_cur()){vx3dn_query_switch[1]++;rc=VX3DN_BUSY;} /* .869 (CRITIQUE_R8_866_U2 13): a request with no handle-table entry: no owner could end it and no close free it (counted in software, as a held count) */
  else if(!(rc=q_hw(0,&v))){q_owner=owner;q_hdev=hdev_cur();q_thread=Get_Cur_Thread_Handle();q_acc=0;q_aside=0;q_away=0;q_bad=0;}
 }
 else if(!Q_IS(owner))rc=op==1?VX3DN_UNSUPPORTED:VX3DN_OK;
 else if(op==1){
  if(!q_aside&&!q_bad)rc=q_hw(1,&v);
  if(rc==VX3DN_BUSY){cs_leave();return rc;} /* .849 (REVIEW_848C 22b): the 2D engine busy: the query stays open, the ICD asks again */
  if(q_bad&&rc!=VX3DN_LOST&&rc!=VX3DN_RECOVERED)rc=VX3DN_UNSUPPORTED;else if(!rc)*count=q_acc+v; /* .890 (CRITIQUE_R15D_888 R10-310): an engine loss from q_hw(1) kept (UNSUPPORTED hid it: the ICD kept the context, as for no answer) */
  q_owner=0;
 }
 else if(op==2){q_away=1;rc=q_put_aside();}
 else if(op==3){q_away=0;q_thread=Get_Cur_Thread_Handle();rc=q_take_back();}
 else q_owner=0; /* 4 */
 cs_leave();
 return rc;
}
static void ring_triangle(vx3dn_packet *p,const vx_ring_reply *r,const vx_ring_req *q,const vx3dn_info *i) {
 /* .837 (the advisor's MASTER_836D G3): the floats as their bit patterns (4, 60, 10; 2, 8, 30; z 0.5; rhw 1): f2u(float) loaded and stored
  * through the x87 at ring 0 (-fpi87), whose state the VxD neither saves nor owns */
 static const uint32_t vx[3]={0x40800000UL,0x42700000UL,0x41200000UL},vy[3]={0x40000000UL,0x41000000UL,0x41F00000UL};uint32_t k;
 memset(p,0,sizeof(*p));p->cb=sizeof(*p);p->abi=VX3DN_ABI;p->arm=VX3DN_ARM;p->op=VX3DN_DRAW;p->generation=i->generation;
 p->target.offset=r->tgt_offset;p->target.pitch=q->tgt_pitch;p->target.width=q->width;p->target.height=q->height;p->target.format=r->bpp==16?VX3DN_RGB565:VX3DN_XRGB8888;
 p->clip.right=(int32_t)q->width;p->clip.bottom=(int32_t)q->height;p->z_func=8;p->write_mask=15;p->vertex_count=3;
 for(k=0;k<3;k++){p->vertices[k].x=vx[k];p->vertices[k].y=vy[k];p->vertices[k].z=0x3F000000UL;p->vertices[k].rhw=0x3F800000UL;p->vertices[k].color=0xFF000000UL|q->color;}
}
/* v1.5 (v10.373): op 5, the ring append. Can a second group be appended while the fetcher still runs the first (XP's kick: the new
 * words after the old, 0x41C, the pause registers 64/65 moved on, 68 = 0A0001 as VXRING test 8 needed), and what do the registers say
 * when everything kicked is done (in the ring form 0x400 stays busy at the pause, v10.225)? Band A (the request's rectangle) gets
 * group A, flags bits 16-23 copies of the 2D fill; band B (the rectangle below it) group B: the fill in the colour's complement less
 * one, or (flag 0x800) the 3D triangle captured in XP's forms. Flag 0x400: kick B only once band A is drawn. */
/* v10.406: VXRING ops 5-12 (the ring in video memory: appends, backlog, restart, wrap, the tape's replays) are gone with that ring */
/* .619: the pointer after an engine reset on the VX900 (board, .610-.612, GTA3 with ring hangs: after the resets the pointer follows the
 * mouse along y and not along x; the icon unit's registers 2E4-2FC and 120C read the same). VXREG RESET: the sequencer and CRT
 * registers 00-FF, MMIO 200-2FC, 120C and 400 are read, the engine is reset as after a hang (SR4E bit 4, then SR1A bit 6), and they
 * are read again. vx3dn_rst_snap[0] before, [1] after: 64 dwords SR (four a dword), 64 CR, 64 MMIO, 120C, 400. */
uint32_t vx3dn_rst_snap[2][198];
static void rst_snap(uint32_t *s) {
 unsigned long f;unsigned char old,unlock,oc;uint32_t k;
 for(k=0;k<198;k++)s[k]=0;
 f=VX_irq_save();old=inp(0x3C4);unlock=sr(0x10);sw(0x10,(unsigned char)(unlock|1));
 for(k=0;k<256;k++)s[k>>2]|=(uint32_t)sr((unsigned char)k)<<((k&3)*8);
 oc=inp(0x3D4);for(k=0;k<256;k++){outp(0x3D4,(unsigned char)k);s[64+(k>>2)]|=(uint32_t)inp(0x3D5)<<((k&3)*8);}outp(0x3D4,oc); /* .900L (R18_900K N01ge B3): the CRTC read while SR10 is still unlocked (the extended CR30-CRFF read as 0 locked) */
 sw(0x10,unlock);outp(0x3C4,old);
 VX_irq_restore(f);
 for(k=0;k<64;k++)s[128+k]=read_mmio(0,0x200+k*4);
 s[192]=read_mmio(0,0x120C);s[193]=read_mmio(0,0x400);
}
uint32_t VX3DN_probe_reset(void) { /* 1: reset and back to idle; 2: busy or not mapped; 3: the reset failed (the device is lost) */
 uint32_t rc;
 cs_enter();
 if(VX_setmode_busy()||VX3D_busy()||VX2D_busy()||fault||!ring_map()){cs_leave();return 2;} /* .900L (N02ge B1): busy during a mode set too */
 (void)fx_retire_stop(1);
 rst_snap(vx3dn_rst_snap[0]);
 {uint32_t keep=rec_tries,kr=vx3dn_rec_run,kg=rec_good_at,kh=rec_hung_resets;rec_tries=0;rec_hung_resets=0;xr_reset_engine();rec_tries=keep;vx3dn_rec_run=kr;rec_good_at=kg;rec_hung_resets=kh;} /* .694 (review): the run and its mark too */ /* .689: VXREG RESET is not one of the session's recoveries */
 rst_snap(vx3dn_rst_snap[1]);
 rc=fault?3UL:1UL;
 cs_leave();return rc;
}
uint32_t VX3DN_ring(const vx_ring_req *q,vx_ring_reply *r) {
 unsigned long f;unsigned char old,unlock,a=0,b=0;uint32_t k,t0,n,i,st,stable=0,lin_end,tk=0;int opened=0;
 memset(r,0,sizeof(*r));r->cb=sizeof(*r);r->abi=VX_RING_ABI;
 if(!q||q->cb!=sizeof(*q)||q->abi!=VX_RING_ABI||q->op>4||!hda){r->result=1;return 1;}
 cs_enter();
 if(VX_setmode_busy()||(vx3dn_rt_why=6,VX3D_busy())||VX2D_busy()||fault||!ring_map()){cs_leave();r->result=2;return 2;} /* .900L (N02ge B1): busy during a mode set too */ /* v10.476: the retire's cause */
 if(q->op)(void)fx_retire_stop(1); /* v10.391: a parked ring stopped before a test drives the fetcher */
 r->bpp=hda->bpp;r->pitch=hda->pitch;r->fb_bytes=vx_status.fb_bytes;
 f=VX_irq_save();old=inp(0x3C4);unlock=sr(0x10);sw(0x10,(unsigned char)(unlock|1));
 for(k=0;k<16;k++)r->sr[k]=sr(ring_sr_idx[k]);
 r->reg_draws=vx3dn_reg_draws;
 if(q->op){a=sr(0x1A);b=sr(0x1E);sw(0x1A,(unsigned char)(a|8));sw(0x1E,(unsigned char)(b|1));opened=1;}
 outp(0x3C4,old);VX_irq_restore(f);
 r->table_offset=((r->sr[3]&1)<<28)|(r->sr[2]<<20)|(r->sr[1]<<12);
 r->table_readable=r->table_offset+0x10000UL<=vx_status.fb_bytes;
 for(k=0;k<8;k++)r->table_first[k]=ring_table_entry(r,k);
 for(k=0;k<128;k++)r->mmio[k]=read_mmio(0,0x400+k*4);
 /* .816 (review): both areas inside DirectDraw's heap, not all of video memory (the cursor, the 3D command block, the ring's page table
  * and the vertex area lie above it: a request there wrote over the page table the fetcher reads) */
 {uint32_t hb=hda->vram_size_virt<vx_status.fb_bytes?hda->vram_size_virt:vx_status.fb_bytes;hb=hda->overlays_size<=hb?hb-hda->overlays_size:0;lin_end=vx_status.fb_linear+hb;}
 if(q->buf_linear>=vx_status.fb_linear&&q->buf_linear<lin_end){r->buf_offset=q->buf_linear-vx_status.fb_linear;r->table_buf[0]=ring_table_entry(r,r->buf_offset>>12);
  r->table_buf[1]=ring_table_entry(r,(r->buf_offset+(q->buf_bytes?q->buf_bytes-1:0))>>12);}
 if(q->tgt_linear>=vx_status.fb_linear&&q->tgt_linear<lin_end){r->tgt_offset=q->tgt_linear-vx_status.fb_linear;r->table_tgt=ring_table_entry(r,r->tgt_offset>>12);}
 if(!q->op)goto out;
 /* checks: both areas inside video memory, the buffer 256-aligned with room, the target inside its surface, not the primary */
 {uint32_t bpx=r->bpp/8,start=(r->buf_offset+255)&~255UL;
  /* v10.288 (review): the ends by subtraction, the pitch bounded (pitch x height and linear + bytes wrapped at 32 bits and passed: the
   * CPU then filled outside video memory) */
  if(!r->buf_offset||!r->tgt_offset||q->buf_bytes<8192||q->buf_bytes>lin_end-q->buf_linear||!q->width||!q->height||q->width>256||q->height>256||
     !q->tgt_pitch||q->tgt_pitch>0x10000UL||q->tgt_pitch<q->width*bpx||r->tgt_offset>lin_end-vx_status.fb_linear||q->tgt_pitch*q->height>(lin_end-vx_status.fb_linear)-r->tgt_offset||
     (r->tgt_offset&15)||(q->tgt_pitch&7)||(r->bpp!=16&&r->bpp!=32)){r->result=1;goto out;}
  /* .849 (REVIEW_848C 18b B05, B06): the buffer and the target apart, and both past the primary (VXRING is a lab call any program can reach) */
  {const uint32_t prim=VX_MONO_CURSOR_OFF(hda)+VX_MONO_CURSOR_BYTES /* .870 (CRITIQUE_R9_868 R9-24): the protected bound, the mono cursor's block included (the primary alone let the lab IOCTL write it) */,bo=q->buf_linear-vx_status.fb_linear,tend=r->tgt_offset+q->tgt_pitch*q->height;
   if(bo<prim||r->tgt_offset<prim||(bo<tend&&r->tgt_offset<bo+q->buf_bytes)){r->result=1;goto out;}}
  r->words=0;{extern uint32_t vx3dn_ring_cached;vx3dn_ring_cached=0;}ring_cpu=(volatile uint32_t*)(vx_status.fb_linear+start);r->buf_offset=start;
  r->gpu_start=start;r->gpu_end=r->buf_offset+((q->buf_bytes-(start-(q->buf_linear-vx_status.fb_linear)))&~255UL);
  /* target: every pixel set to the inverted colour first */
  for(i=0;i<q->height;i++)for(k=0;k<q->width;k++){uint32_t at=vx_status.fb_linear+r->tgt_offset+i*q->tgt_pitch+k*bpx; /* v1.5: op 5's two bands */
   if(bpx==4)*(volatile uint32_t*)at=~q->color;else *(volatile uint16_t*)at=(uint16_t)~q->color;}}
 {static const uint32_t r2d[13]={0x04,0x08,0x14,0x1C,0x30,0x48,0x58,0x5C,0x20,0x4C,0x0C,0x10,0x40};for(k=0;k<13;k++)ring_2d[k]=read_mmio(0,r2d[k]);}
 ring_wordp=0;publish();
 write_mmio(0,0x41C,0x00100000UL);
 if(q->op==4) { /* the reference: the same triangle through the register path */
  static vx3dn_packet tp;vx3dn_info ii;vx3dn_io io;uint32_t last=0,rc;
  VX3DN_info(&ii);ring_triangle(&tp,r,q,&ii);rc=vx3dn_validate(&tp,&ii);
  if(rc){r->capture_error=0x100|rc;r->result=1;goto check;}
  io.context=0;io.read=read_mmio;io.write=write_mmio;io.read_fb=read_fb;io.write_fb=write_fb;io.milliseconds=ticks;publish();
  vx3dn_reg_draws++;rc=vx3dn_execute(&tp,&io,&last);r->idle=rc==0;if(rc){r->capture_error=0x200|rc;r->result=3;r->reset_tried=1;r->reset_ok=engine_reset();if(!r->reset_ok){rec_refused=0;rec_fail();}} /* .837 (C-9): a give-up, lifted later, as .831 did at the end of this test (was 3D off until a restart) */
  goto check;
 }
 if(q->op==3) { /* the triangle's register writes captured into the buffer, fetched one-shot */
  static vx3dn_packet tp;vx3dn_info ii;vx3dn_io io;uint32_t last=0,rc;
  VX3DN_info(&ii);ring_triangle(&tp,r,q,&ii);rc=vx3dn_validate(&tp,&ii);
  if(rc){r->capture_error=0x100|rc;r->result=1;goto check;}
  cap_hdr=0;cap_err=0;cap_blocks=0;cap_skip=0;cap_form=0;cap_flags=q->flags;vx3dn_wform=0;vx3dn_cgroups=0;cap_max=(r->gpu_end-r->gpu_start)/4-16;
  io.context=0;io.read=cap_read;io.write=cap_write;io.read_fb=read_fb;io.write_fb=write_fb;io.milliseconds=ticks;
  rc=vx3dn_execute(&tp,&io,&last);cap_close();r->capture_error=cap_err|(rc?0x200|rc:0);r->capture_blocks=cap_blocks;
  if(r->capture_error){r->result=1;goto check;}
 } else if(q->op==1) { /* one-shot (s3ginv 0xBC770): packet, pad to 32 bytes, pause = end - 4, 65 | 0x200 */
  /* .619, flag 0x10000 (VXRING vblank): one 2D block with register 6C = the request's mode before the fill, in the form of CE's wait
   * block (eight words). The time from the start to the first idle read and the display's state then tell whether the fetcher held
   * for that word: XR's flip in the ring waits with 6C = 1, CE's VX900 block has 00800000 and 00FC0000. */
  if(q->flags&0x10000UL){ring_put(0xFE000000UL);ring_put(1);ring_put(0);ring_put(0xCC000000UL);ring_put(0x6C);ring_put(q->mode);ring_put(0xCC000000UL);ring_put(0xCC000000UL);}
  ring_fill_packet(r,q);}
 if(q->op==1||q->op==3) {
  while(ring_wordp&3)ring_put(0xCC000000UL);
  ring_put(0xFE020420UL);ring_put(0x41C);ring_put(0x00300000UL);ring_put(0xCC000000UL);
  while((ring_wordp*4)&0x1F){ring_put(0xCCCCCCC0UL);ring_put(0xDDD00000UL);}
  r->gpu_pause=ring_gpu(r)-4;publish();
  t0=Get_System_Time();while((read_mmio(0,0x400)&0x101FF3UL)&&(uint32_t)(Get_System_Time()-t0)<50); /* v1.3: fully idle (op 3 flag 0x80 writes registers first) */
  if(!(q->flags&0x200))write_mmio(0,0x41C,0x00100000UL); /* v1.4: the header again (3D register writes may have changed the latch) */
  ring_pre(r,0,0x60000000UL|(r->gpu_start&0xFFFFFFUL)|((q->flags&2)?1UL:0));ring_pre(r,1,0x61000000UL|(r->gpu_start>>24));
  ring_pre(r,2,0x62000000UL|(r->gpu_end&0xFFFFFFUL));ring_pre(r,3,0x63000000UL|(r->gpu_end>>24));
  ring_pre(r,4,0x64000000UL|(r->gpu_pause&0xFFFFFFUL));ring_pre(r,5,0x65000000UL|(r->gpu_pause>>24)|0x200UL);ring_pre(r,6,0x680A0001UL);
 } else { /* ring (s3ginv 0xBB370 restart path, then one kick 0xBC5xx) */
  ring_pad(0xFF,0xCCC00002UL,0xDDD00002UL);r->gpu_pause=ring_gpu(r)-0x10;publish();
  if(!(q->flags&0x200))write_mmio(0,0x41C,0x00100000UL);
  ring_pre(r,0,0x60000000UL|(r->gpu_start&0xFFFFFFUL)|((q->flags&1)?1UL:0));ring_pre(r,1,0x61000000UL|(r->gpu_start>>24));
  ring_pre(r,2,0x62000000UL|(r->gpu_end&0xFFFFFFUL));ring_pre(r,3,0x63000000UL|(r->gpu_end>>24));
  ring_pre(r,4,0x64000000UL|(r->gpu_pause&0xFFFFFFUL));ring_pre(r,5,0x65000000UL|(r->gpu_pause>>24));
  ring_pre(r,6,0x66FFFFF0UL);ring_pre(r,7,0x670000FFUL);ring_pre(r,8,0x680A0001UL);
  /* the kick: the packet after the start block, the kick padding to 256 bytes, the new pause */
  if(!(q->flags&4)){
   ring_fill_packet(r,q);ring_pad(0xFF,0xCCC00004UL,0);r->gpu_pause=ring_gpu(r)-0x10;publish();
   write_mmio(0,0x41C,0x00100000UL);ring_pre(r,9,0x64000000UL|(r->gpu_pause&0xFFFFFFUL));write_mmio(0,0x420,0x65000000UL|(r->gpu_pause>>24));
   if(q->flags&8)write_mmio(0,0x420,0x680A0001UL);}
 }
 tk=VX_tsc(); /* .619 */
 r->words=ring_wordp;for(k=0;k<VX_RING_STREAM&&k<ring_wordp;k++)r->stream[k]=ring_cpu[k]; /* v1.3: the buffer as written */
 /* wait: up to 200 ms for 0x400 & 101FF3 = 0 eight reads in a row; samples at about 0, 1, 2, 5, 10, 20, 50, 100 ms */
 {static const uint32_t at_ms[VX_RING_SAMPLES]={0,1,2,5,10,20,50,100};
  t0=Get_System_Time();n=0;
  for(;;) {
   uint32_t ms=(uint32_t)(Get_System_Time()-t0);
   st=read_mmio(0,0x400);r->polls++;
   if(n<VX_RING_SAMPLES&&ms>=at_ms[n]){r->sample_ms[n]=ms;r->sample_400[n]=st;r->sample_43c[n]=read_mmio(0,0x43C);r->sample_444[n]=read_mmio(0,0x444);n++;r->samples=n;}
   if(!(st&0x101FF3UL)){if(!stable&&(q->flags&0x10000UL)){r->k_t_idle=(uint32_t)(VX_tsc()-tk)>>4;r->k_400[0]=inp(0x3DA);r->k_400[1]=read_mmio(0,0x200);r->k_400[2]=read_mmio(0,0x1290);r->k_reads_idle=r->polls;} /* .619: when and where in the frame the fill was done */
    if(++stable>=8){r->idle=1;break;}}else stable=0;
   if(ms>=200||st==0xFFFFFFFFUL)break;
  }
  r->elapsed_ms=(uint32_t)(Get_System_Time()-t0);}
 /* stop the fetcher; reset the engine if it did not finish */
 write_mmio(0,0x41C,0x00100000UL);write_mmio(0,0x420,0x680A0000UL);
 if(!r->idle){r->reset_tried=1;r->reset_ok=engine_reset();r->result=3;if(!r->reset_ok){rec_refused=0;rec_fail();}} /* .831: a give-up, lifted later (was VX2D_device_lost: 3D off until a restart) */
 r->after[0]=read_mmio(0,0x400);r->after[1]=read_mmio(0,0x43C);r->after[2]=read_mmio(0,0x440);r->after[3]=read_mmio(0,0x444);r->after[4]=read_mmio(0,0x45C);r->after[5]=read_mmio(0,0x494);
check:
 vx3dn_forget();
 if(r->idle||r->reset_ok){static const uint32_t r2d[13]={0x04,0x08,0x14,0x1C,0x30,0x48,0x58,0x5C,0x20,0x4C,0x0C,0x10,0x40};for(k=0;k<13;k++)write_mmio(0,r2d[k],ring_2d[k]);} /* the 2D registers the fill used, as they were */
 {uint32_t bpx=r->bpp/8,mask=r->bpp==16?0xFFFFUL:0xFFFFFFFFUL;
  for(i=0;i<q->height;i++)for(k=0;k<q->width;k++){uint32_t at=vx_status.fb_linear+r->tgt_offset+i*q->tgt_pitch+k*bpx,v=bpx==4?*(volatile uint32_t*)at:*(volatile uint16_t*)at;
   if(!i&&!k)r->first_pixel=v;if((v&mask)==(q->color&mask))r->pixels_set++;if((v&mask)!=((~q->color)&mask))r->pixels_changed++;r->checksum+=(v&mask)*(i*q->width+k+1);}}
out:
 if(opened&&!fault){f=VX_irq_save();old=inp(0x3C4);sw(0x1E,b);sw(0x1A,a);outp(0x3C4,old);VX_irq_restore(f);}
 f=VX_irq_save();old=inp(0x3C4);sw(0x10,unlock);outp(0x3C4,old);VX_irq_restore(f);
 if(q&&q->op)fx_pend=0xFFFFFFFFUL; /* v10.382: the fetcher last ran this test's buffer */
 cs_leave();return r->result;
}
/* v10.417: XP's flip in the ring (s3ginv 0xB6B50, the 1106:5122 path of 0xB7990: the engine's own flip). After the frame's draws the ring
 * gets: a 2D block FE000000 1 0 CC000000 with 2D register 6C = 1 (the engine waits for IGA1's vertical blank; 2 is IGA2's), then
 * FE020420 0000041C 00110000 CC000000 and the command regulator's 10 = 10000000 | address & FFFFF8, 11 = 11000000 | address >> 24,
 * 12 = 12000008, CC000099 (XP's words); CR32 bit 0 set once before (XP 0xB7079). Everything after it in the ring runs once the new
 * address is in, so the next frame's draws need no wait for the old front, and the CPU does not wait for the blank or for the engine
 * at the flip: it waits only when it touches the old front itself (the flip's fence) or flips again before this one ran.
 * ACCEL_FLIP_RING (default 1); 0 = the CPU writes the CRTC as before. vx3dn_fr_stat: [0] ring flips, [1] declined, [2] CPU waits for
 * a ring flip, [3] their time (TSC / 256), [4] waits that ran out (100 ms), [5] the last reason declined, [6] draws on the old front
 * sent without a wait, [7] the longest wait (TSC / 256). */
uint32_t vx3dn_fr_stat[8],vx3dn_fr_two,vx3dn_fr_tear;int vx3dn_fr_pend; /* .695: vx3dn_fr_two, ring flips that moved IGA2 too */
uint32_t fr_seq; /* .532: public (the emulator's B1 test) */static int fr_dead,fr_lost;
/* .532 (review of .530, B1): a ring flip whose fence never came before the ring stopped (a hang's retire, a reset, a fresh start) did not
 * set the scanout address: VX3DN_ring_flip_done answered "done" for a stopped ring, so the flip code let writers into the old front while
 * the CRTC still showed it, and nothing wrote the new address. fr_gone (the ring not running, or about to start again) decides from the
 * fence itself; a flip it finds unrun is lost: VX3DN_ring_flip_lost tells the flip code once, which writes the address by the CPU and keeps
 * the old front protected until that is taken at a blank (vx855_flip.c fl_ring_lost). */
static void fr_gone(void) {if(vx3dn_fr_pend&&((fx_fence_read()-fr_seq)&0x8000UL))fr_lost=1;vx3dn_fr_pend=0;}
int VX3DN_ring_flip_lost(void) {int r; /* .881 (CRITIQUE_R12_880 R10-145): read and cleared under the engine lock (fr_gone sets it under cs_enter: a notice set between an unlocked read and clear was lost, and the CPU never wrote the new address) */
 if(!fr_lost)return 0;
 cs_enter();r=fr_lost;fr_lost=0;cs_leave();return r;}
static uint32_t xr_kick(int async,uint32_t *last);
/* .616 (board, .615 on the VX900, GTA3 with the ring alive all session: the picture flashes; .614, where the ring was given up after 16 s
 * and the CPU flipped from then on, did not): the flip in the ring is XR's 1106:5122 form (2D register 6C = 1, the wait for the
 * vertical blank, then the command regulator's 10/11/12). Neither is proven on the VX900, whose manual marks 60h-9Fh reserved, and
 * the clear and the draws that follow in the ring go to the old front at once. Not used there until a test shows the right words. */
int VX3DN_ring_flip_ok(void) {return !vx3dn_chip900&&!fr_dead&&!fault&&xr_state==2&&fx_rfenced&&!fx_ring_dead&&vx3dn_xr&&vx3dn_fetch&&vx3dn_cmd_off;}
static int vbw_queue(void) {
 unsigned long f;unsigned char old,unlock,a,b;uint32_t last,why=0;
 cs_enter();
 if(vx3dn_chip900||fault||xr_state!=2||!fx_rfenced||fx_ring_dead||!vx3dn_xr||!vx3dn_fetch||!vx3dn_cmd_off)why=1; /* .900L (R18_900K N03 B1, N03 B6: every VX3DN_ring_flip_ok test, the ring and fetch ones too, again under the lock): not on the VX900, as VX3DN_ring_flip_ok (01/6C unproven there; VX900 regression item) */
 else if(VX3D_lab_busy()||VX2D_busy())why=2;
 else{f=VX_irq_save();old=inp(0x3C4);unlock=sr(0x10);{const int w=!(unlock&1);if(w)sw(0x10,(unsigned char)(unlock|1));a=sr(0x1A);b=sr(0x1E);if(w)sw(0x10,unlock);}outp(0x3C4,old);VX_irq_restore(f); /* .900J (S213); .900L hard-coded (T900J: noise on four boards, on as they ran): SR10 written only when it is locked (submit and batch do so) */
  if(!(a&8)||!(b&1))why=3;
  else if(!xr_open())why=4;}
 if(!why){
  while(ring_wordp&3)ring_put(0xCC000000UL);
  ring_put(0xFE000000UL);ring_put(1);ring_put(0);ring_put(0xCC000000UL);ring_put(0x6C);ring_put(1);ring_put(0xCC000000UL);ring_put(0xCC000000UL);
  if(xr_kick(1,&last)==VX3DN_OK)vx3dn_vbw[1]++;else why=5;}
 if(why){vx3dn_vbw[2]++;vx3dn_vbw[3]=why;}
 cs_leave();return !why;
}
int VX3DN_ring_flip(uint32_t off,int two,int tear) { /* 1: queued in the ring (the caller has CR32 bit 0 set); 0: not (the CPU flips). two: IGA2
 * shows this frame buffer too (vx855_flip.c fl_iga2, a mirrored second monitor) */
 unsigned long f;unsigned char old,unlock,a,b;uint32_t last,why=0;int ok=0;
 cs_enter();
 if(!VX3DN_ring_flip_ok())why=1;
 else if((off&7)||VX3D_lab_busy()||VX2D_busy())why=2;
 else{f=VX_irq_save();old=inp(0x3C4);unlock=sr(0x10);{const int w=!(unlock&1);if(w)sw(0x10,(unsigned char)(unlock|1));a=sr(0x1A);b=sr(0x1E);if(w)sw(0x10,unlock);}outp(0x3C4,old);VX_irq_restore(f); /* .900J (S213); .900L hard-coded (T900J: noise on four boards, on as they ran): SR10 written only when it is locked (submit and batch do so) */
  if(!(a&8)||!(b&1))why=3; /* the engine's clocks are not left on: no asynchronous group */
  else if(!xr_open())why=4;}
 if(!why){
  /* .692 (T686-T691, board A: with 12 = 08 the regulator passed the 6C = 1 wait and stopped on the swap words, always early after a
   * fetcher start; probe fills after each part showed it; IGA2's blank, CR32, 200h, XP's 6C = 00C00000 idle wait before it, an empty block
   * and the flip address all ruled out): the swap is sent with 12's bit 2 set (0C: its own wait for the blank skipped). The 6C = 1 wait just
   * before it keeps the swap at the blank: two VXNOSYNC runs, 2,370 ring flips, no hang, every pass right and the picture clean. */
  /* .696: a no-vsync flip (tear, vx855_flip.c) leaves the 6C = 1 wait out: with CR32 bit 0 (real-time flipping) the swap is taken from
   * the next scan line, so the engine goes on at once instead of idling to the blank (3DMark2000 locked to 30, 15, 7.5 fps) */
  if(!tear){ring_put(0xFE000000UL);ring_put(1);ring_put(0);ring_put(0xCC000000UL);ring_put(0x6C);ring_put(1);}
  while(ring_wordp&3)ring_put(0xCC000000UL);
  ring_put(0xFE020420UL);ring_put(0x41C);ring_put(0x00110000UL);ring_put(0xCC000000UL);
  ring_put(0x10000000UL|(off&0xFFFFF8UL));ring_put(0x11000000UL|(off>>24));ring_put(0x1200000CUL);
  /* .695 (review of .694: .694 sent every flip by the CPU while IGA2 mirrored the desktop): IGA2's swap, the manual's 18h-1Ah (the same
   * fields as 10h-12h), with its blank wait skipped as IGA1's: both units take the address at IGA1's blank, as crtc_set writes both */
  if(two){ring_put(0x18000000UL|(off&0xFFFFF8UL));ring_put(0x19000000UL|(off>>24));ring_put(0x1A00000CUL);ring_put(0xCC000000UL);} /* 10 11 12 18 | 19 1A CC CC000099: the run stays whole quads */
  ring_put(0xCC000099UL);
  if(xr_kick(1,&last)==VX3DN_OK){fr_seq=fx_seq;vx3dn_fr_pend=1;ok=1;vx3dn_fr_stat[0]++;if(two)vx3dn_fr_two++;if(tear)vx3dn_fr_tear++;VX3DN_ev(20,off>>12);}else why=5;
 }
 if(!ok){vx3dn_fr_stat[1]++;vx3dn_fr_stat[5]=why;}
 cs_leave();return ok;
}
int VX3DN_ring_flip_done(void) { /* the last ring flip has run (its fence came), or the ring is gone */
 if(!vx3dn_fr_pend)return 1;
 if(xr_state!=2||!fx_rfenced){cs_enter(); /* .849 (REVIEW_848C 17d): tested again under the engine lock (a ring stopped, restarted and given a new flip between the test and fr_gone lost the new flip) */
  if(vx3dn_fr_pend&&(xr_state!=2||!fx_rfenced))fr_gone();cs_leave();if(vx3dn_fr_pend&&xr_state==2&&fx_rfenced)return 0;return 1;}
 {const uint32_t seq=fr_seq; /* .881 (CRITIQUE_R12_880 R10-145): this flip's number taken before the fence test, and its mark cleared under the
  * engine lock only if it is still this flip (VX3DN_ring_flip_wait runs outside vx_lock, before fl_wait_taken takes it: a flip another
  * thread queued between the test and the clear was wiped, and the next draw went into the buffer being shown) */
  if(((fx_fence_read()-seq)&0x8000UL)==0){int r;cs_enter();if(vx3dn_fr_pend&&fr_seq==seq)vx3dn_fr_pend=0;r=!vx3dn_fr_pend;cs_leave();return r;}} /* .890 (CRITIQUE_R15D_888 R10-308): done only when no newer flip is still marked (another thread's flip after seq was taken is waited for on the next pass) */
 return 0;
}
/* .667 (board, .666: one 3DMark 2001 frame queued more than 100 ms of drawing before its flip ran; this wait took the flip for lost, and
 * ring flips were off for the rest of the boot: HarborBench after it flipped by the CPU, each flip waiting for the engine and each
 * frame's clear for the blank, 11-20% slower in Direct3D): the rule of the ring's own waits (v10.465, xr_wait_b) here too. The flip is
 * given up only after 100 ms with neither the fetcher's position (43C) nor the fence moving, or after 2 s in all. vx3dn_fr_stat[1]
 * stays the declined count; the waits that went past 100 ms on progress are counted in vx3dn_fr_prog. */
uint32_t vx3dn_fr_prog;
int VX3DN_ring_flip_given_up(void) {return fr_dead;}
void VX3DN_ring_flip_wait(void) {
 uint32_t t=VX_tsc(),t0=Get_System_Time(),tp=t0,n,d,lrp,lfe,seq;
 int w,ext=0;
 if(VX3DN_ring_flip_done())return;
 vx3dn_fr_stat[2]++;w=VX_smp_wait_begin(); /* v10.437: a wait for the sampler; v10.439: this thread's entry */
 lrp=xr_rp();lfe=fx_rfenced?fx_fence_read():0;seq=fr_seq; /* .881 (R10-145): the flip this wait is for */
 for(n=0;!VX3DN_ring_flip_done();n++){
  if(!(n&63)){uint32_t now=Get_System_Time();
   if((uint32_t)(now-tp)>=100UL){uint32_t rp=xr_rp_st(lrp),fe=fx_rfenced?fx_fence_read():0;
    const uint32_t fs=read_mmio(0,0x400);
    if((uint32_t)(now-t0)<VX3DN_BUSY_MS&&(rp!=lrp||fe!=lfe||VX3DN_DRAWING(fs))){if(!ext){ext=1;vx3dn_fr_prog++;}if(rp==lrp&&fe==lfe)vx3dn_busy_ext[2]++;lrp=rp;lfe=fe;tp=now;} /* .831: as xr_wait_b */
    else{int rc,ran;cs_enter();if(!vx3dn_fr_pend){cs_leave();break;}
     if(fr_seq!=seq){seq=fr_seq;t0=tp=now;ext=0;lrp=xr_rp();lfe=fx_rfenced?fx_fence_read():0;cs_leave();continue;}
     if(fx_rfenced&&((fx_fence_read()-seq)&0x8000UL)==0){vx3dn_fr_pend=0;cs_leave();break;} /* .900L (R18_900K N03 B3): its fence came while the lock was awaited: done, no retire */ /* .881 (R10-145): another thread's newer flip is not this wait's to retire or mark dead; .892 (CRITIQUE_R16B_890 R10-344): the wait follows it instead of returning with it pending (the next draw landed in the buffer being shown), and gives it up only after its own 100 ms with no progress */
     vx3dn_fr_stat[4]++;
     rc=fx_retire(1);ran=hda&&!((fx_fence_read()-fr_seq)&0x8000UL);
     /* .695 (review of .694): decided after the retire. A flip whose group finished while the hang record sampled (xr_retire's late
      * finish) ran: ring flips stay on and nothing is lost. A real hang (rc 0) ends ring flips for the session; a flip not run is lost */
     if(rc&&ran)vx3dn_fr_late++;else{fr_dead=1;if(!ran)fr_lost=1;}
     vx3dn_fr_pend=0;cs_leave();break;}}}} /* .717 (review): cleared under the lock (after cs_leave another thread's new ring flip could set it first) */ /* .532 (B1): lost (fr_lost) */ /* a flip that never ran: the ring's hang handling, and no more ring flips this session */
 VX_smp_wait_end(w);
 d=(VX_tsc()-t)>>8;vx3dn_fr_stat[3]+=d;if(d>vx3dn_fr_stat[7])vx3dn_fr_stat[7]=d;
}
/* v10.418 (board, GTA3 v10.417: 1394 flips in the ring, no old-front waits; but each frame's depth clear, a 2D-engine fill, retired the
 * ring first, waiting for the flip's blank: 379 clears of 14.5 ms, retires 33.7 microseconds a packet): ACCEL_3D_RINGCLEAR (default 1):
 * with XP's ring running, a clear of a whole surface from its corner (depth and/or colour, no stencil, no masked word) is the same 2D solid
 * fill written into the ring (the fill of VXRING's test and of the ring's fence: 2D registers 04 08 14 1C 30 48 58 5C 20 4C 0C 10 00), so it
 * runs in order after the draws and the flip before it, and nothing waits. The depth first, the colour last, as the 2D path. Anything else
 * (stencil, a partial word, a rectangle not at 0,0) goes the usual way. vx3dn_rc_stat: [0] clears in the ring, [1] declined. */
uint32_t vx3dn_rc_stat[2];
static int rc_prep(const vx3dn_surface *s,uint32_t c,uint32_t right,uint32_t bottom,uint32_t bpp,uint32_t *o) {
 uint32_t two=s->format==VX3DN_RGB565||s->format==VX3DN_D16,w=right;
 if(two&&bpp==32){if(w&1)return 0;c=(c&0xFFFFUL)|(c<<16);w>>=1;}
 else if(!two&&bpp==16){if((c>>16)!=(c&0xFFFFUL))return 0;c&=0xFFFFUL;w<<=1;}
 else if((two?16UL:32UL)!=bpp)return 0;
 if(!w||!bottom||w>4096||bottom>4096||(s->offset&7)||(s->pitch&7))return 0;
 o[0]=s->offset;o[1]=s->pitch;o[2]=w;o[3]=bottom;o[4]=bpp==16?(c&0xFFFFUL):c;return 1;
}
static void rc_put(const uint32_t *o,uint32_t bpp) {
 static const uint32_t reg[13]={0x04,0x08,0x14,0x1C,0x30,0x48,0x58,0x5C,0x20,0x4C,0x0C,0x10,0x00};uint32_t val[13],k;
 val[0]=bpp==16?0x100UL:0x300UL;val[1]=(o[1]>>3)<<16;val[2]=o[0]>>3;val[3]=0;val[4]=0;val[5]=0;val[6]=o[4];val[7]=0;val[8]=0;
 val[9]=o[4];val[10]=((o[3]-1)<<16)|(o[2]-1);val[11]=0;val[12]=0xF0002001UL;
 while(ring_wordp&3)ring_put(0xCC000000UL);
 ring_put(0xFE000000UL);ring_put(13);ring_put(0);ring_put(0xCC000000UL);
 for(k=0;k<13;k++){ring_put(reg[k]);ring_put(val[k]);}
}
/* v10.453 (board, GTA3 v10.451 with Trails: about one back-buffer-to-texture copy a frame (Direct3D 8's CopyRects, 640x480), each through
 * the 2D engine after a retire of the whole ring: 4,130 retires "for a CPU access" in 4,227 frames, 2.1 ms each, the Blt 2.3 ms a frame):
 * ACCEL_D3D_RINGBLT (default 1; 0 = as before): with XP's ring running, such a copy (VX2D_RT: SRCCOPY, same format, the screen's depth,
 * distinct surfaces, clipped to its rectangles) is the same 2D screen-to-screen copy written into the ring as a group of its own (2D
 * registers 04 08 14 1C 30 48 58 5C 20 18 0C 10, then the command CC000001; the ring's fence after it), so it runs in order after the
 * draws that made the back buffer and before the draws that sample the texture, and nothing waits. A later CPU access retires the ring as
 * before (the fence). The state cache starts over (the texture's cached texels). Not taken: the ring off or dead, another ROP or format, a
 * key, overlapping surfaces, a surface the software cursor may be on, the 3D lab busy: the usual 2D path.
 * vx3dn_rb_stat: [0] copies in the ring, [1] not taken, [2] render-target copies by the 2D engine after the wait for the 3D work, [3] those
 * the 2D path declined (the HAL copies them on the CPU), [4] TSC / 256 of that wait (vx855_2d.c), [5] rectangles empty after the clip,
 * [6] TSC / 256 of the ring copies themselves. TEXDBG BC B5 / B6 / B7: off, on, read. */
uint32_t vx3dn_rb_stat[8];
int VX3DN_ring_copy(const vx2d_request *r) { /* 1: done in the ring; 0: not taken (the usual path follows); -1: the device lost */
 uint32_t bpp=hda?hda->bpp:0,last,dx=r->dx,dy=r->dy,sx=r->sx,sy=r->sy,w=r->width,h=r->height,t=PT(),k;unsigned long fl;unsigned char old,unlock,a,b;
 static const uint32_t reg[13]={0x04,0x08,0x14,0x1C,0x30,0x48,0x58,0x5C,0x20,0x18,0x0C,0x10,0x00};uint32_t val[13];
 if(fault||running||xr_state!=2||!fx_rfenced||fx_ring_dead||!vx3dn_xr||!vx3dn_fetch||!vx3dn_cmd_off||(bpp!=16&&bpp!=32)||r->bpp!=bpp)goto no;
 if(r->op!=VX2D_COPY||r->rop!=0xCC||(r->flags&~(VX2D_DDRAW|VX2D_CLIP|VX2D_RT))||r->src.offset==r->dst.offset)goto no;
 if((r->src.offset&7)||(r->dst.offset&7)||(r->src.pitch&7)||(r->dst.pitch&7))goto no;
 {const uint32_t se=r->src.offset+r->src.pitch*r->src.height,de=r->dst.offset+r->dst.pitch*r->dst.height;if(r->src.offset<de&&r->dst.offset<se)goto no;} /* .849 (16 small): any overlap left to the usual path (the ring's copy is a forward copy) */
 if(r->flags&VX2D_CLIP){uint32_t l=r->left>dx?r->left:dx,tp=r->top>dy?r->top:dy,rt=r->right<dx+w?r->right:dx+w,bt=r->bottom<dy+h?r->bottom:dy+h;
  if(l>=rt||tp>=bt){vx3dn_rb_stat[5]++;return 1;} /* nothing to copy */
  sx+=l-dx;sy+=tp-dy;dx=l;dy=tp;w=rt-l;h=bt-tp;}
 if(!w||!h||w>4096||h>4096||dx>4095||dy>4095||sx>4095||sy>4095)goto no;
 cs_enter();
 if(VESA_draw_needs_exclusion(r->src.offset,r->src.pitch*r->src.height)||VESA_draw_needs_exclusion(r->dst.offset,r->dst.pitch*r->dst.height)){cs_leave();goto no;} /* .885 (CRITIQUE_R14C_884 R10-236): tested under the engine lock, as batch_impl does (a flip between could make either the cursor's primary) */
 if(fault||running||xr_state!=2||!fx_rfenced||fx_ring_dead||(hda?hda->bpp:0)!=bpp){cs_leave();goto no;} /* .880 (R10-118): the ring's state again inside cs_enter (it can die, or a mode change alter bpp, between the first test and here; xr_open() would then restart it) */
 if(VX3D_lab_busy()){cs_leave();goto no;}
 fl=VX_irq_save();old=inp(0x3C4);unlock=sr(0x10);{const int w=!(unlock&1);if(w)sw(0x10,(unsigned char)(unlock|1));a=sr(0x1A);b=sr(0x1E);if(w)sw(0x10,unlock);}outp(0x3C4,old);VX_irq_restore(fl); /* .900J (S213); .900L hard-coded (T900J: noise on four boards, on as they ran): SR10 written only when it is locked (submit and batch do so) */
 if(!(a&8)||!(b&1)||!xr_open()){cs_leave();goto no;}
 val[0]=bpp==16?0x100UL:0x300UL;val[1]=((r->dst.pitch>>3)<<16)|(r->src.pitch>>3);val[2]=r->dst.offset>>3;val[3]=r->src.offset>>3;
 val[4]=0;val[5]=0;val[6]=0;val[7]=0;val[8]=0;val[9]=(sy<<16)|sx;val[10]=((h-1)<<16)|(w-1);val[11]=(dy<<16)|dx;val[12]=0xCC000001UL;
 while(ring_wordp&3)ring_put(0xCC000000UL);
 ring_put(0xFE000000UL);ring_put(13);ring_put(0);ring_put(0xCC000000UL);
 for(k=0;k<13;k++){ring_put(reg[k]);ring_put(val[k]);}
 if(xr_kick(1,&last)!=VX3DN_OK){last_result=VX3DN_LOST;cs_leave();return -1;}
 vx3dn_rb_stat[0]++;vx3dn_rb_stat[6]+=(PT()-t+128)>>8;vx3dn_forget();VX3DN_ev(22,w|(h<<16));
 cs_leave();return 1;
 no:vx3dn_rb_stat[1]++;return 0;
}
static uint32_t ring_clear(const vx3dn_packet *p) { /* VX3DN_OK: done in the ring; 0xFFFFFFFF: not taken (the usual path follows) */
 vx3dn_info i;vx3dn_packet *q=&request_copy;uint32_t f,bpp=hda?hda->bpp:0,oz[5],oc[5],hz=0,hc=0,cv,cm,last;unsigned long fl;unsigned char old,unlock,a,b;
 if(!vx3dn_clear2d||fault||xr_state!=2||!fx_rfenced||fx_ring_dead||!vx3dn_xr||!vx3dn_fetch||!vx3dn_cmd_off||(bpp!=16&&bpp!=32))return 0xFFFFFFFFUL;
 /* .852 (REVIEW_850C 39m): p is request_copy already (submit_impl copies first): copy_packet onto itself deleted */
 f=VX3DN_CLEAR_WHAT(q->clear_flags);
 if(!f||(f&~(VX3DN_CLEAR_TARGET|VX3DN_CLEAR_Z)))return 0xFFFFFFFFUL;
 VX3DN_info(&i);
 if(vx3dn_validate(q,&i)||q->clip.left!=0||q->clip.top!=0||q->clip.right<=0||q->clip.bottom<=0)goto no;
 if(f&VX3DN_CLEAR_Z){vx3dn_depth_word(q,&cv,&cm);if(!(cm==0xFFFFFFFFUL||(q->depth.format==VX3DN_D16&&cm==0xFFFFUL))||!rc_prep(&q->depth,cv,(uint32_t)q->clip.right,(uint32_t)q->clip.bottom,bpp,oz))goto no;hz=1;}
 if(f&VX3DN_CLEAR_TARGET){cv=q->target.format==VX3DN_RGB565?rgb565(q->clear_color):q->clear_color;if(!rc_prep(&q->target,cv,(uint32_t)q->clip.right,(uint32_t)q->clip.bottom,bpp,oc))goto no;hc=1;}
 if(VX3D_lab_busy()||VX2D_busy())goto no;
 fl=VX_irq_save();old=inp(0x3C4);unlock=sr(0x10);{const int w=!(unlock&1);if(w)sw(0x10,(unsigned char)(unlock|1));a=sr(0x1A);b=sr(0x1E);if(w)sw(0x10,unlock);}outp(0x3C4,old);VX_irq_restore(fl); /* .900J (S213); .900L hard-coded (T900J: noise on four boards, on as they ran): SR10 written only when it is locked (submit and batch do so) */
 if(hc&&VESA_draw_needs_exclusion(q->target.offset,q->target.pitch*q->target.height))goto no; /* .717 (review): a colour clear where the
  * software cursor may be drawn goes the usual way (submit_impl brackets it with FBHDA_access_begin / end); the ring's fill did not */
 if(!(a&8)||!(b&1)||!xr_open())goto no;
 if(hz)rc_put(oz,bpp);
 if(hc)rc_put(oc,bpp);
 if(xr_kick(1,&last)!=VX3DN_OK){last_result=VX3DN_LOST;return VX3DN_LOST;}
 vx3dn_rc_stat[0]++;vx3dn_clear2d_done++;submitted++;clears++;last_result=VX3DN_OK;vx3dn_forget();VX3DN_ev(21,f);
 return VX3DN_OK;
 no:vx3dn_rc_stat[1]++;return 0xFFFFFFFFUL;
}

/* v10.434: the sampling profiler (vx_smp.h). Asynchronous time-outs of 1 ms re-armed from their own callback while it is on; the
 * render thread is the last thread that sent draw packets (VX_smp_render, set by the submit IOCTLs); vx_smp_io_thread is the thread
 * inside Device_IO_Control (v10.439: each thread inside has an entry, smp_tt, with its engine waits: fetch_idle, the flip's waits). A frame's samples
 * wait in smp_fc / smp_fe / smp_fpg until its flip (VX_smp_frame) adds them to its class. The starting handle's close stops it. */
#include "vx_smp.h"
static vx_smp smp;static volatile uint32_t smp_on,smp_owner;
/* .900L (R18_900K N03 B9, B15): smp_tsh, ticks to ms (the RTC's rate: 1024 << smp_tsh a second); smp_seq, odd while a tick or a frame
 * changes the report (the report's read copies it again until a copy is whole) */
static uint32_t smp_tsh;static volatile uint32_t smp_seq;
volatile uint32_t vx_smp_render; /* the last thread that sent draw packets */
/* v10.439: the threads inside Device_IO_Control: depth (calls inside), wait (engine waits inside); an entry is freed when its thread leaves
 * its last call. smp_vxd_cyc: this frame's render-thread time inside (TSC / 256, outermost calls), added to its class at the flip. */
static struct {uint32_t thr,depth,wait;} smp_tt[16];static uint32_t smp_vxd_cyc,smp_tt_full,smp_tgen; /* .881 (review A 2): smp_tgen, the table's generation (bumped when the sampler's start clears it): a slot number carries it in bits 8-30, so a call that entered before the clear leaves nothing in an entry now another thread's */
static int smp_tslot(uint32_t thr,int add) {int k,f=-1;for(k=0;k<16;k++){if(smp_tt[k].thr==thr)return k;if(f<0&&!smp_tt[k].thr)f=k;}
 if(!add||f<0){if(add)smp_tt_full++;return -1;}smp_tt[f].thr=thr;smp_tt[f].depth=0;smp_tt[f].wait=0;return f;}
void VX_smp_enter(uint32_t *slot,uint32_t *t0) {uint32_t thr=(uint32_t)Get_Cur_Thread_Handle(),g;unsigned long f=VX_irq_save();int k=smp_tslot(thr,1);if(k>=0)smp_tt[k].depth++;g=smp_tgen;VX_irq_restore(f);*slot=k<0?0xFFFFFFFFUL:((uint32_t)k|(g<<8));*t0=VX_tsc();}
static uint32_t smp_last_code,smp_blk,smp_blk_v86,smp_blk_code;
/* a blocked stretch ended (by the render thread's next sample, or .849 22j: by smp_stop, which dropped the open one: the one that matters in a hang) */
static void smp_blk_commit(void) {const uint32_t ms=(smp_blk+((1UL<<smp_tsh)>>1))>>smp_tsh,b=ms<=1?0:ms<=5?1:ms<=10?2:ms<=15?3:ms<=20?4:ms<=50?5:ms<=200?6:7;uint32_t k; /* .900L (N03 B9): the stretch in ms (it was in ticks: 8 a ms at 8192 Hz) */
 smp.blk_hist[b]++;smp.blk_ms+=ms;smp.blk_v86ms+=(smp_blk_v86+((1UL<<smp_tsh)>>1))>>smp_tsh; /* .900L (N03 B9): ticks to ms at the RTC's rate */
 for(k=0;k<8;k++)if(smp.blk_code[k]==smp_blk_code||!smp.blk_code_n[k]){smp.blk_code[k]=smp_blk_code;smp.blk_code_n[k]++;smp.blk_code_ms[k]+=ms;break;}
 smp_blk=0;smp_blk_v86=0;}
void VX_smp_leave(uint32_t slot0,uint32_t t0,uint32_t code) {uint32_t d=VX_tsc()-t0,slot=slot0&0xFFUL;unsigned long f=VX_irq_save();
 if(slot0!=0xFFFFFFFFUL&&(slot0>>8)==smp_tgen&&slot<16&&smp_tt[slot].thr){if(smp_tt[slot].depth)smp_tt[slot].depth--;
  if(!smp_tt[slot].depth){if(smp_tt[slot].thr==vx_smp_render){smp_vxd_cyc+=(d+128)>>8;smp_last_code=code;}smp_tt[slot].thr=0;smp_tt[slot].wait=0;}}
 VX_irq_restore(f);}
int VX_smp_wait_begin(void) {int k;unsigned long f;if(!smp_on)return -1;f=VX_irq_save();k=smp_tslot((uint32_t)Get_Cur_Thread_Handle(),0);if(k>=0){smp_tt[k].wait++;k|=(int)(smp_tgen<<8);}VX_irq_restore(f);return k;}
void VX_smp_wait_end(int k0) {unsigned long f;const uint32_t k=(uint32_t)k0&0xFFUL;if(k0<0)return;f=VX_irq_save();if(((uint32_t)k0>>8)==smp_tgen&&k<16&&smp_tt[k].wait)smp_tt[k].wait--;VX_irq_restore(f);} /* .881 (review A 2): the same generation only */
int VX_smp_on_render(void) {return vx_smp_render&&(uint32_t)Get_Cur_Thread_Handle()==vx_smp_render;} /* .881 (CRITIQUE_R12_880 R10-158): the calling thread is the render thread */
void VX_smp_set_render(void) {if(smp_on)vx_smp_render=(uint32_t)Get_Cur_Thread_Handle();} /* the submit IOCTLs; .820 (S1): only while the sampler runs (only it reads the mark; its next submit sets it) */
static uint32_t smp_fc[VX_SMP_CATS],smp_fe[VX_SMP_CATS],smp_fw[VX_SMP_CATS],smp_prev,smp_gb[7],smp_lastpk; /* .520: smp_fw the frame's time-weighted
 * samples (TSC / 1024), smp_prev the last tick's TSC, smp_gb the gap buckets' bounds in TSC / 1024 */static uint16_t smp_fpg[2048];static uint32_t smp_fpgn;static uint16_t smp_fln[2048];static uint32_t smp_flnn;static uint16_t smp_fvl[1024];static uint32_t smp_fvln; /* .549: the frame's VxD lines */ /* .534: the frame's 64-byte lines (vx_smp.line) */
uint32_t vx_smp_active(void) {return smp_on;}
static uint32_t smp_slot(unsigned long *keys,uint32_t n,uint32_t key) { /* open addressing; key 0 is never a page here (EIP >> 12 of code) */
 uint32_t h=(key*2654435761UL)&(n-1),k;
 for(k=0;k<16;k++){uint32_t i=(h+k)&(n-1);if(keys[i]==key)return i;if(!keys[i]){keys[i]=key;return i;}}
 return 0xFFFFUL;
}
uint32_t vx_smp_le[64][2],vx_smp_ln; /* E772 (below) */
static uint32_t smp_client(uint32_t *eip,uint32_t *cs,uint32_t *efl) { /* the current thread's ring-3 registers (Client_Reg_Struc: EIP +24h, CS +28h, EFLAGS +2Ch) */
 uint32_t vm=(uint32_t)Get_Cur_VM_Handle(),cp;
 if(vm<0xC0000000UL)return 0;cp=*(volatile uint32_t*)(vm+8);if(cp<0xC0000000UL||cp>0xFFFFF000UL)return 0;
 *eip=*(volatile uint32_t*)(cp+0x24);*cs=*(volatile uint16_t*)(cp+0x28);*efl=*(volatile uint32_t*)(cp+0x2C);return 1;
}
/* .512: what ran while a thread waited in cs_enter (sampled; VXD3DMON, TEXDBG BC D0-D4): [0] samples, [1] a thread in this VxD's calls,
 * [2] V86 code, [3] 16-bit protected-mode code, [4] 32-bit code, [5] no client registers; the 24 commonest places (key: V86 0x40000000 | CS,
 * 16-bit 0x80000000 | CS << 8 | IP >> 8 (.513: the block, to name the code from its module's map), 32-bit EIP >> 12) with their counts */
uint32_t vx_csw[6],vx_csw_key[24],vx_csw_n[24]; /* .513: 24 places; 16-bit ones by CS and 256-byte block of IP */
static void csw_note(uint32_t thr) {
 uint32_t eip=0,cs=0,efl=0,key,k;int t=smp_tslot(thr,0);
 vx_csw[0]++;
 if(t>=0&&smp_tt[t].depth){vx_csw[1]++;return;}
 if(!smp_client(&eip,&cs,&efl)){vx_csw[5]++;return;}
 if(efl&0x20000UL){vx_csw[2]++;key=0x40000000UL|cs;}else if(cs!=smp.flat_cs){vx_csw[3]++;key=0x80000000UL|((cs&0xFFFFUL)<<8)|((eip&0xFFFFUL)>>8);}else{vx_csw[4]++;key=eip>>12;}
 for(k=0;k<24;k++)if(vx_csw_key[k]==key&&vx_csw_n[k]){vx_csw_n[k]++;return;}
 for(k=0;k<24;k++)if(!vx_csw_n[k]){vx_csw_key[k]=key;vx_csw_n[k]=1;return;}
}
/* .521: the RTC's periodic interrupt as the sampler's clock (VXSMPCAL v1.0 on .520: the VMM's time-outs came every 4.5-5 ms on the
 * desktop and the samples did not follow the time the code spent; a hardware interrupt is taken wherever the processor is). IRQ 8
 * virtualized (VPICD) while the sampler runs on it; register A's rate 6 (1024 a second), register B's PIE set; each interrupt reads
 * register C (the RTC's acknowledgement), takes the sample, and ends with the physical EOI; at the stop A and B as they were and the IRQ
 * back to VPICD's default behaviour. Not available (no sampling): IRQ 8 already virtualized, or B's PIE already set. */
#include "vpicd.h"
static uint32_t rtc_h;static unsigned char rtc_a0,rtc_b0;static VPICD_IRQ_Descriptor rtc_vid;static volatile uint32_t smp_clk;
static uint32_t vp_virt(VPICD_IRQ_Descriptor *d) {uint32_t h=0;_asm{push edi
 mov edi,[d]}
 VxDCall(VPICD,Virtualize_IRQ)
 _asm{jc vp_fail
 mov [h],eax
 vp_fail: pop edi}
 return h;}
static void vp_eoi(uint32_t h) {_asm{mov eax,[h]}VxDCall(VPICD,Phys_EOI)}
static void vp_unmask(uint32_t h) {_asm{mov eax,[h]}VxDCall(VPICD,Physically_Unmask)}
static void vp_mask(uint32_t h) {_asm{mov eax,[h]}VxDCall(VPICD,Physically_Mask)}
static void vp_default(uint32_t h) {_asm{mov eax,[h]}VxDCall(VPICD,Force_Default_Behavior)}
/* .706 VX800 fix (board, HP thin client: the whole system froze while the sampler ran, under HarborBench; the freeze stopped with
 * NMI kept masked): every RTC access writes the index with bit 7 set, NMI masked, for as long as the sampler runs. The index the
 * handler wrote before (0x0C) cleared bit 7 about 1024 times a second. The VX800 raised an NMI under that load from a source of its
 * own (port 61h's SERR# and IOCHK reporting are off on that board; Windows normally runs with NMI enabled, port 70h read 0B before
 * the sampler); with NMI masked it is not taken. rtc_p70: port 70h as found before the sampler's first access, its bit 7 put back
 * when the sampler stops (FF: the port does not read back; then NMI enabled, Windows' normal state). Where the port reads back, the
 * handler also puts back the CMOS index it found (bit 7 set): code between its own index write and data read gets its register. */
static unsigned char rtc_p70;
/* .713 (VX800 hand-off), a known limit of the sampler: while it owns IRQ 8 the interrupt is not passed on to the VMs' INT 70h, so a BIOS
 * timed wait started during sampling (INT 15h 83h/86h: the BIOS sets 40:A0 bit 0 and counts 40:9C down in its INT 70h) would not end until
 * the sampler stops. Never seen; a wait already running when the sampler starts keeps it from starting (register B's PIE set: not available). */
static unsigned char cmos_r(unsigned char i) {outp(0x70,(unsigned char)(i|0x80));return (unsigned char)inp(0x71);}
static void cmos_w(unsigned char i,unsigned char v) {outp(0x70,(unsigned char)(i|0x80));outp(0x71,v);}
static void rtc_nmi_restore(void) {outp(0x70,rtc_p70!=0xFF?rtc_p70:(unsigned char)0x0D);} /* port 70h as found (NMI and index); not readable: index D (read-only), NMI enabled */
void __stdcall smp_tick(DWORD late,DWORD ref);
static uint32_t smp_esp(void);
#pragma aux smp_esp = "mov eax,esp" value [eax] modify exact [eax]; /* .549: the sampler's own stack pointer (the interrupted frame is above it) */
void __stdcall rtc_irq(DWORD h) {unsigned char i0=(unsigned char)inp(0x70);(void)cmos_r(0x0C);if(rtc_p70!=0xFF)outp(0x70,(unsigned char)(i0|0x80));if(smp_on&&smp_clk==1)smp_tick(0,0);vp_eoi(h);}
void __declspec(naked) rtc_hw(void) {_asm {pushad
 cld /* .706 fix: the interrupted code may have the direction flag set (GDI's backward copies); the C code below assumes it clear. IRET restores the program's own */
 push eax
 call rtc_irq
 popad
 clc
 retn}}
static int rtc_start(unsigned rsel) { /* with interrupts off; .845 (REVIEW_843B 1e): rsel the RTC's rate select, 3 (8192 Hz) to 6 (1024 Hz, as before) */
 if(!rtc_h){rtc_vid.IRQ_Number=8;rtc_vid.Options=0;rtc_vid.Hw_Int_Proc=(DWORD)rtc_hw;rtc_vid.Virt_Int_Proc=0;rtc_vid.EOI_Proc=0;rtc_vid.Mask_Change_Proc=0;
  rtc_vid.IRET_Proc=0;rtc_vid.IRET_Time_Out=500;rtc_vid.Hw_Int_Ref=0;rtc_h=vp_virt(&rtc_vid);if(!rtc_h)return 0;}
 rtc_p70=(unsigned char)inp(0x70); /* .706 fix: NMI as found */
 rtc_a0=cmos_r(0x0A);rtc_b0=cmos_r(0x0B);
 if(rtc_b0&0x70){rtc_nmi_restore();vp_default(rtc_h);rtc_h=0;return 0;} /* someone's periodic interrupt already; .890 (CRITIQUE_R15D_888 R10-318): or alarm / update interrupts (AIE, UIE: the sampler's handler reads register C and passes neither on, so their user lost them while sampling) */
 if(rsel<3||rsel>6)rsel=6;
 cmos_w(0x0A,(unsigned char)((rtc_a0&0xF0)|rsel));cmos_w(0x0B,(unsigned char)(rtc_b0|0x40));(void)cmos_r(0x0C);rtc_nmi_restore();vp_unmask(rtc_h);return 1; /* .900L (R18_900K N03 B8): port 70h put back as found (it was left at register C) */
}
static void rtc_stop(void) { /* with interrupts off */
 if(!rtc_h)return;
 {const unsigned char now=(unsigned char)inp(0x70); /* .900L (R18_900K N03 B8): the index as it is now (another user's), not the one from the start */
 cmos_w(0x0B,rtc_b0);cmos_w(0x0A,rtc_a0);(void)cmos_r(0x0C);if(rtc_p70!=0xFF&&now!=0xFF)outp(0x70,(unsigned char)((now&0x7F)|(rtc_p70&0x80)));else rtc_nmi_restore();vp_mask(rtc_h);vp_default(rtc_h);rtc_h=0;}
}
void __stdcall smp_tick(DWORD late,DWORD ref) {
 uint32_t t0=VX_tsc(),c,thr,eip=0,cs=0,efl=0,eng=0,w=1+late,pg=0xFFFFUL,dt;(void)ref;
 if(!smp_on)return;
 smp_seq++; /* .900L (N03 B15): the report changing */
 dt=(t0-smp_prev)>>10;smp_prev=t0; /* .520: the time this sample stands for */
 smp.samples++;smp.late_ms+=late;
 if(mapped){uint32_t s=*(volatile uint32_t*)(mapped+0x400);eng=s!=0xFFFFFFFFUL&&(s&VX3DN_IDLE_MASK); /* .853 (43b): bit 20 too */}
 thr=(uint32_t)Get_Cur_Thread_Handle();
 if(vx_cs_waiter&&thr!=vx_cs_waiter)csw_note(thr); /* .512 */
 if(vx_smp_render){ /* v10.439: a stretch with the render thread not running, ended by its next sample */
  if(thr!=vx_smp_render){if(!smp_blk)smp_blk_code=smp_last_code;smp_blk+=w;}
  else if(smp_blk)smp_blk_commit();}
 if(!vx_smp_render)c=VX_SMP_NONE;
 else if(thr==vx_smp_render){
  {int k=smp_tslot(thr,0);if(k>=0&&smp_tt[k].depth)c=smp_tt[k].wait?VX_SMP_RWAIT:VX_SMP_RVXD;else c=0xFF;}
  if(c==VX_SMP_RVXD&&smp_fvln>=1024)smp.drop[0]++; /* .900L (N03 B11) */
  if(c==VX_SMP_RVXD&&smp_fvln<1024){uint32_t vm=(uint32_t)Get_Cur_VM_Handle(),cp=vm>=0xC0000000UL?*(volatile uint32_t*)(vm+8):0,sp=smp_esp(),a,e=0; /* .549 */
   if(cp>sp&&cp-sp<0x4000UL){for(a=sp;a+12<=cp;a+=4){const uint32_t x=*(volatile uint32_t*)a,y=*(volatile uint32_t*)(a+4),z=*(volatile uint32_t*)(a+8);
     if(x>=0xC0000000UL&&y==0x28UL&&(z&0xFFC08028UL)==0&&(z&0x202UL)==0x202UL){e=x;break;}}}
   if(!e)smp.vline_miss++;
   else if(e-(smp.vxd_ref-0x60000UL)<0x80000UL)smp_fvl[smp_fvln++]=(uint16_t)smp_slot(smp.vline,VX_SMP_VLINES,e>>6);
   else smp.vline_vmm++;}
  if(c==0xFF){if(!smp_client(&eip,&cs,&efl)||(efl&0x20000UL)||cs!=smp.flat_cs)c=VX_SMP_R16;
  else if(eip-smp.hal_base<smp.hal_size)c=VX_SMP_RHAL;
  else{c=VX_SMP_RCODE;pg=smp_slot(smp.page,VX_SMP_PAGES,eip>>12);}
  if((c==VX_SMP_RHAL||c==VX_SMP_RCODE)&&smp_flnn>=2048)smp.drop[1]++; /* .900L (N03 B11) */
  if((c==VX_SMP_RHAL||c==VX_SMP_RCODE)&&smp_flnn<2048)smp_fln[smp_flnn++]=(uint16_t)smp_slot(smp.line,VX_SMP_LINES,eip>>6);}} /* .534: FFFF no slot */
 else{
  if(!smp_client(&eip,&cs,&efl)||(efl&0x20000UL)||cs!=smp.flat_cs)c=VX_SMP_O16;
  else{c=VX_SMP_OCODE;if(eip>=0x80000000UL){pg=smp_slot(smp.opage,VX_SMP_OPAGES,eip>>12);if(pg!=0xFFFFUL)pg|=0x8000UL;}else pg=0xFFFEUL;}}
 {extern uint32_t vx_smp_le[64][2],vx_smp_ln;const uint32_t i=vx_smp_ln&63;vx_smp_le[i][0]=c|((thr==vx_smp_render)?0x100UL:0)|((cs&0xFFFFUL)<<16);vx_smp_le[i][1]=eip;vx_smp_ln++;} /* E772: the last 64 samples as they were taken (the category, the render thread's mark, the selector, the instruction address: 0 when the registers were not read), for a program that has stopped between frames (the page tables above are filled only when a frame ends); TEXDBG BC 45A00xx reads them (VXHANG) */
 if(c==VX_SMP_O16&&smp_blk&&cs&&(efl&0x20000UL))smp_blk_v86+=w; /* v10.439 */
 if((c==VX_SMP_R16||c==VX_SMP_O16)&&cs){uint32_t o=c==VX_SMP_O16; /* v10.438: which 16-bit code (or V86) */
  if(efl&0x20000UL)smp.v86n[o]+=w;else{uint32_t k;for(k=0;k<16;k++)if(smp.cs16[k]==cs||!smp.cs16[k]){smp.cs16[k]=cs;smp.cs16n[k][o]+=w;break;}if(k==16)smp.cs16_other+=w;}}
 smp_fc[c]+=w;if(eng)smp_fe[c]+=w;
 { /* .520: time-weighted; the gap before this tick by where it landed; the VxD's phase */
  uint32_t l=c==VX_SMP_RWAIT||c==VX_SMP_RVXD?1:c==VX_SMP_RHAL||c==VX_SMP_RCODE||c==VX_SMP_R16?0:c==VX_SMP_NONE?3:2,b=0;
  while(b<7&&dt>=smp_gb[b])b++;
  smp_fw[c]+=dt;smp.tw_total+=dt;smp.n_all[c]++;smp.tw_all[c]+=dt;smp.gap_n[l][b]++;smp.gap_t[l]+=dt;
  if(l==1){uint32_t ph=vx_smp_ph&15;smp.ph_n[ph]++;smp.ph_t[ph]+=dt;}}
 if((c==VX_SMP_RCODE||c==VX_SMP_OCODE)&&smp_fpgn>=2048)smp.drop[2]++; /* .900L (N03 B11) */
 if((c==VX_SMP_RCODE||c==VX_SMP_OCODE)&&smp_fpgn<2048)smp_fpg[smp_fpgn++]=(uint16_t)(c==VX_SMP_OCODE&&pg==0xFFFFUL?0xFFFDUL:pg); /* FFFF: the render thread's table full; FFFD: the other table full; FFFE: another process's private page */
 smp.tick_cycles+=(VX_tsc()-t0+128)>>8;
 smp_seq++; /* .900L (N03 B15) */
}
static uint32_t smp_run_last,smp_run_thr;uint32_t vx_smp_pkbias; /* 0; the emulator's checks add packets here */
static uint32_t smp_lasttri,smp_tri;
void VX_smp_frame(uint32_t iv) { /* a flip: the frame since the last one ended (iv ms; 0: the first) */
 uint32_t k,g,pk,thr,run,rd=0xFFFFFFFFUL;unsigned long f;
 if(!smp_on)return;
 {const uint32_t g0=smp_tgen; /* .900L (R18_900K N03 B12): the session this frame began in (a stop and a new start between: not this frame's) */
 thr=(uint32_t)Get_Cur_Thread_Handle();run=Get_Thread_Exec_Time((void*)thr);
 if(thr==smp_run_thr&&run>=smp_run_last)rd=run-smp_run_last;smp_run_thr=thr;smp_run_last=run;
 f=VX_irq_save();if(!smp_on||smp_tgen!=g0){VX_irq_restore(f);return;}smp_seq++; /* .900L (N03 B12, B15) */ /* .881 (CRITIQUE_R12_880 R10-157): a restart (smp_stop, the memset) between the first test and here added the old session's frame to the new one */
 pk=submitted+vx_smp_pkbias-smp_lastpk;smp_lastpk=submitted+vx_smp_pkbias;smp.frames_seen++;
 {extern uint32_t vx3dn_geo[4];uint32_t t=vx3dn_geo[2]-smp_lasttri;smp_lasttri=vx3dn_geo[2];smp_tri=t;} /* v10.441: the frame's triangles */
 g=pk>=smp.pk_threshold?(iv>=75?1:0):2;
 if(iv){for(k=0;k<VX_SMP_CATS;k++){smp.cat[g][k]+=smp_fc[k];smp.eng[g][k]+=smp_fe[k];}
  for(k=0;k<VX_SMP_CATS;k++)smp.tw[g][k]+=smp_fw[k];
  smp.frames[g]++;smp.frame_ms[g]+=iv;smp.tri[g]+=smp_tri;smp.vxd_cyc[g]+=smp_vxd_cyc;if(rd!=0xFFFFFFFFUL){smp.run_ms[g]+=rd;smp.run_n[g]++;}if(g<2)smp.hist[iv<1000?iv:1000]++;
  if(g<2)for(k=0;k<smp_fpgn;k++){uint32_t p=smp_fpg[k];
   if(p==0xFFFFUL)smp.page_other[g]++;else if(p==0xFFFDUL||p==0xFFFEUL)smp.opage_other[g]++;else if(p&0x8000UL)smp.opn[p&0x7FFFUL][g]++;else smp.pn[p][g]++;}
  if(g<2)for(k=0;k<smp_flnn;k++){uint32_t l=smp_fln[k];if(l==0xFFFFUL)smp.line_other++;else smp.ln[l]++;}
  if(g<2)for(k=0;k<smp_fvln;k++){uint32_t l=smp_fvl[k];if(l==0xFFFFUL)smp.vline_other++;else smp.vln[l]++;}}
 for(k=0;k<VX_SMP_CATS;k++){smp_fc[k]=0;smp_fe[k]=0;smp_fw[k]=0;}smp_fpgn=0;smp_flnn=0;smp_fvln=0;smp_vxd_cyc=0;
 smp_seq++;VX_irq_restore(f);}
}
/* v10.436: the time-out's handle is only taken and cancelled with interrupts off (a tick in between would have fired it: a dead handle,
 * which the VMM may have given to another time-out) */
static void smp_stop(void) {unsigned long f=VX_irq_save();smp_on=0;smp.on=0;if(smp_clk==1)rtc_stop();smp_clk=0;if(smp_blk)smp_blk_commit();VX_irq_restore(f);smp.stop_ms=Get_System_Time();} /* .849 (22j): the open blocked stretch committed */
void VX_smp_exit(void) {if(smp_on)smp_stop();} /* .849 (24e M47): Device_Exit puts the RTC back even if a handle was never closed */
static volatile int smp_gate;static volatile uint32_t smp_close_pending; /* .849 (17b) */
DWORD VX_smp_ioctl(const DWORD *in,DWORD nin,DWORD *out,DWORD nout,DWORD hdev) { /* bytes returned */
 const DWORD op=nin>=4?in[0]:0xFFFFFFFFUL,kind=nin>=12?in[2]:0; /* .850 (the .850 review): the op and the kind read once (the caller's memory) */
 if(nin<4)return 0;
 if(op>3||((op==1||op==3)&&nin<12)||(op==3&&(nout<4||kind>2)))return 0; /* .850 (REVIEW_849A 25c, M56 / M57): a short start, an unknown op or a calibration kind above 2 refused (0 bytes), not answered with the report */
 if(op==1&&nin>=12){uint32_t eip=0,cs=0,efl=0;const unsigned rsel0=nin>=16?(unsigned)((in[3]>>8)&15):6U; /* .849 (REVIEW_848C 17a): the caller's word read here, with interrupts on (a fault with IF clear is a crash) */
  {unsigned long f0=VX_irq_save();const int was=smp_gate;if(!was){smp_gate=1;smp_owner=hdev;smp_close_pending=0;}VX_irq_restore(f0);if(was)return 0;} /* E776 (outside audit, VXD-13): one start or stop at a time (two starts at once saved the clock's registers twice); .862 (REVIEW_860F 67f): the owner named, and an old pending close cleared, in the block that takes the gate */
  if(smp_on)smp_stop();
  smp_owner=hdev; /* .852 (REVIEW_850C 39l): the owner named before the 8 ms calibration (a close during it was recorded under the old one or dropped) */
  memset(&smp,0,sizeof(smp));smp.version=VX_SMP_VERSION;smp.vxd_ref=(uint32_t)smp_tick;smp_fvln=0; /* .549 */smp.hal_base=in[1];smp.hal_size=in[2];smp.pk_threshold=50;
  if(smp_client(&eip,&cs,&efl))smp.flat_cs=cs; /* the caller is a Win32 program: its CS is the flat code selector */
  {uint32_t k;for(k=0;k<VX_SMP_CATS;k++){smp_fc[k]=0;smp_fe[k]=0;smp_fw[k]=0;}}
  { /* .520: the TSC's rate over 8 ms of the system clock, and the gap buckets' bounds (us) in TSC / 1024 */
   static const uint32_t us[7]={500,900,1100,1500,2500,5000,20000};uint32_t m=Get_System_Time(),a,b,k,khz;
   while(Get_System_Time()==m);a=VX_tsc();m=Get_System_Time();{uint32_t e;while((uint32_t)((e=Get_System_Time())-m)<8);b=VX_tsc(); /* .900L (R18_900K N03 B13): the end's time read with its TSC, once */
   khz=(b-a)/((uint32_t)(e-m));}if(khz<10000)khz=1000000UL;smp.tsc_khz=khz;
   for(k=0;k<7;k++)smp_gb[k]=us[k]*(khz>>10)/1000UL;} /* no 64-bit arithmetic in the VxD */smp_fpgn=0;smp_flnn=0;smp_fvln=0;smp_lastpk=submitted;{extern uint32_t vx3dn_geo[4];smp_lasttri=vx3dn_geo[2];}smp_run_thr=0;smp_vxd_cyc=0;smp_tt_full=0;smp_blk=0;smp_blk_v86=0;smp_last_code=0;
  smp.start_ms=Get_System_Time();vx_smp_render=0; /* .849 (22j B31): the last session's render thread forgotten */
  {unsigned long f2=VX_irq_save();memset(smp_tt,0,sizeof(smp_tt));smp_tt_full=0;smp_tgen=(smp_tgen+1UL)&0x7FFFFFUL;VX_irq_restore(f2);} /* .881 (CRITIQUE_R12_880 U84): the thread table too (a thread that never came back from a wait kept its entry for every later session; a call still inside finds its slot empty and leaves it so) */{unsigned long f=VX_irq_save();smp_prev=VX_tsc();smp_clk=0;
   {unsigned rsel=rsel0;if(rsel<3||rsel>6)rsel=6; /* .845: in[3] bits 11:8 the rate select 3-6 (8192-1024 Hz; else 6), read only from a 16-byte request */
   {uint32_t k;for(k=0;k<7;k++)smp_gb[k]>>=6U-rsel;}smp_tsh=6U-rsel; /* .900L (N03 B9) */ /* .845 (review): the gap buckets' bounds at the tick's period (sized for 976 us ticks) */
   if(rtc_start(rsel)){smp_clk=1;smp.clk=1UL|0x100UL|((uint32_t)rtc_p70<<16)|((uint32_t)rsel<<24);smp_on=1;smp.on=1;}} /* .706 fix: clk bits 7:0 the clock (1 RTC), bit 8 NMI masked while sampling, bits 23:16 port 70h as found */ /* .521: the RTC; .524: the only clock (the VMM's time-outs, biased in-game, removed;
    * in[3] ignored): with IRQ 8 or the RTC's periodic interrupt taken the sampler does not start */
   VX_irq_restore(f);}{unsigned long f1=VX_irq_save();const int stop=smp_close_pending&&smp_close_pending==smp_owner&&smp_on;smp_close_pending=0;if(!stop)smp_gate=0;VX_irq_restore(f1);if(stop){smp_stop();smp_gate=0;}}} /* .856 (REVIEW_854C 53h): the gate opened inside the same interrupts-off block (a close between the restore and the gate's clear was recorded and never run: the RTC left hooked, NMI masked) */ /* .852 (39l): the pending close taken and cleared with interrupts off */ /* v10.436: armed with interrupts off; .849 (17b): a close that came during the start */
 else if(op==0){unsigned long f0=VX_irq_save();const int was=smp_gate;if(!was)smp_gate=1;else smp_close_pending=smp_owner;VX_irq_restore(f0);if(!was){if(smp_on)smp_stop();smp_gate=0;}} /* .885 (CRITIQUE_R14C_884 R10-237): a stop during a start's calibration is left for the start to carry out (it was dropped: IRQ 8 hooked after the stop returned) */
 else if(op==3&&nin>=12&&nout>=4){ /* .520: VXSMPCAL's spin inside the VxD (vx_smp.h) */
  const uint32_t w1=((const volatile uint32_t*)in)[1];uint32_t want=w1>200000UL?200000UL:w1,khz=smp.tsc_khz?smp.tsc_khz:1000000UL,o=vx_smp_ph,t=VX_tsc(),n,k; /* .856 (REVIEW_854C 53h): the caller's word read once (read twice, a second thread changing it between got past the 200 ms cap with interrupts off) */
  unsigned long f=0;
  n=want*(khz/1000UL);
  VX_smp_set_render();vx_smp_ph=VX_SMP_PH_CAL;
  if(kind==2)f=VX_irq_save();
  if(kind&&xr_use_nt()){ /* the ring's pattern: MOVNTI a staging block over a buffer, then CLFLUSH its lines, as a group's copy and flush */
   uint32_t *d=probe_buf;while(VX_tsc()-t<n){xr_copy(d,xr_stage,1024);xr_mfence();for(k=0;k<4096;k+=64)xr_clflush((unsigned long)d+k);}}
  else while(VX_tsc()-t<n){volatile uint32_t x=0;for(k=0;k<64;k++)x+=k;}
  if(kind==2)VX_irq_restore(f);
  vx_smp_ph=o;out[0]=VX_tsc()-t;return 4;}
 smp.tt_full=smp_tt_full;
 if(nout>=sizeof(smp)){uint32_t tries=0,s1; /* .900L (R18_900K N03 B15): copied again until no tick or frame changed it meanwhile (smp_seq even and the same before and after; at most 8 tries, interrupts on) */
  do{s1=smp_seq;memcpy(out,&smp,sizeof(smp));}while(((s1&1)||s1!=smp_seq)&&++tries<8);
  return sizeof(smp);}
 if(nout>=8){out[0]=smp.version;out[1]=smp.on;return 8;}
 return 0;
}
/* .849 (REVIEW_848C 17b): through smp_gate as start and stop are (a close during the start's 8 ms calibration found smp_on 0 and the start
 * then armed IRQ 8 for a closed handle); a start in progress is stopped by its own end (smp_close_pending) */
void VX_smp_close(DWORD hdev) {unsigned long f0=VX_irq_save();const int was=smp_gate;if(!was)smp_gate=1;else if(hdev==smp_owner)smp_close_pending=hdev;VX_irq_restore(f0); /* .862 (REVIEW_860F 67f): the pending close recorded with interrupts still off (a start ending in the window missed it: IRQ 8 left hooked) */
 if(was)return; /* .852 (39l): only the owner's close (the owner is named before calibrating) */
 {unsigned long f1=VX_irq_save();const int stop=(smp_close_pending&&smp_close_pending==smp_owner&&smp_on)||(smp_on&&hdev==smp_owner);smp_close_pending=0;if(!stop)smp_gate=0;VX_irq_restore(f1);if(stop){smp_stop();smp_gate=0;}}} /* .890 (CRITIQUE_R15D_888 R10-309): ended as the start path ends: a non-owner holding the gate takes up the owner's close that came meanwhile (it was dropped: IRQ 8 left hooked, NMI masked, for a closed handle) */
