#ifndef VX_SPD868_H
#define VX_SPD868_H
/* .868: SPD868's DLL half (hard-coded .870), shared by the HAL and its DirectX 8 layer (vx_d3d_dx8.inc, which the host test dx8_host includes alone) */
/* .868 (SPD868, CRITIQUE_R8_866 SPEED): a * b fits 32 bits (b > 0), with no divide: both below 2^16, or the 64-bit product
 * (a <= ~0 / b exactly when a * b <= ~0) */
#define DX8_MFIT(a,b) ((((uint32_t)(a))|((uint32_t)(b)))<65536UL||(uint64_t)(uint32_t)(a)*(uint32_t)(b)<=0xFFFFFFFFUL) /* (hard-coded .870: SPD868 neutral to +0.1%, exact) */
/* .869 (SPD869, CRITIQUE_R8_866_U2 speed): x / 3 by multiply below 65,536 (exact), a divide above */
#define DIV3_869(x) ((uint32_t)(x)<65536UL?(uint32_t)(((uint32_t)(x)*0xAAABUL)>>17):(uint32_t)(x)/3U) /* .871: hard-coded (T869) */
#endif
