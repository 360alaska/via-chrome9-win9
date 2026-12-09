/* vx_d3d_cka.inc (.900HA, S234 CKA): a colour-keyed texture drawn from a converted copy.
 *
 * Why: the keyed program (XP's, CLXP3D T45) compares the FILTERED texel with the key. With bilinear filtering an edge sample is a mix of
 * the key colour and the texel next to it, matches neither, and is drawn: every keyed cut-out got a rim of the key colour (a rally game's
 * trees, fences and truss on the board, every one with the same yellow-green edge). Cards of the time removed the key texels before
 * filtering, so the edge faded to transparent.
 *
 * What: for a keyed texture with no alpha of its own (R5G6B5, X1R5G5B5, X8R8G8B8) the HAL makes a copy in video memory (taken from
 * DirectDraw's heap the texture lives in: grown as needed, 4 MB in all), A1R5G5B5 for the 16-bit formats and A8R8G8B8 for X8R8G8B8:
 * every key texel alpha 0, its colour the mean of its non-key neighbours (so nothing of the key colour is filtered in); every other texel
 * its own colour, alpha 1. The keyed program then tests the copy's filtered alpha (vx_d3d_core.c, cka_patch: its first instruction's
 * texel operand .www, the threshold 1, the key constant 1/6: min(1, 3 |a - 1/6|) < 1 is a < 0.5), so the cut runs half way through the
 * edge texel.
 *
 * Lifetime: a copy is remade in place when its texture is written (Unlock, Blt: VX_D3D_cka_touch marks it; the next DrawPrimitives2
 * sends the held draws, waits for the engines and converts before its first command); a different key, size or chain makes a new one.
 * Copies are freed into the heap only by the process that made them, while the mode (and so the heap) is the one they were made in;
 * after a mode change they are forgotten (the heap went with the mode). Always on since .900M (T900L: VXCKFR rim-free in every format, no
 * time lost; the switch gone).
 */
#define CKA_N 64
#define CKA_CAP (4UL<<20)
typedef struct cka_rec {uint32_t pid,gen,sg,heap,raw,bytes,aoff,afmt,sfmt,key,w,h,nl,tick,soff[12],aofs[12];volatile LONG dirty,gone;} cka_rec; /* .900HB: gone, its texture destroyed (freed at the owner's next call) */
static cka_rec cka[CKA_N];
static uint32_t cka_total,cka_tick,cka_live,cka_h,cka_i;static const void *cka_src;
/* [0] draws armed, [1] copies made, [2] copies remade (written), [3] no memory (heap or the 4 MB), [4] format not converted (has alpha,
 * DXT, ...), [5] evicted, [6] freed (texture gone), [7] forgotten (mode change), [8] heap functions missing, [9] bytes in use */
uint32_t vx_d3d_cka_stat[10];
typedef uint32_t (WINAPI *cka_alloc_t)(void *,DWORD,DWORD);typedef void (WINAPI *cka_free_t)(void *,uint32_t);
typedef void (WINAPI *cka_lock_t)(void);
static cka_alloc_t cka_va;static cka_free_t cka_vf;static cka_lock_t cka_lk,cka_ul; /* .900HB: DirectDraw's own lock (AcquireDDThreadLock / ReleaseDDThreadLock) around the heap calls, as DirectDraw takes it for its own */
static int cka_fns(void) {
 if(!cka_va||!cka_vf){HMODULE m=GetModuleHandleA("DDRAW.DLL");if(m){cka_va=(cka_alloc_t)GetProcAddress(m,"VidMemAlloc");cka_vf=(cka_free_t)GetProcAddress(m,"VidMemFree");cka_lk=(cka_lock_t)GetProcAddress(m,"AcquireDDThreadLock");cka_ul=(cka_lock_t)GetProcAddress(m,"ReleaseDDThreadLock");}}
 if(!cka_va||!cka_vf){vx_d3d_cka_stat[8]++;return 0;}
 return 1;
}
static uint32_t cka_heap_alloc(void *heap,uint32_t n) {uint32_t r;if(cka_lk&&cka_ul)cka_lk();r=cka_va(heap,n,1);if(cka_lk&&cka_ul)cka_ul();return r;}
static void cka_heap_free(void *heap,uint32_t raw) {if(cka_lk&&cka_ul)cka_lk();cka_vf(heap,raw);if(cka_lk&&cka_ul)cka_ul();}
static void cka_forget(uint32_t i,int give_back) {
 cka_rec *r=&cka[i];if(!r->raw)return;
 if(give_back&&r->heap&&cka_vf)cka_heap_free((void *)r->heap,r->raw);
 cka_total-=r->bytes;vx_d3d_cka_stat[9]=cka_total;if(cka_live)cka_live--;
 memset(r,0,sizeof(*r));
}
/* a write to video memory at fp (Unlock, Blt): any copy made from a level there is remade before the next draw reads it */
void VX_D3D_cka_touch(const void *lcl) {
 const DDRAWI_DDRAWSURFACE_LCL *l=(const DDRAWI_DDRAWSURFACE_LCL *)lcl;uint32_t off,i,k;
 if(!cka_live||!l||!shared_hal||IsBadReadPtr(l,sizeof(*l))||(l->ddsCaps.dwCaps&(DDSCAPS_TEXTURE|DDSCAPS_VIDEOMEMORY))!=(DDSCAPS_TEXTURE|DDSCAPS_VIDEOMEMORY)||!l->lpGbl||IsBadReadPtr(l->lpGbl,sizeof(*l->lpGbl)))return;
 if((uint32_t)l->lpGbl->fpVidMem<shared_hal->vramLinear)return;
 off=(uint32_t)l->lpGbl->fpVidMem-shared_hal->vramLinear;
 for(i=0;i<CKA_N;i++)if(cka[i].raw)for(k=0;k<cka[i].nl;k++)if(cka[i].soff[k]==off){InterlockedExchange(&cka[i].dirty,1);break;}
}
/* .900HB (T900HA: a destroyed test texture's copy stayed until another texture took its address, and was remade for it): DestroySurface
 * of a level marks the copy gone; the owner's next DrawPrimitives2 gives its memory back */
void VX_D3D_cka_gone(const void *lcl) {
 const DDRAWI_DDRAWSURFACE_LCL *l=(const DDRAWI_DDRAWSURFACE_LCL *)lcl;uint32_t off,i,k;
 if(!cka_live||!l||!shared_hal||IsBadReadPtr(l,sizeof(*l))||(l->ddsCaps.dwCaps&(DDSCAPS_TEXTURE|DDSCAPS_VIDEOMEMORY))!=(DDSCAPS_TEXTURE|DDSCAPS_VIDEOMEMORY)||!l->lpGbl||IsBadReadPtr(l->lpGbl,sizeof(*l->lpGbl)))return;
 if((uint32_t)l->lpGbl->fpVidMem<shared_hal->vramLinear)return;
 off=(uint32_t)l->lpGbl->fpVidMem-shared_hal->vramLinear;
 for(i=0;i<CKA_N;i++)if(cka[i].raw)for(k=0;k<cka[i].nl;k++)if(cka[i].soff[k]==off){InterlockedExchange(&cka[i].gone,1);break;}
}
/* texel decoding: 0x01RRGGBB (bit 24: not the key) or 0 (the key) */
static uint32_t cka_rowbuf[3][2048],cka_tmp[2048];static uint16_t cka_out16[2048];
static void cka_decode(const uint8_t *row,uint32_t w,uint32_t fmt,uint32_t key,uint32_t *d) {
 uint32_t x;
 memcpy(cka_tmp,row,w*(fmt==VX3DN_TEX_XRGB8888?4UL:2UL)); /* one block read of the uncached row */
 if(fmt==VX3DN_TEX_XRGB8888){const uint32_t *s=cka_tmp,k=key&0xFFFFFFUL;for(x=0;x<w;x++){const uint32_t v=s[x]&0xFFFFFFUL;d[x]=v==k?0:(v|0x1000000UL);}}
 else{const uint16_t *s=(const uint16_t *)cka_tmp;
  if(fmt==VX3DN_TEX_RGB565){const uint32_t k=key&0xFFFFUL;for(x=0;x<w;x++){const uint32_t v=s[x],r=(v>>11)&31,g=(v>>5)&63,b=v&31;
    d[x]=v==k?0:(0x1000000UL|((r<<3|r>>2)<<16)|((g<<2|g>>4)<<8)|(b<<3|b>>2));}}
  else{const uint32_t k=key&0x7FFFUL;for(x=0;x<w;x++){const uint32_t v=s[x]&0x7FFFUL,r=(v>>10)&31,g=(v>>5)&31,b=v&31;
    d[x]=v==k?0:(0x1000000UL|((r<<3|r>>2)<<16)|((g<<3|g>>2)<<8)|(b<<3|b>>2));}}}
}
/* a key texel's colour: the mean of its non-key neighbours (the four sides, else the four corners), black when it has none */
static uint32_t cka_fill(const uint32_t *up,const uint32_t *me,const uint32_t *dn,uint32_t x,uint32_t w) {
 uint32_t q[4],n=0,i,r=0,g=0,b=0;const uint32_t xl=x?x-1:x,xr=x+1<w?x+1:x;
 q[0]=me[xl];q[1]=me[xr];q[2]=up[x];q[3]=dn[x];
 for(i=0;i<4;i++)if(q[i]){r+=(q[i]>>16)&255;g+=(q[i]>>8)&255;b+=q[i]&255;n++;}
 if(!n){q[0]=up[xl];q[1]=up[xr];q[2]=dn[xl];q[3]=dn[xr];for(i=0;i<4;i++)if(q[i]){r+=(q[i]>>16)&255;g+=(q[i]>>8)&255;b+=q[i]&255;n++;}}
 if(!n)return 0;
 return ((r+n/2)/n)<<16|((g+n/2)/n)<<8|((b+n/2)/n);
}
/* one level: source rows at src (pitch sp) -> the copy at dst (pitch dp) */
static void cka_level(const uint8_t *src,uint32_t sp,uint32_t sfmt,uint8_t *dst,uint32_t dp,uint32_t afmt,uint32_t w,uint32_t h,uint32_t key) {
 uint32_t y,x,*up=cka_rowbuf[0],*me=cka_rowbuf[1],*dn=cka_rowbuf[2],*t;
 cka_decode(src,w,sfmt,key,me);memcpy(up,me,w*4);
 for(y=0;y<h;y++){
  if(y+1<h)cka_decode(src+(y+1)*sp,w,sfmt,key,dn);else memcpy(dn,me,w*4);
  if(afmt==VX3DN_TEX_ARGB8888){uint32_t *o=cka_tmp;
   for(x=0;x<w;x++)o[x]=me[x]?(0xFF000000UL|(me[x]&0xFFFFFFUL)):cka_fill(up,me,dn,x,w);
   memcpy(dst+y*dp,o,w*4);}
  else{
   if(sfmt==VX3DN_TEX_XRGB1555||sfmt==VX3DN_TEX_RGB565){ /* the 5-bit fields kept exact (565: green's lowest bit dropped) */
    for(x=0;x<w;x++){const uint32_t v=me[x]?me[x]:cka_fill(up,me,dn,x,w);
     cka_out16[x]=(uint16_t)((me[x]?0x8000U:0)|(((v>>19)&31)<<10)|(((v>>11)&31)<<5)|((v>>3)&31));}}
   memcpy(dst+y*dp,cka_out16,w*2);}
  t=up;up=me;me=dn;dn=t;}
}
static uint32_t cka_pitch(uint32_t fmt,uint32_t w) {const uint32_t p=w*(fmt==VX3DN_TEX_ARGB8888?4UL:2UL);return p<32?32:p;}
/* the engines idle (the held draws sent first): the copy is about to be read by the CPU or rewritten */
static int cka_idle(int send_held) {
 DWORD a=5,rc=VX2D_LOST;
 if(send_held&&vx_d3d_held()&&!hold_dead()&&hold_is_me())(void)hold_send_here(); /* this process's held draws (another's cannot read its copies) */
 if(!call(VX_IOCTL_2D_ACCESS,&a,4,&rc,4))return 0;
 return rc!=VX2D_LOST;
}
static void cka_convert(uint32_t i) {
 cka_rec *r=&cka[i];uint32_t l;
 for(l=0;l<r->nl;l++){uint32_t w=r->w>>l,h=r->h>>l;if(!w)w=1;if(!h)h=1;
  cka_level((const uint8_t *)(shared_hal->vramLinear+r->soff[l]),cka_pitch(r->sfmt==VX3DN_TEX_XRGB8888?VX3DN_TEX_ARGB8888:0,w),r->sfmt, /* a level's rows as the sampler reads them (VX_D3D_texture_pitch) */
   (uint8_t *)(shared_hal->vramLinear+r->aofs[l]),cka_pitch(r->afmt,w),r->afmt,w,h,r->key);}
 InterlockedExchange(&r->dirty,0);
}
static uint32_t dp2_mips_src(void *ctx,uint32_t h,uint32_t *off,uint32_t max);
/* DrawPrimitives2's start (under the callback lock, before its first command): the mode checked, written copies remade */
static void cka_begin(const void *src,const vx_d3d_services *sv,const vx3dn_info *info) {
 uint32_t i,me=GetCurrentProcessId();int idle=0;
 (void)sv;cka_src=src;cka_h=0;cka_tick++;
 if(!cka_live)return;
 for(i=0;i<CKA_N;i++){cka_rec *r=&cka[i];if(!r->raw)continue;
  if(r->gen!=info->generation){cka_forget(i,0);vx_d3d_cka_stat[7]++;continue;} /* the heap went with the mode */
  if(r->pid!=me)continue;
  if(r->gone){if(!idle){if(!cka_idle(1))return;idle=1;}cka_forget(i,1);vx_d3d_cka_stat[6]++;continue;} /* .900HB: its texture destroyed */
  if(r->dirty){if(!idle){if(!cka_idle(1))return;idle=1;}cka_convert(i);vx_d3d_cka_stat[2]++;}} /* .900M (T900L: S234 fixed on, VXCKFR's rim gone in every format, no time lost; the switch gone) */
}
static void cka_end(void) {cka_src=0;cka_h=0;}
/* the core's hook (vx_d3d_cka_hook): h 0 disarms; else the copy of texture h keyed with key made ready and armed (resolve and mips of h
 * answer the copy until the next template); 1 when armed */
static int cka_arm(void *ctx,uint32_t h,uint32_t key) {
 dp2_source *src=(dp2_source *)ctx;surface_slot *s;DDRAWI_DDRAWSURFACE_LCL *l;DDRAWI_DDRAWSURFACE_GBL *g;
 uint32_t off[12],nl,i,k,me,gen,sfmt,afmt,w,hh,size,lv[12],free_i=CKA_N,raw,aoff;
 cka_h=0;
 if(!h||!ctx||ctx!=cka_src||dx8_live||!shared_hal)return 0;
 s=surface_find(src->tb,h);if(!s)return 0;
 sfmt=s->desc.format;
 if(sfmt!=VX3DN_TEX_RGB565&&sfmt!=VX3DN_TEX_XRGB1555&&sfmt!=VX3DN_TEX_XRGB8888){vx_d3d_cka_stat[4]++;return 0;}
 l=(DDRAWI_DDRAWSURFACE_LCL *)s->native_key;
 if(!l||IsBadReadPtr(l,sizeof(*l))||!l->lpGbl||IsBadReadPtr(l->lpGbl,sizeof(*l->lpGbl)))return 0;
 g=l->lpGbl;w=s->desc.width;hh=s->desc.height;
 if(!w||!hh||w>2048||hh>2048||s->desc.pitch!=cka_pitch(sfmt==VX3DN_TEX_XRGB8888?VX3DN_TEX_ARGB8888:0,w))return 0;
 nl=dp2_mips_src(ctx,h,off,12);if(nl<1||nl>12||off[0]!=s->desc.offset){nl=1;off[0]=s->desc.offset;}
 me=GetCurrentProcessId();gen=src->info->generation;afmt=sfmt==VX3DN_TEX_XRGB8888?VX3DN_TEX_ARGB8888:VX3DN_TEX_ARGB1555;
 for(i=0;i<CKA_N;i++){cka_rec *r=&cka[i];if(!r->raw){if(free_i==CKA_N)free_i=i;continue;}
  if(r->pid!=me||r->gen!=gen||r->sg!=(uint32_t)g)continue;
  if(r->soff[0]==off[0]&&r->w==w&&r->h==hh&&r->sfmt==sfmt&&r->key==key&&r->nl==nl){for(k=1;k<nl&&r->soff[k]==off[k];k++);
   if(k==nl){if(r->dirty){if(!cka_idle(0))return 0;cka_convert(i);vx_d3d_cka_stat[2]++;}
    r->tick=cka_tick;cka_h=h;cka_i=i;vx_d3d_cka_stat[0]++;return 1;}}
  cka_forget(i,1);vx_d3d_cka_stat[6]++;if(free_i==CKA_N)free_i=i;} /* the same surface with another key, size or chain: made again */
 if(!g->lpVidMemHeap){vx_d3d_cka_stat[3]++;return 0;}
 if(!cka_fns())return 0;
 for(size=0,k=0;k<nl;k++){uint32_t lw=w>>k,lh=hh>>k;if(!lw)lw=1;if(!lh)lh=1;lv[k]=size;size+=(cka_pitch(afmt,lw)*lh+255)&~255UL;}
 while(cka_total+size>CKA_CAP||free_i==CKA_N){uint32_t old=CKA_N,ot=0xFFFFFFFFUL; /* room: this process's least recently drawn copy, not one this call drew */
  for(i=0;i<CKA_N;i++)if(cka[i].raw&&cka[i].pid==me&&cka[i].gen==gen&&cka[i].tick!=cka_tick&&cka[i].tick<ot){ot=cka[i].tick;old=i;}
  if(old==CKA_N){vx_d3d_cka_stat[3]++;return 0;}
  cka_forget(old,1);vx_d3d_cka_stat[5]++;if(free_i==CKA_N)free_i=old;}
 raw=cka_heap_alloc((void *)g->lpVidMemHeap,size+256);
 if(!raw||raw<shared_hal->vramLinear){vx_d3d_cka_stat[3]++;return 0;}
 aoff=((raw-shared_hal->vramLinear)+255)&~255UL;
 if(aoff>=src->info->fb_bytes||size>src->info->fb_bytes-aoff||aoff<src->info->primary_bytes){cka_heap_free((void *)g->lpVidMemHeap,raw);vx_d3d_cka_stat[3]++;return 0;}
 if(!cka_idle(0)){cka_heap_free((void *)g->lpVidMemHeap,raw);return 0;} /* the texture's last Blt done before its texels are read */
 {cka_rec *r=&cka[free_i];memset(r,0,sizeof(*r));
  r->pid=me;r->gen=gen;r->sg=(uint32_t)g;r->heap=(uint32_t)g->lpVidMemHeap;r->raw=raw;r->bytes=size;r->aoff=aoff;r->afmt=afmt;r->sfmt=sfmt;r->key=key;
  r->w=w;r->h=hh;r->nl=nl;for(k=0;k<nl;k++){r->soff[k]=off[k];r->aofs[k]=aoff+lv[k];}
  cka_total+=size;cka_live++;vx_d3d_cka_stat[9]=cka_total;
  cka_convert(free_i);vx_d3d_cka_stat[1]++;
  r->tick=cka_tick;cka_h=h;cka_i=free_i;vx_d3d_cka_stat[0]++;}
 return 1;
}
/* resolve and mips of the armed handle: the copy */
static int cka_resolve(uint32_t h,vx3dn_surface *out) {
 const cka_rec *r;if(!cka_h||h!=cka_h)return 0;r=&cka[cka_i];if(!r->raw)return 0;
 memset(out,0,sizeof(*out));out->offset=r->aoff;out->width=r->w;out->height=r->h;out->pitch=cka_pitch(r->afmt,r->w);out->format=r->afmt;
 return 1;
}
static uint32_t cka_mips(uint32_t h,uint32_t *off,uint32_t max) {
 const cka_rec *r;uint32_t k,n;if(!cka_h||h!=cka_h)return 0;r=&cka[cka_i];if(!r->raw)return 0;
 n=r->nl<max?r->nl:max;for(k=0;k<n;k++)off[k]=r->aofs[k];return n;
}
