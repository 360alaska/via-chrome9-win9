#!/usr/bin/env python3
"""tnl_asm.py (.741): the driver's T&L group kernels for the board (vx_tnl_sse.asm, Open Watcom wasm).

The HAL is built for the 486 and wasm refuses SSE mnemonics, so the kernels are assembled here
(i686, flat, no relocations) and written as `db` bytes. Each is cdecl with one argument, the tnk_frame
(vx_d3d_tnl_soa.inc). _tnk_light, _tnk_light_k and _tnk_plight are the
rescheduled sequences below: same products and the same association as .740, two dots in flight,
the matrix and the normalized normal kept in registers. _tnk_light_k is _tnk_light without the
normal transform (it loads nv). _tnk_spec, _tnk_cv and _tnk_splight stay the clang sequences of
the C in vx_d3d_tnl_soa.inc: regenerated when clang is on PATH, otherwise copied out of the
asm already written so a run here cannot put the old position and light kernels back.

R1 (the T&L reworked): _tnk_pos, _tnk_pos_o and _tnk_vcodes are gone; the positions, the range draw's lighting,
attributes, cull and packet copies are the _tnq_ kernels, compiled by clang from part 3 of the C (NEW below)
with -mtune=atom: the Atom is the in-order x86 the compiler knows, and its order of independent operations
suits the C7 (also in order: 6 cycles of latency on an SSE sum or product, one started every 2), where the
default order makes each product wait for the one before it. No auto-vectorizing: it puts constants in memory.
No padding in front of loops: the compiler pads inner loops too, and a padding byte is a 1-cycle instruction
run at every pass of the loop around it (82 of them inside tnq_lit's loops with the default).

  python3 tnl_asm.py
  python3 tools/tnl_asm.py
"""
import struct,subprocess,sys,re,tempfile,shutil
from pathlib import Path
HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE));import kernel_hash # .882 (R10-162): the source's hash in the header
SRC=HERE if (HERE/'vx_d3d_tnl_soa.inc').exists() else HERE.parent/'src'
# board tnk_frame offsets the kernels were written against (TNK_OFF in vx_d3d_tnl_soa.inc)
F={'m':0,'vp':256,'e':384,'nm':640,'ld':784,'lc':1296,'base':1808,'fog':1872,'nl':1936,'lit':1940,'fogmode':1944,'rfog':1948,'nnorm':1952,'haveN':1956,
 'stride':1960,'n':1964,'first':1968,'reuse_diffuse':1972,'eye_z_ready':1976,'gx':1984,'gy':2000,'gz':2016,'gnx':2032,'gny':2048,'gnz':2064,'gdc':2080,'gsc':2096,'od':2112,'os':2128,
 'k255':2144,'kone':2160,'khalf':2176,'kl2e':2192,'kexpc':2208,'kneg80':2336,'kinf':2352,'ksign':2368,'k127':2384,'kmask24':2400,'kb':2416,'k7f':2512,
 'sx':2528,'sy':2532,'sz':2536,'cx':2540,'cy':2544,'cz':2548,'cw':2552,'rw':2556,'cc':2560,'rec':2564,'scratch':2576,
 'npl':2704,'pp':2720,'pr':3104,'pdc':3616,'pac':4000,'vc':8980,'vacc':9008,'kvc':9024,'nv':9088,'ev':9136,'nready':9184}
def o(name,i=0):return F[name]+i

# .880 (CRITIQUE_R12_878 R10-92, the rest of R10-83): the normal's rescale before its square root, the same operations in the same order as
# tnk_nscale (vx_d3d_tnl_soa.inc): |N|^2 (xmm0) below qnlo (2^-100) or above qnhi (2^100) has N (xmm1-3) scaled by qnup (2^100) or qndn
# (2^-100) and the square made again; xmm4-7 and ecx are free there in every kernel that normalizes (the light kernels load them after).
NRESCALE = """ movaps xmm5,xmm0
 cmpltps xmm5,[eax+10608]
 movups xmm6,[eax+10624]
 cmpltps xmm6,xmm0
 movaps xmm7,xmm5
 orps xmm7,xmm6
 movmskps ecx,xmm7
 test ecx,ecx
 jz 29f
 andps xmm5,[eax+10640]
 andps xmm6,[eax+10656]
 orps xmm5,xmm6
 andnps xmm7,[eax+2160]
 orps xmm5,xmm7
 mulps xmm1,xmm5
 mulps xmm2,xmm5
 mulps xmm3,xmm5
 movaps xmm0,xmm1
 mulps xmm0,xmm1
 movaps xmm4,xmm2
 mulps xmm4,xmm2
 addps xmm0,xmm4
 movaps xmm4,xmm3
 mulps xmm4,xmm3
 addps xmm0,xmm4
29:
"""
def with_rescale(text):
 k=text.count(' sqrtps xmm0,xmm0\n')
 if k!=1:sys.exit('NRESCALE: %d normalizing square roots in a kernel (one expected)'%k)
 return text.replace(' sqrtps xmm0,xmm0\n',NRESCALE+' sqrtps xmm0,xmm0\n')
LIGHT = r"""_tnk_light:
 push ebx
 push esi
 push edi
 push ebp
 mov eax,[esp+20]
 movups xmm4,[eax+2160]
 mov esi,[eax+1944]
 test esi,esi
 jz 3f
 cmp dword ptr [eax+1976],0
 je 13f
 movups xmm0,[eax+2016]
 movups xmm1,[eax+2368]
 andnps xmm1,xmm0
 jmp 2f
13:
 movups xmm5,[eax+1984]
 movups xmm6,[eax+2000]
 movups xmm7,[eax+2016]

 movups xmm0,[eax+416]
 mulps xmm0,xmm5
 movups xmm1,[eax+480]
 mulps xmm1,xmm6
 addps xmm0,xmm1
 movups xmm1,[eax+544]
 mulps xmm1,xmm7
 addps xmm0,xmm1
 movups xmm1,[eax+608]
 addps xmm0,xmm1
 cmp dword ptr [eax+1948],0
 jne 12f
 movups xmm1,[eax+2368]
 andnps xmm1,xmm0
 jmp 2f
12:
 mulps xmm0,xmm0
 movaps xmm4,xmm0

 movups xmm0,[eax+384]
 mulps xmm0,xmm5
 movups xmm1,[eax+448]
 mulps xmm1,xmm6
 addps xmm0,xmm1
 movups xmm1,[eax+512]
 mulps xmm1,xmm7
 addps xmm0,xmm1
 movups xmm1,[eax+576]
 addps xmm0,xmm1
 mulps xmm0,xmm0
 movaps xmm3,xmm0

 movups xmm0,[eax+400]
 mulps xmm0,xmm5
 movups xmm1,[eax+464]
 mulps xmm1,xmm6
 addps xmm0,xmm1
 movups xmm1,[eax+528]
 mulps xmm1,xmm7
 addps xmm0,xmm1
 movups xmm1,[eax+592]
 addps xmm0,xmm1
 mulps xmm0,xmm0
 addps xmm3,xmm0
 addps xmm3,xmm4
 sqrtps xmm1,xmm3
2:
 cmp esi,3
 jne 4f
 movups xmm4,[eax+1888]
 subps xmm4,xmm1
 divps xmm4,[eax+1904]
 jmp 3f
4:
 movups xmm0,[eax+1872]
 mulps xmm0,xmm1
 cmp esi,1
 je 5f
 mulps xmm0,xmm0
5:
 xorps xmm2,xmm2
 subps xmm2,xmm0
 call 8f
3:
 movups [eax+2624],xmm4
 cmp dword ptr [eax+1940],0
 je 6f
 cmp dword ptr [eax+1972],0
 jne 14f
 cmp dword ptr [eax+1956],0
 je 15f
 movups xmm0,[eax+2032]
 movups xmm1,[eax+2048]
 movups xmm2,[eax+2064]
 movups xmm3,[eax+640]
 movups xmm4,[eax+656]
 mulps xmm3,xmm0
 mulps xmm4,xmm0
 movups xmm5,[eax+688]
 movups xmm6,[eax+704]
 mulps xmm5,xmm1
 mulps xmm6,xmm1
 addps xmm3,xmm5
 addps xmm4,xmm6
 movups xmm5,[eax+736]
 movups xmm6,[eax+752]
 mulps xmm5,xmm2
 mulps xmm6,xmm2
 addps xmm3,xmm5
 addps xmm4,xmm6
 movups xmm5,[eax+672]
 mulps xmm5,xmm0
 movups xmm6,[eax+720]
 mulps xmm6,xmm1
 addps xmm5,xmm6
 movups xmm6,[eax+768]
 mulps xmm6,xmm2
 addps xmm5,xmm6
 movaps xmm1,xmm3
 movaps xmm2,xmm4
 movaps xmm3,xmm5
 cmp dword ptr [eax+1952],0
 je 10f
 movaps xmm0,xmm1
 mulps xmm0,xmm1
 movaps xmm4,xmm2
 mulps xmm4,xmm2
 addps xmm0,xmm4
 movaps xmm4,xmm3
 mulps xmm4,xmm3
 addps xmm0,xmm4
 sqrtps xmm0,xmm0
 xorps xmm6,xmm6
 cmpltps xmm6,xmm0
 movups xmm7,[eax+2160]
 divps xmm7,xmm0
 andps xmm7,xmm6
 movaps xmm0,xmm1
 mulps xmm0,xmm7
 andps xmm0,xmm6
 movaps xmm4,xmm6
 andnps xmm4,xmm1
 orps xmm0,xmm4
 movaps xmm4,xmm2
 mulps xmm4,xmm7
 andps xmm4,xmm6
 movaps xmm5,xmm6
 andnps xmm5,xmm2
 orps xmm4,xmm5
 movaps xmm5,xmm3
 mulps xmm5,xmm7
 andps xmm5,xmm6
 movaps xmm7,xmm6
 andnps xmm7,xmm3
 orps xmm5,xmm7
 movaps xmm1,xmm0
 movaps xmm2,xmm4
 movaps xmm3,xmm5
10:
 movups xmm5,[eax+1808]
 movups xmm6,[eax+1824]
 movups xmm7,[eax+1840]
 mov ecx,[eax+1936]
 test ecx,ecx
 jz 7f
 mov edx,eax
11:
 movaps xmm0,xmm1
 mulps xmm0,[edx+784]
 movaps xmm4,xmm2
 mulps xmm4,[edx+800]
 addps xmm0,xmm4
 movaps xmm4,xmm3
 mulps xmm4,[edx+816]
 addps xmm0,xmm4
 xorps xmm4,xmm4
 cmpltps xmm4,xmm0
 andps xmm0,xmm4
 movaps xmm4,xmm0
 mulps xmm4,[edx+1296]
 addps xmm5,xmm4
 movaps xmm4,xmm0
 mulps xmm4,[edx+1312]
 addps xmm6,xmm4
 movaps xmm4,xmm0
 mulps xmm4,[edx+1328]
 addps xmm7,xmm4
 add edx,64
 dec ecx
 jnz 11b
 jmp 7f
15:
 movups xmm5,[eax+1808]
 movups xmm6,[eax+1824]
 movups xmm7,[eax+1840]
7:
 xorps xmm1,xmm1

 mulps xmm5,[eax+2144]
 maxps xmm5,[eax+352]
 minps xmm5,[eax+2144]
 cvtps2dq xmm5,xmm5
 packssdw xmm5,xmm5
 packuswb xmm5,xmm1

 mulps xmm6,[eax+2144]
 maxps xmm6,[eax+352]
 minps xmm6,[eax+2144]
 cvtps2dq xmm6,xmm6
 packssdw xmm6,xmm6
 packuswb xmm6,xmm1

 mulps xmm7,[eax+2144]
 maxps xmm7,[eax+352]
 minps xmm7,[eax+2144]
 cvtps2dq xmm7,xmm7
 packssdw xmm7,xmm7
 packuswb xmm7,xmm1
 movups xmm0,[eax+1856]

 mulps xmm0,[eax+2144]
 maxps xmm0,[eax+352]
 minps xmm0,[eax+2144]
 cvtps2dq xmm0,xmm0
 packssdw xmm0,xmm0
 packuswb xmm0,xmm1
 punpcklbw xmm5,xmm7
 punpcklbw xmm6,xmm0
 punpcklbw xmm5,xmm6
 movups [eax+2112],xmm5
14:
 xorps xmm1,xmm1
 movups xmm0,[eax+2624]

 mulps xmm0,[eax+2144]
 maxps xmm0,[eax+352]
 minps xmm0,[eax+2144]
 cvtps2dq xmm0,xmm0
 packssdw xmm0,xmm0
 packuswb xmm0,xmm1
 movaps xmm2,xmm1
 punpcklbw xmm2,xmm0
 movaps xmm3,xmm1
 punpcklbw xmm3,xmm2
 movups [eax+2128],xmm3
 jmp 9f
6:
 xorps xmm1,xmm1
 movups xmm0,[eax+2624]

 mulps xmm0,[eax+2144]
 maxps xmm0,[eax+352]
 minps xmm0,[eax+2144]
 cvtps2dq xmm0,xmm0
 packssdw xmm0,xmm0
 packuswb xmm0,xmm1
 movaps xmm2,xmm1
 punpcklbw xmm2,xmm0
 movaps xmm3,xmm1
 punpcklbw xmm3,xmm2
 movups xmm0,[eax+2080]
 movups [eax+2112],xmm0
 movups xmm0,[eax+2096]
 pand xmm0,[eax+2400]
 por xmm0,xmm3
 movups [eax+2128],xmm0
9:
 pop ebp
 pop edi
 pop esi
 pop ebx
 ret

8:
 movaps xmm3,xmm2
 movups xmm0,[eax+2336]
 cmpltps xmm0,xmm2
 xorps xmm4,xmm4
 movaps xmm1,xmm2
 cmpltps xmm1,xmm4
 push ecx
 movmskps ecx,xmm0
 xorps xmm7,xmm7
 cmpleps xmm7,xmm3
 test ecx,ecx
 jz 82f
 movmskps ecx,xmm7
 cmp ecx,15
 je 83f
 pop ecx
 xorps xmm4,xmm4
 maxps xmm2,[eax+2336]
 minps xmm2,xmm4
 mulps xmm2,[eax+2192]
 cvttps2dq xmm4,xmm2
 cvtdq2ps xmm5,xmm4
 movaps xmm6,xmm2
 cmpltps xmm6,xmm5
 psrld xmm6,31
 psubd xmm4,xmm6
 cvtdq2ps xmm5,xmm4
 movaps xmm6,xmm2
 subps xmm6,xmm5
 movups xmm5,[eax+2304]
 mulps xmm5,xmm6
 addps xmm5,[eax+2288]
 mulps xmm5,xmm6
 addps xmm5,[eax+2272]
 mulps xmm5,xmm6
 addps xmm5,[eax+2256]
 mulps xmm5,xmm6
 addps xmm5,[eax+2240]
 mulps xmm5,xmm6
 addps xmm5,[eax+2224]
 mulps xmm5,xmm6
 addps xmm5,[eax+2208]
 paddd xmm4,[eax+2384]
 pslld xmm4,23
 mulps xmm5,xmm4
 andps xmm5,xmm0
 andps xmm5,xmm1
 movups xmm4,[eax+2160]
 xorps xmm0,xmm0
 movaps xmm7,xmm0
 cmpleps xmm7,xmm3
 andps xmm4,xmm7
 orps xmm5,xmm4
 movaps xmm4,xmm5
 ret
82:
 pop ecx
 xorps xmm0,xmm0
 xorps xmm4,xmm4
 xorps xmm5,xmm5
 ret
83:
 pop ecx
 xorps xmm0,xmm0
 movups xmm4,[eax+2160]
 movaps xmm5,xmm4
 ret
"""
# .900L (S243, R18_900K I01 S9; fixed on .900M, T900L noise, T900G's rule: the frame's expq test gone): the fog's e^x (label 8) answers at once when
# every lane is at or below -80 or not a number (0: the lo mask empty) or every lane is 0 or above (kone), as tnk_exp's C; ecx kept
# .743: POS_O, the hand-written tnk_pos of .544-.741 (195 instructions), kept for out-of-order processors: T742, VX900 (Nano): the rewritten one 19% slower; VX855 (C7): 9% faster
# .900A (CRITIQUE_R17D R10-412): a NaN |l|^2 kept NaN through the distance (the range test fails: no light) and a NaN q selected
# as the reciprocal (NaN, made 0 by the ordered test): both masks gain an unordered test (cmpunordps), as the C
PLIGHT = r"""_tnk_plight:
 push ebx
 push esi
 push edi
 push ebp
 mov eax,[esp+20]
 movups xmm5,[eax+1984]
 movups xmm6,[eax+2000]
 movups xmm7,[eax+2016]
 movups xmm0,[eax+384]
 movups xmm1,[eax+400]
 mulps xmm0,xmm5
 mulps xmm1,xmm5
 movups xmm2,[eax+448]
 movups xmm3,[eax+464]
 mulps xmm2,xmm6
 mulps xmm3,xmm6
 addps xmm0,xmm2
 addps xmm1,xmm3
 movups xmm2,[eax+512]
 movups xmm3,[eax+528]
 mulps xmm2,xmm7
 mulps xmm3,xmm7
 addps xmm0,xmm2
 addps xmm1,xmm3
 movups xmm2,[eax+576]
 movups xmm3,[eax+592]
 addps xmm0,xmm2
 addps xmm1,xmm3
 movups [eax+2576],xmm0
 movups [eax+2592],xmm1
 movups xmm0,[eax+416]
 mulps xmm0,xmm5
 movups xmm2,[eax+480]
 mulps xmm2,xmm6
 addps xmm0,xmm2
 movups xmm2,[eax+544]
 mulps xmm2,xmm7
 addps xmm0,xmm2
 movups xmm2,[eax+608]
 addps xmm0,xmm2
 movups [eax+2608],xmm0
 xorps xmm1,xmm1
 xorps xmm2,xmm2
 xorps xmm3,xmm3
 cmp dword ptr [eax+1956],0
 je 10f
 movups xmm0,[eax+2032]
 movups xmm1,[eax+2048]
 movups xmm2,[eax+2064]
 movups xmm3,[eax+640]
 movups xmm4,[eax+656]
 mulps xmm3,xmm0
 mulps xmm4,xmm0
 movups xmm5,[eax+688]
 movups xmm6,[eax+704]
 mulps xmm5,xmm1
 mulps xmm6,xmm1
 addps xmm3,xmm5
 addps xmm4,xmm6
 movups xmm5,[eax+736]
 movups xmm6,[eax+752]
 mulps xmm5,xmm2
 mulps xmm6,xmm2
 addps xmm3,xmm5
 addps xmm4,xmm6
 movups xmm5,[eax+672]
 mulps xmm5,xmm0
 movups xmm6,[eax+720]
 mulps xmm6,xmm1
 addps xmm5,xmm6
 movups xmm6,[eax+768]
 mulps xmm6,xmm2
 addps xmm5,xmm6
 movaps xmm1,xmm3
 movaps xmm2,xmm4
 movaps xmm3,xmm5
 cmp dword ptr [eax+1952],0
 je 10f
 movaps xmm0,xmm1
 mulps xmm0,xmm1
 movaps xmm4,xmm2
 mulps xmm4,xmm2
 addps xmm0,xmm4
 movaps xmm4,xmm3
 mulps xmm4,xmm3
 addps xmm0,xmm4
 sqrtps xmm0,xmm0
 xorps xmm6,xmm6
 cmpltps xmm6,xmm0
 movups xmm7,[eax+2160]
 divps xmm7,xmm0
 andps xmm7,xmm6
 movaps xmm0,xmm1
 mulps xmm0,xmm7
 andps xmm0,xmm6
 movaps xmm4,xmm6
 andnps xmm4,xmm1
 orps xmm0,xmm4
 movaps xmm4,xmm2
 mulps xmm4,xmm7
 andps xmm4,xmm6
 movaps xmm5,xmm6
 andnps xmm5,xmm2
 orps xmm4,xmm5
 movaps xmm5,xmm3
 mulps xmm5,xmm7
 andps xmm5,xmm6
 movaps xmm7,xmm6
 andnps xmm7,xmm3
 orps xmm5,xmm7
 movaps xmm1,xmm0
 movaps xmm2,xmm4
 movaps xmm3,xmm5
10:
 movups [eax+2624],xmm1
 movups [eax+2640],xmm2
 movups [eax+2656],xmm3
 movups xmm5,[eax+8848]
 movups xmm6,[eax+8864]
 movups xmm7,[eax+8880]
 mov ecx,[eax+2704]
 test ecx,ecx
 jz 8f
 mov edx,eax
 mov ebx,eax
 mov ebp,1
1:
 test dword ptr [eax+9192],ebp
 jnz 2f
 movups xmm1,[edx+2720]
 subps xmm1,[eax+2576]
 movups xmm2,[edx+2736]
 subps xmm2,[eax+2592]
 movups xmm3,[edx+2752]
 subps xmm3,[eax+2608]
 movaps xmm0,xmm1
 mulps xmm0,xmm1
 movaps xmm4,xmm2
 mulps xmm4,xmm2
 addps xmm0,xmm4
 movaps xmm4,xmm3
 mulps xmm4,xmm3
 addps xmm0,xmm4
 movups [eax+2672],xmm0
 rsqrtps xmm4,xmm0
 mulps xmm0,xmm4
 mulps xmm0,xmm4
 subps xmm0,[eax+2160]
 mulps xmm0,[eax+2176]
 mulps xmm0,xmm4
 subps xmm4,xmm0
 movups xmm0,[eax+2672]
 cmpunordps xmm0,xmm0
 movups [eax+2688],xmm0
 movups xmm0,[eax+10608]
 cmpltps xmm0,[eax+2672]
 orps xmm0,[eax+2688]
 movups [eax+2688],xmm0
 movups xmm0,[eax+2672]
 mulps xmm0,xmm4
 andps xmm0,[eax+2688]
 movups [eax+2672],xmm0
 cmpleps xmm0,[ebx+3104]
 movmskps esi,xmm0
 test esi,esi
 jz 2f
 movaps xmm0,xmm1
 mulps xmm0,xmm4
 xorps xmm0,xmm1
 andps xmm0,[eax+2688]
 xorps xmm1,xmm0
 movaps xmm0,xmm2
 mulps xmm0,xmm4
 xorps xmm0,xmm2
 andps xmm0,[eax+2688]
 xorps xmm2,xmm0
 movaps xmm0,xmm3
 mulps xmm0,xmm4
 xorps xmm0,xmm3
 andps xmm0,[eax+2688]
 xorps xmm3,xmm0
 movups xmm0,[eax+2672]
 movups xmm4,[ebx+3136]
 mulps xmm4,xmm0
 addps xmm4,[ebx+3120]
 mulps xmm0,[ebx+3152]
 mulps xmm0,[eax+2672]
 addps xmm4,xmm0
 movaps xmm0,xmm4
 cmpunordps xmm0,xmm4
 movups [eax+2688],xmm0
 movups xmm0,[eax+10608]
 cmpltps xmm0,xmm4
 orps xmm0,[eax+2688]
 movups [eax+2688],xmm0
 rcpps xmm0,xmm4
 mulps xmm4,xmm0
 subps xmm4,[eax+2160]
 mulps xmm4,xmm0
 subps xmm0,xmm4
 xorps xmm0,[eax+2160]
 andps xmm0,[eax+2688]
 xorps xmm0,[eax+2160]
 movaps xmm4,xmm0
 cmpordps xmm4,[eax+352]
 andps xmm0,xmm4
 movups xmm4,[eax+2672]
 cmpleps xmm4,[ebx+3104]
 andps xmm0,xmm4
 test dword ptr [eax+8920],ebp
 jz 3f
 movaps xmm4,xmm0
 mulps xmm4,[edx+4000]
 addps xmm5,xmm4
 movaps xmm4,xmm0
 mulps xmm4,[edx+4016]
 addps xmm6,xmm4
 movaps xmm4,xmm0
 mulps xmm4,[edx+4032]
 addps xmm7,xmm4
3:
 cmp dword ptr [eax+1956],0
 je 2f
 mulps xmm1,[eax+2624]
 mulps xmm2,[eax+2640]
 addps xmm1,xmm2
 mulps xmm3,[eax+2656]
 addps xmm1,xmm3
 xorps xmm4,xmm4
 cmpltps xmm4,xmm1
 andps xmm1,xmm4
 mulps xmm1,xmm0
 movaps xmm4,xmm1
 mulps xmm4,[edx+3616]
 addps xmm5,xmm4
 movaps xmm4,xmm1
 mulps xmm4,[edx+3632]
 addps xmm6,xmm4
 movaps xmm4,xmm1
 mulps xmm4,[edx+3648]
 addps xmm7,xmm4
2:
 add edx,48
 add ebx,64
 add ebp,ebp
 dec ecx
 jnz 1b
8:
 cmp dword ptr [eax+1956],0
 je 9f
 movups xmm0,[eax+2624]
 movups [eax+9088],xmm0
 movups xmm0,[eax+2640]
 movups [eax+9104],xmm0
 movups xmm0,[eax+2656]
 movups [eax+9120],xmm0
 mov dword ptr [eax+9184],1
9:
 movups [eax+1808],xmm5
 movups [eax+1824],xmm6
 movups [eax+1840],xmm7
 movups xmm0,[eax+8896]
 movups [eax+1856],xmm0
 pop ebp
 pop edi
 pop esi
 pop ebx
 ret
"""
def assemble(name,text):
 """the function's bytes and a listing of (bytes, mnemonic) by instruction"""
 src=".intel_syntax noprefix\n.text\n.globl "+name+"\n"+text
 with tempfile.TemporaryDirectory() as d:
  s=Path(d)/'k.s';obj=Path(d)/'k.o';s.write_text(src)
  llvm=bool(shutil.which('clang') and shutil.which('llvm-objdump'))
  asm=['clang','--target=i686-linux-gnu','-c'] if llvm else ['as','--32']
  dump='llvm-objdump' if llvm else 'objdump'
  subprocess.run(asm+[str(s),'-o',str(obj)],check=True)
  rel=subprocess.check_output([dump,'-r',str(obj)],text=True)
  if re.search(r'^\s*[0-9a-f]+\s+R_',rel,re.M):sys.exit(name+': relocations in the kernel:\n'+rel)
  flags=['-d','-M','intel'] if llvm else ['-d','-w','-M','intel','--insn-width=16']
  listing=subprocess.check_output([dump,*flags,str(obj)],text=True)
  lines=[]
  for ln in listing.splitlines():
   m=re.match(r'^\s*([0-9a-f]+):\s*((?:[0-9a-f]{2}\s+)+)(.*)',ln)
   if m:lines.append((bytes.fromhex(m.group(2)),m.group(3).strip()))
  binary=Path(d)/'k.bin'
  objcopy=shutil.which('llvm-objcopy') or shutil.which('objcopy')
  subprocess.run([objcopy,'-O','binary','-j','.text',str(obj),str(binary)],check=True)
  if b''.join(b for b,_ in lines)!=binary.read_bytes():sys.exit(name+': listing did not cover .text')
 return lines

# (.886's frame_aligned for S107's aligned lighting builds: T887 a loss, gone .888)
def wasm(name,lines):
 out=[f'public {name}',f'{name} proc near']
 for b,mn in lines:out.append(' db '+','.join('0%02Xh'%x for x in b)+' ; '+mn)
 out.append(f'{name} endp');return '\n'.join(out)
def compile_c(name,kernel,sig='tnk_frame *f',args='f',ret='void',parts=(1,2),flags=()):
 """.651: a kernel compiled from its C in src/vx_d3d_tnl_soa.inc (the TNK KERNELS parts) by clang for i686 with SSE2, as the bytes of
 one function: no relocations (no constant in memory, no call out), the stack realigned in its prologue (the board's callers keep 4
 bytes). The host's build of the same C runs the same operations in the same order (clang may swap an addition's or a product's two
 operands, which gives the same bits), so tests/test_tnl_asm.c still compares the board's bytes with the host's C."""
 src=(SRC/'vx_d3d_tnl_soa.inc').read_text()
 part=lambda n:src[src.index('/* TNK KERNELS BEGIN %d'%n):src.index('/* TNK KERNELS END %d */'%n)]
 c='#include <stdint.h>\n#include <stddef.h>\n'+''.join(part(n) for n in parts)+'\n__attribute__((used,noinline)) %s %s(%s){%s%s(%s);}\n'%(ret,name,sig,'' if ret=='void' else 'return ',kernel,args)
 with tempfile.TemporaryDirectory() as d:
  cf=Path(d)/'k.c';obj=Path(d)/'k.o';cf.write_text(c)
  subprocess.run(['clang','--target=i686-linux-gnu','-O2','-msse2','-mstackrealign','-fno-pic','-ffreestanding','-fno-builtin','-fno-stack-protector',
   '-fno-asynchronous-unwind-tables','-fno-unwind-tables','-fno-jump-tables','-w',*flags,'-c',str(cf),'-o',str(obj)],check=True)
  rel=subprocess.check_output(['llvm-objdump','-r',str(obj)],text=True)
  if re.search(r'^\s*[0-9a-f]+\s+R_',rel,re.M):sys.exit(name+': relocations in the compiled kernel:\n'+rel)
  syms=subprocess.check_output(['llvm-objdump','-t',str(obj)],text=True)
  m=re.search(r'^([0-9a-f]+)\s+g\s+F\s+\.text\s+([0-9a-f]+)\s+'+re.escape(name)+r'$',syms,re.M)
  if not m or int(m.group(1),16)!=0:sys.exit(name+': not the only function at the start of .text:\n'+syms)
  listing=subprocess.check_output(['llvm-objdump','-d','-M','intel','--no-show-raw-insn',str(obj)],text=True)
  if re.search(r'\bcall\b',listing):sys.exit(name+': a call in the compiled kernel')
  listing=subprocess.check_output(['llvm-objdump','-d','-M','intel',str(obj)],text=True)
  lines=[]
  for ln in listing.splitlines():
   mm=re.match(r'^\s*([0-9a-f]+):\s*((?:[0-9a-f]{2}\s)+)\s*(.*)',ln)
   if mm:lines.append((bytes.fromhex(mm.group(2)),mm.group(3).split('#')[0].strip()))
  binary=Path(d)/'k.bin'
  subprocess.run([shutil.which('llvm-objcopy') or shutil.which('objcopy'),'-O','binary','-j','.text',str(obj),str(binary)],check=True)
  if b''.join(b for b,_ in lines)!=binary.read_bytes():sys.exit(name+': listing did not cover .text')
 return lines
def listed(name,code):
 """.746: a kernel kept as bytes (tools/tnl_win.py), listed by llvm-objdump for the .asm's comments; without llvm-objdump one row, no listing."""
 if not (shutil.which('clang') and shutil.which('llvm-objdump')):return [(code,'(no listing)')]
 with tempfile.TemporaryDirectory() as d:
  sf=Path(d)/'k.s';obj=Path(d)/'k.o';sf.write_text('.text\n'+''.join(' .byte '+','.join('0x%02x'%x for x in code[i:i+16])+'\n' for i in range(0,len(code),16)))
  subprocess.run(['clang','--target=i686-linux-gnu','-c',str(sf),'-o',str(obj)],check=True)
  listing=subprocess.check_output(['llvm-objdump','-d','-M','intel',str(obj)],text=True)
 lines=[]
 for ln in listing.splitlines():
  mm=re.match(r'^\s*([0-9a-f]+):\s*((?:[0-9a-f]{2}\s)+)\s*(.*)',ln)
  if mm:lines.append((bytes.fromhex(mm.group(2)),mm.group(3).split('#')[0].strip()))
 if b''.join(b for b,_ in lines)!=code or any(re.match(r'call|int\b|out|in\b|cli|sti|hlt',m) for _,m in lines):sys.exit(name+': the listing does not cover the bytes, or an instruction that has no place in a kernel')
 return lines
def clamp_bytes(name,code):
 """.830 (advisor k): a kernel kept as bytes (tools/tnl_win.py) with minps [k255] put after each mulps by [k255] (the colour bytes held at 255
 before cvtps2dq: a sum past 2^31 / 255 converted to 80000000h and packed as 0, black). The relative branches are moved to match; a short
 branch that no longer reaches stops the build."""
 rows=listed(name,code)
 if rows and rows[0][1]=='(no listing)':sys.exit(name+': no llvm-objdump to place the clamps')
 k255=F['k255'];out=[];newoff={};old=0;added=0;branches=[];nres_n=[0]
 for b,mn in rows:
  newoff[old]=old+added
  nb=bytearray(b)
  out.append([old,nb,mn])
  if bytes(b)==b'\x0f\x51\xc0': # .880 (R10-92): sqrtps xmm0, xmm0, the normal's square root: NRESCALE before it (a branch to it runs the rescale too)
   nr=b''.join(x for x,_ in assemble('_nres','_nres:\n'+NRESCALE));out.insert(len(out)-1,[None,bytearray(nr),'(NRESCALE)']);newoff[old]=old+added;added+=len(nr);nres_n[0]+=1
  if len(b)>=3 and b[0]==0x0F and b[1]==0x59 and re.search(r'mulps\s+xmm\d,\s*xmmword ptr \[eax \+ 0x%x\]'%k255,mn):
   if len(b)!=7 or (b[2]&0xC7)!=0x80:sys.exit(name+': a mulps by k255 not in the [eax + disp32] form')
   xb=bytearray(b[:3])+bytearray(struct.pack('<i',352));xb[1]=0x5F;out.append([None,xb,mn.replace('mulps','maxps').replace('0x%x'%k255,'0x160')]);added+=len(xb) # .880 (review of .880, R10-90): maxps [vp[6] = 0] first: a NaN becomes 0, as the C's bound-first minps makes it (same bytes for every other value)
   mb=bytearray(b);mb[1]=0x5D;out.append([None,mb,mn.replace('mulps','minps')]);added+=len(mb)
  old+=len(b)
 newoff[old]=old+added
 # branches: rel8 (70-7F, EB), rel32 (0F 80-8F, E9). .880 (R10-92): each branch's target taken as an original offset first, then laid out
 # again until every one reaches: a short branch the inserted code put out of reach is widened to its rel32 form (jcc 0F 8x, jmp E9)
 idx_of={};tgt={}
 for i,r in enumerate(out):
  if r[0] is not None and r[0] not in idx_of:idx_of[r[0]]=i
 for i,r in enumerate(out): # NRESCALE sits before its square root: a branch to the root runs it too
  if r[2]=='(NRESCALE)':idx_of[out[i+1][0]]=i
 idx_of[old]=len(out)
 for i,r in enumerate(out):
  o,b,mn=r
  if o is None:continue
  if b[0] in range(0x70,0x80) or b[0]==0xEB:tgt[i]=o+len(b)+int.from_bytes(b[1:2],'little',signed=True)
  elif b[0]==0xE8:sys.exit(name+': a call (E8 rel32) in a clamped kernel: not moved by the clamps (.843, REVIEW_841K 8e: stop rather than patch it wrong)')
  elif (b[0]==0x0F and b[1] in range(0x80,0x90)) or b[0]==0xE9:k=2 if b[0]==0x0F else 1;tgt[i]=o+len(b)+int.from_bytes(b[k:k+4],'little',signed=True)
 for i,t in tgt.items():
  if t not in idx_of:sys.exit(name+': a branch into the middle of an instruction')
 while True:
  pos=[];p=0
  for r in out:pos.append(p);p+=len(r[1])
  pos.append(p);wid=0
  for i,t in tgt.items():
   b=out[i][1];j=idx_of[t]
   if b[0] in range(0x70,0x80) or b[0]==0xEB:
    rel=pos[j]-(pos[i]+len(b))
    if -128<=rel<=127:b[1:2]=rel.to_bytes(1,'little',signed=True)
    else:out[i][1]=bytearray([0x0F,0x80+(b[0]-0x70),0,0,0,0]) if b[0]!=0xEB else bytearray([0xE9,0,0,0,0]);wid+=1
   else:
    k=2 if b[0]==0x0F else 1;rel=pos[j]-(pos[i]+len(b));b[k:k+4]=rel.to_bytes(4,'little',signed=True)
  if not wid:break
 if nres_n[0]!=1:sys.exit(name+': %d normalizing square roots (sqrtps xmm0, xmm0) in the kept bytes, one expected for NRESCALE'%nres_n[0])
 return bytes(b''.join(bytes(r[1]) for r in out))
def gas_bytes(name,lines):
 return '%s:\n'%name+''.join(' .byte '+','.join('0x%02x'%x for x in b)+' # '+mn+'\n' for b,mn in lines)

def kept(prev,name):
 a=prev.index('public %s\n'%name)
 b=prev.index('%s endp'%name,a)+len('%s endp'%name)
 return prev[a:b]
PIN={'_tnk_light_h':0,'_tnk_plight':0,'_tnk_light':0,'_tnk_light_k':0, # .900H: the S201 builds' place (64-byte aligned, as T900G measured them)
     '_tnk_splight':47,'_tnk_spec':38,'_tnk_cv':45,'_tnk_bounds':62}
# R1: the reworked kernels (part 3 of the C): name, C function, signature, arguments, return type. Each starts a 64-byte line (no PIN).
FR='tnk_frame *f'
NEW=[('_tnq_pos','tnq_pos',FR,'f','void'), # .888 (T887): S108's _tnq_cull3, S121's _tnq_packs3, S122's _tnq_packv3 replace _tnq_cull2, _tnq_packs, _tnq_packv; S120's _tnq_ixmap3 dumped
 # .883 (T882AB): S79 kept; S78 (_tnq_pos2), S55 (_tnq_cullc), S56 (_tnq_lit1, _tnq_lit1p), S62 (_tnq_packv2) dumped; the kept items' old forms (_tnq_gpos, _tnq_vcodes, _tnq_lit, _tnq_lit4, _tnq_attr, _tnq_cull) deleted
 ('_tnq_bbxy','tnq_bbxy',FR,'f','void'),
 ('_tnq_vc','tnq_vc',FR,'f','void'),
 ('_tnq_litp','tnq_litp',FR,'f','void'),('_tnq_lit4p','tnq_lit4p',FR,'f','void'), # .881 (S73)
 ('_tnq_gpos2','tnq_gpos2',FR,'f','void'),('_tnq_vcodes2','tnq_vcodes2',FR,'f','void'), # .881 (S74, S75)

 ('_tnq_ixadd','tnq_ixadd','uint16_t *dst,const uint8_t *src,uint32_t n,uint32_t d','dst,src,n,d','void'),
 ('_tnq_ixmap','tnq_ixmap','uint16_t *dst,const uint8_t *src,uint32_t n,const uint16_t *slot,uint32_t bias','dst,src,n,slot,bias','void'),
 ('_tnq_pack','tnq_pack','uint32_t *dst,const uint8_t *rec,uint32_t rst,const uint8_t *nd,uint32_t nv,uint32_t form,uint16_t *slot,uint32_t b0','dst,rec,rst,nd,nv,form,slot,b0','uint32_t'),
 ('_tnq_cull4','tnq_cull4',FR,'f','void'),('_tnq_attr3','tnq_attr3',FR,'f','void'), # .892 (S148)
 ('_tnq_packs3','tnq_packs3','uint32_t *dst,const uint8_t *rec,uint32_t rst,const uint8_t *nd,uint32_t nv,uint32_t form,uint16_t *slot,uint32_t b0','dst,rec,rst,nd,nv,form,slot,b0','uint32_t'),
 ('_tnq_packv3','tnq_packv3','uint32_t *dst,const uint8_t *rec,uint32_t rst,const uint8_t *nd,uint32_t nv,uint32_t form,uint16_t *slot,uint32_t b0,const float *lim','dst,rec,rst,nd,nv,form,slot,b0,lim','uint32_t'),
 ('_tnq_mm4','tnq_mm4','float *o,const float *a,const float *b','o,a,b','void'),
 ('_vsq_run','vsq_run','vsq_frame *f','f','void')] # .832: vertex shaders, four vertices at a time
NEWFLAGS=('-mtune=atom','-fno-vectorize','-fno-slp-vectorize','-falign-loops=1')
# .843 (REVIEW_841K 6a): the loop's exits jae / jb (a count not a whole number of groups stops at the end, not past it under the lock).
# _tnq_pos by hand: the same operations as the C's tnq_pos, in the same association (tests/test_tnq_asm.c compares every word), ordered
# for the C7: W first, the estimate (rcpps: 16 cycles in which nothing else starts, its answer 20 after it started) as soon as W is
# there, and the X, Y and Z sums and products placed between the Newton steps, each of which waits 6 cycles for the one before it.
# tools/c7est.py's estimate from the measured instruction times: 209 cycles a group of four against 256 for the compiler's order.
# The frame's places (vx_d3d_tnl_soa.inc asserts them): m 0, vp 256, kone 2160, qtwo 9296, qlo 9344, qlim 9376, qacc 9408, qn 10428,
# qsstride 10432, qdstride 10436, qsrc 10560, qdst 10564.
# .880 (CRITIQUE_R12_878 R10-91): z read in the y z pair at +4 (shufps 0xDD), not in a pair at +8 that ran four bytes past the vertex.
POSQ = r"""
_tnq_pos:
 push ebx
 push esi
 push edi
 push ebp
 mov eax,[esp+20]
 mov esi,[eax+10560]
 mov edi,[eax+10564]
 mov ecx,[eax+10432]
 mov edx,[eax+10436]
 mov ebx,[eax+10428]
 imul ebx,ecx
 add ebx,esi
 push ebx
 lea ebp,[ecx+2*ecx]
 lea ebx,[edx+2*edx]
 cmp esi,[esp]
 jae 9f
1:
 movlps xmm0,[esi]
 movlps xmm1,[esi+2*ecx]
 movlps xmm2,[esi+4]
 movlps xmm3,[esi+2*ecx+4]
 movhps xmm0,[esi+ecx]
 movhps xmm1,[esi+ebp]
 movhps xmm2,[esi+ecx+4]
 movhps xmm3,[esi+ebp+4]
 movaps xmm4,xmm0
 shufps xmm0,xmm1,0x88
 shufps xmm2,xmm3,0xDD
 shufps xmm4,xmm1,0xDD
 movaps xmm1,[eax+48]
 mulps xmm1,xmm0
 movaps xmm3,[eax+112]
 mulps xmm3,xmm4
 movaps xmm5,[eax+176]
 mulps xmm5,xmm2
 movaps xmm7,[eax]
 mulps xmm7,xmm0
 addps xmm1,xmm3
 movaps xmm6,[eax+64]
 mulps xmm6,xmm4
 movaps xmm3,[eax+128]
 mulps xmm3,xmm2
 addps xmm1,xmm5
 addps xmm7,xmm6
 movaps xmm6,[eax+16]
 mulps xmm6,xmm0
 addps xmm1,[eax+240]
 movaps xmm5,[eax+80]
 mulps xmm5,xmm4
 addps xmm7,xmm3
 movaps xmm3,[eax+144]
 mulps xmm3,xmm2
 mulps xmm0,[eax+32]
 addps xmm6,xmm5
 rcpps xmm5,xmm1
 mulps xmm4,[eax+96]
 addps xmm6,xmm3
 movaps xmm3,xmm1
 mulps xmm3,xmm5
 mulps xmm2,[eax+160]
 addps xmm0,xmm4
 movaps xmm4,[eax+9296]
 subps xmm4,xmm3
 addps xmm7,[eax+192]
 addps xmm0,xmm2
 mulps xmm5,xmm4
 addps xmm6,[eax+208]
 addps xmm0,[eax+224]
 mulps xmm1,xmm5
 movaps xmm3,[eax+2160]
 lea esi,[esi+4*ecx]
 subps xmm3,xmm1
 prefetcht0 [esi+4*ecx]
 prefetcht0 [esi+4*ecx+64]
 mulps xmm3,xmm5
 addps xmm5,xmm3
 mulps xmm7,xmm5
 mulps xmm6,xmm5
 mulps xmm0,xmm5
 addps xmm7,[eax+256]
 addps xmm6,[eax+288]
 addps xmm0,[eax+320]
 movaps xmm1,xmm7
 movaps xmm2,xmm0
 unpcklps xmm1,xmm6
 unpcklps xmm2,xmm5
 unpckhps xmm7,xmm6
 unpckhps xmm0,xmm5
 movlps [edi],xmm1
 movlps [edi+8],xmm2
 movhps [edi+edx],xmm1
 movhps [edi+edx+8],xmm2
 movlps [edi+2*edx],xmm7
 movlps [edi+2*edx+8],xmm0
 movhps [edi+ebx],xmm7
 movhps [edi+ebx+8],xmm0
 psubd xmm1,[eax+9344]
 psubd xmm7,[eax+9344]
 psubd xmm2,[eax+9360]
 psubd xmm0,[eax+9360]
 pcmpgtd xmm1,[eax+9376]
 pcmpgtd xmm7,[eax+9376]
 pcmpgtd xmm2,[eax+9392]
 pcmpgtd xmm0,[eax+9392]
 por xmm1,xmm7
 por xmm2,xmm0
 packssdw xmm1,xmm2
 por xmm1,[eax+9408]
 movdqa [eax+9408],xmm1
 lea edi,[edi+4*edx]
 cmp esi,[esp]
 jb 1b
9:
 pop ebx
 pop ebp
 pop edi
 pop esi
 pop ebx
 ret
"""
HANDQ={'_tnq_pos':POSQ} # .883: POSQ2 (S78) dumped
# .900C (CRITIQUE_R17D S201-S203, live A/B S201): the light kernels again with three exact edits, as text (the kept bytes listed back to
# assembler with a label at each branch target): S202 the pushes of registers a kernel never touches gone (ebx, edi, ebp in the three
# light kernels: esi keeps the fog mode; edi in _tnk_plight); S203 `psrld xmm6,31 ; psubd xmm4,xmm6` as `paddd xmm4,xmm6` (the compare
# mask is -1 where true); S201 with fog mode 0 the fog alpha written as pcmpeqd / pslld 24 (0xFF000000, what kone x 255 packs to) instead
# of the 10 to 12 instructions that pack it (the scratch store of kone stays: the frame's words are the same). test_tnl_asm holds the
# new builds to the C bit for bit as it does the old ones.
def to_text(name,code):
 rows=listed(name,code)
 if rows and rows[0][1]=='(no listing)':sys.exit(name+': no llvm-objdump to list the kept bytes')
 at=[];a=0
 for b,m in rows:at.append(a);a+=len(b)
 targets=set()
 for b,m in rows:
  q=re.match(r'(j\w+|call)\s+0x([0-9a-f]+) <',m)
  if q:targets.add(int(q.group(2),16))
 out=[name+':']
 for (b,m),ad in zip(rows,at):
  if ad in targets:out.append('L%04x:'%ad)
  q=re.match(r'(j\w+|call)\s+0x([0-9a-f]+) <',m)
  out.append(' '+(q.group(1)+' L%04x'%int(q.group(2),16) if q else m.replace('\t',' ')))
 return '\n'.join(out)+'\n'
def s243(name,text):
 """.900L (S243, R18_900K I01 S9): the board kernels' inlined e^x of the fog (from `cmpltps xmm1, xmm4` to `movaps xmm4, xmm5`) answers at
 once (.900M: fixed on, no expq test) when every lane is at or below -80 or not a number (0) or every lane is 0 or above
 (kone): the registers left as the long way leaves them (xmm0 0, xmm7 the 0 <= x mask, xmm4 = xmm5 the answer); ecx kept"""
 L=text.split('\n')
 st=[i for i in range(len(L)-1) if L[i].strip()=='cmpltps xmm1, xmm4' and L[i+1].strip()=='maxps xmm2, xmmword ptr [eax + 0x920]']
 nxt=lambda i:next((L[j].strip() for j in range(i+1,len(L)) if not L[j].strip().endswith(':')),'')
 en=[i for i in range(len(L)-1) if L[i].strip()=='movaps xmm4, xmm5' and nxt(i)=='movups xmmword ptr [eax + 0xa40], xmm4']
 if len(st)!=1 or len(en)!=1 or en[0]<st[0]:sys.exit(name+': S243 expected one fog e^x, found %d starts and %d ends'%(len(st),len(en)))
 blk=[' push ecx',' movmskps ecx, xmm0',' xorps xmm7, xmm7',' cmpleps xmm7, xmm3',' test ecx, ecx',' jz S243z',
      ' movmskps ecx, xmm7',' cmp ecx, 0xf',' je S243o',' pop ecx',' xorps xmm4, xmm4',' jmp S243go',
      'S243z:',' pop ecx',' xorps xmm0, xmm0',' xorps xmm4, xmm4',' xorps xmm5, xmm5',' jmp S243end',
      'S243o:',' pop ecx',' xorps xmm0, xmm0',' movups xmm4, xmmword ptr [eax + 0x870]',' movaps xmm5, xmm4',' jmp S243end','S243go:']
 L=L[:st[0]+1]+blk+L[st[0]+1:en[0]+1]+['S243end:']+L[en[0]+1:]
 return '\n'.join(L)
# (.900L's s244, the _p builds' colour and fog packs by shifts (S244): dumped .900M, T900L one row slower, none faster)
def s201(name,text,fogreg='esi',pushes=('ebx','edi','ebp')):
 L=text.split('\n');keep=[];removed=0
 for l in L:
  t=l.strip().replace(' ','')
  if t in ['push'+r for r in pushes]+['pop'+r for r in pushes]:removed+=1;continue
  keep.append(l)
 if removed!=2*len(pushes):sys.exit(name+': S202 expected %d pushes and pops, found %d'%(2*len(pushes),removed))
 left=4-len(pushes) # the pushes left: the argument's offset
 s='\n'.join(keep)
 n=len(re.findall(r'\[esp ?\+ ?(?:20|0x14)\]',s))
 if n!=1:sys.exit(name+': S202 the argument load not found once (%d)'%n)
 s=re.sub(r'\[esp ?\+ ?(?:20|0x14)\]','[esp+%d]'%(4+4*left),s)
 if fogreg is None:return s.replace(name+':',name+'2:',1)
 k=len(re.findall(r'\n psrld xmm6, ?(?:31|0x1f)\n psubd xmm4, ?xmm6\n',s))
 if k!=1:sys.exit(name+': S203 the pair not found once (%d)'%k)
 s=re.sub(r'\n psrld xmm6, ?(?:31|0x1f)\n psubd xmm4, ?xmm6\n','\n paddd xmm4,xmm6\n',s)
 # S201: each fog pack block: xorps xmm1,xmm1 / the load of the kept kone-or-fog / ... / punpcklbw xmm3,xmm2
 pat=re.compile(r'\n xorps xmm1, ?xmm1\n movups xmm0, ?(?:xmmword ptr )?\[eax ?\+ ?(?:2624|0xa40)\]\n(?:(?! xorps| ret| j).*\n)*? punpcklbw xmm3, ?xmm2\n')
 blocks=pat.findall(s)
 if len(blocks)!=2:sys.exit(name+': S201 expected two fog pack blocks, found %d'%len(blocks))
 # .900L (R18_900K J02ge B1, J01ge S1): each block wrapped at its own place (the two blocks are the same text: replace() found the first
 # again inside its own wrapping, so the first got the fog-mode test twice and the second none), the later one first so the spans hold
 for i,(a,e) in reversed(list(enumerate(m.span() for m in pat.finditer(s)))):
  b=s[a:e]
  s=s[:a]+'\n test %s,%s\n jnz F%dc\n pcmpeqd xmm3,xmm3\n pslld xmm3,24\n jmp F%dd\nF%dc:'%(fogreg,fogreg,i,i,i)+b+'F%dd:\n'%i+s[e:]
 return s.replace(name+':',name+'2:',1)
def main():
 if F['nv']!=9088 or F['nready']!=9184 or F['scratch']!=2576 or F['khalf']!=2176:
  sys.exit('tnk_frame offsets moved; the kernels below are baked to .741')
 # .746: the kernels VXKBENCH chose on the boards (tools/tnl_win.py, bytes): _tnk_pos (C7 family), _tnk_pos_o (every other processor), _tnk_light, _tnk_light_k.
 # The .742 rewritten tnk_pos and the .741 tnk_light_k are deleted (slower on both boards). _tnk_pos_s is the .544 kernel, kept for the VX900's in-driver
 # A/B (ACCEL_D3D_TNL=2) until T746 settles it; _tnk_light_h is the .742 kernel, which the Nano runs for two lights or fog (pack4 2.5% / 5.2% slower there).
 hand=[('_tnk_light_h',with_rescale(LIGHT.replace('_tnk_light:','_tnk_light_h:'))),('_tnk_plight',with_rescale(PLIGHT))] # .880 (R10-92): the rescale in both
 import tnl_win
 won=[('_tnk_light','light'),('_tnk_light_k','light_k')] # .747; .816 (review): _tnk_splight no longer the kept bytes: compiled by clang from the C (the N.H clamp fix, see tnk_spec1)
 parts=[]; counts=[]
 # .900C (S201-S203); .900H (T900G: S201 +0.16 to +1.14% on 5 loads, slower on none): hard-coded: only the second builds are emitted, under
 # the kernels' own names (the first builds' text is what s201 edits: .830's colour clamps, .880's rescale); 64-byte aligned, as measured
 s2=[('_tnk_light_h',s201('_tnk_light_h',dict(hand)['_tnk_light_h'])),('_tnk_plight',s201('_tnk_plight',dict(hand)['_tnk_plight'],None,('edi',)))]
 for name,key in won:s2.append((name,s201(name,s243(name,to_text(name,clamp_bytes(name,bytes.fromhex(tnl_win.WIN[key])))))))
 for name,text in s2:
  text=text.replace(name+'2:',name+':',1)
  rows=assemble(name,text)
  counts.append((name,len(rows),sum(len(b) for b,_ in rows)))
  parts.append(wasm(name,rows))
 asm=SRC/'vx_tnl_sse.asm'
 prev=asm.read_text() if asm.exists() else ''
 soa=SRC/'vx_d3d_tnl_soa.inc'
 clang=bool(shutil.which('clang') and shutil.which('llvm-objdump') and soa.exists())
 for name,kernel,sig,args in (
   # .883 (T882AB): S80 kept: the aligned builds alone (_tnk_spec, _tnk_splight, _tnk_cv's unaligned ones deleted)
   ('_tnk_bounds','tnk_bounds','tnk_frame *f,const uint8_t *const *sp,const uint16_t *list,uint32_t n','f,sp,list,n'), # .741F: the tile's eye-space box
   # .900D: S190 hard-coded: the _a builds deleted, the _b ones alone
   ('_tnk_spec_b','tnk_spec','tnk_frame *f','f'),('_tnk_splight_b','tnk_splight','tnk_frame *f','f'),('_tnk_cv2_b','tnk_cv2','tnk_frame *f,float (*b)[4]','f,b')): # .900J (S209); .900L hard-coded (T900J): the one-pass build only (tnk_cv's C stays as test_tnl_asm's reference) # .900A (CRITIQUE_R17C S190, live A/B): TNK_ALI too # .882 (S80): aligned builds (TNK_ALN)
  if clang:
   rows=compile_c(name,kernel,sig,args,flags=('-DTNK_ALN=1',) if name.endswith('_a') else ('-DTNK_ALN=1','-DTNK_ALI=1') if name.endswith('_b') else ())
   counts.append((name,len(rows),sum(len(b) for b,_ in rows)))
   parts.append(wasm(name,rows))
  else:
   if 'public %s\n'%name not in prev:sys.exit(name+': no clang, and no previous bytes to keep')
   counts.append((name,'kept',0)); parts.append(kept(prev,name))
 for name,kernel,sig,args,ret in NEW: # R1
  if name in HANDQ:
   rows=assemble(name,HANDQ[name])
   counts.append((name,len(rows),sum(len(b) for b,_ in rows)))
   parts.append(wasm(name,rows))
  elif clang:
   rows=compile_c(name,kernel,sig,args,ret,parts=(1,2,3),flags=NEWFLAGS)
   counts.append((name,len(rows),sum(len(b) for b,_ in rows)))
   parts.append(wasm(name,rows))
  else:
   if 'public %s\n'%name not in prev:sys.exit(name+': no clang, and no previous bytes to keep')
   counts.append((name,'kept',0)); parts.append(kept(prev,name))
 # .900H (T900G: S205 slower on 12 loads, -0.04 to -0.82%): _tnq_cull4_b / _tnq_attr3_b deleted (TNQ_B gone from the C)
 hdr=('; vx_tnl_sse.asm: T&L group kernels (SSE2) as bytes for wasm.\n'
      '; _tnk_light_h, _tnk_light, _tnk_light_k, _tnk_plight are the hand-scheduled kernels (same operations, same association, fewer\n'
      '; spills, two dot-products in flight), emitted as their S201-S203 builds (.900H): unused pushes gone, fog off: the alpha a constant.\n'
      '; _tnk_bounds: clang, from the C (.741F).\n'
      '; _tnk_spec_b, _tnk_cv2_b, _tnk_splight_b are the clang sequences\' aligned builds: same bits as vx_d3d_tnl_soa.inc.\n'
      '; R1: _tnq_*, the reworked kernels (positions, range lighting, attributes, cull, packet copies): clang, part 3 of the C.\n'
      +kernel_hash.TAG+(((kernel_hash.stamped(prev) or 'none') if any(c[1]=='kept' for c in counts) else kernel_hash.tnl_hash()))+'  (the TNK KERNELS parts, tnl_asm.py, tnl_win.py: build.py stops when they no longer match, .882; kept bytes keep their old stamp: review of .882)\n'
      '.386\n_TEXT segment page public use32 \'CODE\'\nassume cs:_TEXT\n')
 # .750: every kernel at a fixed place within a 64-byte line (PIN), in a segment aligned to 256 bytes, so a change elsewhere in the DLL cannot
 # move them. T749, VX900 (Nano): deleting other kernels moved tnk_pos_o from 37 to 11 within its line and it took 49% longer in the frame
 # (1249.6 -> 1856.6 ms over the run; pursuit 2.7% slower) with not one byte of it changed. PIN holds T748's places until VXKBENCH's sweep picks better.
 body=[];off=0;sizes=[]
 for part,(name,_,nb) in zip(parts,counts):
  if not nb:nb=sum(len(x.split(',')) for x in re.findall(r'^ db ([^;\n]*)',part,re.M))
  pad=(PIN.get(name,0)-off)%64
  if pad:body.append('\n'.join(' db '+','.join(['0CCh']*min(16,pad-k)) for k in range(0,pad,16)));off+=pad
  body.append(part);off+=nb;sizes.append((name,nb))
 text=hdr+'\n'.join(body)+'\n_TEXT ends\nend\n'
 # .751: the T&L's working arrays in a segment of their own, each on a 64-byte line (Watcom gives a static array 4-byte alignment, so a
 # change anywhere in the DLL's data moved them: the kernels' 16-byte stores then straddled lines). Sizes from the C's own #defines.
 csrc=(SRC/'vx_d3d_tnl.inc').read_text()+(SRC/'vx_d3d_tnl_soa.inc').read_text()
 D=lambda n:int(re.search(r'#define %s (\d+)'%n,csrc).group(1))
 TN_MAX,TN_CH,TN_REC=D('TN_MAX'),D('TN_CH'),D('TN_REC')
 arr=[('tn_sx',(TN_CH+8)*4),('tn_sy',(TN_CH+8)*4),('tn_sz',(TN_CH+8)*4),('tn_cx',(TN_MAX+8)*4),('tn_cy',(TN_MAX+8)*4),('tn_cz',(TN_MAX+8)*4),('tn_cw',(TN_MAX+8)*4),('tn_cc',TN_MAX+8),('tn_vc',16384+8),('tn_buf',(TN_MAX+8)*TN_REC)]
 dl=['; vx_tnl_data.asm (.751): the T&L working arrays, each on a 64-byte line (tools/tnl_asm.py)','.386',"DGROUP group _BSS","_BSS segment page public use32 'BSS'"];o=0
 for n,b in arr:
  pad=(-o)%64
  if pad:dl.append(' db %d dup(?)'%pad);o+=pad
  dl+=['public %s'%n,'%s db %d dup(?)'%(n,b)];o+=b # no underscore: Watcom's stack-call builds (-4s, -6s) name data plainly
 dl+=['_BSS ends','end']
 (SRC/'vx_tnl_data.asm').write_text('\n'.join(dl)+'\n')
 (SRC/'vx_tnl_sizes.inc').write_text('/* vx_tnl_sizes.inc: the kernels\' sizes in bytes and places within a 64-byte line (tools/tnl_asm.py), for VXKBENCH\'s sweep */\n'+''.join('#define KSZ%s %d\n#define KPIN%s %d\n'%(n,b,n,PIN.get(n,0)) for n,b in sizes))
 out=asm if asm.parent.exists() else HERE/'vx_tnl_sse.asm'
 out.write_text(text)
 # .742: tests/tnl_kernels.s, the same bytes for the host's kernel test (made from the .asm just written, so it cannot go stale)
 names=re.findall(r'^public (\w+)',text,re.M);gs='.intel_syntax noprefix\n.text\n'+''.join('.globl %s\n'%n for n in names)
 for n in names:
  body=text[text.index('%s proc near'%n):text.index('%s endp'%n)];gs+=n+':\n'
  for m in re.finditer(r'^ db ([^;\n]*)',body,re.M):gs+=' .byte '+','.join('0x%02x'%int(x.strip().rstrip('h'),16) for x in m.group(1).split(','))+'\n'
 if (HERE.parent/'tests').exists():(HERE.parent/'tests'/'tnl_kernels.s').write_text(gs)
 for n,ins,nb in counts:
  print('%s %s ins %s bytes'%(n,ins,nb))
if __name__=='__main__':
 main()
