/* VXGDIAB v1.3 (driver .900L): S225 and S226 hard-coded (T900J: v1.2's pictures the same off, on and as DIBENG on four boards; S226 +5.7 to
 * +10.9% at 32 bits). No switch left to time: each case is now drawn with the driver's paths on and against the plain-DIBENG reference
 * (VXH_DIBCTL mask 0), the regression check of the hard-coded line fill and 2x enlargements; a case that differs is WRONG, its two
 * pictures saved (VXGDIAB_<item>_c<case>_<bits>_drv.bmp / _ref.bmp). No timing (v1.2's A-B-B-A went with the switches).
 * VXGDIAB v1.2 (driver .900I): T900H's "9 wrong" were the tester's: the box was cleared at 96 x 80 before the first draw (its size was set
 * by draw()) but read back at the drawing's own size, so the off picture kept leftovers past 96 x 80 that the on picture had cleared
 * (S225 420 x 40 every case; S226 cases 4 (101 wide) and 6 (83 tall)). Now:
 *   - each case's size is known before it is drawn (extent()), and that whole box (and 4 pixels round it) is cleared before every picture;
 *   - a throwaway drawing of each item at each depth before its first picture (the cold first draw);
 *   - three pictures a case: off (the item off), on, and the reference (every DRV path off: VXH_DIBCTL mask 0, plain DIBENG);
 *     off-vs-on decides the item (WRONG when they differ); off-vs-reference and on-vs-reference are reported (a difference from DIBENG
 *     in both is the other paths', not this item's, and is listed as DIBENG DIFFERS);
 *   - the off, on and reference pictures of every case that differs anywhere written beside the program as BMPs:
 *     VXGDIAB_<item>_c<case>_<bits>_off.bmp / _on.bmp / _ref.bmp (32-bit, the box and its 4-pixel border).
 * Items: S225 (DRV 0x800, 8-bit horizontal line fills by REP STOSD: horizontal lines of 1-400 pixels) and S226 (DRV 0x1000, 2x DIB
 * enlargements by their own loops: StretchDIBits 2x of 8- and 24-bit DIBs). S227 deleted, S228 - S231 hard-coded (T900H); the draws of
 * the items decided before (S160 - S165, S227 - S231) gone with their rows.
 * VXGDIAB v1.1 (driver .900H): CRITIQUE_R18A's S225 - S231. VXGDIAB v1.0 (driver .900): S160 - S165.
 * For each item at each depth: 1. the pictures (above); 2. the timing: rounds off, on, on, off (A-B-B-A), the median of five runs a round.
 * Every switch is put back on (its default) at the end, and the desktop's mode back. Writes VXGDIAB.LOG beside the program; the last
 * line says PASSED or FAILED (v1.3: a picture that differs from DIBENG). */
#include <windows.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include "vx_hatch_diag.h"

static FILE *logf;static int fails;static HDC sdc;static HWND hw;static char dir[MAX_PATH];static int bmps;
static void say(const char *f,...) {va_list a;va_start(a,f);vprintf(f,a);va_end(a);if(logf){va_start(a,f);vfprintf(logf,f,a);va_end(a);fflush(logf);}}
static double now(void) {LARGE_INTEGER c,f;if(QueryPerformanceFrequency(&f)&&f.QuadPart){QueryPerformanceCounter(&c);return (double)c.QuadPart*1000.0/(double)f.QuadPart;}return (double)GetTickCount();}
static int dibctl(DWORD set,vxh_dibctl_reply *r) {vxh_command c;vxh_dibctl_reply tmp;c.cb=sizeof(c);c.magic=VXH_MAGIC;c.command=VXH_DIBCTL;c.reserved=set;if(!r)r=&tmp;memset(r,0,sizeof(*r));
 return ExtEscape(sdc,VXH_ESCAPE,sizeof(c),(LPCSTR)&c,sizeof(*r),(LPSTR)r)==(int)sizeof(*r)&&r->magic==VXH_MAGIC;}
typedef struct {const char *name;DWORD code;} item;
#define NIT 2
static const item items[NIT]={{"S225",0},{"S226",0}}; /* .900L: hard-coded, no switch (the names say which drawing) */
static DWORD mask0; /* the mask at the start: every path on (the reference turns them all off, then this back) */
static int setmask(DWORD m) {return dibctl(VXH_DIBCTL_SET|m,NULL);}
static DWORD seedv=160;
static DWORD rnd(void) {seedv=seedv*1103515245UL+12345UL;return (seedv>>8)&0xFFFFFFUL;}
typedef struct {BITMAPINFOHEADER h;DWORD pal[256];} BMI;
static BMI bmi;static BYTE *bits;
static void make_dib(int w,int h,int bpp) {
 int i,stride=((w*bpp+31)/32)*4;memset(&bmi,0,sizeof(bmi));bmi.h.biSize=sizeof(bmi.h);bmi.h.biWidth=w;bmi.h.biHeight=h;bmi.h.biPlanes=1;bmi.h.biBitCount=(WORD)bpp;
 for(i=0;i<256;i++)bmi.pal[i]=((DWORD)(i*7&255)<<16)|((DWORD)(i*13&255)<<8)|(DWORD)(255-i);
 free(bits);bits=(BYTE*)malloc((size_t)stride*h+16);for(i=0;i<stride*h;i++)bits[i]=(BYTE)rnd();}
static DWORD *grab(int x,int y,int w,int h) {
 HDC m=CreateCompatibleDC(sdc);HBITMAP b=CreateCompatibleBitmap(sdc,w,h);BITMAPINFO bi;DWORD *p=(DWORD*)malloc((size_t)w*h*4);
 HGDIOBJ o=SelectObject(m,b);BitBlt(m,0,0,w,h,sdc,x,y,SRCCOPY);SelectObject(m,o);
 memset(&bi,0,sizeof(bi));bi.bmiHeader.biSize=sizeof(bi.bmiHeader);bi.bmiHeader.biWidth=w;bi.bmiHeader.biHeight=-h;bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;
 GetDIBits(m,b,0,h,p,&bi,DIB_RGB_COLORS);DeleteObject(b);DeleteDC(m);return p;}
static void clear(int x,int y,int w,int h) {RECT r;HBRUSH br=CreateSolidBrush(RGB(16,32,48));r.left=x;r.top=y;r.right=x+w;r.bottom=y+h;FillRect(sdc,&r,br);DeleteObject(br);}
/* v1.2: the area case c of item it may touch, known before it is drawn (no random number used) */
static void extent(int it,int c,int *w,int *h) {
 if(it==0){*w=420;*h=40;} /* 36 lines, each from x + 0..3, up to 400 long */
 else{const int sw_=11+(c*5)%23,sh=7+(c*3)%19;*w=sw_*2+2;*h=sh*2+1;} /* a 2x enlargement from x + (c & 1) */
}
/* the drawing of item it, case c (0..7), at x y */
static void draw(int it,int c,int x,int y) {
 if(it==0){ /* S225: horizontal lines (8 bits: PHFILL), lengths 1-400 at odd starts */
  HPEN pn=CreatePen(PS_SOLID,1,RGB((c*37)&255,200,(c*91)&255));HGDIOBJ o=SelectObject(sdc,pn);int k;
  for(k=0;k<36;k++){const int len=1+(int)(rnd()%400);MoveToEx(sdc,x+(k&3),y+k,0);LineTo(sdc,x+(k&3)+len,y+k);}
  SelectObject(sdc,o);DeleteObject(pn);}
 else{ /* S226: 2x enlargements of 8- and 24-bit DIBs */
  const int bp=(c&1)?24:8,sw_=11+(c*5)%23,sh=7+(c*3)%19;make_dib(sw_,sh,bp);
  StretchDIBits(sdc,x+(c&1),y,sw_*2,sh*2,0,0,sw_,sh,bits,(BITMAPINFO*)&bmi,DIB_RGB_COLORS,SRCCOPY);}
}
static void save_bmp(const char *it,int c,int bpp,const char *what,const DWORD *p,int w,int h) {
 char path[MAX_PATH];FILE *f;BITMAPFILEHEADER fh;BITMAPINFOHEADER ih;int y;
 sprintf(path,"%sVXGDIAB_%s_c%d_%d_%s.bmp",dir,it,c,bpp,what);f=fopen(path,"wb");if(!f)return;
 memset(&fh,0,sizeof(fh));memset(&ih,0,sizeof(ih));fh.bfType=0x4D42;fh.bfOffBits=sizeof(fh)+sizeof(ih);fh.bfSize=fh.bfOffBits+(DWORD)w*h*4;
 ih.biSize=sizeof(ih);ih.biWidth=w;ih.biHeight=h;ih.biPlanes=1;ih.biBitCount=32;ih.biSizeImage=(DWORD)w*h*4;
 fwrite(&fh,sizeof(fh),1,f);fwrite(&ih,sizeof(ih),1,f);for(y=h-1;y>=0;y--)fwrite(p+(size_t)y*w,4,(size_t)w,f);fclose(f);bmps++;}
static int ndiff(const DWORD *a,const DWORD *b,int n,int *fx,int *fy,int w) {int i,d=0;*fx=*fy=-1;for(i=0;i<n;i++)if((a[i]&0xFFFFFF)!=(b[i]&0xFFFFFF)){if(!d){*fx=i%w;*fy=i/w;}d++;}return d;}
/* one picture: how 0 the driver (every path on), 2 the reference (every DRV path off, then all back on); the box cleared whole, the same random numbers */
static DWORD *picture(int it,int c,int x,int y,int w,int h,DWORD s,int how) {
 if(how==2)setmask(0);
 clear(x-4,y-4,w+8,h+8);GdiFlush();seedv=s;draw(it,c,x,y);GdiFlush();
 {DWORD *p=grab(x-4,y-4,w+8,h+8);if(how==2)setmask(mask0);return p;}}
static int pictures(int it,int bpp) {
 int c,bad=0;
 for(c=0;c<8;c++){int w,h,n,d,fx,fy;DWORD *a,*r;const int x=21+c*7,y=33+c*5;const DWORD s=seedv;
  extent(it,c,&w,&h);n=(w+8)*(h+8);
  a=picture(it,c,x,y,w,h,s,0);r=picture(it,c,x,y,w,h,s,2);
  d=ndiff(a,r,n,&fx,&fy,w+8);
  if(d){say("   case %d (%dx%d): %d pixels differ from DIBENG (first at %d,%d of the box) WRONG\n",c,w,h,d,fx-4,fy-4);bad++;
   if(bmps<96){save_bmp(items[it].name,c,bpp,"drv",a,w+8,h+8);save_bmp(items[it].name,c,bpp,"ref",r,w+8,h+8);}}
  free(a);free(r);seedv=s+977;}
 return bad;}
static void depth(int bpp) {
 DEVMODE m;int it;memset(&m,0,sizeof(m));m.dmSize=sizeof(m);EnumDisplaySettings(0,ENUM_CURRENT_SETTINGS,&m);
 if((int)m.dmBitsPerPel!=bpp){m.dmBitsPerPel=bpp;m.dmFields=DM_BITSPERPEL;if(ChangeDisplaySettings(&m,CDS_FULLSCREEN)!=DISP_CHANGE_SUCCESSFUL){say("%d bits: the mode could not be set, not run\n",bpp);return;}Sleep(1000);}
 {MSG ms;int i;for(i=0;i<10;i++){while(PeekMessage(&ms,0,0,0,PM_REMOVE))DispatchMessage(&ms);Sleep(20);}}
 say("%d bits:\n",bpp);
 for(it=0;it<NIT;it++){int bad;
  {const DWORD s=seedv;int c;for(c=0;c<8;c++){int w,h;extent(it,c,&w,&h);draw(it,c,21+c*7,33+c*5);}GdiFlush();clear(0,0,520,200);GdiFlush();seedv=s;} /* v1.2: the throwaway drawing (the cold first draw) */
  bad=pictures(it,bpp);if(bad)fails++;
  say("  %s: %s\n",items[it].name,bad?"pictures DIFFER from DIBENG":"every case the same as DIBENG");}
}
LRESULT CALLBACK wp(HWND h,UINT m,WPARAM w,LPARAM l){return DefWindowProc(h,m,w,l);}
int main(void) {
 char path[MAX_PATH],*p;WNDCLASS wc;vxh_dibctl_reply r;int i;
 GetModuleFileName(0,path,MAX_PATH);p=strrchr(path,'\\');if(p)p[1]=0;else path[0]=0;strcpy(dir,path);strcat(path,"VXGDIAB.LOG");logf=fopen(path,"w");
 say("VXGDIAB v1.3 (driver .900L): the hard-coded S225 line fills and S226 2x enlargements against plain DIBENG, at 32, 16 and 8 bits\n");
 memset(&wc,0,sizeof(wc));wc.lpfnWndProc=wp;wc.hInstance=GetModuleHandle(0);wc.lpszClassName="VXGDIAB";wc.hbrBackground=(HBRUSH)GetStockObject(BLACK_BRUSH);RegisterClass(&wc);
 hw=CreateWindowEx(WS_EX_TOPMOST,"VXGDIAB","VXGDIAB",WS_POPUP|WS_VISIBLE,0,0,GetSystemMetrics(SM_CXSCREEN),GetSystemMetrics(SM_CYSCREEN),0,0,wc.hInstance,0);
 sdc=GetDC(hw);
 if(!dibctl(0,&r)||r.build<900){say("the driver does not answer VXH_DIBCTL (build .900 or later needed)\nFAILED\n");if(logf)fclose(logf);return 1;}
 mask0=r.all;setmask(mask0);say("driver build .%lu, path mask %05lX of %05lX\n",(unsigned long)r.build,(unsigned long)r.mask,(unsigned long)r.all);
 depth(32);depth(16);depth(8);
 ChangeDisplaySettings(0,0);Sleep(800);
 setmask(mask0);
 ReleaseDC(hw,sdc);DestroyWindow(hw);
 if(bmps)say("%d BMPs written beside VXGDIAB.LOG\n",bmps);
 say("%s (%d WRONG)\n",fails?"FAILED":"PASSED",fails);if(logf)fclose(logf);return fails?1:0;}
