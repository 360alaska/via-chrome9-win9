/* VX2D_lost fences software cursor writes after an unrecoverable engine fault. */
#include "vx855_2d.h"
/**************************************************************************

Copyright (c) 2025 Jaroslav Hensl <emulator@emulace.cz>

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.

*****************************************************************************/
#define VESA

#include "winhack.h"
#include "vmm.h"
#include "vxd.h"

#include "wram.h"

#include "vxd_lib.h"
#include "3d_accel.h"
#include "vx_spd880.h" /* .888 (S131) */

#include "boxvint.h" /* VGA regitry */

#include "pci.h" /* re-use PCI functions from SVGA */

#include "vesa.h"
#include "vx85598.h"
#include "vx855_flip.h"
int VX3DN_busy(void);
static unsigned long vxd_irq_save(void);
#pragma aux vxd_irq_save = "pushfd" "pop eax" "cli" value [eax] modify exact [eax];
static void vxd_irq_restore(unsigned long f);
#pragma aux vxd_irq_restore = "push eax" "popfd" parm [eax] modify exact [];
#include "mtrr.h"

#define IO_IN8
#define IO_OUT8
#include "io32.h"


#include "code32.h"

//#define CHOOSE_SCREEN_FREQ

#define ISA_LFB 0xE0000000UL

extern FBHDA_t *hda;
extern LONG fb_lock_cnt;
extern DWORD ThisVM;
extern ULONG hda_sem;


#define VESA_MODE_MAX_FREQS 16

typedef struct vesa_mode
{
	DWORD width;
	DWORD height;
	DWORD bpp;
	DWORD pitch;
	DWORD phy;
	WORD  mode_id;
	WORD  flags;
	WORD  freqs[VESA_MODE_MAX_FREQS];
	DWORD lowres; /* .900B (R10-418): a DirectDraw-only low-resolution mode: the monitor's size (w << 16 | h) it is doubled onto; 0 for every other mode */
} vesa_mode_t;

static vesa_mode_t *vesa_modes = NULL;
static DWORD vesa_modes_cnt = 0;
WORD vesa_version = 0;
static DWORD vesa_caps = 0;
static int act_mode = -1;
static DWORD video_pitch;
BOOL vga_mode = TRUE; /* .693: public (the emulator's DOS clock check) */
static BOOL mttr_was_set = FALSE;

static DWORD scan_lin, scan_pitch, scan_h; /* .883 (review A3): the scan-out (linear address, pitch, rows) VESA_native_span reads */

/* v10.24 direct-VRAM mode: the DIB engine draws straight into the screen, no shadow copy. .883 (CRITIQUE_R12_880C R10-184): the only
 * path (the shadow copy, its blits, its timer and DIRECT_VRAM are gone); scan_lin / scan_pitch / scan_h keep the scan-out VESA_native_span reads */
void VX_edid_probe(void);
int VX_edid_mode_ok(unsigned w, unsigned h);
extern int vx_edid_ok;
int VX_edid_set(const unsigned char *e, int bus);
static DWORD vx_bios_ddc_ax=0xFFFF; /* 0xFFFF = not tried */
static volatile LONG vx_setmode_busy; /* .883 (U100): a mode set is running (VESA_setmode): the fast cursor move stays off */
/* .900L (R18_900K P02ge B2): a count, not a flag: a mode set and a HIRES_disable that overlapped (or the busy refusal) took the fence
 * down while the other was still in the BIOS. Raised and lowered with interrupts off (the read-modify-write is one) */
unsigned long VX_irq_save(void);void VX_irq_restore(unsigned long f);
#pragma aux VX_irq_save = "pushfd" "pop eax" "cli" value [eax] modify exact [eax];
#pragma aux VX_irq_restore = "push eax" "popfd" parm [eax] modify exact [];
static void sm_busy(int d) {const unsigned long f = VX_irq_save(); vx_setmode_busy += d; VX_irq_restore(f);}
void vx_lock(void);void vx_unlock(void); /* .894 (R10-361): vx855_2d.c */
int VX_setmode_busy(void) {return vx_setmode_busy?1:0;} /* .888 (CRITIQUE_R14D_886 R10-267b): the 2D entry points and the native 3D submits answer busy while it is set */
static vesa_mode_t vx_held[24];
static DWORD vx_held_n=0;
static DWORD vx_base_modes=0, vx_extras_on=1, vx_bios_n=0, vx_bios_log[64*3];
static BOOL cur_drawn=FALSE;
/* v10.507: the cursor state the display driver reads (FBHDA rem4 = 'CU' << 16 | bit 0 direct VRAM | bit 1 software cursor drawn into the screen | bit 2 a show was put off),
 * and the driver's busy word (rem3 bits 15:0, written only by the driver): while the driver draws into the screen without a VxD call (ACCEL_GDIFAST, ACCEL_CPULINE) the
 * software cursor is not drawn; the show waits (bit 2) until the driver's next access, which the driver makes as soon as it is done. The driver takes that road only while
 * bit 0 is set and bit 1 clear: then nothing of the cursor is in the screen and nothing can put it there behind the driver's back. */
static BOOL cur_pend=FALSE;
static DWORD cur_defers;
extern DWORD vx_lowres_on; /* .900CC: in a scaled low-resolution mode no direct VRAM: GDI keeps the VxD's access bracket, whose end puts its drawing on the screen */
static void cur_pub(void) {if(hda) hda->rem4=0x43550000UL|(vx_lowres_on?0UL:1UL)|(cur_drawn?2UL:0UL)|(cur_pend?4UL:0UL);}
#define CUR_SET(v) do{cur_drawn=(v);cur_pub();}while(0)
DWORD VESA_cursor_defers(void) {return cur_defers;}
/* v10.105: hardware cursor state. While the hardware shows the shape the frame buffer is never touched, so the hide and show around CPU and engine access are skipped. */
extern volatile unsigned long vx_cursor_gen, vx2d_hwcur;
static BOOL cur_hw = FALSE, cur_hw_ok = FALSE;
static DWORD cur_hw_gen = 0xFFFFFFFFUL;
static BOOL cur_pal_used = FALSE; /* v10.262: the hardware cursor's shape took colours from the 8bpp palette */
/* .900L (R18_900K P02 B7): the DAC entries DirectDraw set (VX_dac) to colours other than the GDI shadow's: the hardware cursor takes the
 * colour the DAC holds (dd_dac where dd_own's bit is set). A GDI palette write that reaches the DAC, a restore of the GDI palette and a
 * mode set give the entries back to the shadow */
static DWORD dd_dac[256], dd_own[8];
static BOOL palette_set_x(unsigned char index, DWORD rgb); /* .900L (P02 B8): below */
static void dd_own_clear(unsigned first, unsigned count) {unsigned i; for(i = first; i < first + count && i < 256; i++) dd_own[i >> 5] &= ~(1UL << (i & 31));}
static DWORD cur_pal(unsigned i) {i &= 255; return ((dd_own[i >> 5] >> (i & 31)) & 1) ? dd_dac[i] : (wram->palette[i].dw & 0x00FFFFFFUL);}
static DWORD cur_epoch; /* v10.252: vx2d_reset_epoch when the hardware cursor was last programmed */
/* v10.333: VXPROBE (VX_IOCTL_PROBE). pr_set: the last mode set ([0] count, [1] w, [2] h, [3] bpp, [4] rr_min, [5] rr_max, [6] the rate
 * chosen (0 = the BIOS default timing), [7] AX of the set with the timing block, [8] AX of the plain set after it failed (0xFFFFFFFF none),
 * [9] 1 = done through vesa_bios_V86, [10] success, [11] vx_timing_fixed after it, [12] vx_timing_hz). pr_arm: one-shot test switches
 * for the next mode set, armed by VXPROBE within the last 20 s (bit 0 VX_fix_timing takes its failure path, review #107; bit 1 the set
 * with the timing block goes through vesa_bios_V86, review #172; v10.338: bit 2 a GTF 60 Hz timing block at any mode; .900H: bit 3 the
 * set after the next one takes bit 0's failure path, R10-441). cur_sw_shows: software cursor draws (review #80). */
static DWORD pr_set[13], pr_arm, pr_arm_ms, cur_sw_shows;
static DWORD cur_hw_held; /* .657: hardware cursor moves done while another access was open (FBHDA_access_end) */
/* v10.339 (board, VXPROBE v1.4 bios: one ChangeDisplaySettings made about three mode sets; the first took the one-shot switch and the
 * later ones set the BIOS's own timing again): the switches hold for every set until VXPROBE disarms them (or 20 s pass); pr_hist keeps
 * the last 8 sets' records (pr_set[1..12]) */
static DWORD pr_hist[8][12], pr_hist_n;
static DWORD pr_take(DWORD bit) {DWORD on=(pr_arm&bit)&&(DWORD)(Get_System_Time()-pr_arm_ms)<20000UL; if(on) pr_arm&=~bit; return on?1UL:0UL;} /* .900B (VXDEPTH, T900A): taken once, as the comment above says (it stayed armed for 20 s: the VxD's own restore
 * and the next sets within the 20 s took the failure path too, at 800x600 on the VX855 with VXTIME's test on, so they kept the BIOS's timing) */
static void cursor_hw_off(void)
{
	VX2D_hwcur_hide();
	VX2D_ovl_hide(); /* v10.106 */
	cur_hw = FALSE; cur_hw_ok = FALSE; cur_hw_gen = 0xFFFFFFFFUL;
}

/* v10.253: ACCEL_MOUSE_FAST (default 1): a mouse move while the hardware cursor shows the current shape writes the position registers
 * at once (VX2D_hwcur_move), without the frame-buffer access bracket around it, whose show waited until every other access (an
 * asynchronous blit, a 3D draw to the screen, a Lock) had ended: the pointer lagged and then jumped while Tunnel ran. The general
 * path stays for the software cursor, a new shape, after an engine reset (cur_epoch), mode changes and a lost device. */
/* .900CC: in a scaled low-resolution mode the hardware cursor (not enlarged) is placed so its hot spot is on the enlarged picture's point
 * (the image's corner x, y in the game's pixels; the hot spot from the shape) */
extern DWORD vx_lowres_on, vx_lowres_tw, vx_lowres_th;
static LONG lr_cur(LONG v, LONG spot, DWORD g, DWORD t)
{
	if(!vx_lowres_on || !g || g == t) return v;
	/* .900L (R18_900K P01 B6): the first physical pixel that shows the game's pixel v + spot under lr_map's nearest-pixel rule (lr_map(n) =
	 * ((2n + 1) g) / (2t)), so the hot spot lands where the picture shows that pixel: the smallest n with (2n + 1) g >= 2 t P */
	{const LONG P = v + spot;
	 if(P <= 0) return (P * (LONG)t) / (LONG)g - spot;
	 return (2L * (LONG)t * P - (LONG)g + 2L * (LONG)g - 1L) / (2L * (LONG)g) - spot;}
}
#define LR_CX(x) lr_cur((x), (LONG)wram->regs.s.cursor_spotx, hda->width, vx_lowres_tw)
#define LR_CY(y) lr_cur((y), (LONG)wram->regs.s.cursor_spoty, hda->height, vx_lowres_th)
/* .738: vx_mouse_fast removed (always 1) */
BOOL VESA_cursor_fast_move(LONG x, LONG y)
{
	uint32_t g = VX2D_hwcur_hgen(); /* .765 (audit VXD-H2): the hide count before the visibility test */
	if(vx_setmode_busy || !vx2d_hwcur || !cur_hw || !cur_hw_ok || cur_drawn || vga_mode || act_mode < 0) return FALSE;
	if(cur_hw_gen != vx_cursor_gen || cur_epoch != vx2d_reset_epoch || !wram->regs.s.cursor_visible || VX2D_is_lost()) return FALSE;
	if(!VX2D_hwcur_move_g(LR_CX(x), LR_CY(y), g)) return FALSE; /* .900CC: scaled modes */
	wram->regs.s.cursor_x = x; wram->regs.s.cursor_y = y;
	return TRUE;
}

/* v10.371 (board, GTA3, VXD3DMON v1.3: the synchronous end of every batch with a draw at offset 0 cost 21.5 microseconds a packet): 1 when a
 * 3D draw into the frame-buffer bytes [off, off + bytes) needs the access bracket (the cursor taken off and the draw finished before it is
 * put back): the software cursor is drawn now, or may be (no hardware cursor and the cursor visible), on the surface being shown
 * (hda->surface, where cursor_show draws), and the draw touches that surface. A flip chain's back buffer, a hidden cursor (games) and the
 * hardware cursor need none. .883 (S88; .884 hard-coded): the surface's bytes as hda->stride (set with the pitch at the mode set) */
int VESA_draw_needs_exclusion(DWORD off, DWORD bytes)
{
	BOOL lk; int r;
	if(!hda || !wram) return 1;
	/* .888 (CRITIQUE_R15B_888 S131, live A/B S131): no software cursor drawn or able to be (a game's hidden cursor, the hardware cursor):
	 * 0 with no lock (every 3D draw took it). A cursor drawn just after this look is the race the locked look has once it returns */
	if(!cur_drawn && (cur_hw || !wram->regs.s.cursor_visible)) return 0; /* .893: S131 won (T890, VX855: HW +0.14%): hard-coded */
	lk = FBHDA_lock();
	r = (cur_drawn || (!cur_hw && wram->regs.s.cursor_visible)) &&
	    off < hda->surface + hda->stride && hda->surface < off + bytes;
	FBHDA_release(lk);
	return r;
}

/* Explicit native-test isolation (vx855_3d.c holds the display while a probe draws). */
volatile DWORD vx_native_display_hold=0;
/* .883 (R10-184, review A3): the screen's span in the frame buffer, from the mode set (one buffer: the shadow copy's page flips are gone) */
int VESA_native_span(uint32_t *first,uint32_t *last)
{
 DWORD at,bytes;
 if(vga_mode || act_mode<0 || !scan_pitch || !scan_h || !scan_lin ||
    scan_h>vx_status.fb_bytes/scan_pitch || scan_lin<vx_status.fb_linear) return 0;
 bytes=scan_pitch*scan_h; at=scan_lin-vx_status.fb_linear;
 if(at>vx_status.fb_bytes || bytes>vx_status.fb_bytes-at) return 0;
 *first=at; *last=at+bytes; return 1;
}

/* from gtf.c */
void gtf_calc(DWORD w, DWORD h, DWORD freq, vesa_crtc_info_t *crtc_info);

void vesa_bios_V86(CRS_32 *V86regs)
{
 CRS_32 saved;
 CRS_32 *pstate=&saved;
 VMCB_t *vm;
 CRS_32 *client;
 /* Save/Restore_Client_State operate on the current VM. Enter V86 mode
  * BEFORE installing request registers: the mode switch replaces the
  * protected-mode segment/stack image with the alternate V86 image.
  * Never install a whole caller state across that mode switch. */
 _asm mov edi,[pstate]
 VMMCall(Save_Client_State);
 VMMCall(Begin_Nest_V86_Exec);
 vm=(VMCB_t*)Get_Cur_VM_Handle();
 client=vm->CB_Client_Pointer;
 client->Client_EAX=V86regs->Client_EAX;
 client->Client_EBX=V86regs->Client_EBX;
 client->Client_ECX=V86regs->Client_ECX;
 client->Client_EDX=V86regs->Client_EDX;
 client->Client_ESI=V86regs->Client_ESI;
 client->Client_EDI=V86regs->Client_EDI;
 client->Client_EBP=V86regs->Client_EBP;
 client->Client_ES=V86regs->Client_ES;
 client->Client_EFlags &= ~0x401UL; /* BIOS input: carry and DF clear. */
 _asm mov eax,10h
 VMMCall(Exec_Int);
 /* Capture BIOS outputs before ending nested execution restores CS:IP. */
 _asm mov edi,[V86regs]
 VMMCall(Save_Client_State);
 VMMCall(End_Nest_Exec);
 _asm mov esi,[pstate]
 VMMCall(Restore_Client_State);
}

void __declspec(naked) vesa_bios(CRS_32 *V86regs)
{
 /* Exec_VxD_Int can change every general register, including EBP. Use
  * only ESP for the argument after the call, and save returned ESI before
  * using any register as an output pointer. The service pops the int #. */
 _asm {
  pushfd
  pushad
  mov esi,[esp+40]
  mov eax,[esi+0x1c]
  mov ebx,[esi+0x10]
  mov ecx,[esi+0x18]
  mov edx,[esi+0x14]
  mov edi,[esi+0x00]
  mov ebp,[esi+0x08]
  mov esi,[esi+0x04]
  push dword ptr 10h
 }
 VMMCall(Exec_VxD_Int);
 _asm {
  pushad
  pushfd
  mov edi,[esp+76]
  mov eax,[esp]
  mov [edi+0x2c],eax
  lea esi,[esp+4]
  mov ecx,8
  cld
  rep movsd
  add esp,36
  popad
  popfd
  ret
 }
}

void load_client_state(CRS_32 *V86regs)
{
//	_asm   mov       edi, [V86regs]
//	VMMCall(Save_Client_State);
	VMCB_t *vm = (VMCB_t*)Get_Cur_VM_Handle();
	memcpy(V86regs, vm->CB_Client_Pointer, sizeof(CRS_32));
}

static DWORD vesa_buf_v86;
static void *vesa_buf;
static vesa_palette_entry_t *vesa_pal;
static int vesa_pal_bits = 6;

static BOOL vesa_valid = FALSE;

static DWORD conf_dos_window = 0;
static DWORD conf_mtrr = 1;

#define MODE_OFFSET 1024
#define CRTC_OFFSET 2048
#define PAL_OFFSET  3072 // pal size = 4*256


#define V86_SEG(_lin) ((_lin) >> 4)
#define V86_OFF(_lin) ((_lin) & 0xF)

#define LIN_FROM_V86(_flatptr) ((((_flatptr) >> 12) & 0xFFFF0UL) + ((_flatptr) & 0xFFFFUL))

#define VESA_SUCC(_r) (((_r).Client_EAX & 0xFFFF)==0x004F)



#define DSWAP(_a, _i, _j) {WORD tmp = _a[_i]; _a[_i] = _a[_j]; _a[_j] = tmp;}


DWORD vram_phy = 0;



static char vesa_vxd_name[] = "CHROME9.VXD"; /* .580: the installed file's name (FBHDA vxdname) */
static int vx_dvi_too_fast(unsigned w, unsigned h); /* .843 (REVIEW_841K 4a) */
static int vx_out_digital(void);
static int vx_edid_dtd(unsigned w, unsigned h, vesa_crtc_info_t *ci, unsigned char *hneg, unsigned char *vneg);
static void vx_lowres_rebuild(void); /* .900B (R10-418): below */
static void vx_lowres_strip(void);
#include "vx855_vbe_init.inc"




BOOL VESA_valid()
{
	return vesa_valid;
}

void VESA_clear()
{
	/* v10.330 (review #99): the clear stays inside the mapped frame buffer (vram_size_virt: video memory, or the shadow); a mode whose
	 * height * pitch went past it wrote beyond the mapping */
	DWORD n = hda->stride;
	if(hda->system_surface >= hda->vram_size_virt) return;
	if(n > hda->vram_size_virt - hda->system_surface) n = hda->vram_size_virt - hda->system_surface;
	memset((BYTE*)hda->vram_pm32+hda->system_surface, 0, n);
	dbg_printf("Clear success\n");
}

static int VESA_modechoice(DWORD w, DWORD h, DWORD bpp)
{
 DWORD i;
 if(!vesa_valid) return vesa_modes_cnt;
 for(i=0; i<vesa_modes_cnt; i++)
  if(vesa_modes[i].width==w && vesa_modes[i].height==h &&
     vesa_modes[i].bpp==bpp) return i;
 return vesa_modes_cnt;
}

static DWORD vx_custom_timing = 1;
DWORD vesa_set_freq; /* .577 */
static DWORD VESA_freqchoice(int mode, DWORD rr_min, DWORD rr_max)
{
	int k;
	if(!vx_custom_timing) return 0;
	for(k = 0; k < VESA_MODE_MAX_FREQS; k++)
	{
		DWORD f = vesa_modes[mode].freqs[k];
		if(f == 0)
		{
			return 0; /* default */
		}
		
		if(f >= rr_min && (rr_max == 0 || f <= rr_max)) /* v10.330 (review #103): rr_max 0 is no upper bound; the lower one still holds */
		{
			return f;
		}
	}
	return 0;
}

BOOL VESA_validmode(DWORD w, DWORD h, DWORD bpp)
{
	DWORD mode = VESA_modechoice(w, h, bpp);

	if(mode < vesa_modes_cnt)
	{
		return TRUE;
	}

	return FALSE;
}


/* v10.45: the BIOS keeps the 1024x768 scan-out timing for every mode above 1024x768 (only the pitch changes),
 * so the screen shows the top-left 1024x768. After the BIOS mode set, read back the scanned size and, when it is
 * smaller than the mode, program IGA1 timing, fetch count and dot clock directly (GTF 60 Hz).
 * Register meanings were checked against the Windows XP dumps (1280x1024: 1688x1066, 108.1 MHz, dm151 dn5 dr2). */
static unsigned char vt_cr_get(unsigned short base, unsigned char i) { outp(base, i); return inp((unsigned short)(base+1)); }
static void vt_cr_put(unsigned short base, unsigned char i, unsigned char v) { outp(base, i); outp((unsigned short)(base+1), v); }
static void vt_cr_mask(unsigned short base, unsigned char i, unsigned char m, unsigned char v) { vt_cr_put(base, i, (unsigned char)((vt_cr_get(base, i) & ~m) | (v & m))); }
static void vt_sr_put(unsigned char i, unsigned char v) { outp(0x3C4, i); outp(0x3C5, v); }
static unsigned char vt_sr_get(unsigned char i) { outp(0x3C4, i); return inp(0x3C5); }

unsigned long vt_irq_save(void);
void vt_irq_restore(unsigned long flags);
#pragma aux vt_irq_save = "pushfd" "pop eax" "cli" value [eax] modify exact [eax];
#pragma aux vt_irq_restore = "push eax" "popfd" parm [eax] modify exact [];
DWORD vx_timing_fixed; /* 0 = untouched, 1 = reprogrammed, 2 = tried, still wrong */
static DWORD vx_timing_test_hz, vx_timing_test_ms; /* E787 (VXTIME v3.0): while set, EVERY mode set from 640x480 takes the driver's timing at this rate (Windows sets a mode more than
 * once a change: E783's one-shot rate was used up by the first set and the BIOS's timing came back). Set and cleared by VX_probe sub 5; forgotten 20 s after it was set (a tool that died) */
static DWORD prev_freq; static int vx_restoring; /* .885 (R10-201); .900L: declared here for vx_timing_test */
/* .900L (R18_900K P02ge B3): no test rate while the mode before is put back (the restore took the forced rate and was reported kept) */
static DWORD vx_timing_test(void) { if(vx_timing_test_hz && Get_System_Time() - vx_timing_test_ms > 20000UL) vx_timing_test_hz = 0; return vx_restoring ? 0 : vx_timing_test_hz; }
static DWORD vx_timing_hz; /* v10.330 (review #168): the refresh the reprogrammed timing gives (DMT 60 Hz, CVT 60 Hz at 1152x864, GTF 60 Hz) */

typedef struct { unsigned short w, h, ht, hss, hse, vt, vss, vse; unsigned long khz; unsigned char hneg, vneg; } vx_dmt_t;
/* VESA DMT 60 Hz timings: monitors expect these porches, a GTF block leaves the picture shifted */
static const vx_dmt_t vx_dmt[] = {
 {1280,1024,1688,1328,1440,1066,1025,1028,108000UL,0,0},
 {1280, 960,1800,1376,1488,1000, 961, 964,108000UL,0,0}, /* E791 (the owner, after VXTIME on E789: "the actual output of the display is what matters the most"): the true VESA DMT 1280x960 at 60 Hz. Before: the 1280x1024 timing (1688 x 1066), chosen so the 900-line E2210 scaled it; that monitor then reported 1280x1024 and showed a black band below the picture */
 {1280, 800,1680,1352,1480, 831, 803, 809, 83500UL,1,0},
 {1280, 768,1664,1344,1472, 798, 771, 778, 79500UL,1,0},
 {1368, 768,1800,1440,1584, 795, 769, 772, 85250UL,0,0},
 {1440, 900,1904,1520,1672, 934, 903, 909,106500UL,1,0},
 {1152, 864,1520,1216,1336, 897, 867, 871, 81750UL,1,0}, /* v10.307: CVT 60 Hz (DMT has 1152x864 only at 75 Hz) */
 {1280, 720,1650,1390,1430, 750, 725, 730, 74250UL,0,0},
 {1360, 768,1792,1424,1536, 795, 771, 777, 85500UL,0,0},
 {1366, 768,1792,1436,1579, 798, 771, 774, 85500UL,0,0},
 {1600, 900,1800,1624,1704,1000, 901, 904,108000UL,0,0},
 {1600,1200,2160,1664,1856,1250,1201,1204,162000UL,0,0},
 {1680,1050,2240,1784,1960,1089,1053,1059,146250UL,1,0},
 {1920,1080,2200,2008,2052,1125,1084,1089,148500UL,0,0},
 {1920,1200,2592,2056,2256,1245,1203,1209,193250UL,1,0}
};

/* .885 (CRITIQUE_884 R10-202b): the 60 Hz timing this driver sends for a size (VX_fix_timing's own lookup: the DMT table (1152x864: the CVT row),
 * else GTF), for the EDID's range-limit test in place of its guessed blanking. 1 a table timing, 2 by the formula */
int VX_timing_60(unsigned w, unsigned h, unsigned long *ht, unsigned long *vt, unsigned long *khz)
{
	unsigned k; vesa_crtc_info_t ci;
	for(k = 0; k < sizeof(vx_dmt)/sizeof(vx_dmt[0]); k++)
		if(vx_dmt[k].w == w && vx_dmt[k].h == h)
		{ *ht = vx_dmt[k].ht; *vt = vx_dmt[k].vt; *khz = vx_dmt[k].khz; return 1; }
	gtf_calc(w, h, 60, &ci); *ht = ci.HorizontalTotal; *vt = ci.VerticalTotal; *khz = ci.PixelClock / 1000UL; return 2;
}
/* .843 (REVIEW_841K 4a): a size a digital monitor would get above 165 MHz with no detailed timing of its own at 165 MHz or less */
static int vx_dvi_too_fast(unsigned w, unsigned h)
{
	unsigned k; unsigned long khz = 0;
	if(!vx_out_digital() || vx_edid_dtd(w, h, 0, 0, 0)) return 0;
	for(k = 0; k < sizeof(vx_dmt)/sizeof(vx_dmt[0]); k++) if(vx_dmt[k].w == w && vx_dmt[k].h == h) { khz = vx_dmt[k].khz; break; }
	if(!khz) { vesa_crtc_info_t ci; gtf_calc(w, h, 60, &ci); khz = ci.PixelClock / 1000UL; }
	return khz > 165000UL;
}
/* E784 (VXTIME v2.1; owner's board run of E783: 640x480 at 60 Hz by the GTF formula had its right edge off the screen): the VESA DMT
 * timings at the test's other rates, and at 60 Hz up to 1024x768. A monitor that knows a size and rate as a standard mode places the
 * picture by that mode's porches (GTF 640x480@60 has an 80-pixel back porch against DMT's 48: the picture sits 32 pixels to the right),
 * so where a standard timing exists it is the one to send, and the formula is for the rest. Used only by the test rate for now. */
typedef struct { unsigned short w, h, hz, ht, hss, hse, vt, vss, vse; unsigned long khz; unsigned char hneg, vneg; } vx_dmtr_t;
static const vx_dmtr_t vx_dmt_r[] = {
 { 640, 480,60, 800, 656, 752, 525, 490, 492, 25175UL,1,1},
 { 640, 480,72, 832, 664, 704, 520, 489, 492, 31500UL,1,1},
 { 640, 480,75, 840, 656, 720, 500, 481, 484, 31500UL,1,1},
 { 800, 600,60,1056, 840, 968, 628, 601, 605, 40000UL,0,0},
 { 800, 600,72,1040, 856, 976, 666, 637, 643, 50000UL,0,0},
 { 800, 600,75,1056, 816, 896, 625, 601, 604, 49500UL,0,0},
 {1024, 768,60,1344,1048,1184, 806, 771, 777, 65000UL,1,1},
 {1024, 768,70,1328,1048,1184, 806, 771, 777, 75000UL,1,1},
 {1024, 768,75,1312,1040,1136, 800, 769, 772, 78750UL,0,0},
 {1152, 864,75,1600,1216,1344, 900, 865, 868,108000UL,0,0},
 {1280, 768,75,1696,1360,1488, 805, 771, 778,102250UL,1,0},
 {1280, 800,75,1696,1360,1488, 838, 803, 809,106500UL,1,0},
 {1280,1024,75,1688,1296,1440,1066,1025,1028,135000UL,0,0},
 {1440, 900,75,1936,1536,1688, 942, 903, 909,136750UL,1,0},
 {1600,1200,65,2160,1664,1856,1250,1201,1204,175500UL,0,0},
 {1600,1200,70,2160,1664,1856,1250,1201,1204,189000UL,0,0},
 {1600,1200,75,2160,1664,1856,1250,1201,1204,202500UL,0,0},
 {1680,1050,75,2272,1800,1976,1099,1053,1059,187000UL,1,0}
};
static DWORD vx_timing_want_khz; /* E785: the clock the last timing asked for */
static DWORD vx_timing_src; /* E784: the last programmed timing's source: 1 the 60 Hz table, 2 the rate table, 3 the GTF formula; .843: 4 the monitor's own detailed timing (a digital monitor, the table's clock above 165 MHz) */
/* .843 (REVIEW_841K 4a): a single-link DVI transmitter stops at 165 MHz, and a digital monitor's EDID (byte 20 bit 7) lists the timings it
 * takes (a 1920x1200 one the reduced-blanking 154 MHz, where the table's is 193 MHz: no picture on DVI). For a digital monitor: the
 * monitor's own detailed timing of the size, at 165 MHz or less, when the table's is faster; a size with neither is not offered. */
extern unsigned char vx_edid[128];extern int vx_edid_ok;
static int vx_out_digital(void) {return vx_edid_ok && (vx_edid[20] & 0x80);}
static int vx_edid_dtd(unsigned w, unsigned h, vesa_crtc_info_t *ci, unsigned char *hneg, unsigned char *vneg)
{
	unsigned d;
	for(d = 54; d <= 108; d += 18)
	{
		const unsigned char *e = vx_edid + d; unsigned long pc = (unsigned long)(e[0] | ((unsigned)e[1] << 8)) * 10000UL;
		unsigned ha, hb, va, vb, hso, hsw, vso, vsw;
		if(!pc || (e[17] & 0x80)) continue; /* a descriptor, or interlaced */
		ha = e[2] | ((unsigned)(e[4] & 0xF0) << 4); hb = e[3] | ((unsigned)(e[4] & 0x0F) << 8);
		va = e[5] | ((unsigned)(e[7] & 0xF0) << 4); vb = e[6] | ((unsigned)(e[7] & 0x0F) << 8);
		hso = e[8] | ((unsigned)(e[11] & 0xC0) << 2); hsw = e[9] | ((unsigned)(e[11] & 0x30) << 4);
		vso = (e[10] >> 4) | ((unsigned)(e[11] & 0x0C) << 2); vsw = (e[10] & 0x0F) | ((unsigned)(e[11] & 0x03) << 4);
		if(ha != w || va != h || pc > 165000000UL || !hb || !vb || hso + hsw > hb || vso + vsw > vb) continue;
		/* .885 (CRITIQUE_884 R10-200): the totals must fit the CRTC's fields (VX_fix_timing: ht/8 - 5 in 9 bits, at most 4128 pixels;
		 * vt - 2 in 11 bits); a larger blank would wrap and leave no sync. The sync ends inside the blank, so inside the totals (above) */
		if(ha + hb > 4128 || va + vb - 2 > 2047) continue;
		if(ci)
		{
			ci->HorizontalTotal = (unsigned short)(ha + hb); ci->HorizontalSyncStart = (unsigned short)(ha + hso); ci->HorizontalSyncEnd = (unsigned short)(ha + hso + hsw);
			ci->VerticalTotal = (unsigned short)(va + vb); ci->VerticalSyncStart = (unsigned short)(va + vso); ci->VerticalSyncEnd = (unsigned short)(va + vso + vsw);
			ci->PixelClock = pc;
			if((e[17] & 0x18) == 0x18) { *hneg = (e[17] & 0x02) ? 0 : 1; *vneg = (e[17] & 0x04) ? 0 : 1; } /* digital separate sync: the polarities */
		}
		return 1;
	}
	return 0;
}
static DWORD vx_timing_regs[2][5]; /* E784: CR00-07, CR10 11 12 15 16, CR33 35 36, SR1C 1D, misc, one more: [0] as the BIOS left them, [1] as programmed */
static void vx_timing_snap(unsigned short base, DWORD *d)
{
	static const unsigned char cr[16] = {0,1,2,3,4,5,6,7,0x10,0x11,0x12,0x15,0x16,0x33,0x35,0x36}; unsigned char b[20]; unsigned k;
	for(k = 0; k < 16; k++) b[k] = vt_cr_get(base, cr[k]);
	b[16] = vt_sr_get(0x1C); b[17] = vt_sr_get(0x1D); b[18] = (unsigned char)inp(0x3CC); b[19] = vt_sr_get(0x01);
	for(k = 0; k < 5; k++) d[k] = (DWORD)b[k*4] | ((DWORD)b[k*4+1] << 8) | ((DWORD)b[k*4+2] << 16) | ((DWORD)b[k*4+3] << 24);
}

/* .763B (owner's board run, VXPOL v2.0 on .762, VX855 + Dell E2210 on VGA): the BIOS's VESA 640x480 modes leave positive / positive
 * sync (misc 0F), while its own text and mode 12h send negative horizontal sync; an LCD that keeps one position for "640x480@60" then
 * shows the desktop about 2 inches off against DOS and the boot screen (VGA only; DVI places by data enable). Negative horizontal sync
 * alone lines it up; sync position, vertical sync and clock do not matter. Both negative = VESA DMT 640x480@60 and standard VGA's mode
 * 12h (a CRT that sizes by polarity takes h- v+ as a 400-line mode). Only on the 800 x 525 frame it was proven on (CR00 5F, CR06 0B),
 * and only when the BIOS left either sync positive. */
unsigned long vx_640_sync_n;
unsigned char vx_misc_now(void) { return (unsigned char)inp(0x3CC); } /* .763B: for VXREG (TEXDBG BC 456) */
static void VX_640_sync(void)
{
	unsigned long fl; unsigned short base; unsigned char misc, sidx, cidx, sr1;
	fl = vt_irq_save();
	misc = inp(0x3CC); base = (misc & 1) ? 0x3D4 : 0x3B4;
	sidx = inp(0x3C4); cidx = inp(base);
	if(vt_cr_get(base, 0x00) == 0x5F && vt_cr_get(base, 0x06) == 0x0B && (misc & 0xC0) != 0xC0)
	{
		sr1 = vt_sr_get(0x01);
		vt_sr_put(0x01, (unsigned char)(sr1 | 0x20));         /* screen off around the change, as VX_fix_timing */
		outp(0x3C2, (unsigned char)(misc | 0xC0));            /* both syncs negative; clock select and the rest kept */
		vt_sr_put(0x01, sr1);
		vx_640_sync_n++;
	}
	outp(base, cidx); outp(0x3C4, sidx);
	vt_irq_restore(fl);
}
/* .900B (R10-418): the dot clock search, as VX_fix_timing made it (moved here unchanged so the low-resolution timing uses the same one):
 * f = 14318 * dm / (dn << dr), the VCO between 300 and 600 MHz; post-divider 16 only for the clocks the others cannot make; 0 when no
 * setting is within 2% */
static DWORD vx_pll_find(DWORD khz, DWORD *pm, DWORD *pn, DWORD *pr)
{
	DWORD best = 0, err = 0xFFFFFFFFUL, dm, dn, dr, bdm = 0, bdn = 0, bdr = 0;
	for(dr = 4; dr-- > 0; )
		for(dn = 2; dn <= 12; dn++)
		{
			DWORD lo = (300000UL * dn + 14317UL) / 14318UL, hi = (600000UL * dn) / 14318UL, /* v10.302 (review): lo rounded up, so the VCO is never below 300 MHz (it went to 293.5) */ q = (khz * (dn << dr)) / 14318UL, c[2], k;
			if(lo < 2) lo = 2;
			if(hi > 1023) hi = 1023;
			if(lo > hi) continue;
			c[0] = q < lo ? lo : q > hi ? hi : q;
			c[1] = q + 1 < lo ? lo : q + 1 > hi ? hi : q + 1;
			for(k = 0; k < 2; k++)
			{
				DWORD f, e;
				dm = c[k];
				if(k == 1 && dm == c[0]) break;
				f = (14318UL * dm) / (dn << dr); e = (f > khz) ? f - khz : khz - f;
				if(e < err) { err = e; best = f; bdm = dm; bdn = dn; bdr = dr; }
			}
		}
	if(!best || err > khz / 50)
	{	/* E787 (board, VXTIME on E785B: every 640x480 clock refused; the BIOS's own 640x480 reads SR44 8D SR45 10 SR46 05: multiplier 141,
		 * divider 5, post-divider 2^4, 25.2 MHz from a 404 MHz VCO): the post-divider 16 for the clocks the search above cannot make
		 * (below 37.5 MHz). Tried only then, so no clock that had a setting gets another. */
		best = 0; err = 0xFFFFFFFFUL; dr = 4;
		for(dn = 2; dn <= 12; dn++)
		{
			DWORD lo = (300000UL * dn + 14317UL) / 14318UL, hi = (600000UL * dn) / 14318UL, q = (khz * (dn << dr)) / 14318UL, c[2], k;
			if(lo < 2) lo = 2;
			if(hi > 1023) hi = 1023;
			if(lo > hi) continue;
			c[0] = q < lo ? lo : q > hi ? hi : q;
			c[1] = q + 1 < lo ? lo : q + 1 > hi ? hi : q + 1;
			for(k = 0; k < 2; k++)
			{
				DWORD f, e;
				dm = c[k];
				if(k == 1 && dm == c[0]) break;
				f = (14318UL * dm) / (dn << dr); e = (f > khz) ? f - khz : khz - f;
				if(e < err) { err = e; best = f; bdm = dm; bdn = dn; bdr = dr; }
			}
		}
		if(!best || err > khz / 50) return 0;
	}
	*pm = bdm; *pn = bdn; *pr = bdr;
	return best;
}
/* .900B (R10-418): the dot clock registers, as VX_fix_timing wrote them (moved here unchanged) */
static void vx_pll_put(DWORD bdm, DWORD bdn, DWORD bdr)
{
	{extern unsigned long vx_chip_id;
	if(vx_chip_id == 0x1122UL)
	{	/* .579: VX800 / VX820 hold the multiplier and the divider less two (OpenChrome ViaSetDotclock: "the VX855 and VX900 do not modify dm/dn, but
		 * earlier chipsets do"), SR46 without its top bit. Board (.585, VXTIME): eight sizes right; the BIOS's own words there read back in the same form */
		vt_sr_put(0x44, (unsigned char)((bdm - 2) & 0xFF));
		vt_sr_put(0x45, (unsigned char)(0x80 | ((bdr & 7) << 2) | (((bdm - 2) >> 8) & 3)));
		vt_sr_put(0x46, (unsigned char)((bdn - 2) & 0x7F));
		/* .583: and the PLL is restarted so it takes the new values (OpenChrome ViaSetPrimaryDotclock: SR40 bit 1 set, then cleared) */
		vt_sr_put(0x40, (unsigned char)(vt_sr_get(0x40) | 0x02)); vt_sr_put(0x40, (unsigned char)(vt_sr_get(0x40) & ~0x02));
	}
	else
	{
		vt_sr_put(0x44, (unsigned char)(bdm & 0xFF));
		vt_sr_put(0x45, (unsigned char)(0x80 | ((bdr & 7) << 2) | ((bdm >> 8) & 3)));
		vt_sr_put(0x46, (unsigned char)(0x80 | bdn));
	}}
}
static void VX_fix_timing(DWORD w, DWORD h, DWORD bpp)
{
	vesa_crtc_info_t ci;
	unsigned short base;
	unsigned long fl;
	unsigned char hneg, vneg;
	unsigned char misc, unlock, cr7, cr35, sr1d, sidx, cidx, cr11;
	DWORD hd, vd, ht, vt, hss, hse, vss, vse, hbe, vbs, vtr, vsr;
	DWORD khz, best = 0, bdm = 0, bdn = 0, bdr = 0, fetch, bytes;

	if(pr_take(1)) { vx_timing_fixed = 2; return; } /* v10.333 (VXPROBE timing, review #107): the failure path, once */
	if(pr_take(8)) pr_arm |= 1; /* .900H (VXDEPTH v1.4, CRITIQUE_R18A R10-441): bit 3: this set times normally, the next one fails (a mode
	                             * change's second set, PhysicalEnable's after the VDD registration) */
	/* v10.142 (review O20, known bug P09): the timing and the PLL are worked out before interrupts go off; only the register writes run with them off */
	{
		unsigned k; int found = 0;
		hneg = 1; vneg = 0;
		for(k = 0; k < sizeof(vx_dmt)/sizeof(vx_dmt[0]); k++)
			if(vx_dmt[k].w == w && vx_dmt[k].h == h)
			{
				ci.HorizontalTotal = vx_dmt[k].ht; ci.HorizontalSyncStart = vx_dmt[k].hss; ci.HorizontalSyncEnd = vx_dmt[k].hse;
				ci.VerticalTotal = vx_dmt[k].vt; ci.VerticalSyncStart = vx_dmt[k].vss; ci.VerticalSyncEnd = vx_dmt[k].vse;
				ci.PixelClock = vx_dmt[k].khz * 1000UL; hneg = vx_dmt[k].hneg; vneg = vx_dmt[k].vneg; found = 1; break;
			}
		vx_timing_src = found ? 1 : 3;
		if(vx_timing_test()) /* E783: the test's rate, once. E784: by the standard timing where the size and rate have one, by the formula where not */
		{
			const DWORD hz = vx_timing_test_hz; int std = (found && hz == 60);
			for(k = 0; !std && k < sizeof(vx_dmt_r)/sizeof(vx_dmt_r[0]); k++)
				if(vx_dmt_r[k].w == w && vx_dmt_r[k].h == h && vx_dmt_r[k].hz == hz)
				{
					ci.HorizontalTotal = vx_dmt_r[k].ht; ci.HorizontalSyncStart = vx_dmt_r[k].hss; ci.HorizontalSyncEnd = vx_dmt_r[k].hse;
					ci.VerticalTotal = vx_dmt_r[k].vt; ci.VerticalSyncStart = vx_dmt_r[k].vss; ci.VerticalSyncEnd = vx_dmt_r[k].vse;
					ci.PixelClock = vx_dmt_r[k].khz * 1000UL; hneg = vx_dmt_r[k].hneg; vneg = vx_dmt_r[k].vneg; std = 1; vx_timing_src = 2;
				}
			if(!std) { gtf_calc(w, h, hz, &ci); hneg = 1; vneg = 0; vx_timing_src = 3; }
		}
		else if(!found) gtf_calc(w, h, 60, &ci);
		if(vx_timing_src != 2 && vx_out_digital() && ci.PixelClock > 165000000UL && vx_edid_dtd((unsigned)w, (unsigned)h, &ci, &hneg, &vneg)) vx_timing_src = 4; /* .843 (4a) */
	}
	ht = ci.HorizontalTotal / 8; hss = ci.HorizontalSyncStart / 8; hse = ci.HorizontalSyncEnd / 8;
	vt = ci.VerticalTotal; vss = ci.VerticalSyncStart; vse = ci.VerticalSyncEnd;
	khz = ci.PixelClock / 1000UL;
	{	/* E785: the registers as the BIOS left them, taken before anything can refuse (E784 took them only on the way to programming: a
		 * refused clock, every 640x480 one, left the list empty) */
		unsigned long f2 = vt_irq_save(); unsigned char si = inp(0x3C4), ul = vt_sr_get(0x10), ci2; unsigned short b2;
		vt_sr_put(0x10, (unsigned char)(ul | 1)); b2 = (inp(0x3CC) & 1) ? 0x3D4 : 0x3B4; ci2 = inp(b2);
		vx_timing_snap(b2, vx_timing_regs[0]); vx_timing_regs[1][0] = vx_timing_regs[1][1] = vx_timing_regs[1][2] = vx_timing_regs[1][3] = vx_timing_regs[1][4] = 0;
		outp(b2, ci2); vt_sr_put(0x10, ul); outp(0x3C4, si); vt_irq_restore(f2);
	}
	vx_timing_want_khz = khz;
	if(ht < 8 || vt < h + 2 || khz < 10000UL) { vx_timing_fixed = 2; return; }

	/* dot clock: f = 14318 * dm / (dn << dr), keep the VCO (14318*dm/dn) between 300 and 600 MHz (XP uses 432, BIOS 521); the first minimum in dr 3..0 / dn 2..12 order wins ties (v10.145: the comment used to say the highest VCO).
	 * v10.142 (review O20): f grows with dm by at least 149 kHz a step (dn << dr <= 96), so the best dm for each dn/dr is q = floor(khz * (dn << dr) / 14318) or q + 1
	 * (f(q) <= khz < f(q + 1)), clamped to the legal range; visiting those two in ascending order with the same strict comparison picks exactly what the full
	 * search of every dm picked (88 candidates instead of about 6500; checked on the host for every clock from 10 to 400 MHz). */
	best = vx_pll_find(khz, &bdm, &bdn, &bdr);
	if(!best) { vx_timing_fixed = 2; return; }

	bytes = (bpp + 7) / 8;
	fetch = (w * bytes + 15) / 16 + 4;

	fl = vt_irq_save();
	sidx = inp(0x3C4); /* v10.330 (review #105): read before SR10 is selected (it read back 0x10, not the caller's index) */
	unlock = vt_sr_get(0x10);
	vt_sr_put(0x10, (unsigned char)(unlock | 1));
	misc = inp(0x3CC);
	base = (misc & 1) ? 0x3D4 : 0x3B4;
	cidx = inp(base); /* v10.309 (review): the index registers as they were, as every other path leaves them */
	cr7 = vt_cr_get(base, 0x07); cr35 = vt_cr_get(base, 0x35);
	hd = ((DWORD)vt_cr_get(base, 0x01) + 1) * 8;
	vd = (DWORD)vt_cr_get(base, 0x12) | ((DWORD)((cr7 >> 1) & 1) << 8) | ((DWORD)((cr7 >> 6) & 1) << 9) | ((DWORD)((cr35 >> 2) & 1) << 10);
	vd += 1;
	/* always program: a BIOS timing that matches the size may still have the wrong porches or fetch */
	(void)hd; (void)vd;

	vt_sr_put(0x01, (unsigned char)(vt_sr_get(0x01) | 0x20)); /* screen off while retiming */
	cr11 = vt_cr_get(base, 0x11);                             /* v10.330 (review #106): CR11's lock bit as the BIOS left it, put back below */
	vt_cr_mask(base, 0x11, 0x80, 0x00);                       /* unlock CR00..07 */

	vtr = vt - 2; vsr = vss - 1; vbs = h - 1; hbe = (ht - 1) & 0x7F;
	vt_cr_put(base, 0x00, (unsigned char)((ht - 5) & 0xFF));
	vt_cr_mask(base, 0x36, 0x08, (unsigned char)((((ht - 5) >> 8) & 1) << 3));
	vt_cr_put(base, 0x01, (unsigned char)((w + 7) / 8 - 1));
	vt_cr_put(base, 0x02, (unsigned char)((w + 7) / 8 - 1));
	vt_cr_mask(base, 0x03, 0x1F, (unsigned char)(hbe & 0x1F));
	vt_cr_mask(base, 0x05, 0x80, (unsigned char)(((hbe >> 5) & 1) << 7));
	vt_cr_mask(base, 0x33, 0x20, (unsigned char)(((hbe >> 6) & 1) << 5));
	vt_cr_put(base, 0x04, (unsigned char)(hss & 0xFF));
	vt_cr_mask(base, 0x05, 0x1F, (unsigned char)(hse & 0x1F));
	vt_cr_mask(base, 0x33, 0x10, (unsigned char)(((hss >> 8) & 1) << 4)); /* hsync start bit 8 (1920x1200 needs it) */

	vt_cr_put(base, 0x06, (unsigned char)(vtr & 0xFF));
	vt_cr_put(base, 0x10, (unsigned char)(vsr & 0xFF));
	vt_cr_mask(base, 0x11, 0x0F, (unsigned char)((vse - 1) & 0x0F));
	vt_cr_put(base, 0x12, (unsigned char)(vbs & 0xFF));
	vt_cr_put(base, 0x15, (unsigned char)(vbs & 0xFF));
	vt_cr_put(base, 0x16, (unsigned char)((vtr + 1) & 0xFF));
	vt_cr_mask(base, 0x07, 0xEF, (unsigned char)(((vtr >> 8) & 1) | (((vbs >> 8) & 1) << 1) | (((vsr >> 8) & 1) << 2) | (((vbs >> 8) & 1) << 3) |
		(((vtr >> 9) & 1) << 5) | (((vbs >> 9) & 1) << 6) | (((vsr >> 9) & 1) << 7)) & 0xEF);
	vt_cr_mask(base, 0x09, 0x20, (unsigned char)(((vbs >> 9) & 1) << 5));
	vt_cr_mask(base, 0x35, 0x0F, (unsigned char)(((vtr >> 10) & 1) | (((vsr >> 10) & 1) << 1) | (((vbs >> 10) & 1) << 2) | (((vbs >> 10) & 1) << 3)));

	sr1d = vt_sr_get(0x1D);
	vt_sr_put(0x1C, (unsigned char)(fetch & 0xFF));
	vt_sr_put(0x1D, (unsigned char)((sr1d & ~3) | ((fetch >> 8) & 3)));

	vx_pll_put(bdm, bdn, bdr);

	misc = (unsigned char)((misc & 0x3F) | (hneg ? 0x40 : 0) | (vneg ? 0x80 : 0));
	outp(0x3C2, misc);

	vt_cr_mask(base, 0x11, 0x80, cr11);
	vt_sr_put(0x01, (unsigned char)(vt_sr_get(0x01) & ~0x20));
	vx_timing_snap(base, vx_timing_regs[1]); /* E784 */
	vt_sr_put(0x10, unlock);
	outp(base, cidx); outp(0x3C4, sidx);
	vx_timing_fixed = 1;
	vx_timing_hz = ((DWORD)best * 1000UL + (ht * 8UL * ci.VerticalTotal) / 2) / (ht * 8UL * ci.VerticalTotal); /* .900L (R18_900K P01 B10): the total as programmed (ht character clocks of 8 pixels: 1366's 1792 is so; a total not a multiple of 8 was counted unrounded) */ /* v10.330 (review #168); .885 (CRITIQUE_884 R10-200): the PLL's clock (best), what is scanned out, not the one asked for */
	vt_irq_restore(fl);
	dbg_printf("timing fixed %dx%d: %d kHz dm%d dn%d dr%d\n", w, h, best, bdm, bdn, bdr);
}


/* .900B (R10-418, FIX_R10-418_LOWRES_MODES: Colin McRae Rally's menus, and the DirectX 3-6 games that pick 320x200, 320x240, 400x300,
 * 512x384 or 640x400): DirectDraw-only modes. No video BIOS of the family has a mode below 640x480 (VX900 Ver19, three VX855, VX800 Ver02).
 * .900CC (the owner, 2026-12-07: "stretch and scale", no timing changes): the monitor gets only the BIOS's own mode of the size the picture
 * is shown at (640x480 for 320x200, 320x240 and 640x400; 800x600 for 400x300; 1024x768 for 512x384), set exactly as for a desktop of
 * that size. The game's screen is a surface of its own size at offset 0 (the primary, its flip chain after it, as in any mode); the
 * picture is enlarged (nearest pixel) into one of two scan-out buffers in the present block at the top of video memory, and the display
 * shows that buffer (CR13 the BIOS's pitch, the start address moved to the block): at each Flip (the HAL, by the 3D engine at 16 / 32 bits,
 * then a flip between the two buffers on the blank), after a Lock / Unlock or a Blt onto the primary (the HAL: the changed rectangle into
 * the buffer shown), and after GDI's own drawing (FBHDA_access_end: the CPU, the changed rectangle). 320x240, 400x300 and 512x384 are
 * doubled exactly; 320x200 is 2 x 2.4, 640x400 1 x 1.2 (each line repeated as the nearest pixel falls). T900B - T900CB: the earlier way
 * (the BIOS's 640x480, the dot clock halved by SR01 bit 3, double scan, hand-made timings) was refused or misread by the owner's VGA LCD
 * in every mode but 320x240: deleted. Not in the INF: the desktop never boots into them, Display Properties never lists them. */
static const struct {unsigned short w, h, mw, mh;} vx_lowres_set[] = {
 {320,200,640,480}, {320,240,640,480}, {400,300,800,600}, {512,384,1024,768}, {640,400,640,480}};
DWORD vx_scan_mul = 1, vx_scan_den = 1; /* .900CC: the flip VxD's line counter (1290h, the monitor's lines) as the game's row: raw * mul / den */
static int vx_lowres_was; /* the mode up is a low-resolution one (vx_lowres_off after the next other set) */
DWORD vx_lowres_n, vx_lowres_fail; /* low-resolution sets, refusals (no present block, or no BIOS mode of the shown size) */
/* .900CC: the present block and the mode now up. .900G (R10-431): reserved only while a scaled mode is up, sized for it (two buffers of
 * the shown mode at its depth: 1.2 MB at 640x480x16, 6 MB at 1024x768x32), below the boot's reserved top (vx_lowres_base, vxd_main.c),
 * and given back at the next other set: DirectDraw's heap (rebuilt by the DRV at every mode set) loses nothing in any other mode */
DWORD vx_lowres_pres_off, vx_lowres_pres_size, vx_lowres_base = 0xFFFFFFFFUL;
DWORD vx_lowres_on, vx_lowres_tw, vx_lowres_th, vx_lowres_tp, vx_lowres_p0, vx_lowres_p1, vx_lowres_gen;
DWORD vx_lowres_gdi_n; /* .900CC: rectangles GDI's drawing put on the screen (FBHDA_access_end) */
int VX_lowres_size(unsigned long w, unsigned long h)
{
	unsigned k;
	for(k = 0; k < sizeof(vx_lowres_set)/sizeof(vx_lowres_set[0]); k++) if(vx_lowres_set[k].w == w && vx_lowres_set[k].h == h) return 1;
	return 0;
}
/* the low-resolution entries rebuilt at the end of the list (any list change calls it): each takes the BIOS mode of the size it is shown
 * at, at the same depth (.900CC; the standard VESA numbers, as the desktop's own entries), its own width, height and pitch (the row
 * rounded up to 16 bytes, DirectDraw's rule) and the shown size in lowres; a size whose BIOS mode is missing at a depth is not offered */
static void vx_lowres_strip(void) /* .900L (R18_900K P01ge B1): the low-resolution entries taken out (the BIOS modes kept in order) */
{
	DWORD i, j = 0;
	for(i = 0; i < vesa_modes_cnt; i++) if(!vesa_modes[i].lowres) {if(i != j) vesa_modes[j] = vesa_modes[i]; j++;}
	vesa_modes_cnt = j;
}
static void vx_lowres_rebuild(void)
{
	DWORD i, b, k;
	vx_lowres_strip();
	for(k = 0; k < sizeof(vx_lowres_set)/sizeof(vx_lowres_set[0]); k++)
		for(b = 8; b <= 32; b *= 2)
		{
			const DWORD by = b / 8, pitch = ((DWORD)vx_lowres_set[k].w * by + 15UL) & ~15UL, fw = vx_lowres_set[k].mw, fh = vx_lowres_set[k].mh;
			const unsigned short sid = fw == 640 ? (b == 8 ? 0x101 : b == 16 ? 0x111 : 0x112) : fw == 800 ? (b == 8 ? 0x103 : b == 16 ? 0x114 : 0x115) : (b == 8 ? 0x105 : b == 16 ? 0x117 : 0x118);
			int d = -1;
			if(b == 24 || !VX_mode_allowed(VX_MODE_OWN, vx_lowres_set[k].w, vx_lowres_set[k].h, b)) continue; /* gate 1 asked for each (R10-418: the four gates agree) */
			for(i = 0; i < vesa_modes_cnt; i++) if(!vesa_modes[i].lowres && vesa_modes[i].width == fw && vesa_modes[i].height == fh && vesa_modes[i].bpp == b && vesa_modes[i].mode_id == sid) {d = (int)i; break;}
			if(d < 0 || vesa_modes_cnt >= 64) continue;
			vesa_modes[vesa_modes_cnt] = vesa_modes[d];
			vesa_modes[vesa_modes_cnt].width = vx_lowres_set[k].w; vesa_modes[vesa_modes_cnt].height = vx_lowres_set[k].h;
			vesa_modes[vesa_modes_cnt].pitch = pitch; memset(vesa_modes[vesa_modes_cnt].freqs, 0, sizeof(vesa_modes[0].freqs));
			vesa_modes[vesa_modes_cnt].lowres = (fw << 16) | fh;
			vesa_modes_cnt++;
		}
	vx_status.mode_count = vesa_modes_cnt;
}
/* .900CC: after the BIOS set the shown size's own mode: the two scan-out buffers in the present block cleared (black: 0 at every depth,
 * palette entry 0 at 8 bits), the shown size kept for the presents; the display start moved to the first buffer once VX_flip_modeset has
 * run (VX_flip_home). 0 when the block cannot hold two buffers of this mode (nothing changed: the set is refused) */
/* .900G (R10-431): the two buffers' bytes for low-resolution entry mode (0: the BIOS's pitch for its shown size unknown), and where they
 * would go: below the boot's reserved top, 4 KB aligned, with 8 MB left and inside the engines' reach (0: no room) */
static DWORD lr_one(DWORD mode, DWORD *tpo)
{
	const DWORD tw = vesa_modes[mode].lowres >> 16, th = vesa_modes[mode].lowres & 0xFFFFUL, by = vesa_modes[mode].bpp / 8;
	DWORD tp = 0, i;
	for(i = 0; i < vesa_modes_cnt; i++) if(!vesa_modes[i].lowres && vesa_modes[i].mode_id == vesa_modes[mode].mode_id) {tp = vesa_modes[i].pitch; break;} /* the BIOS's pitch for the shown size */
	if(!tp || tp < tw * by) return 0;
	if(tpo) *tpo = tp;
	return (tp * th + 0xFFFUL) & ~0xFFFUL;
}
static DWORD lr_place(DWORD one)
{
	DWORD at;
	if(!hda || vx_lowres_base == 0xFFFFFFFFUL || !one || hda->vram_size_virt < vx_lowres_base + 2 * one + 0x00800000UL) return 0;
	at = (hda->vram_size_virt - vx_lowres_base - 2 * one) & ~0xFFFUL;
	if(at + 2 * one > VX_FB_LIMIT) return 0;
	return at;
}
static int VX_lowres_scale(DWORD gw, DWORD gh, DWORD mode)
{
	const DWORD tw = vesa_modes[mode].lowres >> 16, th = vesa_modes[mode].lowres & 0xFFFFUL;
	DWORD tp = 0, one = lr_one(mode, &tp), at = lr_place(one);
	if(!one || !at) {vx_lowres_fail++; return 0;}
	hda->overlays_size = hda->vram_size_virt - at; vx_lowres_pres_off = at; vx_lowres_pres_size = 2 * one; /* .900G (R10-431): reserved for this mode only */
	vx_lowres_tw = tw; vx_lowres_th = th; vx_lowres_tp = tp;
	vx_lowres_p0 = vx_lowres_pres_off; vx_lowres_p1 = vx_lowres_pres_off + one;
	memset((BYTE *)hda->vram_pm32 + vx_lowres_p0, 0, 2 * one);
	vx_scan_mul = gh; vx_scan_den = th;
	vx_lowres_on = 1; vx_lowres_gen++; vx_lowres_n++; vx_lowres_was = 1;
	vx_timing_fixed = 0; vx_timing_hz = 0; /* the BIOS's own timing and rate */
	dbg_printf("lowres %dx%d shown at %dx%d, buffers %lx %lx\n", gw, gh, tw, th, vx_lowres_p0, vx_lowres_p1);
	return 1;
}
/* .900CC: the nearest-pixel enlargement of the game's surface at src (the mode's width, height and pitch) into the scan-out buffer at
 * dst, only the target rows and columns that show source rectangle [l, r) x [t, b): each source row read once into a line, widened into
 * a second line, written to every target row it falls on (the frame buffer is read once, slowly, written fast). The same pixel as the
 * HAL's 3D stretch of the whole frame takes (vx_d3d_hal.c VX_D3D_stretch_n: target n shows source floor((2n + 1) x g / (2 x t)); none of
 * these ratios needs its tie push), so a rectangle meets the frame drawn around it exactly */
static BYTE lr_src[4096], lr_dst[4096]; static WORD lr_col[1024]; /* the source column of each target column of the rectangle */
static DWORD lr_map(DWORD n, DWORD g, DWORD t) {return ((2UL * n + 1UL) * g) / (2UL * t);}
static DWORD lr_first(DWORD v, DWORD g, DWORD t) /* the first target index whose source index is >= v (t when none) */
{
	DWORD n = v * t / g;
	while(n > 0 && lr_map(n - 1, g, t) >= v) n--;
	while(n < t && lr_map(n, g, t) < v) n++;
	return n;
}
/* .900L (S236, R18_900K P01 S1-S3, P01ge S1, P02ge S1-S2; fixed on .900M: T900L's VXLOWRES step h +23.5% to +28.7% a present at 8 bits,
 * the same at 16 and 32, the shown picture right in all 15 modes): a row's pixels doubled
 * by depth when the shown width is twice the game's (every scaled mode but 640x400, which is 1:1 across and copied as read): lr_col's
 * table and a lookup a pixel gone; lr_map(n) = ((2n + 1) g) / (2t) is n >> 1 there and n at 1:1. The rows by a remainder carried from
 * row to row (one divide a rectangle, not one a row): the same source row as lr_map's, for every ratio */
static void lr_double(DWORD by, DWORD odd, DWORD n)
{
	DWORD x = 0, s = 0;
	if(by == 1) {BYTE *d = lr_dst; const BYTE *p = lr_src; if(odd) {d[0] = p[0]; x = 1; s = 1;} for(; x + 1 < n; x += 2, s++) {const BYTE v = p[s]; d[x] = v; d[x + 1] = v;} if(x < n) d[x] = p[s];}
	else if(by == 2) {WORD *d = (WORD *)lr_dst; const WORD *p = (const WORD *)lr_src; if(odd) {d[0] = p[0]; x = 1; s = 1;} for(; x + 1 < n; x += 2, s++) {const WORD v = p[s]; d[x] = v; d[x + 1] = v;} if(x < n) d[x] = p[s];}
	else {DWORD *d = (DWORD *)lr_dst; const DWORD *p = (const DWORD *)lr_src; if(odd) {d[0] = p[0]; x = 1; s = 1;} for(; x + 1 < n; x += 2, s++) {const DWORD v = p[s]; d[x] = v; d[x + 1] = v;} if(x < n) d[x] = p[s];}
}
/* .900L (R18_900K P02 B4): 1 when drawn (or nothing to draw: an empty rectangle), 0 when refused (the state, the sizes or an offset) */
int VX_lowres_present_cpu(DWORD src, DWORD dst, LONG l, LONG t, LONG r, LONG b)
{
	const DWORD gw = hda->width, gh = hda->height, gp = hda->pitch, by = hda->bpp / 8, tw = vx_lowres_tw, th = vx_lowres_th, tp = vx_lowres_tp;
	DWORD x0, x1, y0, y1, y, x, last = 0xFFFFFFFFUL, sx0, sx1;
	BYTE *fb = (BYTE *)hda->vram_pm32;
	if(!vx_lowres_on || !fb || !gw || !gh || !tw || !th || tw > 1024 || (by != 1 && by != 2 && by != 4) || tw * by > sizeof(lr_dst) || gw * by > sizeof(lr_src)) return 0;
	if(l < 0) l = 0; if(t < 0) t = 0; if(r > (LONG)gw) r = (LONG)gw; if(b > (LONG)gh) b = (LONG)gh;
	if(l >= r || t >= b) return 1;
	if(src > hda->vram_size || gp * gh > hda->vram_size - src || dst > hda->vram_size || tp * th > hda->vram_size - dst) return 0;
	x0 = lr_first((DWORD)l, gw, tw); x1 = lr_first((DWORD)r, gw, tw);
	y0 = lr_first((DWORD)t, gh, th); y1 = lr_first((DWORD)b, gh, th);
	if(x0 >= x1 || y0 >= y1) return 1;
	sx0 = lr_map(x0, gw, tw); sx1 = lr_map(x1 - 1, gw, tw) + 1;
	{const int h2 = tw == 2UL * gw, h1 = tw == gw; /* .900L (S236) */
	 const DWORD n = x1 - x0, d2 = 2UL * th, s2 = 2UL * gh, num = (2UL * y0 + 1UL) * gh; DWORD q = num / d2, rm = num % d2;
	 if(!h1 && !h2) for(x = x0; x < x1; x++) lr_col[x - x0] = (WORD)(lr_map(x, gw, tw) - sx0);
	 for(y = y0; y < y1; y++)
	 {
		DWORD sy = q;
		rm += s2; while(rm >= d2) {rm -= d2; q++;}
		if(sy != last)
		{
			memcpy(lr_src, fb + src + sy * gp + sx0 * by, (sx1 - sx0) * by);
			if(h2) lr_double(by, x0 & 1UL, n);
			else if(h1) ;
			else if(by == 1) for(x = 0; x < n; x++) lr_dst[x] = lr_src[lr_col[x]];
			else if(by == 2) for(x = 0; x < n; x++) ((WORD *)lr_dst)[x] = ((WORD *)lr_src)[lr_col[x]];
			else for(x = 0; x < n; x++) ((DWORD *)lr_dst)[x] = ((DWORD *)lr_src)[lr_col[x]];
			last = sy;
		}
		memcpy(fb + dst + y * tp + x0 * by, h1 ? lr_src : lr_dst, n * by);
	 }}
	return 1;
}
/* .900CC: the game's primary (the rectangle) onto the scan-out buffer shown now, after the engines' work in flight (a 2D request queued, a
 * 3D draw) is done; under the engine lock (re-entered by its holder; never called with the frame-buffer lock held) */
int VX_lowres_present_shown(LONG l, LONG t, LONG r, LONG b)
{
	extern DWORD VX_flip_display(void); extern void VX2D_sync(void); extern void vx_lock(void); extern void vx_unlock(void);
	DWORD d; int done = 0;
	if(!vx_lowres_on || !hda || vx_setmode_busy) return 0; /* .900L (R18_900K P01ge B2, P02ge B1): not during a mode set (the .888 fence, R10-267b) */
	d = VX_flip_display(); if(d != vx_lowres_p0 && d != vx_lowres_p1) return -1; /* .900L (R18_900K P02 B1): the display elsewhere (a program's own surface): nothing to do now, nothing waited for; the rectangle is kept (FBHDA_access_end) */
	vx_lock();
	if(vx_setmode_busy) {vx_unlock(); return 0;} /* .900L: set while this waited for the lock */
	VX2D_sync();
	if(VX2D_native_fault()) {vx_unlock(); return 0;} /* .900L (R18_900K P01 B8): a hung native owner (its reset failed) may still write video memory: no CPU copy beside it, as cursor_hide; a 2D loss alone was reset (the engine idle) */
	d = VX_flip_display();
	if(vx_lowres_on && (d == vx_lowres_p0 || d == vx_lowres_p1)) done = VX_lowres_present_cpu(hda->surface, d, l, t, r, b); /* .900L (P02 B4): its answer */
	vx_unlock();
	return done;
}
/* .900L (R18_900K P01ge B3, P02 B2, P02ge B7): the mouse's own access end (it may come while the interrupted thread is inside GDI or a 2D
 * request): put on the screen only when the engine lock is free (never this thread's: no nesting into its request), no mode set runs and
 * the 2D engine is idle; else 0 and the rectangle waits for the next end. A software cursor in a scaled mode moved only at the next GDI
 * draw before */
int VX_lowres_present_try(LONG l, LONG t, LONG r, LONG b)
{
	extern DWORD VX_flip_display(void); extern int vx_trylock(void); extern void vx_unlock(void); extern int VX2D_busy(void);
	DWORD d; int done = 0;
	if(!vx_lowres_on || !hda || vx_setmode_busy) return 0;
	d = VX_flip_display(); if(d != vx_lowres_p0 && d != vx_lowres_p1) return -1; /* the display elsewhere: no lock tried */
	if(!vx_trylock()) return 0;
	if(!vx_setmode_busy && !VX2D_busy() && !VX2D_native_fault())
	{
		d = VX_flip_display();
		if(vx_lowres_on && (d == vx_lowres_p0 || d == vx_lowres_p1)) done = VX_lowres_present_cpu(hda->surface, d, l, t, r, b);
		else done = -1;
	}
	vx_unlock();
	return done;
}
static LONG lr_l, lr_t, lr_r, lr_b; static int lr_dirty; /* (below: the scaled mode's dirty rectangle; .900L: declared here for vx_lowres_off) */
/* after a BIOS mode set for any other mode: the scaled state gone (the BIOS's own mode set put the start and the pitch back) */
static void vx_lowres_off(void)
{
	vx_scan_mul = 1; vx_scan_den = 1;
	vx_lowres_on = 0;
	lr_dirty = 0; lr_l = lr_t = lr_r = lr_b = 0; /* .900L (R18_900K P01ge B4): the old mode's rectangle does not carry into the next scaled mode */
	if(vx_lowres_pres_off && hda && vx_lowres_base != 0xFFFFFFFFUL) hda->overlays_size = vx_lowres_base; /* .900G (R10-431): the buffers given back */
	vx_lowres_pres_off = 0; vx_lowres_pres_size = 0;
	if(!vx_lowres_was) return;
	vx_lowres_was = 0;
}

DWORD vx_timing_rejects; /* .885 (R10-201): sizes refused because the driver could not time them (VXPROBE o[...], VXTIME) */
BOOL VESA_setmode_phy(DWORD w, DWORD h, DWORD bpp, DWORD rr_min, DWORD rr_max)
{
	DWORD mode = 0;
	DWORD freq;
	CRS_32 regs;
	vesa_crtc_info_t *crtc_info = NULL;

	vx_status.set_attempts++;
	dd_own_clear(0, 256); /* .900L (P02 B7): a mode set: DirectDraw's DAC colours are gone */
 mode = VESA_modechoice(w, h, bpp);
 if(mode >= vesa_modes_cnt) { vx_status.failure=VX_MODE_REJECTED; return FALSE; }
		
	freq = VESA_freqchoice(mode, rr_min, rr_max);
	if(pr_take(4) && !freq) freq = 60; /* v10.338 (VXPROBE bios, review #172): the timing block at a mode up to 1024x768 too, once */
	if(pr_set[0]) {DWORD k; for(k = 0; k < 12; k++) pr_hist[pr_hist_n & 7][k] = pr_set[1 + k]; pr_hist_n++;} /* v10.339: the set before */
	pr_set[0]++; pr_set[1] = w; pr_set[2] = h; pr_set[3] = bpp; pr_set[4] = rr_min; pr_set[5] = rr_max; pr_set[6] = freq; /* v10.333 */
	prev_freq = vesa_set_freq; /* .885 (R10-201): the rate of the mode before, to put it back */
	vesa_set_freq = freq; /* .577: the rate asked for with this mode (0 = the BIOS's own), for DirectDraw's monitor frequency (VX_flip_hz) */
	pr_set[7] = pr_set[8] = 0xFFFFFFFFUL; pr_set[9] = 0; pr_set[10] = 0; pr_set[11] = pr_set[12] = 0;
	
	if(freq != 0)
	{
		crtc_info = (vesa_crtc_info_t*)((char*)vesa_buf + CRTC_OFFSET);
		gtf_calc(vesa_modes[mode].width, vesa_modes[mode].height, freq, crtc_info);
	}

	load_client_state(&regs);

	// set mode
	regs.Client_EAX = VESA_CMD_MODE_SET;
	regs.Client_EBX = vesa_modes[mode].mode_id | VESA_SETMODE_LFB;
	if(crtc_info)
	{
		/* .713 (review): the timing block (bit 11, ES:DI) only through vesa_bios_V86, the one path that hands the BIOS ES: vesa_bios
		 * (Exec_VxD_Int) passes the general registers alone, so with bit 11 the BIOS read its block at whatever ES the VM had. Through
		 * vesa_bios a plain mode set (no bit 11): the BIOS's own timing, which it kept with the block too (v10.44), and the driver then
		 * programs its own timing above 1024x768 (VX_fix_timing) as before. */
		if(pr_take(2)) {
			regs.Client_EBX |= VESA_SETMODE_CRTC; /* without bit 11 the BIOS ignores the timing block */
			regs.Client_ES  = V86_SEG(vesa_buf_v86+CRTC_OFFSET);
			regs.Client_EDI = V86_OFF(vesa_buf_v86+CRTC_OFFSET);
			pr_set[9] = 1; vesa_bios_V86(&regs); /* v10.333 (VXPROBE refresh, review #172) */
		} else {regs.Client_ES = 0; regs.Client_EDI = 0; vesa_bios(&regs);}
		pr_set[7] = regs.Client_EAX & 0xFFFF;
		if(!VESA_SUCC(regs))
		{
			/* fail to set mode, try with default frequency */
			load_client_state(&regs);
			regs.Client_EAX = VESA_CMD_MODE_SET;
			regs.Client_EBX = vesa_modes[mode].mode_id | VESA_SETMODE_LFB;
			regs.Client_ES = 0;
			regs.Client_EDI = 0;
			dbg_printf("freq=%d failed, try default\n", freq);
			vesa_bios(&regs);
			pr_set[8] = regs.Client_EAX & 0xFFFF;
		}
	}
	else
	{
		regs.Client_ES = 0;
		regs.Client_EDI = 0;
		vesa_bios(&regs);
	}
	
	vx_status.last_bios_ax=regs.Client_EAX & 0xFFFF;
 if(VESA_SUCC(regs))
 {

		VESA_HIRES_enable();
		vx_timing_fixed = 0; vx_timing_hz = 0; /* v10.330 (review #108): this mode's result, not the mode before's */
		if(vesa_modes[mode].lowres) /* .900B (R10-418); .900CC: the BIOS's mode of the shown size is up as for a desktop: the two scan-out buffers made */
		{
			vx_lowres_off();
			if((vesa_modes[mode].lowres >> 16) == 640 && (vesa_modes[mode].lowres & 0xFFFFUL) == 480) VX_640_sync(); /* the desktop's 640x480 syncs (.763B) */
			if(!VX_lowres_scale(w, h, mode)) vx_timing_fixed = 2;
		}
		else
		{
			vx_lowres_off();
			if(vx_custom_timing && (w > 1024 || h > 768 || (vx_timing_test() && w >= 640 && h >= 480))) VX_fix_timing(w, h, bpp);
		}
		/* .885 (CRITIQUE_884 R10-201): a size the BIOS times as 1024x768 that the driver could not time itself (vx_timing_fixed 2: no PLL
		 * within 2%, or an impossible total) is refused as a BIOS refusal is: the mode before is set again and Windows keeps it, rather than a
		 * reported success with a cropped picture. Sizes the BIOS times right (up to 1024x768) keep the BIOS's timing as before */
		if(vx_timing_fixed == 2 && (w > 1024 || h > 768 || vesa_modes[mode].lowres) && !vx_restoring && hda->width && hda->height && hda->bpp) /* .900B (R10-418): a low-resolution mode with no dot clock too (never with today's tables) */
		{
			const DWORD pw = hda->width, ph = hda->height, pb = hda->bpp, pf = prev_freq;
			pr_set[10] = 2; /* .900B (VXDEPTH v1.3): before the restore, so the history (VX_probe 4) keeps it with this set (written after, it marked the restore's) */
			vx_timing_rejects++; vx_restoring = 1;
			{const BOOL back = VESA_setmode_phy(pw, ph, pb, pf, pf);
			vx_restoring = 0; prev_freq = pf; /* .900L (P02ge B3): the recursive set overwrote it with this refused mode's rate */
			/* (review of .885 #3) put back whole: no failure state (desktop_x / desktop_cpu stay true) and FB_VX_MODE_KEPT tells the DRV not to
			 * turn the driver's desktop off for this refusal; a restore that failed is a failure as before */
			if(back) {hda->flags |= FB_VX_MODE_KEPT; pr_set[10] = 3;} else vx_status.failure = VX_MODE_REJECTED; /* .900B: pr_set[10] 3, the restore's own entry: the mode before set again after a refusal (VXPROBE reads it as the refusal) */
			if(back && pb == 8) {unsigned k; for(k = 0; k < 256; k++) FBHDA_palette_set((unsigned char)k, wram->palette[k].dw & 0x00FFFFFFUL);} /* .894 (CRITIQUE_R16C_890 R10-364): the 8-bit mode set again loaded the BIOS's DAC, and the DRV (FB_VX_MODE_KEPT) does not realize its palette again: the shadow written back */}
			dbg_printf("timing for %d %d failed: the mode before put back\n", w, h);
			return FALSE;
		}
		if(w == 640 && h == 480) VX_640_sync(); /* .763B */
		/* .900L (R18_900K P01 B7): the rate the monitor gets, not the one asked for: the driver's own timing's rate; the asked rate only when
		 * the BIOS took the timing block (bit 11, through vesa_bios_V86, the first set not refused); else the BIOS's own (0: VX_flip_hz
		 * measures the blank) */
		if(vx_timing_fixed == 1 && vx_timing_hz) vesa_set_freq = vx_timing_hz;
		else if(!(crtc_info && pr_set[9] == 1 && pr_set[8] == 0xFFFFFFFFUL)) vesa_set_freq = 0;
		pr_set[10] = 1; pr_set[11] = vx_timing_fixed; pr_set[12] = vx_timing_hz; /* v10.333 */
		vx_status.set_successes++;
		vx_status.failure=VX_OK;
		dbg_printf("SET success: %d %d %d\n", w, h, bpp);
		hda->width  = w;
		hda->height = h;
		hda->bpp    = bpp;
		hda->pitch  = vesa_modes[mode].pitch; /* the BIOS scan-out pitch (.883: the only path) */
		CUR_SET(FALSE); /* the mode set cleared the screen */
		cursor_hw_off(); /* v10.105: the mode set may have cleared the hardware cursor registers */
		hda->stride = h * hda->pitch;
		VX2D_gamma_load(NULL); /* v10.123: the gamma table again (the mode set reset CR33 and the DAC), or the bit cleared at 8 bpp */
		hda->surface = 0;
		
		video_pitch  = vesa_modes[mode].pitch;

		/* set DAC to 8BIT if supported */
		if(bpp <= 8)
		{
			if((vesa_caps & VESA_CAP_DAC8BIT) != 0)
			{
				/* set DAC to 8 bpp */
				regs.Client_EAX = VESA_CMD_PALETTE_FORMAT;
				regs.Client_EBX = VESA_DAC_SETFORMAT | VESA_DAC_SET_8BIT;
				vesa_bios(&regs);
				if(VESA_SUCC(regs))
				{
					vesa_pal_bits = (regs.Client_EBX >> 8) & 0xFF;
				}
				else
				{
					vesa_pal_bits = 6;
				}
			}
			else
			{
				vesa_pal_bits = 6;
			}
		}
		/* .728: one buffer: the hardware double / triple buffering here needed the protected-mode BIOS entry, never loaded (outside review #9) */

		hda->system_surface = 0;
		hda->surface        = 0;
		/* the scan-out VESA_native_span reports (.883 review A3: the rest of the shadow copy's blit description deleted) */
		scan_lin    = (DWORD)hda->vram_phylin;
		scan_h      = vesa_modes[mode].height;
		scan_pitch  = vesa_modes[mode].pitch;

		act_mode = mode;
  vx_status.stage=6;
  VX_flip_modeset(); /* v10.63: commit display start 0 through CR34 after every mode set */
  {extern void VX_flip_home(DWORD off); if(vesa_modes[mode].lowres && vx_lowres_on) VX_flip_home(vx_lowres_p0);} /* .900CC: the display on the first scan-out buffer */
  vx_status.active_mode=vesa_modes[mode].mode_id;
  vx_status.width=w; vx_status.height=h; vx_status.bpp=bpp;
  vx_status.shadow_pitch=hda->pitch; vx_status.video_pitch=video_pitch;


		dbg_printf("mode set, mode_id=%d, i=%d, pitch=%d\n", vesa_modes[mode].mode_id, mode, hda->pitch);
		return TRUE;
	}
	else
	{
		vx_status.failure=VX_BIOS_MODE_FAILED;
		vesa_set_freq = prev_freq; /* .894 (R10-365b): the failed mode's rate not kept (VX_flip_hz reported it) */
		dbg_printf("vbios fail: eax=0x%lX\n", regs.Client_EAX);
	}

	dbg_printf("fail to set %ld %ld %ld\n", w, h, bpp);
	return FALSE;
}

extern unsigned long vx_mtrr_called, vx_mtrr_ver, vx_mtrr_status, vx_mtrr_base, vx_mtrr_size, vx_mtrr_conf;
static void mtrr_setup()
{
	if(conf_mtrr && !mttr_was_set)
	{
		if(vram_phy > 1*1024*1024)
		{
			vx_mtrr_ver = MTRR_GetVersion(); vx_mtrr_conf = conf_mtrr;
			if(vx_mtrr_ver)
			{
				dbg_printf("MTRR supported\n");
				dbg_printf("MTRR_SetPhysicalCacheTypeRange(%lX, 0, %ld, %ld)\n", vram_phy, hda->vram_size, MTRR_FRAMEBUFFERCACHED);
				vx_mtrr_status = MTRR_SetPhysicalCacheTypeRange(vram_phy, 0, hda->vram_size, MTRR_FRAMEBUFFERCACHED); /* v10.68: keep the answer for VX2MEM */
				vx_mtrr_called = 1; vx_mtrr_base = vram_phy; vx_mtrr_size = hda->vram_size;
				mttr_was_set = (vx_mtrr_status == 0); /* v10.139 (review F16): only a successful setup stops the retries at later mode sets */
			}
			else
			{
				dbg_printf("MTRR unsupported\n");
			}
		}
	}
}


BOOL VESA_setmode(DWORD w, DWORD h, DWORD bpp, DWORD rr_min, DWORD rr_max)
{
	BOOL valid,lk;
	if(hda) hda->flags &= ~FB_VX_MODE_KEPT; /* .900A (R10-384): this set's own answer (a caller in the VxD did not clear it) */
	/* .894 (CRITIQUE_R16C_890 R10-363): a size or depth no mode matches refused before anything is stopped or hidden (a program's mode probe left
	 * the pointer gone until the next move and a playing overlay blank: cursor_hw_off hides both) */
	if(VESA_modechoice(w, h, bpp) >= vesa_modes_cnt) {vx_status.set_attempts++; vx_status.failure = VX_MODE_REJECTED; return FALSE;}
	/* .888 (CRITIQUE_R14D_886 R10-267b): busy first: a 2D request or a 3D packet that starts after this is refused (their entry points test it,
	 * the 3D ones under the engine's lock), so the 3D test, the ring stop and the 2D sync below drain everything that started before it */
	sm_busy(1);
	{extern volatile uint32_t vx3dn_rt_why;extern void vx_lock(void);extern void vx_unlock(void);int b3;vx_lock();vx3dn_rt_why=6;b3=VX3DN_busy();vx_unlock();if(b3){sm_busy(-1);return FALSE;}} /* .900L (R18_900K M03 B11): the retire under the engine lock (a submit that began before the fence and still held the lock retired its group at the same time here: fx_inflight and the ring's state changed by two threads); the flip's and 3D's calls hold it already */ /* preserve v10.88 2D-only recovery; fence the native 3D owner */
	{extern void VX3DN_ring_stop(void);VX3DN_ring_stop();} /* v10.391: a parked ring stopped */
	
	VX2D_sync(); /* v10.139 (review F01): finish a pending asynchronous blit while the old mode is still valid */
	lk = FBHDA_lock();
	cursor_hw_off(); /* .888 (R10-267a): the hide count bumped before the BIOS call: a fast move that passed the busy test just before writes nothing (its gen test, R10-253c) */
	valid = VESA_setmode_phy(w, h, bpp, rr_min, rr_max);
	/* v10.330 (review #98, #64): the clear and the cursor's reset inside the mode set's exclusion; a cursor drawn between the release and
	 * the clear (another thread waiting on the semaphore) was cleared away while it counted as drawn */
	if(valid || (hda->flags & FB_VX_MODE_KEPT)) /* .900A (R10-384): the mode before set again whole is set up as a success's (the BIOS cleared it) */
	{
		mtrr_setup();
		VESA_clear();
		mouse_invalidate();
	}
	sm_busy(-1); /* .894 (CRITIQUE_R16C_890 R10-365a): after the MTRR, the clear and the cursor's reset (as the comment above says), before the release */
	FBHDA_release(lk);
	if(valid) {extern void VX_flip_prime(void); VX_flip_prime();} /* the engine used once and the display start written again (vx855_flip.c) */
	return valid;
}

/* .888 (CRITIQUE_R15A_887 S128, live A/B S128): a palette range in one call (SetRAMDAC made one VxD call a colour: 256 for a full
 * palette, every frame of an 8-bit game's palette animation); each colour as FBHDA_palette_set writes it, the RGBQUAD read as a word
 * (blue, green, red, reserved: & 0x00FFFFFF is the DRV's red << 16 | green << 8 | blue) */
BOOL FBHDA_palette_range(unsigned start, unsigned count, VOID FBPTR rgbq)
{
	const DWORD *q = (const DWORD *)rgbq;
	if(start >= 256 || !count || count > 256 - start) return FALSE; /* (OP_FBHDA_PALETTE_RANGE checked it already) */
	{
		/* .894 (CRITIQUE_R16C_890 S156; .899 fixed on, T897 -25% to -28% a full-palette change on all three boards): the shadow for the whole range first (the caller's memory read with interrupts on), then the
		 * DAC from the shadow: its index written once a chunk and the colours streamed (the DAC steps its index), the depth tested once, not a
		 * call, an interrupt-off span and an index write a colour. 64 colours a span keeps the interrupt-off time near one colour's old cost
		 * times 64 at most. The same bytes reach the DAC in the same order; the NONVGA (BIOS) path stays a colour at a time */
		unsigned i;
		for(i = 0; i < count; i++) wram->palette[start + i].dw = q[i] & 0x00FFFFFFUL;
		if(cur_pal_used && hda->bpp == 8) {extern volatile unsigned long vx_cursor_gen; vx_cursor_gen++; cur_pal_used = FALSE;}
		if(hda->bpp != 8 || vga_mode) return TRUE;
		dd_own_clear(start, count); /* .900L (P02 B7): these entries the DAC now takes from the shadow */
		if(vesa_caps & VESA_CAP_NONVGA) {BOOL ok = TRUE; for(i = 0; i < count; i++) if(!palette_set_x((unsigned char)(start + i), wram->palette[start + i].dw)) ok = FALSE; return ok;} /* .900L (P02 B8): a BIOS refusal reported */
		for(i = 0; i < count; )
		{
			const unsigned n = count - i < 64 ? count - i : 64;
			const DWORD *p = &wram->palette[start + i].dw;
			unsigned k;
			unsigned long fl = vt_irq_save();
			outp(VGA_DAC_W_INDEX, start + i);
			if(vesa_pal_bits == 8)
				for(k = 0; k < n; k++) {const DWORD c = p[k]; outp(VGA_DAC_DATA, (c >> 16) & 0xFF); outp(VGA_DAC_DATA, (c >> 8) & 0xFF); outp(VGA_DAC_DATA, c & 0xFF);}
			else
				for(k = 0; k < n; k++) {const DWORD c = p[k]; outp(VGA_DAC_DATA, (c >> 18) & 0x3F); outp(VGA_DAC_DATA, (c >> 10) & 0x3F); outp(VGA_DAC_DATA, (c >> 2) & 0x3F);}
			vt_irq_restore(fl);
			i += n;
		}
		return TRUE;
	}
}

/* .900L (R18_900K P02 B8): palette_set_x answers whether the colour reached the DAC (the BIOS's 4F09 status on the non-VGA path; a mode
 * whose DAC this does not write: TRUE, the shadow took it) */
static BOOL palette_set_x(unsigned char index, DWORD rgb);
void FBHDA_palette_set(unsigned char index, DWORD rgb) {(void)palette_set_x(index, rgb);}
static BOOL palette_set_x(unsigned char index, DWORD rgb)
{
	wram->palette[index].dw = rgb; /* v10.71: the shadow keeps the GDI palette whatever the mode (DirectDraw restores from it) */
	if(cur_pal_used && hda->bpp == 8) {extern volatile unsigned long vx_cursor_gen; vx_cursor_gen++; cur_pal_used = FALSE;} /* v10.262: the hardware cursor's colours came from the palette: made again at the next show */
	if(hda->bpp != 8)
	{
		return TRUE;
	}
	if(vga_mode) return TRUE; /* v10.330 (review #197): a DOS box or text mode owns the DAC; the shadow above still takes the colour */
	dd_own_clear(index, 1); /* .900L (P02 B7): the DAC takes the shadow's colour again */
	if((vesa_caps & VESA_CAP_NONVGA) == 0)
	{
		/* if mode is VGA compatible, we can use VGA regitry */
		unsigned long fl = vt_irq_save(); /* .765 (audit VXD-H6): the index and its three data writes as one (VX_dac and the gamma load write the DAC too) */
		outp(VGA_DAC_W_INDEX, index);    /* Set starting index. */
		if(vesa_pal_bits == 8)
		{
			outp(VGA_DAC_DATA,   (rgb >> 16) & 0xFF);
			outp(VGA_DAC_DATA,   (rgb >>  8) & 0xFF);
			outp(VGA_DAC_DATA,    rgb        & 0xFF);
		}
		else
		{
			outp(VGA_DAC_DATA,   (rgb >> 18) & 0x3F);
			outp(VGA_DAC_DATA,   (rgb >> 10) & 0x3F);
			outp(VGA_DAC_DATA,   (rgb >>  2) & 0x3F);
		}
		vt_irq_restore(fl);
	}
	else
	{
		CRS_32 regs;
		DWORD v86_ptr = vesa_buf_v86+PAL_OFFSET+4*index;

		if(vesa_pal_bits == 8)
		{
			vesa_pal[index].Red     = (rgb >> 16) & 0xFF;
			vesa_pal[index].Green   = (rgb >>  8) & 0xFF;
			vesa_pal[index].Blue    =  rgb        & 0xFF;
		}
		else
		{
			vesa_pal[index].Red     = (rgb >> 18) & 0x3F;
			vesa_pal[index].Green   = (rgb >> 10) & 0x3F;
			vesa_pal[index].Blue    = (rgb >>  2) & 0x3F;
		}

		load_client_state(&regs);
		regs.Client_EAX = VESA_CMD_PALETTE_DATA;
		regs.Client_EBX = VESA_RAMDAC_DATA_SET;
		regs.Client_ECX = 1;
		regs.Client_EDX = index;
		regs.Client_ES  = V86_SEG(v86_ptr);
		regs.Client_EDI = V86_OFF(v86_ptr);
		//regs.Client_EDI = ((DWORD)vesa_buf)+PAL_OFFSET+4*index;
		
		vesa_bios_V86(&regs);
		return VESA_SUCC(regs) ? TRUE : FALSE; /* .900L (P02 B8): AX = 004F */
	}
	return TRUE;
}


/* ---- direct VRAM software cursor: AND/XOR masks composited into the screen, saved pixels restored on hide ---- */
static BYTE cur_save[CURSOR_DMAX*CURSOR_DMAX*4];
static LONG cur_sx, cur_sy, cur_ex, cur_ey; /* screen rectangle covered while drawn */

static DWORD dpx_bytes(void)
{
	switch(hda->bpp) {case 32: return 4; case 24: return 3; case 16: case 15: return 2; case 8: return 1;}
	return 0;
}

static DWORD dpx_read(BYTE *p)
{
	DWORD v;
	switch(hda->bpp)
	{
		case 8: return *p; /* v10.71: palette index; the cursor masks hold indices in the direct path */
		case 32: return *(DWORD*)p;
		case 24: return ((DWORD)p[2] << 16) | ((DWORD)p[1] << 8) | p[0];
		case 16: v = *(WORD*)p; return ((v & 0xF800) << 8) | ((v & 0x07E0) << 5) | ((v & 0x001F) << 3);
		case 15: v = *(WORD*)p; return ((v & 0x7C00) << 9) | ((v & 0x03E0) << 6) | ((v & 0x001F) << 3);
	}
	return 0;
}

static void dpx_write(BYTE *p, DWORD px)
{
	switch(hda->bpp)
	{
		case 8: *p = (BYTE)px; break;
		case 32: *(DWORD*)p = px; break;
		case 24: p[0] = (BYTE)px; p[1] = (BYTE)(px >> 8); p[2] = (BYTE)(px >> 16); break;
		case 16: *(WORD*)p = (WORD)(((px & 0xF80000) >> 8) | ((px & 0xFC00) >> 5) | ((px & 0xF8) >> 3)); break;
		case 15: *(WORD*)p = (WORD)(((px & 0xF80000) >> 9) | ((px & 0xF800) >> 6) | ((px & 0xF8) >> 3)); break;
	}
}

static void lr_mark(LONG l, LONG t, LONG r, LONG b);
static void cursor_hide(void)
{
	DWORD b, y, rowbytes;
	BYTE *base;
	if(cur_hw) return; /* v10.105 */
	if(VX2D_native_fault()) return; /* The hung native owner may still access VRAM; retain v10.140's restore for ordinary 2D loss. */
	if(!cur_drawn) return; /* v10.140: the restore is a plain copy (no hda_sem, no engine), so it runs even while the engine is lost; skipping it left the sprite burned in and pasted a stale save after recovery. Only cursor_show refuses while lost. */
	b = dpx_bytes();
	if(!b || !hda->vram_pm32) {CUR_SET(FALSE); return;}
	base = (BYTE*)hda->vram_pm32 + hda->surface;
	rowbytes = (DWORD)(cur_ex - cur_sx) * b;
	for(y = 0; y < (DWORD)(cur_ey - cur_sy); y++)
		memcpy(base + (DWORD)(cur_sy + (LONG)y) * hda->pitch + (DWORD)cur_sx * b, cur_save + y * rowbytes, rowbytes);
	lr_mark(cur_sx, cur_sy, cur_ex, cur_ey); /* .900L (R18_900K P01ge B3): a scaled mode shows the background put back too */
	CUR_SET(FALSE); /* .890 (CRITIQUE_R15D_888 R10-316): published as gone only after its background is back (rem4 bit 1 clear lets GDIFAST and
	                 * CPULINE draw straight into the screen: one between the clear and the copy had its drawing pasted over by the old background) */
}

/* v10.262: the hardware cursor on the 8bpp desktop. The expanded XOR mask holds palette indices there (colour cursors, BitsPixel 8;
 * vxd_mouse_conv.h) or FFFFFFFF/0 (monochrome ones, BitsPixel 1): the cursor units take colours, so each index goes through the GDI
 * palette (wram->palette, what FBHDA_palette_set keeps). A shape that used the palette is made again after a palette change
 * (cur_pal_used: FBHDA_palette_set moves vx_cursor_gen on). */
static DWORD cur_x8[CURSOR_DMAX * CURSOR_DMAX];
extern DWORD vx_cursor_bits; /* v10.330: the shape's XOR bits a pixel (vxd_mouse.c) */
static const uint32_t *cursor_xor_colours(void)
{
	DWORD i, v;
	if(hda->bpp != 8) return (const uint32_t *)wram->cursor.xormask;
	cur_pal_used = FALSE;
	for(i = 0; i < CURSOR_DMAX * CURSOR_DMAX; i++)
	{
		v = wram->cursor.xormask[i];
		/* v10.330 (review #173): an opaque pixel (AND 0) of a colour cursor is a palette index, 0 too (it was taken as black whatever
		 * palette entry 0 held); monochrome shapes keep 0 = black and FFFFFFFF = white */
		if(vx_cursor_bits == 8 && wram->cursor.andmask[i] == 0) {cur_x8[i] = cur_pal(v); cur_pal_used = TRUE; continue;} /* .900L (P02 B7): the DAC's colour */
		if(v == 0xFFFFFFFFUL) cur_x8[i] = 0x00FFFFFFUL; /* monochrome: white / invert */
		else if(v == 0) cur_x8[i] = 0; /* transparent (AND 1) or black (AND 0, index 0: black in the static palette) */
		else {cur_x8[i] = cur_pal(v); cur_pal_used = TRUE;}
	}
	return (const uint32_t *)cur_x8;
}

/* v10.105: 1 when the hardware cursor looks after the cursor (shown, moved, or switched off because it is hidden), 0 when the software cursor has to */
static BOOL cursor_hw_show(void)
{
	if(!vx2d_hwcur) {if(cur_hw) cursor_hw_off(); return FALSE;}
	if(vga_mode || act_mode < 0 || cur_drawn) return FALSE;
	/* v10.252 (review): an engine reset since the cursor was programmed: its unit may have lost its registers while the driver still
	 * thought it shown (the image stuck in place while the pointer moved). Program the shape and the unit again from the kept masks. */
	if(cur_epoch != vx2d_reset_epoch) {cur_epoch = vx2d_reset_epoch; cur_hw_gen = 0xFFFFFFFFUL; if(cur_hw || cur_hw_ok) {VX2D_hwcur_invalidate(); cur_hw = FALSE;}} /* .894 (CRITIQUE_R16C_890 R10-362): the shape tried again after every reset (a set that failed while the engine was lost left cur_hw_ok 0 and the software cursor for good) */
	if(!wram->regs.s.cursor_visible) {if(cur_hw) {VX2D_hwcur_hide(); cur_hw = FALSE;} return FALSE;}
	if(cur_hw_gen != vx_cursor_gen)
	{
		cur_hw_ok = VX2D_hwcur_set((const uint32_t *)wram->cursor.andmask, cursor_xor_colours(), CURSOR_DMAX, wram->regs.s.cursor_w, wram->regs.s.cursor_h, hda->bpp); /* v10.262: colours at 8bpp */
		cur_hw_gen = vx_cursor_gen;
	}
	if(!cur_hw_ok) {if(cur_hw) {VX2D_hwcur_hide(); cur_hw = FALSE;} return FALSE;}
	if(!VX2D_hwcur_move(LR_CX(wram->regs.s.cursor_x), LR_CY(wram->regs.s.cursor_y))) {VX2D_hwcur_hide(); cur_hw = FALSE; cur_hw_gen = 0xFFFFFFFFUL; return FALSE;} /* v10.330 (review #97): the unit switched off before the software cursor takes over (hide does nothing when it is not shown or the engine is fenced) */
	cur_hw = TRUE;
	return TRUE;
}

static void cursor_show(void)
{
	LONG x0, y0, x, y;
	DWORD b, rowbytes;
	BYTE *base;
	if(cur_pend) {cur_pend = FALSE; cur_pub();} /* v10.507: a show that was put off is this one (or no longer wanted) */
	if(cursor_hw_show()) return; /* v10.105 */
	if(VX2D_is_lost() || cur_drawn || vga_mode || act_mode < 0 || !wram->regs.s.cursor_visible) return;
	if(hda && (hda->rem3 & 0xFFFFUL)) {cur_pend = TRUE; cur_defers++; cur_pub(); return;} /* v10.507: the driver is drawing into the screen without the exclusion: shown at its next access */
	b = dpx_bytes();
	if(!b || !hda->vram_pm32 || !hda->pitch) return;
	x0 = wram->regs.s.cursor_x; y0 = wram->regs.s.cursor_y;
	cur_sx = x0 < 0 ? 0 : x0; cur_sy = y0 < 0 ? 0 : y0;
	cur_ex = x0 + wram->regs.s.cursor_w; cur_ey = y0 + wram->regs.s.cursor_h;
	if(wram->regs.s.cursor_w > CURSOR_DMAX) cur_ex = x0 + CURSOR_DMAX;
	if(wram->regs.s.cursor_h > CURSOR_DMAX) cur_ey = y0 + CURSOR_DMAX;
	if(cur_ex > (LONG)hda->width) cur_ex = (LONG)hda->width;
	if(cur_ey > (LONG)hda->height) cur_ey = (LONG)hda->height;
	if(cur_sx >= cur_ex || cur_sy >= cur_ey) return;
	cur_sw_shows++; /* v10.333 (VXPROBE cursor) */
	base = (BYTE*)hda->vram_pm32 + hda->surface;
	rowbytes = (DWORD)(cur_ex - cur_sx) * b;
	for(y = cur_sy; y < cur_ey; y++)
		memcpy(cur_save + (DWORD)(y - cur_sy) * rowbytes, base + (DWORD)y * hda->pitch + (DWORD)cur_sx * b, rowbytes);
	/* v10.142 (review O01): the background comes from the copy just saved (system memory) instead of a second read of video memory; transparent pixels (AND all ones, XOR 0) are not written */
	for(y = cur_sy; y < cur_ey; y++)
		for(x = cur_sx; x < cur_ex; x++)
		{
			DWORD cp = (DWORD)(y - y0) * CURSOR_DMAX + (DWORD)(x - x0);
			DWORD am = wram->cursor.andmask[cp], xm = wram->cursor.xormask[cp], px;
			if(am == 0xFFFFFFFFUL && xm == 0) continue;
			px = dpx_read(cur_save + (DWORD)(y - cur_sy) * rowbytes + (DWORD)(x - cur_sx) * b);
			px &= am;
			px ^= xm;
			dpx_write(base + (DWORD)y * hda->pitch + (DWORD)x * b, px);
		}
	lr_mark(cur_sx, cur_sy, cur_ex, cur_ey); /* .900L (R18_900K P01ge B3): a scaled mode shows the software cursor too */
	CUR_SET(TRUE);
}

/* v10.37: registry EDID_MODES = 0 hides the extra modes again */
/* .894 (CRITIQUE_R16C_890 R10-366): the 1152x864 75 Hz DMT choice deleted (its key went in .816; 1152x864 has the CVT 60 Hz timing only) */
void VESA_configure_timing(DWORD on)
{
	vx_custom_timing = on ? 1 : 0;
	dbg_printf("VX85598 custom timing=%ld\n", vx_custom_timing);
}

void VESA_configure_modes(DWORD extra)
{
	vx_extras_on = extra > 2 ? 1 : extra; /* v10.330 (review #206): 2 (every BIOS mode) kept apart from 1 in the EDID report */
	vx_lowres_strip(); /* .900L (R18_900K P01ge B1, P02ge B9): the low-resolution entries out first (vx_lowres_rebuild puts them back at the end): they counted against the 48 BIOS and sized modes, and fewer held modes came back */
	if(!extra && vx_base_modes && vesa_modes_cnt > vx_base_modes) vesa_modes_cnt = vx_base_modes;
	if(extra == 2)
	{
		/* offer every BIOS mode that passed the layout check, whatever the monitor says */
		DWORD i;
		for(i = 0; i < vx_held_n && vesa_modes_cnt < 48; i++) vesa_modes[vesa_modes_cnt++] = vx_held[i];
		vx_held_n = 0;
	}
	vx_lowres_rebuild(); /* .900B (R10-418) */
	dbg_printf("VX85598 extra modes=%ld total modes=%ld\n", vx_extras_on, vesa_modes_cnt);
}

/* v10.57: without a readable EDID, sizes above 1024x768 are hidden unless registry NOEDIDHIGHRES=1 (EDID_MODES=2 also offers them). */
void VESA_configure_noedid(DWORD high_res_on)
{
	DWORD i, j = 0;
	/* .843 (REVIEW_841K 4b): a monitor that did not answer the first read gets a second (it may have been waking up); found, the sizes it
	 * does not list are hidden instead of every size above 1024x768 */
	int second = 0;
	if(!high_res_on && !vx_edid_ok) { extern void VX_edid_probe(void); VX_edid_probe(); second = vx_edid_ok; }
	if(second) /* (.843, review of .843 #3: every mode, the extras too, and with no base modes) */
	{
		for(i = 0; i < vesa_modes_cnt; i++)
		{
			if((!VX_edid_mode_ok(vesa_modes[i].width, vesa_modes[i].height) || vx_dvi_too_fast(vesa_modes[i].width, vesa_modes[i].height)) && !(vesa_modes[i].width <= 1024 && vesa_modes[i].height <= 768)) continue;
			if(i != j) vesa_modes[j] = vesa_modes[i];
			j++;
		}
		vesa_modes_cnt = j; vx_status.mode_count = vesa_modes_cnt;
		vx_lowres_rebuild(); /* .900B (R10-418): standard monitor timings, kept whatever the EDID lists */
		dbg_printf("VX85598 EDID read at the second try: modes the monitor does not list hidden, total modes=%ld\n", vesa_modes_cnt);
		return;
	}
	if(high_res_on || vx_edid_ok) return;
	for(i = 0; i < vesa_modes_cnt; i++)
	{
		if(vesa_modes[i].width > 1024 || vesa_modes[i].height > 768) continue;
		if(i != j) vesa_modes[j] = vesa_modes[i];
		j++;
	}
	vesa_modes_cnt = j;
	vx_status.mode_count = vesa_modes_cnt;
	vx_lowres_rebuild(); /* .900B (R10-418) */
	dbg_printf("VX85598 no EDID: modes above 1024x768 hidden, total modes=%ld\n", vesa_modes_cnt);
}

/* v10.333: VXPROBE (VX_IOCTL_PROBE, 64 DWORDs out). sub 1: the state report (nothing written); sub 2: the refresh measured on the
 * vertical retrace bit (3DA bit 3) for about half a second (nothing written); sub 3: arm the one-shot switches (in[1], see pr_arm). */
#pragma aux vxp_tsc = 0x0F 0x31 value [eax] modify exact [eax edx];
unsigned long vxp_tsc(void);
void VX_probe(const DWORD *in, DWORD n, DWORD *o)
{
	DWORD i, sub = n ? in[0] : 0;
	memset(o, 0, 64 * 4);
	o[0] = VX_MAGIC; o[1] = sub;
	if(sub == 1)
	{
		for(i = 0; i < 13; i++) o[2 + i] = pr_set[i];
		o[15] = vx_custom_timing; o[16] = vx_timing_fixed; o[17] = vx_timing_hz;
		o[18] = cur_drawn; o[19] = cur_hw; o[20] = cur_hw_ok; o[21] = wram ? wram->regs.s.cursor_visible : 0;
		o[22] = wram ? (DWORD)wram->regs.s.cursor_x : 0; o[23] = wram ? (DWORD)wram->regs.s.cursor_y : 0;
		o[24] = (DWORD)act_mode; o[25] = vga_mode; o[26] = cur_sw_shows; o[27] = vx_cursor_gen; o[28] = vx2d_hwcur;
		o[29] = hda ? hda->width : 0; o[30] = hda ? hda->height : 0; o[31] = hda ? hda->bpp : 0;
		o[32] = vx_edid_ok; o[33] = vx_base_modes; o[34] = vesa_modes_cnt; o[35] = vx_held_n; o[36] = vx_extras_on; o[37] = pr_arm;
		{extern uint32_t vx_dos_clock; o[39] = vx_dos_clock;} /* .673 */
		for(i = 0; i < vesa_modes_cnt && i < 24; i++) o[40 + i] = vesa_modes[i].width | ((DWORD)vesa_modes[i].height << 12) | ((DWORD)vesa_modes[i].bpp << 24);
		o[38] = i;
	}
	else if(sub == 8) /* .900B (R10-418, VXLOWRES): the DirectDraw-only low-resolution modes ([2] count, from [3]: w | h << 12 | bpp << 24, then
	                    * the pitch; .900G: each only when its buffers fit below the reserved top), [48] sets, [49] refusals, [51] / [52] the line scale (mul / den),
	                    * [53] rectangles GDI put on the screen (.900CC) */
	{
		DWORD k = 0;
		for(i = 0; i < vesa_modes_cnt && k < 18; i++) if(vesa_modes[i].lowres && lr_place(lr_one(i, 0))) {o[3 + k * 2] = vesa_modes[i].width | ((DWORD)vesa_modes[i].height << 12) | ((DWORD)vesa_modes[i].bpp << 24); o[4 + k * 2] = vesa_modes[i].pitch; k++;}
		o[2] = k;
		o[48] = vx_lowres_n; o[49] = vx_lowres_fail; o[51] = vx_scan_mul; o[52] = vx_scan_den; o[53] = vx_lowres_gdi_n;
	}
	else if(sub == 9) /* .900CC: the scaled low-resolution mode now up, for the HAL's presents: [2] 1 when on, [3] the shown width | height << 16,
	                    * [4] [5] the two scan-out buffers' offsets, [6] their pitch, [7] the set count (a new set: start from buffer 0 again) */
	{
		o[2] = vx_lowres_on; o[3] = vx_lowres_tw | (vx_lowres_th << 16); o[4] = vx_lowres_p0; o[5] = vx_lowres_p1; o[6] = vx_lowres_tp; o[7] = vx_lowres_gen;
	}
	else if(sub == 10) /* .900CC: the CPU's enlargement for the HAL (8 bits, or a 3D stretch declined): in[1] the source offset, in[2] the scan-out
	                     * buffer (one of the two), in[3..6] the source rectangle l, t, r, b; [2] 1 when drawn */
	{
		o[2] = 0;
		if(n > 6 && vx_lowres_on && !vx_setmode_busy && (in[2] == vx_lowres_p0 || in[2] == vx_lowres_p1)) /* .900L (R18_900K P02ge B1): not during a mode set */
		{
			extern void VX2D_sync(void); extern void vx_lock(void); extern void vx_unlock(void);
			vx_lock();
			if(!vx_setmode_busy) VX2D_sync(); /* the engines' work on the source done first */
			if(!vx_setmode_busy && vx_lowres_on && (in[2] == vx_lowres_p0 || in[2] == vx_lowres_p1)) o[2] = (DWORD)VX_lowres_present_cpu(in[1], in[2], (LONG)in[3], (LONG)in[4], (LONG)in[5], (LONG)in[6]); /* .900L (R18_900K P02 B4): 1 only when drawn */
			vx_unlock();
		}
	}
	else if(sub == 7) /* .680 (VXCLIP's DMA question): a read-only dump of 62 engine registers (BAR1) from in[1], word aligned, at most to 0x1FFC; [2..63] */
	{
		extern uint32_t VX3DN_peek(uint32_t);
		DWORD at = n > 1 ? in[1] & ~3UL : 0xE00UL;
		for(i = 0; i < 62; i++) o[2 + i] = (at <= 0x1FFCUL && i * 4 <= 0x1FFCUL - at) ? VX3DN_peek(at + i * 4) : 0xDEADDEADUL; /* E775 (outside audit, VXD-11): an offset near 4 GB wrapped past the bound */
	}
	else if(sub == 2)
	{
		DWORD ms0 = Get_System_Time(), t0 = vxp_tsc(), ta = 0, tb = 0, edges = 0, last, now, polls = 0;
		last = inp(0x3DA) & 8;
		while((DWORD)(Get_System_Time() - ms0) < 600UL && polls < 400000000UL)
		{
			now = inp(0x3DA) & 8; polls++;
			if(now && !last) {tb = vxp_tsc(); if(!edges) ta = tb; edges++;}
			last = now;
		}
		o[2] = edges; o[3] = tb - ta; o[4] = vxp_tsc() - t0; o[5] = Get_System_Time() - ms0; o[6] = polls;
	}
	else if(sub == 4) /* v10.339: the last mode sets, oldest first: [2] how many sets in all, then up to 5 x 12 DWORDs (pr_set[1..12]), the current last; [63] how many */
	{
		DWORD k, j, n = pr_hist_n < 4 ? pr_hist_n : 4, at = 3;
		o[2] = pr_set[0];
		for(k = 0; k < n; k++) for(j = 0; j < 12; j++) o[at++] = pr_hist[(pr_hist_n - n + k) & 7][j];
		for(j = 0; j < 12; j++) o[at++] = pr_set[1 + j];
		o[63] = n + 1;
	}
	else if(sub == 3)
	{
		pr_arm = n > 1 ? (in[1] & 15) : 0; pr_arm_ms = Get_System_Time(); o[2] = pr_arm; /* .900H: bit 3 (the second set fails) */
	}
	else if(sub == 6) /* .657 (VXREG; .658: 6, 4 is the mode-set history above, which answered instead): the cursor's state: [2] the frame-buffer access count, [3] primary-Lock brackets open (VX2D_access), [4-7]
	                   * their begins done, begins skipped (engine busy), ends done, ends with none open; [8] cur_hw, [9] cur_drawn, [10] cur_hw_ok,
	                   * [11] the shape the hardware has (cur_hw_gen), [12] the current shape (vx_cursor_gen), [13] cur_epoch, [14] the reset epoch,
	                   * [15] cursor_visible, [16] the 2D engine lost, [17] native fault, [18] a software show put off, [19] software shows,
	                   * [20] hardware moves done with another access open, [21] x, [22] y, [23] ACCEL_HWCURSOR (vx2d_hwcur) */
	{
		extern uint32_t vx2d_acc_stat[4]; uint32_t VX2D_acc_open(void); BOOL lk = FBHDA_lock();
		o[2] = (DWORD)fb_lock_cnt; o[3] = VX2D_acc_open(); o[4] = vx2d_acc_stat[0]; o[5] = vx2d_acc_stat[1]; o[6] = vx2d_acc_stat[2]; o[7] = vx2d_acc_stat[3];
		o[8] = cur_hw; o[9] = cur_drawn; o[10] = cur_hw_ok; o[11] = cur_hw_gen; o[12] = vx_cursor_gen; o[13] = cur_epoch; o[14] = vx2d_reset_epoch;
		o[15] = wram ? wram->regs.s.cursor_visible : 0; o[16] = VX2D_is_lost(); o[17] = VX2D_native_fault(); o[18] = cur_pend; o[19] = cur_sw_shows;
		o[20] = cur_hw_held; o[21] = wram ? (DWORD)wram->regs.s.cursor_x : 0; o[22] = wram ? (DWORD)wram->regs.s.cursor_y : 0; o[23] = vx2d_hwcur;
		FBHDA_release(lk);
	}
	else if(sub == 5) /* .583 (VXTIME: the driver's own timing on a device where it is still under test): in[1] 0 / 1 sets the switch for the mode
	                   * sets that follow (anything else only reads); [2] the switch before, [3] now, [4] the last set's result (0 the BIOS's
	                   * timing, 1 the driver's, 2 refused), [5] its rate, [6] SR44 | SR45 << 8 | SR46 << 16 | SR40 << 24 (the primary PLL) */
	{
		unsigned long fl; unsigned char sidx, unlock; DWORD pll; /* .765 (audit VXD-C1): the registers read into pll with interrupts off, the caller's buffer written after */
		o[2] = vx_custom_timing;
		if(n > 1 && in[1] < 2) vx_custom_timing = in[1];
		if(n > 1 && in[1] >= 0x100 && in[1] <= 0x1FF) { DWORD hz = in[1] & 0xFF; vx_timing_test_hz = (hz >= 50 && hz <= 120) ? hz : 0; vx_timing_test_ms = Get_System_Time(); } /* E783 (VXTIME v2.0): 0x100 | Hz: the next mode set at this rate by the GTF formula; 0x100 clears it */
		o[7] = vx_timing_test_hz;
		o[9] = vx_timing_want_khz;
		o[8] = vx_timing_src; {DWORD k; for(k = 0; k < 5; k++) { o[16 + k] = vx_timing_regs[0][k]; o[24 + k] = vx_timing_regs[1][k]; }} /* E784 */
		o[3] = vx_custom_timing; o[4] = vx_timing_fixed; o[5] = vx_timing_hz;
		fl = vt_irq_save(); sidx = inp(0x3C4); unlock = vt_sr_get(0x10); vt_sr_put(0x10, (unsigned char)(unlock | 1));
		pll = (DWORD)vt_sr_get(0x44) | ((DWORD)vt_sr_get(0x45) << 8) | ((DWORD)vt_sr_get(0x46) << 16) | ((DWORD)vt_sr_get(0x40) << 24);
		vt_sr_put(0x10, unlock); outp(0x3C4, sidx); vt_irq_restore(fl); o[6] = pll;
	}
}

void VX_edid_report(DWORD *out, DWORD scan)
{
	DWORD i;
	vx_edid_report *r = (vx_edid_report*)out;
	extern unsigned char vx_edid[128], vx_edid_late[128]; extern int vx_edid_ok, vx_edid_bus, vx_edid_late_ok, vx_edid_late_bus;
	extern void VX_edid_scan(DWORD *o);
	memset(r, 0, sizeof(*r));
	if(scan) VX_edid_scan((DWORD*)r->scan);
	r->magic = VX_MAGIC; r->edid_valid = vx_edid_ok; r->edid_bus = vx_edid_bus;
	r->reserved = vx_bios_ddc_ax; r->base_modes = vx_base_modes; r->total_modes = vesa_modes_cnt; r->extras_on = vx_extras_on; r->bios_count = vx_bios_n;
	for(i = 0; i < 128; i++) ((unsigned char*)r->edid)[i] = vx_edid[i];
	if(!vx_edid_ok && vx_edid_late_ok)
	{
		r->edid_valid = 2; r->edid_bus = vx_edid_late_bus;
		for(i = 0; i < 128; i++) ((unsigned char*)r->edid)[i] = vx_edid_late[i];
	}
	for(i = 0; i < vx_bios_n * 3 && i < 192; i++) r->bios[i] = vx_bios_log[i];
}

/* called by the VxD init after registry values are read; .883 (R10-184): write-combining only (was VESA_configure_direct) */
void VESA_configure_wc(DWORD wc)
{
	conf_mtrr = wc; vx_mtrr_conf = wc;
	dbg_printf("VX85598 write-combining=%ld\n", conf_mtrr);
}

/* .900CC: in a scaled low-resolution mode, the part of the game's screen drawn by GDI (the DRV's access: its rectangle, or the whole screen
 * for its access without one, VX_lowres_mark_all from vxd_main) or by a 2D request onto the primary (its rectangle) since the first access
 * opened, put on the screen when the last access closes (FBHDA_access_end). The mouse's own accesses, the HAL's Lock bracket and 3D draws
 * mark nothing: the hardware cursor draws nothing into the frame buffer, and the HAL puts its Locks and Blts on the screen itself */

static void lr_mark(LONG l, LONG t, LONG r, LONG b)
{
	if(!vx_lowres_on) return;
	if(!lr_dirty) {lr_l = l; lr_t = t; lr_r = r; lr_b = b; lr_dirty = 1; return;}
	if(l < lr_l) lr_l = l; if(t < lr_t) lr_t = t; if(r > lr_r) lr_r = r; if(b > lr_b) lr_b = b;
}
void VX_lowres_mark_all(void) {BOOL lk; if(!vx_lowres_on || !hda) return; lk = FBHDA_lock(); lr_mark(0, 0, (LONG)hda->width, (LONG)hda->height); FBHDA_release(lk);} /* .900CC: the DRV's access without a rectangle */
void FBHDA_access_begin(DWORD flags)
{
	BOOL lk = FBHDA_lock(); /* v10.319 (audit V1) */
	fb_lock_cnt++;

	(void)flags;
	cursor_hide();

	FBHDA_release(lk);
}

void FBHDA_access_rect(DWORD left, DWORD top, DWORD right, DWORD bottom)
{
	BOOL lk = FBHDA_lock(); /* v10.319 (audit V1) */
	fb_lock_cnt++;
	lr_mark((LONG)left, (LONG)top, (LONG)right, (LONG)bottom); /* .900CC */
	if(cur_drawn && (LONG)left < cur_ex && (LONG)right > cur_sx && (LONG)top < cur_ey && (LONG)bottom > cur_sy)
		cursor_hide();
	FBHDA_release(lk);
}

void FBHDA_access_end(DWORD flags)
{
	BOOL lk = FBHDA_lock(); /* v10.319 (audit V1) */
	LONG pl = 0, pt = 0, pr = 0, pb = 0; int pres = 0;

	fb_lock_cnt--;
	if(fb_lock_cnt < 0) fb_lock_cnt = 0;
	/* .900CC: a scaled low-resolution mode: what GDI or a 2D request drew is put on the screen once the last access is closed, after the
	 * lock (the copy waits for the engines under their own lock, which is taken before this one elsewhere); never from a mouse move (it
	 * may come at interrupt time: the rectangle waits for the next other end) */
	{
		if(fb_lock_cnt == 0) cursor_show();
		/* .657 (board, .654-.656: the pointer's image frozen, the real pointer moving unseen, with the access count left above 0): a mouse
		 * move or a new shape while somebody else's access is open still moves (or programs) the hardware cursor, which draws nothing into
		 * the frame buffer; only the software cursor waits for the count to reach 0 */
		else if((flags & FBHDA_ACCESS_MOUSE_MOVE) && !cur_drawn) {if(cursor_hw_show()) cur_hw_held++;}
	}
	/* .900L (R18_900K P01ge B3, P02 B1): taken after the cursor's show (its rectangle in it); the mouse's own end too, through the
	 * non-blocking present (pres 2) */
	if(fb_lock_cnt == 0 && lr_dirty)
	{
		lr_dirty = 0;
		if(vx_lowres_on) {pl = lr_l; pt = lr_t; pr = lr_r; pb = lr_b; pres = (flags & FBHDA_ACCESS_MOUSE_MOVE) ? 2 : 1;}
	}

	FBHDA_release(lk);
	if(pres)
	{
		const int r = pres == 1 ? VX_lowres_present_shown(pl, pt, pr, pb) : VX_lowres_present_try(pl, pt, pr, pb);
		if(r > 0) vx_lowres_gdi_n++;
		else if(vx_lowres_on) {const BOOL lk2 = FBHDA_lock(); lr_mark(pl, pt, pr, pb); FBHDA_release(lk2);} /* .900L (R18_900K P02 B1): not shown (refused, busy, or the display elsewhere): kept for the next end */
	}
}

DWORD FBHDA_overlay_setup(DWORD overlay, DWORD width, DWORD height, DWORD bpp)
{
	return 0;
}

void FBHDA_overlay_lock(DWORD left, DWORD top, DWORD right, DWORD bottom)
{

}

void  FBHDA_overlay_unlock(DWORD flags)
{

}

void VESA_HIRES_enable()
{
	dbg_printf("VESA_HIRES_enable\n");
	CUR_SET(FALSE);
	cursor_hw_off();
	vga_mode = FALSE;
	vx_status.vga_mode=0;
	VX2D_gamma_load(NULL); /* v10.123: back from a DOS box */
}

void VESA_HIRES_disable()
{
	dbg_printf("VESA_HIRES_disable\n");
	sm_busy(1); /* .894 (CRITIQUE_R16C_890 R10-360): fenced as VESA_setmode (R10-267b): a 3D packet or 2D request after the stop and before vga_mode is answered busy, not started again just before the DOS box's BIOS mode set */
	{extern void VX3DN_ring_stop(void);VX3DN_ring_stop();}
	VX2D_sync(); /* v10.139 (review F01) */ /* .646 (review of .644): the ring's fetcher stopped before the DOS box's or text
	 * mode's BIOS mode set, as VESA_setmode does (v10.391); the next 3D group starts it again (xr_state 1) */
	{const BOOL lk = FBHDA_lock(); /* .888 (CRITIQUE_R14D_886 R10-268): the lock held from the hide to vga_mode (a mouse move or an access end between
	 * them saw vga_mode FALSE and drew the software cursor, then forgotten by CUR_SET(FALSE), or turned the hardware one on again) */
	cursor_hide(); /* v10.140: the sync can release the cursor exclusion and draw the software cursor; put the background back instead of only clearing the flag */
	CUR_SET(FALSE);
	cursor_hw_off(); /* v10.105: a DOS box or the text mode must not show the hardware cursor */
	VX2D_gamma_off(); /* v10.123: nor the gamma table */
	vga_mode = TRUE;
	vx_status.vga_mode=1;
	sm_busy(-1); /* .894 (R10-360): after vga_mode, inside the FBHDA lock */
	if(lk) FBHDA_release(TRUE);}
}

extern BOOL mode_changing;

/* .673 (the NC20, a VX800 laptop, VXDOS v1.0 on .670): the first full-screen DOS session of a boot stayed black. The VDD had restored the
 * session's registers from its own copy of a standard mode 3, misc output 67 (clock select 1, 28 MHz), where this laptop's BIOS sets 6F
 * for text and EF for mode 12h (clock select 3) in plain DOS as well; every other register the same. The BIOS's own mode set brought the
 * picture back, and later switches stayed right in that boot. The misc output the BIOS left at the VxD's first call (Sys_Critical_Init)
 * is kept; when a DOS session is given the display (RESTORE_REGISTERS for a VM other than Windows' own, and POST_HIRES_TO_VGA; in VGA mode) and that BIOS used
 * clock select 3 while the restored value does not, clock select 3 is written (the sequencer held in reset around it, as a mode set does).
 * A BIOS that used another clock (the VX855 desktops: 67) changes nothing. vx_dos_clock: bits 7:0 the BIOS's misc output, 15:8 kept
 * (1), the rest the times the clock was set (VXPROBE sub 1, o[39]) */
uint32_t vx_dos_clock;
/* .693 (NC20 VXDOS on .673: "the BIOS's misc output at boot: not kept", the first DOS session still black): the VDD loads this VxD
 * dynamically, so it gets Sys_Dynamic_Device_Init and never Sys_Critical_Init, and the capture never ran. It is now also made at the
 * start of Device_Init_proc (both inits), once, before the driver's first mode set */
void VESA_boot_capture(void)
{
	if(!(vx_dos_clock & 0x100UL)) vx_dos_clock = (uint32_t)inp(0x3CC) | 0x100UL;
}
void VESA_dos_restore(void)
{
	unsigned char m, si;
	unsigned long f;
	if(!vga_mode || !(vx_dos_clock & 0x100UL) || (vx_dos_clock & 0x0CUL) != 0x0CUL) return;
	f = vxd_irq_save();
	m = (unsigned char)inp(0x3CC);
	if((m & 0x0C) == 0x0C) {
		vxd_irq_restore(f);
		return;
	}
	si = (unsigned char)inp(0x3C4);
	outp(0x3C4, 0x00); outp(0x3C5, 0x01);
	outp(0x3C2, (unsigned char)(m | 0x0C));
	outp(0x3C4, 0x00); outp(0x3C5, 0x03);
	outp(0x3C4, si);
	vx_dos_clock += 0x10000UL;
	vxd_irq_restore(f);
}

BOOL VESA_check_int10h(DWORD vm, PCRS_32 regs)
{
	if(vm != ThisVM)
	{
		BYTE ah = (regs->Client_EAX >> 8) & 0xFF;
		BYTE al =  regs->Client_EAX & 0xFF;
		if(ah == 0)
		{
			BYTE mode = al & 0x7F;
			/* A newly created DOS VM may request mode 03 before Windows sends
			 * PRE_HIRES_TO_VGA. Do not swallow standard text initialization:
			 * return TRUE so the remaining V86 INT 10h chain, including the
			 * Main VDD, can process/virtualize it. This is not a direct BIOS
			 * call and must also work while the DOS VM is windowed.
			 */
			if(mode <= 3 || mode == 7)
			{
				dbg_printf("DOS text mode chained: VM=%lX AX=%lX VGA=%ld changing=%ld\n",
				 vm, regs->Client_EAX, vga_mode, mode_changing);
				return TRUE;
			}
			if(!vga_mode && conf_dos_window == 0)
			{
				return FALSE; /* .885 (CRITIQUE_884 R10-203): the request was stored and never read (saved_vga_mode deleted); U102 asks whether it should be replayed */
			}
		}

		if(ah == 0x4F)
		{
			if(al == 0x02) /* mode set */
			{
				if(!vga_mode && conf_dos_window == 0)
				{
					regs->Client_EAX &= 0xFFFF0000UL;
					regs->Client_EAX |= 0x034F; /* Function call invalid in current video mode */
					return FALSE;
				}
			}
		}
	}
	return TRUE;
}


BOOL VESA_check_switch(DWORD mode)
{
	return TRUE;
}


/* v10.71: DirectDraw palette at 8bpp (HAL -> VX_IOCTL_DAC). The GDI palette stays in wram->palette[] and is written back when DirectDraw lets go. */
static int dac_ready(void)
{
	/* .883 (U100): a later mode set that failed (the BIOS refused it, or no mode matched) leaves the mode set before showing: its palette still writable */
	return hda && wram && hda->bpp == 8 && vx_status.stage == 6 && (vx_status.failure == VX_OK || vx_status.failure == VX_BIOS_MODE_FAILED || vx_status.failure == VX_MODE_REJECTED) &&
	       !vx_status.vga_mode && !vx_native_display_hold;
}
static int dac_write(unsigned long first, unsigned long count, const unsigned long *rgb)
{
	unsigned long i, f;int ok = 1;
	if(!(vesa_caps & VESA_CAP_NONVGA))
	{
		const int b8 = vesa_pal_bits == 8; /* .894 (S156): the depth tested once, not a colour (the same writes; not a switch: one compare a colour) */
		f = vxd_irq_save();
		outp(0x3C6, 0xFF); outp(0x3C8, (unsigned char)first);
		if(b8) for(i = 0; i < count; i++) {const unsigned long c = rgb[i]; outp(0x3C9, (c >> 16) & 255); outp(0x3C9, (c >> 8) & 255); outp(0x3C9, c & 255);}
		else for(i = 0; i < count; i++) {const unsigned long c = rgb[i]; outp(0x3C9, (c >> 18) & 63); outp(0x3C9, (c >> 10) & 63); outp(0x3C9, (c >> 2) & 63);}
		vxd_irq_restore(f);
	}
	else for(i = 0; i < count; i++)
	{
		DWORD keep = wram->palette[first + i].dw;
		if(!palette_set_x((unsigned char)(first + i), rgb[i])) ok = 0; /* .900L (P02 B8) */
		wram->palette[first + i].dw = keep;
	}
	/* .900L (R18_900K P02 B7): what the DAC holds now, for the hardware cursor's colours (its shape made again if it used the palette) */
	for(i = 0; i < count && first + i < 256; i++) {dd_dac[first + i] = rgb[i] & 0xFFFFFFUL; dd_own[(first + i) >> 5] |= 1UL << ((first + i) & 31);}
	if(cur_pal_used && hda->bpp == 8) {extern volatile unsigned long vx_cursor_gen; vx_cursor_gen++; cur_pal_used = FALSE;}
	return ok;
}
/* .894 (CRITIQUE_R16C_890 R10-361): the DAC written under vx_lock, dac_ready and the mode set tested again inside it: a DirectDraw palette
 * set while another program changed mode wrote 3C8 / 3C9 under the BIOS's 4F02 (or the gamma load). all[] is built on the caller's stack
 * first (no user memory read under the lock) */
static int dac_write_locked(unsigned long first, unsigned long count, const unsigned long *rgb)
{
	int ok;
	vx_lock();
	ok = dac_ready() && !vx_setmode_busy;
	if(ok) ok = dac_write(first, count, rgb); /* .900L (P02 B8): a BIOS refusal answered */
	vx_unlock();
	return ok;
}
/* .737 (review audit #7): the request's first and count are copied once and checked from the copy (count was read again from the
 * caller's memory after the check: a second thread could change it between, past the 256 entries) */
/* .900L (R18_900K O02 B5): the header as the ioctl copied it once (it classified the request from that copy) */
int VX_dac_h(unsigned long cb, unsigned long abi, unsigned long first, unsigned long count, const unsigned long *rgb)
{
	unsigned long i, all[256];
	if(!rgb || cb != sizeof(vx_dac_req) || abi != VX_DAC_ABI || !dac_ready()) return 0;
	if(first == 0xFFFFFFFEUL && !count) return 1; /* probe */
	if(first == 0xFFFFFFFFUL && !count)
	{
		for(i = 0; i < 256; i++) all[i] = wram->palette[i].dw & 0xFFFFFFUL;
		{const int r = dac_write_locked(0, 256, all); if(r) dd_own_clear(0, 256); return r;} /* .900L (P02 B7): the GDI palette back: the cursor's too */
	}
	if(first >= 256 || !count || count > 256 - first) return 0;
	for(i = 0; i < count; i++) all[i] = rgb[i] & 0xFFFFFFUL;
	return dac_write_locked(first, count, all);
}

/* v10.71: read the DAC back (VX2AUTO). out->first = bits per component (6 or 8), out->count = 256, out->rgb = the raw components as (r<<16)|(g<<8)|b. VGA-compatible DAC only. */
int VX_dac_read(vx_dac_req *out)
{
	unsigned long i, f, rgb[256], bits;
	if(!out || !dac_ready() || (vesa_caps & VESA_CAP_NONVGA)) return 0;
	/* .737 (review audit #28, P1): read into the VxD's own array with interrupts off, then copy out with them on (the caller's buffer may
	 * be paged out: a fault in ring 0 with interrupts off) */
	vx_lock(); /* .894 (R10-361): not under a mode set */
	if(!dac_ready() || vx_setmode_busy) {vx_unlock(); return 0;}
	f = vxd_irq_save();
	outp(0x3C7, 0);
	for(i = 0; i < 256; i++)
	{
		unsigned long r = inp(0x3C9) & 0xFF, g = inp(0x3C9) & 0xFF, b = inp(0x3C9) & 0xFF;
		rgb[i] = (r << 16) | (g << 8) | b;
	}
	vxd_irq_restore(f);
	bits = (unsigned long)vesa_pal_bits; /* .900L (R18_900K P02 B9): the depth the components were read at, under the same lock */
	vx_unlock();
	out->cb = sizeof(*out); out->abi = VX_DAC_ABI; out->first = bits; out->count = 256;
	for(i = 0; i < 256; i++) out->rgb[i] = rgb[i];
	return 1;
}
