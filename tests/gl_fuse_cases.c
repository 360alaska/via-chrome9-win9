/* gl_fuse_cases.c (.802): the driver of tests/gl_fuse_emu.py. One source for both sides: a case (every value of a kernel frame as 32-bit
 * words, each array as an offset into the case's data) is made into a vxk_frame and run. The host's build (gcc, GF_HOST) runs the C of
 * gl/vxgl_fuse_k.inc; the i686 build (clang, freestanding, linked at a fixed address) calls the kernel at the address it is given: the
 * bytes of the built VXGL.DLL, mapped where the DLL has them. A vertex the kernel stops at (a shine entry beyond the table) is noted and
 * left out on both sides. */
#include <stdint.h>
#include <stddef.h>
#ifdef GF_HOST
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <xmmintrin.h>
#include <emmintrin.h>
#define VXK_TEST_EXACT 1
#include "vxgl_fuse_k.inc"
/* (.897 - .899: the second entries' C, S158's and S159's: deleted with them) */
#else
#define VXK_TYPES_ONLY 1
#include "vxgl_fuse_k.inc"
#endif
typedef struct {uint32_t positional,spot;float vp_inf[3],h_inf[3],pos[3],dir[3],cos_cutoff,inf_att,kc,kl,kq,amb[3],dif[3],spe[3],la[3],ld[3],ls[3];} gf_light;
typedef struct {
 uint32_t n,mode,vs,spec_on,fog_on,ntex,tex_off[2],ndc_stride,ndc_size;float vp[6];
 uint32_t col_stride,col_kind,col1_stride,tex_stride[2],tex_size[2],fog_mode,fog_plane,fog_stride,fog_size;float plane[4],fog_end,fog_d;
 uint32_t nrm_stride,pos_stride,pos_size,nlights,local_viewer,rsqrt,spec_skip,cm;float base[3],alpha,eyez[3],shininess,mat_amb[3],mat_emi[3],model_amb[3];
 gf_light light[8];
 uint32_t fold,clip_stride,o_clip,o_cmask,o_res; /* .842: the folded clip test */
 uint32_t o_ndc,o_col,o_col1,o_tex[2],o_fog,o_nrm,o_pos,o_exp,o_shine,o_spot,o_out,o_stops; /* offsets into the data */
} gf_case;
typedef uint32_t (*gf_kernel)(vxk_frame *);
static void gf_frame(const gf_case *c,uint8_t *d,vxk_frame *f) {
 uint32_t i,k;union {float f;uint32_t u;} m;
 f->mode=c->mode;f->out=d+c->o_out;f->vs=c->vs;f->spec_on=c->spec_on;f->fog_on=c->fog_on;f->ntex=c->ntex;
 f->ndc=d+c->o_ndc;f->ndc_stride=c->ndc_stride;f->ndc_size=c->ndc_size;for(i=0;i<6;i++)f->vp[i]=c->vp[i];
 f->fold=c->fold;f->clip=d+c->o_clip;f->clip_stride=c->clip_stride;f->cmask=d+c->o_cmask;f->res=(uint32_t*)(void*)(d+c->o_res);
 {static const uint8_t hi[8]={0,1,4,5,0x20,0x21,0x24,0x25},lo[8]={0,2,8,10,0x10,0x12,0x18,0x1A};for(i=0;i<8;i++){f->cbits[i]=hi[i];f->cbits[8+i]=lo[i];}} /* (gl/vxgl_fuse.c fuse_consts) */
 f->col=d+c->o_col;f->col_stride=c->col_stride;f->col_kind=c->col_kind;f->col1=d+c->o_col1;f->col1_stride=c->col1_stride;
 for(i=0;i<2;i++){f->tex_off[i]=c->tex_off[i];f->tex[i]=d+c->o_tex[i];f->tex_stride[i]=c->tex_stride[i];f->tex_size[i]=c->tex_size[i];}
 f->fog_mode=c->fog_mode;f->fog_plane=c->fog_plane;f->fogp=d+c->o_fog;f->fog_stride=c->fog_stride;f->fog_size=c->fog_size;
 for(i=0;i<4;i++)f->plane[i]=c->plane[i];f->fog_end=c->fog_end;f->fog_d=c->fog_d;f->exp_tab=(const float*)(d+c->o_exp);
 f->nrm=d+c->o_nrm;f->nrm_stride=c->nrm_stride;f->pos=d+c->o_pos;f->pos_stride=c->pos_stride;f->pos_size=c->pos_size;
 f->nlights=c->nlights;f->local_viewer=c->local_viewer;f->rsqrt=c->rsqrt;f->spec_skip=c->spec_skip;f->cm=c->cm;
 for(i=0;i<3;i++){f->base[i]=c->base[i];f->eyez[i]=c->eyez[i];f->mat_amb[i]=c->mat_amb[i];f->mat_emi[i]=c->mat_emi[i];f->model_amb[i]=c->model_amb[i];}
 f->alpha=c->alpha;f->shininess=c->shininess;f->shine=(const float*)(d+c->o_shine);
 for(k=0;k<8;k++){vxk_light *l=&f->light[k];const gf_light *s=&c->light[k];l->positional=s->positional;l->spot=s->spot;
  for(i=0;i<3;i++){l->vp_inf[i]=s->vp_inf[i];l->h_inf[i]=s->h_inf[i];l->pos[i]=s->pos[i];l->dir[i]=s->dir[i];l->amb[i]=s->amb[i];l->dif[i]=s->dif[i];l->spe[i]=s->spe[i];
   l->la[i]=s->la[i];l->ld[i]=s->ld[i];l->ls[i]=s->ls[i];}
  l->cos_cutoff=s->cos_cutoff;l->inf_att=s->inf_att;l->kc=s->kc;l->kl=s->kl;l->kq=s->kq;l->spot_tab=(const float*)(d+c->o_spot);}
 /* the constants as gl/vxgl_fuse.c fuse_consts gives them */
 f->zero=0.0f;f->one=1.0f;f->k255_256=255.0f/256.0f;f->k32768=32768.0f;f->half=0.5f;f->three=3.0f;f->k_shine=255.0f;f->k_spot=511.0f;
 f->e_m3f=1e-3f;f->e_m12=1e-12f;f->e_m30=1e-30f;f->e_p30=1e30f;f->e_m30n=-1e-30f;f->e_p30n=-1e30f;f->fog_max=(float).0006595;
 f->d_fog_scale=1.0/(10.0/256);f->d_e_m10=1.0e-10;f->d_e_m6=1e-6;f->d_e_m3=1e-3;
 m.u=0x80000000UL;f->sign=m.f;m.u=0x7FFFFFFFUL;f->absm=m.f;
}
/* the case run: its stops as words at o_stops (the count first); returns the count */
uint32_t gf_run(const gf_case *c,uint8_t *d,gf_kernel k,vxk_frame *f) {
 uint32_t j=0,ns=0,*stops=(uint32_t*)(d+c->o_stops);
 gf_frame(c,d,f);
 while(j<c->n){f->first=j;f->end=c->n;j=k(f);if(j<c->n){stops[1+ns++]=j;j++;}}
 stops[0]=ns;return ns;
}
#ifdef GF_HOST
static uint32_t host_kernel(vxk_frame *f) {unsigned mx=_mm_getcsr();uint32_t r;_mm_setcsr(0x1F80);r=vxkf_run(f);_mm_setcsr(mx);return r;}
int main(int argc,char **argv) { /* cases.bin -> out.bin: each case's data after its run */
 FILE *in=fopen(argv[1],"rb"),*out=fopen(argv[2],"wb");uint32_t hdr[2];static vxk_frame f;
 if(argc<3||!in||!out)return 2;
 while(fread(hdr,4,2,in)==2){gf_case c;uint8_t *d=malloc(hdr[1]+64);
  if(hdr[0]!=sizeof(c)||fread(&c,sizeof(c),1,in)!=1||fread(d,1,hdr[1],in)!=hdr[1])return 3;
  gf_run(&c,d,host_kernel,&f);fwrite(d,1,hdr[1],out);free(d);}
 fclose(out);return 0;
}
#endif
