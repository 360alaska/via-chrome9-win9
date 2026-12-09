/* alpha2_check.c (.900A, CRITIQUE_R17C S194): vx_alpha_pixel2 against vx_alpha_pixel for every a, and every pair of channel values
 * (32 bits: each channel 0-255 in red, green and blue at once, the top byte varied; 16 bits: every 5-6-5 pair of pixels' channels) */
#include <stdio.h>
#define VX_ALPHA_REF /* .900H: the one-lane reference */
#include "../src/vx_alpha.h"
int main(void){unsigned long bad=0,n=0;uint32_t a,x,y;
 for(a=0;a<256;a++)for(x=0;x<256;x++)for(y=0;y<256;y++){
  const uint32_t s=(x<<16)|((255-x)<<8)|((x*7)&255)|((y&1)?0xAB000000UL:0),d=(y<<16)|((y*13)&255)<<8|(255-y)|((x&1)?0x5C000000UL:0);
  const uint32_t s2=(x<<16)|(x<<8)|x,d2=(y<<16)|(y<<8)|y;
  if(vx_alpha_pixel(s,d,a,32)!=vx_alpha_pixel2(s,d,a,32))bad++;if(vx_alpha_pixel(s2,d2,a,32)!=vx_alpha_pixel2(s2,d2,a,32))bad++;n+=2;}
 for(a=0;a<256;a++)for(x=0;x<64;x++)for(y=0;y<64;y++){
  const uint32_t s=((x&31)<<11)|(x<<5)|((x*3)&31),d=((y&31)<<11)|(y<<5)|((63-y)&31),s2=((x>>1)<<11)|((63-x)<<5)|(x>>1),d2=((31-(y>>1))<<11)|(y<<5)|(y>>1);
  if(vx_alpha_pixel(s,d,a,16)!=vx_alpha_pixel2(s,d,a,16))bad++;if(vx_alpha_pixel(s2,d2,a,16)!=vx_alpha_pixel2(s2,d2,a,16))bad++;n+=2;}
 printf("alpha2_check: %lu blends compared, %lu differ\n",n,bad);return bad?1:0;}
