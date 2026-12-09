/*****************************************************************************

Copyright (c) 2024 Jaroslav Hensl <emulator@emulace.cz>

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

/* 
 * Code for QEMU is inspired by boxvmini.asm by Philip Kelley
 */

#ifndef VXD32
#error VXD32 not defined!
#endif

#define VXD_MAIN


#include "winhack.h"
#include "vmm.h"
#include "vxd.h"
#include "vxd_lib.h"
#include "vx85598.h"
#include "vx855_3d.h"
#include "vx855_2d.h"
#include "vx855_flip.h"
/* .668 (board, .667: VXD3DMON's 3DMark log read the VxD's per-run packet and flip counters as zero while the HAL counted 41,049
 * submits): every clear of them counted, so the monitor can tell when another program cleared them while it watched */
uint32_t vx_clr_stat[2];
void vx_lock(void);void vx_unlock(void);void vx_lock_init(uint32_t cyc_per_ms); /* .515: the engine's own lock (vx855_2d.c) */

#include "3d_accel.h"
#include "vx_spd880.h" /* .888 (S128): the palette range's switch */
#include "wram.h"
#include "vxd_vdd.h"


BOOL VESA_check_int10h(DWORD vm, PCRS_32 regs);

#include "version.h"

#include "code32.h"

void VXD_control();
void VXD_API_entry();
static DWORD device_ready=0;
BOOL __stdcall Device_Init_proc(DWORD VM);
void __stdcall Device_Exit_proc(DWORD VM);
void __stdcall Device_Init_Complete(DWORD VM);
void __stdcall win32_destroy_process_proc(DWORD pid);

#define SERVICE_TABLE_CNT (FBHDA__OVERLAY_UNLOCK+1)
extern DWORD service_table[SERVICE_TABLE_CNT];

/*
  VXD structure
  this variable must be in first address in code segment.
  In other cases VXD isn't loadable (WLINK bug?)
*/
DDB VXD_DDB = {
	NULL,                       // must be NULL
	DDK_VERSION,                // DDK_Version
	VXD_DEVICE_ID,              // Device ID
	VXD_MAJOR_VER,              // Major Version
	VXD_MINOR_VER,              // Minor Version
	NULL,
	VXD_DEVICE_NAME,
	VDD_Init_Order,
	(DWORD)VXD_control,
	NULL, /* .883 (R10-185): no V86 API (the DRV calls through the protected-mode entry only; a DOS program reached every service) */
	(DWORD)VXD_API_entry,
	NULL,// CS:IP of API entry point
	NULL,// CS:IP of API entry point
	NULL,// Reference data from real mode
	(DWORD)&service_table,// Pointer to service table
	SERVICE_TABLE_CNT,// Number of services
	NULL, // DDB_Win32_Service_Table
	'Prev', //NULL, // prev
	sizeof(DDB),
	'Rsv1',
	'Rsv2',
	'Rsv3',
};

#include "vxd_strings.h"
static int vx_user(DWORD a,DWORD n); /* .737: a caller's buffer in user memory (Device_IO_Control_body) */
/* .900H (CRITIQUE_R18A S228): a 16:16 pointer of the system VM (the DRV's request) as a linear address: the selector's current base
 * (_SelectorMapFlat, as VX2D_bind maps its words) plus the offset; 0 when the selector does not map */
static DWORD vx_far16(DWORD p) {ULONG b=_SelectorMapFlat((ULONG)Get_Sys_VM_Handle(),p>>16,0); if(!b||b==0xFFFFFFFFUL||!(p>>16)) return 0; return (DWORD)b+(p&0xFFFFUL);}

DWORD *DispatchTable = 0;
DWORD DispatchTableLength = 0;
DWORD ThisVM = 0;
void *DeviceCTX = NULL;
DWORD is_qemu = FALSE;

void __stdcall port_info(DWORD p_eax, DWORD p_ecx, DWORD p_edx)
{
	dbg_printf("virtual_0x1ce eax=%lX ecx=%lX edx=%lX\n", p_eax, p_ecx, p_edx);
}

DWORD __stdcall virtual_int_proc(DWORD int_num, DWORD vm, PCRS_32 regs)
{
	if(int_num == 0x10)
	{
		if(!VESA_check_int10h(vm, regs))
		{
			dbg_printf("INT 10h ignored for EAX=%lX\n", regs->Client_EAX);
			return 1;
		}
	}
	
	return 0;
}

/**
 * This is fix of broken screen when open DOS window
 *
 **/
void __declspec(naked) virtual_0x1ce()
{
/*
 * AX/AL contains the value to be read or written on the port.
 * EBX contains the handle of the VM accessing the port.
 * ECX contains the direction (in/out) and size (byte/word) of the operation.
 * EDX contains the port number, which for us will either be 1CEh or 1CFh.
 */
/*
	_asm{
		pushad
		push edx
		push ecx
		push eax
		call port_info
		popad
	}*/
	VxDCall(VDD, Get_VM_Info); // esi = result
	_asm{
		cmp edi, ThisVM             ; Is the CRTC controlled by Windows?
    jne _Virtual1CEPhysical     ; If not, we should allow the I/O
    cmp ebx, edi                ; Is the calling VM Windows?
    je _Virtual1CEPhysical      ; If not, we should eat the I/O
    	ret
		_Virtual1CEPhysical:
	}
	VxDJmp(VDD, Do_Physical_IO);
}

static DWORD int_10h_next_hook = 0;
void __declspec(naked) virtual_int_10h()
{
	_asm
	{
		; header (8 bytes)
		jmp short virtual_int_10h_entry
		jmp [int_10h_next_hook]
		virtual_int_10h_entry:

		pushad
		push ebp
		push ebx
		push eax
		call virtual_int_proc
		sub eax,1
		popad
		retn

		jmp [int_10h_next_hook]
	}
}


/**
 * VDD calls wrapers
 **/
void VDD_Get_Mini_Dispatch_Table()
{
	_asm push edi /* .843 (REVIEW_841K 8a 4): EDI is the caller's (callee-saved); the service answers in it */
	VxDCall(VDD, Get_Mini_Dispatch_Table);
	_asm mov [DispatchTable],edi
	_asm mov [DispatchTableLength],ecx
	_asm pop edi
}

/**
 * Control Handles
 **/
void Sys_Critical_Init_proc()
{
	extern void VESA_boot_capture(void);
	VESA_boot_capture(); /* .673: the misc output the BIOS left (the clock select a DOS session needs, vxd_vesa.c) */
}

DWORD __stdcall Device_IO_Control_proc(DWORD vmhandle, struct DIOCParams *params);

/*
 * 32-bit DeviceIoControl ends here
 *
 */
void __declspec(naked) Device_IO_Control_entry()
{
	_asm {
		push esi /* struct DIOCParams */
		push ebx /* VMHandle */
		call Device_IO_Control_proc
		retn
	}
}

void VESA_check_state();

void __stdcall Set_Device_Focus_proc(DWORD VMHandle, DWORD VID, DWORD Flags, DWORD AssocVMHandle)
{
//	dbg_printf("Set_Device_Focus\n");
}

#ifdef DBGPRINT
void __stdcall print_ctrl(DWORD type)
{
	VMCB_t *cur = Get_Cur_VM_Handle();
	dbg_printf("VXD_control: type=%lX curVM=%lX thisVM=%lX\n", type, cur, ThisVM);
}
#endif

/*
 * service module calls (init, exit, deviceIoControl, ...)
 * clear carry if succes (this is always success)
 */
void __declspec(naked) VXD_control()
{
	// eax = 0x00 - Sys Critical Init
	// eax = 0x01 - sys dynamic init
	// eax = 0x1B - dynamic init
	// eax = 0x1C - dynamic exit
	// eax = 0x23 - device IO control

	
	_asm {
		cmp eax,Sys_Critical_Init
		jnz control_1
			pushad
			call Sys_Critical_Init_proc
			popad
			clc
			ret
		control_1: 
		cmp eax,Device_Init
		jnz control_2
			pushad
			push ebx ; VM handle
		  call Device_Init_proc
			test eax,eax
			jz control_init_failed
			popad
			clc
			ret
		control_2:
		cmp eax,Init_Complete
		jnz control_3
			pushad
			push ebx ; VM handle
		  call Device_Init_Complete
			popad
			clc
			ret
		control_3:
		cmp eax,Sys_Dynamic_Device_Init
		jnz control_4
			pushad
			push ebx ; VM handle
		  call Device_Init_proc
		  test eax,eax
		  jz control_init_failed
		  popad
			clc
			ret
		control_init_failed:
			popad
			stc
			ret
		control_4:
		cmp eax,W32_DEVICEIOCONTROL
		jnz control_5
			jmp Device_IO_Control_entry
		control_5:
		cmp eax,System_Exit
		jnz control_6
			pushad
			push ebx ; VM handle
		  call Device_Exit_proc
			popad
			clc
			ret
/*
	https://www.codeproject.com/Articles/3874/The-Ultimate-Process-Thread-spy-for-Windows-9x
	
	"You will find the definition of CREATE_PROCESS, but wont find how to get the
	PID of a newly created process. For thread (CREATE_THREAD), the thread ID is
	passed in EDI register, but for CREATE_PROCESS it's not there. At last, by
	trial and error I found where it is, the PID value, it is in EDX reg."
*/
		control_6:
		cmp eax,DESTROY_PROCESS
		jnz control_7
			pushad
			push edx ; PID
			call win32_destroy_process_proc
			popad
			clc
			ret
		control_7:
		cmp eax, Set_Device_Focus
		jnz control_8
			pushad
			push edi ; AssocVMHandle
			push esi ; Flags
			push edx ; VID
			push ebx ; VMHandle
			call Set_Device_Focus_proc
			popad
			clc
			ret
		control_8:
		cmp eax,Sys_Dynamic_Device_Exit
		jnz control_9
			/* VDD dispatch and the INT 10 chain point into this module.
			 * Keep it resident until restart, including after DRV Disable. */
			cmp [device_ready],0
			jnz control_unload_refused
			clc
			ret
		control_unload_refused:
			stc
			ret
		control_9:
;			pushad
;			push eax
;			call print_ctrl
;			popad
		clc
	  ret
	};
}

void VX_edid_report(DWORD *out, DWORD scan);
void VX_cache_report(vx_cache_report *r);
unsigned long VX_cache_set(unsigned long type);
unsigned long VX_cache_restore(void); /* .900L (O03 B9): its status */
static ULONG gamma_sem;static WORD gamma_xfer[3][256]; /* .900L (O01ge B1): the gamma ramp's copy (see OP_FBHDA_GAMMA_GET / SET) */
static void gamma_take(void) {if(gamma_sem)Wait_Semaphore(gamma_sem,BLOCK_SVC_INTS|BLOCK_THREAD_IDLE);}
static void gamma_give(void) {if(gamma_sem)Signal_Semaphore(gamma_sem);}
static DWORD vx_cache_key; /* .849 (REVIEW_848C 23e M17): the handle (vx_hkey) that set a test cache type */
int VX_dac_h(unsigned long cb,unsigned long abi,unsigned long first,unsigned long count,const unsigned long *rgb); /* .900L */
int VX_dac_read(vx_dac_req *out);
void VX_crt_dump(DWORD *out);
void VX_probe(const DWORD *in, DWORD n, DWORD *o); /* v10.333 */
/* process V86/PM16 calls */
WORD __stdcall VXD_API_Proc(PCRS_32 state)
{
	WORD rc = 0xFFFF;
	WORD service = state->Client_EDX & 0xFFFF;
	
	if((state->Client_EFlags & 0x20000UL) || Get_Cur_VM_Handle() != Get_Sys_VM_Handle()) {state->Client_EFlags |= 0x1; return 0xFFFF;} /* .900L (R18_900K O01 B1): a DOS box's protected-mode (DPMI) program too: the system VM's (the display driver's) calls only */ /* .883 (R10-185): a V86 caller (EFLAGS.VM) is refused, whatever entry it came by; .890 (CRITIQUE_R15D_888 R10-312): with the carry set, as the common exit does (it was left as it came: read as success) */
	//dbg_printf("VXD_API_Proc, service: %X\n", service);
	//Begin_Critical_Section(0);
	
	switch(service)
	{
		case VXD_PM16_VERSION:
			rc = (VXD_MAJOR_VER << 8) | VXD_MINOR_VER;
			break;
		case VXD_PM16_VMM_VERSION:
			rc = Get_VMM_Version();
			break;
		case OP_FBHDA_SETUP:
			{
				DWORD dptr = (DWORD)FBHDA_setup();
				if(dptr)
				{
					state->Client_ECX = dptr;
					rc = 1;
				}
				break;
			}
		case OP_FBHDA_ACCESS_BEGIN:
			{extern void VX_lowres_mark_all(void); if(!(state->Client_ECX & FBHDA_ACCESS_MOUSE_MOVE) || (state->Client_ECX & FBHDA_ACCESS_SURFACE_DIRTY)) VX_lowres_mark_all();} /* .900L (R18_900K O01 B4): only a cursor-only access skips the mark (one that also says the surface is dirty marks it) */ /* .900CC: GDI may draw anywhere: put on the screen of a scaled low-resolution mode at the end */
			FBHDA_access_begin(state->Client_ECX);
			rc = 1;
			break;
		case OP_FBHDA_ACCESS_END:
			FBHDA_access_end(state->Client_ECX);
			rc = 1;
			break;
		case OP_FBHDA_ACCESS_RECT:
			FBHDA_access_rect(state->Client_EBX, state->Client_ECX, state->Client_ESI, state->Client_EDI);
			rc = 1;
			break;
		case OP_FBHDA_CLEAN:
			FBHDA_clean();
			rc = 1;
			break;
		case OP_FBHDA_PALETTE_SET:
			FBHDA_palette_set(state->Client_ECX & 0xFF, state->Client_EDI);
			rc = 1;
			break;
		case OP_FBHDA_PALETTE_RANGE: /* .888 (CRITIQUE_R15A_887 S128) */
			{const DWORD st = state->Client_ECX & 0xFFFFUL, n = state->Client_ECX >> 16;
			 if(st >= 256 || !n || n > 256 - st || !state->Client_ESI || !vx_user(state->Client_ESI, n * 4)) state->Client_ECX = 0;
			 else state->Client_ECX = FBHDA_palette_range(st, n, (void *)state->Client_ESI) ? 1 : 0;}
			rc = 1;
			break;
		/* .900L (R18_900K O01ge B1, O02ge B3): the caller's ramp copied in (or out) with neither the critical section nor must-complete held
		 * (a page of it brought in there: no question of a fault inside them), through gamma_xfer under its own semaphore (one copy at a time);
		 * the size tested first (it is the ramp's or the call fails, as FBHDA_gamma_get / set answer) */
		case OP_FBHDA_GAMMA_GET: /* .885 (CRITIQUE_R14C_884 R10-238): serialised (a game and a gamma tool tore the ramp) */
			{const DWORD at = state->Client_EDI, n = state->Client_ECX; BOOL ok = FALSE;
			if(at && n == sizeof(gamma_xfer) && vx_user(at, n)) { /* .765 (audit VXD-C3): no null or kernel address written in ring 0 */
				gamma_take(); critical_section_enter(); ok = FBHDA_gamma_get(gamma_xfer, n); critical_section_leave();
				if(ok) memcpy((void *)at, gamma_xfer, n);
				gamma_give();}
			state->Client_ECX = ok;}
			rc = 1;
			break;
		case OP_FBHDA_GAMMA_SET: /* .885 (CRITIQUE_R14C_884 R10-238): serialised (a game and a gamma tool tore the ramp) */
			{const DWORD at = state->Client_ESI, n = state->Client_ECX; BOOL ok = FALSE;
			if(at && n == sizeof(gamma_xfer) && vx_user(at, n)) { /* .765 (audit VXD-C3) */
				gamma_take(); memcpy(gamma_xfer, (const void *)at, n);
				critical_section_enter(); ok = FBHDA_gamma_set(gamma_xfer, n); critical_section_leave();
				gamma_give();}
			state->Client_ECX = ok;}
			rc = 1;
			break;
		/* mouse */
		case OP_MOUSE_LOAD:
			critical_section_enter();
			state->Client_ECX = mouse_load();
			critical_section_leave();
			rc = 1;
			break;
		case OP_MOUSE_MOVE:
			mouse_move(state->Client_ESI, state->Client_EDI);
			rc = 1;
			break;
		case OP_MOUSE_HIDE:
			mouse_hide();
			rc = 1;
			break;


		case OP_VESA_VALID:
		{
			BOOL rs;
			rs = VESA_valid();
			state->Client_ECX = (DWORD)rs;
			rc = 1;
			break;
		}
		case OP_VESA_SETMODE:
		{
			BOOL rs;
			DWORD w, h, rr_min, rr_max;
			w = state->Client_ESI >> 16;
			h = state->Client_ESI & 0xFFFF;
			rr_min = state->Client_EDI >> 16;
			rr_max = state->Client_EDI & 0xFFFF;

			critical_section_enter();
			vx_lock(); /* .515: the system critical section first, then the engine's lock (vx855_2d.c) */
			rs = VESA_setmode(w, h, state->Client_ECX, rr_min, rr_max);
			vx_unlock();
			critical_section_leave();
			state->Client_ECX = (DWORD)rs;
			rc = 1;
			break;
		}
		case OP_VESA_VALIDMODE:
		{
			BOOL rs;
			rs = VESA_validmode(state->Client_ESI, state->Client_EDI, state->Client_ECX);
			state->Client_ECX = (DWORD)rs;
			rc = 1;
			break;
		}
		case OP_VX_BIND:
   state->Client_ECX=VX2D_bind(state->Client_ESI,state->Client_EDI);
   rc=1;
   break;
  case OP_VX_HZ: /* .577 */
   {extern DWORD VX_flip_hz(void);state->Client_ECX=VX_flip_hz();}
   rc=1;
   break;
  case OP_VX_COMPLETE: /* v10.425 */
   VX2D_complete();
   state->Client_ECX=1;
   rc=1;
   break;
  case OP_VX_STRETCH:
  {DWORD p=state->Client_ESI,n=state->Client_ECX;
   if(n&0x80000000UL) {n&=0x7FFFFFFFUL; p=vx_far16(p);} else p=0; /* .900H (S228); .900I: the DRV's selector:offset only (mapped here) */
   if(n==sizeof(vx2d_stretch) && p && vx_user(p,sizeof(vx2d_stretch)))
    state->Client_ECX=VX2D_stretch((const vx2d_stretch*)p);
   else state->Client_ECX=VX2D_SKIP;}
  rc=1;
  break;
  case OP_VX_XFER: /* v10.116 */
  {DWORD p=state->Client_ESI,n=state->Client_ECX;
   if(n&0x80000000UL) {n&=0x7FFFFFFFUL; p=vx_far16(p);} else p=0; /* .900H (S228); .900I: the DRV's selector:offset only (mapped here) */
   if(n==sizeof(vx2d_xfer) && p && vx_user(p,sizeof(vx2d_xfer)))
    state->Client_ECX=VX2D_xfer((vx2d_xfer*)p);
   else state->Client_ECX=VX2D_SKIP;}
  rc=1;
  break;
  case OP_VX_SUBMIT:
  {DWORD p=state->Client_ESI,n=state->Client_ECX;
   if(n&0x80000000UL) {n&=0x7FFFFFFFUL; p=vx_far16(p);} else p=0; /* .900H (S228); .900I: the DRV's selector:offset only (mapped here) */
   if(n==sizeof(vx2d_request) && p && vx_user(p,sizeof(vx2d_request)))
    state->Client_ECX=VX2D_submit((const vx2d_request*)p);
   else state->Client_ECX=VX2D_SKIP;}
  rc=1;
  break;
		case OP_VESA_HIRES:
		{
			DWORD enable = state->Client_ECX;
			if(enable)
			{
				VESA_HIRES_enable();
			}
			else
			{
				VESA_HIRES_disable();
			}
			rc = 1;
			break;
		}

	}
	
	if(rc == 0xFFFF)
	{
		state->Client_EFlags |= 0x1; // set carry
	}
	else
	{
		state->Client_EFlags &= 0xFFFFFFFEUL; // clear carry
	}
	
	//dbg_printf("VXD_API_Proc end\n");
	
	//End_Critical_Section();
	
	return rc;
}

/*
 * Service calls from protected mode (usually 16 bit) and virtual 86 mode
 * CPU state before call is already on stack (EBP points it).
 * Converts the call to __stdcall and call 'VXD_API_Proc', result of this
 * function is placed to saved AX register.
 *
 */
/* v10.139 (review P03): the CR3 reload (a whole TLB flush on every call from the DRV) is inherited from VMDisp9x with the note 'TLB bug here? Looks like...';
 * registry ACCEL_CR3 (default 1 = keep it) and live control 0xEE000000|v switch it so its cost can be measured.
 * v10.141: default 0. VX2CR3 (1150 rounds on the Wyse: 16,848 scenes drawn from remapped pages identical with and without it, no hang) and VX2FIX (4.2 us per DRV call).
 * The reload only papers over the Windows 9x TLB invalidation bug in VMM (CPUs whose page walks are not coherent, e.g. recent AMD/Intel or VMs on them; the real fix is
 * patcher9x). .530: removed with ACCEL_CR3 and the live control 0xEE000000. */
volatile unsigned long vx_accel_d3d = 1; /* v10.149: registry ACCEL_D3D; v10.165: default 1 */
void __declspec(naked) VXD_API_entry()
{
	_asm {
		push ebp
		call VXD_API_Proc
		mov [ebp+1Ch], ax
		retn
	}
}

const char reg_path[] = "Software\\VX85598";

static void configure_FBHDA()
{
	FBHDA_t *fbhda;
	
	fbhda = FBHDA_setup();
	
	if(fbhda)
	{
		
						
		/* .816 (the owner: no switches but logging and NOEDIDHIGHRES): VIDMEM_MB removed (default 0: all the video memory found, up to VX_FB_LIMIT) */

		/* .530: the OVERLAY_n_SIZE reservations (inherited, 0 by default) removed: no block is reserved for overlays */

		/* v10.77: 4 KB at the very end of the video memory (below every overlay) hold the 8x8 pixel block of the engine's colour pattern fills (VX2COL).
		 * The block is not part of what DirectDraw is given: dddrv.c ends the heap at vram_size_virt - overlays_size. */
		{
			extern volatile unsigned long vx2d_brush_off;
			vx2d_brush_off = 0;
			if(fbhda->vram_size_virt >= fbhda->overlays_size + 4096UL + 0x00800000UL && fbhda->vram_size_virt <= VX_FB_MAP_LIMIT /* .849 (REVIEW_848C 24d): its own size plus the 8 MB kept */ && !(fbhda->vram_size_virt & 0xFFF) && !(fbhda->overlays_size & 0xFFF))
			{
				fbhda->overlays_size += 4096UL;
				vx2d_brush_off = fbhda->vram_size_virt - fbhda->overlays_size;
			}
			dbg_printf("Colour block at %lx\n", vx2d_brush_off);
		}

		/* v10.105: 16 KB (64x64 ARGB, 1 KB aligned) below the colour block hold the hardware cursor image; not part of what DirectDraw is given either. */
		{
			extern volatile unsigned long vx2d_hwcur_off, vx2d_brush_off;
			vx2d_hwcur_off = 0;
			if(vx2d_brush_off && fbhda->overlays_size >= 4096UL && fbhda->vram_size_virt >= fbhda->overlays_size + 16384UL + 0x00800000UL) /* .849 (24d) */
			{
				fbhda->overlays_size += 16384UL;
				vx2d_hwcur_off = fbhda->vram_size_virt - fbhda->overlays_size;
			}
			dbg_printf("Cursor block at %lx\n", vx2d_hwcur_off);
		}

		/* v10.108: 6 MB (three buffers of 2 MB) below the cursor block are the HQV scaler's output buffers (video overlay: shrinking, RGB sources); not part of what DirectDraw is given either. */
		{
			extern volatile unsigned long vx2d_hqv_off, vx2d_hwcur_off;
			vx2d_hqv_off = 0;
			if(vx2d_hwcur_off && fbhda->vram_size_virt >= fbhda->overlays_size + 4UL*0x200000UL + 0x00800000UL) /* .849 (24d): 8 MB taken plus the 8 MB kept (the test was for 12: the NV12 area added a fourth 2 MB) */
			{
				fbhda->overlays_size += 4UL*0x200000UL; /* 3 HQV buffers and the NV12 staging area for planar video */
				vx2d_hqv_off = fbhda->vram_size_virt - fbhda->overlays_size;
			}
			dbg_printf("HQV block at %lx\n", vx2d_hqv_off);
		}

		/* v10.116: 2 MB below the HQV block (or below the cursor block) are the staging area of the GDI blits from system memory whose ROP reads the screen (the CPU writes the source there,
		 * the engine copies it to the screen with the ROP); not part of what DirectDraw is given either. Kept only when at least 8 MB stay for the desktop and DirectDraw. */
		{
			extern volatile unsigned long vx2d_stage_off, vx2d_hwcur_off;
			vx2d_stage_off = 0;
			if(vx2d_hwcur_off && fbhda->vram_size_virt >= fbhda->overlays_size + 0x00A00000UL)
			{
				fbhda->overlays_size += VX2D_XF_STAGE_SIZE;
				vx2d_stage_off = fbhda->vram_size_virt - fbhda->overlays_size;
			}
			dbg_printf("Staging block at %lx\n", vx2d_stage_off);
		}

		/* v10.124: 4 MB below the staging block keep the screen area under a menu for SaveScreenBitmap (engine copies); not part of what DirectDraw is given. Only with at least 8 MB left. */
		{
			extern volatile unsigned long vx2d_save_off, vx2d_stage_off;
			vx2d_save_off = 0;
			if(vx2d_stage_off && fbhda->vram_size_virt >= fbhda->overlays_size + VX2D_XF_SAVE_SIZE + 0x00800000UL)
			{
				fbhda->overlays_size += VX2D_XF_SAVE_SIZE;
				vx2d_save_off = fbhda->vram_size_virt - fbhda->overlays_size;
			}
			dbg_printf("Save block at %lx\n", vx2d_save_off);
		}

		/* v10.228: 256 KB below the save block (or the lowest block above) are the 3D command block: draw packets are written there and
		 * fetched by the engine's command fetcher; not part of what DirectDraw is given. Only with at least 8 MB left. */
		{
			extern volatile unsigned long vx3dn_cmd_off, vx2d_hwcur_off;
			vx3dn_cmd_off = 0;
			if(vx2d_hwcur_off && fbhda->vram_size_virt >= fbhda->overlays_size + VX3DN_CMD_BYTES + 0x00800000UL)
			{
				fbhda->overlays_size += VX3DN_CMD_BYTES;
				vx3dn_cmd_off = fbhda->vram_size_virt - fbhda->overlays_size;
				if(vx3dn_cmd_off & 0xFFF) { fbhda->overlays_size -= VX3DN_CMD_BYTES; vx3dn_cmd_off = 0; }
			}
			dbg_printf("3D command block at %lx\n", vx3dn_cmd_off);
		}

		/* v10.402: 64 KB (64 KB aligned) below the command block: the page table of XP's ring in system memory (vx_native3d_vxd.c xr_setup,
		 * as XP's miniport keeps its table at the top of video memory); v10.403: and 64 KB above it for the command regulator's virtual
		 * queue (XP's AGP form); not part of what DirectDraw is given. */
		{
			extern volatile unsigned long vx3dn_gart_off, vx3dn_cmd_off;
			vx3dn_gart_off = 0;
			if(vx3dn_cmd_off && fbhda->vram_size_virt >= fbhda->overlays_size + 0x00820000UL)
			{
				unsigned long at = (fbhda->vram_size_virt - fbhda->overlays_size - 0x20000UL) & ~0xFFFFUL;
				fbhda->overlays_size = fbhda->vram_size_virt - at;
				vx3dn_gart_off = at;
			}
			dbg_printf("Page table block at %lx\n", vx3dn_gart_off);
		}

		/* v10.470 (ACCEL_D3D_INDEXED, default 1; 0 = no area, the HAL builds no indexed packets): 1020 KB (136 slots of 7680 bytes, 256-byte
		 * aligned) below the page table block: the vertices of indexed packets, read by the engine by index (vx_native3d_vxd.c va_alloc);
		 * not part of what DirectDraw is given. Only with at least 8 MB left. */
		{
			extern unsigned long vx3dn_va_off; extern volatile unsigned long vx3dn_gart_off, vx_d3d_indexed; DWORD on = 1UL;
			/* .524: always on (ACCEL_D3D_INDEXED retired) */ vx_d3d_indexed = on ? 1UL : 0UL;
			vx3dn_va_off = 0;
			if(vx_d3d_indexed && vx3dn_gart_off && fbhda->vram_size_virt >= fbhda->overlays_size + 136UL*7680UL + 0x00800000UL)
			{
				unsigned long at = (fbhda->vram_size_virt - fbhda->overlays_size - 136UL*7680UL) & ~0xFFFUL;
				fbhda->overlays_size = fbhda->vram_size_virt - at;
				vx3dn_va_off = at;
			}
			if(!vx3dn_va_off) vx_d3d_indexed = 0;
			dbg_printf("Vertex area at %lx\n", vx3dn_va_off);
		}
		/* .878 (SPD878, RESPONSE_878 94f): the HAL's slot area below the vertex area, VX3DN_HS_SLOTS slots of VX3DN_HS_SLOT bytes (1.25 MB),
		 * 4 KB aligned: the T&L's vertices written there once by the HAL (vx_native3d.h VX3DN_PRE_SLOT); not given to DirectDraw. Only
		 * with the vertex area and at least 8 MB left; never used on the VX900 (the VxD answers no area there). */
		{
			extern unsigned long vx3dn_va_off, vx3dn_hs_off, vx_chip_id;
			vx3dn_hs_off = 0;
			if(vx3dn_va_off && vx_chip_id != 0x7122UL && fbhda->vram_size_virt >= fbhda->overlays_size + 64UL*20480UL + 0x00800000UL) /* .878 (the first review, 4): not reserved on the VX900 (never used there) */
			{
				unsigned long at = (fbhda->vram_size_virt - fbhda->overlays_size - 64UL*20480UL) & ~0xFFFUL;
				fbhda->overlays_size = fbhda->vram_size_virt - at;
				vx3dn_hs_off = at;
			}
			dbg_printf("HAL slot area at %lx\n", vx3dn_hs_off);
		}
		
		/* .900CC; .900G (R10-431): the low-resolution present block is no longer reserved here (it cost every program 6 MB of DirectDraw's
		 * heap in every mode): the reserved top as it stands now is kept as the base a scaled low-resolution mode's set grows by its own
		 * two scan-out buffers and every other set puts back (vxd_vesa.c VX_lowres_scale / vx_lowres_off) */
		{
			extern DWORD vx_lowres_base;
			vx_lowres_base = fbhda->overlays_size;
			dbg_printf("Reserved top %lx (a scaled low-resolution mode adds its buffers below it)\n", vx_lowres_base);
		}

		/* .850 (REVIEW_849A 29a): ACCEL_STRETCH3D's variable deleted (settled on .632 at 1, the engine's nearest pixel: hard-coded in the HAL) */
		/* .530: FORCE_SOFTWARE, FORCE_QEMU3DFX (the virtual machines' ICDs) and ACCEL_DCI removed: our ICD and the DCI correction always */

		{
			VESA_configure_wc(1); /* .883 (R10-184): the shadow path is gone; write-combining as before */
			{
				DWORD xm = 1; /* .816: EDID_MODES removed (default 1) */
				VESA_configure_modes(xm);
				{
					DWORD hr = 0;
					RegReadConf(HKEY_LOCAL_MACHINE, reg_path, "NOEDIDHIGHRES", &hr);
					VESA_configure_noedid(hr);
				}
				{extern unsigned long vx_chip_id; xm = (vx_chip_id == 0x5122UL || vx_chip_id == 0x1122UL) ? 1 : 0;} /* the driver's own timing above 1024x768 on the VX855 and (.586; board, VXTIME v1.1: eight sizes, 59.7-60.1 Hz, steady) the VX800; the BIOS's on the VX900 until a board has shown the driver's there (VXTIME switches it live) */
				VESA_configure_timing(xm); /* .816: CUSTOM_TIMING removed (its default kept: on for the VX855 and VX800) */
			}
			{
				DWORD acc = 1;
				extern volatile unsigned long vx2d_enable, vx2d_enable_cfg, vx2d_copy_all, vx2d_copy_all_cfg;
				{extern int VX_chip_2d(void); if(!VX_chip_2d()) acc = 0;} /* .579: VX900: the engines not used; .601: its 2D engine used (VX92D on the board: the M1 layout); .602: confirmed on the board, the test switch ACCEL_VX900_2D gone */
								vx2d_enable = acc;
				vx2d_enable_cfg = acc;
				acc = 1;
								vx2d_copy_all = acc;
				vx2d_copy_all_cfg = acc;
				{
					extern volatile unsigned long vx2d_fill_min, vx2d_copy_min, vx2d_line_min; /* .880 (R10-130): the 2D feature switches gone (vx855_2d.c) */
					acc = 2304UL; /* v10.138: VX2TUNE (48x48: the engine wins for every brush at 8, 16 and 32bpp) */ vx2d_fill_min = acc;
					{extern volatile unsigned long vx2d_fill_tall, vx2d_fill_tall_cfg; acc = 256UL; /* v10.143: VX2FAST: the engine wins every narrow fill from 256 rows at 8, 16 and 32bpp */ vx2d_fill_tall = vx2d_fill_tall_cfg = acc & 0xFFFFUL;}
					{extern volatile unsigned long vx2d_prefilter, vx2d_prefilter_cfg; acc = 1; vx2d_prefilter = vx2d_prefilter_cfg = acc ? 1UL : 0UL;}
					/* .883 (CRITIQUE_R13_882 R10-195): vx3dn_aniso, vx3dn_frontz, vx3dn_flip_ring, vx3dn_ringclear and vx3dn_ckey folded to their constant 1 (variables and 0 sides deleted) */
					{extern uint32_t vx3dn_gband; vx3dn_gband = 1UL;} /* .725 (the owner: every feature on every chip): the VX800 and VX900 take guard-band packets too, proven there by ALL.BAT (VXCLIP on the VX800; VXTLP, GRID VP, HarborBench and 3DMark on all three; GB0.REG turns it off). .698: the VxD takes guard-band packets (VX3DN_IX_GUARD) on the VX855 / VX875, where VXCLIP proved the engine's own screen-space clipping (board A, .693); whether the driver's T&L makes them is ACCEL_D3D_GUARDBAND, read by each program as it starts (TEXDBG BC 44B word 3) */
					/* .850 (REVIEW_849A 29a): ACCEL_FLIP_TEAR's live switch deleted: the tear flip (setting 1, the winner since .725) is hard-coded in vx855_flip.c; setting 2 (tearing with IGA2 mirroring) never the default, dropped */
					/* .738: vx3dn_unit2c removed */ /* v10.310: unit 2 on its own coordinate set (TextureC) */
					/* .892 (R10-353): vx3dn_guard gone (always on) */ /* .530: the feature word fixed (vx855_2d.c: 0x0787FFFF, the registry switches removed); ACCEL_3D_GUARD (bit 23) on */
					{extern uint32_t vx3dn_idle_stable; acc = 8UL; vx3dn_idle_stable = acc<1?1UL:acc>1000?1000UL:acc;} /* v10.221 */
					/* .738: vx3dn_posted removed */ /* v10.220: posted engine writes */
					{extern volatile uint32_t vx3dn_fetch; acc = 1UL; vx3dn_fetch = acc ? 1UL : 0UL;} /* v10.228: draws through the command fetcher */
					/* .738: vx3dn_gap_wipe removed */
					/* .849 (24c): vx3dn_onecopy deleted (a constant) */
					/* .849 (24c): vx3dn_ringblt deleted (a constant) */
					{extern volatile uint32_t vx3dn_ringprog; acc = 1UL; vx3dn_ringprog = acc ? 1UL : 0UL;}
					{extern volatile uint32_t vx3dn_ringcap; acc = 1UL; vx3dn_ringcap = acc ? 1UL : 0UL;} /* v10.466 */ /* v10.465: the ring wait bounded by progress */
					{extern volatile unsigned long vx_d3d_mipcap; /* .810: vx_d3d_rttex deleted (always on) */
					 acc = 1UL; vx_d3d_mipcap = acc ? 1UL : 0UL;
					 {extern volatile unsigned long vx_d3d_texhint; vx_d3d_texhint = 1UL; /* .527: always on (ACCEL_D3D_TEXHINT retired) */}
					 {extern volatile unsigned long vx_d3d_rtnowait; vx_d3d_rtnowait = 1UL; /* .524: always on (ACCEL_D3D_RTNOWAIT retired) */}
					 {extern uint32_t vx3dn_xr_pages; extern unsigned long vx_chip_id; acc = 1024UL; (void)vx_chip_id; /* .843 (REVIEW_841K part 2, the owner's decision): 1 MB on every chip. The VX800's hangs at 512 (.635) and 1 MB (.632) were wraps written while the fetcher was a lap behind; E769's lap wait on every chip and .837's read-position fix closed that (T837B VXDX8 WRAP on all three). A hang now is a wrap-rule bug to find, not a reason for a smaller ring */ /* .635 (board, .634, VX800, 512 KB: the ring hung again, 27 groups after its fifth wrap, in VXDX7's scene with the seam cover on; the fetcher was 186 KB behind at that wrap): the VX800 back to 256, the size it ran before .628 */ /* .634: 512 on the VX800 and VX855, to be run on both (the writer can then be at most half as far ahead at a wrap as when the VX800 hung) */ /* .633: 256 there (board, .632, VX800, GTA3: the ring hung in the first group after its fourth wrap, the fetcher 836 KB behind the writer when the wrap was written; the VX900 alone waits for the fetcher's lap before a wrap and alone has a measured gain): 1024 on the VX900, 256 as before .628 on the VX800 and VX855 */ /* .628: 1024 the default (board: the VX900 44.8 against 49.9 ms a frame; the VX855 ran it without a hang) */ RegReadConf(HKEY_LOCAL_MACHINE, reg_path, "ACCEL_D3D_RINGKB", &acc); vx3dn_xr_pages = acc >= 4096UL ? 1024UL : acc >= 2048UL ? 512UL : acc >= 1024UL ? 256UL : acc >= 512UL ? 128UL : 64UL;} /* .626: 2048 and 4096 too; .625: the ring's size, under test (vx_native3d_vxd.c) */
					 /* .632: ACCEL_VX900_WAITS removed: the last wait block only, always (vx_native3d_vxd.c cap_v900_wait) */
					 {extern uint32_t vx3dn_hwcull; vx3dn_hwcull = 1UL;} /* .838: the engine's back-face cull on at boot (T837B CULLHW: 16% on all three chips, the CPU's picture exactly); BC 463000x still switches it (VXDX8 CULLHW) */
					 {extern volatile unsigned long vx_d3d_tnl; vx_d3d_tnl = 1UL; /* .816: ACCEL_D3D_TNL removed (default 1) */ /* .555: ACCEL_D3D_IX16 (.554) removed: XP's index form always (vx_native3d_hw.c) */ /* .534: the T&L probe (a feature under test, default 0; vx_d3d_core.c): the HAL offers hardware T&L so a run shows which games choose it; DELETE ONCE THE GAMES ARE PROBED */} /* v10.477 */} /* .527: ACCEL_D3D_PFVV2 removed */
					{extern volatile unsigned long vx_d3d_ixpass; vx_d3d_ixpass = 1UL; /* .531: ACCEL_D3D_IX384 removed (384 vertices an indexed packet, always); .529: ACCEL_D3D_HWCULL removed */ /* .525: always on (ACCEL_D3D_IXPASS retired) */} /* .515: the engine's back-face cull for indexed packets; indexed lists passed through */
					{extern volatile unsigned long vx_d3d_infocache; vx_d3d_infocache = 1UL; /* .525: always on (ACCEL_D3D_INFOCACHE retired) */} /* .524: ACCEL_D3D_IXPF removed */
					/* .849 (24c): vx3dn_shadow deleted (a constant) */
					/* .849 (24c): vx3dn_delta deleted (a constant) */
					/* .848 (REVIEW_847A 8h): vx_d3d_v8 (off since .817) deleted with the 8-word form */
					{vx_lock_init(0);} /* .515: the engine's own lock (0: the system critical section) */ /* v10.463: the HAL's surface lookup hint; v10.468: the not-yet-checked vertices prefetched */
					/* .849 (24c): vx3dn_texonly deleted (a constant) */
					/* .849 (24c): vx3dn_fastclock deleted (a constant) */
					{extern volatile uint32_t vx3dn_xr; acc = 1UL; vx3dn_xr = acc ? 1UL : 0UL;} /* v10.402 */
					
					{extern volatile uint32_t vx3dn_xr_nt; acc = 1UL; vx3dn_xr_nt = acc ? 1UL : 0UL;} /* v10.411 */
					
					{extern volatile uint32_t vx3dn_fastblk; acc = 1UL; vx3dn_fastblk = acc ? 1UL : 0UL;} /* v10.412 */
					{extern volatile uint32_t vx3dn_prefetch; acc = 1UL; vx3dn_prefetch = acc ? 1UL : 0UL;} /* v10.412 */
					/* .737: vx3dn_wc_flush removed (always 1) */
					/* .738: vx3dn_ring_fence removed */ /* v10.383: the ring's fence; the ring off after its first hang */ /* v10.382: ring default 1 again, with the gap before each start written over (ACCEL_D3D_GAPWIPE, default 1) */ /* v10.374: the fetcher kept running as a ring (vx_native3d_vxd.c fx_start); v10.375: default 0 (GTA3 and Quake 2 drew broken with it); v10.378: 1 with XP's kick; v10.379: 0 again (GTA3: engine hangs) */
					{extern uint32_t vx3dn_stencil_zw; acc = 2UL; vx3dn_stencil_zw = acc>2 ? 2UL : acc;} /* v10.242-v10.245: the stencil plane as XP programs it (1); 2 with its read and write bits always on (v10.247: the default); 0 as v10.241 */
					/* .849 (19a): vx3dn_strip_hw (always 1) deleted */
					/* .737: vx3dn_vfast removed (always 1) */
					{extern volatile uint32_t vx3dn_state_cache; acc = 1UL; vx3dn_state_cache = acc ? 1UL : 0UL;} /* v10.232 */
					/* .738: vx_mouse_fast removed */ /* v10.253 */
					{extern volatile uint32_t vx3dn_clear_async; acc = 1UL; vx3dn_clear_async = acc?1UL:0UL;} /* v10.282 */
					{extern volatile uint32_t vx3dn_fetch_kb; acc = 32UL; vx3dn_fetch_kb = acc;} /* v10.365: fetch group size (vx_native3d_vxd.c) */
					
					
					{extern volatile uint32_t vx3dn_cgroup; acc = 1UL; vx3dn_cgroup = acc?1UL:0UL;} /* v10.282 */
					{extern volatile uint32_t vx3dn_sink; acc = 1UL; vx3dn_sink = acc?1UL:0UL;} /* v10.282 */
					
					
					{extern volatile uint32_t vx3dn_async; acc = 1UL; vx3dn_async = acc ? 1UL : 0UL;} /* v10.231: fetched draws return without waiting */
					{extern uint32_t vx3dn_burst; acc = 1UL; vx3dn_burst = acc ? 1UL : 0UL;} /* v10.214: one engine burst per triangle-list packet; v10.216: default 1 (board, VXDX7 v2.38) */
					/* v10.210: a hung 3D engine is reset and drawing carries on (.831: vx3dn_recover deleted: always on) */
					{extern volatile unsigned long vx_d3d_log; acc = 0UL; RegReadConf(HKEY_LOCAL_MACHINE, reg_path, "ACCEL_D3D_LOG", &acc); vx_d3d_log = acc ? 1UL : 0UL;} /* .737: ACCEL_D3D_SAMPLE removed (the .511 thread sampler; VXD3DMON samples in the VxD) */ /* v10.202: C:\VXD3D.LOG off unless set */
					/* .849 (REVIEW_848C 14f): vx_lock_hal (always 1) deleted */
					/* .737: vx_heap_align removed (always 1) */
					{extern volatile uint32_t vx3dn_clear2d, vx3dn_clear2d_masked; acc = 3UL; vx3dn_clear2d = acc & 1UL; vx3dn_clear2d_masked = (acc >> 1) & 1UL;} /* v10.179: bit 0 = 2D-engine clears, bit 1 = also D24S8 Z-only / stencil-only clears as two ROP fills (default 3) */ /* v10.177: Direct3D clears on the 2D engine */
					{extern volatile unsigned long vx2d_keep, vx2d_keep_cfg; acc = 1; vx2d_keep = vx2d_keep_cfg = acc ? 1UL : 0UL;}
					{extern unsigned long vx_chip_id; extern uint32_t vx3dn_chip900; if(vx_chip_id == 0x7122UL) vx3dn_chip900 = 1;} /* .617: the VX900's own words (vertex input, wrap, wait words, CPU flips); always, the switch ACCEL_VX900_3D is gone */
					{extern volatile unsigned long vx_accel_d3d; acc = 1UL; vx_accel_d3d = acc & 0xFFFFUL;} /* v10.165: default 1 (VXDX7 --draw passed on the board, v10.164); 0 off */ /* v10.149: advertise the experimental Direct3D HAL; v10.150: bit 0 on, bit 1 no GetDriverInfo (DX5-style HAL only) */ /* v10.144: kept engine context; v10.145: default 1 (VX2KEEP passed) */ /* v10.142: the DRV keeps requests the VxD would decline for their size */ /* v10.142: fills at least this many rows high go to the engine below ACCEL_FILL_MIN (0 = off) */
					acc = 256UL;    vx2d_copy_min = acc;
					acc = 32UL;     vx2d_line_min = acc; /* v10.90 */
					{ /* v10.507-v10.509: GDI options (vx855_2d.c vx2d_gdi): ACCEL_CPULINE (1) the driver's own solid lines, ACCEL_CPULINE_MAX (368; .510, VXGTUNE v1.3: the two .509 boards cross at about 362-365) / ACCEL_CPULINE_MAXY (112) the
					   * lengths from which a shallow / steep pen-copy segment goes to the engine instead, ACCEL_GDIFAST (1) no exclusion calls while the cursor is the hardware one */
						extern volatile unsigned long vx2d_gdi, vx2d_gdi_cfg, vx2d_linemax, vx2d_linemax_cfg, vx2d_linemaxy, vx2d_linemaxy_cfg; DWORD g = 0;
						acc = 1; if(acc) g |= 1;
						acc = 1; if(acc) g |= 2;
						vx2d_gdi_cfg = g; vx2d_gdi = g;
						acc = 368; if(acc > 4095) acc = 4095; vx2d_linemax_cfg = acc; vx2d_linemax = acc;
						acc = 112; if(acc > 4095) acc = 4095; vx2d_linemaxy_cfg = acc; vx2d_linemaxy = acc;
					}
					{ /* v10.95: asynchronous DirectDraw blits inside an exclusive mode. v10.103: on by default (VX2ASYNC v1.0 passed every check on the hardware with the v10.96 gate fix, 75% of the time with 1 ms of CPU work per copy); ACCEL_ASYNC=0 turns it off. */
						extern volatile unsigned long vx2d_async, vx2d_async_cfg;
						acc = 1; vx2d_async_cfg = acc & 1; vx2d_async = vx2d_async_cfg;
						{extern volatile unsigned long vx2d_async_present,vx2d_async_present_cfg; acc = 1; vx2d_async_present_cfg = acc & 1; vx2d_async_present = vx2d_async_present_cfg;} /* v10.424 */
					}
					{ /* v10.99: CPU stretch/conversion of StretchDIBits and DibToDevice sources into the 16bpp and 32bpp screen: the classes VX2STRX verified on the hardware (bit mask, 0 = off). v10.102: on by default = 32703 (0x7FBF: every class that passed and paid in VX2STRX v2.1b; classes 64 and 32768 are slower than DIBENG and stay off); the registry value overrides. */
						extern volatile unsigned long vx2d_str_mask, vx2d_str_cfg;
						acc = 0x187FBFUL; vx2d_str_cfg = acc & 0xFFFFFFUL; vx2d_str_mask = vx2d_str_cfg;
						{ /* v10.104: 1-bit, 4-bit and RLE sources into the 32bpp screen: the classes VX2STR2 verified (bit mask, 0 = off). On by default = 27 (1-bit and 4-bit, both factors >= 2 and one factor 1: pixels equal, 2x 12.5 -> 7.3 ms; the 1:1 classes and all RLE classes were slower than DIBENG and stay off); the registry value overrides. */
							extern volatile unsigned long vx2d_str_mask2, vx2d_str_cfg2;
							acc = 27; vx2d_str_cfg2 = acc & 0xFFFFFFUL; vx2d_str_mask2 = vx2d_str_cfg2;
						}
					}
					{ /* v10.105: hardware cursor (0 off, 1 the primary display's register set, 2 the second's): v10.105b: on by default = 1 (VX2CUR passed on the hardware with register set 1: 300 mouse moves 141.8 ms with the software cursor, 7.6 ms with the hardware cursor); ACCEL_HWCURSOR=0 turns it off */
						extern volatile unsigned long vx2d_hwcur, vx2d_hwcur_cfg;
						acc = 1; vx2d_hwcur_cfg = (acc > 2) ? 0 : acc; vx2d_hwcur = vx2d_hwcur_cfg;
						/* v10.329: diagnostics off unless asked: ACCEL_PROFILE (the 3D path's timing and counts), ACCEL_CURSOR_CHECK (the cursor's kept image and registers) */
						{extern volatile uint32_t vx_prof; vx_prof = 0; /* .816: ACCEL_PROFILE removed (default 0; the tools turn the profile on themselves) */ /* .530: kept for development (the tools turn the profile on themselves); DELETE WHEN DEVELOPMENT IS FINISHED */}
					}
					{ /* v10.106: video overlay (V1), 0 off until VX2OVL has passed on the hardware: bits 0-1 register set, bit 2 RGB565 surfaces, bit 3 alternative width count (bit 4, the key's low bits replicated at 16bpp, gone in .603) */
						/* .880 (R10-130): the mask fixed at 961 in vx855_2d.c (VX2D_OVL); nothing read here */
						/* .603: one value for the three chips: the 16-bit key is the pixel value itself everywhere (vx855_2d.c); .585's 5057 for the VX800 (961 | 4096, the raw-key bit) is gone with the bit */
					}
					{ /* v10.116: GDI drawing from system memory: ACCEL_HOST bits 1 mono SRCCOPY blits (host window), 2 mono blits whose ROP reads the screen (staging), 4 colour blits whose ROP reads the screen (staging),
					   * 8 text, 16 scan line spans whose ROP reads the screen; default 31, 0 turns all off. ACCEL_HOST_MIN (pixels, staging and spans) and ACCEL_MONO_MIN (pixels, mono SRCCOPY). */
						extern volatile unsigned long vx2d_host, vx2d_host_cfg, vx2d_host_min; /* .885 (U104): vx2d_mono_min gone with XF_MONO */
						{extern volatile unsigned long vx2d_op_wait,vx2d_op_wait_cfg,vx2d_dread,vx2d_dread_cfg; acc = 1; vx2d_op_wait_cfg = acc ? 1UL : 0UL; vx2d_op_wait = vx2d_op_wait_cfg; acc = 1; vx2d_dread_cfg = acc ? 1UL : 0UL; vx2d_dread = vx2d_dread_cfg;} /* v10.133 */
						{extern volatile unsigned long vx2d_span_wait,vx2d_span_wait_cfg,vx2d_str_fuse,vx2d_str_fuse_cfg; {extern volatile unsigned long vx2d_col8,vx2d_col8_cfg; acc = 1; /* v10.137: 1 = 8bpp colour-pattern bands on the engine */ vx2d_col8_cfg = acc ? 1UL : 0UL; vx2d_col8 = vx2d_col8_cfg;} acc = 5; /* v10.138: VX2TUNE soak, 540 random shape sets equal */ vx2d_span_wait_cfg = acc & 7UL; /* v10.134: bit 4 = the short wait for colour-pattern rectangles too */ vx2d_span_wait = vx2d_span_wait_cfg; acc = 1; vx2d_str_fuse_cfg = acc ? 1UL : 0UL; vx2d_str_fuse = vx2d_str_fuse_cfg;} /* v10.132 */
						acc = 30UL;       vx2d_host_cfg = acc & 63UL; /* v10.130: bit 32 = scan bands with write-only ROPs (COPYPEN shapes); v10.131: off by default (VX2WIDE: 0 differing pixels but 9.6 -> 31.8 ms at 16bpp; wide pens never arrive as bands) */ /* v10.117: mono SRCCOPY off (VX2GDI: no faster than DIBENG); v10.122: bit 8 text removed; v10.125: bit 8 = SaveScreenBitmap, on (VX2SAVE passed) */ vx2d_host = vx2d_host_cfg;
						acc = 256UL;  vx2d_host_min = acc;
					}
					{ /* v10.123: hardware gamma ramp (CR33 bit 7, the DAC as the table at 16/32 bpp); 0 turns it off (the ramp is then only stored, as before) */
						extern volatile unsigned long vx2d_gamma, vx2d_gamma_cfg;
						acc = 1; vx2d_gamma_cfg = acc & 1; vx2d_gamma = vx2d_gamma_cfg;
					}
					{
						extern volatile unsigned long vx_flip_enable;
						acc = 1;        vx_flip_enable = acc;
						{extern volatile unsigned long vx_flip_async; acc = 1; vx_flip_async = acc ? 1UL : 0UL;} /* v10.384: the flip returns without waiting for the blank */
						/* .885 (CRITIQUE_884 R10-213): vx_scan_enable gone (1 from v10.263 on): GetScanLine is offered when the counter answers */
					}
				}
			}
		}
		
	}
}

/* generate all entry pro VDD function */
#define VDDFUNC(_fnname, _procname) void __declspec(naked) _procname ## _entry() { \
	_asm { push edi }; \
	_asm { push esi }; \
	_asm { push edx }; \
	_asm { push ecx }; /* extra_ecx */ \
	_asm { push eax }; /* extra_eax */ \
	_asm { push ebp }; /* state */ \
	_asm { push ebx }; /* vm */ \
	_asm { call _procname ## _proc }; \
	_asm { pop ebx }; \
	_asm { pop ebp }; \
	_asm { pop eax }; \
	_asm { pop ecx }; \
	_asm { pop edx }; \
	_asm { pop esi }; \
	_asm { pop edi }; \
	_asm { retn }; \
	}

#define VDDFUNCRET(_fnname, _procname) void __declspec(naked) _procname ## _entry() { \
	_asm { push edi }; \
	_asm { push esi }; \
	_asm { push edx }; \
	_asm { push ecx }; /* extra_ecx */ \
	_asm { push eax }; /* extra_eax */ \
	_asm { push ebp }; /* state */ \
	_asm { push ebx }; /* vm */ \
	_asm { call _procname ## _proc }; \
	_asm { sub eax, 1 }; /* set carry on zero */ \
	_asm { pop ebx }; \
	_asm { pop ebp }; \
	_asm { pop eax }; \
	_asm { pop ecx }; \
	_asm { pop edx }; \
	_asm { pop esi }; \
	_asm { pop edi }; \
	_asm { retn }; \
	}

#include "vxd_vdd_list.h"
#undef VDDFUNC
#undef VDDFUNCRET

#define VDDFUNC(id, procname) DispatchTable[id] = (DWORD)(procname ## _entry);
#define VDDFUNCRET VDDFUNC

/* init device and fill dispatch table */
BOOL Device_Init_proc(DWORD VM)
{
	{extern void VESA_boot_capture(void); VESA_boot_capture();} /* .693: the BIOS's misc output, also when the VDD loads this VxD dynamically (no Sys_Critical_Init) */
	if(device_ready) return TRUE;
	critical_section_enter();
	dbg_printf(dbg_Device_Init_proc);

	/* No control-block area is used by this driver. */
 	ThisVM = (DWORD)Get_Sys_VM_Handle();
 	DeviceCTX = _GetCurrentContext();



 /* Validate VDD registration before allocating buffers or scheduling a timer. */
 VDD_Get_Mini_Dispatch_Table();
 if(!DispatchTable || DispatchTableLength<0x31) {
  vx_status.failure=VX_NO_VDD_TABLE;
  critical_section_leave();
  return FALSE;
 }
	if(!VESA_init_hw()) {
  dbg_printf("VX85598 initialization stopped: stage=%ld failure=%ld\n",
   vx_status.stage,vx_status.failure);
  if(wram) {
   FBHDA_release_hw();
   _PageFree(wram,0);
   wram=NULL;
  }
  critical_section_leave();
  return FALSE;
 }

	Hook_V86_Int_Chain(0x10, ((DWORD)virtual_int_10h)+8);

	/* register miniVDD functions */
	if(DispatchTableLength >= 0x31)
	{
		#include "vxd_vdd_list.h"
	}

	configure_FBHDA();
	vx_lock_init(0); /* .515: also without the registry key (ACCEL_PRIVLOCK default 1) */
	{extern void VX_lock_table_init(void);VX_lock_table_init();} /* .713: the page-lock table's own semaphore */
 device_ready=1;

	critical_section_leave();
	dbg_printf("Device_Init_proc DONE\n");
	/* v10.329: the VxD's memory log (VX_IOCTL_LOG) keeps what start-up wrote only with ACCEL_DEBUG_LOG = 1; otherwise it is emptied here and
	 * nothing more is written (a start-up that fails returns above with its log kept) */
	{extern void VX_log_enable(unsigned long on); DWORD lg = 0; RegReadConf(HKEY_LOCAL_MACHINE, reg_path, "ACCEL_DEBUG_LOG", &lg); VX_log_enable(lg);}
	dbg_printf("Address=0x%lX\n", port_info);
 return TRUE;
}
#undef VDDFUNC
#undef VDDNAKED

static DWORD io_open_cnt = 0;

/* process user space (PM32, RING-3) call */
#include "vx_native3d.h"
#include "vx_ring.h"
#include "vx_smp.h" /* v10.434 */
/* .877: SPD875 hard-coded on (live A/B, .876: 0.2-0.8% faster on the VX855 and VX900); its BC 47A000x and 44B bit 23 gone */
/* .880 (CRITIQUE_R12_878 S53, S55-S67): the speed items' live switches, one bit each (all on by default), given to the HAL in the 44B reply's
 * word 3 bits 8-21; BC 0x48N000x item N (0-13; low two bits 0 off, 1 on, 3 read), 0x47F000x all of them (VXREG AB SPD880) */
/* .883 (T882AB): vx_hal_spd880 and the BC codes 48N / 49N / 4AN / 47B / 47D / 47F of the .880-.882 words gone */
/* .883 (T882AB, VX855 +1.61%, VXG_HW +11.4%): SPD878 hard-coded on (its switch gone; the slot area in 44B word 2 bits 12-31; word 7 bit 23 stays 1) */
static uint32_t vx_read_cr0(void);
#pragma aux vx_read_cr0 = ".386p" "mov eax,cr0" value [eax] modify exact [eax];
/* .856: HWFAST and GLFAST hard-coded on (T854: within 0.3% on all three chips), BC 469000x / 46A000x and 44B word 7 bits 19-20 deleted. .854: CORESPD hard-coded on (T852-T853 flat), BC 468000x and bit 18 deleted. .853: HALFAST and DX8LOAD (466000x, 467000x, bits 16-17) hard-coded by T851 and deleted */
/* v10.432 (board, GTA3 v10.431: DrawPrimitives2 calls of 10 ms and more, the thread not running for most of them, up to 450 ms "after the
 * VxD's exit" in the HAL; 400-900 page-ins a second): the HAL's DLL (code and its shared data, about 1 MB) is kept in memory while a
 * Direct3D process holds it (VX_IOCTL_LOCKMEM). ACCEL_LOCK_HAL (default 1); 0 = never locked. vx_lock_stat: [0] pages locked now,
 * [1] their base, [2] lock requests, [3] refused or failed, [4] releases, [5] handles holding it. */
/* .849 (REVIEW_848C 15b, 23c, 24e): the range is the HAL's packet block (not its image); keyed by vx_hkey (two programs' equal handle
 * values shared one holder: one's close unlocked the other's pages); the reply's word 3 a status: 1 held by this caller, 2 another range
 * held, 3 too many pages or a bad range, 4 no semaphore, 5 a page would not lock, 6 holders full, 7 a bad op. A sole holder's move locks
 * the new range before the old one is let go. vx_lock_why[1..7] counts each refusal (TEXDBG BD 83). */
uint32_t vx_lock_stat[6],vx_lock_why[8];
static DWORD lk_page,lk_n,lk_holder[64],lk_holders; /* v10.466: 64 holders (was 16) */
unsigned long VX_irq_save(void);void VX_irq_restore(unsigned long);
#pragma aux VX_irq_save = "pushfd" "pop eax" "cli" value [eax] modify exact [eax];
#pragma aux VX_irq_restore = "push eax" "popfd" parm [eax] modify exact [];
/* .852 (REVIEW_850C 39d): the range is published first and unlocked after: lk_page / lk_n changed together with interrupts off, the old
 * pages unlocked once nobody can read them as locked (VX_lock_covers reads the pair under VX_irq_save); a submit in between was told
 * unlocked pages were locked and copied a packet that could fault under vx_lock() */
static void lk_set(DWORD pg,DWORD n) {unsigned long f=VX_irq_save();lk_page=pg;lk_n=n;VX_irq_restore(f);}
static void lk_release(void) {const DWORD op=lk_page,on=lk_n;lk_set(0,0);if(on){DWORD i;for(i=0;i<on;i++)_LinPageUnLock(op+i,1,0);vx_lock_stat[4]++;}lk_holders=0;vx_lock_stat[0]=0;vx_lock_stat[1]=0;vx_lock_stat[5]=0;}
static void lk_drop(DWORD hdev) {DWORD k;for(k=0;k<lk_holders;k++)if(lk_holder[k]==hdev){lk_holder[k]=lk_holder[--lk_holders];break;}vx_lock_stat[5]=lk_holders;if(lk_n&&!lk_holders)lk_release();}
void vx_lock(void);void vx_unlock(void); /* vx855_2d.c */
/* .706 (a review of .703): the page-lock table under a lock: _LinPageLock can block (a page brought in), and another thread's request or
 * handle close could then run halfway through this one (two locks of the range, a holder lost, pages left locked).
 * .713 (VX800 hand-off, the .515 order): not the engine lock: _LinPageLock under it took the engine lock before whatever _LinPageLock
 * waits for (the system critical section while a page comes in), the reverse of .515's order (the critical section, then the engine
 * lock: GDI's stretches and transfers): an AB-BA deadlock. The table has its own semaphore (lkt_sem, one token), taken with neither the
 * critical section nor the engine lock held (the ioctl and the handle close come with neither), and nothing else is taken under it but
 * _LinPageLock / _LinPageUnLock. No semaphore (its creation failed): the engine lock, as .706. */
static ULONG lkt_sem;
static ULONG cache_sem; /* .900L (R18_900K O02 B4): a cache-type test's change and its owner set (and a close's restore) as one: with neither lock nor critical section held (the ioctl and the close come with none) */
void VX_lock_table_init(void) {if(!lkt_sem)lkt_sem=Create_Semaphore(1);if(!cache_sem)cache_sem=Create_Semaphore(1);if(!gamma_sem)gamma_sem=Create_Semaphore(1);}
static void cache_take(void) {if(cache_sem)Wait_Semaphore(cache_sem,BLOCK_SVC_INTS|BLOCK_THREAD_IDLE);}
static void cache_give(void) {if(cache_sem)Signal_Semaphore(cache_sem);}
/* .725 (review of .723): without its semaphore the table is not used at all. The engine lock as a fallback brought back the AB-BA order
 * .713 removed (a page lock may wait for the system critical section); a refused LOCKMEM only leaves the HAL's pages unlocked */
static void lkt_take(void) {Wait_Semaphore(lkt_sem,BLOCK_SVC_INTS|BLOCK_THREAD_IDLE);}
static void lkt_give(void) {Signal_Semaphore(lkt_sem);}
static int lk_lock(DWORD page,DWORD np) {DWORD i;for(i=0;i<np;i++)if(!_LinPageLock(page+i,1,0))break;if(i==np)return 1;while(i--)_LinPageUnLock(page+i,1,0);return 0;} /* v10.435: all or nothing */
void VX_lock_request(DWORD op,DWORD a,DWORD n,DWORD hkey,DWORD *out) {
 DWORD page=a>>12,np=n?((a+n-1)>>12)-page+1:0,k,held=0,st=0;
 if(!lkt_sem){vx_lock_stat[3]++;vx_lock_why[4]++;out[0]=0;out[1]=0;out[2]=0;out[3]=4;return;} /* .725 */
 if(op==1){extern void VX3DN_note3d(void);VX3DN_note3d();} /* .853 (REVIEW_852B 43a): a page lock is a 3D request (.818 F3); .900L: before the table's semaphore (it takes the engine lock now, R18_900K M02ge B3) */
 lkt_take();
 if(op==1){vx_lock_stat[2]++;
  if(a<0x80000000UL||a+n<a||a+n>0xC0000000UL||!np||np>2048)st=3; /* .560: 2,048 pages */
  else if(lk_n&&(lk_page!=page||lk_n!=np)&&!(lk_holders==1&&lk_holder[0]==hkey))st=2; /* v10.466: another range while another handle holds it */
  else{
   if(lk_n&&(lk_page!=page||lk_n!=np)){ /* the sole holder moves it: the new range locked first (.849, 24e M39: a failed move left nothing) */
    if(lk_lock(page,np)){DWORD i;const DWORD op=lk_page,on=lk_n;lk_set(page,np);for(i=0;i<on;i++)_LinPageUnLock(op+i,1,0);vx_lock_stat[4]++;vx_lock_stat[0]=np;vx_lock_stat[1]=a&~4095UL;} /* .852 (39d): the new range published, then the old unlocked */
    else st=5;}
   else if(!lk_n){if(lk_lock(page,np)){lk_set(page,np);vx_lock_stat[0]=np;vx_lock_stat[1]=a&~4095UL;}else st=5;}
   if(!st&&lk_n){for(k=0;k<lk_holders;k++)if(lk_holder[k]==hkey)held=1;if(!held){if(lk_holders<64)lk_holder[lk_holders++]=hkey;else st=6;}vx_lock_stat[5]=lk_holders;}
   if(!st)st=1;}
  if(st!=1){vx_lock_stat[3]++;vx_lock_why[st]++;}}
 else if(op==0){lk_drop(hkey);st=1;}
 else{st=7;vx_lock_why[7]++;vx_lock_stat[3]++;} /* .881 (CRITIQUE_R12_880 R10-159): counted as refused too, as the other refusals; .849 (24e M41): an unknown op answered as refused, not with the current lock */
 {const DWORD o0=lk_n,o1=lk_page<<12,o2=lk_holders;lkt_give();out[0]=o0;out[1]=o1;out[2]=o2;out[3]=st;} /* .880 (R10-120): the caller's buffer written after the semaphore (the .820 rule) */
}
int VX_lock_covers(uint32_t a,uint32_t n) {DWORD pg,np;{unsigned long f=VX_irq_save();pg=lk_page;np=lk_n;VX_irq_restore(f);} /* .852 (39d): the pair read together */return np&&a>=(pg<<12)&&a<((pg+np)<<12)&&n<=((pg+np)<<12)-a;} /* .849 (14f): inside the locked range (read without lkt_sem: a range let go meanwhile is its holder's to drop at its close) */
void VX_lock_close(DWORD hdev) {if(!lkt_sem)return;lkt_take();if(lk_holders)lk_drop(hdev);lkt_give();} /* .725: nothing held without it */
/* v10.434: the sampler sees whether the render thread is inside this call, while it is on. v10.439 (board, v10.438: "in the VxD" 87 ms of
 * a 132 ms gameplay frame, more than DrawPrimitives2 and Blt together): each thread inside has its own entry in the sampler's table
 * (VX_smp_enter / VX_smp_leave: depth and waits), nothing tied to which thread is the render thread; the render thread's time inside is
 * also measured (TSC). */
static DWORD __stdcall Device_IO_Control_body(DWORD vmhandle, struct DIOCParams *params);
/* .837 (the advisor's MASTER_836D C-10): a request's handle with its process. Windows 98 hands each process its own handle values, so two
 * programs at once can hold the same hDevice: one's 3D bench benched the other, and either's close ended it. The give-up guard, the query
 * and the Lock brackets key on this (set per request, given at the close); the lock and sampler tables keep hDevice (their own pairs). */
static DWORD vx_inj_proc[3],vx_inj_t[3]; /* .900L (R18_900K O02 B2, B3): vx_inj_t, when each was armed: a one-shot older than VX_INJ_MS fires for nobody (its process may be gone and its ID reused) */
#define VX_INJ_MS 30000UL
#define VX_INJ_MINE(k,tag) ((tag)==vx_inj_proc[k]&&(DWORD)(Get_System_Time()-vx_inj_t[k])<VX_INJ_MS) /* .890 (CRITIQUE_R15D_888 R10-313): the process that armed each one-shot test injection ([0] the exclusive-mode refusal, [1] the flip without a blank, [2] the lost flip): a one-shot fires only for its own process (the HAL in it uses its own handle, so not the handle) */
/* .900L (R18_900K O01 B9): each open handle (its handle and process) its own key, given at its first call from a counter (top bit set)
 * and freed at its close: the hash of the two could give two pairs one key (one lock holder, one give-up owner for two programs). Past
 * VX_HK_N handles open at once the hash again (top bit clear: never one of the counter's keys). The table under VX_irq_save (ring 0 of
 * one processor; a few entries, the latest first found) */
#define VX_HK_N 128
static struct {DWORD dev,proc,key;} hk_tab[VX_HK_N];static DWORD hk_n,hk_next;
static DWORD vx_hkey(const struct DIOCParams *p) {
 const DWORD dev=p->hDevice,proc=p->tagProcess;DWORD i,k;unsigned long f=VX_irq_save();
 for(i=0;i<hk_n;i++)if(hk_tab[i].dev==dev&&hk_tab[i].proc==proc){k=hk_tab[i].key;VX_irq_restore(f);return k;}
 if(hk_n<VX_HK_N){k=0x80000000UL|(++hk_next&0x7FFFFFFFUL);hk_tab[hk_n].dev=dev;hk_tab[hk_n].proc=proc;hk_tab[hk_n].key=k;hk_n++;VX_irq_restore(f);return k;}
 VX_irq_restore(f);
 k=(dev^(proc*0x9E3779B1UL))&0x7FFFFFFFUL;return k?k:1UL;
}
static void vx_hkey_drop(const struct DIOCParams *p) {DWORD i;unsigned long f=VX_irq_save();for(i=0;i<hk_n;i++)if(hk_tab[i].dev==p->hDevice&&hk_tab[i].proc==p->tagProcess){hk_tab[i]=hk_tab[--hk_n];break;}VX_irq_restore(f);}
static DWORD __stdcall Device_IO_Control_in(DWORD vmhandle, struct DIOCParams *params);
DWORD __stdcall Device_IO_Control_proc(DWORD vmhandle, struct DIOCParams *params)
{	/* E776 (VXD-7): the request's handle kept by thread for the length of the call */
	extern uint32_t VX_hdev_set(uint32_t);extern void VX_hdev_clear(uint32_t);DWORD rc;uint32_t f;
	f=VX_hdev_set(vx_hkey(params));rc=Device_IO_Control_in(vmhandle,params);VX_hdev_clear(f);return rc; /* .837 (C-10): the handle and its process */
}
/* E776: one caller at a time for a request whose buffers are copied (xchg: atomic) */
static uint32_t vx_tas(volatile uint32_t *p);
#pragma aux vx_tas = "mov eax,1" "xchg eax,[edx]" parm [edx] value [eax] modify exact [eax];
static DWORD __stdcall Device_IO_Control_in(DWORD vmhandle, struct DIOCParams *params)
{
	extern uint32_t vx_smp_active(void);extern void VX_smp_enter(uint32_t *,uint32_t *);extern void VX_smp_leave(uint32_t,uint32_t,uint32_t);uint32_t s,t0,rc;
	if(!vx_smp_active())return Device_IO_Control_body(vmhandle,params);
	{extern volatile uint32_t vx_smp_ph;extern int VX_smp_on_render(void);uint32_t o=vx_smp_ph,c=params->dwIoControlCode; /* .520: the sampler's phase for the call */
	 /* .881 (CRITIQUE_R12_880 R10-158): the phase is the render thread's: set and put back only by its calls (the submits, which make their
	  * thread the render thread, and any other call from that thread); VXD3DMON's calls during a game's SUBMITN marked the render thread's
	  * samples "call", and calls ending out of order left a stale phase */
	 /* .900L (R18_900K O01 B10, O01ge B3): two submitting threads: only the render thread's calls (or a submit while there is none yet) set
	  * the phase, and the old one is put back only if the phase is still the one this call set (a call ending out of order left a stale one) */
	 extern volatile uint32_t vx_smp_render;
	 const int mine=VX_smp_on_render()||((c==VX_IOCTL_3DN_SUBMITN||c==VX_IOCTL_3DN_SUBMIT)&&!vx_smp_render);
	 const uint32_t set=c==VX_IOCTL_3DN_SUBMITN?VX_SMP_PH_SUBMIT:c==VX_IOCTL_3DN_SUBMIT?VX_SMP_PH_SINGLE:VX_SMP_PH_CALL;
	 if(mine)vx_smp_ph=set;
	 VX_smp_enter(&s,&t0);rc=Device_IO_Control_body(vmhandle,params);VX_smp_leave(s,t0,c);if(mine&&vx_smp_ph==set)vx_smp_ph=o;return rc;}
}
/* .737 (review audit #6): a caller's buffer must lie in user memory (below the system arena at 0xC0000000, not in the first page, not
 * wrapping): one test for every call's buffers (DeviceIoControl's in and out, and the DRV's requests through the PM entry).
 * A NULL with no length passes (each call tests its own) */
static int vx_user(DWORD a,DWORD n) {if(!a)return 1;return a>=0x1000UL&&a<0xC0000000UL&&n<=0xC0000000UL-a;}
static DWORD __stdcall Device_IO_Control_body(DWORD vmhandle, struct DIOCParams *params)
{
	DWORD *inBuf  = (DWORD*)params->lpInBuffer;
	DWORD *outBuf = (DWORD*)params->lpOutBuffer;
	DWORD rc = 1;
 if(params->dwIoControlCode!=DIOC_OPEN&&params->dwIoControlCode!=DIOC_CLOSEHANDLE&&
    (!vx_user((DWORD)inBuf,params->cbInBuffer)||!vx_user((DWORD)outBuf,params->cbOutBuffer)))return 87; /* lpcbBytesReturned not tested: VWIN32 may give its own */
 /* Diagnostics and an explicitly armed, fixed offscreen GPU test only. .870 (SPD870, CRITIQUE_R9_868 S11): the switch below has exactly
  * these cases and answers 50 at its default, so the list is not walked first (one test of 27 for every call) */
 /* .872: SPD870 hard-coded (T870 flat): the allowlist is not walked; the switch below has exactly its 27 cases and answers 50 at its default */
	
	//Begin_Critical_Section(0);
	
	//dbg_printf("I%x\n", params->dwIoControlCode);
	
	switch(params->dwIoControlCode)
 {
  case VX_IOCTL_3DN_INFO:
   if(!outBuf||params->cbOutBuffer<sizeof(vx3dn_info)||!params->lpcbBytesReturned)return 87;
   {extern void VX3DN_info_request(vx3dn_info*);VX3DN_info_request((vx3dn_info*)outBuf);}*(DWORD*)params->lpcbBytesReturned=sizeof(vx3dn_info);return 0; /* .820 (B2) */
  case VX_IOCTL_3DN_SUBMIT:
   if(!inBuf||params->cbInBuffer!=sizeof(vx3dn_packet)||!outBuf||params->cbOutBuffer<4||!params->lpcbBytesReturned)return 87;
   {extern void VX_smp_set_render(void);VX_smp_set_render();} /* v10.434; v10.437; .849 (23e M19): after the size checks (a refused call became the render thread) */ /* E776 (outside audit, VXD-5): v10.149's short packet no longer taken (nothing sends it; its copy ran the whole submit under the engine lock) */
   {extern void VX3DN_io_mark(uint32_t *o,int at_exit);uint32_t io[4];const int stamps=params->cbOutBuffer>=20;if(stamps)VX3DN_io_mark(io,0); /* v10.414; .820 (outside review of 818B, S1): the stamps (two time stamps, two thread run times) only when the caller asks for them (the HAL: its profile or slow-call record on) */
   outBuf[0]=VX3DN_submit((const vx3dn_packet*)inBuf);
   if(stamps){VX3DN_io_mark(io,1);outBuf[1]=io[0];outBuf[2]=io[1];outBuf[3]=io[2];outBuf[4]=io[3];*(DWORD*)params->lpcbBytesReturned=20;return 0;}}
   *(DWORD*)params->lpcbBytesReturned=4;return 0;
  case VX_IOCTL_3DN_SUBMITN: /* v10.275 */
   {extern uint32_t VX3DN_submit_batch(const vx3dn_packet *,uint32_t,uint32_t *);typedef char vx_pk_size_shift[sizeof(vx3dn_packet)==32864U?1:-1];uint32_t n=params->cbInBuffer<0x7FFF0000UL?(params->cbInBuffer+4480UL)>>15:0,done=0; /* .862 (REVIEW_860F 67t): no DIV; exact n for every multiple of 32,864 up to 32 (.877: 32,768 n + 96 n + 4,480, under 32,768 for n <= 32; .875: 32,756, - 12 n; .862-.874 32,628: - 140 n), and anything else fails the multiply test below */
    if(!inBuf||!n||n>VX3DN_BATCH_MAX||params->cbInBuffer!=n*sizeof(vx3dn_packet)||!outBuf||params->cbOutBuffer<8||!params->lpcbBytesReturned)return 87;
    {extern void VX_smp_set_render(void);VX_smp_set_render();} /* v10.434; .849 (23e M19): after the checks */
    {extern void VX3DN_io_mark(uint32_t *o,int at_exit);uint32_t io[4];const int stamps=params->cbOutBuffer>=32;if(stamps)VX3DN_io_mark(io,0); /* v10.414; .820 (S1): as SUBMIT; .878: 32 bytes (words 2-3 the slot mask) */
    outBuf[0]=VX3DN_submit_batch((const vx3dn_packet*)inBuf,n,&done);outBuf[1]=done;
    /* .878 (SPD878): words 2-3, the HAL's slots still read (bit k = slot k: vx_native3d_vxd.c VX3DN_hs_busy), for a caller that asks 16
     * bytes or more; the stamps (.820) moved to words 4-7, for 32 (the OpenGL ICD and VXCRASH ask 8) */
    if(params->cbOutBuffer>=16){extern void VX3DN_hs_busy(uint32_t *);VX3DN_hs_busy((uint32_t*)(outBuf+2));}
    if(stamps){VX3DN_io_mark(io,1);outBuf[4]=io[0];outBuf[5]=io[1];outBuf[6]=io[2];outBuf[7]=io[3];*(DWORD*)params->lpcbBytesReturned=32;return 0;}}
    *(DWORD*)params->lpcbBytesReturned=params->cbOutBuffer>=16?16:8;return 0;}
  case VX_IOCTL_SAMPLE: /* v10.434 */
   if(!inBuf||!outBuf||!params->lpcbBytesReturned)return 87;
   {extern DWORD VX_smp_ioctl(const DWORD *,DWORD,DWORD *,DWORD,DWORD);*(DWORD*)params->lpcbBytesReturned=VX_smp_ioctl(inBuf,params->cbInBuffer,outBuf,params->cbOutBuffer,vx_hkey(params));} /* .849 (17b): vx_hkey */
   return 0;
  case VX_IOCTL_LOCKMEM: /* v10.432 */
   if(!inBuf||params->cbInBuffer<12||!outBuf||params->cbOutBuffer<16||!params->lpcbBytesReturned)return 87;
   VX_lock_request(inBuf[0],inBuf[1],inBuf[2],vx_hkey(params),outBuf); /* .849 (23c): the handle with its process */*(DWORD*)params->lpcbBytesReturned=16;return 0;
  case VX_IOCTL_3DN_QUERY: /* v10.315: occlusion count */
   if(!inBuf||params->cbInBuffer<4||(params->cbInBuffer>4&&params->cbInBuffer<8)||!outBuf||params->cbOutBuffer<8||!params->lpcbBytesReturned)return 87; /* .850 (REVIEW_849A 25c): exactly 4 (the legacy form, owner 1) or at least 8 */
   {uint32_t n=0;outBuf[0]=VX3DN_query(inBuf[0],params->cbInBuffer>=8?inBuf[1]:1,&n);outBuf[1]=n;} /* v10.322: the owner; .737: and its handle */
   *(DWORD*)params->lpcbBytesReturned=8;return 0;
  case VX_IOCTL_3DN_TEXDBG: /* v10.174 */
   if(!inBuf||params->cbInBuffer<4||!outBuf||params->cbOutBuffer<32||!params->lpcbBytesReturned)return 87;
   {DWORD tin[16],k,nb=params->cbInBuffer/4;if(nb>16)nb=16;for(k=0;k<nb;k++)tin[k]=inBuf[k];for(;k<16;k++)tin[k]=0;inBuf=tin; /* .728 (outside review #16): the request
    * read once from the caller's memory (it was read again for every test below, 22 places; a caller changing it during the call saw mixed answers) */
   {const uint32_t q=inBuf[0]; /* v10.232: a debug switch can change what the emitter sends: the state cache starts over; v10.389: not for 0xBD (read every frame);
    * v10.476: nor for the other codes that only read or clear counters or turn the profile's clock on or off (BC's reads, BA/BB, B8/B9,
    * C8/C9, 6C-6E, 75): each tool's reading made the next packet send its whole state again, in the middle of what it measured */
    /* .849 (REVIEW_848C 16g, 23e M20): inverted: the state is forgotten only for the codes that can change what the engine holds (C7, the
     * command block probe), under the engine lock; every other code reads or clears counters, and the switches left (BC 463000x) start
     * their own state generation. The list of exemptions had been patched three times as tools read new counters */
    (void)q;} /* .852 (39m): C7's forget is VX3DN_cmd_probe's own (done twice) */
    /* v10.479 (review): and the last reads: 34 dither, 52-54 set-up, 64-68 latencies, 71 recoveries, 74 burst, 7A posted, 7C idle, A3 fetch,
     * A5 2D loss, B5-B7 stencil, CE / F3 / F4 switches, E0-EF the hung group */
    /* v10.477: the rest of the read and read-and-clear codes (76/77 the profile counters, A4 the fetcher's, A8/A9 the state cache's, AC/AD the
     * submits', B0/B1 the strips', BE/BF the frames', C0/C1 the batches'): VXD3DMON's A/B read 76 and B8 every 2 s, each period started with
     * the whole state sent again */
   /* .530: the switches and probes (00-08, 20-23, 30-33, 40-44, 48-4C, 50-51, 58-5F, 60-63, 71, 72-73, 78-79, 81-A0, A1-A2, A6-A7, AA-AB, AE-AF,
    * B2-B4, CA-CD, F0-F2) removed: their values fixed at the board's defaults; the reads and counters below stay */
    /* .530: 6C/6D (the profile on and off) and BC A2/A3 (the command words by part) are development hooks: DELETE WHEN DEVELOPMENT IS FINISHED */
   {extern volatile uint32_t vx_prof;uint32_t q=inBuf[0]; /* v10.329: the profile on (6C, or a request that clears one: the test programs and VXGL_LOG measure from there) or off (6D) */
    if(q==0x6C||q==0x68||q==0x77||q==0xA4||q==0xA9||q==0xAD||q==0xB0||q==0xC1||q==0xC9||q==0xB9)vx_prof=1;else if(q==0x6D)vx_prof=0;}
   {int k;for(k=0;k<8;k++)outBuf[k]=0;}
   if(inBuf[0]>=0x6C&&inBuf[0]<=0x6E){extern volatile uint32_t vx_prof;outBuf[0]=0x6E;outBuf[1]=vx_prof;} /* v10.329: 6E reads */
   if(inBuf[0]==0x75){extern unsigned long vx_chip_id,vx_chip_fb_cfg,vx_chip_mmio_cfg;extern int VX_chip_accel(void);outBuf[0]=0x75;outBuf[1]=DRV_VER_BUILD; /* v10.214: the VxD's build number */
    outBuf[2]=vx_chip_id;outBuf[3]=vx_chip_fb_cfg|(vx_chip_mmio_cfg<<8);{extern int VX_chip_2d(void);outBuf[4]=(DWORD)(VX_chip_accel()?1:0)|(DWORD)(VX_chip_2d()?2:0);} /* .601: bit 0 the 3D engine used, bit 1 the 2D engine */outBuf[5]=vx_status.bar0;outBuf[6]=vx_status.bar1;outBuf[7]=vx_status.stage|(vx_status.failure<<8);} /* .579: the device, its BARs' configuration offsets and bases, whether the engines are used, the bring-up stage and failure */
   if(inBuf[0]==0x74){outBuf[0]=0x74;outBuf[1]=DRV_VER_BUILD;outBuf[2]=DRV_VER_LETTER;outBuf[3]=DRV_VER_SUB;} /* .900A (the owner: .900 the release, its builds lettered A - Z until
    * released): the build and its letter (1 = A .. 26 = Z, 0 none), beside 0x75's number (read raw by many testers) */
   if(inBuf[0]==0x7C){extern uint32_t vx3dn_idle_stable;outBuf[0]=0x7C;outBuf[1]=vx3dn_idle_stable;} /* v10.221: idle reads */
   if(inBuf[0]>=0x64&&inBuf[0]<=0x68){extern void VX3DN_lat(uint32_t,uint32_t *);VX3DN_lat(inBuf[0],(uint32_t*)outBuf);} /* v10.321: latency distributions (vx_native3d_vxd.c) */
   if(inBuf[0]==0x76||inBuf[0]==0x77){extern uint32_t vx3dn_prof[8];int k;const DWORD op=inBuf[0];uint32_t sn[7];{const unsigned long fs=VX_irq_save();for(k=0;k<7;k++)sn[k]=vx3dn_prof[k];if(op==0x77){for(k=0;k<8;k++)vx3dn_prof[k]=0;vx_clr_stat[0]++;}VX_irq_restore(fs);} /* .900L (R18_900K O02 B12): read and cleared as one, written out after */
    outBuf[0]=op;for(k=0;k<7;k++)outBuf[1+k]=sn[k];} /* v10.220: profile; .668: the clears counted */
   if(inBuf[0]==0xA3||inBuf[0]==0xA4){extern volatile uint32_t vx3dn_fetch,vx3dn_async;extern uint32_t vx3dn_fetch_stat[6];extern volatile unsigned long vx3dn_cmd_off;int k;
    {uint32_t sn[6];const DWORD op=inBuf[0];{const unsigned long fs=VX_irq_save();for(k=0;k<6;k++)sn[k]=vx3dn_fetch_stat[k];if(op==0xA4)for(k=0;k<6;k++)vx3dn_fetch_stat[k]=0;VX_irq_restore(fs);} /* .900L (O02 B12) */
    outBuf[0]=vx3dn_fetch?0xA1:0xA2;for(k=0;k<5;k++)outBuf[1+k]=sn[k];outBuf[6]=vx3dn_cmd_off;outBuf[7]=(vx3dn_async?0x80000000UL:0)|(sn[5]&0x7FFFFFFFUL);}} /* v10.231: [7] bit 31 async, the rest draws left running */ /* v10.228: fetch on/off, statistics, block offset */
   if(inBuf[0]==0xB0||inBuf[0]==0xB1){extern uint32_t vx3dn_strip_stat[3];int k;const DWORD op=inBuf[0];uint32_t sn[3];{const unsigned long fs=VX_irq_save();for(k=0;k<3;k++)sn[k]=vx3dn_strip_stat[k];if(op==0xB0)for(k=0;k<3;k++)vx3dn_strip_stat[k]=0;VX_irq_restore(fs);} /* .900L (O02 B12) */
    outBuf[0]=0xAE;outBuf[1]=1; /* .849: strips always by the engine */for(k=0;k<3;k++)outBuf[2+k]=sn[k];} /* v10.236: AE/AF strips on/off; B0 reads and clears, B1 only reads: strip runs, strip vertices, list runs */
   if(inBuf[0]==0xBE||inBuf[0]==0xBF){extern uint32_t vx_frame_stat[16],vx_frame_worst[8][3];extern volatile unsigned long vx_flip_async;uint32_t i=params->cbInBuffer>=8?inBuf[1]:0,k; /* v10.384: frame timing; BF reads and clears */
    for(k=0;k<8;k++)outBuf[k]=0;outBuf[0]=0xBE;outBuf[1]=i;
    if(i<3)for(k=0;k<6&&i*6+k<16;k++)outBuf[2+k]=vx_frame_stat[i*6+k];
    else if(i<11){outBuf[2]=vx_frame_worst[i-3][0];outBuf[3]=vx_frame_worst[i-3][1];outBuf[4]=vx_frame_worst[i-3][2];}
    else if(i==11)outBuf[2]=vx_flip_async;
    else if(i==12){extern uint32_t vx3dn_rw[6];for(k=0;k<5;k++)outBuf[2+k]=vx3dn_rw[k];outBuf[7]=0x837UL;} /* .837B: word 7 marks the counts (an older VxD echoes 12 with zeros) */ /* .837: the writer's waits for ring room (vx_native3d_vxd.c) */
    if(inBuf[0]==0xBF){extern uint32_t vx3dn_rw[6];vx_clr_stat[1]++;for(k=0;k<6;k++)vx3dn_rw[k]=0;for(k=0;k<16;k++)vx_frame_stat[k]=0;for(k=0;k<8;k++)vx_frame_worst[k][0]=vx_frame_worst[k][1]=vx_frame_worst[k][2]=0;}}
   if(inBuf[0]==0xBD){extern uint32_t vx3dn_sv_worst[8][10],vx3dn_sv_count;uint32_t i=params->cbInBuffer>=8?inBuf[1]:0,k; /* v10.388: slow batch calls */
    for(k=0;k<8;k++)outBuf[k]=0;outBuf[0]=0xBD;outBuf[1]=i;
    if(i==8)outBuf[2]=vx3dn_sv_count;else if(i<8)for(k=0;k<6;k++)outBuf[2+k]=vx3dn_sv_worst[i][k];else if(i>=0x10&&i<0x18){outBuf[2]=vx3dn_sv_worst[i-0x10][6];outBuf[3]=vx3dn_sv_worst[i-0x10][7];outBuf[4]=vx3dn_sv_worst[i-0x10][8];outBuf[5]=vx3dn_sv_worst[i-0x10][9];}
    else if(i==0x81){DWORD di[32];outBuf[2]=Get_Thread_Exec_Time(Get_Cur_Thread_Handle());outBuf[3]=Get_System_Time();/* (16 dwords the DDK's DemandInfoStruc, zeroed by vx_demand_info; room to spare) */vx_demand_info(di);outBuf[4]=di[6];outBuf[5]=di[7];} /* .525: [4] the VMM's page faults, [5] page-ins (the HAL reads them with the run time, every 16th call) */
    else if(i==0x82){extern uint32_t vx_lock_stat[6];for(k=0;k<6;k++)outBuf[2+k]=vx_lock_stat[k];}
    else if(i==0x83){extern uint32_t vx_lock_why[8];for(k=0;k<6;k++)outBuf[2+k]=vx_lock_why[k+2];} /* .849 (15b): the lock's refusals by reason: [2] another range, [3] size, [4] no semaphore, [5] a page, [6] holders, [7] op */ /* v10.433: the HAL lock (VX_IOCTL_LOCKMEM) */ /* v10.389: the caller's run time and the time (ms) */
    else if(i>=0x20&&i<0x30){extern uint32_t vx3dn_ss_worst[8][8];for(k=0;k<4;k++)outBuf[2+k]=vx3dn_ss_worst[(i-0x20)&7][(i>=0x28?4:0)+k];} /* v10.393: slow single submits */
    else if(i==0x30){extern uint32_t vx3dn_ss_count;outBuf[2]=vx3dn_ss_count;}
    else if(i==0x80){extern uint32_t vx3dn_ss_worst[8][8],vx3dn_ss_count;vx3dn_sv_count=0;for(k=0;k<80;k++)vx3dn_sv_worst[k/10][k%10]=0;vx3dn_ss_count=0;for(k=0;k<64;k++)vx3dn_ss_worst[k/8][k%8]=0;}}
   if(inBuf[0]==0xBC){extern uint32_t vx3dn_rhang[2][6],vx3dn_rhang_trace[64][10],vx3dn_rhang_words[1024],vx3dn_rhang_wn[4],vx3dn_rhang_ok,vx3dn_rf_stat[6];
    uint32_t i=params->cbInBuffer>=8?inBuf[1]:0,k; /* v10.383: the ring's first hang: 0-1 its header, 2-65 the groups kicked before it (oldest first), 66-73 the words of the group after the fence; 0x80 the fence counters */
    for(k=0;k<8;k++)outBuf[k]=0;outBuf[0]=0xBC|(vx3dn_rhang_ok<<8);outBuf[1]=i;
    if(i<2)for(k=0;k<6;k++)outBuf[2+k]=vx3dn_rhang[i][k];
    else if(i<66)for(k=0;k<6;k++)outBuf[2+k]=vx3dn_rhang_trace[i-2][k];
    else if(i<74)for(k=0;k<6;k++)outBuf[2+k]=vx3dn_rhang_words[(i-66)*6+k];
    else if(i==0x85){extern uint32_t vx3dn_dq_stat[2],vx_flip_two[8],vx3dn_fr_two,vx3dn_fr_late,vx3dn_xr_late;outBuf[2]=vx3dn_dq_stat[0];outBuf[3]=vx3dn_dq_stat[1];outBuf[4]=vx_flip_two[2]|(vx_flip_two[0]<<8);outBuf[5]=vx3dn_fr_two;outBuf[6]=vx3dn_fr_late;outBuf[7]=vx3dn_xr_late;} /* .695: [4] bit 0 IGA2 shows this frame buffer, bit 1 IGA2 alone (panel), bits 8-15 CR6A, 16-23 CR36; [5] ring flips that moved IGA2 too; [6] ring-flip waits past 100 ms whose flip had run; [7] ring groups that finished while the hang record sampled */ /* .688: the display FIFO registers written again after a reset; how many read different after it */
    else if(i>=0x82&&i<=0x84){extern uint32_t vx3dn_rhang_disp[18];for(k=0;k<6;k++)outBuf[2+k]=vx3dn_rhang_disp[(i-0x82)*6+k];}
    else if(i==0x81)for(k=0;k<4;k++)outBuf[2+k]=vx3dn_rhang_wn[k]; /* v10.386: the two groups' words and starts */
    else if(i>=0x100&&i<0x140)for(k=0;k<4;k++)outBuf[2+k]=vx3dn_rhang_trace[i-0x100][6+k]; /* v10.386: the groups' first packets */
    else if(i>=0x200&&i<0x200+171)for(k=0;k<6;k++){uint32_t w=(i-0x200)*6+k;outBuf[2+k]=w<1024?vx3dn_rhang_words[w]:0;} /* v10.386: both groups' words (6 a read) */
    /* .612: where the fetcher stood at the first four hangs (vx_native3d_vxd.c stall_note): 500h + k the record's first six words,
     * 510h + k its last two and the count of hangs, 600h + k * 100h + n its words, six a read; 400h-43Fh the display registers
     * 200h-2FCh, four a read, and 440h register 120Ch (the cursor and video stream registers, for VXREG: what a game leaves behind) */
    else if(i>=0x500&&i<0x504){extern uint32_t vx3dn_stall[4][8];for(k=0;k<6;k++)outBuf[2+k]=vx3dn_stall[i-0x500][k];}
    else if(i>=0x510&&i<0x514){extern uint32_t vx3dn_stall[4][8],vx3dn_stall_n;outBuf[2]=vx3dn_stall[i-0x510][6];outBuf[3]=vx3dn_stall[i-0x510][7];outBuf[4]=vx3dn_stall_n;}
    else if(i>=0x600&&i<0xA00){extern uint32_t vx3dn_stall_w[4][1024];uint32_t r=(i-0x600)>>8,n=(i&0xFFUL)*6;for(k=0;k<6;k++)outBuf[2+k]=n+k<1024?vx3dn_stall_w[r][n+k]:0;}
    else if(i==0xC00){extern uint32_t VX3DN_probe_reset(void);outBuf[2]=VX3DN_probe_reset();} /* .619: VXREG RESET */
    else if(i>=0xA00&&i<0xC00){extern uint32_t vx3dn_rst_snap[2][198];uint32_t w=(i>>8)-0xA,n=(i&0xFFUL)*6;for(k=0;k<6;k++)outBuf[2+k]=n+k<198?vx3dn_rst_snap[w][n+k]:0;}
    else if(i>=0x400&&i<0x410){extern uint32_t VX3DN_peek(uint32_t);for(k=0;k<4;k++)outBuf[2+k]=VX3DN_peek(0x200UL+(i-0x400)*16UL+k*4UL);}
    else if(i==0x450){extern uint32_t vx3dn_lift[4],vx3dn_gave_up;extern int VX3DN_benched_me(void);outBuf[2]=vx3dn_lift[0];outBuf[3]=vx3dn_lift[1];outBuf[4]=vx3dn_lift[2];outBuf[5]=vx3dn_lift[3];outBuf[6]=vx3dn_gave_up;outBuf[7]=(uint32_t)VX3DN_benched_me();} /* .740: AD's counts (VXCRASH, VXREG); .831B: 7 the asking handle benched */
    else if(i==0x451){extern uint32_t vx3dn_giveup_guard[6];int k;for(k=0;k<6;k++)outBuf[2+k]=vx3dn_giveup_guard[k];}
    else if(i>=0x4740000UL&&i<=0x4740003UL){extern uint32_t vx3dn_spd868_n[2];outBuf[2]=1;outBuf[3]=vx3dn_spd868_n[0];outBuf[4]=vx3dn_spd868_n[1];} /* .870: SPD868 hard-coded on: the counters still read (the switch gone) */
    else if(i==0x4760003UL){extern uint32_t vx3dn_slot_refused;outBuf[2]=1;outBuf[3]=0;outBuf[4]=0;outBuf[5]=vx3dn_slot_refused;} /* .872: SPD870 hard-coded (the code kept for its word 5: R9-25's refusals) */
    else if(i==0x452){extern void VX3DN_giveup_state(uint32_t *o);VX3DN_giveup_state((uint32_t*)(outBuf+2));} /* .867 (REVIEW_866B 75c): why a give-up is not lifted: its owner, owner gone, running, mapped, ms since, the asking handle */ /* .831B: the give-up guard (vx_native3d_vxd.c) */
    else if(i==0x4500001UL){extern void VX3DN_test_giveup_out(void);extern uint32_t vx3dn_gave_up;VX3DN_test_giveup_out();outBuf[2]=vx3dn_gave_up;} /* .853 (43a): test only: a give-up owned as one outside a request (VXCRASH run h) */
    else if(i==0x4500000UL){extern void VX3DN_test_giveup(void);extern uint32_t vx3dn_gave_up;VX3DN_test_giveup();outBuf[2]=vx3dn_gave_up;} /* .740: test only: a give-up owned by this handle (VXCRASH run e) */
    else if(i>=0x44C&&i<=0x44F){extern void VX2D_proof(uint32_t,uint32_t *);uint32_t pr[10];VX2D_proof(i-0x44CUL,pr);outBuf[1]=i;outBuf[2]=pr[0]|(pr[1]<<8);for(k=0;k<5;k++)outBuf[3+k]=pr[2+k];if(params->cbOutBuffer>=40){outBuf[8]=pr[8];outBuf[9]=pr[9];}} /* ([8] [9] only for a caller that gave 40 bytes) */ /* .885 (R10-198 / R10-214): 44E the proof's first wait made to run out once, 44F its copy's; [8] engine resets, [9] 1 the reset worked, 2 it failed */ /* [2] result | 2D state << 8, [3-7] vx2d_verify[0-4] */ /* .683: the 2D engine's proof (VXREG GDITEST) */
    else if(i==0x47E0000UL){extern void VX_perf_status(unsigned long *);VX_perf_status((unsigned long*)(outBuf+2));} /* .878 (94d): IA32_PERF_STATUS, the clock now (VXTLP each scene) */
    else if((i&0xFFFFF00CUL)==0x4D00000UL&&((i>>4)&0xFFUL)<32UL&&(SPD6_ALL&(1UL<<((i>>4)&0xFFUL)))){extern uint32_t vx3dn_spd888;const uint32_t b=1UL<<((i>>4)&0xFFUL);if((i&3UL)!=3UL){const unsigned long fs=VX_irq_save();if(i&1UL)vx3dn_spd888|=b;else vx3dn_spd888&=~b;VX_irq_restore(fs);} /* .900L (R18_900K O02 B10): the bit changed whole (two switches at once lost one) */outBuf[2]=(vx3dn_spd888&b)?1UL:0UL;outBuf[3]=vx3dn_spd888;} /* .900M: the word empty (T900L decided every item); .888 (CRITIQUE_887 1): one item of the sixth word (4D0nn0x, nn = item - 123) */
    else if(i>=0x4DF0000UL&&i<=0x4DF0003UL){extern uint32_t vx3dn_spd888;if((i&3UL)!=3UL)vx3dn_spd888=(i&1UL)?SPD6_ALL:0UL;outBuf[2]=vx3dn_spd888==SPD6_ALL?1UL:vx3dn_spd888?2UL:0UL;outBuf[3]=vx3dn_spd888;} /* .888: all of the sixth word (VXREG AB SPD888); 4DF0003 the word */
    else if(i==0x4DF0004UL||i==0x4DF0005UL||i==0x4DF0006UL){extern volatile unsigned long vx_d3d_log;static unsigned long pink_force;if(i!=0x4DF0006UL)pink_force=i&1UL;outBuf[2]=pink_force;outBuf[3]=vx_d3d_log;} /* .900C (the owner's pink draws): 4DF0005 / 4DF0004 force them on / off for testers (VXCKLM) without the log, read by the HAL at each context made; 4DF0006 reads */
    else if(i==0x4E20000UL||i==0x4E20002UL||i==0x4E20004UL){extern volatile unsigned long vx_tnl_test_off;if(i==0x4E20002UL)vx_tnl_test_off=1;else if(i==0x4E20004UL)vx_tnl_test_off=0;outBuf[2]=vx_tnl_test_off;} /* .888 (R10-299): VXTNLOFF's override, the HAL told the driver's T&L is off (read at its next set-up); 4E20000 read, 4E20002 set, 4E20004 cleared; [2] the override */
    else if(i>=0x4E10000UL&&i<=0x4E10004UL){ /* .888 (R10-295): VSYNCOFF, the user's setting (registry, read again at each ask: a program started
      * after it is changed takes it); 4E10000 read, 4E10002 / 4E10003 a tester's override to 0 / 1, 4E10004 the override cleared.
      * [2] in effect, [3] the registry's value, [4] the override (0 none, 1 forced 0, 2 forced 1) */
     static DWORD force; DWORD v = 0;
     if(i == 0x4E10002UL || i == 0x4E10003UL) force = (i & 1UL) ? 2UL : 1UL; else if(i == 0x4E10004UL) force = 0;
     RegReadConf(HKEY_LOCAL_MACHINE, reg_path, "VSYNCOFF", &v);
     outBuf[2] = force ? force - 1UL : (v ? 1UL : 0UL); outBuf[3] = v; outBuf[4] = force;}
    else if(i==0x4B80000UL||i==0x4B90000UL){extern uint32_t vx_flip_noblank_once,vx_flip_noblank,vx_flip_lost_once;{const unsigned long fi=VX_irq_save();if(i==0x4B80000UL){vx_inj_proc[1]=params->tagProcess;vx_inj_t[1]=Get_System_Time();vx_flip_noblank_once=1;}else{vx_inj_proc[2]=params->tagProcess;vx_inj_t[2]=Get_System_Time();vx_flip_lost_once=1;}VX_irq_restore(fi);} /* .900L (O02 B2): the owner and its time before the flag, together */outBuf[2]=1;outBuf[3]=vx_flip_noblank;} /* .885 (VXFLIPF): 4B80000 the next CPU flip as if the blank could not be timed (R10-216), 4B90000 the next flip reset answers LOST (R10-218); [3] flips protected by time */
    else if(i>=0x47C0000UL&&i<=0x47C0003UL){extern uint32_t vx3dn_hs_stat[3];outBuf[2]=1;outBuf[3]=vx3dn_hs_stat[0];outBuf[4]=vx3dn_hs_stat[1];outBuf[5]=vx3dn_hs_stat[2];} /* .883: read only (SPD878 hard-coded); .878: SPD878, live A/B (VXREG AB SPD878); 3-5 the slot packets drawn, masks given, slots busy in the last */
    else if(i==0x44B){extern uint32_t vx3dn_gband;/* .739: ACCEL_D3D_GUARDBAND no longer read (on: T698-T724; mode 2 a loss) */{extern uint32_t vx3dn_hwcull,vx3dn_hs_off,vx3dn_chip900;outBuf[1]=0x44B;outBuf[2]=(vx3dn_hwcull&3UL)|((vx3dn_hs_off&&!vx3dn_chip900)?(vx3dn_hs_off&~0xFFFUL):0UL); /* .878: bits 12-31 the HAL's slot area (0: none) */ /* .850 (29a): bits 16-31 (OpenGL's speed-item mask) gone */ /* .844: bit 2 free (TNCULL always on, its switch gone) */ /* .837: bits 0-1 the engine's back-face cull (vx_native3d.h VX3DN_EXT_CULL) */ /* .835: bits 16-31 OpenGL's speed items turned off (VXPKT GL) (.834's packet limit in bits 0-15 removed). E776: word 2 free (.752's cached boxes deleted); word 7 bit 0 free (E778's CULLF, deleted in E780) */{{extern uint32_t vx3dn_dx8;extern unsigned long vx_chip_id;{extern uint32_t vx3dn_ps,vx3dn_vs;outBuf[7]=(vx3dn_dx8?8UL:0UL)/* .868 (REVIEW_866A 74b): bit 9 free (four-float sets on every chip since .866: the HAL's test of it gone) */ /* .861 (REVIEW_860C 64a): the VX900 too once VXPSQ F's permission is on (a program started after takes it) */ /* .858: bit 9 the wide form's four-float sets (texm3x3vspec): the VX800 and VX855; the VX900 after VXPSQ F (.850-.857: bit 9 was texkill, now taken on every chip) */|(vx3dn_ps?0x40UL:0UL) /* .847: bits 4-5 (RANGE) and 8 (BLOCK) free: the range path always on, the block rejection deleted (T846 9b, 9c) */|(vx3dn_vs?0x80UL:0UL) /* .892 (R10-353): bit 23 free (the HAL no longer tests it) */ /* .878: bit 23 SPD878 */ /* .875: bit 23 SPD875 (SPD873's in .873-.874, SPD872's in .872, SPD871's until .871, SPD869's before); bit 21 free */ /* .860: bit 22 BLEND4 */ /* .859: bit 21 SPD859 (BC 471000x; .858 SPD858, LOCKFAST's until .857) */ /* .851: bits 16-17 the HAL's live A/Bs (BC 466000x, 467000x) */;}}}} /* .768: bit 3 the DirectX 8 DDI (VXREG DX8), bits 4-5 the reworked T&L's range path and tnq_lit (VXREG RANGE) */ /* .767: bit 2 the guard band offered to the runtime (VXREG GBAND) */ /* .844: word 7 bit 1 free again (the second kept set-up always on, VXREG SETUP gone) */ /* .758: word 7 bit 1 free again (the material-only set-up settled on, T757) */ /* .752: word 2 the T&L's cached boxes (0 off, 1 on, 2 counted and checked only), word 7 the HAL's vertex buffers */ /* .749: words 2 and 7 free again (the T&L A/B of .746-.748 settled: T748) */ /* .747: the value itself (2 the serial position kernel, 3 / 4 a triangle-cull kernel) *//* .733: word 2 free again (ACCEL_D3D_IXFUSE settled by T732: on, the VX900 excepted) */{outBuf[3]=(vx3dn_gband?1UL:0UL);} /* .883: bits 1-31 free (the .880-.882 speed words gone) */ /* .882: bits 1-7 the third word */ /* .880: bits 8-21 the speed items; .881: bits 23-31 the second word's S69-S77 (bit 22, S68, unused) */{extern uint32_t vx3dn_ixfuse_n;outBuf[4]=vx3dn_ixfuse_n;}outBuf[5]=1UL; /* bit 0 stays 1; .885: bits 8-13 free (.883's fourth word gone; the fifth is read whole, BC 4CF0003) */{extern volatile uint32_t vx3dn_clear2d_cpu;outBuf[6]=vx3dn_clear2d_cpu;} /* .736: word 6 the clears (or their parts) left to the CPU (VXD3DMON) */ /* .735: word 5 always 1 (ACCEL_D3D_TFOG settled on, T733: fogged GRID 0.4-2.9% faster on all three chips, pictures exact); word 6 free (ACCEL_D3D_TRIM settled on: no difference measured, no hang, 27 words fewer a set-up) */ /* .736: word 7 free (ACCEL_D3D_LCULL removed: T735 6k/6l still 0.9-1.7% slower with it) */} /* .729: word 2 free again (ACCEL_D3D_TNTRI removed: T728, no gain on any chip) */ /* .727: word 2 ACCEL_D3D_TNTRI (tn_draw's triangle loop through tnk_tri, under work; ACCEL_D3D_TNFASTIX removed: T724 showed no difference, the block path always on) */ /* .711: words 4-5 free (ACCEL_D3D_INPLACE .709 and ACCEL_D3D_TNWORD .710, both measured wins on the board and hard-coded on) */ /* .702: 2, the band without its viewport codes (the A/B: does their rejection pay?) */ /* .698: word 3 ACCEL_D3D_GUARDBAND (default 1; 0 where the VxD does not take the guard band) */ /* .682: ACCEL_D3D_TNFASTIX alone
     * (kept while the T681 3DMark fault is found; PRECULL, IXSKIP, PCLGATE, SPECSE and TNPF always on, .680's engine cull and BC 44C removed): read
     * from the registry at the call, VXDDRAW.DLL asks at each program's start */
    else if(i>=0x45C0000UL&&i<=0x45C0003UL){extern uint32_t vx3dn_vs;if((i&3UL)!=3UL)vx3dn_vs=i&1UL;outBuf[2]=vx3dn_vs;} /* .829: vertex shaders (vs.1.1) offered, set live (VXREG VS ON / OFF; 3 reads); off at boot */
    else if(i>=0x45B0000UL&&i<=0x45B0003UL){extern uint32_t vx3dn_ps;if((i&3UL)!=3UL)vx3dn_ps=i&1UL;outBuf[2]=vx3dn_ps;} /* .805: pixel shaders offered, set live (VXREG PS ON / OFF; 3 reads); .806B: code 45B000x (.805 took 459000x, VXREG RANGE's: RANGE 0-3 set the shaders instead and the range switch could no longer be set) */
    else if(i>=0x4580000UL&&i<=0x4580003UL){extern uint32_t vx3dn_dx8;if((i&3UL)!=3UL)vx3dn_dx8=i&1UL;outBuf[2]=vx3dn_dx8;} /* .768 (DX8 DDI): the DirectX 8 DDI set live (VXREG DX8 ON / OFF; 3 reads): the HAL takes it when it is next built (DirectDraw's start, a mode change) */
    else if(i>=0x45A0000UL&&i<=0x45A001FUL){extern uint32_t vx_smp_le[64][2],vx_smp_ln;const uint32_t a=(i&31UL)*2UL;outBuf[2]=vx_smp_ln;outBuf[3]=vx_smp_le[a][0];outBuf[4]=vx_smp_le[a][1];outBuf[5]=vx_smp_le[a+1][0];outBuf[6]=vx_smp_le[a+1][1];} /* E772: the sampler's last 64 samples, two a read (read-only; VXHANG) */
    else if(i==0x456){extern unsigned long vx_640_sync_n;extern unsigned char vx_misc_now(void);outBuf[2]=vx_640_sync_n;outBuf[3]=vx_misc_now();} /* .763B: 640x480 mode sets given negative sync, misc now */
    else if(i==0x4540008UL){extern uint32_t vx3dn_tp_stat[3];outBuf[2]=15;outBuf[3]=vx3dn_tp_stat[0];outBuf[4]=vx3dn_tp_stat[1];outBuf[5]=vx3dn_tp_stat[2];} /* .844: VXVB's read of the texture + program tier's counts; the set-up levels are no longer switches (SETUP gone: T843 4r no difference) */
    else if(i>=0x4550000UL&&i<=0x4550008UL){extern uint32_t vx3dn_miss_field[54];for(k=0;k<6;k++)outBuf[2+k]=vx3dn_miss_field[(i-0x4550000UL)*6+k];} /* .762: the sampled misses by field */
    /* .816: TEXDBG BC 44C000x (.716's live guard-band switch, VXREG GBAND) deleted: every triangle draw carries the band, and OFF made the VxD refuse them all */
    /* .852: QLOOP (464000x) and SAMEPASS (465000x) hard-coded by T850; .853: HALFAST (466000x) and DX8LOAD (467000x) by T851, their codes deleted.
     * CORESPD (468000x, 44B word 7 bit 18): the core's exact speed items, read by the HAL at each process attach and context made */
    /* .861: TEXDBG BC 472000x (BLEND4) gone: four blend stages hard-coded (T860) */
    /* .861: TEXDBG BC 471000x (SPD859) gone: hard-coded on in the HAL (T859 flat) */
    else if(i==0x46D0003UL){outBuf[2]=vx_read_cr0();} /* .857 (REVIEW_856A 54a): CR0 as the calling thread has it (the HAL's slow FPU verdict: EM bit 2, TS bit 3, MP bit 1) */
    else if(i>=0x4630000UL&&i<=0x4630003UL){extern uint32_t vx3dn_hwcull;extern void vx3dn_forget(void);void vx_lock(void);void vx_unlock(void);const uint32_t v=(i&3UL)==3UL?0:i&3UL;vx_lock();if(v!=vx3dn_hwcull){vx3dn_hwcull=v;vx3dn_forget();}vx_unlock();outBuf[2]=vx3dn_hwcull;} /* .875 (CRITIQUE_R10_872 R10-86): the change test under the lock too */ /* .872 (CRITIQUE_R10_869 R10-19): under the engine lock, the state forgotten (a
     * plain state_gen++ raced a submit) */ /* .837B: a change makes the next packet's set-up whole (the cached one holds the old 01/01) */ /* .837B: 3 is off */ /* .837: the engine's back-face cull: 0 off (the default), 1 on, 2 on with the winding the other way (VXCULLHW; each new Direct3D context reads it) */
    else if(i==0x44B0003UL){extern uint32_t vx_flip_tear_stat[4];outBuf[2]=1;outBuf[3]=vx_flip_tear_stat[0];outBuf[4]=vx_flip_tear_stat[1];outBuf[5]=vx_flip_tear_stat[2];} /* .850 (29a): the tear flip's counts (read only; word 2 the setting, always 1: the switch 44B0000-44B0002 deleted) */
    else if(i==0x448){outBuf[2]=vx_clr_stat[0];outBuf[3]=vx_clr_stat[1];} /* .668: how often the per-run counters were cleared (77 the packets', BF the frames') */
    else if((i&0xFFFFFFF0UL)==0x9A0UL){extern uint32_t vx2d_mon3[16][2];outBuf[2]=vx2d_mon3[i&15UL][0];outBuf[3]=vx2d_mon3[i&15UL][1];} /* .900A (MON-3): the 2D idle waits by site */
    else if(i==0x9B0UL){extern uint32_t vx2d_mon3[16][2];uint32_t k;for(k=0;k<16UL;k++)vx2d_mon3[k][0]=vx2d_mon3[k][1]=0;}
    else if(i==0x447){extern uint32_t vx3dn_fr_prog,vx3dn_fr_stat[8];extern int VX3DN_ring_flip_given_up(void);outBuf[2]=vx3dn_fr_prog;outBuf[3]=vx3dn_fr_stat[4];outBuf[4]=(uint32_t)VX3DN_ring_flip_given_up();} /* .667: ring-flip waits that went past 100 ms on progress, those that ran out, ring flips given up for the boot */
    else if(i==0x443){extern uint32_t vx3dn_v900_ix[2];outBuf[2]=vx3dn_v900_ix[0];outBuf[3]=vx3dn_v900_ix[1];} /* .627: packets drawn by index on the VX900, their vertices */
    else if(i==0x442){extern uint32_t vx3dn_xr_pages;outBuf[2]=vx3dn_xr_pages*4UL;} /* .625: the ring's size in KB */
    else if(i==0x440){extern uint32_t VX3DN_peek(uint32_t);outBuf[2]=VX3DN_peek(0x120CUL);}
    else if(i==0x441){extern uint32_t vx3dn_v900_waits;outBuf[2]=1;outBuf[3]=vx3dn_v900_waits;{extern uint32_t vx3dn_v900_lapwait,vx3dn_vbw[4];outBuf[4]=vx3dn_v900_lapwait;outBuf[5]=vx3dn_vbw[0];outBuf[6]=vx3dn_vbw[1];outBuf[7]=vx3dn_vbw[2];}} /* .614 */
    else if(i==0x80){for(k=0;k<4;k++)outBuf[2+k]=vx3dn_rf_stat[k];outBuf[6]=1; /* .738: the fence always on */}
    else if(i==0x92||i==0x93){extern uint32_t vx3dn_xr_prof[12];for(k=0;k<6;k++)outBuf[2+k]=vx3dn_xr_prof[(i-0x92)*6+k];} /* v10.407 */
    else if(i==0xD6){extern uint32_t vx3dn_xr_unit[3];for(k=0;k<3;k++)outBuf[2+k]=vx3dn_xr_unit[k];} /* .504: the ring's cache work by unit (vx_ring.h); .512: D6 (it took 9B, the state-cache misses' first read: VXD3DMON showed the cache counts as miss percentages) */
    else if(i==0x95){extern uint32_t vx3dn_xr_stat2[6];for(k=0;k<6;k++)outBuf[2+k]=vx3dn_xr_stat2[k];} /* v10.410 */
    else if(i==0x96){extern uint32_t vx3dn_pf_stat[2];extern volatile uint32_t vx3dn_fastblk,vx3dn_prefetch;outBuf[2]=outBuf[3]=outBuf[4]=0;outBuf[5]=vx3dn_pf_stat[0];outBuf[6]=vx3dn_pf_stat[1];outBuf[7]=(vx3dn_fastblk<<1)|(vx3dn_prefetch<<2);} /* v10.412 */
    else if(i==0x97){extern uint32_t vx3dn_frontz_n;outBuf[2]=1;outBuf[3]=vx3dn_frontz_n;} /* v10.416 */
    else if(i==0x98||i==0x99){extern uint32_t vx3dn_fr_stat[8],vx_flip_ring_stat[4];if(i==0x98)for(k=0;k<6;k++)outBuf[2+k]=vx3dn_fr_stat[k];
     else{outBuf[2]=vx3dn_fr_stat[6];outBuf[3]=vx3dn_fr_stat[7];for(k=0;k<3;k++)outBuf[4+k]=vx_flip_ring_stat[k];{extern uint32_t vx3dn_chip900;outBuf[7]=!vx3dn_chip900;}}} /* v10.417; .733: 0 on the VX900, whose flips are the CPU's (VX3DN_ring_flip_ok): VXNOSYNC passes 6-7 judged it by ring flips (T724-T732 WRONG on the VX900 only) */
    else if(i==0x9A){extern uint32_t vx3dn_rc_stat[2],vx3dn_rt_stat[4];outBuf[2]=vx3dn_rc_stat[0];outBuf[3]=vx3dn_rc_stat[1];for(k=0;k<4;k++)outBuf[4+k]=vx3dn_rt_stat[k];outBuf[1]|=1UL<<8;} /* v10.418 */
    else if(i>=0x9B&&i<=0x9D){extern uint32_t vx3dn_miss_stat[18];for(k=0;k<6;k++)outBuf[2+k]=vx3dn_miss_stat[(i-0x9B)*6+k];} /* v10.429 */
    else if(i>=0x9E&&i<=0xA1){extern uint32_t vx3dn_wstat[24];for(k=0;k<6;k++)outBuf[2+k]=vx3dn_wstat[(i-0x9E)*6+k];} /* v10.440: the command words by part */
    else if(i==0xA2||i==0xA3){extern void vx3dn_wprof_set(int);vx3dn_wprof_set(i==0xA2);}
    else if(i==0xA4){extern uint32_t vx3dn_pre_stat[4];outBuf[2]=vx3dn_pre_stat[0];outBuf[3]=vx3dn_pre_stat[1];outBuf[4]=1; /* .892 (R10-353): prepack always on */outBuf[5]=vx3dn_pre_stat[2];outBuf[6]=vx3dn_pre_stat[3];outBuf[7]=0;} /* v10.441; [6] bytes copied in / 16 (v10.443); [5] v10.449: blocks left to the emitter (ACCEL_D3D_ONECOPY) */
    else if(i==0xA5){extern uint32_t vx3dn_pre_stat[4];for(k=0;k<4;k++)vx3dn_pre_stat[k]=0;} /* v10.443: cleared */
    else if((i>=0xD0&&i<=0xD5)||(i>=0xD7&&i<=0xDA)){extern uint32_t vx_csw[6],vx_csw_key[24],vx_csw_n[24]; /* .512: what ran while a thread waited for the system critical section; D5 clears; .513: D1-D4 and D7-DA (24 places) */
     if(i==0xD0)for(k=0;k<6;k++)outBuf[2+k]=vx_csw[k];
     else if(i!=0xD5){uint32_t b=(i<0xD5?i-0xD1:i-0xD7+4)*3;for(k=0;k<3;k++){outBuf[2+2*k]=vx_csw_key[b+k];outBuf[3+2*k]=vx_csw_n[b+k];}}
     else{for(k=0;k<6;k++)vx_csw[k]=0;for(k=0;k<24;k++){vx_csw_key[k]=0;vx_csw_n[k]=0;}}}
    else if(i==0xFA){extern uint32_t vx3dn_seq_stat[3];outBuf[2]=1;for(k=0;k<3;k++)outBuf[3+k]=vx3dn_seq_stat[k];} /* .528: the batch call's sequencer writes (.529: always skipped when unchanged; F8/F9 removed): [3] batch calls opened, [4] writes left out, [5] closes with nothing to put back */
    else if(i==0xF5||i==0xF7){extern uint32_t vx3dn_texrun_stat[2];outBuf[2]=vx3dn_texrun_stat[0];outBuf[3]=vx3dn_texrun_stat[1];if(i==0xF7){vx3dn_texrun_stat[0]=0;vx3dn_texrun_stat[1]=0;}} /* .528: texture runs: F5 reads [2] packets drawn with runs, [3] runs drawn (texture switches inside packets); F7 reads and clears */
    else if(i==0xEC||i==0xED||i==0xEE){extern uint32_t vx3dn_bad[12];if(i==0xEE)for(k=0;k<12;k++)vx3dn_bad[k]=0;else for(k=0;k<6;k++)outBuf[2+k]=vx3dn_bad[(i-0xEC)*6+k];} /* .527: the last packet refused (vx_native3d_vxd.c bad_note): EC [0]-[5], ED [6]-[11], EE clears (EC-EE were .526's FASTCHK, .525's IXCHK, both removed) */
    else if(i==0xE9||i==0xEA||i==0xEB){extern uint32_t vx3dn_sh_stat[2];outBuf[2]=1;outBuf[3]=vx3dn_sh_stat[0];outBuf[4]=vx3dn_sh_stat[1];} /* .525: ACCEL_D3D_SHADOW off / on / read: [3] set-ups with the shadow in use, [4] type-01 words left out */
    else if(i==0xE6||i==0xE7||i==0xE8){extern uint32_t vx3dn_delta_stat[5];outBuf[2]=1;for(k=0;k<5;k++)outBuf[3+k]=vx3dn_delta_stat[k];} /* .524: ACCEL_D3D_DELTA off / on / read: [3] packets with the HAL's delta word honoured, [4] ranges kept, [5] state bytes not read (16-byte units), [6] packets whose state's checks were not done again, [7] tagged packets copied whole */
    /* .848: 0xE5 (the 8-word form's counts) removed */
    else if(i==0xDB||i==0xDC){extern uint32_t vx_lk[8];if(i==0xDB){outBuf[2]=vx_lk[0];outBuf[3]=vx_lk[1];outBuf[4]=vx_lk[2];outBuf[5]=vx_lk[3];outBuf[6]=vx_lk[4];outBuf[7]=vx_lk[5]|(vx_lk[7]<<30);}else{outBuf[2]=vx_lk[6];outBuf[3]=vx_lk[7];for(k=4;k<8;k++)outBuf[k]=0;for(k=0;k<7;k++)vx_lk[k]=0;}} /* .515: the engine lock: DB entries, waits, wait time, longest wait, waits 2 ms+, longest hold | mode << 30; DC holds 2 ms+ and the mode, then clears */
    else if(i==0xBA){extern uint32_t vx3dn_rp_hist[6];for(k=0;k<6;k++)outBuf[2+k]=vx3dn_rp_hist[k];} /* v10.467: the ring waits by length */
    else if(i==0xB9){extern volatile uint32_t vx3dn_ringprog;extern uint32_t vx3dn_rp_stat[2],vx3dn_busy_ext[3];outBuf[2]=vx3dn_ringprog;outBuf[3]=vx3dn_rp_stat[0];outBuf[4]=vx3dn_rp_stat[1];outBuf[5]=vx3dn_busy_ext[0];outBuf[6]=vx3dn_busy_ext[1];outBuf[7]=vx3dn_busy_ext[2];} /* .831: 5-7 the waits carried by the drawing units' busy bits */ /* v10.465: ACCEL_D3D_RINGPROG, waits past 100 ms on progress, the longest wait (ms) */
    else if(i==0xB5||i==0xB6||i==0xB7){extern uint32_t vx3dn_rb_stat[8];outBuf[2]=1;for(k=0;k<5;k++)outBuf[3+k]=vx3dn_rb_stat[k];} /* v10.453: ACCEL_D3D_RINGBLT off / on / read; copies in the ring, not taken, by the 2D engine, declined there, the 2D path's wait */
    else if(i==0xE0||i==0xE4){extern uint32_t vx3dn_ix16_stat[3],vx3dn_ix_res; /* .555: the index bursts' counts (heads, data words, indices): E4 reads, E0 clears; [2] = 3, the form (.554's mode 3) */
     {uint32_t sn[4];{const unsigned long fs=VX_irq_save();if(i==0xE0){for(k=0;k<3;k++)vx3dn_ix16_stat[k]=0;vx3dn_ix_res=0;}for(k=0;k<3;k++)sn[k]=vx3dn_ix16_stat[k];sn[3]=vx3dn_ix_res;VX_irq_restore(fs);} /* (E0 clears first, as before) */ /* .900L (O02 B12) */
     outBuf[2]=3;for(k=0;k<3;k++)outBuf[3+k]=sn[k];outBuf[6]=sn[3];}} /* .900L (L04 B6): [6] vertices drawn from the HAL's slots (not uploaded) */
    else if(i==0xF0){extern uint32_t vx3dn_ix_wait[2],vx3dn_va_nslots,vx3dn_reg_draws; /* .564: indexed packets drawn by index after a wait for the slots, of them still too large, the slots in use, draws through the registers. .566: F1 and F2 (.564-.565: three slots and every slot, for the tool VXSLOT) removed: the wait is confirmed on the board (.565: 9,487 packets, none through the registers) */
     {extern uint32_t vx3dn_va_off;outBuf[2]=vx3dn_ix_wait[0];outBuf[3]=vx3dn_ix_wait[1];outBuf[4]=vx3dn_va_off?vx3dn_va_nslots:0;outBuf[5]=vx3dn_reg_draws;}} /* .849 (24e M37): 0 slots when the area was never reserved */
    else if(i==0xC6||i==0xC7){extern uint32_t vx3dn_ix_stat[6],vx3dn_va_stat[4],vx3dn_va_off; /* v10.470: indexed packets: by index, expanded, vertices uploaded,
     * indices, slot refusals (in flight + own group), the area's offset; C7 clears */
     {uint32_t sn[5];{const unsigned long fs=VX_irq_save();sn[0]=vx3dn_ix_stat[0];sn[1]=vx3dn_ix_stat[1];sn[2]=vx3dn_ix_stat[2];sn[3]=vx3dn_ix_stat[3];sn[4]=vx3dn_va_stat[1]+vx3dn_va_stat[2];
      if(i==0xC7){for(k=0;k<6;k++)vx3dn_ix_stat[k]=0;for(k=0;k<3;k++)vx3dn_va_stat[k]=0;}VX_irq_restore(fs);} /* .900L (O02 B12) */
     outBuf[2]=sn[0];outBuf[3]=sn[1];outBuf[4]=sn[2];outBuf[5]=sn[3];outBuf[6]=sn[4];outBuf[7]=vx3dn_va_off;}}
    else if(i==0xCA||i==0xCB){extern uint32_t vx3dn_rt_cause[8][2];for(k=0;k<6;k++)outBuf[2+k]=vx3dn_rt_cause[k][i==0xCB];} /* v10.473: the CPU-access retires by cause: counts, time (TSC / 256) */
    else if(i==0xCC||i==0xCD||i==0xCE){extern uint32_t vx3dn_ixp[8],vx3dn_rt_cause[8][2]; /* v10.473: indexed packets' time in the VxD; CE clears it */
     if(i==0xCC)for(k=0;k<6;k++)outBuf[2+k]=vx3dn_ixp[k];
     else if(i==0xCD){outBuf[2]=vx3dn_ixp[6];outBuf[3]=vx3dn_ixp[7];outBuf[4]=vx3dn_rt_cause[6][0];outBuf[5]=vx3dn_rt_cause[6][1];outBuf[6]=vx3dn_rt_cause[7][0];outBuf[7]=vx3dn_rt_cause[7][1];}
     else for(k=0;k<8;k++)vx3dn_ixp[k]=0;}
    else if(i==0xBB){extern uint32_t vx3dn_rprof[5];for(k=0;k<5;k++)outBuf[2+k]=vx3dn_rprof[k];} /* v10.468: the burst heads, bursts, runs, the time before the first burst, packets */
    else if(i==0xAE||i==0xAF){extern uint32_t vx3dn_vprof[8];outBuf[2]=vx3dn_vprof[0];outBuf[3]=vx3dn_vprof[1];outBuf[4]=vx3dn_vprof[2];outBuf[5]=vx3dn_vprof[3];outBuf[6]=vx3dn_vprof[5];outBuf[7]=vx3dn_vprof[4];if(i==0xAF){extern uint32_t vx3dn_rprof[5];for(k=0;k<8;k++)vx3dn_vprof[k]=0;for(k=0;k<5;k++)vx3dn_rprof[k]=0;}} /* v10.468: AF clears the run profile too */ /* v10.461: the vertex copy's parts: copies, checks, words, sampled second copies, the same calls' first copies, their words (AF clears) */
    else if(i==0xB8){extern uint32_t vx3dn_rb_stat[8],vx3dn_rt_stat[4];outBuf[2]=vx3dn_rb_stat[5];outBuf[3]=vx3dn_rb_stat[6];outBuf[4]=vx3dn_rt_stat[0];outBuf[5]=vx3dn_rt_stat[1];} /* v10.453: rectangles empty after the clip, the ring copies' time; all CPU-access retires and their time */
    else if(i==0xB2||i==0xB3||i==0xB4){extern uint32_t vx3dn_texonly_stat[2];outBuf[2]=1;outBuf[3]=vx3dn_texonly_stat[0];outBuf[4]=vx3dn_texonly_stat[1];} /* v10.450: ACCEL_D3D_TEXONLY off / on / read; packets sent textures-only, misses tested */
    else if(i==0x94){extern uint32_t vx3dn_xr_prof[12];for(k=0;k<12;k++)vx3dn_xr_prof[k]=0;}
    else if(i>=0x86&&i<0x92){extern uint32_t vx3dn_xr_stat[72];extern volatile uint32_t vx3dn_xr;for(k=0;k<6;k++)outBuf[2+k]=vx3dn_xr_stat[(i-0x86)*6+k];if(i==0x86)outBuf[1]=i|(vx3dn_xr<<8);} /* v10.402: XP's ring */
    } /* .737 (review audit #56): the v10.387/.388 branch for 0x82 removed: i >= 0x82 && i <= 0x84 above always answered it */ /* v10.388: + program changes, waits for them */ /* v10.387: kicks written again, and those the fence then came for */
   if(inBuf[0]==0xBA||inBuf[0]==0xBB){extern uint32_t vx3dn_ring_stat[3],vx3dn_gap_stat[3];extern volatile uint32_t vx3dn_xr;int k;outBuf[0]=0xBA;outBuf[1]=vx3dn_xr;for(k=0;k<3;k++){outBuf[2+k]=vx3dn_ring_stat[k];outBuf[5+k]=vx3dn_gap_stat[k];}if(inBuf[0]==0xBB)for(k=0;k<3;k++){vx3dn_ring_stat[k]=0;vx3dn_gap_stat[k]=0;}} /* v10.382: [5..7] the gap wipes */ /* v10.374: the ring: on, starts, kicks, wraps */
   if(inBuf[0]==0xB8||inBuf[0]==0xB9){extern uint32_t vx3dn_bat_prof[4];int k;outBuf[0]=0xB8;for(k=0;k<4;k++)outBuf[1+k]=vx3dn_bat_prof[k];if(inBuf[0]==0xB9)for(k=0;k<4;k++)vx3dn_bat_prof[k]=0;} /* v10.370 (v10.369 used CA/CB, the constant-group switch) */
   if(inBuf[0]==0xC8||inBuf[0]==0xC9){extern uint32_t vx3dn_bprof[4],vx3dn_eprof[4];int k;outBuf[0]=0xC8;for(k=0;k<3;k++)outBuf[1+k]=vx3dn_bprof[k];for(k=0;k<4;k++)outBuf[4+k]=vx3dn_eprof[k];if(inBuf[0]==0xC9){for(k=0;k<4;k++){vx3dn_bprof[k]=0;vx3dn_eprof[k]=0;}}} /* v10.286 */
   if(inBuf[0]>=0xE0&&inBuf[0]<=0xEF){extern uint32_t vx3dn_hang[16][6],vx3dn_hang_n,vx3dn_hang_count,vx3dn_hang_status;uint32_t i=inBuf[0]-0xE0;int k; /* v10.291: packet i of the last group that did not finish */
    outBuf[0]=inBuf[0];outBuf[1]=vx3dn_hang_count;outBuf[2]=vx3dn_hang_status;outBuf[3]=vx3dn_hang_n;for(k=0;k<4;k++)outBuf[4+k]=i<vx3dn_hang_n?vx3dn_hang[i][k]:0;
    if(i<vx3dn_hang_n){outBuf[3]|=(vx3dn_hang[i][4]&0xFFFFUL)<<16;outBuf[7]=(vx3dn_hang[i][3]&0xFFFFUL)|(vx3dn_hang[i][5]<<16);}}
   if(inBuf[0]==0xC7){extern void VX3DN_cmd_probe(uint32_t *o);uint32_t t8[8],k8;for(k8=0;k8<8;k8++)t8[k8]=0;VX3DN_cmd_probe(t8);for(k8=1;k8<8;k8++)outBuf[k8]=t8[k8];outBuf[0]=0xC7;} /* .816 (review): filled under the lock into a local, given out after */ /* v10.283: the command block's memory type and write speed */
   if(inBuf[0]==0xC0||inBuf[0]==0xC1){extern uint32_t vx3dn_batch_stat[4];int k;outBuf[0]=0xC0;for(k=0;k<4;k++)outBuf[1+k]=vx3dn_batch_stat[k];outBuf[5]=0;if(inBuf[0]==0xC1)for(k=0;k<4;k++)vx3dn_batch_stat[k]=0;} /* v10.275: batch calls, packets, starts, the most packets in a start; C0 reads, C1 reads and clears */
   if(inBuf[0]==0xAC||inBuf[0]==0xAD){extern uint32_t vx3dn_sub_stat[4];int k;outBuf[0]=0xAC;for(k=0;k<4;k++)outBuf[1+k]=vx3dn_sub_stat[k];if(inBuf[0]==0xAD)for(k=0;k<4;k++)vx3dn_sub_stat[k]=0;} /* v10.232 */
   if(inBuf[0]>=0xA8&&inBuf[0]<=0xAB){extern volatile uint32_t vx3dn_state_cache;extern uint32_t vx3dn_cache_stat[4];int k;outBuf[0]=0xA8;outBuf[1]=vx3dn_state_cache;for(k=0;k<4;k++)outBuf[2+k]=vx3dn_cache_stat[k];if(inBuf[0]==0xA9)for(k=0;k<4;k++)vx3dn_cache_stat[k]=0;} /* v10.232 */
   if(inBuf[0]==0xA5){extern void VX2D_loss_info(uint32_t *);outBuf[0]=0xA5;VX2D_loss_info((uint32_t*)outBuf+1);} /* v10.229: 2D state, native fault, LOST answers, loss generation, generation, failed recoveries */
   if(inBuf[0]==0x70){extern void VX2D_sync(void);VX2D_sync();} /* v10.281: a draw still in flight is retired first (a hung one is reset now), so the counts are the device's as of this call */
   if(inBuf[0]==0x70||inBuf[0]==0x71){extern uint32_t vx3dn_rec[5];int k;outBuf[0]=inBuf[0];for(k=0;k<5;k++)outBuf[1+k]=vx3dn_rec[k];outBuf[6]=0;} /* v10.210 (.530: the hang probe removed) */
   if(inBuf[0]>=0x50&&inBuf[0]<=0x54){int k;outBuf[0]=0x50;for(k=0;k<7;k++)outBuf[1+k]=vx3dn_set_last[k];}
   if(inBuf[0]>=0x30&&inBuf[0]<=0x34){outBuf[0]=0x30;outBuf[1]=vx3dn_dither_last[0];outBuf[2]=vx3dn_dither_last[1];outBuf[3]=vx3dn_dither_last[2];}
   *(DWORD*)params->lpcbBytesReturned=(inBuf[0]==0xBC&&params->cbInBuffer>=8&&inBuf[1]>=0x44CUL&&inBuf[1]<=0x44FUL&&params->cbOutBuffer>=40)?40:32;return 0;} /* .890 (CRITIQUE_R15D_888 R10-314): the 2D proof's 40 bytes counted when it wrote them */
  case VX_IOCTL_TAPE: /* v10.393: the ring tape (vx_ring.h) */
   {DWORD rc,op;if(!inBuf||params->cbInBuffer<4||!params->lpcbBytesReturned)return 87;op=inBuf[0]; /* .850 (REVIEW_849F 31a): the op read once (the copy into the caller's buffer can let another of its threads change it) */
    rc=VX3DN_tape(op,(const char*)inBuf+4,params->cbInBuffer-4,outBuf,params->cbOutBuffer);if(rc)return rc;
    *(DWORD*)params->lpcbBytesReturned=op==0?(params->cbOutBuffer<sizeof(vx_tape)?params->cbOutBuffer:sizeof(vx_tape)):0;return 0;}
  case VX_IOCTL_RING: /* v10.223: VXRING (vx_ring.h) */
   if(!inBuf||params->cbInBuffer!=sizeof(vx_ring_req)||!outBuf||params->cbOutBuffer<sizeof(vx_ring_reply)||!params->lpcbBytesReturned)return 87;
   /* E776 (outside audit, VXD-1 and VXD-3): the request and the reply are the VxD's own copies. The caller's memory can be paged out
    * (VX3DN_ring fills the reply with interrupts off) and can change under the checks (the sizes were read again after they were tested) */
   {static vx_ring_req kq;static vx_ring_reply kr;static volatile uint32_t kbusy;
    if(vx_tas(&kbusy))return 170; /* ERROR_BUSY: another caller's test is in it */
    memcpy(&kq,inBuf,sizeof(kq));VX3DN_ring(&kq,&kr);memcpy(outBuf,&kr,sizeof(kr));kbusy=0;}
   *(DWORD*)params->lpcbBytesReturned=sizeof(vx_ring_reply);return 0;
  case VX_IOCTL_3D_PROBE:
  case VX_IOCTL_3D_TEST:
   /* (.849, 16g: the state forgotten after the test, under the engine lock, below) */
   if(!outBuf || params->cbOutBuffer<sizeof(vx3d_report) ||
      !params->lpcbBytesReturned) return 87;
   if(params->dwIoControlCode==VX_IOCTL_3D_TEST &&
      (!inBuf || params->cbInBuffer!=sizeof(vx3d_request))) return 87;
   {static vx3d_request k3q;static vx3d_report k3r;static volatile uint32_t k3busy; /* E776 (VXD-1): as the ring's (the engine's set-up reads and writes the report with interrupts off) */
    if(vx_tas(&k3busy))return 170;
    memcpy(&k3r,outBuf,sizeof(k3r)); /* what the caller sent in it, as before */
    if(params->dwIoControlCode==VX_IOCTL_3D_TEST){memcpy(&k3q,inBuf,sizeof(k3q));rc=VX3D_test(&k3q,&k3r);}
    else rc=VX3D_probe(&k3r);
    vx_lock();vx3dn_forget();vx_unlock(); /* .852 (REVIEW_850C 39i): forgotten first, then the copy (a fault or a preemption in the copy let a draw use the cache against registers the test overwrote) */
    if(!rc)memcpy(outBuf,&k3r,sizeof(k3r)); /* v10.232: the 3D lab writes the engine's 3D registers; .849 (16g): after it, under the engine lock (a packet built during the test recorded the new generation against clobbered registers) */
    k3busy=0;}
   if(rc) return rc;
   *(DWORD*)params->lpcbBytesReturned=sizeof(vx3d_report);
   return 0;
  case VX_IOCTL_DAC:
   if(!inBuf || params->cbInBuffer!=sizeof(vx_dac_req) || !outBuf || params->cbOutBuffer<4 || !params->lpcbBytesReturned) return 87;
   {const vx_dac_req *dq=(const vx_dac_req*)inBuf;const unsigned long dcb=dq->cb,dabi=dq->abi,dfirst=dq->first,dcount=dq->count; /* .900L (R18_900K O02 B5): the header read once: the class and the call from the same words */
   if(params->cbOutBuffer>=sizeof(vx_dac_req) && dabi==VX_DAC_ABI && dfirst==0xFFFFFFFDUL && !dcount) {
    /* v10.71: read request (VX2AUTO) */
    if(!VX_dac_read((vx_dac_req*)outBuf)) return 87;
    *(DWORD*)params->lpcbBytesReturned=sizeof(vx_dac_req);
    return 0;
   }
   outBuf[0]=VX_dac_h(dcb,dabi,dfirst,dcount,dq->rgb);
   *(DWORD*)params->lpcbBytesReturned=4;
   return 0;}
  case VX_IOCTL_CACHE_SET:
   if(!inBuf || params->cbInBuffer!=4 || !outBuf || params->cbOutBuffer<4 || !params->lpcbBytesReturned) return 87;
   {const DWORD v=inBuf[0],k=vx_hkey(params);DWORD st;cache_take();st=VX_cache_set(v);if(!st)vx_cache_key=v!=2UL?k:0;cache_give();outBuf[0]=st;} /* .900L (O02 B4): under cache_sem */ /* .849 (23e M17): the test's handle; .852 (39j): the caller's word read once; .880 (R10-120): the status kept here, not read back from the caller's buffer */
   *(DWORD*)params->lpcbBytesReturned=4;
   return 0;
  case VX_IOCTL_CACHE:
   if(!outBuf || params->cbOutBuffer<sizeof(vx_cache_report) || !params->lpcbBytesReturned) return 87;
   {vx_cache_report t;VX_cache_report(&t);memcpy(outBuf,&t,sizeof(t));} /* .880 (R10-120): filled in a copy (it read pte_count back from the caller's buffer), then written */
   *(DWORD*)params->lpcbBytesReturned=sizeof(vx_cache_report);
   return 0;
  case VX_IOCTL_PROBE: /* v10.333: VXPROBE */
   if(!inBuf || params->cbInBuffer<4 || !outBuf || params->cbOutBuffer<64*4 || !params->lpcbBytesReturned) return 87;
   {DWORD t[64],a[8],na=params->cbInBuffer/4,k;if(na>8)na=8;for(k=0;k<8;k++)a[k]=k<na?inBuf[k]:0;memcpy(t,outBuf,sizeof(t));VX_probe(a, na, t); /* .900CC: up to 8 words (sub 10's rectangle) */memcpy(outBuf,t,sizeof(t));} /* .820 (B1): sub 6 wrote o[2..23] under FBHDA_lock: here into a copy (the input too) */
   *(DWORD*)params->lpcbBytesReturned=64*4;
   return 0;
  case VX_IOCTL_CRT:
   if(!outBuf || params->cbOutBuffer<sizeof(vx_crt_report) || !params->lpcbBytesReturned) return 87;
   {static vx_crt_report t;static volatile uint32_t tb;if(vx_tas(&tb))return 170;vx_lock();VX_crt_dump((DWORD*)&t);vx_unlock();memcpy(outBuf,&t,sizeof(t));tb=0;} /* .849 (23e M13): one caller at a time (two got a mixed report) */ /* .843 (REVIEW_841K 10a 1): SR10's unlock bit and the 512 reads under the engine's lock, into a copy (B1's rule: no page-in of the caller's memory under vx_lock) */
   outBuf[0]=VX_MAGIC;
   *(DWORD*)params->lpcbBytesReturned=sizeof(vx_crt_report);
   return 0;
  case VX_IOCTL_EDID:
   if(!outBuf || params->cbOutBuffer<sizeof(vx_edid_report) || !params->lpcbBytesReturned) return 87;
   {static vx_edid_report t;static volatile uint32_t tb;const int all=(params->lpInBuffer && params->cbInBuffer>=4 && (inBuf[0]&1)) ? 1 : 0;if(vx_tas(&tb))return 170;vx_lock();VX_edid_report((DWORD*)&t, all);vx_unlock();memcpy(outBuf,&t,sizeof(t));tb=0;} /* .849 (23e M13) */ /* .843 (10a 1): the I2C scan too, into a copy */
   *(DWORD*)params->lpcbBytesReturned=sizeof(vx_edid_report);
   return 0;
  case VX_IOCTL_2D_ACCESS:
   if(!inBuf || (params->cbInBuffer!=4&&params->cbInBuffer!=12) || !outBuf || params->cbOutBuffer<4 || !params->lpcbBytesReturned) return 87;
   outBuf[0]=VX2D_access(inBuf[0]);
   /* v10.295: a Lock or a destroy of a depth surface names its memory: its Coarse Z records are no longer trusted */
   if(params->cbInBuffer==12&&inBuf[2]>inBuf[1]){vx_lock();vx3dn_forget();vx_unlock();}
   *(DWORD*)params->lpcbBytesReturned=4;
   return 0;
  case VX_IOCTL_2D_STATS:
   if(!outBuf || params->cbOutBuffer<sizeof(vx2d_stats) || !params->lpcbBytesReturned) return 87;
   {vx2d_stats t;VX2D_stats(&t);memcpy(outBuf,&t,sizeof(t));} /* .820 (outside review of 818B, B1): filled under vx_lock in a copy here, then copied to the caller's buffer with no lock held (a page-in under vx_lock waits for the system critical section GDI holds before it: the AB-BA of .816's flips) */
   *(DWORD*)params->lpcbBytesReturned=sizeof(vx2d_stats);
   return 0;
  case VX_IOCTL_2D_SUBMIT:
   if(!inBuf || params->cbInBuffer!=sizeof(vx2d_request) || !outBuf ||
      params->cbOutBuffer<4 || !params->lpcbBytesReturned) return 87;
   outBuf[0]=VX2D_submit((const vx2d_request*)inBuf);
   *(DWORD*)params->lpcbBytesReturned=4;
   return 0;
  case VX_IOCTL_OVL: /* v10.106 */
   if(!inBuf || params->cbInBuffer!=sizeof(vx_ovl_req) || !outBuf ||
      params->cbOutBuffer<4*VXO_REPLY_DWORDS || !params->lpcbBytesReturned) return 87;
   {uint32_t t[VXO_REPLY_DWORDS];memcpy(t,outBuf,sizeof(t));VX2D_ovl((const vx_ovl_req*)inBuf,t);memcpy(outBuf,t,sizeof(t));} /* .820 (B1): as 2D_STATS (the words the call leaves alone keep the caller's) */
   *(DWORD*)params->lpcbBytesReturned=4*VXO_REPLY_DWORDS;
   return 0;
  case VX_IOCTL_FLIP:
   if(!inBuf || params->cbInBuffer!=sizeof(vxf_request) || !outBuf ||
      params->cbOutBuffer<4*VXF_REPLY_DWORDS || !params->lpcbBytesReturned) return 87;
   /* .890 (CRITIQUE_R15D_888 R10-313): VXFLIPF's one-shots fire only for the process that armed them (its HAL's flips); .892 (CRITIQUE_R16B_890
    * R10-351): told to the flip code as a mask, not hidden and put back around the call (another process's flip in between took it, and
    * one the arming process took was armed again) */
   VX_flip_control((const vxf_request*)inBuf,(uint32_t*)outBuf,(VX_INJ_MINE(1,params->tagProcess)?1UL:0UL)|(VX_INJ_MINE(2,params->tagProcess)?2UL:0UL)); /* .900L (O02 B3) */
   *(DWORD*)params->lpcbBytesReturned=4*VXF_REPLY_DWORDS;
   return 0;
  case VX_IOCTL_2D_CTRL:
   if(!inBuf || params->cbInBuffer<4 || !outBuf || params->cbOutBuffer<16 || !params->lpcbBytesReturned) return 87;
   /* .885 (CRITIQUE_884 R10-209, VXDDFIX 10): 0xFFFFFD20 arms one refusal of the next exclusive-mode disable (0xFD000000 with bit 0 clear) */
   {const DWORD cmd=inBuf[0]; /* .892 (R10-351): the caller's word read once */
    {static uint32_t refuse_once;if(cmd==0xFFFFFD20UL){vx_inj_proc[0]=params->tagProcess;vx_inj_t[0]=Get_System_Time();refuse_once=1; /* .900L (O02 B2): owner first */outBuf[0]=1;outBuf[1]=outBuf[2]=outBuf[3]=0;*(DWORD*)params->lpcbBytesReturned=16;return 0;} /* .897 (CRITIQUE_R16D_896 R10-372): all 16 bytes answered written (words 1-3 kept the caller's) */
     if(refuse_once&&(cmd&0xFF000001UL)==0xFD000000UL&&VX_INJ_MINE(0,params->tagProcess)){refuse_once=0;return 31;}} /* .900L (O02 B3): within VX_INJ_MS */ /* .890 (R10-313): only the arming process's disable (its HAL's) takes the refusal */
    {uint32_t t[4];memcpy(t,outBuf,sizeof(t));VX2D_control(cmd,t);memcpy(outBuf,t,sizeof(t));}} /* .820 (B1): as 2D_STATS */
   *(DWORD*)params->lpcbBytesReturned=16;
   return 0;
  case VX_IOCTL_STATUS:
   if(!outBuf || params->cbOutBuffer<sizeof(vx_status_t) ||
      !params->lpcbBytesReturned) return 87;
   VX_snapshot((vx_status_t*)outBuf);
   *(DWORD*)params->lpcbBytesReturned=sizeof(vx_status_t);
   return 0;
  case VX_IOCTL_LOG:
   if(!outBuf || !params->cbOutBuffer || !params->lpcbBytesReturned) return 87;
   *(DWORD*)params->lpcbBytesReturned=VX_log_copy(outBuf,params->cbOutBuffer);
   return 0;
		/* DX */
		case DIOC_OPEN:
			dbg_printf("DIOC_OPEN\n");
			io_open_cnt++;
			rc = 0;
			break;
		case DIOC_CLOSEHANDLE:
			if(io_open_cnt) io_open_cnt--;
			VX_lock_close(vx_hkey(params)); /* v10.432; .849 (23c): vx_hkey, as the request */
			{extern void VX_smp_close(DWORD);VX_smp_close(vx_hkey(params));} /* v10.434; .849 (17b): vx_hkey */
			{extern void VX3DN_query_close(uint32_t);VX3DN_query_close(vx_hkey(params));} /* .737: an occlusion query left open by its handle's owner */
			{extern void VX3DN_owner_close(uint32_t);VX3DN_owner_close(vx_hkey(params));} /* .740: a 3D give-up's owner gone (AD) */
			{extern void VX2D_access_close(uint32_t);VX2D_access_close(vx_hkey(params));} /* .818 (findings F8): the Lock brackets its program left open */
			{const DWORD k=vx_hkey(params);cache_take();if(vx_cache_key&&(vx_cache_key==k||vx_cache_key==0xFFFFFFFFUL)){if(!VX_cache_restore())vx_cache_key=0;else{vx_cache_key=0xFFFFFFFFUL;dbg_printf("VX85598: the cache-type test's restore was refused: tried again at the next close\n");}}cache_give();} /* .900L (O03 B9): a refused restore is tried again at any later close (0xFFFFFFFF: no owner left) */vx_hkey_drop(params); /* .900L (O02 B4) */ /* .900L (O01 B9): its key freed */ /* v10.69: a VX2READ cache-type test never outlives its handle; .849 (23e M17): only its own handle's close ends it */
			rc = 0;
			break;
		/* .578: the FBHDA operations of the display driver's interface (OP_FBHDA_...) were cases here too: the list above lets none of them in (error 50) */
		default:
			dbg_printf("DeviceIOControl: Unknown: %d\n", params->dwIoControlCode);
			return 50; /* .870 (S11): every code the list let through has its case: the list's answer */
	}
	
	//dbg_printf("IL\n");
	//End_Critical_Section();

	return rc;
}

void Device_Init_Complete(DWORD VM)
{
}

/* shutdown procedure */
void Device_Exit_proc(DWORD VM)
{
 VX2D_sync(); /* v10.144: a kept engine context is handed back before Windows leaves */
 VX2D_hwcur_hide(); /* v10.105: no hardware cursor over the text mode Windows leaves behind */
 VX2D_ovl_hide(); /* v10.106 */
 {extern void VX_smp_exit(void);VX_smp_exit();} /* .849 (REVIEW_848C 24e M47): the sampler stopped, the RTC put back */
 {extern void VX3DN_ring_stop(void);VX3DN_ring_stop();} /* .646 (review of .644): the 3D ring's fetcher stopped as before a mode set (vxd_vesa.c);
  * VX2D_sync above only retired the last group and left the fetcher enabled at its pause, with the GART entries pointing at the ring's pages */

	dbg_printf(dbg_destroy);
	/* .646: no pages are handed back here. System_Exit is the last message (Sys_Dynamic_Device_Exit is refused while device_ready), so the
	 * ring, wram, the mouse buffer and the BIOS copy end with Windows; the ring is stopped above so nothing reads its pages afterwards */
}

static DWORD __stdcall service_get_ver()
{
	return API_3DACCEL_VER;
}

static FBHDA_t *__stdcall service_setup()
{
	return FBHDA_setup();
}

static DWORD __stdcall service_overlay_setup(DWORD overlay, DWORD width, DWORD height, DWORD bpp)
{
	return FBHDA_overlay_setup(overlay, width, height, bpp);
}

static void __stdcall service_overlay_lock(DWORD left, DWORD top, DWORD right, DWORD bottom)
{
	FBHDA_overlay_lock(left, top, right, bottom);
}

static void __stdcall service_overlay_unlock(DWORD flags)
{
	FBHDA_overlay_unlock(flags);
}

DWORD service_table[SERVICE_TABLE_CNT] = {
	(DWORD)&service_get_ver, // 0
	(DWORD)&service_setup, // 1
	0, // 2
	0, // 3
	0, // 4
	0, // 5
	0, // 6
	0, // 7
	0, // 8
	(DWORD)&service_overlay_setup, // 9
	(DWORD)&service_overlay_lock, // 10
	(DWORD)&service_overlay_unlock, // 11
};

void __stdcall win32_destroy_process_proc(DWORD pid)
{
	dbg_printf("DESTROY_PROCESS: %lX\n", pid);
	
}
