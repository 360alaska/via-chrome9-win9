/* Experimental Win98 Direct3D7 raster DDI adapter, M2 on v10.148.
 * Default source build keeps advertisement off. See docs/DDI_REFERENCES.md.
 * Source is independent of VMHAL9x's Mesa/software renderer. MIT, 2026. */
#define COBJMACROS
#define DIRECTDRAW_VERSION 0x0700
#define DIRECT3D_VERSION 0x0700
#include "vx_d3d_hal.h"
#define VXD32
#include "ddhal32/vmdahal32.h"
#include "vx85598.h"
#include "vx855_2d.h"
#include "version.h"
#include <string.h>
#include <stddef.h>
#define CONTEXTS 8
#define TABLES 32
#define SURFACE_BLOCKS 32
#define BLOCK_SURFACES 512 /* .817 (the owner's partner thread: Jedi Outcast's textures failed with the table full, 8007000E, well inside video memory:
 * an OpenGL copy is a mip chain, one slot a level, so 4,096 slots system-wide were about 500 textures): 16,384 slots (589 KB of shared data) */
/* v10.182: see follow() for the reason codes */
static volatile DWORD lost_why,lost_value,lost_count;
static void note_lost(DWORD why,DWORD value){lost_why=why;lost_value=value;lost_count++;}
typedef struct context_slot {uint32_t handle,owner,local,target_key,depth_key;vx_d3d_context core;uint32_t rt_prev[172],rt_ok,rt_tex,th_sync,dh_sync;vx3dn_surface td_sync,dd_sync,kept_t,kept_z;uint32_t kept_tk,kept_zk;uint32_t lost_tr;uint32_t tkh,dkh,kept_th,kept_zh;uint32_t rt_keep[6];} context_slot; /* .888 (R10-296): rt_keep, a bit a render state: the runtime seen keeping it in its array */ /* .850 (REVIEW_849F 33b, the .850 review): tkh / dkh the handles of the bound target and depth objects (0 unknown), kept_th / kept_zh the kept bindings' */ /* .830 (advisor B7): lost_tr, lost only because a check (ValidateDevice, the state-block / clear callbacks) found the VxD not ready with the generation unchanged: DrawPrimitives2 takes it back when the VxD is ready again */ /* .814, .815: kept_* = a binding DestroySurface ended (Alt+Tab, a mode change: DirectDraw frees the video memory of every surface and Restore gives it back to the same objects), taken back by revive() */ /* v10.456: rt_tex = the bound render target is a texture (ACCEL_D3D_RTTEX) */ /* v10.428: rt_prev = the runtime's state array at the end of the last call */
typedef struct surface_slot {uint32_t handle,native_key;vx3dn_surface desc;uint32_t tx,rtf,aol;} surface_slot; /* .843: aol 1 = taken by CreateSurfaceEx with no memory yet (fpVidMem 0) and not yet described */ /* .812: rtf = its render-target format (VX_D3D_surface_target 2) for a render-target texture, 0 otherwise */ /* .801: tx = its DirectX 8 texture record (txk), index + 1 */
typedef struct surface_table {uint32_t owner,local,blocks,fh;uint8_t block[SURFACE_BLOCKS];} surface_table; /* .817: fh, where slot_free starts looking (the slot after the last one it gave) */
static VMDAHAL_t *shared_hal;
static context_slot contexts[CONTEXTS];static volatile DWORD hold_pid,hold_tid;static DWORD hold_why[8]; /* .550 (VX_D3D_hold_sync, below) */
static volatile LONG hold_drop_pid; /* .677 (review of .673, 4): a DestroySurface whose wait for the callback lock ran out with this process's packets held */
/* Shared DLL data must not contain process-private heap pointers. Tables grow
 * exponentially from a shared block pool; exhaustion is reported as OOM.
 * Each DDLocal has its own handle namespace, including sparse handle values. */
static surface_slot surface_pool[SURFACE_BLOCKS][BLOCK_SURFACES];
static surface_table tables[TABLES];
static uint32_t used_blocks;uint32_t vx_d3d_repairs; /* .875 (R10-64): table_repair runs */
uint32_t vx_d3d_unbind_guard,vx_d3d_revive_obj; /* .853 (41d): the unbinds the offset guard refused, the surfaces revived through the bound object (QueryPhases 944, 945) */
uint32_t vx_d3d_sf_full,vx_d3d_sf_peak; /* .817: CreateSurfaceEx refused with the table full (event 6, 0x16); the most slots in use seen (QueryPhases 489-491) */
static uint32_t serial=1;
/* v10.319 (audit H2): the callback lock is its holder's token (0 free). It lives in the DLL's shared data: a process that died holding it (a
 * crash in a callback) left it taken for good, every later callback of every process answering WASSTILLDRAWING. A process's token is new at
 * each DLL attach (Windows 98 gives a restarted program the ID of the one that ended, v10.230: a process ID alone would make the new one
 * wait on the dead one's lock), kept in a table by process ID. A caller that finds the lock held by a token whose process has ended (the
 * token no longer in the table, or its process no longer running) takes it over (compare-and-swap: one taker) and gives back what the dead
 * process held (reclaim_dead; the core's batch and template start over at every DrawPrimitives2 call anyway). The same token (another
 * thread of this process) waits as before. A process that detaches holding it (a thread killed in a callback) lets it go. Token 1: no table
 * room, never taken over. tok_pid, tok_val and callback_owner are not static: the linked checks find them (verification/d3d_callbacks.py). */
#define TOKENS 64
extern volatile uint32_t vx_d3d_rs_epoch; /* .885 (S114): what a parked draw template could not see; .891: renamed (vx_d3d_tpl_epoch), S115's skip reads it (rs_resync) */
#define TOK_CLAIM (-1L) /* .885 (R10-212): a slot being claimed */
volatile LONG callback_owner,tok_pid[TOKENS],tok_val[TOKENS];
#include "vx_spd868.h"
static volatile LONG cb_tok_t,cb_tok_v,cb_tok_p; /* .862 (67t): my_token's holder cache (below); .868 (CRITIQUE_R8_866 R8-15): and its process */
static volatile LONG tok_next=1;
static volatile LONG tok_hi; /* .883 (CRITIQUE_R12_880C S85): one past the highest token slot ever claimed (only grows): my_token's lookup stops there */
static uint32_t cb_takeovers;
long vx_cas(volatile LONG *p,long nv,long old); /* *p = nv if *p == old; the old *p */
#pragma aux vx_cas = "lock cmpxchg [edx],ecx" parm [edx] [ecx] [eax] value [eax] modify exact [eax];
static void tok_raise(LONG k) {LONG o;while((o=tok_hi)<=k&&vx_cas(&tok_hi,k+1,o)!=o);}
static int owner_alive(uint32_t pid);
static void reclaim_dead(void);
static volatile LONG cb_gone_tid; /* (defined below, .844) */
static LONG tok_new(void) {LONG o,n;do{o=tok_next;n=o+1;if(n<2)n=2;}while(vx_cas(&tok_next,n,o)!=o);return n;}
/* 1: this process ID already had a token (an ended process's, whose ID Windows 98 gave again: it attached and never detached) */
static int attach_token(LONG me) {
 LONG k,o;
 if(cb_tok_p==me)InterlockedExchange(&cb_tok_t,0); /* .875 (CRITIQUE_R10_872 R10-45): the lock token's cache of an earlier process with this ID dropped whichever slot the new token takes */
 for(k=0;k<TOKENS;k++)if(tok_pid[k]==me){tok_val[k]=tok_new();return 1;} /* an ended process's ID given again: a new token; .870 (CRITIQUE_R9_868 R9-15): the lock token's cache of the ended one dropped first (a reused thread ID read its old token) */
 /* .885 (CRITIQUE_884 R10-212): a slot is claimed with TOK_CLAIM (-1), its token set, and the process ID published last: a reader that finds
  * the ID finds its token (a lookup between the claim and the token read the earlier holder's token as this process's). TOK_CLAIM is no
  * process's ID: every reader takes it as another process's, and a claim in progress is never reclaimed as dead */
 for(k=0;k<TOKENS;k++)if(!tok_pid[k]&&vx_cas(&tok_pid[k],TOK_CLAIM,0)==0){tok_raise(k);tok_val[k]=tok_new();InterlockedExchange(&tok_pid[k],me);return 0;} /* .883 (S85): the mark raised before the token is set (a lookup that sees the token sees the mark) */
 for(k=0;k<TOKENS;k++){o=tok_pid[k];if(o&&o!=TOK_CLAIM&&!owner_alive((uint32_t)o)&&vx_cas(&tok_pid[k],TOK_CLAIM,o)==o){InterlockedExchange(&tok_val[k],0); /* (review of .885 #7: the dead process's token gone at once: it reads as dead, not as a claim's) */tok_raise(k);tok_val[k]=tok_new();InterlockedExchange(&tok_pid[k],me);return 0;}}
 return 0;
}
static void reclaim_pid(uint32_t pid);
static void fpu_bad_forget(DWORD pid); /* .820 (B6) */
static int cb_enter(void);
static void cbm_drop(LONG v); /* .848 (10a, below) */
static int hold_is_me(void); /* .754: used before its definition */
#ifndef VX_CG
#define VX_CG 4 /* .758: build.py gives 6 to the -6s -fp6 variant (tools/P6) */
#endif
uint32_t rs_probe[2]; /* .755: the render-state array's probes (rs_resync) */
static void cb_leave(void);
static void dx8_buf_forget(uintptr_t,uint32_t,uint32_t); /* DX8 DDI (vx_d3d_dx8.inc) */
static void dx8_tables_words(DWORD *w); /* .810: QueryPhases 613-619 (after the DirectX 8 layer) */static int dx8_buf_del_lh(uint32_t,uint32_t,uint32_t);
static void dx8_buf_dead(void); /* E775: the entries of processes that are gone */
static void dx8_tex_dead(void);static void dx8_pid_clear(uint32_t);static int dx8_pid_dead(void);static int dx8_live;extern uint32_t vx_d3d_dx8_on;extern uint32_t vx_d3d_dx8_tb[24];
static void txk_forget(uint32_t,uint32_t); /* E791 */
static void dx8_ctx_gone(uint32_t handle); /* E776: a destroyed context's declarations */
void vxr_detach(int got); /* .518 (vx_d3d_rec.inc) */
static void parse_unknown_clear(DWORD pid); /* .818 (F6) */
/* .851 (REVIEW_850B 37n): process IDs whose ended predecessor's contexts and tables are still to be reclaimed (the attach could not have
 * the lock); taken under the lock at that process's first callback (cb_enter's clean-up) */
static volatile LONG rc_pend[32];uint32_t vx_d3d_rc_over; /* .870 (CRITIQUE_R9_868 M3): 32 entries (8 filled up silently), and the ones still lost counted */
/* .883 (T882AB): S82 (rc_pend_hint) dumped */
static void rc_pend_add(uint32_t pid) {int k;for(k=0;k<32;k++)if(rc_pend[k]==(LONG)pid||vx_cas(&rc_pend[k],(LONG)pid,0)==0)return;
 for(k=0;k<32;k++){const LONG o=rc_pend[k];if(o&&!owner_alive((uint32_t)o)&&vx_cas(&rc_pend[k],(LONG)pid,o)==o)return;} /* .880 (R10-108): a killed process's entry (no detach) taken */
 vx_d3d_rc_over++;}
static void reclaim_pid(uint32_t pid);
static int rc_pend_n(void) {int k;for(k=0;k<32;k++)if(rc_pend[k])return 1;return 0;}
/* rc_keep: while a late reclaim runs, the token whose entries are this live process's own (registered before its first callback without the
 * lock: parse_unknown_set, dx8_pid_mark, fpu_bad_set at the caps): kept (the review of .851: they were wiped) */
static LONG rc_keep;static LONG my_token(void);
static void rc_pend_run(void) {const LONG me=(LONG)GetCurrentProcessId();int k;for(k=0;k<32;k++)if(rc_pend[k]==me){rc_keep=my_token();reclaim_pid((uint32_t)me);rc_keep=0;vx_cas(&rc_pend[k],0,me);}} /* .875 (CRITIQUE_R10_872 R10-59): acknowledged after the reclaim (a call killed in it left the entry cleared, the reclaim half done) */
static void rc_pend_drop(LONG me) {int k;for(k=0;k<32;k++)if(rc_pend[k]==me)vx_cas(&rc_pend[k],0,me);} /* at detach: an entry never run (no callback) is not left for the next process given this ID */
extern volatile LONG cb_htid; /* (.736, defined below) */
void VX_D3D_attach(int attach) {
 LONG me=(LONG)GetCurrentProcessId(),k;
 if(!attach) {
  {const int got=cb_enter(); /* E775 (outside audit of E768, HAL-1): under the callback lock when it can be had (the queue is shared: another process's call could be in it) */
  vxr_detach(got); /* .518 (audit): a recording of this process given up; .851 (37w): freed only under the lock */
  /* .843 (REVIEW_841K 8a 9): only with the lock had; without it reclaim_dead does both later (the process is gone then) */
  if(got){if(vx_d3d_held()&&hold_is_me()){vx_d3d_hold_drop();hold_why[6]++;} /* .550: its held packets (a draw of an ending process) */
   fpu_bad_forget((DWORD)me); /* .820 (B6): its verdict ends with it; .837 (G2): under the callback lock */
   cb_leave();}}
  parse_unknown_clear((DWORD)me); /* .818 (F6) */
  rc_pend_drop(me); /* .851 (review) */
  InterlockedExchange(&cb_tok_t,0); /* .862 (67t) */
  for(k=0;k<TOKENS;k++)if(tok_pid[k]==me){if(tok_val[k]&&callback_owner==tok_val[k])InterlockedExchange(&cb_gone_tid,cb_htid?cb_htid:1); /* (.851 review: the holder's thread, so its held packets are matched) */ /* .851 (REVIEW_850B 37e): a thread of this process ended inside a callback (ExitProcess: no thread detach): the next taker cleans up */
   if(tok_val[k]&&vx_cas(&callback_owner,0,tok_val[k])==tok_val[k])cb_takeovers++;cbm_drop(tok_val[k]);tok_val[k]=0;tok_pid[k]=0;} /* .848: its threads' kept lock values too */
  return;
 }
 {int stale=attach_token(me);
 /* v10.330 (review #190): a process attaching has no contexts or surface tables yet; any under its process ID are an ended process's whose
  * ID Windows 98 gave again (owner_alive could not tell them apart). They go now, under the callback lock (one try: not held, they stay as
  * before and the DestroyDDLocal / DestroyAll callbacks remain the usual way out) */
 /* v10.470 (board, VXFETCH v2.1: its LoadLibrary of VXDDRAW.DLL inside a Direct3D process deleted that process's live contexts and surface
  * tables, and every draw after it was refused): a process can use the HAL (DirectDraw maps it in the shared arena) without this DLL ever
  * being attached in it, so contexts under its ID are not proof of an ended process. Only when the ID already had a token (an ended
  * process attached under it and never detached) are they reclaimed. */
 if(stale){if(cb_enter()){reclaim_pid((uint32_t)me);cb_leave();}else rc_pend_add((uint32_t)me);}} /* .851 (REVIEW_850B 37n): missed now (the lock held), kept pending: done at this process's first callback */
}
void VX_D3D_switches(const DWORD *o); /* .846 */
/* .862 (SPD861, REVIEW_860F 67t): the token cb_enter found, for the thread that holds the callback lock (thread IDs are unique system-wide):
 * the value first and the thread last, the thread cleared first in cb_leave and wherever this process's tokens are cleared */
static LONG my_token_ids(LONG me,LONG tid) {LONG k,n;if(cb_tok_t&&cb_tok_t==tid&&cb_tok_p==me)return cb_tok_v; /* .868 (R8-15): a dead holder's thread ID reused in another process is not this one's */
 n=tok_hi;if(n>TOKENS)n=TOKENS; /* .883 (S85); .885: hard-coded (T884: +0.05% / +0.01%, VXS_HW +0.40% / +0.31%) */
 for(k=0;k<n;k++)if(tok_pid[k]==me&&tok_val[k])return tok_val[k];return 1;}
static LONG my_token(void) {return my_token_ids((LONG)GetCurrentProcessId(),(LONG)GetCurrentThreadId());}
/* .659: this process's token for vx_ddraw.c's per-process slots (2 and up: given at this process's attach, so a process that got an ended
 * one's ID has another; 1: this DLL never attached in the process) */
LONG VX_D3D_proc_token(void) {return my_token();}
/* .737 (review audit #12, fourth review #2): the held packets' owner is its process and its token (hold_tok), set by hold_mark_ids() from the
 * calling thread itself: dp2_pid, a shared variable written before the lock was taken, could be another process's by then (a call refused
 * at cb_enter wrote it), and a process given a dead one's ID took the dead one's packets as its own and sent them. hold_is_me: this
 * process (and attach); hold_dead: an ended process's (another ID not running, or this ID under another token) */
static volatile LONG hold_tok;
static void hold_mark_ids(LONG me,LONG tid) {hold_pid=(DWORD)me;hold_tok=my_token_ids(me,tid);} /* .883 (S90): with the IDs the call read */
/* a token of 1 on either side (a process drawing through the HAL before the DLL attached in it, v10.470) cannot be told from its later
 * attached self: then the process ID alone decides (as before .737) */
/* .818 (findings after VXCRACK on .816, F7): pure Direct3D 7 and 8 programs have token 1, so a program given a crashed one's ID took that
 * one's held draws as its own and sent them. Now, when either token is 1, the held draws are this process's only while the context they
 * were made in is a live slot of this process, of the caller's DirectDraw object when the callback names one (lcl); otherwise they are a
 * dead predecessor's and are dropped. hold_ctx: the slot whose core holds them (0: none, its context gone) */
static context_slot *hold_ctx(void);
static int hold_is_me(void) { /* .852 (849I 36b): by process alone (the DirectDraw object no longer decides) */
 const LONG t=my_token();context_slot *c;
 if(hold_pid!=GetCurrentProcessId())return 0;
 if(hold_tok!=1&&t!=1)return hold_tok==t;
 c=hold_ctx();return c&&c->owner==GetCurrentProcessId();
}
static int hold_dead(void) {if(!vx_d3d_held()||!hold_pid)return 0;if(hold_pid==GetCurrentProcessId())return !hold_is_me();return !owner_alive(hold_pid);}
static int token_alive(LONG t) {LONG k;if(t==1)return 1;for(k=0;k<TOKENS;k++)if(tok_val[k]==t){const LONG p=tok_pid[k];return p==TOK_CLAIM||owner_alive((uint32_t)p);}return 0;} /* .885 (R10-212): a slot being claimed is alive */
static void forget_drain(void);
/* .736 (the crash write-up of .733, fixes 1, 4 and 5: no full-screen program after GTA3 crashed): the holder's process, thread and the tick
 * it took the lock (cb_hpid, cb_htid, cb_hsince; not static: VX_D3D_CrashStats and the linked checks read them). A holder is taken over
 * only when it is dead, decided by its process for every holder: token 1 (a process the DLL never attached in, or the token table full)
 * was never taken over, and a token-1 caller could not take over a token-1 holder (o != t). A live holder is waited for as before
 * (WASSTILLDRAWING: a slow game is not a failing one). Every refusal is counted (cb_refusals) and logged as HAL event 7 (the holder's
 * token, process, thread, ms held) when the holder changes and then once in 256. */
volatile LONG cb_hpid,cb_htid,cb_hsince,cb_hown; /* .847 (review): cb_hown, the lock value cb_hpid / cb_htid / cb_hsince describe (written last) */uint32_t cb_refusals;static LONG cb_logged_h;
static void event(DWORD cb,DWORD hr,DWORD why,DWORD a,DWORD b,DWORD c);
/* .737 (review audit #1): a process the DLL never attached in (token 1) takes the lock under a value of its own for each acquisition
 * (0x80000000 | a serial): two such processes could both take over one dead token-1 holder (swapping 1 for 1 succeeds for both). Such a
 * holder (or a bare 1) is judged by its process; one killed between the swap and cb_took (cb_hpid still 0) is dead once 0 has been seen
 * for 1 s (cb_took follows the swap by a few instructions in a live one). */
#define CB_UNATT(o) ((o)==1||((o)&0x80000000L))
#define CB_RELEASING 0x7FFFFFFFL /* callback_owner while cb_leave clears the holder fields (no token has it: tokens count up from 2, unattached ones have bit 31) */
static volatile LONG cb_zero_since,cb_zero_owner,cb_rel_since; /* .849 (review): cb_rel_since, the time a release began, written by the releaser alone before its swap */
/* its own serial (not tok_next: tokens stay small, below 0x40000000, for the destroy queue's reservations): 0x80000001 to 0xFFFFFFFF */
static volatile LONG cb_userial;
static LONG cb_unatt_value(void) {LONG o,n;do{o=cb_userial;n=(LONG)(((DWORD)o+1UL)&0x7FFFFFFFUL);if(!n)n=1;}while(vx_cas(&cb_userial,n,o)!=o);return (LONG)(0x80000000UL|(DWORD)n);}
static int holder_dead(LONG o,LONG t) {
 DWORD me=GetCurrentProcessId(),pid=(DWORD)cb_hpid;
 /* .849 (REVIEW_848C 20a): a lock being given back (cb_leave clears the fields under CB_RELEASING) is never dead, unless it has stayed so
  * for over 1 s (a thread killed inside the release): token_alive(CB_RELEASING) is false, so it was taken over at once, and the release's
  * last store then freed the new holder's lock */
 if(o==CB_RELEASING)return GetTickCount()-(DWORD)cb_rel_since>1000; /* .849 (review): the releaser's own start time (a waiter's shared timer, written late, could make the next release look 1 s old) */
 if(o&&cb_hown!=o&&cb_hpid){DWORD now=GetTickCount();if(cb_zero_owner!=o){cb_zero_owner=o;cb_zero_since=(LONG)now;return 0;}return now-(DWORD)cb_zero_since>1000;} /* .847 (review): the holder fields still describe the last holder (the new one's cb_took not yet done): judged by the time this value has held the lock, as a holder with no fields (it dies between its CAS and cb_took only by being killed) */
 if(CB_UNATT(o)){
  if(!pid){DWORD now=GetTickCount();if(cb_zero_owner!=o){cb_zero_owner=o;cb_zero_since=(LONG)now;return 0;}return now-(DWORD)cb_zero_since>1000;}
  /* (.882, CRITIQUE_R12_880B U91 left as it was: a 1 s rule for an attached token not yet published let a waiter's stale marker take over a
   * live holder, the token being the same at every take (review of .882, and the lock model's ended-process case); Windows 98 notifies no
   * DLL of a TerminateThread, so a thread killed in the few instructions between the swap and cb_took is not recoverable this way) */
  /* under this caller's own ID: a dead program's ID given again, or this process's own thread that took the lock before the DLL attached
   * in it (v10.470: the HAL used before the attach). They cannot be told apart, so it is taken over only after 5 s held (no live callback
   * holds the lock that long); a token-1 caller waits */
  /* .847 (REVIEW_846I 7a): a token-1 caller (a Direct3D program the DLL never attached in) too, not from the holding thread itself: a
   * game that died holding the lock and came back under the same ID answered WASSTILLDRAWING to every callback */
  return pid==me?(GetTickCount()-(DWORD)cb_hsince>5000&&(DWORD)cb_htid!=GetCurrentThreadId()):!owner_alive(pid);}
 return o!=t&&!token_alive(o);
}
static volatile LONG cb_gone_tid; /* .844 (REVIEW_843 1a): a thread that ended holding the lock (VX_D3D_thread_gone, below) */
static void call_reset(void); /* .900I (R10-457a): below */
static void table_repair(void); /* .875 (R10-64, below) */static void txh_untrust(void); /* .880 (R10-112) */static void txk_settle(void); /* .894 (R10-333, below) */
static volatile LONG dq_lost_n;static void dq_lost_run(void); /* .880 (R10-111) */
static void ic_drop(void); /* .880 (R10-107) */
static void cb_gone_clean(void);
/* .848 (REVIEW_847A 10a): the lock is given back by value. Each holding thread's value (the one its cb_enter swapped in) is kept by its
 * thread ID (cbm_*: the DLL's data is one segment shared by every process, so a TlsAlloc index could not be kept in it; Windows 98's
 * thread IDs are unique while the thread lives); cb_leave gives the lock back only while callback_owner is still that value, and clears
 * the holder fields only then. A taken-over holder that reaches cb_leave gives back nothing, whatever the new holder has written yet
 * (.847 compared cb_htid, which the new holder writes a few instructions after its swap). */
#define CBM_N 16
volatile LONG cbm_tid[CBM_N],cbm_val[CBM_N];
static void cbm_put(LONG v) {const LONG me=(LONG)GetCurrentThreadId();int k,e=-1; /* (.882: S82's last-slot hint dropped: cb_leave frees the thread's slot, so it never hit; review of .882) */
 for(k=0;k<CBM_N;k++){if(cbm_tid[k]==me){cbm_val[k]=v;return;}if(e<0&&!cbm_tid[k])e=k;}
 for(k=e<0?CBM_N:e;k<CBM_N;k++)if(!cbm_tid[k]&&vx_cas(&cbm_tid[k],me,0)==0){cbm_val[k]=v;return;}} /* the slot claimed first, then its value (a second thread's value never lands in a slot this one claims) */
/* a taken-over or ended holder's slots freed (one killed inside a callback never reaches cb_leave: 16 of them filled the table) */
static void cbm_drop(LONG v) {int k;if(!v)return;for(k=0;k<CBM_N;k++)if(cbm_tid[k]&&cbm_val[k]==v){cbm_val[k]=0;InterlockedExchange(&cbm_tid[k],0);}}
static LONG cbm_take(void) {const LONG me=(LONG)GetCurrentThreadId();int k;for(k=0;k<CBM_N;k++)if(cbm_tid[k]==me){const LONG v=cbm_val[k];cbm_val[k]=0;InterlockedExchange(&cbm_tid[k],0);return v;}return 0;}
static void cb_took(LONG mine) {cbm_put(mine);InterlockedExchange(&cb_zero_owner,0); /* .849 (20a): a holder's timers start again (an old start from an earlier holder would make this one look 1 s old) */InterlockedExchange(&cb_hsince,(LONG)GetTickCount()); /* .847 (7b): the time first: a thread of the same process never sees its ID with the last holder's time */InterlockedExchange(&cb_htid,(LONG)GetCurrentThreadId());InterlockedExchange(&cb_hpid,(LONG)GetCurrentProcessId()); /* .843 (review of .843 #5): the thread first, so an ending thread of the same process never matches a holder half written */InterlockedExchange(&cb_hown,mine);} /* .848 (10a): the value it took (holder_dead compares it), not callback_owner read again */
static int cb_enter(void) {
 const LONG pid=(LONG)GetCurrentProcessId(),tid=(LONG)GetCurrentThreadId(); /* .883 (S85): the IDs read once a call; .885 hard-coded */
 LONG t=my_token_ids(pid,tid),a=t!=1?t:cb_unatt_value(),o=vx_cas(&callback_owner,a,0);
 if(!o){cb_took(a);InterlockedExchange(&cb_tok_v,t);InterlockedExchange(&cb_tok_p,pid);InterlockedExchange(&cb_tok_t,tid);if(cb_gone_tid)cb_gone_clean();if(rc_pend_n())rc_pend_run();forget_drain();if(dq_lost_n)dq_lost_run();return 1;}
 if(holder_dead(o,t)&&vx_cas(&callback_owner,a,o)==o){cb_took(a);if(o!=a)cbm_drop(o); /* .883 (R10-182): cb_took first (the new holder noted before the dead one is dropped); review of .883 B2: not when the dead holder's value is ours (a thread of this process killed before its cb_took: the drop erased the slot just taken) */if(!cb_gone_tid){extern void vx_d3d_dead_drop(void);ic_drop();table_repair();vx_d3d_dead_drop();call_reset();} /* .900I (CRITIQUE_R18B R10-457a): and the dead call's marks (hold_tid, the T&L override, dx8_live, the segment, rs_hook, the SSE flags), as cb_gone_clean does: a thread killed holding the lock in a process that lives on passed them to the next call (reclaim_dead resets only for something dead) */ /* .880 (R10-107): the INFO cache with the tables, as cb_gone_clean (R10-60) */ /* .875 (CRITIQUE_R10_872 R10-39): a dead holder's unheld packets and open batch dropped here too (cb_gone_clean does it when its thread was seen going) */InterlockedExchange(&cb_tok_v,t);InterlockedExchange(&cb_tok_p,pid);InterlockedExchange(&cb_tok_t,tid);cb_takeovers++; /* .883 (review B4): S85's IDs here too */if(cb_gone_tid)cb_gone_clean();if(rc_pend_n())rc_pend_run();reclaim_dead();forget_drain();if(dq_lost_n)dq_lost_run();return 1;}
 cb_refusals++;
 if(o!=cb_logged_h||!(cb_refusals&255)){cb_logged_h=o;event(7,DDERR_WASSTILLDRAWING,(DWORD)o,(DWORD)cb_hpid,(DWORD)cb_htid,GetTickCount()-(DWORD)cb_hsince);}
 return 0;
}
static void cb_leave(void) {const LONG m=cbm_take();if(cb_tok_t==(LONG)GetCurrentThreadId())InterlockedExchange(&cb_tok_t,0); /* .862 (67t) */
 if(m){InterlockedExchange(&cb_rel_since,(LONG)GetTickCount());if(vx_cas(&callback_owner,CB_RELEASING,m)!=m)return; /* .848 (10a): taken over: the lock and its fields are another's. Swapped to
  * CB_RELEASING first, so nobody takes the lock while its fields are cleared (a check, then clearing, wiped a new holder's fields) */}
 else if(cb_htid!=(LONG)GetCurrentThreadId()||cb_hpid!=(LONG)GetCurrentProcessId())return; /* (no value kept: the table was full) .847: a holder taken over gives back nothing; .856 (REVIEW_854C 53m): only when the fields name this thread and process (cb_htid still 0, a new holder not yet at cb_took, let the old one clear callback_owner under it) */
 InterlockedExchange(&cb_hsince,(LONG)GetTickCount()); /* .847 (7b) */InterlockedExchange(&cb_hown,0);InterlockedExchange(&cb_hpid,0);InterlockedExchange(&cb_htid,0);
 if(m)vx_cas(&callback_owner,0,CB_RELEASING);else InterlockedExchange(&callback_owner,0);} /* .849 (20a): only its own release state is freed */ /* .843: cb_htid cleared too */
/* .843 (REVIEW_841K 9a B2): a thread that ends holding the callback lock (ExitThread inside a callback) gives it up at once; it was held
 * until the 5 s takeover, and every Direct3D call of the process was refused meanwhile */
uint32_t vx_d3d_cb_thread_gone,vx_d3d_cb_gone_clean;
/* .843B / .844 (REVIEW_843 1a): it gave the lock back without the clean-up a takeover does; the thread that died inside a callback may
 * have left a held queue and the shared T&L / SSE flags as its call set them (save_mx; restore_fp never ran). It now leaves a note (its
 * thread), and the next cb_enter runs the takeover's clean-up first: its held packets dropped, the queues drained, the flags as
 * offered. A live holder's lock is never taken. */
void VX_D3D_thread_gone(void) {
 if(callback_owner&&cb_hown==callback_owner&&cb_hpid==(LONG)GetCurrentProcessId()&&cb_htid==(LONG)GetCurrentThreadId()){vx_d3d_cb_thread_gone++; /* .880 (R10-110): and the fields are the lock's now (a taken-over holder's are stale) */InterlockedExchange(&cb_gone_tid,(LONG)GetCurrentThreadId());cb_leave();}
}
static void cb_gone_clean(void);
/* E771: the source line that holds the callback lock and the line last turned away (VXHANG, QueryPhases 638-639; lines of this file or
 * of an .inc it includes) */
static volatile uint32_t cb_line_h,cb_line_r,cb_line_last,cb_line_n; /* (cb_line_last, cb_line_n: the last line that took it, and how many have: 644-645) */
static int cb_enter_l(uint32_t l) {int r=cb_enter();if(r){cb_line_h=l;cb_line_last=l;cb_line_n++;}else cb_line_r=l;return r;}
static void cb_leave_l(void) {cb_line_h=0;cb_leave();}
#define cb_enter() cb_enter_l(__LINE__)
/* .837 (the advisor's ADDENDUM_836E G13): the callback lock for a path called outside it (Blt, Unlock, Flip): 1 with *got set when taken
 * here, 1 with *got 0 when this thread holds it already, 0 when it could not be had in about 100 ms */
static int cb_brief(int *got) {int k;*got=0;if(cb_hpid==(LONG)GetCurrentProcessId()&&cb_htid==(LONG)GetCurrentThreadId()&&callback_owner&&cb_hown==callback_owner)return 1; /* .856 (53m): and the lock is still the value it took (taken over, its fields could still name it) */ /* .837B (a review): by the holder's process and thread (an unattached process's lock value is not its token) */for(k=0;k<100;k++){if(cb_enter()){*got=1;return 1;}Sleep(k<8?0:1);}return 0;}
#define cb_leave() cb_leave_l()
/* v10.466 (review): the runtime's D3DParseUnknownCommand callback is an address in the asking process; the DLL's data is shared by
 * every process, so it is kept per process (16 slots by process id; a slot of a process that ended is taken over) */
typedef HRESULT (WINAPI *parse_fn)(LPVOID,LPVOID *);
#define PU_SLOTS 16
/* .818 (findings F6): kept by process ID only, a new program given a dead one's ID called the dead program's address: the token is kept
 * beside the ID, and the slot is cleared when its process (reclaim_pid, destroy_pid), its DirectDraw object (destroy_lcl) or this DLL in it
 * (detach) goes */
static parse_fn pu_fn[PU_SLOTS];static DWORD pu_pid[PU_SLOTS],pu_rpid[PU_SLOTS];static LONG pu_tok[PU_SLOTS]; /* .872 (CRITIQUE_R10_869 R10-16): pu_rpid, the process
 * holding a slot's reservation (0x7FFFFFFF); a slot being cleared is 0x7FFFFFFE */
static int owner_alive(uint32_t pid);
static parse_fn parse_unknown_get(void) {DWORD pid=GetCurrentProcessId();LONG t=my_token();int i;for(i=0;i<PU_SLOTS;i++)if(pu_pid[i]==pid&&pu_tok[i]==t)return pu_fn[i];return 0;}
static uint32_t pu_refused;
static void parse_unknown_set(parse_fn f) {
 DWORD pid=GetCurrentProcessId();LONG t=my_token();int i,fr=-1;
 for(i=0;i<PU_SLOTS;i++)if(pu_pid[i]==pid&&pu_tok[i]==t){pu_fn[i]=f;return;}
 /* .851 (REVIEW_850B 37m): a slot claimed by a CAS on its process field (free or a dead process's -> 0x7FFFFFFF while it is written), so two
  * processes starting at once never take the same one */
 for(i=0;i<PU_SLOTS&&fr<0;i++){const DWORD o=pu_pid[i];if((!o||(o!=0x7FFFFFFFUL&&o!=0x7FFFFFFEUL&&!owner_alive(o)))&&(DWORD)vx_cas((volatile LONG*)&pu_pid[i],0x7FFFFFFFL,(LONG)o)==o){fr=i;pu_rpid[i]=pid;}}
 /* .843 (REVIEW_841K 10b 5): every slot's process still running: refused (this process parses no unknown command) rather than a live
  * one's taken; and a slot written process first cleared, then the function and token, the process last (a reader paired the new
  * address with the old process) */
 if(fr<0){pu_refused++;return;}
 pu_fn[fr]=f;pu_tok[fr]=t;pu_rpid[fr]=0;InterlockedExchange((LONG*)&pu_pid[fr],(LONG)pid); /* (the claim held the slot while it was written) .875 (CRITIQUE_R10_872 R10-42): the publish the last store (a late pu_rpid store erased a third thread's reservation of the slot freed after) */
}
/* pid: that process's slot; pid 0: every slot whose process has ended (a DirectDraw object destroyed, maybe by DDHELP for a dead program) */
static void parse_unknown_clear(DWORD pid) {int i; /* .872 (CRITIQUE_R10_869 R10-16): the slot claimed first (CAS to 0x7FFFFFFE), cleared, its
 * process written 0 last: a process claiming it between the writes no longer lost its token. A reservation left by a process that died
 * while claiming is taken back the same way. Never a live slot being written, nor a late reclaim's own process's */
 for(i=0;i<PU_SLOTS;i++){const DWORD o=pu_pid[i];int take;
  if(!o||o==0x7FFFFFFEUL)continue;
  if(o==0x7FFFFFFFUL){const DWORD rp=pu_rpid[i];take=rp&&!owner_alive(rp)&&(!pid||rp==pid);} /* .875 (R10-42): only a dead claimer's reservation (a live one is being written, this process's own other thread included) */
  else take=!(pid&&rc_keep&&pu_tok[i]==rc_keep)&&(pid?o==pid:!owner_alive(o));
  if(take&&(DWORD)vx_cas((volatile LONG*)&pu_pid[i],0x7FFFFFFEL,(LONG)o)==o){pu_fn[i]=0;pu_tok[i]=0;pu_rpid[i]=0;InterlockedExchange((LONG*)&pu_pid[i],0);}}}
static vx_ddi_global global_caps;
static DDSURFACEDESC tex_formats[13]; /* v10.169, six since v10.172, ten since v10.199 (L8, DXT1, DXT3, DXT5), 13 since v10.208 (bump) */
static volatile DWORD trace_inits,trace_mode,trace_count,trace_ring[32][4];
static volatile DWORD rs_count,rs_ring[64][2],draw_count,draw_shade[8]; /* v10.162: legacy render states as received and the shade mode at each legacy draw */
/* .601: the driver's own transform and lighting (vx_d3d_tnl.inc) is offered by default, to every program. Direct3D keeps doing the
 * transform and lighting for a program that asks for software vertex processing or the plain HAL device; the driver's runs for a program
 * that asks for the T&L HAL device or hardware vertex processing. ACCEL_D3D_TNL=0 in the registry withdraws the offer. */
/* .600: the render state ids received since the DLL was loaded (8 words, one bit an id) and the legacy texture states' record (8 words, vx_d3d_core.c) */
static int tnl_offer(void); /* .843 */
DWORD WINAPI VX_D3D_QueryLegacy(DWORD *out,DWORD n) {
 extern uint32_t vx_d3d_rs_seen[8],vx_d3d_legacy_stat[8];DWORD i;
 if(!out||n<16)return 0;
 for(i=0;i<8;i++){out[i]=vx_d3d_rs_seen[i];out[8+i]=vx_d3d_legacy_stat[i];}
 if(n<17)return 16;
 out[16]=tnl_offer()?1UL:0; /* .601: hardware T&L offered; .843 (REVIEW_841K 10b 8): this caller's own answer */
 return 17;
}
DWORD WINAPI VX_D3D_QueryStates(DWORD *out,DWORD n) {
 DWORD i,k=0,c=rs_count,d=draw_count;
 if(!out||n<2+8+128)return 0;
 out[k++]=c;out[k++]=d;for(i=0;i<8;i++)out[k++]=draw_shade[i];
 for(i=0;i<64;i++){out[k++]=rs_ring[i][0];out[k++]=rs_ring[i][1];}
 return k;
}
static volatile DWORD trace_reply[8]; /* v10.156: the last positive GetDriverInfo reply (GUID Data1 + first 7 DWORDs copied). .816 (review 4): the refused RenderPrimitive buffer's probe, never called, deleted: its 12 QueryTrace words stay 0 */
static void probe_words(volatile DWORD *o,const void *p,int n) {int k;for(k=0;k<n;k++)o[k]=0xDEADDEADUL;if(p&&!IsBadReadPtr(p,n*4))for(k=0;k<n;k++)o[k]=((const DWORD*)p)[k];}
static vx_ddi_callbacks callbacks;
static vx_ddi_callbacks2 callbacks2;
static vx_ddi_callbacks3 callbacks3;
static vx_d3d_diag diagnostic;
static void record(uint32_t callback,HRESULT hr) {
 if(diagnostic.last_hr&&!FAILED(hr))return; /* v10.154: a failure stays visible (it was overwritten by the next successful callback) */
 diagnostic.last_callback=callback;diagnostic.last_hr=(uint32_t)hr;
}
/* v10.185: the last 16 HAL events, read by VXDX7 after an application has gone: every ContextCreate, and every failing CreateSurfaceEx,
 * DrawPrimitives2 and ValidateTextureStageState, with the reason. Kept across HAL rebuilds (mode changes), as the diagnostics now are.
 * Record: callback (1 ContextCreate, 2 DrawPrimitives2, 5 Validate, 6 CreateSurfaceEx), result, reason, three details.
 * .880 (R10-138): record()'s last_callback: 9 Clear, 10 SceneCapture (it was 6, CreateSurfaceEx's). */
static volatile DWORD ev_count,ev_ring[16][7]; /* .882 (review of .882): [6] the slot's number + 1, written last (a reader takes only a slot whose stamp is its own) */
/* v10.191: every event is also appended to C:\VXD3D.LOG and flushed at once (WinTune locks the board before VXDX7 can read the log).
 * Events are rare (context creation and failures only), so the file write stays out of the per-frame path. */
/* v10.202: only with HKLM\Software\VX85598 ACCEL_D3D_LOG = 1 (read through the VxD at DriverInit); the event ring is always kept */
static DWORD event_log_file;
static void event_file(DWORD n,DWORD cb,DWORD hr,DWORD why,DWORD a,DWORD b,DWORD c) {
 char line[160];DWORD w=0;int k;HANDLE f;
 if(!event_log_file)return;
 f=CreateFileA("C:\\VXD3D.LOG",GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,0,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,0);
 if(f==INVALID_HANDLE_VALUE)return;
 k=wsprintfA(line,"#%lu t=%lu pid=%08lX cb=%lu hr=%08lX why=%lX %08lX %08lX %08lX\r\n",n,GetTickCount(),GetCurrentProcessId(),cb,hr,why,a,b,c);
 SetFilePointer(f,0,0,FILE_END);if(k>0)WriteFile(f,line,(DWORD)k,&w,0);FlushFileBuffers(f);CloseHandle(f);
}
static void event(DWORD cb,DWORD hr,DWORD why,DWORD a,DWORD b,DWORD c) {const DWORD k=(DWORD)InterlockedIncrement((LONG*)&ev_count);volatile DWORD *e=ev_ring[(k-1UL)%16];e[6]=0;e[0]=cb;e[1]=hr;e[2]=why;e[3]=a;e[4]=b;e[5]=c;InterlockedExchange((LONG*)&e[6],(LONG)k);event_file(k,cb,hr,why,a,b,c);} /* .882 (CRITIQUE_R12_880B
 * R10-180): the slot reserved by one atomic step (two writers, a refusal in cb_enter and a callback, could share one) */
void VX_D3D_log(DWORD cb,DWORD hr,DWORD why,DWORD a,DWORD b,DWORD c) {event(cb,hr,why,a,b,c);} /* v10.195: the 2D callbacks' entries */
/* v10.420 (diagnostic, VXTCBENCH 1.10: a frame drawn with Z writes off after a batch flushed inside a Lock while another surface was
 * locked): with ACCEL_D3D_LOG the first 3000 lines of C:\VXD3D.LOG (numbered from 100001) also trace each DrawPrimitives2 call (cb 90 at
 * entry: why = ZENABLE | ZWRITEENABLE << 8 | ZFUNC << 16 of the context, then command bytes, flags, call number; cb 92 at exit: hr, the
 * same Z states, packets sent with Z write off, with Z write on, error offset), each Z render-state command (cb 91: why = state, then
 * value, command offset) and each Lock, Unlock and Blt (cb 93 / 94 / 95 from VXDDRAW: hr, why = callback's return, then destination
 * offset, flags or source offset, caps). Ring-only events (VXDX7) are not touched. */
extern void (*vx_d3d_rs_hook)(uint32_t id,uint32_t value,uint32_t at);
/* v10.427 (board: two Direct3D programs before VXTCBENCH in the same Windows session used the 3000 lines up, the DLL's data being shared):
 * each process its own budgets (8 at a time; a ninth takes a slot over) */
static DWORD trp_pid[8],trp_n[8],trp_n2[8];static uint32_t tr_zw[2];
static int trp(void) {DWORD p=GetCurrentProcessId();int k,f=-1;for(k=0;k<8;k++){if(trp_pid[k]==p)return k;if(f<0&&!trp_pid[k])f=k;}
 if(f<0)f=(int)(p&7);trp_pid[f]=p;trp_n[f]=0;trp_n2[f]=0;return f;}
#define tr_n (trp_n[trp()])
void VX_D3D_trace(DWORD cb,DWORD hr,DWORD why,DWORD a,DWORD b,DWORD c) {int k;if(!event_log_file)return;k=trp();if(trp_n[k]>=3000)return;trp_n[k]++;event_file(100000UL+trp_n[k],cb,hr,why,a,b,c);}
/* v10.422 (diagnostic, WinTune GL after the D3D test: bands, a lower score): Blts to the primary (cb 96/97 from VXDDRAW), their own 600
 * lines so a long Direct3D trace does not use them up */
void VX_D3D_trace2(DWORD cb,DWORD hr,DWORD why,DWORD a,DWORD b,DWORD c) {int k;if(!event_log_file)return;k=trp();if(trp_n2[k]>=600)return;trp_n2[k]++;event_file(200000UL+trp_n2[k],cb,hr,why,a,b,c);}
DWORD VX_D3D_trace_on(void) {return event_log_file&&trp_n2[trp()]<600;}
static void tr_rs(uint32_t id,uint32_t value,uint32_t at) {if(id==7||id==14||id==23)VX_D3D_trace(91,0,id,value,at,0);}
static void tr_packets(const vx3dn_packet *p,uint32_t n) {uint32_t k;if(!event_log_file||tr_n>=3000)return;for(k=0;k<n;k++)if(p[k].op==VX3DN_DRAW)tr_zw[p[k].z_write&1]++;}
DWORD WINAPI VX_D3D_QueryEvents(DWORD *out,DWORD n) {
 DWORD c,m,k,j,tries=0;
 /* v10.330 (review #163): copied again while an event was added during the copy (a record half old, half new), at most four times */
 do{c=ev_count;m=c>16?16:c;
  if(!out||n<1+m*6)return 0;
  out[0]=c;for(k=0;k<m;k++){for(j=0;j<6;j++)out[1+k*6+j]=ev_ring[(c-m+k)%16][j];if(ev_ring[(c-m+k)%16][6]!=c-m+k+1)break;}
 }while((ev_count!=c||k<m)&&++tries<4); /* .882 (review of .882): a slot reserved but not yet written (its stamp not its number) is read again */
 return 1+m*6;
}
/* .819: the floating-point checks (.818, F1) as VXREG reports them: [0] Direct3D contexts checked, [1] found emulated, [2] OpenGL contexts
 * checked (VX_D3D_FpuNote from VXGL.DLL), [3] found emulated, [4] the last emulated verdict's why (1 CR0.EM, 2 x87 slow, 4 STMXCSR; + 0x100
 * OpenGL), [5] the last timing in clocks */
static DWORD fpu_seen[6];
DWORD WINAPI VX_D3D_FpuNote(DWORD why,DWORD clocks) {fpu_seen[2]++;fpu_seen[5]=clocks;if(why){fpu_seen[3]++;fpu_seen[4]=why|0x100UL;}return 1;}
DWORD WINAPI VX_D3D_QueryStats(vx_d3d_diag *p) {
 if(!p||p->cb!=sizeof(*p)||!cb_enter())return 0;
 *p=diagnostic;p->dropped=vx_d3d_dropped;p->drop_why=vx_d3d_drop_why;p->lost_why=lost_why;p->lost_value=lost_value;p->lost_count=lost_count;memcpy(p->drop_state,vx_d3d_drop_state,sizeof(p->drop_state));p->build=DRV_VER_BUILD;p->batched=vx_d3d_batched;p->recovered=vx_d3d_recovered;cb_leave();return 1;
}
/* Save x87 registers/status/control in a STACK-LOCAL buffer, never shared
 * writable DLL data. The callback's implementation may do CPU clipping. */
static void fnsave_(void *p);
static void frstor_(void *p);
#pragma aux fnsave_ = "fnsave [edi]" parm [edi] modify exact [];
#pragma aux frstor_ = "frstor [edi]" parm [edi] modify exact [];
/* .889 (S142, live A/B): fnstenv / fldenv, the 28-byte environment (control, status and tag words, the last instruction and operand); fninit */
static void stmx_(void *p);
static void ldmx_(const void *p);
#pragma aux stmx_ = ".686" ".xmm2" "stmxcsr [edi]" parm [edi] modify exact [];
#pragma aux ldmx_ = ".686" ".xmm2" "ldmxcsr [edi]" parm [edi] modify exact [];
/* .818 (findings after VXCRACK on .816, F4): the core's SSE kernels (T&L, the pass-through's spans) ran under the program's own MXCSR: an
 * unmasked SSE exception (OSXMMEXCPT clear: an illegal-instruction fault in our code), or its flush-to-zero, denormals-are-zero or rounding
 * changing pixels. Every callback that saves the FPU (fnsave: 27 words) also keeps the program's MXCSR in word 27 and sets 0x1F80 (round to
 * nearest, every exception masked) for the call, when the kernels are in use (vx_d3d_sse2: SSE2 and OSFXSR from the VxD) */
extern uint32_t vx_d3d_sse2; /* (vx_d3d_span.inc) */
static const uint32_t mx_ours=0x1F80UL;
/* .820 (outside review of 818B, B6): the floating-point check's verdict is the process's, not the system's. VXDDRAW's data is shared: .818
 * cleared vx_d3d_sse2 for every program for the rest of the session. sse2_hw and tnl_hw hold what the processor and the system offer (set at
 * VX_D3D_init); a process found emulated is kept here (ID and token), and every callback that saves the FPU sets vx_d3d_sse2 and vx_d3d_tnl
 * for its own call: 0 in such a process (no SSE kernel runs in it: the span kernels take their C, the draws of untransformed vertices are
 * left out and counted, as with the T&L off), the offered values in any other; put back at the callback's end */
static uint32_t tnl_reg; /* .851 (37f) */
static uint32_t sse2_hw,tnl_hw,fpu_bad_n,fpu_bad_next,sse_known; /* .821: sse_known once DriverInit has asked the VxD (VXREG before any DirectDraw program read OFF) */static DWORD fpu_bad_pid[8];static LONG fpu_bad_tok[8];static uint8_t fpu_bad_why[8]; /* .875 (REVIEW_874B 87c): each verdict's reason (1 CR0.EM, 2 x87 slow, 4 STMXCSR) */
static void fpu_bad_count(void);
/* .843 (REVIEW_841K 10b 8): what the caps tell this caller: the offered T&L unless this process is the emulated one (the shared vx_d3d_tnl
 * is 0 while an emulated process's callback runs, and a caps query from another program in that window was told there was no T&L) */
static uint32_t fpu_bad_all,fpu_retime[2];static DWORD fpu_wait_pid[TOKENS];static LONG fpu_wait_tok[TOKENS];static uint8_t fpu_wait_why[TOKENS]; /* .875 (87c): fpu_retime [0] slow verdicts timed again, [1] removed by a fast timing (QueryPhases 1120-1121) */ /* .873 (CRITIQUE_R10_869_U2 R10-23): one waiting entry per process token, so a verdict always has room (the overflow flag, sticky to reboot, removed) */ /* .851 (37o; its review): the verdicts that found the table full, stored when an entry frees; .861 (REVIEW_860A 62v): eight waiting (a second waiter overwrote the first, which then ran SSE once the second had a slot), past them an overflow flag kept every process off SSE (.873: removed) */
static int fpu_bad_me(void);static int tnl_offer(void) {return sse_known?(tnl_hw&&!fpu_bad_all&&!fpu_bad_me()):vx_d3d_tnl!=0;}
/* .872 (CRITIQUE_R10_869 R10-5): the shared caps take the system's answer, not the caller's FPU verdict (a mode change run by a process on
 * the emulated-FPU list took hardware T&L away from every later program); the per-caller answers keep tnl_offer */
static int tnl_offer_sys(void) {return sse_known?tnl_hw:vx_d3d_tnl!=0;} /* .875 (CRITIQUE_R10_872 R10-41): the shared caps never carry another process's verdict (a mode rebuild while a verdict waited published no T&L for every program); each caller's own answer stays with tnl_offer and dx8_caps */
static uint32_t fpu_wait_n; /* .892 (CRITIQUE_R16B_890 R10-346): verdicts in the waiting table (fpu_bad_count) */
static int fpu_bad_me(void) {DWORD me;LONG t;int k;if(!fpu_bad_n&&!fpu_wait_n)return 0;me=GetCurrentProcessId();t=my_token();for(k=0;k<8;k++)if(fpu_bad_pid[k]==me&&fpu_bad_tok[k]==t)return 1;
 for(k=0;k<TOKENS;k++)if(fpu_wait_pid[k]==me&&fpu_wait_tok[k]==t)return 1;return 0;} /* .892 (R10-346): the waiting table too (a ninth process's own verdict refuses only it) */
static void fpu_bad_set(uint32_t why) {DWORD me=GetCurrentProcessId();LONG t=my_token();int k,f=-1;for(k=0;k<8;k++){if(fpu_bad_pid[k]==me&&fpu_bad_tok[k]==t){if(why!=2)fpu_bad_why[k]=(uint8_t)why;return;}if(f<0&&!fpu_bad_pid[k])f=k;} /* (.875: a later EM / STMXCSR verdict makes the entry final) */
 if(f<0)for(k=0;k<8;k++)if(!owner_alive(fpu_bad_pid[k])){f=k;break;} /* a dead process's entry, never a live verdict */
 if(f<0){int w=-1;fpu_bad_next++;for(k=0;k<TOKENS;k++){if(fpu_wait_pid[k]==me&&fpu_wait_tok[k]==t){if(why!=2)fpu_wait_why[k]=(uint8_t)why;return;}if(w<0&&!fpu_wait_pid[k])w=k;}
  if(w<0)for(k=0;k<TOKENS;k++)if(!owner_alive(fpu_wait_pid[k])){w=k;break;} /* .873: a dead process's waiting entry */
  if(w>=0){fpu_wait_why[w]=(uint8_t)why;fpu_wait_tok[w]=t;fpu_wait_pid[w]=me;fpu_wait_n++;}else fpu_bad_all=1;return;} /* .892 (R10-346): every process refused only for a verdict with no room in either table (one waiting is its own process's: fpu_bad_me) */fpu_bad_why[f]=(uint8_t)why;fpu_bad_tok[f]=t;fpu_bad_pid[f]=me;fpu_bad_count();} /* (review B 5: the reason before the pid an unlocked reader matches) */
/* .875 (REVIEW_874B 87c, the third try at the VX800's false verdict after VXREG): a timing verdict (reason 2) is not final. A truly
 * emulated x87 never times fast, so a fast timing at the process's next Create or DX8 caps query proves the slow one a stall: the
 * process's reason-2 entries (table and waiting) are removed. CR0.EM and STMXCSR verdicts stay. Under the callback lock */
static int fpu_slow_me(void) { /* (read without the lock from the caps query too: each entry's reason is written before its pid and cleared with it) */DWORD me;LONG t;int k;if(!fpu_bad_n&&!fpu_wait_n&&!fpu_bad_all)return 0;me=GetCurrentProcessId();t=my_token(); /* .892 (R10-346): a waiting verdict no longer sets fpu_bad_all */
 for(k=0;k<8;k++)if(fpu_bad_pid[k]==me&&fpu_bad_tok[k]==t)return fpu_bad_why[k]==2;
 for(k=0;k<TOKENS;k++)if(fpu_wait_pid[k]==me&&fpu_wait_tok[k]==t)return fpu_wait_why[k]==2;return 0;}
static void fpu_bad_clear_slow(void) {DWORD me=GetCurrentProcessId();LONG t=my_token();int k;
 for(k=0;k<8;k++)if(fpu_bad_pid[k]==me&&fpu_bad_tok[k]==t&&fpu_bad_why[k]==2){fpu_bad_pid[k]=0;fpu_bad_tok[k]=0;fpu_bad_why[k]=0;fpu_retime[1]++;}
 for(k=0;k<TOKENS;k++)if(fpu_wait_pid[k]==me&&fpu_wait_tok[k]==t&&fpu_wait_why[k]==2){fpu_wait_pid[k]=0;fpu_wait_tok[k]=0;fpu_wait_why[k]=0;fpu_retime[1]++;}
 fpu_bad_count();} /* .851 (37o): the table full of live verdicts: every process refused the SSE paths until one frees */
/* .837 (the advisor's MASTER_836D G2): fpu_bad_n is the number of processes in the table (it only grew: one process found emulated left
 * every other's callbacks checking the table for the rest of the boot), recounted on each change; the slot to reuse when full has its own
 * counter. A process's entry is forgotten under the callback lock (VX_D3D_attach). The brackets themselves nest already (.830: each save
 * records what it found and its restore puts that back) */
static void fpu_bad_count(void) {int k;uint32_t n=0;
 {int w;for(w=0;w<TOKENS;w++)if(fpu_wait_pid[w]){if(!owner_alive(fpu_wait_pid[w])){fpu_wait_pid[w]=0;fpu_wait_tok[w]=0;fpu_wait_why[w]=0;continue;}for(k=0;k<8;k++)if(!fpu_bad_pid[k]){fpu_bad_why[k]=fpu_wait_why[w];fpu_bad_tok[k]=fpu_wait_tok[w];fpu_bad_pid[k]=fpu_wait_pid[w];fpu_wait_pid[w]=0;fpu_wait_tok[w]=0;fpu_wait_why[w]=0;break;}}} /* the waiting verdicts into freed entries (.861: each of them) */
 {uint32_t wn=0,free_=0;for(k=0;k<8;k++)if(fpu_bad_pid[k])n++;for(k=0;k<TOKENS;k++){if(fpu_wait_pid[k])wn++;else free_=1;}
  fpu_bad_n=n;fpu_wait_n=wn;if(fpu_bad_all&&free_)fpu_bad_all=0;}} /* .892 (CRITIQUE_R16B_890 R10-346): each value worked out in a local and stored once (fpu_bad_all was cleared and set again: an unlocked caps reader saw no refusal); every process refused only after a verdict found no room, until the waiting table has room again (the lost verdict's process probes again: not in either table) */
static void fpu_bad_forget(DWORD pid) {int k;for(k=0;k<TOKENS;k++)if(fpu_wait_pid[k]==pid&&!(rc_keep&&fpu_wait_tok[k]==rc_keep)){fpu_wait_pid[k]=0;fpu_wait_tok[k]=0;fpu_wait_why[k]=0;}for(k=0;k<8;k++)if(fpu_bad_pid[k]==pid&&!(rc_keep&&fpu_bad_tok[k]==rc_keep)){fpu_bad_pid[k]=0;fpu_bad_tok[k]=0;fpu_bad_why[k]=0;}fpu_bad_count();}
/* .830 (advisor, eighth review): a bracket inside a bracket (hold_send_here in a callback that saved already) put the hardware values
 * back at its end and the outer one then loaded MXCSR it never stored (fp[27] uninitialised: a reserved bit set is a #GP) and ran the SSE
 * paths in a process refused them. Each save now records what it found (fp[29], fp[30]) and whether it stored MXCSR (fp[28]); its restore
 * loads MXCSR only then and puts those values back. The array is VX_FPSAVE words (fnsave's 27, then these four). */
#define VX_FPSAVE 31
static void save_mx(uint32_t *p) {p[29]=vx_d3d_sse2;p[30]=vx_d3d_tnl;if(sse_known){const int b=fpu_bad_all||((fpu_bad_n||fpu_wait_n)?fpu_bad_me():0); /* .851 (37o); .892 (R10-346): a waiting verdict refuses its own process */vx_d3d_sse2=b?0:sse2_hw;vx_d3d_tnl=b?0:tnl_hw;} /* (.843: not before DriverInit has asked: the values as they stand) */ /* .843 (REVIEW_841K 8a 10): at every save, whatever fpu_bad_n is (an emulated process dying inside a callback, then forgotten, left both 0 for everyone) */p[28]=0;if(vx_d3d_sse2){stmx_(p+27);if((p[27]&~0x3FUL)!=mx_ours){ldmx_(&mx_ours);p[28]=1;}else p[28]=2;}} /* .851 (38t, HALFAST): no LDMXCSR when the program's control bits are ours already (its status flags do not matter to the driver); 2: restore_fp puts the program's exact value back only if the driver's code changed it (review of .851) */
/* .893: S142 (a short x87 save by FNSTENV / FNINIT ... FLDENV) lost on the VX855 (T890: slower or noise): deleted. FNSAVE / FRSTOR. */
static void save_fp(uint32_t *p) {fnsave_(p);save_mx(p);}
static void restore_fp(uint32_t *p) {const uint32_t f=p[28]&3UL;if(f==1)ldmx_(p+27);else if(f==2){uint32_t m;stmx_(&m);if(m!=p[27])ldmx_(p+27);}frstor_(p);vx_d3d_sse2=p[29];vx_d3d_tnl=p[30];}
/* the check with the program's x87 state saved first (B6: its loop ran on the program's registers); 0: native */
static uint32_t fpu_probe_why;
static uint32_t fpu_probe(void);
/* .820 (B6): whether this process is to be offered no hardware T&L: checked here when the caps are asked (dx8_caps), before any device */
static int dx8_fpu_no_tnl(void) {if(tnl_hw){const int slow=fpu_slow_me();if(!fpu_bad_me()||slow){const uint32_t why=fpu_probe(); /* .875 (87c): a slow verdict timed again here */
  if(slow)fpu_retime[0]++;
  if(why){fpu_seen[1]++;fpu_seen[4]=why;if(cb_enter()){fpu_bad_set(why);cb_leave();}else return 1;}
  else if(slow){if(cb_enter()){fpu_bad_clear_slow();cb_leave();}else return fpu_bad_all!=0;}}} /* (review B 4: the lock busy, the fast timing still answers for this caller) */
 return fpu_bad_all||fpu_bad_me();} /* .868 (CRITIQUE_R8_866 R8-14): fpu_bad_all as save_mx (a verdict waiting for room: caps offered T&L that save_mx withdrew) */ /* .830 (advisor, eighth review): the shared table written under the callback lock (two processes could take one slot); the lock busy, this call answers no T&L and the next one marks it */
/* .857 (REVIEW_856A 54a): on a slow verdict, the VxD's CR0 for this thread (TEXDBG BC 46D0003: EM bit 2, TS bit 3, MP bit 1): EM set is a
 * real emulator trap, EM clear a stall; kept beside the verdict (QueryPhases 1017) */
static volatile uint32_t fpu_cr0=0xFFFFFFFFUL;static int call(uint32_t code,const void *in,uint32_t n,void *out,uint32_t z);
static void fpu_cr0_note(void) {DWORD in[2],o[8];in[0]=0xBC;in[1]=0x46D0003UL;memset(o,0,sizeof(o));fpu_cr0=call(VX_IOCTL_3DN_TEXDBG,in,8,o,32)&&(o[0]&0xFF)==0xBC?o[2]:0xFFFFFFFEUL;}
static uint32_t fpu_probe(void) {extern uint32_t vx_d3d_fpu_check(int);uint32_t fp[VX_FPSAVE],why;fnsave_(fp);why=vx_d3d_fpu_check((int)sse2_hw);frstor_(fp);fpu_probe_why=why;if(why==2)fpu_cr0_note();return why;} /* (outside the callback lock: its caller takes it only to mark the process) */
/* v10.234: the DirectDraw HAL's per-process handle (vx_ddraw.c ioctl: one slot per process, opened again after a failed call) instead
 * of CreateFile, DeviceIoControl and CloseHandle for every packet (VXDISCO: about 32 us a packet outside the VxD) */
int VX_DD_call(DWORD code,const void *in,DWORD n,void *out,DWORD z);
static int call(uint32_t code,const void *in,uint32_t n,void *out,uint32_t z) {return VX_DD_call(code,in,n,out,z);}
/* .851 (REVIEW_850B 37x, 38t), .853 (HALFAST won at T851, hard-coded): the context by its handle's slot, the queue drains only when
 * something was queued, MXCSR loaded only when the program's differs */
static context_slot *find(uint32_t h) {
 uint32_t j,owner=GetCurrentProcessId();
 /* .851 (37x): the handle is (serial << 4) | (slot + 1): that slot only (it walked all 8, about 11 KB each) */
 /* .853 (T851: HALFAST won on all three chips, VXTLP -0.3 to -0.7%; the switch and the walk deleted, REVIEW_851A) */
 j=(h&15UL)-1UL;return j<CONTEXTS&&h&&contexts[j].handle==h&&contexts[j].owner==owner?&contexts[j]:0;
}
static surface_slot *table_at(surface_table *t,uint32_t i) {
 return &surface_pool[t->block[i/BLOCK_SURFACES]][i%BLOCK_SURFACES];
}
/* .817 (advisor's .817 review, section 1: with 16,384 slots every walk over them costs four times what it did): a slot's place in the pool
 * (its DirectX 8 texture record, txk, is the record at the same place); sf_cnt, by the handle hints' hash, the slots of every table whose
 * handle falls there, so surface_find answers "not held" for a new handle without walking its table (every slot that takes a handle goes
 * through slot_take, every one cleared through slot_clear or a released block); slot_free, a free slot of t from where the last one was
 * found, not from the first slot each time. */
static void txk_drop(const surface_slot *s);
#define SF_HINTS 16384 /* .817: four times the slots, four times the hints (14 bits); .535: was 1024 indexed by the handle's low bits: GTA3's streamed textures' handles collided (surface_find 1.4% of its gameplay frames on .534) */
#define SF_HIX(h) (((uint32_t)((h)*2654435761UL))>>18) /* 14 bits (the product held to 32 bits) */
static uint16_t sf_cnt[SF_HINTS];
static uint32_t slot_ix(const surface_slot *s) {return (uint32_t)(s-&surface_pool[0][0]);}
/* .850 (REVIEW_849F 33c, GTA3's "no slot" on .849): a tombstone for each handle whose slot is cleared or taken by another handle, so a draw
 * that finds no slot can say what took it: why 1 DestroySurface by its handle (pass 1), 2 by the pointer walk (pass 2: since .850 only a
 * surface with no handle, or the same handle and local), 3 by the handle fallback (pass 3), 4 a system-memory CreateSurfaceEx, 5 a non-3D
 * video surface on the handle, 6 a table's block freed (7 unused: a slot never changes hands without a clear); by = the handle that did it; off = the
 * destroyed copy's offset + 1 (0 unknown). vx_d3d_nswhy (QueryPhases 924-933): a draw's "no slot" by its tombstone's why (0 none; 8 none,
 * but the table walk found a slot surface_find missed; 9 no table); a tombstone counts only in its own local's table and goes when the
 * handle is registered again, the last such record (934-938), pass 2's slots passed over for
 * another handle / another local (939-940), tombstones written (941) */
static struct {uint32_t h,why,by,off,tick,l;} tomb[4096]; /* (l: the table's DirectDraw local: handles are per local, so another program's numbers are not this one's) */
uint32_t vx_d3d_nswhy[10],vx_d3d_nslast[5],vx_d3d_p2rej[2],vx_d3d_tombs;
static void tomb_put(uint32_t h,uint32_t why,uint32_t by,uint32_t off,uint32_t l) {if(h){uint32_t i=SF_HIX(h)>>2;tomb[i].h=h;tomb[i].l=l;tomb[i].why=why;tomb[i].by=by;tomb[i].off=off;tomb[i].tick=GetTickCount();vx_d3d_tombs++;}}
static void slot_take(surface_slot *s,uint32_t h) {
 if(h&&tomb[SF_HIX(h)>>2].h==h)tomb[SF_HIX(h)>>2].h=0;
 if(s->handle==h)return; /* .850 (33c, the .850 review): registered again: its tombstone goes (a later miss is then a lookup's, not this old clear's) */
 if(s->handle&&sf_cnt[SF_HIX(s->handle)])sf_cnt[SF_HIX(s->handle)]--;
 if(h)sf_cnt[SF_HIX(h)]++;
 s->handle=h;
}
static void slot_clear(surface_slot *s) {
 if(s->handle&&sf_cnt[SF_HIX(s->handle)])sf_cnt[SF_HIX(s->handle)]--;
 txk_drop(s);memset(s,0,sizeof(*s));
}
static void block_clear(uint32_t b,uint32_t l) {uint32_t k;for(k=0;k<BLOCK_SURFACES;k++)if(surface_pool[b][k].handle||surface_pool[b][k].tx){tomb_put(surface_pool[b][k].handle,6,0,0,l);slot_clear(&surface_pool[b][k]);}memset(surface_pool[b],0,sizeof(surface_pool[b]));}
static surface_slot *slot_free(surface_table *t) {
 const uint32_t n=t->blocks*BLOCK_SURFACES;uint32_t k,i=t->fh<n?t->fh:0;
 for(k=0;k<n;k++,i=i+1<n?i+1:0){surface_slot *s=table_at(t,i);if(!s->handle){t->fh=i+1;return s;}}
 return 0;
}
/* .532 (review of .530, B7): it grew only by doubling, so a table of 16 blocks with 1 of the 32 free could not grow, and one past 16 never
 * could, though one block's 128 slots hold any one registration (NODES 96). Now: as many free blocks as there are, up to doubling; one is
 * enough to succeed. Both callers loop on the slots they still need. */
static int table_grow(surface_table *t) {
 uint32_t n=t->blocks?t->blocks:1,j,k=0;uint8_t selected[SURFACE_BLOCKS];
 if(n>SURFACE_BLOCKS-t->blocks)n=SURFACE_BLOCKS-t->blocks;
 for(j=0;j<SURFACE_BLOCKS&&k<n;j++)if(!(used_blocks&(1UL<<j)))selected[k++]=(uint8_t)j;
 if(!k)return 0;n=k;
 for(j=0;j<n;j++) {
  k=selected[j];used_blocks|=1UL<<k;t->block[t->blocks++]=(uint8_t)k;
  block_clear(k,t->local); /* .817: through slot_clear (the hint counts and the records) */
 }
 return 1;
}
static void table_release(surface_table *t) {
 uint32_t j;for(j=0;j<t->blocks;j++) {
  block_clear(t->block[j],t->local);used_blocks&=~(1UL<<t->block[j]);
 }
 memset(t,0,sizeof(*t));
}
/* v10.183: the surface pool, the tables and the context slots live in the DLL's shared data. A process that ends without DirectDraw's
 * clean-up (a crash; DDHELP does not always call DestroyDDLocal/DestroyAll for it) kept its blocks for good, so after a few such exits
 * CreateSurfaceEx ran out (DDERR_OUTOFMEMORY, "Execute failed in SetRenderState" in a DirectX 5 sample). When something runs short,
 * everything owned by a process that no longer runs is given back. */
static int owner_alive(uint32_t pid) {
 HANDLE h;DWORD code=0;
 if(!pid||pid==GetCurrentProcessId())return 1;
 h=OpenProcess(PROCESS_QUERY_INFORMATION,FALSE,pid);if(!h)return 0;
 if(!GetExitCodeProcess(h,&code))code=STILL_ACTIVE;CloseHandle(h);
 return code==STILL_ACTIVE;
}
static uint32_t reclaimed;
static void reclaim_pid(uint32_t pid) {
 uint32_t j;fpu_bad_forget((DWORD)pid); /* .851 (REVIEW_850B 37v) */
 for(j=0;j<TABLES;j++)if(tables[j].local&&tables[j].owner==pid){table_release(&tables[j]);reclaimed++;}
 for(j=0;j<CONTEXTS;j++)if(contexts[j].handle&&contexts[j].owner==pid){dx8_ctx_gone(contexts[j].handle);memset(&contexts[j],0,sizeof(contexts[j]));reclaimed++;}
 if(vx_d3d_held()&&(hold_pid==pid?(pid!=GetCurrentProcessId()||!hold_is_me()):0)){vx_d3d_hold_drop();hold_why[6]++;} /* .737 (audit #12): its held packets too */
 txk_forget(pid,0);parse_unknown_clear(pid);dx8_buf_forget(0,0,pid);dx8_pid_clear(pid); /* .818: F6; E775 (outside audits, HAL-11): its DirectX 8 buffer handles too (only the destroy callbacks forgot them: a program that ended without them left its entries for good) */
}
/* .851 (REVIEW_850B 37e): what a callback that ended inside the lock leaves set, put back (a DirectX 8 call's marks, the DirectX 8 segment's
 * kept template, the trace hook, the shared FPU flags as offered) */
static int fb_srt; /* (defined below) */
static uint32_t rv_root;static int rv_role; /* (defined below) */
/* .871 (CRITIQUE_R9_868_B R9-26): the T&L's stage override put back into the context that took it, when that context is still a live slot */
static void tn_putback(void) {extern vx_d3d_context *vx_d3d_tn_ov_ctx(void);extern void vx_d3d_tn_restore(vx_d3d_context*);vx_d3d_context *o=vx_d3d_tn_ov_ctx();uint32_t j;
 if(o)for(j=0;j<CONTEXTS;j++)if(contexts[j].handle&&&contexts[j].core==o){vx_d3d_tn_restore(o);break;}}
static void call_reset(void) {extern uint32_t vx_d3d_soft_lost;extern void vx_d3d_tn_reset(void);fb_srt=0;hold_tid=0;rc_keep=0; /* .875 (R10-59): a reclaim killed inside left it set (every later clear spared that token's entries) */ /* .872 (R10-15) */tn_putback();vx_d3d_tn_reset();rv_root=0;rv_role=1; /* .870 (CRITIQUE_R9_868 R9-14): revive's role from a call that died inside it */ /* .868 (CRITIQUE_R8_866 R8-7, R8-9): a call that died inside left the resolve fallback and the T&L stage override on */dx8_live=0;vx_d3d_soft_lost=0;vx_d3d_seg_end();vx_d3d_rs_hook=0;if(sse_known){vx_d3d_sse2=sse2_hw;vx_d3d_tnl=tnl_hw;}
 {extern uint32_t (*vx_d3d_vbase_fn)(uint32_t);vx_d3d_vbase_fn=0;}} /* .900L (R18_900K G03 B10): a call killed inside dx8_flush left S168's hook set, its run (dx8_rbr) on the dead thread's stack: a later stream's private op 0xF0 called it */
/* .875 (CRITIQUE_R10_872 R10-64): the shared tables put right after a holder was killed inside an edit, before anything else uses them:
 * the blocks the tables list are the used ones (a block marked but never listed, table_grow cut, is freed; a block a half-done table_release
 * freed but its table still lists is marked again), the hint counts counted again from the slots, and the DirectX 8 buffer table repaired.
 * Only on a takeover (cb_gone_clean, a dead holder) */
static void dx8_buf_repair(void);
static void table_repair(void) {uint32_t j,k,b,owned=0;
 for(j=0;j<TABLES;j++)if(!tables[j].local)tables[j].blocks=0; /* .882 (CRITIQUE_R12_880B R10-166): a free slot lists no block (an owner killed in table_grow
  * before local was written left its list: freed below, but the next table_find grew from it and claimed blocks another table owns) */
 for(j=0;j<TABLES;j++)if(tables[j].local){if(tables[j].blocks>SURFACE_BLOCKS)tables[j].blocks=SURFACE_BLOCKS;
  for(k=0;k<tables[j].blocks;k++){b=tables[j].block[k];if(b<SURFACE_BLOCKS)owned|=1UL<<b;}}
 for(b=0;b<SURFACE_BLOCKS;b++)if((used_blocks&(1UL<<b))&&!(owned&(1UL<<b)))block_clear(b,0);
 used_blocks=owned;
 memset(sf_cnt,0,sizeof(sf_cnt));
 for(b=0;b<SURFACE_BLOCKS;b++)if(owned&(1UL<<b))for(k=0;k<BLOCK_SURFACES;k++){const uint32_t h=surface_pool[b][k].handle;if(h&&sf_cnt[SF_HIX(h)]<0xFFFFU)sf_cnt[SF_HIX(h)]++;}
 dx8_buf_repair();txh_untrust();txk_settle();vx_d3d_repairs++;} /* .894 (CRITIQUE_R16A_890 R10-333): txk_gen made even (a writer killed mid-edit left it odd: dxt_chain_of spun and answered "not a level") */
static void ic_drop(void);
static void cb_gone_clean(void) { /* .844 (REVIEW_843 1a): under the lock just taken */
 const LONG g=cb_gone_tid; /* .875 (R10-64): cleared at the end, after the repair and the drops (a takeover cut here is done again by the next) */
 if(!g)return;
 ic_drop();table_repair(); /* .875 (CRITIQUE_R10_872 R10-60): the INFO cache with it (the dead call may have been mid-recovery: a cached ready / generation from before the reset) */
 {const DWORD ht=hold_tid; /* .872 (review of .872 #1): read before call_reset clears it (the dead thread's held packets were no longer dropped) */
 call_reset(); /* .851 (37e) */
 if(vx_d3d_held()&&ht==(DWORD)g){vx_d3d_hold_drop();hold_why[6]++;}} /* its held packets (a half-built batch) */
 if(hold_tid==(DWORD)g)hold_tid=0; /* .872 (CRITIQUE_R10_869 R10-15): the dead thread no longer named (its ID given to another thread of the process
  * made VX_D3D_hold_sync take that thread as inside DP2 and skip its flush) */
 {extern void vx_d3d_dead_drop(void);vx_d3d_dead_drop();} /* .870 (R9-13): its unheld packets and open batch */
 if(sse_known){vx_d3d_sse2=sse2_hw;vx_d3d_tnl=tnl_hw;} /* the shared flags as offered (its save_mx was never undone) */
 vx_d3d_cb_gone_clean++;
 vx_cas(&cb_gone_tid,0,g);}
static void reclaim_dead(void) {
 uint32_t j;int dead=0; /* .900A (CRITIQUE_R17D R10-417): call_reset below only when something dead was taken back */
 if(fpu_bad_n){int k;for(k=0;k<8;k++)if(fpu_bad_pid[k]&&!owner_alive(fpu_bad_pid[k])){fpu_bad_pid[k]=0;fpu_bad_tok[k]=0;fpu_bad_why[k]=0;}fpu_bad_count();} /* .843 (review of .843 #4): an ended process's FPU verdict (its detach could not have the lock) */
 for(j=0;j<TABLES;j++)if(tables[j].local&&!owner_alive(tables[j].owner)){table_release(&tables[j]);reclaimed++;}
 for(j=0;j<CONTEXTS;j++)if(contexts[j].handle&&!owner_alive(contexts[j].owner)){dx8_ctx_gone(contexts[j].handle);memset(&contexts[j],0,sizeof(contexts[j]));reclaimed++;}
 if(hold_dead()){vx_d3d_hold_drop();hold_why[6]++;dead=1;} /* .737 (audit #12): a dead holder's packets too */
 dx8_buf_dead(); /* E775 (HAL-11) */
 if(dx8_pid_dead())dead=1;
 if(dead)call_reset(); /* .900I (CRITIQUE_R18B R10-457b): only for the call state of a dead process (its held packets, its Direct3D 8 mark): a live call that reclaimed an unrelated dead process's tables or contexts lost its own state; an abandoned call is the takeover's (R10-457a) */ /* .900A (CRITIQUE_R17D R10-417): reclaim_dead also runs for table and context pressure (table_find, CreateSurfaceEx, ContextCreate) with no one dead: call_reset there cleared a live call's hold_tid, segment, T&L override and dx8_live */ /* .851 (37e): every mark of a call it died in; .801B (review): a dead Direct3D 8 process's mark; and a call it died in no longer marks the next one as a DirectX 8 context's */
 dx8_tex_dead(); /* .801 (review, I3): and a dead process's texture records (they counted toward the tables for good) */
 {int k;for(k=0;k<32;k++){const LONG o=rc_pend[k];if(o&&!owner_alive((uint32_t)o))vx_cas(&rc_pend[k],0,o);}} /* .880 (R10-108): a killed process's pending entry (it never reached its first callback or its detach): cb_enter scanned it at every call */
}
static surface_table *table_find(uint32_t owner,uint32_t local,int create) {
 uint32_t j,pass;surface_table *free_slot=0;
 for(j=0;j<TABLES;j++)if(tables[j].local==local&&tables[j].owner==owner)return &tables[j];
 if(!create)return 0;
 for(pass=0;pass<2;pass++) {
  free_slot=0;for(j=0;j<TABLES;j++)if(!tables[j].local){free_slot=&tables[j];break;}
  if(free_slot&&free_slot->blocks){uint32_t k;for(k=0;k<free_slot->blocks&&k<SURFACE_BLOCKS;k++)if(free_slot->block[k]<SURFACE_BLOCKS&&(used_blocks&(1UL<<free_slot->block[k]))){block_clear(free_slot->block[k],0);used_blocks&=~(1UL<<free_slot->block[k]);}free_slot->blocks=0;}
  /* .882 (R10-166): a free slot's leftover list (its owner died in table_grow) given back, not grown from */
  if(free_slot&&table_grow(free_slot)){free_slot->owner=owner;free_slot->local=local;return free_slot;}
  if(!pass)reclaim_dead();
 }
 return 0;
}
/* v10.463: ACCEL_D3D_TEXHINT (.527: always on, the registry value retired; its VX_D3D_Switch id 5 gone in .530): the slot a handle was last found in, by the handle's low 10 bits. VXD3DMON v7.0 (GTA3, about
 * 2,000 surfaces): a template build's textures resolved took 7.6 of its 16.3 microseconds, mostly this walk over the table (resolve, faces
 * and mips each walk it again). A hint is taken only when its slot is one of t's (its block is in t's list) and holds the handle; a table
 * holds a handle in one slot at most (CreateSurfaceEx finds the old slot first), so the result is the walk's. */
static struct {surface_table *t;uint32_t h;surface_slot *s;uint32_t b;} sf_hint[SF_HINTS]; /* .859: b the slot's pool block (SPD859) */
/* .859: SPD859 (REVIEW_854C speed: surface_find's hint check divided by 40 and by 20480 on every hit, every texture resolve): the hint keeps
 * the slot's block, so a hit tests the handle and the table's blocks with no divide. A hint's slot pointer is always one this function
 * stored from the pool (or none), so the range and alignment tests had nothing to catch. .861: hard-coded on (T859 VX900 flat: REVIEW_859B 60e); the switch
 * gone */
extern uint32_t vx_d3d_lost_rc,vx_d3d_lost_n; /* .539 (vx_d3d_core.c) */
extern uint32_t vx_d3d_ixpass,vx_d3d_delta,vx_d3d_dl[3]; /* .515 (vx_d3d_core.c); .524: IXPF removed */
uint32_t vx_d3d_texhint,vx_d3d_rtnowait; /* v10.477: ACCEL_D3D_RTNOWAIT (vx_ddraw.c tex_blit) */
static surface_slot *surface_find(surface_table *t,uint32_t h) {
 uint32_t j,n;surface_slot *s;if(!t||!h)return 0;
 if(vx_d3d_texhint){uint32_t i=SF_HIX(h),o;s=sf_hint[i].s;
  if(s&&sf_hint[i].t==t&&sf_hint[i].h==h&&s->handle==h){o=sf_hint[i].b;for(j=0;j<t->blocks;j++)if(t->block[j]==o)return s;}} /* .861: SPD859 hard-coded (T859 VX900 flat, REVIEW_859B 60e) */
 if(!sf_cnt[SF_HIX(h)])return 0; /* .817: no slot anywhere holds a handle of this hash */
 /* v10.319 (audit, optional A): each block's slots walked in place (table_at's block lookup and division once a block, not twice a slot) */
 for(j=0;j<t->blocks;j++){s=surface_pool[t->block[j]];for(n=0;n<BLOCK_SURFACES;n++,s++)if(s->handle==h){
  if(vx_d3d_texhint){uint32_t i=SF_HIX(h);sf_hint[i].s=s;sf_hint[i].h=h;sf_hint[i].t=t;sf_hint[i].b=t->block[j];}return s;}}
 return 0;
}
/* .538 (board, GTA3 with ACCEL_D3D_TNL on .537: the context lost, reason 20, after 40 s of gameplay, then SURFACELOST on every call and
 * two frames flipped over and over): a context is lost only when the surface object it draws to (its target or depth surface) is
 * replaced, not when another surface takes the same handle number. Direct3D 8's hardware vertex processing gives handles that can equal
 * the render target's while the target lives on; the context draws to its own copy of the target's description (core.target), so a
 * slot reused for another surface changes nothing it draws to. A target destroyed (DestroySurface) or made again with another layout
 * (CreateSurfaceEx, reason 21) still loses it. why: 1 system-memory surface, 2 a texture without memory yet, 3 video memory, 4 destroyed;
 * the reason's value: why << 28 | the handle */
/* .649 (board, 3DMark 2001 on .648, the second bench: the context lost (reason 20, a destroyed surface, handle 3) between two tests, then
 * every ValidateDevice answered SURFACELOST and 3DMark stopped: "failed to validate material"): a context whose target or depth surface
 * is destroyed is not lost. The application has already bound another (the runtime's SETRENDERTARGET can still be in its command buffer,
 * sent after the destroy) or will before it draws. The destroyed surface's description is forgotten (its memory is never drawn to
 * again): no depth surface draws without depth; no target leaves the draws out (why_states) and the clears too, until the next
 * SETRENDERTARGET (the DP2 command or the callback) binds live surfaces. vx_d3d_rt_unbound counts them (QueryPhases 394). */
uint32_t vx_d3d_rt_unbound;
/* .737 (review audit #15): the handle and its sync copies go with the description: a new surface given the same handle was bound by
 * sync_target_keys to the zeroed description (handle unchanged, description equal to the copy), and the next CreateSurfaceEx lost the context */
/* .814 (board, .813 VXALTTAB on the VX855 and VX900: the fix refused with an empty target, offset 0, 0x0, format 0, in the right mode):
 * DirectDraw frees every video-memory surface through DestroySurface before Restore, and the context's target and depth were unbound as
 * if destroyed (.649's rule), so nothing was left to take back. .815 (board, .814 VXALTTAB on the VX855 and VX900: the mode change drew
 * again with the fix; Alt+Tab kept nothing, its surfaces are freed before the VxD's generation moves): every binding DestroySurface ends
 * is kept aside by object, whatever the mode; revive() takes it back only for a lost context, with no binding made since, whose kept
 * object is restored and is still a surface of the kind, size and format it was (a surface really destroyed stays unbound, .649). */
uint32_t vx_d3d_kept[2]; /* .814: [0] bindings kept aside at DestroySurface, [1] taken back by revive (QueryPhases 672-673) */
/* .858 (REVIEW_857A 55d: Alt+Tab, done with no mode change, keeps the generation; DestroySurface set the depth binding aside, nothing marked
 * the context lost, revive never ran, and EndScene answered SCENE_END_FAILED): kp_hr / kp_at the first DrawPrimitives2 after a binding was
 * kept aside, its answer and (opcode at the error << 24 | the error offset) (QueryPhases 1018-1019; FFFFFFFF none yet); kp_lost the contexts
 * DrawPrimitives2 marked lost because a kept binding's side was still unbound (1020), kp_gone the kept bindings dropped there because
 * DirectDraw no longer lists the object (released for good: never taken back, so never a loss) (1021) */
/* (REVIEW_857B 56d b) kp_fhr / kp_fat the first DrawPrimitives2 after a keep-aside that FAILED (1022-1023), kp_fn the calls before it (1024),
 * kp_state (1025): bits 0-1 what the last keep-aside set aside (1 target, 2 depth), at the failure bit 2 a target bound, 3 a depth bound, 4 lost */
static uint32_t kp_ctx; /* .861 (REVIEW_860A 62v): the context the watch is for (another program's DrawPrimitives2 filled it) */
static uint32_t kp_watch,kp_hr=0xFFFFFFFFUL,kp_at=0xFFFFFFFFUL,kp_lost,kp_gone,kp_fhr=0xFFFFFFFFUL,kp_fat=0xFFFFFFFFUL,kp_fn,kp_state,kp_n;
static void kp_log(const context_slot *c,uint32_t hr,uint32_t at) {
 if(!kp_watch||c->handle!=kp_ctx)return; /* .861 (62v) */
 if(kp_watch&1){kp_hr=hr;kp_at=at;}
 if(kp_watch&2){if(hr){kp_fhr=hr;kp_fat=at;kp_fn=kp_n;kp_state=(kp_state&3)|(c->core.target.format?4U:0U)|(c->core.depth.format?8U:0U)|(c->core.lost?16U:0U);kp_watch&=~2U;}else kp_n++;}
 kp_watch&=~1U;}
static void kept_unbound(context_slot *c);
/* .850 (REVIEW_849F 33b and the .850 review): a context's binding matches an object by its key (a pointer) only with the handles too when
 * both are known; with one unknown, a Direct3D 8 context's never (its keys are dead pointers whose addresses are used again), another's by
 * the pointer as before */
static int dx8_is(const context_slot *c);
static int kh_ok(const context_slot *c,uint32_t kh,uint32_t h) {if(kh&&h)return kh==h;return !dx8_is(c);}
static uint32_t lcl_h(const DDRAWI_DDRAWSURFACE_LCL *l) {return l&&!IsBadReadPtr(l,sizeof(*l))&&l->lpSurfMore&&!IsBadReadPtr(l->lpSurfMore,sizeof(*l->lpSurfMore))?l->lpSurfMore->dwSurfaceHandle:0;}
static void unbind_surface(context_slot *c,uint32_t key,uint32_t sides) { /* .850 (33b): sides 1 the target, 2 the depth */
 if((sides&1)&&c->target_key==key&&c->core.target.format){c->kept_t=c->core.target;c->kept_tk=key;c->kept_th=c->tkh;vx_d3d_kept[0]++;if(!(kp_watch&2))kp_state=0;kp_watch=3;kp_ctx=c->handle;kp_n=0;kp_state|=1;}
 if((sides&2)&&c->depth_key==key&&c->core.depth.format){c->kept_z=c->core.depth;c->kept_zk=key;c->kept_zh=c->dkh;vx_d3d_kept[0]++;if(!(kp_watch&2))kp_state=0;kp_watch=3;kp_ctx=c->handle;kp_n=0;kp_state|=2;}
 if((sides&1)&&c->target_key==key){memset(&c->core.target,0,sizeof(c->core.target));c->target_key=0;c->tkh=0;c->core.target_handle=0;c->th_sync=0;memset(&c->td_sync,0,sizeof(c->td_sync));vx_d3d_rt_unbound++;}
 if((sides&2)&&c->depth_key==key){memset(&c->core.depth,0,sizeof(c->core.depth));c->depth_key=0;c->dkh=0;c->core.depth_handle=0;c->dh_sync=0;memset(&c->dd_sync,0,sizeof(c->dd_sync));vx_d3d_rt_unbound++;}
}
static void invalidate_surface(surface_table *t,surface_slot *s,uint32_t why) {
 uint32_t j;
 for(j=0;j<CONTEXTS;j++) {
  context_slot *c=&contexts[j];
  /* .850 (REVIEW_849F 33a): the key is a pointer (for Direct3D 8 one whose memory is used again after CreateSurfaceEx): a side matches only
   * with the handle too when both are known, so a slot sharing a dead address does not unbind or lose another surface's binding */
  const int tm=c->target_key==s->native_key&&kh_ok(c,c->tkh,s->handle),dm=c->depth_key==s->native_key&&kh_ok(c,c->dkh,s->handle);
  if(c->handle&&c->owner==t->owner&&c->local==t->local&&s->native_key&&(tm||dm)){
   if(why==4)unbind_surface(c,s->native_key,(tm?1U:0U)|(dm?2U:0U)); /* .649: destroyed: unbound, not lost */
   else{c->core.lost=1;c->lost_tr=0;note_lost(0x20,why<<28|(s->handle&0x0FFFFFFFUL));}} /* .861 (REVIEW_860A 62i): a lasting loss clears the transient mark (the next call's shortcut cleared lost with no revive) */
 }
}
int VX_D3D_format(const DDPIXELFORMAT *f,uint32_t *format) {
 if(f->dwSize!=sizeof(*f))return 0;
 if(f->dwFlags==DDPF_RGB&&f->dwRGBBitCount==32&&f->dwRBitMask==0xFF0000&&f->dwGBitMask==0xFF00&&f->dwBBitMask==255&&!f->dwRGBAlphaBitMask){*format=VX3DN_XRGB8888;return 1;}
 if(f->dwFlags==DDPF_RGB&&f->dwRGBBitCount==16&&f->dwRBitMask==0xF800&&f->dwGBitMask==0x7E0&&f->dwBBitMask==31&&!f->dwRGBAlphaBitMask){*format=VX3DN_RGB565;return 1;}
 if(f->dwFlags==DDPF_ZBUFFER&&f->dwZBufferBitDepth==32&&f->dwZBitMask==0xFFFFFFFFUL&&!f->dwStencilBitMask){*format=VX3DN_D32;return 1;}
 /* v10.177: Z16 and D24S8 (XP's set) */
 if(f->dwFlags==DDPF_ZBUFFER&&f->dwZBufferBitDepth==16&&f->dwZBitMask==0xFFFFUL&&!f->dwStencilBitMask){*format=VX3DN_D16;return 1;}
 if(f->dwFlags==(DDPF_ZBUFFER|DDPF_STENCILBUFFER)&&f->dwZBufferBitDepth==32&&f->dwZBitMask==0xFFFFFF00UL&&f->dwStencilBitMask==0xFFUL){*format=VX3DN_D24S8;return 1;}
 /* v10.169: A8R8G8B8, a texture format only (an XRGB8888 texture is format 1 here; VX_D3D_surface names it VX3DN_TEX_XRGB8888) */
 if(f->dwFlags==(DDPF_RGB|DDPF_ALPHAPIXELS)&&f->dwRGBBitCount==32&&f->dwRBitMask==0xFF0000&&f->dwGBitMask==0xFF00&&f->dwBBitMask==255&&f->dwRGBAlphaBitMask==0xFF000000UL){*format=VX3DN_TEX_ARGB8888;return 1;}
 /* v10.172: 16-bit texture formats (texture use only): A1R5G5B5, A4R4G4B4, X1R5G5B5 */
 if(f->dwFlags==(DDPF_RGB|DDPF_ALPHAPIXELS)&&f->dwRGBBitCount==16&&f->dwRBitMask==0x7C00&&f->dwGBitMask==0x3E0&&f->dwBBitMask==31&&f->dwRGBAlphaBitMask==0x8000){*format=VX_RAW_1555;return 1;}
 if(f->dwFlags==(DDPF_RGB|DDPF_ALPHAPIXELS)&&f->dwRGBBitCount==16&&f->dwRBitMask==0xF00&&f->dwGBitMask==0xF0&&f->dwBBitMask==15&&f->dwRGBAlphaBitMask==0xF000){*format=VX_RAW_4444;return 1;}
 if(f->dwFlags==DDPF_RGB&&f->dwRGBBitCount==16&&f->dwRBitMask==0x7C00&&f->dwGBitMask==0x3E0&&f->dwBBitMask==31&&!f->dwRGBAlphaBitMask){*format=VX_RAW_555;return 1;}
 /* v10.199: L8 (DDPF_LUMINANCE, 8 bits) and DXT1 / DXT3 / DXT5 (XP's set, CLXP3D T31, T33-T35) */
 if(f->dwFlags==DDPF_LUMINANCE&&f->dwRGBBitCount==8&&f->dwRBitMask==0xFF){*format=VX_RAW_L8;return 1;}
 if(f->dwFlags==DDPF_FOURCC&&f->dwFourCC==0x31545844UL){*format=VX_RAW_DXT1;return 1;}
 if(f->dwFlags==DDPF_FOURCC&&f->dwFourCC==0x33545844UL){*format=VX_RAW_DXT3;return 1;}
 if(f->dwFlags==DDPF_FOURCC&&f->dwFourCC==0x35545844UL){*format=VX_RAW_DXT5;return 1;}
 /* v10.208: du/dv bump formats (CLXP3D T146-T148): the masks are dwBumpDuBitMask / DvBitMask / LuminanceBitMask in the RGB fields */
 if(f->dwFlags==DDPF_BUMPDUDV&&f->dwRGBBitCount==16&&f->dwRBitMask==0xFF&&f->dwGBitMask==0xFF00UL&&!f->dwBBitMask){*format=VX_RAW_V8U8;return 1;}
 if(f->dwFlags==(DDPF_BUMPDUDV|DDPF_BUMPLUMINANCE)&&f->dwRGBBitCount==16&&f->dwRBitMask==0x1F&&f->dwGBitMask==0x3E0&&f->dwBBitMask==0xFC00UL){*format=VX_RAW_L6V5U5;return 1;}
 if(f->dwFlags==(DDPF_BUMPDUDV|DDPF_BUMPLUMINANCE)&&f->dwRGBBitCount==32&&f->dwRBitMask==0xFF&&f->dwGBitMask==0xFF00UL&&f->dwBBitMask==0xFF0000UL){*format=VX_RAW_X8L8V8U8;return 1;}
 /* .826: Direct3D 8's signed formats with no DirectX 7 form: the runtime's legacy description (DDPF_BUMPDUDV, 32 bits, the U, V, W masks in
  * the RGB fields, Q or A in the alpha mask), or the DirectX 8 code itself (DDPF_D3DFORMAT 0x00200000 or FOURCC: 63, 64, 67) */
 if((f->dwFlags&(DDPF_FOURCC|0x00200000UL))&&(f->dwFourCC==63||f->dwFourCC==64||f->dwFourCC==67)){*format=f->dwFourCC==63?VX_RAW_Q8W8V8U8:f->dwFourCC==64?VX_RAW_V16U16:VX_RAW_A2W10V10U10;return 1;}
 if((f->dwFlags&~(DWORD)DDPF_ALPHAPIXELS)==DDPF_BUMPDUDV&&f->dwRGBBitCount==32){
  if(f->dwRBitMask==0xFF&&f->dwGBitMask==0xFF00UL&&f->dwBBitMask==0xFF0000UL){*format=VX_RAW_Q8W8V8U8;return 1;}
  if(f->dwRBitMask==0xFFFF&&f->dwGBitMask==0xFFFF0000UL&&!f->dwBBitMask){*format=VX_RAW_V16U16;return 1;}
  if(f->dwRBitMask==0x3FF&&f->dwGBitMask==0xFFC00UL&&f->dwBBitMask==0x3FF00000UL){*format=VX_RAW_A2W10V10U10;return 1;}}
 return 0;
}
/* v10.172: VX_D3D_format code -> texture format; 0 when it is not a texture format */
uint32_t VX_D3D_texture_format(uint32_t f) {
 switch(f){case VX3DN_XRGB8888:return VX3DN_TEX_XRGB8888;case VX3DN_TEX_ARGB8888:return VX3DN_TEX_ARGB8888;case VX3DN_RGB565:return VX3DN_TEX_RGB565;
  case VX_RAW_1555:return VX3DN_TEX_ARGB1555;case VX_RAW_4444:return VX3DN_TEX_ARGB4444;case VX_RAW_555:return VX3DN_TEX_XRGB1555;
  case VX_RAW_L8:return VX3DN_TEX_L8;case VX_RAW_DXT1:return VX3DN_TEX_DXT1;case VX_RAW_DXT3:return VX3DN_TEX_DXT3;case VX_RAW_DXT5:return VX3DN_TEX_DXT5;
  case VX_RAW_V8U8:return VX3DN_TEX_V8U8;case VX_RAW_L6V5U5:return VX3DN_TEX_L6V5U5;case VX_RAW_X8L8V8U8:return VX3DN_TEX_X8L8V8U8;
  case VX_RAW_Q8W8V8U8:return VX3DN_TEX_Q8W8V8U8;case VX_RAW_V16U16:return VX3DN_TEX_V16U16;case VX_RAW_A2W10V10U10:return VX3DN_TEX_A2W10V10U10;}
 return 0;
}
typedef char vx_raw_formats_apart[(VX_RAW_L8!=VX3DN_ARGB8888&&VX_RAW_DXT1!=VX3DN_ARGB8888&&VX_RAW_1555!=VX3DN_D16&&VX_RAW_4444!=VX3DN_D24S8)?1:-1]; /* .754: the HAL's own format numbers never one of the VxD's (VX_RAW_L8 was 30, VX3DN_ARGB8888) */
uint32_t VX_D3D_format_bytes(uint32_t f) {return f==VX_RAW_L8?1:(f==VX3DN_RGB565||f==VX3DN_D16||f==VX_RAW_1555||f==VX_RAW_4444||f==VX_RAW_555||f==VX_RAW_V8U8||f==VX_RAW_L6V5U5)?2:4;}
/* v10.199: a texture's row (of texels, or of 4x4 blocks for DXT: 8 bytes a block for DXT1, 16 for DXT3/5) and number of rows.
 * v10.200: the sampler steps rows at least 32 bytes apart (board, v10.199: an 8x8 L8 texture read black, an 8x8 DXT1 lost its second block
 * row and read the bytes at offset 32 instead): VX_D3D_texture_pitch is the row the hardware reads, VX_D3D_texture_packed the row as
 * written (a DXT surface's linear layout). */
/* .848 (REVIEW_847A 8b): a DXT side that is not a multiple of 4 has a partial block: (w + 3) / 4 (w / 4 sized the surface a block short a row, and the program's Lock wrote past it) */
uint32_t VX_D3D_texture_packed(uint32_t f,uint32_t w) {return VX_RAW_IS_DXT(f)?(w<4?1:(w+3)/4)*(f==VX_RAW_DXT1?8UL:16UL):w*VX_D3D_format_bytes(f);}
uint32_t VX_D3D_texture_pitch(uint32_t f,uint32_t w) {uint32_t r=VX_D3D_texture_packed(f,w);return r<32?32:r;}
uint32_t VX_D3D_texture_rows(uint32_t f,uint32_t h) {return VX_RAW_IS_DXT(f)?(h<4?1:(h+3)/4):h;}
/* v10.169: a texture the hardware samples: power-of-two sides, rows of exactly width x bytes (the sampler takes no pitch). v10.199: up to
 * 2048 (XP's limit, CLXP3D T126-T128; ring 0 always took 2048). */
static int pow2(uint32_t v) {return v&&!(v&(v-1));}
int VX_D3D_texture_ok(uint32_t f,uint32_t w,uint32_t h) {return VX_D3D_texture_format(f)&&pow2(w)&&pow2(h)&&w<=2048&&h<=2048;}
/* v10.185: why the last VX_D3D_surface call said no (HAL event log): 1 no HAL/object/INVALID, 2 not local video memory, 3 pixel format,
 * 4 memory outside the frame buffer or pitch <= 0, 5 texture caps/size/pitch, 6 texture placement, 7 target format, 8 target geometry */
uint32_t vx_surface_why;
/* v10.456 (3DMark2001 SE: CreateTexture of a render target failed, D3DERR_NOTAVAILABLE; cookbook 24.8 P0): ACCEL_D3D_RTTEX (default 1): a
 * texture that is also a render target (DDSCAPS_TEXTURE | DDSCAPS_3DDEVICE), X8R8G8B8 or R5G6B5 (v10.459: and A8R8G8B8), one level, power-of-two sides up to 2048,
 * local video memory. Its rows are the texture's (width x bytes, at least 32: always a multiple of 32 for a power of two, so the target's
 * 32-byte pitch rule holds too) on a 256-byte base. It is resolved by role: a texture for sampling, the target format for drawing. */
uint32_t vx_d3d_mipcap; /* .810: vx_d3d_rttex deleted (render targets in textures always on; the VxD's bit 3 always set);  the VxD's ACCEL_D3D_RTTEX, ACCEL_D3D_MIPCAP (0 with an older VxD) */
int VX_D3D_rt_texture(const DDRAWI_DDRAWSURFACE_LCL *s) {
 uint32_t f;const DDPIXELFORMAT *pf;DWORD c;
 if(!s||!s->lpGbl)return 0;c=s->ddsCaps.dwCaps;
 if((c&(DDSCAPS_TEXTURE|DDSCAPS_3DDEVICE))!=(DDSCAPS_TEXTURE|DDSCAPS_3DDEVICE)||(c&(DDSCAPS_ZBUFFER|DDSCAPS_PRIMARYSURFACE|DDSCAPS_MIPMAP|DDSCAPS_SYSTEMMEMORY|DDSCAPS_NONLOCALVIDMEM|DDSCAPS_OVERLAY|DDSCAPS_FLIP)))return 0;
 /* .810 (review of .809, second pass #27): a cube map's face is a render target too (each face an ordinary video-memory surface): Direct3D
  * 8 was told the format can be a render target and a cube map, and CreateCubeTexture with RENDERTARGET then failed */
 pf=(s->dwFlags&DDRAWISURF_HASPIXELFORMAT)?&s->lpGbl->ddpfSurface:(shared_hal?&shared_hal->ddpf:0);
 return pf&&VX_D3D_format(pf,&f)&&(f==VX3DN_XRGB8888||f==VX3DN_RGB565||f==VX3DN_TEX_ARGB8888); /* v10.459: A8R8G8B8 (3DMark2001 SE) */
}
int VX_D3D_surface(DDRAWI_DDRAWSURFACE_LCL *s,vx3dn_surface *d) {
 DDRAWI_DDRAWSURFACE_GBL *g;uint32_t f,limit,bytes;const DDPIXELFORMAT *pf;
 vx_surface_why=1;if(!shared_hal||!s||!s->lpGbl||s->dwFlags&DDRAWISURF_INVALID)return 0;
 vx_surface_why=2;if(!(s->ddsCaps.dwCaps&DDSCAPS_VIDEOMEMORY)||s->ddsCaps.dwCaps&(DDSCAPS_NONLOCALVIDMEM|DDSCAPS_SYSTEMMEMORY|DDSCAPS_OVERLAY))return 0;
 g=s->lpGbl;pf=(s->dwFlags&DDRAWISURF_HASPIXELFORMAT)?&g->ddpfSurface:&shared_hal->ddpf;
 vx_surface_why=3;if(!VX_D3D_format(pf,&f))return 0;
 vx_surface_why=4;if(g->fpVidMem<shared_hal->vramLinear||g->lPitch<=0)return 0;
 d->offset=g->fpVidMem-shared_hal->vramLinear;d->pitch=(uint32_t)g->lPitch;d->width=g->wWidth;d->height=g->wHeight;
 limit=shared_hal->vramSize;if(limit>VX_FB_LIMIT)limit=VX_FB_LIMIT;
 if(s->ddsCaps.dwCaps&DDSCAPS_TEXTURE) {
  vx_surface_why=5;
  /* v10.199: a DXT surface's lPitch is its linear size (16.10, as XP's driver reports it); the packet gets the block-row pitch */
  if((s->ddsCaps.dwCaps&(DDSCAPS_ZBUFFER|DDSCAPS_PRIMARYSURFACE))||((s->ddsCaps.dwCaps&DDSCAPS_3DDEVICE)&&!VX_D3D_rt_texture(s))||!VX_D3D_texture_ok(f,d->width,d->height))return 0; /* v10.456: a render-target texture */
  if(VX_RAW_IS_DXT(f)){if(d->pitch<VX_D3D_texture_packed(f,d->width)*VX_D3D_texture_rows(f,d->height))return 0;d->pitch=VX_D3D_texture_pitch(f,d->width);}
  else if(d->pitch!=VX_D3D_texture_pitch(f,d->width))return 0;
  d->format=VX_D3D_texture_format(f);
  vx_surface_why=6;if(!(!(d->offset&255)&&d->offset<limit&&(VX_D3D_texture_rows(f,d->height)*d->pitch<=limit-d->offset)))return 0; /* .861 (SPD861, 64g) */
  vx_surface_why=0;return 1;
 }
 if(f==VX3DN_TEX_ARGB8888&&(s->ddsCaps.dwCaps&DDSCAPS_3DDEVICE)&&!(s->ddsCaps.dwCaps&DDSCAPS_PRIMARYSURFACE))f=VX3DN_ARGB8888; /* .852 (849I 36h): an A8R8G8B8 render target, drawn as the A8R8G8B8 target (v10.460) */
 vx_surface_why=7;if(f!=VX3DN_XRGB8888&&f!=VX3DN_RGB565&&f!=VX3DN_ARGB8888&&!VX3DN_IS_DEPTH(f))return 0;
 d->format=f;bytes=VX_D3D_format_bytes(f);
 vx_surface_why=8;
 if(!(d->width&&d->height&&d->width<=2048&&d->height<=2048&&d->pitch<=0x7FE0UL&&!(d->offset&255)&&!(d->pitch&31)&&
  d->width*bytes<=d->pitch&&d->offset<limit&&(d->height*d->pitch<=limit-d->offset)))return 0; /* .861 (SPD861, 64g) */
 if(VX3DN_CZ_FORMAT(f)&&VX3DN_CZ_END(d)>limit)return 0; /* v10.245: and its stencil plane; v10.294: and the Coarse Z storage after it; v10.295: Z16's too */
 vx_surface_why=0;return 1;
}
/* v10.456: a surface as a render target: a render-target texture in its target format (the texture's rows and base), anything else as
 * VX_D3D_surface. Returns 2 for a texture, 1 otherwise, 0 when it cannot be drawn into. */
int VX_D3D_surface_target(DDRAWI_DDRAWSURFACE_LCL *s,vx3dn_surface *d) {
 if(!VX_D3D_surface(s,d))return 0;
 if(!(s->ddsCaps.dwCaps&DDSCAPS_TEXTURE))return 1;
 if(!VX_D3D_rt_texture(s)){vx_surface_why=7;return 0;}
 d->format=d->format==VX3DN_TEX_XRGB8888?VX3DN_XRGB8888:d->format==VX3DN_TEX_ARGB8888?VX3DN_ARGB8888:d->format==VX3DN_TEX_RGB565?VX3DN_RGB565:0; /* v10.460: A8R8G8B8 drawn as the A8R8G8B8 target (the engine writes alpha) */
 vx_surface_why=8;if(!d->format||(d->pitch&31)||d->pitch>0x7FE0UL||d->width>2048||d->width*VX_D3D_format_bytes(d->format)>d->pitch)return 0; /* .900A (CRITIQUE_R17C S187, live A/B): a multiply in place of the divide (width at most 2048, bytes 1-4: no overflow) */
 vx_surface_why=0;return 2;
}
/* v10.456: before a render-target texture stops being the target (the draws into it are sent): wait until the engine has finished them and
 * have the VxD send its whole state again (texture set-up included) with the next draw, so nothing samples the texture before its pixels are
 * written; the OpenGL ICD's proven order for its render-to-texture (vxgl_state.c rtt_done). A Lock waits the same way (VXLock). */
/* v10.479 (review): the wait no longer clears rt_tex: the caller sets it once the change is made, so a change refused after the wait (a
 * bad depth handle, targets that do not fit) leaves the texture the target and still marked, and the next change waits again. Returns 0 when
 * the wait reported the device lost (the VxD's VX2D_LOST, or the call failed), 1 otherwise. */
uint32_t vx_d3d_rt_waits;
static int rt_leave(context_slot *c,const vx3dn_surface *old) {
 DWORD in[3],rc=3;if(!c->rt_tex||!old->format)return 1;vx_d3d_rt_waits++; /* 3 = VX2D_LOST */ /* .900A (CRITIQUE_R17C R10-403): a target already unbound (its texture destroyed: core.target zeroed) has no range to wait for */
 in[0]=0;in[1]=old->offset;in[2]=old->offset+old->pitch*old->height;
 if(!call(0x85500017UL,in,12,&rc,4))rc=3;
 return rc!=3;
}
/* Match the native owner's usable pool and primary geometry at binding time.
 * vramSize also includes reservations which DirectDraw cannot allocate. */
static int native_surface(const vx3dn_surface *s,const vx3dn_info *i) {
 /* .847 (REVIEW_846I 8b, 6i): a DXT texture's pitch is per block row: its rows are its block rows (it was refused in the top three
  * quarters of its own size below the end of video memory); a multiply, no division (rows and pitch each under 64K: no overflow) */
 {const uint32_t rows=s->format>=VX3DN_TEX_DXT1&&s->format<=VX3DN_TEX_DXT5?(s->height+3)/4:s->height;
  if(!s->pitch||s->offset>=i->fb_bytes||rows>0xFFFFU||s->pitch>=0x10000UL||rows*s->pitch>i->fb_bytes-s->offset)return 0;}
 if(s->offset<i->primary_bytes&&
    (VX3DN_IS_DEPTH(s->format)||s->offset||s->pitch!=i->pitch||s->width!=i->width||s->height!=i->height||
     s->format!=(i->bpp==16?VX3DN_RGB565:VX3DN_XRGB8888)))return 0;
 return 1;
}
/* v10.192: a packet the VxD refused (WinTune: the first triangle came back lost and the display froze) goes to the event log with what
 * it held: callback 7 = result | VxD fault << 8 | VxD last result << 16; a = op << 24 | texture on << 20 | texture format << 12 |
 * depth format << 4 | target format; b = texture size; c = VxD last status. Callback 8 = vertex count; target, depth, texture offsets.
 * Callback 9 = first vertex x, y, z bits; target size (w << 16 | h). Only the first 4 refusals of a process are written. */
static uint32_t refusals,refusal_pid;
/* v10.196: callback 11 = a fogged packet reached the VxD: why = fog mode register (70) | program count << 8; a, b, c = the three vertices'
 * specular (fog factor in alpha). Written for the first fogged packet of a process and again whenever a lower fog alpha turns up (8 at most). */
static uint32_t fog_pid,fog_logged,fog_min;
/* .527: what the HAL sent of a refused packet (callbacks 8-10, as v10.192 wrote them for single submits only) and the VxD's own record of
 * the refusal (vx_native3d_vxd.c bad_note, TEXDBG BC EC/ED): callback 13 = result; why = path << 24 | where (1 << 16 | the line in
 * vx_native3d_hw.c, 2 << 16 | the line in vx_native3d_vxd.c); a = index in the batch << 16 | the batch's packets; b = vertex count |
 * pre.on << 16 | bursts << 20 | geometry-only validation << 31; c = the state ranges marked the same. Callback 14 = the VxD's copy:
 * why = op and formats as callback 7's a; a = target offset; b = target size; c = texture offset. Both paths now write all of them. */
static void refusal_events(const vx3dn_packet *p,uint32_t rc) {
 DWORD in[2],o[8],v[12];int k;
 event(8,0,p->vertex_count,p->target.offset,p->depth.offset,p->tex.enable?p->tex.surface.offset:0);
 event(9,0,p->target.width<<16|(p->target.height&0xFFFF),p->pre.on?p->pre.w[0]:p->vertices[0].x,p->pre.on?p->pre.w[1]:p->vertices[0].y,p->pre.on?p->pre.w[2]:p->vertices[0].z);
 /* callback 10: pixel-program instruction count; z_enable | z_write << 1 | z_func << 4 | blend << 8 | write_mask << 12; blend src | dst << 8 |
  * alpha func << 16 | alpha ref << 24; clip right << 16 | bottom */
 event(10,0,p->shader.count,(p->z_enable&1)|(p->z_write&1)<<1|(p->z_func&15)<<4|(p->blend&1)<<8|(p->write_mask&15)<<12,
  (p->raster.blend_src&255)|(p->raster.blend_dst&255)<<8|(p->raster.alpha_func&255)<<16|(p->raster.alpha_ref&255)<<24,(uint32_t)p->clip.right<<16|((uint32_t)p->clip.bottom&0xFFFF));
 if((rc&0x7F)!=VX3DN_BAD_PACKET)return; /* 13 and 14 only for a packet the VxD refused */
 for(k=0;k<2;k++){in[0]=0xBC;in[1]=0xEC+k;memset(o,0,sizeof(o));if(!call(VX_IOCTL_3DN_TEXDBG,in,8,o,32)||(o[0]&0xFF)!=0xBC)return;memcpy(v+6*k,o+2,24);}
 event(13,rc,v[1],v[2]<<16|(v[3]&0xFFFF),v[5],v[6]);
 event(14,0,v[4],v[7],v[8],v[9]);
}
static void fog_event(const vx3dn_packet *p) {
 uint32_t k,lo=255;
 if(!p->fog.enable||p->op!=VX3DN_DRAW)return;
 if(fog_pid!=GetCurrentProcessId()){fog_pid=GetCurrentProcessId();fog_logged=0;fog_min=256;}
 for(k=0;k<3&&k<p->vertex_count;k++)if((p->shader.spec[k]>>24)<lo)lo=p->shader.spec[k]>>24;
 if(fog_logged>=8||lo>=fog_min)return;
 fog_min=lo;fog_logged++;
 event(11,0,(p->fog.r[0]&255)|p->shader.count<<8,p->shader.spec[0],p->shader.spec[1],p->shader.spec[2]);
}
/* v10.217: the distinct draw states the HAL sent (first 32, kept across processes in the shared DLL): run an application, then VXDX7
 * --draws prints them. Record = 40 words: hash, packets, triangles, process; op, prim, target format, depth format; tex enable, format,
 * size (w << 16 | h), filter | address_u << 8 | address_v << 16; z enable | write << 4 | func << 8, blend | src << 8 | dst << 16,
 * alpha func | ref << 8, write mask | dither << 4 | stencil << 8; fog enable | 70 << 8, shader count, kflags, units | layout << 8 | ps << 16;
 * the first vertex's colour, specular, u, v, x, y, z, rhw; diffuse min (per channel, AARRGGBB), diffuse max, specular max; program words
 * 0..7. */
#define DRAWREC 32
static uint32_t draw_rec[DRAWREC][40],draw_recs;
/* v10.321: the records are kept only while capture is on: ACCEL_D3D_LOG = 1, or from the first VX_D3D_QueryDraws call of any process (VXDX7
 * --draws, VXDISCO) until the display driver is reloaded. Off, a packet costs no signature, hash or colour scan. */
static volatile uint32_t draw_capture;
/* v10.236: the triangles in a draw packet (a strip run of n vertices holds n - 2) */
static uint32_t packet_triangles(const vx3dn_packet *p) {
 uint32_t k,t=0;
 if(p->op!=VX3DN_DRAW||p->ext.prim)return 0; /* .882 (CRITIQUE_R12_880B R10-179): lines and points (ext.prim) and clears are no triangles (VXD3DMON's rate read them as such) */
 if(p->cb!=sizeof(*p)||!p->bursts.n||p->bursts.n>VX3DN_MAX_BURSTS)return DIV3_869(p->vertex_count); /* .885 (S97; T887 noise, kept: .888) */
 for(k=0;k<p->bursts.n;k++){uint32_t c=p->bursts.b[k]&0xFFFFUL,tp=p->bursts.b[k]>>16;t+=tp==VX3DN_TOPO_STRIP?(c>=2?c-2:0):DIV3_869(c);} /* v10.470: an indexed run counts indices; .885 (S97): /3 by DIV3_869 (c < 65,536) */
 return t;
}
static void draw_record(const vx3dn_packet *p) {
 uint32_t h=2166136261UL,k,*r=0,v;
 uint32_t sig[24];
 sig[0]=p->op;sig[1]=p->ext.prim;sig[2]=p->target.format;sig[3]=p->depth.format;sig[4]=p->tex.enable;sig[5]=p->tex.surface.format;
 sig[6]=p->tex.surface.width<<16|(p->tex.surface.height&0xFFFF);sig[7]=p->tex.filter|p->tex.address_u<<8|p->tex.address_v<<16;
 sig[8]=p->z_enable|p->z_write<<4|p->z_func<<8;sig[9]=p->blend|p->raster.blend_src<<8|p->raster.blend_dst<<16;sig[10]=p->raster.alpha_func|p->raster.alpha_ref<<8;
 sig[11]=p->write_mask|p->ext.dither<<4|p->ext.stencil<<8;sig[12]=p->fog.enable|(p->fog.r[0]&255)<<8;sig[13]=p->shader.count;sig[14]=p->shader.kflags;
 sig[15]=p->stages.units|p->stages.layout<<8|p->stages.ps<<16;
 for(k=0;k<8;k++)sig[16+k]=p->shader.words[k];
 for(k=0;k<24;k++){h^=sig[k];h*=16777619UL;}
 for(k=0;k<draw_recs;k++)if(draw_rec[k][0]==h){r=draw_rec[k];break;}
 if(!r){if(draw_recs>=DRAWREC)return;r=draw_rec[draw_recs++];memset(r,0,40*4);r[0]=h;r[3]=GetCurrentProcessId();
  for(k=0;k<12;k++)r[4+k]=sig[k];r[16]=sig[12];r[17]=sig[13];r[18]=sig[14];r[19]=sig[15];
  if(p->vertex_count){const vx3dn_vertex *a=&p->vertices[0];r[20]=a->color;r[21]=p->shader.spec[0];r[22]=p->tex.uv[0][0];r[23]=p->tex.uv[0][1];r[24]=a->x;r[25]=a->y;r[26]=a->z;r[27]=a->rhw;}
  r[28]=0xFFFFFFFFUL;for(k=0;k<8;k++)r[32+k]=sig[16+k];}
 r[1]++;r[2]+=p->op==VX3DN_DRAW?packet_triangles(p):0;
 if(r[1]>8)return; /* v10.222: the colour range from a state's first 64 packets (the scan cost a twentieth of the HAL's time); v10.236: 8 (192-vertex packets) */
 for(v=0;v<p->vertex_count&&v<VX3DN_MAX_VERTICES;v++){uint32_t c=p->vertices[v].color,s=p->shader.spec[v],sh; /* .737 (review audit #37): an indexed packet's vertex_count may pass the 192 the arrays hold */
  for(sh=0;sh<32;sh+=8){uint32_t m=0xFFUL<<sh;if((c&m)<(r[28]&m))r[28]=(r[28]&~m)|(c&m);if((c&m)>(r[29]&m))r[29]=(r[29]&~m)|(c&m);if((s&m)>(r[30]&m))r[30]=(r[30]&~m)|(s&m);}}
 
}
DWORD WINAPI VX_D3D_QueryDraws(DWORD *out,DWORD n) {
 DWORD k,m,reset=n&0x80000000UL,off=n&0x40000000UL;n&=0x3FFFFFFFUL;if(!out||n<1)return 0;
 draw_capture=!off; /* v10.321: a reader turns capture on; n | 0x40000000 turns it off after this read */
 if(!cb_enter())return 0;
 m=draw_recs;if(1+m*40>n)m=(n-1)/40;out[0]=draw_recs;for(k=0;k<m*40;k++)out[1+k]=((uint32_t*)draw_rec)[k];
 if(reset){draw_recs=0;memset(draw_rec,0,sizeof(draw_rec));}
 cb_leave();return 1+m*40;
}
/* v10.218: VX3DN_BUSY means the VxD sent nothing to the engine (the 3D or 2D side was running, or the sequencer was not in a drawable
 * state), so the same packet is sent again after a short wait, for up to 500 ms (600 attempts). It went back to the core, which marks the context lost
 * when an earlier packet of the same DrawPrimitives2 call has been drawn: one busy moment lost the device for good. Callback 12 = a packet
 * that had to wait: why = attempts, a = milliseconds, b = the final result, c = the VxD's result for the first refusal (busy reason, vx_native3d_vxd.c);
 * the first 4 of a process are logged. A wait that runs out is not repeated until a packet goes through. */
static uint32_t busy_pid,busy_logged,busy_stuck;
/* .851 (REVIEW_850B 38s): busy_stuck is the tick (| 1) the verdict was earned; it holds 500 ms, the time it was earned in (one program's
 * stall gave every other context no retries until some send succeeded) */
#define BUSY_STUCK() (busy_stuck&&GetTickCount()-busy_stuck<500UL)
/* .522 (board, GTA3 .521 with the RTC sampler: 23% of the render thread's VxD time in calls other than draw submits; one of them every
 * DrawPrimitives2 call, VX_IOCTL_3DN_INFO, only to see the VxD ready and the mode generation unchanged): ACCEL_D3D_INFOCACHE (default 1,
 * the VxD's feature word bit 17; VX_D3D_Switch 11 until .530): the answer kept and used again while it said ready, for the context's generation, and
 * is under 100 ms old; asked again after any refused submit (not busy, not recovered), at a HAL rebuild (a mode change) and otherwise
 * every 100 ms. The VxD still checks every packet's generation and readiness (vx3dn_validate: STALE, LOST), and a refused packet marks
 * the context lost as before (vx_d3d_submit_result), so a change between two answers loses at most the call it happens in.
 * ic_stat: [0] answers used again, [1] VxD calls made. */
uint32_t vx_d3d_infocache=1,ic_stat[2];static vx3dn_info ic_info;static uint32_t ic_ok,ic_t;
static void ic_drop(void) {ic_ok=0;}
/* v10.220: where the time goes (TSC cycles / 256; shared DLL data): [0] DrawPrimitives2 calls, [1] cycles in them, [2] packet submissions,
 * [3] cycles in the submit IOCTLs, [4] triangles in draw packets. VX_D3D_QueryProfile(out, n): n | 0x80000000 also clears. */
unsigned long VX_hal_tsc(void);
#pragma aux VX_hal_tsc = 0x0F 0x31 value [eax] modify exact [eax edx];
static uint32_t hal_prof[8];
#include "vx_lat.h"
/* v10.321: distributions (shared DLL data, every process): [0] a DrawPrimitives2 call, [1] a submit IOCTL (TSC cycles), [2] the busy
 * retries of a submit that had to wait (attempts, not cycles). VX_D3D_QueryLatency(out, n): six words each (samples, p50, p95, p99, max,
 * sum / 256), n | 0x80000000 also clears. */
static vx_lat hal_lat[3];
/* v10.329: the HAL's profile only after a tool asked for one (a query that clears: VXDISCO, VXDX7), shared DLL data; off it reads no TSC */
static volatile uint32_t hal_prof_on;
static uint32_t HPT(void) {return hal_prof_on?VX_hal_tsc()|1UL:0UL;}
/* .851 (REVIEW_850B 38s, Ch4 1.8): the time since t0, 0 when t0 was taken with the profile off (hal_prof_on read once: a profile turned on
 * between the two reads gave a whole TSC value as the time) */
#define HPT_D(t0) ((t0)?VX_hal_tsc()-(t0):0UL)
#define HLAT(l,v) do{if(hal_prof_on)vx_lat_add(l,v);}while(0)
DWORD WINAPI VX_D3D_QueryLatency(DWORD *out,DWORD n) {
 DWORD k,i,reset=n&0x80000000UL,stop=n&0x40000000UL;n&=0x3FFFFFFFUL;if(!out||n<18)return 0;if(stop)hal_prof_on=0;else if(reset)hal_prof_on=1; /* v10.367 (audit): n | 0x40000000 turns the profile off (it stayed on after the first clearing query) */
 for(k=0;k<3;k++)vx_lat_out(&hal_lat[k],(uint32_t*)out+k*6);
 if(reset)for(k=0;k<3;k++){hal_lat[k].n=hal_lat[k].sum=hal_lat[k].max=0;for(i=0;i<VX_LAT_B;i++)hal_lat[k].h[i]=0;}
 return 18;
}
DWORD WINAPI VX_D3D_QueryProfile(DWORD *out,DWORD n) {
 DWORD k,reset=n&0x80000000UL,stop=n&0x40000000UL;n&=0x3FFFFFFFUL;if(!out||!n)return 0;if(stop)hal_prof_on=0;else if(reset)hal_prof_on=1;if(n>8)n=8; /* v10.367 */
 for(k=0;k<n;k++)out[k]=hal_prof[k];
 if(reset)for(k=0;k<8;k++)hal_prof[k]=0;
 return n;
}
static uint32_t submit_one(const vx3dn_packet *p);
/* v10.368 (audit N9): the first retry of a busy answer waits in ring 0 (VX_IOCTL_2D_ACCESS action 0: the asynchronous blit and the draw in
 * flight are finished there) instead of giving up the time slice; later ones as before (Sleep 0 seven times, then Sleep 1 a try) */
#ifndef VX_IOCTL_2D_ACCESS
#define VX_IOCTL_2D_ACCESS 0x85500017UL
#endif
uint32_t vx_d3d_busy_waits;
/* v10.387 (board, GTA3 v10.386: a frame spent 855 ms in 31 DrawPrimitives2 calls, about 28 ms a call): the slow calls. While a
 * DrawPrimitives2 call runs, its VxD calls' time, the busy answers it retried, their time and why the VxD said busy (VX3DN_info
 * last_result at the first) are summed; a call of 10 ms or more is kept (the 8 longest, VX_D3D_QuerySlow). TSC cycles / 256. */
static uint32_t sl_on,sl_ioctl,sl_tries,sl_busy_t,sl_why,sl_calls,sl_sleeps;
static volatile uint32_t sl_worst[8][8],sl_count,sl_total;
static volatile uint32_t sl_ops[8][6]; /* v10.390: each kept call's 3 longest opcodes: op | count << 8, TSC / 256 */
/* v10.414: where a slow call's submit time went (the VxD stamps each submit's entry and exit, TSC and the thread's run time): [0] before the
 * VxD's entry, [1] inside, [2] after its exit, TSC / 256; [3] the thread's run time inside (ms); [4] between one submit's exit and the next's
 * entry in the same call (TSC / 256) and [5] the thread's run time then (ms); [6] the longest single before-entry, [7] after-exit */
static uint32_t sl_io[8],sl_px,sl_pxe,sl_pv;static volatile uint32_t sl_iow[8][8];
static void sl_io_add(uint32_t s0,uint32_t s1,const uint32_t *o) { /* o: entry TSC, exit TSC, run ms at entry, at exit (0: an older VxD) */
 uint32_t a,b,c;if(!sl_on||!o[0]||!o[1])return;
 a=(o[0]-s0)>>8;b=(o[1]-o[0])>>8;c=(s1-o[1])>>8;sl_io[0]+=a;sl_io[1]+=b;sl_io[2]+=c;sl_io[3]+=o[3]-o[2];
 if(sl_pv){sl_io[4]+=(o[0]-sl_px)>>8;sl_io[5]+=o[2]-sl_pxe;}
 if(a>sl_io[6])sl_io[6]=a;if(c>sl_io[7])sl_io[7]=c;sl_px=o[1];sl_pxe=o[3];sl_pv=1;
}
DWORD WINAPI VX_D3D_QuerySlowIo(DWORD *out,DWORD n) { /* v10.414: [0..63] sl_io of each call VX_D3D_QuerySlow keeps, in its order */
 DWORD k,j;if(!out||(n&0x7FFFFFFFUL)<64)return 0;for(k=0;k<8;k++)for(j=0;j<8;j++)out[k*8+j]=sl_iow[k][j];
 if(n&0x80000000UL)for(k=0;k<8;k++)for(j=0;j<8;j++)sl_iow[k][j]=0;
 return 64;
}
/* .743: CPUID leaf 1's EAX (family, model, stepping) and leaf 0's EBX (the vendor's first four letters) */
static DWORD hal_cpu1(void);
#pragma aux hal_cpu1 = 0xB8 0x01 0x00 0x00 0x00 0x0F 0xA2 value [eax] modify exact [eax ebx ecx edx];
static DWORD hal_cpu0(void);
#pragma aux hal_cpu0 = 0x33 0xC0 0x0F 0xA2 0x8B 0xC3 value [eax] modify exact [eax ebx ecx edx];
static uint32_t hal_clock(void);
/* v10.431: DrawPrimitives2's time in exclusive phases (vx_d3d_core.h VX_PH_*), on while a tool asked for it (VX_D3D_QueryPhases with
 * n | 0x80000000 clears and turns it on, n | 0x40000000 turns it off; off, nothing is read). Per phase: the sum, the switches into it, the
 * calls that spent time in it, the most one call spent there and those calls by their time in it (under 10, 10-50, 50-100, 100-500,
 * 500-1000, 1000+ microseconds); per call: the calls by their whole time with their time and the thread's run time (ms, the VxD's
 * _GetThreadExecTime read at the call's start and end, charged to VX_PH_PROF); the submit calls' time inside the VxD and the thread's run
 * time there; the bad-vertex checks by reason. Shared DLL data, under the callback lock. */
static volatile uint32_t ph_on;
static uint32_t ph_sum[VX_PH_N],ph_cnt[VX_PH_N],ph_max[VX_PH_N],ph_calls[VX_PH_N],ph_h[VX_PH_N][6];
static uint32_t ph_rt,ph_rt_n,ph_rt_last; /* .861 (REVIEW_860B 63f): with the phases on, the time from each DrawPrimitives2's return to the next one's entry (the runtime's and the program's), cycles / 256, and the gaps counted (phase 0's word 10 and phase 1's) */
static uint32_t pc_n,pc_h[6],pc_wall[6],pc_run[6],pc_runok[6],pv_n,pv_in,pv_run;
DWORD VX_dd_cpms(void);
static uint32_t ph_bucket(uint32_t cyc,uint32_t cpus) {uint32_t us=cyc/cpus;return us<10?0:us<50?1:us<100?2:us<500?3:us<1000?4:5;}
/* .525: with the run time, the VMM's page faults and page-ins (TEXDBG BD 81 [4], [5]; 0 from an older VxD): per bucket of the calls' whole
 * time (pc_pf, pc_pi), and the sampled calls of 10 ms or more apart (pc_sl: [0] calls, [1] their ms, [2] ms the thread ran, [3] page
 * faults, [4] page-ins): were the long calls waiting on the disk? */
static uint32_t ph_pf[2],pc_pf[6],pc_pi[6],pc_sl[5];
static uint32_t ph_run_ms(int at) {DWORD in[2],o[8];in[0]=0xBD;in[1]=0x81;o[0]=0;o[2]=0;o[4]=0;o[5]=0;if(!call(VX_IOCTL_3DN_TEXDBG,in,8,o,32)||o[0]!=0xBD)return 0xFFFFFFFFUL;
 if(at)ph_pf[0]=o[4]-ph_pf[0],ph_pf[1]=o[5]-ph_pf[1];else ph_pf[0]=o[4],ph_pf[1]=o[5];return o[2];}
static void ph_vxd(const uint32_t *o) {if(vx_d3d_phclock&&o[0]&&o[1]){pv_n++;pv_in+=(o[1]-o[0]+128)>>8;if(o[3]>=o[2])pv_run+=o[3]-o[2];}} /* entry TSC, exit TSC, run ms at entry, at exit */
static void ph_account(uint32_t run0,uint32_t run1) {
 uint32_t cpus=VX_dd_cpms()/1000UL,k,wall=0,b;if(!cpus)cpus=1000;
 for(k=0;k<VX_PH_N;k++){uint32_t d=vx_d3d_ph_call[k];wall+=d;ph_cnt[k]+=vx_d3d_ph_cnt[k];vx_d3d_ph_cnt[k]=0;
  if(d){ph_sum[k]+=(d+128)>>8;ph_calls[k]++;if((d>>8)>ph_max[k])ph_max[k]=d>>8;ph_h[k][ph_bucket(d,cpus)]++;}}
 b=ph_bucket(wall,cpus);pc_n++;pc_h[b]++;pc_wall[b]+=(wall+128)>>8;
 if(run0!=0xFFFFFFFFUL&&run1!=0xFFFFFFFFUL&&run1>=run0){pc_run[b]+=run1-run0;pc_runok[b]++;pc_pf[b]+=ph_pf[0];pc_pi[b]+=ph_pf[1]; /* .525 */
  if(wall/cpus>=10000UL){pc_sl[0]++;pc_sl[1]+=wall/cpus/1000UL;pc_sl[2]+=run1-run0;pc_sl[3]+=ph_pf[0];pc_sl[4]+=ph_pf[1];}}
}
/* .527: ids 0 (VRECIPE), 1 (FASTMATCH), 2 (FASTVV) and 6 (PFVV2) removed: they answer 0xFFFFFFFF as unknown ids. .528: 15 ACCEL_D3D_TEXRUNS. */
/* .533: VX_D3D_Switch (v10.446-.532: the HAL's switches for an A/B inside one run) removed: no switch is left; a feature under test
 * brings its own back */
/* .720: VXTLP 6Q's test switches in its own process (vx_d3d_test_set, vx_d3d_core.c) */
/* .736: what a crashed program may leave behind, for VXCRASH (the crash write-up of .733): out[0] the lock's holder token, [1] its process,
 * [2] its thread, [3] ms held (0 free), [4] refusals, [5] takeovers, [6] the held draws' process (0 none), [7-9] Destroy, DestroyAll and
 * DestroyDDLocal calls, [10-12] destroys queued, done from the queue, refused (queue full), [13] contexts and tables reclaimed, [14] live
 * contexts, [15] live surface tables, [16-18] exclusive-mode enters, leaves, leftovers given back, [19-20] the last enter's and leave's
 * process, [21] the display start's owner (flip_pid), [22] (.885) disables the VxD refused, [23] the exclusive owner now, [24-26] (.885)
 * Blts answered SURFACELOST for a lost texture, WASSTILLDRAWING for DONOTWAIT (Locks too), NOTEARING copies started in the blank. Returns the words written. */
DWORD WINAPI VX_D3D_CrashStats(DWORD *out,DWORD n) {
 extern DWORD vx_dd_excl[3],vx_dd_excl_pid[2],vx_dd_excl_ref,VX_DD_flip_pid(void),VX_DD_excl_owner(void),vx_dd_blt_ans[3];extern uint32_t vx_d3d_destroys[3],vx_d3d_dq[4];DWORD w[27],k,c=0,t=0;LONG o=callback_owner;
 if(!out)return 0;
 for(k=0;k<CONTEXTS;k++)if(contexts[k].handle)c++;for(k=0;k<TABLES;k++)if(tables[k].local)t++;
 w[0]=(DWORD)o;w[1]=o?(DWORD)cb_hpid:0;w[2]=o?(DWORD)cb_htid:0;w[3]=o?GetTickCount()-(DWORD)cb_hsince:0;w[4]=cb_refusals;w[5]=cb_takeovers;w[6]=vx_d3d_held()?hold_pid:0;
 w[7]=vx_d3d_destroys[0];w[8]=vx_d3d_destroys[1];w[9]=vx_d3d_destroys[2];w[10]=vx_d3d_dq[0];w[11]=vx_d3d_dq[1];w[12]=vx_d3d_dq[2];w[13]=reclaimed;w[14]=c;w[15]=t;
 w[16]=vx_dd_excl[0];w[17]=vx_dd_excl[1];w[18]=vx_dd_excl[2];w[19]=vx_dd_excl_pid[0];w[20]=vx_dd_excl_pid[1];w[21]=VX_DD_flip_pid();
 w[22]=vx_dd_excl_ref;w[23]=VX_DD_excl_owner(); /* .885 (R10-209): disables the VxD refused, the exclusive owner now */
 w[24]=vx_dd_blt_ans[0];w[25]=vx_dd_blt_ans[1];w[26]=vx_dd_blt_ans[2]; /* .885 (R10-221) */
 for(k=0;k<n&&k<27;k++)out[k]=w[k];return k;
}
/* .736: VX_D3D_TestSet 0x100 makes the calling process token 1 (its entry in the token table cleared: as a process the DLL never attached in),
 * for VXCRASH case d (a token-1 holder that dies holding the lock); only that process, until it ends */
DWORD WINAPI VX_D3D_TestSet(DWORD id,DWORD v) {extern uint32_t vx_d3d_test_set(uint32_t,uint32_t);
 if(id>=0x101&&id<=0x103){extern DWORD VX_DD_test_dev(DWORD);return VX_DD_test_dev(id);} /* .885 (VXDDFIX 11) */
 if(id==0x104){extern DWORD VX_DD_pal_slots(void);return VX_DD_pal_slots();} /* .885 (VXDDPAL, U103) */
 if(id==0x100){LONG me=(LONG)GetCurrentProcessId(),k;DWORD n=0;InterlockedExchange(&cb_tok_t,0); /* .862 (67t) */for(k=0;k<TOKENS;k++)if(tok_pid[k]==me){tok_val[k]=0;tok_pid[k]=0;n++;}return n;}
 /* .851 (the owner on REVIEW_850B): id 5, revive's per-process switch, gone: revive is on for every program (a feature still being worked on) */
 /* .853 (REVIEW_852A 42b, VXBLKF): 0x200 + stage*3 + k reads the live filter state (MAGFILTER, MINFILTER, MIPFILTER: k 0-2) of the calling
  * process's one context, as the core holds it (0xFFFFFFFF: none, or more than one) */
 if(id>=0x220&&id<=0x227){const DWORD me=GetCurrentProcessId();int j,f=-1;const context_slot *q;(void)v; /* .855 (51a, VXALTTAB v1.9): the calling process's one context's depth (220) or target (221) key */
  for(j=0;j<CONTEXTS;j++)if(contexts[j].handle&&contexts[j].owner==me){if(f>=0)return 0xFFFFFFFFUL;f=j;}
  if(f<0)return 0xFFFFFFFFUL;q=&contexts[f];
  /* .858 (REVIEW_857B 56d a, VXALTTAB v2.1): 222 the depth's offset, 223 the target's (FFFFFFFF unbound), 224 bit 0 a target kept aside, bit 1 a depth, bit 2 lost; 225 / 226 the kept target / depth objects; 227 the generation */
  switch(id){case 0x220:return q->depth_key;case 0x221:return q->target_key;case 0x222:return q->core.depth.format?q->core.depth.offset:0xFFFFFFFFUL;case 0x223:return q->core.target.format?q->core.target.offset:0xFFFFFFFFUL;
   case 0x224:return (q->kept_tk?1UL:0UL)|(q->kept_zk?2UL:0UL)|(q->core.lost?4UL:0UL);case 0x225:return q->kept_tk;case 0x226:return q->kept_zk;default:return q->core.generation;}}
 if(id>=0x200&&id<0x218){const DWORD me=GetCurrentProcessId(),i=id-0x200;int j,f=-1;(void)v;
  for(j=0;j<CONTEXTS;j++)if(contexts[j].handle&&contexts[j].owner==me){if(f>=0)return 0xFFFFFFFFUL;f=j;}
  return f<0?0xFFFFFFFFUL:contexts[f].core.state.tss[i/3][16+i%3];}
 return vx_d3d_test_set(id,v);}
/* .832: the vertex shaders' four-vertex SSE kernel on (1) or off (0), for VXDX8's A/B (19s); 2 or more only reads. The previous value. */
DWORD WINAPI VX_D3D_VsQuad(DWORD on) {extern uint32_t vx_vs_quad_on;const DWORD o=vx_vs_quad_on;if(on<2)vx_vs_quad_on=on;return o;}
extern uint32_t vx_d3d_soft_lost,vx_d3d_soft_drops;static uint32_t d8_soft_calls; /* .837 (A2): defined with d8_soft below; read here */
DWORD WINAPI VX_D3D_QueryPhases(DWORD *out,DWORD n) {
 DWORD k,i,reset=n&0x80000000UL,stop=n&0x40000000UL,w[964],nret; /* .858: 1026 words, 1018-1025 written straight to out (the first DrawPrimitives2 after a binding was kept aside, and the first that failed, 55d, 56d: w[] stays under one page, the stack guard). .857: 1018 words (1017: CR0 at the last slow verdict, 54a). .856: 1017 words (964-1016: 52c's control words, 52f's constants). .853: 944 unbinds the offset guard refused, 945 revives by the bound object; 946 mip chains looked up for a draw from their block (moved levels), 947 levels copied into such a block; 948-950 colour-keyed draws skipped (the key not possible): [948] the format (DXT, bump), [949] the stages' program, [950] other; 951 FPU checks whose slow first timing a later round cleared */ /* .850: 924-941 the tombstones (33c); .844: 908-923, the L4 speed items' counters (below) */ /* .843: 796-803 vx_d3d_rw, 804 the history's count, 812-907 its 16 events (6 words) */ /* .839: 789-792; .840: 793-795 */ /* .837: 785 programs whose unread texture units were dropped (E T1), 786-787 lists and triangles sent for the engine's cull, 788 the cull switch; 783-784 (DirectX 8 calls through a give-up) */ /* .836: 758-782 (set-up rebuilds) */ /* .829: 749-757 (vertex shaders) */ /* .819: 710-716; .820: 717-720 (.821: 0, B7's counts deleted); .821: 721-722; .823: 723-748 */ /* .810: 646-655; .811: 656-659; .813: 660-671; .814: 672-692; .815: 693-709 */extern DWORD vx_lock_result[4];extern DWORD vx_flip_seen[7];extern DWORD vx_init_seen[3];
 /* .572: bit 29 (the test switch of .555-.557, .559-.563 and .567-.569) does nothing: no switch is left; word 343 reads 0. 350-355: the culled pass-through's counters (vx_d3d_core.c vx_d3d_cp) */
 n&=0x00FFFFFFUL;if(!out||!n)return 0; /* .561: the count is the low 24 bits (.559-.560 kept flag bits 24-27 in it: a count of 1 with bit 24 set was answered with every word, over the caller's one-word buffer) */
 w[0]=0x431;w[1]=VX_dd_cpms()/1000UL;w[2]=pc_n;w[270]=vx_d3d_tnl;for(k=0;k<18;k++)w[271+k]=vx_d3d_tlp[k];w[289]=0; /* .534: the T&L probe (vx_d3d_core.c) */{extern uint32_t vx_d3d_tn[12];for(k=0;k<12;k++)w[290+k]=vx_d3d_tn[k];} /* .536: the driver's T&L (vx_d3d_tnl.inc) */
 for(k=0;k<6;k++){w[3+k]=pc_h[k];w[9+k]=pc_wall[k];w[15+k]=pc_run[k];w[21+k]=pc_runok[k];}
 for(k=0;k<4;k++)w[27+k]=vx_d3d_bad_why[k];
 w[31]=pv_n;w[32]=pv_in;w[33]=pv_run;
 for(k=0;k<VX_PH_N;k++){DWORD *q=w+34+k*11;q[0]=ph_sum[k];q[1]=ph_cnt[k];q[2]=ph_calls[k];q[3]=ph_max[k];for(i=0;i<6;i++)q[4+i]=ph_h[k][i];q[10]=k==0?ph_rt:k==1?ph_rt_n:0;}
 for(k=0;k<4;k++)w[144+k]=vx_lock_result[k]; /* v10.432 */
 for(k=0;k<24;k++)w[148+k]=vx_d3d_geo[k]; /* v10.440: the geometry counters (vx_d3d_core.c) */
 w[172]=vx_d3d_pre_stat[0];w[173]=vx_d3d_pre_stat[1];w[174]=vx_d3d_prepack;w[175]=0; /* .524: PAIRLIST removed */ /* v10.441; v10.442: bit 1 ACCEL_D3D_PAIRLIST, the pairs kept in the list */
 w[176]=vv_fast_n;w[177]=vx_d3d_tr[0];w[178]=vx_d3d_tr[1]; /* .528: 177 texture runs added, 178 template changes with other state different (a new packet); .527: 176 vertices passed by the indexed path's one-test check (vv_good) */w[179]=vx_d3d_ix[0]; /* v10.470: 179 the triangles in indexed packets */ /* v10.449: 176-177 and bit 0 were ACCEL_D3D_QDIRECT's (removed) */ /* v10.443: batches built in the queue slot, bytes copied into the queue / 16 */
 for(k=0;k<20;k++)w[180+k]=vx_d3d_ft[k]; /* v10.444: the fast path's parts, sampled */
 for(k=0;k<12;k++)w[200+k]=vx_d3d_ft[20+k]; /* v10.453: the token loop around it (vx_d3d_ft[20..31]) */
 for(k=0;k<8;k++)w[212+k]=vx_d3d_tprof[k]; /* v10.462: a template build's parts */
 for(k=0;k<16;k++)w[220+k]=vx_d3d_tk[k]; /* v10.473: the triangles by draw command and path (vx_d3d_core.c) */
 {extern uint32_t vx_d3d_px[6],vx_d3d_ixpass;for(k=0;k<6;k++)w[236+k]=vx_d3d_px[k];w[242]=vx_d3d_rhw0_prims;w[243]=vx_d3d_ixpass;} /* .531: 242 the primitives drawn with rhw 1 (all their vertices rhw 0); .529: 242 (HWCULL) 0 */ /* .515: the pass-through's counts, ACCEL_D3D_HWCULL, ACCEL_D3D_IXPASS */
 {w[244]=vx_d3d_infocache;w[245]=vx_d3d_delta;w[246]=ic_stat[0];w[247]=ic_stat[1];w[248]=vx_d3d_dl[0]; /* .524: 245 ACCEL_D3D_DELTA, 248 packets marked (were IXPF's) */ w[249]=w[250]=0; /* .848: the 8-word form's (deleted) */w[251]=vx_d3d_dl[1];w[252]=vx_d3d_dl[2]; /* .847 (REVIEW_846I 8f): read before the reset */if(reset){ic_stat[0]=ic_stat[1]=0;vx_d3d_dl[0]=vx_d3d_dl[1]=vx_d3d_dl[2]=0;}} /* .522 */
 /* .524: 251 ranges marked the same, 252 packets with every range the same (read above, before the reset) */
 for(k=0;k<6;k++){w[253+k]=pc_pf[k];w[259+k]=pc_pi[k];}for(k=0;k<5;k++)w[265+k]=pc_sl[k]; /* .525: page faults, page-ins by call time (the sampled calls); 265-269 the sampled calls of 10 ms+: count, ms, ms ran, faults, page-ins */
 {extern uint32_t vx_d3d_sse2,vx_d3d_vxs[4];w[302]=vx_d3d_sse2;for(k=0;k<4;k++)w[303+k]=vx_d3d_vxs[k];} /* .545: 302 SSE2 on, 303-306 the pass-through's span kernels */
 {extern uint32_t vx_d3d_off[4];for(k=0;k<4;k++)w[307+k]=vx_d3d_off[k];} /* .546: 307 off-screen triangles dropped early, 308 indexed-loop stops, 309 tokens proven inside at once, 310 not */ {extern uint32_t vx_d3d_vxs_skip;w[311]=vx_d3d_vxs_skip;} /* .547: spans not checked again inside a proven range */
 {extern uint32_t vx_d3d_vvq,vx_d3d_px_back,vx_d3d_tn_snap[2];w[312]=vx_d3d_vvq;w[313]=vx_d3d_px_back;w[314]=vx_d3d_tn_snap[0];w[315]=vx_d3d_tn_snap[1];} /* .548 */
 for(k=0;k<6;k++)w[316+k]=vx_d3d_hold_stat[k];for(k=0;k<8;k++)w[322+k]=hold_why[k];w[330]=vx_d3d_hold_on;w[331]=vx_d3d_held(); /* .550: 316-321 the held queue (vx_d3d_core.c), 322-329 the sends' causes (VX_D3D_hold_sync), 330 ACCEL_D3D_HOLD, 331 packets held now */
 {extern uint32_t vx_d3d_ep[4];for(k=0;k<4;k++)w[332+k]=vx_d3d_ep[k];} /* .552: 332-335 the answers kept for a state (vx_d3d_core.c, ep): composes done, used again; support answers worked out, used again. A caller that asks for 332 words gets the 332 it knows */
 {extern uint32_t vx_d3d_ixs[4],vx_d3d_fan[3];for(k=0;k<4;k++)w[336+k]=vx_d3d_ixs[k];for(k=0;k<3;k++)w[340+k]=vx_d3d_fan[k];{extern uint32_t vx_d3d_cp[6];w[354]=vx_d3d_cp[4];w[355]=vx_d3d_cp[5]; /* .568: 354-355 runs filtered whose span holds a failing vertex, runs a failing vertex ended */w[343]=0;w[350]=vx_d3d_cp[0];w[351]=vx_d3d_cp[1];w[352]=vx_d3d_cp[2];w[353]=vx_d3d_cp[3];}} /* .555: 336-339 indexed strips as lists (strips, their triangles, strips by the old path, triangles with an index twice left out), 340-342 fans (passed through, their triangles, by the loop), 343 the switch */
 {extern uint32_t vx_d3d_tokrun[2];w[344]=vx_d3d_tokrun[0];w[345]=vx_d3d_tokrun[1];} /* .556: 344-345 proven tokens taken as one run, their triangles */
 {extern uint32_t vx_d3d_ref[4];for(k=0;k<4;k++)w[346+k]=vx_d3d_ref[k];} /* .557: 346-349 runs drawn by the vertices they use, their triangles, vertices, runs ended by a failing vertex */
 for(k=0;k<7;k++)w[356+k]=vx_flip_seen[k]; /* .575: 356-361 the Flip callback's requests (vx_ddraw.c vx_flip_seen: VXFLIPF); .576: 362 refused */
 for(k=0;k<3;k++)w[363+k]=vx_init_seen[k]; /* .581: 363-365 DriverInit (vx_ddraw.c vx_init_seen: VXREG) */
 {extern uint32_t vx_d3d_bad_rec[18];for(k=0;k<18;k++)w[366+k]=vx_d3d_bad_rec[k];} /* .641: 366-383 who made the primitives left out for a bad vertex (vx_d3d_core.c) */
 {for(k=472;k<=500;k++)w[k]=0;{extern volatile uint32_t vx_d3d_bd[16];for(k=0;k<16;k++)w[472+k]=vx_d3d_bd[k];{extern uint32_t vx_d3d_dx8_tb[24];w[472]=vx_d3d_dx8_tb[8];w[473]=vx_d3d_dx8_tb[9];w[477]=vx_d3d_dx8_tb[13];w[478]=vx_d3d_dx8_tb[14];w[479]=vx_d3d_dx8_tb[15];w[496]=vx_d3d_dx8_tb[16];{extern uint32_t vx_d3d_fq_lost;w[488]=vx_d3d_fq_lost;}{uint32_t b,m,u=0;for(b=0;b<SURFACE_BLOCKS;b++)if(used_blocks&(1UL<<b))for(m=0;m<BLOCK_SURFACES;m++)if(surface_pool[b][m].handle)u++;if(u>vx_d3d_sf_peak)vx_d3d_sf_peak=u;w[489]=u;w[490]=vx_d3d_sf_peak;w[491]=vx_d3d_sf_full;} /* .817: the surface table's slots in use, the most seen, refusals for a full table */ /* .816 (verifier B): 488 the forgets given up (the queue full, the lock held 2 s) */ /* .816 (review): 474-476 and 492-495 read 0 (.817: 489-491 the surface table), the TEXBLT counters behind them gone with it (.813) */{extern DWORD vx_pres_seen[4];w[497]=vx_pres_seen[0];w[498]=vx_pres_seen[1];w[499]=vx_pres_seen[2];w[500]=vx_pres_seen[3];}} /* .801: 472-479 (free since E793) the TEXBLT words 8-15 */} /* E786; E788: 488-495 TEXBLT */ /* E776: free (.752's cached boxes, the HAL's own vertex buffers and the execute-buffer lock count, deleted) */{extern uint32_t vx_d3d_tn_why2[15],vx_d3d_tn_seq[4];for(k=0;k<15;k++)w[501+k]=vx_d3d_tn_why2[k];for(k=0;k<4;k++)w[516+k]=vx_d3d_tn_seq[k];w[520]=rs_probe[0];w[521]=rs_probe[1];{extern uint32_t vx_d3d_tn_matonly[2],vx_d3d_tn_matonly_on;w[522]=vx_d3d_tn_matonly[0];w[523]=vx_d3d_tn_matonly[1];w[524]=vx_d3d_tn_matonly_on;}w[525]=VX_CG;{extern uint32_t vx_d3d_tn_why3[24],vx_d3d_tn_hist[8];for(k=0;k<24;k++)w[526+k]=vx_d3d_tn_why3[k];for(k=0;k<6;k++)w[550+k]=vx_d3d_tn_hist[k];}{extern uint32_t vx_d3d_ps_on,vx_d3d_dx8_ps[4],vx_d3d_ps_stat[4];w[559]=vx_d3d_ps_on;w[556]=vx_d3d_dx8_ps[0];w[557]=vx_d3d_dx8_ps[1]|(vx_d3d_dx8_ps[2]<<16)|(vx_d3d_ps_stat[2]<<24);w[558]=vx_d3d_ps_stat[1];} /* .805: 559 pixel shaders offered as this HAL was built; 556 shaders compiled; 557 shaders not drawable | the last reason << 16 | the last left-out draw's reason << 24; 558 draws left out for such a shader */ /* E774: 556-557 were .767's guard band offered to the runtime (gone) */}}
 {extern uint32_t vx_d3d_dx8_on,vx_d3d_dx8_stat[40];w[560]=vx_d3d_dx8_on;for(k=0;k<40;k++)w[561+k]=vx_d3d_dx8_stat[k];} /* .768 (DX8 DDI): 560 the DirectX 8 DDI as this HAL was built, 561-600 vx_d3d_dx8.inc's counters (DX8S_*) */
 {extern uint32_t vx_d3d_tn_range[9],vx_d3d_tn_range_on,vx_d3d_tn_qlit_on;for(k=0;k<9;k++)w[601+k]=vx_d3d_tn_range[k];w[610]=vx_d3d_tn_range_on;w[611]=vx_d3d_tn_qlit_on;for(k=612;k<620;k++)w[k]=0;w[612]=vx_d3d_tpl_kept; /* .809 (O1): DirectX 8 segments that kept the template */
 dx8_tables_words(w); /* .810 (review of .809, item A and 4b): 613-619, below */} /* .768 (R1, the T&L reworked): 601-609 the range path's counts (vx_d3d_tnl.inc vx_d3d_tn_range), 610 the path on, 611 tnq_lit on (VXREG RANGE) */ /* .762: 526-549 the full set-ups by the state that differed, 550-555 the T&L's draws by size */ /* .758: 525 the code generation this DLL's core and HAL were compiled for (4 or 6) */ /* .756: 522-524 the material-only set-up */ /* .755: 501-515 why a set-up was a full one, 516-519 how triangles come, 520-521 the render-state array's probes */
 {extern uint32_t vx_d3d_zinf_prims,vx_d3d_tn_dense[4];w[384]=vx_d3d_zinf_prims;for(k=0;k<4;k++)w[385+k]=vx_d3d_tn_dense[k];} /* .642: 384 primitives drawn with an infinite z held to the range; 385-388 the T&L's draws taken in order */
 {extern uint32_t vx_d3d_tn_one;w[389]=vx_d3d_tn_one;} /* .643 */
 {extern uint32_t vx_d3d_tn_setup[3],vx_d3d_tn_plg;for(k=0;k<3;k++)w[390+k]=vx_d3d_tn_setup[k];w[393]=vx_d3d_tn_plg;w[394]=vx_d3d_rt_unbound;}
 {extern uint32_t vx_d3d_tnp[8],vx_d3d_tn_why[10];for(k=0;k<8;k++)w[395+k]=vx_d3d_tnp[k];for(k=0;k<10;k++)w[403+k]=vx_d3d_tn_why[k];{extern uint32_t vx_d3d_tn_cdrop;w[413]=vx_d3d_tn_cdrop;}} /* .652: 402 part 7; 403-412 why one at a time */ /* .651: the T&L by part, 256 TSC cycles a unit (vx_d3d_tnl.inc) */ /* .647: 390 the T&L set-ups built, 391 made again for a new world matrix only, 392 kept from the draw before; 393 groups of four lit by point lights */
 {extern uint32_t vx_d3d_drop_st12[10];for(k=0;k<10;k++)w[414+k]=vx_d3d_drop_st12[k];} /* .661: stages 1 and 2 of the last primitive left out */
 {extern uint32_t vx_d3d_tn_nd[4];extern DWORD blt_3d_clip;for(k=0;k<4;k++)w[424+k]=vx_d3d_tn_nd[k];w[428]=blt_3d_clip;{extern uint32_t vx_d3d_tnl_blk_over,vx_d3d_set3_alias;w[429]=vx_d3d_tnl_blk_over;w[430]=vx_d3d_set3_alias;}{extern DWORD blt_3d,blt_3d_rects,blt_sw_n;w[431]=blt_3d;w[432]=blt_3d_rects;w[433]=blt_sw_n;}{extern uint32_t vx_d3d_tn_pre[2],vx_d3d_tn_pcull[3];w[434]=vx_d3d_tn_pre[0];w[435]=vx_d3d_tn_pre[1];w[436]=15; /* .682: the four always on */w[437]=vx_d3d_tn_pcull[0];w[438]=vx_d3d_tn_pcull[1];w[439]=vx_d3d_tn_pcull[2];}} /* .675: 434-435 the corners of clipped triangles lit in groups (draws, corners); .676: 436 ACCEL_D3D_PRECULL (bit 0) and ACCEL_D3D_IXSKIP (bit 1), 437-439 draws culled before lighting, triangles culled there, triangles the packets took without their tests */ /* .670: 431 the stretches by the engine, 432 their clip rectangles, 433 the CPU's blits; .671: 433 a running count (.670 gave the last Blt's flag, blt_sw is cleared at each Blt) */ /* .667: the states not done by cause; the clipped stretches by the engine */
 w[440]=w[441]=w[442]=0; /* .680's engine cull (removed .682) */
 {extern uint32_t vx_d3d_tn_fastix_stat[4];w[443]=1;{extern uint32_t vx_d3d_tfog,vx_d3d_tfog_n;w[461]=vx_d3d_tfog;w[462]=vx_d3d_tfog_n;w[463]=0;} /* .736: 463 free (ACCEL_D3D_LCULL removed) */ /* .733: 461-462 ACCEL_D3D_TFOG and its set-ups (461-463 free from .729) */for(k=0;k<4;k++)w[444+k]=vx_d3d_tn_fastix_stat[k];}
 {extern uint32_t vx_d3d_gband,vx_d3d_gbs[2],vx_d3d_vcd[3];w[448]=vx_d3d_gband;w[449]=vx_d3d_gbs[0];w[450]=vx_d3d_gbs[1];w[451]=vx_d3d_vcd[0];w[452]=vx_d3d_vcd[1];w[453]=vx_d3d_vcd[2];} /* .703: 453 those draws sent through the triangle pass */ /* .702: 451-452 the band's draws without and with a vertex past the viewport (codes made only then) */ /* .701: 449-450 the T&L's set-ups with and without the band */ /* .698: 448 the guard band (ACCEL_D3D_GUARDBAND, this process); 449-451 (.681's prefetch switch, removed .682) */
 {extern uint32_t vx_d3d_tn_dfr[4];for(k=0;k<4;k++)w[454+k]=vx_d3d_tn_dfr[k];} {extern uint32_t vx_d3d_q1[3];w[458]=vx_d3d_q1[0];w[459]=vx_d3d_q1[1];w[460]=vx_d3d_q1[2];} /* .723: projected packets with q = 1 sent plain, projected packets left projected */ /* .718: 454-457 the T&L's deferred side planes: draws (triangles, lines), new vertices beyond an x / y edge there */
 {extern uint32_t vx_d3d_tn_cmd_same,vx_d3d_tn_pos_old,vx_d3d_tn_tile[3],vx_d3d_tn_tile_all;w[463]=vx_d3d_tn_cmd_same;w[464]=vx_d3d_tn_pos_old;w[465]=hal_cpu1();w[466]=hal_cpu0();w[467]=0; /* .743: 464-466 which tnk_pos, CPUID 1 EAX, CPUID 0 EBX (.742's culled-span counter removed) */for(k=0;k<3;k++)w[468+k]=vx_d3d_tn_tile[k];w[471]=vx_d3d_tn_tile_all;} /* .742: T&L commands that changed nothing; culled draws' block-path spans; the tile light test */
 {extern volatile uint32_t vx_d3d_bc[24];for(k=0;k<24;k++)w[620+k]=vx_d3d_bc[k];}
 {extern volatile DWORD vx_dd_cbid,vx_dd_cbn;w[636]=(DWORD)callback_owner;w[637]=(DWORD)cb_refusals;w[638]=cb_line_h;w[639]=cb_line_r;w[640]=(DWORD)cb_htid;w[641]=(DWORD)cb_hsince;w[642]=vx_dd_cbid;w[643]=vx_dd_cbn;w[644]=cb_line_last;w[645]=cb_line_n;} /* E771: 636 the callback lock's holder, 637 calls turned away, 638-639 the lines, 640-641 the holder's thread and since when, 642-643 the DirectDraw callback entered and the entries */ /* E770: 620-643 where a DrawPrimitives2 call is (vx_d3d_core.c vx_d3d_bc; VXHANG) */
 {extern uint32_t vx_d3d_mip_place[2],vx_d3d_dx8_tb[24];w[646]=vx_d3d_mip_place[0];w[647]=vx_d3d_mip_place[1];w[648]=0;for(k=649;k<656;k++)w[k]=0; /* .816: 648, 652, 653 read 0 (TEXBLT, .813) */{extern uint32_t vx_d3d_lostst[4];for(k=0;k<4;k++)w[654+k]=vx_d3d_lostst[k];}} /* .810B: 652 cube TEXBLTs copied (six faces), 653 TEXBLT entries since the DLL was loaded */ /* 649-651: the DirectX 3 callbacks' calls */ /* .810 (review of .809, B4, B5): 646 mip chains drawn without their levels for where the heap put them, 647 draws whose MAXMIPLEVEL could not be honoured for it (drawn from level 0), 648 TEXBLTs of a cube map refused */
 {extern uint32_t vx_d3d_revive,vx_d3d_revive_why,vx_d3d_revive_dbg[12];w[658]=vx_d3d_revive!=0;w[659]=vx_d3d_revive_why;for(k=0;k<12;k++)w[660+k]=vx_d3d_revive_dbg[k];}
 {extern uint32_t vx_d3d_kept[2],vx_d3d_dx8_call[16],vx_dd_buflock[3];w[672]=vx_d3d_kept[0];w[673]=vx_d3d_kept[1];for(k=0;k<16;k++)w[674+k]=vx_d3d_dx8_call[k];for(k=0;k<3;k++)w[690+k]=vx_dd_buflock[k];}
 {extern uint32_t vx_d3d_dx8_sz[4],vx_d3d_dx8_fr[13];for(k=0;k<4;k++)w[693+k]=vx_d3d_dx8_sz[k];for(k=0;k<13;k++)w[697+k]=vx_d3d_dx8_fr[k];}
 for(k=0;k<6;k++)w[710+k]=fpu_seen[k];w[716]=!sse_known?3:sse2_hw&&!fpu_bad_n?1:sse2_hw?2:0; /* .820: 1 on, 2 on but some process found emulated, 0 off; .821: 3 not known yet */
 {extern DWORD blt_3d,blt_3d_no;for(k=717;k<721;k++)w[k]=0;w[721]=blt_3d;w[722]=blt_3d_no;}
 {extern uint32_t vx_d3d_unit_drops,vx_d3d_hwc[4],vx_d3d_hwcull,vx_d3d_tnch_n[5];w[785]=vx_d3d_unit_drops;w[786]=vx_d3d_hwc[0];w[787]=vx_d3d_hwc[1];w[788]=vx_d3d_hwcull;
  for(k=0;k<4;k++)w[789+k]=vx_d3d_tnch_n[k];{extern uint32_t vx_d3d_tncull,vx_d3d_tncull_n[2];w[793]=vx_d3d_tncull;w[794]=vx_d3d_tncull_n[0];w[795]=vx_d3d_tncull_n[1];}}{extern uint32_t vx_d3d_rw[8],vx_d3d_cse[256][6],vx_d3d_cse_n;extern void vx_d3d_cse_pick(DWORD *);uint32_t q;for(q=0;q<8;q++)w[796+q]=vx_d3d_rw[q];w[804]=vx_d3d_cse_n;for(q=805;q<812;q++)w[q]=0;{extern uint32_t vx_d3d_txk_retry,vx_d3d_cb_thread_gone,vx_d3d_fg_marked;w[805]=vx_d3d_txk_retry;w[806]=vx_d3d_cb_thread_gone;w[807]=vx_d3d_fg_marked;w[808]=pu_refused;{extern uint32_t vx_d3d_cb_gone_clean,vx_d3d_txh_stat[3];w[809]=vx_d3d_cb_gone_clean;w[810]=vx_d3d_txh_stat[0];w[811]=vx_d3d_txh_stat[1];}}
 {extern uint32_t vx_d3d_rt_same[2];for(k=908;k<924;k++)w[k]=0;w[908]=vx_d3d_rt_same[0];w[909]=vx_d3d_rt_same[1];{extern uint32_t vx_d3d_tn_nf[5];for(k=0;k<5;k++)w[910+k]=vx_d3d_tn_nf[k];}{extern uint32_t vx_d3d_hwipe_kept;w[915]=vx_d3d_hwipe_kept;} /* .849 (15a) */{extern uint32_t vx_d3d_tn_mdrop;w[923]=vx_d3d_tn_mdrop;}{extern uint32_t vx_d3d_ps_kills;w[919]=1;w[920]=vx_d3d_ps_kills;} /* (.860, REVIEW_859A 59a: texm3x3's counters moved to 1083-1084: 921-922 are the T&L's) */ /* .850: texkill offered here (.858: always), programs compiled with it */{for(k=924;k<944;k++)w[k]=0;for(k=0;k<10;k++)w[924+k]=vx_d3d_nswhy[k];for(k=0;k<5;k++)w[934+k]=vx_d3d_nslast[k];w[939]=vx_d3d_p2rej[0];w[940]=vx_d3d_p2rej[1];w[941]=vx_d3d_tombs;{extern uint32_t vx_d3d_revive_noz,vx_d3d_dx8_buf_kept;w[942]=vx_d3d_revive_noz;w[943]=vx_d3d_dx8_buf_kept;w[944]=vx_d3d_unbind_guard;w[945]=vx_d3d_revive_obj;{extern uint32_t vx_d3d_ckey_skip[3],vx_d3d_chain_moved;extern DWORD vx_dd_chain_copies;w[946]=vx_d3d_chain_moved;w[947]=vx_dd_chain_copies;w[948]=vx_d3d_ckey_skip[0];w[949]=vx_d3d_ckey_skip[1];w[950]=vx_d3d_ckey_skip[2];w[951]=0;} /* .856: 951 free (41c's re-timing gone) */
 /* .856 (REVIEW_854B 52c, 52f): 964 the control word the last FPU check was called with, 965 the one at the last slow verdict; 966 the last composed pixel program's constant count, 967 + 5k its constant k: the slot, then the four words sent */{extern uint32_t vx_d3d_revive_z[12];for(k=0;k<12;k++)w[952+k]=vx_d3d_revive_z[k];} /* .854: 952-963 revive's last inputs */ /* .853: 946-947 42d, 948-950 42c, 951 41c */}} /* .850 (REVIEW_849F 33c) */ /* .847: 915-918 free (BLOCK deleted) */ /* .846: 923 triangles wholly beyond a plane the room's mask left out, dropped *//* .848: 919-920 (texkill's form M) 0: the form deleted */{extern uint32_t vx_d3d_tn_keyx,vx_d3d_tnch_n[5];w[921]=vx_d3d_tn_keyx;w[922]=vx_d3d_tnch_n[4];} /* .846: 922 ranges ended early (neither whole nor dropped possible) */ /* .845: 921 kept T&L set-ups refused for their switches or program */ /* 919-920: texkill taken on this chip, programs compiled with it */} /* 915-918 free since .847 (were BLOCK's: S1): blocks made, with a shared plane bit, triangles dropped by a block; 918 the switch */ /* 910-914 (S2): triangles clipped at near, far, both; vertices made at near, far */ /* .844: 908-909 SETRENDERTARGETs that changed nothing / something (REVIEW_841L4 S3) */ /* .843: 805 unlocked chain scans retried, 806 callback locks given up by an ending thread, 807 forgets marked without the lock, 808 ParseUnknownCommand addresses refused (every slot live), 809 (.844) clean-ups after a holding thread ended, 810-811 chain lookups and their probes */vx_d3d_cse_pick(w+812);} /* .849 (15a): the failing handle's own entries of the 256 kept (the last 16 when it has none) */ /* .843 */ /* .839: 789-792 the T&L range passes by chunks; .840: 793 the T&L engine-cull switch as this process read it, 794-795 range draws and triangles left to the engine's cull */
 w[783]=d8_soft_calls;w[784]=vx_d3d_soft_drops; /* .837 (A2): DirectX 8 calls answered DD_OK while 3D was held, draw packets dropped in them */
 {extern uint32_t vx_d3d_tb_why[8],vx_d3d_tb_ch[9][2];for(k=0;k<8;k++)w[758+k]=vx_d3d_tb_why[k];for(k=0;k<8;k++){w[766+2*k]=vx_d3d_tb_ch[k][0];w[767+2*k]=vx_d3d_tb_ch[k][1];}w[782]=vx_d3d_tb_ch[8][1]; /* .836: 758-765 set-ups rebuilt by the command before, 766-781 the states changed most between builds, 782 the rest */
  if(reset){for(k=0;k<8;k++)vx_d3d_tb_why[k]=0;for(k=0;k<9;k++)vx_d3d_tb_ch[k][0]=vx_d3d_tb_ch[k][1]=0;}}
 {extern uint32_t vx_d3d_vs_on,vx_d3d_vs_stat[8];w[749]=vx_d3d_vs_on;for(k=0;k<8;k++)w[750+k]=vx_d3d_vs_stat[k];} /* .829: 749 vs.1.1 offered (VXREG VS ON / OFF), 750-757 the vertex shader counters (vx_d3d_dx8.inc) */
 {extern uint32_t vx_d3d_ps_why[10],vx_d3d_ps_op[8][2];for(k=0;k<10;k++)w[723+k]=vx_d3d_ps_why[k];for(k=0;k<8;k++){w[733+2*k]=vx_d3d_ps_op[k][0];w[734+2*k]=vx_d3d_ps_op[k][1];}} /* .823: shaders refused by reason, and by instruction */ /* .821: the 3D engine's stretches (a windowed Present: VXREV 2) and those it did not take */ /* .819: the floating-point checks; the HAL's SSE paths on now */

 /* .858 (55d, 56d): 1018-1025, no array of their own (the frame) */
 if(n>1018)out[1018]=kp_hr;if(n>1019)out[1019]=kp_at;if(n>1020)out[1020]=kp_lost;if(n>1021)out[1021]=kp_gone;if(n>1022)out[1022]=kp_fhr;if(n>1023)out[1023]=kp_fat;if(n>1024)out[1024]=kp_fn;if(n>1025)out[1025]=kp_state;
 {extern uint32_t vx_d3d_fpu_cw,vx_d3d_fpu_cw_bad,vx_d3d_ps_kc[51]; /* .859: 964-1017 straight to out too (the frame: w[] is 964 words now) */
  if(n>964)out[964]=vx_d3d_fpu_cw;if(n>965)out[965]=vx_d3d_fpu_cw_bad;for(k=0;k<51;k++)if(966+k<n)out[966+k]=vx_d3d_ps_kc[k];if(n>1017)out[1017]=fpu_cr0;} /* .857: 1017 CR0 read by the VxD at the last slow verdict (FFFFFFFF none yet) */
 {extern uint32_t vx_d3d_t400[4],vx_d3d_srt[16],vx_d3d_bound_fb; /* .859 (REVIEW_858A 57b, 57c): 1026-1029 the last texture that could not be sampled, 1030-1045 the last
  * SETRENDERTARGET refused and why, 1046 handles described from the bound object (resolve's fallback); straight to out (the frame) */
  for(k=0;k<4;k++)if(1026+k<n)out[1026+k]=vx_d3d_t400[k];for(k=0;k<16;k++)if(1030+k<n)out[1030+k]=vx_d3d_srt[k];if(n>1046)out[1046]=vx_d3d_bound_fb;
  {extern uint32_t vx_d3d_wdump[36];for(k=0;k<36;k++)if(1047+k<n)out[1047+k]=vx_d3d_wdump[k];} /* 1047-1082: the last wide packet (57b) */
  {extern uint32_t vx_d3d_ps_m3,vx_d3d_stage4;if(n>1083)out[1083]=vx_d3d_ps_m3; /* .868 (74b): 1084 free (the four-float flag gone) */{extern uint32_t vx_d3d_rc_over,vx_d3d_dq_reused;if(n>1084)out[1084]=vx_d3d_rc_over;if(n>1101)out[1101]=vx_d3d_dq_reused;}if(n>1102)out[1102]=0; /* .870 (review of .870 #5): 1084 rc_pend overflows, 1101 queued DestroyAlls skipped for a reused ID */ /* .870 (CRITIQUE_R9_868 R9-16): the freed words written 0 (they handed back the caller's buffer) */if(n>1085)out[1085]=vx_d3d_stage4;if(n>1086){extern uint32_t vx_d3d_ps_on;out[1086]=1;} /* .885: four blend stages offered by both interfaces (stages on); .884: only with pixel shaders on */ /* .861: four blend stages with pixel shaders, hard-coded (REVIEW_860B 63a; was BLEND4's state) */}
  {extern uint32_t vx_d3d_fbtr[9],vx_d3d_unbind_byh,vx_d3d_val_revived,vx_d3d_dx8_ps_full,vx_d3d_rv_held[3];for(k=0;k<9;k++)if(1087+k<n)out[1087+k]=vx_d3d_fbtr[k];if(n>1096)out[1096]=vx_d3d_unbind_byh;if(n>1097)out[1097]=vx_d3d_val_revived;if(n>1098)out[1098]=vx_d3d_dx8_ps_full;if(n>1099)out[1099]=vx_d3d_rv_held[0];if(n>1100)out[1100]=vx_d3d_rv_held[1];/* .866, .868 (REVIEW_866A 74c): 1101-1102 free (SPD861's counters) */if(n>1103)out[1103]=vx_d3d_rv_held[2];} /* .861 (REVIEW_859B 60a): the fallback's trace, bindings set aside by their handle */} /* .860 (59a): 1083 texm3x3 programs compiled, 1084 four-float sets offered (vspec); (59b) 1085 draws with a fourth stage drawn with three, 1086 BLEND4 */
 {extern uint32_t vx_d3d_fpu_fail[16];for(k=0;k<16;k++)if(1104+k<n)out[1104+k]=vx_d3d_fpu_fail[k];if(n>1120)out[1120]=fpu_retime[0];if(n>1121)out[1121]=fpu_retime[1];} /* .875 (REVIEW_874B 87c): 1104 the last slow verdict's timings counted, 1105-1119 each in clocks, 1120 slow verdicts timed again, 1121 removed by a fast timing */
 {extern uint32_t vx_d3d_hs_n[8],vx_d3d_hs_on,vx_d3d_tn_rgv[8];for(k=0;k<7;k++)if(1122+k<n)out[1122+k]=vx_d3d_hs_n[k];if(n>1129)out[1129]=vx_d3d_hs_on;for(k=0;k<7;k++)if(1130+k<n)out[1130+k]=vx_d3d_tn_rgv[k];} /* .878 (SPD878): 1122-1128 the slot counts (vx_d3d_core.c vx_d3d_hs_n), 1129 slots on; 1130-1136 the range path's draws left to the gather (vx_d3d_tn_rgv) */
 {extern uint32_t vx_d3d_s60[2],vx_d3d_s63,vx_d3d_s64[2]; /* .880: 1137-1145; .883: 1137 0 (the .880 word gone), 1140-1142 how often S60 / S63 / S64 ran, 1143-1145 0 */
  DWORD v[9];v[0]=0;v[1]=0;v[2]=vx_d3d_s60[0];v[3]=vx_d3d_s60[1];v[4]=vx_d3d_s63;v[5]=vx_d3d_s64[0];v[6]=vx_d3d_s64[1];v[7]=0;v[8]=0;for(k=0;k<9;k++)if(1137+k<n)out[1137+k]=v[k];
  if(reset){vx_d3d_s60[0]=vx_d3d_s60[1]=0;vx_d3d_s63=0;vx_d3d_s64[0]=vx_d3d_s64[1]=0;}}
 if(n>1146)out[1146]=0;if(n>1147)out[1147]=0; /* .883: the .881 / .882 words gone (1146, 1147 free) */
 {extern uint32_t vx_d3d_ff4,vx_d3d_wide_wrap,vx_d3d_wide_wrapd,vx_d3d_spd888;if(n>1148)out[1148]=vx_d3d_spd888; /* .888: the sixth word (.885: the fifth; .883: the fourth) */if(n>1149)out[1149]=vx_d3d_ff4;if(n>1150)out[1150]=vx_d3d_wide_wrap;if(n>1151)out[1151]=vx_d3d_wide_wrapd;if(n>1152)out[1152]=0;if(n>1153)out[1153]=0;} /* .900A (CRITIQUE_R17C R10-401): 1152 and 1153 (S142's, deleted) written 0, as the freed words before them */ /* .889 (S142): 1152 x87 saves by the environment, 1153 by FNSAVE (.888: 0, S114's templates gone) */ /* .885: 1151 wide draws drawn with WRAP (R10-196) */ /* .883: 1148 the fourth speed word (S85-S90), 1149 fixed-function programs with four units (R10-188), 1150 wide-form draws left out for WRAP (R10-196) */
 {extern uint32_t vx_d3d_s168[3],vx_d3d_mon2[10],vx_d3d_mon1[5],vx_mon4[5],vx_d3d_mon6[4];static uint32_t z0[4]; /* .900B: S181 deleted (a loss on both boards): 1154-1157 written 0 */ /* .900A (SPEED_MW_899): 1154-1157 S181, 1158-1159 S168, 1160-1163 S169, 1164-1173 MON-2, 1174-1178 MON-1, 1179-1183 MON-4, 1184-1187 MON-6 */
  uint32_t *const src[7]={z0,vx_d3d_s168,z0,vx_d3d_mon2,vx_d3d_mon1,vx_mon4,vx_d3d_mon6};static const uint8_t cnt[7]={4,2,4,10,5,5,4};uint32_t a=1154,b;
  for(b=0;b<7;b++){for(k=0;k<cnt[b];k++){if(a+k<n)out[a+k]=src[b][k];if(reset)src[b][k]=0;}a+=cnt[b];}}
 {extern uint32_t vx_d3d_ckey_spec_dropped,vx_d3d_s1000[8],vx_d3d_ckey_c0a;if(n>1196)out[1196]=vx_d3d_ckey_c0a;if(reset)vx_d3d_ckey_c0a=0; /* .900B (R10-410c): 1196 keyed programs whose stage-0 alpha was moved into C0 */ /* .900A (R10-410): 1188 keyed draws drawn without their specular highlight; 1189-1195 the primitives left out with 0x1000, by site (cube, volume, units, colour key, MAXMIPLEVEL, WRAPn on a projected / cube / volume layout, WRAPn on a wide slot) */
  if(n>1188)out[1188]=vx_d3d_ckey_spec_dropped;for(k=0;k<7;k++)if(1189+k<n)out[1189+k]=vx_d3d_s1000[k];
  if(reset){vx_d3d_ckey_spec_dropped=0;for(k=0;k<8;k++)vx_d3d_s1000[k]=0;}}
 {extern uint32_t vx_d3d_pink[6];uint32_t k;for(k=0;k<6;k++)if(n>1197+k)out[1197+k]=vx_d3d_pink[k];if(reset)memset(vx_d3d_pink,0,sizeof(vx_d3d_pink));} /* .900C: 1197 draws drawn pink, 1198 0x1000, 1199 0x8000, 1200 0x400, 1201 0x40000, 1202 whole commands */
 {extern uint32_t vx_d3d_cka_used,vx_d3d_cka_stat[10];uint32_t k;if(n>1203)out[1203]=vx_d3d_cka_used;for(k=0;k<10;k++)if(n>1204+k)out[1204+k]=vx_d3d_cka_stat[k];if(reset){vx_d3d_cka_used=0;for(k=0;k<9;k++)vx_d3d_cka_stat[k]=0;}} /* .900HA (S234): 1203 keyed draws from a copy, 1204-1213 vx_d3d_cka_stat (1213 the bytes in use, kept on reset) */
 nret=n>1214?1214:n; /* .900HA: 1214; .900C: 1203 (the pink draws); .900B (R10-410c): 1197; .900A (R10-410): 1196; 1188 (.889: 1154) */ /* (.885: 1151-1153; .883: 1148-1150; .882: 1147; .881: 1146; .880: 1137-1145; the words answered, 1018-1136 included: .878; 1121 .875; 1103 since .861) */
 if(n>(DWORD)(sizeof(w)/sizeof(w[0])))n=(DWORD)(sizeof(w)/sizeof(w[0])); /* .830 (advisor 6b: .829 left 749 here, so 749-757 never came back): the size of w[] itself, never a second number */for(k=0;k<n;k++)out[k]=w[k]; /* .813: 672 */ /* .811: 660 */ /* .810: 656 */ /* E771: 646 */ /* E770: 644 */ /* .768: 620 */ /* .763: 556 (.762 grew w[] but left this at 526: VXD3DMON's .762 lines never printed, T762B) */ /* .534: 270-289 the T&L probe; .536: 290-301 the driver's T&L */ /* .533: 270-273 (.531's kept answers) removed with them */
 if(stop){ph_on=0;vx_d3d_geo_on=0;vx_d3d_ftprof=0;}else if(reset){ph_on=1;vx_d3d_geo_on=1;vx_d3d_ftprof=1;vv_fast_n=0;{extern uint32_t vx_d3d_dx8_call[16],vx_dd_buflock[3],vx_d3d_dx8_sz[4],vx_d3d_dx8_fr[13];for(k=0;k<16;k++)vx_d3d_dx8_call[k]=0;for(k=0;k<3;k++)vx_dd_buflock[k]=0;for(k=0;k<4;k++)vx_d3d_dx8_sz[k]=0;for(k=0;k<13;k++)vx_d3d_dx8_fr[k]=0;} /* .814, .815 */for(k=0;k<32;k++)vx_d3d_ft[k]=0;for(k=0;k<8;k++)vx_d3d_tprof[k]=0;for(k=0;k<24;k++)vx_d3d_geo[k]=0;for(k=0;k<16;k++)vx_d3d_tk[k]=0;{extern uint32_t vx_d3d_px[6];for(k=0;k<6;k++)vx_d3d_px[k]=0;}vx_d3d_pre_stat[0]=vx_d3d_pre_stat[1]=0;
  for(k=0;k<VX_PH_N;k++){ph_sum[k]=ph_cnt[k]=ph_max[k]=ph_calls[k]=0;for(i=0;i<6;i++)ph_h[k][i]=0;}ph_rt=ph_rt_n=ph_rt_last=0;
  for(k=0;k<6;k++)pc_h[k]=pc_wall[k]=pc_run[k]=pc_runok[k]=pc_pf[k]=pc_pi[k]=0;for(k=0;k<5;k++)pc_sl[k]=0;pc_n=pv_n=pv_in=pv_run=0;for(k=0;k<4;k++)vx_d3d_bad_why[k]=0;vx_d3d_rhw0_prims=0;{extern uint32_t vx_d3d_bad_rec[18],vx_d3d_zinf_prims,vx_d3d_tn_dense[4];for(k=0;k<18;k++)vx_d3d_bad_rec[k]=0;vx_d3d_zinf_prims=0;for(k=0;k<4;k++)vx_d3d_tn_dense[k]=0;{extern uint32_t vx_d3d_tn_range[9];for(k=0;k<9;k++)vx_d3d_tn_range[k]=0;{extern uint32_t vx_d3d_tn_rgv[8],vx_d3d_hs_n[8];for(k=0;k<8;k++)vx_d3d_tn_rgv[k]=0;for(k=0;k<6;k++)vx_d3d_hs_n[k]=0;} /* .878 (both reviews): the range path's breakdown and the slot counts reset with the rest ([6] is the last mask's count) */} /* .768 (R1) */{{extern uint32_t vx_d3d_tn_why2[15],vx_d3d_tn_seq[4];for(k=0;k<15;k++)vx_d3d_tn_why2[k]=0;for(k=0;k<4;k++)vx_d3d_tn_seq[k]=0;rs_probe[0]=rs_probe[1]=0;{extern uint32_t vx_d3d_tn_matonly[2];vx_d3d_tn_matonly[0]=vx_d3d_tn_matonly[1]=0;}}} /* .752 (the bytes held and the on mark stay) */{extern uint32_t vx_d3d_tn_one,vx_d3d_tn_setup[3],vx_d3d_tn_plg;vx_d3d_tn_one=0;vx_d3d_tn_setup[0]=vx_d3d_tn_setup[1]=vx_d3d_tn_setup[2]=0;vx_d3d_tn_plg=0;{extern uint32_t vx_d3d_tnp[8],vx_d3d_tn_why[10];for(k=0;k<8;k++)vx_d3d_tnp[k]=0;for(k=0;k<10;k++)vx_d3d_tn_why[k]=0;{extern uint32_t vx_d3d_tn_cdrop;vx_d3d_tn_cdrop=0;}};}}}
 return nret;
}
static void busy_wait(uint32_t tries) {
 if(tries==1){uint32_t a=0,r=0;vx_d3d_busy_waits++;(void)call(VX_IOCTL_2D_ACCESS,&a,4,&r,4);return;}
 if(sl_on&&tries>=8)sl_sleeps++;
 Sleep(tries<8?0:1);
}
static void sl_busy_why(void) {if(sl_on&&!sl_why){vx3dn_info i;memset(&i,0,sizeof(i));if(call(VX_IOCTL_3DN_INFO,0,0,&i,sizeof(i)))sl_why=i.last_result|0x80000000UL;}}
static uint32_t hal_clock(void) {return (uint32_t)VX_hal_tsc();}
DWORD WINAPI VX_D3D_QuerySlowOps(DWORD *out,DWORD n) { /* v10.390: [0..47] the 3 longest DrawPrimitives2 opcodes of each call VX_D3D_QuerySlow keeps, in its order */
 DWORD k,j;if(!out||(n&0x7FFFFFFFUL)<48)return 0;for(k=0;k<8;k++)for(j=0;j<6;j++)out[k*6+j]=sl_ops[k][j];
 if(n&0x80000000UL)for(k=0;k<8;k++)for(j=0;j<6;j++)sl_ops[k][j]=0;
 return 48;
}
DWORD WINAPI VX_D3D_QuerySlow(DWORD *out,DWORD n) { /* [0] calls of 10 ms and more, [1] their time, [2..65] the 8 longest: time, cb_enter wait, VxD calls'
 * time, VxD calls, busy retries, their time, Sleep(1)s, why busy (bit 31 set when known); n | 0x80000000 clears */
 DWORD k,j;if(!out||(n&0x7FFFFFFFUL)<66)return 0;
 out[0]=sl_count;out[1]=sl_total;for(k=0;k<8;k++)for(j=0;j<8;j++)out[2+k*8+j]=sl_worst[k][j];
 if(n&0x80000000UL){sl_count=0;sl_total=0;for(k=0;k<8;k++)for(j=0;j<8;j++)sl_worst[k][j]=0;for(k=0;k<8;k++)for(j=0;j<6;j++)sl_ops[k][j]=0;for(k=0;k<8;k++)for(j=0;j<8;j++)sl_iow[k][j]=0;}
 return 66;
}
static uint32_t native_submit(void *ctx,const vx3dn_packet *p) {
 if(p&&p->pre.on==VX3DN_PRE_SLOT){extern void vx_d3d_hs_unknown(void);vx_d3d_hs_unknown();} /* .878 (SPD878): sent alone, no mask comes back: every slot busy until the next batch's */
 (void)ctx;tr_packets(p,1); /* v10.420 */if(draw_capture||event_log_file)draw_record(p); /* v10.217; v10.321: only while capture is on */
 {extern volatile uint32_t vx_d3d_bc[24];uint32_t r;vx_d3d_bc[2]=50;r=submit_one(p);vx_d3d_bc[14]=r;vx_d3d_bc[2]=51;return r;} /* E770 */
}
static uint32_t submit_one(const vx3dn_packet *p) {
 uint32_t rc=VX3DN_LOST,ok,tries=0,start=0,why0=0;
 for(;;) {
  {uint32_t t0=HPT(),d,s0=sl_on?VX_hal_tsc():0,o5[5]={VX3DN_LOST,0,0,0,0}; /* .861 (SPD861, REVIEW_860A speed 3): the stamp only for the slow-call record */
   {uint32_t ph=VX_PH(VX_PH_VXD);ok=call(VX_IOCTL_3DN_SUBMIT,p,sizeof(*p),o5,(vx_d3d_phclock||sl_on)?20:4);VX_PH_BACK(ph);ph_vxd(o5+1);}rc=o5[0]; /* .820 (S1): the VxD's stamps asked for only when they are read (ph_vxd, sl_io_add): o5[1..4] stay 0 otherwise */
   if(sl_on){uint32_t s1=VX_hal_tsc();sl_ioctl+=(s1-s0)>>8;sl_calls++;sl_io_add(s0,s1,o5+1);}
   d=HPT_D(t0);hal_prof[2]++;hal_prof[3]+=(d+128)>>8;HLAT(&hal_lat[1],d);}
  if(!ok||rc!=VX3DN_BUSY||BUSY_STUCK())break;
  if(sl_on)sl_tries++;
  {uint32_t ph=VX_PH(VX_PH_WAIT);
  if(!tries){vx3dn_info i;memset(&i,0,sizeof(i));(void)call(VX_IOCTL_3DN_INFO,0,0,&i,sizeof(i));why0=i.last_result;start=GetTickCount();if(sl_on&&!sl_why)sl_why=why0|0x80000000UL;}
  if(GetTickCount()-start>500||tries>=600){busy_stuck=GetTickCount()|1UL;VX_PH_BACK(ph);break;}
  tries++;busy_wait(tries);VX_PH_BACK(ph);}
 }
 if(ok&&(!rc||rc==VX3DN_RECOVERED))busy_stuck=0; /* v10.221 (review): a recovered draw reached the engine too */
 if(!ok||(rc&&rc!=VX3DN_RECOVERED&&rc!=VX3DN_BUSY))ic_drop(); /* .522 */
 if(hal_prof_on&&ok&&!rc&&p->op==VX3DN_DRAW)hal_prof[4]+=packet_triangles(p);
 if(tries)HLAT(&hal_lat[2],tries); /* v10.321 */
 if(tries) {
  if(busy_pid!=GetCurrentProcessId()){busy_pid=GetCurrentProcessId();busy_logged=0;}
  if(busy_logged++<4)event(12,0,tries,GetTickCount()-start,ok?rc:0xFFFFFFFFUL,why0);
 }
 if(ok&&!rc){diagnostic.native_packets++;fog_event(p);return 0;}
 if(!ok)rc=VX3DN_LOST|0x80; /* the DeviceIoControl itself failed */
 if(refusal_pid!=GetCurrentProcessId()){refusal_pid=GetCurrentProcessId();refusals=0;}
 if(refusals++<4) {
  vx3dn_info i;memset(&i,0,sizeof(i));(void)call(VX_IOCTL_3DN_INFO,0,0,&i,sizeof(i));
  event(7,rc,rc|i.fault<<8|i.last_result<<16,p->op<<24|(p->tex.enable?1UL:0)<<20|(p->tex.surface.format&255)<<12|(p->depth.format&255)<<4|(p->target.format&15),
   p->tex.surface.width<<16|(p->tex.surface.height&0xFFFF),i.last_status);
  refusal_events(p,rc); /* .527 */
 }
 return rc&0x7F;
}
/* v10.276: a DrawPrimitives2 call's queued draw packets in one VxD call (VX_IOCTL_3DN_SUBMITN); busy is tried again as for one packet. A
 * call that fails: these packets one at a time, the batch tried again next time. .882 (CRITIQUE_R12_880B R10-178): the 'VxD without the
 * call' fallback deleted (the HAL and the VxD ship together and the packet ABI is checked at attach: SUBMITN is always there; three early
 * failures in the first process turned the batch off for every program, the DLL's data being shared) */
static uint32_t native_submit_n(void *ctx,const vx3dn_packet *p,uint32_t n,uint32_t *done) {
 uint32_t out[8],ok,tries=0,start=0,k,rc;extern volatile uint32_t vx_d3d_bc[24]; /* .878: 8 words (the slot mask) */
 *done=0;vx_d3d_bc[2]=50; /* E770: in the VxD (the core marks its next place when this returns) */
 {
  if(draw_capture||event_log_file)for(k=0;k<n;k++)draw_record(p+k); /* v10.321: only while capture is on */
  tr_packets(p,n); /* v10.420 */
  for(;;) {
   {uint32_t t0=HPT(),d,s0=sl_on?VX_hal_tsc():0;out[0]=VX3DN_LOST; /* .861 (SPD861) */out[1]=0;out[2]=out[3]=0xFFFFFFFFUL;out[4]=out[5]=out[6]=out[7]=0; /* .878: no mask back = every slot busy */
    {uint32_t ph=VX_PH(VX_PH_VXD);ok=call(VX_IOCTL_3DN_SUBMITN,p,n*sizeof(*p),out,(vx_d3d_phclock||sl_on)?32:16); /* .820 (S1): the stamps only when read; .878: words 2-3 the slot mask, the stamps 4-7 */VX_PH_BACK(ph);ph_vxd(out+4);}
    if(ok){extern void vx_d3d_hs_mask(uint32_t,uint32_t);vx_d3d_hs_mask(out[2],out[3]);}else{extern void vx_d3d_hs_unknown(void);vx_d3d_hs_unknown();} /* .878 (SPD878) */
    if(sl_on){uint32_t s1=VX_hal_tsc();sl_ioctl+=(s1-s0)>>8;sl_calls++;sl_io_add(s0,s1,out+4);}
    d=HPT_D(t0);hal_prof[2]++;hal_prof[3]+=(d+128)>>8;HLAT(&hal_lat[1],d);}
   if(!ok)break;
   if(out[0]!=VX3DN_BUSY||out[1]||BUSY_STUCK())break;
   if(sl_on){sl_tries++;sl_busy_why();}
   {uint32_t ph=VX_PH(VX_PH_WAIT);
   if(!tries)start=GetTickCount();
   if(GetTickCount()-start>500||tries>=600){busy_stuck=GetTickCount()|1UL;VX_PH_BACK(ph);break;}
   tries++;busy_wait(tries);VX_PH_BACK(ph);}
  }
  if(tries)HLAT(&hal_lat[2],tries); /* v10.321 */
  {extern int VX_DD_short(void);if(!ok&&VX_DD_short()){vx_d3d_bc[2]=0;*done=0;ic_drop();return VX3DN_LOST;}} /* .875 (CRITIQUE_R10_872 R10-62): the batch ran and answered short: never sent again one at a time (drawn twice: additive blends, stencil counts); the loss path takes it */
  if(ok) {
   *done=out[1];if(*done>n)*done=n;
   for(k=0;k<*done;k++){diagnostic.native_packets++;if(hal_prof_on)hal_prof[4]+=packet_triangles(p+k);}
   if(!out[0]||out[0]==VX3DN_RECOVERED)busy_stuck=0;
   if(out[0]&&out[0]!=VX3DN_RECOVERED&&out[0]!=VX3DN_BUSY)ic_drop(); /* .522 */
   if(out[0]&&out[0]!=VX3DN_RECOVERED&&out[0]!=VX3DN_BUSY&&*done<n){
    if(refusal_pid!=GetCurrentProcessId()){refusal_pid=GetCurrentProcessId();refusals=0;}
    if(refusals++<4){event(7,out[0],out[0]|*done<<8,p[*done].op<<24|(p[*done].tex.enable?1UL:0)<<20|(p[*done].tex.surface.format&255)<<12|(p[*done].depth.format&255)<<4|(p[*done].target.format&15),n,0);
     if(out[0]==VX3DN_BAD_PACKET)refusal_events(p+*done,out[0]);}} /* .527: the packet and the VxD's reason on the batch path too */
   return out[0];
  }
  /* v10.367 (audit): a failed call (a stale handle, a transient error) sends these packets one at a time; the batch is tried again next time */
  for(k=0;k<n;k++){rc=submit_one(p+k);if(rc&&rc!=VX3DN_RECOVERED)return rc;(*done)++;if(rc)return rc;} /* v10.321: recorded above, not twice */
  return VX3DN_OK;
 }
}
/* .550: the packets the core holds across DrawPrimitives2 calls (vx_d3d_core.c, cq_hold) are sent before a callback that reads, writes or
 * moves what they draw. hold_pid the process that queued them (only its handle can send them; the DLL's data is shared), hold_tid the
 * thread inside a DrawPrimitives2 call (a nested callback: the core sends its queue itself before such a command). The causes counted in
 * hold_why: [0] Lock, [1] Blt, [2] Flip, [3] DestroySurface, [4] SetEntries, [5] the context destroyed, [6] another process's packets dropped
 * (that process gone), [7] waits for the callback lock that timed out */
/* .852 (849I 36c): the one-packet submit is native_submit (hold_noop's LOST turned a refused packet into a loss; hold_noop deleted) */
static uint32_t hold_send_here(void) {vx_d3d_services s;uint32_t fp[VX_FPSAVE],rc;memset(&s,0,sizeof(s));s.submit=native_submit;s.submit_n=native_submit_n;
 save_fp(fp);rc=vx_d3d_hold_send(&s);restore_fp(fp);return rc;}
/* .575 (peer review of .572, finding 4): returns 1 when the callback lock could not be had in time and packets are still held: the
 * caller's Lock, Blt or Flip (why 0..2) then answers DDERR_WASSTILLDRAWING and touches nothing (it went on, and read, overwrote or showed
 * a surface the held draws had not reached: the runtime waits and asks again, or tells the application). A call that cannot be refused
 * (DestroySurface, SetEntries, a context going) waits 2 s for the lock before it goes on as it did. */
static context_slot *hold_ctx(void) {int k;for(k=0;k<CONTEXTS;k++)if(contexts[k].handle&&vx_d3d_hold_is(&contexts[k].core))return &contexts[k];return 0;}
/* .818 (F7): lcl, the caller's DirectDraw object (the surface's lpSurfMore->lpDD_lcl; 0 when the callback names none). Held draws of this
 * process's ID that are not this caller's (a dead predecessor's) are dropped, not sent */
int VX_D3D_hold_sync(DWORD why,DWORD lcl) {
 DWORD me,t0;const DWORD lim=why<=2?100UL:2000UL;
 if(!vx_d3d_held())return 0;
 me=GetCurrentProcessId();
 /* .852 (849I 36b): dropped only when they are a dead predecessor's (no live context of this process holds them); this process's other
  * DirectDraw object (a video, a second device) sends them first, as its own would (they were dropped: drawn, unsent triangles lost) */
 (void)lcl;
 if(hold_pid==me&&!hold_is_me()&&hold_tid!=GetCurrentThreadId()){if(cb_enter()){if(vx_d3d_held()&&hold_pid==me&&!hold_is_me()){vx_d3d_hold_drop();hold_why[6]++;}cb_leave();}return 0;}
 if(!hold_is_me()||hold_tid==GetCurrentThreadId())return 0;
 for(t0=GetTickCount();!cb_enter();){if(GetTickCount()-t0>lim){hold_why[7]++;if(why==3&&vx_d3d_held()&&hold_pid==me)InterlockedExchange(&hold_drop_pid,(LONG)me);return vx_d3d_held()&&hold_pid==me;}Sleep(0);} /* another thread of this process in a callback */
 {uint32_t rc=0;if(vx_d3d_held()&&hold_is_me()){if(why<8)hold_why[why]++;vx_d3d_hold_stat[4]++;rc=hold_send_here();}
 cb_leave();
 return rc?2:0;} /* .852 (849I 36d): 2, the held draws' send failed (a loss: the Lock, Blt or Flip answers SURFACELOST; a deliberate drop is no failure) */
}
/* .628: DirectDraw's stretching Blt between two video surfaces of the display's format by the 3D engine (vx_d3d_quad): 1 = drawn (queued
 * for the engine, in order with everything else), 0 = not taken (the caller's CPU copy then). The destination must be a surface the
 * engine can draw into (256-byte aligned, a pitch of 32-byte units), the source one it can read as a texture (its pitch exactly its
 * width, up to 2048 x 2048). Pixel p of the destination reads the source at left + (p - dl + 0.5) x sw / dw. */
/* .667 (board, .666: VXTLP's windowed Present, a 256 x 256 back buffer stretched a few pixels onto the screen, 273 Blts of 8.5 ms each by
 * the CPU: the clip list of a window kept every such Blt off the engine): with a clip list (n rectangles inside dr, at most 64) the one
 * mapping of dr onto sr is drawn as one quad a rectangle, each with the texture coordinates of its own edges on that mapping (the mapping
 * is linear, so a pixel reads the same source pixel as in the whole quad). n 0: dr itself. */
int VX_D3D_stretch_n(const vx3dn_surface *dst,const RECT *dr,const vx3dn_surface *src,const RECT *sr,const RECT *clip,DWORD n);
/* .677 (review of .673, 2): a recovered engine reset after the quad's packets were taken is no proof the copy landed: a loss for a stretch
 * (a reset with none taken goes through the queue's retry as before; general Direct3D draws keep their policy) */
static uint32_t stretch_submit(void *ctx,const vx3dn_packet *p) {uint32_t rc=native_submit(ctx,p);return rc==VX3DN_RECOVERED?VX3DN_LOST:rc;}
static uint32_t stretch_submit_n(void *ctx,const vx3dn_packet *p,uint32_t n,uint32_t *done) {uint32_t rc=native_submit_n(ctx,p,n,done);return rc==VX3DN_RECOVERED&&*done?VX3DN_LOST:rc;}
/* .816 (review): VX_D3D_stretch (no caller: the Blt path calls VX_D3D_stretch_n) deleted */
int VX_D3D_stretch_n(const vx3dn_surface *dst,const RECT *dr,const vx3dn_surface *src,const RECT *sr,const RECT *clip,DWORD n) {
 vx3dn_info info={0};vx_d3d_services s;uint32_t fp[VX_FPSAVE],rc,by;vx3dn_rect r;float uv[4],sw,sh,dw,dh;vx3dn_surface t;DWORD i;
 if(!dst||!src||!dr||!sr||!shared_hal)return VX2D_SKIP;
 t=*src;by=t.format==VX3DN_RGB565?2:4;
 t.format=src->format==VX3DN_RGB565?VX3DN_TEX_RGB565:src->format==VX3DN_XRGB8888?VX3DN_TEX_XRGB8888:0;
 if(!t.format||dst->format!=src->format||!t.width||!t.height||t.width>2048||t.height>2048||t.pitch!=((t.width*by<32?32UL:t.width*by)+31UL&~31UL)||(t.offset&255))return VX2D_SKIP; /* .726 (outside review of .723): the sampler's own row step, the width's bytes rounded up to 32 (tex_pitch); the width's bytes exactly refused a 39-pixel source of pitch 160 and would have misread one of 156 */
 if(!dst->width||!dst->height||dst->width>2048||dst->height>2048||(dst->pitch&31)||dst->pitch>0x7FE0UL||(dst->offset&255)||dst->width*by>dst->pitch)return VX2D_SKIP; /* .900A (S187) */
 if(dr->left<0||dr->top<0||dr->right>(LONG)dst->width||dr->bottom>(LONG)dst->height||dr->right<=dr->left||dr->bottom<=dr->top)return VX2D_SKIP;
 if(sr->left<0||sr->top<0||sr->right>(LONG)t.width||sr->bottom>(LONG)t.height||sr->right<=sr->left||sr->bottom<=sr->top)return VX2D_SKIP;
 {uint32_t de=dst->offset+dst->pitch*dst->height,se=t.offset+t.pitch*t.height;if(dst->offset<se&&t.offset<de)return VX2D_SKIP;} /* one surface, or overlapping ones */
 if(n>64||(n&&!clip))return VX2D_SKIP;
 for(i=0;i<n;i++)if(clip[i].left<dr->left||clip[i].top<dr->top||clip[i].right>dr->right||clip[i].bottom>dr->bottom||clip[i].right<=clip[i].left||clip[i].bottom<=clip[i].top)return VX2D_SKIP;
 if(!cb_enter())return VX2D_SKIP;
 /* .810 (review of .809, second pass #18): draws another process holds are not this stretch's to send (the quad sends what is held first):
  * a dead holder's are dropped, this process's go first as before, a live other one's leave the stretch to the CPU */
 if(vx_d3d_held()){if(hold_dead()){vx_d3d_hold_drop();hold_why[6]++;}else if(!hold_is_me()){cb_leave();return VX2D_SKIP;}
  else{vx_d3d_hold_stat[4]++;if(hold_send_here()){cb_leave();return VX2D_LOST;}}} /* .868 (fresh review of .868): a failed send answers LOST, as VX_D3D_hold_sync's callers do */ /* .868 (CRITIQUE_R8_866 unsure item): this process's held packets sent first, by their own submit (through stretch_submit_n an engine reset in them read as a loss of that context) */
 if(!call(VX_IOCTL_3DN_INFO,0,0,&info,sizeof(info))||!info.ready||!native_surface(dst,&info)||t.offset>=info.fb_bytes||t.height>(info.fb_bytes-t.offset)/t.pitch){cb_leave();return VX2D_SKIP;}
 save_fp(fp);
 sw=(float)(sr->right-sr->left);sh=(float)(sr->bottom-sr->top);dw=(float)(dr->right-dr->left);dh=(float)(dr->bottom-dr->top);
 uv[0]=((float)sr->left+0.5F*sw/dw)/(float)t.width;uv[2]=((float)sr->right+0.5F*sw/dw)/(float)t.width;
 uv[1]=((float)sr->top+0.5F*sh/dh)/(float)t.height;uv[3]=((float)sr->bottom+0.5F*sh/dh)/(float)t.height;
 /* .630: the nearest pixel as the CPU's stretch picks it: its index is floor((2n + 1) x sw / (2 x dw)), so a centre that falls exactly between
  * two source pixels (every pixel of a 2:1 shrink) takes the later one. Board (VX855, .629): sampled exactly between, the engine's choice
  * differed from the CPU's in a fifth of the picture's pixels. A sixteenth of a source pixel further settles it. */
 /* .639 (review: the sixteenth was added at every ratio, and where no centre falls exactly between two source pixels it moved some over
  * a boundary: 32 to 31 wide, destination 14, centre 14.968 became 15.030). With sw = g a and dw = g b (g their greatest common divisor)
  * a centre (2n + 1) a / (2 b) is on a boundary only when a is even, and every other centre is at least 1 / (2 b) from one: the push is
  * made only when a is even, and is half that distance at most (a sixteenth for 2:1, where the board proved it). Each axis by itself. */
 {uint32_t gx=(uint32_t)sw,gy=(uint32_t)sh,q;float ex=0.0F,ey=0.0F;
  for(q=(uint32_t)dw;q;){uint32_t m=gx%q;gx=q;q=m;}for(q=(uint32_t)dh;q;){uint32_t m=gy%q;gy=q;q=m;}
  if(!(((uint32_t)sw/gx)&1U)){ex=0.25F/(float)((uint32_t)dw/gx);if(ex>0.0625F)ex=0.0625F;}
  if(!(((uint32_t)sh/gy)&1U)){ey=0.25F/(float)((uint32_t)dh/gy);if(ey>0.0625F)ey=0.0625F;}
  uv[0]+=ex/(float)t.width;uv[2]+=ex/(float)t.width;uv[1]+=ey/(float)t.height;uv[3]+=ey/(float)t.height;}
 memset(&s,0,sizeof(s));s.submit=stretch_submit;s.submit_n=stretch_submit_n; /* .677 (review of .673, 2) */
 if(!n){r.left=dr->left;r.top=dr->top;r.right=dr->right;r.bottom=dr->bottom;rc=vx_d3d_quad(dst,&r,&t,uv,&s,info.generation);}
 else for(i=0,rc=0;i<n&&!rc;i++){float cu[4]; /* .667: this rectangle's edges on the whole quad's mapping */
  cu[0]=uv[0]+(uv[2]-uv[0])*((float)(clip[i].left-dr->left)/dw);cu[2]=uv[0]+(uv[2]-uv[0])*((float)(clip[i].right-dr->left)/dw);
  cu[1]=uv[1]+(uv[3]-uv[1])*((float)(clip[i].top-dr->top)/dh);cu[3]=uv[1]+(uv[3]-uv[1])*((float)(clip[i].bottom-dr->top)/dh);
  r.left=clip[i].left;r.top=clip[i].top;r.right=clip[i].right;r.bottom=clip[i].bottom;rc=vx_d3d_quad(dst,&r,&t,cu,&s,info.generation);}
 restore_fp(fp);cb_leave();
 /* .677 (review of .673, 1): a rectangle drawn before one that failed (or a loss) must not be drawn again by the CPU under its own sampling:
  * DONE every rectangle submitted, SKIP nothing issued (the CPU's copy then), LOST a partial or uncertain result */
 if(!rc)return VX2D_DONE;
 if(rc==VX_D3D_SURFACELOST||(n&&i>1))return VX2D_LOST;
 return VX2D_SKIP;
}
/* v10.166: a flip moves surface memory between the surfaces of a chain (DirectDraw swaps their video memory), so a cached offset would draw into
 * what is now the front buffer. Re-read the local object's memory at each use; size, pitch and format must not have changed. */
/* v10.182: why a context was marked lost (HAL diagnostics lost_why / lost_value; VXDX7 prints them). Low byte: 1 VxD not ready, 2 mode
 * generation changed, 3 already lost; follow(): 0x10 no object, 0x11 object INVALID flag, 0x12 memory below the frame buffer, 0x13 not
 * 256-byte aligned, 0x14 beyond the usable frame buffer; bit 8 = it was the depth surface. lost_value = the offset (or fpVidMem). */
/* .843 (REVIEW_841K 10b 2): surfaces DirectDraw has freed whose forget could not get the lock in 2 s with the queue full: marked here
 * without the lock (each mark reserved by its process, its fields written, the pointer last), checked by follow() and resolve before
 * anything reads the surface, and forgotten by the next lock holder (forget_drain). Before, the slot stayed and was read as freed memory */
#define FG 16
static volatile LONG fg_res[FG],fg_ptr[FG],fg_n;static volatile uint32_t fg_sh[FG],fg_sl[FG],fg_sc[FG],fg_so[FG]; /* .849: fg_so the video offset (15a) */
static int fg_has_h(uint32_t key,uint32_t h); /* .850 (33b) */
/* .851 (REVIEW_850B 37k): the forget queue (fq_*, where a destroy that could not have the lock goes) as well as the marks (fg_*): one
 * pending count each, so the empty case is one load */
extern volatile LONG fq_ptr[],fq_n;extern volatile uint32_t fq_sh[];
static int fg_has(uint32_t key) {uint32_t k;if(!key)return 0;if(fg_n)for(k=0;k<FG;k++)if((uint32_t)fg_ptr[k]==key)return 1;if(fq_n)for(k=0;k<32;k++)if((uint32_t)fq_ptr[k]==key)return 1;return 0;}
static int fg_has_h(uint32_t key,uint32_t h) {uint32_t k;if(!key)return 0;if(fg_n)for(k=0;k<FG;k++)if((uint32_t)fg_ptr[k]==key&&(!h||!fg_sh[k]||fg_sh[k]==h))return 1;if(fq_n)for(k=0;k<32;k++)if((uint32_t)fq_ptr[k]==key&&(!h||!fq_sh[k]||fq_sh[k]==h))return 1;return 0;} /* .850 (33b): the slot's own handle too (the key alone can be a dead address used again) */
static uint32_t fw_ok[2]; /* .900A (R10-402): keys follow() probed, valid until a surface is forgotten */
static int follow(uint32_t key,vx3dn_surface *d) {
 /* v10.167: only the memory address is read. After a flip the back buffer holds the primary's memory description, whose size fields
  * DirectDraw leaves empty (VXDX7 --flip, v10.166: every second frame was drawn into the buffer just shown); size, pitch and format are
  * the chain's and stay as bound. */
 DDRAWI_DDRAWSURFACE_LCL *s=(DDRAWI_DDRAWSURFACE_LCL *)key;uint32_t off,limit;
 if(!d->format)return 1;
 if(!key||!shared_hal||fg_has(key)||(key!=fw_ok[0]&&key!=fw_ok[1]&&(IsBadReadPtr(s,sizeof(*s))||!s->lpGbl||IsBadReadPtr(s->lpGbl,sizeof(*s->lpGbl))))||!s->lpGbl){note_lost(0x10,key);return 0;}
 if(key!=fw_ok[0]&&key!=fw_ok[1]){fw_ok[1]=fw_ok[0];fw_ok[0]=key;} /* (the two last probed keys skip the probe until a surface is forgotten: forget_locked clears them) */ /* .843: fg_has */ /* .900A (CRITIQUE_R17C R10-402): the local and global parts probed first, as every other reader of a bound surface does */
 if((s->dwFlags&DDRAWISURF_INVALID)||(s->lpGbl->dwGlobalFlags&DDRAWISURFGBL_MEMFREE)){note_lost(0x11,s->lpGbl->fpVidMem);return 0;} /* .900A (CRITIQUE_R17D R10-416): memory freed: not followed into a stale fpVidMem */
 if(s->lpGbl->fpVidMem<shared_hal->vramLinear){note_lost(0x12,s->lpGbl->fpVidMem);return 0;}
 off=s->lpGbl->fpVidMem-shared_hal->vramLinear;limit=shared_hal->vramSize;if(limit>VX_FB_LIMIT)limit=VX_FB_LIMIT;
 if(off&255){note_lost(0x13,off);return 0;}
 if(off>=limit||!d->pitch||(d->height*d->pitch>limit-off)){note_lost(0x14,off);return 0;} /* .861 (SPD861, REVIEW_860C 64g): a multiply (the bound height at most 2048, the pitch under 32 KB: no overflow), the same answer */
 d->offset=off;return 1;
}
/* v10.168: a CreateSurfaceEx handle names memory, not a DirectDraw object: on a flip DirectDraw 7 swaps the chain's handles together with their
 * memory and the runtime then sends D3DDP2OP_SETRENDERTARGET with the back buffer's new handle (VXDX7 --flip, v10.166/167: following the
 * handle's object drew every second frame into the buffer being shown). Only targets bound by object (ContextCreate, no handle yet) follow it. */
static void follow_targets(context_slot *c) {
 if(c->core.lost)return;
 if(!c->core.target_handle&&(c->target_key||c->core.target.format)&&!follow(c->target_key,&c->core.target)){c->core.lost=1;c->lost_tr=0;note_lost(0x28,c->target_key);return;} /* .649: an unbound target (key 0, no description) stays unbound; .866 (REVIEW_865B 71d): counted, why 28 (it was the one loss not recorded) */
 if(!c->core.depth_handle&&!follow(c->depth_key,&c->core.depth)){c->core.lost=1;c->lost_tr=0;note_lost(0x29,c->depth_key);} /* .866 (71d): counted, why 29 (was lost_why | 100 with no count) */
}
/* v10.185: a texture is re-read from its surface object at each use. Its memory can arrive after CreateSurfaceEx (DDSCAPS_ALLOCONLOAD, the
 * DirectX 3/5 IDirect3DTexture::Load path: the DirectX 5 SDK's Tunnel) and the recorded description was then empty or stale. */
/* E791 (board, E790 on the VX855 and VX900: with the DirectX 8 interface on, the textured draws were left out, reason 400 "texture not
 * samplable", with the texture's handle bound and its CreateSurfaceEx accepted): what Direct3D 8 passes to CreateSurfaceEx is only good
 * during that call for a video-memory texture too, as for the buffers (vx_d3d_dx8.inc), and every later use read the surface again
 * through the kept pointer (resolve, the mip levels, the cube faces, the render-target form, the colour key). For a DirectX 8 context's
 * call (dx8_live) nothing is read through that pointer any more: the description CreateSurfaceEx stored is used, and what else the draws
 * need is kept here from that call: the mip levels' places, a cube map's faces, the render-target form, the raw format. */
/* .801 (outside review of E792, I5, O2): 2048 records (512: a 513th texture was registered with success and then never loaded or
 * mipmapped; now CreateSurfaceEx fails when no record is free). A surface's slot names its record (tx), so a draw no longer searches the
 * table; a record whose handle, owner or DirectDraw local no longer match is not the slot's.
 * .801B (review of .801): the tables stay in the DLL's own data, which every process sees at one address (the DLL is linked shared):
 * .801 allocated them from the calling process's heap and kept the pointer in that shared data, so a second Direct3D program, DDHELP
 * destroying a dead program's surfaces, or the reclaim in another process read and wrote the first program's address in its own
 * address space (the fault .659 fixed for the Blt staging block). */
#define TXK (SURFACE_BLOCKS*BLOCK_SURFACES) /* .817 (advisor's .817 review, section 1: 2,048 records were the next wall after 16,384 slots, the same
 * 8007000E): one record a slot, at the slot's own place in the pool (slot_ix), so a texture with a slot always has its record (the 0x17
 * failure is gone) and nothing searches for one */
typedef struct {uint32_t owner,local,handle,flags,raw,nm,moff[12],nf,foff[6];vx3dn_surface td;uint32_t w0,h0;} txk_t; /* .803: w0, h0 the top level's size */ /* flags: 1 kept, 2 a render-target texture, 4 a cube map, 8 a DXT chain whose top block holds every level, 16 a DXT chain without that block (one level is sampled) */
static txk_t txk[TXK];
/* dx8_live (declared above), E788: the DrawPrimitives2 call being worked on is a DirectX 8 context's (set around dx8_dp2, under the callback lock) */
static uint32_t txk_hi; /* .817: records are set below this place only (the walks over every record stop there) */
/* .843 (REVIEW_841K 9a B1): the records' change count: odd while one is written (every writer holds the callback lock), so a reader
 * without the lock (VX_D3D_dxt_chain_of after a timeout) can tell a record it read whole from one it read half changed */
static volatile LONG txk_gen;
uint32_t vx_d3d_txk_retry;
/* .844 (REVIEW_843 1b, REVIEW_841K 9c P4): the DXT chains' lower levels by their place in video memory, so a level's Lock and Unlock find
 * their chain with a probe or two (they scanned up to 16,384 records each, and waited up to 100 ms for the lock). An entry is the
 * level's offset and its record and level (ref: record + 1 << 4 | level; 0 an empty slot); entries are never taken out: one whose
 * record no longer holds that level is passed over (and its slot taken again), and the table is rebuilt from the records when it
 * fills. Written by txk_set only, inside the change count (readers without the lock check it as for the records). */
#define TXH 32768U /* (.844 review: 8,192 filled with about 700 mip-mapped DXT textures) */
static uint32_t txh_off[TXH],txh_ref[TXH],txh_n,txh_over;uint32_t vx_d3d_txh_stat[3]; /* [0] lookups, [1] probes, [2] rebuilds */
static uint32_t txh_h(uint32_t off) {return (uint32_t)((off>>8)*2654435761UL)>>17&(TXH-1);} /* .845 (the owner): 17, so a 32-bit product's top 15 bits reach all 32,768 slots (19 used the first 8,192 only; the 32-bit cast keeps the host's 64-bit product the same) */
static int txh_live(uint32_t ref,uint32_t off) {const uint32_t i=(ref>>4)-1,l=ref&15;const txk_t *e;if(!ref||i>=TXK)return 0;e=&txk[i];return e->handle&&(e->flags&8)&&l>=1&&l<e->nm&&l<12&&e->moff[l]==off;}
#define TXK_W0() InterlockedExchange(&txk_gen,txk_gen|1)
static void txk_settle(void) {if(txk_gen&1)InterlockedExchange(&txk_gen,(txk_gen+1)&~1L);} /* .894 (R10-333): table_repair's, under the callback lock (no writer) */
#define TXK_W1() InterlockedExchange(&txk_gen,(txk_gen+1)&~1L) /* .843 (review of .843 #7): odd and even by force (a writer killed between them left the count odd for good); writers hold the lock */
static void txk_drop(const surface_slot *s) {TXK_W0();txk[slot_ix(s)].handle=0;TXK_W1();}
static txk_t *txk_of(const surface_slot *s,uint32_t owner,uint32_t local) {txk_t *e;if(!s||!s->tx||s->tx>TXK)return 0;e=&txk[s->tx-1];return e->handle==s->handle&&e->owner==owner&&e->local==local?e:0;}
static void txk_forget(uint32_t owner,uint32_t local) {uint32_t i;TXK_W0();for(i=0;i<txk_hi;i++){txk_t *e=&txk[i];if(!e->handle)continue;
 if(local?(e->local==local&&(!owner||e->owner==owner)):e->owner==owner)e->handle=0;}TXK_W1();} /* .817: a process's or a DirectDraw local's records (a handle's go with its slot: txk_drop) */
static uint32_t mips_of(DDRAWI_DDRAWSURFACE_LCL *l,uint32_t *off,uint32_t max);
static uint32_t faces_of(DDRAWI_DDRAWSURFACE_LCL *l,uint32_t *off);
/* .801 (outside review of E792, T1/T2): whether a DXT chain's top level has the block that holds every level. CreateSurface's mark says
 * so. .801B (review of .801): for the DirectX 7 path the mark alone (.801 also took a top block large enough anyway, but nothing copies
 * the levels there for an unmarked chain: dxt_publish goes by the mark, and so do a DirectX 8 default-pool texture's Lock and Unlock).
 * For a DirectX 8 texture (dx8), should Direct3D 8 not pass the mark on to CreateSurfaceEx: a level 1 that lies exactly one
 * whole-chain block after level 0 with the chain feature on (DirectDraw's heap gives a list's blocks one after another);
 * vx_d3d_dx8_tb[15] counts the chains taken by that last rule. */
/* .853 (REVIEW_852A 42d, the 40d decision; VXDX8 16): any texture's mip chain is given the block that holds every level (CreateSurface),
 * not only a DXT one. A DXT chain's levels are read from that block always (the sampler finds them itself); another chain's levels are read
 * where they lie when the heap put each above level 0 within the 16 MB the engine's level offsets reach (chain_placed), and otherwise
 * from the block, where each lower level is copied at Unlock and Blt (vx_ddraw.c dxt_publish). Level l's place in the block: DXT levels
 * packed as the sampler reads them; any other level on a 256-byte boundary (the engine's level offsets are in 256-byte units). */
uint32_t VX_D3D_chain_level(uint32_t raw,uint32_t w0,uint32_t h0,uint32_t l) {uint32_t k,o=0;
 for(k=0;k<l&&k<16;k++){const uint32_t w=w0>>k?w0>>k:1,h=h0>>k?h0>>k:1,b=VX_D3D_texture_pitch(raw,w)*VX_D3D_texture_rows(raw,h);o+=VX_RAW_IS_DXT(raw)?b:(b+255UL)&~255UL;}
 return o;}
static int chain_placed(const uint32_t *off,uint32_t n) {uint32_t l;for(l=1;l<n;l++)if(off[l]<=off[0]||((off[l]-off[0])&255)||((off[l]-off[0])>>8)>=0x10000UL)return 0;return 1;}
uint32_t vx_d3d_chain_moved; /* .853 (42d): mip chains looked up for a draw and drawn from their block (lower levels the heap put out of the engine's reach; QueryPhases 946) */
static int dxt_chain_has(DDRAWI_DDRAWSURFACE_LCL *root,uint32_t raw,uint32_t w,uint32_t h,uint32_t n,const uint32_t *moff,int dx8) {
 uint32_t all;
 if(root->dwReserved1==VX_DXTCHAIN)return 1;
 if(!dx8)return 0;
 all=VX_D3D_chain_level(raw,w,h,n);
 if(n>1&&moff[1]>moff[0]&&moff[1]-moff[0]==((all+255UL)&~255UL)){vx_d3d_dx8_tb[15]++;return 1;}
 return 0;
}
static uint32_t txh_full; /* .880 (R10-112): txh_ins found no slot during this rebuild */
static void txh_ins(uint32_t i,uint32_t l) {
 const uint32_t off=txk[i].moff[l],ref=((i+1)<<4)|l;uint32_t h=txh_h(off),k;
 for(k=0;k<TXH;k++,h=(h+1)&(TXH-1)){if(!txh_ref[h]){txh_off[h]=off;txh_ref[h]=ref;txh_n++;return;}
  if(txh_off[h]==off||!txh_live(txh_ref[h],txh_off[h])){txh_off[h]=off;txh_ref[h]=ref;return;}} /* (a stale slot taken again) */
 txh_over=1;txh_full=1; /* full of live levels: lookups scan the records, as .843 did */
}
static void txh_untrust(void) {txh_over=1;} /* .880 (R10-112): the takeover's repair: a rebuild a dead holder left half done is not trusted (lookups scan the records until the next complete one) */
static void txh_put(uint32_t i) {
 static uint32_t puts;uint32_t l,j;const uint32_t n=txk[i].nm<12?txk[i].nm:12;
 if(txh_over&&(++puts&1023))return; /* (scanning: a rebuild tried every 1,024 records only) */
 if(txh_over||txh_n+n>TXH*3/4){ /* full: rebuilt from the records (stale entries dropped) */
  txh_over=1;txh_full=0;memset(txh_ref,0,sizeof(txh_ref));txh_n=0;vx_d3d_txh_stat[2]++; /* .880 (R10-112): scanning until the rebuild is complete (a call killed in it left a partial lookup trusted) */
  for(j=0;j<txk_hi&&j<TXK;j++)if(j!=i&&txk[j].handle&&(txk[j].flags&8)){const uint32_t m=txk[j].nm<12?txk[j].nm:12;for(l=1;l<m;l++)if(txk[j].moff[l])txh_ins(j,l);}
  if(!txh_full&&txh_n<=TXH/2)txh_over=0;} /* (still half full of live levels: the records scanned, no rebuild at every record) */
 for(l=1;l<n;l++)if(txk[i].moff[l])txh_ins(i,l);
}
/* .817: the slot's own record (slot_ix) */
static void txk_set(uint32_t owner,uint32_t local,DDRAWI_DDRAWSURFACE_LCL *root,surface_slot *slot) {
 const uint32_t h=root->lpSurfMore->dwSurfaceHandle,i=slot_ix(slot);txk_t *e=&txk[i];uint32_t f=0;const DDPIXELFORMAT *pf;
 TXK_W0();if(i>=txk_hi)txk_hi=i+1;
 memset(e,0,sizeof(*e));e->owner=owner;e->local=local;e->handle=h;e->flags=1;
 pf=(root->dwFlags&DDRAWISURF_HASPIXELFORMAT)?&root->lpGbl->ddpfSurface:&shared_hal->ddpf;if(VX_D3D_format(pf,&f))e->raw=f;
 e->nm=mips_of(root,e->moff,12);e->w0=root->lpGbl->wWidth;e->h0=root->lpGbl->wHeight;
 if(e->raw&&VX_RAW_IS_DXT(e->raw)&&e->nm>1)e->flags|=dxt_chain_has(root,e->raw,root->lpGbl->wWidth,root->lpGbl->wHeight,e->nm,e->moff,1)?8:16;
 if(root->lpSurfMore->ddsCapsEx.dwCaps2&DDSCAPS2_CUBEMAP){e->flags|=4;e->nf=faces_of(root,e->foff);}
 if(VX_D3D_surface_target(root,&e->td)==2)e->flags|=2;
 if(!(e->flags&(2|8|16))&&e->raw&&!VX_RAW_IS_DXT(e->raw)&&e->nm>1&&!(root->lpSurfMore->ddsCapsEx.dwCaps2&DDSCAPS2_CUBEMAP)&&!chain_placed(e->moff,e->nm)&&dxt_chain_has(root,e->raw,root->lpGbl->wWidth,root->lpGbl->wHeight,e->nm,e->moff,1)){
  e->flags|=8;} /* .853 (42d): another chain, 8 only when its levels are read from the block (lower levels copied there); not a render-target texture (the engine's drawing into a lower level would never reach the copy) */
 if(e->flags&8)txh_put(i); /* .844 */
 TXK_W1();slot->tx=i+1;
}
/* .821 (outside review of 818B, S3): the context's surface table found once per DrawPrimitives2 (dp2_source.tb), not at each texture's
 * resolve, mip chain, cube and colour key: no call inside DrawPrimitives2 makes or frees a table (only CreateSurfaceEx makes one) */
/* .843 (REVIEW_841K part 1: GTA3's walls left out, "texture not samplable" 0400): why a texture's handle did not resolve, and the
 * texture CreateSurfaceEx / DestroySurface history (QueryPhases 796-907, VXD3DMON). vx_d3d_rw: [0] no slot, [1] a DirectX 8 slot with no
 * description taken by the no-memory path (fpVidMem 0) and not describable yet, [2] a DirectX 8 slot with no description otherwise, [3] the
 * surface read refused (not DirectX 8), [4] a system-memory CreateSurfaceEx on a handle whose slot is another (video) surface's: left alone
 * (.842 cleared it), [5] a system-memory CreateSurfaceEx that cleared its own slot, [6] no-memory slots described at their first use
 * (.843's fix), [7] the last handle that did not resolve. cse_ring: kind (1 video, 2 no memory, 3 system memory, 4 DestroySurface; | 0x100
 * the slot was found, | 0x200 it was cleared), handle, caps, caps2, fpVidMem, tick; cse_n the count. */
uint32_t vx_d3d_rw[8],vx_d3d_cse[256][6],vx_d3d_cse_n; /* .849 (REVIEW_848C 15a): 256 kept (16 before: none of the failing handle's events was among them) */
/* QueryPhases 812-907: 16 entries in order, the last handle that did not resolve (rw[7]) its own when it has any, else the last 16 */
void vx_d3d_cse_pick(DWORD *o) {uint32_t n=vx_d3d_cse_n,h=vx_d3d_rw[7],k,m=0,pick[16],lo=n>256?n-256:0;
 if(h)for(k=n;k>lo&&m<16;k--)if(vx_d3d_cse[(k-1)&255][1]==h)pick[m++]=k-1;
 if(!m)for(k=n;k>lo&&m<16;k--)pick[m++]=k-1;
 for(k=0;k<96;k++)o[k]=0;for(k=0;k<m;k++){uint32_t q;const uint32_t *e=vx_d3d_cse[pick[m-1-k]&255];for(q=0;q<6;q++)o[k*6+q]=e[q];}}
static void cse_ev(uint32_t kind,uint32_t h,uint32_t caps,uint32_t caps2,uint32_t vid) {uint32_t *e=vx_d3d_cse[vx_d3d_cse_n++&255];e[0]=kind;e[1]=h;e[2]=caps;e[3]=caps2;e[4]=vid;e[5]=GetTickCount();}
/* .843 (REVIEW_841K part 1, path 1): a DirectX 8 texture whose memory came after CreateSurfaceEx (its slot taken with no description) is
 * described at its first use after all: only while it was never described, under the callback lock, and only when the kept pointer
 * still names this handle in video memory (E791's rule, nothing read through the pointer, stays for every slot CreateSurfaceEx described) */
static int aol_describe(const context_slot *c,surface_slot *s) {
 DDRAWI_DDRAWSURFACE_LCL *l=(DDRAWI_DDRAWSURFACE_LCL *)s->native_key;vx3dn_surface d;
 if(!s->aol||!l||fg_has((uint32_t)l)||IsBadReadPtr(l,sizeof(*l))||!l->lpSurfMore||IsBadReadPtr(l->lpSurfMore,sizeof(*l->lpSurfMore))||!l->lpGbl||IsBadReadPtr(l->lpGbl,sizeof(*l->lpGbl)))return 0;
 if(l->lpSurfMore->dwSurfaceHandle!=s->handle||!l->lpGbl->fpVidMem||!(l->ddsCaps.dwCaps&DDSCAPS_VIDEOMEMORY)||!(l->ddsCaps.dwCaps&DDSCAPS_TEXTURE))return 0;
 if((l->dwFlags&DDRAWISURF_INVALID)||(l->lpGbl->dwGlobalFlags&DDRAWISURFGBL_MEMFREE))return 0; /* .900A (CRITIQUE_R17D R10-416): a lost surface or one whose memory was freed is not described from its stale fpVidMem (the fallback and line 2564's look test both) */
 if(!VX_D3D_surface(l,&d))return 0;
 s->desc=d;s->aol=0;txk_set(c->owner,c->local,l,s);vx_d3d_rw[6]++;return 1;
}
/* .850 (33c): a draw's "no slot": what its tombstone says, or a walk of its table for the handle */
static void ns_note(surface_table *tb,uint32_t h) {const uint32_t i=SF_HIX(h)>>2;
 if(tb&&tomb[i].h==h&&tomb[i].l==tb->local&&tomb[i].why&&tomb[i].why<7){vx_d3d_nswhy[tomb[i].why]++;vx_d3d_nslast[0]=h;vx_d3d_nslast[1]=tomb[i].why;vx_d3d_nslast[2]=tomb[i].by;vx_d3d_nslast[3]=tomb[i].off;vx_d3d_nslast[4]=tomb[i].tick;return;}
 if(!tb){vx_d3d_nswhy[9]++;return;}
 {uint32_t j;for(j=0;j<tb->blocks*BLOCK_SURFACES;j++)if(table_at(tb,j)->handle==h){vx_d3d_nswhy[8]++;return;}}
 vx_d3d_nswhy[0]++;vx_d3d_nslast[0]=h;vx_d3d_nslast[1]=0;vx_d3d_nslast[2]=0;vx_d3d_nslast[3]=0;vx_d3d_nslast[4]=GetTickCount();}
static int kept_alive(const context_slot *c,uint32_t key);uint32_t vx_d3d_bound_fb; /* .859 (57c) */
static DDRAWI_DDRAWSURFACE_LCL *holder(DDRAWI_DDRAWSURFACE_LCL *l,uint32_t h);static int dx8_is(const context_slot *c);
/* .861 (REVIEW_859B 60a): the fallback's trace (QueryPhases 1087-1095): the handle, the context's noted handles (tkh, dkh), its keys and
 * the handle each key's object holds now, the step it ended at (1 no object of the bound chains holds the handle, 2 not listed by
 * DirectDraw, 3 lost / freed / no memory, 4 not describable, 9 described: the binding), and the object found */
static int fb_srt; /* .861: set from a SETRENDERTARGET's target resolve to its end (dp2_target_done, the DrawPrimitives2's end): the fallback is tried then only, not for every texture with no record */
uint32_t vx_d3d_fbtr[9];static uint32_t fb_h[2],fb_key[2],fb_ctx[2]; /* [0] a target, [1] a depth surface, for context fb_ctx (the data segment is every process's): the last handle the fallback described and the object holding it (the sync keys the binding by it) */
static uint32_t lcl_h(const DDRAWI_DDRAWSURFACE_LCL *l);
static int resolve(const context_slot *c,surface_table *tb,uint32_t h,vx3dn_surface *out) {
 surface_slot *s=surface_find(tb,h);vx3dn_surface d;
 /* .859 (REVIEW_858A 57c: after Alt+Tab the runtime's SETRENDERTARGET named the depth buffer's handle, whose record DestroySurface had
  * cleared, and every DrawPrimitives2 failed): a DirectX 7 context's own bound target or depth, named by the handle the context noted for
  * it (tkh / dkh), with no record now, is described from the bound object while DirectDraw still lists it and it has its memory back
  * (QueryPhases 1046: how often) */
 /* .861 (REVIEW_859B 60a, T859: the refusal named the TARGET's handle and the fallback never ran: a flip moves a chain's handles with its
  * memory, so the bound object no longer held the named handle): the object that holds the handle now, found through the bound target's
  * and depth's chains (holder: the object, its attachments, theirs; the depth hangs off the back buffer), then the kept objects' */
 if(!s&&fb_srt&&!dx8_live&&h&&c&&!dx8_is(c)){uint32_t *q=vx_d3d_fbtr;DDRAWI_DDRAWSURFACE_LCL *l=0;
  q[0]=h;q[1]=c->tkh;q[2]=c->dkh;q[3]=c->target_key;q[4]=c->depth_key;q[5]=lcl_h((const DDRAWI_DDRAWSURFACE_LCL *)c->target_key);q[6]=lcl_h((const DDRAWI_DDRAWSURFACE_LCL *)c->depth_key);q[7]=1;q[8]=0;
  if(c->target_key)l=holder((DDRAWI_DDRAWSURFACE_LCL *)c->target_key,h);
  if(!l&&c->depth_key)l=holder((DDRAWI_DDRAWSURFACE_LCL *)c->depth_key,h);
  if(!l&&c->kept_tk)l=holder((DDRAWI_DDRAWSURFACE_LCL *)c->kept_tk,h);
  if(!l&&c->kept_zk)l=holder((DDRAWI_DDRAWSURFACE_LCL *)c->kept_zk,h);
  if(l){q[8]=(uint32_t)l;q[7]=2;
   if(kept_alive(c,(uint32_t)l)){q[7]=3;
    if(!IsBadReadPtr(l,sizeof(*l))&&l->lpGbl&&!IsBadReadPtr(l->lpGbl,sizeof(*l->lpGbl))&&!(l->dwFlags&DDRAWISURF_INVALID)&&!(l->lpGbl->dwGlobalFlags&DDRAWISURFGBL_MEMFREE)&&l->lpGbl->fpVidMem){const int zs=(l->ddsCaps.dwCaps&DDSCAPS_ZBUFFER)!=0;q[7]=4;
     if(zs?VX_D3D_surface(l,&d)!=0:VX_D3D_surface_target(l,&d)!=0){q[7]=9;fb_h[zs]=h;fb_key[zs]=(uint32_t)l;fb_ctx[zs]=c->handle;*out=d;vx_d3d_bound_fb++;return 1;}}}}}
 if(!s){vx_d3d_rw[0]++;vx_d3d_rw[7]=h;ns_note(tb,h);return 0;}
 if(fg_has_h(s->native_key,h)){vx_d3d_rw[3]++;vx_d3d_rw[7]=h;return 0;} /* .843 (review of .843 #2): freed, its forget waiting for the lock; .880 (R10-89): every kind (a DirectX 7 target or depth destroyed on another thread was described and drawn to) */
 if(dx8_live){
  if(!s->desc.format&&!aol_describe(c,s)){vx_d3d_rw[s->aol?1:2]++;vx_d3d_rw[7]=h;return 0;}*out=s->desc;return 1;} /* E791: as CreateSurfaceEx stored it */
 if(!s->desc.format||VX3DN_IS_TEX(s->desc.format)) { /* v10.215: every texture format (L8, DXT and bump were kept from their first use) */
  DDRAWI_DDRAWSURFACE_LCL *l=(DDRAWI_DDRAWSURFACE_LCL *)s->native_key;
  if(!l||fg_has((uint32_t)l)||IsBadReadPtr(l,sizeof(*l))||!l->lpGbl||IsBadReadPtr(l->lpGbl,sizeof(*l->lpGbl))||!VX_D3D_surface(l,&d)){vx_d3d_rw[3]++;vx_d3d_rw[7]=h;return 0;}
  s->aol=0;
  /* .801B (review of .801): with the DirectX 8 interface on, what CreateSurfaceEx stored for a texture with a record is not written
   * over from this read (a DirectX 8 context not yet known as one: the pointer may be another surface's by now) */
  if(vx_d3d_dx8_on&&txk_of(s,c->owner,c->local)){*out=d;return 1;}
  s->desc=d;
 }
 *out=s->desc;return 1;
}
/* .726 (outside review of .723): the bound surfaces' identity is taken from their handles only after a bind (the handle or the bound
 * description changed since the last call). A handle registered again for another surface while the first is still bound kept the
 * first as the target, but this re-read the key from the handle after every call and the context then followed the new surface's key */
/* .823B (S9): the five words of a surface description compared as words (memcmp is REPE CMPSB here), twice every DrawPrimitives2 */
static int surf_same(const vx3dn_surface *a,const vx3dn_surface *b) {return a->offset==b->offset&&a->pitch==b->pitch&&a->width==b->width&&a->height==b->height&&a->format==b->format;}
/* .861 (REVIEW_859B 60a b): a DirectX 7 binding's key, the object holding the named handle now (see sync_target_keys) */
static uint32_t bind_key(const context_slot *c,uint32_t key,uint32_t h) {DDRAWI_DDRAWSURFACE_LCL *l;if(!key||!h||dx8_is(c))return key;l=holder((DDRAWI_DDRAWSURFACE_LCL *)key,h);return l?(uint32_t)l:key;}
uint32_t vx_d3d_val_revived; /* .861 (62k): contexts ValidateDevice revived (QueryPhases 1097) */
uint32_t vx_d3d_unbind_byh; /* .861 (60a): bindings set aside because the destroyed surface held their handle (QueryPhases 1096) */
static void sync_target_keys(context_slot *c) {
 surface_table *t;surface_slot *s;int tn,dn;
 if(!c->core.target_handle)return;
 tn=c->core.target_handle!=c->th_sync||!surf_same(&c->core.target,&c->td_sync);
 dn=c->core.depth_handle!=c->dh_sync||!surf_same(&c->core.depth,&c->dd_sync);
 if(!tn&&!dn)return; /* .821 (S3): the table looked up only when a binding changed (it was at every DrawPrimitives2) */
 t=table_find(c->owner,c->local,0);
 /* .855 (REVIEW_854A 51a, T853's Alt+Tab: after the mode change's revive took the depth binding back by its object, the next call found its
  * description changed against the zeroed sync and looked it up by handle 0: the key wiped, so Alt+Tab's revive had nothing): a binding
  * is keyed again from its handle only when it has one; one by object keeps its key */
 /* .859 (57c): a handle with no record that names the object already bound (resolve's fallback) keeps that object as its key */
 /* .861 (REVIEW_859B 60a b): a DirectX 7 binding is keyed by the object that holds the named handle now (holder: a flip moves a chain's
  * handles with its memory; the record's object is the one CreateSurfaceEx was given), and one the fallback described by the object it
  * found; a DirectX 8 context's keys stay its records' (their objects are not read) */
 if(tn){s=surface_find(t,c->core.target_handle);c->target_key=s?bind_key(c,s->native_key,c->core.target_handle):c->core.target_handle==fb_h[0]&&fb_key[0]&&fb_ctx[0]==c->handle?fb_key[0]:(c->core.target_handle==c->tkh?c->target_key:0);c->tkh=c->core.target_handle;c->th_sync=c->core.target_handle;c->td_sync=c->core.target;} /* (the target has its handle here: the function returns without one) */
 if(dn){if(c->core.depth_handle){s=surface_find(t,c->core.depth_handle);c->depth_key=s?bind_key(c,s->native_key,c->core.depth_handle):c->core.depth_handle==fb_h[1]&&fb_key[1]&&fb_ctx[1]==c->handle?fb_key[1]:(c->core.depth_handle==c->dkh?c->depth_key:0);c->dkh=c->core.depth_handle;}
  else if(!c->core.depth.format){c->depth_key=0;c->dkh=0;} /* (review of .855: no depth bound now (SetRenderTarget with none): its key goes too) */
  c->dh_sync=c->core.depth_handle;c->dd_sync=c->core.depth;}
}
static int revive(context_slot *c,const vx3dn_info *info); /* .811 (T1) */
extern uint32_t vx_d3d_revive,vx_d3d_lostst[4];
static int dx8_is(const context_slot *c);static int dx8_pid_is(uint32_t pid);
/* .837 (A2): a DirectX 8 context, or any context of a Direct3D 8 process: during a give-up or a bench its draws are dropped and its calls
 * answer DD_OK (Direct3D 8 stops the program on a SURFACELOST that DirectDraw did not report); its state commands still run */
static int dx8_unmarked(const context_slot *c);
/* .847 (REVIEW_846I 8a): a context already marked DirectX 7 (dx8 2) is not taken as DirectX 8's for its process having touched Direct3D 8
 * once (a launcher's DirectX 8 check, then a Direct3D 7 game): its draws were dropped with DD_OK on Alt+Tab instead of SURFACELOST */
static int d8_soft(const context_slot *c) {return vx_d3d_dx8_on&&(dx8_is(c)||(dx8_unmarked(c)&&dx8_pid_is(c->owner)));}
extern uint32_t vx_d3d_soft_lost,vx_d3d_soft_drops;static uint32_t d8_soft_calls;
static uint32_t unknown(void *ctx,const uint8_t *at,const uint8_t **next) {
 parse_fn f=parse_unknown_get();uint32_t r;
 /* .801 (outside review of E792, C1): and for a context not yet known to be a DirectX 7 one (a DirectX 8 program loads its textures in
  * calls that hold state commands and TEXBLT alone, before the first DirectX 8 command names the context: those went to the runtime's
  * parser and the textures were never loaded). The copy reads only what CreateSurfaceEx left, whoever sends it. */
 if(!f)return VX_D3D_UNPARSED;
 r=(uint32_t)f((LPVOID)at,(LPVOID*)next);
 return r;
}
static uint32_t surface_bytes(DDRAWI_DDRAWSURFACE_LCL *s) {
 uint32_t pitch,h;if(!s||!s->lpGbl)return 0;
 /* Execute buffers use dwLinearSize; ordinary surfaces use pitch*height.
  * Reject overflow before validating command/vertex subranges. */
 if(s->ddsCaps.dwCaps&DDSCAPS_EXECUTEBUFFER)return s->lpGbl->dwLinearSize;
 if(s->lpGbl->lPitch<=0)return 0;pitch=(uint32_t)s->lpGbl->lPitch;h=s->lpGbl->wHeight;
 if(h>0xFFFFFFFFUL/pitch)return 0;return h*pitch;
}
/* v10.153: the runtime passes DirectDraw LOCAL objects to ContextCreate only for a DirectX 7 driver (one that offered CreateSurfaceEx);
 * an older driver gets the DirectDraw global object and IDirectDrawSurface interface pointers (DDRAWI_DDRAWSURFACE_INT). */
static volatile DWORD dx7_handles;
/* v10.155: which form arrives is checked per pointer (the board's execute/TL buffers failed as interfaces): a local object's lpSurfMore
 * starts with a small dwSize, an interface's first word is its vtable, whose first entry is a code address. */
static int is_lcl(const DDRAWI_DDRAWSURFACE_LCL *l) {
 const DDRAWI_DDRAWSURFACE_MORE *m;
 if(!l||IsBadReadPtr(l,sizeof(*l))||!l->lpGbl||IsBadReadPtr(l->lpGbl,sizeof(*l->lpGbl)))return 0;
 m=l->lpSurfMore;
 return !m||(!IsBadReadPtr(m,4)&&m->dwSize>=16&&m->dwSize<=1024); /* an interface's vtable is never NULL */
}
static DDRAWI_DDRAWSURFACE_LCL *surface_lcl(void *p) {
 LPDDRAWI_DDRAWSURFACE_INT i=(LPDDRAWI_DDRAWSURFACE_INT)p;
 if(!p)return 0;
 if(is_lcl((DDRAWI_DDRAWSURFACE_LCL *)p))return (DDRAWI_DDRAWSURFACE_LCL *)p;
 if(!IsBadReadPtr(i,sizeof(*i))&&is_lcl(i->lpLcl))return i->lpLcl;
 return dx7_handles?(DDRAWI_DDRAWSURFACE_LCL *)p:0;
}
/* v10.185: every ContextCreate goes to the event log: reason 0 created, 1 no DirectDraw local object, 2 render target not usable (detail c
 * bits 15:8 = VX_D3D_surface's reason), 3 render target is a depth surface, 4 Z buffer not usable, 5 Z buffer not a depth format, 6 VxD not
 * ready, 7 target/Z pair invalid, 8 target outside the native pool, 9 Z outside it, 10 no free context. a = target caps, b = target size. */
static DWORD create_impl(vx_ddi_create *p) {
 vx3dn_surface t,z;vx3dn_info info={0};uint32_t j,why=0,sw=0;int rtk=0;context_slot *s;DDRAWI_DDRAWSURFACE_LCL *tl=surface_lcl(p->lpDDSLcl),*zl=surface_lcl(p->lpDDSZLcl);
 p->dwhContext=0;p->ddrval=DDERR_INVALIDPARAMS;
 memset(&z,0,sizeof(z));memset(&t,0,sizeof(t));
 /* .837: the engine's back-face cull switch (the VxD's, TEXDBG BC 44B word 2 bits 0-1), read at each context made: VXCULLHW sets it and
  * makes a new device for each value (vx_d3d_core.c vx_d3d_hwcull) */
 {extern uint32_t vx_d3d_hwcull;DWORD in[2],o[8];in[0]=0xBC;in[1]=0x44B;memset(o,0,sizeof(o));
  {const int g=call(VX_IOCTL_3DN_TEXDBG,in,8,o,32)&&(o[0]&0xFF)==0xBC&&o[1]==0x44B;
   if(g){vx_d3d_hwcull=(o[2]&3UL)<=2?o[2]&3UL:0;VX_D3D_switches(o);}}} /* .846 (REVIEW_845C 1a): every switch here too (a Direct3D program need not
   * attach the DLL: DirectDraw maps the HAL in, so HarborBench ran with the switches the program before it read, and texkill stayed off) */ /* .844: TNCULL no longer a switch (always on, T843 4t) */ /* .843 (REVIEW_841K 10b 4): changed only when the call answered (they are shared: one failed call turned both off for every program) */ /* .840: and the T&L's unlit draws culled by the engine (word 2 bit 2) */
 if(!p->lpDDLcl)why=1;
 else if(!(rtk=VX_D3D_surface_target(tl,&t))){why=2;sw=vx_surface_why;} /* v10.456: a render-target texture as its target format */
 else if(VX3DN_IS_DEPTH(t.format))why=3;
 else if(p->lpDDSZLcl&&!VX_D3D_surface(zl,&z)){why=4;sw=vx_surface_why;}
 else if(p->lpDDSZLcl&&!VX3DN_IS_DEPTH(z.format))why=5;
 else if(!call(VX_IOCTL_3DN_INFO,0,0,&info,sizeof(info))||(!info.ready&&!(vx_d3d_dx8_on&&dx8_pid_is(GetCurrentProcessId())))){why=6;p->ddrval=DDERR_SURFACELOST;} /* .837 (A2): a Direct3D 8 process's device is made while 3D is held (the info's sizes stand; its draws are dropped until the lift) */
 else if(!vx_d3d_targets_valid(&t,&z))why=7;
 else if(!native_surface(&t,&info))why=8;
 else if(z.format&&!native_surface(&z,&info))why=9;
 if(!why) {
  for(j=0;j<CONTEXTS;j++)if(!contexts[j].handle)break;
  if(j==CONTEXTS){reclaim_dead();for(j=0;j<CONTEXTS;j++)if(!contexts[j].handle)break;} /* v10.183 */
  if(j==CONTEXTS){why=10;p->ddrval=0x201;}
 }
 event(1,why?(DWORD)p->ddrval:0,why,tl?tl->ddsCaps.dwCaps:0,(tl&&tl->lpGbl)?((DWORD)tl->lpGbl->wWidth<<16|tl->lpGbl->wHeight):0,t.format|sw<<8|z.format<<16);
 if(why)return DDHAL_DRIVER_HANDLED;
 s=&contexts[j];memset(s,0,sizeof(*s));s->owner=GetCurrentProcessId();s->local=(uint32_t)p->lpDDLcl;
 s->target_key=(uint32_t)tl;s->depth_key=(uint32_t)zl;s->tkh=lcl_h(tl);s->dkh=lcl_h(zl);s->rt_tex=rtk==2;
 if(++serial==0)serial=1;s->handle=(serial<<4)|(j+1);
 if(!s->handle)s->handle=j+1;
 tn_putback(); /* .871 (R9-26): vx_d3d_init clears the override: a live context's stages put back first */
 vx_d3d_init(&s->core,&t,z.format?&z:0,info.generation);
 p->dwhContext=s->handle;p->ddrval=DD_OK;return DDHAL_DRIVER_HANDLED;
}
DWORD WINAPI VX_D3D_Create(vx_ddi_create *p) {
 DWORD rc;uint32_t fp[VX_FPSAVE],why,clk=0;if(!p)return DDHAL_DRIVER_NOTHANDLED;
 /* .857 (REVIEW_856A 54a, 854C 53b): the creating thread's FPU checked before the callback lock (its rounds sleep 50 ms apart and block
  * no one here); the verdict published under it below */
 fnsave_(fp);
 {extern uint32_t vx_d3d_fpu_check_r(int,int,uint32_t *);why=vx_d3d_fpu_check_r((int)sse2_hw,5,&clk);if(why==2)fpu_cr0_note();}
 if(!cb_enter()){frstor_(fp);p->dwhContext=0;p->ddrval=DDERR_WASSTILLDRAWING;return DDHAL_DRIVER_HANDLED;}
 /* .736 (the crash write-up, fix 6): a dead program's contexts, surface tables and held draws given back before a new device is made */
 reclaim_dead();if(hold_dead()){vx_d3d_hold_drop();hold_why[6]++;}
 /* .818 (findings after VXCRACK on .816, F1): the creating thread's FPU checked (vx_d3d_fpu_check); emulated, the span kernels go off and
  * MXCSR is no longer touched (vx_d3d_sse2 0), HAL event 45 (why: 1 CR0.EM, 2 x87 slow, 4 STMXCSR faulted). The driver's T&L has SSE2
  * kernels only: a T&L device in such a thread still uses them */
 /* .820 (B6): after the program's x87 state is saved (fnsave), before the first SSE instruction (save_mx's STMXCSR); the verdict the process's */
 fpu_seen[0]++;fpu_seen[5]=clk;{const int slow=fpu_slow_me();if(slow)fpu_retime[0]++;
  if(why){fpu_seen[1]++;fpu_seen[4]=why;fpu_bad_set(why);event(45,why,clk,0,0,0);} /* .857: checked above, before the lock */
  else if(slow)fpu_bad_clear_slow();} /* .875 (REVIEW_874B 87c): this Create timed fast: an earlier slow verdict was a stall */
 save_mx(fp);rc=create_impl(p);restore_fp(fp);diagnostic.creates++;vx_d3d_lostst[3]++;record(1,p->ddrval);cb_leave();
 if(p->ddrval==DD_OK&&p->dwhContext){extern void VX_DD_lock_image(void);VX_DD_lock_image();} /* v10.432; .851 (REVIEW_850B 37w): only for a device made */
 return rc;
}
/* .736 (the crash write-up of .733, fix 2): the destroy callbacks never refuse. They wait for the lock as DestroySurface does (another
 * process's holder up to 200 ms, this process's 20 ms); if it does not come they queue the work (dq_*, done under the lock at the next
 * cb_enter, as the surface forget queue is) and answer DD_OK: DirectDraw's clean-up of a dead program (DDHELP) is never told to retry.
 * Contexts are never cleared without the lock (a live holder may be walking them). dq_kind: 1 a context by handle, 2 every context and
 * table of a process, 3 a DirectDraw object's (by pDDLcl). vx_d3d_dq: [0] queued, [1] done from the queue, [2] queue full (refused) */
#define DQ 16
volatile LONG dq_kind[DQ],dq_a[DQ],dq_t[DQ];uint32_t vx_d3d_dq[4],vx_d3d_dq_reused; /* .870 (CRITIQUE_R9_868 M4): dq_t, a process destroy's token (its ID given to a new process before the drain: skipped, counted) */
static LONG token_of(LONG pid) {int k;for(k=0;k<TOKENS;k++)if(tok_pid[k]==pid)return tok_val[k];return 0;}
static volatile LONG q_dirty=1; /* .851 (37x): a destroy or forget slot claimed since forget_drain's last scan (or one left) */
/* .847 (REVIEW_846I 7c): the lock held by this process (its token, or a token-1 value under this process's ID): a short wait; held by
 * this very thread: none (it cannot be given back while this thread waits) */
static uint32_t cb_patience(LONG o,LONG t) {
 if(o&&(DWORD)cb_htid==GetCurrentThreadId()&&(DWORD)cb_hpid==GetCurrentProcessId())return 0;
 return o==t||(CB_UNATT(o)&&(DWORD)cb_hpid==GetCurrentProcessId())?20U:200U;
}
static int cb_wait(void) {uint32_t n;LONG t=my_token();for(n=0;;n++){LONG o;if(cb_enter())return 1;o=callback_owner;if(n>=cb_patience(o,t))return 0;Sleep(1);}}
/* .737 (fourth review #5): a slot is reserved with its producer's token (0x40000000 | token; token 1, a process the DLL never attached in,
 * 0x7FFFFFFF with its process in dq_rpid), not a bare -1: a producer that died between reserving and filling left the slot unusable for
 * good. The drain gives back a reservation whose producer has ended (vx_d3d_dq[3]). A full queue is no longer answered "still drawing"
 * (DDHELP would retry for ever): dq_post waits for the lock up to 2 s more (dead holders taken over as always), then answers DD_OK and
 * counts the destroy as lost (vx_d3d_dq[2]); a dead program's contexts and tables are still reclaimed at the next device (reclaim_dead) */
volatile LONG dq_rpid[DQ];
#define DQ_RES 0x40000000L
#define DQ_RES1 0x7FFFFFFFL
static int dq_put(LONG kind,LONG a) {uint32_t k;LONG t=my_token(),r=t!=1?(DQ_RES|(t&0x3FFFFFFFL)):DQ_RES1;
 /* .810 (review of .809, second pass #26): a token-1 producer claims dq_rpid first (a producer that died between reserving the slot and
  * writing its process left a reservation no drain could give back); the drain gives back a dq_rpid whose producer died before reserving */
 const LONG me=(LONG)GetCurrentProcessId();
 InterlockedExchange(&q_dirty,1); /* .851: before any claim too (a producer dying between its claim and the mark left a slot unscanned) */
 for(k=0;k<DQ;k++){
  if(r==DQ_RES1){if(vx_cas(&dq_rpid[k],me,0)!=0)continue;if(vx_cas(&dq_kind[k],r,0)!=0){vx_cas(&dq_rpid[k],0,me);continue;}} /* .851 (REVIEW_850B 37l): the claim given back only if still this producer's */
  else{if(vx_cas(&dq_kind[k],r,0)!=0)continue;dq_rpid[k]=me;}
  InterlockedExchange(&q_dirty,1);dq_a[k]=a;dq_t[k]=kind==2?token_of(a):0;InterlockedExchange(&dq_kind[k],kind);InterlockedExchange(&q_dirty,1);vx_d3d_dq[0]++;return 1;}
 return 0;}
static void dq_do(LONG kind,uint32_t a);
/* the destroy callbacks' answer when the lock could not be had: queued, or after a longer wait done here, or lost; never a refusal */
static volatile LONG dq_lost_h[8]; /* .880 (R10-111): context destroys that found the queue full and the lock held for 2 s */
static HRESULT dq_post(LONG kind,LONG a) {uint32_t n;const LONG t0=kind==2?token_of(a):0;
 if(dq_put(kind,a))return DD_OK;
 {const LONG tm=my_token();for(n=0;n<2000;n++){if(cb_enter()){const LONG tn=kind==2?token_of(a):0;if(tn&&tn!=t0)vx_d3d_dq_reused++;else dq_do(kind,(uint32_t)a);cb_leave();return DD_OK;}
  if(!cb_patience(callback_owner,tm))break;Sleep(1);}} /* .882 (CRITIQUE_R12_880B R10-177): this thread holds the lock itself: no 2 s stall (cb_wait's own-thread test) */ /* .875 (R10-46): the queue full: the same token test as the drain (the wait is up to 2 s) */
 if(kind==1&&a){int q;for(q=0;q<8;q++)if(vx_cas(&dq_lost_h[q],a,0)==0){InterlockedIncrement(&dq_lost_n);return DD_OK;}} /* .900A (CRITIQUE_R17C R10-404): not for context 0 (an empty slot's CAS(0,0) counted a slot never drained) */ /* .880 (R10-111): a context's destroy kept (one store) for the next holder of the lock; its slot leaked until the process ended */
 vx_d3d_dq[2]++;return DD_OK;}
static void destroy_ctx_any(uint32_t h);
static void dq_lost_run(void) {int q;for(q=0;q<8;q++){const LONG h=dq_lost_h[q];if(h&&vx_cas(&dq_lost_h[q],0,h)==h){destroy_ctx_any((uint32_t)h);InterlockedDecrement(&dq_lost_n);}}} /* .880 (R10-111): under the lock */
static void hold_end(context_slot *c) {if(vx_d3d_hold_is(&c->core)){hold_why[5]++;if(hold_is_me())(void)hold_send_here();else vx_d3d_hold_drop();}} /* .550 */
static void destroy_ctx(uint32_t h) {context_slot *s=find(h);if(s){hold_end(s);dx8_ctx_gone(s->handle);memset(s,0,sizeof(*s));}}
/* .737 (review audit #11, P8): a context destroy queued while the lock was held is done by whichever process drains the queue; find()
 * matched the drainer's process, so the context was not found, the slot cleared anyway and the context leaked. A handle is (the global
 * serial << 4) | its slot (create_impl), unique across processes: the drain matches on the handle alone */
static void destroy_ctx_any(uint32_t h) {uint32_t j;for(j=0;j<CONTEXTS;j++)if(contexts[j].handle==h&&h){hold_end(&contexts[j]);dx8_ctx_gone(contexts[j].handle);memset(&contexts[j],0,sizeof(contexts[j]));return;}}
static void destroy_pid(uint32_t pid) {uint32_t j;fpu_bad_forget((DWORD)pid); /* .851 (37v) */dx8_buf_forget(0,0,pid);txk_forget(pid,0);parse_unknown_clear(pid);dx8_pid_clear(pid); /* DX8 DDI; .818 (F6) */
 for(j=0;j<CONTEXTS;j++)if(contexts[j].handle&&contexts[j].owner==pid){hold_end(&contexts[j]);dx8_ctx_gone(contexts[j].handle);memset(&contexts[j],0,sizeof(contexts[j]));}
 for(j=0;j<TABLES;j++)if(tables[j].local&&tables[j].owner==pid)table_release(&tables[j]);}
/* .736 (fix 3): a DirectDraw object's tables and contexts by the object (pDDLcl), whatever process calls: DDHELP runs DestroyDDLocal for a
 * dead program, and .735 matched GetCurrentProcessId() (DDHELP's), so the dead program's were never found */
static void destroy_lcl(uint32_t lcl) {uint32_t j;dx8_buf_forget(0,lcl,0);txk_forget(0,lcl);parse_unknown_clear(0); /* DX8 DDI; .818 (F6) */
 for(j=0;j<TABLES;j++)if(tables[j].local==lcl)table_release(&tables[j]);
 for(j=0;j<CONTEXTS;j++)if(contexts[j].handle&&contexts[j].local==lcl){hold_end(&contexts[j]);dx8_ctx_gone(contexts[j].handle);memset(&contexts[j],0,sizeof(contexts[j]));}}
static void dq_do(LONG kind,uint32_t a) {if(kind==1)destroy_ctx_any(a);else if(kind==2)destroy_pid(a);else if(kind==3)destroy_lcl(a);}
static void dq_drain(void) {uint32_t k;for(k=0;k<DQ;k++){LONG kind=dq_kind[k];
  if(kind>0&&kind<DQ_RES){const LONG tn=kind==2?token_of(dq_a[k]):0;if(tn&&tn!=dq_t[k])vx_d3d_dq_reused++; /* .875 (CRITIQUE_R10_872 R10-46): asked whatever was recorded (a PID queued with no token, given to a new process since, had the new one's tables destroyed) */else dq_do(kind,(uint32_t)dq_a[k]); /* .870 (review of .870 #1): skipped only when another live token holds the ID (an ended process's token is 0 by then: its clean-up done) */InterlockedExchange(&dq_rpid[k],0);InterlockedExchange(&dq_kind[k],0);vx_d3d_dq[1]++;} /* .765 (audit 11): the slot's reserving pid cleared before the slot is free (a new DQ_RES1 reservation could be taken back on the old, dead pid) */
  else if(!kind){const LONG rp=dq_rpid[k];if(rp&&!owner_alive((uint32_t)rp))vx_cas(&dq_rpid[k],0,rp);} /* .810: a claim with no reservation, its producer gone; .851 (37l): read once (the comparand was a third read: a live claim made between them was cleared) */
  else if(kind>=DQ_RES&&(kind==DQ_RES1?(dq_rpid[k]&&!owner_alive((uint32_t)dq_rpid[k])):!token_alive(kind&0x3FFFFFFFL))){{const LONG rp=dq_rpid[k];if(rp)vx_cas(&dq_rpid[k],0,rp);}if(vx_cas(&dq_kind[k],0,kind)==kind)vx_d3d_dq[3]++;}}} /* .851 (37l): the pid cleared for both reservation kinds (an attached one's stayed), before the slot is given back (while it is still reserved nobody else writes it) */ /* .765: and a dead reservation's pid cleared before its slot is given back */
uint32_t vx_d3d_destroys[3]; /* .736: Destroy, DestroyAll, DestroyDDLocal calls (VX_D3D_CrashStats) */
DWORD WINAPI VX_D3D_Destroy(vx_ddi_destroy *p) {
 if(!p)return DDHAL_DRIVER_NOTHANDLED;vx_d3d_destroys[0]++;
 if(!cb_wait()){p->ddrval=dq_post(1,(LONG)p->dwhContext);return DDHAL_DRIVER_HANDLED;}
 if(find(p->dwhContext)){p->ddrval=DD_OK;destroy_ctx(p->dwhContext);}
 else{uint32_t j;int dead=0;for(j=0;j<CONTEXTS;j++)if(p->dwhContext&&contexts[j].handle==p->dwhContext&&!owner_alive(contexts[j].owner))dead=1; /* .852 (849I 36f): a dead owner's context (DDHELP cleaning up a crashed program) destroyed too */
  if(dead){destroy_ctx_any(p->dwhContext);p->ddrval=DD_OK;}else p->ddrval=VX_D3D_CONTEXT_BAD;}
 cb_leave();return DDHAL_DRIVER_HANDLED;
}
DWORD WINAPI VX_D3D_DestroyAll(vx_ddi_destroy_all *p) {
 if(!p)return DDHAL_DRIVER_NOTHANDLED;vx_d3d_destroys[1]++;
 if(!cb_wait()){p->ddrval=dq_post(2,(LONG)p->dwPID);return DDHAL_DRIVER_HANDLED;}
 destroy_pid(p->dwPID);p->ddrval=DD_OK;cb_leave();return DDHAL_DRIVER_HANDLED;
}
/* .846: the VxD's switch word (TEXDBG BC 44B) taken, at the DLL's attach (vx_ddraw.c) and at each context made */
void VX_D3D_switches(const DWORD *o) {
 extern uint32_t vx_d3d_gband,vx_d3d_gband_vxd,vx_d3d_tfog;
 /* .847: the range path and tnq_lit always on (T846 9b: harbor-dawn 3.6%, city-bloom 8.9%; RANGE 1 = 3); BLOCK deleted (9c: 5% slower, dropped nothing) */
 vx_d3d_gband=(o[3]&1UL)?1:0;vx_d3d_gband_vxd=vx_d3d_gband;{DWORD in5[2],o5[8];in5[0]=0xBC;in5[1]=0x4DF0003UL;memset(o5,0,sizeof(o5));if(call(0x85500022UL,in5,8,o5,32)&&(o5[0]&0xFF)==0xBC)vx_d3d_spd888=o5[3];
  {extern uint32_t vx_d3d_pink_on;in5[1]=0x4DF0006UL;memset(o5,0,sizeof(o5));vx_d3d_pink_on=event_log_file?1U:0U;if(call(0x85500022UL,in5,8,o5,32)&&(o5[0]&0xFF)==0xBC&&o5[2])vx_d3d_pink_on=1;}} /* .900C (the owner's call): capability drops drawn pink with logging on (ACCEL_D3D_LOG), or forced by a tester (TEXDBG BC 4DF0005) */ /* .888: and the sixth */ /* .885: the fifth word whole (TEXDBG BC 4CF0003); .883's 44B word 5 bits 8-13 (the fourth) free */ /* .881: bits 22-31 the second word; .882: bits 1-7 the third */ /* .880: word 3 bits 8-21 the speed items' live switches (S53, S55-S67) */ /* .739: 1 wherever the VxD takes the band */
 vx_d3d_tfog=1; /* .735: depth vertex fog on the fog unit always */
 /* .877: SPD875 hard-coded (bit 23 free) */
 /* .878 (SPD878, RESPONSE_878 94f): the T&L's vertices into the HAL's slots in video memory when the VxD has the area (word 2 bits
  * 12-31, not on the VX900) and the switch is on (word 7 bit 23); the slots inside what this HAL's mapping of video memory covers */
 {extern void vx_d3d_hs_set(uint8_t *);const uint32_t off=o[2]&~0xFFFUL;
  vx_d3d_hs_set((off&&shared_hal&&shared_hal->vramLinear&&off<=shared_hal->vramSize&&VX3DN_HS_SLOTS*VX3DN_HS_SLOT<=shared_hal->vramSize-off) /* .892 (R10-353): word 7 bit 23 no longer tested (always set; freed); the end test overflow-safe */?(uint8_t*)(uintptr_t)(shared_hal->vramLinear+off):0);}
  /* .870 (review of .870 #2): SPD870 in bit 21 (2D-only programs make no DrawPrimitives2) */ /* .869: SPD869 (bit 23); .870: SPD868 hard-coded (bit 21 gone) */ /* .868: SPD868's DLL half (CRITIQUE_R8_866 SPEED), live A/B: each context made takes the VxD's switch */
}
typedef struct dp2_source {context_slot *slot;surface_table *tb;const vx_ddi_dp2 *args;const vx3dn_info *info;uint32_t stride,rt_kind,rt_lost;} dp2_source; /* v10.479: rt_kind = the colour surface dp2_target last resolved is a texture; rt_lost = its wait reported the device lost */
/* v10.199: a texture's mip chain: level 0 and each attached DDSCAPS_MIPMAP level, read from the surface objects at each use; each level
 * must be the same format at half the size. Returns the number of levels with each level's frame-buffer offset in off[]. */
static uint32_t dp2_mips_src(void *ctx,uint32_t h,uint32_t *off,uint32_t max) {
 dp2_source *src=ctx;surface_slot *s=surface_find(src->tb,h);
 if(!s||!max)return 0;
 if(dx8_live){txk_t *k=txk_of(s,src->slot->owner,src->slot->local);uint32_t n=k?k->nm:0,i;
  if(k&&k->moff[0]!=s->desc.offset){vx_d3d_dx8_tb[9]++;return 0;} /* .801 (review, I6): the record is not this surface's any more */
  if(k&&(k->flags&16))n=1; /* .801 (T2): a DXT chain without the block that holds its levels: level 0 alone */
  if(n>max)n=max;for(i=0;i<n;i++)off[i]=k->moff[i];
  if(k&&(k->flags&8)&&!VX_RAW_IS_DXT(k->raw)&&n>1){vx_d3d_chain_moved++;for(i=1;i<n;i++)off[i]=k->moff[0]+VX_D3D_chain_level(k->raw,k->w0,k->h0,i);} /* .853 (42d): its block's copies */
  return n;} /* E791 */
 {DDRAWI_DDRAWSURFACE_LCL *l=(DDRAWI_DDRAWSURFACE_LCL *)s->native_key;uint32_t n=mips_of(l,off,max),f=0;
  /* .801 (outside review of E792, T2): the sampler reads a DXT chain's lower levels from the top level's block (v10.310); a chain whose
   * top level was not given that block (levels created one by one and attached, a mipmapped DXT cube map) was drawn with its mip levels
   * on, read from past level 0's block. Such a chain is drawn with level 0 alone. */
  if(n>1&&s->desc.format>=VX3DN_TEX_DXT1&&s->desc.format<=VX3DN_TEX_DXT5&&VX_D3D_format((l->dwFlags&DDRAWISURF_HASPIXELFORMAT)?&l->lpGbl->ddpfSurface:&shared_hal->ddpf,&f)&&VX_RAW_IS_DXT(f)&&
     !dxt_chain_has(l,f,l->lpGbl->wWidth,l->lpGbl->wHeight,n,off,0))n=1;
  else if(n>1&&l->dwReserved1==VX_DXTCHAIN&&!chain_placed(off,n)&&VX_D3D_format((l->dwFlags&DDRAWISURF_HASPIXELFORMAT)?&l->lpGbl->ddpfSurface:&shared_hal->ddpf,&f)&&!VX_RAW_IS_DXT(f)){uint32_t i; /* .853 (42d) */
   vx_d3d_chain_moved++;for(i=1;i<n;i++)off[i]=off[0]+VX_D3D_chain_level(f,l->lpGbl->wWidth,l->lpGbl->wHeight,i);}
  return n;}
}
#include "vx_d3d_cka.inc" /* .900HA (S234): keyed textures from converted copies */
static uint32_t dp2_mips(void *ctx,uint32_t h,uint32_t *off,uint32_t max) {
 if(ctx==cka_src&&cka_h&&h==cka_h)return cka_mips(h,off,max); /* .900HA: the armed keyed texture's copy */
 return dp2_mips_src(ctx,h,off,max);
}
/* .853 (42d): 1 when the marked top level t's chain (not DXT) is drawn from its block (some level out of the engine's reach); *nm its levels */
int VX_D3D_chain_moved(DDRAWI_DDRAWSURFACE_LCL *t,uint32_t *nm) {uint32_t off[12],n;
 if(!t||t->dwReserved1!=VX_DXTCHAIN)return 0;n=mips_of(t,off,12);*nm=n;return n>1&&!chain_placed(off,n);}
static uint32_t mips_of(DDRAWI_DDRAWSURFACE_LCL *l,uint32_t *off,uint32_t max) {
 vx3dn_surface d0,d;uint32_t n=0;
 if(!l||!max||IsBadReadPtr(l,sizeof(*l))||!l->lpGbl||IsBadReadPtr(l->lpGbl,sizeof(*l->lpGbl))||!VX_D3D_surface(l,&d0))return 0;
 off[n++]=d0.offset;d=d0;
 while(n<max&&(d.width>1||d.height>1)) { /* .882 (CRITIQUE_R12_880B R10-176): a 1 x 1 level is the last (its own 1 x 1 MIPMAP attachment was taken as another) */
  LPATTACHLIST a=l->lpAttachList;DDRAWI_DDRAWSURFACE_LCL *next=0;vx3dn_surface e;uint32_t w=d.width>1?d.width/2:1,hh=d.height>1?d.height/2:1;
  /* .810 (review of .809, first audit #7a): the next level is the attachment that is one: a mip sublevel (a cube face's own chain: the
   * faces hang on the +X face too, with MIPMAP set), half the size, the same format; the first MIPMAP attachment could be a face */
  {int guard=0;while(a&&!IsBadReadPtr(a,sizeof(*a))&&guard++<64){DDRAWI_DDRAWSURFACE_LCL *c=a->lpAttached;
    if(c&&!IsBadReadPtr(c,sizeof(*c))&&(c->ddsCaps.dwCaps&DDSCAPS_MIPMAP)&&c->lpGbl&&!IsBadReadPtr(c->lpGbl,sizeof(*c->lpGbl))&&
       (!c->lpSurfMore||IsBadReadPtr(c->lpSurfMore,sizeof(*c->lpSurfMore))||!(c->lpSurfMore->ddsCapsEx.dwCaps2&DDSCAPS2_CUBEMAP)||(c->lpSurfMore->ddsCapsEx.dwCaps2&DDSCAPS2_MIPMAPSUBLEVEL))&&
       VX_D3D_surface(c,&e)&&e.format==d0.format&&e.width==w&&e.height==hh){next=c;break;}
    a=a->lpLink;}} /* v10.367 (audit): bounded as dp2_faces' walk */
  if(!next||!next->lpGbl||IsBadReadPtr(next->lpGbl,sizeof(*next->lpGbl))||!VX_D3D_surface(next,&e)||e.format!=d0.format||e.width!=w||e.height!=hh)break;
  off[n++]=e.offset;d=e;l=next;
 }
 return n;
}
/* .813: the TEXBLT path deleted (E788-.810B: the system-memory texture records, the copy, its cube faces): Direct3D 8 loads every texture
 * by DirectDraw's Blt on this system (board: 0 TEXBLT entries in every run since E789; .811-.812 on all three chips, UpdateTexture of a
 * 2D texture and of a cube map sent none either, with the DirectX 8 interface on and off), and the records it kept filled half their
 * table for nothing (.812, 3DMark 2001: 1089 of 2048; a full table failed CreateSurfaceEx). A TEXBLT that does come goes to the runtime's
 * parser, as a DirectX 7 program's Load always has. vx_d3d_dx8_tb words kept: [8] DXT lower levels written to the top block, [9] a record
 * that was not its surface's, [13]-[14] DestroySurface found a texture by its pointer or not, [15] chains taken by their level 1's place,
 * [16] found by the handle, [17] buffers forgotten at DestroySurface; the TEXBLT words ([0]-[7], [10]-[12], [18]-[20]) read 0 */
uint32_t vx_d3d_dx8_tb[24];
/* .801 (outside review of E792; board, E791: with the interface on 3DMark 2001's textures were right close up and wrong at a distance):
 *  T1: a DXT chain's levels below the top were written to their own blocks only. The sampler reads them from the top level's block, each
 *      after the one before at its row size (rows at least 32 bytes) times its block rows (v10.310), where the DirectX 7 path's Unlock
 *      and Blt copy them (dxt_publish) and this did not: every smaller level showed what that memory held. They are written there now
 *      (and, packed, to their own block, the CPU's copy, as the DirectX 7 path keeps it).
 *  T3: source and destination levels were paired by number. A destination that starts at a smaller size than the source (UpdateTexture
 *      into a texture with fewer levels) is paired from the source level of its size, the rectangle and point halved for each level
 *      passed.
 *  T4: a DXT rectangle was counted in blocks from its width (texels 3 to 9 are blocks 0 to 2: two were copied): from its two edges now.
 * words 8-15 of vx_d3d_dx8_tb: [8] DXT lower levels written to the top block, [9] a record that was not its surface's ([10]-[12], the
 * TEXBLT pairing and wait, gone with TEXBLT in .813; also [0]-[7] and [18]-[20]) */
/* .803 (board, .802 on the VX855 and VX900, VXDX8 TEX with the DirectX 8 interface on: every DXT texture's level 0 right, every lower
 * level wrong, 0 TEXBLT): Direct3D 8 loads a managed texture's levels here by DirectDraw's Blt, one level at a time, not by TEXBLT (0
 * entries in every run since E789, also now that the context is known from its first call). The Blt's destination is a lower level's
 * own surface, and what Direct3D 8 passes there does not lead back to the chain's top level (no attach-from link to follow to
 * CreateSurface's mark), so the level was left in its own block and never copied to where the sampler reads it (vx_ddraw.c,
 * dxt_publish). The chain is found here instead, from the level's place in video memory: the record CreateSurfaceEx left holds every
 * level's offset. For vx_ddraw.c: 1 with the top level's offset, the level's number, the top's size and the raw format when `off` is a
 * lower level of a DXT chain whose top block holds every level. */
/* .837 (the advisor's ADDENDUM_836E G13): the texture records read under the callback lock (the Blt and Unlock paths call this outside it, while
 * another process's DrawPrimitives2 could be writing them); taken here unless this process holds it already, waited for briefly */
/* .843 (REVIEW_841K 9a B1): *nm the chain's level count. Without the lock (not had in about 100 ms, .837B) each record is read into a
 * copy and taken only when the change count was even and the same before and after (3 tries, then "not a level"); with it, as before */
static int dxt_chain_scan(uint32_t off,uint32_t *top,uint32_t *level,uint32_t *w0,uint32_t *h0,uint32_t *raw,uint32_t *nm) { /* .844: by the table (txh) */
 uint32_t h=txh_h(off),k;vx_d3d_txh_stat[0]++;
 if(txh_over){uint32_t i,l,hi=txk_hi;if(hi>TXK)hi=TXK; /* the table overflowed: the records scanned (.843's way) */
  for(i=0;i<hi;i++){const txk_t *e=&txk[i];uint32_t n2;if(!e->handle||!(e->flags&8))continue;n2=e->nm<12?e->nm:12;
   for(l=1;l<n2;l++)if(e->moff[l]==off){*top=e->moff[0];*level=l;*w0=e->w0;*h0=e->h0;*raw=e->raw;*nm=n2;return 1;}}
  return 0;}
 for(k=0;k<TXH&&txh_ref[h];k++,h=(h+1)&(TXH-1)){const uint32_t ref=txh_ref[h];vx_d3d_txh_stat[1]++;
  if(txh_off[h]==off&&txh_live(ref,off)){const txk_t *e=&txk[(ref>>4)-1];*top=e->moff[0];*level=ref&15;*w0=e->w0;*h0=e->h0;*raw=e->raw;*nm=e->nm<12?e->nm:12;return 1;}}
 return 0;
}
int VX_D3D_dxt_chain_of(uint32_t off,uint32_t *top,uint32_t *level,uint32_t *w0,uint32_t *h0,uint32_t *raw,uint32_t *nm) {
 int got=0,r=0,k;
 if(!vx_d3d_dx8_on)return 0;
 /* .844 (REVIEW_843 1b): read without the lock first (the change count says whether the read was whole): the Lock of a lower level no
  * longer waits for another thread's callback; the lock only when the records kept changing over three tries */
 for(k=0;k<3;k++){LONG g0=txk_gen,g1;uint32_t t,lv,a,b,rw,n;if(g0&1){Sleep(0);continue;}
  r=dxt_chain_scan(off,&t,&lv,&a,&b,&rw,&n);g1=txk_gen;
  if(g1==g0){if(r){*top=t;*level=lv;*w0=a;*h0=b;*raw=rw;*nm=n;vx_d3d_dx8_tb[8]++;}return r;}
  vx_d3d_txk_retry++;} /* (QueryPhases 805: a read while a record changed) */
 if(!cb_brief(&got)){ /* .882 (U92): not had: read without the lock again, a millisecond apart, before "not a level" (a busy table answered it at once:
   * a lower DXT level then left in its own block, never copied to where the sampler reads it) */
  for(k=0;k<100;k++){LONG g0,g1;uint32_t t,lv,a,b,rw,n;Sleep(1);g0=txk_gen;if(g0&1)continue;r=dxt_chain_scan(off,&t,&lv,&a,&b,&rw,&n);g1=txk_gen;
   if(g1==g0){if(r){*top=t;*level=lv;*w0=a;*h0=b;*raw=rw;*nm=n;vx_d3d_dx8_tb[8]++;}return r;}vx_d3d_txk_retry++;}
  return 0;}
 r=dxt_chain_scan(off,top,level,w0,h0,raw,nm);if(got)cb_leave();
 if(r)vx_d3d_dx8_tb[8]++;
 return r;
}
static void dx8_tex_dead(void) {uint32_t j,last=0,alive=1;
  TXK_W0();for(j=0;j<txk_hi;j++)if(txk[j].handle){if(txk[j].owner!=last){last=txk[j].owner;alive=owner_alive(last);}if(!alive)txk[j].handle=0;}TXK_W1();
}
extern uint32_t vx_d3d_dx8_on;
/* v10.214: a cube map's faces (T150): the root (+X) and the other five faces attached to it, each the root's format and size; mip
 * sublevels are skipped. Returns 6 with the offsets in +X -X +Y -Y +Z -Z order, 0 for a texture that is not a cube map, 0xFFFFFFFF for a
 * cube map whose faces cannot be sampled together. */
static uint32_t dp2_faces(void *ctx,uint32_t h,uint32_t *off) {
 dp2_source *src=ctx;surface_slot *s=surface_find(src->tb,h);
 if(!s)return 0;
 if(dx8_live){txk_t *k=txk_of(s,src->slot->owner,src->slot->local);uint32_t i;if(!k||!(k->flags&4))return 0;
  if(k->moff[0]!=s->desc.offset){vx_d3d_dx8_tb[9]++;return 0xFFFFFFFFUL;} /* .885 (CRITIQUE_884 R10-211): a cube map that cannot be sampled, not a
   * read through the kept pointer (E791: under DirectX 8 it may name another surface by now); the record is rewritten with the description
   * at every CreateSurfaceEx and first-use description (txk_set), so the faces stay this surface's.
   * (.882 U92: not 0 either, which would draw the cube as a 2D texture) */
  if(k->nf!=6)return 0xFFFFFFFFUL;for(i=0;i<6;i++)off[i]=k->foff[i];return 6;} /* E791 */
 return faces_of((DDRAWI_DDRAWSURFACE_LCL *)s->native_key,off);
}
static uint32_t faces_of(DDRAWI_DDRAWSURFACE_LCL *l,uint32_t *off) {
 DDRAWI_DDRAWSURFACE_LCL *f[6];vx3dn_surface d0,e;uint32_t k,found=0;
 if(!l||IsBadReadPtr(l,sizeof(*l))||!l->lpSurfMore||IsBadReadPtr(l->lpSurfMore,sizeof(*l->lpSurfMore))||!(l->lpSurfMore->ddsCapsEx.dwCaps2&DDSCAPS2_CUBEMAP))return 0;
 if(!l->lpGbl||IsBadReadPtr(l->lpGbl,sizeof(*l->lpGbl))||!VX_D3D_surface(l,&d0))return 0xFFFFFFFFUL;
 for(k=0;k<6;k++)f[k]=0;
 {DDRAWI_DDRAWSURFACE_LCL *c=l;LPATTACHLIST a=l->lpAttachList;uint32_t guard=0;
  for(;;) {
   if(c&&c->lpSurfMore&&!IsBadReadPtr(c->lpSurfMore,sizeof(*c->lpSurfMore))) {
    DWORD c2=c->lpSurfMore->ddsCapsEx.dwCaps2;
    if((c2&DDSCAPS2_CUBEMAP)&&!(c2&DDSCAPS2_MIPMAPSUBLEVEL))for(k=0;k<6;k++)if((c2&(0x400UL<<k))&&!f[k]){f[k]=c;found++;}
   }
   if(!a||IsBadReadPtr(a,sizeof(*a))||++guard>64)break;
   c=a->lpAttached&&!IsBadReadPtr(a->lpAttached,sizeof(*a->lpAttached))?a->lpAttached:0;a=a->lpLink;
  }}
 if(found!=6)return 0xFFFFFFFFUL;
 for(k=0;k<6;k++){if(!f[k]->lpGbl||IsBadReadPtr(f[k]->lpGbl,sizeof(*f[k]->lpGbl))||!VX_D3D_surface(f[k],&e)||e.format!=d0.format||e.width!=d0.width||e.height!=d0.height||e.pitch!=d0.pitch)return 0xFFFFFFFFUL;off[k]=e.offset;}
 return 6;
}
/* v10.197: a texture's source colour key (SetColorKey DDCKEY_SRCBLT), read from its surface object at each use */
static int dp2_colorkey(void *ctx,uint32_t h,uint32_t *key) {
 dp2_source *src=ctx;surface_slot *s=surface_find(src->tb,h);DDRAWI_DDRAWSURFACE_LCL *l;
 if(!s||dx8_live)return 0;l=(DDRAWI_DDRAWSURFACE_LCL *)s->native_key; /* E791: Direct3D 8 has no colour key (and its surface pointer is not kept good) */
 if(!l||IsBadReadPtr(l,sizeof(*l))||!(l->dwFlags&DDRAWISURF_HASCKEYSRCBLT))return 0;
 *key=l->ddckCKSrcBlt.dwColorSpaceLowValue;return 1;
}
static int dp2_resolve(void *ctx,uint32_t h,vx3dn_surface *out) {
 dp2_source *s=ctx;
 if(ctx==cka_src&&cka_h&&h==cka_h&&cka_resolve(h,out))return native_surface(out,s->info); /* .900HA: the armed keyed texture's copy */
 return resolve(s->slot,s->tb,h,out)&&native_surface(out,s->info);
}
/* .640 (outside review of .637): DP2 has already submitted earlier draws. Fence a texture when leaving its
 * colour storage so a later draw can sample it. An identical rebind keeps
 * writes ordered on the same target, even if the depth attachment changes. */
/* .860 (59c): the bound target object is a texture (the fallback's object when h is the target's noted handle) */
static int l0_tex(const context_slot *c,uint32_t h) {const DDRAWI_DDRAWSURFACE_LCL *l=(const DDRAWI_DDRAWSURFACE_LCL *)(h==c->tkh?c->target_key:0);
 if(!l&&h&&h==fb_h[0]&&fb_ctx[0]==c->handle)l=(const DDRAWI_DDRAWSURFACE_LCL *)fb_key[0]; /* .868 (CRITIQUE_R8_866 R8-10): a target the resolve fallback found (its key not in target_key yet) */
 return l&&!IsBadReadPtr(l,sizeof(*l))&&(l->ddsCaps.dwCaps&DDSCAPS_TEXTURE)!=0;}
static int dp2_target(void *ctx,uint32_t h,vx3dn_surface *out) {
 dp2_source *src=ctx;context_slot *c=src->slot;
 surface_slot *s=surface_find(src->tb,h); /* .900A (CRITIQUE_R17C S188, live A/B): the call's table, found at its start */
 DDRAWI_DDRAWSURFACE_LCL *l=s?(DDRAWI_DDRAWSURFACE_LCL *)s->native_key:0;
 int resolved=0;
 fb_srt=1; /* .861: resolve's fallback for this SETRENDERTARGET's target and depth only */
 src->rt_kind=0;
 if(s&&fg_has_h(s->native_key,h))return 0; /* .851 (REVIEW_850B 37k): freed, its forget waiting (as resolve); .880 (R10-89): the DirectX 7 branch too */
 if(dx8_live) { /* E791: from what CreateSurfaceEx left */
  txk_t *k;
  if(s&&s->aol&&!s->desc.format)(void)aol_describe(c,s); /* .847 (REVIEW_846I 6e): a render-target texture registered with no memory yet, bound as a target before anything sampled it: described first (its record then says target; it was resolved as a texture and the call failed) */
  k=txk_of(s,c->owner,c->local);
  if(k&&(k->flags&2)) {
   *out=k->td;resolved=native_surface(out,src->info);
   if(resolved){src->rt_kind=1;if(c->rt_tex&&h==c->core.target_handle&&!memcmp(out,&c->core.target,sizeof(*out)))return 1;}
  }
  /* .812 (board, .811 on all three chips: VXDX8 14 with the DirectX 8 interface on drew nothing from case 14 on): a cube map's other faces
   * (and any render-target texture surface without a texture record of its own) were resolved in their texture form, which no target
   * takes: the SETRENDERTARGET onto -Z failed the call, the rest of the call (the target set back to the back buffer) went with it, and
   * every later draw went into the +X face. They are resolved as the target CreateSurfaceEx described (rtf) */
  else if(s&&s->rtf){*out=s->desc;out->format=s->rtf;resolved=native_surface(out,src->info);
   if(resolved){src->rt_kind=1;if(c->rt_tex&&h==c->core.target_handle&&!memcmp(out,&c->core.target,sizeof(*out)))return 1;}}
  else if(s)resolved=dp2_resolve(ctx,h,out);
 } else
 if(l&&!IsBadReadPtr(l,sizeof(*l))&&l->lpGbl&&!IsBadReadPtr(l->lpGbl,sizeof(*l->lpGbl))&&(l->ddsCaps.dwCaps&DDSCAPS_TEXTURE)) {
  resolved=VX_D3D_surface_target(l,out)==2&&native_surface(out,src->info);
  if(resolved) {
   src->rt_kind=1;
   if(c->rt_tex&&h==c->core.target_handle&&!memcmp(out,&c->core.target,sizeof(*out)))return 1;
  }
 } else {resolved=dp2_resolve(ctx,h,out); /* .859 (57c): with no record too (resolve's fallback: the bound target named by its handle) */
  if(resolved&&!s&&l0_tex(c,h))src->rt_kind=1;} /* .860 (REVIEW_859A 59c): a render-target texture found that way keeps its mark (rt_tex), as the texture branch above */
 if(!resolved)return 0; /* .851 (REVIEW_850B 38o): an unresolved target changes nothing: no wait on the old one (a failed wait made the resolve failure SURFACELOST) */
 /* .852 (REVIEW_850B 37d, with 849I 36a): a DirectX 8 context (the soft policy: draws go, state stays) takes the new target even when the
  * wait on the old one failed, so the rest of the buffer runs (its draws dropped as they fail); it stopped the walk, and the call, turned
  * into DD_OK, skipped every state command after the SETRENDERTARGET */
 if(!rt_leave(c,&c->core.target)){src->rt_lost=1;if(!d8_soft(c))return 0;}
 return resolved;
}
/* v10.479: the core made the change dp2_target resolved: only now does the texture mark follow it */
static void dp2_target_done(void *ctx) {dp2_source *src=ctx;fb_srt=0;src->slot->rt_tex=src->rt_kind;src->slot->kept_tk=src->slot->kept_zk=0;} /* .816 (review): a binding by the DP2 command drops kept ones, as setrt does */
static uint32_t bind_vertices(void *ctx,vx_d3d_input *in) {
 dp2_source *source=ctx;const vx_ddi_dp2 *p=source->args;
 uint32_t stride=source->stride,bytes,base,avail=0;
 /* .538: with ACCEL_D3D_TNL a vertex buffer is bound whole below, so its dwVertexLength may be 0 (not checked against it) */
 if(!stride||(!p->dwVertexLength&&!(vx_d3d_tnl&&!(p->dwFlags&3)&&!dx8_live))|| /* .892 (CRITIQUE_R16B_890 R10-347): not an execute buffer (dwFlags 2) either */!DX8_MFIT(p->dwVertexLength,stride))return VX_D3D_INVALID; /* .880 (R10-109): the zero-length exception as the whole-buffer bind below (not for a DirectX 8 segment) */ /* .868 (SPD868, CRITIQUE_R8_866 SPEED): no divide when both fit 16 bits */
 bytes=p->dwVertexLength*stride;
 if(p->dwFlags&1)base=(uint32_t)p->lpVertices;
 else {
  avail=surface_bytes(p->lpDDVertex);
  if(!p->lpDDVertex||!p->lpDDVertex->lpGbl||p->dwVertexOffset>avail||bytes>avail-p->dwVertexOffset)return VX_D3D_INVALID;
  base=(uint32_t)p->lpDDVertex->lpGbl->fpVidMem;
 }
 if(!base||base>0xFFFFFFFFUL-p->dwVertexOffset||base+p->dwVertexOffset>0xFFFFFFFFUL-bytes)return VX_D3D_INVALID;
 /* .538: every vertex format, not only untransformed (board, GTA3 on .537: DrawPrimitives2 answered DDERR_INVALIDPARAMS, 80070057,
  * through gameplay; Direct3D 8's hardware vertex processing can index past dwVertexLength for pretransformed vertices too; VXTLP 4c).
  * .536 (ACCEL_D3D_TNL): untransformed vertices from a vertex buffer: the whole buffer past the offset. Direct3D 8's hardware vertex
  * processing on this DirectX 7 DDI indexes past dwVertexLength (GTA3: draws from vertex dwVertexLength on, appended to the buffer after
  * the length was set); the buffer's own size bounds every index */
 if(vx_d3d_tnl&&!(p->dwFlags&3)&&!dx8_live){uint32_t all=(avail-p->dwVertexOffset)/stride; /* .892 (R10-347): an execute buffer's vertices share the surface with its commands: bound to dwVertexLength (an index past it read command words as vertices) */ /* .861 (REVIEW_860A 62v): not a DirectX 8 segment (the layer's own count: dx8_drawix's 0xFFFF 'outside' mark was a real vertex once 65,536 were bound) */if(!all)return VX_D3D_INVALID;if(all>=p->dwVertexLength){bytes=all*stride;if(base+p->dwVertexOffset>0xFFFFFFFFUL-bytes)return VX_D3D_INVALID; /* .540 (review): the end checked for the whole span */
  in->vertices=(const uint8_t*)(base+p->dwVertexOffset);in->vertex_bytes=bytes;in->vertex_count=all;in->vertex_stride=stride;in->fvf=p->dwVertexType;return 0;}}
 in->vertices=(const uint8_t*)(base+p->dwVertexOffset);in->vertex_bytes=bytes;
 in->vertex_count=p->dwVertexLength;in->vertex_stride=stride;in->fvf=p->dwVertexType;
 return 0;
}
/* v10.428 (board, VXTCBENCH 1.10 with the v10.427 trace: after every check (Lock A, Lock B while A is held) the runtime's state array said
 * ZWRITEENABLE 1 while no DrawPrimitives2 call had carried it: the SetRenderState that followed the objects' EndScene was recorded and
 * never sent; the next frame's background went out with Z writes off). At the end of a successful call every command the runtime has
 * recorded has been parsed, so the runtime's array (lpdwRStates) and the context agree, except for a command that never came. The
 * pixel-pipeline states below are taken from the array when they disagree and the array's value changed since the end of the last call
 * (a runtime that does not keep the array changes nothing then). Not for execute buffers (the HAL keeps the array itself then).
 * ACCEL_D3D_RSSYNC (default 1); cb 99 in C:\VXD3D.LOG (ACCEL_D3D_LOG): the state, the context's value, the array's. */
/* .726 (outside review of .723): the fog states (FOGENABLE 28, FOGCOLOR 34, FOGTABLEMODE 35, FOGSTART / END / DENSITY 36-38) and, where the
 * runtime's array reaches them (172 entries), FOGVERTEXMODE 140, COLORWRITEENABLE 168 and BLENDOP 171: a dropped change to them stayed out
 * of step as the others' did */
struct context_slot;static const void *rs_ck_c;static const DWORD *rs_ck_r;static unsigned rs_ck_lim; /* .755 */
static const unsigned char rs_sync_ids[]={7,8,9,14,15,19,20,22,23,24,25,26,27,28,29,34,35,36,37,38,52,53,54,55,56,57,58,59,60,140,168,171};
/* .888 (CRITIQUE_888B R10-296): a watched state a call set. At a successful call's end the runtime's array and the context agree except for a
 * command that never came, so a difference on a state the call itself set is one: the runtime recorded the old value back without sending
 * it (v10.428's case inside one call: rt_prev still held that value, so the test against it never adopted it). Adopted whatever rt_prev,
 * once this runtime has been seen keeping that state in its array (rt_keep, a bit a state: the array changed to the value a call set); a state
 * the runtime does not keep (a stale array: v10.428's "changes nothing") keeps the old test only, or every value set for it would be put
 * back to the stale one. */
extern uint32_t vx_d3d_rs_set[6];
static void rs_set_clear(void) {memset(vx_d3d_rs_set,0,sizeof(vx_d3d_rs_set));}
static void rs_take(context_slot *c,unsigned id,DWORD v,const vx_d3d_services *sv) {
 if(c->core.state.rs[id]==vx_d3d_rs_norm(id,v)){if(v!=c->rt_prev[id])c->rt_keep[id>>5]|=1UL<<(id&31);}
 else if((c->rt_keep[id>>5]>>(id&31)&1)||v!=c->rt_prev[id]){VX_D3D_trace(99,0,id,c->core.state.rs[id],v,0);vx_d3d_state_adopt(&c->core,id,v,sv);}
 c->rt_prev[id]=v;}
static void rs_resync(context_slot *c,const vx_ddi_dp2 *p,const vx_d3d_services *sv) { /* .888 (R10-261): sv for the adopted states' legacy translations */
 const DWORD *r=(const DWORD*)p->lpdwRStates;unsigned k,lim;
 /* .755 (outside review, speed): the runtime's render-state array was probed twice (IsBadReadPtr over 64 and 172 words) in every
  * DrawPrimitives2 call, some 720 a frame in pursuit. It is the device's own array: the same address for the life of the context. The
  * answer is kept for (context, address) once the context has been through here (rt_ok), and asked again when either changes.
  * rs_probe: [0] calls answered from the kept answer, [1] calls that probed. */
 if(p->ddrval!=DD_OK||(p->dwFlags&2)||!r||c->core.recording){rs_set_clear();return;} /* .888 (R10-296): a call not looked at leaves no states for a later look to judge */
 /* .885 (PASSDOWN_884 P2, live A/B S115): the array is looked at again only when the runtime may have changed state behind the commands: a
  * new context or array, a state block parsed, a scene begun or ended, a flip (a new frame: v10.428's dropped SetRenderState came after
  * EndScene); not at every call's end (T884's 6c profile: 3.6%) */
 {extern uint32_t vx_d3d_sb_seen,vx_d3d_rs_dp2;extern volatile uint32_t vx_d3d_scenes;extern volatile DWORD vx_dd_flips_n;static const void *lc;static uint32_t lsb,lsc,lfl,lep,lrd;
  if(c->rt_ok&&lc==c&&rs_ck_c==c&&rs_ck_r==r&&lsb==vx_d3d_sb_seen&&lsc==vx_d3d_scenes&&lfl==(uint32_t)vx_dd_flips_n&&lep==vx_d3d_rs_epoch){
   /* .888 (CRITIQUE_R15B_888 R10-289, CRITIQUE_888B R10-296): the watched states set by the calls since the last look (vx_d3d_rs_set) take
    * rs_take; the others are skipped as before */
   if(lrd!=vx_d3d_rs_dp2){lrd=vx_d3d_rs_dp2;lim=rs_ck_lim;for(k=0;k<sizeof(rs_sync_ids);k++){const unsigned id=rs_sync_ids[k];if(id<lim&&(vx_d3d_rs_set[id>>5]>>(id&31)&1))rs_take(c,id,r[id],sv);}rs_set_clear();}
   rs_probe[0]++;return;}
  lc=c;lsb=vx_d3d_sb_seen;lsc=vx_d3d_scenes;lfl=(uint32_t)vx_dd_flips_n;lep=vx_d3d_rs_epoch;lrd=vx_d3d_rs_dp2;} /* (review of S115: a Lock, Unlock or Blt (a windowed Present, the VXTCBENCH pattern) looks again too) */
 if(c->rt_ok&&rs_ck_c==c&&rs_ck_r==r){lim=rs_ck_lim;rs_probe[0]++;}
 else{rs_ck_c=0;if(IsBadReadPtr(r,64*4)){rs_set_clear();return;}lim=IsBadReadPtr(r,172*4)?64U:172U;rs_ck_c=c;rs_ck_r=r;rs_ck_lim=lim;rs_probe[1]++;}
 for(k=0;k<sizeof(rs_sync_ids);k++){unsigned id=rs_sync_ids[k];DWORD v;if(id>=lim)continue;v=r[id];
  if(c->rt_ok&&(vx_d3d_rs_set[id>>5]>>(id&31)&1)){rs_take(c,id,v,sv);continue;} /* .888 (R10-296): a state the calls set: adopted whenever the array differs */
  if(c->rt_ok&&v!=c->rt_prev[id]&&c->core.state.rs[id]!=vx_d3d_rs_norm(id,v)){ /* .848: rs_norm itself (ZENABLE and COLORWRITEENABLE normalised too) */ /* E781 (outside audit, HAL-14): against the value as the core keeps it (a TRUE that is not 1 was adopted again, with a template reset, though nothing had changed) */VX_D3D_trace(99,0,id,c->core.state.rs[id],v,0);vx_d3d_state_adopt(&c->core,id,v,sv);}
  c->rt_prev[id]=v;}
 rs_set_clear();c->rt_ok=1;
}
#include "vx_d3d_rec.inc" /* .517: the DrawPrimitives2 recorder */
static void dx8_dd_caps(uint32_t *c,uint32_t *c2){*c=*c2=0;if(shared_hal){*c=shared_hal->ddHALInfo.ddCaps.dwCaps;*c2=shared_hal->ddHALInfo.ddCaps.dwCaps2;}} /* .807: the caps DirectDraw was given (D3DCAPS8 carries the same flip and scan-line bits) */
/* .823B (outside review of 818B, S7): [lin + off, lin + off + n) wholly inside the HAL's video memory window (dx8_flush leaves IsBadReadPtr's
 * page probe to buffers outside it) */
static int dx8_in_vram(uint32_t lin,uint32_t off,uint32_t n) {
 uint32_t base,size,o;
 if(!shared_hal)return 0;base=shared_hal->vramLinear;size=shared_hal->vramSize;if(size>VX_FB_LIMIT)size=VX_FB_LIMIT;
 if(lin<base)return 0;o=lin-base;
 return o<=size&&off<=size-o&&n<=size-o-off;
}
#include "vx_d3d_dx8.inc" /* DX8 DDI: the DirectX 8 DDI */
DWORD WINAPI VX_D3D_QueryShaders(DWORD *out,DWORD n) { /* .826 (the DirectX 8 layer's ps_log): [0] the number kept, then per shader 5 + 96 words: hash, tokens, why, bad op, times, tokens */
 const DWORD per=5+PSLOG_T;DWORD k,m=0,j;
 if(!out||n<1)return 0;
 for(k=0;k<PSLOG_N;k++)if(ps_log[k].times)m++;
 j=1;m=0;
 for(k=0;k<PSLOG_N&&j+per<=n;k++)if(ps_log[k].times){memcpy(out+j,&ps_log[k],per*4);j+=per;m++;}
 out[0]=m; /* .851 (38s, Ch4 1.5): the records copied (it counted those that did not fit too) */
 return j;
}
/* .810 (review of .809, item A and 4b): 613-614 the buffer table in use and its peak (of 2048, refused past 1792), 615 buffers forgotten at
 * DestroySurface, 616-617 the video-memory texture records in use and their peak (of 2048), 618-619 the system-memory ones and their peak
 * (of 2048). A missed destroy fills these tables as it filled the buffer table. */
static uint32_t txk_peak;
static void dx8_tables_words(DWORD *w) {uint32_t k,n=0;
 w[613]=vx_d3d_dx8_stat[DX8S_BUFS];w[614]=vx_d3d_dx8_buf_peak;w[615]=vx_d3d_dx8_tb[17];
 for(k=0;k<txk_hi;k++)if(txk[k].handle)n++;if(n>txk_peak)txk_peak=n;w[616]=n;w[617]=txk_peak;w[618]=w[619]=0;} /* .816: the system-memory records (TEXBLT, .813) */
static LONG dp2_me,dp2_tid; /* .883 (CRITIQUE_R12_880C S90; .884: hard-coded, T883 A/B a win on both boards): this call's process and thread, read once by VX_D3D_DP2 (written under the callback lock) */
static DWORD dp2_impl(vx_ddi_dp2 *p,uint32_t stride) {
 context_slot *c=find(p->dwhContext);vx_d3d_input in;vx_d3d_services sv;vx3dn_info info={0};dp2_source source;
 uint32_t command_size,error=0;const DWORD now=GetTickCount(); /* .883 (S90): GetTickCount once a call */
 p->dwErrorOffset=p->dwCommandOffset;p->ddrval=DDERR_INVALIDPARAMS;
 diagnostic.last_offset=p->dwCommandOffset;diagnostic.last_opcode=0; /* .851 (REVIEW_850B 38s, Ch4 1.4): an early return logs this call, not the last one's opcode */
 if(!c){p->ddrval=VX_D3D_CONTEXT_BAD;return DDHAL_DRIVER_HANDLED;}
 if(vx_d3d_infocache&&ic_ok&&!c->core.lost&&ic_info.generation==c->core.generation&&now-ic_t<100UL){info=ic_info;ic_stat[0]++;} /* .522; .870 (CRITIQUE_R9_868 R9-23): not for a lost context (a stale "ready" cleared its loss) */
 else{uint32_t ph=VX_PH(VX_PH_VXD),ok=call(VX_IOCTL_3DN_INFO,0,0,&info,sizeof(info));VX_PH_BACK(ph);if(!ok)info.ready=0; /* v10.431: a VxD call, timed as one */
  ic_stat[1]++;ic_info=info;ic_t=now;ic_ok=ok&&info.ready;} /* (S90: the call's one tick reading) */
  /* .870 (R9-21): the live switch at each INFO read (100 ms at most) */
 if(c->core.lost&&c->lost_tr&&info.ready&&info.generation==c->core.generation){c->core.lost=0;c->lost_tr=0;} /* .830 (B7): lost only for a check that found the VxD not ready, same generation: the surfaces are the same, taken back */
 if(info.ready&&info.generation==c->core.generation)kept_unbound(c); /* (a moved generation runs revive anyway, its own rules for a surface gone) */
 if((c->core.lost||!info.ready||info.generation!=c->core.generation)&&!revive(c,&info)){c->lost_tr=(!c->core.lost||c->lost_tr)&&!info.ready&&info.generation==c->core.generation;ic_drop(); /* .851 (REVIEW_850B): a lost context too, as SetRenderTarget's test; .880 (R10-115): a not-ready loss of the same generation keeps its mark (the .830 B7 self-heal) */
  if(d8_soft(c)){c->core.lost=0;d8_soft_calls++;} /* .837 (A2): a DirectX 8 call goes on, its draws dropped (vx_d3d_soft_lost below) */
  else{if(!c->core.lost)note_lost(0x22,info.generation);c->core.lost=1;p->ddrval=DDERR_SURFACELOST;vx_d3d_lostst[0]++;kp_log(c,(uint32_t)p->ddrval,0xFF000000UL);return DDHAL_DRIVER_HANDLED;}} /* .811 (T1): revive() under test */
 command_size=surface_bytes(p->lpDDCommands);
 if(!p->lpDDCommands||!p->lpDDCommands->lpGbl||p->dwCommandOffset>command_size||p->dwCommandLength>command_size-p->dwCommandOffset)return DDHAL_DRIVER_HANDLED;
 if(!p->lpDDCommands->lpGbl->fpVidMem)return DDHAL_DRIVER_HANDLED;
 if((uint32_t)p->lpDDCommands->lpGbl->fpVidMem>0xFFFFFFFFUL-p->dwCommandOffset||
    (uint32_t)p->lpDDCommands->lpGbl->fpVidMem+p->dwCommandOffset>0xFFFFFFFFUL-p->dwCommandLength)return DDHAL_DRIVER_HANDLED;
 in.vertices=0;in.vertex_bytes=0;in.vertex_count=0; /* .883 (S90): only the fields set later (bind_vertices), every other one written below */
 in.commands=(uint8_t*)p->lpDDCommands->lpGbl->fpVidMem+p->dwCommandOffset;
 in.command_bytes=p->dwCommandLength;
 in.flags=p->dwFlags;in.render_states=(uint32_t*)p->lpdwRStates;in.render_state_count=256;
 in.fvf=p->dwVertexType;in.vertex_stride=stride; /* v10.189: inline-vertex commands (TRIANGLEFAN_IMM) need them without a vertex buffer */
 follow_targets(c); /* v10.166 */
 source.slot=c;source.tb=table_find(c->owner,c->local,0);source.args=p;source.info=&info;source.stride=stride;
 sv.context=&source;sv.submit=native_submit;sv.resolve=dp2_resolve;sv.unknown=unknown;sv.bind_vertices=bind_vertices;sv.colorkey=dp2_colorkey;sv.mips=dp2_mips;sv.faces=dp2_faces;sv.submit_n=native_submit_n; /* v10.276 */
 sv.target=dp2_target;sv.target_done=dp2_target_done;source.rt_kind=source.rt_lost=0; /* v10.456; v10.479: target_done */
 sv.volume=0; /* v10.317: volume textures are the ICD's (Direct3D 7 has none) */
 {extern int (*vx_d3d_cka_hook)(void *,uint32_t,uint32_t);vx_d3d_cka_hook=cka_arm;cka_begin(&source,&sv,&info);} /* .900HA (S234): written keyed copies remade before the first command */
 {const int dx8=vx_d3d_dx8_on&&dx8_context(dx8_of(c),in.commands,in.command_bytes); /* DX8 DDI: a DirectX 8 context's call goes through vx_d3d_dx8.inc */
 if(vx_d3d_dx8_on&&!dx8)dx8_unguess(c); /* .810 (C4): a guess undone: the filter values as sent */
 if(vxr_state&&!dx8)(void)vxr_call(c,&in,&sv); /* .517: the recorder (VXD3DMON REC=n); DX8 DDI: DirectX 7 calls only (its replay reads DirectX 7 tokens) */
 {uint32_t th=c->core.target_handle,to=c->core.target.offset;
 #define TRZ(c) ((c)->core.state.rs[7]&255|((c)->core.state.rs[14]&255)<<8|((c)->core.state.rs[23]&255)<<16)
 /* v10.421: the last detail is the runtime's render-state array (lpdwRStates) for the same three states, 0xFFFFFFFF when unreadable */
 if(event_log_file&&tr_n<3000){const DWORD *r=(const DWORD*)p->lpdwRStates;DWORD rz=r&&!IsBadReadPtr(r,24*4)?(r[7]&255)|(r[14]&255)<<8|(r[23]&255)<<16:0xFFFFFFFFUL;
  tr_zw[0]=tr_zw[1]=0;vx_d3d_rs_hook=tr_rs;VX_D3D_trace(90,0,TRZ(c),p->dwCommandLength,p->dwFlags,rz);} /* v10.420 */
 {uint32_t ln=vx_d3d_lost_n; /* .539: a submit failure that lost the context (vx_d3d_submit_result) counted: reason 26, the opcode in bits 16-23 */
 {extern volatile uint32_t vx_d3d_bc[24];vx_d3d_bc[10]=now;vx_d3d_bc[0]=1;
 {extern uint32_t vx_d3d_tn_owner;const LONG tk=my_token_ids(dp2_me,dp2_tid);vx_d3d_tn_owner=tk!=1?(uint32_t)tk:0x80000000UL^(uint32_t)dp2_me;} /* .845 (review): a process this DLL never attached in (token 1) by its ID, so two such do not share the kept set-up */ /* .845: the kept T&L set-ups are this program's only */
 {extern uint32_t vx_d3d_kept_now;vx_d3d_kept_now=(c->kept_tk||c->kept_zk)?1U:0U;} /* .861 (62u) */dx8_live=dx8;vx_d3d_soft_lost=d8_soft(c);p->ddrval=(HRESULT)(dx8?dx8_dp2(c,p,&in,&sv,&source,&error):vx_d3d_dp2(&c->core,&in,&sv,&error));vx_d3d_soft_lost=0;dx8_live=0;fb_srt=0; /* .888 (CRITIQUE_R15B_888 R10-291, CRITIQUE_888B R10-297): the fallback ends with the call on every path (a SETRENDERTARGET that failed after its target resolve, at the depth or the target check, skipped target_done; each of those ends the call: goto fail) */{extern uint32_t vx_d3d_kept_now;vx_d3d_kept_now=0;}p->dwErrorOffset=p->dwCommandOffset+error;
 vx_d3d_bc[11]=(uint32_t)p->ddrval;if(p->ddrval){vx_d3d_bc[12]++;vx_d3d_bc[13]=error;}vx_d3d_bc[0]=0;} /* E770: VXHANG's words */
 kp_log(c,(uint32_t)p->ddrval,((error<in.command_bytes?(uint32_t)in.commands[error]:0xFFUL)<<24)|(error&0xFFFFFFUL)); /* .858 (55d) */
 if(vx_d3d_lost_n!=ln)note_lost(0x26,(vx_d3d_lost_rc&0x8000FFFFUL)|((error<in.command_bytes?(uint32_t)in.commands[error]:0)&255)<<16);}
 if(source.rt_lost&&p->ddrval!=DD_OK)p->ddrval=DDERR_SURFACELOST; /* v10.479: dp2_target's wait reported the device lost */
 if(p->ddrval==DDERR_SURFACELOST&&d8_soft(c)){p->ddrval=DD_OK;p->dwErrorOffset=p->dwCommandOffset;c->core.lost=0;d8_soft_calls++;} /* .837 (A2): never to Direct3D 8 */
 rs_resync(c,p,&sv); /* v10.428 */
 if(vx_d3d_rs_hook){vx_d3d_rs_hook=0;VX_D3D_trace(92,(DWORD)p->ddrval,TRZ(c),tr_zw[0],tr_zw[1],error);}
 if(c->core.target_handle!=th||c->core.target.offset!=to){draw_shade[4]++;draw_shade[5]=c->core.target_handle;draw_shade[6]=c->core.target.offset;} /* v10.168: render-target changes (VXDX7 --flip) */
 draw_shade[7]=c->core.target.offset;}}
 sync_target_keys(c);
 diagnostic.last_offset=p->dwErrorOffset;
 diagnostic.last_opcode=error<in.command_bytes?in.commands[error]:0;
 return DDHAL_DRIVER_HANDLED;
}
/* v10.192: a lost context fails every later batch the same way; log the first 8 failures per process, then only a changed result */
static uint32_t dp2_fail_pid,dp2_fail_count,dp2_fail_last;
static int dp2_events(HRESULT hr) {
 if(dp2_fail_pid!=GetCurrentProcessId()){dp2_fail_pid=GetCurrentProcessId();dp2_fail_count=0;dp2_fail_last=0;}
 if(dp2_fail_count<8||(uint32_t)hr!=dp2_fail_last){dp2_fail_count++;dp2_fail_last=(uint32_t)hr;return 1;}
 return 0;
}
void VX_frame_add(DWORD cat,DWORD cycles); /* v10.385 (vx_ddraw.c): the frame's time by callback */
static uint32_t ph_r0; /* v10.431: the thread's run time at the call's start */
static volatile DWORD dp2_pid; /* v10.389: the process of the last DrawPrimitives2 call (VXD3DMON stops when it ends) */
DWORD WINAPI VX_D3D_LastPid(void) {return dp2_pid;}
DWORD WINAPI VX_D3D_DP2(vx_ddi_dp2 *p) {
 DWORD rc,stride,ft=VX_hal_tsc();uint32_t fp[VX_FPSAVE];int slw;const DWORD me=GetCurrentProcessId();if(!p)return DDHAL_DRIVER_NOTHANDLED;stride=p->dwVertexSize;
 dp2_pid=me;
 if(!cb_enter()){VX_D3D_trace(89,(DWORD)callback_owner,0,p->dwCommandLength,p->dwFlags,(DWORD)my_token()); /* v10.421: a call turned away (callback lock held: holder, bytes, flags, this process's token) */
  p->ddrval=DDERR_WASSTILLDRAWING;p->dwErrorOffset=p->dwCommandOffset;VX_frame_add(0,VX_hal_tsc()-ft);return DDHAL_DRIVER_HANDLED;}
 /* .820 (outside review of 818B, S1): the slow-call record only while a monitor has the phases on or the event log is on: with it on for every
  * call each submit asked the VxD for its four stamps (two time stamps, two thread run times) and kept them */
 slw=ph_on||event_log_file;
 if(ph_on&&ph_rt_last){const uint32_t g0=VX_hal_tsc();if((int32_t)(g0-ph_rt_last)>0){ph_rt+=(g0-ph_rt_last+128)>>8;ph_rt_n++;}ph_rt_last=0;} /* .861 (REVIEW_860B 63f): the gap since the last return; .862 (REVIEW_861_FRESH 66g): read under the lock (ft is from before cb_enter: a call that waited saw another's later return), never a negative gap */
 if(slw){uint32_t ce=VX_hal_tsc()-ft;sl_on=1;sl_ioctl=0;sl_tries=0;sl_why=0;sl_calls=0;sl_sleeps=0;sl_busy_t=ce;{int q;for(q=0;q<8;q++)sl_io[q]=0;}sl_pv=0; /* v10.387: sl_busy_t holds the cb_enter wait until the end */}
 {uint32_t ce=ph_on?VX_hal_tsc()-ft:0;vx_d3d_phclock=ph_on?hal_clock:0;if(vx_d3d_phclock){ /* .861 (SPD861): the admission time read only for the phases */vx_d3d_ph_begin(VX_PH_PROF);ph_r0=(pc_n&15)?0xFFFFFFFFUL:ph_run_ms(0);VX_PH(VX_PH_HAL);vx_d3d_ph_call[VX_PH_ADMIT]=ce;}} /* v10.431 */
 vx_d3d_clock=(ph_on||event_log_file)?hal_clock:0;vx_d3d_ck_begin(); /* v10.390; .757: only while a monitor has the phases on or the event log is on (a slow call kept without one has no per-command times) */
 if(hold_dead()){vx_d3d_hold_drop();hold_why[6]++;} /* .550: a gone process's held packets (.737: by process and token) */
 dp2_me=(LONG)me;dp2_tid=(LONG)GetCurrentThreadId();hold_tid=(DWORD)dp2_tid; /* .550; .883 (S90): the IDs kept for the call */
 if(vx_d3d_held()&&!hold_is_me()){(void)hold_send_here();hold_why[5]++;} /* .875 (CRITIQUE_R10_872 R10-44): another live process's held packets sent at entry (the core sends them before this call's anyway), so this call's own are marked as its from the start */
 if(!vx_d3d_held())hold_mark_ids(dp2_me,dp2_tid); /* .872 (CRITIQUE_R10_869 U15): marked before any packet of this call can be held (a NOSYSLOCK Lock on another thread during the call found the queue held with no owner and went on without waiting) */
 {uint32_t t0=HPT(),d;save_fp(fp);rc=dp2_impl(p,stride);cka_end();restore_fp(fp);vx_d3d_ck_end();d=HPT_D(t0);diagnostic.dp2++;hal_prof[0]++;hal_prof[1]+=(d+128)>>8;HLAT(&hal_lat[0],d);}
 /* v10.189: D3DERR_COMMAND_UNPARSED is the protocol, not a failure: D3DIM.DLL passes a DirectX 3/5 execute buffer straight to DrawPrimitives2
  * and handles the instructions it gets back at dwErrorOffset (STATELIGHT, PROCESSVERTICES, EXIT) itself */
 if(p->ddrval!=(HRESULT)VX_D3D_UNPARSED){record(2,p->ddrval);
  if((FAILED(p->ddrval)||p->ddrval==VX_D3D_CONTEXT_BAD)&&dp2_events(p->ddrval))event(2,(DWORD)p->ddrval,diagnostic.last_opcode,p->dwErrorOffset,p->dwCommandLength,lost_why);} /* v10.185 */
 {uint32_t d=!slw?0:VX_hal_tsc()-ft,d8=d>>8,k,lo=0; /* v10.387: a slow call kept; .868 (SPD868, CRITIQUE_R8_866 SPEED): the stamp read only when slow calls are kept */
  sl_on=0;
  if(slw&&d>=10000000UL){sl_count++;sl_total+=d8;for(k=1;k<8;k++)if(sl_worst[k][0]<sl_worst[lo][0])lo=k;
   if(d8>sl_worst[lo][0]){sl_worst[lo][0]=d8;sl_worst[lo][1]=sl_busy_t>>8;sl_worst[lo][2]=sl_ioctl;sl_worst[lo][3]=sl_calls;sl_worst[lo][4]=sl_tries;sl_worst[lo][5]=0;sl_worst[lo][6]=sl_sleeps;sl_worst[lo][7]=sl_why;{int q;for(q=0;q<8;q++)sl_iow[lo][q]=sl_io[q];}
    {uint32_t j,q,u[3]={64,64,64};for(q=0;q<3;q++){uint32_t best=64;for(j=0;j<64;j++)if(j!=u[0]&&j!=u[1]&&vx_d3d_op_t[j]&&(best==64||vx_d3d_op_t[j]>vx_d3d_op_t[best]))best=j;u[q]=best;
     sl_ops[lo][q*2]=best==64?0xFFFFFFFFUL:best|vx_d3d_op_n[best]<<8;sl_ops[lo][q*2+1]=best==64?0:vx_d3d_op_t[best]>>8;}}}}}
 hold_tid=0;if(vx_d3d_held()){const context_slot *hc=hold_ctx();if(hc&&hc->owner==(DWORD)dp2_me)hold_mark_ids(dp2_me,dp2_tid);} /* .885 (S97; T887 noise, kept: .888): the call's own IDs, as its start (no GetCurrentProcessId, no token walk) */ /* .550; .737: from this thread, not the shared dp2_pid; .861 (REVIEW_860A 62h): only when the held queue is this process's (a call that failed before the core never took it: another program's packets took this one's ID and token) */
 if(vx_d3d_phclock){uint32_t r1;VX_PH(VX_PH_PROF);r1=ph_r0==0xFFFFFFFFUL?0xFFFFFFFFUL:ph_run_ms(1);vx_d3d_ph_end(); /* .524: the thread's run time read for every 16th call only (two VxD calls a call were about 13 ms of a slow frame while VXD3DMON watched) */vx_d3d_phclock=0;ph_account(ph_r0,r1);} /* v10.431 */
 {const uint32_t t1=VX_hal_tsc();if(ph_on)ph_rt_last=t1;cb_leave();VX_frame_add(0,t1-ft);} /* .861 (63f): the return's time for the runtime figure; .868 (CRITIQUE_R8_866 R8-16): stamped before the lock is released */return rc;
}
DWORD WINAPI VX_D3D_Validate(vx_ddi_validate *p) {
 context_slot *c;vx3dn_info info={0};uint32_t fp[VX_FPSAVE];if(!p)return DDHAL_DRIVER_NOTHANDLED;p->dwNumPasses=0;
 if(!cb_enter()){p->ddrval=DDERR_WASSTILLDRAWING;return DDHAL_DRIVER_HANDLED;}
 save_fp(fp);
 c=find(p->dwhContext);p->ddrval=VX_D3D_CONTEXT_BAD;
 if(c) {
  /* .847 (REVIEW_846I 6b, 6c): the VxD asked first (a lost context skipped it, so a DirectX 8 one went on with an empty info), a loss
   * only for a "not ready" with the same generation healed as DrawPrimitives2 heals it; a DirectX 8 context not ready answers one pass
   * without the texture checks (its draws are validated as drawn) */
  const int got=call(VX_IOCTL_3DN_INFO,0,0,&info,sizeof(info));
  if(got&&c->core.lost&&c->lost_tr&&info.ready&&info.generation==c->core.generation){c->core.lost=0;c->lost_tr=0;}
  if(got&&info.ready&&info.generation==c->core.generation)kept_unbound(c); /* .868 (CRITIQUE_R8_866 R8-3): as DrawPrimitives2 does, before the branches (inside "lost or a moved generation" it never ran: kept_unbound returns when lost) */
  if(d8_soft(c)&&(!got||!info.ready||c->core.lost)){p->ddrval=DD_OK;p->dwNumPasses=1;}
  /* .861 (REVIEW_860A 62k): a DirectX 7 program that restores its surfaces and asks ValidateDevice before any draw: revived here as
   * DrawPrimitives2 revives (it answered SURFACELOST for good, and some programs then never draw) */
  else if(got&&info.ready&&!d8_soft(c)&&(c->core.lost||info.generation!=c->core.generation)&&revive(c,&info)){vx_d3d_val_revived++;goto validate;} /* .862 (REVIEW_861_FRESH 66e): kept_unbound only with the generation unchanged, as DrawPrimitives2 (a moved generation: revive's own rules) */
  else if((c->core.lost||!got||!info.ready||info.generation!=c->core.generation)&&!d8_soft(c)) { /* .837 (A2): a DirectX 8 context validated as drawn */
   if(!c->core.lost){note_lost(0x23,info.generation);c->lost_tr=info.generation==c->core.generation;}c->core.lost=1;p->ddrval=DDERR_SURFACELOST;
  } else { validate:
   p->ddrval=(HRESULT)vx_d3d_texture_status(&c->core);
   if(!c->core.target.format){if(!p->ddrval&&!vx_d3d_supported_unbound(&c->core))p->ddrval=VX_D3D_CONFLICTINGSTATE;} /* .649: no target bound yet */
   else{if(!p->ddrval&&!vx_d3d_supported(&c->core))p->ddrval=VX_D3D_CONFLICTINGSTATE;
   /* v10.215: what the draw would leave out with these textures (three coordinate sets, a cube map with another unit) */
   if(!p->ddrval){dp2_source src;vx_d3d_services sv;memset(&src,0,sizeof(src));memset(&sv,0,sizeof(sv));src.slot=c;src.tb=table_find(c->owner,c->local,0);src.info=&info;sv.context=&src;sv.faces=dp2_faces;sv.resolve=dp2_resolve;sv.mips=dp2_mips;sv.colorkey=dp2_colorkey;
    /* .801 (outside review of E792, I1): for a DirectX 8 context the surfaces are read as in its draws (what CreateSurfaceEx left). This
     * call read the texture through the pointer Direct3D 8 gives again to other surfaces and stored what it found as the texture's
     * description, so every later draw with that handle sampled another surface's memory. */
    dx8_live=d8_soft(c);p->ddrval=(HRESULT)vx_d3d_draw_status(&c->core,&sv);dx8_live=0;}} /* .847 (6b): d8_soft, as above (dx8_is is 0 until the first DrawPrimitives2) */
   if(!p->ddrval)p->dwNumPasses=1;
  }
 }
 if(p->ddrval)event(5,(DWORD)p->ddrval,c?vx_d3d_unsupported_why(&c->core):0,c?c->core.state.tss[0][0]:0,c?c->core.state.tss[0][1]:0,c?c->core.state.tss[0][4]:0); /* v10.185 */
 restore_fp(fp);cb_leave();return DDHAL_DRIVER_HANDLED;
}
/* v10.215: 96 (was 64): a 2048 cube map with every mip level is 6 x 12 = 72 surfaces; the frame stays under 3 KB */
#define NODES 96
static DWORD WINAPI create_surface_ex(LPDDHAL_CREATESURFACEEXDATA p) {
 DDRAWI_DDRAWSURFACE_LCL *nodes[NODES],*root;vx3dn_surface desc[NODES];uint32_t handles[NODES];
 uint32_t j,k,n=1,needed=0,free_count,owner=GetCurrentProcessId();surface_table *t;surface_slot *s;
 LPATTACHLIST a;
 
 if(!p)return DDHAL_DRIVER_NOTHANDLED;p->ddRVal=DDERR_INVALIDPARAMS;
 root=p->lpDDSLcl;
 if(!p->lpDDLcl||!root||!root->lpGbl||!root->lpSurfMore||!root->lpSurfMore->dwSurfaceHandle){if(vx_d3d_dx8_on&&root&&(root->ddsCaps.dwCaps&DDSCAPS_TEXTURE))event(43,0,root->ddsCaps.dwCaps,(DWORD)root->lpGbl,(DWORD)root->lpSurfMore,0);return DDHAL_DRIVER_HANDLED;}
 if(!cb_enter()){p->ddRVal=DDERR_WASSTILLDRAWING;return DDHAL_DRIVER_HANDLED;}
 /* E790: with the DirectX 8 interface on, every texture announced here goes to the event ring (callback 41: caps, handle, memory; 42: pixel
  * format flags | bits << 24, red mask or FOURCC, w << 16 | h, pitch), so VXDX8 can print what Direct3D 8 passed for its texture */
 if(vx_d3d_dx8_on&&(root->ddsCaps.dwCaps&DDSCAPS_TEXTURE)){const DDPIXELFORMAT *f2=(root->dwFlags&DDRAWISURF_HASPIXELFORMAT)?&root->lpGbl->ddpfSurface:0;
  event(41,0,root->ddsCaps.dwCaps,root->lpSurfMore->dwSurfaceHandle,(DWORD)root->lpGbl->fpVidMem,root->lpSurfMore->ddsCapsEx.dwCaps2);
  event(42,0,f2?(f2->dwFlags|(f2->dwRGBBitCount<<24)):0xFFFFFFFFUL,f2?((f2->dwFlags&(DDPF_FOURCC|DDPF_D3DFORMAT))?f2->dwFourCC:f2->dwRBitMask):0,((DWORD)root->lpGbl->wWidth<<16)|root->lpGbl->wHeight,(DWORD)root->lpGbl->lPitch);}
 t=table_find(owner,(uint32_t)p->lpDDLcl,0);
 /* .536 (board, GTA3 with ACCEL_D3D_TNL: the context lost, reason 20, as gameplay began, then every DrawPrimitives2 call SURFACELOST and
  * the same frame shown over and over): a vertex buffer (an execute buffer) is not a texture or a target. Direct3D 8's hardware vertex
  * processing creates and releases them through CreateSurfaceEx with handles numbered apart from the textures' and targets', so a vertex
  * buffer's handle found the render target's slot and invalidated the context. This DirectX 7 DDI never names a vertex buffer by handle
  * (DrawPrimitives2 passes lpDDVertex): they are left out of the table. */
 /* DX8 DDI: with the DirectX 8 DDI the vertex and index buffers are named by these handles (SETSTREAMSOURCE, SETINDICES, BUFFERBLT): kept in
  * their own table (vx_d3d_dx8.inc), read again at each use; a zero address forgets one */
 if(root->ddsCaps.dwCaps&DDSCAPS_EXECUTEBUFFER){p->ddRVal=DD_OK;
  /* (.801B, review of .801: a buffer's handle does not retire a texture's records: Direct3D 8 numbers buffers apart, .536, so a buffer's
   * handle can equal a live texture's) */
  if(vx_d3d_dx8_on&&!dx8_buf_set(owner,(uint32_t)p->lpDDLcl,root->lpSurfMore->dwSurfaceHandle,root->lpGbl->fpVidMem?(uintptr_t)root:0))p->ddRVal=DDERR_OUTOFMEMORY;
  goto surface_done;}
 /* System-memory formats belong to the runtime/reference rasterizer. Do not
  * fail them. A zero fpVidMem is a disassociation only for system memory;
  * a video surface with fpVidMem==0 is not a destruction notification. */
 if(root->ddsCaps.dwCaps&DDSCAPS_SYSTEMMEMORY) {
  s=surface_find(t,root->lpSurfMore->dwSurfaceHandle);
  /* .843 (REVIEW_841K part 1, path 2): only the slot of this system-memory surface itself; a video texture's slot under the same handle
   * (Direct3D 8's texture manager registers a managed texture's system-memory copy under the handle its video copy uses) is left alone:
   * cleared, the video texture was left out of every draw until the runtime registered its video copy again */
  if(s&&s->native_key==(uint32_t)root&&(!(vx_d3d_dx8_on&&dx8_pid_is(owner))||!s->desc.format||s->aol)){invalidate_surface(t,s,1);tomb_put(s->handle,4,root->lpSurfMore->dwSurfaceHandle,0,t->local);slot_clear(s);vx_d3d_rw[5]++;} /* .817: its record with it (.801, I4); .850 (REVIEW_849F 33a / 33b): in a Direct3D 8 process never a slot that describes video memory (its key is a dead pointer whose address the system-memory copy can have); a DirectX 7 surface moved to system memory is the same live object, cleared as before */
  else if(s)vx_d3d_rw[4]++;
  if(root->ddsCaps.dwCaps&DDSCAPS_TEXTURE)cse_ev(3|(s?0x100U:0U)|(s&&!s->handle?0x200U:0U),root->lpSurfMore->dwSurfaceHandle,root->ddsCaps.dwCaps,root->lpSurfMore->ddsCapsEx.dwCaps2,(uint32_t)root->lpGbl->fpVidMem);
  p->ddRVal=DD_OK;
  goto surface_done;
 }
 /* v10.185: a texture without memory yet (DDSCAPS_ALLOCONLOAD: it is allocated by IDirect3DTexture::Load) is recorded now and described
  * at its first use (resolve). It was skipped, so its handle never resolved and every draw with it failed. */
 if(!root->lpGbl->fpVidMem) {
  {surface_table *ot=table_find(owner,(uint32_t)p->lpDDLcl,0);surface_slot *os=surface_find(ot,root->lpSurfMore->dwSurfaceHandle);if(os)txk_drop(os);} /* E791: what was kept for this handle is no longer its texture (.817: its slot's record) */
  if(!(root->ddsCaps.dwCaps&DDSCAPS_TEXTURE)){p->ddRVal=DD_OK;goto surface_done;}
  if(!t)t=table_find(owner,(uint32_t)p->lpDDLcl,1);
  if(!t){p->ddRVal=DDERR_OUTOFMEMORY;event(6,p->ddRVal,0x15,root->ddsCaps.dwCaps,used_blocks,0);goto surface_done;}
  s=surface_find(t,root->lpSurfMore->dwSurfaceHandle);
  if(!s)s=slot_free(t);
  if(!s){if(!table_grow(t)){reclaim_dead();if(!table_grow(t)){p->ddRVal=DDERR_OUTOFMEMORY;vx_d3d_sf_full++;event(6,p->ddRVal,0x16,root->ddsCaps.dwCaps,used_blocks,t->blocks);goto surface_done;}}
   s=slot_free(t);}
  if(!s){p->ddRVal=DDERR_OUTOFMEMORY;goto surface_done;}
  if(s->handle&&s->native_key==(uint32_t)root)invalidate_surface(t,s,2); /* .851 (REVIEW_850B 37j): .726's rule, as the video path: the same surface with other storage loses its context; another reusing the handle does not */
  txk_drop(s);slot_take(s,root->lpSurfMore->dwSurfaceHandle);s->native_key=(uint32_t)root;memset(&s->desc,0,sizeof(s->desc));s->tx=0;s->rtf=0;s->aol=1; /* .847 (REVIEW_846I 6f): rtf cleared too (a reused handle kept the old target format) */
  cse_ev(2,root->lpSurfMore->dwSurfaceHandle,root->ddsCaps.dwCaps,root->lpSurfMore->ddsCapsEx.dwCaps2,0);
  p->ddRVal=DD_OK;goto surface_done;
 }
 /* The 3D-flag fix (after 0.800): a video surface that is neither a texture, nor a depth buffer, nor in a render format (X8R8G8B8, R5G6B5) is not the 3D engine's:
  * an 8-bit screen with DDSCAPS_3DDEVICE, which a software device draws on through Lock (vx_ddraw.c, vx_rt3d). Accepted and not recorded, as
  * the system-memory surfaces above (a handle it held before is forgotten); refused, it would fail the surface DirectDraw 7 creates. */
 {uint32_t rf;const DDPIXELFORMAT *rpf=(root->dwFlags&DDRAWISURF_HASPIXELFORMAT)?&root->lpGbl->ddpfSurface:&shared_hal->ddpf;
  if(!(root->ddsCaps.dwCaps&(DDSCAPS_TEXTURE|DDSCAPS_ZBUFFER))&&!(VX_D3D_format(rpf,&rf)&&(rf==VX3DN_XRGB8888||rf==VX3DN_RGB565||(rf==VX3DN_TEX_ARGB8888&&(root->ddsCaps.dwCaps&DDSCAPS_3DDEVICE)&&!(root->ddsCaps.dwCaps&DDSCAPS_PRIMARYSURFACE))))) { /* .868 (CRITIQUE_R8_866 R8-4): an A8R8G8B8 render target too, as VX_D3D_surface, dx8_format and VXCreate take it (its handle was never recorded) */
   s=surface_find(t,root->lpSurfMore->dwSurfaceHandle);
   if(s){invalidate_surface(t,s,1);tomb_put(s->handle,5,root->lpSurfMore->dwSurfaceHandle,0,t->local);slot_clear(s);}
   p->ddRVal=DD_OK;goto surface_done;
  }}
 /* Walk the supported video flipping/depth attachment graph once. Cycles
  * are normal. Mipmaps, cube maps and stereo are not advertised or accepted.
  * Validate and reserve the entire group before changing existing mappings. */
 nodes[0]=root;
 for(j=0;j<n;j++) {
  uint32_t links=0;DDRAWI_DDRAWSURFACE_LCL *v=nodes[j];
  if(!v->lpSurfMore||!v->lpSurfMore->dwSurfaceHandle||!VX_D3D_surface(v,&desc[j])||
     ((v->ddsCaps.dwCaps&DDSCAPS_MIPMAP)&&!(v->ddsCaps.dwCaps&DDSCAPS_TEXTURE))|| /* v10.200: texture mip levels are taken */
     (v->lpSurfMore->ddsCapsEx.dwCaps2&DDSCAPS2_STEREOSURFACELEFT)||((v->lpSurfMore->ddsCapsEx.dwCaps2&DDSCAPS2_CUBEMAP)&&!(v->ddsCaps.dwCaps&DDSCAPS_TEXTURE))) { /* v10.214: cube-map textures are taken */
   p->ddRVal=DDERR_UNSUPPORTED;
   event(6,p->ddRVal,(v->lpSurfMore&&v->lpSurfMore->dwSurfaceHandle&&!((v->ddsCaps.dwCaps&DDSCAPS_MIPMAP)&&!(v->ddsCaps.dwCaps&DDSCAPS_TEXTURE)))?vx_surface_why:0x10,v->ddsCaps.dwCaps,
    v->lpGbl?((DWORD)v->lpGbl->wWidth<<16|v->lpGbl->wHeight):0,v->lpGbl?(DWORD)v->lpGbl->lPitch:0);
   goto surface_done;
  }
  handles[j]=v->lpSurfMore->dwSurfaceHandle;
  for(k=0;k<j;k++)if(handles[k]==handles[j]){p->ddRVal=DDERR_INVALIDPARAMS;event(6,p->ddRVal,0x11,handles[j],j,k);goto surface_done;}
  for(a=v->lpAttachList;a;a=a->lpLink) {
   if(++links>64){p->ddRVal=DDERR_INVALIDPARAMS;event(6,p->ddRVal,0x12,v->ddsCaps.dwCaps,links,0);goto surface_done;}
   if(!a->lpAttached||!(a->lpAttached->ddsCaps.dwCaps&DDSCAPS_VIDEOMEMORY))continue;
   for(k=0;k<n;k++)if(nodes[k]==a->lpAttached)break;
   if(k==n){if(n==NODES){p->ddRVal=DDERR_OUTOFMEMORY;event(6,p->ddRVal,0x13,root->ddsCaps.dwCaps,n,0);goto surface_done;}nodes[n++]=a->lpAttached;}
  }
 }
 if(!t)t=table_find(owner,(uint32_t)p->lpDDLcl,1);
 if(!t){p->ddRVal=DDERR_OUTOFMEMORY;event(6,p->ddRVal,0x14,root->ddsCaps.dwCaps,used_blocks,0);goto surface_done;}
 /* .817: .801B's check that a texture record was free (failure 0x17) gone: every slot has its record */
 for(j=0;j<n;j++)if(!surface_find(t,handles[j]))needed++;
 free_count=0;for(j=0;j<t->blocks&&free_count<needed;j++){const surface_slot *fs=surface_pool[t->block[j]];for(k=0;k<BLOCK_SURFACES&&free_count<needed;k++)if(!fs[k].handle)free_count++;} /* .817: counted until enough */
 while(free_count<needed) {
  uint32_t before=t->blocks;
  if(!table_grow(t)){reclaim_dead();if(!table_grow(t)){p->ddRVal=DDERR_OUTOFMEMORY;vx_d3d_sf_full++;event(6,p->ddRVal,0x16,root->ddsCaps.dwCaps,used_blocks,t->blocks);goto surface_done;}}
  free_count+=(t->blocks-before)*BLOCK_SURFACES;
 }
 for(j=0;j<n;j++) {
  s=surface_find(t,handles[j]);
  if(!s)s=slot_free(t);
  /* .726 (outside review of .723): only the same surface with other storage loses a context bound to it; a handle registered for another
   * surface leaves the surface it named alive and bound (it is unbound when destroyed, DestroySurface; the handle's next bind takes the new one) */
  if(s->handle&&s->native_key==(uint32_t)nodes[j]&&memcmp(&s->desc,&desc[j],sizeof(desc[j])))invalidate_surface(t,s,3);
  /* ContextCreate can precede the first CreateSurfaceEx. In that case
   * no previous table entry exists to compare with the live descriptor. */
  for(k=0;k<CONTEXTS;k++) {
   context_slot *c=&contexts[k];vx3dn_surface tdesc; /* .717 (review): a render-target texture bound as the target is compared in its target form
    * (VX_D3D_surface_target: the target format codes), not the texture form desc[j] holds: the formats never matched and the context was marked lost */
   if(c->handle&&c->owner==owner&&c->local==t->local&&
     ((c->target_key==(uint32_t)nodes[j]&&kh_ok(c,c->tkh,handles[j])&&memcmp(&c->core.target,VX_D3D_rt_texture(nodes[j])&&VX_D3D_surface_target(nodes[j],&tdesc)?&tdesc:&desc[j],sizeof(desc[j])))||
      (c->depth_key==(uint32_t)nodes[j]&&kh_ok(c,c->dkh,handles[j])&&memcmp(&c->core.depth,&desc[j],sizeof(desc[j]))))){c->core.lost=1;c->lost_tr=0;note_lost(0x21,(DWORD)nodes[j]);} /* .861 (62i) */
  }
  if(s->handle!=handles[j])txk_drop(s);slot_take(s,handles[j]);s->native_key=(uint32_t)nodes[j];s->desc=desc[j];s->aol=0;
  if(!j&&(root->ddsCaps.dwCaps&DDSCAPS_TEXTURE))cse_ev(1,handles[j],root->ddsCaps.dwCaps,root->lpSurfMore->ddsCapsEx.dwCaps2,(uint32_t)root->lpGbl->fpVidMem); /* .843 */
  s->tx=0;s->rtf=0;
  {vx3dn_surface td;if((((DDRAWI_DDRAWSURFACE_LCL*)nodes[j])->ddsCaps.dwCaps&DDSCAPS_TEXTURE)&&VX_D3D_surface_target((DDRAWI_DDRAWSURFACE_LCL*)nodes[j],&td)==2&&td.offset==desc[j].offset&&td.pitch==desc[j].pitch)s->rtf=td.format;} /* .812 (board, .811 VXDX8 14 with the interface on, all three chips) */
  if(vx_d3d_dx8_on) { /* E791; .801 (review, I4, I5): the handle's other records go, and a record that cannot be kept fails the call */
   if(!j&&(root->ddsCaps.dwCaps&DDSCAPS_TEXTURE))txk_set(owner,(uint32_t)p->lpDDLcl,root,s); /* .817: the slot's own record */
   else txk_drop(s);
   if(!j&&(root->ddsCaps.dwCaps&DDSCAPS_TEXTURE)){txk_t *k=txk_of(s,owner,(uint32_t)p->lpDDLcl);if(k&&(k->flags&24))event(44,handles[0],k?k->flags|k->nm<<8:0,root->dwReserved1,k&&k->nm>1?k->moff[1]-k->moff[0]:0,(DWORD)root);} /* K1/T1: the chain mark as Direct3D passed it, level 1's distance, the surface pointer */
  }
 }
 p->ddRVal=DD_OK;
surface_done:
 record(6,p->ddRVal); /* v10.183: CreateSurfaceEx failures show in the HAL diagnostics (callback 6) */
 cb_leave();return DDHAL_DRIVER_HANDLED;
}
/* v10.151: DirectX 7 drops the whole HAL (DDCAPS_NOHARDWARE) when Miscellaneous2Callbacks offers CreateSurfaceEx without GetDriverState
 * (board log v10.150: DDHAL_SetInfo accepted, the runtime stopped after this reply). No D3DDEVINFO_* statistics are kept: report that. */
static DWORD WINAPI get_driver_state(LPDDHAL_GETDRIVERSTATEDATA p) {
 if(!p)return DDHAL_DRIVER_NOTHANDLED;
 if(p->lpdwStates&&p->dwLength&&!IsBadWritePtr(p->lpdwStates,p->dwLength))memset(p->lpdwStates,0,p->dwLength);
 p->ddRVal=DDERR_UNSUPPORTED;return DDHAL_DRIVER_HANDLED;
}
static DWORD WINAPI destroy_local(LPDDHAL_DESTROYDDLOCALDATA p) {
 if(!p)return DDHAL_DRIVER_NOTHANDLED;vx_d3d_destroys[2]++;
 if(!cb_wait()){p->ddRVal=dq_post(3,(LONG)p->pDDLcl);return DDHAL_DRIVER_HANDLED;} /* .736: fixes 2 and 3 */
 destroy_lcl((uint32_t)p->pDDLcl);
 p->ddRVal=DD_OK;cb_leave();return DDHAL_DRIVER_HANDLED;
}
/* v10.466 (review): DestroySurface answered DDERR_WASSTILLDRAWING when the callback lock was held, and DirectDraw freed the surface
 * anyway: its slot kept a freed object as native_key (read again at the next resolve). The lock is now waited for (another process's
 * callback: up to 200 ms; this process's: up to 20 ms, it may be this very thread's), then the surface is queued and forgotten under the
 * lock before any callback's own work (cb_enter drains the queue). WASSTILLDRAWING only with the queue full (32). */
#define FQ 32
volatile LONG fq_pid[FQ],fq_ptr[FQ],fq_n; /* .851 (37k): fq_n the queued forgets */uint32_t fq_queued,fq_full; /* not static: the linked checks read them */
/* .810 (review of .809, K1-Q): what forgetting needs is read from the surface when DestroySurface is called (its handle, its DirectDraw
 * local, its caps): a destroy queued while the lock was held is drained after DirectDraw has freed the object, and reading it then read
 * freed memory (a live surface given that memory was forgotten instead). Written before fq_ptr, which the drain waits for. */
volatile uint32_t fq_sh[FQ],fq_sl[FQ],fq_sc[FQ],fq_so[FQ]; /* .849: fq_so the video offset + 1 (0 not known), REVIEW_848C 15a */
static void forget_locked(DDRAWI_DDRAWSURFACE_LCL *s,uint32_t owner,uint32_t sh,uint32_t sl,uint32_t sc,uint32_t so);
/* .880 (R10-116, the U21 rule): the GBL probed up to ddpfSurface (the fields read here); the whole GBL ran past an execute buffer's shorter one */
static void surface_snap(DDRAWI_DDRAWSURFACE_LCL *s,uint32_t *sh,uint32_t *sl,uint32_t *sc,uint32_t *so) { /* .810: handle, DirectDraw local, caps (0 when unreadable); .849: so its video offset + 1 (0: none) */
 *sh=*sl=*sc=*so=0;if(!s||IsBadReadPtr(s,sizeof(*s)))return;*sc=s->ddsCaps.dwCaps;
 if(!(*sc&DDSCAPS_SYSTEMMEMORY)&&s->lpGbl&&!IsBadReadPtr(s->lpGbl,offsetof(DDRAWI_DDRAWSURFACE_GBL,ddpfSurface))&&s->lpGbl->fpVidMem&&shared_hal&&(DWORD)(s->lpGbl->fpVidMem-shared_hal->vramLinear)<shared_hal->vramSize)*so=(uint32_t)(s->lpGbl->fpVidMem-shared_hal->vramLinear)+1UL; /* .849 (review): in video memory only (0: no offset known, the slot's wipe not refused on it) */
 if(s->lpSurfMore&&!IsBadReadPtr(s->lpSurfMore,sizeof(*s->lpSurfMore))){*sh=s->lpSurfMore->dwSurfaceHandle;*sl=(uint32_t)s->lpSurfMore->lpDD_lcl;}
 if((*sc&DDSCAPS_EXECUTEBUFFER)&&s->lpGbl&&!IsBadReadPtr(s->lpGbl,offsetof(DDRAWI_DDRAWSURFACE_GBL,ddpfSurface)))*so=(uint32_t)s->lpGbl->fpVidMem; /* .851 (37a): a buffer's memory, wherever it is (the buffer table's record holds the same) */}
static void dq_drain(void);
static volatile LONG fq_over;uint32_t vx_d3d_fq_lost_done; /* .892 (R10-348): a forget given up, for the drain; the drains that took one up */
static void forget_drain(void) {
 uint32_t k;
 {LONG d=hold_drop_pid?InterlockedExchange(&hold_drop_pid,0):0;if(d){ /* .861 (SPD861, REVIEW_860A speed 3): the word tested before the exchange */if(vx_d3d_held()&&hold_pid==(DWORD)d){vx_d3d_hold_drop();hold_why[6]++;}}} /* .851 (37g): first: a queued context destroy (dq_drain) sent the packets it was meant to drop */
 /* .851 (37x, HALFAST): the destroy and forget queues scanned only when a producer claimed a slot since the last scan, or a slot was left
  * (a reservation not yet filled, a dead producer's); q_dirty is set after every claim */
 if(q_dirty&&InterlockedExchange(&q_dirty,0)){ /* .861 (SPD861) */
 dq_drain(); /* .736: the destroys queued while the lock was held */
 if(fg_n)for(k=0;k<FG;k++){LONG pp=fg_ptr[k],pid=fg_res[k];if(pp&&pid){forget_locked((DDRAWI_DDRAWSURFACE_LCL *)pp,(uint32_t)pid,fg_sh[k],fg_sl[k],fg_sc[k],fg_so[k]);InterlockedExchange(&fg_ptr[k],0);InterlockedDecrement(&fg_n);InterlockedExchange(&fg_res[k],0);}
   else if(!pp&&pid&&!owner_alive((uint32_t)pid))vx_cas(&fg_res[k],0,pid);} /* .843 (10b 2): the marks */
 /* .851 (REVIEW_850B 37g): hold_drop_pid taken first (above) */ /* .765 (audit 11): taken and cleared at once (a value written between the read and the clear was lost) */ /* .677: dropped before
  * anything else is sent (they may draw into or read the memory DirectDraw has given back; issued later, into whatever surface has it now) */for(k=0;k<FQ;k++){LONG pp=fq_ptr[k],pid=fq_pid[k];if(pp&&pid){forget_locked((DDRAWI_DDRAWSURFACE_LCL*)pp,(uint32_t)pid,fq_sh[k],fq_sl[k],fq_sc[k],fq_so[k]);fq_ptr[k]=0;InterlockedDecrement(&fq_n);InterlockedExchange(&fq_pid[k],0);}
   else if(!pp&&pid&&!owner_alive((uint32_t)pid))vx_cas(&fq_pid[k],0,pid);} /* .737: a slot whose producer died before filling it given back */
 if(fq_over&&InterlockedExchange(&fq_over,0)){uint32_t j; /* .892 (CRITIQUE_R16B_890 R10-348): a forget given up: which surface is not known, so every
   * live context is marked lost and the texture records untrusted; revive() proves each binding again (a surface DirectDraw has freed fails there) */
  for(j=0;j<CONTEXTS;j++){context_slot *c=&contexts[j];if(c->handle){if(!c->core.lost)note_lost(0x2A,0);c->core.lost=1;c->lost_tr=0;}}txh_untrust();vx_d3d_fq_lost_done++;}
 {int left=0;for(k=0;k<DQ&&!left;k++)if(dq_kind[k]||dq_rpid[k])left=1;for(k=0;k<FQ&&!left;k++)if(fq_pid[k])left=1;for(k=0;k<FG&&!left;k++)if(fg_res[k])left=1;if(left)InterlockedExchange(&q_dirty,1);}}
}
uint32_t vx_d3d_hwipe_kept; /* .849 (15a): handle-fallback wipes refused (the slot held another surface's memory) */
uint32_t vx_d3d_fq_lost; /* .816: forgets given up after the queue was full and the lock stayed held 2 s */
uint32_t vx_d3d_fg_marked; /* .843: forgets marked without the lock (10b 2) */
int VX_D3D_forget_surface(DDRAWI_DDRAWSURFACE_LCL *s) {
 uint32_t k,n,sh,sl,sc,so;LONG me=(LONG)GetCurrentProcessId(),t=my_token();
 if(!s)return 1;
 surface_snap(s,&sh,&sl,&sc,&so); /* .810 (K1-Q): now, while the surface is DirectDraw's */ /* .737 (review audit #14): a NULL surface queued set fq_pid with fq_ptr 0, which the drain never freed (one of 32 slots lost each time) */
 for(n=0;;n++){LONG o;
  if(cb_enter()){forget_locked(s,(uint32_t)me,sh,sl,sc,so);cb_leave();return 1;}
  o=callback_owner;if(n>=cb_patience(o,t))break;Sleep(1);}
 InterlockedExchange(&q_dirty,1);
 for(k=0;k<FQ;k++)if(vx_cas(&fq_pid[k],me,0)==0){fq_sh[k]=sh;fq_sl[k]=sl;fq_sc[k]=sc;fq_so[k]=so;InterlockedIncrement(&fq_n);fq_ptr[k]=(LONG)s;fq_queued++;InterlockedExchange(&q_dirty,1);return 1;} /* (.851: the count raised before the pointer is published, as fg_n) */
 /* .816 (review): the queue full: waited for as the destroy queue is (dq_post), never refused. DirectDraw frees the surface whatever the
  * answer (DDHELP's clean-up always does), and a refused one stayed bound and in the tables, read later as freed memory */
 fq_full++;for(n=0;n<2000U;n++){if(cb_enter()){forget_locked(s,(uint32_t)me,sh,sl,sc,so);cb_leave();return 1;}if(!cb_patience(callback_owner,t))break;Sleep(1);} /* .882 (R10-177) */
 for(k=0;k<FG;k++)if(vx_cas(&fg_res[k],me,0)==0){fg_sh[k]=sh;fg_sl[k]=sl;fg_sc[k]=sc;fg_so[k]=so;InterlockedIncrement(&fg_n);InterlockedExchange(&fg_ptr[k],(LONG)s);InterlockedExchange(&q_dirty,1);vx_d3d_fg_marked++;return 1;} /* .847 (REVIEW_846I 7d): the count raised before the pointer is published (a producer stopped between them left it one short for good; one too many only costs a look) */ /* .843 (10b 2) */
 vx_d3d_fq_lost++;InterlockedExchange(&fq_over,1);InterlockedExchange(&q_dirty,1);return 1; /* 2 s and the lock still held, every mark taken: given up as dq_post gives up (the tables are never touched without the lock); .892 (R10-348): the drain then marks every context lost and the texture records untrusted (the surface stayed bound) */
}
/* .737 (review audit #14): matched on the surface (DirectDraw's shared object, one owner at a time) whatever process calls: DDHELP destroys a
 * dead program's surfaces, and filtering on the caller's process left them bound and in the tables (owner kept for the callers) */
static void forget_locked(DDRAWI_DDRAWSURFACE_LCL *s,uint32_t owner,uint32_t sh,uint32_t sl,uint32_t sc,uint32_t so) {
 uint32_t i,j,hit=0;surface_table *t;surface_slot *v;(void)owner;
 fw_ok[0]=fw_ok[1]=0; /* .900A (R10-402) */
 /* .810 (review of .809, item A, K1-Q): s is compared as a pointer only (it may be freed by now); its handle, local and caps were taken
  * when DestroySurface was called (sh, sl, sc). */
 /* ContextCreate can precede a DX6 CreateSurfaceEx notification. Its
  * direct surface identities must be invalidated even without a handle map. */
 /* .870 (CRITIQUE_R9_868 M1, S16): a vertex or index buffer returns before the contexts' walk (never a target or a depth surface; a
  * buffer at a freed target's old address unbound that key; and the walk ran for every buffer released) */
 if(sc&DDSCAPS_EXECUTEBUFFER){if(vx_d3d_dx8_on&&sh&&sl&&dx8_buf_del_lh(sl,sh,so))vx_d3d_dx8_tb[17]++;return;} /* .851 (REVIEW_850B 37a): so, the buffer's memory as destroyed (0 unknown): a moved buffer's late destroy leaves the live record */
 for(j=0;j<CONTEXTS;j++)if(contexts[j].handle){context_slot *c=&contexts[j]; /* .850 (REVIEW_849F 33b): with the handles when both are known (kh_ok: the pointer alone matched a dead address used again) */
  /* .853 (REVIEW_851A 41d: after Alt+Tab the depth buffer was never unbound, so revive looked for it by a handle no surface held): the
   * offset guard is for a DirectX 8 context only (its objects are temporary: a newer copy's object at the same address); a DirectX 7
   * object is the surface itself, whatever its memory reads while DirectDraw takes it away */
  const int fl=(sc&(DDSCAPS_EXECUTEBUFFER|DDSCAPS_FLIP))!=0||!dx8_is(c),ot=!(so&&!fl&&c->core.target.format&&c->core.target.offset!=so-1UL),oz=!(so&&!fl&&c->core.depth.format&&c->core.depth.offset!=so-1UL);
  const uint32_t sd=(c->target_key==(uint32_t)s&&ot&&kh_ok(c,c->tkh,sh)&&(!sh||!sl||!c->tkh||c->local==sl)?1U:0U)|(c->depth_key==(uint32_t)s&&oz&&kh_ok(c,c->dkh,sh)&&(!sh||!sl||!c->dkh||c->local==sl)?2U:0U);
  if((c->target_key==(uint32_t)s&&!ot)||(c->depth_key==(uint32_t)s&&!oz))vx_d3d_unbind_guard++; /* .851 (37a): the bound description at another offset is another copy's; never for a flip chain's surface (a Flip moves its memory between objects: the review of .851) */
  if(sd)unbind_surface(c,(uint32_t)s,sd); /* .649: was lost (reason 24) */
  /* .861 (REVIEW_859B 60a: Alt+Tab freed the back buffer, which held the target's handle, while the binding's key was the chain's other
   * object, so the target was never set aside): a DirectX 7 binding whose noted handle the destroyed surface holds is set aside too */
  if(sh&&!dx8_is(c)&&!(sc&(DDSCAPS_EXECUTEBUFFER|DDSCAPS_SYSTEMMEMORY))&&(!sl||c->local==sl)){uint32_t hk=0; /* .868 (CRITIQUE_R8_866 R8-1): never a buffer's or a system-memory copy's handle (Direct3D numbers buffers apart: one could equal the target's handle, and its destroy set the live target aside, why 27) */if(!(sd&1)&&c->target_key&&c->target_key!=(uint32_t)s&&sh==c->tkh)hk|=1;if(!(sd&2)&&c->depth_key&&c->depth_key!=(uint32_t)s&&sh==c->dkh)hk|=2;
   if(hk&1)unbind_surface(c,c->target_key,1);if(hk&2)unbind_surface(c,c->depth_key,2);if(hk)vx_d3d_unbind_byh++;}}
 /* .810 (item A): a vertex or index buffer is the DirectX 8 buffer table's only, by its local and handle; its handle numbers are the
  * textures' own (Direct3D 8 numbers buffers apart, .536), so it is kept out of the texture search below (it wiped a live texture
  * there: .809's handle fallback) */
 /* .817 (advisor's .817 review, section 1: every slot of every table walked for each destroy, four times the slots now): the slot its
  * handle names in its DirectDraw local's table first (the hints: surface_find), when it holds this surface; the walk by the pointer
  * only when it does not */
 /* .883 (R10-181): never for a system-memory copy, in this pass and the pointer pass below: a managed texture's system-memory copy
  * carries its video copy's handle, and its destroy cleared the live video slot (a system-memory surface is given no slot: 2197) */
 if(sh&&sl&&!(sc&DDSCAPS_SYSTEMMEMORY))for(i=0;i<TABLES&&!hit;i++)if(tables[i].local==sl){t=&tables[i];v=surface_find(t,sh);
  if(v&&v->native_key==(uint32_t)s){if(so&&!(sc&DDSCAPS_FLIP)&&v->desc.format&&!v->aol&&v->desc.offset!=so-1UL){vx_d3d_hwipe_kept++;hit=1;continue;} /* .851 (REVIEW_850B 37a): the 15a guard here too (a late destroy of the old copy, the new one's object at the same address) */
   invalidate_surface(t,v,4);tomb_put(v->handle,1,sh,so,t->local);hit=1;slot_clear(v);}} /* (slot_clear: its DirectX 8 record too, .801 I2) */
 if(sc&DDSCAPS_TEXTURE)cse_ev(4|(hit?0x300U:0U),sh,sc,0,so); /* .849: the destroyed copy's video offset + 1 */ /* .843 (REVIEW_841K part 1): the history (hit: found by its handle) */
 if(!hit&&sh&&!(sc&DDSCAPS_SYSTEMMEMORY))for(i=0;i<TABLES;i++)if(tables[i].local) { /* .883 (R10-181); .850 (the .850 review): not for a surface with no handle: CreateSurfaceEx refuses handle 0, so no slot is such a surface's, and the walk could only match a dead address */
  t=&tables[i];
  for(j=0;j<t->blocks*BLOCK_SURFACES;j++) {
   v=table_at(t,j);
   if(v->handle&&v->native_key==(uint32_t)s){
    /* .850 (REVIEW_849F 33a / 33b, GTA3's missing textures): a pointer alone never clears a slot. For Direct3D 8 the key is the object
     * CreateSurfaceEx was given, whose memory is used again after the call: a later DestroySurface's object lying at that address cleared
     * an unrelated live texture's slot (and set hit, so 15a's guarded handle pass never ran). With a handle, only the same handle in the
     * same DirectDraw local (a surface with no handle has no slot: the walk is not made for it) */
    if(v->handle!=sh||(sl&&t->local!=sl)){vx_d3d_p2rej[v->handle!=sh?0:1]++;continue;} /* (sl 0: the local could not be read: the handle decides) */
    if(so&&!(sc&DDSCAPS_FLIP)&&v->desc.format&&!v->aol&&v->desc.offset!=so-1UL){vx_d3d_hwipe_kept++;continue;} /* .861 (REVIEW_860A 62l): the 15a / 37a guard in this pass too (a late destroy of a managed texture's old copy) */
    invalidate_surface(t,v,4);tomb_put(v->handle,2,sh,so,t->local);hit=1;slot_clear(v);} /* .801 (review, I2): its DirectX 8 records too */
  }
 }
 /* .809 (board K1, .805 VXDX8 PS on both chips: found by the pointer 0, not found 6): Direct3D 8 hands CreateSurfaceEx a surface object
  * that is not the one DestroySurface names, so the slot, its texture records and its DirectX 8 records stayed until the handle was used
  * again or the program ended. A surface not found by its pointer is found by its handle in its DirectDraw local's table (the handle is
  * unique there while the surface lives) and forgotten the same way: [16] counts those (QueryPhases 496). */
 /* .847 (REVIEW_846I 6a): not for a system-memory surface: Direct3D 8 registers a managed texture's system-memory copy under its
  * video copy's handle (CreateSurfaceEx leaves the video slot alone for it, .843), so destroying the copy wiped the live texture's slot */
 if(!hit&&sh&&sl&&!(sc&DDSCAPS_SYSTEMMEMORY)) {
  for(i=0;i<TABLES;i++)if(tables[i].local==sl) {
   t=&tables[i];
   for(j=0;j<t->blocks*BLOCK_SURFACES;j++) {
    v=table_at(t,j);
    if(v->handle==sh){
     /* .849 (REVIEW_848C 15a, GTA3 on .847: 261,677 primitives "no slot" from 171 s): only the slot that still holds this surface's
      * memory (its offset, or no description yet). Direct3D 8's texture manager makes a new video copy under the same handle before the
      * old copy's DestroySurface comes: the live texture's slot was wiped, never registered again, and every later draw with it left out */
     if(so&&!(sc&DDSCAPS_FLIP)&&v->desc.format&&!v->aol&&v->desc.offset!=so-1UL){vx_d3d_hwipe_kept++;continue;}
     invalidate_surface(t,v,4);tomb_put(v->handle,3,sh,so,t->local);hit=2;slot_clear(v);}
   }
  }
  if(hit==2)vx_d3d_dx8_tb[16]++;
 }
 /* .801 (review, K1): whether DestroySurface names a video-memory texture by the pointer CreateSurfaceEx was given: [13] found, [14] not
  * (.809: [13] found by the pointer or by the handle, [14] by neither) */
 if(vx_d3d_dx8_on&&(sc&(DDSCAPS_TEXTURE|DDSCAPS_VIDEOMEMORY|DDSCAPS_MIPMAP))==(DDSCAPS_TEXTURE|DDSCAPS_VIDEOMEMORY))vx_d3d_dx8_tb[hit?13:14]++;
}
/* .811 (hand-over T1, second pass #1: a Direct3D 6/7 context never clears "lost"): once the display mode changes (Alt+Tab, a mode
 * switch) a context answers SURFACELOST to every DrawPrimitives2 and SetRenderTarget for good, as only ContextCreate takes the new mode's
 * generation. If the runtime keeps its device across RestoreAllSurfaces, nothing is drawn again. Under test (VXALTTAB, VX_D3D_TestSet 5,
 * that program only; off elsewhere until the board says): a context whose target and depth surfaces are restored and lie in the current
 * mode takes its generation again, at its next DrawPrimitives2 or at SetRenderTarget onto such surfaces. vx_d3d_lostst (QueryPhases
 * 654-657): [0] DrawPrimitives2 answered SURFACELOST, [1] SetRenderTarget answered SURFACELOST, [2] contexts taken back, [3] ContextCreate */
uint32_t vx_d3d_revive=1,vx_d3d_lostst[4],vx_d3d_revive_noz; /* .851: vx_d3d_revive always 1 (QueryPhases 658, for the tools); revive_noz (QueryPhases 942): revived without a depth surface destroyed for good */
/* .812 (board, .811 VXALTTAB on all three chips: T1 confirmed, Direct3D 7 makes no new context and its device stays lost; the .811 fix took
 * no context back): why the last attempt failed, QueryPhases 659: the reason (1 not on, 2 the VxD not ready, 3 no surface table, 4 the
 * target's handle has no slot, 5 no surface holds that handle, 6 the surface not restored, 7 its memory not where a target can be, 8 not
 * in the current mode, .814: 9 no target bound and none kept aside, .815: 10 the kept surface no longer the kind, size or format it was,
 * .816: 11 the kept surface destroyed (no longer DirectDraw's); +16 the same for the depth surface) and how many attempts failed (<< 8) */
uint32_t vx_d3d_revive_why,vx_d3d_revive_dbg[12]; /* .813: the target, depth and mode the last refusal for 8 or 24 was judged on (QueryPhases 660-671) */
static void revive_note(uint32_t why) {vx_d3d_revive_why=(why&0xFF)|((((vx_d3d_revive_why>>8)+1)&0xFFFFFFUL)<<8);}
/* the surface that holds handle h now: CreateSurfaceEx's object, or (a flip swaps a chain's handles with its memory) another surface of
 * its flip chain, found through the attachments */
static DDRAWI_DDRAWSURFACE_LCL *holder(DDRAWI_DDRAWSURFACE_LCL *l,uint32_t h) {
 DDRAWI_DDRAWSURFACE_LCL *q[8];uint32_t n=0,i;
 if(!l)return 0;q[n++]=l;
 for(i=0;i<n;i++){DDRAWI_DDRAWSURFACE_LCL *c=q[i];LPATTACHLIST a;uint32_t g=0;
  if(IsBadReadPtr(c,sizeof(*c)))continue;
  if(c->lpSurfMore&&!IsBadReadPtr(c->lpSurfMore,sizeof(*c->lpSurfMore))&&c->lpSurfMore->dwSurfaceHandle==h)return c;
  for(a=c->lpAttachList;a&&!IsBadReadPtr(a,sizeof(*a))&&g++<8;a=a->lpLink){DDRAWI_DDRAWSURFACE_LCL *d=a->lpAttached;uint32_t k,seen=0;
   if(!d)continue;for(k=0;k<n;k++)if(q[k]==d)seen=1;if(!seen&&n<8)q[n++]=d;}}
 return 0;
}
/* a bound surface again: by object (ContextCreate's) its memory now; by handle, the surface that holds the handle now. Returns 0 (why set)
 * when it is not restored or not where a target can be */
/* .816 (review: a kept object may have been destroyed for good and its memory reused): it is taken back only while DirectDraw still lists
 * it among the DirectDraw object's surfaces (a surface Alt+Tab or a mode change freed stays listed; one released is taken off) */
static int kept_alive(const context_slot *c,uint32_t key) {
 const LPDDRAWI_DIRECTDRAW_LCL d=(LPDDRAWI_DIRECTDRAW_LCL)c->local;LPDDRAWI_DDRAWSURFACE_INT i;uint32_t n=0;
 if(!d||IsBadReadPtr(d,sizeof(*d))||!d->lpGbl||IsBadReadPtr(d->lpGbl,sizeof(*d->lpGbl)))return 0;
 for(i=d->lpGbl->dsList;i&&n<16384U;i=i->lpLink,n++){if(IsBadReadPtr(i,sizeof(*i)))return 0;if((uint32_t)i->lpLcl==key){
  /* .816 (verifier C): dsList is the DirectDraw object's, shared by every process: a surface another process made at a recycled address
   * passed. Its own DirectDraw local, where the runtime names one, must be this context's */
  const DDRAWI_DDRAWSURFACE_LCL *l=i->lpLcl;
  if(!IsBadReadPtr(l,sizeof(*l))&&l->lpSurfMore&&!IsBadReadPtr(l->lpSurfMore,sizeof(*l->lpSurfMore))&&l->lpSurfMore->lpDD_lcl&&l->lpSurfMore->lpDD_lcl!=d)return 0;
  return 1;}}
 return 0;
}
/* .858 (REVIEW_857A 55d): a context with a binding kept aside whose side is still unbound at DrawPrimitives2 is marked lost, so revive()
 * runs (the mode change gets there by the generation; Alt+Tab keeps it). A kept object DirectDraw no longer lists is dropped instead (a
 * surface released for good never comes back: the program goes on without it, as before) */
static void kept_unbound(context_slot *c) {
 if(dx8_is(c)){c->kept_tk=c->kept_zk=0;return;} /* .861 (REVIEW_860A 62g): not a DirectX 8 context (its objects are temporaries, no identity: revive_one refuses them, why 4, and the walk, the INFO call and kp_lost repeated on every later call while the core drew with no depth); Direct3D 8 rebinds through SETRENDERTARGET after Reset */
 if(c->core.lost)return;
 if(c->kept_tk&&!c->core.target.format&&!kept_alive(c,c->kept_tk)){c->kept_tk=0;kp_gone++;}
 if(c->kept_zk&&!c->core.depth.format&&!kept_alive(c,c->kept_zk)){c->kept_zk=0;kp_gone++;}
 if((c->kept_tk&&!c->core.target.format)||(c->kept_zk&&!c->core.depth.format)){note_lost(0x27,(c->kept_tk?1UL:0UL)|(c->kept_zk?2UL:0UL));c->core.lost=1;c->lost_tr=0;kp_lost++;}
}
uint32_t vx_d3d_revive_z[12];static uint32_t rv_root;static int rv_role=1; /* .853: revive's target object while its depth surface is looked for; rv_role 1 the target, 2 the depth surface */
/* .856 (REVIEW_854C 53a): *obj, the object a surface was found through when the bound handle's record no longer named it (the .853
 * fallback), else 0: the caller turns that side into a binding by object (a binding by handle with no record was wiped by the next
 * sync_target_keys, as 51a's) */
static int revive_one(const context_slot *c,surface_table *tb,uint32_t h,uint32_t key,int kept,vx3dn_surface *d,uint32_t *why,uint32_t *obj) {
 DDRAWI_DDRAWSURFACE_LCL *l;vx3dn_surface n=*d;int fb=0;*obj=0; /* .853: fb, found through the bound object (41d): checked as a kept surface is */
 if(!d->format)return 1;
 if(kept&&!kept_alive(c,key)){*why=11;return 0;} /* .816 */
 if(!h&&dx8_is(c)){*why=4;return 0;} /* .851 (review): a Direct3D 8 binding with no handle: its object is temporary, never read */
 if(h){surface_slot *s=surface_find(tb,h);
  if(!s&&!dx8_is(c)&&((key&&(l=holder((DDRAWI_DDRAWSURFACE_LCL*)key,h))!=0)||(rv_root&&(l=holder((DDRAWI_DDRAWSURFACE_LCL*)rv_root,h))!=0))){fb=1;vx_d3d_revive_obj++;key=(uint32_t)l;goto found;} /* .853 (41d): reason 4's fallback, the bound object (or the revived target's) */
  if(!s){*why=4;return 0;}
  if(dx8_is(c)){ /* .851 (REVIEW_850B): a Direct3D 8 surface from what CreateSurfaceEx stored (its object is temporary: never read again) */
   if(!s->desc.format||s->aol){*why=6;return 0;}n=s->desc;if(s->rtf)n.format=s->rtf; /* (a render-target texture: its target format) */*d=n;return 1;}
  l=holder((DDRAWI_DDRAWSURFACE_LCL*)s->native_key,h);
  /* .853 (REVIEW_851A 41d): a DirectX 7 binding by handle whose record's object no longer holds it: the bound object itself (key, or the
   * revived target's for its depth surface), when it holds the handle, as ContextCreate's binding would be taken */
  if(!l&&!dx8_is(c)){if(key)l=holder((DDRAWI_DDRAWSURFACE_LCL*)key,h);if(!l&&rv_root)l=holder((DDRAWI_DDRAWSURFACE_LCL*)rv_root,h);if(l){fb=1;vx_d3d_revive_obj++;}}
  if(!l){uint32_t *g=vx_d3d_revive_dbg;const DDRAWI_DDRAWSURFACE_LCL *nk=(const DDRAWI_DDRAWSURFACE_LCL*)s->native_key,*bk=(const DDRAWI_DDRAWSURFACE_LCL*)key; /* .853: what reason 5 was judged on (QueryPhases 660-671) */
   memset(g,0,12*4);g[0]=s->native_key;g[1]=h;g[2]=nk&&!IsBadReadPtr(nk,sizeof(*nk))&&nk->lpSurfMore&&!IsBadReadPtr(nk->lpSurfMore,sizeof(*nk->lpSurfMore))?nk->lpSurfMore->dwSurfaceHandle:0xFFFFFFFFUL;
   g[3]=nk&&!IsBadReadPtr(nk,sizeof(*nk))?nk->dwFlags:0xFFFFFFFFUL;g[4]=key;g[5]=bk&&!IsBadReadPtr(bk,sizeof(*bk))&&bk->lpSurfMore&&!IsBadReadPtr(bk->lpSurfMore,sizeof(*bk->lpSurfMore))?bk->lpSurfMore->dwSurfaceHandle:0xFFFFFFFFUL;
   g[6]=bk&&!IsBadReadPtr(bk,sizeof(*bk))?bk->dwFlags:0xFFFFFFFFUL;g[7]=rv_root;g[8]=bk&&!IsBadReadPtr(bk,sizeof(*bk))?bk->ddsCaps.dwCaps:0xFFFFFFFFUL;g[9]=0x5;
   *why=5;return 0;}
  key=(uint32_t)l;}
 else l=(DDRAWI_DDRAWSURFACE_LCL*)key;
 found:
 if(!l||IsBadReadPtr(l,sizeof(*l))||!l->lpGbl||IsBadReadPtr(l->lpGbl,sizeof(*l->lpGbl))){memset(vx_d3d_revive_dbg,0,12*4);vx_d3d_revive_dbg[0]=(uint32_t)l;vx_d3d_revive_dbg[9]=0x55;*why=5;return 0;} /* .853 (review): g[9] 0x55, the object not readable */
 if(fb&&!kept_alive(c,(uint32_t)l)){*why=11;return 0;} /* .853 (review of .853): a surface found through the bound object is one DirectDraw still lists (a forget given up could leave a freed object bound) */
 if((l->dwFlags&DDRAWISURF_INVALID)||(l->lpGbl->dwGlobalFlags&DDRAWISURFGBL_MEMFREE)||!l->lpGbl->fpVidMem){*why=6;return 0;}
 if(!follow(key,&n)){*why=7;return 0;}
 if(fb&&!kept)kept=rv_role; /* .853 (41d): a surface found through the bound object passes the kept surface's tests (a target, or a z-buffer, of the size, format and pitch bound) */
 if(kept){vx3dn_surface f;memset(&f,0,sizeof(f)); /* .815: the kept object described again as a bind would (setrt), and compared with what was bound */
  if(!(kept==1?(l->ddsCaps.dwCaps&DDSCAPS_3DDEVICE)&&VX_D3D_surface_target(l,&f):(l->ddsCaps.dwCaps&DDSCAPS_ZBUFFER)&&VX_D3D_surface(l,&f)))memset(&f,0,sizeof(f));n.width=f.width;n.height=f.height;n.format=f.format;n.pitch=f.pitch;} /* .847 (REVIEW_846I 8e): the pitch too */
 if(kept&&(n.format!=d->format||n.width!=d->width||n.height!=d->height||n.pitch!=d->pitch)){uint32_t *g=vx_d3d_revive_dbg; /* .815: kept, then as it is now (QueryPhases 660-671) */
  g[0]=d->offset;g[1]=d->pitch;g[2]=(d->width<<16)|(d->height&0xFFFF);g[3]=d->format;g[4]=n.offset;g[5]=n.pitch;g[6]=(n.width<<16)|(n.height&0xFFFF);g[7]=n.format;g[8]=l->ddsCaps.dwCaps;g[9]=g[10]=g[11]=0;*why=10;return 0;}
 *d=n;if(fb)*obj=(uint32_t)l;return 1;
}
uint32_t vx_d3d_rv_held[3]; /* .861 (REVIEW_860A 62y): [0] revives that found packets held for the context, [1] the most held then (QueryPhases 1099-1100), [2] (64b) held queues dropped because the generation moved (revive or setrt, 1103) */
static int revive(context_slot *c,const vx3dn_info *info) {
 vx3dn_surface t=c->core.target,z=c->core.depth;surface_table *tb=table_find(c->owner,c->local,0);uint32_t why=0,th=c->core.target_handle,zh=c->core.depth_handle,tk=c->target_key,zk=c->depth_key,kt=0,kz=0,tfb=0,zfb=0,zdrop=0;
 {extern uint32_t vx_d3d_held_n(const vx_d3d_context *);const uint32_t hn=vx_d3d_held_n(&c->core);if(hn){vx_d3d_rv_held[0]++;if(hn>vx_d3d_rv_held[1])vx_d3d_rv_held[1]=hn;
  if(info->generation!=c->core.generation){vx_d3d_hold_drop();vx_d3d_rv_held[2]++;}}} /* .861 (REVIEW_860C 64b, 62y): packets of the old generation dropped before anything is sent */
 /* .851 (the owner on REVIEW_850B: "keep it and finish it"): on for every program, no switch (reason 1 no longer given) */
 if(!t.format&&c->kept_tk){t=c->kept_t;th=0;tk=c->kept_tk;kt=1;} /* .814: the binding kept aside when the mode change freed it */
 if(!z.format&&c->kept_zk){z=c->kept_z;zh=0;zk=c->kept_zk;kz=1;}
 {uint32_t *q=vx_d3d_revive_z; /* .854 (T853: Alt+Tab's depth surface reached revive with neither object nor handle): what each binding was revived from (QueryPhases 952-963) */
  q[0]=zh;q[1]=zk;q[2]=z.offset;q[3]=z.format;q[4]=kz;q[5]=c->depth_key;q[6]=c->core.depth_handle;q[7]=c->dkh;q[8]=th;q[9]=tk;q[10]=kt;q[11]=c->kept_zh;}
 if(!t.format){revive_note(9);return 0;}
 if(!tb&&(th||zh)){revive_note(3);return 0;} /* .814: the table only for a binding by handle (one by object needs none) */
 if(!info->ready){revive_note(2);return 0;}
 if(!revive_one(c,tb,th,tk,kt?1:0,&t,&why,&tfb)){if(why==11)c->kept_tk=0;revive_note(why);return 0;}
 rv_root=tfb?tfb:tk;rv_role=2; /* .853 (41d): the depth surface may be found through the revived target's attachments; .861 (REVIEW_860A 62j): from the object the target was found through */
 {const int okz=revive_one(c,tb,zh,zk,kz?2:0,&z,&why,&zfb);rv_root=0;rv_role=1;
 if(!okz){if(why!=11){revive_note(why+16);return 0;}
  c->kept_zk=0;memset(&z,0,sizeof(z));zk=0;kz=0;zh=0;zfb=0;zdrop=1;why=0;vx_d3d_revive_noz++;} /* .851 (REVIEW_850B): a depth surface destroyed for good: the target revives without depth */}
 if(!t.format||!native_surface(&t,info)||(z.format&&!native_surface(&z,info))){uint32_t *g=vx_d3d_revive_dbg;
  g[0]=t.offset;g[1]=t.pitch;g[2]=(t.width<<16)|(t.height&0xFFFF);g[3]=t.format;g[4]=z.offset;g[5]=z.pitch;g[6]=(z.width<<16)|(z.height&0xFFFF);g[7]=z.format;
  g[8]=info->fb_bytes;g[9]=info->primary_bytes;g[10]=(info->width<<16)|(info->height&0xFFFF);g[11]=(info->pitch<<8)|(info->bpp&0xFF);
  revive_note((!t.format||!native_surface(&t,info))?8:24);return 0;}
 if(!vx_d3d_targets_valid(&t,&z)){revive_note(12);return 0;} /* .851 (REVIEW_850B): the pair checked as a bind checks it */
 if(kt){c->core.target_handle=0;c->target_key=tk;c->tkh=c->kept_th;c->th_sync=0;c->kept_tk=0;vx_d3d_kept[1]++;}
 if(kz){c->core.depth_handle=0;c->depth_key=zk;c->dkh=c->kept_zh;c->dh_sync=0;c->kept_zk=0;vx_d3d_kept[1]++;}
 /* .856 (REVIEW_854C 53a): a side found through the bound object becomes a binding by that object (its handle kept as the noted one);
  * a depth surface destroyed for good leaves no handle, key or synced record behind */
 if(tfb&&!kt){c->tkh=th;c->core.target_handle=0;c->target_key=tfb;c->th_sync=0;}
 if(zfb&&!kz){c->dkh=zh;c->core.depth_handle=0;c->depth_key=zfb;c->dh_sync=0;}
 if(zdrop){c->core.depth_handle=0;c->depth_key=0;c->dkh=0;c->dh_sync=0;memset(&c->dd_sync,0,sizeof(c->dd_sync));}
 c->core.target=t;c->core.depth=z;
 if(kt||tfb)c->td_sync=c->core.target;if(kz||zfb)c->dd_sync=c->core.depth; /* .855 (51a): what revive set, recorded as synced (it was zeroed, so the next call took it for a change) */c->core.generation=info->generation;c->core.lost=0;c->lost_tr=0; /* .872 (CRITIQUE_R10_869 R10-6): no transient mark outlives a revive (a later
  * loss from the core's submission was cleared as transient by it) */vx_d3d_lostst[2]++;return 1;
}
static DWORD WINAPI setrt(vx_ddi_setrt *p) {
 context_slot *c;vx3dn_surface t,z;vx3dn_info info={0};DDRAWI_DDRAWSURFACE_LCL *tl=0,*zl=0;int rtk=0;if(!p)return DDHAL_DRIVER_NOTHANDLED;
 if(!cb_enter()){p->ddrval=DDERR_WASSTILLDRAWING;return DDHAL_DRIVER_HANDLED;}
 memset(&z,0,sizeof(z));c=find(p->dwhContext);p->ddrval=c?DDERR_INVALIDPARAMS:VX_D3D_CONTEXT_BAD;
 {uint32_t was_gen=0,rv=0; /* .811 (T1, under test): a lost context set onto surfaces of the current mode takes it back */
 int got1=0;vx3dn_info i2={0};
 if(c){got1=call(VX_IOCTL_3DN_INFO,0,0,&i2,sizeof(i2));if(got1&&i2.ready&&(c->core.lost||i2.generation!=c->core.generation)){rv=1;was_gen=c->core.generation;c->core.lost=0;c->core.generation=i2.generation;
  if(was_gen!=i2.generation&&vx_d3d_hold_is(&c->core)){vx_d3d_hold_drop();vx_d3d_rv_held[2]++;}}} /* .861 (REVIEW_860C 64b): the context's held packets carry the old generation (the VxD refused them and setrt answered SURFACELOST): dropped when the generation moves */
 {const int got=c&&(got1?(info=i2,1):call(VX_IOCTL_3DN_INFO,0,0,&info,sizeof(info))); /* .861 (SPD861, REVIEW_860C 64g): the first INFO answer serves both (a ring-0 round trip less) */ /* .847 (REVIEW_846I 7e): asked first; a "not ready" loss of the same generation healed (as DrawPrimitives2) */
 if(got&&c->core.lost&&c->lost_tr&&info.ready&&info.generation==c->core.generation){c->core.lost=0;c->lost_tr=0;}
 if(c&&(c->core.lost||!got||!info.ready||info.generation!=c->core.generation)) {
  if(!c->core.lost){note_lost(0x25,info.generation);c->lost_tr=info.generation==c->core.generation;}c->core.lost=1;p->ddrval=DDERR_SURFACELOST;vx_d3d_lostst[1]++;
 } else if(c&&(tl=surface_lcl(p->lpDDS))!=0&&(rtk=VX_D3D_surface_target(tl,&t))!=0&&(!p->lpDDSZ||((zl=surface_lcl(p->lpDDSZ))!=0&&VX_D3D_surface(zl,&z)))&&
           vx_d3d_targets_valid(&t,&z)&&native_surface(&t,&info)&&(!z.format||native_surface(&z,&info))) {
  /* .677 (review of .673, 5): this context's held draws (into the old target) go to the engine before the old target's wait, as the DP2
   * target command has them (the core sends its queue before it): the wait came before them, and a draw sampling the old target next read
   * it before they were drawn */
  uint32_t hr=vx_d3d_hold_is(&c->core)&&hold_is_me()?hold_send_here():0;
  if(hr)p->ddrval=(HRESULT)hr; /* .900A (CRITIQUE_R17C R10-405): the send's own answer (WASSTILLDRAWING with the ring full: retried, not lost), as VX_D3D_Clear does */
  else if(!rt_leave(c,&c->core.target))p->ddrval=DDERR_SURFACELOST; /* v10.479 (review): the wait's lost device answered DD_OK; the target stays */
  else {c->rt_tex=rtk==2; /* v10.456 */
  c->core.target=t;c->core.depth=z;c->core.target_handle=0;c->core.depth_handle=0;
  c->target_key=(uint32_t)tl;c->depth_key=(uint32_t)zl;c->tkh=lcl_h(tl);c->dkh=lcl_h(zl);c->kept_tk=c->kept_zk=0;p->ddrval=DD_OK; /* .814: a new binding drops a kept one */ /* v10.215: interface or local objects, as ContextCreate */
  c->th_sync=0;c->dh_sync=0;memset(&c->td_sync,0,sizeof(c->td_sync));memset(&c->dd_sync,0,sizeof(c->dd_sync));} /* .847 (REVIEW_846I 8d): the handle keys of the old binding forgotten (unbind_surface and revive clear them) */
 }}
 if(rv){c->lost_tr=0;if(p->ddrval==DD_OK)vx_d3d_lostst[2]++;else{c->core.lost=1;c->core.generation=was_gen;}}} /* .875 (CRITIQUE_R10_872 R10-37): the transient mark cleared after a revive either way */
 cb_leave();return DDHAL_DRIVER_HANDLED;
}
static DWORD copy_info(LPDDHAL_GETDRIVERINFODATA p,const void *data,uint32_t bytes) {
 uint32_t n=p->dwExpectedSize<bytes?p->dwExpectedSize:bytes;
 if(n&&!p->lpvData){p->ddRVal=DDERR_INVALIDPARAMS;return DDHAL_DRIVER_HANDLED;}
 {uint32_t k;uint8_t *o=(uint8_t*)p->lpvData;const uint8_t *i=(const uint8_t*)data;for(k=0;k<n;k++)o[k]=i[k];} /* v10.158: plain loop, no C library call in the runtime's context */
 p->dwActualSize=bytes; /* .847 (REVIEW_846I 7f): the structure's full size, as GetDriverInfo's contract and the DDK samples give it (n bytes copied) */p->ddRVal=DD_OK;return DDHAL_DRIVER_HANDLED;
}
#include "vx_d3d_legacy.inc"
static int guid(const GUID *a,uint32_t d1,uint16_t d2,uint16_t d3,const uint8_t *d4) {return a->Data1==d1&&a->Data2==d2&&a->Data3==d3&&!memcmp(a->Data4,d4,8);}
static DWORD get_driver_info(LPDDHAL_GETDRIVERINFODATA p) {
 static const uint8_t a[8]={0xA9,0xB6,0,0xAA,0,0xC0,0x99,0x3E},b[8]={0x89,0xAB,0,0xA0,0xC9,5,0x41,0x29};
 static const uint8_t z[8]={0x9B,0x1B,0,0xAA,0,0xBB,0xB8,0xAE},u[8]={0x8C,0xE1,0,0xA0,0xC9,6,0x29,0xA8};
 static const uint8_t m[8]={0xB6,0x40,0,0xAA,0,0xA1,0xF9,0x6A},two[8]={0x88,0x9D,0,0xAA,0,0xBB,0xB7,0x6A};
 if(!p)return DDHAL_DRIVER_NOTHANDLED;p->dwActualSize=0;p->ddRVal=DDERR_CURRENTLYNOTAVAIL;
 if(guid(&p->guidInfo,0xDDF41230UL,0xEC0A,0x11D0,a))return copy_info(p,&callbacks3,sizeof(callbacks3));
 if(guid(&p->guidInfo,0x0BA584E1UL,0x70B6,0x11D0,two))return copy_info(p,&callbacks2,sizeof(callbacks2));
 if(guid(&p->guidInfo,0x7DE41F80UL,0x9D93,0x11D0,b)) {
  vx_ddi_extended e;memset(&e,0,sizeof(e));e.dwSize=sizeof(e);e.dwMaxAnisotropy=16; /* v10.199: XP's, CLXP3D T47 */
  /* v10.169: one texture stage: DISABLE, SELECTARG1, SELECTARG2, MODULATE (drawn as the texel until a modulate program is proven), one coordinate set */
  e.dwTextureOpCaps=(D3DTEXOPCAPS_DISABLE|D3DTEXOPCAPS_SELECTARG1|D3DTEXOPCAPS_SELECTARG2|D3DTEXOPCAPS_MODULATE|D3DTEXOPCAPS_MODULATE2X|D3DTEXOPCAPS_MODULATE4X|D3DTEXOPCAPS_ADD|D3DTEXOPCAPS_ADDSIGNED|D3DTEXOPCAPS_BLENDDIFFUSEALPHA|D3DTEXOPCAPS_BLENDTEXTUREALPHA|
   D3DTEXOPCAPS_ADDSIGNED2X|D3DTEXOPCAPS_SUBTRACT|D3DTEXOPCAPS_ADDSMOOTH|D3DTEXOPCAPS_BLENDFACTORALPHA|D3DTEXOPCAPS_BLENDCURRENTALPHA|
   D3DTEXOPCAPS_MODULATEALPHA_ADDCOLOR|D3DTEXOPCAPS_MODULATECOLOR_ADDALPHA|
   D3DTEXOPCAPS_BLENDTEXTUREALPHAPM|D3DTEXOPCAPS_PREMODULATE|D3DTEXOPCAPS_MODULATEINVALPHA_ADDCOLOR|D3DTEXOPCAPS_MODULATEINVCOLOR_ADDALPHA|D3DTEXOPCAPS_DOTPRODUCT3|D3DTEXOPCAPS_BUMPENVMAP|D3DTEXOPCAPS_BUMPENVMAPLUMINANCE); /* v10.208: 0xFFFFFF (bump); v10.206: 0x9FFFFF; v10.198: + the ops vx_d3d_compose builds (0x6BFFF) */ /* v10.181: 0x18FF, the ops vx_d3d_program takes; v10.172-180 sent 0xCFF (0x400 is ADDSMOOTH, never taken, and BLENDTEXTUREALPHA 0x1000 was missing) */e.wMaxTextureBlendStages=4;e.wMaxSimultaneousTextures=4;e.dwFVFCaps=4; /* .885 (the owner): four stages, textures and coordinate sets under DirectX 7 too (the core draws a fourth fixed-function stage on unit 3 since .883, R10-188) */ /* .737 (review audit #56): the trace_mode & 2 tests removed (mode is ACCEL_D3D & 1) */ /* .734: three coordinate sets (unit 2 on slot C, T732; the driver's T&L outputs a third set) */
  /* v10.212: switched-off features leave the caps */
  e.dwStencilCaps=0xFF; /* v10.201: KEEP ZERO REPLACE INCRSAT DECRSAT INVERT INCR DECR on D24S8 (cookbook 6.5) */
  {e.dwMinTextureWidth=e.dwMinTextureHeight=1;e.dwMaxTextureWidth=e.dwMaxTextureHeight=2048;e.dwMaxTextureRepeat=2048;e.dwMaxTextureAspectRatio=2048; /* v10.199: 2048 */}
  /* No pure-device, hardware VB/IB or shader caps; hardware T&L only for the probe (.534, ACCEL_D3D_TNL): eight lights, no user clip
   * planes, no vertex blending; D3DVTXPCAPS_TEXGEN, MATERIALSOURCE7, VERTEXFOG, DIRECTIONALLIGHTS, POSITIONALLIGHTS, LOCALVIEWER (0x3F) */
  if(tnl_offer()){e.dwMaxActiveLights=8;e.dwVertexProcessingCaps=0x3FUL;} /* .843 (10b 8) */
  if(p->dwExpectedSize==36)e.dwSize=36;else if(p->dwExpectedSize==84)e.dwSize=84;
  return copy_info(p,&e,e.dwSize);
 }
 /* v10.214: GUID_DDMoreSurfaceCaps: DDSCAPS2_CUBEMAP and all six faces, no extra restriction on any heap (DirectDraw creates no cube
  * surface without it) */
 {static const uint8_t ms[8]={0x88,0x0B,0x00,0xC0,0x4F,0xD9,0x30,0xC5};
  if(guid(&p->guidInfo,0x3B8A0466UL,0xF269,0x11D1,ms)) {
   uint8_t d[4+12+24*8];uint32_t n=p->dwExpectedSize;memset(d,0,sizeof(d));
   if(n<40||n>sizeof(d)||(n-16)%24)return DDHAL_DRIVER_HANDLED;
   ((DWORD*)d)[0]=n;((DWORD*)d)[1]=DDSCAPS2_CUBEMAP|0xFC00UL;
   return copy_info(p,d,n);
  }}
 if(guid(&p->guidInfo,0x93869880UL,0x36CF,0x11D1,z)) {
  /* v10.177: Z16, D24S8, D32 in XP's order */
  struct {DWORD count;DDPIXELFORMAT f[3];} d;memset(&d,0,sizeof(d));d.count=3;
  d.f[0].dwSize=sizeof(DDPIXELFORMAT);d.f[0].dwFlags=DDPF_ZBUFFER;d.f[0].dwZBufferBitDepth=16;d.f[0].dwZBitMask=0xFFFFUL;
  d.f[1].dwSize=sizeof(DDPIXELFORMAT);d.f[1].dwFlags=DDPF_ZBUFFER|DDPF_STENCILBUFFER;d.f[1].dwZBufferBitDepth=32;d.f[1].dwStencilBitDepth=8;d.f[1].dwZBitMask=0xFFFFFF00UL;d.f[1].dwStencilBitMask=0xFFUL;
  d.f[2].dwSize=sizeof(DDPIXELFORMAT);d.f[2].dwFlags=DDPF_ZBUFFER;d.f[2].dwZBufferBitDepth=32;d.f[2].dwZBitMask=0xFFFFFFFFUL;
  return copy_info(p,&d,sizeof(d));
 }
 if(guid(&p->guidInfo,0x406B2F00UL,0x3E5A,0x11D1,m)) {
  DDHAL_DDMISCELLANEOUS2CALLBACKS c;dx7_handles=1;memset(&c,0,sizeof(c));c.dwSize=sizeof(c);
  c.dwFlags=DDHAL_MISC2CB32_CREATESURFACEEX|DDHAL_MISC2CB32_GETDRIVERSTATE|DDHAL_MISC2CB32_DESTROYDDLOCAL;c.CreateSurfaceEx=create_surface_ex;c.GetDriverState=get_driver_state;c.DestroyDDLocal=destroy_local;
  return copy_info(p,&c,sizeof(c));
 }
 if(guid(&p->guidInfo,0x2E04FFA0UL,0x98E4,0x11D1,u)) {
  /* This special notification carries the CALLBACK ADDRESS in lpvData,
   * not a readable buffer containing another pointer. Never dereference
   * the runtime's function entry as if it were an output structure. */
  if(p->lpvData){parse_unknown_set((parse_fn)p->lpvData);p->ddRVal=DD_OK;}
  else p->ddRVal=DDERR_INVALIDPARAMS;
  return DDHAL_DRIVER_HANDLED;
 }
 /* GetDriverInfo2 aliases DDStereoMode (dwMagic 0xFFFFFFFF: GetDriverInfo2). DX8 DDI: answered while the DirectX 8 DDI is on; stereo never */
 {static const uint8_t st[8]={0xA1,0xF2,0x00,0xA0,0xC9,0x83,0xEA,0xF6};
  if(guid(&p->guidInfo,0xF828169CUL,0xA8E8,0x11D2,st)&&dx8_gdi2(p))return DDHAL_DRIVER_HANDLED;}
 return DDHAL_DRIVER_HANDLED;
}
DWORD WINAPI VX_D3D_GetDriverInfo(LPDDHAL_GETDRIVERINFODATA p) {
 DWORD r,j;
 r=get_driver_info(p);
 if(p&&p->ddRVal==DD_OK&&p->dwActualSize&&p->lpvData){trace_reply[0]=p->guidInfo.Data1;{const DWORD got=p->dwActualSize<p->dwExpectedSize?p->dwActualSize:p->dwExpectedSize; /* .847 (review): what was copied (dwActualSize is the full size now) */probe_words(trace_reply+1,p->lpvData,got>=28?7:(int)(got/4));}}
 if(p){j=trace_count&31;trace_ring[j][0]=p->guidInfo.Data1;trace_ring[j][1]=p->dwExpectedSize;trace_ring[j][2]=p->dwActualSize;trace_ring[j][3]=(DWORD)p->ddRVal;trace_count++;}
 return r;
}
/* v10.159: execute/command buffers in system memory, as JHRobotics' vmhal9x (a working Win98 D3D HAL on the same vmdisp9x base) does:
 * the runtime allocates them (PLEASEALLOC_USERMEM) and frees them; lock hands back that memory. Wired for ACCEL_D3D 3 (v10.165). */
#ifndef DDHAL_PLEASEALLOC_USERMEM
#define DDHAL_PLEASEALLOC_USERMEM 0x00000004UL
#endif
/* v10.149: the HAL is advertised when built with --d3d-experimental, or when HKLM\Software\VX85598 ACCEL_D3D (DWORD) is nonzero. Default 0 until
 * the board has run VX3DM1 and VXDX7; the native endpoint (VX3DM1) exists either way. */
/* v10.150: what DirectDraw asked GetDriverInfo, read back by VXDX7 through VX_D3D_QueryTrace. Shared DLL data: every process sees one copy. */
/* v10.174: the last D3DTSS_ADDRESS, ADDRESSU, ADDRESSV values stage 0 received in DrawPrimitives2, and a mask of which arrived */
/* v10.175: then out[4] = records in the ring (max 16), out[5..] pairs (call << 16 | state, value), oldest first */
DWORD WINAPI VX_D3D_QueryTSS(DWORD *out,DWORD n) {
 DWORD k,c=vx_d3d_addr_count,m=c>16?16:c,first=c-m;if(!out||n<4)return 0;for(k=0;k<4;k++)out[k]=vx_d3d_tss_seen[k];
 if(n<5+2*m)return 4;out[4]=m;for(k=0;k<m;k++){out[5+k*2]=vx_d3d_addr_ring[(first+k)%16][0];out[6+k*2]=vx_d3d_addr_ring[(first+k)%16][1];}
 return 5+2*m;
}
DWORD WINAPI VX_D3D_QueryTrace(DWORD *out,DWORD n) {
 DWORD i,k=0,c=trace_count;
 if(!out||n<28)return 0;
 out[k++]=0x00020000UL;out[k++]=trace_inits;out[k++]=trace_mode;out[k++]=c;
 out[k++]=shared_hal?shared_hal->vxBuilds:0;out[k++]=shared_hal?shared_hal->vxSetInfo:0;out[k++]=shared_hal?shared_hal->vxBuiltCaps:0;out[k++]=shared_hal?shared_hal->vxBuiltSurfCaps:0;
 for(i=0;i<8;i++)out[k++]=trace_reply[i];
 for(i=0;i<12;i++)out[k++]=0;
 for(i=0;i<32&&i<c&&k+4<=n;i++){DWORD j=(c>32?c-32+i:i)&31;out[k++]=trace_ring[j][0];out[k++]=trace_ring[j][1];out[k++]=trace_ring[j][2];out[k++]=trace_ring[j][3];}
 return k;
}

static DWORD d3d_registry(void) { /* the VxD reads the registry (ACCEL_D3D) and answers control query 0xFFFFFE50; this shared DLL imports only kernel32/user32/gdi32 */
 HANDLE h=CreateFileA("\\\\.\\VX85598",0,0,NULL,OPEN_EXISTING,0,NULL); DWORD code=0xFFFFFE50UL,o[4],got=0; DWORD on=0;
 vx_d3d_hold_on=1; /* .551: the queue held across DrawPrimitives2 calls, always (ACCEL_D3D_HOLD removed: GTA3 on .550, median 93 -> 76 ms) */
 if(h==INVALID_HANDLE_VALUE) return 0;
 memset(o,0,sizeof(o));
 if(DeviceIoControl(h,0x85500012UL,&code,4,o,16,&got,NULL)&&got==16&&o[1]==0x56584433UL) {on=o[0];if(o[2]&0x400UL){event_log_file=(o[2]>>1)&1;vx_d3d_ckey_on=(o[2]>>2)&1;} /* .737: bit 13 (ACCEL_D3D_SAMPLE) retired */if(o[2]&0x800UL){vx_d3d_mipcap=(o[2]>>4)&1;vx_d3d_texhint=(o[2]>>5)&1;{extern uint32_t vx_d3d_texruns;vx_d3d_texruns=1;} /* .528; .529: always (.621-.622 had a test switch: the seam test cleared the texture change inside a packet) *//* .531: bit 6 (ACCEL_D3D_IX384) retired: 384 always */vx_d3d_indexed=(o[2]>>7)&1;vx_d3d_rtnowait=(o[2]>>12)&1;{extern uint32_t vx_d3d_ixpass;vx_d3d_ixpass=(o[2]>>16)&1;{vx_d3d_infocache=(o[2]>>17)&1;vx_d3d_delta=(o[2]>>20)&1;tnl_reg=(o[2]>>21)&1; /* .534: bit 21 ACCEL_D3D_TNL; .851 (REVIEW_850B 37f): into a local first */
  /* .543: the driver's T&L is SSE only (vx_d3d_tnl.inc): offered only when the processor has FXSR, SSE and SSE2 (CPUID 1 EDX bits 24-26)
   * and the system saves the XMM registers (CR4 OSFXSR, bit 9): the VxD's control 0xFFFFFE34, as VXGL.DLL reads it */
  /* .545: the same answer sets vx_d3d_sse2 (the indexed pass-through's span kernels, vx_d3d_span.inc), with or without the T&L */
  {extern uint32_t vx_d3d_sse2;DWORD q=0xFFFFFE34UL,x[4]={0,0,0,0},g2=0;
   const uint32_t s2=DeviceIoControl(h,0x85500012UL,&q,4,x,16,&g2,NULL)&&g2==16&&x[1]==0x31455353UL&&(x[2]&0x07000000UL)==0x07000000UL&&(x[0]&0x200UL);
   sse2_hw=s2;tnl_hw=s2?tnl_reg:0;
   if(!sse_known){vx_d3d_sse2=sse2_hw;vx_d3d_tnl=tnl_hw;} /* .851 (REVIEW_850B 37f): the shared flags only before the first answer (no lock here: a mode change's rebuild ran under another process's callback); save_mx sets them for each call after */
   sse_known=1;} /* .820 (B6): what is offered; each call's own values from these (save_mx) */
  /* .743 (T742's pursuit profiles: the merged core's rewritten tnk_pos 9% faster on the VX855's C7, 19% slower on the VX900's Nano): the
   * rewritten kernel only on VIA's in-order family (CentaurHauls, family 6, model below 15: C7, Eden); every other processor the one of
   * .544-.741 */
  {extern uint32_t vx_d3d_tn_pos_old;const DWORD a=hal_cpu1();vx_d3d_tn_pos_old=!(hal_cpu0()==0x746E6543UL&&((a>>8)&15)==6&&((a>>4)&15)<15&&!((a>>16)&15));}
 }}} /* .522: bits 17 ACCEL_D3D_INFOCACHE, 18 ACCEL_D3D_IXPF */ /* v10.456; .515: bits 14-15 ACCEL_D3D_HWCULL, 16 ACCEL_D3D_IXPASS */if(o[3]&0x80000000UL)vx_d3d_prepack=(o[3]>>26)&1;} /* .892 (R10-353): the feature word no longer adopted (gone) */ /* .527: bits 28-30 (FASTVV, VRECIPE, FASTMATCH) removed */ /* v10.454: bit 28 ACCEL_D3D_FASTVV */ /* v10.445: bits 29 ACCEL_D3D_VRECIPE, 30 ACCEL_D3D_FASTMATCH */ /* v10.443: bit 28 ACCEL_D3D_QDIRECT */ /* v10.442: bit 27 ACCEL_D3D_PAIRLIST */ /* v10.441: bit 26 ACCEL_D3D_PREPACK */ /* o[1] tag 'VXD3' guards against an older VxD; o[2] (v10.179) ACCEL_HEAP_ALIGN */
 CloseHandle(h); return on;
}
/* .818 (findings after VXCRACK on .816, lower items): a mode change rebuilds the HAL while other programs may be calling through these
 * tables: they were zeroed and filled in place (a callback, a capability or a texture format read as 0 meanwhile). Each is now built in
 * a copy of its own (the *_n below) and written over the live one once, every field from its old value to its new (the same values when
 * nothing changed) */
static vx_ddi_global global_caps_n;static vx_ddi_callbacks callbacks_n;static vx_ddi_callbacks2 callbacks2_n;static vx_ddi_callbacks3 callbacks3_n;
static DDSURFACEDESC tex_formats_n[13];
static DDSURFACEDESC *const tex_formats_live=tex_formats; /* (the live array, named apart from the copy inside VX_D3D_init) */
void VX_D3D_init(void *ctx) {
 D3DPRIMCAPS *p;vx_ddi_desc *h;VMDAHAL_D3DCAPS_t flags_n;
#define global_caps global_caps_n
#define callbacks callbacks_n
#define callbacks2 callbacks2_n
#define callbacks3 callbacks3_n
#define tex_formats tex_formats_n
 ic_drop(); /* .522: a HAL rebuild (a mode change): the readiness answer asked again */
 shared_hal=ctx;
 /* v10.185: kept across HAL rebuilds (each mode change rebuilds the HAL): what an application did before a mode switch stays readable */
 if(diagnostic.cb!=sizeof(diagnostic)||diagnostic.version!=0x0002000BUL){memset(&diagnostic,0,sizeof(diagnostic));diagnostic.cb=sizeof(diagnostic);diagnostic.version=0x0002000BUL;}
 /* v10.60's Win16 bootstrap reads these existing capability slots. */
 memset(&flags_n,0,sizeof(flags_n));
 memset(&global_caps,0,sizeof(global_caps));global_caps.dwSize=sizeof(global_caps);h=&global_caps.hwCaps;
 h->dwSize=sizeof(*h);h->dwFlags=D3DDD_COLORMODEL|D3DDD_DEVCAPS|D3DDD_BCLIPPING|D3DDD_LINECAPS|D3DDD_TRICAPS|D3DDD_DEVICERENDERBITDEPTH|D3DDD_DEVICEZBUFFERBITDEPTH|D3DDD_MAXVERTEXCOUNT;
 h->dcmColorModel=D3DCOLOR_RGB;h->dwDevCaps=D3DDEVCAPS_EXECUTESYSTEMMEMORY|D3DDEVCAPS_DRAWPRIMTLVERTEX|D3DDEVCAPS_FLOATTLVERTEX|D3DDEVCAPS_TLVERTEXSYSTEMMEMORY|D3DDEVCAPS_DRAWPRIMITIVES2|D3DDEVCAPS_HWRASTERIZATION;
 h->bClipping=FALSE;h->dpcLineCaps.dwSize=sizeof(D3DPRIMCAPS);p=&h->dpcTriCaps;p->dwSize=sizeof(*p);
 p->dwMiscCaps=D3DPMISCCAPS_MASKZ|D3DPMISCCAPS_CULLNONE|D3DPMISCCAPS_CULLCW|D3DPMISCCAPS_CULLCCW; /* v10.178: + MASKZ (ZWRITEENABLE works) */
 /* v10.178 (WinTune 98 "Could not find any compatible devices"): the raster caps were empty. Z test and subpixel accuracy are what the
  * hardware does (VXDX7 --draw and --raster: Z with every ZFUNC, float vertices); DX5-style device checks look for D3DPRASTERCAPS_ZTEST. */
 (void)d3d_registry(); /* v10.215: the feature switches before the caps that depend on them (the DITHER cap was set from the default) */
 {DWORD in[2],o[8];int got;in[0]=0xBC;in[1]=0x44B;memset(o,0,sizeof(o)); /* the VxD's switches (TEXDBG BC 44B word 7) */
  got=call(VX_IOCTL_3DN_TEXDBG,in,8,o,32); /* .851 (37f): what is offered, not a call's own value; .888 (CRITIQUE_R15C_888 R10-299): with the driver's T&L off too (the DirectX 8 DDI and pixel shaders need none of it: ACCEL_D3D_TNL 0 left DirectX 8 games with neither; vertex shaders keep R10-290's T&L test) */
  /* DX8 DDI: the DirectX 8 DDI (word 7 bit 3; VXREG DX8 ON / OFF): DDHALINFO_GETDRIVERINFO2 tells DirectDraw to ask GetDriverInfo2 */
  /* .875 (CRITIQUE_R10_872 R10-61): a query that failed keeps the last good answer (it turned DirectX 8 off under every running DirectX 8
   * device: their DX8 tokens went straight into the DirectX 7 core); only an answer that says off turns them off */
  if(got&&(o[0]&0xFF)==0xBC&&o[1]==0x44B){
  vx_d3d_dx8_on=(o[7]>>3)&1;
  {extern uint32_t vx_d3d_ps_on;vx_d3d_ps_on=vx_d3d_dx8_on&&((o[7]>>6)&1);}
  /* .805: pixel shaders offered (word 7 bit 6; VXREG PS ON / OFF) */

  {extern uint32_t vx_d3d_vs_on;vx_d3d_vs_on=vx_d3d_dx8_on&&((o[7]>>7)&1)&&tnl_offer_sys();}} /* .894 (R10-335): not with the driver's T&L off */
  if(vx_d3d_dx8_on)shared_hal->cb32.flags|=DDHALINFO_GETDRIVERINFO2;else shared_hal->cb32.flags&=~(DWORD)DDHALINFO_GETDRIVERINFO2;}
 if(tnl_offer_sys())h->dwDevCaps|=0x10000UL; /* .872 (R10-5): the system's answer (shared caps); .843 (10b 8): this caller's answer. D3DDEVCAPS_HWTRANSFORMANDLIGHT: the driver's T&L (.536); .601: on by default */
 p->dwRasterCaps=D3DPRASTERCAPS_ZTEST|D3DPRASTERCAPS_SUBPIXEL|0x80UL|0x100UL|0x1UL|0x4000UL; /* v10.196: + FOGVERTEX, FOGTABLE (fog, v10.195); v10.201: + DITHER, ZBIAS */
 if(tnl_offer_sys())p->dwRasterCaps|=0x10000UL; /* .872 (R10-5): the system's; .843 (REVIEW_841K 10b 9): D3DPRASTERCAPS_FOGRANGE while the driver's T&L is offered (it honours RANGEFOGENABLE, tnl.inc; the fog unit's shortcut declines it) */
 p->dwZCmpCaps=255;p->dwSrcBlendCaps=0x1FFF;p->dwDestBlendCaps=0x3FF;p->dwAlphaCmpCaps=255; /* v10.177: every blend factor (SRCALPHASAT/BOTH* as source only), alpha test */
 p->dwShadeCaps=D3DPSHADECAPS_COLORFLATRGB|D3DPSHADECAPS_COLORGOURAUDRGB|D3DPSHADECAPS_SPECULARFLATRGB|D3DPSHADECAPS_SPECULARGOURAUDRGB|D3DPSHADECAPS_ALPHAFLATBLEND|D3DPSHADECAPS_ALPHAGOURAUDBLEND|0x80000UL|0x40000UL; /* .722: + FOGFLAT (0x40000): Hellbender requires FOGVERTEX, FOGFLAT and FOGGOURAUD (its EnumDevices callback, HELLBEND.EXE 0x402E40) and said "Your 3D adapter will not allow you to see fog" without it; flat-shaded draws keep the fog factor (the specular alpha) per vertex (.663, the clipper too), so fog works in flat shading. v10.196: + FOGGOURAUD. v10.178: + specular (XP's specular programs, v10.172) */
 h->dwDeviceRenderBitDepth=DDBD_16|DDBD_32;h->dwDeviceZBufferBitDepth=DDBD_16|DDBD_32;h->dwMaxVertexCount=4096;
 /* v10.188: was 65535. D3DIM.DLL 4.07.00.0700 (the DirectX 3/5/6 interfaces) sizes its TL vertex buffer at every Execute to at least
  * dwMaxVertexCount (56675380: max(count, hwCaps.dwMaxVertexCount), capped at 4096 only when the count is above it) plus 1 KB: 65535 asked
  * for 65568 vertices, more than a vertex buffer holds, the creation failed and every DirectX 3/5 Execute returned E_OUTOFMEMORY (Tunnel).
  * 4096 is the runtime's own cap. */
 memset(&callbacks,0,sizeof(callbacks));callbacks.dwSize=sizeof(callbacks);callbacks.ContextCreate=VX_D3D_Create;callbacks.ContextDestroy=VX_D3D_Destroy;callbacks.ContextDestroyAll=VX_D3D_DestroyAll;
 callbacks.RenderState=0;callbacks.RenderPrimitive=0;callbacks.GetState=0;callbacks.SceneCapture=VX_D3D_Scene; /* .813: no DirectX 3 drawing callbacks (vx_d3d_legacy.inc) */
 /* v10.164: DDRAW.DLL 4.09.00.0904 (BAABB95A) accepts DrawOnePrimitive, DrawOneIndexedPrimitive and DrawPrimitives only all together or none:
  * the DrawPrimitives2 HAL offers none of them (it had the first two, which dropped the whole HAL). */
 memset(&callbacks2,0,sizeof(callbacks2));callbacks2.dwSize=sizeof(callbacks2);callbacks2.dwFlags=3;callbacks2.SetRenderTarget=setrt;
 callbacks2.Clear=VX_D3D_Clear;
 memset(&callbacks3,0,sizeof(callbacks3));callbacks3.dwSize=sizeof(callbacks3);callbacks3.dwFlags=4|8;callbacks3.ValidateTextureStageState=VX_D3D_Validate;callbacks3.DrawPrimitives2=VX_D3D_DP2;
 {DWORD mode=d3d_registry()&1; /* ACCEL_D3D: 1 (default) the DirectX 6/7 HAL (DrawPrimitives2, CreateSurfaceEx), 0 off. v10.430: the DirectX
  * 5-style HAL (3: execute buffers, no GetDriverInfo), never drawn on the board, is gone; 3 now means 1. */
 {static const char zero_eb[sizeof(shared_hal->d3dhal_exebuffcallbacks)];if(memcmp(&shared_hal->d3dhal_exebuffcallbacks,zero_eb,sizeof(zero_eb)))memset(&shared_hal->d3dhal_exebuffcallbacks,0,sizeof(shared_hal->d3dhal_exebuffcallbacks));} /* (.818: never set: written only if not already 0) */
 {
  global_caps.hwCaps.dwDevCaps|=D3DDEVCAPS_DRAWPRIMITIVES2EX; /* v10.164: DDRAW.DLL (BAABB726) drops a HAL that offers CreateSurfaceEx without D3DDEVCAPS_DRAWPRIMITIVES2EX */
  /* v10.169: textures in video memory, A8R8G8B8 and X8R8G8B8, one stage */
  /* v10.172: the order and set of Windows XP's driver (CLXP3D): 32-bit with and without alpha, then the 16-bit formats */
  memset(tex_formats,0,sizeof(tex_formats));
  {static const DWORD fm[13][6]={{DDPF_RGB|DDPF_ALPHAPIXELS,32,0xFF0000UL,0xFF00UL,0xFFUL,0xFF000000UL},{DDPF_RGB,32,0xFF0000UL,0xFF00UL,0xFFUL,0},
    {DDPF_RGB,16,0xF800UL,0x7E0UL,0x1FUL,0},{DDPF_RGB|DDPF_ALPHAPIXELS,16,0x7C00UL,0x3E0UL,0x1FUL,0x8000UL},{DDPF_RGB|DDPF_ALPHAPIXELS,16,0xF00UL,0xF0UL,0xFUL,0xF000UL},
    {DDPF_RGB,16,0x7C00UL,0x3E0UL,0x1FUL,0},{DDPF_LUMINANCE,8,0xFFUL,0,0,0},{DDPF_FOURCC,0,0,0,0,0},{DDPF_FOURCC,0,0,0,0,0},{DDPF_FOURCC,0,0,0,0,0},
    {DDPF_BUMPDUDV,16,0xFFUL,0xFF00UL,0,0},{DDPF_BUMPDUDV|DDPF_BUMPLUMINANCE,16,0x1FUL,0x3E0UL,0xFC00UL,0},{DDPF_BUMPDUDV|DDPF_BUMPLUMINANCE,32,0xFFUL,0xFF00UL,0xFF0000UL,0}}; /* v10.208: V8U8, L6V5U5, X8L8V8U8 */
   static const DWORD fcc[13]={0,0,0,0,0,0,0,0x31545844UL,0x33545844UL,0x35545844UL,0,0,0};int k; /* v10.199: + L8, DXT1, DXT3, DXT5 */
   for(k=0;k<13;k++){DDSURFACEDESC *t=&tex_formats[k];t->dwSize=sizeof(*t);t->dwFlags=DDSD_CAPS|DDSD_PIXELFORMAT;t->ddsCaps.dwCaps=DDSCAPS_TEXTURE;
    t->ddpfPixelFormat.dwSize=sizeof(DDPIXELFORMAT);t->ddpfPixelFormat.dwFlags=fm[k][0];t->ddpfPixelFormat.dwRGBBitCount=fm[k][1];
    t->ddpfPixelFormat.dwRBitMask=fm[k][2];t->ddpfPixelFormat.dwGBitMask=fm[k][3];t->ddpfPixelFormat.dwBBitMask=fm[k][4];t->ddpfPixelFormat.dwRGBAlphaBitMask=fm[k][5];t->ddpfPixelFormat.dwFourCC=fcc[k];}}
  global_caps.dwNumTextureFormats=13;global_caps.lpTextureFormats=tex_formats_live; /* v10.212: the bump formats are the last three; .818: the live array (filled from the copy below) */
  global_caps.hwCaps.dwDevCaps|=D3DDEVCAPS_TEXTUREVIDEOMEMORY;
  p->dwTextureCaps=1|2|4|8|0x400|0x800; /* v10.214: + CUBEMAP; .600: + D3DPTEXTURECAPS_TRANSPARENCY (8): colour-keyed textures are drawn (v10.197) and DirectX 3/5 programs look for the bit before they use them (PC Player D3D Bench: "transparent textures not available") */
  /* v10.456 (cookbook 24.8; Velocity9x: 3DMark2001 refused its first mipmapped texture without it): ACCEL_D3D_MIPCAP (default 1) adds
   * D3DPTEXTURECAPS_MIPMAP (0x4000, DirectX 8's name for what the filter caps and DDSCAPS_MIPMAP already offer; a cube map's levels are
   * not sampled here, so no MIPCUBEMAP). VXRTT reports what Direct3D 8 makes of it. */
  if(vx_d3d_mipcap)p->dwTextureCaps|=0x4000UL;                       /* D3DPTEXTURECAPS_PERSPECTIVE (v10.172: W carries rhw) | POW2 | ALPHA | PROJECTED (v10.208, T151) */
  p->dwTextureFilterCaps=1|2|0x100|0x200|0x1000000UL|0x2000000UL; /* NEAREST LINEAR MINFPOINT MINFLINEAR MAGFPOINT MAGFLINEAR */
  /* v10.199: + MIPNEAREST MIPLINEAR LINEARMIPNEAREST LINEARMIPLINEAR, MINFANISOTROPIC, MIPFPOINT MIPFLINEAR (CLXP3D T21-T23, T47);
   * raster + MIPMAPLODBIAS, ANISOTROPY */
  p->dwTextureFilterCaps|=4|8|0x10|0x20|0x400|0x10000UL|0x20000UL;p->dwRasterCaps|=0x2000UL|0x20000UL;
  /* v10.178: legacy TEXTUREMAPBLEND modes (the DirectX 6+ runtime maps them to stage 0, all of which run): DECAL MODULATE DECALALPHA
   * MODULATEALPHA COPY ADD. DX5-style applications check these before they accept a device. */
  p->dwTextureBlendCaps=D3DPTBLENDCAPS_DECAL|D3DPTBLENDCAPS_MODULATE|D3DPTBLENDCAPS_DECALALPHA|D3DPTBLENDCAPS_MODULATEALPHA|D3DPTBLENDCAPS_COPY|D3DPTBLENDCAPS_ADD;
  p->dwTextureAddressCaps=1|2|4|0x10|8; /* WRAP MIRROR CLAMP INDEPENDENTUV; v10.304: BORDER */
 } /* v10.164: DDRAW.DLL (BAABB726) drops a HAL that offers CreateSurfaceEx without D3DDEVCAPS_DRAWPRIMITIVES2EX */
 {global_caps.hwCaps.dpcLineCaps=global_caps.hwCaps.dpcTriCaps;global_caps.hwCaps.dpcLineCaps.dwMiscCaps&=D3DPMISCCAPS_MASKZ;} /* v10.201: lines and points draw with every triangle state (CLXP3D T62-T64) */
 trace_inits++; trace_mode=mode; dx7_handles=0; rs_count=0; draw_count=0; shared_hal->vxD3DMode=mode;
#undef global_caps
#undef callbacks
#undef callbacks2
#undef callbacks3
#undef tex_formats
 /* .818: the copies over the live tables, once */
 memcpy(tex_formats,tex_formats_n,sizeof(tex_formats));memcpy(&callbacks,&callbacks_n,sizeof(callbacks));memcpy(&callbacks2,&callbacks2_n,sizeof(callbacks2));
 memcpy(&callbacks3,&callbacks3_n,sizeof(callbacks3));memcpy(&global_caps,&global_caps_n,sizeof(global_caps));
if(mode&1) {
 diagnostic.enabled=1;
 flags_n.ddscaps=DDSCAPS_3DDEVICE|DDSCAPS_ZBUFFER|DDSCAPS_TEXTURE|DDSCAPS_MIPMAP; /* v10.169; v10.199: + MIPMAP */
 flags_n.caps2=DDCAPS2_CANRENDERWINDOWED;
 flags_n.zcaps=DDBD_16|DDBD_32; /* v10.177 */
 memcpy(&shared_hal->d3dhal_flags,&flags_n,sizeof(flags_n)); /* .818: in one copy (it was zeroed above and filled here) */
 shared_hal->d3dhal_global=(DWORD)&global_caps;shared_hal->d3dhal_callbacks=(DWORD)&callbacks;
 shared_hal->cb32.GetDriverInfo=VX_D3D_GetDriverInfo;
} else {
 memcpy(&shared_hal->d3dhal_flags,&flags_n,sizeof(flags_n));shared_hal->d3dhal_global=0;shared_hal->d3dhal_callbacks=0;
 shared_hal->cb32.GetDriverInfo=0; /* .818: DriverInit keeps the old value until here (it zeroed it before) */
 }}
}
/* ABI facts checked against the pinned DDK declarations during development. */
const DWORD VXDD3DABI[]={sizeof(vx_ddi_create),sizeof(vx_ddi_dp2),offsetof(vx_ddi_dp2,ddrval),offsetof(vx_ddi_dp2,dwErrorOffset),
 sizeof(vx_ddi_callbacks),sizeof(vx_ddi_callbacks2),sizeof(vx_ddi_callbacks3),sizeof(vx_ddi_global),sizeof(vx_ddi_extended),sizeof(vx3dn_packet),sizeof(vx3dn_info),
 offsetof(DDRAWI_DDRAWSURFACE_MORE,dwSurfaceHandle),offsetof(DDRAWI_DDRAWSURFACE_MORE,ddsCapsEx),
 offsetof(DDHAL_CREATESURFACEEXDATA,ddRVal),offsetof(DDHAL_DESTROYDDLOCALDATA,ddRVal),(DWORD)&global_caps};
/* .900A (MON-4): the counting wrappers (see vx_d3d_hal.h) */
#undef IsBadReadPtr
#undef IsBadWritePtr
uint32_t vx_mon4[5];
#ifdef __WATCOMC__
static unsigned m4_tsc(void);
#pragma aux m4_tsc = ".586" "rdtsc" value [eax] modify exact [eax edx];
#else
static unsigned m4_tsc(void) {return 0;}
#endif
BOOL vx_isbad_r(const void *p,UINT n) {extern uint32_t vx_d3d_ftprof;unsigned t;BOOL r;if(!vx_d3d_ftprof)return IsBadReadPtr(p,n);t=m4_tsc();r=IsBadReadPtr(p,n);vx_mon4[1]+=(m4_tsc()-t)>>4;vx_mon4[0]++;if(n>=65536UL)vx_mon4[4]++;return r;}
BOOL vx_isbad_w(void *p,UINT n) {extern uint32_t vx_d3d_ftprof;unsigned t;BOOL r;if(!vx_d3d_ftprof)return IsBadWritePtr(p,n);t=m4_tsc();r=IsBadWritePtr(p,n);vx_mon4[3]+=(m4_tsc()-t)>>4;vx_mon4[2]++;return r;}
