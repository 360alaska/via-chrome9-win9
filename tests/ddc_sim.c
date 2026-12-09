/* ddc_sim.c (.900M): the DDC bit-bang of src/vx855_edid.c (d_set .. d_read, pasted in by tests/test_900m.py at DDC_CODE) run against a
 * simulated SR26 / SR31 / SR2C and a 24C02 EEPROM holding a valid EDID on SR26 (bus 1, VGA). Time is counted in port accesses.
 * The bus: SCL = the master's latch AND not stretched AND risen (a released SCL rises after RISE accesses: the pull-up's RC);
 * SDA = the master's latch AND the slave's. Reading SR26 / SR31 gives bits 3 / 2 = SCL / SDA lines and bits 5 / 4 either the latch
 * (PINS 0) or the lines (PINS 1: a part whose output bits read back the pin); the slave holds SCL low STRETCH accesses after each byte.
 * Prints "ok" when d_read returns the EDID, else "fail". */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
typedef unsigned long DWORD;
static int RISE,PINS,STRETCH;
static unsigned char sr[256],idx3c4;
static int lat_scl=1,lat_sda=1,risen=1000,slave_sda=1,hold=0;
static int scl_line=1,sda_line=1;
static unsigned char rom[128];
/* the slave: a 24C02 at 0xA0 */
enum {S_IDLE,S_RX,S_RXACK,S_TX,S_TXACK};
static int st=S_IDLE,nb=0,isaddr=1,rd=0,ptr=0,mack=1;static unsigned char sh=0;
static int cur_reg=0x26;
static void tx_load(void){nb=0;slave_sda=(rom[ptr]>>7)&1;}
static void lines(void) {
 int scl=lat_scl&&risen>=RISE&&!hold, sda=lat_sda&&slave_sda;
 int pscl=scl_line,psda=sda_line;
 scl_line=scl;sda_line=sda;
 if(pscl&&scl&&psda&&!sda){st=S_RX;nb=0;sh=0;isaddr=1;return;}              /* START */
 if(pscl&&scl&&!psda&&sda){st=S_IDLE;slave_sda=1;sda_line=lat_sda;return;}   /* STOP */
 if(!pscl&&scl){                                                             /* SCL rises: sample */
  if(st==S_RX){sh=(unsigned char)((sh<<1)|(sda?1:0));nb++;}
  else if(st==S_TXACK)mack=!sda;
 }
 if(pscl&&!scl){                                                             /* SCL falls: drive */
  if(st==S_RX&&nb==8){
   if(isaddr&&(sh&0xFE)!=0xA0){st=S_IDLE;slave_sda=1;}
   else{if(isaddr)rd=sh&1;else ptr=sh&127;slave_sda=0;st=S_RXACK;}
  } else if(st==S_RXACK){
   slave_sda=1;if(STRETCH)hold=STRETCH;
   if(isaddr&&rd){st=S_TX;tx_load();}else{st=S_RX;nb=0;sh=0;isaddr=0;}
  } else if(st==S_TX){
   nb++;if(nb<8)slave_sda=(rom[ptr]>>(7-nb))&1;else{slave_sda=1;st=S_TXACK;}
  } else if(st==S_TXACK){
   if(mack){ptr=(ptr+1)&127;if(STRETCH)hold=STRETCH;st=S_TX;tx_load();}else{st=S_IDLE;slave_sda=1;}
  }
  sda_line=lat_sda&&slave_sda;
 }
}
static void tick(void){if(risen<100000)risen++;if(hold)hold--;lines();}
static void apply(unsigned char r){
 if(r==cur_reg){int ns=(sr[r]&0x20)!=0,nd=(sr[r]&0x10)!=0;if(ns&&!lat_scl)risen=0;lat_scl=ns;lat_sda=nd;}
 else if(r==0x2C&&cur_reg==0x2C){int ns=(sr[r]&0x20)!=0,nd=(sr[r]&0x10)!=0;if(ns&&!lat_scl)risen=0;lat_scl=ns;lat_sda=nd;}
}
static unsigned char inp(unsigned short p){
 unsigned char v;tick();
 if(p==0x3C4)return idx3c4;
 if(p==0x3C5){v=sr[idx3c4];
  if(idx3c4==0x26||idx3c4==0x31||idx3c4==0x2C){
   int on=idx3c4==cur_reg;
   v&=(unsigned char)~0x0C;if(on){if(scl_line)v|=0x08;if(sda_line)v|=0x04;}else v|=0x0C;
   if(PINS&&idx3c4!=0x2C&&on){v&=(unsigned char)~0x30;if(scl_line)v|=0x20;if(sda_line)v|=0x10;}}
  return v;}
 return 0xFF;}
static void outp(unsigned short p,unsigned char v){tick();if(p==0x3C4)idx3c4=v;else if(p==0x3C5){sr[idx3c4]=v;apply(idx3c4);}lines();}
static unsigned long VX_irq_save(void){return 0;}
static void VX_irq_restore(unsigned long f){(void)f;}
static int vx_edid_ok,vx_edid_bus;static unsigned char vx_edid[128];
#define dbg_printf(...) ((void)0)
DDC_CODE
int main(int argc,char **argv){
 unsigned char e[128];int k,ok;unsigned s=0;
 RISE=argc>1?atoi(argv[1]):0;PINS=argc>2?atoi(argv[2]):0;STRETCH=argc>3?atoi(argv[3]):0;
 rom[0]=0;for(k=1;k<7;k++)rom[k]=0xFF;rom[7]=0;rom[18]=1;rom[19]=3;for(k=20;k<127;k++)rom[k]=(unsigned char)(k*37+11);
 for(k=0;k<127;k++)s+=rom[k];rom[127]=(unsigned char)(256-(s&255));
 sr[0x26]=0x31;sr[0x31]=0x31;sr[0x2C]=0xF0;cur_reg=0x26;
 d_reg=0x26;d_en=0x01;d_mask=0x31;
 lines();
 ok=d_read(e)&&!memcmp(e,rom,128);
 printf("%s\n",ok?"ok":"fail");return ok?0:1;
}
