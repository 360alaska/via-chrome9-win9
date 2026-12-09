/* vs_host.c (.829): src/vx_d3d_vs.inc built for the host as a shared object, for tests/vs_cases.py (an independent reference in Python) */
#include <stdint.h>
#include "../src/vx_d3d_vs.inc"
#include <stddef.h>
#include <emmintrin.h>
#include "vsq_kernel.inc" /* .832: parts 1-3 of src/vx_d3d_tnl_soa.inc (written by tests/run.py), the kernel vsq_run as the board's bytes are compiled from */
uint32_t vx_vs_quad_on=1,vx_d3d_sse2=1;
void vx_vsq_kernel(vx_vsq_frame *f) {vsq_run((vsq_frame*)(void*)f);}
static vx_vs_prog prog;
int vs_compile(const uint32_t *tok,uint32_t n) {return vx_vs_compile(tok,n,&prog)?0:(int)prog.why;}
uint32_t vs_outs(void) {return prog.outs|(prog.tmask<<8);}
/* v: 16 x 4 floats; c: 96 x 4; out: pos 4, d0 4, d1 4, t 32, fog, pts (46 floats) */
/* .844 (REVIEW_841L5 10f): c is the bank as the draw finds it: the def values were loaded into it when the shader was bound (as the
 * driver does since .843's 7d: dx8_vs_use), so a SetVertexShaderConstant after the bind wins; they are no longer laid over at each run */
void vs_run(const float *v,const float *c,float *out) {vx_vs_out o;
 vx_vs_run(&prog,(const float(*)[4])v,(const float(*)[4])c,&o);
 memcpy(out,o.pos,16);memcpy(out+4,o.d[0],32);memcpy(out+12,o.t,128);out[44]=o.fog;out[45]=o.pts;}
int vs_decl(const uint8_t *d,uint32_t bytes,uint32_t *have,uint8_t *stream,uint8_t *type,uint16_t *off,uint32_t *nconst) {vx_vs_decl x;if(!vx_vs_decl_parse(d,bytes,&x))return 0;
 *have=x.have;memcpy(stream,x.stream,16);memcpy(type,x.type,16);memcpy(off,x.off,32);*nconst=x.nconst;return 1;}
void vs_load(uint32_t type,const uint8_t *p,float *o) {vx_vs_load(type,p,o);}
/* .832: four vertices through the SSE kernel (vx_vs_run4): v4 4 x 16 x 4, out4 4 x 46; returns 1 when the kernel ran (else lane by lane) */
int vs_run4(const float *v4,uint32_t lanes,const float *c,float *out4) {vx_vs_out o[4];const float (*lp[4])[4];uint32_t k,l;static float cc[VX_VS_NC][4];
 memcpy(cc,c,sizeof(cc)); /* (.844: the bank as bound, no def overlay) */
 for(l=0;l<4;l++)lp[l]=(const float(*)[4])(v4+l*64);
 vx_vs_run4(&prog,lp,lanes,(const float(*)[4])cc,o);
 for(l=0;l<lanes;l++){float *out=out4+l*46;memcpy(out,o[l].pos,16);memcpy(out+4,o[l].d[0],32);memcpy(out+12,o[l].t,128);out[44]=o[l].fog;out[45]=o[l].pts;}
 return prog.qok!=0;}
