/* .816: the cracks hand-over's host checks (VXCRACK v1.3B's meshes through the Direct3D core, the vertex words the VxD is sent).
 * P1 (holes at the left and top edges): a triangle inside the guard band reaches the engine whole: every vertex in the packets is one
 *    of the input's, word for word (no vertex cut at the viewport, none moved onto its edge); the cut ones lie outside the band.
 * P2 (the second pass missing): the same transformed triangles drawn twice in different colour states (DIFFUSE, then TFACTOR with depth
 *    EQUAL, as H7) reach the engine with the same vertex words in the same order, triangle for triangle; also T2's flavours (another
 *    vertex format, a list against an indexed list) and the runtime's clipped fans.
 * The input is made the way Direct3D 7's own vertex processing hands it to a HAL: the floor seen through VXCRACK's moving camera,
 * transformed and divided here, the triangles wholly on the screen as indexed lists, the others clipped to the frustum (to the screen
 * or, with BAND, to a guard band) and sent as fans of new vertices. Exit 0 when every check holds. */
#include "vx_d3d_core.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define W 640
#define H 480
#define FRAMES 40
typedef unsigned short U16;
static float bf(uint32_t u){float f;memcpy(&f,&u,4);return f;}
/* ------------------------------------------------------------------ the meshes and camera (VXCRACK v1.3B's numbers) */
typedef struct {int nx,ny;float x0,x1,y0,y1,px[61*61],py[61*61];U16 ix[60*60*6];int ntri;} MESH;
static MESH mesh[3];
static uint32_t seed;static uint32_t rnd(void){seed=seed*1103515245UL+12345UL;return (seed>>16)&0x7FFF;}
static float frnd(void){return (float)rnd()/32767.0f;}
static void build(int k){ /* 0 floor, 1 big floor, 2 screen mesh larger than the screen (G) */
 MESH *m=&mesh[k];int i,j;float gx[61],gy[61];seed=777UL+(uint32_t)k*91UL;
 if(k==0){m->nx=40;m->ny=40;m->x0=-60;m->x1=60;m->y0=0;m->y1=200;}
 else if(k==1){m->nx=40;m->ny=40;m->x0=-600;m->x1=600;m->y0=-60;m->y1=1600;}
 else {m->nx=40;m->ny=30;m->x0=-200;m->x1=W+200;m->y0=-150;m->y1=H+150;}
 for(i=0;i<=m->nx;i++)gx[i]=m->x0+(m->x1-m->x0)*(float)i/(float)m->nx;
 for(j=0;j<=m->ny;j++)gy[j]=m->y0+(m->y1-m->y0)*(float)j/(float)m->ny;
 for(j=0;j<=m->ny;j++)for(i=0;i<=m->nx;i++){float jx=0,jy=0;
  if(i>0&&i<m->nx)jx=(frnd()*2-1)*0.3f*(gx[1]-gx[0]);if(j>0&&j<m->ny)jy=(frnd()*2-1)*0.3f*(gy[1]-gy[0]);
  m->px[j*(m->nx+1)+i]=gx[i]+jx;m->py[j*(m->nx+1)+i]=gy[j]+jy;}
 m->ntri=0;
 for(j=0;j<m->ny;j++)for(i=0;i<m->nx;i++){U16 a=(U16)(j*(m->nx+1)+i),b=(U16)(a+1),c=(U16)(a+m->nx+1),d=(U16)(c+1);U16 *o=m->ix+m->ntri*3;int dg=(int)(rnd()&1);
  if(k<2){if(!dg){o[0]=a;o[1]=c;o[2]=b;o[3]=b;o[4]=c;o[5]=d;}else{o[0]=a;o[1]=d;o[2]=b;o[3]=a;o[4]=c;o[5]=d;}}
  else{if(!dg){o[0]=a;o[1]=b;o[2]=c;o[3]=b;o[4]=d;o[5]=c;}else{o[0]=a;o[1]=b;o[2]=d;o[3]=a;o[4]=d;o[5]=c;}}
  m->ntri+=2;}
}
static const float ZN=1.0f,ZF=1000.0f,FOVY=1.0471976f;
static float ex,ey,ez,xa[3],ya[3],za[3],xs,ys;
static void camera(int f){
 float yaw=-0.05f+0.0023f*(float)f,p=-0.30f,l;
 ex=0.37f+0.0131f*(float)f;ey=6.0f+0.007f*(float)f;ez=-20.0f+0.173f*(float)f;
 za[0]=(float)(sin(yaw)*cos(p));za[1]=(float)sin(p);za[2]=(float)(cos(yaw)*cos(p));
 xa[0]=za[2];xa[1]=0;xa[2]=-za[0];l=(float)sqrt(xa[0]*xa[0]+xa[2]*xa[2]);xa[0]/=l;xa[2]/=l;
 ya[0]=za[1]*xa[2]-za[2]*xa[1];ya[1]=za[2]*xa[0]-za[0]*xa[2];ya[2]=za[0]*xa[1]-za[1]*xa[0];
 ys=(float)(1.0/tan(FOVY/2));xs=ys/((float)W/(float)H);
}
/* ------------------------------------------------------------------ the runtime's vertex processing */
typedef struct {float cx,cy,cz,cw;} CV;   /* clip space */
static CV clipv[61*61+4096];
static uint8_t vbuf[(61*61+8192)*40];static uint32_t nvb,stride,fvf;
static void put_tl(uint32_t i,const CV *c,uint32_t col){ /* the runtime's divide and viewport: XYZRHW [DIFFUSE] [SPECULAR] */
 float rw=1.0f/c->cw,x=(c->cx*rw+1.0f)*0.5f*(float)W,y=(1.0f-c->cy*rw)*0.5f*(float)H,z=c->cz*rw;uint8_t *p=vbuf+i*stride;
 memset(p,0,stride);memcpy(p,&x,4);memcpy(p+4,&y,4);memcpy(p+8,&z,4);memcpy(p+12,&rw,4);memcpy(p+16,&col,4);if(fvf&0x80){uint32_t s=0xFF000000UL;memcpy(p+20,&s,4);} /* .817: texture sets after it (0) */
}
static void world_clip(int k,int f){MESH *m=&mesh[k];int i;camera(f);
 for(i=0;i<(m->nx+1)*(m->ny+1);i++){float X=m->px[i],Z=m->py[i],Y=0,vx,vy,vz;
  vx=xa[0]*(X-ex)+xa[1]*(Y-ey)+xa[2]*(Z-ez);vy=ya[0]*(X-ex)+ya[1]*(Y-ey)+ya[2]*(Z-ez);vz=za[0]*(X-ex)+za[1]*(Y-ey)+za[2]*(Z-ez);
  clipv[i].cx=vx*xs;clipv[i].cy=vy*ys;clipv[i].cz=vz*ZF/(ZF-ZN)-ZN*ZF/(ZF-ZN);clipv[i].cw=vz;}}
/* 0 inside the six planes (the side planes at gband times the screen) */
static float gband=1.0f;
static float dist(const CV *v,int pl){switch(pl){case 0:return v->cw*gband+v->cx;case 1:return v->cw*gband-v->cx;case 2:return v->cw*gband+v->cy;case 3:return v->cw*gband-v->cy;case 4:return v->cz;default:return v->cw-v->cz;}}
static int clip_poly(CV *io,int n){ /* Sutherland-Hodgman, from the outside vertex toward the inside one (a shared edge cut the same in both) */
 static CV t[16];int pl,i;
 for(pl=0;pl<6&&n;pl++){int m=0;for(i=0;i<n;i++){const CV *a=&io[i],*b=&io[(i+1)%n];float da=dist(a,pl),db=dist(b,pl);
   if(da>=0)t[m++]=*a;
   if((da>=0)!=(db>=0)){const CV *o=da<0?a:b,*in=da<0?b:a;float dn=da<0?da:db,di=da<0?db:da,s=dn/(dn-di);CV r;
    r.cx=o->cx+(in->cx-o->cx)*s;r.cy=o->cy+(in->cy-o->cy)*s;r.cz=o->cz+(in->cz-o->cz)*s;r.cw=o->cw+(in->cw-o->cw)*s;t[m++]=r;}}
  memcpy(io,t,sizeof(CV)*m);n=m;}
 return n;
}
/* ------------------------------------------------------------------ the DP2 stream */
static uint8_t cmds[1<<20];static uint32_t ncmd;
static void hdr(int op,int cnt){cmds[ncmd]=(uint8_t)op;cmds[ncmd+1]=0;cmds[ncmd+2]=(uint8_t)cnt;cmds[ncmd+3]=(uint8_t)(cnt>>8);ncmd+=4;}
static void w16(U16 v){memcpy(cmds+ncmd,&v,2);ncmd+=2;}
static void w32(uint32_t v){memcpy(cmds+ncmd,&v,4);ncmd+=4;}
static void rs(uint32_t s,uint32_t v){hdr(8,1);w32(s);w32(v);}
static void tss(int st,int s,uint32_t v){hdr(25,1);w16((U16)st);w16((U16)s);w32(v);}
/* the input's on-screen positions (P1: every output vertex inside the band must be one of these) */
static uint32_t inx[61*61+8192],iny[61*61+8192];
/* one draw: form 0 the runtime's indexed list 2 + fans, 1 indexed list (op 3) + fans, 2 an unindexed list (op 18) of every triangle
 * clipped; pretr: the mesh is already on the screen (G), no clipping by the runtime at all (Direct3D 8's pre-transformed vertices) */
static void draw(int k,int form,int pretr,uint32_t col){
 MESH *m=&mesh[k];int t,nv=(m->nx+1)*(m->ny+1);uint32_t base=0;
 nvb=(uint32_t)nv;
 for(t=0;t<nv;t++){if(pretr){float x=m->px[t],y=m->py[t],z=0.5f,rw=1.0f;uint8_t *p=vbuf+t*stride;memset(p,0,stride);memcpy(p,&x,4);memcpy(p+4,&y,4);memcpy(p+8,&z,4);memcpy(p+12,&rw,4);memcpy(p+16,&col,4);
   if(fvf&0x80){uint32_t s=0xFF000000UL;memcpy(p+20,&s,4);}}else put_tl((uint32_t)t,&clipv[t],col);
  memcpy(&inx[t],vbuf+t*stride,4);memcpy(&iny[t],vbuf+t*stride+4,4);}
 if(form==2){ /* every triangle as three new vertices, clipped ones as fans of new vertices after them */
  uint32_t start=nvb;
  for(t=0;t<m->ntri;t++){const U16 *o=m->ix+t*3;CV p[16];int n=3,j;p[0]=clipv[o[0]];p[1]=clipv[o[1]];p[2]=clipv[o[2]];
   if(!pretr)n=clip_poly(p,n);
   if(pretr){for(j=0;j<3;j++){memcpy(vbuf+(nvb+j)*stride,vbuf+o[j]*stride,stride);}nvb+=3;continue;}
   if(n<3)continue;
   for(j=1;j+1<n;j++){put_tl(nvb,&p[0],col);put_tl(nvb+1,&p[j],col);put_tl(nvb+2,&p[j+1],col);
    memcpy(&inx[nvb],vbuf+nvb*stride,4);memcpy(&iny[nvb],vbuf+nvb*stride+4,4);memcpy(&inx[nvb+1],vbuf+(nvb+1)*stride,4);memcpy(&iny[nvb+1],vbuf+(nvb+1)*stride+4,4);
    memcpy(&inx[nvb+2],vbuf+(nvb+2)*stride,4);memcpy(&iny[nvb+2],vbuf+(nvb+2)*stride+4,4);nvb+=3;}}
  if(nvb>start){hdr(18,(int)((nvb-start)/3));w16((U16)start);}
  return;
 }
 {static U16 keep[60*60*6];int nk=0;
  for(t=0;t<m->ntri;t++){const U16 *o=m->ix+t*3;int inside=1,j,pl;
   if(!pretr)for(j=0;j<3&&inside;j++)for(pl=0;pl<6;pl++)if(dist(&clipv[o[j]],pl)<0){inside=0;break;}
   if(inside){keep[nk*3]=o[0];keep[nk*3+1]=o[1];keep[nk*3+2]=o[2];nk++;continue;}
   {CV p[16];int n;p[0]=clipv[o[0]];p[1]=clipv[o[1]];p[2]=clipv[o[2]];n=clip_poly(p,3);
    if(n<3)continue;
    for(j=0;j<n;j++){put_tl(nvb+(uint32_t)j,&p[j],col);memcpy(&inx[nvb+j],vbuf+(nvb+j)*stride,4);memcpy(&iny[nvb+j],vbuf+(nvb+j)*stride+4,4);}
    hdr(21,n-2);w16((U16)nvb);nvb+=(uint32_t)n;}}
  if(form==0){hdr(26,nk);w16((U16)base);for(t=0;t<nk*3;t++)w16(keep[t]);}
  else {hdr(3,nk);for(t=0;t<nk;t++){w16(keep[t*3]);w16(keep[t*3+1]);w16(keep[t*3+2]);w16(7);}}
 }
}
/* ------------------------------------------------------------------ the packets: triangles in the engine's vertex order */
typedef struct {uint32_t v[3][4];uint32_t form;} TRI; /* form: the engine's set-up of the vertex (the program form or the plain one, the layout) */
static TRI tris[2][200000];static int ntris[2];
static void take(const vx3dn_packet *p){
 uint32_t r,k,at=0,nb=p->bursts.n?p->bursts.n:1;const int ix=p->pre.on==2;const uint32_t ps=10UL;
 int ps2=p->z_write?0:1; /* the second pass writes no depth */
 #define VW(i,w) (p->pre.on?p->pre.w[(i)*ps+(w)]:((const uint32_t*)&p->vertices[i])[w])
 const uint32_t form=(p->shader.count?1UL:0)|(p->stages.layout<<4)|(p->stages.s3<<8); /* .817: the 8-word form too */
 if(p->op!=VX3DN_DRAW||p->ext.prim)return;
 for(r=0;r<nb;r++){uint32_t topo=p->bursts.n?(p->bursts.b[r]>>16)&0xFF:0,cnt=p->bursts.n?(p->bursts.b[r]&0xFFFFUL):p->vertex_count;
  if(ix){const uint16_t *id=VX3DN_CIDX(p);cnt=p->bursts.b[0]&0xFFFFUL;for(k=0;k+2<cnt;k+=3){TRI *t=&tris[ps2][ntris[ps2]++];int j,w;t->form=form;for(j=0;j<3;j++)for(w=0;w<4;w++)t->v[j][w]=VW(id[k+j],w);}break;}
  if(topo==VX3DN_TOPO_LIST){for(k=0;k+2<cnt;k+=3){TRI *t=&tris[ps2][ntris[ps2]++];int j,w;t->form=form;for(j=0;j<3;j++)for(w=0;w<4;w++)t->v[j][w]=VW(at+k+j,w);}}
  else {for(k=0;k+2<cnt;k++){TRI *t=&tris[ps2][ntris[ps2]++];int j,w;t->form=form;for(j=0;j<3;j++)for(w=0;w<4;w++)t->v[j][w]=VW(at+k+j,w);}}
  at+=cnt;}
 #undef VW
}
static long npk;static void emit_dump(const vx3dn_packet *p);
static uint32_t submit(void *u,const vx3dn_packet *p){vx3dn_info i;npk++;if(getenv("CRDBG")&&npk<6)printf("  pk op %lu vc %lu pre %lu bursts %lu b0 %08lX zw %lu prim %lu\n",(unsigned long)p->op,(unsigned long)p->vertex_count,(unsigned long)p->pre.on,(unsigned long)p->bursts.n,(unsigned long)p->bursts.b[0],(unsigned long)p->z_write,(unsigned long)p->ext.prim);uint32_t rc;(void)u;memset(&i,0,sizeof(i));i.ready=1;i.generation=7;i.width=W;i.height=H;i.pitch=W*4;i.bpp=32;
 i.primary_bytes=W*H*4;i.fb_bytes=16777216;rc=vx3dn_validate(p,&i);if(!rc&&getenv("CRDUMP"))emit_dump(p);if(rc){printf("  the VxD refused a packet: %08lX\n",(unsigned long)rc);return rc;}take(p);return 0;}
static int t_resolve(void *u,uint32_t h,vx3dn_surface *o){(void)u;if(h!=5)return 0;o->offset=4*1024*1024;o->pitch=256;o->width=64;o->height=64;o->format=VX3DN_TEX_ARGB8888;return 1;}
static int cube_on;
static uint32_t t_faces(void *u,uint32_t h,uint32_t *f){int k;(void)u;if(h!=5||!cube_on)return 0;for(k=0;k<6;k++)f[k]=4*1024*1024+k*65536;return 6;}
static uint32_t submit_n(void *u,const vx3dn_packet *p,uint32_t n,uint32_t *done){uint32_t k,rc=0;for(k=0;k<n&&!rc;k++)rc=submit(u,p+k);*done=k-(rc?1:0);return rc;}
/* the emitter's register writes for the first packet of each pass (CRDUMP=1: printed, to compare the forms) */
static uint32_t ew[2][20000][2];static int nw[2],ewho;
static uint32_t io_read(void *c,uint32_t r){(void)c;(void)r;return 0;}
static void io_write(void *c,uint32_t r,uint32_t v){(void)c;if(nw[ewho]<20000){ew[ewho][nw[ewho]][0]=r;ew[ewho][nw[ewho]][1]=v;nw[ewho]++;}}
static uint32_t io_rfb(void *c,uint32_t a){(void)c;(void)a;return 0;}
static void io_wfb(void *c,uint32_t a,uint32_t v){(void)c;(void)a;(void)v;}
static uint32_t io_ms(void *c){(void)c;return 0;}
static int dumped[2];
static void emit_dump(const vx3dn_packet *p){vx3dn_io io;uint32_t last=0;int s=p->z_write?0:1;
 if(dumped[s]||p->op!=VX3DN_DRAW)return;dumped[s]=1;ewho=s;nw[s]=0;
 io.context=0;io.read=io_read;io.write=io_write;io.read_fb=io_rfb;io.write_fb=io_wfb;io.milliseconds=io_ms;(void)vx3dn_execute(p,&io,&last);}
/* ------------------------------------------------------------------ the checks */
static int cmp_xy(const uint32_t *a,const uint32_t *b){return a[0]!=b[0]?(a[0]<b[0]?-1:1):a[1]!=b[1]?(a[1]<b[1]?-1:1):0;}
static void key(const TRI *t,uint32_t *k){ /* the three (x, y) pairs sorted: the triangle whatever its order */
 const uint32_t *v[3]={t->v[0],t->v[1],t->v[2]},*s;int i,j;
 for(i=0;i<3;i++)for(j=i+1;j<3;j++)if(cmp_xy(v[j],v[i])<0){s=v[i];v[i]=v[j];v[j]=s;}
 for(i=0;i<3;i++){k[i*2]=v[i][0];k[i*2+1]=v[i][1];}
}
static int tcmp(const void *a,const void *b){uint32_t ka[6],kb[6];int i;key((const TRI*)a,ka);key((const TRI*)b,kb);for(i=0;i<6;i++)if(ka[i]!=kb[i])return ka[i]<kb[i]?-1:1;return 0;}
static long p2_bad,p2_missing,p1_moved,p1_checked,refused;static int cmp_miss=1;static uint32_t cmp_form=0xFFFFFFFFUL; /* .817: the form bits compared (the 8-word bit alone across vertex formats) */
static void compare_passes(const char *what){
 int i,j,n0=ntris[0],n1=ntris[1];long bad=0,miss=0;
 qsort(tris[0],(size_t)n0,sizeof(TRI),tcmp);qsort(tris[1],(size_t)n1,sizeof(TRI),tcmp);
 for(i=0,j=0;j<n1;j++){while(i<n0&&tcmp(&tris[0][i],&tris[1][j])<0)i++;
  if(i>=n0||tcmp(&tris[0][i],&tris[1][j])){miss++;continue;}
  if(memcmp(tris[0][i].v,tris[1][j].v,sizeof(tris[0][i].v))||((tris[0][i].form^tris[1][j].form)&cmp_form)){if(!bad)printf("    %s: first triangle sent differently: pass 1 form %lX (%g,%g) (%g,%g) (%g,%g), pass 2 form %lX (%g,%g) (%g,%g) (%g,%g)\n",what,(unsigned long)tris[0][i].form,
    bf(tris[0][i].v[0][0]),bf(tris[0][i].v[0][1]),bf(tris[0][i].v[1][0]),bf(tris[0][i].v[1][1]),bf(tris[0][i].v[2][0]),bf(tris[0][i].v[2][1]),(unsigned long)tris[1][j].form,
    bf(tris[1][j].v[0][0]),bf(tris[1][j].v[0][1]),bf(tris[1][j].v[1][0]),bf(tris[1][j].v[1][1]),bf(tris[1][j].v[2][0]),bf(tris[1][j].v[2][1]));bad++;}}
 if(n0!=n1&&!miss)miss=labs((long)n0-(long)n1);
 if(!cmp_miss)miss=0; /* a layout pass has no band: its triangles across the edges are cut, and match none of the first pass's */
 if(bad||miss)printf("    %s: %d and %d triangles, %ld sent differently, %ld of the second pass's not in the first\n",what,n0,n1,bad,miss);
 p2_bad+=bad;p2_missing+=miss;
}
static void check_moved(const char *what,float lx,float rx,float ty,float by){ /* P1: a vertex inside the band is an input vertex */
 int s,i,j,m;long moved=0;
 for(s=0;s<2;s++)for(i=0;i<ntris[s];i++)for(j=0;j<3;j++){const uint32_t *v=tris[s][i].v[j];float x=bf(v[0]),y=bf(v[1]);int found=0;
  if(!(x>lx&&x<rx&&y>ty&&y<by))continue; /* cut at the band: allowed */
  p1_checked++;
  for(m=0;m<(int)nvb&&!found;m++)if(inx[m]==v[0]&&iny[m]==v[1])found=1;
  if(!found){if(!moved)printf("    %s: a vertex at (%.7g, %.7g) that the input does not have (cut or moved inside the band)\n",what,x,y);moved++;}}
 p1_moved+=moved;
}
int main(int argc,char **argv){
 static vx_d3d_context c;vx_d3d_services sv;vx3dn_surface tg={0,W*4,W,H,VX3DN_XRGB8888},zs={W*H*4,W*4,W,H,VX3DN_D24S8};
 int k,f,form,fv,pass,cfg,p2k;const uint32_t fvfs[2]={0x44,0xC4};uint32_t err;
 (void)argc;(void)argv;
 memset(&sv,0,sizeof(sv));sv.submit=submit;sv.submit_n=submit_n;sv.resolve=t_resolve;sv.faces=t_faces;
 {extern uint32_t vx_d3d_gband,vx_d3d_gband_vxd;vx_d3d_gband=vx_d3d_gband_vxd=1;}
 build(0);build(1);build(2);
 /* cfg 0: the host's defaults (no prepacked or indexed packets: every draw by the arrays and the strip joining); cfg 1: the board's
  * (prepacked, indexed, the pass-through). p2k: the second pass TFACTOR (H7), a 2D texture, a cube map (a layout: no band) */
 for(cfg=0;cfg<2;cfg++)for(p2k=0;p2k<4;p2k++){if(!cfg&&p2k>=2)continue; /* a layout pass with the board's packets only (the VxD turns indexed packets on wherever it has its vertex area) */
 {extern uint32_t vx_d3d_prepack,vx_d3d_indexed,vx_d3d_ixpass;vx_d3d_prepack=vx_d3d_indexed=vx_d3d_ixpass=(uint32_t)cfg;}
 cube_on=p2k==2;cmp_form=(p2k==0||p2k==3)?0xFFFFFFFFUL:0;cmp_miss=p2k!=2; /* p2k 3 (.817): a first pass with one texture, then TFACTOR (T3's tiles): the same vertex form both times */
 vx_d3d_init(&c,&tg,&zs,7);
 printf(" %s, second pass %s:\n",cfg?"the board's packets (prepacked, indexed)":"the host's packets (arrays, strips)",p2k==0?"TFACTOR (H7)":p2k==1?"a 2D texture":p2k==2?"a cube map":"TFACTOR after a one-texture first pass (T3)");
 for(k=0;k<3;k++)for(form=0;form<3;form++)for(fv=0;fv<2;fv++){
  char what[96];long b0=p2_bad,m0=p2_missing;
  fvf=fvfs[fv];stride=fv?24:20;
  sprintf(what,"%s, %s, %s",k==0?"floor":k==1?"big floor":"screen mesh past the edges (G)",form==0?"indexed list 2 + fans":form==1?"indexed list + fans":"unindexed list",fv?"XYZRHW|DIFFUSE|SPECULAR":"XYZRHW|DIFFUSE");
  for(f=0;f<FRAMES;f++){vx_d3d_input in;
   ntris[0]=ntris[1]=0;
   if(k<2)world_clip(k,f);
   ncmd=0;
   rs(7,1);rs(14,1);rs(23,4);rs(22,1);rs(9,2);rs(26,0);rs(27,0);rs(28,0);rs(29,0);
   if(p2k==3){tss(0,0,5);tss(0,1,4);tss(0,2,2);tss(0,3,0);tss(0,4,3);tss(0,6,0);}else{tss(0,0,0);tss(0,1,3);tss(0,2,2);tss(0,3,0);tss(0,4,3);tss(0,6,0);}tss(1,1,1);tss(1,4,1);
   draw(k,form,k==2,0xFFFFFF00UL);
   rs(14,0);rs(23,3);rs(60,0xFF00FFFFUL);if(p2k==1||p2k==2){tss(0,0,5);tss(0,1,2);tss(0,2,2);tss(0,4,2);tss(0,5,0);}else{tss(0,0,0);tss(0,1,2);tss(0,2,3);}tss(1,1,1);
   draw(k,form,k==2,0xFFFFFF00UL);
   memset(&in,0,sizeof(in));in.commands=cmds;in.command_bytes=ncmd;in.vertices=vbuf;in.vertex_stride=stride;in.vertex_count=nvb;in.vertex_bytes=nvb*stride;in.fvf=fvf;
   err=0;pass=(int)vx_d3d_dp2(&c,&in,&sv,&err);
   if(pass){printf("    %s frame %d: DrawPrimitives2 failed %08lX at %lu\n",what,f,(unsigned long)pass,(unsigned long)err);refused++;}
   if(getenv("CRDUMP")&&dumped[0]&&dumped[1]){int q;printf("pass 1: %d writes, pass 2: %d\n",nw[0],nw[1]);for(q=0;q<nw[0]||q<nw[1];q++){if(q<200||(q<nw[0]&&q<nw[1]&&ew[0][q][1]!=ew[1][q][1]))printf("%5d  %03lX %08lX   %03lX %08lX%s\n",q,(unsigned long)(q<nw[0]?ew[0][q][0]:0),(unsigned long)(q<nw[0]?ew[0][q][1]:0),(unsigned long)(q<nw[1]?ew[1][q][0]:0),(unsigned long)(q<nw[1]?ew[1][q][1]:0),(q<nw[0]&&q<nw[1]&&ew[0][q][1]==ew[1][q][1])?"":"   <");}exit(0);}
   if(getenv("CRDBG")){extern uint32_t vx_d3d_dropped,vx_d3d_drop_why;printf("  frame %d: %ld packets, dropped %lu why %lX\n",f,npk,(unsigned long)vx_d3d_dropped,(unsigned long)vx_d3d_drop_why);if(f>1)exit(0);}
   {char w2[128];sprintf(w2,"%s frame %d",what,f);compare_passes(w2);
    if(k==2&&p2k!=2)check_moved(w2,-(float)W/2+1,(float)W*1.5f-1,-(float)H/2+1,(float)H*1.5f-1);}
  }
  printf("  %-80s %s\n",what,(p2_bad==b0&&p2_missing==m0)?"same":"DIFFERENT");
 }}
 /* .817 (the advisor's 2a, T2/T3/T6/T8/T10): the tiles' first pass in each vertex format the runtime hands over (its flavours: plain,
  * specular or fog, one texture, two textures, the small vertex) and the EQUAL pass in another, each pass its own DrawPrimitives2 call as
  * the runtime sends them: every triangle's position words the same and the same vertex set-up (the 8-word bit) both times */
 {static const uint32_t cf[5]={0x44,0xC4,0x144,0x1C4,0x2C4},cs[5]={20,24,28,32,40};int a,b;long x0=p2_bad,y0=p2_missing;
 {extern uint32_t vx_d3d_prepack,vx_d3d_indexed,vx_d3d_ixpass;vx_d3d_prepack=vx_d3d_indexed=vx_d3d_ixpass=1;}
 cube_on=0;cmp_form=0x1000UL;cmp_miss=1;vx_d3d_init(&c,&tg,&zs,7);
 printf(" the board's packets, the first pass in one vertex format and the EQUAL pass in another (.817):\n");
 for(k=0;k<3;k++)for(form=0;form<3;form++)for(a=0;a<5;a++)for(b=0;b<5;b++){char what[128];long b0=p2_bad,m0=p2_missing;int ps;
  sprintf(what,"%s, %s, FVF %03lX then %03lX",k==0?"floor":k==1?"big floor":"screen mesh (G)",form==0?"indexed list 2 + fans":form==1?"indexed list + fans":"unindexed list",(unsigned long)cf[a],(unsigned long)cf[b]);
  for(f=0;f<FRAMES;f++){ntris[0]=ntris[1]=0;if(k<2)world_clip(k,f);
   for(ps=0;ps<2;ps++){vx_d3d_input in;const int fi=ps?b:a,nt=(int)((cf[fi]>>8)&0xF);fvf=cf[fi];stride=cs[fi];ncmd=0;
    if(!ps){rs(7,1);rs(14,1);rs(23,4);rs(22,1);rs(9,2);rs(26,0);rs(27,0);rs(28,(cf[fi]&0x80)?1:0);rs(29,0);
     if(nt){tss(0,0,5);tss(0,1,4);tss(0,2,2);tss(0,3,0);tss(0,4,3);tss(0,6,0);}else{tss(0,0,0);tss(0,1,3);tss(0,2,2);tss(0,3,0);tss(0,4,3);tss(0,6,0);}
     if(nt>1){tss(1,0,5);tss(1,1,4);tss(1,2,2);tss(1,3,1);tss(1,4,3);tss(1,6,1);}else{tss(1,0,0);tss(1,1,1);tss(1,4,1);}}
    else {rs(14,0);rs(23,3);rs(28,0);rs(60,0xFF00FFFFUL);tss(0,0,0);tss(0,1,2);tss(0,2,3);tss(0,4,2);tss(1,0,0);tss(1,1,1);tss(1,4,1);}
    draw(k,form,k==2,0xFFFFFF00UL);
    memset(&in,0,sizeof(in));in.commands=cmds;in.command_bytes=ncmd;in.vertices=vbuf;in.vertex_stride=stride;in.vertex_count=nvb;in.vertex_bytes=nvb*stride;in.fvf=fvf;
    err=0;pass=(int)vx_d3d_dp2(&c,&in,&sv,&err);
    if(pass){printf("    %s frame %d: DrawPrimitives2 failed %08lX at %lu\n",what,f,(unsigned long)pass,(unsigned long)err);refused++;}}
   {char w2[160];sprintf(w2,"%s frame %d",what,f);compare_passes(w2);}}
  if(p2_bad!=b0||p2_missing!=m0)printf("  %-80s DIFFERENT\n",what);}
 printf("  %d pairs of formats: %s\n",3*3*25,(p2_bad==x0&&p2_missing==y0)?"every one the same":"some DIFFERENT");}
 printf("P2: %ld triangles sent differently by the two passes, %ld missing; P1: %ld of %ld vertices inside the band not the input's; %ld calls failed\n",p2_bad,p2_missing,p1_moved,p1_checked,refused);
 return (p2_bad||p2_missing||p1_moved||refused)?1:0;
}
