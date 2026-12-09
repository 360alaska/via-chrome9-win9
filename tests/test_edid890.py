#!/usr/bin/env python3
"""test_edid890.py (.890, CRITIQUE_R15D_888 R10-317): VX_edid_mode_ok (src/vx855_edid.c, taken out whole and compiled on the host with
a stub VX_timing_60: 1920x1080's DMT timing, 2200 x 1125 at 148.5 MHz, 67.5 kHz) against monitor range limits with EDID 1.4's offset
flags. A range descriptor only (no listed timings): maximum line rate 30 kHz + 255 (flag bit 3), so 285 kHz: 1920x1080 at 60 Hz fits under
1.4 and is refused under 1.3 (the flags are not defined there: the limit stays 30 kHz); the vertical maximum by bit 1 likewise; a
minimum lifted past the mode's rate by bit 2 refuses it.  python3 tests/test_edid890.py   (exit 1 on a difference)"""
import os,re,subprocess,sys,tempfile
here=os.path.dirname(os.path.abspath(__file__));root=os.path.dirname(here)
src=open(os.path.join(root,'src','vx855_edid.c'),encoding='latin-1').read()
a=src.index('int VX_edid_mode_ok(unsigned w,unsigned h) {');b=src.index('\n}\n',a)+3
prog=r'''#include <stdio.h>
#include <string.h>
unsigned char vx_edid[128];int vx_edid_ok=1;
int VX_timing_60(unsigned w,unsigned h,unsigned long *ht,unsigned long *vt,unsigned long *khz){(void)w;(void)h;*ht=2200;*vt=1125;*khz=148500;return 1;}
'''+src[a:b]+r'''
static void edid(int ver,int rev,unsigned char vmin,unsigned char vmax,unsigned char hmin,unsigned char hmax,unsigned char flags){
 int d=54;memset(vx_edid,0,sizeof(vx_edid));vx_edid[18]=(unsigned char)ver;vx_edid[19]=(unsigned char)rev;
 for(int i=0;i<8;i++){vx_edid[38+2*i]=1;vx_edid[39+2*i]=1;}
 vx_edid[d+3]=0xFD;vx_edid[d+4]=flags;vx_edid[d+5]=vmin;vx_edid[d+6]=vmax;vx_edid[d+7]=hmin;vx_edid[d+8]=hmax;vx_edid[d+9]=0;}
int main(void){int f=0,r;
#define T(want,what) r=VX_edid_mode_ok(1920,1080);printf("%s %s: %d (want %d)\n",r==want?"ok   ":"WRONG",what,r,want);if(r!=want)f++;
 edid(1,4,50,75,30,30,0x08);T(1,"EDID 1.4, maximum line rate 30 + 255 kHz (bit 3): 67.5 kHz fits")
 edid(1,3,50,75,30,30,0x08);T(0,"EDID 1.3, the same bytes: the flag not defined, 30 kHz: refused")
 edid(1,4,50,75,30,30,0x00);T(0,"EDID 1.4 without the flag: 30 kHz: refused")
 edid(1,4,50,5,30,100,0x02);T(1,"EDID 1.4, vertical maximum 5 + 255 Hz (bit 1): 60 Hz fits")
 edid(1,4,50,75,0,100,0x04);T(0,"EDID 1.4, minimum line rate 0 + 255 kHz (bit 2): 67.5 kHz under it: refused")
 edid(1,4,10,75,30,100,0x01);T(0,"EDID 1.4, vertical minimum 10 + 255 Hz (bit 0): 60 Hz under it: refused")
 edid(1,4,50,75,30,100,0x00);T(1,"EDID 1.4, plain limits 50-75 Hz, 30-100 kHz: fits")
 printf("test_edid890: %d failure(s)\n",f);return f?1:0;}
'''
d=tempfile.mkdtemp();c=os.path.join(d,'e.c');x=os.path.join(d,'e')
open(c,'w').write(prog)
r=subprocess.run(['gcc','-std=c99','-O1','-Wno-unused',c,'-o',x],capture_output=True,text=True)
if r.returncode:print(r.stderr);print('test_edid890: build failed');sys.exit(1)
r=subprocess.run([x]);sys.exit(r.returncode)
