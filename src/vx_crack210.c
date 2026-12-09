/* VXCRACK v2.10: NORB reads nothing back; RBFINISH calls glFinish after each readback.
 * VXCRACK v2.9: WGLSWAP swaps through opengl32's wglSwapBuffers (as Quake 2), not GDI32's SwapBuffers; WATCH also lists the
 *  program's threads and the modules loaded or gone each second.
 * VXCRACK v2.8B: WATCH reads the stuck call's stack without stopping the thread (the stack below each swap zeroed first); the
 *  registers only in the last dump (stopping the thread stuck v2.8's watch).
 * VXCRACK v2.8: WATCH: a thread of this program records the drawing thread's registers and stack when the breadcrumb stops (WATCH.TXT).
 * VXCRACK v2.7: CRUMB writes each drawing step (frame, strip, draw, readback, swap, and their ends) to shared memory for VXHANG.
 * VXCRACK v2.6: GETMSG (one GetMessage once the window is up: ends Windows' starting cursor), HIDECUR (cursor hidden at
 *  once), TIMER1 (timeBeginPeriod(1)): what Quake 2 does and VXCRACK did not; with -DW=800 -DH=600 another size.
 * VXCRACK v2.5W: the same program built without a console (VX_GUI, -l=nt_win), so Windows 98 runs no DOS VM beside it.
 * VXCRACK v2.5: PRESTART=n, PREMODE=n, IDLE=n wait n seconds without drawing before the mode change, after it (before the
 *  ICD loads), and after the GL setup (before the first variant); a committed line each second.
 * VXCRACK v2.4: SLOW=ms sleeps after each SwapBuffers; RECTX=n makes a new GL context every n seconds (with SECS); with SECS a
 *  committed line each second (time and frames).
 * VXCRACK v2.3E: SECS=n draws each OpenGL variant for n seconds, its 40 frames over and over (the frame count logged).
 * VXCRACK v2.3D: CALLS=F logs the draws, readbacks and swaps but not each strip (far less slowing than CALLS).
 * VXCRACK v2.3C: the x87 word logged after each OpenGL setup step (mode, pixel format, context, current); CALLS frame numbers fixed.
 * VXCRACK v2.3B: P9C (P9 with culling on) and P9U (P9 flat but one colour) when named with ONLY=.
 * VXCRACK v2.3: MESH=24|53 rebuilds every mesh at that x87 precision before OpenGL (the floor's vertices dumped in hex to
 * MESHnn.TXT); CALLS writes a line to VXCALLS.TXT, on the disk, before every OpenGL draw (each strip), readback and swap.
 * VXCRACK v2.2: logs the x87 control word at each section; FPU=24 or FPU=53 sets its precision before OpenGL.
 * VXCRACK v2.1B: ONLY=list runs only the variants named (the rest as v2.1).
 * VXCRACK v2.1: VXCRACK v1.8's checks, every one, without the machinery added while the lockups were chased (the FPU check
 * threads, the vector-table read, the clock comparison, the Resource Meter and the separate DirectDraw object for video memory, the
 * shuffled order and its job queue, the display-list step stage and REPEAT, the per-step log lines). From v2.0: the back buffer is
 * read only every RB-th frame (8 by default, and the last frame); a lost device (another program took the screen) is named and ends
 * its section; every Direct3D section gets a new window; Direct3D 8 presents with DISCARD; Esc and Alt+F4 stop the run; the summary
 * says when not everything was checked. The fixed order: per depth (16, then 32) D3D7 HAL, D3D7 T&L HAL, D3D8 software, D3D8
 * hardware, OpenGL, GDI. Usage: VXCRACK21 [7] [8] [G] [W] [16] [32] [N] [D] [BASE] [RB=n]. Output VXCRACK21.TXT, VXC_*.BMP, VXCRK21.BAS.
 *
 * The history of v1.x follows.
 *
 * VXCRACK v1.6: cracks between triangles that share an edge (the sky-coloured dots in Jedi Outcast, the white dots in GTA3), through
 * every way a game can draw, in one run. Runs unchanged on Windows XP (VIA's driver) and Windows 98 (ours).
 *
 * v1.0 (pre-transformed vertices, no depth) was clean on both. v1.2 adds what games do: untransformed vertices through the T&L, a
 * perspective camera moving by fractions of a pixel, depth buffers, clipping at the screen edges and the near and far planes, a second
 * pass with depth EQUAL (Quake III's layers), lighting, fog, two textures, vertex buffers, strips, display lists, compiled arrays; through
 * Direct3D 7 (HAL and T&L HAL devices), Direct3D 8 (software and hardware vertex processing: GTA3's interface) and OpenGL (Jedi
 * Outcast's), each full screen at 640x480 in 16 and 32 bits.
 *
 * Every mesh is watertight (shared edges, shared vertices, no T-junctions; checked by an exact reference rasterizer on the host), drawn
 * over a magenta clear. Inside the mesh (2 pixels in from its outline, and from the near and far planes) no pixel may stay magenta
 * ("holes"); with two passes no pixel may keep the first pass's yellow ("second pass missing": depth EQUAL failed).
 *
 * v1.3 adds what levels are made of: floors cut into tiles, each tile its own draw with its own copy of the edge vertices (the same
 * positions bit for bit), its neighbours drawn with another texture, state, vertex format or path; GTA3's dynamic vertex buffers
 * (DISCARD and NOOVERWRITE locks, a base vertex for each draw) and a buffer a tile; Quake III's surfaces one after another with their
 * layers, light passes, alpha test, polygon-offset decals and depth-range changes; and a texture seam check (green that only wrong
 * texture coordinates can reach). A second pass that replaces must leave the second pass's own colour everywhere inside the mesh.
 *
 * v1.4 checks what a triangle carries, not only that it covers: flat shading with a different colour at every vertex (the colour
 * must be the provoking vertex's: Direct3D's first, OpenGL's last), through every path, on meshes that cross the clipping band; a
 * textured floor reaching past the band (through the T&L, and projected here and sent pre-transformed with true perspective), where
 * every pixel must show the texture cell its position on the floor names (wrong interpolation at a cut moves the cells); and an
 * untextured first pass followed by a textured EQUAL pass. These lines say "wrong colour" instead of "second pass missing".
 *
 * v1.5 takes in VXDEFECT v1.0's checks, made stronger on VXCRACK's meshes and moving camera:
 *  O  additive coverage: the mesh in grey 64 with ONE + ONE blending and no depth test on black. Inside the mesh every pixel must be 64:
 *     0 is a hole, 128 a pixel drawn twice (an edge both triangles drew, or pieces of a clipped triangle that overlap), which the
 *     magenta checks cannot see. Floors, big floor, slivers, past the band, strips, and screen meshes moving by sub-pixel steps.
 *  W  a viewport (or OpenGL scissor) 51 pixels in from every edge, the big and wide floors drawn through it: nothing may change outside
 *     it (a triangle the guard band accepted must still be cut at the viewport). Untransformed vertices only: what Direct3D expects of
 *     pre-transformed ones outside the viewport is not something a test can assume.
 *  V1 textures 1:1 with linear filtering: a 1-texel checker with a red 1-texel border, every pixel at its own texel's centre, so any
 *     half-texel or rounding shift turns pixels grey or red (six positions on the screen).
 *  V2 state leak: fog, blending and a texture switched on for one quad, then off for the next, in one scene: the second must be its
 *     vertex colour.  V3, V4 (Direct3D 7 and 8): dynamic vertex buffers, DISCARD on every lock, and NOOVERWRITE with DISCARD when full:
 *     64 quads, each must keep its own colour.
 *  GD GDI on the screen against Microsoft's DIB engine (the same drawing in a DIB section of the screen's format): tiles, polygons, a
 *     clip region, a gradient, and the gradient copied onto itself in four directions. The pictures must be identical.
 * v1.5B: a pixel that is covered but a little off the expected colour (dithering, another card's colour precision) is logged as a
 * colour difference (lines marked ~), apart from the geometry results, and is not counted as a problem.
 * v1.6 (the VX900 run of v1.5): the sliver floor's additive check (O5) counts holes only. Its columns are a tenth of a pixel wide, and
 * any card that snaps vertices to its sub-pixel grid folds some of them over a neighbour (host model at 1/16 pixel: 94 pixels in 37
 * frames; the board: 85-92 in 36). Each bad variant's line gives its first bad frame (for a host repro), and the BMPs are kept apart a
 * section (6 each, a variant's once: not again at the other depth), so the OpenGL ones are no longer crowded out by Direct3D's.
 * And a picture checksum a variant (all its frames), kept in VXCRK21.BAS (v2.1: over the frames read, with the RB it was made with): a run lists every variant whose picture changed since the
 * baseline (a speed build should change none). The first run writes the file; VXCRACK BASE writes it again.
 *
 * v1.8E: Esc stops the run after the variant in hand (the log and the summary are written; the baseline is not).
 * v1.8D: the vector table watch off: Windows 98 does not let a Windows program read the first 4 KB (VXIVT v1.0 faulted reading
 *   address 0; v1.8C would have at its start). The clock check and REPEAT stay.
 * v1.8C (the VX855 under v1.8: a fatal exception 06 at 0000:00000017, real-mode code running in the interrupt vector table, so
 *   something wrote into the first 1 KB of memory; and a stalled run woke up while the caps lock key was pressed):
 * - the interrupt vector table watched: the first 1 KB copied at the start (Windows 98 lets a program read it) and compared after
 *   every variant, step and 50 repeated frames; a change names the variant just run and each vector changed (old and new address).
 * - the clock against the processor: Windows' tick count and the processor's cycle counter (calibrated at the start) side by side on
 *   every resource line and repeat line; the clock falling behind means timer interrupts are not arriving.
 * - REPEAT: only the repeated scene, 16 bits, RF=n frames (20000 by default): a textured floor from one display list and a second
 *   depth-EQUAL pass over it (a game's lightmap pass), the same camera every frame, timed in blocks of 50; nothing else runs.
 * v1.8B (v1.8 never swapped in its OpenGL variants: the step macro took the else of "no SwapBuffers"; and its FPU check timed out
 *   after every variant from H4 on, each leaving a thread behind, and the board grew slower until it locked):
 * - the step macro fixed (if(!steps);else ...): the OpenGL variants swap again.
 * - the FPU check: one at a time. A check that has not finished is not followed by another (no threads piling up); its stage is named
 *   (0 not started: stuck starting the thread; 1 started: stuck at its first FPU instruction; 2 past FNOP/SMSW: in the x87 steps;
 *   3 done: stuck ending the thread). NOFPU: no checks.
 * - RF: the same frame (the P10 floor, one display list, swapped) drawn RF=n times (600 by default) before the display lists, with
 *   the time of each 50 frames (drawing to glFinish, and the swap: shortest, average, longest): a frame that gets slower and slower.
 * v1.8 (v1.7B: P10 alone passed; the VX855 then stopped in H4 after frame 4's SwapBuffers, the mouse still moving until Windows' own
 *   Close Program box froze too: the program stuck inside the driver, holding what the rest of Windows then waited for):
 * - every step line carries the milliseconds since the program started: a lockup after a time or after an amount of work.
 * - the steps at the start of each frame apart: the messages, the state reset, the camera, the clear.
 * - before the display lists: 200 frames of only a clear and SwapBuffers (does the swap alone stop it?), and after the grid the H4
 *   floor 40 frames without any SwapBuffers (does drawing alone?).
 * - the grid of v1.7B was never drawn (put behind the near plane: every triangle clipped, the screen left magenta, "holes" on every
 *   size): it is now drawn in the middle of the depth range.
 * v1.7B (v1.7 froze the VX855 at its second variant, GL16 P10, the floor as one display list; memory and video memory flat):
 * - before each OpenGL section's variants: the display lists step by step. A grid as one list at 8x8, 16x16, 32x32 and 64x64 squares
 *   (128 to 8,192 triangles), then P10, H4 and H12 (the variants with a display list), every step written and committed before it
 *   runs (the list started, every 1,024 vertices put in it, ended; each frame drawn, finished, read back, shown). The last line after a
 *   lockup is the step it locked in. Nothing touches OpenGL before this, and the video memory reading starts after it. NOSTEP: none.
 * - NV: no video memory reading (no DirectDraw object of this program's own beside the tests').
 * - from an outside review of v1.5B: the OpenGL context deleted when it cannot be made current; DDRAW.DLL and D3D8.DLL loaded once and
 *   freed at the end (they were loaded again by every section); the depth buffer detached before it is released; the textures unbound
 *   before Direct3D 8's are released; the 64 tile lists no longer built for the Quake III variants (they never draw them); the masks
 *   freed and the log closed on every way out.
 * v1.7 (the VX855 froze in the D3D8 software 16-bit section, its log lost; the VX900 was left with every new program's FPU emulated):
 * - the order: the sections and the variants in each are run in a pseudo-random order, seeded from the clock (the seed is logged;
 *   S=xxxxxxxx runs that order again). By default the suspects go first: OpenGL at 16 bits (the VX855's CRACK.BAT run on .818 froze
 *   in the G section, its log lost), then Direct3D 8 software vertex processing at 16 bits with its variants from T10 to the end of its
 *   v1.4 checks first, in their old order (where the VX855 froze before); then the rest shuffled. R: no suspects first; O: the old
 *   fixed order.
 * - a line before every variant: the time, free memory, swap file and address space, Windows' free GDI and USER resources, and free
 *   video memory, so a leak shows as a trend and a freeze leaves the variant it was in.
 * - the processor's FPU checked on a new thread after every variant (FNOP then SMSW: TS or EM still set after the FNOP, or x87 a
 *   hundred times too slow, is emulation). The first variant after which it is emulated is named and the run stops (K keeps going).
 * - every log line is committed to the disk (FlushFileBuffers): a hard lockup keeps the log.
 *
 * Output: VXCRACK.TXT (written and committed as it goes: a crash or a lockup still leaves what ran), and a BMP of the first bad frame of
 * each bad variant. (v1.x options; v2.1's are at the top: N only the v1.4 checks, D only the v1.5 checks, W GDI, RB=n the read-back step.) */
#define COBJMACROS
#define INITGUID
#define DIRECTDRAW_VERSION 0x0700
#define DIRECT3D_VERSION 0x0700
#include <windows.h>
#include <ddraw.h>
#include <d3d.h>
#include <GL/gl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <math.h>
#include <io.h>
#include <float.h>
#include <mmsystem.h>

static const GUID iid_dd7={0x15E65EC0UL,0x3B9C,0x11D2,{0xB9,0x2F,0,0x60,0x97,0x97,0xEA,0x5B}};
#ifndef W /* v2.5R: -DW=800 -DH=600 builds the same test at another size */
#define W 640
#endif
#ifndef H
#define H 480
#endif
#define FRAMES 40
#define MAXL 64
#define MAXV ((MAXL+1)*(MAXL+1))
#define MAXT (MAXL*MAXL*2)
typedef unsigned long U32;
static FILE *logf;static HWND wnd;static int bpp_now;static const char *api_now="";
static int n_var,n_holes,n_miss,n_seam,n_bad,n_bmp,n_skip,n_wrong,n_twice,n_leak,n_other,n_col;
static int only_new,cur_new; /* N (1): only the v1.4 checks, D (2): only the v1.5 ones; cur_new is set around them */
static int g_stop,g_lost,g_away,rb_every=8,n_lost,full_run; /* v2.1: g_stop Esc / Alt+F4; g_lost the device lost in this section */
static void res_say(const char *code);static void lost_check(void);
static HMODULE h_ddraw,h_d3d8;
static HMODULE mod_ddraw(void){if(!h_ddraw)h_ddraw=LoadLibraryA("DDRAW.DLL");return h_ddraw;}
static HMODULE mod_d3d8(void){if(!h_d3d8)h_d3d8=LoadLibraryA("d3d8.dll");return h_d3d8;}
#define SKIP_OLD0() do{if(g_stop||g_lost)return;if(only_new&&cur_new!=only_new)return;}while(0)
static void say(const char *f,...);
static int fpu_force; /* v2.2: FPU=24 or FPU=53 sets the x87 precision before each OpenGL section */
static void fpu_say(const char *when){unsigned w=_control87(0,0)&0xFFFF;unsigned pc=(w>>8)&3;
 say("  x87 control word %04X %s: precision %s\n",w,when,pc==0?"24 bits (single)":pc==2?"53 bits (double)":pc==3?"64 bits (extended)":"reserved");}
static int g_secs; /* v2.3E: SECS=n: each OpenGL variant drawn for n seconds (its 40 frames over and over) */
static BOOL (WINAPI *g_wglswap)(HDC);static int g_usewgl; /* v2.9: WGLSWAP: opengl32's wglSwapBuffers called directly (as Quake 2 does), not GDI32's SwapBuffers */
static int g_slow,g_rectx,g_prestart,g_premode,g_idle,g_getmsg,g_hidecur,g_timer1; /* v2.6: GETMSG, HIDECUR, TIMER1 (what Quake 2 does that VXCRACK did not) */ /* v2.5: PRESTART=n, PREMODE=n, IDLE=n: seconds waited (no drawing) before the mode change, after it, after the GL setup */ /* v2.4: SLOW=ms: a Sleep after each SwapBuffers; RECTX=n: the GL context closed and made again every n seconds (with SECS) */
static int mesh_force; /* v2.3: MESH=24 or MESH=53: every mesh rebuilt at that x87 precision before the OpenGL section */
static HANDLE hcalls=INVALID_HANDLE_VALUE;static int g_frame,calls_frames; /* v2.3D: CALLS=F: the strips' lines left out */ /* v2.3: CALLS: a line on the disk before each OpenGL draw, swap and readback */
/* v2.7 CRUMB: the last step written to shared memory ("VXCRACK_CRUMB": no disk, a few stores), so a watcher (VXHANG v1.6) can show
 * where the drawing thread stopped while the rest of Windows runs on. Words: 0 'CRMB', 1 sequence, 2 tick, 3 frame, 4 strip (-1 none),
 * 5 thread id, 6-9 the step's name (16 characters) */
static volatile DWORD *crumb;
static void crumb_open(void){HANDLE h=CreateFileMappingA(INVALID_HANDLE_VALUE,0,PAGE_READWRITE,0,64,"VXCRACK_CRUMB");if(h)crumb=(volatile DWORD*)MapViewOfFile(h,FILE_MAP_WRITE,0,0,64);
 if(crumb){crumb[0]=0x424D5243UL;crumb[5]=GetCurrentThreadId();}}
static void crumb_put(const char *what,int strip){int i;char *c;if(!crumb)return;crumb[2]=GetTickCount();crumb[3]=(DWORD)g_frame;crumb[4]=(DWORD)strip;
 c=(char*)(crumb+6);for(i=0;i<15&&what[i];i++)c[i]=what[i];for(;i<16;i++)c[i]=0;crumb[1]++;}
/* v2.8 WATCH: a thread of this program that sees the breadcrumb stop for 3 s, stops the drawing thread for a moment and writes its
 * registers, its stack (every word that falls in a loaded module, with the module and offset) and, for 16-bit code, the code and stack
 * through their selectors' bases, to WATCH.TXT (committed to the disk); again at 10 s and 30 s. The module list is taken when the
 * watch starts (nothing is asked of Windows' tool help while the drawing thread may hold a lock). Read-only: only Suspend/Resume. */
#include <tlhelp32.h>
static HANDLE w_main;static int w_on;static int w_nmod;static struct {DWORD base,size;char name[40];} w_mod[96];
static void w_scan(FILE *f);
/* v2.9: each second the watch lists this program's threads and any module loaded or gone since the last second (a line written and
 * committed before each snapshot: tool help takes the loader lock, so if that lock is held the last line shows when) */
static DWORD w_prev[96];static int w_nprev=-1;static char w_prevname[96][40];
static void w_commit(FILE *f){fflush(f);FlushFileBuffers((HANDLE)_get_osfhandle(fileno(f)));}
static void w_second(DWORD t){FILE *f=fopen("WATCH.TXT","ab");HANDLE h;DWORD me=GetCurrentProcessId();int n=0,i,j;
 if(!f)return;fprintf(f,"%6lu ms: threads:",t);w_commit(f);
 h=CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD,0);
 if(h!=INVALID_HANDLE_VALUE){THREADENTRY32 te;te.dwSize=sizeof(te);if(Thread32First(h,&te))do{if(te.th32OwnerProcessID==me){fprintf(f," %lX",te.th32ThreadID);n++;}te.dwSize=sizeof(te);}while(Thread32Next(h,&te));CloseHandle(h);}
 fprintf(f," (%d); modules:",n);w_commit(f);
 h=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE,0);
 if(h!=INVALID_HANDLE_VALUE){MODULEENTRY32 e;DWORD now[96];char nm[96][40];int k=0;e.dwSize=sizeof(e);
  if(Module32First(h,&e))do{if(k<96){now[k]=(DWORD)e.modBaseAddr;lstrcpynA(nm[k],e.szModule,40);k++;}e.dwSize=sizeof(e);}while(Module32Next(h,&e));CloseHandle(h);
  if(w_nprev>=0){for(i=0;i<k;i++){for(j=0;j<w_nprev&&w_prev[j]!=now[i];j++);if(j==w_nprev)fprintf(f," +%s",nm[i]);}
   for(j=0;j<w_nprev;j++){for(i=0;i<k&&now[i]!=w_prev[j];i++);if(i==k)fprintf(f," -%s",w_prevname[j]);}}
  fprintf(f," (%d)",k);for(i=0;i<k;i++){w_prev[i]=now[i];lstrcpyA(w_prevname[i],nm[i]);}w_nprev=k;}
 fprintf(f,"\r\n");w_commit(f);fclose(f);}
static void w_mods(void){HANDLE ms=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE,0);MODULEENTRY32 e;if(ms==INVALID_HANDLE_VALUE)return;
 e.dwSize=sizeof(e);if(Module32First(ms,&e))do{if(w_nmod<96){w_mod[w_nmod].base=(DWORD)e.modBaseAddr;w_mod[w_nmod].size=e.modBaseSize;lstrcpynA(w_mod[w_nmod].name,e.szModule,40);w_nmod++;}e.dwSize=sizeof(e);}while(Module32Next(ms,&e));CloseHandle(ms);}
static const char *w_where(DWORD a,DWORD *off){int i;for(i=0;i<w_nmod;i++)if(a>=w_mod[i].base&&a-w_mod[i].base<w_mod[i].size){*off=a-w_mod[i].base;return w_mod[i].name;}
 if(a>=0xBFF00000UL){*off=a;return "(system DLL area)";}return 0;}
static DWORD w_selbase(WORD sel,int *big,DWORD *lim){LDT_ENTRY le;*big=0;*lim=0;if(!GetThreadSelectorEntry(w_main,sel,&le))return 0xFFFFFFFFUL;
 *big=le.HighWord.Bits.Default_Big;*lim=(DWORD)le.LimitLow|((DWORD)le.HighWord.Bits.LimitHi<<16);if(le.HighWord.Bits.Granularity)*lim=(*lim<<12)|0xFFF;
 return (DWORD)le.BaseLow|((DWORD)le.HighWord.Bytes.BaseMid<<16)|((DWORD)le.HighWord.Bytes.BaseHi<<24);}
static void w_dump(FILE *f,DWORD stalled){CONTEXT c;int big;DWORD lim,cb,sb,k,off;
 memset(&c,0,sizeof(c));c.ContextFlags=CONTEXT_FULL;
 if(SuspendThread(w_main)==0xFFFFFFFFUL){fprintf(f,"could not stop the drawing thread\r\n");return;}
 if(!GetThreadContext(w_main,&c)){fprintf(f,"no context (error %lu)\r\n",GetLastError());ResumeThread(w_main);return;}
 (void)stalled;
 fprintf(f,"CS %04lX EIP %08lX  SS %04lX ESP %08lX EBP %08lX  EFLAGS %08lX\r\nEAX %08lX EBX %08lX ECX %08lX EDX %08lX ESI %08lX EDI %08lX  DS %04lX ES %04lX FS %04lX GS %04lX\r\n",
  c.SegCs,c.Eip,c.SegSs,c.Esp,c.Ebp,c.EFlags,c.Eax,c.Ebx,c.Ecx,c.Edx,c.Esi,c.Edi,c.SegDs,c.SegEs,c.SegFs,c.SegGs);
 cb=w_selbase((WORD)c.SegCs,&big,&lim);
 if(c.EFlags&0x20000UL){fprintf(f,"V86 mode: code at %04lX:%04lX = linear %08lX\r\n",c.SegCs,c.Eip&0xFFFF,(c.SegCs<<4)+(c.Eip&0xFFFF));}
 else if(cb==0&&big){const char *m=w_where(c.Eip,&off);fprintf(f,"flat 32-bit code: EIP in %s+%lX\r\n",m?m:"(no module)",off);
  fprintf(f,"stack words that point into modules (offset from ESP: value module+offset):\r\n");
  for(k=0;k<1024;k++){DWORD *p=(DWORD*)(c.Esp+k*4),v;if(IsBadReadPtr(p,4))break;v=*p;m=w_where(v,&off);if(m)fprintf(f,"  +%03lX: %08lX %s+%lX\r\n",k*4,v,m,off);}}
 else{fprintf(f,"16-bit code: CS base %08lX limit %lX (big %d)\r\n",cb,lim,big);
  if(cb!=0xFFFFFFFFUL&&!IsBadReadPtr((void*)(cb+(c.Eip&0xFFFF)),16)){const BYTE *b=(const BYTE*)(cb+(c.Eip&0xFFFF));fprintf(f,"code bytes at CS:IP:");for(k=0;k<16;k++)fprintf(f," %02X",b[k]);fprintf(f,"\r\n");}
  sb=w_selbase((WORD)c.SegSs,&big,&lim);fprintf(f,"SS base %08lX limit %lX (big %d); the 16-bit stack, words from SS:SP (far return addresses read as offset, selector):\r\n",sb,lim,big);
  if(sb!=0xFFFFFFFFUL)for(k=0;k<96;k++){WORD *p=(WORD*)(sb+((c.Esp&0xFFFF)+k*2));if(IsBadReadPtr(p,2))break;fprintf(f,"%s%04X",(k&15)?" ":"\r\n  ",*p);}
  fprintf(f,"\r\n");}
 ResumeThread(w_main);
}
static DWORD WINAPI w_thread(LPVOID u){DWORD seq=0,since=GetTickCount(),done=0;static const DWORD at[3]={3000,10000,30000};(void)u;
 w_mods();
 {FILE *f=fopen("WATCH.TXT","wb");if(f){int i;fprintf(f,"VXCRACK v2.10 WATCH: modules of this program (base size name)\r\n");for(i=0;i<w_nmod;i++)fprintf(f,"  %08lX %08lX %s\r\n",w_mod[i].base,w_mod[i].size,w_mod[i].name);
  fflush(f);FlushFileBuffers((HANDLE)_get_osfhandle(fileno(f)));fclose(f);}}
 {DWORD t0=GetTickCount(),ts=0;
 for(;;){Sleep(250);if(GetTickCount()-t0>=ts+1000){ts=GetTickCount()-t0;w_second(ts);}if(!crumb)continue;
  if(crumb[1]!=seq){seq=crumb[1];since=GetTickCount();done=0;continue;}
  if(done<3&&GetTickCount()-since>=at[done]){FILE *f=fopen("WATCH.TXT","ab");
   if(f){char nm[17];memcpy(nm,(const void*)(crumb+6),16);nm[16]=0;fprintf(f,"\r\n== the breadcrumb '%s' (frame %ld) has not moved for %lu ms\r\n",nm,(long)crumb[3],GetTickCount()-since);
    w_scan(f);fflush(f);FlushFileBuffers((HANDLE)_get_osfhandle(fileno(f)));
    if(done==2){fprintf(f,"stopping the thread for its registers (this program's watch may stick here, as in v2.8):\r\n");fflush(f);FlushFileBuffers((HANDLE)_get_osfhandle(fileno(f)));w_dump(f,GetTickCount()-since);fflush(f);FlushFileBuffers((HANDLE)_get_osfhandle(fileno(f)));}
    fclose(f);}done++;}}}
}
/* v2.8B: the stack below the swap zeroed first (high to low, so each page is touched in order), its range in the breadcrumb (words 10,
 * 11); whatever is not zero there afterwards was written by the call that follows. The watch reads it without stopping the thread. */
#define W_WIPE 16384
static void w_wipe(void){volatile BYTE b[W_WIPE];int i;if(!crumb)return;for(i=W_WIPE-1;i>=0;i--)b[i]=0;crumb[10]=(DWORD)&b[0];crumb[11]=(DWORD)&b[W_WIPE-1]+1;}
static void w_scan(FILE *f){DWORD lo,hi,a,off,n=0,deep=0;const char *m;if(!crumb||!crumb[10])return;lo=crumb[10];hi=crumb[11];
 for(a=lo;a<hi;a+=4)if(*(volatile DWORD*)a){deep=a;break;}
 fprintf(f,"the stack below the swap: %08lX-%08lX; deepest word written at %08lX (%lu bytes used)\r\nreturn addresses into modules, innermost first (address: value module+offset):\r\n",lo,hi,deep,deep?hi-deep:0);
 for(a=deep?deep:hi;a<hi;a+=4){DWORD v=*(volatile DWORD*)a;if(!v)continue;m=w_where(v,&off);if(m){fprintf(f,"  %08lX: %08lX %s+%lX\r\n",a,v,m,off);n++;}}
 fprintf(f,"(%lu found)\r\n",n);}
static void w_start(void){DWORD tid;HANDLE t;if(!w_on||w_main)return;
 if(!DuplicateHandle(GetCurrentProcess(),GetCurrentThread(),GetCurrentProcess(),&w_main,THREAD_ALL_ACCESS,FALSE,0)){w_main=0;return;}
 t=CreateThread(0,0,w_thread,0,0,&tid);if(t){SetThreadPriority(t,THREAD_PRIORITY_HIGHEST);CloseHandle(t);}}
static void call_note(const char *what,int strip) {
 char b[128];DWORD n;int len;crumb_put(what,strip);if(hcalls==INVALID_HANDLE_VALUE||(calls_frames&&strip>=0))return;
 if(strip>=0)len=sprintf(b,"%s frame %d strip %d x87 %04X\r\n",what,g_frame,strip,(unsigned)(_control87(0,0)&0xFFFF));
 else len=sprintf(b,"%s frame %d x87 %04X\r\n",what,g_frame,(unsigned)(_control87(0,0)&0xFFFF));
 WriteFile(hcalls,b,(DWORD)len,&n,0);FlushFileBuffers(hcalls);
}
static char only_codes[256]; /* v2.1B: ONLY=P9,H5: only those variants */
static int code_wanted(const char *c){char k[16];if(!only_codes[0])return 1;sprintf(k,",%.12s,",c);return strstr(only_codes,k)!=0;}
#define SKIP_OLD() do{SKIP_OLD0();if(!code_wanted(code))return;res_say(code);}while(0) /* v2.1: and the variant's resource line */
static int g_norb,g_rbfinish; /* v2.10: NORB reads nothing back; RBFINISH calls glFinish after each readback (VXGL lets its kept surface locks go) */
static int rd_frame(int f){if(g_norb)return 0;return f%rb_every==0||f==FRAMES-1;} /* v2.1: the frames read back */
static int rd_count(void){int f,n=0;for(f=0;f<FRAMES;f++)n+=rd_frame(f);return n;}
static void say(const char *f,...){static char b[1024];va_list a;va_start(a,f);_vsnprintf(b,sizeof(b)-1,f,a);b[sizeof(b)-1]=0;va_end(a);fputs(b,stdout);if(logf){fputs(b,logf);fflush(logf);FlushFileBuffers((HANDLE)_get_osfhandle(fileno(logf)));}} /* v1.7: committed (a lockup kept nothing) */
static DWORD f2dw(float f){DWORD d;memcpy(&d,&f,4);return d;}
static void quake_like(HWND h) { /* v2.6: once the window is up: GETMSG takes one message with GetMessage (ends Windows' "application
 * starting" cursor, as a game's message loop does), HIDECUR hides the cursor at once (ShowCursor(FALSE) and SetCursor(0)), not only when
 * the mouse moves (WM_SETCURSOR) */
 if(g_hidecur){int n=0;while(ShowCursor(FALSE)>=0&&n<16)n++;SetCursor(0);say("  cursor hidden (HIDECUR)\n");}
 if(g_getmsg&&h){MSG m;PostMessageA(h,WM_NULL,0,0);if(GetMessageA(&m,0,0,0)>0){TranslateMessage(&m);DispatchMessageA(&m);}say("  one message taken with GetMessage (GETMSG)\n");}
}
static void pump(void){MSG m;while(PeekMessageA(&m,0,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessageA(&m);}lost_check();}
static void run7(const char *code,const char *name,int k,int method,int s);static void run7v(const char *code,const char *name,int k);
static void vb_quads7(const char *code,const char *name,int cap);static void run7t(const char *code,const char *name,int k,int tm,int two);
static void run8(const char *code,const char *name,int k,int method,int s);static void run8t(const char *code,const char *name,int k,int tm,int two,int bm);
static void run8v(const char *code,const char *name,int k);static void vb_quads8(const char *code,const char *name,int cap);
static void rung(const char *code,const char *name,int k,int method,int s,int q3);static void rungv(const char *code,const char *name,int k,int scissor);
static void rungt(const char *code,const char *name,int k,int tm,int two,int q3,int extra);
static void gdi_check(const char *code,const char *name,void (*f)(HDC,int),int s,int canary);

/* ======================================================================== the meshes */
/* world vertex: position, normal, colour, two texture coordinate sets (D3DFVF_XYZ|NORMAL|DIFFUSE|TEX2) */
typedef struct {float x,y,z,nx,ny,nz;U32 c;float u0,v0,u1,v1;} WV;
#define WFVF (D3DFVF_XYZ|D3DFVF_NORMAL|D3DFVF_DIFFUSE|D3DFVF_TEX2)
/* screen vertex (D3DFVF_XYZRHW|DIFFUSE) */
typedef struct {float x,y,z,rhw;U32 c;} SV;
#define SFVF (D3DFVF_XYZRHW|D3DFVF_DIFFUSE)
/* pre-transformed, textured (v1.4): D3DFVF_XYZRHW|DIFFUSE|TEX1 */
typedef struct {float x,y,z,rhw;U32 c;float u,v;} TSV;
#define TFVF (D3DFVF_XYZRHW|D3DFVF_DIFFUSE|D3DFVF_TEX1)
enum {K_FLOOR,K_BIG,K_SLIVER,K_WIDE,K_SCR,K_SCRSL,K_SCRBIG,K_SCRHUGE,K_N};
/* v1.4: how the vertices are coloured and textured. 0 as before; 1 a palette colour a vertex (flat shading); 2 texture coordinates
 * for the cell texture (1/64 of a world unit) */
static int g_vmode,g_pre,g_add; /* g_add (v1.5): the additive check's grey 64 */
static const U32 pal[8]={0xFFE03030UL,0xFF30C030UL,0xFF3048F0UL,0xFFF0E040UL,0xFF40E8E8UL,0xFFF8F8F8UL,0xFF282828UL,0xFFF09020UL};
static U32 abgr(U32 c){return (c&0xFF00FF00UL)|((c>>16)&0xFFUL)|((c&0xFFUL)<<16);} /* the bytes R G B A, as GL reads a colour array */
typedef struct {int nx,ny;float x0,y0,x1,y1;float gx[MAXL+1],gy[MAXL+1];float px[MAXV],py[MAXV];WORD ix[MAXT*3];int ntri;WORD sx[MAXL][2*(MAXL+1)];int built;} MESH;
static MESH mesh[K_N];
static U32 seed;static U32 rnd(void){seed=seed*1103515245UL+12345UL;return (seed>>16)&0x7FFF;}static float frnd(void){return (float)rnd()/32767.0f;}
static void lines(float *g,int n,float a,float b,float thin) {
 int k;if(thin<=0){for(k=0;k<=n;k++)g[k]=a+(b-a)*(float)k/(float)n;return;}
 {float wide=((b-a)-thin*(float)(n/2))/(float)(n-n/2),p=a;for(k=0;k<=n;k++){g[k]=p;p+=(k&1)?thin:wide;}g[n]=b;}
}
/* triangles wound so that they face the camera as Direct3D's default culling (CCW culled) keeps them: world meshes are seen from above
 * (x right, z away = up on the screen), screen meshes have y down */
static void build(int k) {
 MESH *m=&mesh[k];int i,j,scr=k>=K_SCR;float thin=0;
 if(m->built)return;m->built=1;seed=777UL+(U32)k*91UL;
 switch(k){
  case K_FLOOR: m->nx=40;m->ny=40;m->x0=-60;m->x1=60;m->y0=0;m->y1=200;break;
  case K_BIG:   m->nx=40;m->ny=40;m->x0=-600;m->x1=600;m->y0=-60;m->y1=1600;break; /* behind the camera, past the far plane, past every edge */
  case K_SLIVER:m->nx=60;m->ny=40;m->x0=-60;m->x1=60;m->y0=0;m->y1=200;thin=0.02f;break;
  case K_SCR:   m->nx=40;m->ny=30;m->x0=56;m->x1=W-56;m->y0=42;m->y1=H-42;break;
  case K_SCRSL: m->nx=60;m->ny=40;m->x0=56;m->x1=W-56;m->y0=42;m->y1=H-42;thin=0.35f;break;
  case K_WIDE:  m->nx=4;m->ny=4;m->x0=-250;m->x1=250;m->y0=5;m->y1=400;break; /* in front of the near plane, far past the band at the sides; big
                   triangles, so a wrong cut at the band shows on the screen (host model: 3/4 of the checked pixels) */
  case K_SCRHUGE:m->nx=24;m->ny=18;m->x0=-1200;m->x1=W+1200;m->y0=-900;m->y1=H+900;break; /* past the band (half the screen beyond each edge) */
  default:      m->nx=40;m->ny=30;m->x0=-200;m->x1=W+200;m->y0=-150;m->y1=H+150;break;}
 lines(m->gx,m->nx,m->x0,m->x1,thin);lines(m->gy,m->ny,m->y0,m->y1,thin);
 for(j=0;j<=m->ny;j++)for(i=0;i<=m->nx;i++){float sx=1e9f,sy=1e9f,jx=0,jy=0;
  if(i>0&&m->gx[i]-m->gx[i-1]<sx)sx=m->gx[i]-m->gx[i-1];if(i<m->nx&&m->gx[i+1]-m->gx[i]<sx)sx=m->gx[i+1]-m->gx[i];
  if(j>0&&m->gy[j]-m->gy[j-1]<sy)sy=m->gy[j]-m->gy[j-1];if(j<m->ny&&m->gy[j+1]-m->gy[j]<sy)sy=m->gy[j+1]-m->gy[j];
  if(i>0&&i<m->nx)jx=(frnd()*2-1)*0.3f*sx;if(j>0&&j<m->ny)jy=(frnd()*2-1)*0.3f*sy;
  m->px[j*(m->nx+1)+i]=m->gx[i]+jx;m->py[j*(m->nx+1)+i]=m->gy[j]+jy;}
 m->ntri=0;
 for(j=0;j<m->ny;j++)for(i=0;i<m->nx;i++){WORD a=(WORD)(j*(m->nx+1)+i),b=(WORD)(a+1),c=(WORD)(a+m->nx+1),d=(WORD)(c+1);WORD *o=m->ix+m->ntri*3;int dg=(int)(rnd()&1);
  if(!scr){ /* world: j away from the camera = up on the screen */
   if(!dg){o[0]=a;o[1]=c;o[2]=b;o[3]=b;o[4]=c;o[5]=d;}else{o[0]=a;o[1]=d;o[2]=b;o[3]=a;o[4]=c;o[5]=d;}}
  else{if(!dg){o[0]=a;o[1]=b;o[2]=c;o[3]=b;o[4]=d;o[5]=c;}else{o[0]=a;o[1]=b;o[2]=d;o[3]=a;o[4]=d;o[5]=c;}}
  m->ntri+=2;}
 for(j=0;j<m->ny;j++)for(i=0;i<=m->nx;i++){m->sx[j][2*i]=(WORD)(j*(m->nx+1)+i);m->sx[j][2*i+1]=(WORD)((j+1)*(m->nx+1)+i);} /* strips: a c b d ...: clockwise first */
}
static int nverts(int k){return (mesh[k].nx+1)*(mesh[k].ny+1);}

enum {M_IX,M_LIST,M_TRI,M_STRIP,M_VB,M_UP,M_IMM,M_CVA,M_DLIST};
/* S_FLAT: flat shading, a palette colour a vertex; S_TXC: the cell texture, point sampled; S_TEXEQ: the EQUAL pass textured (white
 * texture times cyan) over an untextured first pass; S_PRE: the world mesh projected here and sent pre-transformed (v1.4) */
enum {S_PLAIN=0,S_CULL=1,S_TWO=2,S_LIT=4,S_FOG=8,S_TEX=16,S_SNAP=32,S_NOZ=64,S_FLAT=128,S_TXC=256,S_TEXEQ=512,S_PRE=1024,S_ADD=2048,S_FLATONE=4096}; /* v2.3B: S_FLATONE flat shading, every vertex one colour */
/* ======================================================================== the camera and the reference */
static const float ZN=1.0f,ZF=1000.0f,FOVY=1.0471976f;
static float ex,ey,ez,xa[3],ya[3],za[3],xs,ys;
static void camera(int f) {
 float yaw=-0.05f+0.0023f*(float)f,p=-0.30f,l;
 ex=0.37f+0.0131f*(float)f;ey=6.0f+0.007f*(float)f;ez=-20.0f+0.173f*(float)f;
 za[0]=(float)(sin(yaw)*cos(p));za[1]=(float)sin(p);za[2]=(float)(cos(yaw)*cos(p));
 xa[0]=za[2];xa[1]=0;xa[2]=-za[0];l=(float)sqrt(xa[0]*xa[0]+xa[2]*xa[2]);xa[0]/=l;xa[2]/=l; /* cross((0,1,0), z) */
 ya[0]=za[1]*xa[2]-za[2]*xa[1];ya[1]=za[2]*xa[0]-za[0]*xa[2];ya[2]=za[0]*xa[1]-za[1]*xa[0]; /* cross(z, x) */
 ys=(float)(1.0/tan(FOVY/2));xs=ys/((float)W/(float)H);
}
/* Direct3D's row-vector matrices */
static void view_m(float *m){m[0]=xa[0];m[1]=ya[0];m[2]=za[0];m[3]=0;m[4]=xa[1];m[5]=ya[1];m[6]=za[1];m[7]=0;m[8]=xa[2];m[9]=ya[2];m[10]=za[2];m[11]=0;
 m[12]=-(xa[0]*ex+xa[1]*ey+xa[2]*ez);m[13]=-(ya[0]*ex+ya[1]*ey+ya[2]*ez);m[14]=-(za[0]*ex+za[1]*ey+za[2]*ez);m[15]=1;}
static void proj_m(float *m){memset(m,0,64);m[0]=xs;m[5]=ys;m[10]=ZF/(ZF-ZN);m[11]=1;m[14]=-ZN*ZF/(ZF-ZN);}
static const float ident[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
/* screen meshes: a sub-pixel shift and a small turn a frame */
static void place(int f,float *dx,float *dy,float *a){*dx=(float)(f%8)/8.0f+(float)(f/8)/64.0f;*dy=(float)((f*5)%8)/8.0f+(float)((f*3)%8)/64.0f;*a=((float)f-19.5f)*0.0011f;}
/* the masks: 1 where the mesh must cover the pixel (2 pixels in from every outline), a bit a pixel, built once a kind and frame */
static BYTE *maskbits[K_N][FRAMES];static BYTE tmpm[W*H],tmp2[W*H];
static void erode(BYTE *m) { /* 5 x 5 minimum */
 int x,y,k;
 for(y=0;y<H;y++)for(x=0;x<W;x++){BYTE v=1;for(k=-2;k<=2&&v;k++){int xx=x+k;if(xx<0||xx>=W||!m[y*W+xx])v=0;}tmp2[y*W+x]=v;}
 for(y=0;y<H;y++)for(x=0;x<W;x++){BYTE v=1;for(k=-2;k<=2&&v;k++){int yy=y+k;if(yy<0||yy>=H||!tmp2[yy*W+x])v=0;}m[y*W+x]=v;}
}
static const BYTE *mask(int k,int f) {
 MESH *m=&mesh[k];int x,y;
 if(maskbits[k][f])return maskbits[k][f];
 build(k);
 if(k<K_SCR){camera(f);
  for(y=0;y<H;y++)for(x=0;x<W;x++){float nx=((float)x+0.5f)/(float)W*2-1,ny=1-((float)y+0.5f)/(float)H*2,dvx=nx/xs,dvy=ny/ys,d[3],t,px,pz;BYTE v=0;
   d[0]=xa[0]*dvx+ya[0]*dvy+za[0];d[1]=xa[1]*dvx+ya[1]*dvy+za[1];d[2]=xa[2]*dvx+ya[2]*dvy+za[2];
   if(d[1]<0){t=-ey/d[1];px=ex+t*d[0];pz=ez+t*d[2];if(t>ZN&&t<ZF&&px>m->x0&&px<m->x1&&pz>m->y0&&pz<m->y1)v=1;}
   tmpm[y*W+x]=v;}}
 else{float dx,dy,a,cs,sn,cx=(m->x0+m->x1)/2,cy=(m->y0+m->y1)/2;place(f,&dx,&dy,&a);cs=(float)cos(a);sn=(float)sin(a);
  for(y=0;y<H;y++)for(x=0;x<W;x++){float u,v,X=(float)x-dx-cx,Y=(float)y-dy-cy;u=cx+X*cs+Y*sn;v=cy-X*sn+Y*cs;
   tmpm[y*W+x]=(BYTE)(u>m->x0&&u<m->x1&&v>m->y0&&v<m->y1);}}
 erode(tmpm);
 maskbits[k][f]=(BYTE*)malloc(W*H/8);if(!maskbits[k][f])return 0;memset(maskbits[k][f],0,W*H/8);
 for(x=0;x<W*H;x++)if(tmpm[x])maskbits[k][f][x>>3]|=(BYTE)(1<<(x&7));
 return maskbits[k][f];
}
/* the vertices for frame f */
static WV wv[MAXV];static SV sv[MAXV];static SV svl[MAXT*3];static WV wvl[MAXT*3];static TSV tsv[MAXV],tsvl[MAXT*3];
/* the palette colour of vertex i: grid column + 3 x row, so the four corners of every cell (and so the three vertices of every
 * triangle, list or strip) differ */
static U32 vcol(int k,int i){MESH *m=&mesh[k];return pal[((i%(m->nx+1))+3*(i/(m->nx+1)))&7];}
static void world_verts(int k,U32 col) {
 MESH *m=&mesh[k];int i,n=nverts(k);build(k);
 for(i=0;i<n;i++){WV *v=&wv[i];v->x=m->px[i];v->y=0;v->z=m->py[i];v->nx=0;v->ny=1;v->nz=0;v->c=g_vmode==1?vcol(k,i):g_vmode==2?0xFFFFFFFFUL:g_add?0xFF404040UL:col;
  v->u0=m->px[i]/(g_vmode==2?64.0f:8.0f);v->v0=m->py[i]/(g_vmode==2?64.0f:8.0f);v->u1=m->px[i]/31.0f;v->v1=m->py[i]/29.0f;}
 for(i=0;i<m->ntri*3;i++)wvl[i]=wv[m->ix[i]];
}
/* the screen position of world point (x, 0, z) for the current camera (Direct3D's viewport: pixel centres on whole numbers);
 * returns the view depth */
static float project(float x,float z,float *sx,float *sy) {
 float dx=x-ex,dy=-ey,dz=z-ez,xv=xa[0]*dx+xa[1]*dy+xa[2]*dz,yv=ya[0]*dx+ya[1]*dy+ya[2]*dz,zv=za[0]*dx+za[1]*dy+za[2]*dz;
 *sx=(xs*xv/zv+1.0f)*(float)W*0.5f;*sy=(1.0f-ys*yv/zv)*(float)H*0.5f;return zv;
}
/* v1.4: the world vertices projected here and sent pre-transformed (as games doing their own T&L do), with true depth and rhw */
static void pre_verts(int k) {
 MESH *m=&mesh[k];int i,n=nverts(k);
 for(i=0;i<n;i++){TSV *t=&tsv[i];float zv=project(wv[i].x,wv[i].z,&t->x,&t->y);t->z=ZF/(ZF-ZN)*(1.0f-ZN/zv);t->rhw=1.0f/zv;t->c=wv[i].c;t->u=wv[i].u0;t->v=wv[i].v0;}
 for(i=0;i<m->ntri*3;i++)tsvl[i]=tsv[m->ix[i]];
}
static void screen_verts(int k,int f,int snap) {
 MESH *m=&mesh[k];int i,n=nverts(k);float dx,dy,a,cs,sn,cx=(m->x0+m->x1)/2,cy=(m->y0+m->y1)/2;build(k);place(f,&dx,&dy,&a);cs=(float)cos(a);sn=(float)sin(a);
 for(i=0;i<n;i++){float u=m->px[i]-cx,v=m->py[i]-cy,x=cx+u*cs-v*sn+dx,y=cy+u*sn+v*cs+dy;
  if(snap){x=(float)floor(x*16+0.5f)/16;y=(float)floor(y*16+0.5f)/16;}
  sv[i].x=x;sv[i].y=y;sv[i].z=k==K_SCRHUGE?0.5f:0.2f+0.6f*x/(float)W+0.1f*y/(float)H;sv[i].rhw=1;sv[i].c=g_vmode==1?vcol(k,i):g_add?0xFF404040UL:0xFFFFFF00UL;}
 for(i=0;i<m->ntri*3;i++)svl[i]=sv[m->ix[i]];
}

/* ======================================================================== tiles (v1.3) */
/* the floor and the big floor (40 x 40 cells) cut into 8 x 8 tiles of 5 x 5 cells. Each tile has its own copy of its 36 vertices (the
 * same floats as the shared mesh's, so the edges two tiles share are the same positions bit for bit), the mesh's own triangles of its
 * cells in its own indices, and its rows as strips. Neighbouring tiles get different flavours (the flavour of tile tx, tz is
 * (3 tx + 5 tz + salt) mod 8: any neighbour, side or corner, differs) */
#define TT 8
#define TC 5
#define TV ((TC+1)*(TC+1))
#define TI (TC*TC*6)
#define NT (TT*TT)
typedef struct {WORD gi[TV];WORD li[TI];WORD ls[TC][2*(TC+1)];} TILE;
static TILE tiles[2][NT];static int tiles_built[2];
typedef struct {float x,y,z;U32 c;} CV;
#define CFVF (D3DFVF_XYZ|D3DFVF_DIFFUSE)
static WV twv[NT][TV];static CV twc[NT][TV];static WV twl[NT][TI];
static WORD tall[NT*TI]; /* every tile's indices one after another (one index buffer) */
static TILE *tiles_of(int k) {
 int b=k==K_BIG,tx,tz,lx,ly,c,q;MESH *m=&mesh[k];build(k);
 if(tiles_built[b])return tiles[b];tiles_built[b]=1;
 for(tz=0;tz<TT;tz++)for(tx=0;tx<TT;tx++){TILE *t=&tiles[b][tz*TT+tx];int n=0;
  for(ly=0;ly<=TC;ly++)for(lx=0;lx<=TC;lx++)t->gi[ly*(TC+1)+lx]=(WORD)((tz*TC+ly)*(m->nx+1)+tx*TC+lx);
  for(ly=0;ly<TC;ly++)for(lx=0;lx<TC;lx++){c=(tz*TC+ly)*m->nx+tx*TC+lx;
   for(q=0;q<6;q++){int g=m->ix[c*6+q],gx=g%(m->nx+1)-tx*TC,gy=g/(m->nx+1)-tz*TC;t->li[n++]=(WORD)(gy*(TC+1)+gx);}}
  for(ly=0;ly<TC;ly++)for(lx=0;lx<=TC;lx++){t->ls[ly][2*lx]=(WORD)(ly*(TC+1)+lx);t->ls[ly][2*lx+1]=(WORD)((ly+1)*(TC+1)+lx);}
  memcpy(tall+(tz*TT+tx)*TI,t->li,sizeof(t->li));}
 return tiles[b];
}
/* the tiles' vertices for this frame from wv[] (world_verts first); seam: each tile's own texture coordinates 0.05-0.45 */
static void tile_verts(int k,int seam) {
 TILE *ts=tiles_of(k);int t,i;
 for(t=0;t<NT;t++){for(i=0;i<TV;i++){twv[t][i]=wv[ts[t].gi[i]];
   if(seam){twv[t][i].u0=0.05f+0.40f*(float)(i%(TC+1))/(float)TC;twv[t][i].v0=0.05f+0.40f*(float)(i/(TC+1))/(float)TC;}
   twc[t][i].x=twv[t][i].x;twc[t][i].y=twv[t][i].y;twc[t][i].z=twv[t][i].z;twc[t][i].c=twv[t][i].c;}
  for(i=0;i<TI;i++)twl[t][i]=twv[t][ts[t].li[i]];}
}
static int flav(int t,int salt){return ((t%TT)*3+(t/TT)*5+salt)&7;}
enum {TM_SAME,TM_MIXED,TM_TEXSWAP,TM_SEAM};

/* ======================================================================== checking a frame */
static BYTE rgb[W*H*3]; /* top-down, R G B */
static int is_hole(const BYTE *p){return p[0]>200&&p[1]<70&&p[2]>200;}
static int is_cyan(const BYTE *p){return p[0]<70&&p[1]>190&&p[2]>190;}
static int is_green(const BYTE *p){return p[1]>190&&p[0]<80&&p[2]<80;}
/* two: 0 one pass; 1 a second pass that replaces with cyan (anything else left is its failure); 2 a second pass that multiplies by cyan
 * (red left is its failure). seam: green inside the mesh is a texture seam */
/* two 3 (v1.4): every pixel the expected map names must show its palette colour ("wrong colour" otherwise) */
/* two 4 (v1.5): additive grey 64 on black (0 a hole, 128 drawn twice); 5: the viewport check (miss = pixels drawn outside, holes =
 * frames with nothing drawn inside); 6: a one-frame check that counts wrong pixels (miss) */
typedef struct {const char *name;int kind,two,seam,frames_bad,first_bad,nframes;long holes,miss,green,worst,hedge,medge,colr;int sky_ok,nh,nm,nc,cframes;int hx[4],hy[4],mx[4],my[4],cx[4],cy[4];U32 hash;} RES;
/* v1.5B: a pixel the mesh covered, but in a colour a little off the expected one (dithering, a card's colour precision), is a colour
 * difference, logged apart from the geometry results (holes, pixels drawn twice, a missing EQUAL pass) and not counted as a crack */
static void col_px(RES *r,int x,int y){r->colr++;if(r->nc<4){r->cx[r->nc]=x;r->cy[r->nc]=y;r->nc++;}}
static void save_bmp(const char *tag) {
 char name[40];FILE *o;BITMAPFILEHEADER fh;BITMAPINFOHEADER ih;int y,x;static BYTE row[W*3];
 {static char done[200][16];static int nd;char key[16];int i; /* v1.6: 6 a section; a variant once (tag: api, bits, _code) */
  if(n_bmp>=6)return;sprintf(key,"%.2s%.12s",tag,tag+4);for(i=0;i<nd;i++)if(!strcmp(done[i],key))return;if(nd<200)strcpy(done[nd++],key);}
 n_bmp++;sprintf(name,"VXC_%s.BMP",tag);o=fopen(name,"wb");if(!o)return;
 memset(&fh,0,sizeof(fh));memset(&ih,0,sizeof(ih));fh.bfType=0x4D42;fh.bfOffBits=sizeof(fh)+sizeof(ih);fh.bfSize=fh.bfOffBits+W*H*3;
 ih.biSize=sizeof(ih);ih.biWidth=W;ih.biHeight=H;ih.biPlanes=1;ih.biBitCount=24;ih.biSizeImage=W*H*3;fwrite(&fh,sizeof(fh),1,o);fwrite(&ih,sizeof(ih),1,o);
 for(y=H-1;y>=0;y--){for(x=0;x<W;x++){row[x*3]=rgb[(y*W+x)*3+2];row[x*3+1]=rgb[(y*W+x)*3+1];row[x*3+2]=rgb[(y*W+x)*3];}fwrite(row,W*3,1,o);}
 fclose(o);say("      first bad frame saved as %s\n",name);
}
/* v1.5: a checksum of the frame (FNV-1a over 32-bit words), kept per variant against VXCRK21.BAS */
static U32 fhash(U32 h,const void *buf,long bytes){const U32 *w=(const U32*)buf;long i;for(i=0;i<bytes/4;i++)h=(h^w[i])*16777619UL;return h;}
/* a second pass's cyan a little off (still blue-green, no first-pass red in it): a colour difference, not a missing pass */
static int cyanish(const BYTE *p){return p[0]<128&&p[1]>=128&&p[2]>=128;}
static void check(RES *r,int f) {
 const BYTE *m=mask(r->kind,f);long h=0,y=0,g=0,sky=0,c0=r->colr;int i,add=r->two==4;
 r->hash=fhash(r->hash,rgb,(long)sizeof(rgb));
 if(!m)return;
 for(i=0;i<W*H;i++){const BYTE *p=rgb+i*3;
  if(m[i>>3]&(1<<(i&7))){int px=i%W,py=i/W,edge=px<32||px>=W-32||py<32||py>=H-32,geo=0;
   if(add?p[1]<32:is_hole(p)){h++;if(edge)r->hedge++;if(r->nh<4){r->hx[r->nh]=px;r->hy[r->nh]=py;r->nh++;}}
   else if(add){if(p[1]>96){if(r->kind!=K_SLIVER)geo=1;}else if(abs(p[1]-64)>16||abs(p[0]-64)>24||abs(p[2]-64)>24)col_px(r,px,py);} /* 0 hole, 128 drawn twice (not
    * counted on the sliver floor: v1.6); 64 a little off: colour */
   else if(r->two==1&&!is_cyan(p)){if(cyanish(p))col_px(r,px,py);else geo=1;}
   else if(r->two==2&&p[0]>40){if(p[0]>100)geo=1;else col_px(r,px,py);} /* red left: the multiply missing; a little red: colour */
   if(geo){y++;if(edge)r->medge++;if(r->nm<4){r->mx[r->nm]=px;r->my[r->nm]=py;r->nm++;}}
   if(r->seam&&is_green(p))g++;}
  else if(add?(p[0]<24&&p[1]<24&&p[2]<24):is_hole(p))sky++;}
 if(sky)r->sky_ok=1;
 if(r->colr>c0)r->cframes++;
 r->holes+=h;r->miss+=y;r->green+=g;if(h+y+g){if(r->first_bad<0)r->first_bad=f;r->frames_bad++;if(h+y+g>r->worst)r->worst=h+y+g;}
}

/* ------------------------------------------------------------------------ v1.4: the expected colours */
/* idm: what must be at each pixel centre (a triangle, or a texture cell), NONE outside the mesh; expm: the palette index a pixel must
 * show, 255 where it is not checked (within 2 pixels of a change in idm: edges between triangles or cells, and the outline) */
#define NONE 0xFFFF
static WORD idm[W*H];static BYTE expm[W*H],hun[W*H],idcol[MAXT];
static void erode_ids(void) {
 int x,y,k;
 for(y=0;y<H;y++)for(x=0;x<W;x++){WORD v=idm[y*W+x];BYTE u=v!=NONE;for(k=-2;k<=2&&u;k++){int xx=x+k;if(xx<0||xx>=W||idm[y*W+xx]!=v)u=0;}hun[y*W+x]=u;}
 for(y=0;y<H;y++)for(x=0;x<W;x++){WORD v=idm[y*W+x];BYTE u=hun[y*W+x];for(k=-2;k<=2&&u;k++){int yy=y+k;if(yy<0||yy>=H||!hun[yy*W+x]||idm[yy*W+x]!=v)u=0;}
  expm[y*W+x]=u?(BYTE)(v>=0x8000?(v&7):idcol[v]):(BYTE)255;}
}
static void raster(int t,float ax,float ay,float bx,float by,float cx,float cy) {
 double area=((double)bx-ax)*((double)cy-ay)-((double)by-ay)*((double)cx-ax);int x0,x1,y0,y1,x,y;
 if(area==0)return;
 x0=(int)floor((ax<bx?(ax<cx?ax:cx):(bx<cx?bx:cx)))-1;x1=(int)ceil((ax>bx?(ax>cx?ax:cx):(bx>cx?bx:cx)))+1;
 y0=(int)floor((ay<by?(ay<cy?ay:cy):(by<cy?by:cy)))-1;y1=(int)ceil((ay>by?(ay>cy?ay:cy):(by>cy?by:cy)))+1;
 if(x0<0)x0=0;if(y0<0)y0=0;if(x1>W-1)x1=W-1;if(y1>H-1)y1=H-1;
 for(y=y0;y<=y1;y++)for(x=x0;x<=x1;x++){double px=x+0.5,py=y+0.5,
  e0=((double)bx-ax)*(py-ay)-((double)by-ay)*(px-ax),e1=((double)cx-bx)*(py-by)-((double)cy-by)*(px-bx),e2=((double)ax-cx)*(py-cy)-((double)ay-cy)*(px-cx);
  if(area>0?(e0>=0&&e1>=0&&e2>=0):(e0<=0&&e1<=0&&e2<=0))idm[y*W+x]=(WORD)t;}
}
/* flat shading: each triangle of the draw (method: strips are the strip's own triangles) in the colour of its provoking vertex,
 * Direct3D's first, OpenGL's last (gl) */
static void exp_flat(int k,int method,int gl) {
 MESH *m=&mesh[k];static float qx[MAXV],qy[MAXV];int i,j,t=0,n=nverts(k);
 for(i=0;i<n;i++){if(k>=K_SCR){qx[i]=sv[i].x;qy[i]=sv[i].y;}else project(wv[i].x,wv[i].z,&qx[i],&qy[i]);}
 for(i=0;i<W*H;i++)idm[i]=NONE;
 if(method==M_STRIP){for(j=0;j<m->ny;j++)for(i=0;i+2<2*(m->nx+1);i++){const WORD *s=m->sx[j]+i;
   idcol[t]=(BYTE)(((s[gl?2:0]%(m->nx+1))+3*(s[gl?2:0]/(m->nx+1)))&7);raster(t,qx[s[0]],qy[s[0]],qx[s[1]],qy[s[1]],qx[s[2]],qy[s[2]]);t++;}}
 else for(t=0;t<m->ntri;t++){const WORD *s=m->ix+t*3;
  idcol[t]=(BYTE)(((s[gl?2:0]%(m->nx+1))+3*(s[gl?2:0]/(m->nx+1)))&7);raster(t,qx[s[0]],qy[s[0]],qx[s[1]],qy[s[1]],qx[s[2]],qy[s[2]]);}
 erode_ids();
}
/* the cell texture: 8 x 8 texels a cell, the cell at column cx, row cy in palette colour (cx + 3 cy) mod 8 (every neighbour differs,
 * across the wrap too); with u = x / 64 and point sampling the floor point (x, z) shows cell floor(x / 8), floor(z / 8) mod 8 */
static void exp_tex(int k) {
 MESH *m=&mesh[k];int x,y;
 for(y=0;y<H;y++)for(x=0;x<W;x++){float nx=((float)x+0.5f)/(float)W*2-1,ny=1-((float)y+0.5f)/(float)H*2,dvx=nx/xs,dvy=ny/ys,d[3],t,px,pz;WORD v=NONE;
  d[0]=xa[0]*dvx+ya[0]*dvy+za[0];d[1]=xa[1]*dvx+ya[1]*dvy+za[1];d[2]=xa[2]*dvx+ya[2]*dvy+za[2];
  if(d[1]<0){t=-ey/d[1];px=ex+t*d[0];pz=ez+t*d[2];
   if(t>ZN&&t<ZF&&px>m->x0&&px<m->x1&&pz>m->y0&&pz<m->y1){int cx=((int)floor(px*0.125f))&7,cy=((int)floor(pz*0.125f))&7;v=(WORD)(0x8000|((cx+8*cy)<<3)|((cx+3*cy)&7));}}
  idm[y*W+x]=v;}
 erode_ids();
}
static int nearest(const BYTE *p){int i,b=0;long bd=0x7FFFFFFFL;for(i=0;i<8;i++){long dr=(long)p[0]-(long)((pal[i]>>16)&255),dg=(long)p[1]-(long)((pal[i]>>8)&255),db=(long)p[2]-(long)(pal[i]&255),d=dr*dr+dg*dg+db*db;if(d<bd){bd=d;b=i;}}return b;}
static void check_ids(RES *r,int f) {
 long h=0,w=0,sky=0;int i;
 r->hash=fhash(r->hash,rgb,(long)sizeof(rgb));
 for(i=0;i<W*H;i++){const BYTE *p=rgb+i*3;int px=i%W,py=i/W,edge=px<32||px>=W-32||py<32||py>=H-32;
  if(expm[i]==255){if(is_hole(p))sky++;continue;}
  if(is_hole(p)){h++;if(edge)r->hedge++;if(r->nh<4){r->hx[r->nh]=px;r->hy[r->nh]=py;r->nh++;}}
  else if(nearest(p)!=expm[i]){w++;if(edge)r->medge++;if(r->nm<4){r->mx[r->nm]=px;r->my[r->nm]=py;r->nm++;}}}
 if(sky)r->sky_ok=1;
 r->holes+=h;r->miss+=w;if(h+w){if(r->first_bad<0)r->first_bad=f;r->frames_bad++;if(h+w>r->worst)r->worst=h+w;}
}
/* the check for the frame just read: the expected map first when the variant has one */
static void check_any(RES *r,int f,int method,int gl) {
 if(r->two!=3){check(r,f);return;}
 if(g_vmode==1)exp_flat(r->kind,method,gl);else exp_tex(r->kind);
 check_ids(r,f);
}
static char tagbuf[32];
static void start(RES *r,const char *name,int kind,int two){memset(r,0,sizeof(*r));r->name=name;r->kind=kind;r->two=two;r->first_bad=-1;r->nframes=rd_count();r->hash=2166136261UL;build(kind);}
static const char *misslabel(int two){return two==3?"wrong colour":two==4?"drawn twice":two==5?"drawn outside":two==6?"pixels wrong":"second pass missing";}
/* v1.5: the baseline of picture checksums (VXCRK21.BAS: "RB n", then a line a variant, "<api><bits>_<code> <checksum>") */
#define NBASE 1400
static char bkey[NBASE][24];static U32 bold[NBASE],bnew[NBASE];static BYTE bhas[NBASE];static int nbase,base_found,base_force,n_changed,base_rb=-1;
static int bfind(const char *k){int i;for(i=0;i<nbase;i++)if(!strcmp(bkey[i],k))return i;if(nbase>=NBASE)return -1;strcpy(bkey[nbase],k);bhas[nbase]=0;return nbase++;}
static void base_load(void){FILE *b=fopen("VXCRK21.BAS","r");char line[80],k[24];U32 h;int i;if(!b)return;
 if(!fgets(line,sizeof(line),b)||sscanf(line,"RB %d",&base_rb)!=1){base_rb=0;fclose(b);return;}if(base_rb!=rb_every){fclose(b);return;} /* v2.1: made with another RB: not compared */
 base_found=1;while(fgets(line,sizeof(line),b))if(sscanf(line,"%23s %lx",k,&h)==2&&(i=bfind(k))>=0){bold[i]=h;bhas[i]|=1;}fclose(b);}
static void base_save(void){FILE *b=fopen("VXCRK21.BAS","w");int i;if(!b)return;fprintf(b,"RB %d\n",rb_every);for(i=0;i<nbase;i++)if(bhas[i])fprintf(b,"%s %08lX\n",bkey[i],(bhas[i]&2)?bnew[i]:bold[i]);fclose(b);}
static const char *base_note(const char *code,U32 h){char k[24];int i;sprintf(k,"%.2s%d_%.12s",api_now,bpp_now,code);i=bfind(k);if(i<0)return "";
 bnew[i]=h;bhas[i]|=2;if(!base_found||base_force)return "";if(!(bhas[i]&1))return "  [new: not in the baseline]";if(bold[i]!=h){n_changed++;return "  [picture changed since the baseline]";}return "";}
static void where(RES *r) {
 int k;
 if(r->first_bad>=0&&r->nframes>1)say("      first bad frame: %d\n",r->first_bad);
 if(r->holes&&r->two!=5){say("      holes within 32 pixels of a screen edge: %ld of %ld; first at",r->hedge,r->holes);for(k=0;k<r->nh;k++)say(" (%d,%d)",r->hx[k],r->hy[k]);say("\n");}
 if(r->miss){if(r->two>=5)say("      %s: %ld; first at",misslabel(r->two),r->miss);else say("      %s within 32 pixels of an edge: %ld of %ld; first at",misslabel(r->two),r->medge,r->miss);for(k=0;k<r->nm;k++)say(" (%d,%d)",r->mx[k],r->my[k]);say("\n");}
 if(r->colr){say("      colour differences (covered, the colour a little off): %ld",r->colr);if(r->nframes>1)say(" in %d frames",r->cframes);say("; first at");for(k=0;k<r->nc;k++)say(" (%d,%d)",r->cx[k],r->cy[k]);say("\n");}
}
static void finish(RES *r,const char *code) {
 int bad=r->holes||r->miss||r->green,two=r->two;const char *bn,*mk=bad?"** ":r->colr?"~  ":"";char cd[48];
 if(g_stop||g_lost){say("  %-4s %-50s cut short (%s)\n",code,r->name,g_stop?"stopped":"the device was lost");return;}
 bn=base_note(code,r->hash);
 n_var++;if(bad)n_bad++;else if(r->colr)n_col++;
 cd[0]=0;if(r->colr)sprintf(cd,", colour differences %ld",r->colr);
 if(two==5){if(bad)n_leak++;say("  %-4s %-50s %s%d/%d frames bad, drawn outside %ld, frames with nothing inside %ld%s\n",code,r->name,mk,r->frames_bad,r->nframes,r->miss,r->holes,bn);}
 else if(two==6){if(bad)n_other++;say("  %-4s %-50s %s%ld pixels wrong%s%s\n",code,r->name,mk,r->miss,cd,bn);}
 else{if(r->holes)n_holes++;if(r->miss){if(two==3)n_wrong++;else if(two==4)n_twice++;else n_miss++;}if(r->green)n_seam++;
  say("  %-4s %-50s %s%d/%d frames bad, holes %ld, %s %ld%s%s%s%s%s\n",code,r->name,mk,r->frames_bad,r->nframes,r->holes,misslabel(two),r->miss,cd,
   two==0?" (one pass)":two==4?(r->kind==K_SLIVER?" (additive, holes only: thinner than a sub-pixel step)":" (additive)"):"",r->seam?(r->green?", TEXTURE SEAM PIXELS":", seams 0"):"",
   (!r->sky_ok&&r->kind!=K_SCRBIG&&r->kind!=K_BIG&&r->kind!=K_SCRHUGE)?(two==4?"  [nothing black outside the mesh: the read-back may be wrong]":"  [no magenta outside the mesh: the read-back may be wrong]"):"",bn);}
 where(r);
}
/* ------------------------------------------------------------------------ v1.5: the viewport check and the one-frame checks */
#define VI 51 /* the viewport (or scissor) is 51 pixels in from every edge */
static void check_leak(RES *r,int f) {
 long out=0,in=0;int i;
 r->hash=fhash(r->hash,rgb,(long)sizeof(rgb));
 for(i=0;i<W*H;i++){int x=i%W,y=i/W;const BYTE *p=rgb+i*3;
  if(is_hole(p))continue;
  if(x>=VI&&x<W-VI&&y>=VI&&y<H-VI)in++;else{out++;if(r->nm<4){r->mx[r->nm]=x;r->my[r->nm]=y;r->nm++;}}}
 r->miss+=out;if(in<100)r->holes++;
 if(out||in<100){if(r->first_bad<0)r->first_bad=f;r->frames_bad++;}
}
static void start_static(RES *r,const char *name){start(r,name,K_SCR,6);r->nframes=1;}
static void bad_px(RES *r,int x,int y){r->miss++;if(r->nm<4){r->mx[r->nm]=x;r->my[r->nm]=y;r->nm++;}}
static void done_static(RES *r,const char *code){
 r->hash=fhash(r->hash,rgb,(long)sizeof(rgb));
 if(r->miss){r->frames_bad=1;r->first_bad=0;sprintf(tagbuf,"%s%d_%s",api_now,bpp_now,code);save_bmp(tagbuf);}
 finish(r,code);
}
/* V1: six 62 x 62 quads, pixel (X+i, Y+j) at the centre of texel (1+i, 1+j) of the checker: 16 or 240 grey, nothing else */
static const int QX[6]={40,301,517,77,250,560},QY[6]={40,77,40,390,220,400};
static void check_texels(RES *r){int q,i,j;
 for(q=0;q<6;q++)for(j=0;j<62;j++)for(i=0;i<62;i++){const BYTE *p=rgb+((QY[q]+j)*W+QX[q]+i)*3;int want=((1+i)^(1+j))&1?240:16;
  if(abs(p[0]-want)>24||abs(p[1]-want)>24||abs(p[2]-want)>24)bad_px(r,QX[q]+i,QY[q]+j);}}
/* V2: the second quad (100..540 x 100..380) must be its vertex colour 40 C0 80 */
static void check_plain(RES *r){int x,y;
 for(y=104;y<376;y++)for(x=104;x<536;x++){const BYTE *p=rgb+(y*W+x)*3;int d=abs(p[0]-0x40),e=abs(p[1]-0xC0),k=abs(p[2]-0x80);if(e>d)d=e;if(k>d)d=k;
  if(d>40)bad_px(r,x,y);else if(d>12)col_px(r,x,y);}}
/* V3, V4: 64 quads in an 8 x 8 grid, quad q in palette colour (column + 3 row) mod 8; its middle 20 x 20 pixels are checked */
static void quad_rect(int q,float *x0,float *y0,float *x1,float *y1){*x0=(float)(64+(q%8)*64+4);*x1=*x0+56;*y0=(float)(32+(q/8)*52+4);*y1=*y0+44;}
static U32 quad_col(int q){return pal[((q%8)+3*(q/8))&7];}
static void check_quads(RES *r){int q,x,y;
 for(q=0;q<64;q++){float x0,y0,x1,y1;int cx,cy;quad_rect(q,&x0,&y0,&x1,&y1);cx=(int)(x0+x1)/2;cy=(int)(y0+y1)/2;
  for(y=cy-10;y<cy+10;y++)for(x=cx-10;x<cx+10;x++)if(nearest(rgb+(y*W+x)*3)!=(((q%8)+3*(q/8))&7))bad_px(r,x,y);}}
static void sv_quad(SV *v,float x0,float y0,float x1,float y1,U32 c){int i;v[0].x=x0;v[0].y=y0;v[1].x=x1;v[1].y=y0;v[2].x=x0;v[2].y=y1;v[3].x=x1;v[3].y=y1;
 for(i=0;i<4;i++){v[i].z=0.5f;v[i].rhw=1;v[i].c=c;}}
/* a V1 quad, pre-transformed for Direct3D (pixel centres on whole numbers: the edges half a pixel out) */
static void tex_quad(TSV *v,int q){float x0=(float)QX[q]-0.5f,y0=(float)QY[q]-0.5f,a=1.0f/64,b=63.0f/64;int i;
 v[0].x=x0;v[0].y=y0;v[0].u=a;v[0].v=a;v[1].x=x0+62;v[1].y=y0;v[1].u=b;v[1].v=a;v[2].x=x0;v[2].y=y0+62;v[2].u=a;v[2].v=b;v[3].x=x0+62;v[3].y=y0+62;v[3].u=b;v[3].v=b;
 for(i=0;i<4;i++){v[i].z=0.5f;v[i].rhw=1;v[i].c=0xFFFFFFFFUL;}}
/* the frame just drawn has to be in rgb[] (the caller reads it) */

/* ======================================================================== Direct3D 7 */
static IDirectDraw7 *dd;static IDirect3D7 *d3d;static IDirect3DDevice7 *dev;static IDirectDrawSurface7 *prim,*back,*zs,*tex7,*tex7b,*tex7s,*tex7w,*tex7c,*tex7a;static int tnl7;
static DDPIXELFORMAT zpick,tpick;static int zgot,tgot;
static HRESULT CALLBACK on_z(LPDDPIXELFORMAT f,LPVOID u){(void)u;if(f->dwFlags&DDPF_ZBUFFER){int want=bpp_now==16?16:24;
 if(!zgot||(f->dwZBufferBitDepth==(DWORD)want&&zpick.dwZBufferBitDepth!=(DWORD)want)||(f->dwZBufferBitDepth==32&&want==24&&zpick.dwZBufferBitDepth!=24)){zpick=*f;zgot=1;}}return D3DENUMRET_OK;}
static HRESULT CALLBACK on_t(LPDDPIXELFORMAT f,LPVOID u){(void)u;if((f->dwFlags&DDPF_RGB)&&!(f->dwFlags&(DDPF_PALETTEINDEXED8|DDPF_PALETTEINDEXED4|DDPF_PALETTEINDEXED2|DDPF_PALETTEINDEXED1))&&!(f->dwFlags&DDPF_FOURCC)&&!(f->dwFlags&DDPF_BUMPDUDV)){
 if(!tgot||(f->dwRGBBitCount==(DWORD)bpp_now&&tpick.dwRGBBitCount!=(DWORD)bpp_now)){tpick=*f;tgot=1;}}return D3DENUMRET_OK;}
static DWORD pack7(const DDPIXELFORMAT *f,U32 argb){DWORD m[4],c[4],k,o=0;m[0]=(f->dwFlags&DDPF_ALPHAPIXELS)?f->dwRGBAlphaBitMask:0;m[1]=f->dwRBitMask;m[2]=f->dwGBitMask;m[3]=f->dwBBitMask;
 c[0]=argb>>24;c[1]=(argb>>16)&255;c[2]=(argb>>8)&255;c[3]=argb&255;for(k=0;k<4;k++)if(m[k]){DWORD sh=0,b=0,mm=m[k];while(!(mm&1)){mm>>=1;sh++;}while(mm&1){mm>>=1;b++;}o|=((c[k]>>(8-b))<<sh)&m[k];}return o;}
static int ok7(const char *w,HRESULT hr){if(FAILED(hr)){say("    %s: %08lX\n",w,(U32)hr);return 0;}return 1;}
static void rs7(DWORD k,DWORD v){IDirect3DDevice7_SetRenderState(dev,(D3DRENDERSTATETYPE)k,v);}
static void ts7(DWORD s,DWORD k,DWORD v){IDirect3DDevice7_SetTextureStageState(dev,s,(D3DTEXTURESTAGESTATETYPE)k,v);}
static int surf_rgb(IDirectDrawSurface7 *s) {
 DDSURFACEDESC2 d;int x,y;memset(&d,0,sizeof(d));d.dwSize=sizeof(d);
 if(FAILED(IDirectDrawSurface7_Lock(s,0,&d,DDLOCK_WAIT|DDLOCK_READONLY,0)))return 0;
 for(y=0;y<H;y++){const BYTE *r=(const BYTE*)d.lpSurface+y*d.lPitch;BYTE *o=rgb+y*W*3;
  for(x=0;x<W;x++){if(d.ddpfPixelFormat.dwRGBBitCount==32){o[x*3]=r[x*4+2];o[x*3+1]=r[x*4+1];o[x*3+2]=r[x*4];}
   else{WORD w=((const WORD*)r)[x];DWORD R,G,B;if(d.ddpfPixelFormat.dwGBitMask==0x7E0){R=(w>>11)&31;G=(w>>5)&63;B=w&31;o[x*3+1]=(BYTE)((G<<2)|(G>>4));}
    else{R=(w>>10)&31;G=(w>>5)&31;B=w&31;o[x*3+1]=(BYTE)((G<<3)|(G>>2));}o[x*3]=(BYTE)((R<<3)|(R>>2));o[x*3+2]=(BYTE)((B<<3)|(B>>2));}}}
 IDirectDrawSurface7_Unlock(s,0);return 1;
}
static void d3d7_defaults(void) {
 rs7(D3DRENDERSTATE_ZENABLE,TRUE);rs7(D3DRENDERSTATE_ZWRITEENABLE,TRUE);rs7(D3DRENDERSTATE_ZFUNC,D3DCMP_LESSEQUAL);rs7(D3DRENDERSTATE_CULLMODE,D3DCULL_NONE);
 rs7(D3DRENDERSTATE_LIGHTING,FALSE);rs7(D3DRENDERSTATE_FOGENABLE,FALSE);rs7(D3DRENDERSTATE_ALPHABLENDENABLE,FALSE);rs7(D3DRENDERSTATE_DITHERENABLE,FALSE);
 rs7(D3DRENDERSTATE_SHADEMODE,D3DSHADE_GOURAUD);rs7(D3DRENDERSTATE_CLIPPING,TRUE);rs7(D3DRENDERSTATE_COLORVERTEX,TRUE);
 IDirect3DDevice7_SetTexture(dev,0,0);IDirect3DDevice7_SetTexture(dev,1,0);
 ts7(0,D3DTSS_COLOROP,D3DTOP_SELECTARG2);ts7(0,D3DTSS_COLORARG1,D3DTA_TEXTURE);ts7(0,D3DTSS_COLORARG2,D3DTA_DIFFUSE);ts7(0,D3DTSS_ALPHAOP,D3DTOP_SELECTARG2);ts7(0,D3DTSS_ALPHAARG2,D3DTA_DIFFUSE);
 ts7(0,D3DTSS_TEXCOORDINDEX,0);ts7(1,D3DTSS_COLOROP,D3DTOP_DISABLE);ts7(1,D3DTSS_ALPHAOP,D3DTOP_DISABLE);ts7(1,D3DTSS_TEXCOORDINDEX,1);
}
static U32 texel(int kind,int lv,int x,int y) {
 int sz=64>>lv;
 if(kind==1)return (((x>>3)^(y>>3))&1)?0xFFD0D0D0UL:0xFF989898UL;
 if(kind==2)return (lv<=2&&x>=sz/2)?0xFF00FF00UL:0xFFB0B0B0UL;
 if(kind==3)return 0xFFFFFFFFUL; /* v1.4: white (the textured EQUAL pass) */
 if(kind==4)return pal[((x>>3)+3*(y>>3))&7]; /* v1.4: the cell texture (8 x 8 cells; only level 0 is sampled) */
 if(kind==5)return (x==0||y==0||x==63||y==63)?0xFFFF0000UL:((x^y)&1)?0xFFF0F0F0UL:0xFF101010UL; /* v1.5: a 1-texel checker, red border (level 0) */
 return (((x>>2)^(y>>2)^lv)&1)?0xFFC8C8C8UL:0xFFA8A8A8UL;
}
static IDirectDrawSurface7 *make_tex7(int kind) {
 DDSURFACEDESC2 d;IDirectDrawSurface7 *t=0,*l,*n;int lv=0;
 if(!tgot)return 0;
 memset(&d,0,sizeof(d));d.dwSize=sizeof(d);d.dwFlags=DDSD_CAPS|DDSD_WIDTH|DDSD_HEIGHT|DDSD_PIXELFORMAT|DDSD_MIPMAPCOUNT;d.dwWidth=64;d.dwHeight=64;d.dwMipMapCount=7;
 d.ddsCaps.dwCaps=DDSCAPS_TEXTURE|DDSCAPS_MIPMAP|DDSCAPS_COMPLEX|DDSCAPS_VIDEOMEMORY;d.ddpfPixelFormat=tpick;
 if(!ok7("CreateSurface(texture)",IDirectDraw7_CreateSurface(dd,&d,&t,0)))return 0;
 l=t;IDirectDrawSurface7_AddRef(l);
 for(;;){DDSURFACEDESC2 s;DDSCAPS2 c;int x,y;memset(&s,0,sizeof(s));s.dwSize=sizeof(s);
  if(SUCCEEDED(IDirectDrawSurface7_Lock(l,0,&s,DDLOCK_WAIT,0))){for(y=0;y<(int)s.dwHeight;y++)for(x=0;x<(int)s.dwWidth;x++){DWORD v=pack7(&tpick,texel(kind,lv,x,y));
    BYTE *p=(BYTE*)s.lpSurface+y*s.lPitch+x*(tpick.dwRGBBitCount/8);if(tpick.dwRGBBitCount==32)memcpy(p,&v,4);else{WORD w=(WORD)v;memcpy(p,&w,2);}}IDirectDrawSurface7_Unlock(l,0);}
  memset(&c,0,sizeof(c));c.dwCaps=DDSCAPS_TEXTURE|DDSCAPS_MIPMAP;n=0;
  if(FAILED(IDirectDrawSurface7_GetAttachedSurface(l,&c,&n))||!n){IDirectDrawSurface7_Release(l);break;}
  IDirectDrawSurface7_Release(l);l=n;lv++;}
 return t;
}
static void light7(void){D3DLIGHT7 l;D3DMATERIAL7 m;memset(&l,0,sizeof(l));l.dltType=D3DLIGHT_DIRECTIONAL;l.dcvDiffuse.r=l.dcvDiffuse.g=l.dcvDiffuse.b=1;l.dcvDiffuse.a=1;
 l.dvDirection.x=0.3f;l.dvDirection.y=-1.0f;l.dvDirection.z=0.4f;IDirect3DDevice7_SetLight(dev,0,&l);IDirect3DDevice7_LightEnable(dev,0,TRUE);
 memset(&m,0,sizeof(m));m.dcvDiffuse.r=0.9f;m.dcvDiffuse.g=0.9f;m.dcvDiffuse.b=0.3f;m.dcvDiffuse.a=1;m.dcvAmbient.r=0.3f;m.dcvAmbient.g=0.3f;m.dcvAmbient.b=0.1f;
 IDirect3DDevice7_SetMaterial(dev,&m);rs7(D3DRENDERSTATE_AMBIENT,0xFF404040UL);rs7(D3DRENDERSTATE_LIGHTING,TRUE);rs7(D3DRENDERSTATE_DIFFUSEMATERIALSOURCE,D3DMCS_MATERIAL);}
static void fog7(void){rs7(D3DRENDERSTATE_FOGENABLE,TRUE);rs7(D3DRENDERSTATE_FOGCOLOR,0x00808080UL);rs7(D3DRENDERSTATE_FOGTABLEMODE,D3DFOG_NONE);
 rs7(D3DRENDERSTATE_FOGVERTEXMODE,D3DFOG_LINEAR);rs7(D3DRENDERSTATE_FOGSTART,f2dw(30.0f));rs7(D3DRENDERSTATE_FOGEND,f2dw(300.0f));rs7(D3DRENDERSTATE_RANGEFOGENABLE,FALSE);}
static void textures7(void){IDirect3DDevice7_SetTexture(dev,0,tex7);IDirect3DDevice7_SetTexture(dev,1,tex7);
 ts7(0,D3DTSS_COLOROP,D3DTOP_MODULATE);ts7(0,D3DTSS_COLORARG1,D3DTA_TEXTURE);ts7(0,D3DTSS_COLORARG2,D3DTA_DIFFUSE);ts7(0,D3DTSS_TEXCOORDINDEX,0);
 ts7(1,D3DTSS_COLOROP,D3DTOP_MODULATE);ts7(1,D3DTSS_COLORARG1,D3DTA_TEXTURE);ts7(1,D3DTSS_COLORARG2,D3DTA_CURRENT);ts7(1,D3DTSS_TEXCOORDINDEX,1);
 {int s;for(s=0;s<2;s++){ts7(s,D3DTSS_MAGFILTER,D3DTFG_LINEAR);ts7(s,D3DTSS_MINFILTER,D3DTFN_LINEAR);ts7(s,D3DTSS_MIPFILTER,D3DTFP_LINEAR);}}}
static IDirect3DVertexBuffer7 *vb7;
static HRESULT draw7(int k,int method) {
 MESH *m=&mesh[k];HRESULT hr=D3D_OK;int i,n=nverts(k),scr=k>=K_SCR;DWORD fvf=scr?SFVF:WFVF;void *v=scr?(void*)sv:(void*)wv,*vl=scr?(void*)svl:(void*)wvl;int st=scr?sizeof(SV):sizeof(WV);
 if(g_pre){fvf=TFVF;v=tsv;vl=tsvl;st=sizeof(TSV);}
 switch(method){
  case M_LIST:hr=IDirect3DDevice7_DrawPrimitive(dev,D3DPT_TRIANGLELIST,fvf,vl,(DWORD)(m->ntri*3),0);break;
  case M_TRI:for(i=0;i<m->ntri&&SUCCEEDED(hr);i++)hr=IDirect3DDevice7_DrawPrimitive(dev,D3DPT_TRIANGLELIST,fvf,(BYTE*)vl+i*3*st,3,0);break;
  case M_STRIP:for(i=0;i<m->ny&&SUCCEEDED(hr);i++)hr=IDirect3DDevice7_DrawIndexedPrimitive(dev,D3DPT_TRIANGLESTRIP,fvf,v,(DWORD)n,m->sx[i],(DWORD)(2*(m->nx+1)),0);break;
  case M_VB:hr=vb7?IDirect3DDevice7_DrawIndexedPrimitiveVB(dev,D3DPT_TRIANGLELIST,vb7,0,(DWORD)n,m->ix,(DWORD)(m->ntri*3),0):E_FAIL;break;
  default:hr=IDirect3DDevice7_DrawIndexedPrimitive(dev,D3DPT_TRIANGLELIST,fvf,v,(DWORD)n,m->ix,(DWORD)(m->ntri*3),0);}
 return hr;
}
static void run7(const char *code,const char *name,int k,int method,int s) {
 RES r;int f;HRESULT hr;float mv[16],mp[16];
 SKIP_OLD();
 start(&r,name,k,(s&S_TWO)!=0);if(s&(S_FLAT|S_TXC))r.two=3;if(s&S_ADD)r.two=4;
 if(((s&S_TEX)&&!tex7)||((s&S_TXC)&&!tex7c)||((s&S_TEXEQ)&&!tex7w)){say("  %-4s %-50s not run: no texture\n",code,name);n_skip++;return;}
 g_vmode=(s&S_FLAT)?1:(s&S_TXC)?2:0;g_pre=(s&S_PRE)!=0;g_add=(s&S_ADD)!=0;
 if(method==M_VB&&k<K_SCR){D3DVERTEXBUFFERDESC d;void *p;DWORD sz;memset(&d,0,sizeof(d));d.dwSize=sizeof(d);d.dwCaps=tnl7?D3DVBCAPS_WRITEONLY:D3DVBCAPS_SYSTEMMEMORY;d.dwFVF=WFVF;d.dwNumVertices=(DWORD)nverts(k);
  vb7=0;if(!ok7("CreateVertexBuffer",IDirect3D7_CreateVertexBuffer(d3d,&d,&vb7,0))){n_skip++;g_vmode=0;g_pre=0;g_add=0;return;}
  world_verts(k,0xFFFFFF00UL);if(SUCCEEDED(IDirect3DVertexBuffer7_Lock(vb7,DDLOCK_WAIT|DDLOCK_WRITEONLY,&p,&sz))){memcpy(p,wv,sizeof(WV)*nverts(k));IDirect3DVertexBuffer7_Unlock(vb7);}}
 for(f=0;f<FRAMES&&!g_stop&&!g_lost;f++){
  pump();if(g_stop||g_lost)break;d3d7_defaults();
  if(k<K_SCR){camera(f);view_m(mv);proj_m(mp);world_verts(k,0xFFFFFF00UL);if(g_pre)pre_verts(k);
   IDirect3DDevice7_SetTransform(dev,D3DTRANSFORMSTATE_WORLD,(D3DMATRIX*)ident);IDirect3DDevice7_SetTransform(dev,D3DTRANSFORMSTATE_VIEW,(D3DMATRIX*)mv);IDirect3DDevice7_SetTransform(dev,D3DTRANSFORMSTATE_PROJECTION,(D3DMATRIX*)mp);}
  else screen_verts(k,f,(s&S_SNAP)!=0);
  if(s&S_NOZ)rs7(D3DRENDERSTATE_ZENABLE,FALSE);
  if(s&S_FLAT)rs7(D3DRENDERSTATE_SHADEMODE,D3DSHADE_FLAT);
  if(s&S_TXC){IDirect3DDevice7_SetTexture(dev,0,tex7c);ts7(0,D3DTSS_COLOROP,D3DTOP_SELECTARG1);ts7(0,D3DTSS_COLORARG1,D3DTA_TEXTURE);
   ts7(0,D3DTSS_MAGFILTER,D3DTFG_POINT);ts7(0,D3DTSS_MINFILTER,D3DTFN_POINT);ts7(0,D3DTSS_MIPFILTER,D3DTFP_NONE);}
  if(s&S_CULL)rs7(D3DRENDERSTATE_CULLMODE,D3DCULL_CCW);
  if(s&S_LIT)light7();if(s&S_FOG)fog7();if(s&S_TEX)textures7();
  if(s&S_ADD){rs7(D3DRENDERSTATE_ZENABLE,FALSE);rs7(D3DRENDERSTATE_ALPHABLENDENABLE,TRUE);rs7(D3DRENDERSTATE_SRCBLEND,D3DBLEND_ONE);rs7(D3DRENDERSTATE_DESTBLEND,D3DBLEND_ONE);}
  IDirect3DDevice7_Clear(dev,0,0,D3DCLEAR_TARGET|D3DCLEAR_ZBUFFER,(s&S_ADD)?0xFF000000UL:0xFFFF00FFUL,1.0f,0);
  IDirect3DDevice7_BeginScene(dev);
  hr=draw7(k,method);
  if(SUCCEEDED(hr)&&(s&S_TWO)){rs7(D3DRENDERSTATE_ZWRITEENABLE,FALSE);rs7(D3DRENDERSTATE_ZFUNC,D3DCMP_EQUAL);rs7(D3DRENDERSTATE_TEXTUREFACTOR,0xFF00FFFFUL);
   ts7(0,D3DTSS_COLOROP,D3DTOP_SELECTARG1);ts7(0,D3DTSS_COLORARG1,D3DTA_TFACTOR);ts7(1,D3DTSS_COLOROP,D3DTOP_DISABLE);rs7(D3DRENDERSTATE_LIGHTING,FALSE);rs7(D3DRENDERSTATE_FOGENABLE,FALSE);
   if(s&S_TEXEQ){IDirect3DDevice7_SetTexture(dev,0,tex7w);ts7(0,D3DTSS_COLOROP,D3DTOP_MODULATE);ts7(0,D3DTSS_COLORARG1,D3DTA_TEXTURE);ts7(0,D3DTSS_COLORARG2,D3DTA_TFACTOR);
    ts7(0,D3DTSS_MAGFILTER,D3DTFG_POINT);ts7(0,D3DTSS_MINFILTER,D3DTFN_POINT);ts7(0,D3DTSS_MIPFILTER,D3DTFP_NONE);}
   hr=draw7(k,method);}
  IDirect3DDevice7_EndScene(dev);
  if(FAILED(hr)){lost_check();if(!g_lost){say("  %-4s %-50s draw failed: %08lX (frame %d)\n",code,name,(U32)hr,f);n_skip++;}break;}
  if(rd_frame(f)){lost_check();if(g_lost)break;if(!surf_rgb(back)){say("  %-4s %-50s the back buffer could not be read\n",code,name);n_skip++;break;}
  {int was=r.first_bad;check_any(&r,f,method,0);if(was<0&&r.first_bad>=0){sprintf(tagbuf,"%s%d_%s",api_now,bpp_now,code);save_bmp(tagbuf);}}}
  IDirectDrawSurface7_Flip(prim,0,DDFLIP_WAIT);
 }
 if(f==FRAMES||g_stop||g_lost)finish(&r,code);
 if(vb7){IDirect3DVertexBuffer7_Release(vb7);vb7=0;}
 g_vmode=0;g_pre=0;g_add=0;d3d7_defaults();
}
/* v1.5 W: the mesh through a viewport VI pixels in from every edge (cleared first through the whole screen): nothing may change outside */
static void run7v(const char *code,const char *name,int k) {
 RES r;int f;HRESULT hr=D3D_OK;float mv[16],mp[16];D3DVIEWPORT7 vf,vi;
 SKIP_OLD();
 start(&r,name,k,5);
 memset(&vf,0,sizeof(vf));vf.dwWidth=W;vf.dwHeight=H;vf.dvMaxZ=1;vi=vf;vi.dwX=VI;vi.dwY=VI;vi.dwWidth=W-2*VI;vi.dwHeight=H-2*VI;
 for(f=0;f<FRAMES&&!g_stop&&!g_lost;f++){
  pump();if(g_stop||g_lost)break;d3d7_defaults();camera(f);view_m(mv);proj_m(mp);world_verts(k,0xFFFFFF00UL);
  IDirect3DDevice7_SetTransform(dev,D3DTRANSFORMSTATE_WORLD,(D3DMATRIX*)ident);IDirect3DDevice7_SetTransform(dev,D3DTRANSFORMSTATE_VIEW,(D3DMATRIX*)mv);IDirect3DDevice7_SetTransform(dev,D3DTRANSFORMSTATE_PROJECTION,(D3DMATRIX*)mp);
  IDirect3DDevice7_SetViewport(dev,&vf);IDirect3DDevice7_Clear(dev,0,0,D3DCLEAR_TARGET|D3DCLEAR_ZBUFFER,0xFFFF00FFUL,1.0f,0);IDirect3DDevice7_SetViewport(dev,&vi);
  IDirect3DDevice7_BeginScene(dev);hr=draw7(k,M_IX);IDirect3DDevice7_EndScene(dev);IDirect3DDevice7_SetViewport(dev,&vf);
  if(FAILED(hr)){lost_check();if(!g_lost){say("  %-4s %-50s draw failed: %08lX (frame %d)\n",code,name,(U32)hr,f);n_skip++;}break;}
  if(rd_frame(f)){lost_check();if(g_lost)break;if(!surf_rgb(back)){say("  %-4s %-50s the back buffer could not be read\n",code,name);n_skip++;break;}
  {int was=r.first_bad;check_leak(&r,f);if(was<0&&r.first_bad>=0){sprintf(tagbuf,"%s%d_%s",api_now,bpp_now,code);save_bmp(tagbuf);}}}
  IDirectDrawSurface7_Flip(prim,0,DDFLIP_WAIT);
 }
 if(f==FRAMES||g_stop||g_lost)finish(&r,code);
 d3d7_defaults();
}
/* v1.5 V1-V4: one frame each, pre-transformed */
static int frame7(void){int ok=surf_rgb(back);IDirectDrawSurface7_Flip(prim,0,DDFLIP_WAIT);return ok;}
static void vb_quads7(const char *code,const char *name,int cap) {
 RES r;IDirect3DVertexBuffer7 *vb=0;D3DVERTEXBUFFERDESC d;int q,pos=0;HRESULT hr=D3D_OK;
 SKIP_OLD();
 start_static(&r,name);
 memset(&d,0,sizeof(d));d.dwSize=sizeof(d);d.dwCaps=tnl7?D3DVBCAPS_WRITEONLY:(D3DVBCAPS_SYSTEMMEMORY|D3DVBCAPS_WRITEONLY);d.dwFVF=SFVF;d.dwNumVertices=(DWORD)cap;
 if(FAILED(IDirect3D7_CreateVertexBuffer(d3d,&d,&vb,0))||!vb){say("  %-4s %-50s not run: no vertex buffer\n",code,name);n_skip++;return;}
 d3d7_defaults();rs7(D3DRENDERSTATE_ZENABLE,FALSE);
 IDirect3DDevice7_Clear(dev,0,0,D3DCLEAR_TARGET,0xFF000000UL,1.0f,0);IDirect3DDevice7_BeginScene(dev);
 for(q=0;q<64&&SUCCEEDED(hr);q++){void *p=0;DWORD sz=0,fl=DDLOCK_NOOVERWRITE;float x0,y0,x1,y1;
  if(pos+4>cap){pos=0;fl=DDLOCK_DISCARDCONTENTS;}if(cap==4)fl=DDLOCK_DISCARDCONTENTS;
  hr=IDirect3DVertexBuffer7_Lock(vb,DDLOCK_WAIT|DDLOCK_WRITEONLY|fl,&p,&sz);if(FAILED(hr)||!p)break;
  quad_rect(q,&x0,&y0,&x1,&y1);sv_quad((SV*)p+pos,x0,y0,x1,y1,quad_col(q));IDirect3DVertexBuffer7_Unlock(vb);
  hr=IDirect3DDevice7_DrawPrimitiveVB(dev,D3DPT_TRIANGLESTRIP,vb,(DWORD)pos,4,0);pos+=4;}
 IDirect3DDevice7_EndScene(dev);IDirect3DVertexBuffer7_Release(vb);
 if(FAILED(hr)){say("  %-4s %-50s draw failed: %08lX\n",code,name,(U32)hr);n_skip++;frame7();return;}
 if(!frame7()){n_skip++;return;}
 check_quads(&r);done_static(&r,code);
}
static void stat7(void) {
 RES r;int q;SV a[4],b[4];
 SKIP_OLD0();if(!code_wanted("V1"))return;res_say("V1");
 start_static(&r,"textures 1:1, linear: each pixel on its own texel");
 if(!tex7a){say("  %-4s %-50s not run: no texture\n","V1",r.name);n_skip++;}
 else{d3d7_defaults();rs7(D3DRENDERSTATE_ZENABLE,FALSE);IDirect3DDevice7_SetTexture(dev,0,tex7a);ts7(0,D3DTSS_COLOROP,D3DTOP_SELECTARG1);
  ts7(0,D3DTSS_MAGFILTER,D3DTFG_LINEAR);ts7(0,D3DTSS_MINFILTER,D3DTFN_LINEAR);ts7(0,D3DTSS_MIPFILTER,D3DTFP_NONE);ts7(0,D3DTSS_ADDRESS,D3DTADDRESS_CLAMP);
  IDirect3DDevice7_Clear(dev,0,0,D3DCLEAR_TARGET,0xFF000000UL,1.0f,0);IDirect3DDevice7_BeginScene(dev);
  for(q=0;q<6;q++){TSV v[4];tex_quad(v,q);IDirect3DDevice7_DrawPrimitive(dev,D3DPT_TRIANGLESTRIP,TFVF,v,4,0);}
  IDirect3DDevice7_EndScene(dev);ts7(0,D3DTSS_ADDRESS,D3DTADDRESS_WRAP);
  if(frame7()){check_texels(&r);done_static(&r,"V1");}else n_skip++;}
 start_static(&r,"state leak: fog, blending, texture on, then off");
 d3d7_defaults();rs7(D3DRENDERSTATE_ZENABLE,FALSE);IDirect3DDevice7_Clear(dev,0,0,D3DCLEAR_TARGET,0xFF000000UL,1.0f,0);IDirect3DDevice7_BeginScene(dev);
 rs7(D3DRENDERSTATE_FOGENABLE,TRUE);rs7(D3DRENDERSTATE_FOGCOLOR,0x00FF0000UL);rs7(D3DRENDERSTATE_FOGTABLEMODE,D3DFOG_LINEAR);rs7(D3DRENDERSTATE_FOGTABLESTART,f2dw(0.0f));rs7(D3DRENDERSTATE_FOGTABLEEND,f2dw(0.001f));
 rs7(D3DRENDERSTATE_ALPHABLENDENABLE,TRUE);rs7(D3DRENDERSTATE_SRCBLEND,D3DBLEND_ZERO);rs7(D3DRENDERSTATE_DESTBLEND,D3DBLEND_ONE);
 if(tex7a){IDirect3DDevice7_SetTexture(dev,0,tex7a);ts7(0,D3DTSS_COLOROP,D3DTOP_MODULATE);}
 sv_quad(a,10,10,40,40,0xFFFFFFFFUL);IDirect3DDevice7_DrawPrimitive(dev,D3DPT_TRIANGLESTRIP,SFVF,a,4,0);
 rs7(D3DRENDERSTATE_FOGENABLE,FALSE);rs7(D3DRENDERSTATE_ALPHABLENDENABLE,FALSE);IDirect3DDevice7_SetTexture(dev,0,0);ts7(0,D3DTSS_COLOROP,D3DTOP_SELECTARG2);
 sv_quad(b,100,100,540,380,0xFF40C080UL);IDirect3DDevice7_DrawPrimitive(dev,D3DPT_TRIANGLESTRIP,SFVF,b,4,0);
 IDirect3DDevice7_EndScene(dev);rs7(D3DRENDERSTATE_FOGTABLEMODE,D3DFOG_NONE);
 if(frame7()){check_plain(&r);done_static(&r,"V2");}else n_skip++;
 vb_quads7("V3","vertex buffer: DISCARD on every lock (64 quads)",4);
 vb_quads7("V4","vertex buffer: NOOVERWRITE, DISCARD when full",40);
 d3d7_defaults();
}
/* flavours: 0 plain, 1 one texture, 2 two textures, 3 lit, 4 fog, 5 a list (no indices), 6 strips, 7 the small vertex (XYZ, colour) */
static void tile_state7(int fl,int t,int tm) {
 d3d7_defaults();
 if(tm==TM_SEAM){IDirect3DDevice7_SetTexture(dev,0,tex7s);ts7(0,D3DTSS_COLOROP,D3DTOP_SELECTARG1);ts7(0,D3DTSS_MAGFILTER,D3DTFG_LINEAR);ts7(0,D3DTSS_MINFILTER,D3DTFN_LINEAR);ts7(0,D3DTSS_MIPFILTER,D3DTFP_LINEAR);return;}
 if(tm==TM_TEXSWAP)fl=1;
 if(fl==1){IDirect3DDevice7_SetTexture(dev,0,(tm==TM_TEXSWAP&&((t%TT+t/TT)&1))?tex7b:tex7);ts7(0,D3DTSS_COLOROP,D3DTOP_MODULATE);
  ts7(0,D3DTSS_MAGFILTER,D3DTFG_LINEAR);ts7(0,D3DTSS_MINFILTER,D3DTFN_LINEAR);ts7(0,D3DTSS_MIPFILTER,D3DTFP_LINEAR);}
 else if(fl==2){textures7();IDirect3DDevice7_SetTexture(dev,1,tex7b);}
 else if(fl==3)light7();else if(fl==4)fog7();
}
static HRESULT tile_draw7(int fl,int t,const TILE *ts,int tm) {
 int r;HRESULT hr=D3D_OK;if(tm!=TM_MIXED)fl=0;
 if(fl==5)return IDirect3DDevice7_DrawPrimitive(dev,D3DPT_TRIANGLELIST,WFVF,twl[t],TI,0);
 if(fl==6){for(r=0;r<TC&&SUCCEEDED(hr);r++)hr=IDirect3DDevice7_DrawIndexedPrimitive(dev,D3DPT_TRIANGLESTRIP,WFVF,twv[t],TV,(LPWORD)ts[t].ls[r],2*(TC+1),0);return hr;}
 if(fl==7)return IDirect3DDevice7_DrawIndexedPrimitive(dev,D3DPT_TRIANGLELIST,CFVF,twc[t],TV,(LPWORD)ts[t].li,TI,0);
 return IDirect3DDevice7_DrawIndexedPrimitive(dev,D3DPT_TRIANGLELIST,WFVF,twv[t],TV,(LPWORD)ts[t].li,TI,0);
}
static void run7t(const char *code,const char *name,int k,int tm,int two) {
 RES r;int f,t,salt=(int)(code[1]+code[0]);HRESULT hr=D3D_OK;float mv[16],mp[16];TILE *ts=tiles_of(k);
 SKIP_OLD();
 start(&r,name,k,two?1:0);r.seam=tm==TM_SEAM;
 if((tm==TM_SEAM&&!tex7s)||(tm!=TM_SAME&&(!tex7||!tex7b))){say("  %-4s %-50s not run: no texture\n",code,name);n_skip++;return;}
 for(f=0;f<FRAMES&&SUCCEEDED(hr)&&!g_stop&&!g_lost;f++){
  pump();if(g_stop||g_lost)break;d3d7_defaults();camera(f);view_m(mv);proj_m(mp);world_verts(k,0xFFFFFF00UL);tile_verts(k,tm==TM_SEAM);
  IDirect3DDevice7_SetTransform(dev,D3DTRANSFORMSTATE_WORLD,(D3DMATRIX*)ident);IDirect3DDevice7_SetTransform(dev,D3DTRANSFORMSTATE_VIEW,(D3DMATRIX*)mv);IDirect3DDevice7_SetTransform(dev,D3DTRANSFORMSTATE_PROJECTION,(D3DMATRIX*)mp);
  IDirect3DDevice7_Clear(dev,0,0,D3DCLEAR_TARGET|D3DCLEAR_ZBUFFER,0xFFFF00FFUL,1.0f,0);
  IDirect3DDevice7_BeginScene(dev);
  for(t=0;t<NT&&SUCCEEDED(hr);t++){int fl=tm==TM_MIXED?flav(t,salt):0;
   tile_state7(fl,t,tm);hr=tile_draw7(fl,t,ts,tm);
   if(SUCCEEDED(hr)&&two){d3d7_defaults();rs7(D3DRENDERSTATE_ZWRITEENABLE,FALSE);rs7(D3DRENDERSTATE_ZFUNC,D3DCMP_EQUAL);rs7(D3DRENDERSTATE_TEXTUREFACTOR,0xFF00FFFFUL);
    ts7(0,D3DTSS_COLOROP,D3DTOP_SELECTARG1);ts7(0,D3DTSS_COLORARG1,D3DTA_TFACTOR);hr=tile_draw7(fl,t,ts,tm);}}
  IDirect3DDevice7_EndScene(dev);
  if(FAILED(hr)){lost_check();if(!g_lost){say("  %-4s %-50s draw failed: %08lX (frame %d)\n",code,name,(U32)hr,f);n_skip++;}break;}
  if(rd_frame(f)){lost_check();if(g_lost)break;if(!surf_rgb(back)){say("  %-4s %-50s the back buffer could not be read\n",code,name);n_skip++;hr=E_FAIL;break;}
  {int was=r.first_bad;check(&r,f);if(was<0&&r.first_bad>=0){sprintf(tagbuf,"%s%d_%s",api_now,bpp_now,code);save_bmp(tagbuf);}}}
  IDirectDrawSurface7_Flip(prim,0,DDFLIP_WAIT);
 }
 if(SUCCEEDED(hr)||g_stop||g_lost)finish(&r,code);
 d3d7_defaults();
}
static void teardown7(void){if(tex7){IDirectDrawSurface7_Release(tex7);tex7=0;}if(tex7b){IDirectDrawSurface7_Release(tex7b);tex7b=0;}if(tex7s){IDirectDrawSurface7_Release(tex7s);tex7s=0;}
 if(tex7w){IDirectDrawSurface7_Release(tex7w);tex7w=0;}if(tex7c){IDirectDrawSurface7_Release(tex7c);tex7c=0;}if(tex7a){IDirectDrawSurface7_Release(tex7a);tex7a=0;}if(dev){IDirect3DDevice7_Release(dev);dev=0;}if(zs){if(back)IDirectDrawSurface7_DeleteAttachedSurface(back,0,zs);IDirectDrawSurface7_Release(zs);zs=0;} /* v1.7B: detached first */
 if(back){IDirectDrawSurface7_Release(back);back=0;}if(prim){IDirectDrawSurface7_Release(prim);prim=0;}if(d3d){IDirect3D7_Release(d3d);d3d=0;}
 if(dd){IDirectDraw7_RestoreDisplayMode(dd);IDirectDraw7_SetCooperativeLevel(dd,wnd,DDSCL_NORMAL);IDirectDraw7_Release(dd);dd=0;}pump();}
static int fresh_window(void);
static void suite7(int bpp,int tnl) {
 HRESULT (WINAPI *create)(GUID *,void **,REFIID,IUnknown *);DDSURFACEDESC2 s;DDSCAPS2 c;D3DVIEWPORT7 vp;D3DDEVICEDESC7 caps;
 n_bmp=0;bpp_now=bpp;tnl7=tnl;api_now=tnl?"7T":"7H";
 say("\n== Direct3D 7, %s device, %dx%d %d bits\n",tnl?"T&L HAL (the driver's T&L)":"HAL (the runtime's T&L)",W,H,bpp);fpu_say("at the start");
 g_lost=0;if(!fresh_window()){say("  no window\n");n_skip++;return;}
 create=(HRESULT (WINAPI *)(GUID *,void **,REFIID,IUnknown *))(mod_ddraw()?GetProcAddress(h_ddraw,"DirectDrawCreateEx"):0);
 if(!create||!ok7("DirectDrawCreateEx",create(0,(void**)&dd,&iid_dd7,0))){n_skip++;return;}
 if(!ok7("SetCooperativeLevel",IDirectDraw7_SetCooperativeLevel(dd,wnd,DDSCL_EXCLUSIVE|DDSCL_FULLSCREEN))||!ok7("SetDisplayMode",IDirectDraw7_SetDisplayMode(dd,W,H,(DWORD)bpp,0,0))||
    !ok7("QueryInterface(IDirect3D7)",IDirectDraw7_QueryInterface(dd,&IID_IDirect3D7,(void**)&d3d))){teardown7();n_skip++;return;}
 memset(&s,0,sizeof(s));s.dwSize=sizeof(s);s.dwFlags=DDSD_CAPS|DDSD_BACKBUFFERCOUNT;s.dwBackBufferCount=1;s.ddsCaps.dwCaps=DDSCAPS_PRIMARYSURFACE|DDSCAPS_FLIP|DDSCAPS_COMPLEX|DDSCAPS_3DDEVICE;
 if(!ok7("CreateSurface(primary)",IDirectDraw7_CreateSurface(dd,&s,&prim,0))){teardown7();n_skip++;return;}
 memset(&c,0,sizeof(c));c.dwCaps=DDSCAPS_BACKBUFFER;if(!ok7("GetAttachedSurface(back)",IDirectDrawSurface7_GetAttachedSurface(prim,&c,&back))){teardown7();n_skip++;return;}
 zgot=0;IDirect3D7_EnumZBufferFormats(d3d,tnl?&IID_IDirect3DTnLHalDevice:&IID_IDirect3DHALDevice,on_z,0);
 if(zgot){memset(&s,0,sizeof(s));s.dwSize=sizeof(s);s.dwFlags=DDSD_CAPS|DDSD_WIDTH|DDSD_HEIGHT|DDSD_PIXELFORMAT;s.dwWidth=W;s.dwHeight=H;s.ddsCaps.dwCaps=DDSCAPS_ZBUFFER|DDSCAPS_VIDEOMEMORY;s.ddpfPixelFormat=zpick;
  if(ok7("CreateSurface(depth)",IDirectDraw7_CreateSurface(dd,&s,&zs,0)))ok7("AddAttachedSurface(depth)",IDirectDrawSurface7_AddAttachedSurface(back,zs));}
 say("  depth buffer: %s %lu bits\n",zs?"yes,":"none:",zgot?(U32)zpick.dwZBufferBitDepth:0UL);
 if(!ok7("CreateDevice",IDirect3D7_CreateDevice(d3d,tnl?&IID_IDirect3DTnLHalDevice:&IID_IDirect3DHALDevice,back,&dev))){say("  (this device is not offered)\n");teardown7();n_skip++;return;}
 memset(&caps,0,sizeof(caps));IDirect3DDevice7_GetCaps(dev,&caps);
 say("  device caps %08lX, guard band %g %g %g %g, raster caps %08lX\n",(U32)caps.dwDevCaps,caps.dvGuardBandLeft,caps.dvGuardBandTop,caps.dvGuardBandRight,caps.dvGuardBandBottom,(U32)caps.dpcTriCaps.dwRasterCaps);
 memset(&vp,0,sizeof(vp));vp.dwWidth=W;vp.dwHeight=H;vp.dvMaxZ=1;IDirect3DDevice7_SetViewport(dev,&vp);
 tgot=0;IDirect3DDevice7_EnumTextureFormats(dev,on_t,0);tex7=make_tex7(0);tex7b=make_tex7(1);tex7s=make_tex7(2);tex7w=make_tex7(3);tex7c=make_tex7(4);tex7a=make_tex7(5);
 if(!tnl){ /* the screen meshes once (the device type does not matter for them) */
  run7("A","screen: list, one call",K_SCR,M_LIST,0);run7("B","screen: indexed",K_SCR,M_IX,0);run7("C","screen: indexed, on the 1/16 grid",K_SCR,M_IX,S_SNAP);
  run7("D","screen: indexed, culling on",K_SCR,M_IX,S_CULL);run7("E","screen: one call per triangle",K_SCR,M_TRI,0);run7("F","screen: slivers",K_SCRSL,M_IX,0);
  run7("G","screen: larger than the screen",K_SCRBIG,M_IX,0);run7("J","screen: two passes, depth EQUAL",K_SCR,M_IX,S_TWO);run7("K","screen: depth off",K_SCR,M_IX,S_NOZ);}
 run7("H1","floor: indexed",K_FLOOR,M_IX,0);run7("H2","floor: list",K_FLOOR,M_LIST,0);run7("H3","floor: one call per triangle",K_FLOOR,M_TRI,0);
 run7("H4","floor: strips",K_FLOOR,M_STRIP,0);run7("H5","floor: vertex buffer",K_FLOOR,M_VB,0);run7("H6","floor: culling on",K_FLOOR,M_IX,S_CULL);
 run7("H7","floor: two passes, depth EQUAL",K_FLOOR,M_IX,S_TWO);run7("H8","floor: lit",K_FLOOR,M_IX,S_LIT);run7("H9","floor: vertex fog",K_FLOOR,M_IX,S_FOG);
 run7("H10","floor: two textures",K_FLOOR,M_IX,S_TEX);run7("H11","floor: textures, two passes EQUAL",K_FLOOR,M_IX,S_TEX|S_TWO);run7("H12","floor: strips, two passes EQUAL",K_FLOOR,M_STRIP,S_TWO);
 run7("I1","big floor (near, far, edges): indexed",K_BIG,M_IX,0);run7("I2","big floor: two passes EQUAL",K_BIG,M_IX,S_TWO);run7("I3","big floor: vertex buffer",K_BIG,M_VB,0);
 run7("I4","big floor: list",K_BIG,M_LIST,0);run7("I5","big floor: culling, lit, fog",K_BIG,M_IX,S_CULL|S_LIT|S_FOG);
 run7("S1","sliver floor: indexed",K_SLIVER,M_IX,0);run7("S2","sliver floor: two passes EQUAL",K_SLIVER,M_IX,S_TWO);
 run7t("T1","tiles: a draw each, all the same state",K_FLOOR,TM_SAME,0);run7t("T2","tiles: neighbours in other states, formats, paths",K_FLOOR,TM_MIXED,0);
 run7t("T3","tiles: mixed, each with its EQUAL pass",K_FLOOR,TM_MIXED,1);run7t("T4","tiles: textures swapped between neighbours",K_FLOOR,TM_TEXSWAP,0);
 run7t("T9","big floor tiles: mixed (clipped tile by tile)",K_BIG,TM_MIXED,0);run7t("T10","big floor tiles: mixed, EQUAL passes",K_BIG,TM_MIXED,1);
 run7t("TS","tiles: texture seam check",K_FLOOR,TM_SEAM,0);
 cur_new=1; /* v1.4 */
 if(!tnl){run7("P1","screen: flat shading, list",K_SCR,M_LIST,S_FLAT);run7("P2","screen: flat, indexed",K_SCR,M_IX,S_FLAT);
  run7("P3","screen: flat, strips",K_SCR,M_STRIP,S_FLAT);run7("P4","screen: flat, one call per triangle",K_SCR,M_TRI,S_FLAT);
  run7("P5","screen: flat, indexed, culling on",K_SCR,M_IX,S_FLAT|S_CULL);run7("P6","screen past the band: flat, indexed",K_SCRHUGE,M_IX,S_FLAT);
  run7("X1","floor past the band, pre-transformed: textured",K_WIDE,M_IX,S_TXC|S_PRE);}
 run7("P7","floor: flat, indexed",K_FLOOR,M_IX,S_FLAT);run7("P8","floor: flat, list",K_FLOOR,M_LIST,S_FLAT);run7("P9","floor: flat, strips",K_FLOOR,M_STRIP,S_FLAT);
 run7("P10","floor: flat, vertex buffer",K_FLOOR,M_VB,S_FLAT);run7("P11","floor: flat, culling on",K_FLOOR,M_IX,S_FLAT|S_CULL);
 run7("X2","wide floor past the band: textured, indexed",K_WIDE,M_IX,S_TXC);run7("X3","wide floor: textured, list",K_WIDE,M_LIST,S_TXC);
 run7("X4","wide floor: textured, strips",K_WIDE,M_STRIP,S_TXC);run7("X5","wide floor: textured, vertex buffer",K_WIDE,M_VB,S_TXC);
 run7("H13","floor: untextured, then a textured EQUAL pass",K_FLOOR,M_IX,S_TWO|S_TEXEQ);
 cur_new=2; /* v1.5 */
 run7("O1","floor: additive (each pixel once), indexed",K_FLOOR,M_IX,S_ADD);run7("O2","floor: additive, strips",K_FLOOR,M_STRIP,S_ADD);
 run7("O3","big floor: additive, indexed",K_BIG,M_IX,S_ADD);run7("O4","big floor: additive, list",K_BIG,M_LIST,S_ADD);
 run7("O5","sliver floor: additive",K_SLIVER,M_IX,S_ADD);run7("O6","wide floor past the band: additive",K_WIDE,M_IX,S_ADD);
 if(!tnl){run7("O7","screen: additive, indexed",K_SCR,M_IX,S_ADD);run7("O8","screen: additive, slivers",K_SCRSL,M_IX,S_ADD);
  run7("O9","screen past the band: additive",K_SCRHUGE,M_IX,S_ADD);run7("O10","screen: additive, on the 1/16 grid",K_SCR,M_IX,S_ADD|S_SNAP);}
 run7v("W1","big floor through a smaller viewport",K_BIG);run7v("W2","wide floor through a smaller viewport",K_WIDE);
 stat7();
 cur_new=0;
 teardown7();
}

/* ======================================================================== Direct3D 8 (through its vtable, as VXDX8) */
#define VT(o,i) (((void**)(*(void***)(o)))[i])
typedef HRESULT (__stdcall *F0)(void*);typedef HRESULT (__stdcall *F1)(void*,U32);typedef HRESULT (__stdcall *F2)(void*,U32,U32);
typedef HRESULT (__stdcall *F2P)(void*,U32,void*);typedef HRESULT (__stdcall *F3)(void*,U32,U32,U32);typedef HRESULT (__stdcall *F3P)(void*,U32,U32,void*);
enum {D8_REL=2,D8_CAPS=13,D8_CREATEDEV=15};
enum {V8_PRESENT=15,V8_BACKBUF=16,V8_CREATETEX=20,V8_CREATEVB=23,V8_CREATEIB=24,V8_BEGIN=34,V8_END=35,V8_CLEAR=36,V8_SETTRANSFORM=37,V8_SETMATERIAL=42,V8_SETLIGHT=44,V8_LIGHTENABLE=46,
      V8_SETVP=40,V8_SETRS=50,V8_SETTEX=61,V8_SETTSS=63,V8_DRAW=70,V8_DRAWIX=71,V8_DRAWUP=72,V8_DRAWIXUP=73,V8_SETVS=76,V8_SETSTREAM=83,V8_SETINDICES=85};
typedef struct {U32 bw,bh,bfmt,bcount,ms,swap;HWND wnd;U32 windowed,autoz,zfmt,flags,rate,interval;} PP8;
typedef struct {long pitch;void *bits;} LR8;
static void *d8,*dev8,*vb8,*ib8,*tex8,*tex8b,*tex8s,*tex8w,*tex8c,*tex8a;static int sw8;
typedef struct {U32 x,y,w,h;float mn,mx;} VP8;
static void vp8(U32 x,U32 y,U32 w,U32 h){VP8 v;v.x=x;v.y=y;v.w=w;v.h=h;v.mn=0;v.mx=1;((HRESULT(__stdcall*)(void*,VP8*))VT(dev8,V8_SETVP))(dev8,&v);}
static void rs8(U32 k,U32 v){((F2)VT(dev8,V8_SETRS))(dev8,k,v);}
static void ts8(U32 s,U32 k,U32 v){((F3)VT(dev8,V8_SETTSS))(dev8,s,k,v);}
static void rel8(void *o){if(o)((F0)VT(o,D8_REL))(o);}
static void d3d8_defaults(void) {
 rs8(7,1);rs8(14,1);rs8(23,4);rs8(22,1);rs8(137,0);rs8(28,0);rs8(27,0);rs8(26,0);rs8(9,2);rs8(136,1);rs8(141,1);
 ((F2P)VT(dev8,V8_SETTEX))(dev8,0,0);((F2P)VT(dev8,V8_SETTEX))(dev8,1,0);
 ts8(0,1,3);ts8(0,2,2);ts8(0,3,0);ts8(0,4,3);ts8(0,6,0);ts8(0,11,0);ts8(1,1,1);ts8(1,4,1);ts8(1,11,1);
}
static int bb8_rgb(void) {
 void *bb=0;LR8 lr;int x,y;U32 fmt=bpp_now==16?23:22;
 if(((HRESULT(__stdcall*)(void*,U32,U32,void**))VT(dev8,V8_BACKBUF))(dev8,0,0,&bb)||!bb)return 0;
 if(((HRESULT(__stdcall*)(void*,LR8*,void*,U32))VT(bb,9))(bb,&lr,0,0x10)){rel8(bb);return 0;}
 for(y=0;y<H;y++){const BYTE *r=(const BYTE*)lr.bits+y*lr.pitch;BYTE *o=rgb+y*W*3;
  for(x=0;x<W;x++){if(fmt==22){o[x*3]=r[x*4+2];o[x*3+1]=r[x*4+1];o[x*3+2]=r[x*4];}
   else{WORD w=((const WORD*)r)[x];DWORD R=(w>>11)&31,G=(w>>5)&63,B=w&31;o[x*3]=(BYTE)((R<<3)|(R>>2));o[x*3+1]=(BYTE)((G<<2)|(G>>4));o[x*3+2]=(BYTE)((B<<3)|(B>>2));}}}
 ((F0)VT(bb,10))(bb);rel8(bb);return 1;
}
static HRESULT draw8(int k,int method) {
 MESH *m=&mesh[k];HRESULT hr=0;int i,n=nverts(k),scr=k>=K_SCR;U32 st=scr?sizeof(SV):sizeof(WV);void *v=scr?(void*)sv:(void*)wv;
 typedef HRESULT (__stdcall *IXUP)(void*,U32,U32,U32,U32,const void*,U32,const void*,U32);
 if(g_pre){((F1)VT(dev8,V8_SETVS))(dev8,TFVF);return ((IXUP)VT(dev8,V8_DRAWIXUP))(dev8,4,0,(U32)n,(U32)m->ntri,m->ix,101,tsv,sizeof(TSV));}
 ((F1)VT(dev8,V8_SETVS))(dev8,scr?SFVF:WFVF);
 switch(method){
  case M_VB:((F3)VT(dev8,V8_SETSTREAM))(dev8,0,(U32)vb8,st);((F2)VT(dev8,V8_SETINDICES))(dev8,(U32)ib8,0);
   hr=((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32))VT(dev8,V8_DRAWIX))(dev8,4,0,(U32)n,0,(U32)m->ntri);break;
  case M_STRIP:for(i=0;i<m->ny&&!hr;i++)hr=((IXUP)VT(dev8,V8_DRAWIXUP))(dev8,5,0,(U32)n,(U32)(2*m->nx),m->sx[i],101,v,st);break;
  case M_LIST:hr=((HRESULT(__stdcall*)(void*,U32,U32,const void*,U32))VT(dev8,V8_DRAWUP))(dev8,4,(U32)m->ntri,scr?(void*)svl:(void*)wvl,st);break;
  default:hr=((IXUP)VT(dev8,V8_DRAWIXUP))(dev8,4,0,(U32)n,(U32)m->ntri,m->ix,101,v,st);}
 return hr;
}
static void run8(const char *code,const char *name,int k,int method,int s) {
 RES r;int f;HRESULT hr;float mv[16],mp[16];
 SKIP_OLD();
 start(&r,name,k,(s&S_TWO)!=0);if(s&(S_FLAT|S_TXC))r.two=3;if(s&S_ADD)r.two=4;
 if(((s&S_TEX)&&!tex8)||((s&S_TXC)&&!tex8c)||((s&S_TEXEQ)&&!tex8w)){say("  %-4s %-50s not run: no texture\n",code,name);n_skip++;return;}
 g_vmode=(s&S_FLAT)?1:(s&S_TXC)?2:0;g_pre=(s&S_PRE)!=0;g_add=(s&S_ADD)!=0;
 if(method==M_VB){U32 vbytes=(U32)(sizeof(WV)*nverts(k)),ibytes=(U32)(mesh[k].ntri*6);BYTE *p=0;U32 use=8|(sw8?0x10:0);
  vb8=ib8=0;world_verts(k,0xFFFFFF00UL);
  if(((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,void**))VT(dev8,V8_CREATEVB))(dev8,vbytes,use,WFVF,0,&vb8)||!vb8||
     ((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,void**))VT(dev8,V8_CREATEIB))(dev8,ibytes,use,101,0,&ib8)||!ib8){say("  %-4s %-50s not run: buffers not made\n",code,name);rel8(vb8);rel8(ib8);vb8=ib8=0;n_skip++;g_vmode=0;g_pre=0;g_add=0;return;}
  if(!((HRESULT(__stdcall*)(void*,U32,U32,BYTE**,U32))VT(vb8,11))(vb8,0,0,&p,0)){memcpy(p,wv,vbytes);((F0)VT(vb8,12))(vb8);}
  if(!((HRESULT(__stdcall*)(void*,U32,U32,BYTE**,U32))VT(ib8,11))(ib8,0,0,&p,0)){memcpy(p,mesh[k].ix,ibytes);((F0)VT(ib8,12))(ib8);}}
 for(f=0;f<FRAMES&&!g_stop&&!g_lost;f++){
  pump();if(g_stop||g_lost)break;d3d8_defaults();
  if(k<K_SCR){camera(f);view_m(mv);proj_m(mp);world_verts(k,0xFFFFFF00UL);if(g_pre)pre_verts(k);
   ((F2P)VT(dev8,V8_SETTRANSFORM))(dev8,256,(void*)ident);((F2P)VT(dev8,V8_SETTRANSFORM))(dev8,2,mv);((F2P)VT(dev8,V8_SETTRANSFORM))(dev8,3,mp);}
  else screen_verts(k,f,(s&S_SNAP)!=0);
  if(s&S_NOZ)rs8(7,0);
  if(s&S_FLAT)rs8(9,1); /* D3DRS_SHADEMODE flat */
  if(s&S_TXC){((F2P)VT(dev8,V8_SETTEX))(dev8,0,tex8c);ts8(0,1,2);ts8(0,2,2);ts8(0,16,1);ts8(0,17,1);ts8(0,18,0);} /* SELECTARG1 texture; point, no mip */
  if(s&S_CULL)rs8(22,3);
  if(s&S_LIT){D3DLIGHT7 l;D3DMATERIAL7 mt;memset(&l,0,sizeof(l));l.dltType=D3DLIGHT_DIRECTIONAL;l.dcvDiffuse.r=l.dcvDiffuse.g=l.dcvDiffuse.b=l.dcvDiffuse.a=1;
   l.dvDirection.x=0.3f;l.dvDirection.y=-1;l.dvDirection.z=0.4f;((F2P)VT(dev8,V8_SETLIGHT))(dev8,0,&l);((F2)VT(dev8,V8_LIGHTENABLE))(dev8,0,1);
   memset(&mt,0,sizeof(mt));mt.dcvDiffuse.r=0.9f;mt.dcvDiffuse.g=0.9f;mt.dcvDiffuse.b=0.3f;mt.dcvDiffuse.a=1;mt.dcvAmbient.r=0.3f;mt.dcvAmbient.g=0.3f;mt.dcvAmbient.b=0.1f;
   ((HRESULT(__stdcall*)(void*,void*))VT(dev8,V8_SETMATERIAL))(dev8,&mt);
   rs8(139,0xFF404040UL);rs8(137,1);rs8(145,0);}
  if(s&S_FOG){rs8(28,1);rs8(34,0x00808080UL);rs8(35,0);rs8(140,3);rs8(36,f2dw(30.0f));rs8(37,f2dw(300.0f));rs8(48,0);}
  if(s&S_TEX){int t;((F2P)VT(dev8,V8_SETTEX))(dev8,0,tex8);((F2P)VT(dev8,V8_SETTEX))(dev8,1,tex8);ts8(0,1,4);ts8(0,2,2);ts8(0,3,0);ts8(0,11,0);ts8(1,1,4);ts8(1,2,2);ts8(1,3,1);ts8(1,11,1);
   for(t=0;t<2;t++){ts8((U32)t,16,2);ts8((U32)t,17,2);ts8((U32)t,18,2);}}
  if(s&S_ADD){rs8(7,0);rs8(27,1);rs8(19,2);rs8(20,2);} /* no depth; blending ONE + ONE */
  ((HRESULT(__stdcall*)(void*,U32,void*,U32,U32,float,U32))VT(dev8,V8_CLEAR))(dev8,0,0,3,(s&S_ADD)?0xFF000000UL:0xFFFF00FFUL,1.0f,0);
  ((F0)VT(dev8,V8_BEGIN))(dev8);
  hr=draw8(k,method);
  if(!hr&&(s&S_TWO)){rs8(14,0);rs8(23,3);rs8(60,0xFF00FFFFUL);ts8(0,1,2);ts8(0,2,3);ts8(1,1,1);rs8(137,0);rs8(28,0);
   if(s&S_TEXEQ){((F2P)VT(dev8,V8_SETTEX))(dev8,0,tex8w);ts8(0,1,4);ts8(0,2,2);ts8(0,3,3);ts8(0,16,1);ts8(0,17,1);ts8(0,18,0);} /* white texture times TFACTOR */
   hr=draw8(k,method);}
  ((F0)VT(dev8,V8_END))(dev8);
  if(hr){lost_check();if(!g_lost){say("  %-4s %-50s draw failed: %08lX (frame %d)\n",code,name,(U32)hr,f);n_skip++;}break;}
  if(rd_frame(f)){lost_check();if(g_lost)break;if(!bb8_rgb()){say("  %-4s %-50s the back buffer could not be read\n",code,name);n_skip++;break;}
  {int was=r.first_bad;check_any(&r,f,method,0);if(was<0&&r.first_bad>=0){sprintf(tagbuf,"%s%d_%s",api_now,bpp_now,code);save_bmp(tagbuf);}}}
  ((HRESULT(__stdcall*)(void*,void*,void*,HWND,void*))VT(dev8,V8_PRESENT))(dev8,0,0,0,0);
 }
 if(f==FRAMES||g_stop||g_lost)finish(&r,code);
 g_vmode=0;g_pre=0;g_add=0;
 if(method==M_VB){((F3)VT(dev8,V8_SETSTREAM))(dev8,0,0,0);((F2)VT(dev8,V8_SETINDICES))(dev8,0,0);rel8(vb8);rel8(ib8);vb8=ib8=0;}
}
static void tile_state8(int fl,int t,int tm) {
 int s;d3d8_defaults();
 if(tm==TM_SEAM){((F2P)VT(dev8,V8_SETTEX))(dev8,0,tex8s);ts8(0,1,2);ts8(0,2,2);ts8(0,16,2);ts8(0,17,2);ts8(0,18,2);return;}
 if(tm==TM_TEXSWAP)fl=1;
 if(fl==1||fl==2){((F2P)VT(dev8,V8_SETTEX))(dev8,0,(tm==TM_TEXSWAP&&((t%TT+t/TT)&1))?tex8b:tex8);ts8(0,1,4);ts8(0,2,2);ts8(0,3,0);
  if(fl==2){((F2P)VT(dev8,V8_SETTEX))(dev8,1,tex8b);ts8(1,1,4);ts8(1,2,2);ts8(1,3,1);ts8(1,11,1);}
  for(s=0;s<2;s++){ts8((U32)s,16,2);ts8((U32)s,17,2);ts8((U32)s,18,2);}}
 else if(fl==3){D3DLIGHT7 l;D3DMATERIAL7 mt;memset(&l,0,sizeof(l));l.dltType=D3DLIGHT_DIRECTIONAL;l.dcvDiffuse.r=l.dcvDiffuse.g=l.dcvDiffuse.b=l.dcvDiffuse.a=1;
  l.dvDirection.x=0.3f;l.dvDirection.y=-1;l.dvDirection.z=0.4f;((F2P)VT(dev8,V8_SETLIGHT))(dev8,0,&l);((F2)VT(dev8,V8_LIGHTENABLE))(dev8,0,1);
  memset(&mt,0,sizeof(mt));mt.dcvDiffuse.r=0.9f;mt.dcvDiffuse.g=0.9f;mt.dcvDiffuse.b=0.3f;mt.dcvDiffuse.a=1;mt.dcvAmbient.r=0.3f;mt.dcvAmbient.g=0.3f;mt.dcvAmbient.b=0.1f;
  ((HRESULT(__stdcall*)(void*,void*))VT(dev8,V8_SETMATERIAL))(dev8,&mt);rs8(139,0xFF404040UL);rs8(137,1);rs8(145,0);}
 else if(fl==4){rs8(28,1);rs8(34,0x00808080UL);rs8(35,0);rs8(140,3);rs8(36,f2dw(30.0f));rs8(37,f2dw(300.0f));rs8(48,0);}
}
typedef HRESULT (__stdcall *IXUP8)(void*,U32,U32,U32,U32,const void*,U32,const void*,U32);
static HRESULT tile_draw8(int fl,int t,const TILE *ts,int tm) {
 int r;HRESULT hr=0;if(tm!=TM_MIXED)fl=0;
 if(fl==7){((F1)VT(dev8,V8_SETVS))(dev8,CFVF);return ((IXUP8)VT(dev8,V8_DRAWIXUP))(dev8,4,0,TV,TI/3,ts[t].li,101,twc[t],sizeof(CV));}
 ((F1)VT(dev8,V8_SETVS))(dev8,WFVF);
 if(fl==5)return ((HRESULT(__stdcall*)(void*,U32,U32,const void*,U32))VT(dev8,V8_DRAWUP))(dev8,4,TI/3,twl[t],sizeof(WV));
 if(fl==6){for(r=0;r<TC&&!hr;r++)hr=((IXUP8)VT(dev8,V8_DRAWIXUP))(dev8,5,0,TV,2*TC,ts[t].ls[r],101,twv[t],sizeof(WV));return hr;}
 return ((IXUP8)VT(dev8,V8_DRAWIXUP))(dev8,4,0,TV,TI/3,ts[t].li,101,twv[t],sizeof(WV));
}
/* bm: 0 user memory, 1 one dynamic vertex buffer (DISCARD when full, NOOVERWRITE otherwise; a base vertex a draw: GTA3), 2 a buffer a tile */
static void run8t(const char *code,const char *name,int k,int tm,int two,int bm) {
 RES r;int f,t,salt=(int)(code[1]+code[0]);HRESULT hr=0;float mv[16],mp[16];TILE *ts=tiles_of(k);void *dvb=0,*tib=0,*tvb[NT];U32 use=8|(sw8?0x10:0),pos=0,cap=1000;
 SKIP_OLD();
 start(&r,name,k,two?1:0);r.seam=tm==TM_SEAM;memset(tvb,0,sizeof(tvb));
 if((tm==TM_SEAM&&!tex8s)||(tm!=TM_SAME&&(!tex8||!tex8b))){say("  %-4s %-50s not run: no texture\n",code,name);n_skip++;return;}
 if(bm){BYTE *p=0;
  if(((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,void**))VT(dev8,V8_CREATEIB))(dev8,(U32)sizeof(tall),use,101,0,&tib)||!tib){say("  %-4s %-50s not run: no index buffer\n",code,name);n_skip++;return;}
  if(!((HRESULT(__stdcall*)(void*,U32,U32,BYTE**,U32))VT(tib,11))(tib,0,0,&p,0)){memcpy(p,tall,sizeof(tall));((F0)VT(tib,12))(tib);}
  if(bm==1&&(((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,void**))VT(dev8,V8_CREATEVB))(dev8,cap*(U32)sizeof(WV),use|0x200,WFVF,0,&dvb)||!dvb)){say("  %-4s %-50s not run: no dynamic buffer\n",code,name);rel8(tib);n_skip++;return;}
  if(bm==2){world_verts(k,0xFFFFFF00UL);tile_verts(k,0);
   for(t=0;t<NT;t++){if(((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,void**))VT(dev8,V8_CREATEVB))(dev8,TV*(U32)sizeof(WV),use,WFVF,0,&tvb[t])||!tvb[t])break;
    if(!((HRESULT(__stdcall*)(void*,U32,U32,BYTE**,U32))VT(tvb[t],11))(tvb[t],0,0,&p,0)){memcpy(p,twv[t],sizeof(twv[t]));((F0)VT(tvb[t],12))(tvb[t]);}}
   if(t<NT){say("  %-4s %-50s not run: buffers not made\n",code,name);for(t=0;t<NT;t++)rel8(tvb[t]);rel8(tib);n_skip++;return;}}}
 for(f=0;f<FRAMES&&!hr&&!g_stop&&!g_lost;f++){
  pump();if(g_stop||g_lost)break;d3d8_defaults();camera(f);view_m(mv);proj_m(mp);world_verts(k,0xFFFFFF00UL);tile_verts(k,tm==TM_SEAM);
  ((F2P)VT(dev8,V8_SETTRANSFORM))(dev8,256,(void*)ident);((F2P)VT(dev8,V8_SETTRANSFORM))(dev8,2,mv);((F2P)VT(dev8,V8_SETTRANSFORM))(dev8,3,mp);
  ((HRESULT(__stdcall*)(void*,U32,void*,U32,U32,float,U32))VT(dev8,V8_CLEAR))(dev8,0,0,3,0xFFFF00FFUL,1.0f,0);
  ((F0)VT(dev8,V8_BEGIN))(dev8);
  for(t=0;t<NT&&!hr;t++){int fl=tm==TM_MIXED?flav(t,salt):0,pass;
   if(bm&&fl>4)fl=t&3; /* a buffer holds the full vertex: the list, strip and small-vertex flavours are user-memory ones */
   if(bm==1){BYTE *p=0;U32 fl8=0x1000; /* NOOVERWRITE */
    if(pos+TV>cap){pos=0;fl8=0x2000;} /* DISCARD */
    if(((HRESULT(__stdcall*)(void*,U32,U32,BYTE**,U32))VT(dvb,11))(dvb,pos*(U32)sizeof(WV),TV*(U32)sizeof(WV),&p,fl8)){hr=E_FAIL;break;}
    memcpy(p,twv[t],sizeof(twv[t]));((F0)VT(dvb,12))(dvb);}
   for(pass=0;pass<(two?2:1)&&!hr;pass++){
    if(!pass)tile_state8(fl,t,tm);else{d3d8_defaults();rs8(14,0);rs8(23,3);rs8(60,0xFF00FFFFUL);ts8(0,1,2);ts8(0,2,3);}
    if(!bm)hr=tile_draw8(fl,t,ts,tm);
    else{((F1)VT(dev8,V8_SETVS))(dev8,WFVF);((F3)VT(dev8,V8_SETSTREAM))(dev8,0,(U32)(bm==1?dvb:tvb[t]),(U32)sizeof(WV));((F2)VT(dev8,V8_SETINDICES))(dev8,(U32)tib,bm==1?pos:0);
     hr=((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32))VT(dev8,V8_DRAWIX))(dev8,4,0,TV,(U32)(t*TI),TI/3);}}
   if(bm==1)pos+=TV;}
  ((F0)VT(dev8,V8_END))(dev8);
  if(hr){lost_check();if(!g_lost){say("  %-4s %-50s draw failed: %08lX (frame %d)\n",code,name,(U32)hr,f);n_skip++;}break;}
  if(rd_frame(f)){lost_check();if(g_lost)break;if(!bb8_rgb()){say("  %-4s %-50s the back buffer could not be read\n",code,name);n_skip++;hr=E_FAIL;break;}
  {int was=r.first_bad;check(&r,f);if(was<0&&r.first_bad>=0){sprintf(tagbuf,"%s%d_%s",api_now,bpp_now,code);save_bmp(tagbuf);}}}
  ((HRESULT(__stdcall*)(void*,void*,void*,HWND,void*))VT(dev8,V8_PRESENT))(dev8,0,0,0,0);
 }
 if(!hr||g_stop||g_lost)finish(&r,code);
 if(bm){((F3)VT(dev8,V8_SETSTREAM))(dev8,0,0,0);((F2)VT(dev8,V8_SETINDICES))(dev8,0,0);rel8(dvb);rel8(tib);for(t=0;t<NT;t++)rel8(tvb[t]);}
 d3d8_defaults();
}
/* v1.5 W: as run7v */
static void run8v(const char *code,const char *name,int k) {
 RES r;int f;HRESULT hr=0;float mv[16],mp[16];
 SKIP_OLD();
 start(&r,name,k,5);
 for(f=0;f<FRAMES&&!g_stop&&!g_lost;f++){
  pump();if(g_stop||g_lost)break;d3d8_defaults();camera(f);view_m(mv);proj_m(mp);world_verts(k,0xFFFFFF00UL);
  ((F2P)VT(dev8,V8_SETTRANSFORM))(dev8,256,(void*)ident);((F2P)VT(dev8,V8_SETTRANSFORM))(dev8,2,mv);((F2P)VT(dev8,V8_SETTRANSFORM))(dev8,3,mp);
  vp8(0,0,W,H);((HRESULT(__stdcall*)(void*,U32,void*,U32,U32,float,U32))VT(dev8,V8_CLEAR))(dev8,0,0,3,0xFFFF00FFUL,1.0f,0);vp8(VI,VI,W-2*VI,H-2*VI);
  ((F0)VT(dev8,V8_BEGIN))(dev8);hr=draw8(k,M_IX);((F0)VT(dev8,V8_END))(dev8);vp8(0,0,W,H);
  if(hr){lost_check();if(!g_lost){say("  %-4s %-50s draw failed: %08lX (frame %d)\n",code,name,(U32)hr,f);n_skip++;}break;}
  if(rd_frame(f)){lost_check();if(g_lost)break;if(!bb8_rgb()){say("  %-4s %-50s the back buffer could not be read\n",code,name);n_skip++;break;}
  {int was=r.first_bad;check_leak(&r,f);if(was<0&&r.first_bad>=0){sprintf(tagbuf,"%s%d_%s",api_now,bpp_now,code);save_bmp(tagbuf);}}}
  ((HRESULT(__stdcall*)(void*,void*,void*,HWND,void*))VT(dev8,V8_PRESENT))(dev8,0,0,0,0);
 }
 if(f==FRAMES||g_stop||g_lost)finish(&r,code);
 d3d8_defaults();
}
/* v1.5 V1-V4, as Direct3D 7's */
static int frame8(void){int ok=bb8_rgb();((HRESULT(__stdcall*)(void*,void*,void*,HWND,void*))VT(dev8,V8_PRESENT))(dev8,0,0,0,0);return ok;}
static void clear8(void){((HRESULT(__stdcall*)(void*,U32,void*,U32,U32,float,U32))VT(dev8,V8_CLEAR))(dev8,0,0,1,0xFF000000UL,1.0f,0);}
static void vb_quads8(const char *code,const char *name,int cap) {
 RES r;void *vb=0;int q,pos=0;HRESULT hr=0;
 SKIP_OLD();
 start_static(&r,name);
 if(((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,void**))VT(dev8,V8_CREATEVB))(dev8,(U32)(cap*sizeof(SV)),0x208|(sw8?0x10:0),SFVF,0,&vb)||!vb){say("  %-4s %-50s not run: no dynamic vertex buffer\n",code,name);n_skip++;return;}
 d3d8_defaults();rs8(7,0);clear8();((F0)VT(dev8,V8_BEGIN))(dev8);
 ((F1)VT(dev8,V8_SETVS))(dev8,SFVF);((F3)VT(dev8,V8_SETSTREAM))(dev8,0,(U32)vb,(U32)sizeof(SV));
 for(q=0;q<64&&!hr;q++){SV *p=0;U32 fl=0x1000;float x0,y0,x1,y1; /* NOOVERWRITE */
  if(pos+4>cap){pos=0;fl=0x2000;}if(cap==4)fl=0x2000; /* DISCARD */
  hr=((HRESULT(__stdcall*)(void*,U32,U32,SV**,U32))VT(vb,11))(vb,(U32)(pos*sizeof(SV)),(U32)(4*sizeof(SV)),&p,fl);if(hr||!p){if(!hr)hr=E_FAIL;break;}
  quad_rect(q,&x0,&y0,&x1,&y1);sv_quad(p,x0,y0,x1,y1,quad_col(q));((F0)VT(vb,12))(vb);
  hr=((F3)VT(dev8,V8_DRAW))(dev8,5,(U32)pos,2);pos+=4;}
 ((F0)VT(dev8,V8_END))(dev8);((F3)VT(dev8,V8_SETSTREAM))(dev8,0,0,0);rel8(vb);
 if(hr){say("  %-4s %-50s draw failed: %08lX\n",code,name,(U32)hr);n_skip++;frame8();return;}
 if(!frame8()){n_skip++;return;}
 check_quads(&r);done_static(&r,code);
}
static void stat8(void) {
 RES r;int q;SV a[4],b[4];
 SKIP_OLD0();if(!code_wanted("V1"))return;res_say("V1");
 start_static(&r,"textures 1:1, linear: each pixel on its own texel");
 if(!tex8a){say("  %-4s %-50s not run: no texture\n","V1",r.name);n_skip++;}
 else{d3d8_defaults();rs8(7,0);((F2P)VT(dev8,V8_SETTEX))(dev8,0,tex8a);ts8(0,1,2);ts8(0,2,2);ts8(0,13,3);ts8(0,14,3);ts8(0,16,2);ts8(0,17,2);ts8(0,18,0);
  clear8();((F0)VT(dev8,V8_BEGIN))(dev8);((F1)VT(dev8,V8_SETVS))(dev8,TFVF);
  for(q=0;q<6;q++){TSV v[4];tex_quad(v,q);((HRESULT(__stdcall*)(void*,U32,U32,const void*,U32))VT(dev8,V8_DRAWUP))(dev8,5,2,v,sizeof(TSV));}
  ((F0)VT(dev8,V8_END))(dev8);ts8(0,13,1);ts8(0,14,1);
  if(frame8()){check_texels(&r);done_static(&r,"V1");}else n_skip++;}
 start_static(&r,"state leak: fog, blending, texture on, then off");
 d3d8_defaults();rs8(7,0);clear8();((F0)VT(dev8,V8_BEGIN))(dev8);((F1)VT(dev8,V8_SETVS))(dev8,SFVF);
 rs8(28,1);rs8(34,0x00FF0000UL);rs8(35,3);rs8(36,f2dw(0.0f));rs8(37,f2dw(0.001f));rs8(27,1);rs8(19,1);rs8(20,2); /* fog table linear; blend ZERO, ONE */
 if(tex8a){((F2P)VT(dev8,V8_SETTEX))(dev8,0,tex8a);ts8(0,1,4);ts8(0,2,2);ts8(0,3,0);}
 sv_quad(a,10,10,40,40,0xFFFFFFFFUL);((HRESULT(__stdcall*)(void*,U32,U32,const void*,U32))VT(dev8,V8_DRAWUP))(dev8,5,2,a,sizeof(SV));
 rs8(28,0);rs8(27,0);((F2P)VT(dev8,V8_SETTEX))(dev8,0,0);ts8(0,1,3);
 sv_quad(b,100,100,540,380,0xFF40C080UL);((HRESULT(__stdcall*)(void*,U32,U32,const void*,U32))VT(dev8,V8_DRAWUP))(dev8,5,2,b,sizeof(SV));
 ((F0)VT(dev8,V8_END))(dev8);rs8(35,0);
 if(frame8()){check_plain(&r);done_static(&r,"V2");}else n_skip++;
 vb_quads8("V3","vertex buffer: DISCARD on every lock (64 quads)",4);
 vb_quads8("V4","vertex buffer: NOOVERWRITE, DISCARD when full",40);
 d3d8_defaults();
}
static void *make_tex8(int kind) {
 void *t=0;int lv;U32 fmt=bpp_now==16?23:22;
 if(((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32,U32,void**))VT(dev8,V8_CREATETEX))(dev8,64,64,7,0,fmt,1,&t)||!t)return 0;
 for(lv=0;lv<7;lv++){LR8 lr;int x,y,sz=64>>lv;
  if(((HRESULT(__stdcall*)(void*,U32,LR8*,void*,U32))VT(t,16))(t,(U32)lv,&lr,0,0))continue;
  for(y=0;y<sz;y++)for(x=0;x<sz;x++){U32 c=texel(kind,lv,x,y),R=(c>>16)&255,G=(c>>8)&255,B=c&255;BYTE *p=(BYTE*)lr.bits+y*lr.pitch;
   if(fmt==22)((U32*)p)[x]=0xFF000000UL|c;else ((WORD*)p)[x]=(WORD)(((R>>3)<<11)|((G>>2)<<5)|(B>>3));}
  ((F1)VT(t,17))(t,(U32)lv);}
 return t;
}
static void suite8(int bpp,int software) {
 HMODULE h=mod_d3d8();void *(__stdcall *create)(U32);PP8 pp;U32 caps[64];HRESULT hr;int z;static const U32 zf16[3]={80,75,77},zf32[3]={75,77,80};
 n_bmp=0;bpp_now=bpp;sw8=software;api_now=software?"8S":"8H";
 say("\n== Direct3D 8, %s vertex processing, %dx%d %d bits\n",software?"software (the runtime's)":"hardware (the driver's)",W,H,bpp);fpu_say("at the start");
 g_lost=0;if(!fresh_window()){say("  no window\n");n_skip++;return;}
 create=h?(void*(__stdcall*)(U32))GetProcAddress(h,"Direct3DCreate8"):0;if(!create){say("  d3d8.dll not found: DirectX 8 or later is needed\n");n_skip++;return;}
 d8=create(220);if(!d8)d8=create(120);if(!d8){say("  Direct3DCreate8 failed\n");n_skip++;return;}
 memset(caps,0,sizeof(caps));((F3P)VT(d8,D8_CAPS))(d8,0,1,caps);
 if(!software&&!(caps[7]&0x10000UL)){say("  (no hardware vertex processing offered)\n");rel8(d8);d8=0;n_skip++;return;}
 dev8=0;hr=1;
 for(z=0;z<3&&(hr||!dev8);z++){memset(&pp,0,sizeof(pp));pp.bw=W;pp.bh=H;pp.bfmt=bpp==16?23:22;pp.bcount=1;pp.swap=1;pp.wnd=wnd;pp.windowed=0;pp.autoz=1;pp.zfmt=bpp==16?zf16[z]:zf32[z];pp.flags=1;pp.interval=(caps[5]&0x80000000UL)?0x80000000UL:0;
  hr=((HRESULT(__stdcall*)(void*,U32,U32,HWND,U32,PP8*,void**))VT(d8,D8_CREATEDEV))(d8,0,1,wnd,software?0x20:0x40,&pp,&dev8);}
 if(hr||!dev8){say("  CreateDevice: %08lX\n",(U32)hr);rel8(d8);d8=0;n_skip++;return;}
 say("  depth format %lu; DevCaps %08lX, guard band %g %g %g %g\n",pp.zfmt,caps[7],*(float*)&caps[29],*(float*)&caps[30],*(float*)&caps[31],*(float*)&caps[32]);
 tex8=make_tex8(0);tex8b=make_tex8(1);tex8s=make_tex8(2);tex8w=make_tex8(3);tex8c=make_tex8(4);tex8a=make_tex8(5);
 run8("H1","floor: indexed (user memory)",K_FLOOR,M_IX,0);run8("H2","floor: list",K_FLOOR,M_LIST,0);run8("H4","floor: strips",K_FLOOR,M_STRIP,0);
 run8("H5","floor: vertex and index buffers",K_FLOOR,M_VB,0);run8("H6","floor: culling on",K_FLOOR,M_IX,S_CULL);run8("H7","floor: two passes, depth EQUAL",K_FLOOR,M_IX,S_TWO);
 run8("H8","floor: lit",K_FLOOR,M_IX,S_LIT);run8("H9","floor: vertex fog",K_FLOOR,M_IX,S_FOG);run8("H10","floor: two textures",K_FLOOR,M_IX,S_TEX);
 run8("H11","floor: buffers, textures, two passes EQUAL",K_FLOOR,M_VB,S_TEX|S_TWO);
 run8("I1","big floor (near, far, edges): indexed",K_BIG,M_IX,0);run8("I2","big floor: buffers, two passes EQUAL",K_BIG,M_VB,S_TWO);
 run8("I5","big floor: culling, lit, fog",K_BIG,M_IX,S_CULL|S_LIT|S_FOG);
 run8t("T1","tiles: a draw each, all the same state",K_FLOOR,TM_SAME,0,0);run8t("T2","tiles: neighbours in other states, formats, paths",K_FLOOR,TM_MIXED,0,0);
 run8t("T3","tiles: mixed, each with its EQUAL pass",K_FLOOR,TM_MIXED,1,0);run8t("T4","tiles: textures swapped between neighbours",K_FLOOR,TM_TEXSWAP,0,0);
 run8t("T5","tiles: GTA3's dynamic buffer (DISCARD, NOOVERWRITE, base vertex)",K_FLOOR,TM_MIXED,0,1);run8t("T6","tiles: dynamic buffer, EQUAL passes",K_FLOOR,TM_MIXED,1,1);
 run8t("T7","tiles: a vertex buffer a tile",K_FLOOR,TM_MIXED,0,2);run8t("T8","tiles: a buffer a tile, EQUAL passes",K_FLOOR,TM_MIXED,1,2);
 run8t("T9","big floor tiles: mixed (clipped tile by tile)",K_BIG,TM_MIXED,0,0);run8t("T10","big floor tiles: dynamic buffer, EQUAL passes",K_BIG,TM_MIXED,1,1);
 run8t("TS","tiles: texture seam check",K_FLOOR,TM_SEAM,0,0);
 run8("S1","sliver floor: indexed",K_SLIVER,M_IX,0);run8("S2","sliver floor: buffers, two passes EQUAL",K_SLIVER,M_VB,S_TWO);
 if(!software){run8("J","screen: pre-transformed, two passes EQUAL",K_SCR,M_IX,S_TWO);run8("G","screen: larger than the screen",K_SCRBIG,M_IX,0);}
 cur_new=1; /* v1.4 */
 run8("P7","floor: flat, indexed (user memory)",K_FLOOR,M_IX,S_FLAT);run8("P8","floor: flat, list",K_FLOOR,M_LIST,S_FLAT);run8("P9","floor: flat, strips",K_FLOOR,M_STRIP,S_FLAT);
 run8("P10","floor: flat, vertex and index buffers",K_FLOOR,M_VB,S_FLAT);run8("P11","floor: flat, culling on",K_FLOOR,M_IX,S_FLAT|S_CULL);
 run8("X2","wide floor past the band: textured, indexed",K_WIDE,M_IX,S_TXC);run8("X3","wide floor: textured, list",K_WIDE,M_LIST,S_TXC);
 run8("X4","wide floor: textured, strips",K_WIDE,M_STRIP,S_TXC);run8("X5","wide floor: textured, buffers",K_WIDE,M_VB,S_TXC);
 run8("X1","floor past the band, pre-transformed: textured",K_WIDE,M_IX,S_TXC|S_PRE);
 run8("H13","floor: untextured, then a textured EQUAL pass",K_FLOOR,M_IX,S_TWO|S_TEXEQ);
 if(!software){run8("P2","screen: flat, pre-transformed, indexed",K_SCR,M_IX,S_FLAT);run8("P3","screen: flat, strips",K_SCR,M_STRIP,S_FLAT);
  run8("P6","screen past the band: flat, indexed",K_SCRHUGE,M_IX,S_FLAT);}
 cur_new=2; /* v1.5 */
 run8("O1","floor: additive (each pixel once), indexed",K_FLOOR,M_IX,S_ADD);run8("O2","floor: additive, strips",K_FLOOR,M_STRIP,S_ADD);
 run8("O3","big floor: additive, indexed",K_BIG,M_IX,S_ADD);run8("O4","big floor: additive, buffers",K_BIG,M_VB,S_ADD);
 run8("O5","sliver floor: additive",K_SLIVER,M_IX,S_ADD);run8("O6","wide floor past the band: additive",K_WIDE,M_IX,S_ADD);
 if(!software){run8("O7","screen: additive, pre-transformed",K_SCR,M_IX,S_ADD);run8("O9","screen past the band: additive",K_SCRHUGE,M_IX,S_ADD);}
 run8v("W1","big floor through a smaller viewport",K_BIG);run8v("W2","wide floor through a smaller viewport",K_WIDE);
 stat8();
 cur_new=0;
 if(dev8)d3d8_defaults(); /* v1.7B: nothing bound when the textures go */
 rel8(tex8a);tex8a=0;rel8(tex8);tex8=0;rel8(tex8b);tex8b=0;rel8(tex8s);tex8s=0;rel8(tex8w);tex8w=0;rel8(tex8c);tex8c=0;rel8(dev8);dev8=0;rel8(d8);d8=0;pump();
}

/* ======================================================================== OpenGL */
typedef void (APIENTRY *PFNLOCK)(GLint,GLsizei);typedef void (APIENTRY *PFNUNLOCK)(void);typedef void (APIENTRY *PFNACT)(GLenum);
static PFNLOCK glLock;static PFNUNLOCK glUnlock;static PFNACT glActive,glClientActive;static HDC hdc;static HGLRC hrc;static GLuint gtex,gtexb,gtexs,gtexw,gtexc,gtexa,glist;
#define GL_TEXTURE0_ARB 0x84C0
static void gl_rgb(void) {
 static BYTE up[W*H*3];int y;glPixelStorei(GL_PACK_ALIGNMENT,1);glReadBuffer(GL_BACK);glReadPixels(0,0,W,H,GL_RGB,GL_UNSIGNED_BYTE,up);
 for(y=0;y<H;y++)memcpy(rgb+y*W*3,up+(H-1-y)*W*3,W*3);
}
static void gl_defaults(void) {
 int u;glDisable(GL_LIGHTING);glDisable(GL_FOG);glDisable(GL_BLEND);glDisable(GL_CULL_FACE);glDisable(GL_ALPHA_TEST);glDisable(GL_DITHER);glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LEQUAL);glDepthMask(GL_TRUE);
 for(u=1;u>=0;u--){if(glActive){glActive(GL_TEXTURE0_ARB+u);glClientActive(GL_TEXTURE0_ARB+u);}else if(u)continue;glDisable(GL_TEXTURE_2D);glDisableClientState(GL_TEXTURE_COORD_ARRAY);}
 glDisableClientState(GL_COLOR_ARRAY);glDisableClientState(GL_NORMAL_ARRAY);glDisableClientState(GL_VERTEX_ARRAY);glShadeModel(GL_SMOOTH);glColor4ub(255,255,0,255);
}
static void gl_camera(int k,int f) {
 if(k<K_SCR){float mv[16],m2[16];int i;double t=ZN*tan(FOVY/2),r=t*(double)W/(double)H;camera(f);view_m(mv);
  glMatrixMode(GL_PROJECTION);glLoadIdentity();glFrustum(-r,r,-t,t,ZN,ZF);
  for(i=0;i<16;i++)m2[i]=mv[i];m2[2]=-mv[2];m2[6]=-mv[6];m2[10]=-mv[10];m2[14]=-mv[14]; /* the view with z turned round: GL's eye looks down -z */
  glMatrixMode(GL_MODELVIEW);glLoadMatrixf(m2);world_verts(k,0xFF00FFFFUL); /* bytes FF FF 00 FF: yellow as GL reads a colour array */
  if(g_vmode==1){int i;for(i=0;i<nverts(k);i++)wv[i].c=abgr(wv[i].c);}}
 else{glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,W,H,0,-1,1);glMatrixMode(GL_MODELVIEW);glLoadIdentity();screen_verts(k,f,0);{int i;for(i=0;i<nverts(k);i++)sv[i].c=g_vmode==1?abgr(sv[i].c):g_add?0xFF404040UL:0xFF00FFFFUL;}}
}
static void gl_arrays(int k,int tex,int col) {
 if(k<K_SCR){glVertexPointer(3,GL_FLOAT,sizeof(WV),&wv[0].x);glNormalPointer(GL_FLOAT,sizeof(WV),&wv[0].nx);glColorPointer(4,GL_UNSIGNED_BYTE,sizeof(WV),&wv[0].c);glEnableClientState(GL_NORMAL_ARRAY);}
 else{static float p[MAXV*3];int i,n=nverts(k);for(i=0;i<n;i++){p[i*3]=sv[i].x;p[i*3+1]=sv[i].y;p[i*3+2]=-(sv[i].z*2-1);}glVertexPointer(3,GL_FLOAT,0,p);glColorPointer(4,GL_UNSIGNED_BYTE,sizeof(SV),&sv[0].c);}
 glEnableClientState(GL_VERTEX_ARRAY);if(col)glEnableClientState(GL_COLOR_ARRAY);
 if(tex&&k<K_SCR){int u;for(u=0;u<(glActive?2:1);u++){if(glClientActive)glClientActive(GL_TEXTURE0_ARB+u);glTexCoordPointer(2,GL_FLOAT,sizeof(WV),u?&wv[0].u1:&wv[0].u0);glEnableClientState(GL_TEXTURE_COORD_ARRAY);}}
}
/* one vertex, immediate mode (the colour is glColor's) */
static void gl_vertex(int k,int i) {
 if(k<K_SCR){const WV *v=&wv[i];if(g_vmode==1)glColor4ubv((const GLubyte*)&v->c);glNormal3f(v->nx,v->ny,v->nz);glTexCoord2f(v->u0,v->v0);glVertex3f(v->x,v->y,v->z);}
 else{const SV *v=&sv[i];if(g_vmode==1)glColor4ubv((const GLubyte*)&v->c);glVertex3f(v->x,v->y,-(v->z*2-1));}
}
static void (APIENTRY *mtc)(GLenum,GLfloat,GLfloat);
static void gl_vertex2(int k,int i) {if(k<K_SCR&&mtc){const WV *v=&wv[i];if(g_vmode==1)glColor4ubv((const GLubyte*)&v->c);glNormal3f(v->nx,v->ny,v->nz);mtc(GL_TEXTURE0_ARB,v->u0,v->v0);mtc(GL_TEXTURE0_ARB+1,v->u1,v->v1);glVertex3f(v->x,v->y,v->z);}else gl_vertex(k,i);}
static void gl_draw(int k,int method,int tex) {
 MESH *m=&mesh[k];int i,j;
 switch(method){
  case M_IMM:glBegin(GL_TRIANGLES);for(i=0;i<m->ntri*3;i++)gl_vertex2(k,m->ix[i]);glEnd();break;
  case M_STRIP:for(j=0;j<m->ny;j++){call_note("strip",j);glBegin(GL_TRIANGLE_STRIP);for(i=0;i<2*(m->nx+1);i++)gl_vertex2(k,m->sx[j][i]);glEnd();}break;
  case M_DLIST:glCallList(glist);break;
  default:gl_arrays(k,tex,g_vmode==1);glDrawElements(GL_TRIANGLES,m->ntri*3,GL_UNSIGNED_SHORT,m->ix);}
}
static void gl_tex(int on) {
 int u;for(u=0;u<(glActive?2:1);u++){if(glActive)glActive(GL_TEXTURE0_ARB+u);if(on){glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,gtex);glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_MODULATE);}else glDisable(GL_TEXTURE_2D);}
 if(glActive)glActive(GL_TEXTURE0_ARB);
}
static int has_ext(const char *x,const char *n);
static void gl_procs(const char *ext) { /* v2.4: a function, so RECTX can fetch them again for a new context */
 glLock=has_ext(ext,"GL_EXT_compiled_vertex_array")?(PFNLOCK)wglGetProcAddress("glLockArraysEXT"):0;glUnlock=glLock?(PFNUNLOCK)wglGetProcAddress("glUnlockArraysEXT"):0;if(!glUnlock)glLock=0;
 glActive=has_ext(ext,"GL_ARB_multitexture")?(PFNACT)wglGetProcAddress("glActiveTextureARB"):0;glClientActive=glActive?(PFNACT)wglGetProcAddress("glClientActiveTextureARB"):0;
 mtc=glActive?(void (APIENTRY*)(GLenum,GLfloat,GLfloat))wglGetProcAddress("glMultiTexCoord2fARB"):0;if(!glClientActive||!mtc){glActive=0;glClientActive=0;mtc=0;}
}
static void gl_textures(void) { /* v2.4: a function, so RECTX can make them again in a new context */
 {static BYTE t[64*64*3];int x,y,lv,sz,kd;GLuint *ids[6];ids[0]=&gtex;ids[1]=&gtexb;ids[2]=&gtexs;ids[3]=&gtexw;ids[4]=&gtexc;ids[5]=&gtexa;
  for(kd=0;kd<6;kd++){glGenTextures(1,ids[kd]);glBindTexture(GL_TEXTURE_2D,*ids[kd]);
   for(lv=0,sz=64;sz;lv++,sz>>=1){for(y=0;y<sz;y++)for(x=0;x<sz;x++){U32 c=texel(kd,lv,x,y);t[(y*sz+x)*3]=(BYTE)(c>>16);t[(y*sz+x)*3+1]=(BYTE)(c>>8);t[(y*sz+x)*3+2]=(BYTE)c;}
    glTexImage2D(GL_TEXTURE_2D,lv,GL_RGB,sz,sz,0,GL_RGB,GL_UNSIGNED_BYTE,t);}
   glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,kd==5?GL_LINEAR:kd>=3?GL_NEAREST:GL_LINEAR_MIPMAP_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,kd>=3&&kd<5?GL_NEAREST:GL_LINEAR);}}
}
static void gl_textures_free(void){glDeleteTextures(1,&gtex);glDeleteTextures(1,&gtexb);glDeleteTextures(1,&gtexs);glDeleteTextures(1,&gtexw);glDeleteTextures(1,&gtexc);glDeleteTextures(1,&gtexa);}
/* v2.4 RECTX: the context closed and a new one made on the same window and pixel format, set up at the x87 precision FPU= asked for
 * (the same as the first one), its textures and entry points made again; 0 when no new context could be made */
static int gl_recontext(void) {
 unsigned keep=_control87(0,0);const char *ext;
 gl_textures_free();if(glist){glDeleteLists(glist,1);glist=0;}wglMakeCurrent(0,0);wglDeleteContext(hrc);hrc=0;
 if(fpu_force)_control87(fpu_force==24?PC_24:PC_53,MCW_PC);
 hrc=wglCreateContext(hdc);if(!hrc||!wglMakeCurrent(hdc,hrc)){if(hrc){wglDeleteContext(hrc);hrc=0;}_control87(keep,MCW_PC);return 0;}
 {PROC si_=wglGetProcAddress("wglSwapIntervalEXT");if(si_)((BOOL (WINAPI*)(int))si_)(0);} /* .883: interval 0 for our own timings (the ICD's default is adaptive now: CRITIQUE_882_RESULTS A5) */
 {int q;for(q=0;q<32&&glGetError()!=GL_NO_ERROR;q++);}
 ext=(const char*)glGetString(GL_EXTENSIONS);if(!ext)ext="";gl_procs(ext);glViewport(0,0,W,H);gl_textures();gl_defaults();
 return 1;
}
static void idle_wait(const char *what,int secs) { /* v2.5: wait without drawing, messages pumped, a committed line each second */
 DWORD t0=GetTickCount(),ts=t0,now;if(secs<=0)return;say("  waiting %d s %s, nothing drawn\n",secs,what);
 while((now=GetTickCount())-t0<(DWORD)secs*1000UL&&!g_stop&&!g_lost){pump();Sleep(20);if(now-ts>=1000UL){ts=now;say("  waiting %s: %lu ms\n",what,now-t0);}}
 say("  waited %s: %lu ms\n",what,GetTickCount()-t0);
}
static void gl_bind(int unit,GLuint tex);
static void rung(const char *code,const char *name,int k,int method,int s,int q3) {
 RES r;int f;GLenum e;
 SKIP_OLD();
 start(&r,name,k,(s&S_TWO)?(q3?2:1):0);if(s&(S_FLAT|S_TXC))r.two=3;if(s&S_ADD)r.two=4;
 if(method==M_CVA&&!glLock){say("  %-4s %-50s not run: no GL_EXT_compiled_vertex_array\n",code,name);n_skip++;return;}
 g_vmode=(s&S_FLAT)?1:(s&S_TXC)?2:0;g_add=(s&S_ADD)!=0;
 {DWORD t0=GetTickCount(),nf=0,tsay=t0,tctx=t0,nctx=0;
 for(f=0;(g_secs?GetTickCount()-t0<(DWORD)g_secs*1000UL:f<FRAMES)&&!g_stop&&!g_lost;f=(f+1)%FRAMES,nf++){
  pump();if(g_stop||g_lost)break;g_frame=f;
  if(g_secs){DWORD now=GetTickCount(); /* v2.4: a committed line each second, so a lockup shows how far it got */
   if(now-tsay>=1000UL){tsay=now;say("  %-4s %lu ms, %lu frames\n",code,now-t0,nf);}
   if(g_rectx&&now-tctx>=(DWORD)g_rectx*1000UL){tctx=now;nctx++;
    if(!gl_recontext()){say("  %-4s no new context could be made at %lu ms\n",code,now-t0);g_lost=1;break;}
    say("  %-4s new GL context %lu at %lu ms, %lu frames\n",code,nctx,now-t0,nf);}}
  call_note("frame start",-1);gl_defaults();gl_camera(k,f);
  if(method==M_DLIST&&f==0&&!glist){glist=glGenLists(1);
   glNewList(glist,GL_COMPILE);glBegin(GL_TRIANGLES);for(e=0;e<(GLenum)(mesh[k].ntri*3);e++){gl_vertex2(k,mesh[k].ix[e]);}
   glEnd();glEndList();}
  
  if(s&S_ADD)glClearColor(0,0,0,1);else glClearColor(1,0,1,1);glClearDepth(1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
  if(s&(S_NOZ|S_ADD))glDisable(GL_DEPTH_TEST);
  if(s&S_ADD){glEnable(GL_BLEND);glBlendFunc(GL_ONE,GL_ONE);}
  if(s&S_CULL){glEnable(GL_CULL_FACE);glFrontFace(GL_CW);glCullFace(GL_BACK);}
  if(s&S_LIT){static const float d[4]={-0.3f,1.0f,-0.4f,0},wh[4]={1,1,1,1},am[4]={0.25f,0.25f,0.25f,1};glEnable(GL_LIGHTING);glEnable(GL_LIGHT0);glLightfv(GL_LIGHT0,GL_POSITION,d);
   glLightfv(GL_LIGHT0,GL_DIFFUSE,wh);glLightModelfv(GL_LIGHT_MODEL_AMBIENT,am);glEnable(GL_COLOR_MATERIAL);glColorMaterial(GL_FRONT_AND_BACK,GL_AMBIENT_AND_DIFFUSE);}
  if(s&S_FOG){static const float fc[4]={0.5f,0.5f,0.5f,1};glEnable(GL_FOG);glFogi(GL_FOG_MODE,GL_LINEAR);glFogf(GL_FOG_START,30);glFogf(GL_FOG_END,300);glFogfv(GL_FOG_COLOR,fc);}
  if(s&S_TEX)gl_tex(1);
  if(s&(S_FLAT|S_FLATONE))glShadeModel(GL_FLAT);
  if(s&S_TXC){gl_bind(0,gtexc);glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_REPLACE);}
  if(s&S_ADD)glColor4ub(64,64,64,255);else glColor4ub(255,255,0,255);
  
  if(method==M_CVA){gl_arrays(k,(s&(S_TEX|S_TXC))!=0,1);glLock(0,nverts(k));glDrawElements(GL_TRIANGLES,mesh[k].ntri*3,GL_UNSIGNED_SHORT,mesh[k].ix);}
  else{if(method!=M_STRIP)call_note("draw",-1);gl_draw(k,method,(s&(S_TEX|S_TXC))!=0);}
  if(s&S_TWO){glDisable(GL_LIGHTING);glDisable(GL_FOG);glDepthFunc(GL_EQUAL);glDepthMask(GL_FALSE);
   if(q3){glEnable(GL_BLEND);glBlendFunc(GL_DST_COLOR,GL_ZERO);} /* Quake III's lightmap layer: the colour buffer times this pass */
   else gl_tex(0);
   if(s&S_TEXEQ)gl_bind(0,gtexw); /* white texture times cyan */
   glDisableClientState(GL_COLOR_ARRAY);glColor4ub(0,255,255,255);
   if(method==M_CVA)glDrawElements(GL_TRIANGLES,mesh[k].ntri*3,GL_UNSIGNED_SHORT,mesh[k].ix);
   else gl_draw(k,method,((s&S_TEX)!=0&&q3)||(s&S_TEXEQ)!=0);}
  if(method==M_CVA)glUnlock();
  call_note("glGetError",-1);e=glGetError();if(e){say("  %-4s %-50s GL error %04X (frame %d)\n",code,name,(unsigned)e,f);}
  if(rd_frame(f)){lost_check();if(g_lost)break;call_note("readback",-1);gl_rgb();if(g_rbfinish)glFinish();call_note("readback done",-1);
  {int was=r.first_bad;check_any(&r,f,method,1);if(was<0&&r.first_bad>=0){sprintf(tagbuf,"%s%d_%s",api_now,bpp_now,code);save_bmp(tagbuf);}}}
  call_note("swap",-1);if(w_on)w_wipe();if(g_wglswap)g_wglswap(hdc);else SwapBuffers(hdc);call_note("swap done",-1);if(g_slow)Sleep((DWORD)g_slow);
  if(!g_secs&&f==FRAMES-1){nf++;break;}
 }
 if(g_secs)say("  %-4s drawn for %lu ms: %lu frames\n",code,GetTickCount()-t0,nf);}
 call_note("variant done",-1);
 finish(&r,code);
 if(method==M_DLIST){glDeleteLists(glist,1);glist=0;}
 g_vmode=0;g_add=0;gl_defaults();
}
/* v1.5 W: through a smaller viewport, or the whole viewport with a scissor box (the clear before either) */
static void rungv(const char *code,const char *name,int k,int scissor) {
 RES r;int f;GLenum e;
 SKIP_OLD();
 start(&r,name,k,5);
 for(f=0;f<FRAMES&&!g_stop&&!g_lost;f++){
  pump();if(g_stop||g_lost)break;gl_defaults();gl_camera(k,f);glViewport(0,0,W,H);glClearColor(1,0,1,1);glClearDepth(1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
  if(scissor){glEnable(GL_SCISSOR_TEST);glScissor(VI,VI,W-2*VI,H-2*VI);}else glViewport(VI,VI,W-2*VI,H-2*VI);
  glColor4ub(255,255,0,255);gl_draw(k,M_IX,0);
  glDisable(GL_SCISSOR_TEST);glViewport(0,0,W,H);
  e=glGetError();if(e)say("  %-4s %-50s GL error %04X (frame %d)\n",code,name,(unsigned)e,f);
  if(rd_frame(f)){lost_check();if(g_lost)break;gl_rgb();
  {int was=r.first_bad;check_leak(&r,f);if(was<0&&r.first_bad>=0){sprintf(tagbuf,"%s%d_%s",api_now,bpp_now,code);save_bmp(tagbuf);}}}
  SwapBuffers(hdc);
 }
 finish(&r,code);
 gl_defaults();
}
/* v1.5 V1, V2 (OpenGL has no DISCARD): pixel centres at .5, so the quads' edges are on whole numbers */
static void gl_ortho(void){glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,W,H,0,-1,1);glMatrixMode(GL_MODELVIEW);glLoadIdentity();}
static void gl_quad(float x0,float y0,float x1,float y1,float z){glBegin(GL_QUADS);glVertex3f(x0,y0,z);glVertex3f(x1,y0,z);glVertex3f(x1,y1,z);glVertex3f(x0,y1,z);glEnd();}
static void statg(void) {
 RES r;int q;static const float red[4]={1,0,0,1};
 SKIP_OLD0();if(!code_wanted("V1"))return;res_say("V1");
 start_static(&r,"textures 1:1, linear: each pixel on its own texel");
 gl_defaults();glDisable(GL_DEPTH_TEST);gl_ortho();glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);gl_bind(0,gtexa);glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_REPLACE);
 for(q=0;q<6;q++){float x0=(float)QX[q],y0=(float)QY[q],a=1.0f/64,b=63.0f/64;glBegin(GL_QUADS);
  glTexCoord2f(a,a);glVertex2f(x0,y0);glTexCoord2f(b,a);glVertex2f(x0+62,y0);glTexCoord2f(b,b);glVertex2f(x0+62,y0+62);glTexCoord2f(a,b);glVertex2f(x0,y0+62);glEnd();}
 gl_rgb();SwapBuffers(hdc);check_texels(&r);done_static(&r,"V1");
 start_static(&r,"state leak: fog, blending, texture on, then off");
 gl_defaults();glDisable(GL_DEPTH_TEST);gl_ortho();glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);
 glEnable(GL_FOG);glFogi(GL_FOG_MODE,GL_LINEAR);glFogf(GL_FOG_START,0);glFogf(GL_FOG_END,0.001f);glFogfv(GL_FOG_COLOR,red);
 glEnable(GL_BLEND);glBlendFunc(GL_ZERO,GL_ONE);gl_bind(0,gtexa);glColor4ub(255,255,255,255);gl_quad(10,10,40,40,-0.5f);
 glDisable(GL_FOG);glDisable(GL_BLEND);gl_bind(0,0);glColor4ub(0x40,0xC0,0x80,255);gl_quad(100,100,540,380,-0.5f);
 gl_rgb();SwapBuffers(hdc);check_plain(&r);done_static(&r,"V2");
 gl_defaults();
}
/* GL flavours: 0 immediate, 1 arrays with one texture, 2 arrays with two (multitexture), 3 arrays lit, 4 arrays with fog, 5 locked
 * arrays, 6 strips (immediate), 7 a display list a tile */
static GLuint tlist;
static void gl_tv(int t,int i,int tex2) {const WV *v=&twv[t][i];glNormal3f(v->nx,v->ny,v->nz);
 if(mtc){mtc(GL_TEXTURE0_ARB,v->u0,v->v0);if(tex2)mtc(GL_TEXTURE0_ARB+1,v->u1,v->v1);}else glTexCoord2f(v->u0,v->v0);glVertex3f(v->x,v->y,v->z);}
static void gl_tile_arrays(int t,int units,int col) {
 int u;glVertexPointer(3,GL_FLOAT,sizeof(WV),&twv[t][0].x);glNormalPointer(GL_FLOAT,sizeof(WV),&twv[t][0].nx);glColorPointer(4,GL_UNSIGNED_BYTE,sizeof(WV),&twv[t][0].c);
 glEnableClientState(GL_VERTEX_ARRAY);glEnableClientState(GL_NORMAL_ARRAY);if(col)glEnableClientState(GL_COLOR_ARRAY);else glDisableClientState(GL_COLOR_ARRAY);
 for(u=0;u<(glActive?2:1);u++){if(glClientActive)glClientActive(GL_TEXTURE0_ARB+u);
  if(u<units){glTexCoordPointer(2,GL_FLOAT,sizeof(WV),u?&twv[t][0].u1:&twv[t][0].u0);glEnableClientState(GL_TEXTURE_COORD_ARRAY);}else glDisableClientState(GL_TEXTURE_COORD_ARRAY);}
 if(glClientActive)glClientActive(GL_TEXTURE0_ARB);
}
static void gl_bind(int unit,GLuint tex) {if(glActive)glActive(GL_TEXTURE0_ARB+unit);else if(unit)return;
 if(tex){glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,tex);glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_MODULATE);}else glDisable(GL_TEXTURE_2D);if(glActive)glActive(GL_TEXTURE0_ARB);}
static void gl_tile_draw(int fl,int t,const TILE *ts) {
 int i,r;
 switch(fl){
  case 0:glBegin(GL_TRIANGLES);for(i=0;i<TI;i++)gl_tv(t,ts[t].li[i],0);glEnd();break;
  case 6:for(r=0;r<TC;r++){glBegin(GL_TRIANGLE_STRIP);for(i=0;i<2*(TC+1);i++)gl_tv(t,ts[t].ls[r][i],0);glEnd();}break;
  case 7:glCallList(tlist+(GLuint)t);break;
  default:glDrawElements(GL_TRIANGLES,TI,GL_UNSIGNED_SHORT,ts[t].li);}
}
/* tm as Direct3D's; q3: Quake III's surfaces (each tile: locked arrays, a textured pass, its lightmap layer multiplied in with EQUAL,
 * every third a light pass added with EQUAL); extra: depth-range changes ("the weapon", drawn with glDepthRange 0-0.3 in a corner
 * of the sky between tiles), alpha test on some tiles and polygon-offset decals on others (holes only) */
static void rungt(const char *code,const char *name,int k,int tm,int two,int q3,int extra) {
 RES r;int f,t,salt=(int)(code[1]+code[0]);GLenum e;TILE *ts=tiles_of(k);
 SKIP_OLD();
 start(&r,name,k,q3?2:two?1:0);r.seam=tm==TM_SEAM;
 if(q3&&!glLock){say("  %-4s %-50s not run: no GL_EXT_compiled_vertex_array\n",code,name);n_skip++;return;}
 for(f=0;f<FRAMES&&!g_stop&&!g_lost;f++){
  pump();if(g_stop||g_lost)break;gl_defaults();gl_camera(k,f);tile_verts(k,tm==TM_SEAM);
  if(f==0&&tm==TM_MIXED&&!q3){tlist=glGenLists(NT);for(t=0;t<NT;t++){int i;glNewList(tlist+(GLuint)t,GL_COMPILE);glBegin(GL_TRIANGLES);for(i=0;i<TI;i++)gl_tv(t,ts[t].li[i],0);glEnd();glEndList();}}
  glClearColor(1,0,1,1);glClearDepth(1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
  for(t=0;t<NT;t++){int fl=tm==TM_MIXED?flav(t,salt):tm==TM_SAME?2:1;
   gl_defaults();glDepthRange(0,1);glColor4ub(255,255,0,255);
   if(extra&&(t&3)==0){glMatrixMode(GL_PROJECTION);glPushMatrix();glLoadIdentity();glOrtho(0,W,H,0,-1,1);glMatrixMode(GL_MODELVIEW);glPushMatrix();glLoadIdentity();
    glDepthRange(0,0.3);glColor4ub(90,90,90,255);glBegin(GL_TRIANGLES);glVertex2f(2,2);glVertex2f(22,2);glVertex2f(2,22);glEnd();glDepthRange(0,1);
    glMatrixMode(GL_PROJECTION);glPopMatrix();glMatrixMode(GL_MODELVIEW);glPopMatrix();glColor4ub(255,255,0,255);}
   if(q3){gl_tile_arrays(t,1,1);glLock(0,TV);gl_bind(0,gtex);
    if(extra&&t%3==1){glEnable(GL_ALPHA_TEST);glAlphaFunc(GL_GREATER,0.5f);}
    glDrawElements(GL_TRIANGLES,TI,GL_UNSIGNED_SHORT,ts[t].li);glDisable(GL_ALPHA_TEST);
    glDepthFunc(GL_EQUAL);glDepthMask(GL_FALSE);glEnable(GL_BLEND);glBlendFunc(GL_DST_COLOR,GL_ZERO);glDisableClientState(GL_COLOR_ARRAY);glColor4ub(0,255,255,255);gl_bind(0,gtexb);
    glDrawElements(GL_TRIANGLES,TI,GL_UNSIGNED_SHORT,ts[t].li);
    if(t%3==0){glBlendFunc(GL_ONE,GL_ONE);gl_bind(0,0);glColor4ub(0,0,60,255);glDrawElements(GL_TRIANGLES,TI,GL_UNSIGNED_SHORT,ts[t].li);}
    glUnlock();glDisable(GL_BLEND);glDepthFunc(GL_LEQUAL);glDepthMask(GL_TRUE);continue;}
   if(tm==TM_SEAM){gl_tile_arrays(t,1,0);gl_bind(0,gtexs);glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_REPLACE);glDrawElements(GL_TRIANGLES,TI,GL_UNSIGNED_SHORT,ts[t].li);continue;}
   if(tm==TM_TEXSWAP){gl_tile_arrays(t,1,0);gl_bind(0,((t%TT+t/TT)&1)?gtexb:gtex);glDrawElements(GL_TRIANGLES,TI,GL_UNSIGNED_SHORT,ts[t].li);continue;}
   /* mixed and same */
   gl_tile_arrays(t,fl==2?2:fl==1?1:0,0);
   if(fl==1)gl_bind(0,gtex);if(fl==2){gl_bind(0,gtex);gl_bind(1,gtexb);}
   if(fl==3){static const float d[4]={-0.3f,1.0f,-0.4f,0},wh[4]={1,1,1,1};glEnable(GL_LIGHTING);glEnable(GL_LIGHT0);glLightfv(GL_LIGHT0,GL_POSITION,d);glLightfv(GL_LIGHT0,GL_DIFFUSE,wh);
    glEnable(GL_COLOR_MATERIAL);glColorMaterial(GL_FRONT_AND_BACK,GL_AMBIENT_AND_DIFFUSE);}
   if(fl==4){static const float fc[4]={0.5f,0.5f,0.5f,1};glEnable(GL_FOG);glFogi(GL_FOG_MODE,GL_LINEAR);glFogf(GL_FOG_START,30);glFogf(GL_FOG_END,300);glFogfv(GL_FOG_COLOR,fc);}
   if(extra&&t%3==1&&fl<=2){glEnable(GL_ALPHA_TEST);glAlphaFunc(GL_GREATER,0.5f);}
   if(fl==5){gl_tile_arrays(t,0,1);glLock(0,TV);}
   gl_tile_draw(fl==5?1:fl,t,ts);
   if(two){glDisable(GL_LIGHTING);glDisable(GL_FOG);glDisable(GL_ALPHA_TEST);gl_bind(0,0);gl_bind(1,0);glDepthFunc(GL_EQUAL);glDepthMask(GL_FALSE);glDisableClientState(GL_COLOR_ARRAY);
    glColor4ub(0,255,255,255);gl_tile_draw(fl==5?1:fl,t,ts);glDepthFunc(GL_LEQUAL);glDepthMask(GL_TRUE);}
   if(fl==5)glUnlock();
   if(extra&&t%5==2){int c=(TC/2)*(TC+1)+TC/2;glDisable(GL_LIGHTING);glDisable(GL_FOG);gl_bind(0,0);gl_bind(1,0);glEnable(GL_POLYGON_OFFSET_FILL);glPolygonOffset(-1,-2);glColor4ub(60,140,60,255);
    glBegin(GL_TRIANGLES);gl_tv(t,c,0);gl_tv(t,c+1,0);gl_tv(t,c+TC+1,0);gl_tv(t,c+1,0);gl_tv(t,c+TC+2,0);gl_tv(t,c+TC+1,0);glEnd();glDisable(GL_POLYGON_OFFSET_FILL);}
  }
  e=glGetError();if(e)say("  %-4s %-50s GL error %04X (frame %d)\n",code,name,(unsigned)e,f);
  if(rd_frame(f)){lost_check();if(g_lost)break;gl_rgb();
  {int was=r.first_bad;check(&r,f);if(was<0&&r.first_bad>=0){sprintf(tagbuf,"%s%d_%s",api_now,bpp_now,code);save_bmp(tagbuf);}}}
  SwapBuffers(hdc);
 }
 finish(&r,code);
 if(tm==TM_MIXED&&!q3){glDeleteLists(tlist,NT);tlist=0;}
 gl_defaults();
}
static int has_ext(const char *x,const char *n){const char *p=x;size_t l=strlen(n);while(p&&(p=strstr(p,n))!=0){if((p==x||p[-1]==' ')&&(p[l]==' '||!p[l]))return 1;p+=l;}return 0;}
static HWND new_window(void);
static void suiteg(int bpp) {
 DEVMODEA dm;PIXELFORMATDESCRIPTOR pfd;int pf;const char *ext;HWND old=wnd;
 wnd=new_window();if(wnd){DestroyWindow(old);}else wnd=old; /* v1.3B: a window takes one pixel format for good: the 32-bit run had the 16-bit run's */
 quake_like(wnd);
 n_bmp=0;bpp_now=bpp;api_now="GL";
 say("\n== OpenGL, full screen %dx%d %d bits\n",W,H,bpp);fpu_say("at the start");
 if(fpu_force){_control87(fpu_force==24?PC_24:PC_53,MCW_PC);fpu_say(fpu_force==24?"after FPU=24":"after FPU=53");}
 if(mesh_force){unsigned keep=_control87(0,0);int kk;char fn[16];FILE *mf;
  _control87(mesh_force==24?PC_24:PC_53,MCW_PC);for(kk=0;kk<K_N;kk++){mesh[kk].built=0;build(kk);}_control87(keep,MCW_PC);
  say("  every mesh rebuilt at %d-bit precision (MESH=%d); the floor's vertices in hex in MESH%d.TXT\n",mesh_force==24?24:53,mesh_force,mesh_force);
  sprintf(fn,"MESH%d.TXT",mesh_force);mf=fopen(fn,"w");
  if(mf){MESH *m=&mesh[K_FLOOR];int q;fprintf(mf,"floor (K_FLOOR) built at %d-bit: %d vertices, x then z as IEEE single hex\n",mesh_force,nverts(K_FLOOR));
   for(q=0;q<nverts(K_FLOOR);q++){union{float f;U32 u;}a,b;a.f=m->px[q];b.f=m->py[q];fprintf(mf,"%4d %08lX %08lX\n",q,(unsigned long)a.u,(unsigned long)b.u);}fclose(mf);}}
 g_lost=0;g_away=0;
 idle_wait("before the mode change (PRESTART)",g_prestart);
 memset(&dm,0,sizeof(dm));dm.dmSize=sizeof(dm);dm.dmPelsWidth=W;dm.dmPelsHeight=H;dm.dmBitsPerPel=(DWORD)bpp;dm.dmFields=DM_PELSWIDTH|DM_PELSHEIGHT|DM_BITSPERPEL;
 if(ChangeDisplaySettingsA(&dm,CDS_FULLSCREEN)!=DISP_CHANGE_SUCCESSFUL){say("  the mode could not be set\n");n_skip++;return;}
 fpu_say("after the mode change"); /* v2.3C: which setup step changes the x87 word */
 SetWindowPos(wnd,HWND_TOPMOST,0,0,W,H,SWP_SHOWWINDOW);pump();
 idle_wait("after the mode change, before the ICD loads (PREMODE)",g_premode);
 hdc=GetDC(wnd);memset(&pfd,0,sizeof(pfd));pfd.nSize=sizeof(pfd);pfd.nVersion=1;pfd.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;pfd.iPixelType=PFD_TYPE_RGBA;
 pfd.cColorBits=(BYTE)bpp;pfd.cDepthBits=(BYTE)(bpp==16?16:24);pf=ChoosePixelFormat(hdc,&pfd);
 if(!pf||!SetPixelFormat(hdc,pf,&pfd)){say("  no pixel format\n");ReleaseDC(wnd,hdc);ChangeDisplaySettingsA(0,0);n_skip++;return;}
 fpu_say("after ChoosePixelFormat and SetPixelFormat (the ICD loaded)");
 DescribePixelFormat(hdc,pf,sizeof(pfd),&pfd);
 hrc=wglCreateContext(hdc);fpu_say("after wglCreateContext");if(!hrc||!wglMakeCurrent(hdc,hrc)){say("  no context\n");if(hrc){wglDeleteContext(hrc);hrc=0;}ReleaseDC(wnd,hdc);ChangeDisplaySettingsA(0,0);n_skip++;return;}
 fpu_say("after wglMakeCurrent");
 {int q;for(q=0;q<32&&glGetError()!=GL_NO_ERROR;q++);} /* v2.1: every error flag cleared */
 ext=(const char*)glGetString(GL_EXTENSIONS);if(!ext)ext="";
 say("  %s / %s / %s; colour %d, depth %d bits%s\n",(const char*)glGetString(GL_VENDOR),(const char*)glGetString(GL_RENDERER),(const char*)glGetString(GL_VERSION),pfd.cColorBits,pfd.cDepthBits,
  (pfd.dwFlags&PFD_GENERIC_FORMAT)?"  ** Microsoft's software renderer, not the display driver's":"");
 gl_procs(ext);
 say("  compiled vertex arrays %s, multitexture %s\n",glLock?"yes":"no",glActive?"yes":"no");
 glViewport(0,0,W,H);
 gl_textures();if(g_usewgl){g_wglswap=(BOOL (WINAPI*)(HDC))GetProcAddress(GetModuleHandleA("OPENGL32.DLL"),"wglSwapBuffers");say("  swaps through opengl32's wglSwapBuffers (WGLSWAP): %s\n",g_wglswap?"found":"NOT FOUND, GDI32's SwapBuffers used");}w_start(); /* v2.8 WATCH: after the ICD and DirectDraw are loaded */
 idle_wait("after the GL setup, before drawing (IDLE)",g_idle);
 /* v1.4 first: the VX855 can lock up at J (the depth-EQUAL screen pass), and these must not wait behind it */
 cur_new=1;
 rung("P1","screen: flat shading, immediate",K_SCR,M_IMM,S_FLAT,0);rung("P2","screen: flat, glDrawElements",K_SCR,M_IX,S_FLAT,0);
 rung("P3","screen: flat, strips",K_SCR,M_STRIP,S_FLAT,0);rung("P6","screen past the band: flat, glDrawElements",K_SCRHUGE,M_IX,S_FLAT,0);
 rung("P7","floor: flat, immediate",K_FLOOR,M_IMM,S_FLAT,0);rung("P8","floor: flat, glDrawElements",K_FLOOR,M_IX,S_FLAT,0);
 rung("P9","floor: flat, strips",K_FLOOR,M_STRIP,S_FLAT,0);
 if(only_codes[0]){ /* v2.3B: P9 with one thing changed, only when named (ONLY=), so a full run and its baseline stay as before */
  rung("P9C","floor: flat, strips, culling on",K_FLOOR,M_STRIP,S_FLAT|S_CULL,0);
  rung("P9U","floor: flat, strips, one colour",K_FLOOR,M_STRIP,S_FLATONE,0);}
rung("P10","floor: flat, display list",K_FLOOR,M_DLIST,S_FLAT,0);
 rung("P12","floor: flat, compiled vertex arrays",K_FLOOR,M_CVA,S_FLAT,0);
 rung("X2","wide floor past the band: textured, glDrawElements",K_WIDE,M_IX,S_TXC,0);rung("X3","wide floor: textured, immediate",K_WIDE,M_IMM,S_TXC,0);
 rung("X4","wide floor: textured, strips",K_WIDE,M_STRIP,S_TXC,0);rung("X5","wide floor: textured, compiled vertex arrays",K_WIDE,M_CVA,S_TXC,0);
 rung("H13","floor: untextured, then a textured EQUAL pass",K_FLOOR,M_IX,S_TWO|S_TEXEQ,0);
 cur_new=2; /* v1.5, also before J */
 rung("O1","floor: additive (each pixel once), glDrawElements",K_FLOOR,M_IX,S_ADD,0);rung("O2","floor: additive, strips",K_FLOOR,M_STRIP,S_ADD,0);
 rung("O3","big floor: additive, immediate",K_BIG,M_IMM,S_ADD,0);rung("O4","big floor: additive, compiled vertex arrays",K_BIG,M_CVA,S_ADD,0);
 rung("O5","sliver floor: additive",K_SLIVER,M_IX,S_ADD,0);rung("O6","wide floor past the band: additive",K_WIDE,M_IX,S_ADD,0);
 rung("O7","screen: additive, glDrawElements",K_SCR,M_IX,S_ADD,0);rung("O8","screen: additive, slivers",K_SCRSL,M_IX,S_ADD,0);
 rung("O9","screen past the band: additive",K_SCRHUGE,M_IX,S_ADD,0);
 rungv("W1","big floor through a smaller viewport",K_BIG,0);rungv("W2","wide floor through a smaller viewport",K_WIDE,0);
 rungv("W3","big floor, scissor box",K_BIG,1);rungv("W4","wide floor, scissor box",K_WIDE,1);
 statg();
 cur_new=0;
 rung("A","screen: immediate",K_SCR,M_IMM,0,0);rung("B","screen: glDrawElements",K_SCR,M_IX,0,0);rung("F","screen: slivers",K_SCRSL,M_IX,0,0);
 rung("G","screen: larger than the screen",K_SCRBIG,M_IX,0,0);rung("J","screen: two passes, depth EQUAL",K_SCR,M_IX,S_TWO,0);
 rung("H1","floor: immediate triangles",K_FLOOR,M_IMM,0,0);rung("H2","floor: glDrawElements",K_FLOOR,M_IX,0,0);rung("H3","floor: compiled vertex arrays",K_FLOOR,M_CVA,0,0);
 rung("H4","floor: display list",K_FLOOR,M_DLIST,0,0);rung("H5","floor: strips",K_FLOOR,M_STRIP,0,0);rung("H6","floor: culling on",K_FLOOR,M_IX,S_CULL,0);
 rung("H7","floor: two passes, depth EQUAL",K_FLOOR,M_IX,S_TWO,0);rung("H8","floor: lit",K_FLOOR,M_IX,S_LIT,0);rung("H9","floor: fog",K_FLOOR,M_IX,S_FOG,0);
 rung("H10","floor: two textures",K_FLOOR,M_IX,S_TEX,0);rung("Q1","floor: Quake III (locked arrays, texture, EQUAL layer)",K_FLOOR,M_CVA,S_TEX|S_TWO,1);
 rung("Q2","floor: Quake III without locked arrays",K_FLOOR,M_IX,S_TEX|S_TWO,1);rung("Q3","floor: Quake III, immediate",K_FLOOR,M_IMM,S_TEX|S_TWO,1);
 rung("H12","floor: display list, two passes EQUAL",K_FLOOR,M_DLIST,S_TWO,0);
 rung("I1","big floor (near, far, edges): immediate",K_BIG,M_IMM,0,0);rung("I2","big floor: Quake III layers",K_BIG,M_CVA,S_TEX|S_TWO,1);
 rung("I3","big floor: glDrawElements",K_BIG,M_IX,0,0);rung("I5","big floor: culling, lit, fog",K_BIG,M_IX,S_CULL|S_LIT|S_FOG,0);
 rungt("T1","tiles: a draw each, all the same state",K_FLOOR,TM_SAME,0,0,0);rungt("T2","tiles: neighbours in other states and paths",K_FLOOR,TM_MIXED,0,0,0);
 rungt("T3","tiles: mixed, each with its EQUAL pass",K_FLOOR,TM_MIXED,1,0,0);rungt("T4","tiles: textures swapped between neighbours",K_FLOOR,TM_TEXSWAP,0,0,0);
 rungt("T7","tiles: Quake III surfaces (layers, light passes)",K_FLOOR,TM_MIXED,0,1,0);rungt("T8","tiles: Quake III + alpha test, depth range",K_FLOOR,TM_MIXED,0,1,1);
 rungt("T11","tiles: mixed + depth range, alpha test, decals",K_FLOOR,TM_MIXED,0,0,1);
 rungt("T9","big floor tiles: mixed (clipped tile by tile)",K_BIG,TM_MIXED,0,0,0);rungt("T10","big floor tiles: Quake III surfaces",K_BIG,TM_MIXED,0,1,0);
 rungt("TS","tiles: texture seam check",K_FLOOR,TM_SEAM,0,0,0);
 rung("S1","sliver floor: glDrawElements",K_SLIVER,M_IX,0,0);rung("S2","sliver floor: Quake III layers",K_SLIVER,M_CVA,S_TEX|S_TWO,1);rung("S3","sliver floor: immediate",K_SLIVER,M_IMM,0,0);
 if(hrc){gl_textures_free();wglMakeCurrent(0,0);wglDeleteContext(hrc);hrc=0;}ReleaseDC(wnd,hdc);ChangeDisplaySettingsA(0,0);pump();
}

/* ======================================================================== GDI (v1.5, from VXDEFECT) */
/* each drawing twice: on the screen (the driver) and in a DIB section of the screen's own format (Microsoft's DIB engine); both read
 * back the same way, through a 32-bit DIB section, and compared pixel for pixel in a GW x GW square at the screen's top left */
#define GW 256
static HDC g_sdc,g_mdc,g_rdc;static void *g_rbits;static U32 gimg[GW*GW],gref[GW*GW];
static void gdi_read(HDC from,U32 *to){int i;BitBlt(g_rdc,0,0,GW,GW,from,0,0,SRCCOPY);GdiFlush();memcpy(to,g_rbits,GW*GW*4);for(i=0;i<GW*GW;i++)to[i]&=0xFFFFFFUL;}
static void gdi_fill(HDC d,int x0,int y0,int x1,int y1,COLORREF c){RECT r;HBRUSH b=CreateSolidBrush(c);r.left=x0;r.top=y0;r.right=x1;r.bottom=y1;FillRect(d,&r,b);DeleteObject(b);}
/* 8 x 8 tiles of 30 pixels that share edges, over magenta: as rectangles, or each as two triangles (no pen) */
static void gdi_tiles(HDC d,int poly){int gx,gy;HPEN op=(HPEN)SelectObject(d,GetStockObject(NULL_PEN));gdi_fill(d,0,0,GW,GW,RGB(255,0,255));
 for(gy=0;gy<8;gy++)for(gx=0;gx<8;gx++){int x0=8+gx*30,y0=8+gy*30;COLORREF c=RGB(40+gx*24,90+gy*18,170);
  if(!poly)gdi_fill(d,x0,y0,x0+30,y0+30,c);
  else{HBRUSH b=CreateSolidBrush(c),ob=(HBRUSH)SelectObject(d,b);POINT t1[3],t2[3];
   t1[0].x=x0;t1[0].y=y0;t1[1].x=x0+30;t1[1].y=y0;t1[2].x=x0+30;t1[2].y=y0+30;t2[0].x=x0;t2[0].y=y0;t2[1].x=x0+30;t2[1].y=y0+30;t2[2].x=x0;t2[2].y=y0+30;
   Polygon(d,t1,3);Polygon(d,t2,3);SelectObject(d,ob);DeleteObject(b);}}
 SelectObject(d,op);}
static void gdi_rects(HDC d,int s){(void)s;gdi_tiles(d,0);}
static void gdi_polys(HDC d,int s){(void)s;gdi_tiles(d,1);}
static void gdi_clip(HDC d,int s){HRGN r=CreateEllipticRgn(40,30,220,210);(void)s;gdi_fill(d,0,0,GW,GW,RGB(13,20,31));SelectClipRgn(d,r);gdi_fill(d,0,0,GW,GW,RGB(240,210,60));SelectClipRgn(d,0);DeleteObject(r);}
/* a gradient with a different colour at every pixel (s < 0: that alone), then copied onto itself 8 times, 3 pixels a step, in direction s */
static void gdi_grad(HDC d,int s){static U32 grad[GW*GW];BITMAPINFO bi;int x,y,i,dx=s==0?3:s==1?-3:0,dy=s==2?3:s==3?-3:0;
 for(y=0;y<GW;y++)for(x=0;x<GW;x++)grad[y*GW+x]=(U32)(x*255/GW)<<16|(U32)(y*255/GW)<<8|(U32)((x^y)&255);
 memset(&bi,0,sizeof(bi));bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bi.bmiHeader.biWidth=GW;bi.bmiHeader.biHeight=-GW;bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;
 SetDIBitsToDevice(d,0,0,GW,GW,0,0,0,GW,grad,&bi,DIB_RGB_COLORS);
 if(s>=0)for(i=0;i<8;i++)BitBlt(d,96+dx*(i+1),96+dy*(i+1),64,64,d,96+dx*i,96+dy*i,SRCCOPY);}
static void gdi_check(const char *code,const char *name,void (*f)(HDC,int),int s,int canary) {
 RES r;int i,x,y;
 SKIP_OLD();
 start_static(&r,name);
 f(g_sdc,s);GdiFlush();Sleep(30);gdi_read(g_sdc,gimg);f(g_mdc,s);GdiFlush();gdi_read(g_mdc,gref);
 for(i=0;i<GW*GW;i++)if(gimg[i]!=gref[i]){U32 a=gimg[i],b=gref[i];int d=0,s,e;for(s=0;s<24;s+=8){e=abs((int)((a>>s)&255)-(int)((b>>s)&255));if(e>d)d=e;}
  if(d>24)bad_px(&r,i%GW,i/GW);else col_px(&r,i%GW,i/GW);}
 if(canary)for(y=9;y<247;y++)for(x=9;x<247;x++){U32 c=gimg[y*GW+x];if(((c>>16)&255)>=220&&((c>>8)&255)<=35&&(c&255)>=220&&gref[y*GW+x]==c)bad_px(&r,x,y);} /* a hole both share */
 memset(rgb,0,sizeof(rgb));for(y=0;y<GW;y++)for(x=0;x<GW;x++){U32 c=gimg[y*GW+x];BYTE *o=rgb+(y*W+x)*3;o[0]=(BYTE)(c>>16);o[1]=(BYTE)(c>>8);o[2]=(BYTE)c;}
 done_static(&r,code);
}
static void suite_gdi(int bpp) {
 DEVMODEA dm;struct {BITMAPINFOHEADER h;U32 m[3];} bi,q;HBITMAP rbm=0,mbm=0,cb;void *mbits=0;int got;
 g_lost=0;
 if(only_new&&only_new!=2)return;
 n_bmp=0;bpp_now=bpp;api_now="GD";cur_new=2;
 fpu_say("after OpenGL, before GDI");say("\n== GDI on the screen against Microsoft's DIB engine, %dx%d %d bits\n",W,H,bpp);
 memset(&dm,0,sizeof(dm));dm.dmSize=sizeof(dm);dm.dmPelsWidth=W;dm.dmPelsHeight=H;dm.dmBitsPerPel=(DWORD)bpp;dm.dmFields=DM_PELSWIDTH|DM_PELSHEIGHT|DM_BITSPERPEL;
 if(ChangeDisplaySettingsA(&dm,CDS_FULLSCREEN)!=DISP_CHANGE_SUCCESSFUL){say("  the mode could not be set\n");n_skip++;cur_new=0;return;}
 SetWindowPos(wnd,HWND_TOPMOST,0,0,W,H,SWP_SHOWWINDOW);SetCursorPos(W-1,H-1);pump();Sleep(300);pump();
 g_sdc=GetDC(wnd);got=GetDeviceCaps(g_sdc,BITSPIXEL)*GetDeviceCaps(g_sdc,PLANES);
 memset(&bi,0,sizeof(bi));bi.h.biSize=sizeof(bi.h);bi.h.biWidth=GW;bi.h.biHeight=-GW;bi.h.biPlanes=1;bi.h.biBitCount=32;
 g_rdc=CreateCompatibleDC(g_sdc);rbm=CreateDIBSection(g_sdc,(BITMAPINFO*)&bi,DIB_RGB_COLORS,&g_rbits,0,0);
 if(got==16){ /* the screen's own 16-bit layout, as GDI reports it */
  memset(&q,0,sizeof(q));q.h.biSize=sizeof(q.h);cb=CreateCompatibleBitmap(g_sdc,1,1);
  if(cb){GetDIBits(g_sdc,cb,0,1,0,(BITMAPINFO*)&q,DIB_RGB_COLORS);if(q.h.biCompression==BI_BITFIELDS)GetDIBits(g_sdc,cb,0,1,0,(BITMAPINFO*)&q,DIB_RGB_COLORS);DeleteObject(cb);}
  bi.h.biBitCount=16;bi.h.biCompression=BI_BITFIELDS;
  if(q.h.biCompression==BI_BITFIELDS&&q.m[0]){bi.m[0]=q.m[0];bi.m[1]=q.m[1];bi.m[2]=q.m[2];}else{bi.m[0]=0x7C00;bi.m[1]=0x03E0;bi.m[2]=0x001F;}
  say("  the screen's 16-bit layout: %04lX %04lX %04lX\n",bi.m[0],bi.m[1],bi.m[2]);}
 else if(got!=32){say("  the screen is %d bits a pixel: not run\n",got);n_skip++;}
 if(got==16||got==32){g_mdc=CreateCompatibleDC(g_sdc);mbm=CreateDIBSection(g_sdc,(BITMAPINFO*)&bi,DIB_RGB_COLORS,&mbits,0,0);}
 if(!rbm||!g_rbits||((got==16||got==32)&&(!mbm||!mbits))){say("  DIB sections not made: not run\n");n_skip++;}
 else if(got==16||got==32){HGDIOBJ o1=SelectObject(g_rdc,rbm),o2=SelectObject(g_mdc,mbm);
   gdi_check("GD1","tiles: FillRect",gdi_rects,0,1);gdi_check("GD2","tiles: Polygon, two triangles a tile",gdi_polys,0,1);
  gdi_check("GD3","clip region (an ellipse)",gdi_clip,0,0);gdi_check("GD4","gradient: SetDIBitsToDevice from 32 bits",gdi_grad,-1,0);
  gdi_check("GD5","gradient copied onto itself: right",gdi_grad,0,0);gdi_check("GD6","copied onto itself: left",gdi_grad,1,0);
  gdi_check("GD7","copied onto itself: down",gdi_grad,2,0);gdi_check("GD8","copied onto itself: up",gdi_grad,3,0);
  SelectObject(g_rdc,o1);SelectObject(g_mdc,o2);}
 if(g_mdc)DeleteDC(g_mdc);g_mdc=0;if(mbm)DeleteObject(mbm);DeleteDC(g_rdc);g_rdc=0;if(rbm)DeleteObject(rbm);ReleaseDC(wnd,g_sdc);g_sdc=0;
 ChangeDisplaySettingsA(0,0);pump();cur_new=0;
}

/* ======================================================================== v2.1: the resource line and the lost device */
static void res_say(const char *code) {
 MEMORYSTATUS ms;SYSTEMTIME st;char vm[64];
 memset(&ms,0,sizeof(ms));ms.dwLength=sizeof(ms);GlobalMemoryStatus(&ms);GetLocalTime(&st);vm[0]=0;
 if(dev8)sprintf(vm,", texture memory %lu KB free",(U32)(((U32(__stdcall*)(void*))VT(dev8,4))(dev8)>>10));
 else if(dd&&dev){DDSCAPS2 c;DWORD tot=0,fr=0;memset(&c,0,sizeof(c));c.dwCaps=DDSCAPS_VIDEOMEMORY|DDSCAPS_LOCALVIDMEM;if(SUCCEEDED(IDirectDraw7_GetAvailableVidMem(dd,&c,&tot,&fr)))sprintf(vm,", video memory %lu of %lu KB free",(U32)(fr>>10),(U32)(tot>>10));}
 say("  > %s%d %-4s %02u:%02u:%02u  RAM %lu MB free, swap %lu MB, address space %lu MB%s\n",api_now,bpp_now,code,st.wHour,st.wMinute,st.wSecond,
  (U32)(ms.dwAvailPhys>>20),(U32)(ms.dwAvailPageFile>>20),(U32)(ms.dwAvailVirtual>>20),vm);
}
static void lost_check(void) {
 const char *how=0;
 if(g_lost)return;
 if(dev8){if(((HRESULT(__stdcall*)(void*))VT(dev8,3))(dev8))how="Direct3D 8's TestCooperativeLevel";}
 else if(dd&&dev){if(IDirectDraw7_TestCooperativeLevel(dd)!=DD_OK)how="DirectDraw's TestCooperativeLevel";}
 else if(hrc&&g_away&&GetForegroundWindow()!=wnd)how="the OpenGL window lost the foreground";
 if(!how)return;
 g_lost=1;n_lost++;say("  ** the device was lost (%s): another program took the screen (Alt-Tab, Ctrl-Esc, a message box); the section ends here\n",how);
}
/* ======================================================================== main */
static LRESULT CALLBACK proc(HWND w,UINT m,WPARAM a,LPARAM b){if(m==WM_SETCURSOR){SetCursor(0);return TRUE;}if(m==WM_KEYDOWN&&a==VK_ESCAPE){g_stop=3;return 0;}
 if(m==WM_CLOSE){g_stop=3;return 0;}if(m==WM_ACTIVATEAPP&&!a)g_away=1;return DefWindowProcA(w,m,a,b);} /* v2.1: Esc and Alt+F4 stop the run */
static HWND new_window(void){HWND h=CreateWindowA("VXCRACK","VXCRACK",WS_POPUP|WS_VISIBLE,0,0,W,H,0,0,GetModuleHandleA(0),0);if(h){SetForegroundWindow(h);SetFocus(h);}pump();return h;}
static void quake_like(HWND h);
static int fresh_window(void){HWND h=new_window(),old=wnd;if(!h)return 0;wnd=h;if(old)DestroyWindow(old);g_away=0;pump();return 1;} /* v2.1: a new window a section */
static void t1_end(void){timeEndPeriod(1);}
int main(int argc,char **argv);
#ifdef VX_GUI /* v2.5W: the same program without a console (no DOS VM beside it); built with -l=nt_win -DVX_GUI */
int WINAPI WinMain(HINSTANCE hi,HINSTANCE hp,LPSTR cl,int sh){(void)hi;(void)hp;(void)cl;(void)sh;return main(__argc,__argv);}
#endif
int main(int argc,char **argv) {
 WNDCLASSA wc;OSVERSIONINFOA ov;int i,b,do7=0,do8=0,dog=0,dow=0,b16=0,b32=0;DWORD t0=GetTickCount();
 for(i=1;i<argc;i++){if(!strcmp(argv[i],"7"))do7=1;else if(!strcmp(argv[i],"8"))do8=1;else if(!lstrcmpiA(argv[i],"G"))dog=1;else if(!lstrcmpiA(argv[i],"W")||!lstrcmpiA(argv[i],"GDI"))dow=1;
  else if(!strcmp(argv[i],"16"))b16=1;else if(!strcmp(argv[i],"32"))b32=1;else if(!lstrcmpiA(argv[i],"N"))only_new=1;else if(!lstrcmpiA(argv[i],"D"))only_new=2;else if(!_strnicmp(argv[i],"SECS=",5)&&atoi(argv[i]+5)>0&&atoi(argv[i]+5)<=600)g_secs=atoi(argv[i]+5);
  else if(!_strnicmp(argv[i],"SLOW=",5)&&atoi(argv[i]+5)>0&&atoi(argv[i]+5)<=1000)g_slow=atoi(argv[i]+5);
  else if(!lstrcmpiA(argv[i],"CRUMB"))crumb_open();else if(!lstrcmpiA(argv[i],"WATCH")){crumb_open();w_on=1;}else if(!lstrcmpiA(argv[i],"WGLSWAP"))g_usewgl=1;else if(!lstrcmpiA(argv[i],"NORB"))g_norb=1;else if(!lstrcmpiA(argv[i],"RBFINISH"))g_rbfinish=1;
  else if(!lstrcmpiA(argv[i],"GETMSG"))g_getmsg=1;else if(!lstrcmpiA(argv[i],"HIDECUR"))g_hidecur=1;else if(!lstrcmpiA(argv[i],"TIMER1"))g_timer1=1;
  else if(!_strnicmp(argv[i],"PRESTART=",9)&&atoi(argv[i]+9)>0&&atoi(argv[i]+9)<=600)g_prestart=atoi(argv[i]+9);
  else if(!_strnicmp(argv[i],"PREMODE=",8)&&atoi(argv[i]+8)>0&&atoi(argv[i]+8)<=600)g_premode=atoi(argv[i]+8);
  else if(!_strnicmp(argv[i],"IDLE=",5)&&atoi(argv[i]+5)>0&&atoi(argv[i]+5)<=600)g_idle=atoi(argv[i]+5);
  else if(!_strnicmp(argv[i],"RECTX=",6)&&atoi(argv[i]+6)>0&&atoi(argv[i]+6)<=600)g_rectx=atoi(argv[i]+6);
  else if(!lstrcmpiA(argv[i],"MESH=24"))mesh_force=24;else if(!lstrcmpiA(argv[i],"MESH=53"))mesh_force=53;
  else if(!lstrcmpiA(argv[i],"CALLS")||!lstrcmpiA(argv[i],"CALLS=F")){calls_frames=argv[i][5]!=0;hcalls=CreateFileA("VXCALLS.TXT",GENERIC_WRITE,FILE_SHARE_READ,0,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL|FILE_FLAG_WRITE_THROUGH,0);}
  else if(!lstrcmpiA(argv[i],"FPU=24"))fpu_force=24;else if(!lstrcmpiA(argv[i],"FPU=53"))fpu_force=53;
  else if(!_strnicmp(argv[i],"ONLY=",5)&&strlen(argv[i])<240){char *q;sprintf(only_codes,",%s,",argv[i]+5);for(q=only_codes;*q;q++)if(*q>='a'&&*q<='z')*q=(char)(*q-32);}
  else if(!lstrcmpiA(argv[i],"BASE"))base_force=1;
  else if(!strncmp(argv[i],"RB=",3)||!strncmp(argv[i],"rb=",3)){rb_every=atoi(argv[i]+3);if(rb_every<1){printf("RB=%s: RB must be 1 or more (1 reads every frame)\n",argv[i]+3);return 1;}}
  else{printf("VXCRACK21: unknown option %s\nUsage: VXCRACK21 [7] [8] [G] [W] [16] [32] [N] [D] [BASE] [RB=n] [ONLY=P9,H5,...] [FPU=24|FPU=53] [MESH=24|MESH=53] [CALLS|CALLS=F] [SECS=n]\n",argv[i]);return 1;}}
 full_run=((!do7&&!do8&&!dog&&!dow)||(do7&&do8&&dog&&dow))&&b16==b32&&!only_new&&!only_codes[0]&&!fpu_force&&!mesh_force&&!g_secs&&!g_slow&&!g_prestart&&!g_premode&&!g_idle&&!g_getmsg&&!g_hidecur&&!g_timer1&&!g_norb&&!g_rbfinish&&hcalls==INVALID_HANDLE_VALUE;
 w_start(); /* v2.9: the watch from the start, so the modules loaded during the OpenGL setup show when */
 if(g_timer1){timeBeginPeriod(1);atexit(t1_end);} /* v2.6: TIMER1: the system timer at 1 ms, as Quake 2 sets it; put back at exit */
 if(!do7&&!do8&&!dog&&!dow)do7=do8=dog=dow=1;if(!b16&&!b32)b16=b32=1;
 logf=fopen("VXCRACK21.TXT","w");if(!logf)return 1;
 memset(&ov,0,sizeof(ov));ov.dwOSVersionInfoSize=sizeof(ov);GetVersionExA(&ov);
 say("VXCRACK v2.10: cracks between triangles that share an edge, and what else a picture can get wrong; every line should show 0 bad%s\n",only_new==1?" (N: the v1.4 checks only)":only_new==2?" (D: the v1.5 checks only)":"");
 base_load();if(base_rb>=0&&!base_found)say("baseline: VXCRK21.BAS was not made with RB=%d: not compared%s\n",rb_every,base_force?" (BASE: written again for this RB)":"; VXCRACK21 BASE writes it for this RB");
 else say("baseline: %s\n",base_force?"VXCRK21.BAS is written again at the end (BASE)":base_found?"VXCRK21.BAS: pictures that changed are marked":"none yet: VXCRK21.BAS is written at the end of a complete run");
 say("Windows %lu.%lu build %lu %s; %d frames a variant, read back %d of them (RB=%d%s); one thread\n",(U32)ov.dwMajorVersion,(U32)ov.dwMinorVersion,(U32)(ov.dwBuildNumber&0xFFFF),ov.szCSDVersion,FRAMES,rd_count(),rb_every,
  rb_every==1?": every frame":": every RB-th and the last");
 {DISPLAY_DEVICEA d;BOOL (WINAPI *edd)(LPCSTR,DWORD,DISPLAY_DEVICEA*,DWORD)=(BOOL (WINAPI*)(LPCSTR,DWORD,DISPLAY_DEVICEA*,DWORD))GetProcAddress(GetModuleHandleA("USER32.DLL"),"EnumDisplayDevicesA");
  memset(&d,0,sizeof(d));d.cb=sizeof(d);if(edd&&edd(0,0,&d,0))say("display: %s\n",d.DeviceString);}
 memset(&wc,0,sizeof(wc));wc.lpfnWndProc=proc;wc.hInstance=GetModuleHandleA(0);wc.lpszClassName="VXCRACK";wc.hbrBackground=(HBRUSH)GetStockObject(BLACK_BRUSH);RegisterClassA(&wc);
 wnd=new_window();if(!wnd){say("no window\n");fclose(logf);return 1;}
 for(b=0;b<2&&!g_stop;b++){int bp=b?32:16;if((bp==16&&!b16)||(bp==32&&!b32))continue;
  if(do7&&!g_stop)suite7(bp,0);if(do7&&!g_stop)suite7(bp,1);
  if(do8&&!g_stop)suite8(bp,1);if(do8&&!g_stop)suite8(bp,0);
  if(dog&&!g_stop)suiteg(bp);if(dow&&!g_stop)suite_gdi(bp);}
 DestroyWindow(wnd);pump();
 if(g_stop)say("\nSTOPPED (Esc or Alt+F4); the baseline is not written\n");
 else if(n_lost)say("\na device was lost (above); the baseline is not written\n");
 else if(n_skip)say("\nsome variants were not run or failed (above); the baseline is not written\n");
 else if(!full_run)say("\nonly part of the tests ran (options); the baseline is not written\n");
 else if(base_force||(!base_found&&base_rb<0))base_save();
 {int a,c;for(a=0;a<K_N;a++)for(c=0;c<FRAMES;c++)if(maskbits[a][c]){free(maskbits[a][c]);maskbits[a][c]=0;}}
 if(h_d3d8){FreeLibrary(h_d3d8);h_d3d8=0;}if(h_ddraw){FreeLibrary(h_ddraw);h_ddraw=0;}
 say("\nSUMMARY: %d variants run, %d with holes, %d with the second pass missing, %d with wrong colours, %d with texture seams, %d with pixels drawn twice, %d drawing outside the viewport, %d other checks wrong, %d with colour differences only, %d not run or failed, %d devices lost; %lu seconds\n",
  n_var,n_holes,n_miss,n_wrong,n_seam,n_twice,n_leak,n_other,n_col,n_skip,n_lost,(U32)((GetTickCount()-t0)/1000));
 if(base_found&&!base_force)say("pictures changed since the baseline: %d%s\n",n_changed,n_changed?" (marked above; VXCRACK21 BASE once they are confirmed right)":"");
 if(n_bad)say("PROBLEMS FOUND: the lines marked ** name the paths (BMPs of the first bad frames are next to this file)\n");
 else if(n_skip||n_lost||g_stop)say("no bad frames in what was read, but not everything was checked (variants not run or failed, devices lost, or stopped): see above\n");
 else say("nothing wrong on any path\n");
 if(n_col)say("colour differences only (the shapes right, the colours a little off) on the lines marked ~\n");
 fclose(logf);return 0;
}
