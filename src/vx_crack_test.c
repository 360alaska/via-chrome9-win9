/* VXCRACK v1.4: cracks between triangles that share an edge (the sky-coloured dots in Jedi Outcast, the white dots in GTA3), through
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
 * Output: VXCRACK.TXT (written as it goes: a crash still leaves what ran), and a BMP of the first bad frame of each bad variant (the
 * first 16). Usage: VXCRACK [7] [8] [G] [16] [32] [N] (default: everything; N: only the v1.4 checks). */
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

static const GUID iid_dd7={0x15E65EC0UL,0x3B9C,0x11D2,{0xB9,0x2F,0,0x60,0x97,0x97,0xEA,0x5B}};
#define W 640
#define H 480
#define FRAMES 40
#define MAXL 64
#define MAXV ((MAXL+1)*(MAXL+1))
#define MAXT (MAXL*MAXL*2)
typedef unsigned long U32;
static FILE *logf;static HWND wnd;static int bpp_now;static const char *api_now="";
static int n_var,n_holes,n_miss,n_seam,n_bad,n_bmp,n_skip,n_wrong;
static int only_new,cur_new; /* N: only the v1.4 checks; cur_new is set around them */
#define SKIP_OLD() do{if(only_new&&!cur_new)return;}while(0)
static void say(const char *f,...){static char b[1024];va_list a;va_start(a,f);_vsnprintf(b,sizeof(b)-1,f,a);b[sizeof(b)-1]=0;va_end(a);fputs(b,stdout);if(logf){fputs(b,logf);fflush(logf);}}
static DWORD f2dw(float f){DWORD d;memcpy(&d,&f,4);return d;}
static void pump(void){MSG m;while(PeekMessageA(&m,0,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessageA(&m);}}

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
static int g_vmode,g_pre;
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
enum {S_PLAIN=0,S_CULL=1,S_TWO=2,S_LIT=4,S_FOG=8,S_TEX=16,S_SNAP=32,S_NOZ=64,S_FLAT=128,S_TXC=256,S_TEXEQ=512,S_PRE=1024};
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
 for(i=0;i<n;i++){WV *v=&wv[i];v->x=m->px[i];v->y=0;v->z=m->py[i];v->nx=0;v->ny=1;v->nz=0;v->c=g_vmode==1?vcol(k,i):g_vmode==2?0xFFFFFFFFUL:col;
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
  sv[i].x=x;sv[i].y=y;sv[i].z=k==K_SCRHUGE?0.5f:0.2f+0.6f*x/(float)W+0.1f*y/(float)H;sv[i].rhw=1;sv[i].c=g_vmode==1?vcol(k,i):0xFFFFFF00UL;}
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
typedef struct {const char *name;int kind,two,seam,frames_bad,first_bad;long holes,miss,green,worst,hedge,medge;int sky_ok,nh,nm;int hx[4],hy[4],mx[4],my[4];} RES;
static void save_bmp(const char *tag) {
 char name[40];FILE *o;BITMAPFILEHEADER fh;BITMAPINFOHEADER ih;int y,x;static BYTE row[W*3];
 if(n_bmp>=16)return;n_bmp++;sprintf(name,"VXC_%s.BMP",tag);o=fopen(name,"wb");if(!o)return;
 memset(&fh,0,sizeof(fh));memset(&ih,0,sizeof(ih));fh.bfType=0x4D42;fh.bfOffBits=sizeof(fh)+sizeof(ih);fh.bfSize=fh.bfOffBits+W*H*3;
 ih.biSize=sizeof(ih);ih.biWidth=W;ih.biHeight=H;ih.biPlanes=1;ih.biBitCount=24;ih.biSizeImage=W*H*3;fwrite(&fh,sizeof(fh),1,o);fwrite(&ih,sizeof(ih),1,o);
 for(y=H-1;y>=0;y--){for(x=0;x<W;x++){row[x*3]=rgb[(y*W+x)*3+2];row[x*3+1]=rgb[(y*W+x)*3+1];row[x*3+2]=rgb[(y*W+x)*3];}fwrite(row,W*3,1,o);}
 fclose(o);say("      first bad frame saved as %s\n",name);
}
static void check(RES *r,int f) {
 const BYTE *m=mask(r->kind,f);long h=0,y=0,g=0,sky=0;int i;
 if(!m)return;
 for(i=0;i<W*H;i++){const BYTE *p=rgb+i*3;
  if(m[i>>3]&(1<<(i&7))){int px=i%W,py=i/W,edge=px<32||px>=W-32||py<32||py>=H-32;
   if(is_hole(p)){h++;if(edge)r->hedge++;if(r->nh<4){r->hx[r->nh]=px;r->hy[r->nh]=py;r->nh++;}}
   else if((r->two==1&&!is_cyan(p))||(r->two==2&&p[0]>100)){y++;if(edge)r->medge++;if(r->nm<4){r->mx[r->nm]=px;r->my[r->nm]=py;r->nm++;}}
   if(r->seam&&is_green(p))g++;}
  else if(is_hole(p))sky++;}
 if(sky)r->sky_ok=1;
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
static void start(RES *r,const char *name,int kind,int two){memset(r,0,sizeof(*r));r->name=name;r->kind=kind;r->two=two;r->first_bad=-1;build(kind);}
static void where(RES *r) {
 int k;
 if(r->holes){say("      holes within 32 pixels of a screen edge: %ld of %ld; first at",r->hedge,r->holes);for(k=0;k<r->nh;k++)say(" (%d,%d)",r->hx[k],r->hy[k]);say("\n");}
 if(r->miss){say("      %s within 32 pixels of an edge: %ld of %ld; first at",r->two==3?"wrong colour":"second pass missing",r->medge,r->miss);for(k=0;k<r->nm;k++)say(" (%d,%d)",r->mx[k],r->my[k]);say("\n");}
}
static void finish(RES *r,const char *code) {
 int bad=r->holes||r->miss||r->green,cl=r->two==3;n_var++;if(r->holes)n_holes++;if(r->miss){if(cl)n_wrong++;else n_miss++;}if(r->green)n_seam++;if(bad)n_bad++;
 say("  %-4s %-50s %s%d/%d frames bad, holes %ld, %s %ld%s%s%s\n",code,r->name,bad?"** ":"",r->frames_bad,FRAMES,r->holes,cl?"wrong colour":"second pass missing",r->miss,
  (r->two==0)?" (one pass)":"",r->seam?(r->green?", TEXTURE SEAM PIXELS":", seams 0"):"",(!r->sky_ok&&r->kind!=K_SCRBIG&&r->kind!=K_BIG&&r->kind!=K_SCRHUGE)?"  [no magenta outside the mesh: the read-back may be wrong]":"");
 where(r);
}
/* the frame just drawn has to be in rgb[] (the caller reads it) */

/* ======================================================================== Direct3D 7 */
static IDirectDraw7 *dd;static IDirect3D7 *d3d;static IDirect3DDevice7 *dev;static IDirectDrawSurface7 *prim,*back,*zs,*tex7,*tex7b,*tex7s,*tex7w,*tex7c;static int tnl7;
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
 start(&r,name,k,(s&S_TWO)!=0);if(s&(S_FLAT|S_TXC))r.two=3;
 if(((s&S_TEX)&&!tex7)||((s&S_TXC)&&!tex7c)||((s&S_TEXEQ)&&!tex7w)){say("  %-4s %-50s not run: no texture\n",code,name);n_skip++;return;}
 g_vmode=(s&S_FLAT)?1:(s&S_TXC)?2:0;g_pre=(s&S_PRE)!=0;
 if(method==M_VB&&k<K_SCR){D3DVERTEXBUFFERDESC d;void *p;DWORD sz;memset(&d,0,sizeof(d));d.dwSize=sizeof(d);d.dwCaps=tnl7?D3DVBCAPS_WRITEONLY:D3DVBCAPS_SYSTEMMEMORY;d.dwFVF=WFVF;d.dwNumVertices=(DWORD)nverts(k);
  vb7=0;if(!ok7("CreateVertexBuffer",IDirect3D7_CreateVertexBuffer(d3d,&d,&vb7,0))){n_skip++;g_vmode=0;g_pre=0;return;}
  world_verts(k,0xFFFFFF00UL);if(SUCCEEDED(IDirect3DVertexBuffer7_Lock(vb7,DDLOCK_WAIT|DDLOCK_WRITEONLY,&p,&sz))){memcpy(p,wv,sizeof(WV)*nverts(k));IDirect3DVertexBuffer7_Unlock(vb7);}}
 for(f=0;f<FRAMES;f++){
  pump();d3d7_defaults();
  if(k<K_SCR){camera(f);view_m(mv);proj_m(mp);world_verts(k,0xFFFFFF00UL);if(g_pre)pre_verts(k);
   IDirect3DDevice7_SetTransform(dev,D3DTRANSFORMSTATE_WORLD,(D3DMATRIX*)ident);IDirect3DDevice7_SetTransform(dev,D3DTRANSFORMSTATE_VIEW,(D3DMATRIX*)mv);IDirect3DDevice7_SetTransform(dev,D3DTRANSFORMSTATE_PROJECTION,(D3DMATRIX*)mp);}
  else screen_verts(k,f,(s&S_SNAP)!=0);
  if(s&S_NOZ)rs7(D3DRENDERSTATE_ZENABLE,FALSE);
  if(s&S_FLAT)rs7(D3DRENDERSTATE_SHADEMODE,D3DSHADE_FLAT);
  if(s&S_TXC){IDirect3DDevice7_SetTexture(dev,0,tex7c);ts7(0,D3DTSS_COLOROP,D3DTOP_SELECTARG1);ts7(0,D3DTSS_COLORARG1,D3DTA_TEXTURE);
   ts7(0,D3DTSS_MAGFILTER,D3DTFG_POINT);ts7(0,D3DTSS_MINFILTER,D3DTFN_POINT);ts7(0,D3DTSS_MIPFILTER,D3DTFP_NONE);}
  if(s&S_CULL)rs7(D3DRENDERSTATE_CULLMODE,D3DCULL_CCW);
  if(s&S_LIT)light7();if(s&S_FOG)fog7();if(s&S_TEX)textures7();
  IDirect3DDevice7_Clear(dev,0,0,D3DCLEAR_TARGET|D3DCLEAR_ZBUFFER,0xFFFF00FFUL,1.0f,0);
  IDirect3DDevice7_BeginScene(dev);
  hr=draw7(k,method);
  if(SUCCEEDED(hr)&&(s&S_TWO)){rs7(D3DRENDERSTATE_ZWRITEENABLE,FALSE);rs7(D3DRENDERSTATE_ZFUNC,D3DCMP_EQUAL);rs7(D3DRENDERSTATE_TEXTUREFACTOR,0xFF00FFFFUL);
   ts7(0,D3DTSS_COLOROP,D3DTOP_SELECTARG1);ts7(0,D3DTSS_COLORARG1,D3DTA_TFACTOR);ts7(1,D3DTSS_COLOROP,D3DTOP_DISABLE);rs7(D3DRENDERSTATE_LIGHTING,FALSE);rs7(D3DRENDERSTATE_FOGENABLE,FALSE);
   if(s&S_TEXEQ){IDirect3DDevice7_SetTexture(dev,0,tex7w);ts7(0,D3DTSS_COLOROP,D3DTOP_MODULATE);ts7(0,D3DTSS_COLORARG1,D3DTA_TEXTURE);ts7(0,D3DTSS_COLORARG2,D3DTA_TFACTOR);
    ts7(0,D3DTSS_MAGFILTER,D3DTFG_POINT);ts7(0,D3DTSS_MINFILTER,D3DTFN_POINT);ts7(0,D3DTSS_MIPFILTER,D3DTFP_NONE);}
   hr=draw7(k,method);}
  IDirect3DDevice7_EndScene(dev);
  if(FAILED(hr)){say("  %-4s %-50s draw failed: %08lX (frame %d)\n",code,name,(U32)hr,f);n_skip++;break;}
  if(!surf_rgb(back)){say("  %-4s %-50s the back buffer could not be read\n",code,name);n_skip++;break;}
  {int was=r.first_bad;check_any(&r,f,method,0);if(was<0&&r.first_bad>=0){sprintf(tagbuf,"%s%d_%s",api_now,bpp_now,code);save_bmp(tagbuf);}}
  IDirectDrawSurface7_Flip(prim,0,DDFLIP_WAIT);
 }
 if(f==FRAMES)finish(&r,code);
 if(vb7){IDirect3DVertexBuffer7_Release(vb7);vb7=0;}
 g_vmode=0;g_pre=0;d3d7_defaults();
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
 for(f=0;f<FRAMES&&SUCCEEDED(hr);f++){
  pump();d3d7_defaults();camera(f);view_m(mv);proj_m(mp);world_verts(k,0xFFFFFF00UL);tile_verts(k,tm==TM_SEAM);
  IDirect3DDevice7_SetTransform(dev,D3DTRANSFORMSTATE_WORLD,(D3DMATRIX*)ident);IDirect3DDevice7_SetTransform(dev,D3DTRANSFORMSTATE_VIEW,(D3DMATRIX*)mv);IDirect3DDevice7_SetTransform(dev,D3DTRANSFORMSTATE_PROJECTION,(D3DMATRIX*)mp);
  IDirect3DDevice7_Clear(dev,0,0,D3DCLEAR_TARGET|D3DCLEAR_ZBUFFER,0xFFFF00FFUL,1.0f,0);
  IDirect3DDevice7_BeginScene(dev);
  for(t=0;t<NT&&SUCCEEDED(hr);t++){int fl=tm==TM_MIXED?flav(t,salt):0;
   tile_state7(fl,t,tm);hr=tile_draw7(fl,t,ts,tm);
   if(SUCCEEDED(hr)&&two){d3d7_defaults();rs7(D3DRENDERSTATE_ZWRITEENABLE,FALSE);rs7(D3DRENDERSTATE_ZFUNC,D3DCMP_EQUAL);rs7(D3DRENDERSTATE_TEXTUREFACTOR,0xFF00FFFFUL);
    ts7(0,D3DTSS_COLOROP,D3DTOP_SELECTARG1);ts7(0,D3DTSS_COLORARG1,D3DTA_TFACTOR);hr=tile_draw7(fl,t,ts,tm);}}
  IDirect3DDevice7_EndScene(dev);
  if(FAILED(hr)){say("  %-4s %-50s draw failed: %08lX (frame %d)\n",code,name,(U32)hr,f);n_skip++;break;}
  if(!surf_rgb(back)){say("  %-4s %-50s the back buffer could not be read\n",code,name);n_skip++;hr=E_FAIL;break;}
  {int was=r.first_bad;check(&r,f);if(was<0&&r.first_bad>=0){sprintf(tagbuf,"%s%d_%s",api_now,bpp_now,code);save_bmp(tagbuf);}}
  IDirectDrawSurface7_Flip(prim,0,DDFLIP_WAIT);
 }
 if(SUCCEEDED(hr))finish(&r,code);
 d3d7_defaults();
}
static void teardown7(void){if(tex7){IDirectDrawSurface7_Release(tex7);tex7=0;}if(tex7b){IDirectDrawSurface7_Release(tex7b);tex7b=0;}if(tex7s){IDirectDrawSurface7_Release(tex7s);tex7s=0;}
 if(tex7w){IDirectDrawSurface7_Release(tex7w);tex7w=0;}if(tex7c){IDirectDrawSurface7_Release(tex7c);tex7c=0;}if(dev){IDirect3DDevice7_Release(dev);dev=0;}if(zs){IDirectDrawSurface7_Release(zs);zs=0;}
 if(back){IDirectDrawSurface7_Release(back);back=0;}if(prim){IDirectDrawSurface7_Release(prim);prim=0;}if(d3d){IDirect3D7_Release(d3d);d3d=0;}
 if(dd){IDirectDraw7_RestoreDisplayMode(dd);IDirectDraw7_SetCooperativeLevel(dd,wnd,DDSCL_NORMAL);IDirectDraw7_Release(dd);dd=0;}pump();}
static void suite7(int bpp,int tnl) {
 HRESULT (WINAPI *create)(GUID *,void **,REFIID,IUnknown *);DDSURFACEDESC2 s;DDSCAPS2 c;D3DVIEWPORT7 vp;D3DDEVICEDESC7 caps;
 bpp_now=bpp;tnl7=tnl;api_now=tnl?"7T":"7H";
 say("\n== Direct3D 7, %s device, 640x480 %d bits\n",tnl?"T&L HAL (the driver's T&L)":"HAL (the runtime's T&L)",bpp);
 create=(HRESULT (WINAPI *)(GUID *,void **,REFIID,IUnknown *))GetProcAddress(LoadLibraryA("DDRAW.DLL"),"DirectDrawCreateEx");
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
 tgot=0;IDirect3DDevice7_EnumTextureFormats(dev,on_t,0);tex7=make_tex7(0);tex7b=make_tex7(1);tex7s=make_tex7(2);tex7w=make_tex7(3);tex7c=make_tex7(4);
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
 cur_new=0;
 teardown7();
}

/* ======================================================================== Direct3D 8 (through its vtable, as VXDX8) */
#define VT(o,i) (((void**)(*(void***)(o)))[i])
typedef HRESULT (__stdcall *F0)(void*);typedef HRESULT (__stdcall *F1)(void*,U32);typedef HRESULT (__stdcall *F2)(void*,U32,U32);
typedef HRESULT (__stdcall *F2P)(void*,U32,void*);typedef HRESULT (__stdcall *F3)(void*,U32,U32,U32);typedef HRESULT (__stdcall *F3P)(void*,U32,U32,void*);
enum {D8_REL=2,D8_CAPS=13,D8_CREATEDEV=15};
enum {V8_PRESENT=15,V8_BACKBUF=16,V8_CREATETEX=20,V8_CREATEVB=23,V8_CREATEIB=24,V8_BEGIN=34,V8_END=35,V8_CLEAR=36,V8_SETTRANSFORM=37,V8_SETMATERIAL=42,V8_SETLIGHT=44,V8_LIGHTENABLE=46,
      V8_SETRS=50,V8_SETTEX=61,V8_SETTSS=63,V8_DRAW=70,V8_DRAWIX=71,V8_DRAWUP=72,V8_DRAWIXUP=73,V8_SETVS=76,V8_SETSTREAM=83,V8_SETINDICES=85};
typedef struct {U32 bw,bh,bfmt,bcount,ms,swap;HWND wnd;U32 windowed,autoz,zfmt,flags,rate,interval;} PP8;
typedef struct {long pitch;void *bits;} LR8;
static void *d8,*dev8,*vb8,*ib8,*tex8,*tex8b,*tex8s,*tex8w,*tex8c;static int sw8;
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
 start(&r,name,k,(s&S_TWO)!=0);if(s&(S_FLAT|S_TXC))r.two=3;
 if(((s&S_TEX)&&!tex8)||((s&S_TXC)&&!tex8c)||((s&S_TEXEQ)&&!tex8w)){say("  %-4s %-50s not run: no texture\n",code,name);n_skip++;return;}
 g_vmode=(s&S_FLAT)?1:(s&S_TXC)?2:0;g_pre=(s&S_PRE)!=0;
 if(method==M_VB){U32 vbytes=(U32)(sizeof(WV)*nverts(k)),ibytes=(U32)(mesh[k].ntri*6);BYTE *p=0;U32 use=8|(sw8?0x10:0);
  vb8=ib8=0;world_verts(k,0xFFFFFF00UL);
  if(((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,void**))VT(dev8,V8_CREATEVB))(dev8,vbytes,use,WFVF,0,&vb8)||!vb8||
     ((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,void**))VT(dev8,V8_CREATEIB))(dev8,ibytes,use,101,0,&ib8)||!ib8){say("  %-4s %-50s not run: buffers not made\n",code,name);rel8(vb8);rel8(ib8);vb8=ib8=0;n_skip++;g_vmode=0;g_pre=0;return;}
  if(!((HRESULT(__stdcall*)(void*,U32,U32,BYTE**,U32))VT(vb8,11))(vb8,0,0,&p,0)){memcpy(p,wv,vbytes);((F0)VT(vb8,12))(vb8);}
  if(!((HRESULT(__stdcall*)(void*,U32,U32,BYTE**,U32))VT(ib8,11))(ib8,0,0,&p,0)){memcpy(p,mesh[k].ix,ibytes);((F0)VT(ib8,12))(ib8);}}
 for(f=0;f<FRAMES;f++){
  pump();d3d8_defaults();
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
  ((HRESULT(__stdcall*)(void*,U32,void*,U32,U32,float,U32))VT(dev8,V8_CLEAR))(dev8,0,0,3,0xFFFF00FFUL,1.0f,0);
  ((F0)VT(dev8,V8_BEGIN))(dev8);
  hr=draw8(k,method);
  if(!hr&&(s&S_TWO)){rs8(14,0);rs8(23,3);rs8(60,0xFF00FFFFUL);ts8(0,1,2);ts8(0,2,3);ts8(1,1,1);rs8(137,0);rs8(28,0);
   if(s&S_TEXEQ){((F2P)VT(dev8,V8_SETTEX))(dev8,0,tex8w);ts8(0,1,4);ts8(0,2,2);ts8(0,3,3);ts8(0,16,1);ts8(0,17,1);ts8(0,18,0);} /* white texture times TFACTOR */
   hr=draw8(k,method);}
  ((F0)VT(dev8,V8_END))(dev8);
  if(hr){say("  %-4s %-50s draw failed: %08lX (frame %d)\n",code,name,(U32)hr,f);n_skip++;break;}
  if(!bb8_rgb()){say("  %-4s %-50s the back buffer could not be read\n",code,name);n_skip++;break;}
  {int was=r.first_bad;check_any(&r,f,method,0);if(was<0&&r.first_bad>=0){sprintf(tagbuf,"%s%d_%s",api_now,bpp_now,code);save_bmp(tagbuf);}}
  ((HRESULT(__stdcall*)(void*,void*,void*,HWND,void*))VT(dev8,V8_PRESENT))(dev8,0,0,0,0);
 }
 if(f==FRAMES)finish(&r,code);
 g_vmode=0;g_pre=0;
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
 for(f=0;f<FRAMES&&!hr;f++){
  pump();d3d8_defaults();camera(f);view_m(mv);proj_m(mp);world_verts(k,0xFFFFFF00UL);tile_verts(k,tm==TM_SEAM);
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
  if(hr){say("  %-4s %-50s draw failed: %08lX (frame %d)\n",code,name,(U32)hr,f);n_skip++;break;}
  if(!bb8_rgb()){say("  %-4s %-50s the back buffer could not be read\n",code,name);n_skip++;hr=E_FAIL;break;}
  {int was=r.first_bad;check(&r,f);if(was<0&&r.first_bad>=0){sprintf(tagbuf,"%s%d_%s",api_now,bpp_now,code);save_bmp(tagbuf);}}
  ((HRESULT(__stdcall*)(void*,void*,void*,HWND,void*))VT(dev8,V8_PRESENT))(dev8,0,0,0,0);
 }
 if(!hr)finish(&r,code);
 if(bm){((F3)VT(dev8,V8_SETSTREAM))(dev8,0,0,0);((F2)VT(dev8,V8_SETINDICES))(dev8,0,0);rel8(dvb);rel8(tib);for(t=0;t<NT;t++)rel8(tvb[t]);}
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
 HMODULE h=LoadLibraryA("d3d8.dll");void *(__stdcall *create)(U32);PP8 pp;U32 caps[64];HRESULT hr;int z;static const U32 zf16[3]={80,75,77},zf32[3]={75,77,80};
 bpp_now=bpp;sw8=software;api_now=software?"8S":"8H";
 say("\n== Direct3D 8, %s vertex processing, 640x480 %d bits\n",software?"software (the runtime's)":"hardware (the driver's)",bpp);
 create=h?(void*(__stdcall*)(U32))GetProcAddress(h,"Direct3DCreate8"):0;if(!create){say("  d3d8.dll not found: DirectX 8 or later is needed\n");n_skip++;return;}
 d8=create(220);if(!d8)d8=create(120);if(!d8){say("  Direct3DCreate8 failed\n");n_skip++;return;}
 memset(caps,0,sizeof(caps));((F3P)VT(d8,D8_CAPS))(d8,0,1,caps);
 if(!software&&!(caps[7]&0x10000UL)){say("  (no hardware vertex processing offered)\n");rel8(d8);d8=0;n_skip++;return;}
 dev8=0;hr=1;
 for(z=0;z<3&&(hr||!dev8);z++){memset(&pp,0,sizeof(pp));pp.bw=W;pp.bh=H;pp.bfmt=bpp==16?23:22;pp.bcount=1;pp.swap=3;pp.wnd=wnd;pp.windowed=0;pp.autoz=1;pp.zfmt=bpp==16?zf16[z]:zf32[z];pp.flags=1;pp.interval=0x80000000UL;
  hr=((HRESULT(__stdcall*)(void*,U32,U32,HWND,U32,PP8*,void**))VT(d8,D8_CREATEDEV))(d8,0,1,wnd,software?0x20:0x40,&pp,&dev8);}
 if(hr||!dev8){say("  CreateDevice: %08lX\n",(U32)hr);rel8(d8);d8=0;n_skip++;return;}
 say("  depth format %lu; DevCaps %08lX, guard band %g %g %g %g\n",pp.zfmt,caps[7],*(float*)&caps[29],*(float*)&caps[30],*(float*)&caps[31],*(float*)&caps[32]);
 tex8=make_tex8(0);tex8b=make_tex8(1);tex8s=make_tex8(2);tex8w=make_tex8(3);tex8c=make_tex8(4);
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
 cur_new=0;
 rel8(tex8);tex8=0;rel8(tex8b);tex8b=0;rel8(tex8s);tex8s=0;rel8(tex8w);tex8w=0;rel8(tex8c);tex8c=0;rel8(dev8);dev8=0;rel8(d8);d8=0;pump();
}

/* ======================================================================== OpenGL */
typedef void (APIENTRY *PFNLOCK)(GLint,GLsizei);typedef void (APIENTRY *PFNUNLOCK)(void);typedef void (APIENTRY *PFNACT)(GLenum);
static PFNLOCK glLock;static PFNUNLOCK glUnlock;static PFNACT glActive,glClientActive;static HDC hdc;static HGLRC hrc;static GLuint gtex,gtexb,gtexs,gtexw,gtexc,glist;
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
 else{glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,W,H,0,-1,1);glMatrixMode(GL_MODELVIEW);glLoadIdentity();screen_verts(k,f,0);{int i;for(i=0;i<nverts(k);i++)sv[i].c=g_vmode==1?abgr(sv[i].c):0xFF00FFFFUL;}}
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
  case M_STRIP:for(j=0;j<m->ny;j++){glBegin(GL_TRIANGLE_STRIP);for(i=0;i<2*(m->nx+1);i++)gl_vertex2(k,m->sx[j][i]);glEnd();}break;
  case M_DLIST:glCallList(glist);break;
  default:gl_arrays(k,tex,g_vmode==1);glDrawElements(GL_TRIANGLES,m->ntri*3,GL_UNSIGNED_SHORT,m->ix);}
}
static void gl_tex(int on) {
 int u;for(u=0;u<(glActive?2:1);u++){if(glActive)glActive(GL_TEXTURE0_ARB+u);if(on){glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,gtex);glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_MODULATE);}else glDisable(GL_TEXTURE_2D);}
 if(glActive)glActive(GL_TEXTURE0_ARB);
}
static void gl_bind(int unit,GLuint tex);
static void rung(const char *code,const char *name,int k,int method,int s,int q3) {
 RES r;int f;GLenum e;
 SKIP_OLD();
 start(&r,name,k,(s&S_TWO)?(q3?2:1):0);if(s&(S_FLAT|S_TXC))r.two=3;
 if(method==M_CVA&&!glLock){say("  %-4s %-50s not run: no GL_EXT_compiled_vertex_array\n",code,name);n_skip++;return;}
 g_vmode=(s&S_FLAT)?1:(s&S_TXC)?2:0;
 for(f=0;f<FRAMES;f++){
  pump();gl_defaults();gl_camera(k,f);
  if(method==M_DLIST&&f==0){glist=glGenLists(1);glNewList(glist,GL_COMPILE);glBegin(GL_TRIANGLES);for(e=0;e<(GLenum)(mesh[k].ntri*3);e++)gl_vertex2(k,mesh[k].ix[e]);glEnd();glEndList();}
  glClearColor(1,0,1,1);glClearDepth(1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
  if(s&S_NOZ)glDisable(GL_DEPTH_TEST);
  if(s&S_CULL){glEnable(GL_CULL_FACE);glFrontFace(GL_CW);glCullFace(GL_BACK);}
  if(s&S_LIT){static const float d[4]={-0.3f,1.0f,-0.4f,0},wh[4]={1,1,1,1},am[4]={0.25f,0.25f,0.25f,1};glEnable(GL_LIGHTING);glEnable(GL_LIGHT0);glLightfv(GL_LIGHT0,GL_POSITION,d);
   glLightfv(GL_LIGHT0,GL_DIFFUSE,wh);glLightModelfv(GL_LIGHT_MODEL_AMBIENT,am);glEnable(GL_COLOR_MATERIAL);glColorMaterial(GL_FRONT_AND_BACK,GL_AMBIENT_AND_DIFFUSE);}
  if(s&S_FOG){static const float fc[4]={0.5f,0.5f,0.5f,1};glEnable(GL_FOG);glFogi(GL_FOG_MODE,GL_LINEAR);glFogf(GL_FOG_START,30);glFogf(GL_FOG_END,300);glFogfv(GL_FOG_COLOR,fc);}
  if(s&S_TEX)gl_tex(1);
  if(s&S_FLAT)glShadeModel(GL_FLAT);
  if(s&S_TXC){gl_bind(0,gtexc);glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_REPLACE);}
  glColor4ub(255,255,0,255);
  if(method==M_CVA){gl_arrays(k,(s&(S_TEX|S_TXC))!=0,1);glLock(0,nverts(k));glDrawElements(GL_TRIANGLES,mesh[k].ntri*3,GL_UNSIGNED_SHORT,mesh[k].ix);}
  else gl_draw(k,method,(s&(S_TEX|S_TXC))!=0);
  if(s&S_TWO){glDisable(GL_LIGHTING);glDisable(GL_FOG);glDepthFunc(GL_EQUAL);glDepthMask(GL_FALSE);
   if(q3){glEnable(GL_BLEND);glBlendFunc(GL_DST_COLOR,GL_ZERO);} /* Quake III's lightmap layer: the colour buffer times this pass */
   else gl_tex(0);
   if(s&S_TEXEQ)gl_bind(0,gtexw); /* white texture times cyan */
   glDisableClientState(GL_COLOR_ARRAY);glColor4ub(0,255,255,255);
   if(method==M_CVA)glDrawElements(GL_TRIANGLES,mesh[k].ntri*3,GL_UNSIGNED_SHORT,mesh[k].ix);
   else gl_draw(k,method,((s&S_TEX)!=0&&q3)||(s&S_TEXEQ)!=0);}
  if(method==M_CVA)glUnlock();
  e=glGetError();if(e){say("  %-4s %-50s GL error %04X (frame %d)\n",code,name,(unsigned)e,f);}
  gl_rgb();
  {int was=r.first_bad;check_any(&r,f,method,1);if(was<0&&r.first_bad>=0){sprintf(tagbuf,"%s%d_%s",api_now,bpp_now,code);save_bmp(tagbuf);}}
  SwapBuffers(hdc);
 }
 finish(&r,code);
 if(method==M_DLIST){glDeleteLists(glist,1);glist=0;}
 g_vmode=0;gl_defaults();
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
 for(f=0;f<FRAMES;f++){
  pump();gl_defaults();gl_camera(k,f);tile_verts(k,tm==TM_SEAM);
  if(f==0&&tm==TM_MIXED){tlist=glGenLists(NT);for(t=0;t<NT;t++){int i;glNewList(tlist+(GLuint)t,GL_COMPILE);glBegin(GL_TRIANGLES);for(i=0;i<TI;i++)gl_tv(t,ts[t].li[i],0);glEnd();glEndList();}}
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
  gl_rgb();
  {int was=r.first_bad;check(&r,f);if(was<0&&r.first_bad>=0){sprintf(tagbuf,"%s%d_%s",api_now,bpp_now,code);save_bmp(tagbuf);}}
  SwapBuffers(hdc);
 }
 finish(&r,code);
 if(tm==TM_MIXED){glDeleteLists(tlist,NT);tlist=0;}
 gl_defaults();
}
static int has_ext(const char *x,const char *n){const char *p=x;size_t l=strlen(n);while(p&&(p=strstr(p,n))!=0){if((p==x||p[-1]==' ')&&(p[l]==' '||!p[l]))return 1;p+=l;}return 0;}
static HWND new_window(void);
static void suiteg(int bpp) {
 DEVMODEA dm;PIXELFORMATDESCRIPTOR pfd;int pf;const char *ext;HWND old=wnd;
 wnd=new_window();if(wnd){DestroyWindow(old);}else wnd=old; /* v1.3B: a window takes one pixel format for good: the 32-bit run had the 16-bit run's */
 bpp_now=bpp;api_now="GL";
 say("\n== OpenGL, full screen 640x480 %d bits\n",bpp);
 memset(&dm,0,sizeof(dm));dm.dmSize=sizeof(dm);dm.dmPelsWidth=W;dm.dmPelsHeight=H;dm.dmBitsPerPel=(DWORD)bpp;dm.dmFields=DM_PELSWIDTH|DM_PELSHEIGHT|DM_BITSPERPEL;
 if(ChangeDisplaySettingsA(&dm,CDS_FULLSCREEN)!=DISP_CHANGE_SUCCESSFUL){say("  the mode could not be set\n");n_skip++;return;}
 SetWindowPos(wnd,HWND_TOPMOST,0,0,W,H,SWP_SHOWWINDOW);pump();
 hdc=GetDC(wnd);memset(&pfd,0,sizeof(pfd));pfd.nSize=sizeof(pfd);pfd.nVersion=1;pfd.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;pfd.iPixelType=PFD_TYPE_RGBA;
 pfd.cColorBits=(BYTE)bpp;pfd.cDepthBits=(BYTE)(bpp==16?16:24);pf=ChoosePixelFormat(hdc,&pfd);
 if(!pf||!SetPixelFormat(hdc,pf,&pfd)){say("  no pixel format\n");ReleaseDC(wnd,hdc);ChangeDisplaySettingsA(0,0);n_skip++;return;}
 DescribePixelFormat(hdc,pf,sizeof(pfd),&pfd);
 hrc=wglCreateContext(hdc);if(!hrc||!wglMakeCurrent(hdc,hrc)){say("  no context\n");ReleaseDC(wnd,hdc);ChangeDisplaySettingsA(0,0);n_skip++;return;}
 ext=(const char*)glGetString(GL_EXTENSIONS);if(!ext)ext="";
 say("  %s / %s / %s; colour %d, depth %d bits%s\n",(const char*)glGetString(GL_VENDOR),(const char*)glGetString(GL_RENDERER),(const char*)glGetString(GL_VERSION),pfd.cColorBits,pfd.cDepthBits,
  (pfd.dwFlags&PFD_GENERIC_FORMAT)?"  ** Microsoft's software renderer, not the display driver's":"");
 glLock=has_ext(ext,"GL_EXT_compiled_vertex_array")?(PFNLOCK)wglGetProcAddress("glLockArraysEXT"):0;glUnlock=glLock?(PFNUNLOCK)wglGetProcAddress("glUnlockArraysEXT"):0;if(!glUnlock)glLock=0;
 glActive=has_ext(ext,"GL_ARB_multitexture")?(PFNACT)wglGetProcAddress("glActiveTextureARB"):0;glClientActive=glActive?(PFNACT)wglGetProcAddress("glClientActiveTextureARB"):0;
 mtc=glActive?(void (APIENTRY*)(GLenum,GLfloat,GLfloat))wglGetProcAddress("glMultiTexCoord2fARB"):0;if(!glClientActive||!mtc){glActive=0;glClientActive=0;mtc=0;}
 say("  compiled vertex arrays %s, multitexture %s\n",glLock?"yes":"no",glActive?"yes":"no");
 glViewport(0,0,W,H);
 {static BYTE t[64*64*3];int x,y,lv,sz,kd;GLuint *ids[5];ids[0]=&gtex;ids[1]=&gtexb;ids[2]=&gtexs;ids[3]=&gtexw;ids[4]=&gtexc;
  for(kd=0;kd<5;kd++){glGenTextures(1,ids[kd]);glBindTexture(GL_TEXTURE_2D,*ids[kd]);
   for(lv=0,sz=64;sz;lv++,sz>>=1){for(y=0;y<sz;y++)for(x=0;x<sz;x++){U32 c=texel(kd,lv,x,y);t[(y*sz+x)*3]=(BYTE)(c>>16);t[(y*sz+x)*3+1]=(BYTE)(c>>8);t[(y*sz+x)*3+2]=(BYTE)c;}
    glTexImage2D(GL_TEXTURE_2D,lv,GL_RGB,sz,sz,0,GL_RGB,GL_UNSIGNED_BYTE,t);}
   glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,kd>=3?GL_NEAREST:GL_LINEAR_MIPMAP_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,kd>=3?GL_NEAREST:GL_LINEAR);}}
 /* v1.4 first: the VX855 can lock up at J (the depth-EQUAL screen pass), and these must not wait behind it */
 cur_new=1;
 rung("P1","screen: flat shading, immediate",K_SCR,M_IMM,S_FLAT,0);rung("P2","screen: flat, glDrawElements",K_SCR,M_IX,S_FLAT,0);
 rung("P3","screen: flat, strips",K_SCR,M_STRIP,S_FLAT,0);rung("P6","screen past the band: flat, glDrawElements",K_SCRHUGE,M_IX,S_FLAT,0);
 rung("P7","floor: flat, immediate",K_FLOOR,M_IMM,S_FLAT,0);rung("P8","floor: flat, glDrawElements",K_FLOOR,M_IX,S_FLAT,0);
 rung("P9","floor: flat, strips",K_FLOOR,M_STRIP,S_FLAT,0);rung("P10","floor: flat, display list",K_FLOOR,M_DLIST,S_FLAT,0);
 rung("P12","floor: flat, compiled vertex arrays",K_FLOOR,M_CVA,S_FLAT,0);
 rung("X2","wide floor past the band: textured, glDrawElements",K_WIDE,M_IX,S_TXC,0);rung("X3","wide floor: textured, immediate",K_WIDE,M_IMM,S_TXC,0);
 rung("X4","wide floor: textured, strips",K_WIDE,M_STRIP,S_TXC,0);rung("X5","wide floor: textured, compiled vertex arrays",K_WIDE,M_CVA,S_TXC,0);
 rung("H13","floor: untextured, then a textured EQUAL pass",K_FLOOR,M_IX,S_TWO|S_TEXEQ,0);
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
 glDeleteTextures(1,&gtex);glDeleteTextures(1,&gtexb);glDeleteTextures(1,&gtexs);glDeleteTextures(1,&gtexw);glDeleteTextures(1,&gtexc);wglMakeCurrent(0,0);wglDeleteContext(hrc);ReleaseDC(wnd,hdc);ChangeDisplaySettingsA(0,0);pump();
}

/* ======================================================================== main */
static LRESULT CALLBACK proc(HWND w,UINT m,WPARAM a,LPARAM b){if(m==WM_SETCURSOR){SetCursor(0);return TRUE;}return DefWindowProcA(w,m,a,b);}
static HWND new_window(void){HWND h=CreateWindowA("VXCRACK","VXCRACK",WS_POPUP|WS_VISIBLE,0,0,W,H,0,0,GetModuleHandleA(0),0);pump();return h;}
int main(int argc,char **argv) {
 WNDCLASSA wc;OSVERSIONINFOA ov;int i,do7=0,do8=0,dog=0,b16=0,b32=0,b;DWORD t0=GetTickCount();
 for(i=1;i<argc;i++){if(!strcmp(argv[i],"7"))do7=1;else if(!strcmp(argv[i],"8"))do8=1;else if(!strcmp(argv[i],"G")||!strcmp(argv[i],"g"))dog=1;else if(!strcmp(argv[i],"16"))b16=1;else if(!strcmp(argv[i],"32"))b32=1;else if(!strcmp(argv[i],"N")||!strcmp(argv[i],"n"))only_new=1;}
 if(!do7&&!do8&&!dog)do7=do8=dog=1;if(!b16&&!b32)b16=b32=1;
 logf=fopen("VXCRACK.TXT","w");if(!logf)return 1;
 memset(&ov,0,sizeof(ov));ov.dwOSVersionInfoSize=sizeof(ov);GetVersionExA(&ov);
 say("VXCRACK v1.4: cracks between triangles that share an edge; every line should show 0 holes, 0 second pass missing, 0 wrong colour%s\n",only_new?" (N: the v1.4 checks only)":"");
 say("Windows %lu.%lu build %lu %s; %d frames a variant; a hole is a magenta pixel the mesh must cover, a missing second pass a yellow one\n",(U32)ov.dwMajorVersion,(U32)ov.dwMinorVersion,(U32)(ov.dwBuildNumber&0xFFFF),ov.szCSDVersion,FRAMES);
 {DISPLAY_DEVICEA d;BOOL (WINAPI *edd)(LPCSTR,DWORD,DISPLAY_DEVICEA*,DWORD)=(BOOL (WINAPI*)(LPCSTR,DWORD,DISPLAY_DEVICEA*,DWORD))GetProcAddress(GetModuleHandleA("USER32.DLL"),"EnumDisplayDevicesA");
  memset(&d,0,sizeof(d));d.cb=sizeof(d);if(edd&&edd(0,0,&d,0))say("display: %s\n",d.DeviceString);}
 memset(&wc,0,sizeof(wc));wc.lpfnWndProc=proc;wc.hInstance=GetModuleHandleA(0);wc.lpszClassName="VXCRACK";wc.hbrBackground=(HBRUSH)GetStockObject(BLACK_BRUSH);RegisterClassA(&wc);
 wnd=new_window();if(!wnd){say("no window\n");return 1;}
 for(b=0;b<2;b++){int bpp=b?32:16;if((bpp==16&&!b16)||(bpp==32&&!b32))continue;
  if(do7){suite7(bpp,0);suite7(bpp,1);}
  if(do8){suite8(bpp,1);suite8(bpp,0);}
  if(dog)suiteg(bpp);}
 DestroyWindow(wnd);
 say("\nSUMMARY: %d variants run, %d with holes, %d with the second pass missing, %d with wrong colours, %d with texture seams, %d not run; %lu seconds\n",n_var,n_holes,n_miss,n_wrong,n_seam,n_skip,(U32)((GetTickCount()-t0)/1000));
 say("%s\n",n_bad?"CRACKS FOUND: the lines marked ** name the paths (BMPs of the first bad frames are next to this file)":"no cracks on any path");
 fclose(logf);return 0;
}
