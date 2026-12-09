/* VXGLMEM v1.3 (driver .883): part D, DXT1 textures with every mip level (R10-194). VXGLMEM v1.2 (driver .817: 512 MB of video memory; part R, how far into video memory a texture draws right: textures filling nine tenths
 * of the free memory drawn once, each checked; the ICD's VXGL_TexOffset gives each copy's offset; the highest one drawn right and the lowest
 * drawn wrong are reported; 512x512 textures when more than 200 MB are free). VXGLMEM v1.1 (driver .816: part A must evict no copy used in the same frame). VXGLMEM v1.0 (driver .815, hand-over "OpenGL texture management"): the OpenGL ICD with more textures than video memory holds.
 * Before .815 a copy that found no video memory sent every draw with its texture to Mesa's software rasterizer (Jedi Outcast at
 * r_picmip 0 a slideshow on every board); .815 evicts the least recently used copies to make room and makes them again from Mesa's images.
 * Free video memory is asked of DirectDraw (GetAvailableVidMem, textures), then 256x256 RGBA textures adding up to 2.5 times that are
 * made, each one colour of its own, and drawn as one cell each of a 256x256 window (read back and checked cell by cell):
 *   A  the working set fits: each frame draws a quarter of them, the same quarter for 20 frames, then the next;
 *   B  one frame needs more than video memory: every texture in each of 5 frames.
 * Each part runs in a context of its own; at its end the ICD's log (C:\VXGL.LOG, VXGL_LOG=1 for this run) gives the context's draws in
 * software and the process's evictions. Right: every cell its colour, no draw in software for a texture, evictions above 0 (part A), and in
 * part B evictions of copies used in the same frame above 0. (A single texture larger than all video memory, the one case still drawn in
 * software, is not made: the largest the ICD takes, 2048x2048, is 16 MB.) Log: VXGLMEM.LOG. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <GL/gl.h>
#include <ddraw.h>

#define W 256
#define TSMAX 512
static int TS=256; /* v1.2: 512 with more than 200 MB free */
static FILE *lg;static int wrong;
static void say(const char *f,...) {va_list a;va_start(a,f);vprintf(f,a);va_end(a);if(lg){va_start(a,f);vfprintf(lg,f,a);va_end(a);fflush(lg);}}
static DWORD vidmem_total; /* v1.2 */
static const GUID iid_dd7={0x15e65ec0,0x3b9c,0x11d2,{0xb9,0x2f,0x00,0x60,0x97,0x97,0xea,0x5b}}; /* IID_IDirectDraw7 */
static DWORD free_vidmem(void) {
 HMODULE lib=LoadLibraryA("DDRAW.DLL");HRESULT (WINAPI *create)(GUID *,void **,REFIID,IUnknown *)=0;LPDIRECTDRAW7 dd=0;DDSCAPS2 caps;DWORD tot=0,fr=0;
 if(lib)create=(HRESULT (WINAPI *)(GUID *,void **,REFIID,IUnknown *))GetProcAddress(lib,"DirectDrawCreateEx");
 if(!create||create(0,(void**)&dd,&iid_dd7,0)!=DD_OK){say("DirectDrawCreateEx failed: no free memory reading\n");return 0;}
 memset(&caps,0,sizeof(caps));caps.dwCaps=DDSCAPS_TEXTURE|DDSCAPS_VIDEOMEMORY;
 if(IDirectDraw7_GetAvailableVidMem(dd,&caps,&tot,&fr)!=DD_OK)fr=0;
 say("video memory for textures: %lu KB free of %lu KB\n",fr>>10,tot>>10);vidmem_total=tot;
 IDirectDraw7_Release(dd);return fr;
}
static LRESULT CALLBACK wp(HWND h,UINT m,WPARAM w,LPARAM l) {return DefWindowProcA(h,m,w,l);}
static unsigned long colour(int i) {unsigned long r=(i*37+40)&255,g=(i*91+80)&255,b=(i*53+120)&255;if(r+g+b<120)r^=0x80;return r|(g<<8)|(b<<16);}
static unsigned char texbuf[TSMAX*TSMAX*4],px[W*W*4];
/* v1.3 (driver .883, R10-194): part D, DXT1 textures with every mip level down to 1x1 (one colour each, NEAREST_MIPMAP_NEAREST), every
 * texture every frame: the eviction's request counts a DXT level as whole 4x4 blocks with the 32-byte minimum row (.882 counted 1 byte for a
 * 1x1 level, 18 for 6x6). Judged as part B. The colour as R5G6B5 (the cells checked within 24 a component, as before) */
static int dxt; /* part D: the textures DXT1 */
typedef void (APIENTRY *ctex_fn)(GLenum,GLint,GLenum,GLsizei,GLsizei,GLint,GLsizei,const void*);static ctex_fn ctex;
static unsigned long dxt_bytes(int s) {unsigned long b=0;for(;;){unsigned long n=(unsigned long)((s+3)/4);b+=n*n*8;if(s==1)break;s/=2;}return b;}
static void dxt_upload(unsigned long c) {
 const unsigned short v=(unsigned short)((((c&255)>>3)<<11)|((((c>>8)&255)>>2)<<5)|(((c>>16)&255)>>3));int s=TS,l=0;unsigned long k,n;
 for(;;){n=(unsigned long)((s+3)/4)*(unsigned long)((s+3)/4);for(k=0;k<n;k++){unsigned char *b=texbuf+k*8;b[0]=b[2]=(unsigned char)v;b[1]=b[3]=(unsigned char)(v>>8);b[4]=b[5]=b[6]=b[7]=0;}
  ctex(GL_TEXTURE_2D,l,0x83F0,s,s,0,(GLsizei)(n*8),texbuf);if(s==1)break;s/=2;l++;}}
/* the ICD's log lines for the context just deleted: its software draws for textures, and the process's eviction counters */
static int log_lines; /* the log's lines read before: a part looks at the lines its own context wrote */
static void log_read(int from,unsigned long *sw_tex,unsigned long *ev,unsigned long *thrash,unsigned long *still) {
 FILE *f=fopen("C:\\VXGL.LOG","r");char ln[1000];int k=0;*sw_tex=0;
 if(!f){say("   (no C:\\VXGL.LOG)\n");return;}
 while(fgets(ln,sizeof(ln),f)){char *p;if(k++<from)continue;
  if((p=strstr(ln,"draws in software by reason: "))!=0){char *t=strstr(p,"texture ");*sw_tex=t&&(t==p+29||t[-2]==',')?strtoul(t+8,0,10):0;}
  if((p=strstr(ln,"texture memory (.815"))!=0){char *q=strstr(p,"): ");unsigned long kb=0,sp=0,made=0,again=0;
   if(q)sscanf(q+3,"%lu copies evicted (%lu KB; %lu of them used this frame), %lu ring spares given back; %lu allocations made after evicting, %lu evicted textures made again; %lu still",ev,&kb,thrash,&sp,&made,&again,still);}}
 fclose(f);log_lines=k;
}
static int part(HWND wnd,int n,const char *what,int per_frame_all,unsigned long ev0,unsigned long th0) {
 HDC dc=GetDC(wnd);HGLRC rc;const int from=log_lines;GLuint *tx=(GLuint*)malloc(n*sizeof(GLuint));int i,fr,side=1,cell,bad=0,frames=per_frame_all?5:80;unsigned long swt,ev,th,still;DWORD t0;
 while(side*side<n)side++;cell=W/side;if(cell<1)cell=1;
 rc=wglCreateContext(dc);if(!rc||!wglMakeCurrent(dc,rc)){say("%s: no OpenGL context\n",what);wrong++;free(tx);ReleaseDC(wnd,dc);return 0;}
 {PROC si_=wglGetProcAddress("wglSwapIntervalEXT");if(si_)((BOOL (WINAPI*)(int))si_)(0);} /* .883: interval 0 for our own timings (the ICD's default is adaptive now: CRITIQUE_882_RESULTS A5) */
 glViewport(0,0,W,W);glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,W,0,W,-1,1);glMatrixMode(GL_MODELVIEW);glLoadIdentity();
 glDisable(GL_DEPTH_TEST);glDisable(GL_DITHER);glEnable(GL_TEXTURE_2D);glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_REPLACE);
 glGenTextures(n,tx);
 for(i=0;i<n;i++){unsigned long c=colour(i);int k;for(k=0;k<TS*TS;k++){texbuf[k*4]=(unsigned char)c;texbuf[k*4+1]=(unsigned char)(c>>8);texbuf[k*4+2]=(unsigned char)(c>>16);texbuf[k*4+3]=255;}
  glBindTexture(GL_TEXTURE_2D,tx[i]);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,dxt?GL_NEAREST_MIPMAP_NEAREST:GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
  if(dxt)dxt_upload(c);else glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,TS,TS,0,GL_RGBA,GL_UNSIGNED_BYTE,texbuf);}
 t0=GetTickCount();
 for(fr=0;fr<frames;fr++){int q=per_frame_all?-1:fr/20,a=q<0?0:q*n/4,b=q<0?n:(q+1)*n/4;
  glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);
  for(i=a;i<b;i++){int x=(i%side)*cell,y=(i/side)*cell;glBindTexture(GL_TEXTURE_2D,tx[i]);
   glBegin(GL_QUADS);glTexCoord2f(0,0);glVertex2i(x,y);glTexCoord2f(1,0);glVertex2i(x+cell,y);glTexCoord2f(1,1);glVertex2i(x+cell,y+cell);glTexCoord2f(0,1);glVertex2i(x,y+cell);glEnd();}
  glFinish();glReadBuffer(GL_BACK);glReadPixels(0,0,W,W,GL_RGBA,GL_UNSIGNED_BYTE,px);
  for(i=a;i<b;i++){int x=(i%side)*cell+cell/2,y=(i/side)*cell+cell/2;const unsigned char *p=px+(y*W+x)*4;unsigned long c=colour(i);
   int dr=p[0]-(int)(c&255),dg=p[1]-(int)((c>>8)&255),db=p[2]-(int)((c>>16)&255);
   if(dr>24||dr<-24||dg>24||dg<-24||db>24||db<-24){if(bad++<8)say("   frame %d, texture %d: %02X%02X%02X, want %06lX WRONG\n",fr,i,p[0],p[1],p[2],c);}}
  SwapBuffers(dc);}
 say("%s: %d textures (%lu KB), %d frames in %.1f s; %d cells wrong\n",what,n,dxt?(unsigned long)n*dxt_bytes(TS)/1024:(unsigned long)n*(TS*TS*4/1024),frames,(GetTickCount()-t0)/1000.0,bad);
 glDeleteTextures(n,tx);wglMakeCurrent(0,0);wglDeleteContext(rc);ReleaseDC(wnd,dc);free(tx);
 ev=ev0;th=th0;still=0;log_read(from,&swt,&ev,&th,&still);
 say("   the ICD: draws in software for a texture %lu; copies evicted %lu (of them used in the same frame %lu); allocations still failed %lu\n",swt,ev-ev0,th-th0,still);
 if(bad){wrong++;say("   WRONG: cells drawn wrong\n");}
 if(swt){wrong++;say("   WRONG: draws in software for want of a texture copy\n");}
 if(ev==ev0){wrong++;say("   WRONG: nothing evicted (more textures than video memory)\n");}
 if(per_frame_all&&th==th0){wrong++;say("   WRONG: no eviction of a copy used in the same frame\n");}
 if(!per_frame_all&&th!=th0){wrong++;say("   WRONG: copies used in the same frame evicted while the working set fits (v1.1)\n");}
 return 1;
}
/* v1.2: part R. Right: every cell its colour (the highest offset drawn right then near the top of video memory) */
typedef DWORD (__stdcall *texoff_fn)(DWORD,DWORD);
static void reach(HWND wnd,DWORD fr,DWORD total) {
 HDC dc=GetDC(wnd);HGLRC rc;int n=(int)((fr/(DWORD)(TS*TS*4))*9/10),i,side=1,cell,bad=0;GLuint *tx;DWORD hi_ok=0,lo_bad=0xFFFFFFFFUL,got=0;
 texoff_fn to=(texoff_fn)GetProcAddress(GetModuleHandleA("VXGL.DLL"),"VXGL_TexOffset");
 if(n<1)n=1;tx=(GLuint*)malloc(n*sizeof(GLuint));while(side*side<n)side++;cell=W/side;if(cell<1)cell=1;
 rc=wglCreateContext(dc);if(!rc||!wglMakeCurrent(dc,rc)){say("R: no OpenGL context\n");wrong++;free(tx);ReleaseDC(wnd,dc);return;}
 {PROC si_=wglGetProcAddress("wglSwapIntervalEXT");if(si_)((BOOL (WINAPI*)(int))si_)(0);} /* .883: interval 0 for our own timings (the ICD's default is adaptive now: CRITIQUE_882_RESULTS A5) */
 glViewport(0,0,W,W);glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,W,0,W,-1,1);glMatrixMode(GL_MODELVIEW);glLoadIdentity();
 glDisable(GL_DEPTH_TEST);glDisable(GL_DITHER);glEnable(GL_TEXTURE_2D);glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_REPLACE);
 glGenTextures(n,tx);
 for(i=0;i<n;i++){unsigned long c=colour(i);int k;for(k=0;k<TS*TS;k++){texbuf[k*4]=(unsigned char)c;texbuf[k*4+1]=(unsigned char)(c>>8);texbuf[k*4+2]=(unsigned char)(c>>16);texbuf[k*4+3]=255;}
  glBindTexture(GL_TEXTURE_2D,tx[i]);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
  glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,TS,TS,0,GL_RGBA,GL_UNSIGNED_BYTE,texbuf);}
 glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);
 for(i=0;i<n;i++){int x=(i%side)*cell,y=(i/side)*cell;glBindTexture(GL_TEXTURE_2D,tx[i]);
  glBegin(GL_QUADS);glTexCoord2f(0,0);glVertex2i(x,y);glTexCoord2f(1,0);glVertex2i(x+cell,y);glTexCoord2f(1,1);glVertex2i(x+cell,y+cell);glTexCoord2f(0,1);glVertex2i(x,y+cell);glEnd();}
 glFinish();glReadBuffer(GL_BACK);glReadPixels(0,0,W,W,GL_RGBA,GL_UNSIGNED_BYTE,px);
 for(i=0;i<n;i++){int x=(i%side)*cell+cell/2,y=(i/side)*cell+cell/2;const unsigned char *p=px+(y*W+x)*4;unsigned long c=colour(i);DWORD off=0;
  int dr=p[0]-(int)(c&255),dg=p[1]-(int)((c>>8)&255),db=p[2]-(int)((c>>16)&255),ok=!(dr>24||dr<-24||dg>24||dg<-24||db>24||db<-24);
  if(to){glBindTexture(GL_TEXTURE_2D,tx[i]);off=to(tx[i],0);}
  if(off){got++;off--;if(ok){if(off>hi_ok)hi_ok=off;}else if(off<lo_bad)lo_bad=off;}
  if(!ok){bad++;if(bad<=8)say("   texture %d (offset %08lX): %02X%02X%02X, want %06lX WRONG\n",i,off,p[0],p[1],p[2],c);}}
 SwapBuffers(dc);
 say("R: %d textures %dx%d (%lu KB) drawn once; %d cells wrong; %lu offsets from the ICD%s\n",n,TS,TS,(unsigned long)n*(TS*TS*4/1024),bad,got,to?"":" (VXGL_TexOffset missing: an older VXGL.DLL)");
 say("   video memory %lu MB; the highest texture offset drawn right %08lX (%lu MB)",total>>20,hi_ok,(hi_ok+(DWORD)(TS*TS*4))>>20);
 if(lo_bad!=0xFFFFFFFFUL)say("; the lowest drawn wrong %08lX (%lu MB)",lo_bad,lo_bad>>20);
 say("\n");
 if(bad){wrong++;say("   WRONG: textures in video memory drawn wrong\n");}
 if(!to||!got){wrong++;say("   WRONG: no texture offsets\n");}
 glDeleteTextures(n,tx);wglMakeCurrent(0,0);wglDeleteContext(rc);ReleaseDC(wnd,dc);free(tx);
}
int main(void) {
 WNDCLASSA wc;HWND wnd;PIXELFORMATDESCRIPTOR pfd;HDC dc;int pf,n;DWORD fr;unsigned long ev=0,th=0,sw,st;
 SetEnvironmentVariableA("VXGL_LOG","1");DeleteFileA("C:\\VXGL.LOG");
 lg=fopen("VXGLMEM.LOG","w");
 say("VXGLMEM v1.3 (driver .883): part D, DXT1 with mip levels; v1.2 (driver .817): how far into video memory a texture draws right; OpenGL textures adding up to 2.5 times the free video memory\n");
 memset(&wc,0,sizeof(wc));wc.lpfnWndProc=wp;wc.hInstance=GetModuleHandleA(0);wc.lpszClassName="VXGLMEM";wc.hCursor=LoadCursorA(0,IDC_ARROW);RegisterClassA(&wc);
 wnd=CreateWindowA("VXGLMEM","VXGLMEM",WS_POPUP|WS_VISIBLE,40,40,W,W,0,0,wc.hInstance,0);
 dc=GetDC(wnd);memset(&pfd,0,sizeof(pfd));pfd.nSize=sizeof(pfd);pfd.nVersion=1;pfd.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;pfd.iPixelType=PFD_TYPE_RGBA;pfd.cColorBits=32;
 pf=ChoosePixelFormat(dc,&pfd);if(!pf||!SetPixelFormat(dc,pf,&pfd)){say("no pixel format\n");return 1;}
 DescribePixelFormat(dc,pf,sizeof(pfd),&pfd);say("pixel format %d%s\n",pf,(pfd.dwFlags&PFD_GENERIC_FORMAT)?" (Microsoft's software OpenGL: the ICD is not in use) WRONG":"");if(pfd.dwFlags&PFD_GENERIC_FORMAT)wrong++;
 ReleaseDC(wnd,dc);
 {HDC d2=GetDC(wnd);HGLRC r=wglCreateContext(d2);if(r&&wglMakeCurrent(d2,r)){glClear(GL_COLOR_BUFFER_BIT);SwapBuffers(d2);wglMakeCurrent(0,0);}if(r)wglDeleteContext(r);ReleaseDC(wnd,d2);} /* the window's buffers made first */
 fr=free_vidmem();if(!fr){say("WRONG: no free video memory reading\n");return 1;}
 if(fr>200UL*1024UL*1024UL)TS=512; /* v1.2: fewer, larger textures for 256 and 512 MB (the ICD holds 4,096 textures) */
 say("textures %dx%d RGBA (%d KB each)\n",TS,TS,TS*TS*4/1024);
 reach(wnd,fr,vidmem_total);
 n=(int)((fr/(TS*TS*4UL))*5/2)+1;if(n>4000)n=4000;
 log_read(0,&sw,&ev,&th,&st);
 part(wnd,n,"A: a quarter a frame (the working set fits)",0,ev,th);
 {unsigned long e2=ev,t2=th;log_read(0,&sw,&e2,&t2,&st);ev=e2;th=t2;}
 part(wnd,n,"B: every texture every frame (more than video memory in one frame)",1,ev,th);
 {HDC d2=GetDC(wnd);HGLRC r=wglCreateContext(d2);const char *x=0;if(r&&wglMakeCurrent(d2,r)){x=(const char*)glGetString(GL_EXTENSIONS);ctex=(ctex_fn)wglGetProcAddress("glCompressedTexImage2DARB");
  if(!x||!strstr(x,"GL_EXT_texture_compression_s3tc"))ctex=0;wglMakeCurrent(0,0);}if(r)wglDeleteContext(r);ReleaseDC(wnd,d2);} /* (the address is the same in every context of the ICD) */
 if(!ctex){say("D: WRONG: no GL_EXT_texture_compression_s3tc / glCompressedTexImage2DARB\n");wrong++;}
 else {unsigned long e2=ev,t2=th;log_read(0,&sw,&e2,&t2,&st);ev=e2;th=t2;dxt=1;
  while(TS<TSMAX&&(unsigned long)4000*dxt_bytes(TS)<fr/2*5)TS*=2; /* review of .883: the 4,000 textures must still hold 2.5 times the free memory */
  n=(int)((fr/dxt_bytes(TS))*5/2)+1;if(n>4000)n=4000;say("D: DXT1 %dx%d with every level (%lu bytes each)\n",TS,TS,dxt_bytes(TS));
  part(wnd,n,"D: DXT1 with mip levels, every texture every frame (v1.3, .883 R10-194)",1,ev,th);dxt=0;}
 say("%s\n",wrong?"VXGLMEM: WRONG (see above)":"VXGLMEM: right (no texture drawn in software, every cell its colour)");
 DestroyWindow(wnd);if(lg)fclose(lg);
 return wrong;
}
