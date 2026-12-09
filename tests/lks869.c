/* .869 (CRITIQUE_R8_866_U2 2-4, the fourth fresh review of .868): the layout slots under their table lock (src/vx_ddraw.c, lks_*), cut
 * from the source by tests/test_869.py and run on the host with stand-ins. Sleep() runs a scripted step (another thread's work done while
 * this one waits) and moves the clock on, so the waits are played through the driver's own functions:
 *  (1) a second Lock while the first Lock converts waits, then counts on the same slot (U2-3: it claimed a second slot);
 *  (2) a Lock while the last Unlock converts back waits for lks_done, then claims afresh (U2-4: it packed again under the spread);
 *  (3) a read-only Lock, a writing Lock and its Unlock, then the read-only Unlock last: the write mark is 1 (U2-2);
 *  (4) a stale handle (its slot freed and claimed again) changes nothing;
 *  (5) the table lock held by an ended process is taken over after 2 s; a converting slot left 5 s is freed;
 *  (6) the table full, an ended process's slots reclaimed; detach and destroy free this process's / this surface's. */
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
typedef uint32_t DWORD;typedef int32_t LONG;
typedef struct {DWORD fpVidMem;} DDRAWI_DDRAWSURFACE_GBL;
typedef struct {DDRAWI_DDRAWSURFACE_GBL *lpGbl;} DDRAWI_DDRAWSURFACE_LCL;
static DWORD cur_pid=100,cur_tid=7,tick=1000;static LONG cur_tok=2;static int dead_pid=0,sleeps;
static void (*on_sleep)(void);
static DWORD GetCurrentProcessId(void){return cur_pid;}
static DWORD GetCurrentThreadId(void){return cur_tid;}
static DWORD GetTickCount(void){return tick;}
static void Sleep(DWORD ms){void (*f)(void)=on_sleep;on_sleep=0;sleeps++;tick+=ms?ms:1;if(f)f();if(sleeps>100000){printf("WRONG endless wait\n");exit(3);}}
static LONG VX_D3D_proc_token(void){return cur_tok;}
static LONG InterlockedExchange(LONG *p,LONG v){LONG o=*p;*p=v;return o;}
static LONG InterlockedIncrement(LONG *p){return ++*p;}
static int under_lock_calls; /* OpenProcess / an ended-process test made while this thread holds the table lock */
static LONG vx_cas(volatile LONG *p,LONG nv,LONG ov){LONG o=*p;if(o==ov)*p=nv;return o;}
static LONG dead_tok=-1; /* -1: any token of dead_pid */
static volatile LONG *lk_word;static DWORD lk_me(void){return cur_tid;}static DWORD lk_me_pid(void){return cur_pid;}
static int pid_dead_t(DWORD pid,LONG tok){if(lk_word&&*lk_word==(LONG)lk_me()&&pid!=lk_me_pid())under_lock_calls++;return (int)pid==dead_pid&&(dead_tok==-1||tok==dead_tok);}
static int lks_needs(DDRAWI_DDRAWSURFACE_LCL *s){return s&&s->lpGbl;}
#define LK_SURF 64
#ifndef SPD6_S130
static unsigned vx_d3d_spd888=1u<<7; /* .888 (S130): the switch on (pa_live's path) */
#define SPD6_ON(b) ((vx_d3d_spd888&(b))!=0)
#define SPD6_S130 (1u<<7)
#endif
typedef void *HANDLE;typedef DDRAWI_DDRAWSURFACE_LCL *LPDDRAWI_DDRAWSURFACE_LCL;
#define PROCESS_QUERY_INFORMATION 0x400
#define FALSE 0
#define STILL_ACTIVE 259
static DWORD reap_gives_id=0,reap_new_pid=0;static LONG reap_new_tok=0;
#include LKS_BODY
static void pa_steal_id(void);
static HANDLE OpenProcess(DWORD a,int b,DWORD pid){(void)a;(void)b;if(lks_lk==(LONG)cur_tid)under_lock_calls++;if(pid==reap_gives_id){pa_steal_id();return 0;}return (HANDLE)1;} /* reap_gives_id: ended, and its ID given to a new process at once */
static int GetExitCodeProcess(HANDLE h,DWORD *c){(void)h;*c=STILL_ACTIVE;return 1;}
static int CloseHandle(HANDLE h){(void)h;return 1;}
#include PA_BODY
static DDRAWI_DDRAWSURFACE_GBL g1,g2,g3;static DDRAWI_DDRAWSURFACE_LCL s1={&g1},s2={&g2},s3={&g3};
static int fails,h1,hu;
static void pa_steal_id(void){DWORD p=cur_pid;LONG t=cur_tok;cur_pid=reap_new_pid;cur_tok=reap_new_tok;(void)pa_count(&s3);cur_pid=p;cur_tok=t;} /* the new process under the ended one's ID locks the primary while pa_reap asks OpenProcess */
#define CHECK(c,m) do{if(c)printf("ok    %s\n",m);else{printf("WRONG %s\n",m);fails++;}}while(0)
static int slots_of(DDRAWI_DDRAWSURFACE_GBL *g){int i,n=0;for(i=0;i<LK_SURF;i++)if(lks_n[i]&&lks_gbl[i]==(DWORD)(uintptr_t)g)n++;return n;}
static int slot_of(DDRAWI_DDRAWSURFACE_GBL *g){int i;for(i=0;i<LK_SURF;i++)if(lks_n[i]&&lks_gbl[i]==(DWORD)(uintptr_t)g)return i;return -1;}
static void ready_h1(void){lks_ready(h1);}
static int c94;static void rehold(void){if(++c94<15000){lks_lk=0;lks_lk=4242;lks_lk_gen++;lks_lk_tid=4242;lks_lk_pid=777;on_sleep=rehold;}else lks_lk=0;} /* one live thread leaving and taking again at every wait, 15 s */
static int c95;static void churn(void){if(++c95<15000){lks_lk=1000+c95;lks_lk_tid=(DWORD)lks_lk;lks_lk_pid=777;on_sleep=churn;}else lks_lk=0;} /* a new live holder every wait for about 15 s, then free */
static int c93;static void publish_late(void){if(++c93<4000)on_sleep=publish_late;else lks_lk=0;} /* a live owner slow to publish, then leaving */
static int c98;static void give_98(void){if(++c98<4000)on_sleep=give_98;else lks_lk=0;} /* the live owner leaves after about 4 s */
static void done_hu(void){lks_done(hu);}
int main(void){int h,wr,trk,i,j;lk_word=&lks_lk;
 /* (1) */
 CHECK(lks_lock(&s1,1,0,&h1)==1&&h1>=0,"S1's first Lock: convert (a handle)");CHECK(lks_n[slot_of(&g1)]==LKS_INIT,"the slot converting");
 sleeps=0;CHECK(lks_lock(&s1,0,1,&h)==-2&&h<0&&sleeps==0&&lks_n[slot_of(&g1)]==LKS_INIT,".873 (R10-28): DONOTWAIT while it converts: busy (-2), no sleep, the slot unchanged");
 on_sleep=ready_h1;sleeps=0;CHECK(lks_lock(&s1,0,0,&h)==0&&h<0,"a second Lock while the first converts: waited, then counted");
 CHECK(sleeps>0&&slots_of(&g1)==1&&lks_n[slot_of(&g1)]==2,"one slot, count 2");
 /* (3) */
 CHECK(lks_lock(&s2,0,0,&h)==1,"S2 read-only first Lock");lks_ready(h);
 CHECK(lks_lock(&s2,1,0,&h)==0,"S2 writing Lock");
 CHECK(lks_unlock(&s2,&wr,&trk,&h)==0&&h<0,"the writer's Unlock not last");
 CHECK(lks_unlock(&s2,&wr,&trk,&hu)==1&&wr==1&&trk==1,"the read-only Unlock last, write mark 1");lks_done(hu);CHECK(slots_of(&g2)==0,"S2 freed after its conversion");
 /* (2) */
 CHECK(lks_unlock(&s1,&wr,&trk,&h)==0,"S1 first Unlock not last");
 CHECK(lks_unlock(&s1,&wr,&trk,&hu)==1&&lks_n[slot_of(&g1)]==LKS_UNL,"S1 last Unlock: converting back");
 i=slot_of(&g1);on_sleep=done_hu;sleeps=0;CHECK(lks_lock(&s1,1,0,&h)==1&&sleeps>0,"a Lock while the last Unlock converts back: waited, then first");
 CHECK(slots_of(&g1)==1&&lks_n[slot_of(&g1)]==LKS_INIT,"one slot, converting again");
 /* (4) */
 j=slot_of(&g1);lks_done(hu);CHECK(lks_n[j]==LKS_INIT,"the old Unlock's handle again: nothing");
 {int old=h;lks_ready(h);lks_unlock(&s1,&wr,&trk,&hu);lks_done(hu);CHECK(lks_lock(&s1,1,0,&h)==1,"claimed again");
  lks_ready(old);CHECK(lks_n[slot_of(&g1)]==LKS_INIT,"a stale Lock handle: nothing");lks_ready(h);lks_unlock(&s1,&wr,&trk,&hu);lks_done(hu);}
 /* (5) */
 {DWORD t1=tick;lks_lk=99;lks_lk_pid=555;lks_lk_tid=99;lks_lk_pub=++lks_lk_gen;dead_pid=555;sleeps=0;lks_enter();CHECK(lks_lk==(LONG)cur_tid&&sleeps>0&&vx_lks_stat[0]==1&&tick-t1<5000,"the table lock of an ended process taken over (after 2 s, before 10)");}
 {DWORD t=cur_tid;cur_tid=99;lks_leave();cur_tid=t;}CHECK(lks_lk==(LONG)cur_tid,"the old holder's leave after the takeover leaves the new owner's lock held");lks_leave();dead_pid=0;
 lks_lk=98;lks_lk_pid=555;lks_lk_tid=97;lks_lk_pub=lks_lk_gen; /* (its number not yet published) */lks_lk_gen++;dead_pid=555;sleeps=0;on_sleep=give_98;lks_enter();CHECK(vx_lks_stat[0]==1&&sleeps>0,"a live new owner (its thread not yet written) is not taken over: waited for its leave");lks_leave();dead_pid=0;
 {uint32_t st=vx_lks_stat[0];lks_lk=999;lks_lk_tid=999;lks_lk_pid=777;sleeps=0;c95=0;on_sleep=churn;lks_enter();CHECK(vx_lks_stat[0]==st&&sleeps>10000,"short live holders one after another for 15 s: never taken over (the wait timed per owner)");lks_leave();}
 {uint32_t st=vx_lks_stat[0];lks_lk=4242;lks_lk_tid=4242;lks_lk_pid=777;sleeps=0;c94=0;on_sleep=rehold;lks_enter();CHECK(vx_lks_stat[0]==st&&sleeps>10000,"one thread holding briefly over and over for 15 s: never taken over (timed per hold)");lks_leave();}
 {uint32_t st=vx_lks_stat[0];lks_lk=4343;lks_lk_tid=4343;lks_lk_pid=555;dead_pid=555;lks_lk_pub=lks_lk_gen;lks_lk_gen++;sleeps=0;c93=0;on_sleep=publish_late;lks_enter();CHECK(vx_lks_stat[0]==st,"a live owner not yet published, its thread and an ended process left from earlier holds: not taken over");lks_leave();dead_pid=0;}
 lks_lk=96;lks_lk_pid=cur_pid;lks_lk_tid=96;lks_lk_pub=++lks_lk_gen;sleeps=0;lks_enter_x(1);CHECK(lks_lk==(LONG)cur_tid&&sleeps<20,"at its exit, a holder of this process taken over at once");lks_leave();
 {uint32_t st=vx_lks_stat[0];DWORD t1=tick;lks_lk=95;lks_lk_pid=555;lks_lk_tid=12345;lks_lk_gen++;sleeps=0;lks_enter();CHECK(lks_lk==(LONG)cur_tid&&vx_lks_stat[0]==st+1&&tick-t1>=10000,"a holder killed before writing its thread: taken over after 10 s");lks_leave();}
 CHECK(lks_lock(&s3,1,0,&h)==1,"S3 first Lock (its converter then dies)");sleeps=0;
 CHECK(lks_lock(&s3,1,0,&h)==1&&sleeps>0&&vx_lks_stat[1]==1,"a slot converting for 5 s freed, claimed afresh");lks_ready(h);lks_unlock(&s3,&wr,&trk,&hu);lks_done(hu);
 /* (6) */
 {DDRAWI_DDRAWSURFACE_GBL gg[LK_SURF];DDRAWI_DDRAWSURFACE_LCL ss[LK_SURF];int k,ok=1;cur_pid=300;
  for(k=0;k<LK_SURF;k++){ss[k].lpGbl=&gg[k];if(lks_lock(&ss[k],1,0,&h)!=1)ok=0;lks_ready(h);}
  CHECK(ok,"64 surfaces of process 300");cur_pid=100;CHECK(lks_lock(&s1,1,0,&h)==-1,"the table full: refused");
  dead_pid=300;CHECK(lks_lock(&s1,1,0,&h)==1,"process 300 ended: reclaimed, claimed");lks_ready(h);dead_pid=0;
  lks_drop(100,0);CHECK(slots_of(&g1)==0,"detach frees this process's");}
 /* (6b) an ended process's slots freed by owner and token: a new process under the reused ID keeps its slot */
 {DDRAWI_DDRAWSURFACE_GBL gg[LK_SURF];DDRAWI_DDRAWSURFACE_LCL ss[LK_SURF];int k,ok=1;cur_pid=400;cur_tok=4;
  for(k=0;k<LK_SURF-1;k++){ss[k].lpGbl=&gg[k];if(lks_lock(&ss[k],1,0,&h)!=1)ok=0;lks_ready(h);}
  ss[LK_SURF-1].lpGbl=&gg[LK_SURF-1];{int z;for(z=0;z<LK_SURF;z++)if(!lks_n[z]){lks_n[z]=1;lks_gbl[z]=(DWORD)(uintptr_t)&gg[LK_SURF-1];lks_pid[z]=400;lks_tok[z]=5;break;}} /* the new process 400 (token 5), its slot claimed before any Lock of its own ran the same-ID sweep */
  cur_pid=100;cur_tok=2;dead_pid=400;dead_tok=4;CHECK(ok&&lks_lock(&s1,1,0,&h)==1,"process 400 (token 4) ended: its slots reclaimed");lks_ready(h);
  CHECK(slots_of(&gg[LK_SURF-1])==1,"the new process 400 (token 5) keeps its slot");dead_pid=0;dead_tok=-1;
  lks_unlock(&s1,&wr,&trk,&hu);lks_done(hu);lks_drop(400,0);}
 /* (6c) a process that locked before this DLL attached in it (token 1), then its token: its slot still its own */
 cur_pid=500;cur_tok=1;CHECK(lks_lock(&s2,1,0,&h)==1,"token 1 (before the attach): first Lock");lks_ready(h);
 cur_tok=6;CHECK(lks_lock(&s3,1,0,&h)==1&&slots_of(&g2)==1,"its token given: another Lock leaves the token-1 slot alone");lks_ready(h);
 CHECK(lks_unlock(&s2,&wr,&trk,&hu)==1&&hu>=0,"its Unlock finds the token-1 slot");lks_done(hu);lks_unlock(&s3,&wr,&trk,&hu);lks_done(hu);
 {int k;for(k=0;k<PA_N;k++)pa_n[k]=0;}cur_tok=1;(void)pa_count(&s1);cur_tok=6;CHECK(pa_uncount(&s1),"the primary-Lock record made under token 1 found and ended under its token");
 cur_pid=100;cur_tok=2;
 /* (7) the primary-Lock records */
 cur_pid=100;{int k;for(k=0;k<PA_N;k++)pa_n[k]=0;}
 CHECK(pa_count(&s1)&&pa_count(&s1),"two primary Locks counted");{int k,c=0;for(k=0;k<PA_N;k++)if(pa_gbl[k]==(DWORD)(uintptr_t)&g1)c+=pa_n[k];CHECK(c==2,"one record, count 2 (U2-1: counted once each)");}
 CHECK(pa_uncount(&s1)&&pa_uncount(&s1)&&!pa_uncount(&s1),"two Unlocks end two brackets, a third nothing");
 cur_pid=200;CHECK(pa_count(&s2),"process 200 locks the primary");cur_pid=100;
 reap_gives_id=200;reap_new_pid=200;reap_new_tok=9;pa_reap();
 {int k,live=0;for(k=0;k<PA_N;k++)if(pa_n[k]&&pa_pid[k]==200&&pa_tok[k]==9)live=1;CHECK(live,"pa_reap leaves a new process's record under a reused ID");}
 reap_gives_id=0;
 cur_pid=300;CHECK(pa_count(&s3)&&pa_take(&s3)==1,"pa_take gives the count");cur_pid=100;
 CHECK(!under_lock_calls,"no OpenProcess or ended-process test of another process under the table lock");
 printf("lks869: %d failure(s)\n",fails);return fails?1:0;}
