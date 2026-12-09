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

#include "winhack.h"
#include "vmm.h"
#include "vxd.h"

#include "wram.h"

#include "vxd_lib.h"
#include "3d_accel.h"

#include "code32.h"

#include "vxd_gamma.h"
#include "vx855_2d.h"

FBHDA_t *hda = NULL;
ULONG hda_sem = 0;
LONG fb_lock_cnt = 0;

#include "vxd_strings.h"

BOOL FBHDA_init_hw()
{
	if(!wram) return FALSE;
	//hda = (FBHDA_t *)_PageAllocate(RoundToPages(sizeof(FBHDA_t)), PG_SYS, 0, 0, 0x0, 0x100000, NULL, PAGEFIXED);
	hda = (FBHDA_t *)&wram->extradata[0];

	if(hda)
	{
		memset(hda, 0, sizeof(FBHDA_t));

		hda->cb = sizeof(FBHDA_t);
		hda->version = API_3DACCEL_VER;
		hda->flags = 0;

		hda->gamma = 1 << 16;

		hda_sem = Create_Semaphore(1);
		if(hda_sem == 0)
		{
			hda=NULL; /* HDA is embedded in WRAM, not a separate allocation. */
			return FALSE;
		}


		return TRUE;
	}
	return FALSE;
}

void FBHDA_release_hw()
{
	/* HDA is owned by the WRAM allocation, never PageFree its interior. */
	hda=NULL;

	if(hda_sem)
	{
		Destroy_Semaphore(hda_sem);
		hda_sem=0;
	}
}

FBHDA_t *FBHDA_setup()
{
	dbg_printf("FBHDA_setup()\n");
	dbg_printf("sizeof(FBHDA_t) = %ld\n", sizeof(FBHDA_t));

	return hda;
}

void FBHDA_clean()
{
	dbg_printf("FBHDA_clean\n");
	/* .765 (outside audit of .757, 13): no hda or mapping yet: nothing to clear; the screen's surface (hda->surface), not the start of
	 * video memory, and never past the memory's end */
	/* .883 (CRITIQUE_R12_880C R10-190): the four values read once, after the access begins (a mode set between the test and the clear
	 * changed them), then checked and used from the copies */
	if(!hda) return;
	FBHDA_access_begin(0);
	{BYTE *pm = hda->vram_pm32; DWORD sf = hda->surface, st = hda->stride, vs = hda->vram_size;
	 if(pm && sf < vs && st <= vs - sf) memset(pm + sf, 0, st);}
	{extern void VX_lowres_mark_all(void); VX_lowres_mark_all();} /* .900L (R18_900K O03 B4, O02ge B2): a scaled low-resolution mode shows the clear too (the access's end presents what is marked; nothing was) */
	FBHDA_access_end(0);
	dbg_printf("FBHDA_clean done\n");
}

static WORD gamma_ramp[3][256];
static BOOL gamma_ramp_init = FALSE;

static void init_ramp()
{
	WORD i = 0;
	for(i = 0; i < 256; i++)
	{
		gamma_ramp[0][i] = (i << 8) | i;
		gamma_ramp[1][i] = (i << 8) | i;
		gamma_ramp[2][i] = (i << 8) | i;
	}

	gamma_ramp_init = TRUE;
}

BOOL FBHDA_gamma_get(VOID FBPTR ramp, DWORD buffer_size)
{
	if(sizeof(gamma_ramp) == buffer_size)
	{
		if(!gamma_ramp_init)
			init_ramp();

		memcpy(ramp, &gamma_ramp[0][0], sizeof(gamma_ramp));
		return TRUE;
	}
	else
	{
		dbg_printf("Wrong ramp size: %ld\n", buffer_size);
	}

	return FALSE;
}

BOOL FBHDA_gamma_set(VOID FBPTR ramp, DWORD buffer_size)
{
	if(!hda) return FALSE; /* .900L (R18_900K O03 B3): no FBHDA yet (or its set-up failed): the software ramp writes through hda */
	if(sizeof(gamma_ramp) == buffer_size)
	{
		WORD *new_ramp = ramp;
		DWORD gamma = 0;
		DWORD used_quirk; /* .530: GAMMA_QUIRK removed: the ramp's own form decides */
		{
			/* .890 (CRITIQUE_R15D_888 R10-315a): the half ramp only when it looks like one: entries 128-255 all FFFF in all three
			 * channels and entry 127 below FFFF in at least one (red[128] alone took a real ramp saturating by the middle, high
			 * brightness or gamma, for one: its lower half was stretched over the whole range). A real ramp that saturates earlier
			 * has entry 127 at FFFF too. */
			int c, e, sat = 1;
			for(c = 0; c < 3 && sat; c++) for(e = 128; e < 256; e++) if(new_ramp[c*256 + e] != 0xFFFF) {sat = 0; break;}
			if(sat && new_ramp[0*256 + 127] == 0xFFFF && new_ramp[1*256 + 127] == 0xFFFF && new_ramp[2*256 + 127] == 0xFFFF) sat = 0;
			used_quirk = sat ? 1 : 2;
		}

		/* v10.123: the hardware takes any ramp at 16/32 bpp (fades to black included, which the software gamma below refuses as out of reach). The id Software quirk (only the first
		 * half of the ramp filled, entry 128 = FFFF) is stretched the same way as below. */
		if(VX2D_gamma_wanted())
		{
			/* .880 (R10-121): built in a temporary and committed (the ramp, gamma_ramp_init, gamma_update) only when the hardware took it */
			static WORD gamma_tmp[3][256];
			int i;
			if(used_quirk == 1)
			{
				for(i = 0; i < 128; i++)
				{
					gamma_tmp[0][i*2] = gamma_tmp[0][i*2+1] = new_ramp[0*256 + i];
					gamma_tmp[1][i*2] = gamma_tmp[1][i*2+1] = new_ramp[1*256 + i];
					gamma_tmp[2][i*2] = gamma_tmp[2][i*2+1] = new_ramp[2*256 + i];
				}
			}
			else memcpy(&gamma_tmp[0][0], ramp, sizeof(gamma_tmp));
			if(VX2D_gamma_load(&gamma_tmp[0][0]))
			{
				memcpy(&gamma_ramp[0][0], &gamma_tmp[0][0], sizeof(gamma_ramp));
				gamma_ramp_init = TRUE;
				hda->gamma_update++;
				return TRUE;
			}
		}

		dbg_printf("Gamma quirk: %ld\n", used_quirk);

		if(used_quirk == 1) /* gamma quirk for ID Software games */
		{
			gamma = (
				gamma_table[(new_ramp[0*256 + 64] >> 8)] +
				gamma_table[(new_ramp[1*256 + 64] >> 8)] +
				gamma_table[(new_ramp[2*256 + 64] >> 8)]
			) / 3;

			if(gamma >= 0x3000 && gamma < 0x1000000) /* from ~0.2000 to 256.0000 */
			{
				int i = 0;
				hda->gamma = gamma;

				/* copy new ramp and duplicate odd values */
				for(i = 0; i < 128; i ++)
				{
					gamma_ramp[0][(i*2) + 0] = new_ramp[0*256 + i];
					gamma_ramp[0][(i*2) + 1] = new_ramp[0*256 + i];
					gamma_ramp[1][(i*2) + 0] = new_ramp[1*256 + i];
					gamma_ramp[1][(i*2) + 1] = new_ramp[1*256 + i];
					gamma_ramp[2][(i*2) + 0] = new_ramp[2*256 + i];
					gamma_ramp[2][(i*2) + 1] = new_ramp[2*256 + i];
				}

				gamma_ramp_init = TRUE;
				hda->gamma_update++; /* .890 (CRITIQUE_R15D_888 R10-315b): after the copy, as the hardware path (a reader polling it took a half-copied ramp) */

				dbg_printf("gamma update to 0x%lX\n", hda->gamma);

				return TRUE;
			}
		}
		else /* normal way by MS specification */
		{
			gamma = (
				gamma_table[(new_ramp[0*256 + 128] >> 8)] +
				gamma_table[(new_ramp[1*256 + 128] >> 8)] +
				gamma_table[(new_ramp[2*256 + 128] >> 8)]
			) / 3;

			if(gamma >= 0x3000 && gamma < 0x1000000) /* from ~0.2000 to 256.0000 */
			{
				hda->gamma = gamma;

				/* copy new ramp */
				memcpy(&gamma_ramp[0][0], ramp, sizeof(gamma_ramp));
				gamma_ramp_init = TRUE;
				hda->gamma_update++; /* .890 (R10-315b): after the copy */

				dbg_printf("gamma update to 0x%lX\n", hda->gamma);

				return TRUE;
			}
		}

		dbg_printf("Gamma out of reach: 0x%lX\n", gamma);
		{
			int i = 0;
			dbg_printf("RAMP\n");
			for(i = 0; i < 256; i++)
			{
				dbg_printf("%d: R: %X, G: %X, B: %X\n", i,
					new_ramp[0*256 + i],
					new_ramp[1*256 + i],
					new_ramp[2*256 + i]);
			}
		}
	}
	else
	{
		dbg_printf("Wrong ramp size: %ld\n", buffer_size);
	}

	return FALSE;
}

#define TEST_PATTERN 0xAAAAAAAAUL

/* .765 (audit VXD-H8): FBHDA_unlock and its flag deleted: nothing called it (FBHDA_release pairs each lock with its own answer) */

int vx_lock_owned(void); /* .515 (vx855_2d.c) */
BOOL FBHDA_lock()
{
	/* .900L (R18_900K O01ge B2, O02ge B1, O03 B5): the semaphore is skipped only when the critical section is the caller's own (it took it
	 * first: waiting here could deadlock against a holder that waits for the section). Held by another thread, the caller waits on the
	 * semaphore as usual (it skipped it: no exclusion). The service names the owner by its thread or, on a VMM that answers by VM, by the
	 * system VM (then every caller counts as the owner, as before); an owner of 0 counts as the caller's, as before */
	DWORD owner = 0, claims = 0;
	const BOOL held = Get_Crit_Section_Status(&owner, &claims);
	const BOOL mine = held && (owner == 0 || owner == (DWORD)Get_Cur_Thread_Handle() || owner == (DWORD)Get_Cur_VM_Handle());
	if(!mine && !vx_lock_owned()) /* .515: the engine lock's owner as the critical section's */
	{
		Wait_Semaphore(hda_sem, 0);
		return TRUE;
	}
	return FALSE;
}

/* v10.319 (audit V1): the release paired with its own FBHDA_lock's answer. The one global flag of FBHDA_unlock is overwritten by any other
 * caller's FBHDA_lock: a lock taken inside a critical section (FALSE) made the owner's unlock skip the signal (the semaphore stayed taken),
 * and an unlock after a FALSE lock signalled another caller's. Every caller in the built VxD keeps its own answer now. */
void FBHDA_release(BOOL owned)
{
	if(owned)
	{
		Signal_Semaphore(hda_sem);
	}
}

