/* XPSPEC v1.8 (driver .890): T38 / T39, texbeml's luminance on alpha and on colour (R16 D05 #1); T40, the program tag 01/9B with the same
 * arithmetic words and a different texture load (R16 L02 #2a). "XPSPEC new" runs only T38-T40. XPSPEC v1.7 (driver .882): T36 / T37, a constant's last read through B and through A (CRITIQUE_R12_880B U86). XPSPEC v1.6 (driver .879): T33, T28 (the water with three textures, VIA's words captured on T878) through the driver's T&L; T34 / T35, r0 read again after the bump words. XPSPEC v1.5 (driver .878): T29-T32, T05 / T04 / the water / four textures from untransformed vertices on a hardware-vertex-processing device (the driver's T&L: 3DMark 2001's ocean, OCEAN_877 92d). XPSPEC v1.4 (driver .877): T28, the water with three textures (for VIA's words); T27's eye at y -0.25 (REVIEW_877B). XPSPEC v1.3 (driver .877, REVIEW_876A 88c, 88e): T27, texm3x3spec with a 2D texture on stage 3 (the flat reflection .876 allows); the
 * title line. XPSPEC v1.2 (driver .875, REVIEW_874B 87a.3): T25 (86a) texm3x3spec then a read of t0.a (mul r0, t3, t0.a, the normal map's alpha 80h:
 * -X green at half, 008000: drawn on Win98 since .875, t0's texel kept in r15), T26 (86b) a partial write of a coordinate register
 * (texcoord t0; mov t0.x, c0 (1); mov r0, t0: FF80BF), run last, and with "nocapture" only as "XPSPEC nocapture T26"; VIA's words for both
 * captured on XP. XPSPEC v1.1 (for driver .872; COUNCIL_PS_SYNTHESIS section 3): Windows XP Direct3D 8 capture of VIA's own pixel programs for
 * texm3x3tex / texm3x3spec / texm3x3vspec on the VX855. Each case draws one quad into a 256x256 window with a one-colour normal map on
 * stage 0 and a cube map of six one-colour faces on stage 3 (+X red, -X green, +Y blue, -Y yellow, +Z magenta, -Z cyan), point sampled,
 * and is captured with CLXP3D v2.13's built-in command-ring capture (copied unchanged): every case writes Tnn.RNG next to the EXE, and
 * everything is logged to XPSPEC.TXT (the caps, each case's pixels and the face they show, each capture's ring range).
 * Cases (the face each should show on a correct driver):
 *   T01 texm3x3tex, rows (z, y, x), N = (0,0,1) after _bx2                                   +X red      (our VXPSQ J)
 *   T02 texm3x3tex, rows (-z, y, x)                                                          -X green    (a negative dependent coordinate)
 *   T03 texm3x3spec, rows the identity, c0 = (0.8, 0, 0.6)                                   -X green    (our VXPSQ L)
 *   T04 texm3x3vspec, rows the identity, eye (1, 0, 1.8) in the rows' w                      +Z magenta  (our VXPSQ M)
 *   T05 3DMark 2001's shader: ps.1.0 tex t0 / texm3x3pad t1, t0 / texm3x3pad t2, t0 / texm3x3vspec t3, t0 /
 *       mov r0.rgb, t3 + mov r0.a, v0.a (no _bx2: N = (0.5, 0.5, 1)), eye (1, 0, 1.8)        +Y blue
 *   T06 texm3x3spec, c0 = (0.25, 0.5, 0.75), rows the identity with row 3's z halved         +Z magenta
 * Usage (as Administrator, inpout32.dll and CXPHYS.SYS next to the EXE: copy XPSPEC.EXE into the CLXP3D folder):
 *   XPSPEC              all cases with the capture
 *   XPSPEC nocapture    pixels only
 * Writes only through Direct3D 8; the capture reads the chip and writes nothing on it but the VGA/PCI index registers (restored). */
#define COBJMACROS
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static FILE *logf;
/* ---- v2.0: built-in command-ring capture ----
 * The XP driver feeds the 3D engine from a command buffer in GPU address space; MMIO 0x43C (with 0x440/0x45C) is its moving
 * cursor. GPU addresses go through the chip's GART table, whose physical base the sequencer holds in SR6A/SR6B/SR6C
 * (base = SR6C bit0 <<28 | SR6B <<20 | SR6A <<12, SR6C bit 7 = enabled); entry n (4 bytes) holds the physical page of GPU page n.
 * Around every case the tool reads MMIO 0x400..0x5FC, and after the draw dumps the GPU range the cursor crossed (with margins), both
 * translated through the GART table and, as a cross-check, read as a frame-buffer offset through BAR0. Read only: nothing on the chip
 * is written except the VGA/PCI index registers (restored). Needs Administrator, inpout32.dll (as XPDUMP) and \Device\PhysicalMemory. */
typedef struct {USHORT Length,MaximumLength;PWSTR Buffer;} vx_ustr;
typedef struct {ULONG Length;HANDLE RootDirectory;vx_ustr *ObjectName;ULONG Attributes;PVOID SecurityDescriptor,SecurityQualityOfService;} vx_oattr;
typedef LONG (__stdcall *NtOpenSection_t)(HANDLE *,ULONG,vx_oattr *);
typedef LONG (__stdcall *NtMapViewOfSection_t)(HANDLE,HANDLE,PVOID *,ULONG,ULONG,LARGE_INTEGER *,ULONG *,ULONG,ULONG,ULONG);
typedef LONG (__stdcall *NtUnmapViewOfSection_t)(HANDLE,PVOID);
typedef short (__stdcall *Inp32_t)(short);typedef void (__stdcall *Out32_t)(short,short);
typedef ULONG (__stdcall *DlRdL_t)(ULONG);typedef void (__stdcall *DlWrL_t)(ULONG,ULONG);
typedef PBYTE (__stdcall *MapPhys_t)(PBYTE,DWORD,HANDLE *);typedef BOOL (__stdcall *UnmapPhys_t)(HANDLE,PBYTE);
static Inp32_t pInp;static Out32_t pOut;static DlRdL_t pRdL;static DlWrL_t pWrL;static MapPhys_t pMap;static UnmapPhys_t pUnmap;
static NtMapViewOfSection_t pNtMap;static NtUnmapViewOfSection_t pNtUnmap;static HANDLE physmem;
static int capture_on;static DWORD bar0,bar1,bar0_size,gart_base,gart_on,sr[8];static const BYTE sr_idx[8]={0x68,0x6A,0x6B,0x6C,0x6D,0x6E,0x39,0x1A};
/* read len bytes of physical memory; 0 on failure */
static LONG last_nt;static DWORD last_map;
/* v2.2: XP's \Device\PhysicalMemory covers RAM only (MMIO and the BAR0 frame buffer fail with C00000F4), so reads go through
 * CXPHYS.SYS, a read-only kernel reader installed for the run (demand-start service CXPHYS) and removed afterwards. */
#define CX_IOCTL_READ 0x00226004UL /* CTL_CODE(FILE_DEVICE_UNKNOWN,0x801,METHOD_BUFFERED,FILE_READ_ACCESS) */
static HANDLE cxdev=INVALID_HANDLE_VALUE;static SC_HANDLE scm,svc;static DWORD cx_err;
static void cx_start(void) {
 char path[MAX_PATH],*e;
 GetModuleFileNameA(0,path,sizeof(path));e=strrchr(path,'\\');if(e)strcpy(e+1,"CXPHYS.SYS");
 if(GetFileAttributesA(path)==0xFFFFFFFFUL){cx_err=1;return;}
 scm=OpenSCManagerA(0,0,SC_MANAGER_ALL_ACCESS);if(!scm){cx_err=GetLastError();return;}
 svc=CreateServiceA(scm,"CXPHYS","CXPHYS",SERVICE_ALL_ACCESS,SERVICE_KERNEL_DRIVER,SERVICE_DEMAND_START,SERVICE_ERROR_NORMAL,path,0,0,0,0,0);
 if(!svc)svc=OpenServiceA(scm,"CXPHYS",SERVICE_ALL_ACCESS);
 if(!svc){cx_err=GetLastError();return;}
 if(!StartServiceA(svc,0,0)&&GetLastError()!=ERROR_SERVICE_ALREADY_RUNNING){cx_err=GetLastError();return;}
 cxdev=CreateFileA("\\\\.\\CXPHYS",GENERIC_READ,0,0,OPEN_EXISTING,0,0);if(cxdev==INVALID_HANDLE_VALUE)cx_err=GetLastError();
}
static void cx_stop(void) {
 SERVICE_STATUS st;
 if(cxdev!=INVALID_HANDLE_VALUE){CloseHandle(cxdev);cxdev=INVALID_HANDLE_VALUE;}
 if(svc){ControlService(svc,SERVICE_CONTROL_STOP,&st);DeleteService(svc);CloseServiceHandle(svc);svc=0;}
 if(scm){CloseServiceHandle(scm);scm=0;}
}
static int cx_read_phys(DWORD phys,void *out,DWORD len,int cached) {
 DWORD q[4],got;BYTE *o=out;
 while(len){DWORD n=len>65536UL?65536UL:len;q[0]=phys;q[1]=0;q[2]=(n+3)&~3UL;q[3]=(DWORD)cached;
  if(q[2]!=n){DWORD tmp[1];(void)tmp;}
  if(!DeviceIoControl(cxdev,CX_IOCTL_READ,q,16,o,q[2],&got,0)||got!=q[2]){cx_err=GetLastError();return 0;}
  o+=n;phys+=n;len-=n;}
 return 1;
}
static int phys_read_p(DWORD phys,void *out,DWORD len,ULONG prot) {
 if(cxdev!=INVALID_HANDLE_VALUE&&!(len&3)&&!(phys&3))return cx_read_phys(phys,out,len,(prot&PAGE_NOCACHE)?0:1);
 if(physmem&&pNtMap) {
  ULONG tries[2];int t;tries[0]=prot;tries[1]=PAGE_READONLY;
  for(t=0;t<2;t++){
   PVOID base=0;LARGE_INTEGER off;ULONG size;DWORD a=phys&~0xFFFFUL;LONG st;
   off.QuadPart=a;size=(phys-a)+len;size=(size+4095)&~4095UL;
   st=pNtMap(physmem,(HANDLE)-1,&base,0,size,&off,&size,1,0,tries[t]);last_nt=st;
   if(st>=0&&base){memcpy(out,(BYTE*)base+(phys-(DWORD)off.QuadPart),len);pNtUnmap((HANDLE)-1,base);return 1;}
   if(tries[1]==prot)break;
  }
 }
 if(pMap&&pUnmap) {
  HANDLE h=0;DWORD a=phys&~4095UL,size=((phys-a)+len+4095)&~4095UL;PBYTE p=pMap((PBYTE)a,size,&h);last_map=(DWORD)p;
  if(p){memcpy(out,p+(phys-a),len);pUnmap(h,p);return 1;}
 }
 return 0;
}
static int phys_read(DWORD phys,void *out,DWORD len){return phys_read_p(phys,out,len,PAGE_READONLY);}
/* v2.1: the display adapter's memory ranges from the PnP resource list (AllocConfig), when PCI configuration reads give nothing */
static int registry_bars(void) {
 HKEY k,d,i;char name[256],dev[256];DWORD a,b,n;int found=0;
 if(RegOpenKeyExA(HKEY_LOCAL_MACHINE,"SYSTEM\\CurrentControlSet\\Enum\\PCI",0,KEY_READ,&k))return 0;
 for(a=0;!found&&!RegEnumKeyA(k,a,dev,sizeof(dev));a++) {
  if(_strnicmp(dev,"VEN_1106&DEV_5122",17))continue;
  if(RegOpenKeyExA(k,dev,0,KEY_READ,&d))continue;
  for(b=0;!found&&!RegEnumKeyA(d,b,name,sizeof(name));b++) {
   static BYTE buf[4096];DWORD type,size=sizeof(buf);char sub[300];
   sprintf(sub,"%s\\Control",name);
   if(RegOpenKeyExA(d,sub,0,KEY_READ,&i))continue;
   if(!RegQueryValueExA(i,"AllocConfig",0,&type,buf,&size)&&size>=8) {
    /* CM_RESOURCE_LIST: Count; CM_FULL_RESOURCE_DESCRIPTOR: InterfaceType, BusNumber, then Version(2) Revision(2) Count(4), 16-byte descriptors */
    DWORD count=*(DWORD*)(buf+16),k2,mem=0;
    fprintf(logf,"registry %s\\%s AllocConfig %lu bytes, %lu descriptors:",dev,name,(unsigned long)size,(unsigned long)count);
    for(k2=0;k2<count&&20+k2*16+16<=size;k2++){BYTE *e=buf+20+k2*16;DWORD start=*(DWORD*)(e+4),len=*(DWORD*)(e+12);
     fprintf(logf," type %u %08lX+%08lX",e[0],(unsigned long)start,(unsigned long)len);
     if(e[0]==3){if(len>=0x01000000UL&&len>0x01000000UL&&!bar0)bar0=start;else if(len==0x01000000UL&&!bar1)bar1=start;else if(!mem&&!bar1&&len<0x01000000UL)mem=start;}}
    fprintf(logf,"; ");found=1;
   }
   RegCloseKey(i);
  }
  RegCloseKey(d);
 }
 RegCloseKey(k);(void)n;return found;
}
static int mmio_regs(DWORD *out) {return bar1&&phys_read_p(bar1+0x400,out,0x200,PAGE_READONLY|PAGE_NOCACHE);}
static DWORD pci_rd(DWORD bus,DWORD dev,DWORD fn,DWORD reg) {pWrL(0xCF8,0x80000000UL|(bus<<16)|(dev<<11)|(fn<<8)|(reg&0xFC));return pRdL(0xCFC);}
static BYTE sr_get(BYTE i) {BYTE o=(BYTE)pInp(0x3C4),v;pOut(0x3C4,i);v=(BYTE)pInp(0x3C5);pOut(0x3C4,o);return v;}
static void capture_init(void) {
 HMODULE nt=GetModuleHandleA("ntdll.dll"),io=LoadLibraryA("inpout32.dll");DWORD bus,dev,k;
 fprintf(logf,"capture: ");
 cx_start();
 if(cxdev!=INVALID_HANDLE_VALUE)fprintf(logf,"CXPHYS.SYS running; ");else fprintf(logf,"CXPHYS.SYS not available (%s, error %lu); ",cx_err==1?"file missing next to the EXE":"service",(unsigned long)cx_err);
 if(io){pInp=(Inp32_t)GetProcAddress(io,"Inp32");pOut=(Out32_t)GetProcAddress(io,"Out32");pRdL=(DlRdL_t)GetProcAddress(io,"DlPortReadPortUlong");
  pWrL=(DlWrL_t)GetProcAddress(io,"DlPortWritePortUlong");pMap=(MapPhys_t)GetProcAddress(io,"MapPhysToLin");pUnmap=(UnmapPhys_t)GetProcAddress(io,"UnmapPhysicalMemory");}
 fprintf(logf,"inpout32 %s (ports %s, PCI %s, MapPhysToLin %s); ",io?"loaded":"MISSING",pInp&&pOut?"yes":"no",pRdL&&pWrL?"yes":"no",pMap&&pUnmap?"yes":"no");
 if(nt) {
  NtOpenSection_t open=(NtOpenSection_t)GetProcAddress(nt,"NtOpenSection");
  pNtMap=(NtMapViewOfSection_t)GetProcAddress(nt,"NtMapViewOfSection");pNtUnmap=(NtUnmapViewOfSection_t)GetProcAddress(nt,"NtUnmapViewOfSection");
  if(open&&pNtMap&&pNtUnmap){static WCHAR name[]=L"\\Device\\PhysicalMemory";vx_ustr u;vx_oattr a;LONG st;
   u.Buffer=name;u.Length=(USHORT)(wcslen(name)*2);u.MaximumLength=u.Length+2;memset(&a,0,sizeof(a));a.Length=sizeof(a);a.ObjectName=&u;a.Attributes=0x40;
   st=open(&physmem,4 /* SECTION_MAP_READ */,&a);if(st<0){physmem=0;fprintf(logf,"\\Device\\PhysicalMemory refused (%08lX); ",(unsigned long)st);}
   else fprintf(logf,"\\Device\\PhysicalMemory open; ");}
 }
 if(pRdL&&pWrL) fprintf(logf,"PCI 0:0.0 id %08lX, 1:0.0 id %08lX; ",(unsigned long)pci_rd(0,0,0,0),(unsigned long)pci_rd(1,0,0,0));
 if(pRdL&&pWrL) for(bus=0;bus<4&&!bar1;bus++)for(dev=0;dev<32;dev++){DWORD id=pci_rd(bus,dev,0,0);
  if(id==0x51221106UL||(id&0xFFFF)==0x1106&&((pci_rd(bus,dev,0,8)>>24)==3)){bar0=pci_rd(bus,dev,0,0x10)&~15UL;bar1=pci_rd(bus,dev,0,0x14)&~15UL;
   fprintf(logf,"VGA %08lX at %lu:%lu BAR0 %08lX BAR1 %08lX; ",(unsigned long)id,(unsigned long)bus,(unsigned long)dev,(unsigned long)bar0,(unsigned long)bar1);break;}}
 if(!bar1)registry_bars();
 if(!bar1){bar1=0xF0000000UL;fprintf(logf,"BAR1 assumed F0000000; ");}
 else fprintf(logf,"BAR0 %08lX BAR1 %08lX; ",(unsigned long)bar0,(unsigned long)bar1);
 if(pInp&&pOut) {
  BYTE unlock=sr_get(0x10);pOut(0x3C4,0x10);pOut(0x3C5,1); /* VIA extended sequencer unlock, restored below */
  for(k=0;k<8;k++)sr[k]=sr_get(sr_idx[k]);
  pOut(0x3C4,0x10);pOut(0x3C5,unlock);
  gart_base=((DWORD)(sr[3]&1)<<28)|((DWORD)sr[2]<<20)|((DWORD)sr[1]<<12);gart_on=(sr[3]&0x80)!=0;
  bar0_size=(DWORD)sr[6]<<22;
  fprintf(logf,"SR68 %02X SR6A %02X SR6B %02X SR6C %02X SR6D %02X SR6E %02X SR39 %02X SR1A %02X: GART table %08lX %s, video memory %lu MB; ",
   sr[0],sr[1],sr[2],sr[3],sr[4],sr[5],sr[6],sr[7],(unsigned long)gart_base,gart_on?"enabled":"disabled",(unsigned long)(bar0_size>>20));
 }
 {DWORD r[128];capture_on=mmio_regs(r);
  fprintf(logf,"MMIO read %s (last section status %08lX, MapPhysToLin %08lX)",capture_on?"ok":"FAILED (no capture)",(unsigned long)last_nt,(unsigned long)last_map);
  /* v2.3: SR6A..6C hold a frame-buffer offset (the Win98 lab programs them with its own table in video memory): the table is read through BAR0 */
  if(capture_on&&bar0&&gart_base){DWORD pte=0,w[8],k2,valid=0,t[1024],a=r[0xF];
   for(k2=0;k2<64;k2++)if(phys_read_p(bar0+gart_base+k2*4096UL,t,4096,PAGE_READONLY|PAGE_NOCACHE)){DWORD j;for(j=0;j<1024;j++)if(t[j]!=0xFFFFFFFFUL&&t[j])valid++;}
   fprintf(logf,"; GART table at physical %08lX: %lu used entries in its first 64K",(unsigned long)(bar0+gart_base),(unsigned long)valid);
   if(phys_read_p(bar0+gart_base+(a>>12)*4,&pte,4,PAGE_READONLY|PAGE_NOCACHE)){fprintf(logf,"; entry for 43C page %08lX = %08lX",(unsigned long)(a&~4095UL),(unsigned long)pte);
    if(phys_read(((pte&0x000FFFFFUL)<<12)|(a&0xFC0),w,32))fprintf(logf,"; that page at 43C-offset reads %08lX %08lX %08lX %08lX %08lX %08lX %08lX %08lX",(unsigned long)w[0],(unsigned long)w[1],(unsigned long)w[2],(unsigned long)w[3],(unsigned long)w[4],(unsigned long)w[5],(unsigned long)w[6],(unsigned long)w[7]);}}
  if(!capture_on){DWORD probe[4];static const DWORD tryb[]={0xF0000000UL,0xF1000000UL,0xF2000000UL,0xE0000000UL,0xFC000000UL,0xFD000000UL,0xFE000000UL,0xDC000000UL,0xDD000000UL};int q;
   for(q=0;q<9;q++)if(phys_read_p(tryb[q]+0x400,probe,16,PAGE_READONLY|PAGE_NOCACHE))fprintf(logf,"; %08lX+400 reads %08lX %08lX %08lX %08lX",(unsigned long)tryb[q],(unsigned long)probe[0],(unsigned long)probe[1],(unsigned long)probe[2],(unsigned long)probe[3]);
   if(phys_read(0x0FF80000UL,probe,16))fprintf(logf,"; RAM 0FF80000 reads %08lX %08lX %08lX %08lX",(unsigned long)probe[0],(unsigned long)probe[1],(unsigned long)probe[2],(unsigned long)probe[3]);
   else fprintf(logf,"; RAM 0FF80000 not readable (status %08lX)",(unsigned long)last_nt);}if(capture_on)fprintf(logf,": 400=%08lX 43C=%08lX 440=%08lX 444=%08lX 45C=%08lX 494=%08lX",
   (unsigned long)r[0],(unsigned long)r[0xF],(unsigned long)r[0x10],(unsigned long)r[0x11],(unsigned long)r[0x17],(unsigned long)r[0x25]);}
 fprintf(logf,"\n");fflush(logf);
}
/* a GPU range through the GART: per page the table entry, then the page bytes */
static DWORD fe_count(const DWORD *w,DWORD n){DWORD k,c=0;for(k=0;k<n;k++)if((w[k]>>24)==0xFE||(w[k]&0xFFFF0000UL)==0x20030000UL||(w[k]&0xFFFF0000UL)==0x10030000UL)c++;return c;}
static void dump_range(FILE *f,DWORD gpu0,DWORD gpu1,DWORD *fe_gart,DWORD *fe_fb) {
 DWORD a,pte,buf[1024],hdr[4];
 for(a=gpu0&~0xFFFUL;a<gpu1;a+=0x1000) {
  pte=0;hdr[0]=0x54524147UL; /* 'GART' */hdr[1]=a;hdr[2]=0;hdr[3]=0;
  if(gart_base&&bar0&&phys_read_p(bar0+gart_base+(a>>12)*4,&pte,4,PAGE_READONLY|PAGE_NOCACHE)){DWORD phys=(pte&0x000FFFFFUL)<<12;hdr[2]=pte;
   if(phys_read(phys,buf,4096)){hdr[3]=4096;fwrite(hdr,4,4,f);fwrite(buf,4,1024,f);*fe_gart+=fe_count(buf,1024);}
   else fwrite(hdr,4,4,f);
   /* second reading of the entry: a physical address with flag bits in the low 12 */
   hdr[0]=0x32545247UL; /* 'GRT2' */hdr[3]=0;
   if((pte&0xFFFFF000UL)!=phys&&phys_read(pte&0xFFFFF000UL,buf,4096)){hdr[3]=4096;fwrite(hdr,4,4,f);fwrite(buf,4,1024,f);}
   else fwrite(hdr,4,4,f);}
  else fwrite(hdr,4,4,f);
  hdr[0]=0x20204246UL; /* 'FB  ' */hdr[2]=bar0?bar0+a:0;hdr[3]=0;
  if(bar0&&(!bar0_size||a<bar0_size)&&phys_read_p(bar0+a,buf,4096,PAGE_READONLY|PAGE_NOCACHE)){hdr[3]=4096;fwrite(hdr,4,4,f);fwrite(buf,4,1024,f);*fe_fb+=fe_count(buf,1024);}
  else fwrite(hdr,4,4,f);
 }
}
static DWORD pre_regs[128],end_regs[128];
static void capture_pre(void){if(capture_on){Sleep(30);mmio_regs(pre_regs);}}
static void capture_end(int n,const char *tag) {
 char name[32];FILE *f;DWORD hdr[8],lo,hi,fg=0,ff=0,k;
 if(!capture_on)return;
 mmio_regs(end_regs);
 lo=pre_regs[0xF];hi=end_regs[0xF];
 for(k=0x10;k<=0x17;k+=7){if(pre_regs[k]&&pre_regs[k]<lo)lo=pre_regs[k];if(end_regs[k]>hi)hi=end_regs[k];}
 if(hi<lo||hi-lo>0x100000UL){DWORD t=lo;lo=hi<lo?hi:lo;hi=t>hi?t:hi;if(hi-lo>0x100000UL)hi=lo+0x100000UL;} /* wrapped or far apart: bounded */
 lo=lo>0x4000UL?lo-0x4000UL:0;hi+=0x8000UL;
 sprintf(name,"%s.RNG",tag);f=fopen(name,"wb");if(!f)return;
 hdr[0]=0x31525843UL; /* 'CXR1' */hdr[1]=(DWORD)n;hdr[2]=lo;hdr[3]=hi;hdr[4]=gart_base|gart_on;hdr[5]=bar0;hdr[6]=bar1;hdr[7]=bar0_size;
 fwrite(hdr,4,8,f);fwrite(sr,4,8,f);fwrite(pre_regs,4,128,f);fwrite(end_regs,4,128,f);
 dump_range(f,lo,hi,&fg,&ff);fclose(f);
 fprintf(logf,"   capture %s: 43C %08lX -> %08lX (440 %08lX -> %08lX, 45C %08lX -> %08lX, 494 %08lX -> %08lX), dumped %08lX..%08lX; command-like words: GART %lu, FB %lu\n",name,
  (unsigned long)pre_regs[0xF],(unsigned long)end_regs[0xF],(unsigned long)pre_regs[0x10],(unsigned long)end_regs[0x10],(unsigned long)pre_regs[0x17],(unsigned long)end_regs[0x17],
  (unsigned long)pre_regs[0x25],(unsigned long)end_regs[0x25],(unsigned long)lo,(unsigned long)hi,(unsigned long)fg,(unsigned long)ff);
 fflush(logf);
}
/* ---- Direct3D 8 (vtable calls as VXDX8 makes them) ---- */
typedef unsigned long U32;
#define VT(o,i) (((void**)(*(void***)(o)))[i])
typedef HRESULT (__stdcall *F0)(void*);
typedef HRESULT (__stdcall *F1)(void*,U32);
typedef HRESULT (__stdcall *F2)(void*,U32,U32);
typedef HRESULT (__stdcall *F3)(void*,U32,U32,U32);
enum {D3D_REL=2,D3D_MODE=8,D3D_CAPS=13,D3D_CREATEDEV=15};
enum {DEV_BACKBUF=16,DEV_CREATETEX=20,DEV_CREATECUBE=22,DEV_UPDATETEX=29,DEV_BEGIN=34,DEV_END=35,DEV_CLEAR=36,DEV_SETRS=50,DEV_SETTEX=61,DEV_SETTSS=63,
      DEV_DRAWUP=72,DEV_SETVS=76,DEV_CREATEPS=87,DEV_SETPS=88,DEV_DELPS=90,DEV_SETPSCONST=91};
enum {TEX_LOCK=16,TEX_UNLOCK=17,CUBE_LOCK=16,CUBE_UNLOCK=17,SURF_LOCK=9,SURF_UNLOCK=10};
typedef struct {U32 w,h,refresh,format;} MODE;
typedef struct {U32 bw,bh,bfmt,bcount,ms,swap;HWND wnd;U32 windowed,autoz,zfmt,flags,rate,interval;} PP;
typedef struct {long pitch;void *bits;} LR;
static void *d3d,*dev,*nm,*nm_plain,*cube;static U32 bbfmt;
#define BG 0xFF202020UL
#define PSV10 0xFFFF0100UL
#define PSV11 0xFFFF0101UL
#define PSE 0x0000FFFFUL
#define PD(ty,n,mask,mod) (0x80000000UL|((unsigned long)(ty)<<28)|((unsigned long)(mask)<<16)|(mod)|(n))
#define PS_(ty,n,sw,md) (0x80000000UL|((unsigned long)(ty)<<28)|((unsigned long)(sw)<<16)|((unsigned long)(md)<<24)|(n))
#define COISSUE 0x40000000UL
static void rel(void *o){if(o)((F0)VT(o,D3D_REL))(o);}
static void rs(U32 s,U32 v){((F2)VT(dev,DEV_SETRS))(dev,s,v);}
static void tss(U32 st,U32 s,U32 v){((F3)VT(dev,DEV_SETTSS))(dev,st,s,v);}
static U32 bb_pixel(int x,int y) {
 void *bb=0;LR lr;U32 v=0xFFFFFFFFUL;
 if(((HRESULT(__stdcall*)(void*,U32,U32,void**))VT(dev,DEV_BACKBUF))(dev,0,0,&bb)||!bb)return v;
 if(!((HRESULT(__stdcall*)(void*,LR*,void*,U32))VT(bb,SURF_LOCK))(bb,&lr,0,0x10)){unsigned char *row=(unsigned char*)lr.bits+y*lr.pitch;
  if(bbfmt==23){unsigned short p=((unsigned short*)row)[x];v=((U32)(p>>11)*255/31)<<16|((U32)((p>>5)&63)*255/63)<<8|((U32)(p&31)*255/31);}
  else v=((U32*)row)[x]&0xFFFFFFUL;
  ((F0)VT(bb,SURF_UNLOCK))(bb);}
 rel(bb);return v;}
static int near_rgb(U32 a,U32 b){int k;for(k=0;k<24;k+=8){int d=(int)((a>>k)&255)-(int)((b>>k)&255);if(d<-24||d>24)return 0;}return 1;}
static const U32 fcol[6]={0xFFFF0000UL,0xFF00FF00UL,0xFF0000FFUL,0xFFFFFF00UL,0xFFFF00FFUL,0xFF00FFFFUL};
static const char *fname[6]={"+X red","-X green","+Y blue","-Y yellow","+Z magenta","-Z cyan"};
static const char *face_of(U32 c){int f;if(near_rgb(c,BG&0xFFFFFFUL))return "NOTHING WRITTEN (the clear colour)";for(f=0;f<6;f++)if(near_rgb(c,fcol[f]&0xFFFFFFUL))return fname[f];return "another colour";}
static int mk_tex(void **t,U32 colour) {LR lr;U32 x,y;
 if(((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32,U32,void**))VT(dev,DEV_CREATETEX))(dev,64,64,1,0,21,1,t)||!*t)return 0;
 if(((HRESULT(__stdcall*)(void*,U32,LR*,void*,U32))VT(*t,TEX_LOCK))(*t,0,&lr,0,0))return 0;
 for(y=0;y<64;y++)for(x=0;x<64;x++)((U32*)((char*)lr.bits+y*lr.pitch))[x]=colour;((F1)VT(*t,TEX_UNLOCK))(*t,0);return 1;}
static int mk_cube(void) {void *sys=0;LR lr;U32 f,x,y;HRESULT hr;
 hr=((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32,void**))VT(dev,DEV_CREATECUBE))(dev,32,1,0,21,2,&sys);
 if(!hr&&sys)hr=((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32,void**))VT(dev,DEV_CREATECUBE))(dev,32,1,0,21,0,&cube);
 if(hr||!cube||!sys){fprintf(logf,"CreateCubeTexture: %08lX\n",(U32)hr);rel(sys);return 0;}
 for(f=0;f<6;f++){if(((HRESULT(__stdcall*)(void*,U32,U32,LR*,void*,U32))VT(sys,CUBE_LOCK))(sys,f,0,&lr,0,0)){rel(sys);return 0;}
  for(y=0;y<32;y++)for(x=0;x<32;x++)((U32*)((char*)lr.bits+y*lr.pitch))[x]=fcol[f];((HRESULT(__stdcall*)(void*,U32,U32))VT(sys,CUBE_UNLOCK))(sys,f,0);}
 hr=((HRESULT(__stdcall*)(void*,void*,void*))VT(dev,DEV_UPDATETEX))(dev,sys,cube);rel(sys);
 if(hr){fprintf(logf,"UpdateTexture (cube): %08lX\n",(U32)hr);return 0;}return 1;}
/* one case: op 74 texm3x3tex, 76 spec, 77 vspec; m3dmark: the 3DMark 2001 shader (ps.1.0, no _bx2, co-issued alpha) */
static void *nm_a; /* v1.2: the normal map with alpha 80h (T25) */
static void *t_quad; /* v1.3 (T27; made with the T07-T24 textures) */
static int tl_mode; /* v1.5 (.878, OCEAN_877 92d, RESPONSE_878 94e): T29-T32 on a hardware-vertex-processing device: untransformed XYZ vertices through the driver's T&L, identity matrices (x, y in -0.875 .. 0.875 = pixels 16 .. 240) */
static void one_case(int n,const char *name,int op,int m3dmark,const float row[3][4],const float e[4],U32 want) {
 unsigned long tk[40];U32 k=0,h=0,j,r,c,stride,fvf,sz=(op==77)?4:3;float vb[4*20];HRESULT hr;char tag[8];
 const int t0a=m3dmark==2,flat3=m3dmark==3; /* v1.2 (T25, 86a): after the lookup, mul r0, t3, t0.a (t0 read after texm3x3spec); v1.3 (T27, REVIEW_876A 88c): a 2D texture on stage 3 */
 U32 md=m3dmark==1?0:4; /* _bx2 (D3DSPSM_SIGN) on t0 */
 const int cx[5]={128,64,192,64,192},cy[5]={128,64,64,192,192};
 if(t0a||flat3)m3dmark=0;
 sprintf(tag,"T%02d",n);
 fprintf(logf,"\n%s %s: want %s\n",tag,name,t0a?"-X green at half (008000)":face_of(want));fflush(logf);
 ((HRESULT(__stdcall*)(void*,U32,void*,U32,U32,float,U32))VT(dev,DEV_CLEAR))(dev,0,0,1,BG,1.0f,0);
 (void)bb_pixel(0,0); /* the clear finished before the capture starts */
 capture_pre();
 tk[k++]=m3dmark?PSV10:PSV11;tk[k++]=66;tk[k++]=PD(3,0,0xF,0);
 tk[k++]=73;tk[k++]=PD(3,1,0xF,0);tk[k++]=PS_(3,0,0xE4,md);tk[k++]=73;tk[k++]=PD(3,2,0xF,0);tk[k++]=PS_(3,0,0xE4,md);
 tk[k++]=(unsigned long)op;tk[k++]=PD(3,3,0xF,0);tk[k++]=PS_(3,0,0xE4,md);if(op==76)tk[k++]=PS_(2,0,0xE4,0);
 if(m3dmark){tk[k++]=1;tk[k++]=PD(0,0,0x7,0);tk[k++]=PS_(3,3,0xE4,0);tk[k++]=1|COISSUE;tk[k++]=PD(0,0,0x8,0);tk[k++]=PS_(1,0,0xFF,0);}
 else if(t0a){tk[k++]=5;tk[k++]=PD(0,0,0xF,0);tk[k++]=PS_(3,3,0xE4,0);tk[k++]=PS_(3,0,0xFF,0);}
 else{tk[k++]=1;tk[k++]=PD(0,0,0xF,0);tk[k++]=PS_(3,3,0xE4,0);}
 tk[k++]=PSE;
 hr=((HRESULT(__stdcall*)(void*,const U32*,U32*))VT(dev,DEV_CREATEPS))(dev,(const U32*)tk,&h);
 fprintf(logf,"   CreatePixelShader %08lX, tokens:",(U32)hr);for(j=0;j<k;j++)fprintf(logf," %08lX",(U32)tk[j]);fprintf(logf,"\n");
 if(hr||!h){fprintf(logf,"   NOT DRAWN (the shader was refused)\n");capture_end(n,tag);return;}
 for(j=0;j<4;j++){((F2)VT(dev,DEV_SETTEX))(dev,j,j==0?(U32)(t0a?nm_a:m3dmark?nm_plain:nm):j==3?(U32)(flat3?t_quad:cube):0);tss(j,11,j);tss(j,16,1);tss(j,17,1);tss(j,18,0);}
 ((HRESULT(__stdcall*)(void*,U32,const void*,U32))VT(dev,DEV_SETPSCONST))(dev,0,e,1);
 ((F1)VT(dev,DEV_SETPS))(dev,h);
 stride=4*(4+2+2+3*sz);fvf=0x004|0x040|0x080|0x400|(sz==4?((2UL<<18)|(2UL<<20)|(2UL<<22)):((1UL<<18)|(1UL<<20)|(1UL<<22)));
 if(tl_mode){stride=4*(3+1+2+3*sz);fvf=0x002|0x040|0x400|(sz==4?((2UL<<18)|(2UL<<20)|(2UL<<22)):((1UL<<18)|(1UL<<20)|(1UL<<22)));} /* v1.5: XYZ | DIFFUSE | TEX4 (2 / 4 / 4 / 4: 3DMark's ocean, FVF A80442) */
 for(j=0;j<4;j++){float *q=vb+j*(stride/4);
  if(tl_mode){q[0]=(j&1)?0.875f:-0.875f;q[1]=(j&2)?-0.875f:0.875f;q[2]=0.5f;((U32*)q)[3]=0xFFFFFFFFUL;q[4]=(float)(j&1);q[5]=(float)(j>>1);for(r=0;r<3;r++)for(c=0;c<sz;c++)q[6+r*sz+c]=row[r][c];continue;}
  q[0]=(j&1)?240.0f:16.0f;q[1]=(j&2)?240.0f:16.0f;q[2]=0.5f;q[3]=1.0f;((U32*)q)[4]=0xFFFFFFFFUL;((U32*)q)[5]=0;q[6]=(float)(j&1);q[7]=(float)(j>>1);
  for(r=0;r<3;r++)for(c=0;c<sz;c++)q[8+r*sz+c]=row[r][c];}
 ((F1)VT(dev,DEV_SETVS))(dev,fvf);
 ((F0)VT(dev,DEV_BEGIN))(dev);hr=((HRESULT(__stdcall*)(void*,U32,U32,const void*,U32))VT(dev,DEV_DRAWUP))(dev,5,2,vb,stride);((F0)VT(dev,DEV_END))(dev);
 fprintf(logf,"   DrawPrimitiveUP %08lX; pixels:",(U32)hr);
 {int ok=1;for(j=0;j<5;j++){U32 p=bb_pixel(cx[j],cy[j]);fprintf(logf," (%d,%d) %06lX %s;",cx[j],cy[j],p,face_of(p));if(!near_rgb(p,want&0xFFFFFFUL))ok=0;}
  fprintf(logf,"\n   -> %s\n",ok?"RIGHT":"NOT the expected face");}
 capture_end(n,tag);
 ((F1)VT(dev,DEV_SETPS))(dev,0);((F1)VT(dev,DEV_DELPS))(dev,h);
 for(j=0;j<4;j++)((F2)VT(dev,DEV_SETTEX))(dev,j,0);
 fflush(logf);}

/* ---- v1.0 "the whole thing": every ps.1.1-1.4 texture op and the ps.1.2 arithmetic our driver refuses or hasn't built, one case each,
 * so VIA's words for each are captured (and, run with "nocapture" on Windows 98, our driver's answer to the same cases).
 * Generic case: four coordinate sets of three floats, constant over the quad; stage k samples tex[k] through set k. */
static void *t_coord,*t_bump,*t_col[4],*t_white,*t_black;
static int mk_quadtex(void **t) {LR lr;U32 x,y;static const U32 q[4]={0xFFFF0000UL,0xFF00FF00UL,0xFF0000FFUL,0xFFFFFF00UL}; /* TL red, TR green, BL blue, BR yellow */
 if(((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32,U32,void**))VT(dev,DEV_CREATETEX))(dev,64,64,1,0,21,1,t)||!*t)return 0;
 if(((HRESULT(__stdcall*)(void*,U32,LR*,void*,U32))VT(*t,TEX_LOCK))(*t,0,&lr,0,0))return 0;
 for(y=0;y<64;y++)for(x=0;x<64;x++)((U32*)((char*)lr.bits+y*lr.pitch))[x]=q[(y>=32)*2+(x>=32)];((F1)VT(*t,TEX_UNLOCK))(*t,0);return 1;}
static int mk_bump(void **t) {LR lr;U32 y; /* V8U8 (60), du = dv = 0 */
 if(((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32,U32,void**))VT(dev,DEV_CREATETEX))(dev,64,64,1,0,60,1,t)||!*t)return 0;
 if(((HRESULT(__stdcall*)(void*,U32,LR*,void*,U32))VT(*t,TEX_LOCK))(*t,0,&lr,0,0))return 0;
 for(y=0;y<64;y++)memset((char*)lr.bits+y*lr.pitch,0,128);((F1)VT(*t,TEX_UNLOCK))(*t,0);return 1;}
static U32 fbits(float f){U32 d;memcpy(&d,&f,4);return d;}
static float lum_off; /* v1.8: every stage's BUMPENVLOFFSET (T38, T39: 0.5; 0 otherwise, as before) */
static void gen_case(int n,const char *name,const unsigned long *tk,U32 ntk,void *const tx[4],const float set[4][3],const float c[3][4],U32 want) {
 U32 h=0,j,k,stride=4*(4+2+4*3),fvf=0x004|0x040|0x080|0x400|(1UL<<16)|(1UL<<18)|(1UL<<20)|(1UL<<22);float vb[4*18];HRESULT hr;char tag[8];
 const int cx[5]={128,64,192,64,192},cy[5]={128,64,64,192,192};
 sprintf(tag,"T%02d",n);
 fprintf(logf,"\n%s %s: want %06lX%s%s\n",tag,name,want&0xFFFFFFUL,want==BG?" ":" (",want==BG?"(the clear colour: killed)":"approximately)");fflush(logf);
 ((HRESULT(__stdcall*)(void*,U32,void*,U32,U32,float,U32))VT(dev,DEV_CLEAR))(dev,0,0,1,BG,1.0f,0);
 (void)bb_pixel(0,0);capture_pre();
 hr=((HRESULT(__stdcall*)(void*,const U32*,U32*))VT(dev,DEV_CREATEPS))(dev,(const U32*)tk,&h);
 fprintf(logf,"   CreatePixelShader %08lX, tokens:",(U32)hr);for(j=0;j<ntk;j++)fprintf(logf," %08lX",(U32)tk[j]);fprintf(logf,"\n");
 if(hr||!h){fprintf(logf,"   NOT DRAWN (the driver or the runtime refused the shader)\n");capture_end(n,tag);return;}
 for(j=0;j<4;j++){((F2)VT(dev,DEV_SETTEX))(dev,j,(U32)tx[j]);tss(j,11,j);tss(j,16,1);tss(j,17,1);tss(j,18,0);tss(j,13,3);tss(j,14,3);
  tss(j,7,0);tss(j,8,0);tss(j,9,0);tss(j,10,0);tss(j,22,0);tss(j,23,fbits(lum_off));} /* clamp; bump matrix 0, luminance scale/offset 0 */
 for(j=0;j<3;j++)((HRESULT(__stdcall*)(void*,U32,const void*,U32))VT(dev,DEV_SETPSCONST))(dev,j,c[j],1);
 ((F1)VT(dev,DEV_SETPS))(dev,h);
 if(tl_mode){stride=4*(3+1+4*2);fvf=0x002|0x040|0x400;} /* v1.5: XYZ | DIFFUSE | TEX4 of two floats each */
 for(j=0;j<4;j++){float *q=vb+j*(stride/4);
  if(tl_mode){q[0]=(j&1)?0.875f:-0.875f;q[1]=(j&2)?-0.875f:0.875f;q[2]=0.5f;((U32*)q)[3]=0xFFFFFFFFUL;for(k=0;k<8;k++)q[4+k]=set[k/2][k%2];continue;}
  q[0]=(j&1)?240.0f:16.0f;q[1]=(j&2)?240.0f:16.0f;q[2]=0.5f;q[3]=1.0f;((U32*)q)[4]=0xFFFFFFFFUL;((U32*)q)[5]=0;
  for(k=0;k<12;k++)q[6+k]=set[k/3][k%3];}
 ((F1)VT(dev,DEV_SETVS))(dev,fvf);
 ((F0)VT(dev,DEV_BEGIN))(dev);hr=((HRESULT(__stdcall*)(void*,U32,U32,const void*,U32))VT(dev,DEV_DRAWUP))(dev,5,2,vb,stride);((F0)VT(dev,DEV_END))(dev);
 fprintf(logf,"   DrawPrimitiveUP %08lX; pixels:",(U32)hr);
 {int ok=1;for(j=0;j<5;j++){U32 p=bb_pixel(cx[j],cy[j]);fprintf(logf," %06lX",p);if(!near_rgb(p,want&0xFFFFFFUL))ok=0;}
  fprintf(logf,"\n   -> %s\n",ok?"RIGHT":near_rgb(bb_pixel(128,128),BG&0xFFFFFFUL)?"NOTHING WRITTEN (the clear colour)":"WRONG COLOUR");}
 capture_end(n,tag);
 ((F1)VT(dev,DEV_SETPS))(dev,0);((F1)VT(dev,DEV_DELPS))(dev,h);
 for(j=0;j<4;j++)((F2)VT(dev,DEV_SETTEX))(dev,j,0);
 fflush(logf);}
#define V(maj,min) (0xFFFF0000UL|((maj)<<8)|(min))
#define T_(n) PD(3,n,0xF,0)
#define R_(n) PD(0,n,0xF,0)
#define ST(n) PS_(3,n,0xE4,0)
#define SB(n) PS_(3,n,0xE4,4)
#define SR(n) PS_(0,n,0xE4,0)
#define SC(n) PS_(2,n,0xE4,0)
#define GEN(n,name,tx,set,c,want,...) {static const unsigned long tk_[]={__VA_ARGS__};gen_case(n,name,tk_,sizeof(tk_)/sizeof(tk_[0]),tx,set,c,want);}
static void gen_t26(void) { /* v1.2 (86b): only T0.x written, then t0 read; last and on its own (on Win98 only with T26: the VxD refuses a slot read in components not written since .875) */
 static const float s_crd[4][3]={{0.25f,0.5f,0.75f},{0.5f,0.5f,0},{0.5f,0.5f,0},{0.5f,0.5f,0}};static const float c_x1[3][4]={{1,0,0,0},{0,0,0,0},{0,0,0,0}};void *tx_none[4]={0,0,0,0};
 GEN(26,"ps.1.1 texcoord t0 ((0.25, 0.5, 0.75)); mov t0.x, c0 (1: only T0.x written); mov r0, t0 (86b: FF80BF)",tx_none,s_crd,c_x1,0xFF80BFUL,
  V(1,1),64,T_(0),1,PD(3,0,0x1,0),SC(0),1,R_(0),ST(0),PSE)
}
static void gen_all(void) {
 static const float s0[4][3]={{0.5f,0.5f,0},{0.5f,0.5f,0},{0.5f,0.5f,0},{0.5f,0.5f,0}};
 static const float s_m2[4][3]={{0.5f,0.5f,0},{0,0,0.75f},{0,0,0.25f},{0.5f,0.5f,0}};          /* rows . N(0,0,1): 0.75, 0.25 */
 static const float s_m3[4][3]={{0.5f,0.5f,0},{0,0,0.25f},{0,0,0.5f},{0,0,0.75f}};
 static const float s_bem[4][3]={{0.5f,0.5f,0},{0.25f,0.25f,0},{0.5f,0.5f,0},{0.5f,0.5f,0}};    /* t1 at (0.25, 0.25): TL red */
 static const float s_kill[4][3]={{0.5f,0.5f,0},{-1,-1,-1},{0.5f,0.5f,0},{0.5f,0.5f,0}};
 static const float s_keep[4][3]={{0.5f,0.5f,0},{1,1,1},{0.5f,0.5f,0},{0.5f,0.5f,0}};
 static const float s_crd[4][3]={{0.25f,0.5f,0.75f},{0.5f,0.5f,0},{0.5f,0.5f,0},{0.5f,0.5f,0}};
 static const float c0[3][4]={{0,0,0,0},{0,0,0,0},{0,0,0,0}};
 static const float c_dp4[3][4]={{0.25f,0.25f,0.25f,0.25f},{1,1,0,0},{0,0,0,0}};
 static const float c_cmp[3][4]={{-0.5f,-0.5f,-0.5f,-0.5f},{1,0,0,1},{0,0,1,1}};
 void *tx4[4],*tx_ar[4],*tx_rgb[4],*tx_m2[4],*tx_dp3t[4],*tx_dp3[4],*tx_bem[4],*tx_bem4[4],*tx_kill[4],*tx_none[4],*tx_14[4];
 tx4[0]=t_col[0];tx4[1]=t_col[1];tx4[2]=t_col[2];tx4[3]=t_col[3];
 tx_ar[0]=t_coord;tx_ar[1]=t_quad;tx_ar[2]=0;tx_ar[3]=0;
 tx_rgb[0]=t_coord;tx_rgb[1]=cube;tx_rgb[2]=0;tx_rgb[3]=0;
 tx_m2[0]=nm;tx_m2[1]=0;tx_m2[2]=t_quad;tx_m2[3]=0;
 tx_dp3t[0]=nm;tx_dp3t[1]=t_quad;tx_dp3t[2]=0;tx_dp3t[3]=0;
 tx_dp3[0]=nm;tx_dp3[1]=0;tx_dp3[2]=0;tx_dp3[3]=0;
 tx_bem[0]=t_bump;tx_bem[1]=t_quad;tx_bem[2]=0;tx_bem[3]=0;
 tx_bem4[0]=t_bump;tx_bem4[1]=t_quad;tx_bem4[2]=t_white;tx_bem4[3]=t_black;
 tx_kill[0]=t_col[0];tx_kill[1]=0;tx_kill[2]=0;tx_kill[3]=0;
 tx_none[0]=0;tx_none[1]=0;tx_none[2]=0;tx_none[3]=0;
 tx_14[0]=t_coord;tx_14[1]=t_quad;tx_14[2]=0;tx_14[3]=0;

 GEN(7,"ps.1.1 four textures: tex t0..t3; add r0, t0..t3 (40/00/00 + 00/40/00 + 00/00/40 + 40/40/40)",tx4,s0,c0,0x808080UL,
  V(1,1),66,T_(0),66,T_(1),66,T_(2),66,T_(3),1,R_(0),ST(0),2,R_(0),SR(0),ST(1),2,R_(0),SR(0),ST(2),2,R_(0),SR(0),ST(3),PSE)
 GEN(8,"ps.1.1 texreg2ar t1, t0 (t0 C04040C0: a 0.75, r 0.25 -> TR green); mov r0, t1",tx_ar,s0,c0,0x00FF00UL,
  V(1,1),66,T_(0),69,T_(1),ST(0),1,R_(0),ST(1),PSE)
 GEN(9,"ps.1.1 texreg2gb t1, t0 (g 0.25, b 0.75 -> BL blue); mov r0, t1",tx_ar,s0,c0,0x0000FFUL,
  V(1,1),66,T_(0),70,T_(1),ST(0),1,R_(0),ST(1),PSE)
 GEN(10,"ps.1.2 texreg2rgb t1, t0 (rgb 0.25 0.25 0.75 into a cube: +Z magenta); mov r0, t1",tx_rgb,s0,c0,0xFF00FFUL,
  V(1,2),66,T_(0),82,T_(1),ST(0),1,R_(0),ST(1),PSE)
 GEN(11,"ps.1.1 texm3x2pad t1, t0_bx2; texm3x2tex t2, t0_bx2 ((0.75, 0.25): TR green); mov r0, t2",tx_m2,s_m2,c0,0x00FF00UL,
  V(1,1),66,T_(0),71,T_(1),SB(0),72,T_(2),SB(0),1,R_(0),ST(2),PSE)
 GEN(12,"ps.1.2 texdp3tex t1, t0_bx2 ((0.75, 0): TR green); mov r0, t1",tx_dp3t,s_m2,c0,0x00FF00UL,
  V(1,2),66,T_(0),83,T_(1),SB(0),1,R_(0),ST(1),PSE)
 GEN(13,"ps.1.2 texdp3 t1, t0_bx2 (0.75 grey); mov r0, t1",tx_dp3,s_m2,c0,0xBFBFBFUL,
  V(1,2),66,T_(0),85,T_(1),SB(0),1,R_(0),ST(1),PSE)
 GEN(14,"ps.1.2 texm3x3pad t1, t0_bx2; texm3x3pad t2, t0_bx2; texm3x3 t3, t0_bx2 ((0.25, 0.5, 0.75)); mov r0, t3",tx_dp3,s_m3,c0,0x4080BFUL,
  V(1,2),66,T_(0),73,T_(1),SB(0),73,T_(2),SB(0),86,T_(3),SB(0),1,R_(0),ST(3),PSE)
 GEN(15,"ps.1.3 texm3x2pad t1, t0_bx2; texm3x2depth t2, t0_bx2; mov r0, v0 (white; depth written)",tx_m2,s_m2,c0,0xFFFFFFUL,
  V(1,3),66,T_(0),71,T_(1),SB(0),84,T_(2),SB(0),1,R_(0),PS_(1,0,0xE4,0),PSE)
 GEN(16,"ps.1.1 texbem t1, t0 (V8U8 zero: t1 at (0.25, 0.25), TL red); mov r0, t1",tx_bem,s_bem,c0,0xFF0000UL,
  V(1,1),66,T_(0),67,T_(1),ST(0),1,R_(0),ST(1),PSE)
 GEN(17,"ps.1.1 texbeml t1, t0; mov r0, t1 (luminance scale 0: black)",tx_bem,s_bem,c0,0x000000UL,
  V(1,1),66,T_(0),68,T_(1),ST(0),1,R_(0),ST(1),PSE)
 GEN(18,"ps.1.1 3DMark water's shape: tex t0; texbem t1, t0; tex t2; tex t3; mul r0, t1, t2; add r0, r0, t3 (red)",tx_bem4,s_bem,c0,0xFF0000UL,
  V(1,1),66,T_(0),67,T_(1),ST(0),66,T_(2),66,T_(3),5,R_(0),ST(1),ST(2),2,R_(0),SR(0),ST(3),PSE)
 GEN(19,"ps.1.1 tex t0; texkill t1 (set 1 negative: killed); mov r0, t0",tx_kill,s_kill,c0,BG,
  V(1,1),66,T_(0),65,T_(1),1,R_(0),ST(0),PSE)
 GEN(20,"ps.1.1 tex t0; texkill t1 (set 1 positive: kept, 40/00/00); mov r0, t0",tx_kill,s_keep,c0,0x400000UL,
  V(1,1),66,T_(0),65,T_(1),1,R_(0),ST(0),PSE)
 GEN(21,"ps.1.1 texcoord t0 ((0.25, 0.5, 0.75)); mov r0, t0",tx_none,s_crd,c0,0x4080BFUL,
  V(1,1),64,T_(0),1,R_(0),ST(0),PSE)
 GEN(22,"ps.1.2 dp4 r0, c0, c1 (0.5 grey)",tx_none,s0,c_dp4,0x808080UL,
  V(1,2),9,R_(0),SC(0),SC(1),PSE)
 GEN(23,"ps.1.2 cmp r0, c0, c1, v0 (c0 negative: v0, white; red: the operands the other way round)",tx_none,s0,c_cmp,0xFFFFFFUL,
  V(1,2),88,R_(0),SC(0),SC(1),PS_(1,0,0xE4,0),PSE) /* v1.1: ps.1.x reads at most two constants an instruction (v1.0's c0, c1, c2 was refused by the runtime) */
 GEN(24,"ps.1.4 texld r0, t0; phase; texld r1, r0 (t0's rg 0.25 0.25: TL red); mov r0, r1",tx_14,s0,c0,0xFF0000UL,
  V(1,4),66,R_(0),ST(0),0x0000FFFDUL,66,R_(1),SR(0),1,R_(0),SR(1),PSE)
 GEN(28,"ps.1.1 the water with three textures: tex t0; texbem t1, t0; tex t2; mul r0, t1, t2 (t1 TL red, t2 white)",tx_bem4,s_bem,c0,0xFF0000UL,
  V(1,1),66,T_(0),67,T_(1),ST(0),66,T_(2),5,R_(0),ST(1),ST(2),PSE) /* v1.4 (.877, REVIEW_877A / 877B gaps); v1.6 (.879): VIA's words captured on T878, the driver draws it */
 /* v1.6 (.879, the second review): r0 read again after the bump coordinate words, so their C read of r0 is not its last (XP's rule, from T18 / T28):
  * VIA's words for these settle it on XP; on Windows 98 the pictures */
 GEN(34,"ps.1.1 the water with three textures, r0 read again: tex t0; texbem t1, t0; tex t2; mul r0, t1, t2; add r0, r0, t1",tx_bem4,s_bem,c0,0xFF0000UL,
  V(1,1),66,T_(0),67,T_(1),ST(0),66,T_(2),5,R_(0),ST(1),ST(2),2,R_(0),SR(0),ST(1),PSE)
 GEN(35,"ps.1.1 texbem t1, t0; mul r0, t1, v0; add r0, r0, v1 (t1 TL red, v0 white, v1 black)",tx_bem,s_bem,c0,0xFF0000UL,
  V(1,1),66,T_(0),67,T_(1),ST(0),5,R_(0),ST(1),PS_(1,0,0xE4,0),2,R_(0),SR(0),PS_(1,1,0xE4,0),PSE)
 /* v1.7 (.882, CRITIQUE_R12_880B U86): a constant's last read as the second source and as the first: VIA's word's bit 21 (the last-read mark)
  * settles whether a C-bank read through B is marked (the driver marks it through A only) */
 GEN(36,"ps.1.1 mul r0, v0, c1 (c1 red, v0 white: red; the constant the second source)",tx_none,s0,c_cmp,0xFF0000UL,
  V(1,1),5,R_(0),PS_(1,0,0xE4,0),SC(1),PSE)
 GEN(37,"ps.1.1 mul r0, c1, v0 (red; the constant the first source)",tx_none,s0,c_cmp,0xFF0000UL,
  V(1,1),5,R_(0),SC(1),PS_(1,0,0xE4,0),PSE)
}
/* v1.8 (R16 L02 #2a): one pixel program, drawn four times inside one capture: 1 unprojected, 2 projected (TEXTURETRANSFORMFLAGS
 * COUNT3 | PROJECTED, q = 1: the same picture, another texture load), 3 unprojected again, 4 a second program object with the same tokens,
 * unprojected. The capture's 01/9B words show whether VIA's tag changes with the texture load alone (2 against 1) and with the object (4). */
static void tag_case(int n,void *tex) {
 static const unsigned long tk[]={0xFFFF0101UL,66,PD(3,0,0xF,0),1,PD(0,0,0xF,0),PS_(3,0,0xE4,0),PSE};
 U32 h=0,h2=0,j,k,stride=4*(4+2+4*3),fvf=0x004|0x040|0x080|0x400|(1UL<<16)|(1UL<<18)|(1UL<<20)|(1UL<<22);float vb[4*18];HRESULT hr;char tag[8];
 static const U32 ttff[4]={0,3|256,0,0};static const char *what[4]={"unprojected","projected (COUNT3 | PROJECTED, q 1)","unprojected again","a second program object, same tokens, unprojected"};
 sprintf(tag,"T%02d",n);
 fprintf(logf,"\n%s the program tag: tex t0; mov r0, t0 (t0 at (0.25, 0.25): TL red), four draws in one capture: compare the 01/9B words (want FF0000 each time)\n",tag);fflush(logf);
 hr=((HRESULT(__stdcall*)(void*,const U32*,U32*))VT(dev,DEV_CREATEPS))(dev,(const U32*)tk,&h);
 if(!hr)hr=((HRESULT(__stdcall*)(void*,const U32*,U32*))VT(dev,DEV_CREATEPS))(dev,(const U32*)tk,&h2);
 fprintf(logf,"   CreatePixelShader %08lX (handles %08lX %08lX)\n",(U32)hr,(U32)h,(U32)h2);
 if(hr||!h||!h2){fprintf(logf,"   NOT DRAWN\n");if(h)((F1)VT(dev,DEV_DELPS))(dev,h);if(h2)((F1)VT(dev,DEV_DELPS))(dev,h2);return;}
 ((F2)VT(dev,DEV_SETTEX))(dev,0,(U32)tex);tss(0,11,0);tss(0,16,1);tss(0,17,1);tss(0,18,0);tss(0,13,3);tss(0,14,3);
 for(j=0;j<4;j++){float *q=vb+j*(stride/4);q[0]=(j&1)?240.0f:16.0f;q[1]=(j&2)?240.0f:16.0f;q[2]=0.5f;q[3]=1.0f;((U32*)q)[4]=0xFFFFFFFFUL;((U32*)q)[5]=0;
  for(k=0;k<12;k++)q[6+k]=(k%3==2)?1.0f:0.25f;}
 ((F1)VT(dev,DEV_SETVS))(dev,fvf);
 ((HRESULT(__stdcall*)(void*,U32,void*,U32,U32,float,U32))VT(dev,DEV_CLEAR))(dev,0,0,1,BG,1.0f,0);
 (void)bb_pixel(0,0);capture_pre();
 for(j=0;j<4;j++){U32 p;
  ((F1)VT(dev,DEV_SETPS))(dev,j==3?h2:h);tss(0,24,ttff[j]);
  ((HRESULT(__stdcall*)(void*,U32,void*,U32,U32,float,U32))VT(dev,DEV_CLEAR))(dev,0,0,1,BG,1.0f,0);
  ((F0)VT(dev,DEV_BEGIN))(dev);hr=((HRESULT(__stdcall*)(void*,U32,U32,const void*,U32))VT(dev,DEV_DRAWUP))(dev,5,2,vb,stride);((F0)VT(dev,DEV_END))(dev);
  p=bb_pixel(128,128);fprintf(logf,"   draw %lu, %s: DrawPrimitiveUP %08lX, pixel %06lX -> %s\n",j+1,what[j],(U32)hr,p,near_rgb(p,0xFF0000UL)?"RIGHT":"WRONG");}
 capture_end(n,tag);
 tss(0,24,0);((F1)VT(dev,DEV_SETPS))(dev,0);((F1)VT(dev,DEV_DELPS))(dev,h);((F1)VT(dev,DEV_DELPS))(dev,h2);((F2)VT(dev,DEV_SETTEX))(dev,0,0);fflush(logf);}
/* v1.8 (R16 D05 #1): texbeml's luminance (L = 0.5 by BUMPENVLOFFSET, scale 0) on a texel of alpha CC, red FF */
static void gen_new(void) {
 static const float s_bem[4][3]={{0.5f,0.5f,0},{0.25f,0.25f,0},{0.5f,0.5f,0},{0.5f,0.5f,0}};
 static const float c0[3][4]={{0,0,0,0},{0,0,0,0},{0,0,0,0}};
 void *t_al=0,*tx[4];
 if(!t_bump||!mk_tex(&t_al,0xCCFF0000UL)){fprintf(logf,"\nT38-T39: the V8U8 or the alpha texture was not made\n");}
 else{tx[0]=t_bump;tx[1]=t_al;tx[2]=0;tx[3]=0;lum_off=0.5f;
  GEN(38,"ps.1.1 texbeml t1, t0 (L 0.5); mov r0, t1.a (texel alpha CC: 666666 = the luminance scales alpha, CCCCCC = it does not)",tx,s_bem,c0,0x666666UL,
   V(1,1),66,T_(0),68,T_(1),ST(0),1,R_(0),PS_(3,1,0xFF,0),PSE)
  GEN(39,"ps.1.1 texbeml t1, t0 (L 0.5); mov r0, t1 (texel red FF: 800000 = the luminance scales colour)",tx,s_bem,c0,0x800000UL,
   V(1,1),66,T_(0),68,T_(1),ST(0),1,R_(0),ST(1),PSE)
  lum_off=0;}
 rel(t_al);
 tag_case(40,t_quad);
}
static void gen_tl(void) { /* v1.5 (.878, RESPONSE_878 94e): T29-T32 on the hardware-vertex-processing device (tl_mode) */
 static const float eyew[3][4]={{1,0,0,1.0f},{0,1,0,0},{0,0,1,1.8f}},e0[4]={0,0,0,0};
 static const float s_bem[4][3]={{0.5f,0.5f,0},{0.25f,0.25f,0},{0.5f,0.5f,0},{0.5f,0.5f,0}},s0[4][3]={{0.5f,0.5f,0},{0.5f,0.5f,0},{0.5f,0.5f,0},{0.5f,0.5f,0}};
 static const float c0[3][4]={{0,0,0,0},{0,0,0,0},{0,0,0,0}};
 void *tx_bem4[4],*tx4[4];
 tx_bem4[0]=t_bump;tx_bem4[1]=t_quad;tx_bem4[2]=t_white;tx_bem4[3]=t_black;tx4[0]=t_col[0];tx4[1]=t_col[1];tx4[2]=t_col[2];tx4[3]=t_col[3];
 one_case(29,"under the driver's T&L (XYZ | DIFFUSE | TEX4, 2 / 4 / 4 / 4: 3DMark 2001's ocean): ps.1.0, texm3x3vspec t3, t0 (no _bx2), mov r0.rgb, t3 + mov r0.a, v0.a; eye (1, 0, 1.8)",77,1,eyew,e0,0x0000FFUL);
 one_case(30,"under the driver's T&L (XYZ | DIFFUSE | TEX4, 2 / 4 / 4 / 4): texm3x3vspec t3, t0_bx2, eye (1, 0, 1.8) in the rows' w",77,0,eyew,e0,0xFF00FFUL);
 GEN(31,"under the driver's T&L (XYZ | DIFFUSE | TEX4, 2 / 2 / 2 / 2): ps.1.1 3DMark water's shape: tex t0; texbem t1, t0; tex t2; tex t3; mul r0, t1, t2; add r0, r0, t3 (red)",tx_bem4,s_bem,c0,0xFF0000UL,
  V(1,1),66,T_(0),67,T_(1),ST(0),66,T_(2),66,T_(3),5,R_(0),ST(1),ST(2),2,R_(0),SR(0),ST(3),PSE)
 GEN(32,"under the driver's T&L (XYZ | DIFFUSE | TEX4, 2 / 2 / 2 / 2): ps.1.1 four textures: tex t0..t3; add r0, t0..t3",tx4,s0,c0,0x808080UL,
  V(1,1),66,T_(0),66,T_(1),66,T_(2),66,T_(3),1,R_(0),ST(0),2,R_(0),SR(0),ST(1),2,R_(0),SR(0),ST(2),2,R_(0),SR(0),ST(3),PSE)
 GEN(33,"under the driver's T&L (XYZ | DIFFUSE | TEX4, 2 / 2 / 2 / 2): ps.1.1 the water with three textures: tex t0; texbem t1, t0; tex t2; mul r0, t1, t2 (T28 through the T&L)",tx_bem4,s_bem,c0,0xFF0000UL,
  V(1,1),66,T_(0),67,T_(1),ST(0),66,T_(2),5,R_(0),ST(1),ST(2),PSE) /* v1.6 (.879): T28 (VIA's words captured on T878) through the driver's T&L */
}
int main(int argc,char **argv) {
 HMODULE d8;void *(__stdcall *create)(U32);MODE mode;PP pp;WNDCLASS wc;HWND wnd;HRESULT hr;U32 caps[64];int nocap=argc>1&&!strcmp(argv[1],"nocapture"),t26=argc>2&&!strcmp(argv[2],"T26"),only_new=0;
 static const float id[3][4]={{1,0,0,0},{0,1,0,0},{0,0,1,0}},zyx[3][4]={{0,0,1,0},{0,1,0,0},{1,0,0,0}},nzyx[3][4]={{0,0,-1,0},{0,1,0,0},{1,0,0,0}};
 static const float eyew[3][4]={{1,0,0,1.0f},{0,1,0,0},{0,0,1,1.8f}},half[3][4]={{1,0,0,0},{0,1,0,0},{0,0,0.5f,0}};
 static const float e0[4]={0,0,0,0},espec[4]={0.8f,0,0.6f,0},espec2[4]={0.25f,0.5f,0.75f,0};
 {int a;for(a=1;a<argc;a++)if(!strcmp(argv[a],"new"))only_new=1;} /* v1.8: "XPSPEC new" (or "XPSPEC nocapture new"): T38-T40 only */
 logf=fopen("XPSPEC.TXT","w");if(!logf)return 1;
 fprintf(logf,"XPSPEC v1.8%s: VIA's own pixel programs, 40 cases (T29-T33 under the driver's T&L) (texm3x3, texreg2, texm3x2, texbem, texkill, texcoord, ps.1.2-1.4), captured (COUNCIL_PS_SYNTHESIS 3); %s\n",only_new?" (new: T38-T40 only)":"",nocap?"pixels only":"with the ring capture");
 if(!nocap)capture_init();
 d8=LoadLibrary("d3d8.dll");create=d8?(void*(__stdcall*)(U32))GetProcAddress(d8,"Direct3DCreate8"):0;
 if(!create){fprintf(logf,"d3d8.dll / Direct3DCreate8 not found\n");fclose(logf);if(!nocap)cx_stop();return 1;}
 d3d=create(220);if(!d3d){fprintf(logf,"Direct3DCreate8 failed\n");fclose(logf);if(!nocap)cx_stop();return 1;}
 memset(caps,0,sizeof(caps));((HRESULT(__stdcall*)(void*,U32,U32,U32*))VT(d3d,D3D_CAPS))(d3d,0,1,caps);
 {float mpv;memcpy(&mpv,&caps[52],4);fprintf(logf,"caps: PixelShaderVersion %08lX, MaxPixelShaderValue %.1f, MaxSimultaneousTextures %lu, MaxTextureBlendStages %lu, VertexShaderVersion %08lX, FVFCaps %08lX\n",
  caps[51],mpv,caps[38],caps[37],caps[49],caps[35]);}
 ((HRESULT(__stdcall*)(void*,U32,MODE*))VT(d3d,D3D_MODE))(d3d,0,&mode);bbfmt=mode.format;
 memset(&wc,0,sizeof(wc));wc.lpfnWndProc=DefWindowProc;wc.hInstance=GetModuleHandle(0);wc.lpszClassName="XPSPEC";wc.hbrBackground=(HBRUSH)GetStockObject(BLACK_BRUSH);RegisterClass(&wc);
 wnd=CreateWindow("XPSPEC","XPSPEC",WS_OVERLAPPED|WS_CAPTION|WS_VISIBLE,40,40,264,284,0,0,wc.hInstance,0);
 memset(&pp,0,sizeof(pp));pp.bw=256;pp.bh=256;pp.bfmt=bbfmt;pp.bcount=1;pp.swap=3;pp.wnd=wnd;pp.windowed=1;pp.flags=1;
 hr=((HRESULT(__stdcall*)(void*,U32,U32,HWND,U32,PP*,void**))VT(d3d,D3D_CREATEDEV))(d3d,0,1,wnd,0x20,&pp,&dev);
 fprintf(logf,"CreateDevice (HAL, software vertex processing, %lux%lu format %lu): %08lX\n",pp.bw,pp.bh,bbfmt,(U32)hr);
 if(hr||!dev){fclose(logf);if(!nocap)cx_stop();return 1;}
 rs(137,0);rs(7,0);rs(22,1);rs(27,0);rs(15,0);rs(28,0); /* lighting, Z, cull, blend, alpha test, fog off */
 if(!mk_tex(&nm,0xFF8080FFUL)||!mk_tex(&nm_plain,0xFF8080FFUL)||!mk_cube()){fprintf(logf,"the textures were not made\n");rel(dev);rel(d3d);fclose(logf);if(!nocap)cx_stop();return 1;}
 if(!only_new){
 one_case(1,"texm3x3tex t3, t0_bx2, rows (z, y, x)",74,0,zyx,e0,0xFF0000UL);
 one_case(2,"texm3x3tex t3, t0_bx2, rows (-z, y, x)",74,0,nzyx,e0,0x00FF00UL);
 one_case(3,"texm3x3spec t3, t0_bx2, c0 (0.8, 0, 0.6), rows the identity",76,0,id,espec,0x00FF00UL);
 one_case(4,"texm3x3vspec t3, t0_bx2, eye (1, 0, 1.8) in the rows' w",77,0,eyew,e0,0xFF00FFUL);
 one_case(5,"3DMark 2001's shader: ps.1.0, texm3x3vspec t3, t0 (no _bx2), mov r0.rgb, t3 + mov r0.a, v0.a; eye (1, 0, 1.8)",77,1,eyew,e0,0x0000FFUL);
 one_case(6,"texm3x3spec t3, t0_bx2, c0 (0.25, 0.5, 0.75), row 3's z halved",76,0,half,espec2,0xFF00FFUL);
 if(mk_tex(&nm_a,0x808080FFUL))one_case(25,"texm3x3spec t3, t0_bx2, c0 (0.8, 0, 0.6); mul r0, t3, t0.a (t0 read after the lookup, its alpha 80h: -X green at half)",76,2,id,espec,0x008000UL); /* v1.2 (86a) */
 else fprintf(logf,"\nT25: the alpha-80h normal map was not made\n");
 }
 {int k;static const U32 cc[4]={0xFF400000UL,0xFF004000UL,0xFF000040UL,0xFF404040UL};int good=mk_quadtex(&t_quad)&&mk_tex(&t_coord,0xC04040C0UL)&&mk_tex(&t_white,0xFFFFFFFFUL)&&mk_tex(&t_black,0xFF000000UL);
  for(k=0;k<4;k++)good=good&&mk_tex(&t_col[k],cc[k]);
  if(!mk_bump(&t_bump))fprintf(logf,"\nV8U8 texture not made: the texbem cases run without it\n");
  if(good&&only_new)gen_new();
  else if(good){static const float id3[3][4]={{1,0,0,0},{0,1,0,0},{0,0,1,0}},eneg[4]={-0.8f,-0.25f,0.6f,0};gen_all();gen_new(); /* v1.4 (REVIEW_877B): E.y -0.25, R's t 0.25 (t 0 sat on a texel row's edge) */
   one_case(27,"texm3x3spec t3, t0_bx2, c0 (-0.8, -0.25, 0.6), a 2D texture on stage 3 (R = (0.8, 0.25, 0.6): s 0.8, t 0.25: TR green)",76,3,id3,eneg,0x00FF00UL); /* v1.3 (REVIEW_876A 88c) */
   if(!nocap||t26)gen_t26();}else fprintf(logf,"\nthe textures for T07-T24 and T26 were not made\n");
  rel(t_quad);rel(t_coord);rel(t_white);rel(t_black);rel(t_bump);for(k=0;k<4;k++)rel(t_col[k]);}
 rel(nm);rel(nm_plain);rel(nm_a);rel(cube);rel(dev);
 /* v1.5 (.878, OCEAN_877 92d, RESPONSE_878 94e): T29-T32 on a second device with hardware vertex processing (0x40): the same pictures
  * from untransformed vertices, through the driver's T&L; identity world, view and projection (Direct3D's defaults) */
 nm=nm_plain=nm_a=cube=t_quad=t_coord=t_white=t_black=t_bump=0;{int k;for(k=0;k<4;k++)t_col[k]=0;}dev=0;
 if(only_new){rel(d3d);DestroyWindow(wnd);fprintf(logf,"\ndone\n");fclose(logf);if(!nocap)cx_stop();printf("XPSPEC: see XPSPEC.TXT (and T38.RNG .. T40.RNG)\n");return 0;}
 hr=((HRESULT(__stdcall*)(void*,U32,U32,HWND,U32,PP*,void**))VT(d3d,D3D_CREATEDEV))(d3d,0,1,wnd,0x40,&pp,&dev);
 fprintf(logf,"\nCreateDevice (HAL, hardware vertex processing, for T29-T33): %08lX%s\n",(U32)hr,hr?" (T29-T33 not run: no hardware vertex processing here)":"");
 if(!hr&&dev){static const U32 cc[4]={0xFF400000UL,0xFF004000UL,0xFF000040UL,0xFF404040UL};int k,good;
  rs(137,0);rs(7,0);rs(22,1);rs(27,0);rs(15,0);rs(28,0);rs(136,0); /* lighting, Z, cull, blend, alpha test, fog off; clipping (136) off */
  good=mk_tex(&nm,0xFF8080FFUL)&&mk_tex(&nm_plain,0xFF8080FFUL)&&mk_cube()&&mk_quadtex(&t_quad)&&mk_tex(&t_white,0xFFFFFFFFUL)&&mk_tex(&t_black,0xFF000000UL);
  for(k=0;k<4;k++)good=good&&mk_tex(&t_col[k],cc[k]);
  if(!mk_bump(&t_bump))fprintf(logf,"V8U8 texture not made: T31 and T33 run without it\n");
  if(good){tl_mode=1;gen_tl();tl_mode=0;}else fprintf(logf,"the textures for T29-T33 were not made\n");
  rel(t_quad);rel(t_white);rel(t_black);rel(t_bump);for(k=0;k<4;k++)rel(t_col[k]);rel(nm);rel(nm_plain);rel(cube);rel(dev);}
 rel(d3d);DestroyWindow(wnd);
 fprintf(logf,"\ndone\n");fclose(logf);if(!nocap)cx_stop();
 printf("XPSPEC: see XPSPEC.TXT (and T01.RNG .. T40.RNG)\n");return 0;}
