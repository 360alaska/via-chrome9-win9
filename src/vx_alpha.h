/* Constant source alpha over RGB565/XRGB8888; no framebuffer access or floating point. */
#ifndef VX_ALPHA_H
#define VX_ALPHA_H
#include <stdint.h>
/* .870 (SPD870, CRITIQUE_R9_868 S3): x / 255 by (x + 1 + (x >> 8)) >> 8, exact for x below 65,535 (checked for every x; here x reaches 65,152) */
#define VXA_D255(x) (((((x)+1UL+((x)>>8))>>8)))
#ifdef VX_ALPHA_REF /* .900H (S194 hard-coded, T900G): the one-lane form is the reference tests/alpha2_check.c compares with, not in the driver */
static uint32_t vx_alpha_pixel(uint32_t s,uint32_t d,uint32_t a,uint32_t bpp) {
 uint32_t ia=255-a,r,g,b;
 if(bpp==16){r=((s>>11)&31)*a+((d>>11)&31)*ia+127;r=VXA_D255(r);
  g=((s>>5)&63)*a+((d>>5)&63)*ia+127;g=VXA_D255(g);b=(s&31)*a+(d&31)*ia+127;b=VXA_D255(b);return (r<<11)|(g<<5)|b;}
 r=((s>>16)&255)*a+((d>>16)&255)*ia+127;r=VXA_D255(r);
 g=((s>>8)&255)*a+((d>>8)&255)*ia+127;g=VXA_D255(g);b=(s&255)*a+(d&255)*ia+127;b=VXA_D255(b);
 return (d&0xFF000000UL)|(r<<16)|(g<<8)|b;
}
#endif
/* .900A (CRITIQUE_R17C S194, live A/B): the same blend with red and blue as two 16-bit lanes of one word: each lane at most
 * 255 x 255 + 127 = 65,152 (31 x 255 + 127 at 16 bits), and VXA_D255 per lane at most 65,407, so nothing carries into the next lane:
 * the same results (tests/alpha2_check.c compares every a, s and d). a = 0 gives the destination, a = 255 the source (the destination's
 * top byte kept at 32 bits), as the formula does */
#define VXA_D255X2(t) (((((t)+0x00010001UL+(((t)>>8)&0x00FF00FFUL))>>8))&0x00FF00FFUL)
static uint32_t vx_alpha_pixel2(uint32_t s,uint32_t d,uint32_t a,uint32_t bpp) {
 const uint32_t ia=255-a;uint32_t t,g;
 if(!a)return bpp==16?d&0xFFFFUL:d;
 if(a==255)return bpp==16?s&0xFFFFUL:(d&0xFF000000UL)|(s&0x00FFFFFFUL);
 if(bpp==16){const uint32_t rs=((s>>11)&31)<<16|(s&31),rd=((d>>11)&31)<<16|(d&31);
  t=rs*a+rd*ia+0x007F007FUL;t=VXA_D255X2(t);g=((s>>5)&63)*a+((d>>5)&63)*ia+127;g=VXA_D255(g);
  return (t>>16)<<11|(g<<5)|(t&0xFFUL);}
 t=(s&0x00FF00FFUL)*a+(d&0x00FF00FFUL)*ia+0x007F007FUL;t=VXA_D255X2(t);
 g=((s>>8)&255)*a+((d>>8)&255)*ia+127;g=VXA_D255(g);
 return (d&0xFF000000UL)|t|(g<<8);
}
#endif
