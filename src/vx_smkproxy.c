/* VXSMKLOG v1.0 (2026-11-25): a stand-in SMACKW32.DLL that records what Jedi Knight does during a cutscene and checks its picture at every frame.
 * VXSMK8 (the game's own Smacker library and a real video through the game's DirectDraw steps, as read from JKDEMO.EXE) passes on the driver, yet
 * the game's cutscenes show wrong blocks: the game does something that code reading did not show. This DLL takes the place of SMACKW32.DLL in the
 * game's folder (the original renamed SMACKRL.DLL beside it) and passes every call to the original. It also:
 *   - logs SmackOpen (file, flags, size, frames), the screen's mode, and every SmackToBuffer whose arguments differ from the call before
 *     (left, top, pitch, height, buffer address, flags);
 *   - opens a second handle on the same file and decodes each frame into its own memory (the reference);
 *   - at SmackDoFrame, BEFORE the game's frame is decoded: compares the game's buffer (the locked surface it named, at the place and pitch it named)
 *     with the reference's previous frame. Anything wrong here was changed between frames (by a copy, a lock, the palette path or another program);
 *   - AFTER the game's frame is decoded: compares the buffer with the reference's new frame;
 *   - logs every frame that is wrong either way (the count, the box of wrong pixels, the first wrong pixel), the frames with a new palette, and a
 *     summary at SmackClose.
 * The log is C:\VXSMKLOG.TXT. Nothing is changed in the game's picture. */
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>

typedef BYTE *(WINAPI *SOPEN)(const char *,DWORD,DWORD);
typedef void (WINAPI *STOBUF)(BYTE *,DWORD,DWORD,DWORD,DWORD,void *,DWORD);
typedef DWORD (WINAPI *SDOFRAME)(BYTE *);
typedef void (WINAPI *SNEXT)(BYTE *);
typedef void (WINAPI *SCLOSE)(BYTE *);
#define SW(s) (*(DWORD *)((s)+4))
#define SH(s) (*(DWORD *)((s)+8))
#define SFRAMES(s) (*(DWORD *)((s)+0x0C))
#define SNEWPAL(s) (*(DWORD *)((s)+0x68))
#define SFRAMENUM(s) (*(DWORD *)((s)+0x374))

static const char *names[40]={0,"_SmackBufferString@8","_SmackBufferOpen@24","_SmackBufferBlit@32","_SmackBufferFocused@4","_SmackBufferNewPalette@12",
 "_SmackBufferClose@4","_SmackBufferSetPalette@4","_SmackBufferClear@8","_SmackSetSystemRes@4","_SmackBufferToBuffer@32","_SmackBufferToBufferTrans@36",
 "_SmackBufferFromScreen@16","_SmackBufferCopyPalette@12","_SmackOpen@12","_SmackSimulate@4","_SmackFrameRate@4","_SmackSoundOnOff@8","_SmackClose@4",
 "_SmackDoFrame@4","_SmackSummary@8","_SmackNextFrame@4","_SmackToScreen@24","_SmackToBuffer@28","_SmackColorTrans@8","_SmackColorRemap@16",
 "_SmackGetTrackData@12","_SmackGoto@8","_SmackToBufferRect@8","_SmackSoundInTrack@8","_SmackVolumePan@16","_SmackSoundCheck@0","_SmackWait@4",
 "_SmackSoundUseMSS@4","_SmackSoundUseDW@12","_donemarker@20","_TimerFunc@20","_SetDirectSoundHWND@4","_SmackSoundUseDirectSound@4","_SmackSoundUseWin@0"};
FARPROC rp[40]; /* the original's entry points, by ordinal */
static HMODULE real; static FILE *lf; static CRITICAL_SECTION cs;

static void logline(const char *fmt,...) {
 va_list a; if(!lf) lf=fopen("C:\\VXSMKLOG.TXT","a"); if(!lf) return;
 fprintf(lf,"%8lu ",GetTickCount()); va_start(a,fmt); vfprintf(lf,fmt,a); va_end(a); fflush(lf);
}
static int load(void) {
 int i; char p[MAX_PATH],*e;
 if(real) return 1;
 GetModuleFileNameA(GetModuleHandleA("SMACKW32.DLL"),p,sizeof(p)); e=strrchr(p,'\\'); if(e) strcpy(e+1,"SMACKRL.DLL"); else strcpy(p,"SMACKRL.DLL");
 real=LoadLibraryA(p);
 if(!real) {logline("VXSMKLOG: %s (the original SMACKW32.DLL, renamed) could not be loaded\n",p); return 0;}
 for(i=1;i<40;i++) {rp[i]=GetProcAddress(real,names[i]); if(!rp[i]) logline("VXSMKLOG: %s missing in the original\n",names[i]);}
 return 1;
}

/* one cutscene: the game's handle, the reference handle and the last SmackToBuffer */
static struct {BYTE *g,*r; BYTE *ref; DWORD w,h,left,top,pitch,height,flags; BYTE *buf; DWORD frames,badbefore,badafter,checked,newpals; char file[MAX_PATH];} cur;

static long compare(BYTE *buf,DWORD left,DWORD top,DWORD pitch,BYTE *ref,DWORD w,DWORD h,int *l,int *t,int *r,int *b,DWORD *fx,DWORD *fy,BYTE *fg,BYTE *fr) {
 DWORD x,y; long bad=0;
 if(IsBadReadPtr(buf+(size_t)top*pitch+left,(UINT)((h-1)*pitch+w))) return -1;
 for(y=0;y<h;y++) {
  BYTE *p=buf+(size_t)(top+y)*pitch+left, *q=ref+(size_t)y*w;
  for(x=0;x<w;x++) if(p[x]!=q[x]) {
   if(!bad) {*fx=x; *fy=y; *fg=p[x]; *fr=q[x];}
   bad++; if((int)x<*l) *l=x; if((int)y<*t) *t=y; if((int)x>*r) *r=x; if((int)y>*b) *b=y;
  }
 }
 return bad;
}

BYTE * __stdcall W_SmackOpen(const char *name,DWORD flags,DWORD extra) {
 BYTE *s; HDC dc;
 if(!load()) return NULL;
 s=((SOPEN)rp[14])(name,flags,extra);
 EnterCriticalSection(&cs);
 dc=GetDC(NULL);
 logline("SmackOpen(\"%s\", flags %08lX, %08lX) = %p: %lux%lu, %lu frames; the screen %dx%d at %d bits\n",(name&&!IsBadStringPtrA(name,260))?name:"(not a name)",flags,extra,s,
  s?SW(s):0,s?SH(s):0,s?SFRAMES(s):0,GetDeviceCaps(dc,HORZRES),GetDeviceCaps(dc,VERTRES),GetDeviceCaps(dc,BITSPIXEL));
 ReleaseDC(NULL,dc);
 if(s&&!cur.g&&name&&!IsBadStringPtrA(name,260)) {
  memset(&cur,0,sizeof(cur)); cur.g=s; cur.w=SW(s); cur.h=SH(s); strncpy(cur.file,name,sizeof(cur.file)-1);
  cur.r=((SOPEN)rp[14])(name,0,(DWORD)-1); /* no sound tracks */
  cur.ref=cur.r?(BYTE *)GlobalAlloc(GPTR,(size_t)cur.w*cur.h):NULL;
  if(!cur.r||!cur.ref) {logline("   the reference could not be opened: no checks for this video\n"); if(cur.r) ((SCLOSE)rp[18])(cur.r); cur.r=NULL;}
 }
 LeaveCriticalSection(&cs);
 return s;
}
void __stdcall W_SmackToBuffer(BYTE *s,DWORD left,DWORD top,DWORD pitch,DWORD height,void *buf,DWORD flags) {
 if(s&&s==cur.g) {
  if(left!=cur.left||top!=cur.top||pitch!=cur.pitch||height!=cur.height||(BYTE *)buf!=cur.buf||flags!=cur.flags||!cur.frames)
   logline("SmackToBuffer(frame %lu): left %lu top %lu pitch %lu height %lu buffer %p flags %08lX\n",SFRAMENUM(s),left,top,pitch,height,buf,flags);
  cur.left=left; cur.top=top; cur.pitch=pitch; cur.height=height; cur.buf=(BYTE *)buf; cur.flags=flags;
 }
 ((STOBUF)rp[23])(s,left,top,pitch,height,buf,flags);
}
DWORD __stdcall W_SmackDoFrame(BYTE *s) {
 DWORD rv,fx=0,fy=0; BYTE fg=0,fr=0; long nb=-2,na=-2; int l,t,r,b,l2,t2,r2,b2; DWORD f; int np;
 if(!(s&&s==cur.g&&cur.r&&cur.buf&&cur.pitch)) return ((SDOFRAME)rp[19])(s);
 f=SFRAMENUM(s); np=SNEWPAL(s)?1:0;
 l=cur.w; t=cur.h; r=-1; b=-1;
 if(cur.frames) nb=compare(cur.buf,cur.left,cur.top,cur.pitch,cur.ref,cur.w,cur.h,&l,&t,&r,&b,&fx,&fy,&fg,&fr); /* the previous frame must still be there */
 if(nb>0) {cur.badbefore++; logline("frame %lu%s BEFORE decoding: %ld pixels differ from the previous frame, x %d-%d y %d-%d; first x %lu y %lu: %u in the buffer, %u expected\n",f,np?" (new palette)":"",nb,l,r,t,b,fx,fy,fg,fr);}
 if(nb<0&&nb!=-2) logline("frame %lu: the buffer could not be read\n",f);
 rv=((SDOFRAME)rp[19])(s);
 ((STOBUF)rp[23])(cur.r,0,0,cur.w,cur.h,cur.ref,0); ((SDOFRAME)rp[19])(cur.r);
 l2=cur.w; t2=cur.h; r2=-1; b2=-1;
 na=compare(cur.buf,cur.left,cur.top,cur.pitch,cur.ref,cur.w,cur.h,&l2,&t2,&r2,&b2,&fx,&fy,&fg,&fr);
 if(na>0) {cur.badafter++; logline("frame %lu%s AFTER decoding: %ld pixels differ from the decoded frame, x %d-%d y %d-%d; first x %lu y %lu: %u in the buffer, %u expected\n",f,np?" (new palette)":"",na,l2,r2,t2,b2,fx,fy,fg,fr);}
 if(np) {cur.newpals++; logline("frame %lu: new palette (buffer %p, top %lu)\n",f,cur.buf,cur.top);}
 cur.frames++; cur.checked++;
 return rv;
}
void __stdcall W_SmackNextFrame(BYTE *s) {
 ((SNEXT)rp[21])(s);
 if(s&&s==cur.g&&cur.r) ((SNEXT)rp[21])(cur.r);
}
void __stdcall W_SmackClose(BYTE *s) {
 if(s&&s==cur.g) {
  logline("SmackClose(\"%s\"): %lu frames checked, %lu wrong before decoding, %lu wrong after, %lu with a new palette\n",cur.file,cur.checked,cur.badbefore,cur.badafter,cur.newpals);
  if(cur.r) ((SCLOSE)rp[18])(cur.r); if(cur.ref) GlobalFree(cur.ref);
  memset(&cur,0,sizeof(cur));
 }
 ((SCLOSE)rp[18])(s);
}

/* every other entry: straight to the original */
#define STUB(n) void __declspec(naked) stub##n(void) {_asm {jmp dword ptr rp+4*n}}
STUB(1) STUB(2) STUB(3) STUB(4) STUB(5) STUB(6) STUB(7) STUB(8) STUB(9) STUB(10) STUB(11) STUB(12) STUB(13) STUB(15) STUB(16) STUB(17)
STUB(20) STUB(22) STUB(24) STUB(25) STUB(26) STUB(27) STUB(28) STUB(29) STUB(30) STUB(31) STUB(32) STUB(33) STUB(34) STUB(35) STUB(36) STUB(37) STUB(38) STUB(39)

BOOL WINAPI DllMain(HINSTANCE h,DWORD why,LPVOID r) {
 if(why==DLL_PROCESS_ATTACH) {InitializeCriticalSection(&cs); load(); logline("VXSMKLOG v1.0 loaded\n");}
 if(why==DLL_PROCESS_DETACH) {if(lf) fclose(lf); lf=NULL;}
 return TRUE;
}
