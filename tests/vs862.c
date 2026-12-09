#include <stdint.h>
#include <stdio.h>
#include <math.h>
#include <float.h>
#include <string.h>


#include "vx_d3d_vs.inc"
int main(void){int bad=0;uint32_t k;float o[4];uint8_t p[4];vx_vs_view vw;vx_vs_cv v;uint8_t out[256];float t;
 for(k=0;k<256;k++){p[0]=p[1]=p[2]=p[3]=(uint8_t)k;vx_vs_load(4,p,o);{volatile float d=(float)k;if(o[0]!=d/255.0f)bad|=1;}}
 memset(&vw,0,sizeof(vw));vw.w=640;vw.h=480;vw.z1=1;vw.nt=1;vw.tsz[0]=4;memset(&v,0,sizeof(v));v.p[3]=1;
 v.a[9]=INFINITY;v.a[10]=NAN;v.a[11]=-INFINITY;v.a[12]=0.5f;vx_vs_emit(&vw,&v,out);
 for(k=0;k<3;k++){memcpy(&t,out+24+4*k,4);if(t!=0.0f)bad|=2;}memcpy(&t,out+36,4);if(t!=0.5f)bad|=4;
 {vx_vs_cv l[2];float b[4]={-2,2,-2,2};memset(l,0,sizeof(l));l[0].p[3]=1e-39f;l[1].p[3]=1;if(vx_vs_clip_line(l,b))bad|=8;}
 printf("bad=%d\n",bad);return bad;}
