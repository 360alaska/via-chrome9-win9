/* VXCKLM v1.4 (driver .900I, CRITIQUE_R18B R10-452): the SELECTARG1 and DISABLE cases again with ALPHABLENDENABLE (SRCALPHA,
 * INVSRCALPHA): the alpha that ckey_c0 moves into C0 must be the texture's (or diffuse's) 1, or the drawn half blends away to the blue
 * (.900H's rewrite left the other operand's alpha at selector 5, 0.0: A x 0).
 * VXCKLM v1.3 (driver .900C): the pink draws' case (a keyed DXT1 texture drawn pink, forced on by TEXDBG BC 4DF0005, off at the end).
 * VXCKLM v1.2 (driver .900B, R10-410c): a case during which the 3D engine was reset is named (the VxD's generation, VX_IOCTL_3DN_INFO)
 * and the surfaces are restored before the next case (T900A: the reset in the SELECTARG1 / DISABLE cases left every case after it with
 * the context lost, so the specular cases told nothing); QueryPhases 1196 (stage 0's alpha moved into C0) per case.
 * VXCKLM v1.1 (driver .900A, R10-410 built in): every case expected to pass; the keyed draws drawn without their highlight (QueryPhases
 * 1188) and the 0x1000 primitives by site (1189-1195) per case; a case whose EndScene or DrawPrimitive fails prints the HAL's last
 * DrawPrimitives2 answer (callback, HRESULT, opcode, offset, the lost reason), to trace v1.0's SCENE_END_FAILED.
 * VXCKLM v1.0 (driver .900; R10-410): a colour-keyed texture under a light map, as Expendable draws its weapons and level pieces.
 * Stage 0: the keyed texture, MODULATE(TEXTURE, DIFFUSE); stage 1: a light map on coordinate set 1, MODULATE2X(TEXTURE, CURRENT);
 * COLORKEYENABLE on. Each case draws a 64 x 64 square into an off-screen 3D surface over blue and reads two pixels back:
 * the keyed half must show the blue, the other half must be drawn (green). Cases: SPECULARENABLE 0 and 1, each with stage 0's
 * ALPHAOP MODULATE, SELECTARG1 and DISABLE; and three controls (no key; the key with stage 1 off, with and without specular).
 * For each case the HAL's left-out count and reason (VX_D3D_QueryStats) and its colour-key refusals by cause (QueryPhases 948-950)
 * are read before and after, so a case that draws nothing says why.
 * On .900 the core refuses the program with specular and two stages (4 instructions; ckey_c0 takes 2-3): those cases are expected
 * to FAIL there ("left out", 0x1000, word 949) and to pass once R10-410 is in. Nothing is shown on the screen. Desktop 16 or 32 bits.
 * Log: VXCKLM.TXT (appended). Direct3D 7 interfaces (the same driver calls as Expendable's DirectX 6: DrawPrimitives2 and stage
 * states). MIT, 2026, 360ALASKA. */
#include <windows.h>
#include <ddraw.h>
#include <d3d.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

static const GUID iid_dd7={0x15E65EC0UL,0x3B9C,0x11D2,{0xB9,0x2F,0x00,0x60,0x97,0x97,0xEA,0x5B}};
static const GUID iid_d3d7={0xF5049E77UL,0x4861,0x11D2,{0xA4,0x07,0x00,0xA0,0xC9,0x06,0x29,0xA8}};
static const GUID iid_hal={0x84E63DE0UL,0x46AA,0x11CF,{0x81,0x6F,0x00,0x00,0xC0,0x20,0x15,0x6E}};
typedef struct {DWORD cb,version,enabled,creates,dp2,legacy_draws,render_states,last_callback,last_hr,last_opcode,last_offset,native_packets,
 dropped,drop_why,lost_why,lost_value,lost_count,build,batched,recovered,drop_state[8];} diag_t; /* vx_d3d_diag.h */
typedef struct {float x,y,z,rhw;DWORD diffuse,specular;float u0,v0,u1,v1;} vtx;
#define FVF (D3DFVF_XYZRHW|D3DFVF_DIFFUSE|D3DFVF_SPECULAR|D3DFVF_TEX2)

static FILE *lf;static int fails,cases;static DWORD bpp;
static LPDIRECTDRAW7 dd;static LPDIRECTDRAWSURFACE7 rt,tk,tl;static LPDIRECT3D7 d3;static LPDIRECT3DDEVICE7 dv;
static DWORD (WINAPI *qstats)(diag_t *);static DWORD (WINAPI *qphases)(DWORD *,DWORD);
static void say(const char *f,...) {static char b[2048];va_list a;va_start(a,f);_vsnprintf(b,sizeof(b)-1,f,a);b[sizeof(b)-1]=0;va_end(a);if(lf){fputs(b,lf);fflush(lf);}fputs(b,stdout);}

typedef struct {DWORD dropped,why,ck[3],sd,s1k[7],cb,hr,op,off,lw,lv,c0a,gen,fault,pink,pk1000;int ok;} snap_t;static int scene_bad;
static HANDLE vxd=INVALID_HANDLE_VALUE; /* v1.2: the 3D engine's generation (a reset moves it on) */
static void snap(snap_t *s) {
 static DWORD o[1210];diag_t d;memset(s,0,sizeof(*s));
 memset(&d,0,sizeof(d));d.cb=sizeof(d);
 if(qstats&&qstats(&d)){s->dropped=d.dropped;s->why=d.drop_why;s->cb=d.last_callback;s->hr=d.last_hr;s->op=d.last_opcode;s->off=d.last_offset;s->lw=d.lost_why;s->lv=d.lost_value;s->ok|=1;}
 memset(o,0,sizeof(o));if(qphases&&qphases(o,1203)>950){int k;s->pink=o[1197];s->pk1000=o[1198];s->ck[0]=o[948];s->ck[1]=o[949];s->ck[2]=o[950];s->sd=o[1188];for(k=0;k<7;k++)s->s1k[k]=o[1189+k];s->c0a=o[1196];s->ok|=2;}
 {DWORD i3[32],got=0;memset(i3,0,sizeof(i3));if(vxd!=INVALID_HANDLE_VALUE&&DeviceIoControl(vxd,0x85500020UL,0,0,i3,sizeof(i3),&got,0)&&got>=56){s->gen=i3[3];s->fault=i3[13];s->ok|=4;}}
}
/* an 8 x 8 R5G6B5 texture in video memory filled by fn (0x00RRGGBB), keyed when key */
static LPDIRECTDRAWSURFACE7 texture(DWORD (*fn)(int,int),int key) {
 DDSURFACEDESC2 s;LPDIRECTDRAWSURFACE7 t=NULL;HRESULT hr;int x,y;
 memset(&s,0,sizeof(s));s.dwSize=sizeof(s);s.dwFlags=DDSD_CAPS|DDSD_WIDTH|DDSD_HEIGHT|DDSD_PIXELFORMAT;s.dwWidth=8;s.dwHeight=8;
 s.ddpfPixelFormat.dwSize=sizeof(DDPIXELFORMAT);s.ddpfPixelFormat.dwFlags=DDPF_RGB;s.ddpfPixelFormat.dwRGBBitCount=16;
 s.ddpfPixelFormat.dwRBitMask=0xF800;s.ddpfPixelFormat.dwGBitMask=0x07E0;s.ddpfPixelFormat.dwBBitMask=0x001F;
 s.ddsCaps.dwCaps=DDSCAPS_TEXTURE|DDSCAPS_VIDEOMEMORY;
 hr=IDirectDraw7_CreateSurface(dd,&s,&t,NULL);if(FAILED(hr)){say("   texture: CreateSurface %08lX\n",(DWORD)hr);return NULL;}
 memset(&s,0,sizeof(s));s.dwSize=sizeof(s);
 hr=IDirectDrawSurface7_Lock(t,NULL,&s,DDLOCK_WAIT|DDLOCK_WRITEONLY,NULL);
 if(FAILED(hr)){say("   texture: Lock %08lX\n",(DWORD)hr);IDirectDrawSurface7_Release(t);return NULL;}
 for(y=0;y<8;y++)for(x=0;x<8;x++){DWORD c=fn(x,y),r=(c>>16)&255,g=(c>>8)&255,b=c&255;((WORD*)((BYTE*)s.lpSurface+y*s.lPitch))[x]=(WORD)(((r>>3)<<11)|((g>>2)<<5)|(b>>3));}
 IDirectDrawSurface7_Unlock(t,NULL);
 if(key){DDCOLORKEY k;k.dwColorSpaceLowValue=k.dwColorSpaceHighValue=0xF81F;hr=IDirectDrawSurface7_SetColorKey(t,DDCKEY_SRCBLT,&k);if(FAILED(hr))say("   SetColorKey %08lX\n",(DWORD)hr);}
 return t;
}
static DWORD t_key(int x,int y) {(void)y;return x<4?0xFF00FFUL:0x00FF00UL;} /* left half magenta (the key), right half green */
static DWORD t_lmap(int x,int y) {(void)x;(void)y;return 0x808080UL;}         /* the light map: mid grey (x2 = about 1) */
static DWORD pixel(int x,int y) {
 DDSURFACEDESC2 s;DWORD v=0xFFFFFFFFUL;memset(&s,0,sizeof(s));s.dwSize=sizeof(s);
 if(FAILED(IDirectDrawSurface7_Lock(rt,NULL,&s,DDLOCK_WAIT|DDLOCK_READONLY,NULL)))return v;
 if(bpp==16){WORD p=((WORD*)((BYTE*)s.lpSurface+y*s.lPitch))[x];DWORD r=(p>>11)&31,g=(p>>5)&63,b=p&31;v=(((r<<3)|(r>>2))<<16)|(((g<<2)|(g>>4))<<8)|((b<<3)|(b>>2));}
 else v=((DWORD*)((BYTE*)s.lpSurface+y*s.lPitch))[x]&0xFFFFFFUL;
 IDirectDrawSurface7_Unlock(rt,NULL);return v;
}
static void clear_blue(void) {
 DDBLTFX f;memset(&f,0,sizeof(f));f.dwSize=sizeof(f);f.dwFillColor=bpp==16?0x001F:0x0000FF;
 IDirectDrawSurface7_Blt(rt,NULL,NULL,NULL,DDBLT_COLORFILL|DDBLT_WAIT,&f);
}
static int near_(DWORD p,DWORD want,int tol) {int k;if(p==0xFFFFFFFFUL)return 0;for(k=0;k<3;k++){int a=(int)((p>>(k*8))&255),b=(int)((want>>(k*8))&255);if(a-b>tol||b-a>tol)return 0;}return 1;}
static void rs(D3DRENDERSTATETYPE id,DWORD v) {HRESULT hr=IDirect3DDevice7_SetRenderState(dv,id,v);if(FAILED(hr))say("   SetRenderState(%lu, %lu): %08lX\n",(DWORD)id,v,(DWORD)hr);}
static void ts(DWORD st,D3DTEXTURESTAGESTATETYPE id,DWORD v) {HRESULT hr=IDirect3DDevice7_SetTextureStageState(dv,st,id,v);if(FAILED(hr))say("   SetTextureStageState(%lu, %lu, %lu): %08lX\n",st,(DWORD)id,v,(DWORD)hr);}
static void square(void) {
 vtx v[4];int i;HRESULT hr;static const float px[4]={16,80,16,80},py[4]={16,16,80,80};
 for(i=0;i<4;i++){v[i].x=px[i];v[i].y=py[i];v[i].z=0.5f;v[i].rhw=1.0f;v[i].diffuse=0xFFFFFFFFUL;v[i].specular=0xFF000000UL;
  v[i].u0=v[i].u1=(i&1)?1.0f:0.0f;v[i].v0=v[i].v1=(i&2)?1.0f:0.0f;}
 scene_bad=0;hr=IDirect3DDevice7_BeginScene(dv);if(FAILED(hr)){say("   BeginScene %08lX\n",(DWORD)hr);scene_bad=1;return;}
 hr=IDirect3DDevice7_DrawPrimitive(dv,D3DPT_TRIANGLESTRIP,FVF,v,4,0);if(FAILED(hr)){say("   DrawPrimitive %08lX\n",(DWORD)hr);scene_bad=1;}
 hr=IDirect3DDevice7_EndScene(dv);if(FAILED(hr)){say("   EndScene %08lX\n",(DWORD)hr);scene_bad=1;}
}
/* one case: key on or off, stage 1 on or off, SPECULARENABLE, stage 0's ALPHAOP; expect: 1 keyed (left blue, right green),
 * 0 not keyed (left magenta, right green) */
/* v1.2: after an engine reset the surfaces are lost (DirectDraw's rule): restored, the textures made again, so each case after stands alone */
static void recover(void) {
 IDirectDraw7_RestoreAllSurfaces(dd);
 if(tk)IDirectDrawSurface7_Release(tk);if(tl)IDirectDrawSurface7_Release(tl);
 tk=texture(t_key,1);tl=texture(t_lmap,0);
 if(dv){IDirect3DDevice7_SetTexture(dv,0,tk);IDirect3DDevice7_SetTexture(dv,1,tl);}
}
/* v1.3 (.900C, the owner's pink draws): a keyed DXT1 texture (the key cannot be built on DXT: 0x1000, word 948) is drawn pink while
 * VXCKLM forces the pink draws on (TEXDBG BC 4DF0005; with logging off they are otherwise left out): both halves magenta FF00FF, one draw
 * drawn pink (QueryPhases 1197), counted under 0x1000 (1198) */
static LPDIRECTDRAWSURFACE7 texture_dxt1(void) {
 DDSURFACEDESC2 s;LPDIRECTDRAWSURFACE7 t=NULL;HRESULT hr;int k;
 memset(&s,0,sizeof(s));s.dwSize=sizeof(s);s.dwFlags=DDSD_CAPS|DDSD_WIDTH|DDSD_HEIGHT|DDSD_PIXELFORMAT;s.dwWidth=8;s.dwHeight=8;
 s.ddpfPixelFormat.dwSize=sizeof(DDPIXELFORMAT);s.ddpfPixelFormat.dwFlags=DDPF_FOURCC;s.ddpfPixelFormat.dwFourCC=MAKEFOURCC('D','X','T','1');
 s.ddsCaps.dwCaps=DDSCAPS_TEXTURE|DDSCAPS_VIDEOMEMORY;
 hr=IDirectDraw7_CreateSurface(dd,&s,&t,NULL);if(FAILED(hr)){say("   DXT1 texture: CreateSurface %08lX (not judged)\n",(DWORD)hr);return NULL;}
 memset(&s,0,sizeof(s));s.dwSize=sizeof(s);
 if(FAILED(IDirectDrawSurface7_Lock(t,NULL,&s,DDLOCK_WAIT|DDLOCK_WRITEONLY,NULL))){IDirectDrawSurface7_Release(t);return NULL;}
 for(k=0;k<4;k++){WORD *b=(WORD*)((BYTE*)s.lpSurface+k*8);b[0]=0x07E0;b[1]=0x07E0;b[2]=0;b[3]=0;} /* four 4x4 blocks, all green */
 IDirectDrawSurface7_Unlock(t,NULL);
 {DDCOLORKEY ck;ck.dwColorSpaceLowValue=ck.dwColorSpaceHighValue=0xF81F;IDirectDrawSurface7_SetColorKey(t,DDCKEY_SRCBLT,&ck);}
 return t;
}
static void pink_case(void) {
 snap_t a,b;DWORD l,r;int ok;LPDIRECTDRAWSURFACE7 x=texture_dxt1();
 if(!x)return;
 IDirect3DDevice7_SetTexture(dv,0,x);IDirect3DDevice7_SetTexture(dv,1,NULL);
 ts(0,D3DTSS_COLOROP,D3DTOP_SELECTARG1);ts(0,D3DTSS_COLORARG1,D3DTA_TEXTURE);ts(0,D3DTSS_ALPHAOP,D3DTOP_SELECTARG1);ts(0,D3DTSS_ALPHAARG1,D3DTA_TEXTURE);
 ts(1,D3DTSS_COLOROP,D3DTOP_DISABLE);ts(1,D3DTSS_ALPHAOP,D3DTOP_DISABLE);
 rs(D3DRENDERSTATE_COLORKEYENABLE,1);rs(D3DRENDERSTATE_SPECULARENABLE,0);
 snap(&a);clear_blue();square();l=pixel(24,48);r=pixel(72,48);snap(&b);
 ok=near_(l,0xFF00FF,40)&&near_(r,0xFF00FF,40)&&(!(a.ok&2)||(b.pink-a.pink==1&&b.pk1000-a.pk1000==1));
 cases++;if(!ok)fails++;
 say("%s a keyed DXT1 texture (the key cannot be built on DXT): drawn pink\n   left %06lX, right %06lX (want FF00FF both); drawn pink %lu (want 1), under 0x1000 %lu (want 1); left out %lu\n",
  ok?"PASS":"FAIL",l,r,b.pink-a.pink,b.pk1000-a.pk1000,b.dropped-a.dropped);
 IDirect3DDevice7_SetTexture(dv,0,tk);IDirect3DDevice7_SetTexture(dv,1,tl);IDirectDrawSurface7_Release(x);
}
static DWORD pink_force(DWORD on) {DWORD i[2],o[8],got=0;i[0]=0xBC;i[1]=on==2?0x4DF0006UL:on?0x4DF0005UL:0x4DF0004UL;memset(o,0,sizeof(o));
 if(vxd==INVALID_HANDLE_VALUE||!DeviceIoControl(vxd,0x85500022UL,i,8,o,32,&got,0)||(o[0]&0xFF)!=0xBC)return 0xFFFFFFFFUL;return o[2]|(o[3]<<1);}
static int blend; /* v1.4: the next case drawn with ALPHABLENDENABLE (SRCALPHA, INVSRCALPHA) */
static void one(const char *name,int key,int stage1,int spec,DWORD aop,int expect_keyed,int known_bad) {
 snap_t a,b;DWORD l,r;int drawn,keyed,ok;
 ts(0,D3DTSS_COLOROP,D3DTOP_MODULATE);ts(0,D3DTSS_COLORARG1,D3DTA_TEXTURE);ts(0,D3DTSS_COLORARG2,D3DTA_DIFFUSE);
 ts(0,D3DTSS_ALPHAOP,aop);ts(0,D3DTSS_ALPHAARG1,D3DTA_TEXTURE);ts(0,D3DTSS_ALPHAARG2,D3DTA_DIFFUSE);ts(0,D3DTSS_TEXCOORDINDEX,0);
 if(stage1){ts(1,D3DTSS_COLOROP,D3DTOP_MODULATE2X);ts(1,D3DTSS_COLORARG1,D3DTA_TEXTURE);ts(1,D3DTSS_COLORARG2,D3DTA_CURRENT);ts(1,D3DTSS_ALPHAOP,D3DTOP_DISABLE);ts(1,D3DTSS_TEXCOORDINDEX,1);}
 else{ts(1,D3DTSS_COLOROP,D3DTOP_DISABLE);ts(1,D3DTSS_ALPHAOP,D3DTOP_DISABLE);}
 ts(2,D3DTSS_COLOROP,D3DTOP_DISABLE);ts(2,D3DTSS_ALPHAOP,D3DTOP_DISABLE);
 rs(D3DRENDERSTATE_COLORKEYENABLE,key);rs(D3DRENDERSTATE_SPECULARENABLE,spec);
 if(blend){rs(D3DRENDERSTATE_ALPHABLENDENABLE,1);rs(D3DRENDERSTATE_SRCBLEND,D3DBLEND_SRCALPHA);rs(D3DRENDERSTATE_DESTBLEND,D3DBLEND_INVSRCALPHA);}
 snap(&a);clear_blue();square();l=pixel(24,48);r=pixel(72,48);snap(&b);
 if(blend){rs(D3DRENDERSTATE_ALPHABLENDENABLE,0);rs(D3DRENDERSTATE_SRCBLEND,D3DBLEND_ONE);rs(D3DRENDERSTATE_DESTBLEND,D3DBLEND_ZERO);}
 drawn=!near_(r,0x0000FF,24);keyed=near_(l,0x0000FF,24);
 ok=drawn&&near_(r,0x00FF00,40)&&(expect_keyed?keyed:near_(l,0xFF00FF,40));
 cases++;if(!ok)fails++;
 say("%s %s\n   keyed half %06lX (%s), other half %06lX (%s)%s\n",ok?"PASS":"FAIL",name,l,keyed?"the background: keyed":near_(l,0xFF00FF,40)?"magenta: not keyed":"other",
  r,!drawn?(blend?"the background: NOT DRAWN (with blending: an alpha of 0)":"the background: NOT DRAWN"):near_(r,0x00FF00,40)?"green: drawn":"other",(known_bad&&spec)?" [drawn without the highlight: R10-410]":"");
 if((a.ok&1)&&(b.ok&1))say("   HAL: primitives left out %lu in this case%s",b.dropped-a.dropped,b.dropped!=a.dropped?"":"\n");
 if((a.ok&1)&&(b.ok&1)&&b.dropped!=a.dropped)say(", last reason %03lX%s\n",b.why,b.why==0x1000?" (0x1000: the key could not be built, or cube / wrap / MAXMIPLEVEL)":"");
 if((a.ok&4)&&(b.ok&4)&&b.gen!=a.gen){say("   THE 3D ENGINE WAS RESET during this case (generation %lu to %lu, fault %lu): the surfaces restored for the cases after\n",a.gen,b.gen,b.fault);recover();}
 if((a.ok&2)&&(b.ok&2)){say("   colour-key refusals (QueryPhases 948 DXT / 949 program form / 950 other): %lu / %lu / %lu; drawn without the highlight (1188): %lu; stage-0 alpha moved into C0 (1196): %lu\n",b.ck[0]-a.ck[0],b.ck[1]-a.ck[1],b.ck[2]-a.ck[2],b.sd-a.sd,b.c0a-a.c0a);
  {int k,any=0;for(k=0;k<7;k++)if(b.s1k[k]!=a.s1k[k])any=1;if(any)say("   0x1000 primitives by site (cube volume units key maxmip wrap wide): %lu %lu %lu %lu %lu %lu %lu\n",b.s1k[0]-a.s1k[0],b.s1k[1]-a.s1k[1],b.s1k[2]-a.s1k[2],b.s1k[3]-a.s1k[3],b.s1k[4]-a.s1k[4],b.s1k[5]-a.s1k[5],b.s1k[6]-a.s1k[6]);}}
 if(scene_bad&&(b.ok&1))say("   the HAL's last DrawPrimitives2: callback %lu, HRESULT %08lX, opcode %lu at offset %lu; lost reason %lX value %lX\n",b.cb,b.hr,b.op,b.off,b.lw,b.lv);
}
typedef HRESULT (WINAPI *CREATEEX)(GUID *,LPVOID *,REFIID,IUnknown *);
int main(void) {
 HMODULE m,hal;CREATEEX cx;HRESULT hr;DDSURFACEDESC2 s;D3DVIEWPORT7 vp;HDC dc;SYSTEMTIME t;
 lf=fopen("VXCKLM.TXT","a");GetLocalTime(&t);
 vxd=CreateFileA("\\\\.\\VX85598",0,0,0,OPEN_EXISTING,0,0);
 say("\n==== VXCKLM v1.4 (driver .900I, R10-452: alpha-blended keyed cases) %04u-%02u-%02u %02u:%02u:%02u ====\n",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond);
 dc=GetDC(NULL);bpp=dc?(DWORD)GetDeviceCaps(dc,BITSPIXEL):0;if(dc)ReleaseDC(NULL,dc);
 say("desktop %d x %d, %lu bits\n",GetSystemMetrics(SM_CXSCREEN),GetSystemMetrics(SM_CYSCREEN),bpp);
 if(bpp!=16&&bpp!=32){say("Set the desktop to 16 or 32 bit colour.\n");if(lf)fclose(lf);return 1;}
 m=LoadLibraryA("DDRAW.DLL");cx=m?(CREATEEX)GetProcAddress(m,"DirectDrawCreateEx"):NULL;
 if(!cx||FAILED(hr=cx(NULL,(LPVOID*)&dd,&iid_dd7,NULL))){say("DirectDrawCreateEx failed (DirectX 7 or later needed)\n");fails++;goto out;}
 hal=LoadLibraryA("VXDDRAW.DLL");
 if(hal){qstats=(DWORD (WINAPI *)(diag_t *))GetProcAddress(hal,"VX_D3D_QueryStats");qphases=(DWORD (WINAPI *)(DWORD *,DWORD))GetProcAddress(hal,"VX_D3D_QueryPhases");}
 say("VXDDRAW.DLL %s; left-out counts %s; colour-key refusal counts %s\n",hal?"loaded":"NOT LOADED (is this driver installed?)",qstats?"read":"not available",qphases?"read":"not available");
 IDirectDraw7_SetCooperativeLevel(dd,NULL,DDSCL_NORMAL);
 hr=IDirectDraw7_QueryInterface(dd,&iid_d3d7,(void**)&d3);if(FAILED(hr)){say("IDirect3D7: %08lX\n",(DWORD)hr);fails++;goto out;}
 memset(&s,0,sizeof(s));s.dwSize=sizeof(s);s.dwFlags=DDSD_CAPS|DDSD_WIDTH|DDSD_HEIGHT;s.dwWidth=128;s.dwHeight=128;s.ddsCaps.dwCaps=DDSCAPS_OFFSCREENPLAIN|DDSCAPS_3DDEVICE|DDSCAPS_VIDEOMEMORY;
 hr=IDirectDraw7_CreateSurface(dd,&s,&rt,NULL);if(FAILED(hr)){say("the off-screen 3D surface: %08lX\n",(DWORD)hr);fails++;goto out;}
 {const DWORD pf=pink_force(1);say("pink draws forced on for this run (TEXDBG BC 4DF0005): %s\n",pf==0xFFFFFFFFUL?"NOT ANSWERED (an older VxD?)":(pf&1)?"yes":"no");}
 hr=IDirect3D7_CreateDevice(d3,&iid_hal,rt,&dv);if(FAILED(hr)){say("CreateDevice(HAL): %08lX\n",(DWORD)hr);fails++;goto out;}
 vp.dwX=0;vp.dwY=0;vp.dwWidth=128;vp.dwHeight=128;vp.dvMinZ=0.0f;vp.dvMaxZ=1.0f;hr=IDirect3DDevice7_SetViewport(dv,&vp);if(FAILED(hr))say("SetViewport %08lX\n",(DWORD)hr);
 tk=texture(t_key,1);tl=texture(t_lmap,0);if(!tk||!tl){say("the textures could not be made\n");fails++;goto out;}
 IDirect3DDevice7_SetTexture(dv,0,tk);IDirect3DDevice7_SetTexture(dv,1,tl);
 {DWORD st;for(st=0;st<2;st++){ts(st,D3DTSS_MAGFILTER,D3DTFG_POINT);ts(st,D3DTSS_MINFILTER,D3DTFN_POINT);ts(st,D3DTSS_MIPFILTER,D3DTFP_NONE);ts(st,D3DTSS_ADDRESS,D3DTADDRESS_CLAMP);}}
 rs(D3DRENDERSTATE_ZENABLE,0);rs(D3DRENDERSTATE_CULLMODE,D3DCULL_NONE);rs(D3DRENDERSTATE_LIGHTING,0);rs(D3DRENDERSTATE_ALPHABLENDENABLE,0);
 rs(D3DRENDERSTATE_ALPHATESTENABLE,0);rs(D3DRENDERSTATE_FOGENABLE,0);rs(D3DRENDERSTATE_DITHERENABLE,0);rs(D3DRENDERSTATE_SHADEMODE,D3DSHADE_GOURAUD);
 say("Controls:\n");
 one("control 1: no colour key, light map, no specular (magenta drawn)",0,1,0,D3DTOP_MODULATE,0,0);
 one("control 2: colour key, stage 1 off, no specular",1,0,0,D3DTOP_MODULATE,1,0);
 one("control 3: colour key, stage 1 off, SPECULARENABLE (the one-stage form drops the highlight)",1,0,1,D3DTOP_MODULATE,1,0);
 say("Colour key under a light map (Expendable's draws):\n");
 one("key + light map, ALPHAOP MODULATE",1,1,0,D3DTOP_MODULATE,1,0);
 one("key + light map, ALPHAOP SELECTARG1",1,1,0,D3DTOP_SELECTARG1,1,0);
 one("key + light map, ALPHAOP DISABLE",1,1,0,D3DTOP_DISABLE,1,0);
 one("key + light map + SPECULARENABLE, ALPHAOP MODULATE",1,1,1,D3DTOP_MODULATE,1,1);
 one("key + light map + SPECULARENABLE, ALPHAOP SELECTARG1",1,1,1,D3DTOP_SELECTARG1,1,1);
 one("key + light map + SPECULARENABLE, ALPHAOP DISABLE",1,1,1,D3DTOP_DISABLE,1,1);
 say("Alpha blending on (v1.4, R10-452: the alpha moved into C0 must be 1):\n");blend=1;
 one("key + light map, ALPHAOP SELECTARG1, ALPHABLENDENABLE",1,1,0,D3DTOP_SELECTARG1,1,0);
 one("key + light map, ALPHAOP DISABLE, ALPHABLENDENABLE",1,1,0,D3DTOP_DISABLE,1,0);
 one("key + light map, ALPHAOP MODULATE, ALPHABLENDENABLE (control: not rewritten)",1,1,0,D3DTOP_MODULATE,1,0);
 blend=0;
 say("Pink draws (.900C):\n");
 pink_case();
out:
 pink_force(0);
 if(dv){IDirect3DDevice7_SetTexture(dv,0,NULL);IDirect3DDevice7_SetTexture(dv,1,NULL);}
 if(tk)IDirectDrawSurface7_Release(tk);if(tl)IDirectDrawSurface7_Release(tl);if(dv)IDirect3DDevice7_Release(dv);if(rt)IDirectDrawSurface7_Release(rt);
 if(d3)IDirect3D7_Release(d3);if(dd)IDirectDraw7_Release(dd);
 say("%s: %d of %d cases failed. See VXCKLM.TXT.\n",fails?"FAILED":"PASSED",fails,cases);
 if(lf)fclose(lf);
 return fails?1:0;
}
