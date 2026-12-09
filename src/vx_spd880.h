/* vx_spd880.h (.880): the speed items' live switches */
#ifndef VX_SPD880_H
#define VX_SPD880_H
#include <stdint.h>
/* .885 (T884AB): the fourth word (.883's SPD3_*) gone: S85 and S87 hard-coded (wins), S89 dumped (3 rows slower on the VX855) */
/* .888 (T887AB, both chips): the fifth word (.885 - .887's SPD5_*, S91 - S122) gone, its items hard-coded: on (wins and noise) S91 -
 * S99, S104, S105, S108, S110, S115, S116, S118, S121, S122; dumped (losses) S100, S101, S106, S107, S109, S111, S112, S114 (with S126,
 * S129), S117, S119, S120 */
/* .888 (CRITIQUE_887 1): the fifth word is full (S122 is bit 31). The sixth word, bit N = S(123 + N): CRITIQUE_R14D_886's speed items
 * (renumbered S123-S125). The HAL and the ICD read it whole at each context made (TEXDBG BC 4DF0003, vx_d3d_spd888); BC 4D0nn0x one item
 * (nn = N), 4DF000x all; VXREG AB SPD888 and S123 .. S125 */
extern uint32_t vx_d3d_spd888;
#define SPD6_BIT(s) (1UL<<((s)-123))
/* .896 (T893 on both VX855 units and the VX900): every item of .888 - .893 decided. Fixed on (wins and noise): S123, S124, S125, S128
 * (-33% to -56% a full-palette change), S135, S144, S147, S148 (+0.17% to +0.35% hardware T&L), S149, S150, S152, S153; deleted (losses):
 * S145 (5-8 tests slower on the VX855), S151 (.895). Their bits are free; the word holds only the live items below */
/* (.894 - .898: S155-S158 on freed bits 4, 7, 8, 9.) An item's bit is not S - 123: VXREG's rows give their own codes (BC 4D0nn0x, nn the
 * bit). Bit 31 (S154, the T&L kernels' asm) is held */
/* .899 (T897 on all three boards): S155, S157 (noise) and S156 (-25% to -28% a full-palette change) fixed on; S158 deleted (-1.4% to -2.4%
 * on pitlane); S146 (the DRV's, +2.4% to +3.9% stretched) fixed on. Bits 4, 7, 8, 9 free */
/* (.898's S159, bit 10: deleted in .900A, T899 slower on every board) */
/* .900I (CRITIQUE_R18B): two live items on freed bits: S232 bit 0 (BC 4D0000x: VX_rec_flip takes no lock once a recording has ended),
 * S233 bit 1 (BC 4D0010x: the fog colour's three /255 divides by shifts, exact for all 256 inputs) */
/* .900J (the open list S208 - S224, FINDINGS_SINCE_900B): bit 2 S210 (BC 4D0020x), 3 S211 (4D0030x), 4 S212 (4D0040x), 5 S213 (4D0050x),
 * 6 S217 (4D0060x, the HAL), 8 S209 (4D0080x, the T&L kernels: _tnk_cv2_b), 9 S224 (4D0090x, the ICD). Bit 7: S234 from .900L (S208 not built: its
 * register saves went with S202, hard-coded .900H; the rest are single instructions in VXKBENCH's chosen bytes) */
/* .900M (T900L, the F8 VX855, live A-B-B-A; winners on, noise on as it ran (T900G's rule), losers dumped with their tests). The word is
 * empty again: every bit free.
 *   fixed on: S234 (the colour key's rim: VXCKFR rim-free in all three formats, no time lost), S235 (a fix, M03 B1: -0.67% pitlane within
 *     a 0.56% spread), S236 (VXLOWRES step h: +23.5% to +28.7% a scaled present at 8 bits), S238 (noise), S239 (+0.16% VXC_SW, +0.06%
 *     VXM_SW), S241 (VXVSAB +1.4% a vertex shader frame, the pictures the same), S243 (noise), S246 (noise), S247 (+0.58% pitlane)
 *   dumped: S237 (VXM_SW -0.15%, VXM_HW -0.04%), S240 (VXM_HW -0.07%, city-bloom -0.01%, one row faster), S242 (VXM_HW -0.05%,
 *     city-bloom -0.03%), S244 (VXM_SW -0.06%) */
/* (S245 and S248 were not built: .880's S62 and .900C's S206, measured before) */
#define SPD6_ALL 0UL
#define SPD6_ON(b) ((vx_d3d_spd888&(b))!=0)
#endif
