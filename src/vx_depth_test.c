/* VXDEPTH v1.4 (driver .900H): R10-441, a mode change whose second set is refused (the new mode kept) must succeed.
 * VXDEPTH v1.3 (driver .900B): the refused size only where the driver times sizes itself (not the VX900); every mode set since listed.
 * VXDEPTH v1.2 (driver .900A, R10-378 / R10-384): a size above 1024x768 whose timing is made to fail once: refused, the desktop kept, two
 * mode sets, not three. VXDEPTH v1.1 (driver .900, CRITIQUE_R17A_897 R10-376): after each change into 8 bits the DAC's 20 static colours are read back and
 * checked against the system palette. VXDEPTH v1.0 (driver .891, CRITIQUE_890B R10-322): colour-depth changes on the fly.
 * .888 - .890 refused every depth change in ReEnable (R10-283a): ChangeDisplaySettings answered -1 and DirectDraw's SetDisplayMode
 * 80004005, so every full-screen program at another depth than the desktop's failed to start. The run: at the desktop's size, each of
 * 32, 16 and 8 bits (and 24 where the board lists it) by ChangeDisplaySettings for this program alone (no registry change), each answer
 * DISP_CHANGE_SUCCESSFUL (0) and the screen's depth then the one asked for (GetDeviceCaps BITSPIXEL); then the same at 640 x 480;
 * the desktop's mode back at the end. On any refusal VXDEPTH.BAD is written beside it (QUICK.BAT prints a loud line). Writes VXDEPTH.LOG beside the program;
 * the last line says PASSED or FAILED. */
#include <windows.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

static FILE *logf;static int fails,runs;
static void say(const char *f,...) {va_list a;va_start(a,f);vprintf(f,a);va_end(a);if(logf){va_start(a,f);vfprintf(logf,f,a);va_end(a);fflush(logf);}}
static int listed(DWORD w,DWORD h,DWORD b) {DEVMODE m;DWORD i;for(i=0;;i++){memset(&m,0,sizeof(m));m.dmSize=sizeof(m);if(!EnumDisplaySettings(0,i,&m))return 0;if(m.dmPelsWidth==w&&m.dmPelsHeight==h&&m.dmBitsPerPel==b)return 1;}}
/* v1.1 (.900, CRITIQUE_R17A_897 R10-376): after a change into 8 bits, the DAC (read back through the VxD) must hold the system palette's
 * 20 static colours (0-9, 246-255): a change from 16 or 32 bits loaded the DAC from a table nobody had filled */
typedef struct {unsigned long cb,abi,first,count,rgb[256];} dac_req;
static int dac_static(void) {HANDLE v=CreateFileA("\\\\.\\VX85598",0,0,0,OPEN_EXISTING,0,0);dac_req q,r;DWORD g=0;PALETTEENTRY sp[256];HDC dc;int i,bad=0,ok;
 if(v==INVALID_HANDLE_VALUE){say("    the DAC: the VxD could not be opened (not judged)\n");return 0;}
 memset(&q,0,sizeof(q));memset(&r,0,sizeof(r));q.cb=sizeof(q);q.abi=1;q.first=0xFFFFFFFDUL;
 ok=DeviceIoControl(v,0x8550001BUL,&q,sizeof(q),&r,sizeof(r),&g,0)&&g==sizeof(r)&&r.count==256;CloseHandle(v);
 dc=GetDC(0);ok=ok&&GetSystemPaletteEntries(dc,0,256,sp)==256;ReleaseDC(0,dc);
 if(!ok){say("    the DAC: not read (not judged)\n");return 0;}
 for(i=0;i<256;i++)if(i<10||i>245){const unsigned long w=r.first==8?((unsigned long)sp[i].peRed<<16|(unsigned long)sp[i].peGreen<<8|sp[i].peBlue)
   :((unsigned long)(sp[i].peRed>>2)<<16|(unsigned long)(sp[i].peGreen>>2)<<8|(unsigned long)(sp[i].peBlue>>2));
  if(r.rgb[i]!=w){if(bad<4)say("    DAC entry %d %06lX, the system palette's %06lX (%lu bits)\n",i,r.rgb[i],w,r.first);bad++;}}
 say("    the DAC's 20 static colours: %d differ from the system palette: %s\n",bad,bad?"WRONG":"ok");return bad!=0;}
static void one(DWORD w,DWORD h,DWORD b) {DEVMODE m;LONG r;HDC dc;int got;
 if(!listed(w,h,b)){say("  %lux%lux%lu: not in the mode list, not tried\n",w,h,b);return;}
 memset(&m,0,sizeof(m));m.dmSize=sizeof(m);m.dmPelsWidth=w;m.dmPelsHeight=h;m.dmBitsPerPel=b;m.dmFields=DM_PELSWIDTH|DM_PELSHEIGHT|DM_BITSPERPEL;
 r=ChangeDisplaySettings(&m,CDS_FULLSCREEN);Sleep(800);dc=GetDC(0);got=GetDeviceCaps(dc,BITSPIXEL)*GetDeviceCaps(dc,PLANES);ReleaseDC(0,dc);runs++;
 say("  %lux%lux%lu: ChangeDisplaySettings answers %ld, the screen %d bits: %s\n",w,h,b,r,got,(r==DISP_CHANGE_SUCCESSFUL&&got==(int)b)?"ok":"WRONG");
 if(r!=DISP_CHANGE_SUCCESSFUL||got!=(int)b)fails++;
 else if(b==8&&dac_static())fails++; /* v1.1 (R10-376) */
 /* v1.4 (.900H, CRITIQUE_R18A R10-442): the gamma ramp only above 8 bits: there the ramp read and set back answers TRUE; at 8 bits
  * (nothing applies it) both answer FALSE (.900G said TRUE and changed nothing); GetDeviceCaps' CAPS1 (94) gamma bit 0x20 logged */
 if(r==DISP_CHANGE_SUCCESSFUL&&got==(int)b){static WORD ramp[3][256];HDC g=GetDC(0);const int c1=GetDeviceCaps(g,94);const BOOL rd=GetDeviceGammaRamp(g,ramp);const BOOL st=rd&&SetDeviceGammaRamp(g,ramp);
  const BOOL want=b>8;ReleaseDC(0,g);
  say("    gamma: read %s, set %s (want %s at %lu bits); CAPS1 %04X (gamma bit %s)%s\n",rd?"TRUE":"FALSE",st?"TRUE":"FALSE",want?"TRUE":"FALSE",b,c1&0xFFFF,(c1&0x20)?"on":"off",(st!=0)==(want!=0)?"":" WRONG");
  if((st!=0)!=(want!=0))fails++;}}

/* v1.2 (.900A, CRITIQUE_R17A_897 R10-378, R17B R10-384): a size above 1024x768 refused (the driver's own timing made to fail once,
 * VXPROBE's arm, VX_IOCTL_PROBE 3 / 1): ChangeDisplaySettings refused, the desktop's size kept, and two mode sets made (the refused one and
 * the VxD's own restore), not three (a second Enable setting the old mode again from the BIOS) */
static int probe(HANDLE v,DWORD sub,DWORD arg,DWORD *o) {DWORD in[2],got=0;in[0]=sub;in[1]=arg;memset(o,0,64*4);return v!=INVALID_HANDLE_VALUE&&DeviceIoControl(v,0x85500026UL,in,8,o,64*4,&got,0)&&got==64*4&&o[0]==0x38395856UL;}
static void refused(DWORD bpp) {
 static const DWORD big[][2]={{1280,1024},{1152,864},{1280,960},{1280,768},{1280,720},{1360,768},{1440,900},{1600,1200},{1680,1050},{1920,1080}};
 HANDLE v=CreateFileA("\\\\.\\VX85598",0,0,0,OPEN_EXISTING,0,0);DWORD o[64],x=0,y=0,k,n0,n1;DEVMODE m,c;LONG r;int ok;
 say("R10-378 / R10-384: a size the driver cannot time, refused:\n");
 if(v==INVALID_HANDLE_VALUE||!probe(v,1,0,o)){say("  the VxD could not be asked: not run\n");if(v!=INVALID_HANDLE_VALUE)CloseHandle(v);return;}
 /* v1.3 (.900B, T900A): only where the driver times sizes above 1024x768 itself (VX_probe 1 [15]: the VX855 and VX800); on the VX900 the
  * BIOS times every size, so no size can be made to fail and the one picked was set (the v1.2 WRONG on the VX900 was the tester's) */
 if(!o[15]){say("  this board's BIOS times every size (the driver's own timing is off here): no size the driver reports it cannot set: not run\n");CloseHandle(v);return;}
 for(k=0;k<sizeof(big)/sizeof(big[0]);k++)if(listed(big[k][0],big[k][1],bpp)){x=big[k][0];y=big[k][1];break;}
 if(!x){say("  no size above 1024x768 at %lu bits: not run\n",bpp);CloseHandle(v);return;}
 memset(&c,0,sizeof(c));c.dmSize=sizeof(c);EnumDisplaySettings(0,ENUM_CURRENT_SETTINGS,&c);
 if(c.dmPelsWidth==x&&c.dmPelsHeight==y){say("  the desktop is %lux%lu already: not run\n",x,y);CloseHandle(v);return;}
 n0=o[2];
 if(!probe(v,3,1,o)){say("  the arm failed (not judged)\n");CloseHandle(v);return;}
 memset(&m,0,sizeof(m));m.dmSize=sizeof(m);m.dmPelsWidth=x;m.dmPelsHeight=y;m.dmBitsPerPel=bpp;m.dmFields=DM_PELSWIDTH|DM_PELSHEIGHT|DM_BITSPERPEL;
 r=ChangeDisplaySettings(&m,CDS_FULLSCREEN);probe(v,3,0,o);Sleep(1000);
 n1=probe(v,1,0,o)?o[2]:0;
 {HDC dc=GetDC(0);const int w=GetDeviceCaps(dc,HORZRES),h=GetDeviceCaps(dc,VERTRES);ReleaseDC(0,dc);runs++;
  /* v1.3 (.900B, the VX855's 4 sets): every set since, oldest first (VX_probe 4): the refused size, then the VxD's restore of the desktop's
   * mode (one set: VESA_setmode_phy calling itself once), and any after it must be the desktop's mode, set. By the code the restore is one
   * set; the pair after it is the next Enable for the old mode (PhysicalEnable sets twice: before and after the VDD's registration) */
  {DWORD sets=n1-n0,j,first=0,bad=0;
   if(probe(v,4,0,o)&&sets){const DWORD have=o[63],show=sets<have?sets:have;
    for(j=0;j<show;j++){const DWORD *e=o+3+(have-show+j)*12;
     say("    set %lu: %lux%lux%lu, %s%s\n",sets-show+j+1,e[0],e[1],e[2],e[9]==1?"set":e[9]==2?"refused (its timing failed)":e[9]==3?"set again after the refusal":"failed",
      (sets-show+j==0)?" (the size asked for)":(sets-show+j==1)?" (the VxD's restore)":" (the desktop's mode set again by the next Enable)");
     if(sets-show+j==0){first=(e[0]==x&&e[1]==y&&e[9]==2);}
     else if(e[0]!=c.dmPelsWidth||e[1]!=c.dmPelsHeight||e[2]!=bpp||e[9]!=(sets-show+j==1?3UL:1UL))bad++;}}
   ok=r!=DISP_CHANGE_SUCCESSFUL&&(DWORD)w==c.dmPelsWidth&&(DWORD)h==c.dmPelsHeight&&sets>=2&&first&&!bad;
   say("  %lux%lux%lu: ChangeDisplaySettings answers %ld (want refused), the screen %dx%d (want %lux%lu), %lu mode sets (the refused one, the VxD's restore, then only the desktop's mode): %s\n",
    x,y,bpp,r,w,h,c.dmPelsWidth,c.dmPelsHeight,sets,ok?"ok":"WRONG");
   if(!ok)fails++;}}
 say("  (R10-384 by hand: open a full-screen DOS box now and come back: the desktop must draw and the pointer move)\n");
 ChangeDisplaySettings(0,0);Sleep(800);CloseHandle(v);}

/* v1.4 (.900H, CRITIQUE_R18A R10-441): a mode change whose second set (PhysicalEnable's, after the VDD registration) is refused with
 * the mode kept: the VxD put back "the mode before", which is then the NEW mode (the first set's), so the change must succeed with GDI's
 * screen the new size and the VxD's the same (.900A - .900G answered "the old mode untouched": ReEnable put the old size back over the
 * new mode). VXPROBE's arm bit 3: the first set times normally, the next one fails */
static void second_refused(DWORD bpp) {
 static const DWORD big[][2]={{1280,1024},{1152,864},{1280,960},{1280,768},{1280,720},{1360,768},{1440,900},{1600,1200},{1680,1050},{1920,1080}};
 HANDLE v=CreateFileA("\\\\.\\VX85598",0,0,0,OPEN_EXISTING,0,0);DWORD o[64],x=0,y=0,k;DEVMODE m,c;LONG r;int ok;
 say("R10-441: a mode change whose second set is refused (the new mode kept):\n");
 if(v==INVALID_HANDLE_VALUE||!probe(v,1,0,o)){say("  the VxD could not be asked: not run\n");if(v!=INVALID_HANDLE_VALUE)CloseHandle(v);return;}
 if(!o[15]){say("  this board's BIOS times every size (the driver's own timing is off here): not run\n");CloseHandle(v);return;}
 for(k=0;k<sizeof(big)/sizeof(big[0]);k++)if(listed(big[k][0],big[k][1],bpp)){x=big[k][0];y=big[k][1];break;}
 if(!x){say("  no size above 1024x768 at %lu bits: not run\n",bpp);CloseHandle(v);return;}
 memset(&c,0,sizeof(c));c.dmSize=sizeof(c);EnumDisplaySettings(0,ENUM_CURRENT_SETTINGS,&c);
 if(c.dmPelsWidth==x&&c.dmPelsHeight==y){say("  the desktop is %lux%lu already: not run\n",x,y);CloseHandle(v);return;}
 if(!probe(v,3,8,o)){say("  the arm failed (not judged)\n");CloseHandle(v);return;}
 memset(&m,0,sizeof(m));m.dmSize=sizeof(m);m.dmPelsWidth=x;m.dmPelsHeight=y;m.dmBitsPerPel=bpp;m.dmFields=DM_PELSWIDTH|DM_PELSHEIGHT|DM_BITSPERPEL;
 r=ChangeDisplaySettings(&m,CDS_FULLSCREEN);probe(v,3,0,o);Sleep(1000);
 {HDC dc=GetDC(0);const int w=GetDeviceCaps(dc,HORZRES),h=GetDeviceCaps(dc,VERTRES);DWORD vw=0,vh=0;ReleaseDC(0,dc);runs++;
  if(probe(v,1,0,o)){vw=o[29];vh=o[30];}
  ok=r==DISP_CHANGE_SUCCESSFUL&&(DWORD)w==x&&(DWORD)h==y&&vw==x&&vh==y;
  say("  %lux%lux%lu: ChangeDisplaySettings answers %ld (want 0), GDI's screen %dx%d, the VxD's %lux%lu (want both %lux%lu): %s\n",x,y,bpp,r,w,h,vw,vh,x,y,ok?"ok":"WRONG");
  if(!ok)fails++;}
 say("  (by eye: the desktop at that size must draw whole)\n");Sleep(1500);
 ChangeDisplaySettings(0,0);Sleep(800);CloseHandle(v);}

int main(void) {
 char path[MAX_PATH],*p;DEVMODE d;static const DWORD bpp[4]={32,16,8,24};int k;
 GetModuleFileName(0,path,MAX_PATH);p=strrchr(path,'\\');strcpy(p?p+1:path,"VXDEPTH.LOG");logf=fopen(path,"w");
 say("VXDEPTH v1.4 (driver .891, R10-322; .900, R10-376: the DAC after a change into 8 bits; .900A, R10-378 / 384: a refused size): colour-depth changes on the fly\n");
 memset(&d,0,sizeof(d));d.dmSize=sizeof(d);EnumDisplaySettings(0,ENUM_CURRENT_SETTINGS,&d);
 say("the desktop: %lux%lux%lu\n",d.dmPelsWidth,d.dmPelsHeight,d.dmBitsPerPel);
 for(k=0;k<4;k++)one(d.dmPelsWidth,d.dmPelsHeight,bpp[k]);
 for(k=0;k<4;k++)one(640,480,bpp[k]);
 ChangeDisplaySettings(0,0);Sleep(800);refused(d.dmBitsPerPel); /* v1.2 */
 ChangeDisplaySettings(0,0);Sleep(800);second_refused(d.dmBitsPerPel); /* v1.4 */
 ChangeDisplaySettings(0,0);Sleep(800);
 {HDC dc=GetDC(0);say("the desktop's mode back: %dx%dx%d\n",GetDeviceCaps(dc,HORZRES),GetDeviceCaps(dc,VERTRES),GetDeviceCaps(dc,BITSPIXEL));ReleaseDC(0,dc);}
 if(!runs){say("no depth change could be tried WRONG\n");fails++;}
 say("%s (%d of %d changes WRONG)\n",fails?"FAILED":"PASSED",fails,runs);if(logf)fclose(logf);
 if(fails){FILE *b;strcpy(p?p+1:path,"VXDEPTH.BAD");b=fopen(path,"w");if(b){fprintf(b,"%d of %d colour-depth changes refused (see VXDEPTH.LOG)\n",fails,runs);fclose(b);}} /* (QUICK.BAT looks for it: start /w gives no exit code in Windows 98) */
 return fails?1:0;
}
