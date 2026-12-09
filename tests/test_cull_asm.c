/* R5 (review): vxs_cull (tools/hal_asm.py, the bytes in tests/hal_kernels.s) against the board's code it replaces: ix_pass's filter as
 * Watcom compiled it (the x87 instructions of the DLL's area, as bytes, stored as a double, and vx_area_cull's test of its words), under
 * every precision control and rounding mode, on random runs: screen positions, triangles within an ulp of a line, repeated vertices,
 * the tiny and the huge, random bit patterns (NaN, infinities, denormals), strides 16-44, index strides 6 and 8, the bad-vertex table.
 * Every run: the triangles taken, the kept count and every kept index, and nothing written past them.
 * And against vxs_cull_c as Watcom compiled it (tests/wat_cull_c.inc, the function's bytes from vx_d3d_core.obj).
 * Build: clang -m32 --target=i686-linux-gnu -O2 -msse2 -nostdlib -static -mstackrealign -ffreestanding -fno-stack-protector -fno-pic -Itests tests/test_cull_asm.c tests/hal_kernels.s
 * (like tests/test_hal_asm.c: no C library; the result is the exit code, 0 when every run agrees). */
#include <stdint.h>
typedef struct {const uint8_t *q;uint32_t ist,m;const uint8_t *vb;uint32_t st,base,lo;const uint8_t *bad;uint32_t cull;uint16_t *kp;uint32_t nk,pad;} vxs_cframe;
extern uint32_t vxs_cull(vxs_cframe *f) __asm__("_vxs_cull");
/* vxs_cull_c as Watcom compiles it for the board (wcc386 -4s -fp3 -obmilrt -oe=40, from vx_d3d_core.obj: no relocations), run as it is */
__attribute__((section(".text.watcull"))) static const unsigned char wat_code[]=
#include "wat_cull_c.inc"
;
static uint32_t rs=12345;static uint32_t rnd(void){rs^=rs<<13;rs^=rs>>17;rs^=rs<<5;return rs;}
static float bf(uint32_t u){union{uint32_t u;float f;}x;x.u=u;return x.f;}
static uint32_t fb(float f){union{uint32_t u;float f;}x;x.f=f;return x.u;}
/* the DLL's bytes (vx_d3d_core.obj, ix_pass+76A..+79B): f2, f0, f1 loaded through edx as there; the double stored at out */
static void watcom_area(const float *f0,const float *f1,const float *f2,uint32_t *out){
 const void *pp[4]={f0,f1,f2,out};
 __asm__ volatile(
  "movl 8(%0),%%edx\n .byte 0xD9,0x42,0x04\n"          /* fld dword [f2+4] */
  "movl 0(%0),%%edx\n .byte 0xD9,0x42,0x04\n"          /* fld dword [f0+4] */
  ".byte 0xD9,0xC9\n .byte 0xD8,0xE1\n"                 /* fxch; fsub st,st(1) */
  "movl 4(%0),%%edx\n .byte 0xD9,0x02\n"               /* fld dword [f1] */
  "movl 0(%0),%%edx\n .byte 0xD9,0x02\n"               /* fld dword [f0] */
  ".byte 0xD9,0xC9\n .byte 0xD8,0xE1\n .byte 0xDE,0xCA\n" /* fxch; fsub st,st(1); fmulp st(2),st */
  "movl 4(%0),%%edx\n .byte 0xD9,0x42,0x04\n"          /* fld dword [f1+4] */
  ".byte 0xDE,0xE3\n"                                   /* fsubrp st(3),st */
  "movl 8(%0),%%edx\n .byte 0xD8,0x2A\n"               /* fsubr dword [f2] */
  ".byte 0xDE,0xCA\n .byte 0xDE,0xE1\n"                 /* fmulp st(2),st; fsubrp st(1),st */
  "movl 12(%0),%%edx\n .byte 0xDD,0x1A\n"              /* fstp qword [out] */
  ::"r"(pp):"edx","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
}
static int area_cull(const uint32_t *w,uint32_t cm){uint32_t hi=w[1],lo=w[0]; /* vx_area_cull as the Watcom macro */
 return !((hi&0x7FFFFFFFUL)|lo)||(!((hi&0x7FF00000UL)==0x7FF00000UL&&((hi&0xFFFFFUL)|lo))&&(hi>>31?cm==3:cm==2));}
static uint32_t ref(vxs_cframe *f){const uint8_t *p=f->q;uint32_t j;uint16_t *kp=f->kp;
 for(j=0;j<f->m;j++,p+=f->ist){const uint32_t a=f->base+(p[0]|p[1]<<8),b=f->base+(p[2]|p[3]<<8),e=f->base+(p[4]|p[5]<<8);uint32_t w[2];
  if(f->bad&&(f->bad[a-f->lo]|f->bad[b-f->lo]|f->bad[e-f->lo]))break;
  watcom_area((const float*)(f->vb+a*f->st),(const float*)(f->vb+b*f->st),(const float*)(f->vb+e*f->st),w);
  if(area_cull(w,f->cull))continue;
  kp[0]=(uint16_t)(a-f->lo);kp[1]=(uint16_t)(b-f->lo);kp[2]=(uint16_t)(e-f->lo);kp+=3;f->nk++;}
 f->kp=kp;return j;}
static float pick(int kind){
 switch(kind){
  case 0:return (float)(rnd()%1024)+(float)(rnd()%4096)/4096.0f;
  case 1:return (float)(rnd()%8);
  case 2:return bf(rnd()%0x00800000u|(rnd()&0x80000000u));       /* denormals */
  case 3:return bf(0x00800000u+rnd()%0x04000000u);                /* tiny normals */
  case 4:return bf(0x7E000000u+rnd()%0x01800000u|(rnd()&0x80000000u)); /* huge */
  case 5:return bf(rnd());                                           /* any bits */
  default:{static const uint32_t sp[]={0,0x80000000u,0x7F800000u,0xFF800000u,0x7FC00000u,0xFFC00001u,0x7F7FFFFFu,1,0x80000001u,0x3F800000u};return bf(sp[rnd()%10]);}}}
static uint8_t vb[64*1100+64],qb[8*400+16],bad[1200];static uint16_t k1[1300],k2[1300];
static void cw(uint16_t c){__asm__ volatile("fldcw %0"::"m"(c));}
static int run(void){
 static const uint32_t sts[]={16,20,24,28,32,36,40,44};
 const uint32_t st=sts[rnd()%8],nv=1+rnd()%1000,ist=rnd()&1?6:8,m=rnd()%300,base=rnd()%64,kind=rnd()%8,usebad=rnd()%3==0;
 uint32_t i,t;vxs_cframe a,b;
 for(i=0;i<nv+64;i++){float *f=(float*)(vb+i*st);
  if(kind==7){/* near a line: v = p + t * d with each word nudged by an ulp */
   const float px=pick(0),py=pick(0),dx=pick(0)-512,dy=pick(0)-512,tt=(float)(rnd()%64)/16.0f;f[0]=px+tt*dx;f[1]=py+tt*dy;
   if(rnd()&1)*(uint32_t*)&f[0]=fb(f[0])+(rnd()%3)-1;if(rnd()&1)*(uint32_t*)&f[1]=fb(f[1])+(rnd()%3)-1;}
  else{const int k=kind==6?(int)(rnd()%7):(int)kind;f[0]=pick(k);f[1]=pick(k);}
  if(rnd()%16==0&&i){f[0]=((float*)(vb+(i-1)*st))[0];f[1]=((float*)(vb+(i-1)*st))[1];}}
 for(i=0;i<m;i++){uint32_t k;for(k=0;k<3;k++){uint32_t x=rnd()%nv;qb[i*ist+2*k]=(uint8_t)x;qb[i*ist+2*k+1]=(uint8_t)(x>>8);}if(ist==8){qb[i*ist+6]=(uint8_t)rnd();qb[i*ist+7]=(uint8_t)rnd();}}
 for(i=0;i<nv+64;i++)bad[i]=rnd()%200==0;
 for(i=0;i<1300;i++)k1[i]=k2[i]=0xBEEF;
 a.q=qb;a.ist=ist;a.m=m;a.vb=vb;a.st=st;a.base=base;a.lo=rnd()%(base+1);a.bad=usebad?bad+0:0;a.cull=rnd()&1?2:3;a.kp=k1+1;a.nk=rnd()%5;a.pad=0;
 b=a;b.kp=k2+1;
 {vxs_cframe c=a;static uint16_t k3[1300];uint32_t x,tc;for(x=0;x<1300;x++)k3[x]=0xBEEF;c.kp=k3+1;
  {static const uint16_t cws[]={0x007F,0x027F,0x037F,0x0B7F};uint16_t v=cws[rnd()%4];cw(v);tc=((uint32_t(*)(vxs_cframe*))wat_code)(&c);a.pad=v;}
  {vxs_cframe d=a;uint16_t k4[1];(void)k4;cw((uint16_t)a.pad);x=vxs_cull(&d);cw(0x037F);if(x!=tc||d.nk!=c.nk||d.kp-a.kp!=c.kp-(k3+1))return 3;for(x=0;x<1300;x++)if(k1[x]!=k3[x])return 4;for(x=0;x<1300;x++)k1[x]=0xBEEF;}}
 if(usebad){a.bad=bad;b.bad=bad;} /* bad[a - lo]: a - lo is from 0 (lo <= base) */
 {static const uint16_t cws[]={0x007F,0x027F,0x037F,0x047F,0x0B7F,0x0F7F,0x0E7F};cw(cws[rnd()%7]);}
 t=vxs_cull(&a);i=ref(&b);cw(0x037F);
 if(t!=i||a.nk!=b.nk||a.kp-k1!=b.kp-k2)return 1;
 for(i=0;i<1300;i++)if(k1[i]!=k2[i])return 2;
 return 0;}
static int nkept,ntotal;
void _start(void){int i,r=0;
 for(i=0;i<300000&&!r;i++)r=run();
 __asm__ volatile("int $0x80"::"a"(1),"b"(r?(i<<2)|r:0));for(;;);}
