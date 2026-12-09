/* VXPAL8 v1.7 (driver .899, T897: S156 a win on all three boards, fixed on): the DAC checked once against the system palette; S156's off
 * runs and its H timing gone.
 * VXPAL8 v1.6 (driver .896, T893 on both VX855 units and the VX900): S128 fixed on (the palette range is the only path), so F0, F1 and G
 * (S128 off against on) are gone: variant F checks the range path, then the DAC check and H time S156 off against on as in v1.4.
/* VXPAL8 v1.5 (driver .895, T893 on the VX900): a pixel is right when the system entry on the screen holds the program's colour, not only
 * when it is the first entry with that colour: a fade's first frame (the palette at 1/16) makes many colours equal, and GDI may map a
 * colour to any entry that holds it (C-F: entry 101 where 0 was expected, both black). The wrong-pixel lines print both colours.
 * VXPAL8 v1.4 (driver .894, CRITIQUE_R16C_890 S156): with S128 on, the VxD's palette range written to the DAC with its index once and the
 * colours streamed (S156): after a full-palette AnimatePalette with S156 off and then on, the DAC is read back (the VxD's DAC read, VX_IOCTL_DAC)
 * and checked entry by entry against the system palette GDI holds (each entry at the DAC's 6 or 8 bits); then H, 400 changes a round, S156 off, on, on, off (A-B-B-A). Both switches are left as they were found.
 * VXPAL8 v1.3 (driver .888, CRITIQUE_R15A_887 S128): the GDI palette set in one VxD call (S128) A/B'd live: variant F again with S128
 * off (F0) and on (F1), each checked pixel by pixel as before; then G, the timing: 400 full-palette AnimatePalette changes a round, four rounds
 * S128 off, on, on, off (A-B-B-A, switched through the VxD's BC 4D0nn0x), each round's time a change and the change of B against A logged.
 * The switch is left as it was found.
 * VXPAL8 v1.2 (2026-11-25): Windows keeps entries 0 and 255 black and white and moves the program's colours to the free entries (v1.1: every
 * index on the screen one higher than the program's). v1.2 checks each pixel against where Windows put its colour: the system palette is read
 * after each palette change and each program index mapped to the system entry holding the same colour; an index whose colour Windows gave no
 * entry is skipped (counted).
 * VXPAL8 v1.1 (2026-11-25): v1.0 compared colours read back through GDI, which Windows' own palette matching changes (entries 0 and 255 stay
 * black and white even with SYSPAL_NOSTATIC): every variant, the control too, showed the same 71,212 wrong pixels. v1.1 reads the screen's raw
 * 8-bit values through a DirectDraw lock of the primary (normal cooperative level), compares indices, logs how many entries of the system palette
 * differ from the program's (so a mapping by Windows shows as such) and the first wrong pixels of each variant.
 * VXPAL8 v1.0 (driver .794 line, 2026-11-25): a 256-colour video player's GDI path, checked frame by frame. Jedi Knight's cutscenes and the RAD
 * Smacker player ("Standard DIBs", "Never remap", desktop at 256 colours) leave blocks that did not change since an earlier frame in wrong colours,
 * and the bad area ends at a fixed column. This does what such a player does, without the player:
 *   - the desktop is switched to 640x480 at 8 bits a pixel (and put back at the end);
 *   - a full-screen window gets a 256-entry palette of its own (PC_NOCOLLAPSE, SYSPAL_NOSTATIC: every entry is the program's, as "Never remap");
 *   - a 640x300 8-bit DIB is drawn at (0, 90), like a 640x300 cutscene centred on the screen;
 *   - each frame changes about one 4x4 block in five (a block-based video codec redraws only what changed) and copies to the screen either the
 *     whole frame or only the rectangles of the changed blocks;
 *   - the palette is set before each frame: steady, or fading in from black over the first 16 frames (as a cutscene starts).
 * After every frame the screen is read back (copied into a 24-bit DIB section) and every pixel compared with the colour its index has in the palette.
 * Variants: A whole frame, SetDIBitsToDevice, DIB_RGB_COLORS, steady palette (the control); B changed blocks only, same call; C as B with the fade;
 * D as C with DIB_PAL_COLORS; E as C through StretchDIBits 1:1; F as C, the palette changed by AnimatePalette (PC_RESERVED entries) instead of
 * SetPaletteEntries. For each variant: frames with a wrong pixel, wrong pixels in all, and the box they fall in (the column where the bad area starts
 * or ends shows there). Unattended: run it, read VXPAL8.TXT (VXPAL8.RES says RUNNING until it ends). Esc stops. */
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdarg.h>
#include <io.h>
#define COBJMACROS
#define DIRECTDRAW_VERSION 0x0300
#include <ddraw.h>

#define VW 640
#define VH 300
#define VY 90
#define FRAMES 48
static FILE *lf; static int aborted; static HWND wnd; static HPALETTE pal; static DWORD seed;
static BYTE *pix; /* the video frame, bottom-up DIB rows */
static RGBQUAD base[256],cur[256];
static struct {BITMAPINFOHEADER h; RGBQUAD c[256];} bi;
static struct {BITMAPINFOHEADER h; WORD i[256];} bip; /* DIB_PAL_COLORS: indices into the realized palette */
typedef HRESULT (WINAPI *CREATE)(GUID *,LPDIRECTDRAW *,IUnknown *);
static LPDIRECTDRAW dd; static LPDIRECTDRAWSURFACE prim; /* the read-back: the primary's raw indices */
static int shown; static int sysmap[256]; static long skipped; static PALETTEENTRY sysrgb[256]; /* v1.5: the system palette syspal_diff read */
static HANDLE vxd; /* the VxD, for the DAC read-back (v1.7: no speed switch left) */
/* v1.4: the DAC read back (VX_IOCTL_DAC, first 0xFFFFFFFD): 1 and the 256 entries as 00RRGGBB at the DAC's own bits (*bits 6 or 8), 0 when it cannot */
typedef struct {unsigned long cb,abi,first,count,rgb[256];} dac_req;
static int dac_read(unsigned long *rgb,int *bits) {dac_req q,r;DWORD got=0;int i;if(vxd==INVALID_HANDLE_VALUE)return 0;memset(&q,0,sizeof(q));memset(&r,0,sizeof(r));
 q.cb=sizeof(q);q.abi=1;q.first=0xFFFFFFFDUL;q.count=0;
 if(!DeviceIoControl(vxd,0x8550001BUL,&q,sizeof(q),&r,sizeof(r),&got,0)||got!=sizeof(r)||r.count!=256)return 0;
 *bits=(int)r.first;for(i=0;i<256;i++)rgb[i]=r.rgb[i];return 1;}
/* v1.4: the DAC against the system palette: the entries that differ (-1: not read) */
static int dac_check(HDC dc,unsigned long *got) {PALETTEENTRY sp[256];int bits=0,i,bad=0;
 if(!dac_read(got,&bits)||GetSystemPaletteEntries(dc,0,256,sp)!=256)return -1;
 for(i=0;i<256;i++){unsigned long w=bits==8?((unsigned long)sp[i].peRed<<16|(unsigned long)sp[i].peGreen<<8|sp[i].peBlue):((unsigned long)(sp[i].peRed>>2)<<16|(unsigned long)(sp[i].peGreen>>2)<<8|(sp[i].peBlue>>2));
  if(got[i]!=w){if(bad<4)logline("   entry %d: DAC %06lX, system palette %06lX (%d bits)\n",i,got[i],w,bits);bad++;}}
 return bad;}

static void logline(const char *fmt,...) {va_list a; if(!lf) return; va_start(a,fmt); vfprintf(lf,fmt,a); va_end(a); fflush(lf); _commit(_fileno(lf));}
static void finish(const char *res) {FILE *f=fopen("VXPAL8.RES","w"); if(f) {fprintf(f,"%s\n",res); fclose(f);}}
static int pump(void) {MSG m; while(PeekMessage(&m,NULL,0,0,PM_REMOVE)) {TranslateMessage(&m); DispatchMessage(&m);} if(GetAsyncKeyState(VK_ESCAPE)&0x8000) aborted=1; return !aborted;}
static DWORD rnd(void) {seed=seed*1103515245UL+12345UL; return seed>>8;}
static LRESULT CALLBACK wp(HWND h,UINT m,WPARAM w,LPARAM l) {
 if(m==WM_ERASEBKGND) return 1;
 if(m==WM_PAINT) {PAINTSTRUCT ps; BeginPaint(h,&ps); EndPaint(h,&ps); return 0;}
 return DefWindowProc(h,m,w,l);
}
static int set_mode(DWORD w,DWORD hh,DWORD b) {
 DEVMODEA dm; memset(&dm,0,sizeof(dm)); dm.dmSize=sizeof(dm); dm.dmPelsWidth=w; dm.dmPelsHeight=hh; dm.dmBitsPerPel=b; dm.dmFields=DM_PELSWIDTH|DM_PELSHEIGHT|DM_BITSPERPEL;
 return ChangeDisplaySettingsA(&dm,0)==DISP_CHANGE_SUCCESSFUL;
}
/* a picture with smooth areas and edges, every index used: index = f(x, y, frame) for the changed blocks */
static BYTE pic(int x,int y,int f) {return (BYTE)(((x>>2)*7+(y>>2)*13+f*29+((x^y)&3))&0xFF);}
static void make_base(void) {int i; for(i=0;i<256;i++) {base[i].rgbRed=(BYTE)(i*97+31); base[i].rgbGreen=(BYTE)(i*57+200); base[i].rgbBlue=(BYTE)(i*151+7); base[i].rgbReserved=0;}}
/* the palette for frame f: steady, or base * (f+1)/16 for the first 16 frames */
static void palette_for(int f,int fade) {
 int i,k=fade?(f<15?f+1:16):16;
 for(i=0;i<256;i++) {cur[i].rgbRed=(BYTE)(base[i].rgbRed*k/16); cur[i].rgbGreen=(BYTE)(base[i].rgbGreen*k/16); cur[i].rgbBlue=(BYTE)(base[i].rgbBlue*k/16); cur[i].rgbReserved=0;}
}
static void apply_palette(HDC dc,int anim) {
 PALETTEENTRY pe[256]; int i;
 for(i=0;i<256;i++) {pe[i].peRed=cur[i].rgbRed; pe[i].peGreen=cur[i].rgbGreen; pe[i].peBlue=cur[i].rgbBlue; pe[i].peFlags=(BYTE)(anim?PC_RESERVED:PC_NOCOLLAPSE);}
 if(anim) AnimatePalette(pal,0,256,pe);
 else {SetPaletteEntries(pal,0,256,pe); UnrealizeObject(pal); SelectPalette(dc,pal,FALSE); RealizePalette(dc);}
 memcpy(bi.c,cur,sizeof(cur));
}
static void new_palette(HDC dc,int anim) {
 struct {WORD v,n; PALETTEENTRY e[256];} lp; int i; HPALETTE old=pal;
 lp.v=0x300; lp.n=256;
 for(i=0;i<256;i++) {lp.e[i].peRed=cur[i].rgbRed; lp.e[i].peGreen=cur[i].rgbGreen; lp.e[i].peBlue=cur[i].rgbBlue; lp.e[i].peFlags=(BYTE)(anim?PC_RESERVED:PC_NOCOLLAPSE);}
 pal=CreatePalette((LOGPALETTE *)&lp); SelectPalette(dc,pal,FALSE); RealizePalette(dc);
 if(old) DeleteObject(old);
 memcpy(bi.c,cur,sizeof(cur));
}
/* copy rectangle (x, y, w, h) of the frame (y from the top) to the screen */
static void put(HDC dc,int how,int x,int y,int w,int h) {
 int sy=VH-(y+h); /* bottom-up: the source rows count from the bottom */
 if(how==2) StretchDIBits(dc,x,VY+y,w,h,x,sy,w,h,pix,(BITMAPINFO *)&bi,DIB_RGB_COLORS,SRCCOPY);
 else if(how==1) SetDIBitsToDevice(dc,x,VY+y,w,h,x,sy,0,VH,pix,(BITMAPINFO *)&bip,DIB_PAL_COLORS);
 else SetDIBitsToDevice(dc,x,VY+y,w,h,x,sy,0,VH,pix,(BITMAPINFO *)&bi,DIB_RGB_COLORS);
}
/* compare the screen's raw indices with the frame; returns the wrong pixels (-1: no read-back) and widens the box */
static long check(HDC dc,int *l,int *t,int *r,int *b) {
 long bad=0; int x,y; DDSURFACEDESC d;
 GdiFlush();
 memset(&d,0,sizeof(d)); d.dwSize=sizeof(d);
 if(FAILED(IDirectDrawSurface_Lock(prim,NULL,&d,DDLOCK_WAIT|DDLOCK_READONLY,NULL))) return -1;
 for(y=0;y<VH;y++) {
  BYTE *s=pix+(size_t)(VH-1-y)*VW, *p=(BYTE *)d.lpSurface+(size_t)(VY+y)*d.lPitch;
  for(x=0;x<VW;x++) if(sysmap[s[x]]<0) skipped++; else if(p[x]!=(BYTE)sysmap[s[x]]&&!(sysrgb[p[x]].peRed==cur[s[x]].rgbRed&&sysrgb[p[x]].peGreen==cur[s[x]].rgbGreen&&sysrgb[p[x]].peBlue==cur[s[x]].rgbBlue)) {
   bad++; if(x<*l) *l=x; if(y<*t) *t=y; if(x>*r) *r=x; if(y>*b) *b=y;
   if(shown<5) {shown++; logline("   wrong pixel x %d y %d: entry %u (%02X%02X%02X) on the screen, %d expected (the program's index %u, %02X%02X%02X)\n",x,y,p[x],sysrgb[p[x]].peRed,sysrgb[p[x]].peGreen,sysrgb[p[x]].peBlue,sysmap[s[x]],s[x],cur[s[x]].rgbRed,cur[s[x]].rgbGreen,cur[s[x]].rgbBlue);}
  }
 }
 IDirectDrawSurface_Unlock(prim,NULL);
 return bad;
}
/* how many entries of the system palette differ from the program's (Windows mapping colours, not the driver) */
static int syspal_diff(HDC dc) {
 PALETTEENTRY pe[256]; int i,j,n=0;
 if(GetSystemPaletteEntries(dc,0,256,pe)!=256) {for(i=0;i<256;i++) {sysmap[i]=i; sysrgb[i].peRed=cur[i].rgbRed; sysrgb[i].peGreen=cur[i].rgbGreen; sysrgb[i].peBlue=cur[i].rgbBlue;} return -1;}
 memcpy(sysrgb,pe,sizeof(sysrgb));
 for(i=0;i<256;i++) {
  sysmap[i]=-1;
  for(j=0;j<256;j++) if(pe[j].peRed==cur[i].rgbRed&&pe[j].peGreen==cur[i].rgbGreen&&pe[j].peBlue==cur[i].rgbBlue) {sysmap[i]=j; break;}
  if(sysmap[i]!=i) n++;
 }
 return n;
}
static int variant(HDC dc,char id,const char *what,int whole,int fade,int how,int anim) {
 int f,bx,by,l=VW,t=VH,r=-1,b=-1,badf=0,firstf=-1; long bad=0,n; static BYTE chg[(VW/4)*(VH/4)];
 seed=12345; shown=0; palette_for(0,fade); new_palette(dc,anim);
 skipped=0;
 {int n=syspal_diff(dc),i,lost=0; for(i=0;i<256;i++) if(sysmap[i]<0) lost++; logline("%c  system palette: %d of the program's 256 colours at another entry, %d with no entry (those pixels skipped)\n",id,n,lost);}
 for(f=0;f<FRAMES&&pump();f++) {
  int y; memset(chg,0,sizeof(chg));
  for(by=0;by<VH/4;by++) for(bx=0;bx<VW/4;bx++) if(f==0||rnd()%5==0) { /* frame 0 is whole; then about one block in five */
   chg[by*(VW/4)+bx]=1;
   for(y=0;y<4;y++) {int x; BYTE *row=pix+(size_t)(VH-1-(by*4+y))*VW; for(x=0;x<4;x++) row[bx*4+x]=pic(bx*4+x,by*4+y,f);}
  }
  palette_for(f,fade); if(f) {apply_palette(dc,anim); syspal_diff(dc);}
  if(whole||f==0) put(dc,how,0,0,VW,VH);
  else for(by=0;by<VH/4;by++) { /* the changed blocks of a row, as runs */
   for(bx=0;bx<VW/4;) {int e; if(!chg[by*(VW/4)+bx]) {bx++; continue;} for(e=bx;e<VW/4&&chg[by*(VW/4)+e];e++); put(dc,how,bx*4,by*4,(e-bx)*4,4); bx=e;}
  }
  n=check(dc,&l,&t,&r,&b); if(n<0) {logline("%c  the screen could not be read back\n",id); return 0;} if(n) {badf++; bad+=n; if(firstf<0) firstf=f;}
  Sleep(15);
 }
 if(aborted) {logline("%c  %s: stopped by Esc\n",id,what); return 0;}
 if(!badf) logline("%c  %s: PASS (%d frames)\n",id,what,FRAMES);
 else logline("%c  %s: WRONG in %d of %d frames (first frame %d), %ld wrong pixels, all within x %d-%d, y %d-%d of the %dx%d picture\n",id,what,badf,FRAMES,firstf,bad,l,r,t,b,VW,VH);
 return badf==0;
}
int WINAPI WinMain(HINSTANCE hi,HINSTANCE hp,LPSTR cmd,int show) {
 WNDCLASSA wc; HDC dc; DEVMODEA old; int ok=1,i; char sys[64]; HMODULE mod; CREATE create; DDSURFACEDESC sd;
 lf=fopen("VXPAL8.TXT","w"); finish("RUNNING");
 logline("VXPAL8 v1.5: a 256-colour video player's GDI path (640x300 8-bit picture, changed 4x4 blocks only, palette set each frame)\n");
 memset(&old,0,sizeof(old)); old.dmSize=sizeof(old); EnumDisplaySettingsA(NULL,ENUM_CURRENT_SETTINGS,&old);
 logline("desktop before: %lux%lu, %lu bits\n",old.dmPelsWidth,old.dmPelsHeight,old.dmBitsPerPel);
 if(!set_mode(640,480,8)) {logline("could not switch to 640x480 at 256 colours\n"); finish("FAILED"); return 1;}
 Sleep(1500);
 memset(&wc,0,sizeof(wc)); wc.lpfnWndProc=wp; wc.hInstance=hi; wc.hCursor=NULL; wc.hbrBackground=(HBRUSH)GetStockObject(BLACK_BRUSH); wc.lpszClassName="VXPAL8";
 RegisterClassA(&wc);
 wnd=CreateWindowExA(WS_EX_TOPMOST,"VXPAL8","VXPAL8",WS_POPUP|WS_VISIBLE,0,0,640,480,NULL,NULL,hi,NULL);
 ShowCursor(FALSE); SetForegroundWindow(wnd); pump(); Sleep(300);
 dc=GetDC(wnd);
 i=GetDeviceCaps(dc,RASTERCAPS)&RC_PALETTE; sprintf(sys,"%d",GetDeviceCaps(dc,SIZEPALETTE));
 logline("screen: %d bits, palette device %s, %s entries\n",GetDeviceCaps(dc,BITSPIXEL),i?"yes":"NO",sys);
 SetSystemPaletteUse(dc,SYSPAL_NOSTATIC);
 pix=(BYTE *)malloc((size_t)VW*VH); memset(pix,0,(size_t)VW*VH);
 memset(&bi,0,sizeof(bi)); bi.h.biSize=40; bi.h.biWidth=VW; bi.h.biHeight=VH; bi.h.biPlanes=1; bi.h.biBitCount=8; bi.h.biClrUsed=256;
 memcpy(&bip.h,&bi.h,40); for(i=0;i<256;i++) bip.i[i]=(WORD)i;
 mod=LoadLibraryA("DDRAW.DLL"); create=mod?(CREATE)GetProcAddress(mod,"DirectDrawCreate"):NULL;
 memset(&sd,0,sizeof(sd)); sd.dwSize=sizeof(sd); sd.dwFlags=DDSD_CAPS; sd.ddsCaps.dwCaps=DDSCAPS_PRIMARYSURFACE;
 if(!create||FAILED(create(NULL,&dd,NULL))||FAILED(IDirectDraw_SetCooperativeLevel(dd,wnd,DDSCL_NORMAL))||FAILED(IDirectDraw_CreateSurface(dd,&sd,&prim,NULL))) {
  logline("DirectDraw's primary could not be opened for the read-back\n"); ReleaseDC(wnd,dc); ChangeDisplaySettingsA(NULL,0); finish("FAILED"); return 1;
 }
 make_base();
 PatBlt(dc,0,0,640,480,BLACKNESS);
 if(!aborted) ok&=variant(dc,'A',"whole frame, SetDIBitsToDevice, DIB_RGB_COLORS, steady palette (control)",1,0,0,0);
 if(!aborted) ok&=variant(dc,'B',"changed blocks, SetDIBitsToDevice, DIB_RGB_COLORS, steady palette",0,0,0,0);
 if(!aborted) ok&=variant(dc,'C',"changed blocks, SetDIBitsToDevice, DIB_RGB_COLORS, fade in",0,1,0,0);
 if(!aborted) ok&=variant(dc,'D',"changed blocks, SetDIBitsToDevice, DIB_PAL_COLORS, fade in",0,1,1,0);
 if(!aborted) ok&=variant(dc,'E',"changed blocks, StretchDIBits 1:1, DIB_RGB_COLORS, fade in",0,1,2,0);
 if(!aborted) ok&=variant(dc,'F',"changed blocks, SetDIBitsToDevice, DIB_PAL_COLORS, fade by AnimatePalette",0,1,1,1);
 vxd=CreateFileA("\\\\.\\VX85598",0,0,0,OPEN_EXISTING,0,0);
 {
   if(!aborted){static unsigned long d0[256];int b0,i;PALETTEENTRY pe[256]; /* v1.7 (.899): S156 fixed on (its off runs and the H timing gone): the DAC
    * read back once after a full-palette AnimatePalette and checked against the system palette */
    palette_for(33,0);new_palette(dc,1);
    for(i=0;i<256;i++){pe[i].peRed=(BYTE)(base[i].rgbRed^11);pe[i].peGreen=(BYTE)(base[i].rgbGreen+19);pe[i].peBlue=(BYTE)(base[i].rgbBlue^0x5A);pe[i].peFlags=PC_RESERVED;}
    AnimatePalette(pal,0,256,pe);pump();Sleep(50);
    b0=dac_check(dc,d0);logline("DAC: %d entries differ from the system palette%s\n",b0,b0<0?" (the DAC could not be read)":"");
    if(b0>0){ok=0;logline("DAC: WRONG: the DAC does not hold the system palette\n");}}
 }
 if(vxd!=INVALID_HANDLE_VALUE) CloseHandle(vxd);
 IDirectDrawSurface_Release(prim); IDirectDraw_Release(dd);
 SetSystemPaletteUse(dc,SYSPAL_STATIC); ReleaseDC(wnd,dc); DestroyWindow(wnd); ShowCursor(TRUE);
 ChangeDisplaySettingsA(NULL,0);
 logline("%s\n",aborted?"stopped by Esc":ok?"ALL PASS":"SOME WRONG (above)");
 finish(aborted?"STOPPED":ok?"PASS":"WRONG");
 if(lf) fclose(lf);
 return ok?0:1;
}
