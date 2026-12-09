#define _POSIX_C_SOURCE 199309L
/* .816: the segments tests/dx8_host.c's phase 6 wrote (dx8_host <calls> -1 <seed> pursuit <file>) given to the real core, as the DirectX 8
 * layer gives them (vx_d3d_seg_keep as it was set, vx_d3d_seg_end at each call's end), with the board's core settings (batches, indexed
 * packets, prepacked vertices, ix_pass, texture runs, the queue held across calls). Counted: core calls, packets, the core's time.
 * Written: the triangles drawn, in order, each as its three vertices' words with its texture and the packet's blend and depth words, so
 * two files that differ only in where the segments end can be shown to draw the same picture (dx8_replay a.seg b.seg).
 * Build: gcc -std=c99 -O2 -Isrc tests/dx8_replay.c src/vx_d3d_core.c src/vx_native3d_hw.c -o tests/dx8_replay */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "vx_d3d_core.h"
extern uint32_t vx_d3d_prepack,vx_d3d_ixpass,vx_d3d_indexed,vx_d3d_texruns,vx_d3d_hold_on;
#define RING (512U*1024U)
static uint8_t ring[RING];
typedef struct {uint32_t kind,keep,fvf,stride,bytes,off,count;uint8_t *cmd;} rec;
static rec *recs;static uint32_t nrec;
static uint32_t nzero,packets,subcalls,b_off,b_count,b_stride,b_fvf;
static uint64_t *tri;static uint32_t ntri,captri,want_tris,*trw,*trw1; /* the triangles' signatures; trw: their vertices' first two words, and the packet's form (diagnostics) */
static uint64_t mix(uint64_t h,uint32_t v){h^=v;h*=0x100000001B3ULL;return h;}
static float fw(uint32_t w){float f;memcpy(&f,&w,4);return f;}
/* a triangle of no area draws no pixel: left out of the list (the core's paths differ in which of them they pass on to the engine) */
static int noarea(const uint32_t *w){float a=(fw(w[2])-fw(w[0]))*(fw(w[5])-fw(w[1]))-(fw(w[4])-fw(w[0]))*(fw(w[3])-fw(w[1]));return a==0.0f;}
static void take(const vx3dn_packet *p){
 uint64_t st=1469598103934665603ULL;uint32_t k,ws;
 packets++;if(!want_tris)return;
 st=mix(st,p->blend);st=mix(st,p->z_enable);st=mix(st,p->z_write);st=mix(st,p->raster.blend_src);st=mix(st,p->raster.blend_dst);st=mix(st,p->shader.count);
 for(k=0;k<p->shader.count&&k<32;k++)st=mix(st,p->shader.words[k]);
 if(p->pre.on==2){const uint16_t *ix=VX3DN_CIDX(p);uint32_t ni=p->bursts.b[0]&0xFFFF,run=0;ws=10UL;
  for(k=0;k+2<ni;k+=3){uint64_t h=st;uint32_t j,w;const vx3dn_surface *s=&p->tex.surface;
   while(run<p->runs.n&&p->runs.r[run].at<=k)run++;if(run)s=&p->runs.r[run-1].surface;
   h=mix(h,s->offset);h=mix(h,s->format);
   for(j=0;j<3;j++)for(w=0;w<ws;w++)h=mix(h,p->pre.w[ix[k+j]*ws+w]);
   if(ntri==captri){captri=captri?captri*2:65536;tri=realloc(tri,captri*8);trw=realloc(trw,captri*28);}
   for(j=0;j<3;j++){trw[ntri*7+j*2]=p->pre.w[ix[k+j]*ws];trw[ntri*7+j*2+1]=p->pre.w[ix[k+j]*ws+1];}trw[ntri*7+6]=2|packets<<4;if(noarea(trw+ntri*7)){nzero++;continue;}tri[ntri++]=h;}}
 else{uint32_t b,at=0,nb=p->bursts.n?p->bursts.n:1;ws=p->pre.on?10:0;st=mix(st,p->tex.surface.offset);
  for(b=0;b<nb;b++){uint32_t cnt=p->bursts.n?p->bursts.b[b]&0xFFFF:p->vertex_count,topo=p->bursts.n?p->bursts.b[b]>>16:0,t,nt=topo==1?(cnt>=3?cnt-2:0):cnt/3;
   for(t=0;t<nt;t++){uint64_t h=st;uint32_t j,w,v[3];
    if(topo==1){v[0]=at+t;v[1]=at+t+1;v[2]=at+t+2;}else{v[0]=at+3*t;v[1]=at+3*t+1;v[2]=at+3*t+2;}
    for(j=0;j<3;j++){if(ws)for(w=0;w<ws;w++)h=mix(h,p->pre.w[v[j]*10+w]);else{h=mix(h,p->vertices[v[j]].x);h=mix(h,p->vertices[v[j]].y);h=mix(h,p->vertices[v[j]].color);}}
    if(ntri==captri){captri=captri?captri*2:65536;tri=realloc(tri,captri*8);trw=realloc(trw,captri*28);}
    for(j=0;j<3;j++){trw[ntri*7+j*2]=ws?p->pre.w[v[j]*10]:p->vertices[v[j]].x;trw[ntri*7+j*2+1]=ws?p->pre.w[v[j]*10+1]:p->vertices[v[j]].y;}trw[ntri*7+6]=(ws?1:0)|topo<<2|packets<<4;if(noarea(trw+ntri*7)){nzero++;continue;}tri[ntri++]=h;}
   at+=cnt;}}}
static uint32_t submit(void *c,const vx3dn_packet *p){(void)c;take(p);return 0;}
static uint32_t submit_n(void *c,const vx3dn_packet *p,uint32_t n,uint32_t *done){uint32_t k;(void)c;subcalls++;for(k=0;k<n;k++)take(p+k);*done=n;return 0;}
static int resolve(void *c,uint32_t h,vx3dn_surface *s){(void)c;
 if(h==3){vx3dn_surface t={0,256,64,64,1};*s=t;return 1;}
 if(h>=5&&h<=7){vx3dn_surface t={0x20000+(h-5)*0x1000,32,8,8,4};*s=t;return 1;}
 return 0;}
static uint32_t unknown(void *c,const uint8_t *p,const uint8_t **n){(void)c;(void)p;(void)n;return VX_D3D_UNPARSED;}
static uint32_t bind(void *c,vx_d3d_input *in){(void)c;if(b_off==0xFFFFFFFFUL||!b_count)return VX_D3D_INVALID;
 in->vertices=ring+b_off;in->vertex_count=b_count;in->vertex_stride=b_stride;in->vertex_bytes=b_count*b_stride;in->fvf=b_fvf;return 0;}
static void load(const char *path){FILE *f=fopen(path,"rb");uint32_t w[7];size_t cap=0;
 if(!f){printf("cannot read %s\n",path);exit(1);}
 nrec=0;recs=0;
 while(fread(w,4,7,f)==7){rec *r;if(nrec==cap){cap=cap?cap*2:65536;recs=realloc(recs,cap*sizeof(rec));}r=&recs[nrec++];
  r->kind=w[0];r->keep=w[1];r->fvf=w[2];r->stride=w[3];r->bytes=w[4];r->off=w[5];r->count=w[6];r->cmd=0;
  if(r->kind==1){r->cmd=malloc(r->bytes+4);if(fread(r->cmd,1,r->bytes,f)!=r->bytes){printf("short file\n");exit(1);}}}
 fclose(f);}
static double run(int reps,uint32_t *calls,uint32_t *fails){
 vx_d3d_context ctx;vx3dn_surface tgt={0,256,64,64,1};vx_d3d_services sv;struct timespec a,b;int r;uint32_t k;
 memset(&sv,0,sizeof(sv));sv.submit=submit;sv.submit_n=submit_n;sv.resolve=resolve;sv.unknown=unknown;sv.bind_vertices=bind;
 *calls=0;*fails=0;packets=0;subcalls=0;
 clock_gettime(CLOCK_PROCESS_CPUTIME_ID,&a);
 for(r=0;r<reps;r++){memset(&ctx,0,sizeof(ctx));vx_d3d_init(&ctx,&tgt,0,7);ctx.state.rs[22]=1;
  for(k=0;k<nrec;k++){const rec *q=&recs[k];
   if(q->kind==2){vx_d3d_seg_end();if(vx_d3d_held())vx_d3d_hold_send(&sv);continue;} /* the HAL sends what is held before the frame's Flip: here at each call's end, so the counts do not depend on the queue */
   {vx_d3d_input in;uint32_t err=0,rc;memset(&in,0,sizeof(in));in.commands=q->cmd;in.command_bytes=q->bytes;in.fvf=q->fvf;in.vertex_stride=q->stride;in.render_state_count=256;
    b_off=q->off;b_count=q->count;b_stride=q->stride;b_fvf=q->fvf;vx_d3d_seg_keep=q->keep;
    rc=vx_d3d_dp2(&ctx,&in,&sv,&err);(*calls)++;if(rc)(*fails)++;}}
  want_tris=0;}
 clock_gettime(CLOCK_PROCESS_CPUTIME_ID,&b);
 return (double)(b.tv_sec-a.tv_sec)+(double)(b.tv_nsec-a.tv_nsec)*1e-9;}
int main(int argc,char **argv){
 uint32_t k,calls,fails,pk1,sc1,nt1;uint64_t *t1=0;double t;int reps=argc>3?atoi(argv[3]):5,f;
 if(argc<2){printf("dx8_replay a.seg [b.seg [reps]]\n");return 1;}
 for(k=0;k<RING/32;k++){float v[4]={2.0f+(float)(k%60),2.0f+(float)((k/60)%10)*6.0f+(float)(k%2)*3.0f,0.5f,1.0f},uv[2]={(float)(k%7)/7.0f,(float)(k%5)/5.0f};uint32_t c[2]={0x3F000000UL|(k&0xFFFFUL),0x3F000000UL};
  memcpy(ring+k*32,v,16);memcpy(ring+k*32+16,c,8);memcpy(ring+k*32+24,uv,8);}
 vx_d3d_prepack=1;vx_d3d_ixpass=1;vx_d3d_indexed=1;vx_d3d_texruns=1;vx_d3d_hold_on=1;
 for(f=1;f<argc&&f<=2;f++){
  load(argv[f]);ntri=0;nzero=0;want_tris=1;
  (void)run(1,&calls,&fails);pk1=packets;sc1=subcalls;nt1=ntri;
  t=run(reps,&calls,&fails);
  printf("%s: %u core calls, %u failed, %u packets (%u queue sends), %u triangles (and %u of no area); core %.1f ms a pass (%d passes)\n",argv[f],calls/reps,fails/reps,pk1,sc1,nt1,nzero,t*1e3/reps,reps);
  if(f==1){t1=malloc((size_t)ntri*8+8);memcpy(t1,tri,(size_t)ntri*8);trw1=malloc((size_t)ntri*28+28);memcpy(trw1,trw,(size_t)ntri*28);}
  else{uint32_t n=ntri<nt1?ntri:nt1,j=0;while(j<n&&tri[j]==t1[j])j++;
   if(ntri!=nt1||j<n){uint32_t q;printf("the triangles differ: %u and %u, the first difference at %u\n",nt1,ntri,j);
    for(q=j>2?j-2:0;q<j+4&&q<n;q++){uint32_t e;printf("%u:",q);for(e=0;e<7;e++)printf(" %08X",trw1[q*7+e]);printf("  |");for(e=0;e<7;e++)printf(" %08X",trw[q*7+e]);printf("\n");}
    return 1;}
   printf("the same %u triangles, in the same order, with the same vertices and state\n",ntri);}
  for(k=0;k<nrec;k++)free(recs[k].cmd);free(recs);}
 return 0;
}
