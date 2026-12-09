; vx_tnl_sse.asm: T&L group kernels (SSE2) as bytes for wasm.
; _tnk_light_h, _tnk_light, _tnk_light_k, _tnk_plight are the hand-scheduled kernels (same operations, same association, fewer
; spills, two dot-products in flight), emitted as their S201-S203 builds (.900H): unused pushes gone, fog off: the alpha a constant.
; _tnk_bounds: clang, from the C (.741F).
; _tnk_spec_b, _tnk_cv2_b, _tnk_splight_b are the clang sequences' aligned builds: same bits as vx_d3d_tnl_soa.inc.
; R1: _tnq_*, the reworked kernels (positions, range lighting, attributes, cull, packet copies): clang, part 3 of the C.
; source sha256 667a9facfc20b14eba9ed5e54cb65347ef5cf96e00bc378c28180ffbdab5a81e  (the TNK KERNELS parts, tnl_asm.py, tnl_win.py: build.py stops when they no longer match, .882; kept bytes keep their old stamp: review of .882)
.386
_TEXT segment page public use32 'CODE'
assume cs:_TEXT
public _tnk_light_h
_tnk_light_h proc near
 db 056h ; push	esi
 db 08Bh,044h,024h,008h ; mov	eax, dword ptr [esp + 0x8]
 db 00Fh,010h,0A0h,070h,008h,000h,000h ; movups	xmm4, xmmword ptr [eax + 0x870]
 db 08Bh,0B0h,098h,007h,000h,000h ; mov	esi, dword ptr [eax + 0x798]
 db 085h,0F6h ; test	esi, esi
 db 00Fh,084h,020h,001h,000h,000h ; je	0x13a <_tnk_light_h+0x13a>
 db 083h,0B8h,0B8h,007h,000h,000h,000h ; cmp	dword ptr [eax + 0x7b8], 0x0
 db 074h,016h ; je	0x39 <_tnk_light_h+0x39>
 db 00Fh,010h,080h,0E0h,007h,000h,000h ; movups	xmm0, xmmword ptr [eax + 0x7e0]
 db 00Fh,010h,088h,040h,009h,000h,000h ; movups	xmm1, xmmword ptr [eax + 0x940]
 db 00Fh,055h,0C8h ; andnps	xmm1, xmm0
 db 0E9h,0CCh,000h,000h,000h ; jmp	0x105 <_tnk_light_h+0x105>
 db 00Fh,010h,0A8h,0C0h,007h,000h,000h ; movups	xmm5, xmmword ptr [eax + 0x7c0]
 db 00Fh,010h,0B0h,0D0h,007h,000h,000h ; movups	xmm6, xmmword ptr [eax + 0x7d0]
 db 00Fh,010h,0B8h,0E0h,007h,000h,000h ; movups	xmm7, xmmword ptr [eax + 0x7e0]
 db 00Fh,010h,080h,0A0h,001h,000h,000h ; movups	xmm0, xmmword ptr [eax + 0x1a0]
 db 00Fh,059h,0C5h ; mulps	xmm0, xmm5
 db 00Fh,010h,088h,0E0h,001h,000h,000h ; movups	xmm1, xmmword ptr [eax + 0x1e0]
 db 00Fh,059h,0CEh ; mulps	xmm1, xmm6
 db 00Fh,058h,0C1h ; addps	xmm0, xmm1
 db 00Fh,010h,088h,020h,002h,000h,000h ; movups	xmm1, xmmword ptr [eax + 0x220]
 db 00Fh,059h,0CFh ; mulps	xmm1, xmm7
 db 00Fh,058h,0C1h ; addps	xmm0, xmm1
 db 00Fh,010h,088h,060h,002h,000h,000h ; movups	xmm1, xmmword ptr [eax + 0x260]
 db 00Fh,058h,0C1h ; addps	xmm0, xmm1
 db 083h,0B8h,09Ch,007h,000h,000h,000h ; cmp	dword ptr [eax + 0x79c], 0x0
 db 075h,00Ch ; jne	0x91 <_tnk_light_h+0x91>
 db 00Fh,010h,088h,040h,009h,000h,000h ; movups	xmm1, xmmword ptr [eax + 0x940]
 db 00Fh,055h,0C8h ; andnps	xmm1, xmm0
 db 0EBh,074h ; jmp	0x105 <_tnk_light_h+0x105>
 db 00Fh,059h,0C0h ; mulps	xmm0, xmm0
 db 00Fh,028h,0E0h ; movaps	xmm4, xmm0
 db 00Fh,010h,080h,080h,001h,000h,000h ; movups	xmm0, xmmword ptr [eax + 0x180]
 db 00Fh,059h,0C5h ; mulps	xmm0, xmm5
 db 00Fh,010h,088h,0C0h,001h,000h,000h ; movups	xmm1, xmmword ptr [eax + 0x1c0]
 db 00Fh,059h,0CEh ; mulps	xmm1, xmm6
 db 00Fh,058h,0C1h ; addps	xmm0, xmm1
 db 00Fh,010h,088h,000h,002h,000h,000h ; movups	xmm1, xmmword ptr [eax + 0x200]
 db 00Fh,059h,0CFh ; mulps	xmm1, xmm7
 db 00Fh,058h,0C1h ; addps	xmm0, xmm1
 db 00Fh,010h,088h,040h,002h,000h,000h ; movups	xmm1, xmmword ptr [eax + 0x240]
 db 00Fh,058h,0C1h ; addps	xmm0, xmm1
 db 00Fh,059h,0C0h ; mulps	xmm0, xmm0
 db 00Fh,028h,0D8h ; movaps	xmm3, xmm0
 db 00Fh,010h,080h,090h,001h,000h,000h ; movups	xmm0, xmmword ptr [eax + 0x190]
 db 00Fh,059h,0C5h ; mulps	xmm0, xmm5
 db 00Fh,010h,088h,0D0h,001h,000h,000h ; movups	xmm1, xmmword ptr [eax + 0x1d0]
 db 00Fh,059h,0CEh ; mulps	xmm1, xmm6
 db 00Fh,058h,0C1h ; addps	xmm0, xmm1
 db 00Fh,010h,088h,010h,002h,000h,000h ; movups	xmm1, xmmword ptr [eax + 0x210]
 db 00Fh,059h,0CFh ; mulps	xmm1, xmm7
 db 00Fh,058h,0C1h ; addps	xmm0, xmm1
 db 00Fh,010h,088h,050h,002h,000h,000h ; movups	xmm1, xmmword ptr [eax + 0x250]
 db 00Fh,058h,0C1h ; addps	xmm0, xmm1
 db 00Fh,059h,0C0h ; mulps	xmm0, xmm0
 db 00Fh,058h,0D8h ; addps	xmm3, xmm0
 db 00Fh,058h,0DCh ; addps	xmm3, xmm4
 db 00Fh,051h,0CBh ; sqrtps	xmm1, xmm3
 db 083h,0FEh,003h ; cmp	esi, 0x3
 db 075h,013h ; jne	0x11d <_tnk_light_h+0x11d>
 db 00Fh,010h,0A0h,060h,007h,000h,000h ; movups	xmm4, xmmword ptr [eax + 0x760]
 db 00Fh,05Ch,0E1h ; subps	xmm4, xmm1
 db 00Fh,05Eh,0A0h,070h,007h,000h,000h ; divps	xmm4, xmmword ptr [eax + 0x770]
 db 0EBh,01Dh ; jmp	0x13a <_tnk_light_h+0x13a>
 db 00Fh,010h,080h,050h,007h,000h,000h ; movups	xmm0, xmmword ptr [eax + 0x750]
 db 00Fh,059h,0C1h ; mulps	xmm0, xmm1
 db 083h,0FEh,001h ; cmp	esi, 0x1
 db 074h,003h ; je	0x12f <_tnk_light_h+0x12f>
 db 00Fh,059h,0C0h ; mulps	xmm0, xmm0
 db 00Fh,057h,0D2h ; xorps	xmm2, xmm2
 db 00Fh,05Ch,0D0h ; subps	xmm2, xmm0
 db 0E8h,089h,003h,000h,000h ; call	0x4c3 <F1d+0x2a>
 db 00Fh,011h,0A0h,040h,00Ah,000h,000h ; movups	xmmword ptr [eax + 0xa40], xmm4
 db 083h,0B8h,094h,007h,000h,000h,000h ; cmp	dword ptr [eax + 0x794], 0x0
 db 00Fh,084h,003h,003h,000h,000h ; je	0x451 <F0d+0x9>
 db 083h,0B8h,0B4h,007h,000h,000h,000h ; cmp	dword ptr [eax + 0x7b4], 0x0
 db 00Fh,085h,0A5h,002h,000h,000h ; jne	0x400 <_tnk_light_h+0x400>
 db 083h,0B8h,0A4h,007h,000h,000h,000h ; cmp	dword ptr [eax + 0x7a4], 0x0
 db 00Fh,084h,0E2h,001h,000h,000h ; je	0x34a <_tnk_light_h+0x34a>
 db 00Fh,010h,080h,0F0h,007h,000h,000h ; movups	xmm0, xmmword ptr [eax + 0x7f0]
 db 00Fh,010h,088h,000h,008h,000h,000h ; movups	xmm1, xmmword ptr [eax + 0x800]
 db 00Fh,010h,090h,010h,008h,000h,000h ; movups	xmm2, xmmword ptr [eax + 0x810]
 db 00Fh,010h,098h,080h,002h,000h,000h ; movups	xmm3, xmmword ptr [eax + 0x280]
 db 00Fh,010h,0A0h,090h,002h,000h,000h ; movups	xmm4, xmmword ptr [eax + 0x290]
 db 00Fh,059h,0D8h ; mulps	xmm3, xmm0
 db 00Fh,059h,0E0h ; mulps	xmm4, xmm0
 db 00Fh,010h,0A8h,0B0h,002h,000h,000h ; movups	xmm5, xmmword ptr [eax + 0x2b0]
 db 00Fh,010h,0B0h,0C0h,002h,000h,000h ; movups	xmm6, xmmword ptr [eax + 0x2c0]
 db 00Fh,059h,0E9h ; mulps	xmm5, xmm1
 db 00Fh,059h,0F1h ; mulps	xmm6, xmm1
 db 00Fh,058h,0DDh ; addps	xmm3, xmm5
 db 00Fh,058h,0E6h ; addps	xmm4, xmm6
 db 00Fh,010h,0A8h,0E0h,002h,000h,000h ; movups	xmm5, xmmword ptr [eax + 0x2e0]
 db 00Fh,010h,0B0h,0F0h,002h,000h,000h ; movups	xmm6, xmmword ptr [eax + 0x2f0]
 db 00Fh,059h,0EAh ; mulps	xmm5, xmm2
 db 00Fh,059h,0F2h ; mulps	xmm6, xmm2
 db 00Fh,058h,0DDh ; addps	xmm3, xmm5
 db 00Fh,058h,0E6h ; addps	xmm4, xmm6
 db 00Fh,010h,0A8h,0A0h,002h,000h,000h ; movups	xmm5, xmmword ptr [eax + 0x2a0]
 db 00Fh,059h,0E8h ; mulps	xmm5, xmm0
 db 00Fh,010h,0B0h,0D0h,002h,000h,000h ; movups	xmm6, xmmword ptr [eax + 0x2d0]
 db 00Fh,059h,0F1h ; mulps	xmm6, xmm1
 db 00Fh,058h,0EEh ; addps	xmm5, xmm6
 db 00Fh,010h,0B0h,000h,003h,000h,000h ; movups	xmm6, xmmword ptr [eax + 0x300]
 db 00Fh,059h,0F2h ; mulps	xmm6, xmm2
 db 00Fh,058h,0EEh ; addps	xmm5, xmm6
 db 00Fh,028h,0CBh ; movaps	xmm1, xmm3
 db 00Fh,028h,0D4h ; movaps	xmm2, xmm4
 db 00Fh,028h,0DDh ; movaps	xmm3, xmm5
 db 083h,0B8h,0A0h,007h,000h,000h,000h ; cmp	dword ptr [eax + 0x7a0], 0x0
 db 00Fh,084h,0CDh,000h,000h,000h ; je	0x2cc <_tnk_light_h+0x2cc>
 db 00Fh,028h,0C1h ; movaps	xmm0, xmm1
 db 00Fh,059h,0C1h ; mulps	xmm0, xmm1
 db 00Fh,028h,0E2h ; movaps	xmm4, xmm2
 db 00Fh,059h,0E2h ; mulps	xmm4, xmm2
 db 00Fh,058h,0C4h ; addps	xmm0, xmm4
 db 00Fh,028h,0E3h ; movaps	xmm4, xmm3
 db 00Fh,059h,0E3h ; mulps	xmm4, xmm3
 db 00Fh,058h,0C4h ; addps	xmm0, xmm4
 db 00Fh,028h,0E8h ; movaps	xmm5, xmm0
 db 00Fh,0C2h,0A8h,070h,029h,000h,000h,001h ; cmpltps	xmm5, xmmword ptr [eax + 0x2970]
 db 00Fh,010h,0B0h,080h,029h,000h,000h ; movups	xmm6, xmmword ptr [eax + 0x2980]
 db 00Fh,0C2h,0F0h,001h ; cmpltps	xmm6, xmm0
 db 00Fh,028h,0FDh ; movaps	xmm7, xmm5
 db 00Fh,056h,0FEh ; orps	xmm7, xmm6
 db 00Fh,050h,0CFh ; movmskps	ecx, xmm7
 db 085h,0C9h ; test	ecx, ecx
 db 074h,03Ch ; je	0x276 <_tnk_light_h+0x276>
 db 00Fh,054h,0A8h,090h,029h,000h,000h ; andps	xmm5, xmmword ptr [eax + 0x2990]
 db 00Fh,054h,0B0h,0A0h,029h,000h,000h ; andps	xmm6, xmmword ptr [eax + 0x29a0]
 db 00Fh,056h,0EEh ; orps	xmm5, xmm6
 db 00Fh,055h,0B8h,070h,008h,000h,000h ; andnps	xmm7, xmmword ptr [eax + 0x870]
 db 00Fh,056h,0EFh ; orps	xmm5, xmm7
 db 00Fh,059h,0CDh ; mulps	xmm1, xmm5
 db 00Fh,059h,0D5h ; mulps	xmm2, xmm5
 db 00Fh,059h,0DDh ; mulps	xmm3, xmm5
 db 00Fh,028h,0C1h ; movaps	xmm0, xmm1
 db 00Fh,059h,0C1h ; mulps	xmm0, xmm1
 db 00Fh,028h,0E2h ; movaps	xmm4, xmm2
 db 00Fh,059h,0E2h ; mulps	xmm4, xmm2
 db 00Fh,058h,0C4h ; addps	xmm0, xmm4
 db 00Fh,028h,0E3h ; movaps	xmm4, xmm3
 db 00Fh,059h,0E3h ; mulps	xmm4, xmm3
 db 00Fh,058h,0C4h ; addps	xmm0, xmm4
 db 00Fh,051h,0C0h ; sqrtps	xmm0, xmm0
 db 00Fh,057h,0F6h ; xorps	xmm6, xmm6
 db 00Fh,0C2h,0F0h,001h ; cmpltps	xmm6, xmm0
 db 00Fh,010h,0B8h,070h,008h,000h,000h ; movups	xmm7, xmmword ptr [eax + 0x870]
 db 00Fh,05Eh,0F8h ; divps	xmm7, xmm0
 db 00Fh,054h,0FEh ; andps	xmm7, xmm6
 db 00Fh,028h,0C1h ; movaps	xmm0, xmm1
 db 00Fh,059h,0C7h ; mulps	xmm0, xmm7
 db 00Fh,054h,0C6h ; andps	xmm0, xmm6
 db 00Fh,028h,0E6h ; movaps	xmm4, xmm6
 db 00Fh,055h,0E1h ; andnps	xmm4, xmm1
 db 00Fh,056h,0C4h ; orps	xmm0, xmm4
 db 00Fh,028h,0E2h ; movaps	xmm4, xmm2
 db 00Fh,059h,0E7h ; mulps	xmm4, xmm7
 db 00Fh,054h,0E6h ; andps	xmm4, xmm6
 db 00Fh,028h,0EEh ; movaps	xmm5, xmm6
 db 00Fh,055h,0EAh ; andnps	xmm5, xmm2
 db 00Fh,056h,0E5h ; orps	xmm4, xmm5
 db 00Fh,028h,0EBh ; movaps	xmm5, xmm3
 db 00Fh,059h,0EFh ; mulps	xmm5, xmm7
 db 00Fh,054h,0EEh ; andps	xmm5, xmm6
 db 00Fh,028h,0FEh ; movaps	xmm7, xmm6
 db 00Fh,055h,0FBh ; andnps	xmm7, xmm3
 db 00Fh,056h,0EFh ; orps	xmm5, xmm7
 db 00Fh,028h,0C8h ; movaps	xmm1, xmm0
 db 00Fh,028h,0D4h ; movaps	xmm2, xmm4
 db 00Fh,028h,0DDh ; movaps	xmm3, xmm5
 db 00Fh,010h,0A8h,010h,007h,000h,000h ; movups	xmm5, xmmword ptr [eax + 0x710]
 db 00Fh,010h,0B0h,020h,007h,000h,000h ; movups	xmm6, xmmword ptr [eax + 0x720]
 db 00Fh,010h,0B8h,030h,007h,000h,000h ; movups	xmm7, xmmword ptr [eax + 0x730]
 db 08Bh,088h,090h,007h,000h,000h ; mov	ecx, dword ptr [eax + 0x790]
 db 085h,0C9h ; test	ecx, ecx
 db 074h,074h ; je	0x35f <_tnk_light_h+0x35f>
 db 089h,0C2h ; mov	edx, eax
 db 00Fh,028h,0C1h ; movaps	xmm0, xmm1
 db 00Fh,059h,082h,010h,003h,000h,000h ; mulps	xmm0, xmmword ptr [edx + 0x310]
 db 00Fh,028h,0E2h ; movaps	xmm4, xmm2
 db 00Fh,059h,0A2h,020h,003h,000h,000h ; mulps	xmm4, xmmword ptr [edx + 0x320]
 db 00Fh,058h,0C4h ; addps	xmm0, xmm4
 db 00Fh,028h,0E3h ; movaps	xmm4, xmm3
 db 00Fh,059h,0A2h,030h,003h,000h,000h ; mulps	xmm4, xmmword ptr [edx + 0x330]
 db 00Fh,058h,0C4h ; addps	xmm0, xmm4
 db 00Fh,057h,0E4h ; xorps	xmm4, xmm4
 db 00Fh,0C2h,0E0h,001h ; cmpltps	xmm4, xmm0
 db 00Fh,054h,0C4h ; andps	xmm0, xmm4
 db 00Fh,028h,0E0h ; movaps	xmm4, xmm0
 db 00Fh,059h,0A2h,010h,005h,000h,000h ; mulps	xmm4, xmmword ptr [edx + 0x510]
 db 00Fh,058h,0ECh ; addps	xmm5, xmm4
 db 00Fh,028h,0E0h ; movaps	xmm4, xmm0
 db 00Fh,059h,0A2h,020h,005h,000h,000h ; mulps	xmm4, xmmword ptr [edx + 0x520]
 db 00Fh,058h,0F4h ; addps	xmm6, xmm4
 db 00Fh,028h,0E0h ; movaps	xmm4, xmm0
 db 00Fh,059h,0A2h,030h,005h,000h,000h ; mulps	xmm4, xmmword ptr [edx + 0x530]
 db 00Fh,058h,0FCh ; addps	xmm7, xmm4
 db 083h,0C2h,040h ; add	edx, 0x40
 db 049h ; dec	ecx
 db 075h,0A5h ; jne	0x2ed <_tnk_light_h+0x2ed>
 db 0EBh,015h ; jmp	0x35f <_tnk_light_h+0x35f>
 db 00Fh,010h,0A8h,010h,007h,000h,000h ; movups	xmm5, xmmword ptr [eax + 0x710]
 db 00Fh,010h,0B0h,020h,007h,000h,000h ; movups	xmm6, xmmword ptr [eax + 0x720]
 db 00Fh,010h,0B8h,030h,007h,000h,000h ; movups	xmm7, xmmword ptr [eax + 0x730]
 db 00Fh,057h,0C9h ; xorps	xmm1, xmm1
 db 00Fh,059h,0A8h,060h,008h,000h,000h ; mulps	xmm5, xmmword ptr [eax + 0x860]
 db 00Fh,05Fh,0A8h,060h,001h,000h,000h ; maxps	xmm5, xmmword ptr [eax + 0x160]
 db 00Fh,05Dh,0A8h,060h,008h,000h,000h ; minps	xmm5, xmmword ptr [eax + 0x860]
 db 066h,00Fh,05Bh,0EDh ; cvtps2dq	xmm5, xmm5
 db 066h,00Fh,06Bh,0EDh ; packssdw	xmm5, xmm5
 db 066h,00Fh,067h,0E9h ; packuswb	xmm5, xmm1
 db 00Fh,059h,0B0h,060h,008h,000h,000h ; mulps	xmm6, xmmword ptr [eax + 0x860]
 db 00Fh,05Fh,0B0h,060h,001h,000h,000h ; maxps	xmm6, xmmword ptr [eax + 0x160]
 db 00Fh,05Dh,0B0h,060h,008h,000h,000h ; minps	xmm6, xmmword ptr [eax + 0x860]
 db 066h,00Fh,05Bh,0F6h ; cvtps2dq	xmm6, xmm6
 db 066h,00Fh,06Bh,0F6h ; packssdw	xmm6, xmm6
 db 066h,00Fh,067h,0F1h ; packuswb	xmm6, xmm1
 db 00Fh,059h,0B8h,060h,008h,000h,000h ; mulps	xmm7, xmmword ptr [eax + 0x860]
 db 00Fh,05Fh,0B8h,060h,001h,000h,000h ; maxps	xmm7, xmmword ptr [eax + 0x160]
 db 00Fh,05Dh,0B8h,060h,008h,000h,000h ; minps	xmm7, xmmword ptr [eax + 0x860]
 db 066h,00Fh,05Bh,0FFh ; cvtps2dq	xmm7, xmm7
 db 066h,00Fh,06Bh,0FFh ; packssdw	xmm7, xmm7
 db 066h,00Fh,067h,0F9h ; packuswb	xmm7, xmm1
 db 00Fh,010h,080h,040h,007h,000h,000h ; movups	xmm0, xmmword ptr [eax + 0x740]
 db 00Fh,059h,080h,060h,008h,000h,000h ; mulps	xmm0, xmmword ptr [eax + 0x860]
 db 00Fh,05Fh,080h,060h,001h,000h,000h ; maxps	xmm0, xmmword ptr [eax + 0x160]
 db 00Fh,05Dh,080h,060h,008h,000h,000h ; minps	xmm0, xmmword ptr [eax + 0x860]
 db 066h,00Fh,05Bh,0C0h ; cvtps2dq	xmm0, xmm0
 db 066h,00Fh,06Bh,0C0h ; packssdw	xmm0, xmm0
 db 066h,00Fh,067h,0C1h ; packuswb	xmm0, xmm1
 db 066h,00Fh,060h,0EFh ; punpcklbw	xmm5, xmm7      # xmm5 = xmm5[0],xmm7[0],xmm5[1],xmm7[1],xmm5[2],xmm7[2],xmm5[3],xmm7[3],xmm5[4],xmm7[4],xmm5[5],xmm7[5],xmm5[6],xmm7[6],xmm5[7],xmm7[7]
 db 066h,00Fh,060h,0F0h ; punpcklbw	xmm6, xmm0      # xmm6 = xmm6[0],xmm0[0],xmm6[1],xmm0[1],xmm6[2],xmm0[2],xmm6[3],xmm0[3],xmm6[4],xmm0[4],xmm6[5],xmm0[5],xmm6[6],xmm0[6],xmm6[7],xmm0[7]
 db 066h,00Fh,060h,0EEh ; punpcklbw	xmm5, xmm6      # xmm5 = xmm5[0],xmm6[0],xmm5[1],xmm6[1],xmm5[2],xmm6[2],xmm5[3],xmm6[3],xmm5[4],xmm6[4],xmm5[5],xmm6[5],xmm5[6],xmm6[6],xmm5[7],xmm6[7]
 db 00Fh,011h,0A8h,040h,008h,000h,000h ; movups	xmmword ptr [eax + 0x840], xmm5
 db 085h,0F6h ; test	esi, esi
 db 075h,00Bh ; jne	0x40f <F0c>
 db 066h,00Fh,076h,0DBh ; pcmpeqd	xmm3, xmm3
 db 066h,00Fh,072h,0F3h,018h ; pslld	xmm3, 0x18
 db 0EBh,039h ; jmp	0x448 <F0d>
 db 00Fh,057h,0C9h ; xorps	xmm1, xmm1
 db 00Fh,010h,080h,040h,00Ah,000h,000h ; movups	xmm0, xmmword ptr [eax + 0xa40]
 db 00Fh,059h,080h,060h,008h,000h,000h ; mulps	xmm0, xmmword ptr [eax + 0x860]
 db 00Fh,05Fh,080h,060h,001h,000h,000h ; maxps	xmm0, xmmword ptr [eax + 0x160]
 db 00Fh,05Dh,080h,060h,008h,000h,000h ; minps	xmm0, xmmword ptr [eax + 0x860]
 db 066h,00Fh,05Bh,0C0h ; cvtps2dq	xmm0, xmm0
 db 066h,00Fh,06Bh,0C0h ; packssdw	xmm0, xmm0
 db 066h,00Fh,067h,0C1h ; packuswb	xmm0, xmm1
 db 00Fh,028h,0D1h ; movaps	xmm2, xmm1
 db 066h,00Fh,060h,0D0h ; punpcklbw	xmm2, xmm0      # xmm2 = xmm2[0],xmm0[0],xmm2[1],xmm0[1],xmm2[2],xmm0[2],xmm2[3],xmm0[3],xmm2[4],xmm0[4],xmm2[5],xmm0[5],xmm2[6],xmm0[6],xmm2[7],xmm0[7]
 db 00Fh,028h,0D9h ; movaps	xmm3, xmm1
 db 066h,00Fh,060h,0DAh ; punpcklbw	xmm3, xmm2      # xmm3 = xmm3[0],xmm2[0],xmm3[1],xmm2[1],xmm3[2],xmm2[2],xmm3[3],xmm2[3],xmm3[4],xmm2[4],xmm3[5],xmm2[5],xmm3[6],xmm2[6],xmm3[7],xmm2[7]
 db 00Fh,011h,098h,050h,008h,000h,000h ; movups	xmmword ptr [eax + 0x850], xmm3
 db 0EBh,070h ; jmp	0x4c1 <F1d+0x28>
 db 085h,0F6h ; test	esi, esi
 db 075h,00Bh ; jne	0x460 <F1c>
 db 066h,00Fh,076h,0DBh ; pcmpeqd	xmm3, xmm3
 db 066h,00Fh,072h,0F3h,018h ; pslld	xmm3, 0x18
 db 0EBh,039h ; jmp	0x499 <F1d>
 db 00Fh,057h,0C9h ; xorps	xmm1, xmm1
 db 00Fh,010h,080h,040h,00Ah,000h,000h ; movups	xmm0, xmmword ptr [eax + 0xa40]
 db 00Fh,059h,080h,060h,008h,000h,000h ; mulps	xmm0, xmmword ptr [eax + 0x860]
 db 00Fh,05Fh,080h,060h,001h,000h,000h ; maxps	xmm0, xmmword ptr [eax + 0x160]
 db 00Fh,05Dh,080h,060h,008h,000h,000h ; minps	xmm0, xmmword ptr [eax + 0x860]
 db 066h,00Fh,05Bh,0C0h ; cvtps2dq	xmm0, xmm0
 db 066h,00Fh,06Bh,0C0h ; packssdw	xmm0, xmm0
 db 066h,00Fh,067h,0C1h ; packuswb	xmm0, xmm1
 db 00Fh,028h,0D1h ; movaps	xmm2, xmm1
 db 066h,00Fh,060h,0D0h ; punpcklbw	xmm2, xmm0      # xmm2 = xmm2[0],xmm0[0],xmm2[1],xmm0[1],xmm2[2],xmm0[2],xmm2[3],xmm0[3],xmm2[4],xmm0[4],xmm2[5],xmm0[5],xmm2[6],xmm0[6],xmm2[7],xmm0[7]
 db 00Fh,028h,0D9h ; movaps	xmm3, xmm1
 db 066h,00Fh,060h,0DAh ; punpcklbw	xmm3, xmm2      # xmm3 = xmm3[0],xmm2[0],xmm3[1],xmm2[1],xmm3[2],xmm2[2],xmm3[3],xmm2[3],xmm3[4],xmm2[4],xmm3[5],xmm2[5],xmm3[6],xmm2[6],xmm3[7],xmm2[7]
 db 00Fh,010h,080h,020h,008h,000h,000h ; movups	xmm0, xmmword ptr [eax + 0x820]
 db 00Fh,011h,080h,040h,008h,000h,000h ; movups	xmmword ptr [eax + 0x840], xmm0
 db 00Fh,010h,080h,030h,008h,000h,000h ; movups	xmm0, xmmword ptr [eax + 0x830]
 db 066h,00Fh,0DBh,080h,060h,009h,000h,000h ; pand	xmm0, xmmword ptr [eax + 0x960]
 db 066h,00Fh,0EBh,0C3h ; por	xmm0, xmm3
 db 00Fh,011h,080h,050h,008h,000h,000h ; movups	xmmword ptr [eax + 0x850], xmm0
 db 05Eh ; pop	esi
 db 0C3h ; ret
 db 00Fh,028h,0DAh ; movaps	xmm3, xmm2
 db 00Fh,010h,080h,020h,009h,000h,000h ; movups	xmm0, xmmword ptr [eax + 0x920]
 db 00Fh,0C2h,0C2h,001h ; cmpltps	xmm0, xmm2
 db 00Fh,057h,0E4h ; xorps	xmm4, xmm4
 db 00Fh,028h,0CAh ; movaps	xmm1, xmm2
 db 00Fh,0C2h,0CCh,001h ; cmpltps	xmm1, xmm4
 db 051h ; push	ecx
 db 00Fh,050h,0C8h ; movmskps	ecx, xmm0
 db 00Fh,057h,0FFh ; xorps	xmm7, xmm7
 db 00Fh,0C2h,0FBh,002h ; cmpleps	xmm7, xmm3
 db 085h,0C9h ; test	ecx, ecx
 db 00Fh,084h,0B0h,000h,000h,000h ; je	0x59e <F1d+0x105>
 db 00Fh,050h,0CFh ; movmskps	ecx, xmm7
 db 083h,0F9h,00Fh ; cmp	ecx, 0xf
 db 00Fh,084h,0AFh,000h,000h,000h ; je	0x5a9 <F1d+0x110>
 db 059h ; pop	ecx
 db 00Fh,057h,0E4h ; xorps	xmm4, xmm4
 db 00Fh,05Fh,090h,020h,009h,000h,000h ; maxps	xmm2, xmmword ptr [eax + 0x920]
 db 00Fh,05Dh,0D4h ; minps	xmm2, xmm4
 db 00Fh,059h,090h,090h,008h,000h,000h ; mulps	xmm2, xmmword ptr [eax + 0x890]
 db 0F3h,00Fh,05Bh,0E2h ; cvttps2dq	xmm4, xmm2
 db 00Fh,05Bh,0ECh ; cvtdq2ps	xmm5, xmm4
 db 00Fh,028h,0F2h ; movaps	xmm6, xmm2
 db 00Fh,0C2h,0F5h,001h ; cmpltps	xmm6, xmm5
 db 066h,00Fh,0FEh,0E6h ; paddd	xmm4, xmm6
 db 00Fh,05Bh,0ECh ; cvtdq2ps	xmm5, xmm4
 db 00Fh,028h,0F2h ; movaps	xmm6, xmm2
 db 00Fh,05Ch,0F5h ; subps	xmm6, xmm5
 db 00Fh,010h,0A8h,000h,009h,000h,000h ; movups	xmm5, xmmword ptr [eax + 0x900]
 db 00Fh,059h,0EEh ; mulps	xmm5, xmm6
 db 00Fh,058h,0A8h,0F0h,008h,000h,000h ; addps	xmm5, xmmword ptr [eax + 0x8f0]
 db 00Fh,059h,0EEh ; mulps	xmm5, xmm6
 db 00Fh,058h,0A8h,0E0h,008h,000h,000h ; addps	xmm5, xmmword ptr [eax + 0x8e0]
 db 00Fh,059h,0EEh ; mulps	xmm5, xmm6
 db 00Fh,058h,0A8h,0D0h,008h,000h,000h ; addps	xmm5, xmmword ptr [eax + 0x8d0]
 db 00Fh,059h,0EEh ; mulps	xmm5, xmm6
 db 00Fh,058h,0A8h,0C0h,008h,000h,000h ; addps	xmm5, xmmword ptr [eax + 0x8c0]
 db 00Fh,059h,0EEh ; mulps	xmm5, xmm6
 db 00Fh,058h,0A8h,0B0h,008h,000h,000h ; addps	xmm5, xmmword ptr [eax + 0x8b0]
 db 00Fh,059h,0EEh ; mulps	xmm5, xmm6
 db 00Fh,058h,0A8h,0A0h,008h,000h,000h ; addps	xmm5, xmmword ptr [eax + 0x8a0]
 db 066h,00Fh,0FEh,0A0h,050h,009h,000h,000h ; paddd	xmm4, xmmword ptr [eax + 0x950]
 db 066h,00Fh,072h,0F4h,017h ; pslld	xmm4, 0x17
 db 00Fh,059h,0ECh ; mulps	xmm5, xmm4
 db 00Fh,054h,0E8h ; andps	xmm5, xmm0
 db 00Fh,054h,0E9h ; andps	xmm5, xmm1
 db 00Fh,010h,0A0h,070h,008h,000h,000h ; movups	xmm4, xmmword ptr [eax + 0x870]
 db 00Fh,057h,0C0h ; xorps	xmm0, xmm0
 db 00Fh,028h,0F8h ; movaps	xmm7, xmm0
 db 00Fh,0C2h,0FBh,002h ; cmpleps	xmm7, xmm3
 db 00Fh,054h,0E7h ; andps	xmm4, xmm7
 db 00Fh,056h,0ECh ; orps	xmm5, xmm4
 db 00Fh,028h,0E5h ; movaps	xmm4, xmm5
 db 0C3h ; ret
 db 059h ; pop	ecx
 db 00Fh,057h,0C0h ; xorps	xmm0, xmm0
 db 00Fh,057h,0E4h ; xorps	xmm4, xmm4
 db 00Fh,057h,0EDh ; xorps	xmm5, xmm5
 db 0C3h ; ret
 db 059h ; pop	ecx
 db 00Fh,057h,0C0h ; xorps	xmm0, xmm0
 db 00Fh,010h,0A0h,070h,008h,000h,000h ; movups	xmm4, xmmword ptr [eax + 0x870]
 db 00Fh,028h,0ECh ; movaps	xmm5, xmm4
 db 0C3h ; ret
_tnk_light_h endp
 db 0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh
public _tnk_plight
_tnk_plight proc near
 db 053h ; push	ebx
 db 056h ; push	esi
 db 055h ; push	ebp
 db 08Bh,044h,024h,010h ; mov	eax, dword ptr [esp + 0x10]
 db 00Fh,010h,0A8h,0C0h,007h,000h,000h ; movups	xmm5, xmmword ptr [eax + 0x7c0]
 db 00Fh,010h,0B0h,0D0h,007h,000h,000h ; movups	xmm6, xmmword ptr [eax + 0x7d0]
 db 00Fh,010h,0B8h,0E0h,007h,000h,000h ; movups	xmm7, xmmword ptr [eax + 0x7e0]
 db 00Fh,010h,080h,080h,001h,000h,000h ; movups	xmm0, xmmword ptr [eax + 0x180]
 db 00Fh,010h,088h,090h,001h,000h,000h ; movups	xmm1, xmmword ptr [eax + 0x190]
 db 00Fh,059h,0C5h ; mulps	xmm0, xmm5
 db 00Fh,059h,0CDh ; mulps	xmm1, xmm5
 db 00Fh,010h,090h,0C0h,001h,000h,000h ; movups	xmm2, xmmword ptr [eax + 0x1c0]
 db 00Fh,010h,098h,0D0h,001h,000h,000h ; movups	xmm3, xmmword ptr [eax + 0x1d0]
 db 00Fh,059h,0D6h ; mulps	xmm2, xmm6
 db 00Fh,059h,0DEh ; mulps	xmm3, xmm6
 db 00Fh,058h,0C2h ; addps	xmm0, xmm2
 db 00Fh,058h,0CBh ; addps	xmm1, xmm3
 db 00Fh,010h,090h,000h,002h,000h,000h ; movups	xmm2, xmmword ptr [eax + 0x200]
 db 00Fh,010h,098h,010h,002h,000h,000h ; movups	xmm3, xmmword ptr [eax + 0x210]
 db 00Fh,059h,0D7h ; mulps	xmm2, xmm7
 db 00Fh,059h,0DFh ; mulps	xmm3, xmm7
 db 00Fh,058h,0C2h ; addps	xmm0, xmm2
 db 00Fh,058h,0CBh ; addps	xmm1, xmm3
 db 00Fh,010h,090h,040h,002h,000h,000h ; movups	xmm2, xmmword ptr [eax + 0x240]
 db 00Fh,010h,098h,050h,002h,000h,000h ; movups	xmm3, xmmword ptr [eax + 0x250]
 db 00Fh,058h,0C2h ; addps	xmm0, xmm2
 db 00Fh,058h,0CBh ; addps	xmm1, xmm3
 db 00Fh,011h,080h,010h,00Ah,000h,000h ; movups	xmmword ptr [eax + 0xa10], xmm0
 db 00Fh,011h,088h,020h,00Ah,000h,000h ; movups	xmmword ptr [eax + 0xa20], xmm1
 db 00Fh,010h,080h,0A0h,001h,000h,000h ; movups	xmm0, xmmword ptr [eax + 0x1a0]
 db 00Fh,059h,0C5h ; mulps	xmm0, xmm5
 db 00Fh,010h,090h,0E0h,001h,000h,000h ; movups	xmm2, xmmword ptr [eax + 0x1e0]
 db 00Fh,059h,0D6h ; mulps	xmm2, xmm6
 db 00Fh,058h,0C2h ; addps	xmm0, xmm2
 db 00Fh,010h,090h,020h,002h,000h,000h ; movups	xmm2, xmmword ptr [eax + 0x220]
 db 00Fh,059h,0D7h ; mulps	xmm2, xmm7
 db 00Fh,058h,0C2h ; addps	xmm0, xmm2
 db 00Fh,010h,090h,060h,002h,000h,000h ; movups	xmm2, xmmword ptr [eax + 0x260]
 db 00Fh,058h,0C2h ; addps	xmm0, xmm2
 db 00Fh,011h,080h,030h,00Ah,000h,000h ; movups	xmmword ptr [eax + 0xa30], xmm0
 db 00Fh,057h,0C9h ; xorps	xmm1, xmm1
 db 00Fh,057h,0D2h ; xorps	xmm2, xmm2
 db 00Fh,057h,0DBh ; xorps	xmm3, xmm3
 db 083h,0B8h,0A4h,007h,000h,000h,000h ; cmp	dword ptr [eax + 0x7a4], 0x0
 db 00Fh,084h,064h,001h,000h,000h ; je	0x235 <_tnk_plight+0x235>
 db 00Fh,010h,080h,0F0h,007h,000h,000h ; movups	xmm0, xmmword ptr [eax + 0x7f0]
 db 00Fh,010h,088h,000h,008h,000h,000h ; movups	xmm1, xmmword ptr [eax + 0x800]
 db 00Fh,010h,090h,010h,008h,000h,000h ; movups	xmm2, xmmword ptr [eax + 0x810]
 db 00Fh,010h,098h,080h,002h,000h,000h ; movups	xmm3, xmmword ptr [eax + 0x280]
 db 00Fh,010h,0A0h,090h,002h,000h,000h ; movups	xmm4, xmmword ptr [eax + 0x290]
 db 00Fh,059h,0D8h ; mulps	xmm3, xmm0
 db 00Fh,059h,0E0h ; mulps	xmm4, xmm0
 db 00Fh,010h,0A8h,0B0h,002h,000h,000h ; movups	xmm5, xmmword ptr [eax + 0x2b0]
 db 00Fh,010h,0B0h,0C0h,002h,000h,000h ; movups	xmm6, xmmword ptr [eax + 0x2c0]
 db 00Fh,059h,0E9h ; mulps	xmm5, xmm1
 db 00Fh,059h,0F1h ; mulps	xmm6, xmm1
 db 00Fh,058h,0DDh ; addps	xmm3, xmm5
 db 00Fh,058h,0E6h ; addps	xmm4, xmm6
 db 00Fh,010h,0A8h,0E0h,002h,000h,000h ; movups	xmm5, xmmword ptr [eax + 0x2e0]
 db 00Fh,010h,0B0h,0F0h,002h,000h,000h ; movups	xmm6, xmmword ptr [eax + 0x2f0]
 db 00Fh,059h,0EAh ; mulps	xmm5, xmm2
 db 00Fh,059h,0F2h ; mulps	xmm6, xmm2
 db 00Fh,058h,0DDh ; addps	xmm3, xmm5
 db 00Fh,058h,0E6h ; addps	xmm4, xmm6
 db 00Fh,010h,0A8h,0A0h,002h,000h,000h ; movups	xmm5, xmmword ptr [eax + 0x2a0]
 db 00Fh,059h,0E8h ; mulps	xmm5, xmm0
 db 00Fh,010h,0B0h,0D0h,002h,000h,000h ; movups	xmm6, xmmword ptr [eax + 0x2d0]
 db 00Fh,059h,0F1h ; mulps	xmm6, xmm1
 db 00Fh,058h,0EEh ; addps	xmm5, xmm6
 db 00Fh,010h,0B0h,000h,003h,000h,000h ; movups	xmm6, xmmword ptr [eax + 0x300]
 db 00Fh,059h,0F2h ; mulps	xmm6, xmm2
 db 00Fh,058h,0EEh ; addps	xmm5, xmm6
 db 00Fh,028h,0CBh ; movaps	xmm1, xmm3
 db 00Fh,028h,0D4h ; movaps	xmm2, xmm4
 db 00Fh,028h,0DDh ; movaps	xmm3, xmm5
 db 083h,0B8h,0A0h,007h,000h,000h,000h ; cmp	dword ptr [eax + 0x7a0], 0x0
 db 00Fh,084h,0CDh,000h,000h,000h ; je	0x235 <_tnk_plight+0x235>
 db 00Fh,028h,0C1h ; movaps	xmm0, xmm1
 db 00Fh,059h,0C1h ; mulps	xmm0, xmm1
 db 00Fh,028h,0E2h ; movaps	xmm4, xmm2
 db 00Fh,059h,0E2h ; mulps	xmm4, xmm2
 db 00Fh,058h,0C4h ; addps	xmm0, xmm4
 db 00Fh,028h,0E3h ; movaps	xmm4, xmm3
 db 00Fh,059h,0E3h ; mulps	xmm4, xmm3
 db 00Fh,058h,0C4h ; addps	xmm0, xmm4
 db 00Fh,028h,0E8h ; movaps	xmm5, xmm0
 db 00Fh,0C2h,0A8h,070h,029h,000h,000h,001h ; cmpltps	xmm5, xmmword ptr [eax + 0x2970]
 db 00Fh,010h,0B0h,080h,029h,000h,000h ; movups	xmm6, xmmword ptr [eax + 0x2980]
 db 00Fh,0C2h,0F0h,001h ; cmpltps	xmm6, xmm0
 db 00Fh,028h,0FDh ; movaps	xmm7, xmm5
 db 00Fh,056h,0FEh ; orps	xmm7, xmm6
 db 00Fh,050h,0CFh ; movmskps	ecx, xmm7
 db 085h,0C9h ; test	ecx, ecx
 db 074h,03Ch ; je	0x1df <_tnk_plight+0x1df>
 db 00Fh,054h,0A8h,090h,029h,000h,000h ; andps	xmm5, xmmword ptr [eax + 0x2990]
 db 00Fh,054h,0B0h,0A0h,029h,000h,000h ; andps	xmm6, xmmword ptr [eax + 0x29a0]
 db 00Fh,056h,0EEh ; orps	xmm5, xmm6
 db 00Fh,055h,0B8h,070h,008h,000h,000h ; andnps	xmm7, xmmword ptr [eax + 0x870]
 db 00Fh,056h,0EFh ; orps	xmm5, xmm7
 db 00Fh,059h,0CDh ; mulps	xmm1, xmm5
 db 00Fh,059h,0D5h ; mulps	xmm2, xmm5
 db 00Fh,059h,0DDh ; mulps	xmm3, xmm5
 db 00Fh,028h,0C1h ; movaps	xmm0, xmm1
 db 00Fh,059h,0C1h ; mulps	xmm0, xmm1
 db 00Fh,028h,0E2h ; movaps	xmm4, xmm2
 db 00Fh,059h,0E2h ; mulps	xmm4, xmm2
 db 00Fh,058h,0C4h ; addps	xmm0, xmm4
 db 00Fh,028h,0E3h ; movaps	xmm4, xmm3
 db 00Fh,059h,0E3h ; mulps	xmm4, xmm3
 db 00Fh,058h,0C4h ; addps	xmm0, xmm4
 db 00Fh,051h,0C0h ; sqrtps	xmm0, xmm0
 db 00Fh,057h,0F6h ; xorps	xmm6, xmm6
 db 00Fh,0C2h,0F0h,001h ; cmpltps	xmm6, xmm0
 db 00Fh,010h,0B8h,070h,008h,000h,000h ; movups	xmm7, xmmword ptr [eax + 0x870]
 db 00Fh,05Eh,0F8h ; divps	xmm7, xmm0
 db 00Fh,054h,0FEh ; andps	xmm7, xmm6
 db 00Fh,028h,0C1h ; movaps	xmm0, xmm1
 db 00Fh,059h,0C7h ; mulps	xmm0, xmm7
 db 00Fh,054h,0C6h ; andps	xmm0, xmm6
 db 00Fh,028h,0E6h ; movaps	xmm4, xmm6
 db 00Fh,055h,0E1h ; andnps	xmm4, xmm1
 db 00Fh,056h,0C4h ; orps	xmm0, xmm4
 db 00Fh,028h,0E2h ; movaps	xmm4, xmm2
 db 00Fh,059h,0E7h ; mulps	xmm4, xmm7
 db 00Fh,054h,0E6h ; andps	xmm4, xmm6
 db 00Fh,028h,0EEh ; movaps	xmm5, xmm6
 db 00Fh,055h,0EAh ; andnps	xmm5, xmm2
 db 00Fh,056h,0E5h ; orps	xmm4, xmm5
 db 00Fh,028h,0EBh ; movaps	xmm5, xmm3
 db 00Fh,059h,0EFh ; mulps	xmm5, xmm7
 db 00Fh,054h,0EEh ; andps	xmm5, xmm6
 db 00Fh,028h,0FEh ; movaps	xmm7, xmm6
 db 00Fh,055h,0FBh ; andnps	xmm7, xmm3
 db 00Fh,056h,0EFh ; orps	xmm5, xmm7
 db 00Fh,028h,0C8h ; movaps	xmm1, xmm0
 db 00Fh,028h,0D4h ; movaps	xmm2, xmm4
 db 00Fh,028h,0DDh ; movaps	xmm3, xmm5
 db 00Fh,011h,088h,040h,00Ah,000h,000h ; movups	xmmword ptr [eax + 0xa40], xmm1
 db 00Fh,011h,090h,050h,00Ah,000h,000h ; movups	xmmword ptr [eax + 0xa50], xmm2
 db 00Fh,011h,098h,060h,00Ah,000h,000h ; movups	xmmword ptr [eax + 0xa60], xmm3
 db 00Fh,010h,0A8h,090h,022h,000h,000h ; movups	xmm5, xmmword ptr [eax + 0x2290]
 db 00Fh,010h,0B0h,0A0h,022h,000h,000h ; movups	xmm6, xmmword ptr [eax + 0x22a0]
 db 00Fh,010h,0B8h,0B0h,022h,000h,000h ; movups	xmm7, xmmword ptr [eax + 0x22b0]
 db 08Bh,088h,090h,00Ah,000h,000h ; mov	ecx, dword ptr [eax + 0xa90]
 db 085h,0C9h ; test	ecx, ecx
 db 00Fh,084h,03Ch,002h,000h,000h ; je	0x4a9 <_tnk_plight+0x4a9>
 db 089h,0C2h ; mov	edx, eax
 db 089h,0C3h ; mov	ebx, eax
 db 0BDh,001h,000h,000h,000h ; mov	ebp, 0x1
 db 085h,0A8h,0E8h,023h,000h,000h ; test	dword ptr [eax + 0x23e8], ebp
 db 00Fh,085h,018h,002h,000h,000h ; jne	0x49a <_tnk_plight+0x49a>
 db 00Fh,010h,08Ah,0A0h,00Ah,000h,000h ; movups	xmm1, xmmword ptr [edx + 0xaa0]
 db 00Fh,05Ch,088h,010h,00Ah,000h,000h ; subps	xmm1, xmmword ptr [eax + 0xa10]
 db 00Fh,010h,092h,0B0h,00Ah,000h,000h ; movups	xmm2, xmmword ptr [edx + 0xab0]
 db 00Fh,05Ch,090h,020h,00Ah,000h,000h ; subps	xmm2, xmmword ptr [eax + 0xa20]
 db 00Fh,010h,09Ah,0C0h,00Ah,000h,000h ; movups	xmm3, xmmword ptr [edx + 0xac0]
 db 00Fh,05Ch,098h,030h,00Ah,000h,000h ; subps	xmm3, xmmword ptr [eax + 0xa30]
 db 00Fh,028h,0C1h ; movaps	xmm0, xmm1
 db 00Fh,059h,0C1h ; mulps	xmm0, xmm1
 db 00Fh,028h,0E2h ; movaps	xmm4, xmm2
 db 00Fh,059h,0E2h ; mulps	xmm4, xmm2
 db 00Fh,058h,0C4h ; addps	xmm0, xmm4
 db 00Fh,028h,0E3h ; movaps	xmm4, xmm3
 db 00Fh,059h,0E3h ; mulps	xmm4, xmm3
 db 00Fh,058h,0C4h ; addps	xmm0, xmm4
 db 00Fh,011h,080h,070h,00Ah,000h,000h ; movups	xmmword ptr [eax + 0xa70], xmm0
 db 00Fh,052h,0E0h ; rsqrtps	xmm4, xmm0
 db 00Fh,059h,0C4h ; mulps	xmm0, xmm4
 db 00Fh,059h,0C4h ; mulps	xmm0, xmm4
 db 00Fh,05Ch,080h,070h,008h,000h,000h ; subps	xmm0, xmmword ptr [eax + 0x870]
 db 00Fh,059h,080h,080h,008h,000h,000h ; mulps	xmm0, xmmword ptr [eax + 0x880]
 db 00Fh,059h,0C4h ; mulps	xmm0, xmm4
 db 00Fh,05Ch,0E0h ; subps	xmm4, xmm0
 db 00Fh,010h,080h,070h,00Ah,000h,000h ; movups	xmm0, xmmword ptr [eax + 0xa70]
 db 00Fh,0C2h,0C0h,003h ; cmpunordps	xmm0, xmm0
 db 00Fh,011h,080h,080h,00Ah,000h,000h ; movups	xmmword ptr [eax + 0xa80], xmm0
 db 00Fh,010h,080h,070h,029h,000h,000h ; movups	xmm0, xmmword ptr [eax + 0x2970]
 db 00Fh,0C2h,080h,070h,00Ah,000h,000h,001h ; cmpltps	xmm0, xmmword ptr [eax + 0xa70]
 db 00Fh,056h,080h,080h,00Ah,000h,000h ; orps	xmm0, xmmword ptr [eax + 0xa80]
 db 00Fh,011h,080h,080h,00Ah,000h,000h ; movups	xmmword ptr [eax + 0xa80], xmm0
 db 00Fh,010h,080h,070h,00Ah,000h,000h ; movups	xmm0, xmmword ptr [eax + 0xa70]
 db 00Fh,059h,0C4h ; mulps	xmm0, xmm4
 db 00Fh,054h,080h,080h,00Ah,000h,000h ; andps	xmm0, xmmword ptr [eax + 0xa80]
 db 00Fh,011h,080h,070h,00Ah,000h,000h ; movups	xmmword ptr [eax + 0xa70], xmm0
 db 00Fh,0C2h,083h,020h,00Ch,000h,000h,002h ; cmpleps	xmm0, xmmword ptr [ebx + 0xc20]
 db 00Fh,050h,0F0h ; movmskps	esi, xmm0
 db 085h,0F6h ; test	esi, esi
 db 00Fh,084h,058h,001h,000h,000h ; je	0x49a <_tnk_plight+0x49a>
 db 00Fh,028h,0C1h ; movaps	xmm0, xmm1
 db 00Fh,059h,0C4h ; mulps	xmm0, xmm4
 db 00Fh,057h,0C1h ; xorps	xmm0, xmm1
 db 00Fh,054h,080h,080h,00Ah,000h,000h ; andps	xmm0, xmmword ptr [eax + 0xa80]
 db 00Fh,057h,0C8h ; xorps	xmm1, xmm0
 db 00Fh,028h,0C2h ; movaps	xmm0, xmm2
 db 00Fh,059h,0C4h ; mulps	xmm0, xmm4
 db 00Fh,057h,0C2h ; xorps	xmm0, xmm2
 db 00Fh,054h,080h,080h,00Ah,000h,000h ; andps	xmm0, xmmword ptr [eax + 0xa80]
 db 00Fh,057h,0D0h ; xorps	xmm2, xmm0
 db 00Fh,028h,0C3h ; movaps	xmm0, xmm3
 db 00Fh,059h,0C4h ; mulps	xmm0, xmm4
 db 00Fh,057h,0C3h ; xorps	xmm0, xmm3
 db 00Fh,054h,080h,080h,00Ah,000h,000h ; andps	xmm0, xmmword ptr [eax + 0xa80]
 db 00Fh,057h,0D8h ; xorps	xmm3, xmm0
 db 00Fh,010h,080h,070h,00Ah,000h,000h ; movups	xmm0, xmmword ptr [eax + 0xa70]
 db 00Fh,010h,0A3h,040h,00Ch,000h,000h ; movups	xmm4, xmmword ptr [ebx + 0xc40]
 db 00Fh,059h,0E0h ; mulps	xmm4, xmm0
 db 00Fh,058h,0A3h,030h,00Ch,000h,000h ; addps	xmm4, xmmword ptr [ebx + 0xc30]
 db 00Fh,059h,083h,050h,00Ch,000h,000h ; mulps	xmm0, xmmword ptr [ebx + 0xc50]
 db 00Fh,059h,080h,070h,00Ah,000h,000h ; mulps	xmm0, xmmword ptr [eax + 0xa70]
 db 00Fh,058h,0E0h ; addps	xmm4, xmm0
 db 00Fh,028h,0C4h ; movaps	xmm0, xmm4
 db 00Fh,0C2h,0C4h,003h ; cmpunordps	xmm0, xmm4
 db 00Fh,011h,080h,080h,00Ah,000h,000h ; movups	xmmword ptr [eax + 0xa80], xmm0
 db 00Fh,010h,080h,070h,029h,000h,000h ; movups	xmm0, xmmword ptr [eax + 0x2970]
 db 00Fh,0C2h,0C4h,001h ; cmpltps	xmm0, xmm4
 db 00Fh,056h,080h,080h,00Ah,000h,000h ; orps	xmm0, xmmword ptr [eax + 0xa80]
 db 00Fh,011h,080h,080h,00Ah,000h,000h ; movups	xmmword ptr [eax + 0xa80], xmm0
 db 00Fh,053h,0C4h ; rcpps	xmm0, xmm4
 db 00Fh,059h,0E0h ; mulps	xmm4, xmm0
 db 00Fh,05Ch,0A0h,070h,008h,000h,000h ; subps	xmm4, xmmword ptr [eax + 0x870]
 db 00Fh,059h,0E0h ; mulps	xmm4, xmm0
 db 00Fh,05Ch,0C4h ; subps	xmm0, xmm4
 db 00Fh,057h,080h,070h,008h,000h,000h ; xorps	xmm0, xmmword ptr [eax + 0x870]
 db 00Fh,054h,080h,080h,00Ah,000h,000h ; andps	xmm0, xmmword ptr [eax + 0xa80]
 db 00Fh,057h,080h,070h,008h,000h,000h ; xorps	xmm0, xmmword ptr [eax + 0x870]
 db 00Fh,028h,0E0h ; movaps	xmm4, xmm0
 db 00Fh,0C2h,0A0h,060h,001h,000h,000h,007h ; cmpordps	xmm4, xmmword ptr [eax + 0x160]
 db 00Fh,054h,0C4h ; andps	xmm0, xmm4
 db 00Fh,010h,0A0h,070h,00Ah,000h,000h ; movups	xmm4, xmmword ptr [eax + 0xa70]
 db 00Fh,0C2h,0A3h,020h,00Ch,000h,000h,002h ; cmpleps	xmm4, xmmword ptr [ebx + 0xc20]
 db 00Fh,054h,0C4h ; andps	xmm0, xmm4
 db 085h,0A8h,0D8h,022h,000h,000h ; test	dword ptr [eax + 0x22d8], ebp
 db 074h,027h ; je	0x442 <_tnk_plight+0x442>
 db 00Fh,028h,0E0h ; movaps	xmm4, xmm0
 db 00Fh,059h,0A2h,0A0h,00Fh,000h,000h ; mulps	xmm4, xmmword ptr [edx + 0xfa0]
 db 00Fh,058h,0ECh ; addps	xmm5, xmm4
 db 00Fh,028h,0E0h ; movaps	xmm4, xmm0
 db 00Fh,059h,0A2h,0B0h,00Fh,000h,000h ; mulps	xmm4, xmmword ptr [edx + 0xfb0]
 db 00Fh,058h,0F4h ; addps	xmm6, xmm4
 db 00Fh,028h,0E0h ; movaps	xmm4, xmm0
 db 00Fh,059h,0A2h,0C0h,00Fh,000h,000h ; mulps	xmm4, xmmword ptr [edx + 0xfc0]
 db 00Fh,058h,0FCh ; addps	xmm7, xmm4
 db 083h,0B8h,0A4h,007h,000h,000h,000h ; cmp	dword ptr [eax + 0x7a4], 0x0
 db 074h,04Fh ; je	0x49a <_tnk_plight+0x49a>
 db 00Fh,059h,088h,040h,00Ah,000h,000h ; mulps	xmm1, xmmword ptr [eax + 0xa40]
 db 00Fh,059h,090h,050h,00Ah,000h,000h ; mulps	xmm2, xmmword ptr [eax + 0xa50]
 db 00Fh,058h,0CAh ; addps	xmm1, xmm2
 db 00Fh,059h,098h,060h,00Ah,000h,000h ; mulps	xmm3, xmmword ptr [eax + 0xa60]
 db 00Fh,058h,0CBh ; addps	xmm1, xmm3
 db 00Fh,057h,0E4h ; xorps	xmm4, xmm4
 db 00Fh,0C2h,0E1h,001h ; cmpltps	xmm4, xmm1
 db 00Fh,054h,0CCh ; andps	xmm1, xmm4
 db 00Fh,059h,0C8h ; mulps	xmm1, xmm0
 db 00Fh,028h,0E1h ; movaps	xmm4, xmm1
 db 00Fh,059h,0A2h,020h,00Eh,000h,000h ; mulps	xmm4, xmmword ptr [edx + 0xe20]
 db 00Fh,058h,0ECh ; addps	xmm5, xmm4
 db 00Fh,028h,0E1h ; movaps	xmm4, xmm1
 db 00Fh,059h,0A2h,030h,00Eh,000h,000h ; mulps	xmm4, xmmword ptr [edx + 0xe30]
 db 00Fh,058h,0F4h ; addps	xmm6, xmm4
 db 00Fh,028h,0E1h ; movaps	xmm4, xmm1
 db 00Fh,059h,0A2h,040h,00Eh,000h,000h ; mulps	xmm4, xmmword ptr [edx + 0xe40]
 db 00Fh,058h,0FCh ; addps	xmm7, xmm4
 db 083h,0C2h,030h ; add	edx, 0x30
 db 083h,0C3h,040h ; add	ebx, 0x40
 db 001h,0EDh ; add	ebp, ebp
 db 049h ; dec	ecx
 db 00Fh,085h,0CDh,0FDh,0FFh,0FFh ; jne	0x276 <_tnk_plight+0x276>
 db 083h,0B8h,0A4h,007h,000h,000h,000h ; cmp	dword ptr [eax + 0x7a4], 0x0
 db 074h,034h ; je	0x4e6 <_tnk_plight+0x4e6>
 db 00Fh,010h,080h,040h,00Ah,000h,000h ; movups	xmm0, xmmword ptr [eax + 0xa40]
 db 00Fh,011h,080h,080h,023h,000h,000h ; movups	xmmword ptr [eax + 0x2380], xmm0
 db 00Fh,010h,080h,050h,00Ah,000h,000h ; movups	xmm0, xmmword ptr [eax + 0xa50]
 db 00Fh,011h,080h,090h,023h,000h,000h ; movups	xmmword ptr [eax + 0x2390], xmm0
 db 00Fh,010h,080h,060h,00Ah,000h,000h ; movups	xmm0, xmmword ptr [eax + 0xa60]
 db 00Fh,011h,080h,0A0h,023h,000h,000h ; movups	xmmword ptr [eax + 0x23a0], xmm0
 db 0C7h,080h,0E0h,023h,000h,000h,001h,000h,000h,000h ; mov	dword ptr [eax + 0x23e0], 0x1
 db 00Fh,011h,0A8h,010h,007h,000h,000h ; movups	xmmword ptr [eax + 0x710], xmm5
 db 00Fh,011h,0B0h,020h,007h,000h,000h ; movups	xmmword ptr [eax + 0x720], xmm6
 db 00Fh,011h,0B8h,030h,007h,000h,000h ; movups	xmmword ptr [eax + 0x730], xmm7
 db 00Fh,010h,080h,0C0h,022h,000h,000h ; movups	xmm0, xmmword ptr [eax + 0x22c0]
 db 00Fh,011h,080h,040h,007h,000h,000h ; movups	xmmword ptr [eax + 0x740], xmm0
 db 05Dh ; pop	ebp
 db 05Eh ; pop	esi
 db 05Bh ; pop	ebx
 db 0C3h ; ret
_tnk_plight endp
 db 0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh
 db 0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh
 db 0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh
 db 0CCh,0CCh,0CCh
public _tnk_light
_tnk_light proc near
 db 056h ; push	esi
 db 08Bh,044h,024h,008h ; mov	eax, dword ptr [esp + 0x8]
 db 00Fh,010h,0A0h,070h,008h,000h,000h ; movups	xmm4, xmmword ptr [eax + 0x870]
 db 08Bh,0B0h,098h,007h,000h,000h ; mov	esi, dword ptr [eax + 0x798]
 db 085h,0F6h ; test	esi, esi
 db 00Fh,084h,06Dh,002h,000h,000h ; je	0x287 <S243end>
 db 083h,0B8h,0B8h,007h,000h,000h,000h ; cmp	dword ptr [eax + 0x7b8], 0x0
 db 074h,016h ; je	0x39 <L003c>
 db 00Fh,010h,080h,0E0h,007h,000h,000h ; movups	xmm0, xmmword ptr [eax + 0x7e0]
 db 00Fh,010h,088h,040h,009h,000h,000h ; movups	xmm1, xmmword ptr [eax + 0x940]
 db 00Fh,055h,0C8h ; andnps	xmm1, xmm0
 db 0E9h,025h,001h,000h,000h ; jmp	0x15e <L0161>
 db 083h,0B8h,0E4h,023h,000h,000h,000h ; cmp	dword ptr [eax + 0x23e4], 0x0
 db 074h,027h ; je	0x69 <L006c>
 db 00Fh,010h,080h,0D0h,023h,000h,000h ; movups	xmm0, xmmword ptr [eax + 0x23d0]
 db 083h,0B8h,09Ch,007h,000h,000h,000h ; cmp	dword ptr [eax + 0x79c], 0x0
 db 00Fh,084h,0FEh,000h,000h,000h ; je	0x154 <L0157>
 db 00Fh,010h,098h,0B0h,023h,000h,000h ; movups	xmm3, xmmword ptr [eax + 0x23b0]
 db 00Fh,010h,088h,0C0h,023h,000h,000h ; movups	xmm1, xmmword ptr [eax + 0x23c0]
 db 0E9h,0D7h,000h,000h,000h ; jmp	0x140 <L0143>
 db 00Fh,010h,0A8h,0C0h,007h,000h,000h ; movups	xmm5, xmmword ptr [eax + 0x7c0]
 db 00Fh,010h,0B0h,0D0h,007h,000h,000h ; movups	xmm6, xmmword ptr [eax + 0x7d0]
 db 00Fh,010h,0B8h,0E0h,007h,000h,000h ; movups	xmm7, xmmword ptr [eax + 0x7e0]
 db 00Fh,010h,080h,0A0h,001h,000h,000h ; movups	xmm0, xmmword ptr [eax + 0x1a0]
 db 00Fh,059h,0C5h ; mulps	xmm0, xmm5
 db 00Fh,010h,088h,0E0h,001h,000h,000h ; movups	xmm1, xmmword ptr [eax + 0x1e0]
 db 00Fh,059h,0CEh ; mulps	xmm1, xmm6
 db 00Fh,058h,0C1h ; addps	xmm0, xmm1
 db 00Fh,010h,088h,020h,002h,000h,000h ; movups	xmm1, xmmword ptr [eax + 0x220]
 db 00Fh,059h,0CFh ; mulps	xmm1, xmm7
 db 00Fh,058h,0C1h ; addps	xmm0, xmm1
 db 00Fh,010h,088h,060h,002h,000h,000h ; movups	xmm1, xmmword ptr [eax + 0x260]
 db 00Fh,058h,0C1h ; addps	xmm0, xmm1
 db 083h,0B8h,09Ch,007h,000h,000h,000h ; cmp	dword ptr [eax + 0x79c], 0x0
 db 00Fh,084h,09Bh,000h,000h,000h ; je	0x154 <L0157>
 db 00Fh,011h,080h,0D0h,023h,000h,000h ; movups	xmmword ptr [eax + 0x23d0], xmm0
 db 00Fh,028h,0E0h ; movaps	xmm4, xmm0
 db 00Fh,010h,080h,080h,001h,000h,000h ; movups	xmm0, xmmword ptr [eax + 0x180]
 db 00Fh,059h,0C5h ; mulps	xmm0, xmm5
 db 00Fh,010h,088h,0C0h,001h,000h,000h ; movups	xmm1, xmmword ptr [eax + 0x1c0]
 db 00Fh,059h,0CEh ; mulps	xmm1, xmm6
 db 00Fh,058h,0C1h ; addps	xmm0, xmm1
 db 00Fh,010h,088h,000h,002h,000h,000h ; movups	xmm1, xmmword ptr [eax + 0x200]
 db 00Fh,059h,0CFh ; mulps	xmm1, xmm7
 db 00Fh,058h,0C1h ; addps	xmm0, xmm1
 db 00Fh,010h,088h,040h,002h,000h,000h ; movups	xmm1, xmmword ptr [eax + 0x240]
 db 00Fh,058h,0C1h ; addps	xmm0, xmm1
 db 00Fh,011h,080h,0B0h,023h,000h,000h ; movups	xmmword ptr [eax + 0x23b0], xmm0
 db 00Fh,028h,0D8h ; movaps	xmm3, xmm0
 db 00Fh,010h,080h,090h,001h,000h,000h ; movups	xmm0, xmmword ptr [eax + 0x190]
 db 00Fh,059h,0C5h ; mulps	xmm0, xmm5
 db 00Fh,010h,088h,0D0h,001h,000h,000h ; movups	xmm1, xmmword ptr [eax + 0x1d0]
 db 00Fh,059h,0CEh ; mulps	xmm1, xmm6
 db 00Fh,058h,0C1h ; addps	xmm0, xmm1
 db 00Fh,010h,088h,010h,002h,000h,000h ; movups	xmm1, xmmword ptr [eax + 0x210]
 db 00Fh,059h,0CFh ; mulps	xmm1, xmm7
 db 00Fh,058h,0C1h ; addps	xmm0, xmm1
 db 00Fh,010h,088h,050h,002h,000h,000h ; movups	xmm1, xmmword ptr [eax + 0x250]
 db 00Fh,058h,0C1h ; addps	xmm0, xmm1
 db 00Fh,011h,080h,0C0h,023h,000h,000h ; movups	xmmword ptr [eax + 0x23c0], xmm0
 db 00Fh,028h,0C8h ; movaps	xmm1, xmm0
 db 00Fh,028h,0C4h ; movaps	xmm0, xmm4
 db 0C7h,080h,0E4h,023h,000h,000h,001h,000h,000h,000h ; mov	dword ptr [eax + 0x23e4], 0x1
 db 00Fh,059h,0DBh ; mulps	xmm3, xmm3
 db 00Fh,059h,0C9h ; mulps	xmm1, xmm1
 db 00Fh,059h,0C0h ; mulps	xmm0, xmm0
 db 00Fh,058h,0D9h ; addps	xmm3, xmm1
 db 00Fh,058h,0D8h ; addps	xmm3, xmm0
 db 00Fh,051h,0CBh ; sqrtps	xmm1, xmm3
 db 0EBh,00Ah ; jmp	0x15e <L0161>
 db 00Fh,010h,088h,040h,009h,000h,000h ; movups	xmm1, xmmword ptr [eax + 0x940]
 db 00Fh,055h,0C8h ; andnps	xmm1, xmm0
 db 083h,0FEh,003h ; cmp	esi, 0x3
 db 075h,016h ; jne	0x179 <L017c>
 db 00Fh,010h,0A0h,060h,007h,000h,000h ; movups	xmm4, xmmword ptr [eax + 0x760]
 db 00Fh,05Ch,0E1h ; subps	xmm4, xmm1
 db 00Fh,05Eh,0A0h,070h,007h,000h,000h ; divps	xmm4, xmmword ptr [eax + 0x770]
 db 0E9h,00Eh,001h,000h,000h ; jmp	0x287 <S243end>
 db 00Fh,010h,080h,050h,007h,000h,000h ; movups	xmm0, xmmword ptr [eax + 0x750]
 db 00Fh,059h,0C1h ; mulps	xmm0, xmm1
 db 083h,0FEh,001h ; cmp	esi, 0x1
 db 074h,003h ; je	0x18b <L018e>
 db 00Fh,059h,0C0h ; mulps	xmm0, xmm0
 db 00Fh,057h,0D2h ; xorps	xmm2, xmm2
 db 00Fh,05Ch,0D0h ; subps	xmm2, xmm0
 db 00Fh,028h,0DAh ; movaps	xmm3, xmm2
 db 00Fh,010h,080h,020h,009h,000h,000h ; movups	xmm0, xmmword ptr [eax + 0x920]
 db 00Fh,0C2h,0C2h,001h ; cmpltps	xmm0, xmm2
 db 00Fh,057h,0E4h ; xorps	xmm4, xmm4
 db 00Fh,028h,0CAh ; movaps	xmm1, xmm2
 db 00Fh,0C2h,0CCh,001h ; cmpltps	xmm1, xmm4
 db 051h ; push	ecx
 db 00Fh,050h,0C8h ; movmskps	ecx, xmm0
 db 00Fh,057h,0FFh ; xorps	xmm7, xmm7
 db 00Fh,0C2h,0FBh,002h ; cmpleps	xmm7, xmm3
 db 085h,0C9h ; test	ecx, ecx
 db 074h,00Eh ; je	0x1c6 <S243z>
 db 00Fh,050h,0CFh ; movmskps	ecx, xmm7
 db 083h,0F9h,00Fh ; cmp	ecx, 0xf
 db 074h,015h ; je	0x1d5 <S243o>
 db 059h ; pop	ecx
 db 00Fh,057h,0E4h ; xorps	xmm4, xmm4
 db 0EBh,022h ; jmp	0x1e8 <S243go>
 db 059h ; pop	ecx
 db 00Fh,057h,0C0h ; xorps	xmm0, xmm0
 db 00Fh,057h,0E4h ; xorps	xmm4, xmm4
 db 00Fh,057h,0EDh ; xorps	xmm5, xmm5
 db 0E9h,0B2h,000h,000h,000h ; jmp	0x287 <S243end>
 db 059h ; pop	ecx
 db 00Fh,057h,0C0h ; xorps	xmm0, xmm0
 db 00Fh,010h,0A0h,070h,008h,000h,000h ; movups	xmm4, xmmword ptr [eax + 0x870]
 db 00Fh,028h,0ECh ; movaps	xmm5, xmm4
 db 0E9h,09Fh,000h,000h,000h ; jmp	0x287 <S243end>
 db 00Fh,05Fh,090h,020h,009h,000h,000h ; maxps	xmm2, xmmword ptr [eax + 0x920]
 db 00Fh,05Dh,0D4h ; minps	xmm2, xmm4
 db 00Fh,059h,090h,090h,008h,000h,000h ; mulps	xmm2, xmmword ptr [eax + 0x890]
 db 0F3h,00Fh,05Bh,0E2h ; cvttps2dq	xmm4, xmm2
 db 00Fh,05Bh,0ECh ; cvtdq2ps	xmm5, xmm4
 db 00Fh,028h,0F2h ; movaps	xmm6, xmm2
 db 00Fh,0C2h,0F5h,001h ; cmpltps	xmm6, xmm5
 db 066h,00Fh,0FEh,0E6h ; paddd	xmm4, xmm6
 db 00Fh,05Bh,0ECh ; cvtdq2ps	xmm5, xmm4
 db 00Fh,028h,0F2h ; movaps	xmm6, xmm2
 db 00Fh,05Ch,0F5h ; subps	xmm6, xmm5
 db 00Fh,010h,0A8h,000h,009h,000h,000h ; movups	xmm5, xmmword ptr [eax + 0x900]
 db 00Fh,059h,0EEh ; mulps	xmm5, xmm6
 db 00Fh,058h,0A8h,0F0h,008h,000h,000h ; addps	xmm5, xmmword ptr [eax + 0x8f0]
 db 00Fh,059h,0EEh ; mulps	xmm5, xmm6
 db 00Fh,058h,0A8h,0E0h,008h,000h,000h ; addps	xmm5, xmmword ptr [eax + 0x8e0]
 db 00Fh,059h,0EEh ; mulps	xmm5, xmm6
 db 00Fh,058h,0A8h,0D0h,008h,000h,000h ; addps	xmm5, xmmword ptr [eax + 0x8d0]
 db 00Fh,059h,0EEh ; mulps	xmm5, xmm6
 db 00Fh,058h,0A8h,0C0h,008h,000h,000h ; addps	xmm5, xmmword ptr [eax + 0x8c0]
 db 00Fh,059h,0EEh ; mulps	xmm5, xmm6
 db 00Fh,058h,0A8h,0B0h,008h,000h,000h ; addps	xmm5, xmmword ptr [eax + 0x8b0]
 db 00Fh,059h,0EEh ; mulps	xmm5, xmm6
 db 00Fh,058h,0A8h,0A0h,008h,000h,000h ; addps	xmm5, xmmword ptr [eax + 0x8a0]
 db 066h,00Fh,0FEh,0A0h,050h,009h,000h,000h ; paddd	xmm4, xmmword ptr [eax + 0x950]
 db 066h,00Fh,072h,0F4h,017h ; pslld	xmm4, 0x17
 db 00Fh,059h,0ECh ; mulps	xmm5, xmm4
 db 00Fh,054h,0E8h ; andps	xmm5, xmm0
 db 00Fh,054h,0E9h ; andps	xmm5, xmm1
 db 00Fh,010h,0A0h,070h,008h,000h,000h ; movups	xmm4, xmmword ptr [eax + 0x870]
 db 00Fh,057h,0C0h ; xorps	xmm0, xmm0
 db 00Fh,028h,0F8h ; movaps	xmm7, xmm0
 db 00Fh,0C2h,0FBh,002h ; cmpleps	xmm7, xmm3
 db 00Fh,054h,0E7h ; andps	xmm4, xmm7
 db 00Fh,056h,0ECh ; orps	xmm5, xmm4
 db 00Fh,028h,0E5h ; movaps	xmm4, xmm5
 db 00Fh,011h,0A0h,040h,00Ah,000h,000h ; movups	xmmword ptr [eax + 0xa40], xmm4
 db 083h,0B8h,094h,007h,000h,000h,000h ; cmp	dword ptr [eax + 0x794], 0x0
 db 00Fh,084h,046h,003h,000h,000h ; je	0x5e1 <L059b>
 db 083h,0B8h,0B4h,007h,000h,000h,000h ; cmp	dword ptr [eax + 0x7b4], 0x0
 db 00Fh,085h,0E8h,002h,000h,000h ; jne	0x590 <L0559>
 db 083h,0B8h,0A4h,007h,000h,000h,000h ; cmp	dword ptr [eax + 0x7a4], 0x0
 db 00Fh,084h,025h,002h,000h,000h ; je	0x4da <L04a3>
 db 083h,0B8h,0E0h,023h,000h,000h,000h ; cmp	dword ptr [eax + 0x23e0], 0x0
 db 00Fh,085h,085h,001h,000h,000h ; jne	0x447 <L0410>
 db 00Fh,010h,080h,0F0h,007h,000h,000h ; movups	xmm0, xmmword ptr [eax + 0x7f0]
 db 00Fh,010h,088h,000h,008h,000h,000h ; movups	xmm1, xmmword ptr [eax + 0x800]
 db 00Fh,010h,090h,010h,008h,000h,000h ; movups	xmm2, xmmword ptr [eax + 0x810]
 db 00Fh,010h,098h,080h,002h,000h,000h ; movups	xmm3, xmmword ptr [eax + 0x280]
 db 00Fh,010h,0A0h,090h,002h,000h,000h ; movups	xmm4, xmmword ptr [eax + 0x290]
 db 00Fh,059h,0D8h ; mulps	xmm3, xmm0
 db 00Fh,059h,0E0h ; mulps	xmm4, xmm0
 db 00Fh,010h,0A8h,0B0h,002h,000h,000h ; movups	xmm5, xmmword ptr [eax + 0x2b0]
 db 00Fh,010h,0B0h,0C0h,002h,000h,000h ; movups	xmm6, xmmword ptr [eax + 0x2c0]
 db 00Fh,059h,0E9h ; mulps	xmm5, xmm1
 db 00Fh,059h,0F1h ; mulps	xmm6, xmm1
 db 00Fh,058h,0DDh ; addps	xmm3, xmm5
 db 00Fh,058h,0E6h ; addps	xmm4, xmm6
 db 00Fh,010h,0A8h,0E0h,002h,000h,000h ; movups	xmm5, xmmword ptr [eax + 0x2e0]
 db 00Fh,010h,0B0h,0F0h,002h,000h,000h ; movups	xmm6, xmmword ptr [eax + 0x2f0]
 db 00Fh,059h,0EAh ; mulps	xmm5, xmm2
 db 00Fh,059h,0F2h ; mulps	xmm6, xmm2
 db 00Fh,058h,0DDh ; addps	xmm3, xmm5
 db 00Fh,058h,0E6h ; addps	xmm4, xmm6
 db 00Fh,010h,0A8h,0A0h,002h,000h,000h ; movups	xmm5, xmmword ptr [eax + 0x2a0]
 db 00Fh,059h,0E8h ; mulps	xmm5, xmm0
 db 00Fh,010h,0B0h,0D0h,002h,000h,000h ; movups	xmm6, xmmword ptr [eax + 0x2d0]
 db 00Fh,059h,0F1h ; mulps	xmm6, xmm1
 db 00Fh,058h,0EEh ; addps	xmm5, xmm6
 db 00Fh,010h,0B0h,000h,003h,000h,000h ; movups	xmm6, xmmword ptr [eax + 0x300]
 db 00Fh,059h,0F2h ; mulps	xmm6, xmm2
 db 00Fh,058h,0EEh ; addps	xmm5, xmm6
 db 00Fh,028h,0CBh ; movaps	xmm1, xmm3
 db 00Fh,028h,0D4h ; movaps	xmm2, xmm4
 db 00Fh,028h,0DDh ; movaps	xmm3, xmm5
 db 083h,0B8h,0A0h,007h,000h,000h,000h ; cmp	dword ptr [eax + 0x7a0], 0x0
 db 00Fh,084h,0CDh,000h,000h,000h ; je	0x426 <L03ef>
 db 00Fh,028h,0C1h ; movaps	xmm0, xmm1
 db 00Fh,059h,0C1h ; mulps	xmm0, xmm1
 db 00Fh,028h,0E2h ; movaps	xmm4, xmm2
 db 00Fh,059h,0E2h ; mulps	xmm4, xmm2
 db 00Fh,058h,0C4h ; addps	xmm0, xmm4
 db 00Fh,028h,0E3h ; movaps	xmm4, xmm3
 db 00Fh,059h,0E3h ; mulps	xmm4, xmm3
 db 00Fh,058h,0C4h ; addps	xmm0, xmm4
 db 00Fh,028h,0E8h ; movaps	xmm5, xmm0
 db 00Fh,0C2h,0A8h,070h,029h,000h,000h,001h ; cmpltps	xmm5, xmmword ptr [eax + 0x2970]
 db 00Fh,010h,0B0h,080h,029h,000h,000h ; movups	xmm6, xmmword ptr [eax + 0x2980]
 db 00Fh,0C2h,0F0h,001h ; cmpltps	xmm6, xmm0
 db 00Fh,028h,0FDh ; movaps	xmm7, xmm5
 db 00Fh,056h,0FEh ; orps	xmm7, xmm6
 db 00Fh,050h,0CFh ; movmskps	ecx, xmm7
 db 085h,0C9h ; test	ecx, ecx
 db 074h,03Ch ; je	0x3d0 <L0399>
 db 00Fh,054h,0A8h,090h,029h,000h,000h ; andps	xmm5, xmmword ptr [eax + 0x2990]
 db 00Fh,054h,0B0h,0A0h,029h,000h,000h ; andps	xmm6, xmmword ptr [eax + 0x29a0]
 db 00Fh,056h,0EEh ; orps	xmm5, xmm6
 db 00Fh,055h,0B8h,070h,008h,000h,000h ; andnps	xmm7, xmmword ptr [eax + 0x870]
 db 00Fh,056h,0EFh ; orps	xmm5, xmm7
 db 00Fh,059h,0CDh ; mulps	xmm1, xmm5
 db 00Fh,059h,0D5h ; mulps	xmm2, xmm5
 db 00Fh,059h,0DDh ; mulps	xmm3, xmm5
 db 00Fh,028h,0C1h ; movaps	xmm0, xmm1
 db 00Fh,059h,0C1h ; mulps	xmm0, xmm1
 db 00Fh,028h,0E2h ; movaps	xmm4, xmm2
 db 00Fh,059h,0E2h ; mulps	xmm4, xmm2
 db 00Fh,058h,0C4h ; addps	xmm0, xmm4
 db 00Fh,028h,0E3h ; movaps	xmm4, xmm3
 db 00Fh,059h,0E3h ; mulps	xmm4, xmm3
 db 00Fh,058h,0C4h ; addps	xmm0, xmm4
 db 00Fh,051h,0C0h ; sqrtps	xmm0, xmm0
 db 00Fh,057h,0F6h ; xorps	xmm6, xmm6
 db 00Fh,0C2h,0F0h,001h ; cmpltps	xmm6, xmm0
 db 00Fh,010h,0B8h,070h,008h,000h,000h ; movups	xmm7, xmmword ptr [eax + 0x870]
 db 00Fh,05Eh,0F8h ; divps	xmm7, xmm0
 db 00Fh,054h,0FEh ; andps	xmm7, xmm6
 db 00Fh,028h,0C1h ; movaps	xmm0, xmm1
 db 00Fh,059h,0C7h ; mulps	xmm0, xmm7
 db 00Fh,054h,0C6h ; andps	xmm0, xmm6
 db 00Fh,028h,0E6h ; movaps	xmm4, xmm6
 db 00Fh,055h,0E1h ; andnps	xmm4, xmm1
 db 00Fh,056h,0C4h ; orps	xmm0, xmm4
 db 00Fh,028h,0E2h ; movaps	xmm4, xmm2
 db 00Fh,059h,0E7h ; mulps	xmm4, xmm7
 db 00Fh,054h,0E6h ; andps	xmm4, xmm6
 db 00Fh,028h,0EEh ; movaps	xmm5, xmm6
 db 00Fh,055h,0EAh ; andnps	xmm5, xmm2
 db 00Fh,056h,0E5h ; orps	xmm4, xmm5
 db 00Fh,028h,0EBh ; movaps	xmm5, xmm3
 db 00Fh,059h,0EFh ; mulps	xmm5, xmm7
 db 00Fh,054h,0EEh ; andps	xmm5, xmm6
 db 00Fh,028h,0FEh ; movaps	xmm7, xmm6
 db 00Fh,055h,0FBh ; andnps	xmm7, xmm3
 db 00Fh,056h,0EFh ; orps	xmm5, xmm7
 db 00Fh,028h,0C8h ; movaps	xmm1, xmm0
 db 00Fh,028h,0D4h ; movaps	xmm2, xmm4
 db 00Fh,028h,0DDh ; movaps	xmm3, xmm5
 db 00Fh,011h,088h,080h,023h,000h,000h ; movups	xmmword ptr [eax + 0x2380], xmm1
 db 00Fh,011h,090h,090h,023h,000h,000h ; movups	xmmword ptr [eax + 0x2390], xmm2
 db 00Fh,011h,098h,0A0h,023h,000h,000h ; movups	xmmword ptr [eax + 0x23a0], xmm3
 db 0C7h,080h,0E0h,023h,000h,000h,001h,000h,000h,000h ; mov	dword ptr [eax + 0x23e0], 0x1
 db 0EBh,015h ; jmp	0x45c <L0425>
 db 00Fh,010h,088h,080h,023h,000h,000h ; movups	xmm1, xmmword ptr [eax + 0x2380]
 db 00Fh,010h,090h,090h,023h,000h,000h ; movups	xmm2, xmmword ptr [eax + 0x2390]
 db 00Fh,010h,098h,0A0h,023h,000h,000h ; movups	xmm3, xmmword ptr [eax + 0x23a0]
 db 00Fh,010h,0A8h,010h,007h,000h,000h ; movups	xmm5, xmmword ptr [eax + 0x710]
 db 00Fh,010h,0B0h,020h,007h,000h,000h ; movups	xmm6, xmmword ptr [eax + 0x720]
 db 00Fh,010h,0B8h,030h,007h,000h,000h ; movups	xmm7, xmmword ptr [eax + 0x730]
 db 08Bh,088h,090h,007h,000h,000h ; mov	ecx, dword ptr [eax + 0x790]
 db 085h,0C9h ; test	ecx, ecx
 db 074h,074h ; je	0x4ef <L04b8>
 db 089h,0C2h ; mov	edx, eax
 db 00Fh,028h,0C1h ; movaps	xmm0, xmm1
 db 00Fh,059h,082h,010h,003h,000h,000h ; mulps	xmm0, xmmword ptr [edx + 0x310]
 db 00Fh,028h,0E2h ; movaps	xmm4, xmm2
 db 00Fh,059h,0A2h,020h,003h,000h,000h ; mulps	xmm4, xmmword ptr [edx + 0x320]
 db 00Fh,058h,0C4h ; addps	xmm0, xmm4
 db 00Fh,028h,0E3h ; movaps	xmm4, xmm3
 db 00Fh,059h,0A2h,030h,003h,000h,000h ; mulps	xmm4, xmmword ptr [edx + 0x330]
 db 00Fh,058h,0C4h ; addps	xmm0, xmm4
 db 00Fh,057h,0E4h ; xorps	xmm4, xmm4
 db 00Fh,0C2h,0E0h,001h ; cmpltps	xmm4, xmm0
 db 00Fh,054h,0C4h ; andps	xmm0, xmm4
 db 00Fh,028h,0E0h ; movaps	xmm4, xmm0
 db 00Fh,059h,0A2h,010h,005h,000h,000h ; mulps	xmm4, xmmword ptr [edx + 0x510]
 db 00Fh,058h,0ECh ; addps	xmm5, xmm4
 db 00Fh,028h,0E0h ; movaps	xmm4, xmm0
 db 00Fh,059h,0A2h,020h,005h,000h,000h ; mulps	xmm4, xmmword ptr [edx + 0x520]
 db 00Fh,058h,0F4h ; addps	xmm6, xmm4
 db 00Fh,028h,0E0h ; movaps	xmm4, xmm0
 db 00Fh,059h,0A2h,030h,005h,000h,000h ; mulps	xmm4, xmmword ptr [edx + 0x530]
 db 00Fh,058h,0FCh ; addps	xmm7, xmm4
 db 083h,0C2h,040h ; add	edx, 0x40
 db 049h ; dec	ecx
 db 075h,0A5h ; jne	0x47d <L0446>
 db 0EBh,015h ; jmp	0x4ef <L04b8>
 db 00Fh,010h,0A8h,010h,007h,000h,000h ; movups	xmm5, xmmword ptr [eax + 0x710]
 db 00Fh,010h,0B0h,020h,007h,000h,000h ; movups	xmm6, xmmword ptr [eax + 0x720]
 db 00Fh,010h,0B8h,030h,007h,000h,000h ; movups	xmm7, xmmword ptr [eax + 0x730]
 db 00Fh,057h,0C9h ; xorps	xmm1, xmm1
 db 00Fh,010h,080h,040h,007h,000h,000h ; movups	xmm0, xmmword ptr [eax + 0x740]
 db 00Fh,059h,0A8h,060h,008h,000h,000h ; mulps	xmm5, xmmword ptr [eax + 0x860]
 db 00Fh,05Fh,0A8h,060h,001h,000h,000h ; maxps	xmm5, xmmword ptr [eax + 0x160]
 db 00Fh,05Dh,0A8h,060h,008h,000h,000h ; minps	xmm5, xmmword ptr [eax + 0x860]
 db 00Fh,059h,0B0h,060h,008h,000h,000h ; mulps	xmm6, xmmword ptr [eax + 0x860]
 db 00Fh,05Fh,0B0h,060h,001h,000h,000h ; maxps	xmm6, xmmword ptr [eax + 0x160]
 db 00Fh,05Dh,0B0h,060h,008h,000h,000h ; minps	xmm6, xmmword ptr [eax + 0x860]
 db 00Fh,059h,0B8h,060h,008h,000h,000h ; mulps	xmm7, xmmword ptr [eax + 0x860]
 db 00Fh,05Fh,0B8h,060h,001h,000h,000h ; maxps	xmm7, xmmword ptr [eax + 0x160]
 db 00Fh,05Dh,0B8h,060h,008h,000h,000h ; minps	xmm7, xmmword ptr [eax + 0x860]
 db 00Fh,059h,080h,060h,008h,000h,000h ; mulps	xmm0, xmmword ptr [eax + 0x860]
 db 00Fh,05Fh,080h,060h,001h,000h,000h ; maxps	xmm0, xmmword ptr [eax + 0x160]
 db 00Fh,05Dh,080h,060h,008h,000h,000h ; minps	xmm0, xmmword ptr [eax + 0x860]
 db 066h,00Fh,05Bh,0EDh ; cvtps2dq	xmm5, xmm5
 db 066h,00Fh,05Bh,0F6h ; cvtps2dq	xmm6, xmm6
 db 066h,00Fh,05Bh,0FFh ; cvtps2dq	xmm7, xmm7
 db 066h,00Fh,05Bh,0C0h ; cvtps2dq	xmm0, xmm0
 db 066h,00Fh,06Bh,0EDh ; packssdw	xmm5, xmm5
 db 066h,00Fh,06Bh,0F6h ; packssdw	xmm6, xmm6
 db 066h,00Fh,06Bh,0FFh ; packssdw	xmm7, xmm7
 db 066h,00Fh,06Bh,0C0h ; packssdw	xmm0, xmm0
 db 066h,00Fh,067h,0E9h ; packuswb	xmm5, xmm1
 db 066h,00Fh,067h,0F1h ; packuswb	xmm6, xmm1
 db 066h,00Fh,067h,0F9h ; packuswb	xmm7, xmm1
 db 066h,00Fh,067h,0C1h ; packuswb	xmm0, xmm1
 db 066h,00Fh,060h,0EFh ; punpcklbw	xmm5, xmm7      # xmm5 = xmm5[0],xmm7[0],xmm5[1],xmm7[1],xmm5[2],xmm7[2],xmm5[3],xmm7[3],xmm5[4],xmm7[4],xmm5[5],xmm7[5],xmm5[6],xmm7[6],xmm5[7],xmm7[7]
 db 066h,00Fh,060h,0F0h ; punpcklbw	xmm6, xmm0      # xmm6 = xmm6[0],xmm0[0],xmm6[1],xmm0[1],xmm6[2],xmm0[2],xmm6[3],xmm0[3],xmm6[4],xmm0[4],xmm6[5],xmm0[5],xmm6[6],xmm0[6],xmm6[7],xmm0[7]
 db 066h,00Fh,060h,0EEh ; punpcklbw	xmm5, xmm6      # xmm5 = xmm5[0],xmm6[0],xmm5[1],xmm6[1],xmm5[2],xmm6[2],xmm5[3],xmm6[3],xmm5[4],xmm6[4],xmm5[5],xmm6[5],xmm5[6],xmm6[6],xmm5[7],xmm6[7]
 db 00Fh,011h,0A8h,040h,008h,000h,000h ; movups	xmmword ptr [eax + 0x840], xmm5
 db 085h,0F6h ; test	esi, esi
 db 075h,00Bh ; jne	0x59f <F0c>
 db 066h,00Fh,076h,0DBh ; pcmpeqd	xmm3, xmm3
 db 066h,00Fh,072h,0F3h,018h ; pslld	xmm3, 0x18
 db 0EBh,039h ; jmp	0x5d8 <F0d>
 db 00Fh,057h,0C9h ; xorps	xmm1, xmm1
 db 00Fh,010h,080h,040h,00Ah,000h,000h ; movups	xmm0, xmmword ptr [eax + 0xa40]
 db 00Fh,059h,080h,060h,008h,000h,000h ; mulps	xmm0, xmmword ptr [eax + 0x860]
 db 00Fh,05Fh,080h,060h,001h,000h,000h ; maxps	xmm0, xmmword ptr [eax + 0x160]
 db 00Fh,05Dh,080h,060h,008h,000h,000h ; minps	xmm0, xmmword ptr [eax + 0x860]
 db 066h,00Fh,05Bh,0C0h ; cvtps2dq	xmm0, xmm0
 db 066h,00Fh,06Bh,0C0h ; packssdw	xmm0, xmm0
 db 066h,00Fh,067h,0C1h ; packuswb	xmm0, xmm1
 db 00Fh,028h,0D1h ; movaps	xmm2, xmm1
 db 066h,00Fh,060h,0D0h ; punpcklbw	xmm2, xmm0      # xmm2 = xmm2[0],xmm0[0],xmm2[1],xmm0[1],xmm2[2],xmm0[2],xmm2[3],xmm0[3],xmm2[4],xmm0[4],xmm2[5],xmm0[5],xmm2[6],xmm0[6],xmm2[7],xmm0[7]
 db 00Fh,028h,0D9h ; movaps	xmm3, xmm1
 db 066h,00Fh,060h,0DAh ; punpcklbw	xmm3, xmm2      # xmm3 = xmm3[0],xmm2[0],xmm3[1],xmm2[1],xmm3[2],xmm2[2],xmm3[3],xmm2[3],xmm3[4],xmm2[4],xmm3[5],xmm2[5],xmm3[6],xmm2[6],xmm3[7],xmm2[7]
 db 00Fh,011h,098h,050h,008h,000h,000h ; movups	xmmword ptr [eax + 0x850], xmm3
 db 0EBh,070h ; jmp	0x651 <L05fc>
 db 085h,0F6h ; test	esi, esi
 db 075h,00Bh ; jne	0x5f0 <F1c>
 db 066h,00Fh,076h,0DBh ; pcmpeqd	xmm3, xmm3
 db 066h,00Fh,072h,0F3h,018h ; pslld	xmm3, 0x18
 db 0EBh,039h ; jmp	0x629 <F1d>
 db 00Fh,057h,0C9h ; xorps	xmm1, xmm1
 db 00Fh,010h,080h,040h,00Ah,000h,000h ; movups	xmm0, xmmword ptr [eax + 0xa40]
 db 00Fh,059h,080h,060h,008h,000h,000h ; mulps	xmm0, xmmword ptr [eax + 0x860]
 db 00Fh,05Fh,080h,060h,001h,000h,000h ; maxps	xmm0, xmmword ptr [eax + 0x160]
 db 00Fh,05Dh,080h,060h,008h,000h,000h ; minps	xmm0, xmmword ptr [eax + 0x860]
 db 066h,00Fh,05Bh,0C0h ; cvtps2dq	xmm0, xmm0
 db 066h,00Fh,06Bh,0C0h ; packssdw	xmm0, xmm0
 db 066h,00Fh,067h,0C1h ; packuswb	xmm0, xmm1
 db 00Fh,028h,0D1h ; movaps	xmm2, xmm1
 db 066h,00Fh,060h,0D0h ; punpcklbw	xmm2, xmm0      # xmm2 = xmm2[0],xmm0[0],xmm2[1],xmm0[1],xmm2[2],xmm0[2],xmm2[3],xmm0[3],xmm2[4],xmm0[4],xmm2[5],xmm0[5],xmm2[6],xmm0[6],xmm2[7],xmm0[7]
 db 00Fh,028h,0D9h ; movaps	xmm3, xmm1
 db 066h,00Fh,060h,0DAh ; punpcklbw	xmm3, xmm2      # xmm3 = xmm3[0],xmm2[0],xmm3[1],xmm2[1],xmm3[2],xmm2[2],xmm3[3],xmm2[3],xmm3[4],xmm2[4],xmm3[5],xmm2[5],xmm3[6],xmm2[6],xmm3[7],xmm2[7]
 db 00Fh,010h,080h,020h,008h,000h,000h ; movups	xmm0, xmmword ptr [eax + 0x820]
 db 00Fh,011h,080h,040h,008h,000h,000h ; movups	xmmword ptr [eax + 0x840], xmm0
 db 00Fh,010h,080h,030h,008h,000h,000h ; movups	xmm0, xmmword ptr [eax + 0x830]
 db 066h,00Fh,0DBh,080h,060h,009h,000h,000h ; pand	xmm0, xmmword ptr [eax + 0x960]
 db 066h,00Fh,0EBh,0C3h ; por	xmm0, xmm3
 db 00Fh,011h,080h,050h,008h,000h,000h ; movups	xmmword ptr [eax + 0x850], xmm0
 db 05Eh ; pop	esi
 db 0C3h ; ret
_tnk_light endp
 db 0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh
 db 0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh
 db 0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh
public _tnk_light_k
_tnk_light_k proc near
 db 056h ; push	esi
 db 08Bh,044h,024h,008h ; mov	eax, dword ptr [esp + 0x8]
 db 00Fh,010h,0A0h,070h,008h,000h,000h ; movups	xmm4, xmmword ptr [eax + 0x870]
 db 08Bh,0B0h,098h,007h,000h,000h ; mov	esi, dword ptr [eax + 0x798]
 db 085h,0F6h ; test	esi, esi
 db 00Fh,084h,06Dh,002h,000h,000h ; je	0x287 <S243end>
 db 083h,0B8h,0B8h,007h,000h,000h,000h ; cmp	dword ptr [eax + 0x7b8], 0x0
 db 074h,016h ; je	0x39 <L003c>
 db 00Fh,010h,080h,0E0h,007h,000h,000h ; movups	xmm0, xmmword ptr [eax + 0x7e0]
 db 00Fh,010h,088h,040h,009h,000h,000h ; movups	xmm1, xmmword ptr [eax + 0x940]
 db 00Fh,055h,0C8h ; andnps	xmm1, xmm0
 db 0E9h,025h,001h,000h,000h ; jmp	0x15e <L0161>
 db 083h,0B8h,0E4h,023h,000h,000h,000h ; cmp	dword ptr [eax + 0x23e4], 0x0
 db 074h,027h ; je	0x69 <L006c>
 db 00Fh,010h,080h,0D0h,023h,000h,000h ; movups	xmm0, xmmword ptr [eax + 0x23d0]
 db 083h,0B8h,09Ch,007h,000h,000h,000h ; cmp	dword ptr [eax + 0x79c], 0x0
 db 00Fh,084h,0FEh,000h,000h,000h ; je	0x154 <L0157>
 db 00Fh,010h,098h,0B0h,023h,000h,000h ; movups	xmm3, xmmword ptr [eax + 0x23b0]
 db 00Fh,010h,088h,0C0h,023h,000h,000h ; movups	xmm1, xmmword ptr [eax + 0x23c0]
 db 0E9h,0D7h,000h,000h,000h ; jmp	0x140 <L0143>
 db 00Fh,010h,0A8h,0C0h,007h,000h,000h ; movups	xmm5, xmmword ptr [eax + 0x7c0]
 db 00Fh,010h,0B0h,0D0h,007h,000h,000h ; movups	xmm6, xmmword ptr [eax + 0x7d0]
 db 00Fh,010h,0B8h,0E0h,007h,000h,000h ; movups	xmm7, xmmword ptr [eax + 0x7e0]
 db 00Fh,010h,080h,0A0h,001h,000h,000h ; movups	xmm0, xmmword ptr [eax + 0x1a0]
 db 00Fh,059h,0C5h ; mulps	xmm0, xmm5
 db 00Fh,010h,088h,0E0h,001h,000h,000h ; movups	xmm1, xmmword ptr [eax + 0x1e0]
 db 00Fh,059h,0CEh ; mulps	xmm1, xmm6
 db 00Fh,058h,0C1h ; addps	xmm0, xmm1
 db 00Fh,010h,088h,020h,002h,000h,000h ; movups	xmm1, xmmword ptr [eax + 0x220]
 db 00Fh,059h,0CFh ; mulps	xmm1, xmm7
 db 00Fh,058h,0C1h ; addps	xmm0, xmm1
 db 00Fh,010h,088h,060h,002h,000h,000h ; movups	xmm1, xmmword ptr [eax + 0x260]
 db 00Fh,058h,0C1h ; addps	xmm0, xmm1
 db 083h,0B8h,09Ch,007h,000h,000h,000h ; cmp	dword ptr [eax + 0x79c], 0x0
 db 00Fh,084h,09Bh,000h,000h,000h ; je	0x154 <L0157>
 db 00Fh,011h,080h,0D0h,023h,000h,000h ; movups	xmmword ptr [eax + 0x23d0], xmm0
 db 00Fh,028h,0E0h ; movaps	xmm4, xmm0
 db 00Fh,010h,080h,080h,001h,000h,000h ; movups	xmm0, xmmword ptr [eax + 0x180]
 db 00Fh,059h,0C5h ; mulps	xmm0, xmm5
 db 00Fh,010h,088h,0C0h,001h,000h,000h ; movups	xmm1, xmmword ptr [eax + 0x1c0]
 db 00Fh,059h,0CEh ; mulps	xmm1, xmm6
 db 00Fh,058h,0C1h ; addps	xmm0, xmm1
 db 00Fh,010h,088h,000h,002h,000h,000h ; movups	xmm1, xmmword ptr [eax + 0x200]
 db 00Fh,059h,0CFh ; mulps	xmm1, xmm7
 db 00Fh,058h,0C1h ; addps	xmm0, xmm1
 db 00Fh,010h,088h,040h,002h,000h,000h ; movups	xmm1, xmmword ptr [eax + 0x240]
 db 00Fh,058h,0C1h ; addps	xmm0, xmm1
 db 00Fh,011h,080h,0B0h,023h,000h,000h ; movups	xmmword ptr [eax + 0x23b0], xmm0
 db 00Fh,028h,0D8h ; movaps	xmm3, xmm0
 db 00Fh,010h,080h,090h,001h,000h,000h ; movups	xmm0, xmmword ptr [eax + 0x190]
 db 00Fh,059h,0C5h ; mulps	xmm0, xmm5
 db 00Fh,010h,088h,0D0h,001h,000h,000h ; movups	xmm1, xmmword ptr [eax + 0x1d0]
 db 00Fh,059h,0CEh ; mulps	xmm1, xmm6
 db 00Fh,058h,0C1h ; addps	xmm0, xmm1
 db 00Fh,010h,088h,010h,002h,000h,000h ; movups	xmm1, xmmword ptr [eax + 0x210]
 db 00Fh,059h,0CFh ; mulps	xmm1, xmm7
 db 00Fh,058h,0C1h ; addps	xmm0, xmm1
 db 00Fh,010h,088h,050h,002h,000h,000h ; movups	xmm1, xmmword ptr [eax + 0x250]
 db 00Fh,058h,0C1h ; addps	xmm0, xmm1
 db 00Fh,011h,080h,0C0h,023h,000h,000h ; movups	xmmword ptr [eax + 0x23c0], xmm0
 db 00Fh,028h,0C8h ; movaps	xmm1, xmm0
 db 00Fh,028h,0C4h ; movaps	xmm0, xmm4
 db 0C7h,080h,0E4h,023h,000h,000h,001h,000h,000h,000h ; mov	dword ptr [eax + 0x23e4], 0x1
 db 00Fh,059h,0DBh ; mulps	xmm3, xmm3
 db 00Fh,059h,0C9h ; mulps	xmm1, xmm1
 db 00Fh,059h,0C0h ; mulps	xmm0, xmm0
 db 00Fh,058h,0D9h ; addps	xmm3, xmm1
 db 00Fh,058h,0D8h ; addps	xmm3, xmm0
 db 00Fh,051h,0CBh ; sqrtps	xmm1, xmm3
 db 0EBh,00Ah ; jmp	0x15e <L0161>
 db 00Fh,010h,088h,040h,009h,000h,000h ; movups	xmm1, xmmword ptr [eax + 0x940]
 db 00Fh,055h,0C8h ; andnps	xmm1, xmm0
 db 083h,0FEh,003h ; cmp	esi, 0x3
 db 075h,016h ; jne	0x179 <L017c>
 db 00Fh,010h,0A0h,060h,007h,000h,000h ; movups	xmm4, xmmword ptr [eax + 0x760]
 db 00Fh,05Ch,0E1h ; subps	xmm4, xmm1
 db 00Fh,05Eh,0A0h,070h,007h,000h,000h ; divps	xmm4, xmmword ptr [eax + 0x770]
 db 0E9h,00Eh,001h,000h,000h ; jmp	0x287 <S243end>
 db 00Fh,010h,080h,050h,007h,000h,000h ; movups	xmm0, xmmword ptr [eax + 0x750]
 db 00Fh,059h,0C1h ; mulps	xmm0, xmm1
 db 083h,0FEh,001h ; cmp	esi, 0x1
 db 074h,003h ; je	0x18b <L018e>
 db 00Fh,059h,0C0h ; mulps	xmm0, xmm0
 db 00Fh,057h,0D2h ; xorps	xmm2, xmm2
 db 00Fh,05Ch,0D0h ; subps	xmm2, xmm0
 db 00Fh,028h,0DAh ; movaps	xmm3, xmm2
 db 00Fh,010h,080h,020h,009h,000h,000h ; movups	xmm0, xmmword ptr [eax + 0x920]
 db 00Fh,0C2h,0C2h,001h ; cmpltps	xmm0, xmm2
 db 00Fh,057h,0E4h ; xorps	xmm4, xmm4
 db 00Fh,028h,0CAh ; movaps	xmm1, xmm2
 db 00Fh,0C2h,0CCh,001h ; cmpltps	xmm1, xmm4
 db 051h ; push	ecx
 db 00Fh,050h,0C8h ; movmskps	ecx, xmm0
 db 00Fh,057h,0FFh ; xorps	xmm7, xmm7
 db 00Fh,0C2h,0FBh,002h ; cmpleps	xmm7, xmm3
 db 085h,0C9h ; test	ecx, ecx
 db 074h,00Eh ; je	0x1c6 <S243z>
 db 00Fh,050h,0CFh ; movmskps	ecx, xmm7
 db 083h,0F9h,00Fh ; cmp	ecx, 0xf
 db 074h,015h ; je	0x1d5 <S243o>
 db 059h ; pop	ecx
 db 00Fh,057h,0E4h ; xorps	xmm4, xmm4
 db 0EBh,022h ; jmp	0x1e8 <S243go>
 db 059h ; pop	ecx
 db 00Fh,057h,0C0h ; xorps	xmm0, xmm0
 db 00Fh,057h,0E4h ; xorps	xmm4, xmm4
 db 00Fh,057h,0EDh ; xorps	xmm5, xmm5
 db 0E9h,0B2h,000h,000h,000h ; jmp	0x287 <S243end>
 db 059h ; pop	ecx
 db 00Fh,057h,0C0h ; xorps	xmm0, xmm0
 db 00Fh,010h,0A0h,070h,008h,000h,000h ; movups	xmm4, xmmword ptr [eax + 0x870]
 db 00Fh,028h,0ECh ; movaps	xmm5, xmm4
 db 0E9h,09Fh,000h,000h,000h ; jmp	0x287 <S243end>
 db 00Fh,05Fh,090h,020h,009h,000h,000h ; maxps	xmm2, xmmword ptr [eax + 0x920]
 db 00Fh,05Dh,0D4h ; minps	xmm2, xmm4
 db 00Fh,059h,090h,090h,008h,000h,000h ; mulps	xmm2, xmmword ptr [eax + 0x890]
 db 0F3h,00Fh,05Bh,0E2h ; cvttps2dq	xmm4, xmm2
 db 00Fh,05Bh,0ECh ; cvtdq2ps	xmm5, xmm4
 db 00Fh,028h,0F2h ; movaps	xmm6, xmm2
 db 00Fh,0C2h,0F5h,001h ; cmpltps	xmm6, xmm5
 db 066h,00Fh,0FEh,0E6h ; paddd	xmm4, xmm6
 db 00Fh,05Bh,0ECh ; cvtdq2ps	xmm5, xmm4
 db 00Fh,028h,0F2h ; movaps	xmm6, xmm2
 db 00Fh,05Ch,0F5h ; subps	xmm6, xmm5
 db 00Fh,010h,0A8h,000h,009h,000h,000h ; movups	xmm5, xmmword ptr [eax + 0x900]
 db 00Fh,059h,0EEh ; mulps	xmm5, xmm6
 db 00Fh,058h,0A8h,0F0h,008h,000h,000h ; addps	xmm5, xmmword ptr [eax + 0x8f0]
 db 00Fh,059h,0EEh ; mulps	xmm5, xmm6
 db 00Fh,058h,0A8h,0E0h,008h,000h,000h ; addps	xmm5, xmmword ptr [eax + 0x8e0]
 db 00Fh,059h,0EEh ; mulps	xmm5, xmm6
 db 00Fh,058h,0A8h,0D0h,008h,000h,000h ; addps	xmm5, xmmword ptr [eax + 0x8d0]
 db 00Fh,059h,0EEh ; mulps	xmm5, xmm6
 db 00Fh,058h,0A8h,0C0h,008h,000h,000h ; addps	xmm5, xmmword ptr [eax + 0x8c0]
 db 00Fh,059h,0EEh ; mulps	xmm5, xmm6
 db 00Fh,058h,0A8h,0B0h,008h,000h,000h ; addps	xmm5, xmmword ptr [eax + 0x8b0]
 db 00Fh,059h,0EEh ; mulps	xmm5, xmm6
 db 00Fh,058h,0A8h,0A0h,008h,000h,000h ; addps	xmm5, xmmword ptr [eax + 0x8a0]
 db 066h,00Fh,0FEh,0A0h,050h,009h,000h,000h ; paddd	xmm4, xmmword ptr [eax + 0x950]
 db 066h,00Fh,072h,0F4h,017h ; pslld	xmm4, 0x17
 db 00Fh,059h,0ECh ; mulps	xmm5, xmm4
 db 00Fh,054h,0E8h ; andps	xmm5, xmm0
 db 00Fh,054h,0E9h ; andps	xmm5, xmm1
 db 00Fh,010h,0A0h,070h,008h,000h,000h ; movups	xmm4, xmmword ptr [eax + 0x870]
 db 00Fh,057h,0C0h ; xorps	xmm0, xmm0
 db 00Fh,028h,0F8h ; movaps	xmm7, xmm0
 db 00Fh,0C2h,0FBh,002h ; cmpleps	xmm7, xmm3
 db 00Fh,054h,0E7h ; andps	xmm4, xmm7
 db 00Fh,056h,0ECh ; orps	xmm5, xmm4
 db 00Fh,028h,0E5h ; movaps	xmm4, xmm5
 db 00Fh,011h,0A0h,040h,00Ah,000h,000h ; movups	xmmword ptr [eax + 0xa40], xmm4
 db 083h,0B8h,094h,007h,000h,000h,000h ; cmp	dword ptr [eax + 0x794], 0x0
 db 00Fh,084h,045h,003h,000h,000h ; je	0x5e0 <L059a>
 db 083h,0B8h,0B4h,007h,000h,000h,000h ; cmp	dword ptr [eax + 0x7b4], 0x0
 db 00Fh,085h,0E7h,002h,000h,000h ; jne	0x58f <L0558>
 db 083h,0B8h,0A4h,007h,000h,000h,000h ; cmp	dword ptr [eax + 0x7a4], 0x0
 db 00Fh,084h,024h,002h,000h,000h ; je	0x4d9 <L04a2>
 db 083h,0B8h,0E0h,023h,000h,000h,000h ; cmp	dword ptr [eax + 0x23e0], 0x0
 db 074h,01Ah ; je	0x2d8 <L02a1>
 db 00Fh,010h,088h,080h,023h,000h,000h ; movups	xmm1, xmmword ptr [eax + 0x2380]
 db 00Fh,010h,090h,090h,023h,000h,000h ; movups	xmm2, xmmword ptr [eax + 0x2390]
 db 00Fh,010h,098h,0A0h,023h,000h,000h ; movups	xmm3, xmmword ptr [eax + 0x23a0]
 db 0E9h,083h,001h,000h,000h ; jmp	0x45b <L0424>
 db 00Fh,010h,080h,0F0h,007h,000h,000h ; movups	xmm0, xmmword ptr [eax + 0x7f0]
 db 00Fh,010h,088h,000h,008h,000h,000h ; movups	xmm1, xmmword ptr [eax + 0x800]
 db 00Fh,010h,090h,010h,008h,000h,000h ; movups	xmm2, xmmword ptr [eax + 0x810]
 db 00Fh,010h,098h,080h,002h,000h,000h ; movups	xmm3, xmmword ptr [eax + 0x280]
 db 00Fh,010h,0A0h,090h,002h,000h,000h ; movups	xmm4, xmmword ptr [eax + 0x290]
 db 00Fh,059h,0D8h ; mulps	xmm3, xmm0
 db 00Fh,059h,0E0h ; mulps	xmm4, xmm0
 db 00Fh,010h,0A8h,0B0h,002h,000h,000h ; movups	xmm5, xmmword ptr [eax + 0x2b0]
 db 00Fh,010h,0B0h,0C0h,002h,000h,000h ; movups	xmm6, xmmword ptr [eax + 0x2c0]
 db 00Fh,059h,0E9h ; mulps	xmm5, xmm1
 db 00Fh,059h,0F1h ; mulps	xmm6, xmm1
 db 00Fh,058h,0DDh ; addps	xmm3, xmm5
 db 00Fh,058h,0E6h ; addps	xmm4, xmm6
 db 00Fh,010h,0A8h,0E0h,002h,000h,000h ; movups	xmm5, xmmword ptr [eax + 0x2e0]
 db 00Fh,010h,0B0h,0F0h,002h,000h,000h ; movups	xmm6, xmmword ptr [eax + 0x2f0]
 db 00Fh,059h,0EAh ; mulps	xmm5, xmm2
 db 00Fh,059h,0F2h ; mulps	xmm6, xmm2
 db 00Fh,058h,0DDh ; addps	xmm3, xmm5
 db 00Fh,058h,0E6h ; addps	xmm4, xmm6
 db 00Fh,010h,0A8h,0A0h,002h,000h,000h ; movups	xmm5, xmmword ptr [eax + 0x2a0]
 db 00Fh,059h,0E8h ; mulps	xmm5, xmm0
 db 00Fh,010h,0B0h,0D0h,002h,000h,000h ; movups	xmm6, xmmword ptr [eax + 0x2d0]
 db 00Fh,059h,0F1h ; mulps	xmm6, xmm1
 db 00Fh,058h,0EEh ; addps	xmm5, xmm6
 db 00Fh,010h,0B0h,000h,003h,000h,000h ; movups	xmm6, xmmword ptr [eax + 0x300]
 db 00Fh,059h,0F2h ; mulps	xmm6, xmm2
 db 00Fh,058h,0EEh ; addps	xmm5, xmm6
 db 00Fh,028h,0CBh ; movaps	xmm1, xmm3
 db 00Fh,028h,0D4h ; movaps	xmm2, xmm4
 db 00Fh,028h,0DDh ; movaps	xmm3, xmm5
 db 083h,0B8h,0A0h,007h,000h,000h,000h ; cmp	dword ptr [eax + 0x7a0], 0x0
 db 00Fh,084h,0CDh,000h,000h,000h ; je	0x43c <L0405>
 db 00Fh,028h,0C1h ; movaps	xmm0, xmm1
 db 00Fh,059h,0C1h ; mulps	xmm0, xmm1
 db 00Fh,028h,0E2h ; movaps	xmm4, xmm2
 db 00Fh,059h,0E2h ; mulps	xmm4, xmm2
 db 00Fh,058h,0C4h ; addps	xmm0, xmm4
 db 00Fh,028h,0E3h ; movaps	xmm4, xmm3
 db 00Fh,059h,0E3h ; mulps	xmm4, xmm3
 db 00Fh,058h,0C4h ; addps	xmm0, xmm4
 db 00Fh,028h,0E8h ; movaps	xmm5, xmm0
 db 00Fh,0C2h,0A8h,070h,029h,000h,000h,001h ; cmpltps	xmm5, xmmword ptr [eax + 0x2970]
 db 00Fh,010h,0B0h,080h,029h,000h,000h ; movups	xmm6, xmmword ptr [eax + 0x2980]
 db 00Fh,0C2h,0F0h,001h ; cmpltps	xmm6, xmm0
 db 00Fh,028h,0FDh ; movaps	xmm7, xmm5
 db 00Fh,056h,0FEh ; orps	xmm7, xmm6
 db 00Fh,050h,0CFh ; movmskps	ecx, xmm7
 db 085h,0C9h ; test	ecx, ecx
 db 074h,03Ch ; je	0x3e6 <L03af>
 db 00Fh,054h,0A8h,090h,029h,000h,000h ; andps	xmm5, xmmword ptr [eax + 0x2990]
 db 00Fh,054h,0B0h,0A0h,029h,000h,000h ; andps	xmm6, xmmword ptr [eax + 0x29a0]
 db 00Fh,056h,0EEh ; orps	xmm5, xmm6
 db 00Fh,055h,0B8h,070h,008h,000h,000h ; andnps	xmm7, xmmword ptr [eax + 0x870]
 db 00Fh,056h,0EFh ; orps	xmm5, xmm7
 db 00Fh,059h,0CDh ; mulps	xmm1, xmm5
 db 00Fh,059h,0D5h ; mulps	xmm2, xmm5
 db 00Fh,059h,0DDh ; mulps	xmm3, xmm5
 db 00Fh,028h,0C1h ; movaps	xmm0, xmm1
 db 00Fh,059h,0C1h ; mulps	xmm0, xmm1
 db 00Fh,028h,0E2h ; movaps	xmm4, xmm2
 db 00Fh,059h,0E2h ; mulps	xmm4, xmm2
 db 00Fh,058h,0C4h ; addps	xmm0, xmm4
 db 00Fh,028h,0E3h ; movaps	xmm4, xmm3
 db 00Fh,059h,0E3h ; mulps	xmm4, xmm3
 db 00Fh,058h,0C4h ; addps	xmm0, xmm4
 db 00Fh,051h,0C0h ; sqrtps	xmm0, xmm0
 db 00Fh,057h,0F6h ; xorps	xmm6, xmm6
 db 00Fh,0C2h,0F0h,001h ; cmpltps	xmm6, xmm0
 db 00Fh,010h,0B8h,070h,008h,000h,000h ; movups	xmm7, xmmword ptr [eax + 0x870]
 db 00Fh,05Eh,0F8h ; divps	xmm7, xmm0
 db 00Fh,054h,0FEh ; andps	xmm7, xmm6
 db 00Fh,028h,0C1h ; movaps	xmm0, xmm1
 db 00Fh,059h,0C7h ; mulps	xmm0, xmm7
 db 00Fh,054h,0C6h ; andps	xmm0, xmm6
 db 00Fh,028h,0E6h ; movaps	xmm4, xmm6
 db 00Fh,055h,0E1h ; andnps	xmm4, xmm1
 db 00Fh,056h,0C4h ; orps	xmm0, xmm4
 db 00Fh,028h,0E2h ; movaps	xmm4, xmm2
 db 00Fh,059h,0E7h ; mulps	xmm4, xmm7
 db 00Fh,054h,0E6h ; andps	xmm4, xmm6
 db 00Fh,028h,0EEh ; movaps	xmm5, xmm6
 db 00Fh,055h,0EAh ; andnps	xmm5, xmm2
 db 00Fh,056h,0E5h ; orps	xmm4, xmm5
 db 00Fh,028h,0EBh ; movaps	xmm5, xmm3
 db 00Fh,059h,0EFh ; mulps	xmm5, xmm7
 db 00Fh,054h,0EEh ; andps	xmm5, xmm6
 db 00Fh,028h,0FEh ; movaps	xmm7, xmm6
 db 00Fh,055h,0FBh ; andnps	xmm7, xmm3
 db 00Fh,056h,0EFh ; orps	xmm5, xmm7
 db 00Fh,028h,0C8h ; movaps	xmm1, xmm0
 db 00Fh,028h,0D4h ; movaps	xmm2, xmm4
 db 00Fh,028h,0DDh ; movaps	xmm3, xmm5
 db 00Fh,011h,088h,080h,023h,000h,000h ; movups	xmmword ptr [eax + 0x2380], xmm1
 db 00Fh,011h,090h,090h,023h,000h,000h ; movups	xmmword ptr [eax + 0x2390], xmm2
 db 00Fh,011h,098h,0A0h,023h,000h,000h ; movups	xmmword ptr [eax + 0x23a0], xmm3
 db 0C7h,080h,0E0h,023h,000h,000h,001h,000h,000h,000h ; mov	dword ptr [eax + 0x23e0], 0x1
 db 00Fh,010h,0A8h,010h,007h,000h,000h ; movups	xmm5, xmmword ptr [eax + 0x710]
 db 00Fh,010h,0B0h,020h,007h,000h,000h ; movups	xmm6, xmmword ptr [eax + 0x720]
 db 00Fh,010h,0B8h,030h,007h,000h,000h ; movups	xmm7, xmmword ptr [eax + 0x730]
 db 08Bh,088h,090h,007h,000h,000h ; mov	ecx, dword ptr [eax + 0x790]
 db 085h,0C9h ; test	ecx, ecx
 db 074h,074h ; je	0x4ee <L04b7>
 db 089h,0C2h ; mov	edx, eax
 db 00Fh,028h,0C1h ; movaps	xmm0, xmm1
 db 00Fh,059h,082h,010h,003h,000h,000h ; mulps	xmm0, xmmword ptr [edx + 0x310]
 db 00Fh,028h,0E2h ; movaps	xmm4, xmm2
 db 00Fh,059h,0A2h,020h,003h,000h,000h ; mulps	xmm4, xmmword ptr [edx + 0x320]
 db 00Fh,058h,0C4h ; addps	xmm0, xmm4
 db 00Fh,028h,0E3h ; movaps	xmm4, xmm3
 db 00Fh,059h,0A2h,030h,003h,000h,000h ; mulps	xmm4, xmmword ptr [edx + 0x330]
 db 00Fh,058h,0C4h ; addps	xmm0, xmm4
 db 00Fh,057h,0E4h ; xorps	xmm4, xmm4
 db 00Fh,0C2h,0E0h,001h ; cmpltps	xmm4, xmm0
 db 00Fh,054h,0C4h ; andps	xmm0, xmm4
 db 00Fh,028h,0E0h ; movaps	xmm4, xmm0
 db 00Fh,059h,0A2h,010h,005h,000h,000h ; mulps	xmm4, xmmword ptr [edx + 0x510]
 db 00Fh,058h,0ECh ; addps	xmm5, xmm4
 db 00Fh,028h,0E0h ; movaps	xmm4, xmm0
 db 00Fh,059h,0A2h,020h,005h,000h,000h ; mulps	xmm4, xmmword ptr [edx + 0x520]
 db 00Fh,058h,0F4h ; addps	xmm6, xmm4
 db 00Fh,028h,0E0h ; movaps	xmm4, xmm0
 db 00Fh,059h,0A2h,030h,005h,000h,000h ; mulps	xmm4, xmmword ptr [edx + 0x530]
 db 00Fh,058h,0FCh ; addps	xmm7, xmm4
 db 083h,0C2h,040h ; add	edx, 0x40
 db 049h ; dec	ecx
 db 075h,0A5h ; jne	0x47c <L0445>
 db 0EBh,015h ; jmp	0x4ee <L04b7>
 db 00Fh,010h,0A8h,010h,007h,000h,000h ; movups	xmm5, xmmword ptr [eax + 0x710]
 db 00Fh,010h,0B0h,020h,007h,000h,000h ; movups	xmm6, xmmword ptr [eax + 0x720]
 db 00Fh,010h,0B8h,030h,007h,000h,000h ; movups	xmm7, xmmword ptr [eax + 0x730]
 db 00Fh,057h,0C9h ; xorps	xmm1, xmm1
 db 00Fh,010h,080h,040h,007h,000h,000h ; movups	xmm0, xmmword ptr [eax + 0x740]
 db 00Fh,059h,0A8h,060h,008h,000h,000h ; mulps	xmm5, xmmword ptr [eax + 0x860]
 db 00Fh,05Fh,0A8h,060h,001h,000h,000h ; maxps	xmm5, xmmword ptr [eax + 0x160]
 db 00Fh,05Dh,0A8h,060h,008h,000h,000h ; minps	xmm5, xmmword ptr [eax + 0x860]
 db 00Fh,059h,0B0h,060h,008h,000h,000h ; mulps	xmm6, xmmword ptr [eax + 0x860]
 db 00Fh,05Fh,0B0h,060h,001h,000h,000h ; maxps	xmm6, xmmword ptr [eax + 0x160]
 db 00Fh,05Dh,0B0h,060h,008h,000h,000h ; minps	xmm6, xmmword ptr [eax + 0x860]
 db 00Fh,059h,0B8h,060h,008h,000h,000h ; mulps	xmm7, xmmword ptr [eax + 0x860]
 db 00Fh,05Fh,0B8h,060h,001h,000h,000h ; maxps	xmm7, xmmword ptr [eax + 0x160]
 db 00Fh,05Dh,0B8h,060h,008h,000h,000h ; minps	xmm7, xmmword ptr [eax + 0x860]
 db 00Fh,059h,080h,060h,008h,000h,000h ; mulps	xmm0, xmmword ptr [eax + 0x860]
 db 00Fh,05Fh,080h,060h,001h,000h,000h ; maxps	xmm0, xmmword ptr [eax + 0x160]
 db 00Fh,05Dh,080h,060h,008h,000h,000h ; minps	xmm0, xmmword ptr [eax + 0x860]
 db 066h,00Fh,05Bh,0EDh ; cvtps2dq	xmm5, xmm5
 db 066h,00Fh,05Bh,0F6h ; cvtps2dq	xmm6, xmm6
 db 066h,00Fh,05Bh,0FFh ; cvtps2dq	xmm7, xmm7
 db 066h,00Fh,05Bh,0C0h ; cvtps2dq	xmm0, xmm0
 db 066h,00Fh,06Bh,0EDh ; packssdw	xmm5, xmm5
 db 066h,00Fh,06Bh,0F6h ; packssdw	xmm6, xmm6
 db 066h,00Fh,06Bh,0FFh ; packssdw	xmm7, xmm7
 db 066h,00Fh,06Bh,0C0h ; packssdw	xmm0, xmm0
 db 066h,00Fh,067h,0E9h ; packuswb	xmm5, xmm1
 db 066h,00Fh,067h,0F1h ; packuswb	xmm6, xmm1
 db 066h,00Fh,067h,0F9h ; packuswb	xmm7, xmm1
 db 066h,00Fh,067h,0C1h ; packuswb	xmm0, xmm1
 db 066h,00Fh,060h,0EFh ; punpcklbw	xmm5, xmm7      # xmm5 = xmm5[0],xmm7[0],xmm5[1],xmm7[1],xmm5[2],xmm7[2],xmm5[3],xmm7[3],xmm5[4],xmm7[4],xmm5[5],xmm7[5],xmm5[6],xmm7[6],xmm5[7],xmm7[7]
 db 066h,00Fh,060h,0F0h ; punpcklbw	xmm6, xmm0      # xmm6 = xmm6[0],xmm0[0],xmm6[1],xmm0[1],xmm6[2],xmm0[2],xmm6[3],xmm0[3],xmm6[4],xmm0[4],xmm6[5],xmm0[5],xmm6[6],xmm0[6],xmm6[7],xmm0[7]
 db 066h,00Fh,060h,0EEh ; punpcklbw	xmm5, xmm6      # xmm5 = xmm5[0],xmm6[0],xmm5[1],xmm6[1],xmm5[2],xmm6[2],xmm5[3],xmm6[3],xmm5[4],xmm6[4],xmm5[5],xmm6[5],xmm5[6],xmm6[6],xmm5[7],xmm6[7]
 db 00Fh,011h,0A8h,040h,008h,000h,000h ; movups	xmmword ptr [eax + 0x840], xmm5
 db 085h,0F6h ; test	esi, esi
 db 075h,00Bh ; jne	0x59e <F0c>
 db 066h,00Fh,076h,0DBh ; pcmpeqd	xmm3, xmm3
 db 066h,00Fh,072h,0F3h,018h ; pslld	xmm3, 0x18
 db 0EBh,039h ; jmp	0x5d7 <F0d>
 db 00Fh,057h,0C9h ; xorps	xmm1, xmm1
 db 00Fh,010h,080h,040h,00Ah,000h,000h ; movups	xmm0, xmmword ptr [eax + 0xa40]
 db 00Fh,059h,080h,060h,008h,000h,000h ; mulps	xmm0, xmmword ptr [eax + 0x860]
 db 00Fh,05Fh,080h,060h,001h,000h,000h ; maxps	xmm0, xmmword ptr [eax + 0x160]
 db 00Fh,05Dh,080h,060h,008h,000h,000h ; minps	xmm0, xmmword ptr [eax + 0x860]
 db 066h,00Fh,05Bh,0C0h ; cvtps2dq	xmm0, xmm0
 db 066h,00Fh,06Bh,0C0h ; packssdw	xmm0, xmm0
 db 066h,00Fh,067h,0C1h ; packuswb	xmm0, xmm1
 db 00Fh,028h,0D1h ; movaps	xmm2, xmm1
 db 066h,00Fh,060h,0D0h ; punpcklbw	xmm2, xmm0      # xmm2 = xmm2[0],xmm0[0],xmm2[1],xmm0[1],xmm2[2],xmm0[2],xmm2[3],xmm0[3],xmm2[4],xmm0[4],xmm2[5],xmm0[5],xmm2[6],xmm0[6],xmm2[7],xmm0[7]
 db 00Fh,028h,0D9h ; movaps	xmm3, xmm1
 db 066h,00Fh,060h,0DAh ; punpcklbw	xmm3, xmm2      # xmm3 = xmm3[0],xmm2[0],xmm3[1],xmm2[1],xmm3[2],xmm2[2],xmm3[3],xmm2[3],xmm3[4],xmm2[4],xmm3[5],xmm2[5],xmm3[6],xmm2[6],xmm3[7],xmm2[7]
 db 00Fh,011h,098h,050h,008h,000h,000h ; movups	xmmword ptr [eax + 0x850], xmm3
 db 0EBh,070h ; jmp	0x650 <L05fb>
 db 085h,0F6h ; test	esi, esi
 db 075h,00Bh ; jne	0x5ef <F1c>
 db 066h,00Fh,076h,0DBh ; pcmpeqd	xmm3, xmm3
 db 066h,00Fh,072h,0F3h,018h ; pslld	xmm3, 0x18
 db 0EBh,039h ; jmp	0x628 <F1d>
 db 00Fh,057h,0C9h ; xorps	xmm1, xmm1
 db 00Fh,010h,080h,040h,00Ah,000h,000h ; movups	xmm0, xmmword ptr [eax + 0xa40]
 db 00Fh,059h,080h,060h,008h,000h,000h ; mulps	xmm0, xmmword ptr [eax + 0x860]
 db 00Fh,05Fh,080h,060h,001h,000h,000h ; maxps	xmm0, xmmword ptr [eax + 0x160]
 db 00Fh,05Dh,080h,060h,008h,000h,000h ; minps	xmm0, xmmword ptr [eax + 0x860]
 db 066h,00Fh,05Bh,0C0h ; cvtps2dq	xmm0, xmm0
 db 066h,00Fh,06Bh,0C0h ; packssdw	xmm0, xmm0
 db 066h,00Fh,067h,0C1h ; packuswb	xmm0, xmm1
 db 00Fh,028h,0D1h ; movaps	xmm2, xmm1
 db 066h,00Fh,060h,0D0h ; punpcklbw	xmm2, xmm0      # xmm2 = xmm2[0],xmm0[0],xmm2[1],xmm0[1],xmm2[2],xmm0[2],xmm2[3],xmm0[3],xmm2[4],xmm0[4],xmm2[5],xmm0[5],xmm2[6],xmm0[6],xmm2[7],xmm0[7]
 db 00Fh,028h,0D9h ; movaps	xmm3, xmm1
 db 066h,00Fh,060h,0DAh ; punpcklbw	xmm3, xmm2      # xmm3 = xmm3[0],xmm2[0],xmm3[1],xmm2[1],xmm3[2],xmm2[2],xmm3[3],xmm2[3],xmm3[4],xmm2[4],xmm3[5],xmm2[5],xmm3[6],xmm2[6],xmm3[7],xmm2[7]
 db 00Fh,010h,080h,020h,008h,000h,000h ; movups	xmm0, xmmword ptr [eax + 0x820]
 db 00Fh,011h,080h,040h,008h,000h,000h ; movups	xmmword ptr [eax + 0x840], xmm0
 db 00Fh,010h,080h,030h,008h,000h,000h ; movups	xmm0, xmmword ptr [eax + 0x830]
 db 066h,00Fh,0DBh,080h,060h,009h,000h,000h ; pand	xmm0, xmmword ptr [eax + 0x960]
 db 066h,00Fh,0EBh,0C3h ; por	xmm0, xmm3
 db 00Fh,011h,080h,050h,008h,000h,000h ; movups	xmmword ptr [eax + 0x850], xmm0
 db 05Eh ; pop	esi
 db 0C3h ; ret
_tnk_light_k endp
 db 0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh
 db 0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh
 db 0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh
public _tnk_bounds
_tnk_bounds proc near
 db 055h ; push	ebp
 db 089h,0E5h ; mov	ebp, esp
 db 053h ; push	ebx
 db 057h ; push	edi
 db 056h ; push	esi
 db 083h,0E4h,0F0h ; and	esp, -0x10
 db 083h,0ECh,030h ; sub	esp, 0x30
 db 08Bh,075h,014h ; mov	esi, dword ptr [ebp + 0x14]
 db 08Bh,055h,010h ; mov	edx, dword ptr [ebp + 0x10]
 db 08Bh,04Dh,00Ch ; mov	ecx, dword ptr [ebp + 0xc]
 db 08Bh,045h,008h ; mov	eax, dword ptr [ebp + 0x8]
 db 00Fh,010h,080h,040h,009h,000h,000h ; movups	xmm0, xmmword ptr [eax + 0x940]
 db 00Fh,0B7h,03Ah ; movzx	edi, word ptr [edx]
 db 08Bh,03Ch,0B9h ; mov	edi, dword ptr [ecx + 4*edi]
 db 0F2h,00Fh,010h,00Fh ; movsd	xmm1, qword ptr [edi]
 db 0F3h,00Fh,010h,057h,008h ; movss	xmm2, dword ptr [edi + 0x8]
 db 00Fh,016h,0CAh ; movlhps	xmm1, xmm2
 db 083h,0FEh,002h ; cmp	esi, 0x2
 db 072h,015h ; jb	0x4b <_tnk_bounds+0x4b>
 db 08Dh,07Eh,0FFh ; lea	edi, [esi - 0x1]
 db 083h,0FEh,002h ; cmp	esi, 0x2
 db 089h,03Ch,024h ; mov	dword ptr [esp], edi
 db 075h,00Fh ; jne	0x50 <_tnk_bounds+0x50>
 db 0BEh,001h,000h,000h,000h ; mov	esi, 0x1
 db 00Fh,028h,0D1h ; movaps	xmm2, xmm1
 db 0EBh,05Ch ; jmp	0xa7 <_tnk_bounds+0xa7>
 db 00Fh,028h,0D1h ; movaps	xmm2, xmm1
 db 0EBh,07Fh ; jmp	0xcf <_tnk_bounds+0xcf>
 db 083h,0E7h,0FEh ; and	edi, -0x2
 db 0F7h,0DFh ; neg	edi
 db 0BEh,001h,000h,000h,000h ; mov	esi, 0x1
 db 00Fh,028h,0D1h ; movaps	xmm2, xmm1
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 00Fh,0B7h,01Ch,072h ; movzx	ebx, word ptr [edx + 2*esi]
 db 08Bh,01Ch,099h ; mov	ebx, dword ptr [ecx + 4*ebx]
 db 0F2h,00Fh,010h,01Bh ; movsd	xmm3, qword ptr [ebx]
 db 0F3h,00Fh,010h,063h,008h ; movss	xmm4, dword ptr [ebx + 0x8]
 db 00Fh,016h,0DCh ; movlhps	xmm3, xmm4
 db 00Fh,028h,0E3h ; movaps	xmm4, xmm3
 db 00Fh,05Dh,0E1h ; minps	xmm4, xmm1
 db 00Fh,05Fh,0DAh ; maxps	xmm3, xmm2
 db 00Fh,0B7h,05Ch,072h,002h ; movzx	ebx, word ptr [edx + 2*esi + 0x2]
 db 08Bh,01Ch,099h ; mov	ebx, dword ptr [ecx + 4*ebx]
 db 0F2h,00Fh,010h,013h ; movsd	xmm2, qword ptr [ebx]
 db 0F3h,00Fh,010h,04Bh,008h ; movss	xmm1, dword ptr [ebx + 0x8]
 db 00Fh,016h,0D1h ; movlhps	xmm2, xmm1
 db 00Fh,028h,0CAh ; movaps	xmm1, xmm2
 db 00Fh,05Dh,0CCh ; minps	xmm1, xmm4
 db 00Fh,05Fh,0D3h ; maxps	xmm2, xmm3
 db 08Dh,01Ch,037h ; lea	ebx, [edi + esi]
 db 083h,0C3h,002h ; add	ebx, 0x2
 db 083h,0C6h,002h ; add	esi, 0x2
 db 083h,0FBh,001h ; cmp	ebx, 0x1
 db 075h,0B9h ; jne	0x60 <_tnk_bounds+0x60>
 db 0F6h,004h,024h,001h ; test	byte ptr [esp], 0x1
 db 074h,022h ; je	0xcf <_tnk_bounds+0xcf>
 db 00Fh,0B7h,014h,072h ; movzx	edx, word ptr [edx + 2*esi]
 db 08Bh,00Ch,091h ; mov	ecx, dword ptr [ecx + 4*edx]
 db 0F2h,00Fh,010h,019h ; movsd	xmm3, qword ptr [ecx]
 db 0F3h,00Fh,010h,061h,008h ; movss	xmm4, dword ptr [ecx + 0x8]
 db 00Fh,016h,0DCh ; movlhps	xmm3, xmm4
 db 00Fh,028h,0E3h ; movaps	xmm4, xmm3
 db 00Fh,05Dh,0E1h ; minps	xmm4, xmm1
 db 00Fh,05Fh,0DAh ; maxps	xmm3, xmm2
 db 00Fh,028h,0D3h ; movaps	xmm2, xmm3
 db 00Fh,028h,0CCh ; movaps	xmm1, xmm4
 db 0F3h,00Fh,010h,098h,050h,002h,000h,000h ; movss	xmm3, dword ptr [eax + 0x250]
 db 0F3h,00Fh,010h,0A0h,040h,002h,000h,000h ; movss	xmm4, dword ptr [eax + 0x240]
 db 00Fh,014h,0E3h ; unpcklps	xmm4, xmm3
 db 0F3h,00Fh,010h,098h,060h,002h,000h,000h ; movss	xmm3, dword ptr [eax + 0x260]
 db 00Fh,016h,0E3h ; movlhps	xmm4, xmm3
 db 00Fh,028h,0F8h ; movaps	xmm7, xmm0
 db 00Fh,028h,0F0h ; movaps	xmm6, xmm0
 db 00Fh,055h,0FCh ; andnps	xmm7, xmm4
 db 0F3h,00Fh,010h,0A8h,080h,001h,000h,000h ; movss	xmm5, dword ptr [eax + 0x180]
 db 0F3h,00Fh,010h,098h,090h,001h,000h,000h ; movss	xmm3, dword ptr [eax + 0x190]
 db 00Fh,014h,0EBh ; unpcklps	xmm5, xmm3
 db 0F3h,00Fh,010h,098h,0A0h,001h,000h,000h ; movss	xmm3, dword ptr [eax + 0x1a0]
 db 00Fh,016h,0EBh ; movlhps	xmm5, xmm3
 db 00Fh,028h,0D9h ; movaps	xmm3, xmm1
 db 00Fh,0C6h,0D9h,000h ; shufps	xmm3, xmm1, 0x0
 db 00Fh,059h,0DDh ; mulps	xmm3, xmm5
 db 00Fh,028h,0C2h ; movaps	xmm0, xmm2
 db 00Fh,0C6h,0C2h,000h ; shufps	xmm0, xmm2, 0x0
 db 00Fh,059h,0C5h ; mulps	xmm0, xmm5
 db 00Fh,028h,0EBh ; movaps	xmm5, xmm3
 db 00Fh,05Dh,0E8h ; minps	xmm5, xmm0
 db 00Fh,058h,0ECh ; addps	xmm5, xmm4
 db 00Fh,029h,02Ch,024h ; movaps	xmmword ptr [esp], xmm5
 db 00Fh,028h,0EEh ; movaps	xmm5, xmm6
 db 00Fh,055h,0F3h ; andnps	xmm6, xmm3
 db 00Fh,05Fh,0D8h ; maxps	xmm3, xmm0
 db 00Fh,058h,0DCh ; addps	xmm3, xmm4
 db 00Fh,028h,0E5h ; movaps	xmm4, xmm5
 db 00Fh,055h,0E0h ; andnps	xmm4, xmm0
 db 00Fh,05Fh,0F4h ; maxps	xmm6, xmm4
 db 00Fh,058h,0F7h ; addps	xmm6, xmm7
 db 00Fh,029h,074h,024h,010h ; movaps	xmmword ptr [esp + 0x10], xmm6
 db 0F3h,00Fh,010h,080h,0D0h,001h,000h,000h ; movss	xmm0, dword ptr [eax + 0x1d0]
 db 0F3h,00Fh,010h,0B8h,0C0h,001h,000h,000h ; movss	xmm7, dword ptr [eax + 0x1c0]
 db 00Fh,014h,0F8h ; unpcklps	xmm7, xmm0
 db 0F3h,00Fh,010h,080h,0E0h,001h,000h,000h ; movss	xmm0, dword ptr [eax + 0x1e0]
 db 00Fh,016h,0F8h ; movlhps	xmm7, xmm0
 db 00Fh,028h,0E1h ; movaps	xmm4, xmm1
 db 00Fh,0C6h,0E1h,055h ; shufps	xmm4, xmm1, 0x55
 db 00Fh,059h,0E7h ; mulps	xmm4, xmm7
 db 00Fh,028h,0C2h ; movaps	xmm0, xmm2
 db 00Fh,0C6h,0C2h,055h ; shufps	xmm0, xmm2, 0x55
 db 00Fh,059h,0C7h ; mulps	xmm0, xmm7
 db 00Fh,028h,0FCh ; movaps	xmm7, xmm4
 db 00Fh,05Dh,0F8h ; minps	xmm7, xmm0
 db 00Fh,058h,03Ch,024h ; addps	xmm7, xmmword ptr [esp]
 db 00Fh,028h,0F5h ; movaps	xmm6, xmm5
 db 00Fh,055h,0F4h ; andnps	xmm6, xmm4
 db 00Fh,05Fh,0E0h ; maxps	xmm4, xmm0
 db 00Fh,058h,0E3h ; addps	xmm4, xmm3
 db 00Fh,028h,0DDh ; movaps	xmm3, xmm5
 db 00Fh,055h,0D8h ; andnps	xmm3, xmm0
 db 00Fh,05Fh,0F3h ; maxps	xmm6, xmm3
 db 00Fh,058h,074h,024h,010h ; addps	xmm6, xmmword ptr [esp + 0x10]
 db 0F3h,00Fh,010h,080h,010h,002h,000h,000h ; movss	xmm0, dword ptr [eax + 0x210]
 db 0F3h,00Fh,010h,098h,000h,002h,000h,000h ; movss	xmm3, dword ptr [eax + 0x200]
 db 00Fh,014h,0D8h ; unpcklps	xmm3, xmm0
 db 0F3h,00Fh,010h,080h,020h,002h,000h,000h ; movss	xmm0, dword ptr [eax + 0x220]
 db 00Fh,016h,0D8h ; movlhps	xmm3, xmm0
 db 00Fh,0C6h,0C9h,0AAh ; shufps	xmm1, xmm1, 0xaa
 db 00Fh,059h,0CBh ; mulps	xmm1, xmm3
 db 00Fh,0C6h,0D2h,0AAh ; shufps	xmm2, xmm2, 0xaa
 db 00Fh,059h,0D3h ; mulps	xmm2, xmm3
 db 00Fh,028h,0D9h ; movaps	xmm3, xmm1
 db 00Fh,05Dh,0DAh ; minps	xmm3, xmm2
 db 00Fh,058h,0DFh ; addps	xmm3, xmm7
 db 00Fh,028h,0C5h ; movaps	xmm0, xmm5
 db 00Fh,055h,0C1h ; andnps	xmm0, xmm1
 db 00Fh,05Fh,0CAh ; maxps	xmm1, xmm2
 db 00Fh,058h,0CCh ; addps	xmm1, xmm4
 db 00Fh,055h,0EAh ; andnps	xmm5, xmm2
 db 00Fh,05Fh,0C5h ; maxps	xmm0, xmm5
 db 00Fh,058h,0C6h ; addps	xmm0, xmm6
 db 00Fh,011h,080h,060h,00Ah,000h,000h ; movups	xmmword ptr [eax + 0xa60], xmm0
 db 00Fh,011h,098h,070h,00Ah,000h,000h ; movups	xmmword ptr [eax + 0xa70], xmm3
 db 00Fh,011h,088h,080h,00Ah,000h,000h ; movups	xmmword ptr [eax + 0xa80], xmm1
 db 08Dh,065h,0F4h ; lea	esp, [ebp - 0xc]
 db 05Eh ; pop	esi
 db 05Fh ; pop	edi
 db 05Bh ; pop	ebx
 db 05Dh ; pop	ebp
 db 0C3h ; ret
_tnk_bounds endp
 db 0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh
 db 0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh
 db 0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh
 db 0CCh,0CCh,0CCh
public _tnk_spec_b
_tnk_spec_b proc near
 db 055h ; push	ebp
 db 089h,0E5h ; mov	ebp, esp
 db 053h ; push	ebx
 db 056h ; push	esi
 db 083h,0E4h,0F0h ; and	esp, -0x10
 db 081h,0ECh,040h,001h,000h,000h ; sub	esp, 0x140
 db 08Bh,045h,008h ; mov	eax, dword ptr [ebp + 0x8]
 db 083h,0B8h,0D0h,022h,000h,000h,000h ; cmp	dword ptr [eax + 0x22d0], 0x0
 db 074h,028h ; je	0x42 <_tnk_spec_b+0x42>
 db 00Fh,028h,098h,0E0h,022h,000h,000h ; movaps	xmm3, xmmword ptr [eax + 0x22e0]
 db 00Fh,028h,090h,0F0h,022h,000h,000h ; movaps	xmm2, xmmword ptr [eax + 0x22f0]
 db 00Fh,028h,080h,000h,023h,000h,000h ; movaps	xmm0, xmmword ptr [eax + 0x2300]
 db 00Fh,028h,0A8h,060h,001h,000h,000h ; movaps	xmm5, xmmword ptr [eax + 0x160]
 db 00Fh,028h,0B0h,070h,008h,000h,000h ; movaps	xmm6, xmmword ptr [eax + 0x870]
 db 0E9h,066h,008h,000h,000h ; jmp	0x8a8 <_tnk_spec_b+0x8a8>
 db 00Fh,028h,088h,060h,001h,000h,000h ; movaps	xmm1, xmmword ptr [eax + 0x160]
 db 00Fh,028h,0B0h,070h,008h,000h,000h ; movaps	xmm6, xmmword ptr [eax + 0x870]
 db 00Fh,029h,088h,0E0h,022h,000h,000h ; movaps	xmmword ptr [eax + 0x22e0], xmm1
 db 00Fh,029h,088h,0F0h,022h,000h,000h ; movaps	xmmword ptr [eax + 0x22f0], xmm1
 db 00Fh,029h,088h,000h,023h,000h,000h ; movaps	xmmword ptr [eax + 0x2300], xmm1
 db 08Bh,088h,094h,014h,000h,000h ; mov	ecx, dword ptr [eax + 0x1494]
 db 00Fh,029h,04Ch,024h,010h ; movaps	xmmword ptr [esp + 0x10], xmm1
 db 00Fh,028h,0C1h ; movaps	xmm0, xmm1
 db 00Fh,029h,04Ch,024h,050h ; movaps	xmmword ptr [esp + 0x50], xmm1
 db 00Fh,029h,04Ch,024h,020h ; movaps	xmmword ptr [esp + 0x20], xmm1
 db 085h,0C9h ; test	ecx, ecx
 db 00Fh,084h,0E3h,000h,000h,000h ; je	0x168 <_tnk_spec_b+0x168>
 db 083h,0B8h,0E4h,023h,000h,000h,000h ; cmp	dword ptr [eax + 0x23e4], 0x0
 db 074h,024h ; je	0xb2 <_tnk_spec_b+0xb2>
 db 00Fh,028h,080h,0B0h,023h,000h,000h ; movaps	xmm0, xmmword ptr [eax + 0x23b0]
 db 00Fh,029h,044h,024h,020h ; movaps	xmmword ptr [esp + 0x20], xmm0
 db 00Fh,028h,080h,0C0h,023h,000h,000h ; movaps	xmm0, xmmword ptr [eax + 0x23c0]
 db 00Fh,029h,044h,024h,010h ; movaps	xmmword ptr [esp + 0x10], xmm0
 db 00Fh,028h,080h,0D0h,023h,000h,000h ; movaps	xmm0, xmmword ptr [eax + 0x23d0]
 db 0E9h,0B6h,000h,000h,000h ; jmp	0x168 <_tnk_spec_b+0x168>
 db 00Fh,028h,098h,0C0h,007h,000h,000h ; movaps	xmm3, xmmword ptr [eax + 0x7c0]
 db 00Fh,028h,090h,0D0h,007h,000h,000h ; movaps	xmm2, xmmword ptr [eax + 0x7d0]
 db 00Fh,028h,080h,0E0h,007h,000h,000h ; movaps	xmm0, xmmword ptr [eax + 0x7e0]
 db 00Fh,028h,088h,080h,001h,000h,000h ; movaps	xmm1, xmmword ptr [eax + 0x180]
 db 00Fh,059h,0CBh ; mulps	xmm1, xmm3
 db 00Fh,028h,0A0h,0C0h,001h,000h,000h ; movaps	xmm4, xmmword ptr [eax + 0x1c0]
 db 00Fh,059h,0E2h ; mulps	xmm4, xmm2
 db 00Fh,058h,0E1h ; addps	xmm4, xmm1
 db 00Fh,028h,0B8h,000h,002h,000h,000h ; movaps	xmm7, xmmword ptr [eax + 0x200]
 db 00Fh,059h,0F8h ; mulps	xmm7, xmm0
 db 00Fh,058h,0FCh ; addps	xmm7, xmm4
 db 00Fh,058h,0B8h,040h,002h,000h,000h ; addps	xmm7, xmmword ptr [eax + 0x240]
 db 00Fh,028h,088h,090h,001h,000h,000h ; movaps	xmm1, xmmword ptr [eax + 0x190]
 db 00Fh,059h,0CBh ; mulps	xmm1, xmm3
 db 00Fh,028h,0A0h,0D0h,001h,000h,000h ; movaps	xmm4, xmmword ptr [eax + 0x1d0]
 db 00Fh,059h,0E2h ; mulps	xmm4, xmm2
 db 00Fh,058h,0E1h ; addps	xmm4, xmm1
 db 00Fh,028h,088h,010h,002h,000h,000h ; movaps	xmm1, xmmword ptr [eax + 0x210]
 db 00Fh,059h,0C8h ; mulps	xmm1, xmm0
 db 00Fh,058h,0CCh ; addps	xmm1, xmm4
 db 00Fh,058h,088h,050h,002h,000h,000h ; addps	xmm1, xmmword ptr [eax + 0x250]
 db 00Fh,059h,098h,0A0h,001h,000h,000h ; mulps	xmm3, xmmword ptr [eax + 0x1a0]
 db 00Fh,059h,090h,0E0h,001h,000h,000h ; mulps	xmm2, xmmword ptr [eax + 0x1e0]
 db 00Fh,059h,080h,020h,002h,000h,000h ; mulps	xmm0, xmmword ptr [eax + 0x220]
 db 00Fh,058h,0D3h ; addps	xmm2, xmm3
 db 00Fh,058h,0C2h ; addps	xmm0, xmm2
 db 00Fh,058h,080h,060h,002h,000h,000h ; addps	xmm0, xmmword ptr [eax + 0x260]
 db 00Fh,029h,07Ch,024h,020h ; movaps	xmmword ptr [esp + 0x20], xmm7
 db 00Fh,029h,0B8h,0B0h,023h,000h,000h ; movaps	xmmword ptr [eax + 0x23b0], xmm7
 db 00Fh,029h,04Ch,024h,010h ; movaps	xmmword ptr [esp + 0x10], xmm1
 db 00Fh,029h,088h,0C0h,023h,000h,000h ; movaps	xmmword ptr [eax + 0x23c0], xmm1
 db 00Fh,029h,080h,0D0h,023h,000h,000h ; movaps	xmmword ptr [eax + 0x23d0], xmm0
 db 0C7h,080h,0E4h,023h,000h,000h,001h,000h,000h,000h ; mov	dword ptr [eax + 0x23e4], 0x1
 db 083h,0B8h,0E0h,023h,000h,000h,000h ; cmp	dword ptr [eax + 0x23e0], 0x0
 db 00Fh,029h,034h,024h ; movaps	xmmword ptr [esp], xmm6
 db 074h,01Fh ; je	0x194 <_tnk_spec_b+0x194>
 db 00Fh,028h,0A0h,080h,023h,000h,000h ; movaps	xmm4, xmmword ptr [eax + 0x2380]
 db 00Fh,028h,0A8h,090h,023h,000h,000h ; movaps	xmm5, xmmword ptr [eax + 0x2390]
 db 00Fh,028h,088h,0A0h,023h,000h,000h ; movaps	xmm1, xmmword ptr [eax + 0x23a0]
 db 00Fh,029h,04Ch,024h,060h ; movaps	xmmword ptr [esp + 0x60], xmm1
 db 0E9h,06Fh,001h,000h,000h ; jmp	0x303 <_tnk_spec_b+0x303>
 db 00Fh,028h,098h,0F0h,007h,000h,000h ; movaps	xmm3, xmmword ptr [eax + 0x7f0]
 db 00Fh,028h,090h,000h,008h,000h,000h ; movaps	xmm2, xmmword ptr [eax + 0x800]
 db 00Fh,028h,0B8h,010h,008h,000h,000h ; movaps	xmm7, xmmword ptr [eax + 0x810]
 db 00Fh,028h,088h,080h,002h,000h,000h ; movaps	xmm1, xmmword ptr [eax + 0x280]
 db 00Fh,059h,0CBh ; mulps	xmm1, xmm3
 db 00Fh,028h,0A0h,0B0h,002h,000h,000h ; movaps	xmm4, xmmword ptr [eax + 0x2b0]
 db 00Fh,059h,0E2h ; mulps	xmm4, xmm2
 db 00Fh,058h,0E1h ; addps	xmm4, xmm1
 db 00Fh,028h,0B0h,0E0h,002h,000h,000h ; movaps	xmm6, xmmword ptr [eax + 0x2e0]
 db 00Fh,059h,0F7h ; mulps	xmm6, xmm7
 db 00Fh,058h,0F4h ; addps	xmm6, xmm4
 db 00Fh,028h,088h,090h,002h,000h,000h ; movaps	xmm1, xmmword ptr [eax + 0x290]
 db 00Fh,059h,0CBh ; mulps	xmm1, xmm3
 db 00Fh,028h,0A0h,0C0h,002h,000h,000h ; movaps	xmm4, xmmword ptr [eax + 0x2c0]
 db 00Fh,059h,0E2h ; mulps	xmm4, xmm2
 db 00Fh,058h,0E1h ; addps	xmm4, xmm1
 db 00Fh,028h,0A8h,0F0h,002h,000h,000h ; movaps	xmm5, xmmword ptr [eax + 0x2f0]
 db 00Fh,059h,0EFh ; mulps	xmm5, xmm7
 db 00Fh,058h,0ECh ; addps	xmm5, xmm4
 db 00Fh,059h,098h,0A0h,002h,000h,000h ; mulps	xmm3, xmmword ptr [eax + 0x2a0]
 db 00Fh,059h,090h,0D0h,002h,000h,000h ; mulps	xmm2, xmmword ptr [eax + 0x2d0]
 db 00Fh,059h,0B8h,000h,003h,000h,000h ; mulps	xmm7, xmmword ptr [eax + 0x300]
 db 00Fh,058h,0D3h ; addps	xmm2, xmm3
 db 00Fh,058h,0FAh ; addps	xmm7, xmm2
 db 083h,0B8h,0A0h,007h,000h,000h,000h ; cmp	dword ptr [eax + 0x7a0], 0x0
 db 00Fh,084h,0BFh,000h,000h,000h ; je	0x2d8 <_tnk_spec_b+0x2d8>
 db 00Fh,028h,0CEh ; movaps	xmm1, xmm6
 db 00Fh,059h,0CEh ; mulps	xmm1, xmm6
 db 00Fh,028h,0DDh ; movaps	xmm3, xmm5
 db 00Fh,059h,0DDh ; mulps	xmm3, xmm5
 db 00Fh,058h,0D9h ; addps	xmm3, xmm1
 db 00Fh,028h,0D7h ; movaps	xmm2, xmm7
 db 00Fh,059h,0D7h ; mulps	xmm2, xmm7
 db 00Fh,058h,0D3h ; addps	xmm2, xmm3
 db 00Fh,028h,0E2h ; movaps	xmm4, xmm2
 db 00Fh,0C2h,0A0h,070h,029h,000h,000h,001h ; cmpltps	xmm4, xmmword ptr [eax + 0x2970]
 db 00Fh,028h,098h,080h,029h,000h,000h ; movaps	xmm3, xmmword ptr [eax + 0x2980]
 db 00Fh,0C2h,0DAh,001h ; cmpltps	xmm3, xmm2
 db 00Fh,028h,0CBh ; movaps	xmm1, xmm3
 db 00Fh,056h,0CCh ; orps	xmm1, xmm4
 db 00Fh,050h,0D1h ; movmskps	edx, xmm1
 db 085h,0D2h ; test	edx, edx
 db 074h,039h ; je	0x28d <_tnk_spec_b+0x28d>
 db 00Fh,054h,0A0h,090h,029h,000h,000h ; andps	xmm4, xmmword ptr [eax + 0x2990]
 db 00Fh,054h,098h,0A0h,029h,000h,000h ; andps	xmm3, xmmword ptr [eax + 0x29a0]
 db 00Fh,056h,0DCh ; orps	xmm3, xmm4
 db 00Fh,055h,00Ch,024h ; andnps	xmm1, xmmword ptr [esp]
 db 00Fh,056h,0CBh ; orps	xmm1, xmm3
 db 00Fh,059h,0F1h ; mulps	xmm6, xmm1
 db 00Fh,059h,0E9h ; mulps	xmm5, xmm1
 db 00Fh,059h,0F9h ; mulps	xmm7, xmm1
 db 00Fh,028h,0CEh ; movaps	xmm1, xmm6
 db 00Fh,059h,0CEh ; mulps	xmm1, xmm6
 db 00Fh,028h,0DDh ; movaps	xmm3, xmm5
 db 00Fh,059h,0DDh ; mulps	xmm3, xmm5
 db 00Fh,058h,0D9h ; addps	xmm3, xmm1
 db 00Fh,028h,0D7h ; movaps	xmm2, xmm7
 db 00Fh,059h,0D7h ; mulps	xmm2, xmm7
 db 00Fh,058h,0D3h ; addps	xmm2, xmm3
 db 00Fh,028h,0E6h ; movaps	xmm4, xmm6
 db 00Fh,028h,034h,024h ; movaps	xmm6, xmmword ptr [esp]
 db 00Fh,051h,0DAh ; sqrtps	xmm3, xmm2
 db 00Fh,028h,054h,024h,050h ; movaps	xmm2, xmmword ptr [esp + 0x50]
 db 00Fh,0C2h,0D3h,001h ; cmpltps	xmm2, xmm3
 db 00Fh,028h,0CEh ; movaps	xmm1, xmm6
 db 00Fh,05Eh,0CBh ; divps	xmm1, xmm3
 db 00Fh,054h,0CAh ; andps	xmm1, xmm2
 db 00Fh,028h,0DAh ; movaps	xmm3, xmm2
 db 00Fh,055h,0DCh ; andnps	xmm3, xmm4
 db 00Fh,059h,0E1h ; mulps	xmm4, xmm1
 db 00Fh,054h,0E2h ; andps	xmm4, xmm2
 db 00Fh,056h,0E3h ; orps	xmm4, xmm3
 db 00Fh,028h,0DAh ; movaps	xmm3, xmm2
 db 00Fh,055h,0DDh ; andnps	xmm3, xmm5
 db 00Fh,059h,0E9h ; mulps	xmm5, xmm1
 db 00Fh,054h,0EAh ; andps	xmm5, xmm2
 db 00Fh,056h,0EBh ; orps	xmm5, xmm3
 db 00Fh,059h,0CFh ; mulps	xmm1, xmm7
 db 00Fh,054h,0CAh ; andps	xmm1, xmm2
 db 00Fh,055h,0D7h ; andnps	xmm2, xmm7
 db 00Fh,056h,0D1h ; orps	xmm2, xmm1
 db 00Fh,028h,0FAh ; movaps	xmm7, xmm2
 db 0EBh,007h ; jmp	0x2df <_tnk_spec_b+0x2df>
 db 00Fh,028h,0E6h ; movaps	xmm4, xmm6
 db 00Fh,028h,034h,024h ; movaps	xmm6, xmmword ptr [esp]
 db 00Fh,029h,0A0h,080h,023h,000h,000h ; movaps	xmmword ptr [eax + 0x2380], xmm4
 db 00Fh,029h,0A8h,090h,023h,000h,000h ; movaps	xmmword ptr [eax + 0x2390], xmm5
 db 00Fh,029h,07Ch,024h,060h ; movaps	xmmword ptr [esp + 0x60], xmm7
 db 00Fh,029h,0B8h,0A0h,023h,000h,000h ; movaps	xmmword ptr [eax + 0x23a0], xmm7
 db 0C7h,080h,0E0h,023h,000h,000h,001h,000h,000h,000h ; mov	dword ptr [eax + 0x23e0], 0x1
 db 00Fh,029h,0ACh,024h,0F0h,000h,000h,000h ; movaps	xmmword ptr [esp + 0xf0], xmm5
 db 00Fh,057h,0EDh ; xorps	xmm5, xmm5
 db 00Fh,028h,0D5h ; movaps	xmm2, xmm5
 db 00Fh,05Ch,0D6h ; subps	xmm2, xmm6
 db 085h,0C9h ; test	ecx, ecx
 db 00Fh,029h,0ACh,024h,0E0h,000h,000h,000h ; movaps	xmmword ptr [esp + 0xe0], xmm5
 db 00Fh,084h,098h,000h,000h,000h ; je	0x3bc <_tnk_spec_b+0x3bc>
 db 00Fh,028h,074h,024h,020h ; movaps	xmm6, xmmword ptr [esp + 0x20]
 db 00Fh,028h,0CEh ; movaps	xmm1, xmm6
 db 00Fh,059h,0CEh ; mulps	xmm1, xmm6
 db 00Fh,028h,07Ch,024h,010h ; movaps	xmm7, xmmword ptr [esp + 0x10]
 db 00Fh,029h,094h,024h,080h,000h,000h,000h ; movaps	xmmword ptr [esp + 0x80], xmm2
 db 00Fh,028h,0D7h ; movaps	xmm2, xmm7
 db 00Fh,059h,0D7h ; mulps	xmm2, xmm7
 db 00Fh,058h,0D1h ; addps	xmm2, xmm1
 db 00Fh,028h,0C8h ; movaps	xmm1, xmm0
 db 00Fh,059h,0C8h ; mulps	xmm1, xmm0
 db 00Fh,058h,0CAh ; addps	xmm1, xmm2
 db 00Fh,028h,098h,070h,029h,000h,000h ; movaps	xmm3, xmmword ptr [eax + 0x2970]
 db 00Fh,0C2h,0D9h,001h ; cmpltps	xmm3, xmm1
 db 00Fh,028h,0D1h ; movaps	xmm2, xmm1
 db 00Fh,0C2h,090h,030h,009h,000h,000h,001h ; cmpltps	xmm2, xmmword ptr [eax + 0x930]
 db 00Fh,054h,0D3h ; andps	xmm2, xmm3
 db 00Fh,052h,0D9h ; rsqrtps	xmm3, xmm1
 db 00Fh,059h,0CBh ; mulps	xmm1, xmm3
 db 00Fh,059h,0CBh ; mulps	xmm1, xmm3
 db 00Fh,05Ch,00Ch,024h ; subps	xmm1, xmmword ptr [esp]
 db 00Fh,059h,088h,080h,008h,000h,000h ; mulps	xmm1, xmmword ptr [eax + 0x880]
 db 00Fh,059h,0CBh ; mulps	xmm1, xmm3
 db 00Fh,05Ch,0D9h ; subps	xmm3, xmm1
 db 00Fh,028h,0CDh ; movaps	xmm1, xmm5
 db 00Fh,05Ch,0CBh ; subps	xmm1, xmm3
 db 00Fh,059h,0F1h ; mulps	xmm6, xmm1
 db 00Fh,054h,0F2h ; andps	xmm6, xmm2
 db 00Fh,028h,0DAh ; movaps	xmm3, xmm2
 db 00Fh,055h,0DDh ; andnps	xmm3, xmm5
 db 00Fh,056h,0F3h ; orps	xmm6, xmm3
 db 00Fh,029h,074h,024h,020h ; movaps	xmmword ptr [esp + 0x20], xmm6
 db 00Fh,059h,0F9h ; mulps	xmm7, xmm1
 db 00Fh,054h,0FAh ; andps	xmm7, xmm2
 db 00Fh,056h,0FBh ; orps	xmm7, xmm3
 db 00Fh,029h,07Ch,024h,010h ; movaps	xmmword ptr [esp + 0x10], xmm7
 db 00Fh,059h,0C8h ; mulps	xmm1, xmm0
 db 00Fh,054h,0CAh ; andps	xmm1, xmm2
 db 00Fh,055h,094h,024h,080h,000h,000h,000h ; andnps	xmm2, xmmword ptr [esp + 0x80]
 db 00Fh,056h,0D1h ; orps	xmm2, xmm1
 db 0EBh,00Ah ; jmp	0x3c6 <_tnk_spec_b+0x3c6>
 db 00Fh,029h,06Ch,024h,020h ; movaps	xmmword ptr [esp + 0x20], xmm5
 db 00Fh,029h,06Ch,024h,010h ; movaps	xmmword ptr [esp + 0x10], xmm5
 db 00Fh,028h,06Ch,024h,050h ; movaps	xmm5, xmmword ptr [esp + 0x50]
 db 08Bh,0B0h,090h,007h,000h,000h ; mov	esi, dword ptr [eax + 0x790]
 db 085h,0F6h ; test	esi, esi
 db 00Fh,084h,0C2h,004h,000h,000h ; je	0x89b <_tnk_spec_b+0x89b>
 db 00Fh,029h,094h,024h,080h,000h,000h,000h ; movaps	xmmword ptr [esp + 0x80], xmm2
 db 031h,0D2h ; xor	edx, edx
 db 00Fh,057h,0C0h ; xorps	xmm0, xmm0
 db 00Fh,0C2h,004h,024h,007h ; cmpordps	xmm0, xmmword ptr [esp]
 db 00Fh,029h,084h,024h,030h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x130], xmm0
 db 00Fh,029h,06Ch,024h,040h ; movaps	xmmword ptr [esp + 0x40], xmm5
 db 00Fh,029h,06Ch,024h,030h ; movaps	xmmword ptr [esp + 0x30], xmm5
 db 00Fh,029h,0ACh,024h,0B0h,000h,000h,000h ; movaps	xmmword ptr [esp + 0xb0], xmm5
 db 00Fh,028h,06Ch,024h,060h ; movaps	xmm5, xmmword ptr [esp + 0x60]
 db 00Fh,029h,0A4h,024h,0D0h,000h,000h,000h ; movaps	xmmword ptr [esp + 0xd0], xmm4
 db 0EBh,07Bh ; jmp	0x48f <_tnk_spec_b+0x48f>
 db 00Fh,028h,0D0h ; movaps	xmm2, xmm0
 db 00Fh,059h,0D5h ; mulps	xmm2, xmm5
 db 00Fh,054h,0D3h ; andps	xmm2, xmm3
 db 08Dh,00Ch,052h ; lea	ecx, [edx + 2*edx]
 db 0C1h,0E1h,004h ; shl	ecx, 0x4
 db 00Fh,028h,084h,008h,020h,011h,000h,000h ; movaps	xmm0, xmmword ptr [eax + ecx + 0x1120]
 db 00Fh,059h,0C2h ; mulps	xmm0, xmm2
 db 00Fh,028h,09Ch,024h,0B0h,000h,000h,000h ; movaps	xmm3, xmmword ptr [esp + 0xb0]
 db 00Fh,058h,0D8h ; addps	xmm3, xmm0
 db 00Fh,029h,09Ch,024h,0B0h,000h,000h,000h ; movaps	xmmword ptr [esp + 0xb0], xmm3
 db 00Fh,029h,098h,0E0h,022h,000h,000h ; movaps	xmmword ptr [eax + 0x22e0], xmm3
 db 00Fh,028h,084h,008h,030h,011h,000h,000h ; movaps	xmm0, xmmword ptr [eax + ecx + 0x1130]
 db 00Fh,059h,0C2h ; mulps	xmm0, xmm2
 db 00Fh,058h,0E0h ; addps	xmm4, xmm0
 db 00Fh,029h,064h,024h,030h ; movaps	xmmword ptr [esp + 0x30], xmm4
 db 00Fh,029h,0A0h,0F0h,022h,000h,000h ; movaps	xmmword ptr [eax + 0x22f0], xmm4
 db 00Fh,059h,094h,008h,040h,011h,000h,000h ; mulps	xmm2, xmmword ptr [eax + ecx + 0x1140]
 db 00Fh,058h,0CAh ; addps	xmm1, xmm2
 db 00Fh,029h,04Ch,024h,040h ; movaps	xmmword ptr [esp + 0x40], xmm1
 db 00Fh,029h,088h,000h,023h,000h,000h ; movaps	xmmword ptr [eax + 0x2300], xmm1
 db 00Fh,028h,06Ch,024h,060h ; movaps	xmm5, xmmword ptr [esp + 0x60]
 db 00Fh,028h,0A4h,024h,0D0h,000h,000h,000h ; movaps	xmm4, xmmword ptr [esp + 0xd0]
 db 042h ; inc	edx
 db 039h,0F2h ; cmp	edx, esi
 db 00Fh,084h,0EFh,003h,000h,000h ; je	0x87e <_tnk_spec_b+0x87e>
 db 089h,0D1h ; mov	ecx, edx
 db 0C1h,0E1h,006h ; shl	ecx, 0x6
 db 00Fh,028h,0B4h,008h,010h,003h,000h,000h ; movaps	xmm6, xmmword ptr [eax + ecx + 0x310]
 db 00Fh,028h,094h,008h,020h,003h,000h,000h ; movaps	xmm2, xmmword ptr [eax + ecx + 0x320]
 db 00Fh,028h,084h,008h,030h,003h,000h,000h ; movaps	xmm0, xmmword ptr [eax + ecx + 0x330]
 db 00Fh,028h,0CCh ; movaps	xmm1, xmm4
 db 00Fh,059h,0CEh ; mulps	xmm1, xmm6
 db 00Fh,028h,09Ch,024h,0F0h,000h,000h,000h ; movaps	xmm3, xmmword ptr [esp + 0xf0]
 db 00Fh,059h,0DAh ; mulps	xmm3, xmm2
 db 00Fh,058h,0D9h ; addps	xmm3, xmm1
 db 00Fh,028h,0CDh ; movaps	xmm1, xmm5
 db 00Fh,059h,0C8h ; mulps	xmm1, xmm0
 db 00Fh,058h,0CBh ; addps	xmm1, xmm3
 db 00Fh,028h,0BCh,024h,0E0h,000h,000h,000h ; movaps	xmm7, xmmword ptr [esp + 0xe0]
 db 00Fh,0C2h,0F9h,001h ; cmpltps	xmm7, xmm1
 db 00Fh,054h,0BCh,024h,030h,001h,000h,000h ; andps	xmm7, xmmword ptr [esp + 0x130]
 db 00Fh,050h,0CFh ; movmskps	ecx, xmm7
 db 085h,0C9h ; test	ecx, ecx
 db 074h,0A2h ; je	0x486 <_tnk_spec_b+0x486>
 db 00Fh,058h,074h,024h,020h ; addps	xmm6, xmmword ptr [esp + 0x20]
 db 00Fh,058h,054h,024h,010h ; addps	xmm2, xmmword ptr [esp + 0x10]
 db 00Fh,058h,084h,024h,080h,000h,000h,000h ; addps	xmm0, xmmword ptr [esp + 0x80]
 db 00Fh,029h,084h,024h,0C0h,000h,000h,000h ; movaps	xmmword ptr [esp + 0xc0], xmm0
 db 00Fh,028h,0CEh ; movaps	xmm1, xmm6
 db 00Fh,059h,0CEh ; mulps	xmm1, xmm6
 db 00Fh,028h,0DAh ; movaps	xmm3, xmm2
 db 00Fh,059h,0DAh ; mulps	xmm3, xmm2
 db 00Fh,058h,0D9h ; addps	xmm3, xmm1
 db 00Fh,028h,0E8h ; movaps	xmm5, xmm0
 db 00Fh,059h,0E8h ; mulps	xmm5, xmm0
 db 00Fh,058h,0EBh ; addps	xmm5, xmm3
 db 00Fh,028h,098h,070h,029h,000h,000h ; movaps	xmm3, xmmword ptr [eax + 0x2970]
 db 00Fh,029h,09Ch,024h,090h,000h,000h,000h ; movaps	xmmword ptr [esp + 0x90], xmm3
 db 00Fh,0C2h,0DDh,001h ; cmpltps	xmm3, xmm5
 db 00Fh,052h,0CDh ; rsqrtps	xmm1, xmm5
 db 00Fh,059h,0E9h ; mulps	xmm5, xmm1
 db 00Fh,059h,0E9h ; mulps	xmm5, xmm1
 db 00Fh,05Ch,02Ch,024h ; subps	xmm5, xmmword ptr [esp]
 db 00Fh,028h,080h,080h,008h,000h,000h ; movaps	xmm0, xmmword ptr [eax + 0x880]
 db 00Fh,029h,084h,024h,0A0h,000h,000h,000h ; movaps	xmmword ptr [esp + 0xa0], xmm0
 db 00Fh,059h,0E8h ; mulps	xmm5, xmm0
 db 00Fh,028h,084h,024h,0C0h,000h,000h,000h ; movaps	xmm0, xmmword ptr [esp + 0xc0]
 db 00Fh,059h,0E9h ; mulps	xmm5, xmm1
 db 00Fh,05Ch,0CDh ; subps	xmm1, xmm5
 db 00Fh,028h,06Ch,024h,060h ; movaps	xmm5, xmmword ptr [esp + 0x60]
 db 00Fh,059h,0F4h ; mulps	xmm6, xmm4
 db 00Fh,059h,094h,024h,0F0h,000h,000h,000h ; mulps	xmm2, xmmword ptr [esp + 0xf0]
 db 00Fh,058h,0D6h ; addps	xmm2, xmm6
 db 00Fh,059h,0C5h ; mulps	xmm0, xmm5
 db 00Fh,058h,0C2h ; addps	xmm0, xmm2
 db 00Fh,059h,0C1h ; mulps	xmm0, xmm1
 db 00Fh,054h,0DFh ; andps	xmm3, xmm7
 db 00Fh,028h,088h,020h,023h,000h,000h ; movaps	xmm1, xmmword ptr [eax + 0x2320]
 db 00Fh,0C2h,0C8h,001h ; cmpltps	xmm1, xmm0
 db 00Fh,054h,0D9h ; andps	xmm3, xmm1
 db 00Fh,050h,0CBh ; movmskps	ecx, xmm3
 db 085h,0C9h ; test	ecx, ecx
 db 00Fh,084h,0F0h,0FEh,0FFh,0FFh ; je	0x47e <_tnk_spec_b+0x47e>
 db 00Fh,054h,0C3h ; andps	xmm0, xmm3
 db 08Bh,088h,098h,014h,000h,000h ; mov	ecx, dword ptr [eax + 0x1498]
 db 083h,0F9h,003h ; cmp	ecx, 0x3
 db 00Fh,084h,06Bh,002h,000h,000h ; je	0x80b <_tnk_spec_b+0x80b>
 db 00Fh,028h,02Ch,024h ; movaps	xmm5, xmmword ptr [esp]
 db 00Fh,028h,0D5h ; movaps	xmm2, xmm5
 db 083h,0F9h,002h ; cmp	ecx, 0x2
 db 00Fh,028h,04Ch,024h,040h ; movaps	xmm1, xmmword ptr [esp + 0x40]
 db 00Fh,028h,064h,024h,030h ; movaps	xmm4, xmmword ptr [esp + 0x30]
 db 00Fh,084h,05Dh,0FEh,0FFh,0FFh ; je	0x417 <_tnk_spec_b+0x417>
 db 00Fh,05Dh,0C5h ; minps	xmm0, xmm5
 db 083h,0F9h,001h ; cmp	ecx, 0x1
 db 00Fh,084h,04Eh,0FEh,0FFh,0FFh ; je	0x414 <_tnk_spec_b+0x414>
 db 00Fh,029h,09Ch,024h,020h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x120], xmm3
 db 00Fh,028h,088h,0C0h,009h,000h,000h ; movaps	xmm1, xmmword ptr [eax + 0x9c0]
 db 00Fh,028h,0D0h ; movaps	xmm2, xmm0
 db 00Fh,0C2h,094h,024h,090h,000h,000h,000h,001h ; cmpltps	xmm2, xmmword ptr [esp + 0x90]
 db 00Fh,05Bh,0E1h ; cvtdq2ps	xmm4, xmm1
 db 066h,00Fh,072h,0F1h,017h ; pslld	xmm1, 0x17
 db 066h,00Fh,0FEh,0CDh ; paddd	xmm1, xmm5
 db 00Fh,059h,0C8h ; mulps	xmm1, xmm0
 db 00Fh,054h,0CAh ; andps	xmm1, xmm2
 db 00Fh,028h,0F2h ; movaps	xmm6, xmm2
 db 00Fh,029h,084h,024h,0C0h,000h,000h,000h ; movaps	xmmword ptr [esp + 0xc0], xmm0
 db 00Fh,055h,0F0h ; andnps	xmm6, xmm0
 db 00Fh,056h,0F1h ; orps	xmm6, xmm1
 db 00Fh,029h,094h,024h,090h,000h,000h,000h ; movaps	xmmword ptr [esp + 0x90], xmm2
 db 00Fh,054h,0E2h ; andps	xmm4, xmm2
 db 00Fh,028h,0DEh ; movaps	xmm3, xmm6
 db 066h,00Fh,072h,0D3h,017h ; psrld	xmm3, 0x17
 db 066h,00Fh,06Fh,088h,050h,009h,000h,000h ; movdqa	xmm1, xmmword ptr [eax + 0x950]
 db 066h,00Fh,07Fh,08Ch,024h,010h,001h,000h,000h ; movdqa	xmmword ptr [esp + 0x110], xmm1
 db 066h,00Fh,0FAh,0D9h ; psubd	xmm3, xmm1
 db 00Fh,054h,0B0h,080h,014h,000h,000h ; andps	xmm6, xmmword ptr [eax + 0x1480]
 db 00Fh,056h,0F5h ; orps	xmm6, xmm5
 db 00Fh,028h,090h,070h,014h,000h,000h ; movaps	xmm2, xmmword ptr [eax + 0x1470]
 db 00Fh,0C2h,0D6h,001h ; cmpltps	xmm2, xmm6
 db 00Fh,028h,084h,024h,0A0h,000h,000h,000h ; movaps	xmm0, xmmword ptr [esp + 0xa0]
 db 00Fh,059h,0C6h ; mulps	xmm0, xmm6
 db 00Fh,054h,0C2h ; andps	xmm0, xmm2
 db 00Fh,028h,0CAh ; movaps	xmm1, xmm2
 db 00Fh,055h,0CEh ; andnps	xmm1, xmm6
 db 00Fh,056h,0C8h ; orps	xmm1, xmm0
 db 00Fh,05Bh,0F3h ; cvtdq2ps	xmm6, xmm3
 db 00Fh,028h,0FDh ; movaps	xmm7, xmm5
 db 00Fh,058h,0F9h ; addps	xmm7, xmm1
 db 00Fh,053h,0DFh ; rcpps	xmm3, xmm7
 db 00Fh,05Ch,0CDh ; subps	xmm1, xmm5
 db 00Fh,059h,0FBh ; mulps	xmm7, xmm3
 db 00Fh,059h,0FBh ; mulps	xmm7, xmm3
 db 00Fh,058h,0DBh ; addps	xmm3, xmm3
 db 00Fh,05Ch,0DFh ; subps	xmm3, xmm7
 db 00Fh,059h,0D9h ; mulps	xmm3, xmm1
 db 00Fh,028h,0FBh ; movaps	xmm7, xmm3
 db 00Fh,059h,0FBh ; mulps	xmm7, xmm3
 db 00Fh,028h,088h,060h,014h,000h,000h ; movaps	xmm1, xmmword ptr [eax + 0x1460]
 db 00Fh,059h,0CFh ; mulps	xmm1, xmm7
 db 00Fh,058h,088h,050h,014h,000h,000h ; addps	xmm1, xmmword ptr [eax + 0x1450]
 db 00Fh,054h,0D5h ; andps	xmm2, xmm5
 db 00Fh,059h,0CFh ; mulps	xmm1, xmm7
 db 00Fh,058h,088h,040h,014h,000h,000h ; addps	xmm1, xmmword ptr [eax + 0x1440]
 db 00Fh,058h,0D6h ; addps	xmm2, xmm6
 db 00Fh,059h,0CFh ; mulps	xmm1, xmm7
 db 00Fh,058h,088h,030h,014h,000h,000h ; addps	xmm1, xmmword ptr [eax + 0x1430]
 db 00Fh,05Ch,0D4h ; subps	xmm2, xmm4
 db 00Fh,059h,0CFh ; mulps	xmm1, xmm7
 db 00Fh,058h,0CDh ; addps	xmm1, xmm5
 db 00Fh,058h,0DBh ; addps	xmm3, xmm3
 db 00Fh,059h,0D9h ; mulps	xmm3, xmm1
 db 00Fh,028h,080h,0B0h,008h,000h,000h ; movaps	xmm0, xmmword ptr [eax + 0x8b0]
 db 00Fh,028h,0B0h,020h,009h,000h,000h ; movaps	xmm6, xmmword ptr [eax + 0x920]
 db 00Fh,029h,084h,024h,0A0h,000h,000h,000h ; movaps	xmmword ptr [esp + 0xa0], xmm0
 db 00Fh,059h,0D0h ; mulps	xmm2, xmm0
 db 00Fh,058h,0D3h ; addps	xmm2, xmm3
 db 00Fh,028h,080h,020h,014h,000h,000h ; movaps	xmm0, xmmword ptr [eax + 0x1420]
 db 00Fh,059h,0D0h ; mulps	xmm2, xmm0
 db 00Fh,028h,0DEh ; movaps	xmm3, xmm6
 db 00Fh,0C2h,0DAh,001h ; cmpltps	xmm3, xmm2
 db 00Fh,050h,0CBh ; movmskps	ecx, xmm3
 db 00Fh,028h,0A4h,024h,0E0h,000h,000h,000h ; movaps	xmm4, xmmword ptr [esp + 0xe0]
 db 00Fh,028h,0CCh ; movaps	xmm1, xmm4
 db 085h,0C9h ; test	ecx, ecx
 db 00Fh,084h,0C7h,000h,000h,000h ; je	0x7c0 <_tnk_spec_b+0x7c0>
 db 00Fh,028h,0FCh ; movaps	xmm7, xmm4
 db 00Fh,0C2h,0FAh,002h ; cmpleps	xmm7, xmm2
 db 00Fh,050h,0CFh ; movmskps	ecx, xmm7
 db 00Fh,028h,0CDh ; movaps	xmm1, xmm5
 db 083h,0F9h,00Fh ; cmp	ecx, 0xf
 db 00Fh,084h,0B1h,000h,000h,000h ; je	0x7c0 <_tnk_spec_b+0x7c0>
 db 00Fh,029h,094h,024h,000h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x100], xmm2
 db 00Fh,05Fh,0D6h ; maxps	xmm2, xmm6
 db 00Fh,05Dh,0D4h ; minps	xmm2, xmm4
 db 00Fh,059h,090h,090h,008h,000h,000h ; mulps	xmm2, xmmword ptr [eax + 0x890]
 db 0F3h,00Fh,05Bh,0CAh ; cvttps2dq	xmm1, xmm2
 db 00Fh,05Bh,0F1h ; cvtdq2ps	xmm6, xmm1
 db 00Fh,029h,074h,024h,070h ; movaps	xmmword ptr [esp + 0x70], xmm6
 db 00Fh,028h,0F2h ; movaps	xmm6, xmm2
 db 00Fh,0C2h,074h,024h,070h,001h ; cmpltps	xmm6, xmmword ptr [esp + 0x70]
 db 066h,00Fh,0FEh,0F1h ; paddd	xmm6, xmm1
 db 00Fh,05Bh,0CEh ; cvtdq2ps	xmm1, xmm6
 db 00Fh,05Ch,0D1h ; subps	xmm2, xmm1
 db 00Fh,028h,088h,000h,009h,000h,000h ; movaps	xmm1, xmmword ptr [eax + 0x900]
 db 00Fh,059h,0CAh ; mulps	xmm1, xmm2
 db 00Fh,058h,088h,0F0h,008h,000h,000h ; addps	xmm1, xmmword ptr [eax + 0x8f0]
 db 00Fh,059h,0CAh ; mulps	xmm1, xmm2
 db 00Fh,058h,088h,0E0h,008h,000h,000h ; addps	xmm1, xmmword ptr [eax + 0x8e0]
 db 00Fh,059h,0CAh ; mulps	xmm1, xmm2
 db 00Fh,058h,088h,0D0h,008h,000h,000h ; addps	xmm1, xmmword ptr [eax + 0x8d0]
 db 00Fh,059h,0CAh ; mulps	xmm1, xmm2
 db 00Fh,058h,088h,0C0h,008h,000h,000h ; addps	xmm1, xmmword ptr [eax + 0x8c0]
 db 00Fh,059h,0CAh ; mulps	xmm1, xmm2
 db 00Fh,029h,044h,024h,070h ; movaps	xmmword ptr [esp + 0x70], xmm0
 db 00Fh,028h,084h,024h,0A0h,000h,000h,000h ; movaps	xmm0, xmmword ptr [esp + 0xa0]
 db 00Fh,058h,0C1h ; addps	xmm0, xmm1
 db 00Fh,059h,0C2h ; mulps	xmm0, xmm2
 db 066h,00Fh,0FEh,0B4h,024h,010h,001h,000h,000h ; paddd	xmm6, xmmword ptr [esp + 0x110]
 db 00Fh,058h,080h,0A0h,008h,000h,000h ; addps	xmm0, xmmword ptr [eax + 0x8a0]
 db 066h,00Fh,072h,0F6h,017h ; pslld	xmm6, 0x17
 db 00Fh,059h,0F0h ; mulps	xmm6, xmm0
 db 00Fh,028h,044h,024h,070h ; movaps	xmm0, xmmword ptr [esp + 0x70]
 db 00Fh,028h,08Ch,024h,000h,001h,000h,000h ; movaps	xmm1, xmmword ptr [esp + 0x100]
 db 00Fh,0C2h,0CCh,001h ; cmpltps	xmm1, xmm4
 db 00Fh,054h,0D9h ; andps	xmm3, xmm1
 db 00Fh,054h,0DEh ; andps	xmm3, xmm6
 db 00Fh,054h,0FDh ; andps	xmm7, xmm5
 db 00Fh,056h,0FBh ; orps	xmm7, xmm3
 db 00Fh,028h,0CFh ; movaps	xmm1, xmm7
 db 00Fh,028h,0D5h ; movaps	xmm2, xmm5
 db 00Fh,0C2h,0D0h,002h ; cmpleps	xmm2, xmm0
 db 00Fh,054h,094h,024h,090h,000h,000h,000h ; andps	xmm2, xmmword ptr [esp + 0x90]
 db 00Fh,028h,0DDh ; movaps	xmm3, xmm5
 db 00Fh,028h,084h,024h,0C0h,000h,000h,000h ; movaps	xmm0, xmmword ptr [esp + 0xc0]
 db 00Fh,0C2h,0D8h,002h ; cmpleps	xmm3, xmm0
 db 00Fh,0C2h,0C4h,002h ; cmpleps	xmm0, xmm4
 db 00Fh,056h,0C2h ; orps	xmm0, xmm2
 db 00Fh,056h,0C3h ; orps	xmm0, xmm3
 db 00Fh,054h,0DDh ; andps	xmm3, xmm5
 db 00Fh,055h,0C1h ; andnps	xmm0, xmm1
 db 00Fh,056h,0C3h ; orps	xmm0, xmm3
 db 00Fh,028h,0D0h ; movaps	xmm2, xmm0
 db 00Fh,028h,04Ch,024h,040h ; movaps	xmm1, xmmword ptr [esp + 0x40]
 db 00Fh,028h,064h,024h,030h ; movaps	xmm4, xmmword ptr [esp + 0x30]
 db 00Fh,028h,09Ch,024h,020h,001h,000h,000h ; movaps	xmm3, xmmword ptr [esp + 0x120]
 db 0E9h,00Ch,0FCh,0FFh,0FFh ; jmp	0x417 <_tnk_spec_b+0x417>
 db 08Bh,088h,0D4h,022h,000h,000h ; mov	ecx, dword ptr [eax + 0x22d4]
 db 00Fh,028h,02Ch,024h ; movaps	xmm5, xmmword ptr [esp]
 db 00Fh,05Dh,0C5h ; minps	xmm0, xmm5
 db 083h,0F9h,001h ; cmp	ecx, 0x1
 db 083h,0D1h,000h ; adc	ecx, 0x0
 db 00Fh,028h,0D0h ; movaps	xmm2, xmm0
 db 0F6h,0C1h,001h ; test	cl, 0x1
 db 00Fh,028h,04Ch,024h,040h ; movaps	xmm1, xmmword ptr [esp + 0x40]
 db 00Fh,028h,064h,024h,030h ; movaps	xmm4, xmmword ptr [esp + 0x30]
 db 075h,00Eh ; jne	0x83e <_tnk_spec_b+0x83e>
 db 00Fh,059h,0D2h ; mulps	xmm2, xmm2
 db 089h,0CBh ; mov	ebx, ecx
 db 0D1h,0EBh ; shr	ebx
 db 0F6h,0C1h,002h ; test	cl, 0x2
 db 089h,0D9h ; mov	ecx, ebx
 db 074h,0F2h ; je	0x830 <_tnk_spec_b+0x830>
 db 00Fh,028h,0C2h ; movaps	xmm0, xmm2
 db 0EBh,015h ; jmp	0x858 <_tnk_spec_b+0x858>
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 089h,0D9h ; mov	ecx, ebx
 db 00Fh,059h,0C0h ; mulps	xmm0, xmm0
 db 00Fh,059h,0D0h ; mulps	xmm2, xmm0
 db 083h,0F9h,002h ; cmp	ecx, 0x2
 db 00Fh,082h,0B6h,0FBh,0FFh,0FFh ; jb	0x417 <_tnk_spec_b+0x417>
 db 089h,0CBh ; mov	ebx, ecx
 db 0D1h,0EBh ; shr	ebx
 db 0F6h,0C1h,002h ; test	cl, 0x2
 db 075h,0E6h ; jne	0x850 <_tnk_spec_b+0x850>
 db 089h,0D9h ; mov	ecx, ebx
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 00Fh,059h,0C0h ; mulps	xmm0, xmm0
 db 0D1h,0E9h ; shr	ecx
 db 0F6h,0C3h,002h ; test	bl, 0x2
 db 089h,0CBh ; mov	ebx, ecx
 db 074h,0F4h ; je	0x870 <_tnk_spec_b+0x870>
 db 0EBh,0D4h ; jmp	0x852 <_tnk_spec_b+0x852>
 db 00Fh,028h,06Ch,024h,050h ; movaps	xmm5, xmmword ptr [esp + 0x50]
 db 00Fh,028h,034h,024h ; movaps	xmm6, xmmword ptr [esp]
 db 00Fh,028h,044h,024h,040h ; movaps	xmm0, xmmword ptr [esp + 0x40]
 db 00Fh,028h,054h,024h,030h ; movaps	xmm2, xmmword ptr [esp + 0x30]
 db 00Fh,028h,09Ch,024h,0B0h,000h,000h,000h ; movaps	xmm3, xmmword ptr [esp + 0xb0]
 db 0EBh,00Dh ; jmp	0x8a8 <_tnk_spec_b+0x8a8>
 db 00Fh,028h,0C5h ; movaps	xmm0, xmm5
 db 00Fh,028h,0D5h ; movaps	xmm2, xmm5
 db 00Fh,028h,0DDh ; movaps	xmm3, xmm5
 db 00Fh,028h,034h,024h ; movaps	xmm6, xmmword ptr [esp]
 db 00Fh,028h,0CEh ; movaps	xmm1, xmm6
 db 00Fh,05Dh,0CBh ; minps	xmm1, xmm3
 db 00Fh,028h,0DEh ; movaps	xmm3, xmm6
 db 00Fh,05Dh,0DAh ; minps	xmm3, xmm2
 db 00Fh,05Dh,0F0h ; minps	xmm6, xmm0
 db 00Fh,028h,0A0h,060h,008h,000h,000h ; movaps	xmm4, xmmword ptr [eax + 0x860]
 db 066h,00Fh,06Fh,080h,060h,009h,000h,000h ; movdqa	xmm0, xmmword ptr [eax + 0x960]
 db 00Fh,059h,0CCh ; mulps	xmm1, xmm4
 db 066h,00Fh,05Bh,0D1h ; cvtps2dq	xmm2, xmm1
 db 00Fh,059h,0DCh ; mulps	xmm3, xmm4
 db 066h,00Fh,05Bh,0CBh ; cvtps2dq	xmm1, xmm3
 db 00Fh,059h,0F4h ; mulps	xmm6, xmm4
 db 066h,00Fh,05Bh,0DEh ; cvtps2dq	xmm3, xmm6
 db 066h,00Fh,06Bh,0D2h ; packssdw	xmm2, xmm2
 db 066h,00Fh,067h,0D2h ; packuswb	xmm2, xmm2
 db 066h,00Fh,06Bh,0C9h ; packssdw	xmm1, xmm1
 db 066h,00Fh,067h,0C9h ; packuswb	xmm1, xmm1
 db 066h,00Fh,060h,0CDh ; punpcklbw	xmm1, xmm5
 db 066h,00Fh,06Bh,0DBh ; packssdw	xmm3, xmm3
 db 066h,00Fh,067h,0DBh ; packuswb	xmm3, xmm3
 db 066h,00Fh,060h,0D3h ; punpcklbw	xmm2, xmm3
 db 066h,00Fh,060h,0D1h ; punpcklbw	xmm2, xmm1
 db 066h,00Fh,0DFh,080h,050h,008h,000h,000h ; pandn	xmm0, xmmword ptr [eax + 0x850]
 db 066h,00Fh,0EBh,0C2h ; por	xmm0, xmm2
 db 066h,00Fh,07Fh,080h,050h,008h,000h,000h ; movdqa	xmmword ptr [eax + 0x850], xmm0
 db 08Dh,065h,0F8h ; lea	esp, [ebp - 0x8]
 db 05Eh ; pop	esi
 db 05Bh ; pop	ebx
 db 05Dh ; pop	ebp
 db 0C3h ; ret
_tnk_spec_b endp
 db 0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh
 db 0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh
 db 0CCh,0CCh,0CCh,0CCh,0CCh,0CCh
public _tnk_splight_b
_tnk_splight_b proc near
 db 055h ; push	ebp
 db 089h,0E5h ; mov	ebp, esp
 db 053h ; push	ebx
 db 057h ; push	edi
 db 056h ; push	esi
 db 083h,0E4h,0F0h ; and	esp, -0x10
 db 081h,0ECh,050h,002h,000h,000h ; sub	esp, 0x250
 db 08Bh,07Dh,008h ; mov	edi, dword ptr [ebp + 0x8]
 db 083h,0BFh,090h,014h,000h,000h,000h ; cmp	dword ptr [edi + 0x1490], 0x0
 db 074h,049h ; je	0x64 <_tnk_splight_b+0x64>
 db 083h,0BFh,0A4h,007h,000h,000h,000h ; cmp	dword ptr [edi + 0x7a4], 0x0
 db 00Fh,095h,0C0h ; setne	al
 db 089h,044h,024h,01Ch ; mov	dword ptr [esp + 0x1c], eax
 db 083h,0BFh,0E4h,023h,000h,000h,000h ; cmp	dword ptr [edi + 0x23e4], 0x0
 db 074h,043h ; je	0x75 <_tnk_splight_b+0x75>
 db 00Fh,028h,087h,0B0h,023h,000h,000h ; movaps	xmm0, xmmword ptr [edi + 0x23b0]
 db 00Fh,029h,084h,024h,0C0h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x1c0], xmm0
 db 00Fh,028h,087h,0C0h,023h,000h,000h ; movaps	xmm0, xmmword ptr [edi + 0x23c0]
 db 00Fh,029h,084h,024h,0B0h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x1b0], xmm0
 db 00Fh,028h,087h,0D0h,023h,000h,000h ; movaps	xmm0, xmmword ptr [edi + 0x23d0]
 db 00Fh,029h,084h,024h,080h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x180], xmm0
 db 0E9h,0D5h,000h,000h,000h ; jmp	0x139 <_tnk_splight_b+0x139>
 db 0C7h,044h,024h,01Ch,000h,000h,000h,000h ; mov	dword ptr [esp + 0x1c], 0x0
 db 083h,0BFh,0E4h,023h,000h,000h,000h ; cmp	dword ptr [edi + 0x23e4], 0x0
 db 075h,0BDh ; jne	0x32 <_tnk_splight_b+0x32>
 db 00Fh,028h,08Fh,0C0h,007h,000h,000h ; movaps	xmm1, xmmword ptr [edi + 0x7c0]
 db 00Fh,028h,087h,0D0h,007h,000h,000h ; movaps	xmm0, xmmword ptr [edi + 0x7d0]
 db 00Fh,028h,0A7h,0E0h,007h,000h,000h ; movaps	xmm4, xmmword ptr [edi + 0x7e0]
 db 00Fh,028h,097h,080h,001h,000h,000h ; movaps	xmm2, xmmword ptr [edi + 0x180]
 db 00Fh,059h,0D1h ; mulps	xmm2, xmm1
 db 00Fh,028h,09Fh,0C0h,001h,000h,000h ; movaps	xmm3, xmmword ptr [edi + 0x1c0]
 db 00Fh,059h,0D8h ; mulps	xmm3, xmm0
 db 00Fh,058h,0DAh ; addps	xmm3, xmm2
 db 00Fh,028h,0AFh,000h,002h,000h,000h ; movaps	xmm5, xmmword ptr [edi + 0x200]
 db 00Fh,059h,0ECh ; mulps	xmm5, xmm4
 db 00Fh,058h,0EBh ; addps	xmm5, xmm3
 db 00Fh,058h,0AFh,040h,002h,000h,000h ; addps	xmm5, xmmword ptr [edi + 0x240]
 db 00Fh,028h,097h,090h,001h,000h,000h ; movaps	xmm2, xmmword ptr [edi + 0x190]
 db 00Fh,059h,0D1h ; mulps	xmm2, xmm1
 db 00Fh,028h,09Fh,0D0h,001h,000h,000h ; movaps	xmm3, xmmword ptr [edi + 0x1d0]
 db 00Fh,059h,0D8h ; mulps	xmm3, xmm0
 db 00Fh,058h,0DAh ; addps	xmm3, xmm2
 db 00Fh,028h,097h,010h,002h,000h,000h ; movaps	xmm2, xmmword ptr [edi + 0x210]
 db 00Fh,059h,0D4h ; mulps	xmm2, xmm4
 db 00Fh,058h,0D3h ; addps	xmm2, xmm3
 db 00Fh,058h,097h,050h,002h,000h,000h ; addps	xmm2, xmmword ptr [edi + 0x250]
 db 00Fh,059h,08Fh,0A0h,001h,000h,000h ; mulps	xmm1, xmmword ptr [edi + 0x1a0]
 db 00Fh,059h,087h,0E0h,001h,000h,000h ; mulps	xmm0, xmmword ptr [edi + 0x1e0]
 db 00Fh,059h,0A7h,020h,002h,000h,000h ; mulps	xmm4, xmmword ptr [edi + 0x220]
 db 00Fh,058h,0C1h ; addps	xmm0, xmm1
 db 00Fh,058h,0E0h ; addps	xmm4, xmm0
 db 00Fh,058h,0A7h,060h,002h,000h,000h ; addps	xmm4, xmmword ptr [edi + 0x260]
 db 00Fh,029h,0ACh,024h,0C0h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x1c0], xmm5
 db 00Fh,029h,0AFh,0B0h,023h,000h,000h ; movaps	xmmword ptr [edi + 0x23b0], xmm5
 db 00Fh,029h,094h,024h,0B0h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x1b0], xmm2
 db 00Fh,029h,097h,0C0h,023h,000h,000h ; movaps	xmmword ptr [edi + 0x23c0], xmm2
 db 00Fh,029h,0A4h,024h,080h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x180], xmm4
 db 00Fh,029h,0A7h,0D0h,023h,000h,000h ; movaps	xmmword ptr [edi + 0x23d0], xmm4
 db 0C7h,087h,0E4h,023h,000h,000h,001h,000h,000h,000h ; mov	dword ptr [edi + 0x23e4], 0x1
 db 00Fh,028h,0AFh,060h,001h,000h,000h ; movaps	xmm5, xmmword ptr [edi + 0x160]
 db 00Fh,028h,0BFh,070h,008h,000h,000h ; movaps	xmm7, xmmword ptr [edi + 0x870]
 db 08Bh,087h,0A4h,007h,000h,000h ; mov	eax, dword ptr [edi + 0x7a4]
 db 00Fh,029h,0ACh,024h,0F0h,000h,000h,000h ; movaps	xmmword ptr [esp + 0xf0], xmm5
 db 00Fh,029h,0ACh,024h,0E0h,000h,000h,000h ; movaps	xmmword ptr [esp + 0xe0], xmm5
 db 00Fh,029h,0ACh,024h,0A0h,000h,000h,000h ; movaps	xmmword ptr [esp + 0xa0], xmm5
 db 089h,084h,024h,0BCh,000h,000h,000h ; mov	dword ptr [esp + 0xbc], eax
 db 085h,0C0h ; test	eax, eax
 db 00Fh,029h,03Ch,024h ; movaps	xmmword ptr [esp], xmm7
 db 00Fh,084h,0B8h,001h,000h,000h ; je	0x330 <_tnk_splight_b+0x330>
 db 083h,0BFh,0E0h,023h,000h,000h,000h ; cmp	dword ptr [edi + 0x23e0], 0x0
 db 074h,032h ; je	0x1b3 <_tnk_splight_b+0x1b3>
 db 00Fh,028h,087h,080h,023h,000h,000h ; movaps	xmm0, xmmword ptr [edi + 0x2380]
 db 00Fh,029h,084h,024h,0F0h,000h,000h,000h ; movaps	xmmword ptr [esp + 0xf0], xmm0
 db 00Fh,028h,087h,090h,023h,000h,000h ; movaps	xmm0, xmmword ptr [edi + 0x2390]
 db 00Fh,029h,084h,024h,0E0h,000h,000h,000h ; movaps	xmmword ptr [esp + 0xe0], xmm0
 db 00Fh,028h,087h,0A0h,023h,000h,000h ; movaps	xmm0, xmmword ptr [edi + 0x23a0]
 db 00Fh,029h,084h,024h,0A0h,000h,000h,000h ; movaps	xmmword ptr [esp + 0xa0], xmm0
 db 0E9h,07Dh,001h,000h,000h ; jmp	0x330 <_tnk_splight_b+0x330>
 db 00Fh,028h,08Fh,0F0h,007h,000h,000h ; movaps	xmm1, xmmword ptr [edi + 0x7f0]
 db 00Fh,028h,087h,000h,008h,000h,000h ; movaps	xmm0, xmmword ptr [edi + 0x800]
 db 00Fh,028h,0A7h,010h,008h,000h,000h ; movaps	xmm4, xmmword ptr [edi + 0x810]
 db 00Fh,028h,097h,080h,002h,000h,000h ; movaps	xmm2, xmmword ptr [edi + 0x280]
 db 00Fh,059h,0D1h ; mulps	xmm2, xmm1
 db 00Fh,028h,09Fh,0B0h,002h,000h,000h ; movaps	xmm3, xmmword ptr [edi + 0x2b0]
 db 00Fh,059h,0D8h ; mulps	xmm3, xmm0
 db 00Fh,058h,0DAh ; addps	xmm3, xmm2
 db 00Fh,028h,0BFh,0E0h,002h,000h,000h ; movaps	xmm7, xmmword ptr [edi + 0x2e0]
 db 00Fh,059h,0FCh ; mulps	xmm7, xmm4
 db 00Fh,058h,0FBh ; addps	xmm7, xmm3
 db 00Fh,028h,097h,090h,002h,000h,000h ; movaps	xmm2, xmmword ptr [edi + 0x290]
 db 00Fh,059h,0D1h ; mulps	xmm2, xmm1
 db 00Fh,028h,09Fh,0C0h,002h,000h,000h ; movaps	xmm3, xmmword ptr [edi + 0x2c0]
 db 00Fh,059h,0D8h ; mulps	xmm3, xmm0
 db 00Fh,058h,0DAh ; addps	xmm3, xmm2
 db 00Fh,028h,0B7h,0F0h,002h,000h,000h ; movaps	xmm6, xmmword ptr [edi + 0x2f0]
 db 00Fh,059h,0F4h ; mulps	xmm6, xmm4
 db 00Fh,058h,0F3h ; addps	xmm6, xmm3
 db 00Fh,059h,08Fh,0A0h,002h,000h,000h ; mulps	xmm1, xmmword ptr [edi + 0x2a0]
 db 00Fh,059h,087h,0D0h,002h,000h,000h ; mulps	xmm0, xmmword ptr [edi + 0x2d0]
 db 00Fh,059h,0A7h,000h,003h,000h,000h ; mulps	xmm4, xmmword ptr [edi + 0x300]
 db 00Fh,058h,0C1h ; addps	xmm0, xmm1
 db 00Fh,058h,0E0h ; addps	xmm4, xmm0
 db 083h,0BFh,0A0h,007h,000h,000h,000h ; cmp	dword ptr [edi + 0x7a0], 0x0
 db 00Fh,084h,0BDh,000h,000h,000h ; je	0x2f5 <_tnk_splight_b+0x2f5>
 db 00Fh,028h,0C7h ; movaps	xmm0, xmm7
 db 00Fh,059h,0C7h ; mulps	xmm0, xmm7
 db 00Fh,028h,0CEh ; movaps	xmm1, xmm6
 db 00Fh,059h,0CEh ; mulps	xmm1, xmm6
 db 00Fh,058h,0C8h ; addps	xmm1, xmm0
 db 00Fh,028h,0C4h ; movaps	xmm0, xmm4
 db 00Fh,059h,0C4h ; mulps	xmm0, xmm4
 db 00Fh,058h,0C1h ; addps	xmm0, xmm1
 db 00Fh,028h,0D8h ; movaps	xmm3, xmm0
 db 00Fh,0C2h,09Fh,070h,029h,000h,000h,001h ; cmpltps	xmm3, xmmword ptr [edi + 0x2970]
 db 00Fh,028h,097h,080h,029h,000h,000h ; movaps	xmm2, xmmword ptr [edi + 0x2980]
 db 00Fh,0C2h,0D0h,001h ; cmpltps	xmm2, xmm0
 db 00Fh,028h,0CAh ; movaps	xmm1, xmm2
 db 00Fh,056h,0CBh ; orps	xmm1, xmm3
 db 00Fh,050h,0C1h ; movmskps	eax, xmm1
 db 085h,0C0h ; test	eax, eax
 db 074h,03Eh ; je	0x2b1 <_tnk_splight_b+0x2b1>
 db 00Fh,054h,09Fh,090h,029h,000h,000h ; andps	xmm3, xmmword ptr [edi + 0x2990]
 db 00Fh,054h,097h,0A0h,029h,000h,000h ; andps	xmm2, xmmword ptr [edi + 0x29a0]
 db 00Fh,056h,0D3h ; orps	xmm2, xmm3
 db 00Fh,028h,01Ch,024h ; movaps	xmm3, xmmword ptr [esp]
 db 00Fh,055h,0CBh ; andnps	xmm1, xmm3
 db 00Fh,056h,0CAh ; orps	xmm1, xmm2
 db 00Fh,059h,0F9h ; mulps	xmm7, xmm1
 db 00Fh,059h,0F1h ; mulps	xmm6, xmm1
 db 00Fh,059h,0E1h ; mulps	xmm4, xmm1
 db 00Fh,028h,0C7h ; movaps	xmm0, xmm7
 db 00Fh,059h,0C7h ; mulps	xmm0, xmm7
 db 00Fh,028h,0CEh ; movaps	xmm1, xmm6
 db 00Fh,059h,0CEh ; mulps	xmm1, xmm6
 db 00Fh,058h,0C8h ; addps	xmm1, xmm0
 db 00Fh,028h,0C4h ; movaps	xmm0, xmm4
 db 00Fh,059h,0C4h ; mulps	xmm0, xmm4
 db 00Fh,058h,0C1h ; addps	xmm0, xmm1
 db 0EBh,004h ; jmp	0x2b5 <_tnk_splight_b+0x2b5>
 db 00Fh,028h,01Ch,024h ; movaps	xmm3, xmmword ptr [esp]
 db 00Fh,051h,0D0h ; sqrtps	xmm2, xmm0
 db 00Fh,028h,0C5h ; movaps	xmm0, xmm5
 db 00Fh,0C2h,0C2h,001h ; cmpltps	xmm0, xmm2
 db 00Fh,028h,0CBh ; movaps	xmm1, xmm3
 db 00Fh,05Eh,0CAh ; divps	xmm1, xmm2
 db 00Fh,054h,0C8h ; andps	xmm1, xmm0
 db 00Fh,028h,0D0h ; movaps	xmm2, xmm0
 db 00Fh,055h,0D7h ; andnps	xmm2, xmm7
 db 00Fh,059h,0F9h ; mulps	xmm7, xmm1
 db 00Fh,054h,0F8h ; andps	xmm7, xmm0
 db 00Fh,056h,0FAh ; orps	xmm7, xmm2
 db 00Fh,028h,0D0h ; movaps	xmm2, xmm0
 db 00Fh,055h,0D6h ; andnps	xmm2, xmm6
 db 00Fh,059h,0F1h ; mulps	xmm6, xmm1
 db 00Fh,054h,0F0h ; andps	xmm6, xmm0
 db 00Fh,056h,0F2h ; orps	xmm6, xmm2
 db 00Fh,059h,0CCh ; mulps	xmm1, xmm4
 db 00Fh,054h,0C8h ; andps	xmm1, xmm0
 db 00Fh,055h,0C4h ; andnps	xmm0, xmm4
 db 00Fh,056h,0C1h ; orps	xmm0, xmm1
 db 00Fh,028h,0E0h ; movaps	xmm4, xmm0
 db 00Fh,029h,0BCh,024h,0F0h,000h,000h,000h ; movaps	xmmword ptr [esp + 0xf0], xmm7
 db 00Fh,029h,0BFh,080h,023h,000h,000h ; movaps	xmmword ptr [edi + 0x2380], xmm7
 db 00Fh,029h,0B4h,024h,0E0h,000h,000h,000h ; movaps	xmmword ptr [esp + 0xe0], xmm6
 db 00Fh,029h,0B7h,090h,023h,000h,000h ; movaps	xmmword ptr [edi + 0x2390], xmm6
 db 00Fh,029h,0A4h,024h,0A0h,000h,000h,000h ; movaps	xmmword ptr [esp + 0xa0], xmm4
 db 00Fh,029h,0A7h,0A0h,023h,000h,000h ; movaps	xmmword ptr [edi + 0x23a0], xmm4
 db 0C7h,087h,0E0h,023h,000h,000h,001h,000h,000h,000h ; mov	dword ptr [edi + 0x23e0], 0x1
 db 00Fh,028h,03Ch,024h ; movaps	xmm7, xmmword ptr [esp]
 db 00Fh,028h,087h,090h,022h,000h,000h ; movaps	xmm0, xmmword ptr [edi + 0x2290]
 db 00Fh,029h,084h,024h,050h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x150], xmm0
 db 00Fh,028h,087h,0A0h,022h,000h,000h ; movaps	xmm0, xmmword ptr [edi + 0x22a0]
 db 00Fh,029h,084h,024h,040h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x140], xmm0
 db 00Fh,028h,087h,0B0h,022h,000h,000h ; movaps	xmm0, xmmword ptr [edi + 0x22b0]
 db 00Fh,029h,084h,024h,030h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x130], xmm0
 db 080h,07Ch,024h,01Ch,000h ; cmp	byte ptr [esp + 0x1c], 0x0
 db 00Fh,029h,06Ch,024h,070h ; movaps	xmmword ptr [esp + 0x70], xmm5
 db 00Fh,084h,0E5h,000h,000h,000h ; je	0x452 <_tnk_splight_b+0x452>
 db 00Fh,029h,0AFh,0E0h,022h,000h,000h ; movaps	xmmword ptr [edi + 0x22e0], xmm5
 db 00Fh,029h,0AFh,0F0h,022h,000h,000h ; movaps	xmmword ptr [edi + 0x22f0], xmm5
 db 00Fh,029h,0AFh,000h,023h,000h,000h ; movaps	xmmword ptr [edi + 0x2300], xmm5
 db 00Fh,057h,0F6h ; xorps	xmm6, xmm6
 db 00Fh,028h,0C6h ; movaps	xmm0, xmm6
 db 00Fh,05Ch,0C7h ; subps	xmm0, xmm7
 db 083h,0BFh,094h,014h,000h,000h,000h ; cmp	dword ptr [edi + 0x1494], 0x0
 db 00Fh,029h,074h,024h,020h ; movaps	xmmword ptr [esp + 0x20], xmm6
 db 00Fh,084h,0D2h,000h,000h,000h ; je	0x46f <_tnk_splight_b+0x46f>
 db 00Fh,028h,0ACh,024h,0C0h,001h,000h,000h ; movaps	xmm5, xmmword ptr [esp + 0x1c0]
 db 00Fh,029h,084h,024h,020h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x120], xmm0
 db 00Fh,028h,0C5h ; movaps	xmm0, xmm5
 db 00Fh,059h,0C5h ; mulps	xmm0, xmm5
 db 00Fh,028h,0A4h,024h,0B0h,001h,000h,000h ; movaps	xmm4, xmmword ptr [esp + 0x1b0]
 db 00Fh,028h,0D4h ; movaps	xmm2, xmm4
 db 00Fh,059h,0D4h ; mulps	xmm2, xmm4
 db 00Fh,058h,0D0h ; addps	xmm2, xmm0
 db 00Fh,028h,08Ch,024h,080h,001h,000h,000h ; movaps	xmm1, xmmword ptr [esp + 0x180]
 db 00Fh,059h,0C9h ; mulps	xmm1, xmm1
 db 00Fh,058h,0CAh ; addps	xmm1, xmm2
 db 00Fh,028h,097h,070h,029h,000h,000h ; movaps	xmm2, xmmword ptr [edi + 0x2970]
 db 00Fh,0C2h,0D1h,001h ; cmpltps	xmm2, xmm1
 db 00Fh,028h,0C1h ; movaps	xmm0, xmm1
 db 00Fh,0C2h,087h,030h,009h,000h,000h,001h ; cmpltps	xmm0, xmmword ptr [edi + 0x930]
 db 00Fh,052h,0D9h ; rsqrtps	xmm3, xmm1
 db 00Fh,059h,0CBh ; mulps	xmm1, xmm3
 db 00Fh,059h,0CBh ; mulps	xmm1, xmm3
 db 00Fh,05Ch,0CFh ; subps	xmm1, xmm7
 db 00Fh,059h,08Fh,080h,008h,000h,000h ; mulps	xmm1, xmmword ptr [edi + 0x880]
 db 00Fh,054h,0C2h ; andps	xmm0, xmm2
 db 00Fh,059h,0CBh ; mulps	xmm1, xmm3
 db 00Fh,05Ch,0D9h ; subps	xmm3, xmm1
 db 00Fh,028h,0CEh ; movaps	xmm1, xmm6
 db 00Fh,05Ch,0CBh ; subps	xmm1, xmm3
 db 00Fh,028h,0DDh ; movaps	xmm3, xmm5
 db 00Fh,028h,06Ch,024h,070h ; movaps	xmm5, xmmword ptr [esp + 0x70]
 db 00Fh,059h,0D9h ; mulps	xmm3, xmm1
 db 00Fh,054h,0D8h ; andps	xmm3, xmm0
 db 00Fh,028h,0D0h ; movaps	xmm2, xmm0
 db 00Fh,055h,0D6h ; andnps	xmm2, xmm6
 db 00Fh,056h,0DAh ; orps	xmm3, xmm2
 db 00Fh,029h,09Ch,024h,070h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x170], xmm3
 db 00Fh,059h,0E1h ; mulps	xmm4, xmm1
 db 00Fh,054h,0E0h ; andps	xmm4, xmm0
 db 00Fh,056h,0E2h ; orps	xmm4, xmm2
 db 00Fh,029h,0A4h,024h,060h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x160], xmm4
 db 00Fh,059h,08Ch,024h,080h,001h,000h,000h ; mulps	xmm1, xmmword ptr [esp + 0x180]
 db 00Fh,054h,0C8h ; andps	xmm1, xmm0
 db 00Fh,055h,084h,024h,020h,001h,000h,000h ; andnps	xmm0, xmmword ptr [esp + 0x120]
 db 00Fh,056h,0C1h ; orps	xmm0, xmm1
 db 0EBh,02Dh ; jmp	0x47f <_tnk_splight_b+0x47f>
 db 00Fh,029h,0ACh,024h,070h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x170], xmm5
 db 00Fh,029h,0ACh,024h,060h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x160], xmm5
 db 00Fh,029h,0ACh,024h,020h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x120], xmm5
 db 0E9h,0BDh,004h,000h,000h ; jmp	0x92c <_tnk_splight_b+0x92c>
 db 00Fh,029h,0B4h,024h,070h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x170], xmm6
 db 00Fh,029h,0B4h,024h,060h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x160], xmm6
 db 00Fh,029h,084h,024h,020h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x120], xmm0
 db 08Bh,0B7h,090h,007h,000h,000h ; mov	esi, dword ptr [edi + 0x790]
 db 085h,0F6h ; test	esi, esi
 db 00Fh,084h,093h,004h,000h,000h ; je	0x928 <_tnk_splight_b+0x928>
 db 031h,0D2h ; xor	edx, edx
 db 00Fh,057h,0C0h ; xorps	xmm0, xmm0
 db 00Fh,0C2h,004h,024h,007h ; cmpordps	xmm0, xmmword ptr [esp]
 db 00Fh,029h,084h,024h,090h,000h,000h,000h ; movaps	xmmword ptr [esp + 0x90], xmm0
 db 00Fh,029h,0ACh,024h,0D0h,000h,000h,000h ; movaps	xmmword ptr [esp + 0xd0], xmm5
 db 00Fh,029h,0ACh,024h,0C0h,000h,000h,000h ; movaps	xmmword ptr [esp + 0xc0], xmm5
 db 00Fh,029h,0ACh,024h,080h,000h,000h,000h ; movaps	xmmword ptr [esp + 0x80], xmm5
 db 00Fh,028h,074h,024h,020h ; movaps	xmm6, xmmword ptr [esp + 0x20]
 db 0EBh,01Ch ; jmp	0x4e2 <_tnk_splight_b+0x4e2>
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 00Fh,028h,06Ch,024h,070h ; movaps	xmm5, xmmword ptr [esp + 0x70]
 db 00Fh,028h,03Ch,024h ; movaps	xmm7, xmmword ptr [esp]
 db 042h ; inc	edx
 db 039h,0F2h ; cmp	edx, esi
 db 00Fh,084h,04Ah,004h,000h,000h ; je	0x92c <_tnk_splight_b+0x92c>
 db 089h,0D0h ; mov	eax, edx
 db 0C1h,0E0h,006h ; shl	eax, 0x6
 db 00Fh,028h,09Ch,007h,010h,003h,000h,000h ; movaps	xmm3, xmmword ptr [edi + eax + 0x310]
 db 00Fh,028h,08Ch,007h,020h,003h,000h,000h ; movaps	xmm1, xmmword ptr [edi + eax + 0x320]
 db 00Fh,028h,094h,007h,030h,003h,000h,000h ; movaps	xmm2, xmmword ptr [edi + eax + 0x330]
 db 00Fh,028h,084h,024h,0F0h,000h,000h,000h ; movaps	xmm0, xmmword ptr [esp + 0xf0]
 db 00Fh,059h,0C3h ; mulps	xmm0, xmm3
 db 00Fh,028h,0A4h,024h,0E0h,000h,000h,000h ; movaps	xmm4, xmmword ptr [esp + 0xe0]
 db 00Fh,059h,0E1h ; mulps	xmm4, xmm1
 db 00Fh,058h,0E0h ; addps	xmm4, xmm0
 db 00Fh,028h,0BCh,024h,0A0h,000h,000h,000h ; movaps	xmm7, xmmword ptr [esp + 0xa0]
 db 00Fh,028h,0C7h ; movaps	xmm0, xmm7
 db 00Fh,059h,0C2h ; mulps	xmm0, xmm2
 db 00Fh,058h,0C4h ; addps	xmm0, xmm4
 db 00Fh,028h,0EEh ; movaps	xmm5, xmm6
 db 00Fh,0C2h,0E8h,001h ; cmpltps	xmm5, xmm0
 db 00Fh,054h,0ACh,024h,090h,000h,000h,000h ; andps	xmm5, xmmword ptr [esp + 0x90]
 db 00Fh,050h,0C5h ; movmskps	eax, xmm5
 db 085h,0C0h ; test	eax, eax
 db 074h,091h ; je	0x4d0 <_tnk_splight_b+0x4d0>
 db 00Fh,058h,09Ch,024h,070h,001h,000h,000h ; addps	xmm3, xmmword ptr [esp + 0x170]
 db 00Fh,058h,08Ch,024h,060h,001h,000h,000h ; addps	xmm1, xmmword ptr [esp + 0x160]
 db 00Fh,058h,094h,024h,020h,001h,000h,000h ; addps	xmm2, xmmword ptr [esp + 0x120]
 db 00Fh,028h,0C3h ; movaps	xmm0, xmm3
 db 00Fh,059h,0C3h ; mulps	xmm0, xmm3
 db 00Fh,028h,0F1h ; movaps	xmm6, xmm1
 db 00Fh,059h,0F1h ; mulps	xmm6, xmm1
 db 00Fh,058h,0F0h ; addps	xmm6, xmm0
 db 00Fh,028h,0E2h ; movaps	xmm4, xmm2
 db 00Fh,059h,0E2h ; mulps	xmm4, xmm2
 db 00Fh,058h,0E6h ; addps	xmm4, xmm6
 db 00Fh,028h,0B7h,070h,029h,000h,000h ; movaps	xmm6, xmmword ptr [edi + 0x2970]
 db 00Fh,029h,074h,024h,050h ; movaps	xmmword ptr [esp + 0x50], xmm6
 db 00Fh,0C2h,0F4h,001h ; cmpltps	xmm6, xmm4
 db 00Fh,029h,0BCh,024h,0A0h,000h,000h,000h ; movaps	xmmword ptr [esp + 0xa0], xmm7
 db 00Fh,052h,0FCh ; rsqrtps	xmm7, xmm4
 db 00Fh,059h,0E7h ; mulps	xmm4, xmm7
 db 00Fh,059h,0E7h ; mulps	xmm4, xmm7
 db 00Fh,05Ch,024h,024h ; subps	xmm4, xmmword ptr [esp]
 db 00Fh,028h,087h,080h,008h,000h,000h ; movaps	xmm0, xmmword ptr [edi + 0x880]
 db 00Fh,029h,044h,024h,060h ; movaps	xmmword ptr [esp + 0x60], xmm0
 db 00Fh,059h,0E0h ; mulps	xmm4, xmm0
 db 00Fh,059h,0E7h ; mulps	xmm4, xmm7
 db 00Fh,05Ch,0FCh ; subps	xmm7, xmm4
 db 00Fh,059h,09Ch,024h,0F0h,000h,000h,000h ; mulps	xmm3, xmmword ptr [esp + 0xf0]
 db 00Fh,059h,08Ch,024h,0E0h,000h,000h,000h ; mulps	xmm1, xmmword ptr [esp + 0xe0]
 db 00Fh,058h,0CBh ; addps	xmm1, xmm3
 db 00Fh,059h,094h,024h,0A0h,000h,000h,000h ; mulps	xmm2, xmmword ptr [esp + 0xa0]
 db 00Fh,058h,0D1h ; addps	xmm2, xmm1
 db 00Fh,059h,0D7h ; mulps	xmm2, xmm7
 db 00Fh,054h,0F5h ; andps	xmm6, xmm5
 db 00Fh,028h,08Fh,020h,023h,000h,000h ; movaps	xmm1, xmmword ptr [edi + 0x2320]
 db 00Fh,0C2h,0CAh,001h ; cmpltps	xmm1, xmm2
 db 00Fh,054h,0F1h ; andps	xmm6, xmm1
 db 00Fh,050h,0C6h ; movmskps	eax, xmm6
 db 085h,0C0h ; test	eax, eax
 db 074h,03Eh ; je	0x620 <_tnk_splight_b+0x620>
 db 00Fh,054h,0D6h ; andps	xmm2, xmm6
 db 08Bh,087h,098h,014h,000h,000h ; mov	eax, dword ptr [edi + 0x1498]
 db 083h,0F8h,003h ; cmp	eax, 0x3
 db 00Fh,028h,06Ch,024h,070h ; movaps	xmm5, xmmword ptr [esp + 0x70]
 db 074h,039h ; je	0x62e <_tnk_splight_b+0x62e>
 db 00Fh,028h,03Ch,024h ; movaps	xmm7, xmmword ptr [esp]
 db 00Fh,028h,0CFh ; movaps	xmm1, xmm7
 db 083h,0F8h,002h ; cmp	eax, 0x2
 db 00Fh,084h,0A1h,002h,000h,000h ; je	0x8a6 <_tnk_splight_b+0x8a6>
 db 00Fh,05Dh,0D7h ; minps	xmm2, xmm7
 db 083h,0F8h,001h ; cmp	eax, 0x1
 db 00Fh,085h,08Dh,000h,000h,000h ; jne	0x69e <_tnk_splight_b+0x69e>
 db 00Fh,028h,0CAh ; movaps	xmm1, xmm2
 db 0E9h,08Dh,002h,000h,000h ; jmp	0x8a6 <_tnk_splight_b+0x8a6>
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 00Fh,028h,06Ch,024h,070h ; movaps	xmm5, xmmword ptr [esp + 0x70]
 db 00Fh,028h,03Ch,024h ; movaps	xmm7, xmmword ptr [esp]
 db 0E9h,0F0h,002h,000h,000h ; jmp	0x91e <_tnk_splight_b+0x91e>
 db 08Bh,08Fh,0D4h,022h,000h,000h ; mov	ecx, dword ptr [edi + 0x22d4]
 db 00Fh,028h,03Ch,024h ; movaps	xmm7, xmmword ptr [esp]
 db 00Fh,05Dh,0D7h ; minps	xmm2, xmm7
 db 083h,0F9h,001h ; cmp	ecx, 0x1
 db 083h,0D1h,000h ; adc	ecx, 0x0
 db 00Fh,028h,0CAh ; movaps	xmm1, xmm2
 db 0F6h,0C1h,001h ; test	cl, 0x1
 db 075h,015h ; jne	0x65e <_tnk_splight_b+0x65e>
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 00Fh,059h,0C9h ; mulps	xmm1, xmm1
 db 089h,0C8h ; mov	eax, ecx
 db 0D1h,0E8h ; shr	eax
 db 0F6h,0C1h,002h ; test	cl, 0x2
 db 089h,0C1h ; mov	ecx, eax
 db 074h,0F2h ; je	0x650 <_tnk_splight_b+0x650>
 db 00Fh,028h,0C1h ; movaps	xmm0, xmm1
 db 0EBh,015h ; jmp	0x678 <_tnk_splight_b+0x678>
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 089h,0D9h ; mov	ecx, ebx
 db 00Fh,059h,0C0h ; mulps	xmm0, xmm0
 db 00Fh,059h,0C8h ; mulps	xmm1, xmm0
 db 083h,0F9h,002h ; cmp	ecx, 0x2
 db 00Fh,082h,025h,002h,000h,000h ; jb	0x8a6 <_tnk_splight_b+0x8a6>
 db 089h,0CBh ; mov	ebx, ecx
 db 0D1h,0EBh ; shr	ebx
 db 0F6h,0C1h,002h ; test	cl, 0x2
 db 075h,0E6h ; jne	0x670 <_tnk_splight_b+0x670>
 db 089h,0D9h ; mov	ecx, ebx
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 00Fh,059h,0C0h ; mulps	xmm0, xmm0
 db 0D1h,0E9h ; shr	ecx
 db 0F6h,0C3h,002h ; test	bl, 0x2
 db 089h,0CBh ; mov	ebx, ecx
 db 074h,0F4h ; je	0x690 <_tnk_splight_b+0x690>
 db 0EBh,0D4h ; jmp	0x672 <_tnk_splight_b+0x672>
 db 00Fh,028h,08Fh,0C0h,009h,000h,000h ; movaps	xmm1, xmmword ptr [edi + 0x9c0]
 db 00Fh,028h,0DAh ; movaps	xmm3, xmm2
 db 00Fh,0C2h,05Ch,024h,050h,001h ; cmpltps	xmm3, xmmword ptr [esp + 0x50]
 db 00Fh,05Bh,0E1h ; cvtdq2ps	xmm4, xmm1
 db 066h,00Fh,072h,0F1h,017h ; pslld	xmm1, 0x17
 db 066h,00Fh,0FEh,0CFh ; paddd	xmm1, xmm7
 db 00Fh,059h,0CAh ; mulps	xmm1, xmm2
 db 00Fh,054h,0CBh ; andps	xmm1, xmm3
 db 00Fh,028h,0C3h ; movaps	xmm0, xmm3
 db 00Fh,055h,0C2h ; andnps	xmm0, xmm2
 db 00Fh,056h,0C1h ; orps	xmm0, xmm1
 db 00Fh,029h,05Ch,024h,050h ; movaps	xmmword ptr [esp + 0x50], xmm3
 db 00Fh,054h,0E3h ; andps	xmm4, xmm3
 db 00Fh,029h,064h,024h,030h ; movaps	xmmword ptr [esp + 0x30], xmm4
 db 00Fh,028h,0DFh ; movaps	xmm3, xmm7
 db 00Fh,028h,0E0h ; movaps	xmm4, xmm0
 db 066h,00Fh,072h,0D4h,017h ; psrld	xmm4, 0x17
 db 066h,00Fh,06Fh,08Fh,050h,009h,000h,000h ; movdqa	xmm1, xmmword ptr [edi + 0x950]
 db 066h,00Fh,07Fh,04Ch,024h,040h ; movdqa	xmmword ptr [esp + 0x40], xmm1
 db 066h,00Fh,0FAh,0E1h ; psubd	xmm4, xmm1
 db 00Fh,054h,087h,080h,014h,000h,000h ; andps	xmm0, xmmword ptr [edi + 0x1480]
 db 00Fh,056h,0C7h ; orps	xmm0, xmm7
 db 00Fh,028h,08Fh,070h,014h,000h,000h ; movaps	xmm1, xmmword ptr [edi + 0x1470]
 db 00Fh,0C2h,0C8h,001h ; cmpltps	xmm1, xmm0
 db 00Fh,028h,07Ch,024h,060h ; movaps	xmm7, xmmword ptr [esp + 0x60]
 db 00Fh,059h,0F8h ; mulps	xmm7, xmm0
 db 00Fh,054h,0F9h ; andps	xmm7, xmm1
 db 00Fh,028h,0E9h ; movaps	xmm5, xmm1
 db 00Fh,055h,0E8h ; andnps	xmm5, xmm0
 db 00Fh,056h,0EFh ; orps	xmm5, xmm7
 db 00Fh,05Bh,0E4h ; cvtdq2ps	xmm4, xmm4
 db 00Fh,028h,0FBh ; movaps	xmm7, xmm3
 db 00Fh,058h,0FDh ; addps	xmm7, xmm5
 db 00Fh,053h,0C7h ; rcpps	xmm0, xmm7
 db 00Fh,05Ch,0EBh ; subps	xmm5, xmm3
 db 00Fh,059h,0F8h ; mulps	xmm7, xmm0
 db 00Fh,059h,0F8h ; mulps	xmm7, xmm0
 db 00Fh,058h,0C0h ; addps	xmm0, xmm0
 db 00Fh,05Ch,0C7h ; subps	xmm0, xmm7
 db 00Fh,059h,0C5h ; mulps	xmm0, xmm5
 db 00Fh,028h,0F8h ; movaps	xmm7, xmm0
 db 00Fh,059h,0F8h ; mulps	xmm7, xmm0
 db 00Fh,028h,0AFh,060h,014h,000h,000h ; movaps	xmm5, xmmword ptr [edi + 0x1460]
 db 00Fh,059h,0EFh ; mulps	xmm5, xmm7
 db 00Fh,058h,0AFh,050h,014h,000h,000h ; addps	xmm5, xmmword ptr [edi + 0x1450]
 db 00Fh,054h,0CBh ; andps	xmm1, xmm3
 db 00Fh,059h,0EFh ; mulps	xmm5, xmm7
 db 00Fh,058h,0AFh,040h,014h,000h,000h ; addps	xmm5, xmmword ptr [edi + 0x1440]
 db 00Fh,058h,0CCh ; addps	xmm1, xmm4
 db 00Fh,059h,0EFh ; mulps	xmm5, xmm7
 db 00Fh,058h,0AFh,030h,014h,000h,000h ; addps	xmm5, xmmword ptr [edi + 0x1430]
 db 00Fh,05Ch,04Ch,024h,030h ; subps	xmm1, xmmword ptr [esp + 0x30]
 db 00Fh,059h,0EFh ; mulps	xmm5, xmm7
 db 00Fh,058h,0EBh ; addps	xmm5, xmm3
 db 00Fh,058h,0C0h ; addps	xmm0, xmm0
 db 00Fh,059h,0C5h ; mulps	xmm0, xmm5
 db 00Fh,028h,09Fh,0B0h,008h,000h,000h ; movaps	xmm3, xmmword ptr [edi + 0x8b0]
 db 00Fh,028h,0A7h,020h,009h,000h,000h ; movaps	xmm4, xmmword ptr [edi + 0x920]
 db 00Fh,059h,0CBh ; mulps	xmm1, xmm3
 db 00Fh,058h,0C8h ; addps	xmm1, xmm0
 db 00Fh,028h,087h,020h,014h,000h,000h ; movaps	xmm0, xmmword ptr [edi + 0x1420]
 db 00Fh,029h,044h,024h,060h ; movaps	xmmword ptr [esp + 0x60], xmm0
 db 00Fh,059h,0C8h ; mulps	xmm1, xmm0
 db 00Fh,028h,0ECh ; movaps	xmm5, xmm4
 db 00Fh,0C2h,0E9h,001h ; cmpltps	xmm5, xmm1
 db 00Fh,050h,0C5h ; movmskps	eax, xmm5
 db 00Fh,028h,044h,024h,020h ; movaps	xmm0, xmmword ptr [esp + 0x20]
 db 085h,0C0h ; test	eax, eax
 db 00Fh,084h,0BAh,000h,000h,000h ; je	0x870 <_tnk_splight_b+0x870>
 db 00Fh,028h,07Ch,024h,020h ; movaps	xmm7, xmmword ptr [esp + 0x20]
 db 00Fh,0C2h,0F9h,002h ; cmpleps	xmm7, xmm1
 db 00Fh,050h,0C7h ; movmskps	eax, xmm7
 db 00Fh,028h,004h,024h ; movaps	xmm0, xmmword ptr [esp]
 db 083h,0F8h,00Fh ; cmp	eax, 0xf
 db 00Fh,084h,0A1h,000h,000h,000h ; je	0x870 <_tnk_splight_b+0x870>
 db 00Fh,029h,04Ch,024h,030h ; movaps	xmmword ptr [esp + 0x30], xmm1
 db 00Fh,05Fh,0CCh ; maxps	xmm1, xmm4
 db 00Fh,05Dh,04Ch,024h,020h ; minps	xmm1, xmmword ptr [esp + 0x20]
 db 00Fh,059h,08Fh,090h,008h,000h,000h ; mulps	xmm1, xmmword ptr [edi + 0x890]
 db 0F3h,00Fh,05Bh,0E1h ; cvttps2dq	xmm4, xmm1
 db 00Fh,05Bh,0C4h ; cvtdq2ps	xmm0, xmm4
 db 00Fh,029h,084h,024h,010h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x110], xmm0
 db 00Fh,028h,0C1h ; movaps	xmm0, xmm1
 db 00Fh,0C2h,084h,024h,010h,001h,000h,000h,001h ; cmpltps	xmm0, xmmword ptr [esp + 0x110]
 db 066h,00Fh,0FEh,0C4h ; paddd	xmm0, xmm4
 db 00Fh,05Bh,0E0h ; cvtdq2ps	xmm4, xmm0
 db 00Fh,05Ch,0CCh ; subps	xmm1, xmm4
 db 00Fh,028h,0A7h,000h,009h,000h,000h ; movaps	xmm4, xmmword ptr [edi + 0x900]
 db 00Fh,059h,0E1h ; mulps	xmm4, xmm1
 db 00Fh,058h,0A7h,0F0h,008h,000h,000h ; addps	xmm4, xmmword ptr [edi + 0x8f0]
 db 00Fh,059h,0E1h ; mulps	xmm4, xmm1
 db 00Fh,058h,0A7h,0E0h,008h,000h,000h ; addps	xmm4, xmmword ptr [edi + 0x8e0]
 db 00Fh,059h,0E1h ; mulps	xmm4, xmm1
 db 00Fh,058h,0A7h,0D0h,008h,000h,000h ; addps	xmm4, xmmword ptr [edi + 0x8d0]
 db 00Fh,059h,0E1h ; mulps	xmm4, xmm1
 db 00Fh,058h,0A7h,0C0h,008h,000h,000h ; addps	xmm4, xmmword ptr [edi + 0x8c0]
 db 00Fh,059h,0E1h ; mulps	xmm4, xmm1
 db 00Fh,058h,0DCh ; addps	xmm3, xmm4
 db 00Fh,059h,0D9h ; mulps	xmm3, xmm1
 db 066h,00Fh,0FEh,044h,024h,040h ; paddd	xmm0, xmmword ptr [esp + 0x40]
 db 00Fh,058h,09Fh,0A0h,008h,000h,000h ; addps	xmm3, xmmword ptr [edi + 0x8a0]
 db 066h,00Fh,072h,0F0h,017h ; pslld	xmm0, 0x17
 db 00Fh,059h,0C3h ; mulps	xmm0, xmm3
 db 00Fh,028h,04Ch,024h,030h ; movaps	xmm1, xmmword ptr [esp + 0x30]
 db 00Fh,0C2h,04Ch,024h,020h,001h ; cmpltps	xmm1, xmmword ptr [esp + 0x20]
 db 00Fh,054h,0E9h ; andps	xmm5, xmm1
 db 00Fh,054h,0E8h ; andps	xmm5, xmm0
 db 00Fh,054h,03Ch,024h ; andps	xmm7, xmmword ptr [esp]
 db 00Fh,056h,0FDh ; orps	xmm7, xmm5
 db 00Fh,028h,0C7h ; movaps	xmm0, xmm7
 db 00Fh,028h,03Ch,024h ; movaps	xmm7, xmmword ptr [esp]
 db 00Fh,028h,0CFh ; movaps	xmm1, xmm7
 db 00Fh,0C2h,04Ch,024h,060h,002h ; cmpleps	xmm1, xmmword ptr [esp + 0x60]
 db 00Fh,054h,04Ch,024h,050h ; andps	xmm1, xmmword ptr [esp + 0x50]
 db 00Fh,028h,0DFh ; movaps	xmm3, xmm7
 db 00Fh,0C2h,0DAh,002h ; cmpleps	xmm3, xmm2
 db 00Fh,0C2h,054h,024h,020h,002h ; cmpleps	xmm2, xmmword ptr [esp + 0x20]
 db 00Fh,056h,0D1h ; orps	xmm2, xmm1
 db 00Fh,056h,0D3h ; orps	xmm2, xmm3
 db 00Fh,054h,0DFh ; andps	xmm3, xmm7
 db 00Fh,055h,0D0h ; andnps	xmm2, xmm0
 db 00Fh,056h,0D3h ; orps	xmm2, xmm3
 db 00Fh,028h,0CAh ; movaps	xmm1, xmm2
 db 00Fh,028h,06Ch,024h,070h ; movaps	xmm5, xmmword ptr [esp + 0x70]
 db 00Fh,059h,0CFh ; mulps	xmm1, xmm7
 db 00Fh,054h,0CEh ; andps	xmm1, xmm6
 db 08Dh,004h,052h ; lea	eax, [edx + 2*edx]
 db 0C1h,0E0h,004h ; shl	eax, 0x4
 db 00Fh,028h,084h,007h,020h,011h,000h,000h ; movaps	xmm0, xmmword ptr [edi + eax + 0x1120]
 db 00Fh,059h,0C1h ; mulps	xmm0, xmm1
 db 00Fh,028h,094h,024h,080h,000h,000h,000h ; movaps	xmm2, xmmword ptr [esp + 0x80]
 db 00Fh,058h,0D0h ; addps	xmm2, xmm0
 db 00Fh,029h,094h,024h,080h,000h,000h,000h ; movaps	xmmword ptr [esp + 0x80], xmm2
 db 00Fh,029h,097h,0E0h,022h,000h,000h ; movaps	xmmword ptr [edi + 0x22e0], xmm2
 db 00Fh,028h,084h,007h,030h,011h,000h,000h ; movaps	xmm0, xmmword ptr [edi + eax + 0x1130]
 db 00Fh,059h,0C1h ; mulps	xmm0, xmm1
 db 00Fh,028h,094h,024h,0C0h,000h,000h,000h ; movaps	xmm2, xmmword ptr [esp + 0xc0]
 db 00Fh,058h,0D0h ; addps	xmm2, xmm0
 db 00Fh,029h,094h,024h,0C0h,000h,000h,000h ; movaps	xmmword ptr [esp + 0xc0], xmm2
 db 00Fh,029h,097h,0F0h,022h,000h,000h ; movaps	xmmword ptr [edi + 0x22f0], xmm2
 db 00Fh,059h,08Ch,007h,040h,011h,000h,000h ; mulps	xmm1, xmmword ptr [edi + eax + 0x1140]
 db 00Fh,028h,084h,024h,0D0h,000h,000h,000h ; movaps	xmm0, xmmword ptr [esp + 0xd0]
 db 00Fh,058h,0C1h ; addps	xmm0, xmm1
 db 00Fh,029h,084h,024h,0D0h,000h,000h,000h ; movaps	xmmword ptr [esp + 0xd0], xmm0
 db 00Fh,029h,087h,000h,023h,000h,000h ; movaps	xmmword ptr [edi + 0x2300], xmm0
 db 00Fh,028h,074h,024h,020h ; movaps	xmm6, xmmword ptr [esp + 0x20]
 db 0E9h,0B1h,0FBh,0FFh,0FFh ; jmp	0x4d9 <_tnk_splight_b+0x4d9>
 db 00Fh,028h,03Ch,024h ; movaps	xmm7, xmmword ptr [esp]
 db 08Bh,087h,090h,00Ah,000h,000h ; mov	eax, dword ptr [edi + 0xa90]
 db 085h,0C0h ; test	eax, eax
 db 00Fh,084h,0BAh,00Ah,000h,000h ; je	0x13f4 <_tnk_splight_b+0x13f4>
 db 08Bh,097h,0E8h,023h,000h,000h ; mov	edx, dword ptr [edi + 0x23e8]
 db 031h,0C9h ; xor	ecx, ecx
 db 089h,084h,024h,0D0h,000h,000h,000h ; mov	dword ptr [esp + 0xd0], eax
 db 089h,094h,024h,0C0h,000h,000h,000h ; mov	dword ptr [esp + 0xc0], edx
 db 0EBh,027h ; jmp	0x979 <_tnk_splight_b+0x979>
 db 08Bh,084h,024h,0D0h,000h,000h,000h ; mov	eax, dword ptr [esp + 0xd0]
 db 08Bh,094h,024h,0C0h,000h,000h,000h ; mov	edx, dword ptr [esp + 0xc0]
 db 00Fh,028h,06Ch,024h,070h ; movaps	xmm5, xmmword ptr [esp + 0x70]
 db 00Fh,028h,03Ch,024h ; movaps	xmm7, xmmword ptr [esp]
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 041h ; inc	ecx
 db 039h,0C1h ; cmp	ecx, eax
 db 00Fh,084h,07Bh,00Ah,000h,000h ; je	0x13f4 <_tnk_splight_b+0x13f4>
 db 0BEh,001h,000h,000h,000h ; mov	esi, 0x1
 db 0D3h,0E6h ; shl	esi, cl
 db 00Fh,0A3h,0CAh ; bt	edx, ecx
 db 072h,0EBh ; jb	0x970 <_tnk_splight_b+0x970>
 db 08Dh,014h,049h ; lea	edx, [ecx + 2*ecx]
 db 0C1h,0E2h,004h ; shl	edx, 0x4
 db 00Fh,028h,0A4h,017h,0A0h,00Ah,000h,000h ; movaps	xmm4, xmmword ptr [edi + edx + 0xaa0]
 db 00Fh,028h,0B4h,017h,0B0h,00Ah,000h,000h ; movaps	xmm6, xmmword ptr [edi + edx + 0xab0]
 db 00Fh,05Ch,0A4h,024h,0C0h,001h,000h,000h ; subps	xmm4, xmmword ptr [esp + 0x1c0]
 db 00Fh,05Ch,0B4h,024h,0B0h,001h,000h,000h ; subps	xmm6, xmmword ptr [esp + 0x1b0]
 db 00Fh,028h,094h,017h,0C0h,00Ah,000h,000h ; movaps	xmm2, xmmword ptr [edi + edx + 0xac0]
 db 00Fh,05Ch,094h,024h,080h,001h,000h,000h ; subps	xmm2, xmmword ptr [esp + 0x180]
 db 00Fh,028h,0C4h ; movaps	xmm0, xmm4
 db 00Fh,059h,0C4h ; mulps	xmm0, xmm4
 db 00Fh,028h,0CEh ; movaps	xmm1, xmm6
 db 00Fh,059h,0CEh ; mulps	xmm1, xmm6
 db 00Fh,058h,0C8h ; addps	xmm1, xmm0
 db 00Fh,029h,054h,024h,020h ; movaps	xmmword ptr [esp + 0x20], xmm2
 db 00Fh,028h,0C2h ; movaps	xmm0, xmm2
 db 00Fh,059h,0C2h ; mulps	xmm0, xmm2
 db 00Fh,058h,0C1h ; addps	xmm0, xmm1
 db 00Fh,052h,0D0h ; rsqrtps	xmm2, xmm0
 db 00Fh,028h,0CAh ; movaps	xmm1, xmm2
 db 00Fh,059h,0C8h ; mulps	xmm1, xmm0
 db 00Fh,059h,0CAh ; mulps	xmm1, xmm2
 db 00Fh,05Ch,0CFh ; subps	xmm1, xmm7
 db 00Fh,028h,09Fh,080h,008h,000h,000h ; movaps	xmm3, xmmword ptr [edi + 0x880]
 db 00Fh,029h,09Ch,024h,090h,000h,000h,000h ; movaps	xmmword ptr [esp + 0x90], xmm3
 db 00Fh,059h,0CBh ; mulps	xmm1, xmm3
 db 00Fh,059h,0CAh ; mulps	xmm1, xmm2
 db 00Fh,05Ch,0D1h ; subps	xmm2, xmm1
 db 00Fh,028h,0BFh,070h,029h,000h,000h ; movaps	xmm7, xmmword ptr [edi + 0x2970]
 db 00Fh,028h,0DFh ; movaps	xmm3, xmm7
 db 00Fh,0C2h,0D8h,001h ; cmpltps	xmm3, xmm0
 db 00Fh,028h,0C8h ; movaps	xmm1, xmm0
 db 00Fh,0C2h,0CDh,003h ; cmpunordps	xmm1, xmm5
 db 00Fh,056h,0CBh ; orps	xmm1, xmm3
 db 00Fh,059h,0C2h ; mulps	xmm0, xmm2
 db 00Fh,054h,0C1h ; andps	xmm0, xmm1
 db 089h,0C8h ; mov	eax, ecx
 db 0C1h,0E0h,006h ; shl	eax, 0x6
 db 00Fh,028h,0D8h ; movaps	xmm3, xmm0
 db 00Fh,0C2h,09Ch,007h,020h,00Ch,000h,000h,002h ; cmpleps	xmm3, xmmword ptr [edi + eax + 0xc20]
 db 00Fh,050h,0DBh ; movmskps	ebx, xmm3
 db 085h,0DBh ; test	ebx, ebx
 db 00Fh,084h,019h,0FFh,0FFh,0FFh ; je	0x952 <_tnk_splight_b+0x952>
 db 00Fh,054h,0D1h ; andps	xmm2, xmm1
 db 00Fh,059h,0E2h ; mulps	xmm4, xmm2
 db 00Fh,059h,0F2h ; mulps	xmm6, xmm2
 db 00Fh,028h,08Ch,007h,040h,00Ch,000h,000h ; movaps	xmm1, xmmword ptr [edi + eax + 0xc40]
 db 00Fh,059h,0C8h ; mulps	xmm1, xmm0
 db 00Fh,058h,08Ch,007h,030h,00Ch,000h,000h ; addps	xmm1, xmmword ptr [edi + eax + 0xc30]
 db 00Fh,028h,06Ch,024h,020h ; movaps	xmm5, xmmword ptr [esp + 0x20]
 db 00Fh,059h,0EAh ; mulps	xmm5, xmm2
 db 00Fh,029h,06Ch,024h,020h ; movaps	xmmword ptr [esp + 0x20], xmm5
 db 00Fh,028h,094h,007h,050h,00Ch,000h,000h ; movaps	xmm2, xmmword ptr [edi + eax + 0xc50]
 db 00Fh,059h,0D0h ; mulps	xmm2, xmm0
 db 00Fh,059h,0D0h ; mulps	xmm2, xmm0
 db 00Fh,058h,0D1h ; addps	xmm2, xmm1
 db 00Fh,029h,07Ch,024h,060h ; movaps	xmmword ptr [esp + 0x60], xmm7
 db 00Fh,0C2h,0FAh,001h ; cmpltps	xmm7, xmm2
 db 00Fh,028h,0C2h ; movaps	xmm0, xmm2
 db 00Fh,028h,06Ch,024h,070h ; movaps	xmm5, xmmword ptr [esp + 0x70]
 db 00Fh,0C2h,0C5h,003h ; cmpunordps	xmm0, xmm5
 db 00Fh,056h,0C7h ; orps	xmm0, xmm7
 db 00Fh,053h,0CAh ; rcpps	xmm1, xmm2
 db 00Fh,059h,0D1h ; mulps	xmm2, xmm1
 db 00Fh,028h,03Ch,024h ; movaps	xmm7, xmmword ptr [esp]
 db 00Fh,05Ch,0D7h ; subps	xmm2, xmm7
 db 00Fh,059h,0D1h ; mulps	xmm2, xmm1
 db 00Fh,05Ch,0CAh ; subps	xmm1, xmm2
 db 00Fh,054h,0C8h ; andps	xmm1, xmm0
 db 00Fh,055h,0C7h ; andnps	xmm0, xmm7
 db 00Fh,056h,0C1h ; orps	xmm0, xmm1
 db 00Fh,028h,0CBh ; movaps	xmm1, xmm3
 db 00Fh,054h,0C8h ; andps	xmm1, xmm0
 db 00Fh,0C2h,0C5h,007h ; cmpordps	xmm0, xmm5
 db 00Fh,054h,0C1h ; andps	xmm0, xmm1
 db 083h,0BCh,08Fh,050h,01Fh,000h,000h,000h ; cmp	dword ptr [edi + 4*ecx + 0x1f50], 0x0
 db 00Fh,029h,0A4h,024h,080h,000h,000h,000h ; movaps	xmmword ptr [esp + 0x80], xmm4
 db 00Fh,084h,0FBh,003h,000h,000h ; je	0xec5 <_tnk_splight_b+0xec5>
 db 00Fh,029h,05Ch,024h,030h ; movaps	xmmword ptr [esp + 0x30], xmm3
 db 00Fh,028h,0BCh,017h,010h,021h,000h,000h ; movaps	xmm7, xmmword ptr [edi + edx + 0x2110]
 db 00Fh,028h,0DEh ; movaps	xmm3, xmm6
 db 00Fh,057h,0F6h ; xorps	xmm6, xmm6
 db 00Fh,028h,08Ch,017h,090h,01Fh,000h,000h ; movaps	xmm1, xmmword ptr [edi + edx + 0x1f90]
 db 00Fh,059h,0CCh ; mulps	xmm1, xmm4
 db 00Fh,028h,094h,017h,0A0h,01Fh,000h,000h ; movaps	xmm2, xmmword ptr [edi + edx + 0x1fa0]
 db 00Fh,059h,0D3h ; mulps	xmm2, xmm3
 db 00Fh,058h,0D1h ; addps	xmm2, xmm1
 db 00Fh,028h,08Ch,017h,0B0h,01Fh,000h,000h ; movaps	xmm1, xmmword ptr [edi + edx + 0x1fb0]
 db 00Fh,059h,04Ch,024h,020h ; mulps	xmm1, xmmword ptr [esp + 0x20]
 db 00Fh,058h,0CAh ; addps	xmm1, xmm2
 db 00Fh,029h,074h,024h,040h ; movaps	xmmword ptr [esp + 0x40], xmm6
 db 00Fh,05Ch,0F1h ; subps	xmm6, xmm1
 db 00Fh,028h,0EFh ; movaps	xmm5, xmm7
 db 00Fh,0C2h,0EEh,001h ; cmpltps	xmm5, xmm6
 db 00Fh,050h,0C5h ; movmskps	eax, xmm5
 db 085h,0C0h ; test	eax, eax
 db 00Fh,029h,05Ch,024h,050h ; movaps	xmmword ptr [esp + 0x50], xmm3
 db 074h,079h ; je	0xb9a <_tnk_splight_b+0xb9a>
 db 00Fh,028h,0A4h,017h,020h,021h,000h,000h ; movaps	xmm4, xmmword ptr [edi + edx + 0x2120]
 db 00Fh,028h,0D6h ; movaps	xmm2, xmm6
 db 00Fh,0C2h,0D4h,001h ; cmpltps	xmm2, xmm4
 db 00Fh,028h,0CDh ; movaps	xmm1, xmm5
 db 00Fh,029h,094h,024h,010h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x110], xmm2
 db 00Fh,054h,0CAh ; andps	xmm1, xmm2
 db 00Fh,050h,0C1h ; movmskps	eax, xmm1
 db 085h,0C0h ; test	eax, eax
 db 074h,055h ; je	0xb9a <_tnk_splight_b+0xb9a>
 db 00Fh,028h,0D6h ; movaps	xmm2, xmm6
 db 00Fh,05Ch,0D7h ; subps	xmm2, xmm7
 db 00Fh,029h,0A4h,024h,030h,002h,000h,000h ; movaps	xmmword ptr [esp + 0x230], xmm4
 db 00Fh,028h,0CCh ; movaps	xmm1, xmm4
 db 00Fh,05Ch,0CFh ; subps	xmm1, xmm7
 db 00Fh,05Eh,0D1h ; divps	xmm2, xmm1
 db 08Bh,084h,08Fh,070h,01Fh,000h,000h ; mov	eax, dword ptr [edi + 4*ecx + 0x1f70]
 db 083h,0F8h,003h ; cmp	eax, 0x3
 db 00Fh,029h,0ACh,024h,0A0h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x1a0], xmm5
 db 074h,03Eh ; je	0xbae <_tnk_splight_b+0xbae>
 db 00Fh,028h,024h,024h ; movaps	xmm4, xmmword ptr [esp]
 db 083h,0F8h,002h ; cmp	eax, 0x2
 db 00Fh,028h,05Ch,024h,030h ; movaps	xmm3, xmmword ptr [esp + 0x30]
 db 00Fh,084h,015h,003h,000h,000h ; je	0xe97 <_tnk_splight_b+0xe97>
 db 00Fh,028h,024h,024h ; movaps	xmm4, xmmword ptr [esp]
 db 00Fh,05Dh,0D4h ; minps	xmm2, xmm4
 db 083h,0F8h,001h ; cmp	eax, 0x1
 db 00Fh,085h,08Ch,000h,000h,000h ; jne	0xc1e <_tnk_splight_b+0xc1e>
 db 00Fh,028h,0E2h ; movaps	xmm4, xmm2
 db 0E9h,0FDh,002h,000h,000h ; jmp	0xe97 <_tnk_splight_b+0xe97>
 db 00Fh,028h,03Ch,024h ; movaps	xmm7, xmmword ptr [esp]
 db 00Fh,054h,0EFh ; andps	xmm5, xmm7
 db 00Fh,028h,0F5h ; movaps	xmm6, xmm5
 db 00Fh,028h,05Ch,024h,030h ; movaps	xmm3, xmmword ptr [esp + 0x30]
 db 0E9h,00Fh,003h,000h,000h ; jmp	0xebd <_tnk_splight_b+0xebd>
 db 08Bh,087h,0D4h,022h,000h,000h ; mov	eax, dword ptr [edi + 0x22d4]
 db 00Fh,05Dh,014h,024h ; minps	xmm2, xmmword ptr [esp]
 db 083h,0F8h,001h ; cmp	eax, 0x1
 db 083h,0D0h,000h ; adc	eax, 0x0
 db 00Fh,028h,0E2h ; movaps	xmm4, xmm2
 db 0A8h,001h ; test	al, 0x1
 db 075h,018h ; jne	0xbdd <_tnk_splight_b+0xbdd>
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 00Fh,059h,0E4h ; mulps	xmm4, xmm4
 db 089h,0C3h ; mov	ebx, eax
 db 0D1h,0EBh ; shr	ebx
 db 0A8h,002h ; test	al, 0x2
 db 089h,0D8h ; mov	eax, ebx
 db 074h,0F3h ; je	0xbd0 <_tnk_splight_b+0xbd0>
 db 00Fh,028h,0ECh ; movaps	xmm5, xmm4
 db 083h,0F8h,002h ; cmp	eax, 0x2
 db 00Fh,028h,05Ch,024h,030h ; movaps	xmm3, xmmword ptr [esp + 0x30]
 db 073h,017h ; jae	0xc01 <_tnk_splight_b+0xc01>
 db 0E9h,0A8h,002h,000h,000h ; jmp	0xe97 <_tnk_splight_b+0xe97>
 db 090h ; nop
 db 089h,0D8h ; mov	eax, ebx
 db 00Fh,059h,0EDh ; mulps	xmm5, xmm5
 db 00Fh,059h,0E5h ; mulps	xmm4, xmm5
 db 083h,0F8h,002h ; cmp	eax, 0x2
 db 00Fh,082h,096h,002h,000h,000h ; jb	0xe97 <_tnk_splight_b+0xe97>
 db 089h,0C3h ; mov	ebx, eax
 db 0D1h,0EBh ; shr	ebx
 db 0A8h,002h ; test	al, 0x2
 db 075h,0E7h ; jne	0xbf0 <_tnk_splight_b+0xbf0>
 db 089h,0D8h ; mov	eax, ebx
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 00Fh,059h,0EDh ; mulps	xmm5, xmm5
 db 0D1h,0E8h ; shr	eax
 db 0F6h,0C3h,002h ; test	bl, 0x2
 db 089h,0C3h ; mov	ebx, eax
 db 074h,0F4h ; je	0xc10 <_tnk_splight_b+0xc10>
 db 0EBh,0D4h ; jmp	0xbf2 <_tnk_splight_b+0xbf2>
 db 00Fh,028h,08Fh,0C0h,009h,000h,000h ; movaps	xmm1, xmmword ptr [edi + 0x9c0]
 db 00Fh,028h,0FAh ; movaps	xmm7, xmm2
 db 00Fh,0C2h,07Ch,024h,060h,001h ; cmpltps	xmm7, xmmword ptr [esp + 0x60]
 db 00Fh,05Bh,0E9h ; cvtdq2ps	xmm5, xmm1
 db 00Fh,029h,0ACh,024h,000h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x100], xmm5
 db 066h,00Fh,072h,0F1h,017h ; pslld	xmm1, 0x17
 db 066h,00Fh,0FEh,0CCh ; paddd	xmm1, xmm4
 db 00Fh,059h,0CAh ; mulps	xmm1, xmm2
 db 00Fh,054h,0CFh ; andps	xmm1, xmm7
 db 00Fh,028h,0EFh ; movaps	xmm5, xmm7
 db 00Fh,029h,094h,024h,020h,002h,000h,000h ; movaps	xmmword ptr [esp + 0x220], xmm2
 db 00Fh,055h,0EAh ; andnps	xmm5, xmm2
 db 00Fh,056h,0E9h ; orps	xmm5, xmm1
 db 00Fh,029h,0BCh,024h,010h,002h,000h,000h ; movaps	xmmword ptr [esp + 0x210], xmm7
 db 00Fh,028h,08Ch,024h,000h,001h,000h,000h ; movaps	xmm1, xmmword ptr [esp + 0x100]
 db 00Fh,054h,0CFh ; andps	xmm1, xmm7
 db 00Fh,029h,08Ch,024h,000h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x100], xmm1
 db 00Fh,028h,0CCh ; movaps	xmm1, xmm4
 db 00Fh,028h,0E5h ; movaps	xmm4, xmm5
 db 00Fh,054h,0AFh,080h,014h,000h,000h ; andps	xmm5, xmmword ptr [edi + 0x1480]
 db 066h,00Fh,072h,0D4h,017h ; psrld	xmm4, 0x17
 db 00Fh,056h,0E9h ; orps	xmm5, xmm1
 db 00Fh,028h,097h,070h,014h,000h,000h ; movaps	xmm2, xmmword ptr [edi + 0x1470]
 db 00Fh,0C2h,0D5h,001h ; cmpltps	xmm2, xmm5
 db 00Fh,028h,08Ch,024h,090h,000h,000h,000h ; movaps	xmm1, xmmword ptr [esp + 0x90]
 db 00Fh,059h,0CDh ; mulps	xmm1, xmm5
 db 00Fh,028h,0FAh ; movaps	xmm7, xmm2
 db 00Fh,055h,0FDh ; andnps	xmm7, xmm5
 db 066h,00Fh,06Fh,0AFh,050h,009h,000h,000h ; movdqa	xmm5, xmmword ptr [edi + 0x950]
 db 066h,00Fh,07Fh,0ACh,024h,000h,002h,000h,000h ; movdqa	xmmword ptr [esp + 0x200], xmm5
 db 066h,00Fh,0FAh,0E5h ; psubd	xmm4, xmm5
 db 00Fh,054h,0CAh ; andps	xmm1, xmm2
 db 00Fh,056h,0F9h ; orps	xmm7, xmm1
 db 00Fh,05Bh,0CCh ; cvtdq2ps	xmm1, xmm4
 db 00Fh,028h,02Ch,024h ; movaps	xmm5, xmmword ptr [esp]
 db 00Fh,054h,0D5h ; andps	xmm2, xmm5
 db 00Fh,058h,0D1h ; addps	xmm2, xmm1
 db 00Fh,05Ch,094h,024h,000h,001h,000h,000h ; subps	xmm2, xmmword ptr [esp + 0x100]
 db 00Fh,028h,0CDh ; movaps	xmm1, xmm5
 db 00Fh,058h,0CFh ; addps	xmm1, xmm7
 db 00Fh,053h,0E1h ; rcpps	xmm4, xmm1
 db 00Fh,05Ch,0FDh ; subps	xmm7, xmm5
 db 00Fh,059h,0CCh ; mulps	xmm1, xmm4
 db 00Fh,059h,0CCh ; mulps	xmm1, xmm4
 db 00Fh,058h,0E4h ; addps	xmm4, xmm4
 db 00Fh,05Ch,0E1h ; subps	xmm4, xmm1
 db 00Fh,059h,0E7h ; mulps	xmm4, xmm7
 db 00Fh,028h,0CCh ; movaps	xmm1, xmm4
 db 00Fh,059h,0CCh ; mulps	xmm1, xmm4
 db 00Fh,028h,0AFh,060h,014h,000h,000h ; movaps	xmm5, xmmword ptr [edi + 0x1460]
 db 00Fh,059h,0E9h ; mulps	xmm5, xmm1
 db 00Fh,058h,0AFh,050h,014h,000h,000h ; addps	xmm5, xmmword ptr [edi + 0x1450]
 db 00Fh,059h,0E9h ; mulps	xmm5, xmm1
 db 00Fh,058h,0AFh,040h,014h,000h,000h ; addps	xmm5, xmmword ptr [edi + 0x1440]
 db 00Fh,059h,0E9h ; mulps	xmm5, xmm1
 db 00Fh,058h,0AFh,030h,014h,000h,000h ; addps	xmm5, xmmword ptr [edi + 0x1430]
 db 00Fh,059h,0E9h ; mulps	xmm5, xmm1
 db 00Fh,058h,02Ch,024h ; addps	xmm5, xmmword ptr [esp]
 db 00Fh,058h,0E4h ; addps	xmm4, xmm4
 db 00Fh,059h,0E5h ; mulps	xmm4, xmm5
 db 00Fh,028h,08Fh,0B0h,008h,000h,000h ; movaps	xmm1, xmmword ptr [edi + 0x8b0]
 db 00Fh,028h,0BFh,020h,009h,000h,000h ; movaps	xmm7, xmmword ptr [edi + 0x920]
 db 00Fh,029h,08Ch,024h,000h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x100], xmm1
 db 00Fh,059h,0D1h ; mulps	xmm2, xmm1
 db 00Fh,058h,0D4h ; addps	xmm2, xmm4
 db 00Fh,028h,0ACh,017h,030h,021h,000h,000h ; movaps	xmm5, xmmword ptr [edi + edx + 0x2130]
 db 00Fh,059h,0D5h ; mulps	xmm2, xmm5
 db 00Fh,029h,0BCh,024h,090h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x190], xmm7
 db 00Fh,0C2h,0FAh,001h ; cmpltps	xmm7, xmm2
 db 00Fh,050h,0C7h ; movmskps	eax, xmm7
 db 085h,0C0h ; test	eax, eax
 db 00Fh,084h,0F2h,000h,000h,000h ; je	0xe58 <_tnk_splight_b+0xe58>
 db 00Fh,028h,064h,024h,040h ; movaps	xmm4, xmmword ptr [esp + 0x40]
 db 00Fh,0C2h,0E2h,002h ; cmpleps	xmm4, xmm2
 db 00Fh,029h,0A4h,024h,0F0h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x1f0], xmm4
 db 00Fh,050h,0C4h ; movmskps	eax, xmm4
 db 00Fh,028h,024h,024h ; movaps	xmm4, xmmword ptr [esp]
 db 083h,0F8h,00Fh ; cmp	eax, 0xf
 db 00Fh,084h,0D6h,000h,000h,000h ; je	0xe5d <_tnk_splight_b+0xe5d>
 db 00Fh,029h,094h,024h,0E0h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x1e0], xmm2
 db 00Fh,05Fh,094h,024h,090h,001h,000h,000h ; maxps	xmm2, xmmword ptr [esp + 0x190]
 db 00Fh,05Dh,054h,024h,040h ; minps	xmm2, xmmword ptr [esp + 0x40]
 db 00Fh,059h,097h,090h,008h,000h,000h ; mulps	xmm2, xmmword ptr [edi + 0x890]
 db 00Fh,029h,0BCh,024h,0D0h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x1d0], xmm7
 db 0F3h,00Fh,05Bh,0CAh ; cvttps2dq	xmm1, xmm2
 db 00Fh,029h,0ACh,024h,090h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x190], xmm5
 db 00Fh,05Bh,0E9h ; cvtdq2ps	xmm5, xmm1
 db 00Fh,028h,0E2h ; movaps	xmm4, xmm2
 db 00Fh,0C2h,0E5h,001h ; cmpltps	xmm4, xmm5
 db 066h,00Fh,0FEh,0E1h ; paddd	xmm4, xmm1
 db 00Fh,05Bh,0CCh ; cvtdq2ps	xmm1, xmm4
 db 00Fh,05Ch,0D1h ; subps	xmm2, xmm1
 db 00Fh,028h,0AFh,000h,009h,000h,000h ; movaps	xmm5, xmmword ptr [edi + 0x900]
 db 00Fh,059h,0EAh ; mulps	xmm5, xmm2
 db 00Fh,058h,0AFh,0F0h,008h,000h,000h ; addps	xmm5, xmmword ptr [edi + 0x8f0]
 db 00Fh,059h,0EAh ; mulps	xmm5, xmm2
 db 00Fh,058h,0AFh,0E0h,008h,000h,000h ; addps	xmm5, xmmword ptr [edi + 0x8e0]
 db 00Fh,059h,0EAh ; mulps	xmm5, xmm2
 db 00Fh,058h,0AFh,0D0h,008h,000h,000h ; addps	xmm5, xmmword ptr [edi + 0x8d0]
 db 00Fh,059h,0EAh ; mulps	xmm5, xmm2
 db 00Fh,058h,0AFh,0C0h,008h,000h,000h ; addps	xmm5, xmmword ptr [edi + 0x8c0]
 db 00Fh,059h,0EAh ; mulps	xmm5, xmm2
 db 00Fh,028h,08Ch,024h,000h,001h,000h,000h ; movaps	xmm1, xmmword ptr [esp + 0x100]
 db 00Fh,058h,0CDh ; addps	xmm1, xmm5
 db 00Fh,028h,0ACh,024h,090h,001h,000h,000h ; movaps	xmm5, xmmword ptr [esp + 0x190]
 db 00Fh,059h,0CAh ; mulps	xmm1, xmm2
 db 066h,00Fh,0FEh,0A4h,024h,000h,002h,000h,000h ; paddd	xmm4, xmmword ptr [esp + 0x200]
 db 00Fh,058h,08Fh,0A0h,008h,000h,000h ; addps	xmm1, xmmword ptr [edi + 0x8a0]
 db 066h,00Fh,072h,0F4h,017h ; pslld	xmm4, 0x17
 db 00Fh,059h,0E1h ; mulps	xmm4, xmm1
 db 00Fh,028h,08Ch,024h,0E0h,001h,000h,000h ; movaps	xmm1, xmmword ptr [esp + 0x1e0]
 db 00Fh,0C2h,04Ch,024h,040h,001h ; cmpltps	xmm1, xmmword ptr [esp + 0x40]
 db 00Fh,028h,094h,024h,0D0h,001h,000h,000h ; movaps	xmm2, xmmword ptr [esp + 0x1d0]
 db 00Fh,054h,0D1h ; andps	xmm2, xmm1
 db 00Fh,054h,0D4h ; andps	xmm2, xmm4
 db 00Fh,028h,0A4h,024h,0F0h,001h,000h,000h ; movaps	xmm4, xmmword ptr [esp + 0x1f0]
 db 00Fh,054h,024h,024h ; andps	xmm4, xmmword ptr [esp]
 db 00Fh,056h,0E2h ; orps	xmm4, xmm2
 db 0EBh,005h ; jmp	0xe5d <_tnk_splight_b+0xe5d>
 db 00Fh,028h,064h,024h,040h ; movaps	xmm4, xmmword ptr [esp + 0x40]
 db 00Fh,028h,014h,024h ; movaps	xmm2, xmmword ptr [esp]
 db 00Fh,028h,0CAh ; movaps	xmm1, xmm2
 db 00Fh,0C2h,0CDh,002h ; cmpleps	xmm1, xmm5
 db 00Fh,054h,08Ch,024h,010h,002h,000h,000h ; andps	xmm1, xmmword ptr [esp + 0x210]
 db 00Fh,028h,0EAh ; movaps	xmm5, xmm2
 db 00Fh,028h,0BCh,024h,020h,002h,000h,000h ; movaps	xmm7, xmmword ptr [esp + 0x220]
 db 00Fh,0C2h,0EFh,002h ; cmpleps	xmm5, xmm7
 db 00Fh,0C2h,07Ch,024h,040h,002h ; cmpleps	xmm7, xmmword ptr [esp + 0x40]
 db 00Fh,056h,0F9h ; orps	xmm7, xmm1
 db 00Fh,056h,0FDh ; orps	xmm7, xmm5
 db 00Fh,054h,0EAh ; andps	xmm5, xmm2
 db 00Fh,055h,0FCh ; andnps	xmm7, xmm4
 db 00Fh,056h,0FDh ; orps	xmm7, xmm5
 db 00Fh,028h,0E7h ; movaps	xmm4, xmm7
 db 00Fh,054h,0A4h,024h,010h,001h,000h,000h ; andps	xmm4, xmmword ptr [esp + 0x110]
 db 00Fh,0C2h,0B4h,024h,030h,002h,000h,000h,005h ; cmpnltps	xmm6, xmmword ptr [esp + 0x230]
 db 00Fh,028h,00Ch,024h ; movaps	xmm1, xmmword ptr [esp]
 db 00Fh,054h,0F1h ; andps	xmm6, xmm1
 db 00Fh,056h,0F4h ; orps	xmm6, xmm4
 db 00Fh,028h,0F9h ; movaps	xmm7, xmm1
 db 00Fh,054h,0B4h,024h,0A0h,001h,000h,000h ; andps	xmm6, xmmword ptr [esp + 0x1a0]
 db 00Fh,059h,0C6h ; mulps	xmm0, xmm6
 db 00Fh,028h,074h,024h,050h ; movaps	xmm6, xmmword ptr [esp + 0x50]
 db 085h,0B7h,0D8h,022h,000h,000h ; test	dword ptr [edi + 0x22d8], esi
 db 074h,05Ah ; je	0xf27 <_tnk_splight_b+0xf27>
 db 00Fh,028h,08Ch,017h,0A0h,00Fh,000h,000h ; movaps	xmm1, xmmword ptr [edi + edx + 0xfa0]
 db 00Fh,059h,0C8h ; mulps	xmm1, xmm0
 db 00Fh,028h,094h,024h,050h,001h,000h,000h ; movaps	xmm2, xmmword ptr [esp + 0x150]
 db 00Fh,058h,0D1h ; addps	xmm2, xmm1
 db 00Fh,029h,094h,024h,050h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x150], xmm2
 db 00Fh,028h,08Ch,017h,0B0h,00Fh,000h,000h ; movaps	xmm1, xmmword ptr [edi + edx + 0xfb0]
 db 00Fh,059h,0C8h ; mulps	xmm1, xmm0
 db 00Fh,028h,094h,024h,040h,001h,000h,000h ; movaps	xmm2, xmmword ptr [esp + 0x140]
 db 00Fh,058h,0D1h ; addps	xmm2, xmm1
 db 00Fh,029h,094h,024h,040h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x140], xmm2
 db 00Fh,028h,08Ch,017h,0C0h,00Fh,000h,000h ; movaps	xmm1, xmmword ptr [edi + edx + 0xfc0]
 db 00Fh,059h,0C8h ; mulps	xmm1, xmm0
 db 00Fh,028h,094h,024h,030h,001h,000h,000h ; movaps	xmm2, xmmword ptr [esp + 0x130]
 db 00Fh,058h,0D1h ; addps	xmm2, xmm1
 db 00Fh,029h,094h,024h,030h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x130], xmm2
 db 083h,0BCh,024h,0BCh,000h,000h,000h,000h ; cmp	dword ptr [esp + 0xbc], 0x0
 db 00Fh,084h,030h,003h,000h,000h ; je	0x1265 <_tnk_splight_b+0x1265>
 db 00Fh,028h,08Ch,024h,0F0h,000h,000h,000h ; movaps	xmm1, xmmword ptr [esp + 0xf0]
 db 00Fh,028h,0BCh,024h,080h,000h,000h,000h ; movaps	xmm7, xmmword ptr [esp + 0x80]
 db 00Fh,059h,0CFh ; mulps	xmm1, xmm7
 db 00Fh,028h,0A4h,024h,0E0h,000h,000h,000h ; movaps	xmm4, xmmword ptr [esp + 0xe0]
 db 00Fh,059h,0E6h ; mulps	xmm4, xmm6
 db 00Fh,058h,0E1h ; addps	xmm4, xmm1
 db 00Fh,028h,08Ch,024h,0A0h,000h,000h,000h ; movaps	xmm1, xmmword ptr [esp + 0xa0]
 db 00Fh,028h,054h,024h,020h ; movaps	xmm2, xmmword ptr [esp + 0x20]
 db 00Fh,059h,0CAh ; mulps	xmm1, xmm2
 db 00Fh,058h,0CCh ; addps	xmm1, xmm4
 db 00Fh,028h,0E1h ; movaps	xmm4, xmm1
 db 080h,07Ch,024h,01Ch,000h ; cmp	byte ptr [esp + 0x1c], 0x0
 db 00Fh,084h,0FDh,003h,000h,000h ; je	0x1374 <_tnk_splight_b+0x1374>
 db 00Fh,057h,0EDh ; xorps	xmm5, xmm5
 db 00Fh,029h,06Ch,024h,050h ; movaps	xmmword ptr [esp + 0x50], xmm5
 db 00Fh,0C2h,0ECh,001h ; cmpltps	xmm5, xmm4
 db 00Fh,054h,0EBh ; andps	xmm5, xmm3
 db 00Fh,050h,0C5h ; movmskps	eax, xmm5
 db 085h,0C0h ; test	eax, eax
 db 00Fh,084h,0E3h,003h,000h,000h ; je	0x1374 <_tnk_splight_b+0x1374>
 db 00Fh,058h,0BCh,024h,070h,001h,000h,000h ; addps	xmm7, xmmword ptr [esp + 0x170]
 db 00Fh,058h,0B4h,024h,060h,001h,000h,000h ; addps	xmm6, xmmword ptr [esp + 0x160]
 db 00Fh,058h,094h,024h,020h,001h,000h,000h ; addps	xmm2, xmmword ptr [esp + 0x120]
 db 00Fh,028h,0CFh ; movaps	xmm1, xmm7
 db 00Fh,059h,0CFh ; mulps	xmm1, xmm7
 db 00Fh,028h,0DEh ; movaps	xmm3, xmm6
 db 00Fh,059h,0DEh ; mulps	xmm3, xmm6
 db 00Fh,058h,0D9h ; addps	xmm3, xmm1
 db 00Fh,028h,0CAh ; movaps	xmm1, xmm2
 db 00Fh,059h,0CAh ; mulps	xmm1, xmm2
 db 00Fh,058h,0CBh ; addps	xmm1, xmm3
 db 00Fh,028h,05Ch,024h,060h ; movaps	xmm3, xmmword ptr [esp + 0x60]
 db 00Fh,0C2h,0D9h,001h ; cmpltps	xmm3, xmm1
 db 00Fh,029h,0A4h,024h,080h,000h,000h,000h ; movaps	xmmword ptr [esp + 0x80], xmm4
 db 00Fh,052h,0E1h ; rsqrtps	xmm4, xmm1
 db 00Fh,059h,0CCh ; mulps	xmm1, xmm4
 db 00Fh,059h,0CCh ; mulps	xmm1, xmm4
 db 00Fh,05Ch,00Ch,024h ; subps	xmm1, xmmword ptr [esp]
 db 00Fh,059h,08Ch,024h,090h,000h,000h,000h ; mulps	xmm1, xmmword ptr [esp + 0x90]
 db 00Fh,059h,0CCh ; mulps	xmm1, xmm4
 db 00Fh,05Ch,0E1h ; subps	xmm4, xmm1
 db 00Fh,059h,0BCh,024h,0F0h,000h,000h,000h ; mulps	xmm7, xmmword ptr [esp + 0xf0]
 db 00Fh,059h,0B4h,024h,0E0h,000h,000h,000h ; mulps	xmm6, xmmword ptr [esp + 0xe0]
 db 00Fh,058h,0F7h ; addps	xmm6, xmm7
 db 00Fh,059h,094h,024h,0A0h,000h,000h,000h ; mulps	xmm2, xmmword ptr [esp + 0xa0]
 db 00Fh,058h,0D6h ; addps	xmm2, xmm6
 db 00Fh,059h,0D4h ; mulps	xmm2, xmm4
 db 00Fh,028h,0A4h,024h,080h,000h,000h,000h ; movaps	xmm4, xmmword ptr [esp + 0x80]
 db 00Fh,054h,0DDh ; andps	xmm3, xmm5
 db 00Fh,028h,08Fh,020h,023h,000h,000h ; movaps	xmm1, xmmword ptr [edi + 0x2320]
 db 00Fh,0C2h,0CAh,001h ; cmpltps	xmm1, xmm2
 db 00Fh,054h,0D9h ; andps	xmm3, xmm1
 db 00Fh,050h,0C3h ; movmskps	eax, xmm3
 db 085h,0C0h ; test	eax, eax
 db 00Fh,084h,042h,003h,000h,000h ; je	0x1374 <_tnk_splight_b+0x1374>
 db 00Fh,054h,0D3h ; andps	xmm2, xmm3
 db 08Bh,087h,098h,014h,000h,000h ; mov	eax, dword ptr [edi + 0x1498]
 db 083h,0F8h,003h ; cmp	eax, 0x3
 db 00Fh,084h,02Bh,002h,000h,000h ; je	0x126f <_tnk_splight_b+0x126f>
 db 00Fh,028h,024h,024h ; movaps	xmm4, xmmword ptr [esp]
 db 00Fh,028h,0ECh ; movaps	xmm5, xmm4
 db 083h,0F8h,002h ; cmp	eax, 0x2
 db 00Fh,084h,0C1h,002h,000h,000h ; je	0x1315 <_tnk_splight_b+0x1315>
 db 00Fh,05Dh,0D4h ; minps	xmm2, xmm4
 db 083h,0F8h,001h ; cmp	eax, 0x1
 db 00Fh,084h,0B2h,002h,000h,000h ; je	0x1312 <_tnk_splight_b+0x1312>
 db 00Fh,028h,0EAh ; movaps	xmm5, xmm2
 db 00Fh,028h,08Fh,0C0h,009h,000h,000h ; movaps	xmm1, xmmword ptr [edi + 0x9c0]
 db 00Fh,028h,0F2h ; movaps	xmm6, xmm2
 db 00Fh,0C2h,074h,024h,060h,001h ; cmpltps	xmm6, xmmword ptr [esp + 0x60]
 db 00Fh,05Bh,0F9h ; cvtdq2ps	xmm7, xmm1
 db 066h,00Fh,072h,0F1h,017h ; pslld	xmm1, 0x17
 db 066h,00Fh,0FEh,0CCh ; paddd	xmm1, xmm4
 db 00Fh,059h,0CAh ; mulps	xmm1, xmm2
 db 00Fh,054h,0CEh ; andps	xmm1, xmm6
 db 00Fh,028h,0D4h ; movaps	xmm2, xmm4
 db 00Fh,028h,0E6h ; movaps	xmm4, xmm6
 db 00Fh,029h,06Ch,024h,020h ; movaps	xmmword ptr [esp + 0x20], xmm5
 db 00Fh,055h,0E5h ; andnps	xmm4, xmm5
 db 00Fh,056h,0E1h ; orps	xmm4, xmm1
 db 00Fh,029h,074h,024h,060h ; movaps	xmmword ptr [esp + 0x60], xmm6
 db 00Fh,054h,0FEh ; andps	xmm7, xmm6
 db 00Fh,029h,07Ch,024h,030h ; movaps	xmmword ptr [esp + 0x30], xmm7
 db 00Fh,028h,0ECh ; movaps	xmm5, xmm4
 db 066h,00Fh,072h,0D5h,017h ; psrld	xmm5, 0x17
 db 00Fh,054h,0A7h,080h,014h,000h,000h ; andps	xmm4, xmmword ptr [edi + 0x1480]
 db 00Fh,056h,0E2h ; orps	xmm4, xmm2
 db 00Fh,028h,0B7h,070h,014h,000h,000h ; movaps	xmm6, xmmword ptr [edi + 0x1470]
 db 00Fh,0C2h,0F4h,001h ; cmpltps	xmm6, xmm4
 db 00Fh,028h,08Ch,024h,090h,000h,000h,000h ; movaps	xmm1, xmmword ptr [esp + 0x90]
 db 00Fh,059h,0CCh ; mulps	xmm1, xmm4
 db 00Fh,028h,0FEh ; movaps	xmm7, xmm6
 db 00Fh,055h,0FCh ; andnps	xmm7, xmm4
 db 066h,00Fh,06Fh,0A7h,050h,009h,000h,000h ; movdqa	xmm4, xmmword ptr [edi + 0x950]
 db 066h,00Fh,07Fh,0A4h,024h,090h,000h,000h,000h ; movdqa	xmmword ptr [esp + 0x90], xmm4
 db 066h,00Fh,0FAh,0ECh ; psubd	xmm5, xmm4
 db 00Fh,054h,0CEh ; andps	xmm1, xmm6
 db 00Fh,056h,0F9h ; orps	xmm7, xmm1
 db 00Fh,05Bh,0CDh ; cvtdq2ps	xmm1, xmm5
 db 00Fh,054h,0F2h ; andps	xmm6, xmm2
 db 00Fh,058h,0F1h ; addps	xmm6, xmm1
 db 00Fh,05Ch,074h,024h,030h ; subps	xmm6, xmmword ptr [esp + 0x30]
 db 00Fh,028h,0CAh ; movaps	xmm1, xmm2
 db 00Fh,058h,0CFh ; addps	xmm1, xmm7
 db 00Fh,053h,0E9h ; rcpps	xmm5, xmm1
 db 00Fh,05Ch,0FAh ; subps	xmm7, xmm2
 db 00Fh,059h,0CDh ; mulps	xmm1, xmm5
 db 00Fh,059h,0CDh ; mulps	xmm1, xmm5
 db 00Fh,058h,0EDh ; addps	xmm5, xmm5
 db 00Fh,05Ch,0E9h ; subps	xmm5, xmm1
 db 00Fh,059h,0EFh ; mulps	xmm5, xmm7
 db 00Fh,028h,0CDh ; movaps	xmm1, xmm5
 db 00Fh,059h,0CDh ; mulps	xmm1, xmm5
 db 00Fh,028h,0A7h,060h,014h,000h,000h ; movaps	xmm4, xmmword ptr [edi + 0x1460]
 db 00Fh,059h,0E1h ; mulps	xmm4, xmm1
 db 00Fh,058h,0A7h,050h,014h,000h,000h ; addps	xmm4, xmmword ptr [edi + 0x1450]
 db 00Fh,059h,0E1h ; mulps	xmm4, xmm1
 db 00Fh,058h,0A7h,040h,014h,000h,000h ; addps	xmm4, xmmword ptr [edi + 0x1440]
 db 00Fh,059h,0E1h ; mulps	xmm4, xmm1
 db 00Fh,058h,0A7h,030h,014h,000h,000h ; addps	xmm4, xmmword ptr [edi + 0x1430]
 db 00Fh,059h,0E1h ; mulps	xmm4, xmm1
 db 00Fh,028h,0CAh ; movaps	xmm1, xmm2
 db 00Fh,058h,0E2h ; addps	xmm4, xmm2
 db 00Fh,058h,0EDh ; addps	xmm5, xmm5
 db 00Fh,059h,0ECh ; mulps	xmm5, xmm4
 db 00Fh,028h,0A7h,0B0h,008h,000h,000h ; movaps	xmm4, xmmword ptr [edi + 0x8b0]
 db 00Fh,028h,0BFh,020h,009h,000h,000h ; movaps	xmm7, xmmword ptr [edi + 0x920]
 db 00Fh,059h,0F4h ; mulps	xmm6, xmm4
 db 00Fh,058h,0F5h ; addps	xmm6, xmm5
 db 00Fh,028h,097h,020h,014h,000h,000h ; movaps	xmm2, xmmword ptr [edi + 0x1420]
 db 00Fh,059h,0F2h ; mulps	xmm6, xmm2
 db 00Fh,029h,07Ch,024h,030h ; movaps	xmmword ptr [esp + 0x30], xmm7
 db 00Fh,0C2h,0FEh,001h ; cmpltps	xmm7, xmm6
 db 00Fh,050h,0C7h ; movmskps	eax, xmm7
 db 085h,0C0h ; test	eax, eax
 db 00Fh,084h,05Ch,001h,000h,000h ; je	0x12dd <_tnk_splight_b+0x12dd>
 db 00Fh,029h,064h,024h,040h ; movaps	xmmword ptr [esp + 0x40], xmm4
 db 00Fh,028h,064h,024h,050h ; movaps	xmm4, xmmword ptr [esp + 0x50]
 db 00Fh,028h,0ECh ; movaps	xmm5, xmm4
 db 00Fh,0C2h,0EEh,002h ; cmpleps	xmm5, xmm6
 db 00Fh,029h,0ACh,024h,010h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x110], xmm5
 db 00Fh,050h,0C5h ; movmskps	eax, xmm5
 db 00Fh,028h,0E9h ; movaps	xmm5, xmm1
 db 083h,0F8h,00Fh ; cmp	eax, 0xf
 db 00Fh,084h,03Ch,001h,000h,000h ; je	0x12e5 <_tnk_splight_b+0x12e5>
 db 00Fh,029h,0B4h,024h,0A0h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x1a0], xmm6
 db 00Fh,05Fh,074h,024h,030h ; maxps	xmm6, xmmword ptr [esp + 0x30]
 db 00Fh,05Dh,0F4h ; minps	xmm6, xmm4
 db 00Fh,059h,0B7h,090h,008h,000h,000h ; mulps	xmm6, xmmword ptr [edi + 0x890]
 db 0F3h,00Fh,05Bh,0CEh ; cvttps2dq	xmm1, xmm6
 db 00Fh,05Bh,0E1h ; cvtdq2ps	xmm4, xmm1
 db 00Fh,028h,0EEh ; movaps	xmm5, xmm6
 db 00Fh,0C2h,0ECh,001h ; cmpltps	xmm5, xmm4
 db 066h,00Fh,0FEh,0E9h ; paddd	xmm5, xmm1
 db 00Fh,05Bh,0CDh ; cvtdq2ps	xmm1, xmm5
 db 00Fh,05Ch,0F1h ; subps	xmm6, xmm1
 db 00Fh,028h,0A7h,000h,009h,000h,000h ; movaps	xmm4, xmmword ptr [edi + 0x900]
 db 00Fh,059h,0E6h ; mulps	xmm4, xmm6
 db 00Fh,058h,0A7h,0F0h,008h,000h,000h ; addps	xmm4, xmmword ptr [edi + 0x8f0]
 db 00Fh,059h,0E6h ; mulps	xmm4, xmm6
 db 00Fh,058h,0A7h,0E0h,008h,000h,000h ; addps	xmm4, xmmword ptr [edi + 0x8e0]
 db 00Fh,059h,0E6h ; mulps	xmm4, xmm6
 db 00Fh,058h,0A7h,0D0h,008h,000h,000h ; addps	xmm4, xmmword ptr [edi + 0x8d0]
 db 00Fh,059h,0E6h ; mulps	xmm4, xmm6
 db 00Fh,058h,0A7h,0C0h,008h,000h,000h ; addps	xmm4, xmmword ptr [edi + 0x8c0]
 db 00Fh,059h,0E6h ; mulps	xmm4, xmm6
 db 00Fh,029h,054h,024h,030h ; movaps	xmmword ptr [esp + 0x30], xmm2
 db 00Fh,028h,054h,024h,040h ; movaps	xmm2, xmmword ptr [esp + 0x40]
 db 00Fh,058h,0D4h ; addps	xmm2, xmm4
 db 00Fh,028h,064h,024h,050h ; movaps	xmm4, xmmword ptr [esp + 0x50]
 db 00Fh,028h,00Ch,024h ; movaps	xmm1, xmmword ptr [esp]
 db 00Fh,059h,0D6h ; mulps	xmm2, xmm6
 db 066h,00Fh,0FEh,0ACh,024h,090h,000h,000h,000h ; paddd	xmm5, xmmword ptr [esp + 0x90]
 db 00Fh,058h,097h,0A0h,008h,000h,000h ; addps	xmm2, xmmword ptr [edi + 0x8a0]
 db 066h,00Fh,072h,0F5h,017h ; pslld	xmm5, 0x17
 db 00Fh,059h,0EAh ; mulps	xmm5, xmm2
 db 00Fh,028h,054h,024h,030h ; movaps	xmm2, xmmword ptr [esp + 0x30]
 db 00Fh,028h,0B4h,024h,0A0h,001h,000h,000h ; movaps	xmm6, xmmword ptr [esp + 0x1a0]
 db 00Fh,0C2h,0F4h,001h ; cmpltps	xmm6, xmm4
 db 00Fh,054h,0FEh ; andps	xmm7, xmm6
 db 00Fh,054h,0FDh ; andps	xmm7, xmm5
 db 00Fh,028h,0ACh,024h,010h,001h,000h,000h ; movaps	xmm5, xmmword ptr [esp + 0x110]
 db 00Fh,054h,0E9h ; andps	xmm5, xmm1
 db 00Fh,056h,0EFh ; orps	xmm5, xmm7
 db 0E9h,080h,000h,000h,000h ; jmp	0x12e5 <_tnk_splight_b+0x12e5>
 db 00Fh,028h,06Ch,024h,070h ; movaps	xmm5, xmmword ptr [esp + 0x70]
 db 0E9h,072h,001h,000h,000h ; jmp	0x13e1 <_tnk_splight_b+0x13e1>
 db 08Bh,09Fh,0D4h,022h,000h,000h ; mov	ebx, dword ptr [edi + 0x22d4]
 db 00Fh,05Dh,014h,024h ; minps	xmm2, xmmword ptr [esp]
 db 083h,0FBh,001h ; cmp	ebx, 0x1
 db 083h,0D3h,000h ; adc	ebx, 0x0
 db 00Fh,028h,0EAh ; movaps	xmm5, xmm2
 db 0F6h,0C3h,001h ; test	bl, 0x1
 db 075h,017h ; jne	0x129e <_tnk_splight_b+0x129e>
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 00Fh,059h,0EDh ; mulps	xmm5, xmm5
 db 089h,0D8h ; mov	eax, ebx
 db 0D1h,0E8h ; shr	eax
 db 0F6h,0C3h,002h ; test	bl, 0x2
 db 089h,0C3h ; mov	ebx, eax
 db 074h,0F2h ; je	0x1290 <_tnk_splight_b+0x1290>
 db 00Fh,028h,0CDh ; movaps	xmm1, xmm5
 db 0EBh,015h ; jmp	0x12b8 <_tnk_splight_b+0x12b8>
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 089h,0C3h ; mov	ebx, eax
 db 00Fh,059h,0C9h ; mulps	xmm1, xmm1
 db 00Fh,059h,0E9h ; mulps	xmm5, xmm1
 db 083h,0FBh,002h ; cmp	ebx, 0x2
 db 072h,058h ; jb	0x1315 <_tnk_splight_b+0x1315>
 db 089h,0D8h ; mov	eax, ebx
 db 0D1h,0E8h ; shr	eax
 db 0F6h,0C3h,002h ; test	bl, 0x2
 db 075h,0EAh ; jne	0x12b0 <_tnk_splight_b+0x12b0>
 db 089h,0C3h ; mov	ebx, eax
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 00Fh,059h,0C9h ; mulps	xmm1, xmm1
 db 0D1h,0EBh ; shr	ebx
 db 0A8h,002h ; test	al, 0x2
 db 089h,0D8h ; mov	eax, ebx
 db 074h,0F5h ; je	0x12d0 <_tnk_splight_b+0x12d0>
 db 0EBh,0D5h ; jmp	0x12b2 <_tnk_splight_b+0x12b2>
 db 00Fh,028h,064h,024h,050h ; movaps	xmm4, xmmword ptr [esp + 0x50]
 db 00Fh,028h,0ECh ; movaps	xmm5, xmm4
 db 00Fh,0C2h,0CAh,002h ; cmpleps	xmm1, xmm2
 db 00Fh,054h,04Ch,024h,060h ; andps	xmm1, xmmword ptr [esp + 0x60]
 db 00Fh,028h,0F4h ; movaps	xmm6, xmm4
 db 00Fh,028h,024h,024h ; movaps	xmm4, xmmword ptr [esp]
 db 00Fh,028h,054h,024h,020h ; movaps	xmm2, xmmword ptr [esp + 0x20]
 db 00Fh,0C2h,0E2h,002h ; cmpleps	xmm4, xmm2
 db 00Fh,0C2h,0D6h,002h ; cmpleps	xmm2, xmm6
 db 00Fh,056h,0D1h ; orps	xmm2, xmm1
 db 00Fh,056h,0D4h ; orps	xmm2, xmm4
 db 00Fh,054h,024h,024h ; andps	xmm4, xmmword ptr [esp]
 db 00Fh,055h,0D5h ; andnps	xmm2, xmm5
 db 00Fh,056h,0D4h ; orps	xmm2, xmm4
 db 00Fh,028h,0EAh ; movaps	xmm5, xmm2
 db 08Dh,041h,008h ; lea	eax, [ecx + 0x8]
 db 00Fh,059h,0E8h ; mulps	xmm5, xmm0
 db 00Fh,054h,0EBh ; andps	xmm5, xmm3
 db 08Dh,004h,040h ; lea	eax, [eax + 2*eax]
 db 0C1h,0E0h,004h ; shl	eax, 0x4
 db 00Fh,028h,08Ch,007h,020h,011h,000h,000h ; movaps	xmm1, xmmword ptr [edi + eax + 0x1120]
 db 00Fh,059h,0CDh ; mulps	xmm1, xmm5
 db 00Fh,058h,08Fh,0E0h,022h,000h,000h ; addps	xmm1, xmmword ptr [edi + 0x22e0]
 db 00Fh,029h,08Fh,0E0h,022h,000h,000h ; movaps	xmmword ptr [edi + 0x22e0], xmm1
 db 00Fh,028h,08Ch,007h,030h,011h,000h,000h ; movaps	xmm1, xmmword ptr [edi + eax + 0x1130]
 db 00Fh,059h,0CDh ; mulps	xmm1, xmm5
 db 00Fh,058h,08Fh,0F0h,022h,000h,000h ; addps	xmm1, xmmword ptr [edi + 0x22f0]
 db 00Fh,029h,08Fh,0F0h,022h,000h,000h ; movaps	xmmword ptr [edi + 0x22f0], xmm1
 db 00Fh,059h,0ACh,007h,040h,011h,000h,000h ; mulps	xmm5, xmmword ptr [edi + eax + 0x1140]
 db 00Fh,058h,0AFh,000h,023h,000h,000h ; addps	xmm5, xmmword ptr [edi + 0x2300]
 db 00Fh,029h,0AFh,000h,023h,000h,000h ; movaps	xmmword ptr [edi + 0x2300], xmm5
 db 00Fh,028h,0A4h,024h,080h,000h,000h,000h ; movaps	xmm4, xmmword ptr [esp + 0x80]
 db 00Fh,028h,06Ch,024h,070h ; movaps	xmm5, xmmword ptr [esp + 0x70]
 db 00Fh,028h,0CDh ; movaps	xmm1, xmm5
 db 00Fh,0C2h,0CCh,001h ; cmpltps	xmm1, xmm4
 db 00Fh,054h,0CCh ; andps	xmm1, xmm4
 db 00Fh,059h,0C8h ; mulps	xmm1, xmm0
 db 00Fh,028h,084h,017h,020h,00Eh,000h,000h ; movaps	xmm0, xmmword ptr [edi + edx + 0xe20]
 db 00Fh,059h,0C1h ; mulps	xmm0, xmm1
 db 00Fh,028h,094h,024h,050h,001h,000h,000h ; movaps	xmm2, xmmword ptr [esp + 0x150]
 db 00Fh,058h,0D0h ; addps	xmm2, xmm0
 db 00Fh,029h,094h,024h,050h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x150], xmm2
 db 00Fh,028h,084h,017h,030h,00Eh,000h,000h ; movaps	xmm0, xmmword ptr [edi + edx + 0xe30]
 db 00Fh,059h,0C1h ; mulps	xmm0, xmm1
 db 00Fh,028h,094h,024h,040h,001h,000h,000h ; movaps	xmm2, xmmword ptr [esp + 0x140]
 db 00Fh,058h,0D0h ; addps	xmm2, xmm0
 db 00Fh,029h,094h,024h,040h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x140], xmm2
 db 00Fh,059h,08Ch,017h,040h,00Eh,000h,000h ; mulps	xmm1, xmmword ptr [edi + edx + 0xe40]
 db 00Fh,028h,084h,024h,030h,001h,000h,000h ; movaps	xmm0, xmmword ptr [esp + 0x130]
 db 00Fh,058h,0C1h ; addps	xmm0, xmm1
 db 00Fh,029h,084h,024h,030h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x130], xmm0
 db 00Fh,028h,03Ch,024h ; movaps	xmm7, xmmword ptr [esp]
 db 08Bh,084h,024h,0D0h,000h,000h,000h ; mov	eax, dword ptr [esp + 0xd0]
 db 08Bh,094h,024h,0C0h,000h,000h,000h ; mov	edx, dword ptr [esp + 0xc0]
 db 0E9h,07Ch,0F5h,0FFh,0FFh ; jmp	0x970 <_tnk_splight_b+0x970>
 db 00Fh,0B6h,044h,024h,01Ch ; movzx	eax, byte ptr [esp + 0x1c]
 db 00Fh,028h,084h,024h,050h,001h,000h,000h ; movaps	xmm0, xmmword ptr [esp + 0x150]
 db 00Fh,029h,087h,010h,007h,000h,000h ; movaps	xmmword ptr [edi + 0x710], xmm0
 db 00Fh,028h,084h,024h,040h,001h,000h,000h ; movaps	xmm0, xmmword ptr [esp + 0x140]
 db 00Fh,029h,087h,020h,007h,000h,000h ; movaps	xmmword ptr [edi + 0x720], xmm0
 db 00Fh,028h,084h,024h,030h,001h,000h,000h ; movaps	xmm0, xmmword ptr [esp + 0x130]
 db 00Fh,029h,087h,030h,007h,000h,000h ; movaps	xmmword ptr [edi + 0x730], xmm0
 db 00Fh,028h,087h,0C0h,022h,000h,000h ; movaps	xmm0, xmmword ptr [edi + 0x22c0]
 db 00Fh,029h,087h,040h,007h,000h,000h ; movaps	xmmword ptr [edi + 0x740], xmm0
 db 089h,087h,0D0h,022h,000h,000h ; mov	dword ptr [edi + 0x22d0], eax
 db 08Dh,065h,0F4h ; lea	esp, [ebp - 0xc]
 db 05Eh ; pop	esi
 db 05Fh ; pop	edi
 db 05Bh ; pop	ebx
 db 05Dh ; pop	ebp
 db 0C3h ; ret
_tnk_splight_b endp
 db 0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh
 db 0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh
 db 0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh
 db 0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh
public _tnk_cv2_b
_tnk_cv2_b proc near
 db 055h ; push	ebp
 db 089h,0E5h ; mov	ebp, esp
 db 053h ; push	ebx
 db 057h ; push	edi
 db 056h ; push	esi
 db 083h,0E4h,0F0h ; and	esp, -0x10
 db 081h,0ECh,0A0h,000h,000h,000h ; sub	esp, 0xa0
 db 08Bh,045h,008h ; mov	eax, dword ptr [ebp + 0x8]
 db 08Bh,090h,0B4h,014h,000h,000h ; mov	edx, dword ptr [eax + 0x14b4]
 db 08Bh,088h,090h,014h,000h,000h ; mov	ecx, dword ptr [eax + 0x1490]
 db 085h,0C9h ; test	ecx, ecx
 db 074h,00Ch ; je	0x2e <_tnk_cv2_b+0x2e>
 db 08Bh,0B0h,0B0h,014h,000h,000h ; mov	esi, dword ptr [eax + 0x14b0]
 db 089h,074h,024h,008h ; mov	dword ptr [esp + 0x8], esi
 db 0EBh,008h ; jmp	0x36 <_tnk_cv2_b+0x36>
 db 0C7h,044h,024h,008h,000h,000h,000h,000h ; mov	dword ptr [esp + 0x8], 0x0
 db 00Fh,028h,088h,030h,01Fh,000h,000h ; movaps	xmm1, xmmword ptr [eax + 0x1f30]
 db 0F3h,00Fh,010h,080h,0B8h,014h,000h,000h ; movss	xmm0, dword ptr [eax + 0x14b8]
 db 00Fh,0C6h,0C0h,000h ; shufps	xmm0, xmm0, 0x0
 db 0F6h,0C2h,001h ; test	dl, 0x1
 db 075h,024h ; jne	0x72 <_tnk_cv2_b+0x72>
 db 00Fh,057h,0F6h ; xorps	xmm6, xmm6
 db 00Fh,028h,0EEh ; movaps	xmm5, xmm6
 db 00Fh,028h,0E6h ; movaps	xmm4, xmm6
 db 00Fh,028h,0FEh ; movaps	xmm7, xmm6
 db 0F6h,0C2h,004h ; test	dl, 0x4
 db 075h,06Dh ; jne	0xcc <_tnk_cv2_b+0xcc>
 db 00Fh,057h,0C9h ; xorps	xmm1, xmm1
 db 00Fh,029h,04Ch,024h,020h ; movaps	xmmword ptr [esp + 0x20], xmm1
 db 00Fh,028h,0D9h ; movaps	xmm3, xmm1
 db 00Fh,028h,0C1h ; movaps	xmm0, xmm1
 db 0E9h,0B9h,000h,000h,000h ; jmp	0x12b <_tnk_cv2_b+0x12b>
 db 00Fh,028h,090h,020h,008h,000h,000h ; movaps	xmm2, xmmword ptr [eax + 0x820]
 db 00Fh,028h,0DAh ; movaps	xmm3, xmm2
 db 00Fh,054h,0D9h ; andps	xmm3, xmm1
 db 00Fh,05Bh,0F3h ; cvtdq2ps	xmm6, xmm3
 db 00Fh,059h,0F0h ; mulps	xmm6, xmm0
 db 00Fh,028h,0DAh ; movaps	xmm3, xmm2
 db 066h,00Fh,072h,0D3h,008h ; psrld	xmm3, 0x8
 db 066h,00Fh,0DBh,0D9h ; pand	xmm3, xmm1
 db 00Fh,05Bh,0EBh ; cvtdq2ps	xmm5, xmm3
 db 00Fh,059h,0E8h ; mulps	xmm5, xmm0
 db 00Fh,028h,0DAh ; movaps	xmm3, xmm2
 db 066h,00Fh,072h,0D3h,010h ; psrld	xmm3, 0x10
 db 066h,00Fh,0DBh,0D9h ; pand	xmm3, xmm1
 db 00Fh,05Bh,0E3h ; cvtdq2ps	xmm4, xmm3
 db 00Fh,059h,0E0h ; mulps	xmm4, xmm0
 db 0F6h,0C2h,002h ; test	dl, 0x2
 db 075h,00Ah ; jne	0xb8 <_tnk_cv2_b+0xb8>
 db 00Fh,057h,0FFh ; xorps	xmm7, xmm7
 db 0F6h,0C2h,004h ; test	dl, 0x4
 db 074h,0A9h ; je	0x5f <_tnk_cv2_b+0x5f>
 db 0EBh,014h ; jmp	0xcc <_tnk_cv2_b+0xcc>
 db 066h,00Fh,072h,0D2h,018h ; psrld	xmm2, 0x18
 db 066h,00Fh,0DBh,0D1h ; pand	xmm2, xmm1
 db 00Fh,05Bh,0FAh ; cvtdq2ps	xmm7, xmm2
 db 00Fh,059h,0F8h ; mulps	xmm7, xmm0
 db 0F6h,0C2h,004h ; test	dl, 0x4
 db 074h,093h ; je	0x5f <_tnk_cv2_b+0x5f>
 db 00Fh,028h,090h,030h,008h,000h,000h ; movaps	xmm2, xmmword ptr [eax + 0x830]
 db 00Fh,028h,0DAh ; movaps	xmm3, xmm2
 db 00Fh,054h,0D9h ; andps	xmm3, xmm1
 db 00Fh,05Bh,0DBh ; cvtdq2ps	xmm3, xmm3
 db 00Fh,059h,0D8h ; mulps	xmm3, xmm0
 db 00Fh,029h,05Ch,024h,010h ; movaps	xmmword ptr [esp + 0x10], xmm3
 db 00Fh,028h,0DAh ; movaps	xmm3, xmm2
 db 066h,00Fh,072h,0D3h,008h ; psrld	xmm3, 0x8
 db 066h,00Fh,0DBh,0D9h ; pand	xmm3, xmm1
 db 00Fh,05Bh,0DBh ; cvtdq2ps	xmm3, xmm3
 db 00Fh,059h,0D8h ; mulps	xmm3, xmm0
 db 00Fh,029h,05Ch,024h,020h ; movaps	xmmword ptr [esp + 0x20], xmm3
 db 00Fh,028h,0DAh ; movaps	xmm3, xmm2
 db 066h,00Fh,072h,0D3h,010h ; psrld	xmm3, 0x10
 db 066h,00Fh,0DBh,0D9h ; pand	xmm3, xmm1
 db 00Fh,05Bh,0DBh ; cvtdq2ps	xmm3, xmm3
 db 00Fh,059h,0D8h ; mulps	xmm3, xmm0
 db 0F6h,0C2h,008h ; test	dl, 0x8
 db 075h,005h ; jne	0x117 <_tnk_cv2_b+0x117>
 db 00Fh,057h,0C0h ; xorps	xmm0, xmm0
 db 0EBh,00Fh ; jmp	0x126 <_tnk_cv2_b+0x126>
 db 066h,00Fh,072h,0D2h,018h ; psrld	xmm2, 0x18
 db 066h,00Fh,0DBh,0D1h ; pand	xmm2, xmm1
 db 00Fh,05Bh,0CAh ; cvtdq2ps	xmm1, xmm2
 db 00Fh,059h,0C1h ; mulps	xmm0, xmm1
 db 00Fh,028h,04Ch,024h,010h ; movaps	xmm1, xmmword ptr [esp + 0x10]
 db 085h,0C9h ; test	ecx, ecx
 db 00Fh,095h,0C5h ; setne	ch
 db 08Bh,098h,0DCh,022h,000h,000h ; mov	ebx, dword ptr [eax + 0x22dc]
 db 08Bh,0B0h,010h,023h,000h,000h ; mov	esi, dword ptr [eax + 0x2310]
 db 089h,0F2h ; mov	edx, esi
 db 083h,0E2h,002h ; and	edx, 0x2
 db 009h,0DAh ; or	edx, ebx
 db 089h,054h,024h,00Ch ; mov	dword ptr [esp + 0xc], edx
 db 089h,0F7h ; mov	edi, esi
 db 083h,0E7h,006h ; and	edi, 0x6
 db 009h,0DFh ; or	edi, ebx
 db 089h,0C2h ; mov	edx, eax
 db 089h,074h,024h,004h ; mov	dword ptr [esp + 0x4], esi
 db 089h,0F0h ; mov	eax, esi
 db 083h,0E0h,008h ; and	eax, 0x8
 db 009h,0D8h ; or	eax, ebx
 db 00Fh,095h,0C1h ; setne	cl
 db 00Fh,029h,064h,024h,070h ; movaps	xmmword ptr [esp + 0x70], xmm4
 db 00Fh,029h,06Ch,024h,040h ; movaps	xmmword ptr [esp + 0x40], xmm5
 db 00Fh,029h,074h,024h,010h ; movaps	xmmword ptr [esp + 0x10], xmm6
 db 08Bh,082h,0A4h,014h,000h,000h ; mov	eax, dword ptr [edx + 0x14a4]
 db 083h,0F8h,001h ; cmp	eax, 0x1
 db 074h,032h ; je	0x1aa <_tnk_cv2_b+0x1aa>
 db 00Fh,028h,0F8h ; movaps	xmm7, xmm0
 db 00Fh,028h,0E3h ; movaps	xmm4, xmm3
 db 00Fh,028h,06Ch,024h,020h ; movaps	xmm5, xmmword ptr [esp + 0x20]
 db 00Fh,028h,0F1h ; movaps	xmm6, xmm1
 db 083h,0F8h,002h ; cmp	eax, 0x2
 db 074h,01Fh ; je	0x1aa <_tnk_cv2_b+0x1aa>
 db 08Bh,045h,008h ; mov	eax, dword ptr [ebp + 0x8]
 db 00Fh,028h,0B0h,000h,01Eh,000h,000h ; movaps	xmm6, xmmword ptr [eax + 0x1e00]
 db 00Fh,028h,0A8h,010h,01Eh,000h,000h ; movaps	xmm5, xmmword ptr [eax + 0x1e10]
 db 00Fh,028h,0A0h,020h,01Eh,000h,000h ; movaps	xmm4, xmmword ptr [eax + 0x1e20]
 db 00Fh,028h,0B8h,030h,01Eh,000h,000h ; movaps	xmm7, xmmword ptr [eax + 0x1e30]
 db 00Fh,029h,05Ch,024h,030h ; movaps	xmmword ptr [esp + 0x30], xmm3
 db 00Fh,029h,0BCh,024h,080h,000h,000h,000h ; movaps	xmmword ptr [esp + 0x80], xmm7
 db 020h,0CDh ; and	ch, cl
 db 08Bh,044h,024h,00Ch ; mov	eax, dword ptr [esp + 0xc]
 db 009h,0F8h ; or	eax, edi
 db 08Bh,045h,008h ; mov	eax, dword ptr [ebp + 0x8]
 db 088h,06Ch,024h,003h ; mov	byte ptr [esp + 0x3], ch
 db 00Fh,084h,0BDh,000h,000h,000h ; je	0x289 <_tnk_cv2_b+0x289>
 db 08Bh,088h,0A8h,014h,000h,000h ; mov	ecx, dword ptr [eax + 0x14a8]
 db 00Fh,028h,044h,024h,070h ; movaps	xmm0, xmmword ptr [esp + 0x70]
 db 00Fh,028h,0F8h ; movaps	xmm7, xmm0
 db 00Fh,028h,0D9h ; movaps	xmm3, xmm1
 db 00Fh,028h,04Ch,024h,040h ; movaps	xmm1, xmmword ptr [esp + 0x40]
 db 00Fh,029h,04Ch,024h,060h ; movaps	xmmword ptr [esp + 0x60], xmm1
 db 00Fh,028h,0CBh ; movaps	xmm1, xmm3
 db 00Fh,028h,054h,024h,010h ; movaps	xmm2, xmmword ptr [esp + 0x10]
 db 00Fh,029h,054h,024h,050h ; movaps	xmmword ptr [esp + 0x50], xmm2
 db 083h,0F9h,001h ; cmp	ecx, 0x1
 db 074h,03Eh ; je	0x237 <_tnk_cv2_b+0x237>
 db 00Fh,028h,054h,024h,030h ; movaps	xmm2, xmmword ptr [esp + 0x30]
 db 00Fh,028h,07Ch,024h,020h ; movaps	xmm7, xmmword ptr [esp + 0x20]
 db 00Fh,029h,07Ch,024h,060h ; movaps	xmmword ptr [esp + 0x60], xmm7
 db 00Fh,028h,0FAh ; movaps	xmm7, xmm2
 db 00Fh,029h,04Ch,024h,050h ; movaps	xmmword ptr [esp + 0x50], xmm1
 db 083h,0F9h,002h ; cmp	ecx, 0x2
 db 074h,022h ; je	0x237 <_tnk_cv2_b+0x237>
 db 00Fh,028h,088h,040h,01Eh,000h,000h ; movaps	xmm1, xmmword ptr [eax + 0x1e40]
 db 00Fh,029h,04Ch,024h,050h ; movaps	xmmword ptr [esp + 0x50], xmm1
 db 00Fh,028h,088h,050h,01Eh,000h,000h ; movaps	xmm1, xmmword ptr [eax + 0x1e50]
 db 00Fh,029h,04Ch,024h,060h ; movaps	xmmword ptr [esp + 0x60], xmm1
 db 00Fh,028h,0CBh ; movaps	xmm1, xmm3
 db 00Fh,028h,0B8h,060h,01Eh,000h,000h ; movaps	xmm7, xmmword ptr [eax + 0x1e60]
 db 085h,0FFh ; test	edi, edi
 db 074h,031h ; je	0x26c <_tnk_cv2_b+0x26c>
 db 08Bh,080h,0ACh,014h,000h,000h ; mov	eax, dword ptr [eax + 0x14ac]
 db 083h,0F8h,001h ; cmp	eax, 0x1
 db 08Ah,06Ch,024h,003h ; mov	ch, byte ptr [esp + 0x3]
 db 074h,02Fh ; je	0x279 <_tnk_cv2_b+0x279>
 db 083h,0F8h,002h ; cmp	eax, 0x2
 db 00Fh,085h,091h,000h,000h,000h ; jne	0x2e4 <_tnk_cv2_b+0x2e4>
 db 00Fh,028h,05Ch,024h,030h ; movaps	xmm3, xmmword ptr [esp + 0x30]
 db 00Fh,028h,044h,024h,020h ; movaps	xmm0, xmmword ptr [esp + 0x20]
 db 00Fh,028h,0D1h ; movaps	xmm2, xmm1
 db 08Bh,045h,008h ; mov	eax, dword ptr [ebp + 0x8]
 db 084h,0EDh ; test	ch, ch
 db 075h,026h ; jne	0x28d <_tnk_cv2_b+0x28d>
 db 0E9h,094h,000h,000h,000h ; jmp	0x300 <_tnk_cv2_b+0x300>
 db 08Ah,06Ch,024h,003h ; mov	ch, byte ptr [esp + 0x3]
 db 084h,0EDh ; test	ch, ch
 db 075h,019h ; jne	0x28d <_tnk_cv2_b+0x28d>
 db 0E9h,087h,000h,000h,000h ; jmp	0x300 <_tnk_cv2_b+0x300>
 db 00Fh,028h,0D8h ; movaps	xmm3, xmm0
 db 00Fh,028h,044h,024h,040h ; movaps	xmm0, xmmword ptr [esp + 0x40]
 db 00Fh,028h,054h,024h,010h ; movaps	xmm2, xmmword ptr [esp + 0x10]
 db 08Bh,045h,008h ; mov	eax, dword ptr [ebp + 0x8]
 db 084h,0EDh ; test	ch, ch
 db 074h,073h ; je	0x300 <_tnk_cv2_b+0x300>
 db 083h,07Ch,024h,008h,001h ; cmp	dword ptr [esp + 0x8], 0x1
 db 074h,06Ch ; je	0x300 <_tnk_cv2_b+0x300>
 db 00Fh,029h,04Ch,024h,010h ; movaps	xmmword ptr [esp + 0x10], xmm1
 db 00Fh,028h,04Ch,024h,030h ; movaps	xmm1, xmmword ptr [esp + 0x30]
 db 00Fh,029h,04Ch,024h,070h ; movaps	xmmword ptr [esp + 0x70], xmm1
 db 00Fh,029h,07Ch,024h,030h ; movaps	xmmword ptr [esp + 0x30], xmm7
 db 00Fh,028h,07Ch,024h,020h ; movaps	xmm7, xmmword ptr [esp + 0x20]
 db 00Fh,029h,07Ch,024h,040h ; movaps	xmmword ptr [esp + 0x40], xmm7
 db 00Fh,028h,07Ch,024h,030h ; movaps	xmm7, xmmword ptr [esp + 0x30]
 db 083h,07Ch,024h,008h,002h ; cmp	dword ptr [esp + 0x8], 0x2
 db 074h,042h ; je	0x300 <_tnk_cv2_b+0x300>
 db 00Fh,028h,088h,0C0h,01Eh,000h,000h ; movaps	xmm1, xmmword ptr [eax + 0x1ec0]
 db 00Fh,029h,04Ch,024h,010h ; movaps	xmmword ptr [esp + 0x10], xmm1
 db 00Fh,028h,088h,0D0h,01Eh,000h,000h ; movaps	xmm1, xmmword ptr [eax + 0x1ed0]
 db 00Fh,029h,04Ch,024h,040h ; movaps	xmmword ptr [esp + 0x40], xmm1
 db 00Fh,028h,088h,0E0h,01Eh,000h,000h ; movaps	xmm1, xmmword ptr [eax + 0x1ee0]
 db 00Fh,029h,04Ch,024h,070h ; movaps	xmmword ptr [esp + 0x70], xmm1
 db 0EBh,01Ch ; jmp	0x300 <_tnk_cv2_b+0x300>
 db 08Bh,045h,008h ; mov	eax, dword ptr [ebp + 0x8]
 db 00Fh,028h,090h,080h,01Eh,000h,000h ; movaps	xmm2, xmmword ptr [eax + 0x1e80]
 db 00Fh,028h,080h,090h,01Eh,000h,000h ; movaps	xmm0, xmmword ptr [eax + 0x1e90]
 db 00Fh,028h,098h,0A0h,01Eh,000h,000h ; movaps	xmm3, xmmword ptr [eax + 0x1ea0]
 db 084h,0EDh ; test	ch, ch
 db 075h,08Dh ; jne	0x28d <_tnk_cv2_b+0x28d>
 db 08Bh,055h,00Ch ; mov	edx, dword ptr [ebp + 0xc]
 db 085h,0FFh ; test	edi, edi
 db 00Fh,084h,08Eh,000h,000h,000h ; je	0x399 <_tnk_cv2_b+0x399>
 db 00Fh,028h,088h,000h,01Fh,000h,000h ; movaps	xmm1, xmmword ptr [eax + 0x1f00]
 db 00Fh,059h,04Ch,024h,050h ; mulps	xmm1, xmmword ptr [esp + 0x50]
 db 00Fh,058h,0D1h ; addps	xmm2, xmm1
 db 00Fh,028h,088h,010h,01Fh,000h,000h ; movaps	xmm1, xmmword ptr [eax + 0x1f10]
 db 00Fh,059h,04Ch,024h,060h ; mulps	xmm1, xmmword ptr [esp + 0x60]
 db 00Fh,058h,0C1h ; addps	xmm0, xmm1
 db 00Fh,028h,088h,020h,01Fh,000h,000h ; movaps	xmm1, xmmword ptr [eax + 0x1f20]
 db 00Fh,059h,0CFh ; mulps	xmm1, xmm7
 db 00Fh,058h,0D9h ; addps	xmm3, xmm1
 db 08Bh,088h,0A0h,014h,000h,000h ; mov	ecx, dword ptr [eax + 0x14a0]
 db 085h,0C9h ; test	ecx, ecx
 db 074h,048h ; je	0x388 <_tnk_cv2_b+0x388>
 db 08Dh,0B0h,050h,015h,000h,000h ; lea	esi, [eax + 0x1550]
 db 031h,0FFh ; xor	edi, edi
 db 0EBh,011h ; jmp	0x35b <_tnk_cv2_b+0x35b>
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 047h ; inc	edi
 db 081h,0C6h,090h,000h,000h,000h ; add	esi, 0x90
 db 039h,0F9h ; cmp	ecx, edi
 db 074h,02Dh ; je	0x388 <_tnk_cv2_b+0x388>
 db 083h,0BCh,0B8h,0C0h,014h,000h,000h,000h ; cmp	dword ptr [eax + 4*edi + 0x14c0], 0x0
 db 074h,0EBh ; je	0x350 <_tnk_cv2_b+0x350>
 db 00Fh,028h,04Eh,0E0h ; movaps	xmm1, xmmword ptr [esi - 0x20]
 db 00Fh,059h,04Ch,024h,050h ; mulps	xmm1, xmmword ptr [esp + 0x50]
 db 00Fh,058h,0D1h ; addps	xmm2, xmm1
 db 00Fh,028h,04Eh,0F0h ; movaps	xmm1, xmmword ptr [esi - 0x10]
 db 00Fh,059h,04Ch,024h,060h ; mulps	xmm1, xmmword ptr [esp + 0x60]
 db 00Fh,058h,0C1h ; addps	xmm0, xmm1
 db 00Fh,028h,00Eh ; movaps	xmm1, xmmword ptr [esi]
 db 00Fh,059h,0CFh ; mulps	xmm1, xmm7
 db 00Fh,058h,0D9h ; addps	xmm3, xmm1
 db 0EBh,0C8h ; jmp	0x350 <_tnk_cv2_b+0x350>
 db 00Fh,029h,012h ; movaps	xmmword ptr [edx], xmm2
 db 00Fh,029h,042h,010h ; movaps	xmmword ptr [edx + 0x10], xmm0
 db 00Fh,029h,05Ah,020h ; movaps	xmmword ptr [edx + 0x20], xmm3
 db 08Ah,06Ch,024h,003h ; mov	ch, byte ptr [esp + 0x3]
 db 0EBh,003h ; jmp	0x39c <_tnk_cv2_b+0x39c>
 db 00Fh,028h,012h ; movaps	xmm2, xmmword ptr [edx]
 db 00Fh,029h,090h,010h,007h,000h,000h ; movaps	xmmword ptr [eax + 0x710], xmm2
 db 00Fh,028h,042h,010h ; movaps	xmm0, xmmword ptr [edx + 0x10]
 db 00Fh,029h,080h,020h,007h,000h,000h ; movaps	xmmword ptr [eax + 0x720], xmm0
 db 00Fh,028h,042h,020h ; movaps	xmm0, xmmword ptr [edx + 0x20]
 db 00Fh,029h,080h,030h,007h,000h,000h ; movaps	xmmword ptr [eax + 0x730], xmm0
 db 083h,0B8h,0A0h,014h,000h,000h,000h ; cmp	dword ptr [eax + 0x14a0], 0x0
 db 00Fh,028h,04Ch,024h,010h ; movaps	xmm1, xmmword ptr [esp + 0x10]
 db 00Fh,028h,054h,024h,040h ; movaps	xmm2, xmmword ptr [esp + 0x40]
 db 00Fh,028h,05Ch,024h,070h ; movaps	xmm3, xmmword ptr [esp + 0x70]
 db 00Fh,084h,0B0h,001h,000h,000h ; je	0x585 <_tnk_cv2_b+0x585>
 db 08Bh,054h,024h,004h ; mov	edx, dword ptr [esp + 0x4]
 db 083h,0E2h,001h ; and	edx, 0x1
 db 009h,0DAh ; or	edx, ebx
 db 089h,054h,024h,004h ; mov	dword ptr [esp + 0x4], edx
 db 08Dh,0B8h,080h,015h,000h,000h ; lea	edi, [eax + 0x1580]
 db 031h,0DBh ; xor	ebx, ebx
 db 031h,0F6h ; xor	esi, esi
 db 031h,0D2h ; xor	edx, edx
 db 0EBh,014h ; jmp	0x404 <_tnk_cv2_b+0x404>
 db 046h ; inc	esi
 db 043h ; inc	ebx
 db 081h,0C7h,090h,000h,000h,000h ; add	edi, 0x90
 db 03Bh,098h,0A0h,014h,000h,000h ; cmp	ebx, dword ptr [eax + 0x14a0]
 db 00Fh,083h,081h,001h,000h,000h ; jae	0x585 <_tnk_cv2_b+0x585>
 db 083h,0BCh,098h,0C0h,014h,000h,000h,000h ; cmp	dword ptr [eax + 4*ebx + 0x14c0], 0x0
 db 00Fh,084h,08Eh,000h,000h,000h ; je	0x4a0 <_tnk_cv2_b+0x4a0>
 db 084h,0EDh ; test	ch, ch
 db 074h,03Ah ; je	0x450 <_tnk_cv2_b+0x450>
 db 089h,0D1h ; mov	ecx, edx
 db 08Dh,014h,076h ; lea	edx, [esi + 2*esi]
 db 0C1h,0E2h,004h ; shl	edx, 0x4
 db 00Fh,028h,047h,0E0h ; movaps	xmm0, xmmword ptr [edi - 0x20]
 db 00Fh,059h,0C1h ; mulps	xmm0, xmm1
 db 00Fh,029h,084h,010h,020h,011h,000h,000h ; movaps	xmmword ptr [eax + edx + 0x1120], xmm0
 db 00Fh,028h,047h,0F0h ; movaps	xmm0, xmmword ptr [edi - 0x10]
 db 00Fh,059h,0C2h ; mulps	xmm0, xmm2
 db 00Fh,029h,084h,010h,030h,011h,000h,000h ; movaps	xmmword ptr [eax + edx + 0x1130], xmm0
 db 00Fh,028h,007h ; movaps	xmm0, xmmword ptr [edi]
 db 00Fh,059h,0C3h ; mulps	xmm0, xmm3
 db 00Fh,029h,084h,010h,040h,011h,000h,000h ; movaps	xmmword ptr [eax + edx + 0x1140], xmm0
 db 089h,0CAh ; mov	edx, ecx
 db 08Ah,06Ch,024h,003h ; mov	ch, byte ptr [esp + 0x3]
 db 083h,07Ch,024h,004h,000h ; cmp	dword ptr [esp + 0x4], 0x0
 db 074h,099h ; je	0x3f0 <_tnk_cv2_b+0x3f0>
 db 089h,0D1h ; mov	ecx, edx
 db 089h,0F2h ; mov	edx, esi
 db 0C1h,0E2h,006h ; shl	edx, 0x6
 db 00Fh,028h,047h,080h ; movaps	xmm0, xmmword ptr [edi - 0x80]
 db 00Fh,059h,0C6h ; mulps	xmm0, xmm6
 db 00Fh,029h,084h,010h,010h,005h,000h,000h ; movaps	xmmword ptr [eax + edx + 0x510], xmm0
 db 00Fh,028h,047h,090h ; movaps	xmm0, xmmword ptr [edi - 0x70]
 db 00Fh,059h,0C5h ; mulps	xmm0, xmm5
 db 00Fh,029h,084h,010h,020h,005h,000h,000h ; movaps	xmmword ptr [eax + edx + 0x520], xmm0
 db 00Fh,028h,047h,0A0h ; movaps	xmm0, xmmword ptr [edi - 0x60]
 db 00Fh,059h,0C4h ; mulps	xmm0, xmm4
 db 00Fh,029h,084h,010h,030h,005h,000h,000h ; movaps	xmmword ptr [eax + edx + 0x530], xmm0
 db 089h,0CAh ; mov	edx, ecx
 db 08Ah,06Ch,024h,003h ; mov	ch, byte ptr [esp + 0x3]
 db 0E9h,05Ah,0FFh,0FFh,0FFh ; jmp	0x3f0 <_tnk_cv2_b+0x3f0>
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 090h ; nop
 db 083h,07Ch,024h,00Ch,000h ; cmp	dword ptr [esp + 0xc], 0x0
 db 074h,050h ; je	0x4f7 <_tnk_cv2_b+0x4f7>
 db 08Bh,045h,008h ; mov	eax, dword ptr [ebp + 0x8]
 db 08Bh,080h,0D8h,022h,000h,000h ; mov	eax, dword ptr [eax + 0x22d8]
 db 00Fh,0A3h,0D0h ; bt	eax, edx
 db 08Bh,045h,008h ; mov	eax, dword ptr [ebp + 0x8]
 db 073h,03Fh ; jae	0x4f7 <_tnk_cv2_b+0x4f7>
 db 089h,0D1h ; mov	ecx, edx
 db 08Dh,014h,052h ; lea	edx, [edx + 2*edx]
 db 0C1h,0E2h,004h ; shl	edx, 0x4
 db 00Fh,028h,047h,0B0h ; movaps	xmm0, xmmword ptr [edi - 0x50]
 db 00Fh,059h,044h,024h,050h ; mulps	xmm0, xmmword ptr [esp + 0x50]
 db 00Fh,029h,084h,010h,0A0h,00Fh,000h,000h ; movaps	xmmword ptr [eax + edx + 0xfa0], xmm0
 db 00Fh,028h,047h,0C0h ; movaps	xmm0, xmmword ptr [edi - 0x40]
 db 00Fh,059h,044h,024h,060h ; mulps	xmm0, xmmword ptr [esp + 0x60]
 db 00Fh,029h,084h,010h,0B0h,00Fh,000h,000h ; movaps	xmmword ptr [eax + edx + 0xfb0], xmm0
 db 00Fh,028h,047h,0D0h ; movaps	xmm0, xmmword ptr [edi - 0x30]
 db 00Fh,059h,0C7h ; mulps	xmm0, xmm7
 db 00Fh,029h,084h,010h,0C0h,00Fh,000h,000h ; movaps	xmmword ptr [eax + edx + 0xfc0], xmm0
 db 089h,0CAh ; mov	edx, ecx
 db 08Ah,06Ch,024h,003h ; mov	ch, byte ptr [esp + 0x3]
 db 08Dh,004h,052h ; lea	eax, [edx + 2*edx]
 db 084h,0EDh ; test	ch, ch
 db 074h,040h ; je	0x53e <_tnk_cv2_b+0x53e>
 db 089h,054h,024h,020h ; mov	dword ptr [esp + 0x20], edx
 db 089h,0C2h ; mov	edx, eax
 db 0C1h,0E2h,004h ; shl	edx, 0x4
 db 00Fh,028h,047h,0E0h ; movaps	xmm0, xmmword ptr [edi - 0x20]
 db 00Fh,059h,0C1h ; mulps	xmm0, xmm1
 db 08Bh,04Dh,008h ; mov	ecx, dword ptr [ebp + 0x8]
 db 00Fh,029h,084h,00Ah,0A0h,012h,000h,000h ; movaps	xmmword ptr [edx + ecx + 0x12a0], xmm0
 db 00Fh,028h,047h,0F0h ; movaps	xmm0, xmmword ptr [edi - 0x10]
 db 00Fh,059h,0C2h ; mulps	xmm0, xmm2
 db 00Fh,029h,084h,00Ah,0B0h,012h,000h,000h ; movaps	xmmword ptr [edx + ecx + 0x12b0], xmm0
 db 00Fh,028h,007h ; movaps	xmm0, xmmword ptr [edi]
 db 00Fh,059h,0C3h ; mulps	xmm0, xmm3
 db 00Fh,029h,084h,00Ah,0C0h,012h,000h,000h ; movaps	xmmword ptr [edx + ecx + 0x12c0], xmm0
 db 08Bh,054h,024h,020h ; mov	edx, dword ptr [esp + 0x20]
 db 08Ah,06Ch,024h,003h ; mov	ch, byte ptr [esp + 0x3]
 db 083h,07Ch,024h,004h,000h ; cmp	dword ptr [esp + 0x4], 0x0
 db 074h,037h ; je	0x57c <_tnk_cv2_b+0x57c>
 db 0C1h,0E0h,004h ; shl	eax, 0x4
 db 00Fh,028h,047h,080h ; movaps	xmm0, xmmword ptr [edi - 0x80]
 db 00Fh,059h,0C6h ; mulps	xmm0, xmm6
 db 08Bh,04Dh,008h ; mov	ecx, dword ptr [ebp + 0x8]
 db 00Fh,029h,084h,001h,020h,00Eh,000h,000h ; movaps	xmmword ptr [ecx + eax + 0xe20], xmm0
 db 00Fh,028h,047h,090h ; movaps	xmm0, xmmword ptr [edi - 0x70]
 db 00Fh,059h,0C5h ; mulps	xmm0, xmm5
 db 00Fh,029h,084h,001h,030h,00Eh,000h,000h ; movaps	xmmword ptr [ecx + eax + 0xe30], xmm0
 db 00Fh,028h,047h,0A0h ; movaps	xmm0, xmmword ptr [edi - 0x60]
 db 00Fh,059h,0C4h ; mulps	xmm0, xmm4
 db 00Fh,029h,084h,001h,040h,00Eh,000h,000h ; movaps	xmmword ptr [ecx + eax + 0xe40], xmm0
 db 08Ah,06Ch,024h,003h ; mov	ch, byte ptr [esp + 0x3]
 db 042h ; inc	edx
 db 08Bh,045h,008h ; mov	eax, dword ptr [ebp + 0x8]
 db 0E9h,06Ch,0FEh,0FFh,0FFh ; jmp	0x3f1 <_tnk_cv2_b+0x3f1>
 db 00Fh,028h,084h,024h,080h,000h,000h,000h ; movaps	xmm0, xmmword ptr [esp + 0x80]
 db 00Fh,029h,080h,040h,007h,000h,000h ; movaps	xmmword ptr [eax + 0x740], xmm0
 db 08Bh,04Dh,00Ch ; mov	ecx, dword ptr [ebp + 0xc]
 db 00Fh,029h,041h,030h ; movaps	xmmword ptr [ecx + 0x30], xmm0
 db 0C7h,080h,0DCh,022h,000h,000h,000h,000h,000h,000h ; mov	dword ptr [eax + 0x22dc], 0x0
 db 08Dh,065h,0F4h ; lea	esp, [ebp - 0xc]
 db 05Eh ; pop	esi
 db 05Fh ; pop	edi
 db 05Bh ; pop	ebx
 db 05Dh ; pop	ebp
 db 0C3h ; ret
_tnk_cv2_b endp
 db 0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh
 db 0CCh,0CCh,0CCh
public _tnq_pos
_tnq_pos proc near
 db 053h ; push	ebx
 db 056h ; push	esi
 db 057h ; push	edi
 db 055h ; push	ebp
 db 08Bh,044h,024h,014h ; mov	eax, dword ptr [esp + 0x14]
 db 08Bh,0B0h,040h,029h,000h,000h ; mov	esi, dword ptr [eax + 0x2940]
 db 08Bh,0B8h,044h,029h,000h,000h ; mov	edi, dword ptr [eax + 0x2944]
 db 08Bh,088h,0C0h,028h,000h,000h ; mov	ecx, dword ptr [eax + 0x28c0]
 db 08Bh,090h,0C4h,028h,000h,000h ; mov	edx, dword ptr [eax + 0x28c4]
 db 08Bh,098h,0BCh,028h,000h,000h ; mov	ebx, dword ptr [eax + 0x28bc]
 db 00Fh,0AFh,0D9h ; imul	ebx, ecx
 db 001h,0F3h ; add	ebx, esi
 db 053h ; push	ebx
 db 08Dh,02Ch,049h ; lea	ebp, [ecx + 2*ecx]
 db 08Dh,01Ch,052h ; lea	ebx, [edx + 2*edx]
 db 03Bh,034h,024h ; cmp	esi, dword ptr [esp]
 db 00Fh,083h,0AAh,001h,000h,000h ; jae	0x1e5 <_tnq_pos+0x1e5>
 db 00Fh,012h,006h ; movlps	xmm0, qword ptr [esi]   # xmm0 = mem[0,1],xmm0[2,3]
 db 00Fh,012h,00Ch,04Eh ; movlps	xmm1, qword ptr [esi + 2*ecx] # xmm1 = mem[0,1],xmm1[2,3]
 db 00Fh,012h,056h,004h ; movlps	xmm2, qword ptr [esi + 0x4] # xmm2 = mem[0,1],xmm2[2,3]
 db 00Fh,012h,05Ch,04Eh,004h ; movlps	xmm3, qword ptr [esi + 2*ecx + 0x4] # xmm3 = mem[0,1],xmm3[2,3]
 db 00Fh,016h,004h,00Eh ; movhps	xmm0, qword ptr [esi + ecx] # xmm0 = xmm0[0,1],mem[0,1]
 db 00Fh,016h,00Ch,02Eh ; movhps	xmm1, qword ptr [esi + ebp] # xmm1 = xmm1[0,1],mem[0,1]
 db 00Fh,016h,054h,00Eh,004h ; movhps	xmm2, qword ptr [esi + ecx + 0x4] # xmm2 = xmm2[0,1],mem[0,1]
 db 00Fh,016h,05Ch,02Eh,004h ; movhps	xmm3, qword ptr [esi + ebp + 0x4] # xmm3 = xmm3[0,1],mem[0,1]
 db 00Fh,028h,0E0h ; movaps	xmm4, xmm0
 db 00Fh,0C6h,0C1h,088h ; shufps	xmm0, xmm1, 0x88        # xmm0 = xmm0[0,2],xmm1[0,2]
 db 00Fh,0C6h,0D3h,0DDh ; shufps	xmm2, xmm3, 0xdd        # xmm2 = xmm2[1,3],xmm3[1,3]
 db 00Fh,0C6h,0E1h,0DDh ; shufps	xmm4, xmm1, 0xdd        # xmm4 = xmm4[1,3],xmm1[1,3]
 db 00Fh,028h,048h,030h ; movaps	xmm1, xmmword ptr [eax + 0x30]
 db 00Fh,059h,0C8h ; mulps	xmm1, xmm0
 db 00Fh,028h,058h,070h ; movaps	xmm3, xmmword ptr [eax + 0x70]
 db 00Fh,059h,0DCh ; mulps	xmm3, xmm4
 db 00Fh,028h,0A8h,0B0h,000h,000h,000h ; movaps	xmm5, xmmword ptr [eax + 0xb0]
 db 00Fh,059h,0EAh ; mulps	xmm5, xmm2
 db 00Fh,028h,038h ; movaps	xmm7, xmmword ptr [eax]
 db 00Fh,059h,0F8h ; mulps	xmm7, xmm0
 db 00Fh,058h,0CBh ; addps	xmm1, xmm3
 db 00Fh,028h,070h,040h ; movaps	xmm6, xmmword ptr [eax + 0x40]
 db 00Fh,059h,0F4h ; mulps	xmm6, xmm4
 db 00Fh,028h,098h,080h,000h,000h,000h ; movaps	xmm3, xmmword ptr [eax + 0x80]
 db 00Fh,059h,0DAh ; mulps	xmm3, xmm2
 db 00Fh,058h,0CDh ; addps	xmm1, xmm5
 db 00Fh,058h,0FEh ; addps	xmm7, xmm6
 db 00Fh,028h,070h,010h ; movaps	xmm6, xmmword ptr [eax + 0x10]
 db 00Fh,059h,0F0h ; mulps	xmm6, xmm0
 db 00Fh,058h,088h,0F0h,000h,000h,000h ; addps	xmm1, xmmword ptr [eax + 0xf0]
 db 00Fh,028h,068h,050h ; movaps	xmm5, xmmword ptr [eax + 0x50]
 db 00Fh,059h,0ECh ; mulps	xmm5, xmm4
 db 00Fh,058h,0FBh ; addps	xmm7, xmm3
 db 00Fh,028h,098h,090h,000h,000h,000h ; movaps	xmm3, xmmword ptr [eax + 0x90]
 db 00Fh,059h,0DAh ; mulps	xmm3, xmm2
 db 00Fh,059h,040h,020h ; mulps	xmm0, xmmword ptr [eax + 0x20]
 db 00Fh,058h,0F5h ; addps	xmm6, xmm5
 db 00Fh,053h,0E9h ; rcpps	xmm5, xmm1
 db 00Fh,059h,060h,060h ; mulps	xmm4, xmmword ptr [eax + 0x60]
 db 00Fh,058h,0F3h ; addps	xmm6, xmm3
 db 00Fh,028h,0D9h ; movaps	xmm3, xmm1
 db 00Fh,059h,0DDh ; mulps	xmm3, xmm5
 db 00Fh,059h,090h,0A0h,000h,000h,000h ; mulps	xmm2, xmmword ptr [eax + 0xa0]
 db 00Fh,058h,0C4h ; addps	xmm0, xmm4
 db 00Fh,028h,0A0h,050h,024h,000h,000h ; movaps	xmm4, xmmword ptr [eax + 0x2450]
 db 00Fh,05Ch,0E3h ; subps	xmm4, xmm3
 db 00Fh,058h,0B8h,0C0h,000h,000h,000h ; addps	xmm7, xmmword ptr [eax + 0xc0]
 db 00Fh,058h,0C2h ; addps	xmm0, xmm2
 db 00Fh,059h,0ECh ; mulps	xmm5, xmm4
 db 00Fh,058h,0B0h,0D0h,000h,000h,000h ; addps	xmm6, xmmword ptr [eax + 0xd0]
 db 00Fh,058h,080h,0E0h,000h,000h,000h ; addps	xmm0, xmmword ptr [eax + 0xe0]
 db 00Fh,059h,0CDh ; mulps	xmm1, xmm5
 db 00Fh,028h,098h,070h,008h,000h,000h ; movaps	xmm3, xmmword ptr [eax + 0x870]
 db 08Dh,034h,08Eh ; lea	esi, [esi + 4*ecx]
 db 00Fh,05Ch,0D9h ; subps	xmm3, xmm1
 db 00Fh,018h,00Ch,08Eh ; prefetcht0	byte ptr [esi + 4*ecx]
 db 00Fh,018h,04Ch,08Eh,040h ; prefetcht0	byte ptr [esi + 4*ecx + 0x40]
 db 00Fh,059h,0DDh ; mulps	xmm3, xmm5
 db 00Fh,058h,0EBh ; addps	xmm5, xmm3
 db 00Fh,059h,0FDh ; mulps	xmm7, xmm5
 db 00Fh,059h,0F5h ; mulps	xmm6, xmm5
 db 00Fh,059h,0C5h ; mulps	xmm0, xmm5
 db 00Fh,058h,0B8h,000h,001h,000h,000h ; addps	xmm7, xmmword ptr [eax + 0x100]
 db 00Fh,058h,0B0h,020h,001h,000h,000h ; addps	xmm6, xmmword ptr [eax + 0x120]
 db 00Fh,058h,080h,040h,001h,000h,000h ; addps	xmm0, xmmword ptr [eax + 0x140]
 db 00Fh,028h,0CFh ; movaps	xmm1, xmm7
 db 00Fh,028h,0D0h ; movaps	xmm2, xmm0
 db 00Fh,014h,0CEh ; unpcklps	xmm1, xmm6              # xmm1 = xmm1[0],xmm6[0],xmm1[1],xmm6[1]
 db 00Fh,014h,0D5h ; unpcklps	xmm2, xmm5              # xmm2 = xmm2[0],xmm5[0],xmm2[1],xmm5[1]
 db 00Fh,015h,0FEh ; unpckhps	xmm7, xmm6              # xmm7 = xmm7[2],xmm6[2],xmm7[3],xmm6[3]
 db 00Fh,015h,0C5h ; unpckhps	xmm0, xmm5              # xmm0 = xmm0[2],xmm5[2],xmm0[3],xmm5[3]
 db 00Fh,013h,00Fh ; movlps	qword ptr [edi], xmm1
 db 00Fh,013h,057h,008h ; movlps	qword ptr [edi + 0x8], xmm2
 db 00Fh,017h,00Ch,017h ; movhps	qword ptr [edi + edx], xmm1
 db 00Fh,017h,054h,017h,008h ; movhps	qword ptr [edi + edx + 0x8], xmm2
 db 00Fh,013h,03Ch,057h ; movlps	qword ptr [edi + 2*edx], xmm7
 db 00Fh,013h,044h,057h,008h ; movlps	qword ptr [edi + 2*edx + 0x8], xmm0
 db 00Fh,017h,03Ch,01Fh ; movhps	qword ptr [edi + ebx], xmm7
 db 00Fh,017h,044h,01Fh,008h ; movhps	qword ptr [edi + ebx + 0x8], xmm0
 db 066h,00Fh,0FAh,088h,080h,024h,000h,000h ; psubd	xmm1, xmmword ptr [eax + 0x2480]
 db 066h,00Fh,0FAh,0B8h,080h,024h,000h,000h ; psubd	xmm7, xmmword ptr [eax + 0x2480]
 db 066h,00Fh,0FAh,090h,090h,024h,000h,000h ; psubd	xmm2, xmmword ptr [eax + 0x2490]
 db 066h,00Fh,0FAh,080h,090h,024h,000h,000h ; psubd	xmm0, xmmword ptr [eax + 0x2490]
 db 066h,00Fh,066h,088h,0A0h,024h,000h,000h ; pcmpgtd	xmm1, xmmword ptr [eax + 0x24a0]
 db 066h,00Fh,066h,0B8h,0A0h,024h,000h,000h ; pcmpgtd	xmm7, xmmword ptr [eax + 0x24a0]
 db 066h,00Fh,066h,090h,0B0h,024h,000h,000h ; pcmpgtd	xmm2, xmmword ptr [eax + 0x24b0]
 db 066h,00Fh,066h,080h,0B0h,024h,000h,000h ; pcmpgtd	xmm0, xmmword ptr [eax + 0x24b0]
 db 066h,00Fh,0EBh,0CFh ; por	xmm1, xmm7
 db 066h,00Fh,0EBh,0D0h ; por	xmm2, xmm0
 db 066h,00Fh,06Bh,0CAh ; packssdw	xmm1, xmm2
 db 066h,00Fh,0EBh,088h,0C0h,024h,000h,000h ; por	xmm1, xmmword ptr [eax + 0x24c0]
 db 066h,00Fh,07Fh,088h,0C0h,024h,000h,000h ; movdqa	xmmword ptr [eax + 0x24c0], xmm1
 db 08Dh,03Ch,097h ; lea	edi, [edi + 4*edx]
 db 03Bh,034h,024h ; cmp	esi, dword ptr [esp]
 db 00Fh,082h,056h,0FEh,0FFh,0FFh ; jb	0x3b <_tnq_pos+0x3b>
 db 05Bh ; pop	ebx
 db 05Dh ; pop	ebp
 db 05Fh ; pop	edi
 db 05Eh ; pop	esi
 db 05Bh ; pop	ebx
 db 0C3h ; ret
_tnq_pos endp
 db 0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh
 db 0CCh,0CCh,0CCh,0CCh,0CCh
public _tnq_bbxy
_tnq_bbxy proc near
 db 055h ; push	ebp
 db 08Dh,02Ch,024h ; lea	ebp, [esp]
 db 057h ; push	edi
 db 056h ; push	esi
 db 083h,0E4h,0FCh ; and	esp, -0x4
 db 08Bh,045h,008h ; mov	eax, dword ptr [ebp + 0x8]
 db 066h,00Fh,0EFh,0C0h ; pxor	xmm0, xmm0
 db 08Bh,088h,0BCh,028h,000h,000h ; mov	ecx, dword ptr [eax + 0x28bc]
 db 00Fh,028h,098h,0D0h,024h,000h,000h ; movaps	xmm3, xmmword ptr [eax + 0x24d0]
 db 00Fh,028h,090h,0E0h,024h,000h,000h ; movaps	xmm2, xmmword ptr [eax + 0x24e0]
 db 083h,0F9h,002h ; cmp	ecx, 0x2
 db 072h,047h ; jb	0x70 <_tnq_bbxy+0x70>
 db 08Bh,090h,0C4h,028h,000h,000h ; mov	edx, dword ptr [eax + 0x28c4]
 db 00Fh,028h,088h,030h,009h,000h,000h ; movaps	xmm1, xmmword ptr [eax + 0x930]
 db 08Bh,0B0h,044h,029h,000h,000h ; mov	esi, dword ptr [eax + 0x2944]
 db 08Dh,03Ch,012h ; lea	edi, [edx + edx]
 db 0F2h,00Fh,010h,026h ; movsd	xmm4, qword ptr [esi]
 db 083h,0C1h,0FEh ; add	ecx, -0x2
 db 00Fh,016h,024h,016h ; movhps	xmm4, qword ptr [esi + edx]
 db 001h,0FEh ; add	esi, edi
 db 00Fh,028h,0ECh ; movaps	xmm5, xmm4
 db 083h,0F9h,001h ; cmp	ecx, 0x1
 db 00Fh,05Dh,0EBh ; minps	xmm5, xmm3
 db 00Fh,028h,0D9h ; movaps	xmm3, xmm1
 db 00Fh,054h,0DCh ; andps	xmm3, xmm4
 db 00Fh,05Fh,0E2h ; maxps	xmm4, xmm2
 db 066h,00Fh,076h,0D9h ; pcmpeqd	xmm3, xmm1
 db 066h,00Fh,0EBh,0C3h ; por	xmm0, xmm3
 db 00Fh,028h,0DDh ; movaps	xmm3, xmm5
 db 00Fh,028h,0D4h ; movaps	xmm2, xmm4
 db 077h,0D1h ; ja	0x3f <_tnq_bbxy+0x3f>
 db 0EBh,006h ; jmp	0x76 <_tnq_bbxy+0x76>
 db 00Fh,028h,0EBh ; movaps	xmm5, xmm3
 db 00Fh,028h,0E2h ; movaps	xmm4, xmm2
 db 00Fh,029h,0A8h,0D0h,024h,000h,000h ; movaps	xmmword ptr [eax + 0x24d0], xmm5
 db 00Fh,029h,0A0h,0E0h,024h,000h,000h ; movaps	xmmword ptr [eax + 0x24e0], xmm4
 db 066h,00Fh,07Fh,080h,0C0h,024h,000h,000h ; movdqa	xmmword ptr [eax + 0x24c0], xmm0
 db 08Dh,065h,0F8h ; lea	esp, [ebp - 0x8]
 db 05Eh ; pop	esi
 db 05Fh ; pop	edi
 db 05Dh ; pop	ebp
 db 0C3h ; ret
_tnq_bbxy endp
 db 0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh
 db 0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh
 db 0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh
public _tnq_vc
_tnq_vc proc near
 db 055h ; push	ebp
 db 08Dh,02Ch,024h ; lea	ebp, [esp]
 db 053h ; push	ebx
 db 057h ; push	edi
 db 056h ; push	esi
 db 083h,0E4h,0FCh ; and	esp, -0x4
 db 08Bh,045h,008h ; mov	eax, dword ptr [ebp + 0x8]
 db 066h,00Fh,0EFh,0D2h ; pxor	xmm2, xmm2
 db 08Bh,088h,0BCh,028h,000h,000h ; mov	ecx, dword ptr [eax + 0x28bc]
 db 083h,0F9h,002h ; cmp	ecx, 0x2
 db 072h,07Bh ; jb	0x97 <_tnq_vc+0x97>
 db 08Bh,090h,0C4h,028h,000h,000h ; mov	edx, dword ptr [eax + 0x28c4]
 db 00Fh,028h,080h,0F0h,024h,000h,000h ; movaps	xmm0, xmmword ptr [eax + 0x24f0]
 db 00Fh,028h,088h,000h,025h,000h,000h ; movaps	xmm1, xmmword ptr [eax + 0x2500]
 db 00Fh,028h,098h,010h,025h,000h,000h ; movaps	xmm3, xmmword ptr [eax + 0x2510]
 db 00Fh,028h,0A0h,020h,025h,000h,000h ; movaps	xmm4, xmmword ptr [eax + 0x2520]
 db 08Bh,0B0h,044h,029h,000h,000h ; mov	esi, dword ptr [eax + 0x2944]
 db 08Bh,0B8h,04Ch,029h,000h,000h ; mov	edi, dword ptr [eax + 0x294c]
 db 08Dh,01Ch,012h ; lea	ebx, [edx + edx]
 db 0F2h,00Fh,010h,02Eh ; movsd	xmm5, qword ptr [esi]
 db 00Fh,028h,0F1h ; movaps	xmm6, xmm1
 db 083h,0C1h,0FEh ; add	ecx, -0x2
 db 00Fh,016h,02Ch,016h ; movhps	xmm5, qword ptr [esi + edx]
 db 001h,0DEh ; add	esi, ebx
 db 00Fh,0C2h,0F5h,001h ; cmpltps	xmm6, xmm5
 db 00Fh,0C2h,0E8h,001h ; cmpltps	xmm5, xmm0
 db 00Fh,054h,0EBh ; andps	xmm5, xmm3
 db 00Fh,054h,0F4h ; andps	xmm6, xmm4
 db 00Fh,056h,0F5h ; orps	xmm6, xmm5
 db 00Fh,028h,0EEh ; movaps	xmm5, xmm6
 db 066h,00Fh,073h,0D5h,020h ; psrlq	xmm5, 0x20
 db 066h,00Fh,0EBh,0EEh ; por	xmm5, xmm6
 db 066h,00Fh,070h,0F5h,008h ; pshufd	xmm6, xmm5, 0x8
 db 066h,00Fh,0EBh,0D5h ; por	xmm2, xmm5
 db 066h,00Fh,06Bh,0F6h ; packssdw	xmm6, xmm6
 db 066h,00Fh,067h,0F6h ; packuswb	xmm6, xmm6
 db 066h,00Fh,07Eh,037h ; movd	dword ptr [edi], xmm6
 db 083h,0C7h,002h ; add	edi, 0x2
 db 083h,0F9h,001h ; cmp	ecx, 0x1
 db 077h,0B6h ; ja	0x4d <_tnq_vc+0x4d>
 db 066h,00Fh,07Fh,090h,0C0h,024h,000h,000h ; movdqa	xmmword ptr [eax + 0x24c0], xmm2
 db 08Dh,065h,0F4h ; lea	esp, [ebp - 0xc]
 db 05Eh ; pop	esi
 db 05Fh ; pop	edi
 db 05Bh ; pop	ebx
 db 05Dh ; pop	ebp
 db 0C3h ; ret
_tnq_vc endp
 db 0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh
 db 0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh
public _tnq_litp
_tnq_litp proc near
 db 055h ; push	ebp
 db 089h,0E5h ; mov	ebp, esp
 db 053h ; push	ebx
 db 057h ; push	edi
 db 056h ; push	esi
 db 083h,0E4h,0F0h ; and	esp, -0x10
 db 08Dh,0A4h,024h,030h,0FFh,0FFh,0FFh ; lea	esp, [esp - 0xd0]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 08Bh,082h,0C0h,028h,000h,000h ; mov	eax, dword ptr [edx + 0x28c0]
 db 08Bh,09Ah,048h,029h,000h,000h ; mov	ebx, dword ptr [edx + 0x2948]
 db 00Fh,028h,082h,0A0h,028h,000h,000h ; movaps	xmm0, xmmword ptr [edx + 0x28a0]
 db 08Bh,08Ah,040h,029h,000h,000h ; mov	ecx, dword ptr [edx + 0x2940]
 db 08Bh,0B2h,044h,029h,000h,000h ; mov	esi, dword ptr [edx + 0x2944]
 db 083h,0BAh,0B8h,028h,000h,000h,000h ; cmp	dword ptr [edx + 0x28b8], 0x0
 db 089h,044h,024h,010h ; mov	dword ptr [esp + 0x10], eax
 db 08Bh,082h,0C4h,028h,000h,000h ; mov	eax, dword ptr [edx + 0x28c4]
 db 00Fh,029h,084h,024h,0B0h,000h,000h,000h ; movaps	xmmword ptr [esp + 0xb0], xmm0
 db 089h,05Ch,024h,04Ch ; mov	dword ptr [esp + 0x4c], ebx
 db 089h,044h,024h,00Ch ; mov	dword ptr [esp + 0xc], eax
 db 08Bh,082h,0C8h,028h,000h,000h ; mov	eax, dword ptr [edx + 0x28c8]
 db 089h,044h,024h,044h ; mov	dword ptr [esp + 0x44], eax
 db 08Bh,082h,0B0h,028h,000h,000h ; mov	eax, dword ptr [edx + 0x28b0]
 db 089h,044h,024h,048h ; mov	dword ptr [esp + 0x48], eax
 db 08Bh,082h,0BCh,028h,000h,000h ; mov	eax, dword ptr [edx + 0x28bc]
 db 089h,044h,024h,018h ; mov	dword ptr [esp + 0x18], eax
 db 08Bh,082h,0B4h,028h,000h,000h ; mov	eax, dword ptr [edx + 0x28b4]
 db 00Fh,084h,0C7h,003h,000h,000h ; je	0x444 <_tnq_litp+0x444>
 db 085h,0C0h ; test	eax, eax
 db 08Bh,082h,0CCh,028h,000h,000h ; mov	eax, dword ptr [edx + 0x28cc]
 db 089h,044h,024h,020h ; mov	dword ptr [esp + 0x20], eax
 db 089h,0D0h ; mov	eax, edx
 db 00Fh,084h,0CAh,006h,000h,000h ; je	0x75b <_tnq_litp+0x75b>
 db 083h,07Ch,024h,018h,000h ; cmp	dword ptr [esp + 0x18], 0x0
 db 00Fh,084h,0A4h,00Bh,000h,000h ; je	0xc40 <_tnq_litp+0xc40>
 db 08Bh,054h,024h,010h ; mov	edx, dword ptr [esp + 0x10]
 db 08Dh,03Ch,012h ; lea	edi, [edx + edx]
 db 089h,07Ch,024h,07Ch ; mov	dword ptr [esp + 0x7c], edi
 db 08Dh,03Ch,0D5h,000h,000h,000h,000h ; lea	edi, [8*edx]
 db 089h,07Ch,024h,014h ; mov	dword ptr [esp + 0x14], edi
 db 08Bh,07Ch,024h,07Ch ; mov	edi, dword ptr [esp + 0x7c]
 db 08Dh,03Ch,0BFh ; lea	edi, [edi + 4*edi]
 db 089h,07Ch,024h,02Ch ; mov	dword ptr [esp + 0x2c], edi
 db 08Dh,03Ch,052h ; lea	edi, [edx + 2*edx]
 db 08Dh,014h,095h,000h,000h,000h,000h ; lea	edx, [4*edx]
 db 089h,0BCh,024h,0ACh,000h,000h,000h ; mov	dword ptr [esp + 0xac], edi
 db 08Bh,07Ch,024h,00Ch ; mov	edi, dword ptr [esp + 0xc]
 db 089h,054h,024h,028h ; mov	dword ptr [esp + 0x28], edx
 db 08Bh,054h,024h,00Ch ; mov	edx, dword ptr [esp + 0xc]
 db 08Dh,03Ch,07Fh ; lea	edi, [edi + 2*edi]
 db 08Dh,014h,095h,000h,000h,000h,000h ; lea	edx, [4*edx]
 db 089h,0BCh,024h,0A8h,000h,000h,000h ; mov	dword ptr [esp + 0xa8], edi
 db 089h,054h,024h,024h ; mov	dword ptr [esp + 0x24], edx
 db 08Dh,090h,0D0h,026h,000h,000h ; lea	edx, [eax + 0x26d0]
 db 031h,0FFh ; xor	edi, edi
 db 089h,094h,024h,0A4h,000h,000h,000h ; mov	dword ptr [esp + 0xa4], edx
 db 0E9h,033h,001h,000h,000h ; jmp	0x236 <_tnq_litp+0x236>
 db 08Bh,054h,024h,020h ; mov	edx, dword ptr [esp + 0x20]
 db 08Bh,07Ch,024h,010h ; mov	edi, dword ptr [esp + 0x10]
 db 08Bh,05Ch,024h,04Ch ; mov	ebx, dword ptr [esp + 0x4c]
 db 08Dh,004h,011h ; lea	eax, [ecx + edx]
 db 066h,00Fh,06Eh,024h,011h ; movd	xmm4, dword ptr [ecx + edx]
 db 08Bh,094h,024h,0ACh,000h,000h,000h ; mov	edx, dword ptr [esp + 0xac]
 db 066h,00Fh,06Eh,02Ch,002h ; movd	xmm5, dword ptr [edx + eax]
 db 08Bh,054h,024h,07Ch ; mov	edx, dword ptr [esp + 0x7c]
 db 066h,00Fh,06Eh,004h,007h ; movd	xmm0, dword ptr [edi + eax]
 db 08Bh,07Ch,024h,00Ch ; mov	edi, dword ptr [esp + 0xc]
 db 066h,00Fh,06Eh,034h,002h ; movd	xmm6, dword ptr [edx + eax]
 db 066h,00Fh,062h,0E0h ; punpckldq	xmm4, xmm0
 db 08Bh,045h,008h ; mov	eax, dword ptr [ebp + 0x8]
 db 08Bh,094h,024h,0A8h,000h,000h,000h ; mov	edx, dword ptr [esp + 0xa8]
 db 066h,00Fh,062h,0F5h ; punpckldq	xmm6, xmm5
 db 066h,00Fh,06Fh,0A8h,030h,01Fh,000h,000h ; movdqa	xmm5, xmmword ptr [eax + 0x1f30]
 db 066h,00Fh,06Ch,0E6h ; punpcklqdq	xmm4, xmm6
 db 066h,00Fh,06Fh,0C5h ; movdqa	xmm0, xmm5
 db 066h,00Fh,06Fh,0F4h ; movdqa	xmm6, xmm4
 db 066h,00Fh,06Fh,0FCh ; movdqa	xmm7, xmm4
 db 066h,00Fh,0DBh,0C4h ; pand	xmm0, xmm4
 db 066h,00Fh,072h,0D4h,018h ; psrld	xmm4, 0x18
 db 066h,00Fh,072h,0D6h,010h ; psrld	xmm6, 0x10
 db 066h,00Fh,072h,0D7h,008h ; psrld	xmm7, 0x8
 db 00Fh,05Bh,0C0h ; cvtdq2ps	xmm0, xmm0
 db 066h,00Fh,0DBh,0F5h ; pand	xmm6, xmm5
 db 066h,00Fh,0DBh,0FDh ; pand	xmm7, xmm5
 db 00Fh,05Bh,0F6h ; cvtdq2ps	xmm6, xmm6
 db 00Fh,05Bh,0EFh ; cvtdq2ps	xmm5, xmm7
 db 00Fh,059h,0C2h ; mulps	xmm0, xmm2
 db 00Fh,059h,0E9h ; mulps	xmm5, xmm1
 db 00Fh,059h,0F3h ; mulps	xmm6, xmm3
 db 00Fh,058h,080h,030h,028h,000h,000h ; addps	xmm0, xmmword ptr [eax + 0x2830]
 db 00Fh,028h,088h,060h,008h,000h,000h ; movaps	xmm1, xmmword ptr [eax + 0x860]
 db 00Fh,028h,0D1h ; movaps	xmm2, xmm1
 db 00Fh,028h,0D9h ; movaps	xmm3, xmm1
 db 00Fh,058h,0B0h,050h,028h,000h,000h ; addps	xmm6, xmmword ptr [eax + 0x2850]
 db 00Fh,058h,0A8h,040h,028h,000h,000h ; addps	xmm5, xmmword ptr [eax + 0x2840]
 db 00Fh,05Dh,0D0h ; minps	xmm2, xmm0
 db 00Fh,05Dh,0CEh ; minps	xmm1, xmm6
 db 00Fh,05Dh,0DDh ; minps	xmm3, xmm5
 db 066h,00Fh,05Bh,0C2h ; cvtps2dq	xmm0, xmm2
 db 066h,00Fh,05Bh,0D3h ; cvtps2dq	xmm2, xmm3
 db 066h,00Fh,05Bh,0C9h ; cvtps2dq	xmm1, xmm1
 db 066h,00Fh,06Bh,0C1h ; packssdw	xmm0, xmm1
 db 066h,00Fh,06Bh,0D4h ; packssdw	xmm2, xmm4
 db 066h,00Fh,067h,0C2h ; packuswb	xmm0, xmm2
 db 066h,00Fh,06Fh,094h,024h,0B0h,000h,000h,000h ; movdqa	xmm2, xmmword ptr [esp + 0xb0]
 db 066h,00Fh,06Fh,0C8h ; movdqa	xmm1, xmm0
 db 066h,00Fh,06Dh,0C8h ; punpckhqdq	xmm1, xmm0
 db 066h,00Fh,060h,0C1h ; punpcklbw	xmm0, xmm1
 db 066h,00Fh,06Fh,0C8h ; movdqa	xmm1, xmm0
 db 066h,00Fh,06Dh,0C8h ; punpckhqdq	xmm1, xmm0
 db 066h,00Fh,061h,0C1h ; punpcklwd	xmm0, xmm1
 db 066h,00Fh,06Fh,0C8h ; movdqa	xmm1, xmm0
 db 066h,00Fh,062h,0CAh ; punpckldq	xmm1, xmm2
 db 066h,00Fh,06Ah,0C2h ; punpckhdq	xmm0, xmm2
 db 066h,00Fh,0D6h,04Eh,010h ; movq	qword ptr [esi + 0x10], xmm1
 db 066h,00Fh,070h,0C9h,0EEh ; pshufd	xmm1, xmm1, 0xee
 db 066h,00Fh,070h,0D0h,0EEh ; pshufd	xmm2, xmm0, 0xee
 db 066h,00Fh,0D6h,04Ch,03Eh,010h ; movq	qword ptr [esi + edi + 0x10], xmm1
 db 066h,00Fh,0D6h,044h,07Eh,010h ; movq	qword ptr [esi + 2*edi + 0x10], xmm0
 db 08Bh,07Ch,024h,01Ch ; mov	edi, dword ptr [esp + 0x1c]
 db 066h,00Fh,0D6h,054h,016h,010h ; movq	qword ptr [esi + edx + 0x10], xmm2
 db 083h,0C7h,004h ; add	edi, 0x4
 db 003h,04Ch,024h,028h ; add	ecx, dword ptr [esp + 0x28]
 db 003h,074h,024h,024h ; add	esi, dword ptr [esp + 0x24]
 db 03Bh,07Ch,024h,018h ; cmp	edi, dword ptr [esp + 0x18]
 db 00Fh,083h,00Ah,00Ah,000h,000h ; jae	0xc40 <_tnq_litp+0xc40>
 db 08Bh,054h,024h,014h ; mov	edx, dword ptr [esp + 0x14]
 db 085h,0DBh ; test	ebx, ebx
 db 00Fh,018h,00Ch,011h ; prefetcht0	byte ptr [ecx + edx]
 db 08Bh,054h,024h,02Ch ; mov	edx, dword ptr [esp + 0x2c]
 db 00Fh,018h,00Ch,011h ; prefetcht0	byte ptr [ecx + edx]
 db 074h,006h ; je	0x250 <_tnq_litp+0x250>
 db 083h,03Ch,03Bh,000h ; cmp	dword ptr [ebx + edi], 0x0
 db 074h,0D1h ; je	0x221 <_tnq_litp+0x221>
 db 083h,07Ch,024h,048h,000h ; cmp	dword ptr [esp + 0x48], 0x0
 db 089h,07Ch,024h,01Ch ; mov	dword ptr [esp + 0x1c], edi
 db 074h,05Bh ; je	0x2b6 <_tnq_litp+0x2b6>
 db 089h,0F2h ; mov	edx, esi
 db 08Bh,074h,024h,044h ; mov	esi, dword ptr [esp + 0x44]
 db 08Bh,07Ch,024h,010h ; mov	edi, dword ptr [esp + 0x10]
 db 08Dh,01Ch,031h ; lea	ebx, [ecx + esi]
 db 0F2h,00Fh,010h,02Ch,031h ; movsd	xmm5, qword ptr [ecx + esi]
 db 0F3h,00Fh,010h,074h,031h,008h ; movss	xmm6, dword ptr [ecx + esi + 0x8]
 db 089h,0D6h ; mov	esi, edx
 db 08Dh,004h,03Bh ; lea	eax, [ebx + edi]
 db 0F2h,00Fh,010h,044h,01Fh,004h ; movsd	xmm0, qword ptr [edi + ebx + 0x4]
 db 00Fh,016h,02Ch,01Fh ; movhps	xmm5, qword ptr [edi + ebx]
 db 08Dh,01Ch,038h ; lea	ebx, [eax + edi]
 db 0F2h,00Fh,010h,00Ch,007h ; movsd	xmm1, qword ptr [edi + eax]
 db 0F3h,00Fh,010h,054h,007h,008h ; movss	xmm2, dword ptr [edi + eax + 0x8]
 db 00Fh,0C6h,0F0h,040h ; shufps	xmm6, xmm0, 0x40
 db 00Fh,028h,0C5h ; movaps	xmm0, xmm5
 db 08Bh,045h,008h ; mov	eax, dword ptr [ebp + 0x8]
 db 0F2h,00Fh,010h,05Ch,01Fh,004h ; movsd	xmm3, qword ptr [edi + ebx + 0x4]
 db 00Fh,016h,00Ch,01Fh ; movhps	xmm1, qword ptr [edi + ebx]
 db 00Fh,0C6h,0D3h,040h ; shufps	xmm2, xmm3, 0x40
 db 00Fh,0C6h,0C1h,088h ; shufps	xmm0, xmm1, 0x88
 db 00Fh,0C6h,0E9h,0DDh ; shufps	xmm5, xmm1, 0xdd
 db 00Fh,0C6h,0F2h,0DDh ; shufps	xmm6, xmm2, 0xdd
 db 0EBh,009h ; jmp	0x2bf <_tnq_litp+0x2bf>
 db 00Fh,057h,0F6h ; xorps	xmm6, xmm6
 db 00Fh,057h,0EDh ; xorps	xmm5, xmm5
 db 00Fh,057h,0C0h ; xorps	xmm0, xmm0
 db 08Bh,098h,0B0h,028h,000h,000h ; mov	ebx, dword ptr [eax + 0x28b0]
 db 00Fh,028h,090h,060h,028h,000h,000h ; movaps	xmm2, xmmword ptr [eax + 0x2860]
 db 00Fh,028h,088h,070h,028h,000h,000h ; movaps	xmm1, xmmword ptr [eax + 0x2870]
 db 00Fh,028h,098h,080h,028h,000h,000h ; movaps	xmm3, xmmword ptr [eax + 0x2880]
 db 085h,0DBh ; test	ebx, ebx
 db 00Fh,084h,021h,0FEh,0FFh,0FFh ; je	0x103 <_tnq_litp+0x103>
 db 00Fh,028h,0E0h ; movaps	xmm4, xmm0
 db 00Fh,028h,0FDh ; movaps	xmm7, xmm5
 db 00Fh,029h,044h,024h,060h ; movaps	xmmword ptr [esp + 0x60], xmm0
 db 00Fh,029h,074h,024h,050h ; movaps	xmmword ptr [esp + 0x50], xmm6
 db 089h,0C7h ; mov	edi, eax
 db 00Fh,059h,0E0h ; mulps	xmm4, xmm0
 db 00Fh,059h,0FDh ; mulps	xmm7, xmm5
 db 00Fh,028h,0C6h ; movaps	xmm0, xmm6
 db 00Fh,059h,0C6h ; mulps	xmm0, xmm6
 db 00Fh,058h,0FCh ; addps	xmm7, xmm4
 db 00Fh,058h,0C7h ; addps	xmm0, xmm7
 db 00Fh,028h,0B8h,080h,029h,000h,000h ; movaps	xmm7, xmmword ptr [eax + 0x2980]
 db 00Fh,028h,0F0h ; movaps	xmm6, xmm0
 db 00Fh,0C2h,0F8h,001h ; cmpltps	xmm7, xmm0
 db 00Fh,0C2h,0B0h,070h,029h,000h,000h,001h ; cmpltps	xmm6, xmmword ptr [eax + 0x2970]
 db 00Fh,028h,0E7h ; movaps	xmm4, xmm7
 db 00Fh,056h,0E6h ; orps	xmm4, xmm6
 db 00Fh,029h,074h,024h,030h ; movaps	xmmword ptr [esp + 0x30], xmm6
 db 00Fh,050h,0C4h ; movmskps	eax, xmm4
 db 085h,0C0h ; test	eax, eax
 db 074h,05Ch ; je	0x38a <_tnq_litp+0x38a>
 db 00Fh,028h,044h,024h,030h ; movaps	xmm0, xmmword ptr [esp + 0x30]
 db 00Fh,054h,0BFh,0A0h,029h,000h,000h ; andps	xmm7, xmmword ptr [edi + 0x29a0]
 db 00Fh,055h,0A7h,070h,008h,000h,000h ; andnps	xmm4, xmmword ptr [edi + 0x870]
 db 00Fh,028h,074h,024h,050h ; movaps	xmm6, xmmword ptr [esp + 0x50]
 db 00Fh,054h,087h,090h,029h,000h,000h ; andps	xmm0, xmmword ptr [edi + 0x2990]
 db 00Fh,056h,0F8h ; orps	xmm7, xmm0
 db 00Fh,028h,044h,024h,060h ; movaps	xmm0, xmmword ptr [esp + 0x60]
 db 00Fh,056h,0E7h ; orps	xmm4, xmm7
 db 00Fh,059h,0ECh ; mulps	xmm5, xmm4
 db 00Fh,059h,0C4h ; mulps	xmm0, xmm4
 db 00Fh,059h,0F4h ; mulps	xmm6, xmm4
 db 00Fh,028h,0E0h ; movaps	xmm4, xmm0
 db 00Fh,028h,0FDh ; movaps	xmm7, xmm5
 db 00Fh,029h,044h,024h,060h ; movaps	xmmword ptr [esp + 0x60], xmm0
 db 00Fh,028h,0C6h ; movaps	xmm0, xmm6
 db 00Fh,029h,06Ch,024h,030h ; movaps	xmmword ptr [esp + 0x30], xmm5
 db 00Fh,029h,074h,024h,050h ; movaps	xmmword ptr [esp + 0x50], xmm6
 db 00Fh,059h,0E4h ; mulps	xmm4, xmm4
 db 00Fh,059h,0FDh ; mulps	xmm7, xmm5
 db 00Fh,059h,0C6h ; mulps	xmm0, xmm6
 db 00Fh,058h,0FCh ; addps	xmm7, xmm4
 db 00Fh,058h,0C7h ; addps	xmm0, xmm7
 db 0EBh,005h ; jmp	0x38f <_tnq_litp+0x38f>
 db 00Fh,029h,06Ch,024h,030h ; movaps	xmmword ptr [esp + 0x30], xmm5
 db 00Fh,052h,0F8h ; rsqrtps	xmm7, xmm0
 db 00Fh,028h,0AFh,080h,008h,000h,000h ; movaps	xmm5, xmmword ptr [edi + 0x880]
 db 00Fh,028h,0A7h,060h,024h,000h,000h ; movaps	xmm4, xmmword ptr [edi + 0x2460]
 db 08Bh,084h,024h,0A4h,000h,000h,000h ; mov	eax, dword ptr [esp + 0xa4]
 db 00Fh,059h,0C5h ; mulps	xmm0, xmm5
 db 00Fh,028h,0F7h ; movaps	xmm6, xmm7
 db 00Fh,059h,0F0h ; mulps	xmm6, xmm0
 db 00Fh,059h,0F7h ; mulps	xmm6, xmm7
 db 00Fh,05Ch,0E6h ; subps	xmm4, xmm6
 db 00Fh,059h,0E7h ; mulps	xmm4, xmm7
 db 00Fh,028h,07Ch,024h,060h ; movaps	xmm7, xmmword ptr [esp + 0x60]
 db 00Fh,059h,0C4h ; mulps	xmm0, xmm4
 db 00Fh,059h,0C4h ; mulps	xmm0, xmm4
 db 00Fh,05Ch,0E8h ; subps	xmm5, xmm0
 db 00Fh,028h,087h,060h,001h,000h,000h ; movaps	xmm0, xmmword ptr [edi + 0x160]
 db 00Fh,029h,084h,024h,080h,000h,000h,000h ; movaps	xmmword ptr [esp + 0x80], xmm0
 db 00Fh,028h,044h,024h,050h ; movaps	xmm0, xmmword ptr [esp + 0x50]
 db 00Fh,059h,0ECh ; mulps	xmm5, xmm4
 db 00Fh,058h,0ECh ; addps	xmm5, xmm4
 db 00Fh,029h,0ACh,024h,090h,000h,000h,000h ; movaps	xmmword ptr [esp + 0x90], xmm5
 db 00Fh,028h,0B0h,060h,0FEh,0FFh,0FFh ; movaps	xmm6, xmmword ptr [eax - 0x1a0]
 db 00Fh,028h,0A8h,070h,0FEh,0FFh,0FFh ; movaps	xmm5, xmmword ptr [eax - 0x190]
 db 00Fh,028h,0A0h,080h,0FEh,0FFh,0FFh ; movaps	xmm4, xmmword ptr [eax - 0x180]
 db 00Fh,059h,0F7h ; mulps	xmm6, xmm7
 db 00Fh,059h,06Ch,024h,030h ; mulps	xmm5, xmmword ptr [esp + 0x30]
 db 00Fh,059h,0E0h ; mulps	xmm4, xmm0
 db 00Fh,058h,0EEh ; addps	xmm5, xmm6
 db 00Fh,028h,070h,0F0h ; movaps	xmm6, xmmword ptr [eax - 0x10]
 db 00Fh,058h,0E5h ; addps	xmm4, xmm5
 db 00Fh,028h,068h,0E0h ; movaps	xmm5, xmmword ptr [eax - 0x20]
 db 00Fh,059h,0A4h,024h,090h,000h,000h,000h ; mulps	xmm4, xmmword ptr [esp + 0x90]
 db 00Fh,05Fh,0A4h,024h,080h,000h,000h,000h ; maxps	xmm4, xmmword ptr [esp + 0x80]
 db 00Fh,059h,0ECh ; mulps	xmm5, xmm4
 db 00Fh,059h,0F4h ; mulps	xmm6, xmm4
 db 00Fh,059h,020h ; mulps	xmm4, xmmword ptr [eax]
 db 083h,0C0h,030h ; add	eax, 0x30
 db 04Bh ; dec	ebx
 db 00Fh,058h,0D5h ; addps	xmm2, xmm5
 db 00Fh,058h,0CEh ; addps	xmm1, xmm6
 db 00Fh,058h,0DCh ; addps	xmm3, xmm4
 db 075h,0AAh ; jne	0x3e9 <_tnq_litp+0x3e9>
 db 0E9h,0BFh,0FCh,0FFh,0FFh ; jmp	0x103 <_tnq_litp+0x103>
 db 085h,0C0h ; test	eax, eax
 db 00Fh,084h,0CAh,005h,000h,000h ; je	0xa16 <_tnq_litp+0xa16>
 db 083h,07Ch,024h,018h,000h ; cmp	dword ptr [esp + 0x18], 0x0
 db 00Fh,084h,0E9h,007h,000h,000h ; je	0xc40 <_tnq_litp+0xc40>
 db 08Bh,054h,024h,010h ; mov	edx, dword ptr [esp + 0x10]
 db 08Bh,07Ch,024h,00Ch ; mov	edi, dword ptr [esp + 0xc]
 db 08Dh,004h,0D5h,000h,000h,000h,000h ; lea	eax, [8*edx]
 db 08Dh,03Ch,07Fh ; lea	edi, [edi + 2*edi]
 db 089h,044h,024h,01Ch ; mov	dword ptr [esp + 0x1c], eax
 db 08Dh,004h,012h ; lea	eax, [edx + edx]
 db 08Dh,014h,095h,000h,000h,000h,000h ; lea	edx, [4*edx]
 db 089h,07Ch,024h,028h ; mov	dword ptr [esp + 0x28], edi
 db 08Dh,004h,080h ; lea	eax, [eax + 4*eax]
 db 089h,054h,024h,014h ; mov	dword ptr [esp + 0x14], edx
 db 08Bh,054h,024h,00Ch ; mov	edx, dword ptr [esp + 0xc]
 db 089h,044h,024h,020h ; mov	dword ptr [esp + 0x20], eax
 db 08Dh,014h,095h,000h,000h,000h,000h ; lea	edx, [4*edx]
 db 08Bh,045h,008h ; mov	eax, dword ptr [ebp + 0x8]
 db 089h,054h,024h,02Ch ; mov	dword ptr [esp + 0x2c], edx
 db 08Dh,090h,0D0h,026h,000h,000h ; lea	edx, [eax + 0x26d0]
 db 089h,054h,024h,024h ; mov	dword ptr [esp + 0x24], edx
 db 031h,0D2h ; xor	edx, edx
 db 0E9h,0A4h,000h,000h,000h ; jmp	0x54d <_tnq_litp+0x54d>
 db 08Bh,045h,008h ; mov	eax, dword ptr [ebp + 0x8]
 db 08Bh,07Ch,024h,00Ch ; mov	edi, dword ptr [esp + 0xc]
 db 08Bh,05Ch,024h,04Ch ; mov	ebx, dword ptr [esp + 0x4c]
 db 00Fh,028h,088h,060h,008h,000h,000h ; movaps	xmm1, xmmword ptr [eax + 0x860]
 db 00Fh,028h,0C1h ; movaps	xmm0, xmm1
 db 00Fh,028h,0D1h ; movaps	xmm2, xmm1
 db 00Fh,05Dh,0CEh ; minps	xmm1, xmm6
 db 00Fh,05Dh,0C5h ; minps	xmm0, xmm5
 db 00Fh,05Dh,0D4h ; minps	xmm2, xmm4
 db 066h,00Fh,05Bh,0C9h ; cvtps2dq	xmm1, xmm1
 db 066h,00Fh,05Bh,0C0h ; cvtps2dq	xmm0, xmm0
 db 066h,00Fh,05Bh,0D2h ; cvtps2dq	xmm2, xmm2
 db 066h,00Fh,06Bh,090h,090h,028h,000h,000h ; packssdw	xmm2, xmmword ptr [eax + 0x2890]
 db 066h,00Fh,06Bh,0C1h ; packssdw	xmm0, xmm1
 db 066h,00Fh,067h,0C2h ; packuswb	xmm0, xmm2
 db 066h,00Fh,06Fh,094h,024h,0B0h,000h,000h,000h ; movdqa	xmm2, xmmword ptr [esp + 0xb0]
 db 066h,00Fh,06Fh,0C8h ; movdqa	xmm1, xmm0
 db 066h,00Fh,06Dh,0C8h ; punpckhqdq	xmm1, xmm0
 db 066h,00Fh,060h,0C1h ; punpcklbw	xmm0, xmm1
 db 066h,00Fh,06Fh,0C8h ; movdqa	xmm1, xmm0
 db 066h,00Fh,06Dh,0C8h ; punpckhqdq	xmm1, xmm0
 db 066h,00Fh,061h,0C1h ; punpcklwd	xmm0, xmm1
 db 066h,00Fh,06Fh,0C8h ; movdqa	xmm1, xmm0
 db 066h,00Fh,062h,0CAh ; punpckldq	xmm1, xmm2
 db 066h,00Fh,06Ah,0C2h ; punpckhdq	xmm0, xmm2
 db 066h,00Fh,0D6h,04Eh,010h ; movq	qword ptr [esi + 0x10], xmm1
 db 066h,00Fh,070h,0C9h,0EEh ; pshufd	xmm1, xmm1, 0xee
 db 066h,00Fh,0D6h,04Ch,03Eh,010h ; movq	qword ptr [esi + edi + 0x10], xmm1
 db 066h,00Fh,0D6h,044h,07Eh,010h ; movq	qword ptr [esi + 2*edi + 0x10], xmm0
 db 066h,00Fh,070h,0C8h,0EEh ; pshufd	xmm1, xmm0, 0xee
 db 08Bh,07Ch,024h,028h ; mov	edi, dword ptr [esp + 0x28]
 db 066h,00Fh,0D6h,04Ch,03Eh,010h ; movq	qword ptr [esi + edi + 0x10], xmm1
 db 083h,0C2h,004h ; add	edx, 0x4
 db 003h,04Ch,024h,014h ; add	ecx, dword ptr [esp + 0x14]
 db 003h,074h,024h,02Ch ; add	esi, dword ptr [esp + 0x2c]
 db 03Bh,054h,024h,018h ; cmp	edx, dword ptr [esp + 0x18]
 db 00Fh,083h,0F3h,006h,000h,000h ; jae	0xc40 <_tnq_litp+0xc40>
 db 08Bh,07Ch,024h,01Ch ; mov	edi, dword ptr [esp + 0x1c]
 db 085h,0DBh ; test	ebx, ebx
 db 00Fh,018h,00Ch,039h ; prefetcht0	byte ptr [ecx + edi]
 db 08Bh,07Ch,024h,020h ; mov	edi, dword ptr [esp + 0x20]
 db 00Fh,018h,00Ch,039h ; prefetcht0	byte ptr [ecx + edi]
 db 074h,006h ; je	0x567 <_tnq_litp+0x567>
 db 083h,03Ch,013h,000h ; cmp	dword ptr [ebx + edx], 0x0
 db 074h,0D1h ; je	0x538 <_tnq_litp+0x538>
 db 083h,07Ch,024h,048h,000h ; cmp	dword ptr [esp + 0x48], 0x0
 db 074h,062h ; je	0x5d0 <_tnq_litp+0x5d0>
 db 089h,074h,024h,030h ; mov	dword ptr [esp + 0x30], esi
 db 08Bh,074h,024h,044h ; mov	esi, dword ptr [esp + 0x44]
 db 08Bh,07Ch,024h,010h ; mov	edi, dword ptr [esp + 0x10]
 db 08Dh,01Ch,031h ; lea	ebx, [ecx + esi]
 db 0F2h,00Fh,010h,014h,031h ; movsd	xmm2, qword ptr [ecx + esi]
 db 0F3h,00Fh,010h,06Ch,031h,008h ; movss	xmm5, dword ptr [ecx + esi + 0x8]
 db 08Bh,074h,024h,030h ; mov	esi, dword ptr [esp + 0x30]
 db 08Dh,004h,03Bh ; lea	eax, [ebx + edi]
 db 0F2h,00Fh,010h,044h,01Fh,004h ; movsd	xmm0, qword ptr [edi + ebx + 0x4]
 db 00Fh,016h,014h,01Fh ; movhps	xmm2, qword ptr [edi + ebx]
 db 08Dh,01Ch,038h ; lea	ebx, [eax + edi]
 db 0F3h,00Fh,010h,05Ch,007h,008h ; movss	xmm3, dword ptr [edi + eax + 0x8]
 db 0F2h,00Fh,010h,00Ch,007h ; movsd	xmm1, qword ptr [edi + eax]
 db 00Fh,0C6h,0E8h,040h ; shufps	xmm5, xmm0, 0x40
 db 00Fh,028h,0C2h ; movaps	xmm0, xmm2
 db 08Bh,045h,008h ; mov	eax, dword ptr [ebp + 0x8]
 db 0F2h,00Fh,010h,064h,01Fh,004h ; movsd	xmm4, qword ptr [edi + ebx + 0x4]
 db 00Fh,016h,00Ch,01Fh ; movhps	xmm1, qword ptr [edi + ebx]
 db 00Fh,0C6h,0DCh,040h ; shufps	xmm3, xmm4, 0x40
 db 00Fh,0C6h,0C1h,088h ; shufps	xmm0, xmm1, 0x88
 db 00Fh,0C6h,0D1h,0DDh ; shufps	xmm2, xmm1, 0xdd
 db 00Fh,0C6h,0EBh,0DDh ; shufps	xmm5, xmm3, 0xdd
 db 00Fh,028h,0DDh ; movaps	xmm3, xmm5
 db 0EBh,009h ; jmp	0x5d9 <_tnq_litp+0x5d9>
 db 00Fh,057h,0DBh ; xorps	xmm3, xmm3
 db 00Fh,057h,0D2h ; xorps	xmm2, xmm2
 db 00Fh,057h,0C0h ; xorps	xmm0, xmm0
 db 08Bh,098h,0B0h,028h,000h,000h ; mov	ebx, dword ptr [eax + 0x28b0]
 db 00Fh,028h,0A8h,030h,028h,000h,000h ; movaps	xmm5, xmmword ptr [eax + 0x2830]
 db 00Fh,028h,0A0h,040h,028h,000h,000h ; movaps	xmm4, xmmword ptr [eax + 0x2840]
 db 00Fh,028h,0B0h,050h,028h,000h,000h ; movaps	xmm6, xmmword ptr [eax + 0x2850]
 db 085h,0DBh ; test	ebx, ebx
 db 00Fh,084h,0ADh,0FEh,0FFh,0FFh ; je	0x4a9 <_tnq_litp+0x4a9>
 db 00Fh,028h,0C8h ; movaps	xmm1, xmm0
 db 00Fh,028h,0FAh ; movaps	xmm7, xmm2
 db 00Fh,029h,044h,024h,060h ; movaps	xmmword ptr [esp + 0x60], xmm0
 db 00Fh,029h,05Ch,024h,050h ; movaps	xmmword ptr [esp + 0x50], xmm3
 db 089h,0C7h ; mov	edi, eax
 db 00Fh,059h,0C8h ; mulps	xmm1, xmm0
 db 00Fh,059h,0FAh ; mulps	xmm7, xmm2
 db 00Fh,028h,0C3h ; movaps	xmm0, xmm3
 db 00Fh,059h,0C3h ; mulps	xmm0, xmm3
 db 00Fh,058h,0F9h ; addps	xmm7, xmm1
 db 00Fh,058h,0C7h ; addps	xmm0, xmm7
 db 00Fh,028h,0B8h,080h,029h,000h,000h ; movaps	xmm7, xmmword ptr [eax + 0x2980]
 db 00Fh,028h,0D8h ; movaps	xmm3, xmm0
 db 00Fh,0C2h,0F8h,001h ; cmpltps	xmm7, xmm0
 db 00Fh,0C2h,098h,070h,029h,000h,000h,001h ; cmpltps	xmm3, xmmword ptr [eax + 0x2970]
 db 00Fh,028h,0CFh ; movaps	xmm1, xmm7
 db 00Fh,056h,0CBh ; orps	xmm1, xmm3
 db 00Fh,029h,05Ch,024h,030h ; movaps	xmmword ptr [esp + 0x30], xmm3
 db 00Fh,050h,0C1h ; movmskps	eax, xmm1
 db 085h,0C0h ; test	eax, eax
 db 074h,05Ch ; je	0x6a4 <_tnq_litp+0x6a4>
 db 00Fh,028h,044h,024h,030h ; movaps	xmm0, xmmword ptr [esp + 0x30]
 db 00Fh,054h,0BFh,0A0h,029h,000h,000h ; andps	xmm7, xmmword ptr [edi + 0x29a0]
 db 00Fh,055h,08Fh,070h,008h,000h,000h ; andnps	xmm1, xmmword ptr [edi + 0x870]
 db 00Fh,028h,05Ch,024h,050h ; movaps	xmm3, xmmword ptr [esp + 0x50]
 db 00Fh,054h,087h,090h,029h,000h,000h ; andps	xmm0, xmmword ptr [edi + 0x2990]
 db 00Fh,056h,0F8h ; orps	xmm7, xmm0
 db 00Fh,028h,044h,024h,060h ; movaps	xmm0, xmmword ptr [esp + 0x60]
 db 00Fh,056h,0CFh ; orps	xmm1, xmm7
 db 00Fh,059h,0D1h ; mulps	xmm2, xmm1
 db 00Fh,059h,0C1h ; mulps	xmm0, xmm1
 db 00Fh,059h,0D9h ; mulps	xmm3, xmm1
 db 00Fh,028h,0C8h ; movaps	xmm1, xmm0
 db 00Fh,028h,0FAh ; movaps	xmm7, xmm2
 db 00Fh,029h,044h,024h,060h ; movaps	xmmword ptr [esp + 0x60], xmm0
 db 00Fh,028h,0C3h ; movaps	xmm0, xmm3
 db 00Fh,029h,054h,024h,030h ; movaps	xmmword ptr [esp + 0x30], xmm2
 db 00Fh,029h,05Ch,024h,050h ; movaps	xmmword ptr [esp + 0x50], xmm3
 db 00Fh,059h,0C9h ; mulps	xmm1, xmm1
 db 00Fh,059h,0FAh ; mulps	xmm7, xmm2
 db 00Fh,059h,0C3h ; mulps	xmm0, xmm3
 db 00Fh,058h,0F9h ; addps	xmm7, xmm1
 db 00Fh,058h,0C7h ; addps	xmm0, xmm7
 db 0EBh,005h ; jmp	0x6a9 <_tnq_litp+0x6a9>
 db 00Fh,029h,054h,024h,030h ; movaps	xmmword ptr [esp + 0x30], xmm2
 db 00Fh,052h,0F8h ; rsqrtps	xmm7, xmm0
 db 00Fh,028h,097h,080h,008h,000h,000h ; movaps	xmm2, xmmword ptr [edi + 0x880]
 db 00Fh,028h,08Fh,060h,024h,000h,000h ; movaps	xmm1, xmmword ptr [edi + 0x2460]
 db 08Bh,044h,024h,024h ; mov	eax, dword ptr [esp + 0x24]
 db 00Fh,059h,0C2h ; mulps	xmm0, xmm2
 db 00Fh,028h,0DFh ; movaps	xmm3, xmm7
 db 00Fh,059h,0D8h ; mulps	xmm3, xmm0
 db 00Fh,059h,0DFh ; mulps	xmm3, xmm7
 db 00Fh,05Ch,0CBh ; subps	xmm1, xmm3
 db 00Fh,059h,0CFh ; mulps	xmm1, xmm7
 db 00Fh,028h,07Ch,024h,060h ; movaps	xmm7, xmmword ptr [esp + 0x60]
 db 00Fh,059h,0C1h ; mulps	xmm0, xmm1
 db 00Fh,059h,0C1h ; mulps	xmm0, xmm1
 db 00Fh,05Ch,0D0h ; subps	xmm2, xmm0
 db 00Fh,028h,087h,060h,001h,000h,000h ; movaps	xmm0, xmmword ptr [edi + 0x160]
 db 00Fh,029h,084h,024h,080h,000h,000h,000h ; movaps	xmmword ptr [esp + 0x80], xmm0
 db 00Fh,028h,044h,024h,050h ; movaps	xmm0, xmmword ptr [esp + 0x50]
 db 00Fh,059h,0D1h ; mulps	xmm2, xmm1
 db 00Fh,058h,0D1h ; addps	xmm2, xmm1
 db 00Fh,029h,094h,024h,090h,000h,000h,000h ; movaps	xmmword ptr [esp + 0x90], xmm2
 db 00Fh,028h,098h,060h,0FEh,0FFh,0FFh ; movaps	xmm3, xmmword ptr [eax - 0x1a0]
 db 00Fh,028h,090h,070h,0FEh,0FFh,0FFh ; movaps	xmm2, xmmword ptr [eax - 0x190]
 db 00Fh,028h,088h,080h,0FEh,0FFh,0FFh ; movaps	xmm1, xmmword ptr [eax - 0x180]
 db 00Fh,059h,0DFh ; mulps	xmm3, xmm7
 db 00Fh,059h,054h,024h,030h ; mulps	xmm2, xmmword ptr [esp + 0x30]
 db 00Fh,059h,0C8h ; mulps	xmm1, xmm0
 db 00Fh,058h,0D3h ; addps	xmm2, xmm3
 db 00Fh,028h,058h,0F0h ; movaps	xmm3, xmmword ptr [eax - 0x10]
 db 00Fh,058h,0CAh ; addps	xmm1, xmm2
 db 00Fh,028h,050h,0E0h ; movaps	xmm2, xmmword ptr [eax - 0x20]
 db 00Fh,059h,08Ch,024h,090h,000h,000h,000h ; mulps	xmm1, xmmword ptr [esp + 0x90]
 db 00Fh,05Fh,08Ch,024h,080h,000h,000h,000h ; maxps	xmm1, xmmword ptr [esp + 0x80]
 db 00Fh,059h,0D1h ; mulps	xmm2, xmm1
 db 00Fh,059h,0D9h ; mulps	xmm3, xmm1
 db 00Fh,059h,008h ; mulps	xmm1, xmmword ptr [eax]
 db 083h,0C0h,030h ; add	eax, 0x30
 db 04Bh ; dec	ebx
 db 00Fh,058h,0EAh ; addps	xmm5, xmm2
 db 00Fh,058h,0E3h ; addps	xmm4, xmm3
 db 00Fh,058h,0F1h ; addps	xmm6, xmm1
 db 075h,0AAh ; jne	0x700 <_tnq_litp+0x700>
 db 0E9h,04Eh,0FDh,0FFh,0FFh ; jmp	0x4a9 <_tnq_litp+0x4a9>
 db 083h,07Ch,024h,018h,000h ; cmp	dword ptr [esp + 0x18], 0x0
 db 00Fh,084h,0DAh,004h,000h,000h ; je	0xc40 <_tnq_litp+0xc40>
 db 08Bh,054h,024h,010h ; mov	edx, dword ptr [esp + 0x10]
 db 08Dh,03Ch,012h ; lea	edi, [edx + edx]
 db 089h,07Ch,024h,014h ; mov	dword ptr [esp + 0x14], edi
 db 08Dh,03Ch,0D5h,000h,000h,000h,000h ; lea	edi, [8*edx]
 db 089h,0BCh,024h,080h,000h,000h,000h ; mov	dword ptr [esp + 0x80], edi
 db 08Bh,07Ch,024h,014h ; mov	edi, dword ptr [esp + 0x14]
 db 08Dh,03Ch,0BFh ; lea	edi, [edi + 4*edi]
 db 089h,07Ch,024h,060h ; mov	dword ptr [esp + 0x60], edi
 db 08Dh,03Ch,052h ; lea	edi, [edx + 2*edx]
 db 08Dh,014h,095h,000h,000h,000h,000h ; lea	edx, [4*edx]
 db 089h,054h,024h,050h ; mov	dword ptr [esp + 0x50], edx
 db 08Bh,054h,024h,00Ch ; mov	edx, dword ptr [esp + 0xc]
 db 089h,07Ch,024h,02Ch ; mov	dword ptr [esp + 0x2c], edi
 db 08Bh,07Ch,024h,00Ch ; mov	edi, dword ptr [esp + 0xc]
 db 08Dh,014h,095h,000h,000h,000h,000h ; lea	edx, [4*edx]
 db 08Dh,03Ch,07Fh ; lea	edi, [edi + 2*edi]
 db 089h,054h,024h,01Ch ; mov	dword ptr [esp + 0x1c], edx
 db 08Dh,090h,0D0h,026h,000h,000h ; lea	edx, [eax + 0x26d0]
 db 089h,07Ch,024h,028h ; mov	dword ptr [esp + 0x28], edi
 db 089h,054h,024h,024h ; mov	dword ptr [esp + 0x24], edx
 db 031h,0D2h ; xor	edx, edx
 db 0E9h,029h,001h,000h,000h ; jmp	0x8f0 <_tnq_litp+0x8f0>
 db 08Bh,07Ch,024h,020h ; mov	edi, dword ptr [esp + 0x20]
 db 08Bh,05Ch,024h,04Ch ; mov	ebx, dword ptr [esp + 0x4c]
 db 08Dh,004h,039h ; lea	eax, [ecx + edi]
 db 066h,00Fh,06Eh,024h,039h ; movd	xmm4, dword ptr [ecx + edi]
 db 08Bh,07Ch,024h,010h ; mov	edi, dword ptr [esp + 0x10]
 db 066h,00Fh,06Eh,004h,007h ; movd	xmm0, dword ptr [edi + eax]
 db 08Bh,07Ch,024h,02Ch ; mov	edi, dword ptr [esp + 0x2c]
 db 066h,00Fh,06Eh,02Ch,007h ; movd	xmm5, dword ptr [edi + eax]
 db 08Bh,07Ch,024h,014h ; mov	edi, dword ptr [esp + 0x14]
 db 066h,00Fh,062h,0E0h ; punpckldq	xmm4, xmm0
 db 066h,00Fh,06Eh,034h,007h ; movd	xmm6, dword ptr [edi + eax]
 db 08Bh,045h,008h ; mov	eax, dword ptr [ebp + 0x8]
 db 08Bh,07Ch,024h,00Ch ; mov	edi, dword ptr [esp + 0xc]
 db 066h,00Fh,062h,0F5h ; punpckldq	xmm6, xmm5
 db 066h,00Fh,06Fh,0A8h,030h,01Fh,000h,000h ; movdqa	xmm5, xmmword ptr [eax + 0x1f30]
 db 066h,00Fh,06Ch,0E6h ; punpcklqdq	xmm4, xmm6
 db 066h,00Fh,06Fh,0C5h ; movdqa	xmm0, xmm5
 db 066h,00Fh,06Fh,0F4h ; movdqa	xmm6, xmm4
 db 066h,00Fh,06Fh,0FCh ; movdqa	xmm7, xmm4
 db 066h,00Fh,0DBh,0C4h ; pand	xmm0, xmm4
 db 066h,00Fh,072h,0D4h,018h ; psrld	xmm4, 0x18
 db 066h,00Fh,072h,0D6h,010h ; psrld	xmm6, 0x10
 db 066h,00Fh,072h,0D7h,008h ; psrld	xmm7, 0x8
 db 00Fh,05Bh,0C0h ; cvtdq2ps	xmm0, xmm0
 db 066h,00Fh,0DBh,0F5h ; pand	xmm6, xmm5
 db 066h,00Fh,0DBh,0FDh ; pand	xmm7, xmm5
 db 00Fh,05Bh,0F6h ; cvtdq2ps	xmm6, xmm6
 db 00Fh,05Bh,0EFh ; cvtdq2ps	xmm5, xmm7
 db 00Fh,059h,0C2h ; mulps	xmm0, xmm2
 db 00Fh,059h,0E9h ; mulps	xmm5, xmm1
 db 00Fh,059h,0F3h ; mulps	xmm6, xmm3
 db 00Fh,058h,080h,030h,028h,000h,000h ; addps	xmm0, xmmword ptr [eax + 0x2830]
 db 00Fh,028h,088h,060h,008h,000h,000h ; movaps	xmm1, xmmword ptr [eax + 0x860]
 db 00Fh,028h,0D1h ; movaps	xmm2, xmm1
 db 00Fh,028h,0D9h ; movaps	xmm3, xmm1
 db 00Fh,058h,0B0h,050h,028h,000h,000h ; addps	xmm6, xmmword ptr [eax + 0x2850]
 db 00Fh,058h,0A8h,040h,028h,000h,000h ; addps	xmm5, xmmword ptr [eax + 0x2840]
 db 00Fh,05Dh,0D0h ; minps	xmm2, xmm0
 db 00Fh,05Dh,0CEh ; minps	xmm1, xmm6
 db 00Fh,05Dh,0DDh ; minps	xmm3, xmm5
 db 066h,00Fh,05Bh,0C2h ; cvtps2dq	xmm0, xmm2
 db 066h,00Fh,05Bh,0D3h ; cvtps2dq	xmm2, xmm3
 db 066h,00Fh,05Bh,0C9h ; cvtps2dq	xmm1, xmm1
 db 066h,00Fh,06Bh,0C1h ; packssdw	xmm0, xmm1
 db 066h,00Fh,06Bh,0D4h ; packssdw	xmm2, xmm4
 db 066h,00Fh,067h,0C2h ; packuswb	xmm0, xmm2
 db 066h,00Fh,06Fh,094h,024h,0B0h,000h,000h,000h ; movdqa	xmm2, xmmword ptr [esp + 0xb0]
 db 066h,00Fh,06Fh,0C8h ; movdqa	xmm1, xmm0
 db 066h,00Fh,06Dh,0C8h ; punpckhqdq	xmm1, xmm0
 db 066h,00Fh,060h,0C1h ; punpcklbw	xmm0, xmm1
 db 066h,00Fh,06Fh,0C8h ; movdqa	xmm1, xmm0
 db 066h,00Fh,06Dh,0C8h ; punpckhqdq	xmm1, xmm0
 db 066h,00Fh,061h,0C1h ; punpcklwd	xmm0, xmm1
 db 066h,00Fh,06Fh,0C8h ; movdqa	xmm1, xmm0
 db 066h,00Fh,062h,0CAh ; punpckldq	xmm1, xmm2
 db 066h,00Fh,06Ah,0C2h ; punpckhdq	xmm0, xmm2
 db 066h,00Fh,0D6h,04Eh,010h ; movq	qword ptr [esi + 0x10], xmm1
 db 066h,00Fh,070h,0C9h,0EEh ; pshufd	xmm1, xmm1, 0xee
 db 066h,00Fh,0D6h,04Ch,03Eh,010h ; movq	qword ptr [esi + edi + 0x10], xmm1
 db 066h,00Fh,0D6h,044h,07Eh,010h ; movq	qword ptr [esi + 2*edi + 0x10], xmm0
 db 066h,00Fh,070h,0C8h,0EEh ; pshufd	xmm1, xmm0, 0xee
 db 08Bh,07Ch,024h,028h ; mov	edi, dword ptr [esp + 0x28]
 db 066h,00Fh,0D6h,04Ch,03Eh,010h ; movq	qword ptr [esi + edi + 0x10], xmm1
 db 083h,0C2h,004h ; add	edx, 0x4
 db 003h,04Ch,024h,050h ; add	ecx, dword ptr [esp + 0x50]
 db 003h,074h,024h,01Ch ; add	esi, dword ptr [esp + 0x1c]
 db 03Bh,054h,024h,018h ; cmp	edx, dword ptr [esp + 0x18]
 db 00Fh,083h,050h,003h,000h,000h ; jae	0xc40 <_tnq_litp+0xc40>
 db 08Bh,0BCh,024h,080h,000h,000h,000h ; mov	edi, dword ptr [esp + 0x80]
 db 085h,0DBh ; test	ebx, ebx
 db 00Fh,018h,00Ch,039h ; prefetcht0	byte ptr [ecx + edi]
 db 08Bh,07Ch,024h,060h ; mov	edi, dword ptr [esp + 0x60]
 db 00Fh,018h,00Ch,039h ; prefetcht0	byte ptr [ecx + edi]
 db 074h,006h ; je	0x90d <_tnq_litp+0x90d>
 db 083h,03Ch,013h,000h ; cmp	dword ptr [ebx + edx], 0x0
 db 074h,0CEh ; je	0x8db <_tnq_litp+0x8db>
 db 083h,07Ch,024h,048h,000h ; cmp	dword ptr [esp + 0x48], 0x0
 db 074h,05Fh ; je	0x973 <_tnq_litp+0x973>
 db 089h,074h,024h,030h ; mov	dword ptr [esp + 0x30], esi
 db 08Bh,074h,024h,044h ; mov	esi, dword ptr [esp + 0x44]
 db 08Bh,07Ch,024h,010h ; mov	edi, dword ptr [esp + 0x10]
 db 08Dh,01Ch,031h ; lea	ebx, [ecx + esi]
 db 0F2h,00Fh,010h,03Ch,031h ; movsd	xmm7, qword ptr [ecx + esi]
 db 0F3h,00Fh,010h,064h,031h,008h ; movss	xmm4, dword ptr [ecx + esi + 0x8]
 db 08Bh,074h,024h,030h ; mov	esi, dword ptr [esp + 0x30]
 db 08Dh,004h,03Bh ; lea	eax, [ebx + edi]
 db 00Fh,016h,03Ch,01Fh ; movhps	xmm7, qword ptr [edi + ebx]
 db 0F2h,00Fh,010h,044h,01Fh,004h ; movsd	xmm0, qword ptr [edi + ebx + 0x4]
 db 08Dh,01Ch,038h ; lea	ebx, [eax + edi]
 db 0F2h,00Fh,010h,00Ch,007h ; movsd	xmm1, qword ptr [edi + eax]
 db 0F3h,00Fh,010h,054h,007h,008h ; movss	xmm2, dword ptr [edi + eax + 0x8]
 db 00Fh,0C6h,0E0h,040h ; shufps	xmm4, xmm0, 0x40
 db 00Fh,028h,0F7h ; movaps	xmm6, xmm7
 db 08Bh,045h,008h ; mov	eax, dword ptr [ebp + 0x8]
 db 0F2h,00Fh,010h,05Ch,01Fh,004h ; movsd	xmm3, qword ptr [edi + ebx + 0x4]
 db 00Fh,016h,00Ch,01Fh ; movhps	xmm1, qword ptr [edi + ebx]
 db 00Fh,0C6h,0D3h,040h ; shufps	xmm2, xmm3, 0x40
 db 00Fh,0C6h,0F1h,088h ; shufps	xmm6, xmm1, 0x88
 db 00Fh,0C6h,0F9h,0DDh ; shufps	xmm7, xmm1, 0xdd
 db 00Fh,0C6h,0E2h,0DDh ; shufps	xmm4, xmm2, 0xdd
 db 0EBh,009h ; jmp	0x97c <_tnq_litp+0x97c>
 db 00Fh,057h,0E4h ; xorps	xmm4, xmm4
 db 00Fh,057h,0FFh ; xorps	xmm7, xmm7
 db 00Fh,057h,0F6h ; xorps	xmm6, xmm6
 db 08Bh,098h,0B0h,028h,000h,000h ; mov	ebx, dword ptr [eax + 0x28b0]
 db 00Fh,028h,090h,060h,028h,000h,000h ; movaps	xmm2, xmmword ptr [eax + 0x2860]
 db 00Fh,028h,088h,070h,028h,000h,000h ; movaps	xmm1, xmmword ptr [eax + 0x2870]
 db 00Fh,028h,098h,080h,028h,000h,000h ; movaps	xmm3, xmmword ptr [eax + 0x2880]
 db 085h,0DBh ; test	ebx, ebx
 db 00Fh,084h,028h,0FEh,0FFh,0FFh ; je	0x7c7 <_tnq_litp+0x7c7>
 db 00Fh,028h,080h,060h,001h,000h,000h ; movaps	xmm0, xmmword ptr [eax + 0x160]
 db 08Bh,044h,024h,024h ; mov	eax, dword ptr [esp + 0x24]
 db 00Fh,029h,0A4h,024h,090h,000h,000h,000h ; movaps	xmmword ptr [esp + 0x90], xmm4
 db 00Fh,029h,044h,024h,030h ; movaps	xmmword ptr [esp + 0x30], xmm0
 db 00Fh,028h,0A0h,060h,0FEh,0FFh,0FFh ; movaps	xmm4, xmmword ptr [eax - 0x1a0]
 db 00Fh,028h,0A8h,070h,0FEh,0FFh,0FFh ; movaps	xmm5, xmmword ptr [eax - 0x190]
 db 00Fh,028h,0C6h ; movaps	xmm0, xmm6
 db 00Fh,059h,0E6h ; mulps	xmm4, xmm6
 db 00Fh,059h,0EFh ; mulps	xmm5, xmm7
 db 00Fh,028h,0F7h ; movaps	xmm6, xmm7
 db 00Fh,028h,0B8h,080h,0FEh,0FFh,0FFh ; movaps	xmm7, xmmword ptr [eax - 0x180]
 db 00Fh,059h,0BCh,024h,090h,000h,000h,000h ; mulps	xmm7, xmmword ptr [esp + 0x90]
 db 00Fh,058h,0ECh ; addps	xmm5, xmm4
 db 00Fh,028h,060h,0E0h ; movaps	xmm4, xmmword ptr [eax - 0x20]
 db 00Fh,058h,0FDh ; addps	xmm7, xmm5
 db 00Fh,028h,068h,0F0h ; movaps	xmm5, xmmword ptr [eax - 0x10]
 db 00Fh,05Fh,07Ch,024h,030h ; maxps	xmm7, xmmword ptr [esp + 0x30]
 db 00Fh,059h,0E7h ; mulps	xmm4, xmm7
 db 00Fh,059h,0EFh ; mulps	xmm5, xmm7
 db 00Fh,059h,038h ; mulps	xmm7, xmmword ptr [eax]
 db 083h,0C0h,030h ; add	eax, 0x30
 db 04Bh ; dec	ebx
 db 00Fh,058h,0DFh ; addps	xmm3, xmm7
 db 00Fh,058h,0D4h ; addps	xmm2, xmm4
 db 00Fh,058h,0CDh ; addps	xmm1, xmm5
 db 00Fh,028h,0FEh ; movaps	xmm7, xmm6
 db 00Fh,028h,0F0h ; movaps	xmm6, xmm0
 db 075h,0A6h ; jne	0x9b7 <_tnq_litp+0x9b7>
 db 0E9h,0B1h,0FDh,0FFh,0FFh ; jmp	0x7c7 <_tnq_litp+0x7c7>
 db 083h,07Ch,024h,018h,000h ; cmp	dword ptr [esp + 0x18], 0x0
 db 00Fh,084h,01Fh,002h,000h,000h ; je	0xc40 <_tnq_litp+0xc40>
 db 08Bh,054h,024h,010h ; mov	edx, dword ptr [esp + 0x10]
 db 08Bh,07Ch,024h,00Ch ; mov	edi, dword ptr [esp + 0xc]
 db 08Dh,004h,0D5h,000h,000h,000h,000h ; lea	eax, [8*edx]
 db 08Dh,03Ch,07Fh ; lea	edi, [edi + 2*edi]
 db 089h,084h,024h,080h,000h,000h,000h ; mov	dword ptr [esp + 0x80], eax
 db 08Dh,004h,012h ; lea	eax, [edx + edx]
 db 08Dh,014h,095h,000h,000h,000h,000h ; lea	edx, [4*edx]
 db 089h,07Ch,024h,020h ; mov	dword ptr [esp + 0x20], edi
 db 08Dh,004h,080h ; lea	eax, [eax + 4*eax]
 db 089h,054h,024h,050h ; mov	dword ptr [esp + 0x50], edx
 db 08Bh,054h,024h,00Ch ; mov	edx, dword ptr [esp + 0xc]
 db 089h,044h,024h,060h ; mov	dword ptr [esp + 0x60], eax
 db 08Dh,014h,095h,000h,000h,000h,000h ; lea	edx, [4*edx]
 db 08Bh,045h,008h ; mov	eax, dword ptr [ebp + 0x8]
 db 089h,054h,024h,01Ch ; mov	dword ptr [esp + 0x1c], edx
 db 08Dh,090h,0D0h,026h,000h,000h ; lea	edx, [eax + 0x26d0]
 db 089h,054h,024h,014h ; mov	dword ptr [esp + 0x14], edx
 db 031h,0D2h ; xor	edx, edx
 db 0E9h,0A4h,000h,000h,000h ; jmp	0xb1a <_tnq_litp+0xb1a>
 db 08Bh,045h,008h ; mov	eax, dword ptr [ebp + 0x8]
 db 08Bh,07Ch,024h,00Ch ; mov	edi, dword ptr [esp + 0xc]
 db 08Bh,05Ch,024h,04Ch ; mov	ebx, dword ptr [esp + 0x4c]
 db 00Fh,028h,088h,060h,008h,000h,000h ; movaps	xmm1, xmmword ptr [eax + 0x860]
 db 00Fh,028h,0C1h ; movaps	xmm0, xmm1
 db 00Fh,028h,0D1h ; movaps	xmm2, xmm1
 db 00Fh,05Dh,0CEh ; minps	xmm1, xmm6
 db 00Fh,05Dh,0C5h ; minps	xmm0, xmm5
 db 00Fh,05Dh,0D4h ; minps	xmm2, xmm4
 db 066h,00Fh,05Bh,0C9h ; cvtps2dq	xmm1, xmm1
 db 066h,00Fh,05Bh,0C0h ; cvtps2dq	xmm0, xmm0
 db 066h,00Fh,05Bh,0D2h ; cvtps2dq	xmm2, xmm2
 db 066h,00Fh,06Bh,090h,090h,028h,000h,000h ; packssdw	xmm2, xmmword ptr [eax + 0x2890]
 db 066h,00Fh,06Bh,0C1h ; packssdw	xmm0, xmm1
 db 066h,00Fh,067h,0C2h ; packuswb	xmm0, xmm2
 db 066h,00Fh,06Fh,094h,024h,0B0h,000h,000h,000h ; movdqa	xmm2, xmmword ptr [esp + 0xb0]
 db 066h,00Fh,06Fh,0C8h ; movdqa	xmm1, xmm0
 db 066h,00Fh,06Dh,0C8h ; punpckhqdq	xmm1, xmm0
 db 066h,00Fh,060h,0C1h ; punpcklbw	xmm0, xmm1
 db 066h,00Fh,06Fh,0C8h ; movdqa	xmm1, xmm0
 db 066h,00Fh,06Dh,0C8h ; punpckhqdq	xmm1, xmm0
 db 066h,00Fh,061h,0C1h ; punpcklwd	xmm0, xmm1
 db 066h,00Fh,06Fh,0C8h ; movdqa	xmm1, xmm0
 db 066h,00Fh,062h,0CAh ; punpckldq	xmm1, xmm2
 db 066h,00Fh,06Ah,0C2h ; punpckhdq	xmm0, xmm2
 db 066h,00Fh,0D6h,04Eh,010h ; movq	qword ptr [esi + 0x10], xmm1
 db 066h,00Fh,070h,0C9h,0EEh ; pshufd	xmm1, xmm1, 0xee
 db 066h,00Fh,0D6h,04Ch,03Eh,010h ; movq	qword ptr [esi + edi + 0x10], xmm1
 db 066h,00Fh,0D6h,044h,07Eh,010h ; movq	qword ptr [esi + 2*edi + 0x10], xmm0
 db 066h,00Fh,070h,0C8h,0EEh ; pshufd	xmm1, xmm0, 0xee
 db 08Bh,07Ch,024h,020h ; mov	edi, dword ptr [esp + 0x20]
 db 066h,00Fh,0D6h,04Ch,03Eh,010h ; movq	qword ptr [esi + edi + 0x10], xmm1
 db 083h,0C2h,004h ; add	edx, 0x4
 db 003h,04Ch,024h,050h ; add	ecx, dword ptr [esp + 0x50]
 db 003h,074h,024h,01Ch ; add	esi, dword ptr [esp + 0x1c]
 db 03Bh,054h,024h,018h ; cmp	edx, dword ptr [esp + 0x18]
 db 00Fh,083h,026h,001h,000h,000h ; jae	0xc40 <_tnq_litp+0xc40>
 db 08Bh,0BCh,024h,080h,000h,000h,000h ; mov	edi, dword ptr [esp + 0x80]
 db 085h,0DBh ; test	ebx, ebx
 db 00Fh,018h,00Ch,039h ; prefetcht0	byte ptr [ecx + edi]
 db 08Bh,07Ch,024h,060h ; mov	edi, dword ptr [esp + 0x60]
 db 00Fh,018h,00Ch,039h ; prefetcht0	byte ptr [ecx + edi]
 db 074h,006h ; je	0xb37 <_tnq_litp+0xb37>
 db 083h,03Ch,013h,000h ; cmp	dword ptr [ebx + edx], 0x0
 db 074h,0CEh ; je	0xb05 <_tnq_litp+0xb05>
 db 083h,07Ch,024h,048h,000h ; cmp	dword ptr [esp + 0x48], 0x0
 db 074h,05Fh ; je	0xb9d <_tnq_litp+0xb9d>
 db 089h,074h,024h,030h ; mov	dword ptr [esp + 0x30], esi
 db 08Bh,074h,024h,044h ; mov	esi, dword ptr [esp + 0x44]
 db 08Bh,07Ch,024h,010h ; mov	edi, dword ptr [esp + 0x10]
 db 08Dh,01Ch,031h ; lea	ebx, [ecx + esi]
 db 0F2h,00Fh,010h,03Ch,031h ; movsd	xmm7, qword ptr [ecx + esi]
 db 0F3h,00Fh,010h,04Ch,031h,008h ; movss	xmm1, dword ptr [ecx + esi + 0x8]
 db 08Bh,074h,024h,030h ; mov	esi, dword ptr [esp + 0x30]
 db 08Dh,004h,03Bh ; lea	eax, [ebx + edi]
 db 00Fh,016h,03Ch,01Fh ; movhps	xmm7, qword ptr [edi + ebx]
 db 0F2h,00Fh,010h,044h,01Fh,004h ; movsd	xmm0, qword ptr [edi + ebx + 0x4]
 db 08Dh,01Ch,038h ; lea	ebx, [eax + edi]
 db 0F2h,00Fh,010h,024h,007h ; movsd	xmm4, qword ptr [edi + eax]
 db 0F3h,00Fh,010h,05Ch,007h,008h ; movss	xmm3, dword ptr [edi + eax + 0x8]
 db 00Fh,0C6h,0C8h,040h ; shufps	xmm1, xmm0, 0x40
 db 00Fh,028h,0D7h ; movaps	xmm2, xmm7
 db 08Bh,045h,008h ; mov	eax, dword ptr [ebp + 0x8]
 db 0F2h,00Fh,010h,06Ch,01Fh,004h ; movsd	xmm5, qword ptr [edi + ebx + 0x4]
 db 00Fh,016h,024h,01Fh ; movhps	xmm4, qword ptr [edi + ebx]
 db 00Fh,0C6h,0DDh,040h ; shufps	xmm3, xmm5, 0x40
 db 00Fh,0C6h,0D4h,088h ; shufps	xmm2, xmm4, 0x88
 db 00Fh,0C6h,0FCh,0DDh ; shufps	xmm7, xmm4, 0xdd
 db 00Fh,0C6h,0CBh,0DDh ; shufps	xmm1, xmm3, 0xdd
 db 0EBh,009h ; jmp	0xba6 <_tnq_litp+0xba6>
 db 00Fh,057h,0D2h ; xorps	xmm2, xmm2
 db 00Fh,057h,0FFh ; xorps	xmm7, xmm7
 db 00Fh,057h,0C9h ; xorps	xmm1, xmm1
 db 08Bh,098h,0B0h,028h,000h,000h ; mov	ebx, dword ptr [eax + 0x28b0]
 db 00Fh,028h,0A8h,030h,028h,000h,000h ; movaps	xmm5, xmmword ptr [eax + 0x2830]
 db 00Fh,028h,0A0h,040h,028h,000h,000h ; movaps	xmm4, xmmword ptr [eax + 0x2840]
 db 00Fh,028h,0B0h,050h,028h,000h,000h ; movaps	xmm6, xmmword ptr [eax + 0x2850]
 db 085h,0DBh ; test	ebx, ebx
 db 00Fh,084h,0ADh,0FEh,0FFh,0FFh ; je	0xa76 <_tnq_litp+0xa76>
 db 00Fh,028h,080h,060h,001h,000h,000h ; movaps	xmm0, xmmword ptr [eax + 0x160]
 db 08Bh,044h,024h,014h ; mov	eax, dword ptr [esp + 0x14]
 db 00Fh,029h,08Ch,024h,090h,000h,000h,000h ; movaps	xmmword ptr [esp + 0x90], xmm1
 db 00Fh,029h,044h,024h,030h ; movaps	xmmword ptr [esp + 0x30], xmm0
 db 00Fh,028h,088h,060h,0FEh,0FFh,0FFh ; movaps	xmm1, xmmword ptr [eax - 0x1a0]
 db 00Fh,028h,098h,070h,0FEh,0FFh,0FFh ; movaps	xmm3, xmmword ptr [eax - 0x190]
 db 00Fh,028h,0C2h ; movaps	xmm0, xmm2
 db 00Fh,059h,0CAh ; mulps	xmm1, xmm2
 db 00Fh,059h,0DFh ; mulps	xmm3, xmm7
 db 00Fh,028h,0D7h ; movaps	xmm2, xmm7
 db 00Fh,028h,0B8h,080h,0FEh,0FFh,0FFh ; movaps	xmm7, xmmword ptr [eax - 0x180]
 db 00Fh,059h,0BCh,024h,090h,000h,000h,000h ; mulps	xmm7, xmmword ptr [esp + 0x90]
 db 00Fh,058h,0D9h ; addps	xmm3, xmm1
 db 00Fh,028h,048h,0E0h ; movaps	xmm1, xmmword ptr [eax - 0x20]
 db 00Fh,058h,0FBh ; addps	xmm7, xmm3
 db 00Fh,028h,058h,0F0h ; movaps	xmm3, xmmword ptr [eax - 0x10]
 db 00Fh,05Fh,07Ch,024h,030h ; maxps	xmm7, xmmword ptr [esp + 0x30]
 db 00Fh,059h,0CFh ; mulps	xmm1, xmm7
 db 00Fh,059h,0DFh ; mulps	xmm3, xmm7
 db 00Fh,059h,038h ; mulps	xmm7, xmmword ptr [eax]
 db 083h,0C0h,030h ; add	eax, 0x30
 db 04Bh ; dec	ebx
 db 00Fh,058h,0F7h ; addps	xmm6, xmm7
 db 00Fh,058h,0E9h ; addps	xmm5, xmm1
 db 00Fh,058h,0E3h ; addps	xmm4, xmm3
 db 00Fh,028h,0FAh ; movaps	xmm7, xmm2
 db 00Fh,028h,0D0h ; movaps	xmm2, xmm0
 db 075h,0A6h ; jne	0xbe1 <_tnq_litp+0xbe1>
 db 0E9h,036h,0FEh,0FFh,0FFh ; jmp	0xa76 <_tnq_litp+0xa76>
 db 08Dh,065h,0F4h ; lea	esp, [ebp - 0xc]
 db 05Eh ; pop	esi
 db 05Fh ; pop	edi
 db 05Bh ; pop	ebx
 db 05Dh ; pop	ebp
 db 0C3h ; ret
_tnq_litp endp
 db 0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh
 db 0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh
 db 0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh
 db 0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh
public _tnq_lit4p
_tnq_lit4p proc near
 db 055h ; push	ebp
 db 08Dh,02Ch,024h ; lea	ebp, [esp]
 db 083h,0E4h,0F0h ; and	esp, -0x10
 db 08Dh,064h,024h,090h ; lea	esp, [esp - 0x70]
 db 08Bh,045h,008h ; mov	eax, dword ptr [ebp + 0x8]
 db 00Fh,028h,0A0h,0F0h,007h,000h,000h ; movaps	xmm4, xmmword ptr [eax + 0x7f0]
 db 00Fh,028h,098h,000h,008h,000h,000h ; movaps	xmm3, xmmword ptr [eax + 0x800]
 db 00Fh,028h,090h,010h,008h,000h,000h ; movaps	xmm2, xmmword ptr [eax + 0x810]
 db 083h,0B8h,0B8h,028h,000h,000h,000h ; cmp	dword ptr [eax + 0x28b8], 0x0
 db 08Bh,090h,0B4h,028h,000h,000h ; mov	edx, dword ptr [eax + 0x28b4]
 db 00Fh,028h,080h,060h,001h,000h,000h ; movaps	xmm0, xmmword ptr [eax + 0x160]
 db 08Bh,088h,0B0h,028h,000h,000h ; mov	ecx, dword ptr [eax + 0x28b0]
 db 00Fh,084h,0DAh,000h,000h,000h ; je	0x11d <_tnq_lit4p+0x11d>
 db 00Fh,028h,088h,020h,008h,000h,000h ; movaps	xmm1, xmmword ptr [eax + 0x820]
 db 085h,0D2h ; test	edx, edx
 db 00Fh,028h,0B8h,060h,028h,000h,000h ; movaps	xmm7, xmmword ptr [eax + 0x2860]
 db 00Fh,028h,0A8h,070h,028h,000h,000h ; movaps	xmm5, xmmword ptr [eax + 0x2870]
 db 00Fh,028h,0B0h,080h,028h,000h,000h ; movaps	xmm6, xmmword ptr [eax + 0x2880]
 db 00Fh,029h,04Ch,024h,040h ; movaps	xmmword ptr [esp + 0x40], xmm1
 db 00Fh,084h,077h,001h,000h,000h ; je	0x1e3 <_tnq_lit4p+0x1e3>
 db 085h,0C9h ; test	ecx, ecx
 db 00Fh,084h,0CAh,003h,000h,000h ; je	0x43e <_tnq_lit4p+0x43e>
 db 00Fh,029h,044h,024h,050h ; movaps	xmmword ptr [esp + 0x50], xmm0
 db 00Fh,028h,0C4h ; movaps	xmm0, xmm4
 db 00Fh,029h,064h,024h,010h ; movaps	xmmword ptr [esp + 0x10], xmm4
 db 00Fh,028h,0E3h ; movaps	xmm4, xmm3
 db 00Fh,028h,0CAh ; movaps	xmm1, xmm2
 db 00Fh,059h,0D2h ; mulps	xmm2, xmm2
 db 00Fh,059h,0C0h ; mulps	xmm0, xmm0
 db 00Fh,059h,0E3h ; mulps	xmm4, xmm3
 db 00Fh,058h,0E0h ; addps	xmm4, xmm0
 db 00Fh,058h,0D4h ; addps	xmm2, xmm4
 db 00Fh,028h,0A0h,080h,029h,000h,000h ; movaps	xmm4, xmmword ptr [eax + 0x2980]
 db 00Fh,028h,0C2h ; movaps	xmm0, xmm2
 db 00Fh,0C2h,0E2h,001h ; cmpltps	xmm4, xmm2
 db 00Fh,0C2h,080h,070h,029h,000h,000h,001h ; cmpltps	xmm0, xmmword ptr [eax + 0x2970]
 db 00Fh,029h,024h,024h ; movaps	xmmword ptr [esp], xmm4
 db 00Fh,056h,0E0h ; orps	xmm4, xmm0
 db 00Fh,029h,044h,024h,030h ; movaps	xmmword ptr [esp + 0x30], xmm0
 db 00Fh,050h,0D4h ; movmskps	edx, xmm4
 db 085h,0D2h ; test	edx, edx
 db 00Fh,084h,0D9h,002h,000h,000h ; je	0x39c <_tnq_lit4p+0x39c>
 db 00Fh,028h,044h,024h,030h ; movaps	xmm0, xmmword ptr [esp + 0x30]
 db 00Fh,028h,014h,024h ; movaps	xmm2, xmmword ptr [esp]
 db 00Fh,055h,0A0h,070h,008h,000h,000h ; andnps	xmm4, xmmword ptr [eax + 0x870]
 db 00Fh,054h,080h,090h,029h,000h,000h ; andps	xmm0, xmmword ptr [eax + 0x2990]
 db 00Fh,054h,090h,0A0h,029h,000h,000h ; andps	xmm2, xmmword ptr [eax + 0x29a0]
 db 00Fh,056h,0D0h ; orps	xmm2, xmm0
 db 00Fh,028h,044h,024h,010h ; movaps	xmm0, xmmword ptr [esp + 0x10]
 db 00Fh,056h,0E2h ; orps	xmm4, xmm2
 db 00Fh,059h,0DCh ; mulps	xmm3, xmm4
 db 00Fh,059h,0C4h ; mulps	xmm0, xmm4
 db 00Fh,059h,0CCh ; mulps	xmm1, xmm4
 db 00Fh,028h,0E3h ; movaps	xmm4, xmm3
 db 00Fh,029h,044h,024h,010h ; movaps	xmmword ptr [esp + 0x10], xmm0
 db 00Fh,059h,0C0h ; mulps	xmm0, xmm0
 db 00Fh,028h,0D1h ; movaps	xmm2, xmm1
 db 00Fh,029h,01Ch,024h ; movaps	xmmword ptr [esp], xmm3
 db 00Fh,029h,04Ch,024h,020h ; movaps	xmmword ptr [esp + 0x20], xmm1
 db 00Fh,059h,0E3h ; mulps	xmm4, xmm3
 db 00Fh,059h,0D1h ; mulps	xmm2, xmm1
 db 00Fh,058h,0E0h ; addps	xmm4, xmm0
 db 00Fh,058h,0D4h ; addps	xmm2, xmm4
 db 0E9h,08Bh,002h,000h,000h ; jmp	0x3a8 <_tnq_lit4p+0x3a8>
 db 00Fh,029h,064h,024h,010h ; movaps	xmmword ptr [esp + 0x10], xmm4
 db 085h,0D2h ; test	edx, edx
 db 00Fh,028h,0B0h,030h,028h,000h,000h ; movaps	xmm6, xmmword ptr [eax + 0x2830]
 db 00Fh,028h,0A0h,040h,028h,000h,000h ; movaps	xmm4, xmmword ptr [eax + 0x2840]
 db 00Fh,028h,0A8h,050h,028h,000h,000h ; movaps	xmm5, xmmword ptr [eax + 0x2850]
 db 00Fh,084h,0B0h,001h,000h,000h ; je	0x2ef <_tnq_lit4p+0x2ef>
 db 085h,0C9h ; test	ecx, ecx
 db 00Fh,084h,03Bh,004h,000h,000h ; je	0x582 <_tnq_lit4p+0x582>
 db 00Fh,028h,0CBh ; movaps	xmm1, xmm3
 db 00Fh,029h,044h,024h,050h ; movaps	xmmword ptr [esp + 0x50], xmm0
 db 00Fh,028h,044h,024h,010h ; movaps	xmm0, xmmword ptr [esp + 0x10]
 db 00Fh,029h,01Ch,024h ; movaps	xmmword ptr [esp], xmm3
 db 00Fh,059h,0CBh ; mulps	xmm1, xmm3
 db 00Fh,059h,0C0h ; mulps	xmm0, xmm0
 db 00Fh,028h,0DAh ; movaps	xmm3, xmm2
 db 00Fh,059h,0D2h ; mulps	xmm2, xmm2
 db 00Fh,058h,0C8h ; addps	xmm1, xmm0
 db 00Fh,028h,080h,080h,029h,000h,000h ; movaps	xmm0, xmmword ptr [eax + 0x2980]
 db 00Fh,058h,0D1h ; addps	xmm2, xmm1
 db 00Fh,028h,0CAh ; movaps	xmm1, xmm2
 db 00Fh,0C2h,0C2h,001h ; cmpltps	xmm0, xmm2
 db 00Fh,0C2h,088h,070h,029h,000h,000h,001h ; cmpltps	xmm1, xmmword ptr [eax + 0x2970]
 db 00Fh,028h,0F8h ; movaps	xmm7, xmm0
 db 00Fh,056h,0F9h ; orps	xmm7, xmm1
 db 00Fh,050h,0D7h ; movmskps	edx, xmm7
 db 085h,0D2h ; test	edx, edx
 db 00Fh,084h,056h,003h,000h,000h ; je	0x4e7 <_tnq_lit4p+0x4e7>
 db 00Fh,054h,088h,090h,029h,000h,000h ; andps	xmm1, xmmword ptr [eax + 0x2990]
 db 00Fh,054h,080h,0A0h,029h,000h,000h ; andps	xmm0, xmmword ptr [eax + 0x29a0]
 db 00Fh,055h,0B8h,070h,008h,000h,000h ; andnps	xmm7, xmmword ptr [eax + 0x870]
 db 00Fh,056h,0C1h ; orps	xmm0, xmm1
 db 00Fh,028h,00Ch,024h ; movaps	xmm1, xmmword ptr [esp]
 db 00Fh,056h,0F8h ; orps	xmm7, xmm0
 db 00Fh,028h,044h,024h,010h ; movaps	xmm0, xmmword ptr [esp + 0x10]
 db 00Fh,059h,0C7h ; mulps	xmm0, xmm7
 db 00Fh,059h,0CFh ; mulps	xmm1, xmm7
 db 00Fh,059h,0DFh ; mulps	xmm3, xmm7
 db 00Fh,029h,044h,024h,010h ; movaps	xmmword ptr [esp + 0x10], xmm0
 db 00Fh,029h,00Ch,024h ; movaps	xmmword ptr [esp], xmm1
 db 00Fh,059h,0C0h ; mulps	xmm0, xmm0
 db 00Fh,059h,0C9h ; mulps	xmm1, xmm1
 db 00Fh,028h,0D3h ; movaps	xmm2, xmm3
 db 00Fh,029h,05Ch,024h,020h ; movaps	xmmword ptr [esp + 0x20], xmm3
 db 00Fh,059h,0D3h ; mulps	xmm2, xmm3
 db 00Fh,058h,0C8h ; addps	xmm1, xmm0
 db 00Fh,058h,0D1h ; addps	xmm2, xmm1
 db 0E9h,009h,003h,000h,000h ; jmp	0x4ec <_tnq_lit4p+0x4ec>
 db 085h,0C9h ; test	ecx, ecx
 db 074h,05Fh ; je	0x246 <_tnq_lit4p+0x246>
 db 00Fh,029h,01Ch,024h ; movaps	xmmword ptr [esp], xmm3
 db 00Fh,028h,0DCh ; movaps	xmm3, xmm4
 db 08Dh,090h,0D0h,026h,000h,000h ; lea	edx, [eax + 0x26d0]
 db 00Fh,028h,0E0h ; movaps	xmm4, xmm0
 db 00Fh,029h,054h,024h,020h ; movaps	xmmword ptr [esp + 0x20], xmm2
 db 00Fh,028h,082h,060h,0FEh,0FFh,0FFh ; movaps	xmm0, xmmword ptr [edx - 0x1a0]
 db 00Fh,028h,08Ah,070h,0FEh,0FFh,0FFh ; movaps	xmm1, xmmword ptr [edx - 0x190]
 db 00Fh,028h,092h,080h,0FEh,0FFh,0FFh ; movaps	xmm2, xmmword ptr [edx - 0x180]
 db 00Fh,059h,0C3h ; mulps	xmm0, xmm3
 db 00Fh,059h,00Ch,024h ; mulps	xmm1, xmmword ptr [esp]
 db 00Fh,059h,054h,024h,020h ; mulps	xmm2, xmmword ptr [esp + 0x20]
 db 00Fh,058h,0C8h ; addps	xmm1, xmm0
 db 00Fh,028h,042h,0E0h ; movaps	xmm0, xmmword ptr [edx - 0x20]
 db 00Fh,058h,0D1h ; addps	xmm2, xmm1
 db 00Fh,028h,04Ah,0F0h ; movaps	xmm1, xmmword ptr [edx - 0x10]
 db 00Fh,05Fh,0D4h ; maxps	xmm2, xmm4
 db 00Fh,059h,0C2h ; mulps	xmm0, xmm2
 db 00Fh,059h,0CAh ; mulps	xmm1, xmm2
 db 00Fh,059h,012h ; mulps	xmm2, xmmword ptr [edx]
 db 083h,0C2h,030h ; add	edx, 0x30
 db 049h ; dec	ecx
 db 00Fh,058h,0F8h ; addps	xmm7, xmm0
 db 00Fh,058h,0E9h ; addps	xmm5, xmm1
 db 00Fh,058h,0F2h ; addps	xmm6, xmm2
 db 075h,0B6h ; jne	0x1fc <_tnq_lit4p+0x1fc>
 db 066h,00Fh,06Fh,088h,030h,01Fh,000h,000h ; movdqa	xmm1, xmmword ptr [eax + 0x1f30]
 db 066h,00Fh,06Fh,054h,024h,040h ; movdqa	xmm2, xmmword ptr [esp + 0x40]
 db 066h,00Fh,06Fh,0C1h ; movdqa	xmm0, xmm1
 db 066h,00Fh,06Fh,0DAh ; movdqa	xmm3, xmm2
 db 066h,00Fh,0DBh,0C2h ; pand	xmm0, xmm2
 db 066h,00Fh,072h,0D2h,010h ; psrld	xmm2, 0x10
 db 066h,00Fh,072h,0D3h,008h ; psrld	xmm3, 0x8
 db 066h,00Fh,0DBh,0D1h ; pand	xmm2, xmm1
 db 066h,00Fh,0DBh,0D9h ; pand	xmm3, xmm1
 db 00Fh,05Bh,0C0h ; cvtdq2ps	xmm0, xmm0
 db 00Fh,05Bh,0CBh ; cvtdq2ps	xmm1, xmm3
 db 00Fh,05Bh,0D2h ; cvtdq2ps	xmm2, xmm2
 db 00Fh,028h,098h,060h,008h,000h,000h ; movaps	xmm3, xmmword ptr [eax + 0x860]
 db 00Fh,028h,0E3h ; movaps	xmm4, xmm3
 db 00Fh,059h,0C7h ; mulps	xmm0, xmm7
 db 00Fh,059h,0CDh ; mulps	xmm1, xmm5
 db 00Fh,059h,0D6h ; mulps	xmm2, xmm6
 db 00Fh,028h,0EBh ; movaps	xmm5, xmm3
 db 00Fh,058h,080h,030h,028h,000h,000h ; addps	xmm0, xmmword ptr [eax + 0x2830]
 db 00Fh,058h,090h,050h,028h,000h,000h ; addps	xmm2, xmmword ptr [eax + 0x2850]
 db 00Fh,058h,088h,040h,028h,000h,000h ; addps	xmm1, xmmword ptr [eax + 0x2840]
 db 00Fh,05Dh,0E0h ; minps	xmm4, xmm0
 db 00Fh,05Dh,0DAh ; minps	xmm3, xmm2
 db 00Fh,05Dh,0E9h ; minps	xmm5, xmm1
 db 066h,00Fh,05Bh,0C4h ; cvtps2dq	xmm0, xmm4
 db 066h,00Fh,05Bh,0CBh ; cvtps2dq	xmm1, xmm3
 db 066h,00Fh,05Bh,0D5h ; cvtps2dq	xmm2, xmm5
 db 066h,00Fh,06Fh,05Ch,024h,040h ; movdqa	xmm3, xmmword ptr [esp + 0x40]
 db 066h,00Fh,072h,0D3h,018h ; psrld	xmm3, 0x18
 db 066h,00Fh,06Bh,0C1h ; packssdw	xmm0, xmm1
 db 066h,00Fh,06Bh,0D3h ; packssdw	xmm2, xmm3
 db 066h,00Fh,067h,0C2h ; packuswb	xmm0, xmm2
 db 066h,00Fh,06Fh,0C8h ; movdqa	xmm1, xmm0
 db 066h,00Fh,06Dh,0C8h ; punpckhqdq	xmm1, xmm0
 db 066h,00Fh,060h,0C1h ; punpcklbw	xmm0, xmm1
 db 066h,00Fh,06Fh,0C8h ; movdqa	xmm1, xmm0
 db 066h,00Fh,06Dh,0C8h ; punpckhqdq	xmm1, xmm0
 db 066h,00Fh,061h,0C1h ; punpcklwd	xmm0, xmm1
 db 0E9h,0DDh,002h,000h,000h ; jmp	0x5cc <_tnq_lit4p+0x5cc>
 db 085h,0C9h ; test	ecx, ecx
 db 074h,05Ah ; je	0x34d <_tnq_lit4p+0x34d>
 db 00Fh,029h,01Ch,024h ; movaps	xmmword ptr [esp], xmm3
 db 08Dh,090h,0D0h,026h,000h,000h ; lea	edx, [eax + 0x26d0]
 db 00Fh,028h,0FAh ; movaps	xmm7, xmm2
 db 00Fh,028h,0D8h ; movaps	xmm3, xmm0
 db 00Fh,028h,082h,060h,0FEh,0FFh,0FFh ; movaps	xmm0, xmmword ptr [edx - 0x1a0]
 db 00Fh,028h,08Ah,070h,0FEh,0FFh,0FFh ; movaps	xmm1, xmmword ptr [edx - 0x190]
 db 00Fh,028h,092h,080h,0FEh,0FFh,0FFh ; movaps	xmm2, xmmword ptr [edx - 0x180]
 db 00Fh,059h,044h,024h,010h ; mulps	xmm0, xmmword ptr [esp + 0x10]
 db 00Fh,059h,00Ch,024h ; mulps	xmm1, xmmword ptr [esp]
 db 00Fh,059h,0D7h ; mulps	xmm2, xmm7
 db 00Fh,058h,0C8h ; addps	xmm1, xmm0
 db 00Fh,028h,042h,0E0h ; movaps	xmm0, xmmword ptr [edx - 0x20]
 db 00Fh,058h,0D1h ; addps	xmm2, xmm1
 db 00Fh,028h,04Ah,0F0h ; movaps	xmm1, xmmword ptr [edx - 0x10]
 db 00Fh,05Fh,0D3h ; maxps	xmm2, xmm3
 db 00Fh,059h,0C2h ; mulps	xmm0, xmm2
 db 00Fh,059h,0CAh ; mulps	xmm1, xmm2
 db 00Fh,059h,012h ; mulps	xmm2, xmmword ptr [edx]
 db 083h,0C2h,030h ; add	edx, 0x30
 db 049h ; dec	ecx
 db 00Fh,058h,0F0h ; addps	xmm6, xmm0
 db 00Fh,058h,0E1h ; addps	xmm4, xmm1
 db 00Fh,058h,0EAh ; addps	xmm5, xmm2
 db 075h,0B6h ; jne	0x303 <_tnq_lit4p+0x303>
 db 00Fh,028h,088h,060h,008h,000h,000h ; movaps	xmm1, xmmword ptr [eax + 0x860]
 db 00Fh,028h,0C1h ; movaps	xmm0, xmm1
 db 00Fh,028h,0D1h ; movaps	xmm2, xmm1
 db 00Fh,05Dh,0CDh ; minps	xmm1, xmm5
 db 00Fh,05Dh,0C6h ; minps	xmm0, xmm6
 db 00Fh,05Dh,0D4h ; minps	xmm2, xmm4
 db 066h,00Fh,05Bh,0C9h ; cvtps2dq	xmm1, xmm1
 db 066h,00Fh,05Bh,0C0h ; cvtps2dq	xmm0, xmm0
 db 066h,00Fh,05Bh,0D2h ; cvtps2dq	xmm2, xmm2
 db 066h,00Fh,06Bh,090h,090h,028h,000h,000h ; packssdw	xmm2, xmmword ptr [eax + 0x2890]
 db 066h,00Fh,06Bh,0C1h ; packssdw	xmm0, xmm1
 db 066h,00Fh,067h,0C2h ; packuswb	xmm0, xmm2
 db 066h,00Fh,06Fh,0C8h ; movdqa	xmm1, xmm0
 db 066h,00Fh,06Dh,0C8h ; punpckhqdq	xmm1, xmm0
 db 066h,00Fh,060h,0C1h ; punpcklbw	xmm0, xmm1
 db 066h,00Fh,06Fh,0C8h ; movdqa	xmm1, xmm0
 db 066h,00Fh,06Dh,0C8h ; punpckhqdq	xmm1, xmm0
 db 066h,00Fh,061h,0C1h ; punpcklwd	xmm0, xmm1
 db 0E9h,030h,002h,000h,000h ; jmp	0x5cc <_tnq_lit4p+0x5cc>
 db 00Fh,028h,0E3h ; movaps	xmm4, xmm3
 db 00Fh,029h,04Ch,024h,020h ; movaps	xmmword ptr [esp + 0x20], xmm1
 db 00Fh,029h,01Ch,024h ; movaps	xmmword ptr [esp], xmm3
 db 00Fh,052h,0DAh ; rsqrtps	xmm3, xmm2
 db 00Fh,028h,0A0h,080h,008h,000h,000h ; movaps	xmm4, xmmword ptr [eax + 0x880]
 db 00Fh,028h,088h,060h,024h,000h,000h ; movaps	xmm1, xmmword ptr [eax + 0x2460]
 db 08Dh,090h,0D0h,026h,000h,000h ; lea	edx, [eax + 0x26d0]
 db 00Fh,059h,0D4h ; mulps	xmm2, xmm4
 db 00Fh,028h,0C3h ; movaps	xmm0, xmm3
 db 00Fh,059h,0C2h ; mulps	xmm0, xmm2
 db 00Fh,059h,0C3h ; mulps	xmm0, xmm3
 db 00Fh,05Ch,0C8h ; subps	xmm1, xmm0
 db 00Fh,059h,0CBh ; mulps	xmm1, xmm3
 db 00Fh,028h,05Ch,024h,020h ; movaps	xmm3, xmmword ptr [esp + 0x20]
 db 00Fh,059h,0D1h ; mulps	xmm2, xmm1
 db 00Fh,059h,0D1h ; mulps	xmm2, xmm1
 db 00Fh,05Ch,0E2h ; subps	xmm4, xmm2
 db 00Fh,059h,0E1h ; mulps	xmm4, xmm1
 db 00Fh,058h,0E1h ; addps	xmm4, xmm1
 db 00Fh,029h,064h,024h,030h ; movaps	xmmword ptr [esp + 0x30], xmm4
 db 00Fh,028h,064h,024h,050h ; movaps	xmm4, xmmword ptr [esp + 0x50]
 db 00Fh,028h,082h,060h,0FEh,0FFh,0FFh ; movaps	xmm0, xmmword ptr [edx - 0x1a0]
 db 00Fh,028h,08Ah,070h,0FEh,0FFh,0FFh ; movaps	xmm1, xmmword ptr [edx - 0x190]
 db 00Fh,028h,092h,080h,0FEh,0FFh,0FFh ; movaps	xmm2, xmmword ptr [edx - 0x180]
 db 00Fh,059h,044h,024h,010h ; mulps	xmm0, xmmword ptr [esp + 0x10]
 db 00Fh,059h,00Ch,024h ; mulps	xmm1, xmmword ptr [esp]
 db 00Fh,059h,0D3h ; mulps	xmm2, xmm3
 db 00Fh,058h,0C8h ; addps	xmm1, xmm0
 db 00Fh,028h,042h,0E0h ; movaps	xmm0, xmmword ptr [edx - 0x20]
 db 00Fh,058h,0D1h ; addps	xmm2, xmm1
 db 00Fh,028h,04Ah,0F0h ; movaps	xmm1, xmmword ptr [edx - 0x10]
 db 00Fh,059h,054h,024h,030h ; mulps	xmm2, xmmword ptr [esp + 0x30]
 db 00Fh,05Fh,0D4h ; maxps	xmm2, xmm4
 db 00Fh,059h,0C2h ; mulps	xmm0, xmm2
 db 00Fh,059h,0CAh ; mulps	xmm1, xmm2
 db 00Fh,059h,012h ; mulps	xmm2, xmmword ptr [edx]
 db 083h,0C2h,030h ; add	edx, 0x30
 db 049h ; dec	ecx
 db 00Fh,058h,0F8h ; addps	xmm7, xmm0
 db 00Fh,058h,0E9h ; addps	xmm5, xmm1
 db 00Fh,058h,0F2h ; addps	xmm6, xmm2
 db 075h,0B1h ; jne	0x3ef <_tnq_lit4p+0x3ef>
 db 066h,00Fh,06Fh,088h,030h,01Fh,000h,000h ; movdqa	xmm1, xmmword ptr [eax + 0x1f30]
 db 066h,00Fh,06Fh,054h,024h,040h ; movdqa	xmm2, xmmword ptr [esp + 0x40]
 db 066h,00Fh,06Fh,0C1h ; movdqa	xmm0, xmm1
 db 066h,00Fh,06Fh,0DAh ; movdqa	xmm3, xmm2
 db 066h,00Fh,0DBh,0C2h ; pand	xmm0, xmm2
 db 066h,00Fh,072h,0D2h,010h ; psrld	xmm2, 0x10
 db 066h,00Fh,072h,0D3h,008h ; psrld	xmm3, 0x8
 db 066h,00Fh,0DBh,0D1h ; pand	xmm2, xmm1
 db 066h,00Fh,0DBh,0D9h ; pand	xmm3, xmm1
 db 00Fh,05Bh,0C0h ; cvtdq2ps	xmm0, xmm0
 db 00Fh,05Bh,0CBh ; cvtdq2ps	xmm1, xmm3
 db 00Fh,05Bh,0D2h ; cvtdq2ps	xmm2, xmm2
 db 00Fh,028h,098h,060h,008h,000h,000h ; movaps	xmm3, xmmword ptr [eax + 0x860]
 db 00Fh,028h,0E3h ; movaps	xmm4, xmm3
 db 00Fh,059h,0C7h ; mulps	xmm0, xmm7
 db 00Fh,059h,0CDh ; mulps	xmm1, xmm5
 db 00Fh,059h,0D6h ; mulps	xmm2, xmm6
 db 00Fh,028h,0EBh ; movaps	xmm5, xmm3
 db 00Fh,058h,080h,030h,028h,000h,000h ; addps	xmm0, xmmword ptr [eax + 0x2830]
 db 00Fh,058h,090h,050h,028h,000h,000h ; addps	xmm2, xmmword ptr [eax + 0x2850]
 db 00Fh,058h,088h,040h,028h,000h,000h ; addps	xmm1, xmmword ptr [eax + 0x2840]
 db 00Fh,05Dh,0E0h ; minps	xmm4, xmm0
 db 00Fh,05Dh,0DAh ; minps	xmm3, xmm2
 db 00Fh,05Dh,0E9h ; minps	xmm5, xmm1
 db 066h,00Fh,05Bh,0C4h ; cvtps2dq	xmm0, xmm4
 db 066h,00Fh,05Bh,0CBh ; cvtps2dq	xmm1, xmm3
 db 066h,00Fh,05Bh,0D5h ; cvtps2dq	xmm2, xmm5
 db 066h,00Fh,06Fh,05Ch,024h,040h ; movdqa	xmm3, xmmword ptr [esp + 0x40]
 db 066h,00Fh,072h,0D3h,018h ; psrld	xmm3, 0x18
 db 066h,00Fh,06Bh,0C1h ; packssdw	xmm0, xmm1
 db 066h,00Fh,06Bh,0D3h ; packssdw	xmm2, xmm3
 db 066h,00Fh,067h,0C2h ; packuswb	xmm0, xmm2
 db 066h,00Fh,06Fh,0C8h ; movdqa	xmm1, xmm0
 db 066h,00Fh,06Dh,0C8h ; punpckhqdq	xmm1, xmm0
 db 066h,00Fh,060h,0C1h ; punpcklbw	xmm0, xmm1
 db 066h,00Fh,06Fh,0C8h ; movdqa	xmm1, xmm0
 db 066h,00Fh,06Dh,0C8h ; punpckhqdq	xmm1, xmm0
 db 066h,00Fh,061h,0C1h ; punpcklwd	xmm0, xmm1
 db 0E9h,0E5h,000h,000h,000h ; jmp	0x5cc <_tnq_lit4p+0x5cc>
 db 00Fh,029h,05Ch,024h,020h ; movaps	xmmword ptr [esp + 0x20], xmm3
 db 00Fh,052h,0FAh ; rsqrtps	xmm7, xmm2
 db 00Fh,028h,098h,080h,008h,000h,000h ; movaps	xmm3, xmmword ptr [eax + 0x880]
 db 00Fh,028h,080h,060h,024h,000h,000h ; movaps	xmm0, xmmword ptr [eax + 0x2460]
 db 08Dh,090h,0D0h,026h,000h,000h ; lea	edx, [eax + 0x26d0]
 db 00Fh,059h,0D3h ; mulps	xmm2, xmm3
 db 00Fh,028h,0CFh ; movaps	xmm1, xmm7
 db 00Fh,059h,0CAh ; mulps	xmm1, xmm2
 db 00Fh,059h,0CFh ; mulps	xmm1, xmm7
 db 00Fh,05Ch,0C1h ; subps	xmm0, xmm1
 db 00Fh,059h,0C7h ; mulps	xmm0, xmm7
 db 00Fh,028h,07Ch,024h,050h ; movaps	xmm7, xmmword ptr [esp + 0x50]
 db 00Fh,059h,0D0h ; mulps	xmm2, xmm0
 db 00Fh,059h,0D0h ; mulps	xmm2, xmm0
 db 00Fh,05Ch,0DAh ; subps	xmm3, xmm2
 db 00Fh,059h,0D8h ; mulps	xmm3, xmm0
 db 00Fh,058h,0D8h ; addps	xmm3, xmm0
 db 00Fh,029h,05Ch,024h,030h ; movaps	xmmword ptr [esp + 0x30], xmm3
 db 00Fh,028h,05Ch,024h,020h ; movaps	xmm3, xmmword ptr [esp + 0x20]
 db 00Fh,028h,082h,060h,0FEh,0FFh,0FFh ; movaps	xmm0, xmmword ptr [edx - 0x1a0]
 db 00Fh,028h,08Ah,070h,0FEh,0FFh,0FFh ; movaps	xmm1, xmmword ptr [edx - 0x190]
 db 00Fh,028h,092h,080h,0FEh,0FFh,0FFh ; movaps	xmm2, xmmword ptr [edx - 0x180]
 db 00Fh,059h,044h,024h,010h ; mulps	xmm0, xmmword ptr [esp + 0x10]
 db 00Fh,059h,00Ch,024h ; mulps	xmm1, xmmword ptr [esp]
 db 00Fh,059h,0D3h ; mulps	xmm2, xmm3
 db 00Fh,058h,0C8h ; addps	xmm1, xmm0
 db 00Fh,028h,042h,0E0h ; movaps	xmm0, xmmword ptr [edx - 0x20]
 db 00Fh,058h,0D1h ; addps	xmm2, xmm1
 db 00Fh,028h,04Ah,0F0h ; movaps	xmm1, xmmword ptr [edx - 0x10]
 db 00Fh,059h,054h,024h,030h ; mulps	xmm2, xmmword ptr [esp + 0x30]
 db 00Fh,05Fh,0D7h ; maxps	xmm2, xmm7
 db 00Fh,059h,0C2h ; mulps	xmm0, xmm2
 db 00Fh,059h,0CAh ; mulps	xmm1, xmm2
 db 00Fh,059h,012h ; mulps	xmm2, xmmword ptr [edx]
 db 083h,0C2h,030h ; add	edx, 0x30
 db 049h ; dec	ecx
 db 00Fh,058h,0F0h ; addps	xmm6, xmm0
 db 00Fh,058h,0E1h ; addps	xmm4, xmm1
 db 00Fh,058h,0EAh ; addps	xmm5, xmm2
 db 075h,0B1h ; jne	0x533 <_tnq_lit4p+0x533>
 db 00Fh,028h,088h,060h,008h,000h,000h ; movaps	xmm1, xmmword ptr [eax + 0x860]
 db 00Fh,028h,0C1h ; movaps	xmm0, xmm1
 db 00Fh,028h,0D1h ; movaps	xmm2, xmm1
 db 00Fh,05Dh,0CDh ; minps	xmm1, xmm5
 db 00Fh,05Dh,0C6h ; minps	xmm0, xmm6
 db 00Fh,05Dh,0D4h ; minps	xmm2, xmm4
 db 066h,00Fh,05Bh,0C9h ; cvtps2dq	xmm1, xmm1
 db 066h,00Fh,05Bh,0C0h ; cvtps2dq	xmm0, xmm0
 db 066h,00Fh,05Bh,0D2h ; cvtps2dq	xmm2, xmm2
 db 066h,00Fh,06Bh,090h,090h,028h,000h,000h ; packssdw	xmm2, xmmword ptr [eax + 0x2890]
 db 066h,00Fh,06Bh,0C1h ; packssdw	xmm0, xmm1
 db 066h,00Fh,067h,0C2h ; packuswb	xmm0, xmm2
 db 066h,00Fh,06Fh,0C8h ; movdqa	xmm1, xmm0
 db 066h,00Fh,06Dh,0C8h ; punpckhqdq	xmm1, xmm0
 db 066h,00Fh,060h,0C1h ; punpcklbw	xmm0, xmm1
 db 066h,00Fh,06Fh,0C8h ; movdqa	xmm1, xmm0
 db 066h,00Fh,06Dh,0C8h ; punpckhqdq	xmm1, xmm0
 db 066h,00Fh,061h,0C1h ; punpcklwd	xmm0, xmm1
 db 00Fh,029h,080h,040h,008h,000h,000h ; movaps	xmmword ptr [eax + 0x840], xmm0
 db 089h,0ECh ; mov	esp, ebp
 db 05Dh ; pop	ebp
 db 0C3h ; ret
_tnq_lit4p endp
 db 0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh
 db 0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh
 db 0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh
public _tnq_gpos2
_tnq_gpos2 proc near
 db 055h ; push	ebp
 db 089h,0E5h ; mov	ebp, esp
 db 053h ; push	ebx
 db 057h ; push	edi
 db 056h ; push	esi
 db 083h,0E4h,0F0h ; and	esp, -0x10
 db 08Dh,0A4h,024h,0D0h,0FEh,0FFh,0FFh ; lea	esp, [esp - 0x130]
 db 08Bh,045h,008h ; mov	eax, dword ptr [ebp + 0x8]
 db 08Bh,088h,0ACh,007h,000h,000h ; mov	ecx, dword ptr [eax + 0x7ac]
 db 08Bh,090h,014h,023h,000h,000h ; mov	edx, dword ptr [eax + 0x2314]
 db 00Fh,028h,080h,030h,023h,000h,000h ; movaps	xmm0, xmmword ptr [eax + 0x2330]
 db 085h,0C9h ; test	ecx, ecx
 db 089h,04Ch,024h,03Ch ; mov	dword ptr [esp + 0x3c], ecx
 db 089h,054h,024h,00Ch ; mov	dword ptr [esp + 0xc], edx
 db 00Fh,029h,044h,024h,060h ; movaps	xmmword ptr [esp + 0x60], xmm0
 db 00Fh,084h,08Fh,004h,000h,000h ; je	0x4ca <_tnq_gpos2+0x4ca>
 db 08Bh,090h,0B0h,007h,000h,000h ; mov	edx, dword ptr [eax + 0x7b0]
 db 08Bh,0B0h,0A8h,007h,000h,000h ; mov	esi, dword ptr [eax + 0x7a8]
 db 08Bh,098h,0F4h,009h,000h,000h ; mov	ebx, dword ptr [eax + 0x9f4]
 db 00Fh,028h,080h,060h,001h,000h,000h ; movaps	xmm0, xmmword ptr [eax + 0x160]
 db 08Dh,07Ah,002h ; lea	edi, [edx + 0x2]
 db 08Dh,04Ah,003h ; lea	ecx, [edx + 0x3]
 db 00Fh,029h,084h,024h,090h,000h,000h,000h ; movaps	xmmword ptr [esp + 0x90], xmm0
 db 00Fh,028h,080h,070h,008h,000h,000h ; movaps	xmm0, xmmword ptr [eax + 0x870]
 db 00Fh,0AFh,0FEh ; imul	edi, esi
 db 00Fh,0AFh,0CEh ; imul	ecx, esi
 db 00Fh,029h,084h,024h,0E0h,000h,000h,000h ; movaps	xmmword ptr [esp + 0xe0], xmm0
 db 00Fh,028h,080h,050h,024h,000h,000h ; movaps	xmm0, xmmword ptr [eax + 0x2450]
 db 00Fh,029h,084h,024h,0D0h,000h,000h,000h ; movaps	xmmword ptr [esp + 0xd0], xmm0
 db 00Fh,028h,080h,030h,009h,000h,000h ; movaps	xmm0, xmmword ptr [eax + 0x930]
 db 00Fh,029h,084h,024h,0C0h,000h,000h,000h ; movaps	xmmword ptr [esp + 0xc0], xmm0
 db 089h,07Ch,024h,034h ; mov	dword ptr [esp + 0x34], edi
 db 08Dh,03Ch,0B5h,000h,000h,000h,000h ; lea	edi, [4*esi]
 db 089h,04Ch,024h,038h ; mov	dword ptr [esp + 0x38], ecx
 db 08Dh,04Ah,001h ; lea	ecx, [edx + 0x1]
 db 089h,07Ch,024h,030h ; mov	dword ptr [esp + 0x30], edi
 db 08Bh,0B8h,000h,00Ah,000h,000h ; mov	edi, dword ptr [eax + 0xa00]
 db 00Fh,0AFh,0CEh ; imul	ecx, esi
 db 00Fh,0AFh,0F2h ; imul	esi, edx
 db 001h,0D7h ; add	edi, edx
 db 089h,07Ch,024h,02Ch ; mov	dword ptr [esp + 0x2c], edi
 db 08Bh,0B8h,0F8h,009h,000h,000h ; mov	edi, dword ptr [eax + 0x9f8]
 db 08Dh,03Ch,097h ; lea	edi, [edi + 4*edx]
 db 089h,07Ch,024h,028h ; mov	dword ptr [esp + 0x28], edi
 db 08Dh,03Ch,093h ; lea	edi, [ebx + 4*edx]
 db 08Bh,098h,0ECh,009h,000h,000h ; mov	ebx, dword ptr [eax + 0x9ec]
 db 089h,07Ch,024h,024h ; mov	dword ptr [esp + 0x24], edi
 db 08Bh,0B8h,0F0h,009h,000h,000h ; mov	edi, dword ptr [eax + 0x9f0]
 db 08Dh,03Ch,097h ; lea	edi, [edi + 4*edx]
 db 08Dh,014h,093h ; lea	edx, [ebx + 4*edx]
 db 089h,07Ch,024h,020h ; mov	dword ptr [esp + 0x20], edi
 db 08Bh,0B8h,0E0h,009h,000h,000h ; mov	edi, dword ptr [eax + 0x9e0]
 db 089h,054h,024h,01Ch ; mov	dword ptr [esp + 0x1c], edx
 db 08Bh,090h,004h,00Ah,000h,000h ; mov	edx, dword ptr [eax + 0xa04]
 db 089h,07Ch,024h,018h ; mov	dword ptr [esp + 0x18], edi
 db 08Bh,0B8h,0E4h,009h,000h,000h ; mov	edi, dword ptr [eax + 0x9e4]
 db 083h,0C2h,008h ; add	edx, 0x8
 db 089h,07Ch,024h,014h ; mov	dword ptr [esp + 0x14], edi
 db 08Bh,0B8h,0E8h,009h,000h,000h ; mov	edi, dword ptr [eax + 0x9e8]
 db 089h,07Ch,024h,010h ; mov	dword ptr [esp + 0x10], edi
 db 031h,0FFh ; xor	edi, edi
 db 0E9h,0DAh,000h,000h,000h ; jmp	0x1f3 <_tnq_gpos2+0x1f3>
 db 00Fh,028h,080h,030h,024h,000h,000h ; movaps	xmm0, xmmword ptr [eax + 0x2430]
 db 00Fh,028h,05Ch,024h,050h ; movaps	xmm3, xmmword ptr [esp + 0x50]
 db 00Fh,028h,088h,040h,009h,000h,000h ; movaps	xmm1, xmmword ptr [eax + 0x940]
 db 00Fh,028h,064h,024h,040h ; movaps	xmm4, xmmword ptr [esp + 0x40]
 db 00Fh,028h,0ACh,024h,080h,000h,000h,000h ; movaps	xmm5, xmmword ptr [esp + 0x80]
 db 00Fh,059h,0C3h ; mulps	xmm0, xmm3
 db 00Fh,059h,098h,040h,024h,000h,000h ; mulps	xmm3, xmmword ptr [eax + 0x2440]
 db 00Fh,028h,0D1h ; movaps	xmm2, xmm1
 db 00Fh,055h,0CDh ; andnps	xmm1, xmm5
 db 00Fh,055h,0D4h ; andnps	xmm2, xmm4
 db 00Fh,0C2h,0D9h,001h ; cmpltps	xmm3, xmm1
 db 00Fh,0C2h,0C2h,001h ; cmpltps	xmm0, xmm2
 db 00Fh,028h,04Ch,024h,060h ; movaps	xmm1, xmmword ptr [esp + 0x60]
 db 00Fh,056h,0D8h ; orps	xmm3, xmm0
 db 00Fh,056h,0CBh ; orps	xmm1, xmm3
 db 00Fh,028h,0DCh ; movaps	xmm3, xmm4
 db 00Fh,028h,0E5h ; movaps	xmm4, xmm5
 db 00Fh,029h,04Ch,024h,060h ; movaps	xmmword ptr [esp + 0x60], xmm1
 db 00Fh,028h,044h,024h,070h ; movaps	xmm0, xmmword ptr [esp + 0x70]
 db 00Fh,028h,094h,024h,0B0h,000h,000h,000h ; movaps	xmm2, xmmword ptr [esp + 0xb0]
 db 00Fh,028h,0ACh,024h,010h,001h,000h,000h ; movaps	xmm5, xmmword ptr [esp + 0x110]
 db 08Bh,05Ch,024h,034h ; mov	ebx, dword ptr [esp + 0x34]
 db 083h,0C7h,004h ; add	edi, 0x4
 db 00Fh,059h,0D0h ; mulps	xmm2, xmm0
 db 00Fh,059h,0D8h ; mulps	xmm3, xmm0
 db 00Fh,059h,0E0h ; mulps	xmm4, xmm0
 db 00Fh,058h,090h,040h,001h,000h,000h ; addps	xmm2, xmmword ptr [eax + 0x140]
 db 00Fh,058h,098h,000h,001h,000h,000h ; addps	xmm3, xmmword ptr [eax + 0x100]
 db 00Fh,058h,0A0h,020h,001h,000h,000h ; addps	xmm4, xmmword ptr [eax + 0x120]
 db 00Fh,05Dh,090h,020h,024h,000h,000h ; minps	xmm2, xmmword ptr [eax + 0x2420]
 db 00Fh,028h,0C3h ; movaps	xmm0, xmm3
 db 00Fh,015h,0DCh ; unpckhps	xmm3, xmm4
 db 00Fh,014h,0C4h ; unpcklps	xmm0, xmm4
 db 00Fh,013h,044h,032h,0F8h ; movlps	qword ptr [edx + esi - 0x8], xmm0
 db 00Fh,028h,0CAh ; movaps	xmm1, xmm2
 db 00Fh,015h,0D5h ; unpckhps	xmm2, xmm5
 db 00Fh,014h,0CDh ; unpcklps	xmm1, xmm5
 db 00Fh,013h,00Ch,032h ; movlps	qword ptr [edx + esi], xmm1
 db 00Fh,017h,044h,00Ah,0F8h ; movhps	qword ptr [edx + ecx - 0x8], xmm0
 db 00Fh,017h,00Ch,00Ah ; movhps	qword ptr [edx + ecx], xmm1
 db 00Fh,013h,05Ch,01Ah,0F8h ; movlps	qword ptr [edx + ebx - 0x8], xmm3
 db 00Fh,013h,014h,01Ah ; movlps	qword ptr [edx + ebx], xmm2
 db 08Bh,05Ch,024h,038h ; mov	ebx, dword ptr [esp + 0x38]
 db 00Fh,017h,05Ch,01Ah,0F8h ; movhps	qword ptr [edx + ebx - 0x8], xmm3
 db 00Fh,017h,014h,01Ah ; movhps	qword ptr [edx + ebx], xmm2
 db 003h,054h,024h,030h ; add	edx, dword ptr [esp + 0x30]
 db 03Bh,07Ch,024h,03Ch ; cmp	edi, dword ptr [esp + 0x3c]
 db 00Fh,083h,0D7h,002h,000h,000h ; jae	0x4ca <_tnq_gpos2+0x4ca>
 db 08Bh,05Ch,024h,018h ; mov	ebx, dword ptr [esp + 0x18]
 db 00Fh,028h,050h,030h ; movaps	xmm2, xmmword ptr [eax + 0x30]
 db 00Fh,028h,058h,070h ; movaps	xmm3, xmmword ptr [eax + 0x70]
 db 00Fh,028h,0A0h,0B0h,000h,000h,000h ; movaps	xmm4, xmmword ptr [eax + 0xb0]
 db 00Fh,028h,038h ; movaps	xmm7, xmmword ptr [eax]
 db 00Fh,028h,068h,010h ; movaps	xmm5, xmmword ptr [eax + 0x10]
 db 083h,07Ch,024h,00Ch,000h ; cmp	dword ptr [esp + 0xc], 0x0
 db 00Fh,028h,00Ch,0BBh ; movaps	xmm1, xmmword ptr [ebx + 4*edi]
 db 08Bh,05Ch,024h,014h ; mov	ebx, dword ptr [esp + 0x14]
 db 00Fh,028h,004h,0BBh ; movaps	xmm0, xmmword ptr [ebx + 4*edi]
 db 00Fh,059h,0D1h ; mulps	xmm2, xmm1
 db 08Bh,05Ch,024h,010h ; mov	ebx, dword ptr [esp + 0x10]
 db 00Fh,059h,0F9h ; mulps	xmm7, xmm1
 db 00Fh,059h,0E9h ; mulps	xmm5, xmm1
 db 00Fh,059h,048h,020h ; mulps	xmm1, xmmword ptr [eax + 0x20]
 db 00Fh,059h,0D8h ; mulps	xmm3, xmm0
 db 00Fh,028h,034h,0BBh ; movaps	xmm6, xmmword ptr [ebx + 4*edi]
 db 08Bh,05Ch,024h,01Ch ; mov	ebx, dword ptr [esp + 0x1c]
 db 00Fh,059h,0E6h ; mulps	xmm4, xmm6
 db 00Fh,058h,0DAh ; addps	xmm3, xmm2
 db 00Fh,028h,050h,050h ; movaps	xmm2, xmmword ptr [eax + 0x50]
 db 00Fh,059h,0D0h ; mulps	xmm2, xmm0
 db 00Fh,058h,0E3h ; addps	xmm4, xmm3
 db 00Fh,058h,0D5h ; addps	xmm2, xmm5
 db 00Fh,028h,0EEh ; movaps	xmm5, xmm6
 db 00Fh,058h,0A0h,0F0h,000h,000h,000h ; addps	xmm4, xmmword ptr [eax + 0xf0]
 db 00Fh,029h,064h,024h,050h ; movaps	xmmword ptr [esp + 0x50], xmm4
 db 00Fh,053h,0DCh ; rcpps	xmm3, xmm4
 db 00Fh,028h,060h,040h ; movaps	xmm4, xmmword ptr [eax + 0x40]
 db 00Fh,059h,0E0h ; mulps	xmm4, xmm0
 db 00Fh,059h,040h,060h ; mulps	xmm0, xmmword ptr [eax + 0x60]
 db 00Fh,058h,0E7h ; addps	xmm4, xmm7
 db 00Fh,028h,0B8h,080h,000h,000h,000h ; movaps	xmm7, xmmword ptr [eax + 0x80]
 db 00Fh,058h,0C1h ; addps	xmm0, xmm1
 db 00Fh,059h,0FEh ; mulps	xmm7, xmm6
 db 00Fh,028h,0B0h,090h,000h,000h,000h ; movaps	xmm6, xmmword ptr [eax + 0x90]
 db 00Fh,059h,0F5h ; mulps	xmm6, xmm5
 db 00Fh,059h,0A8h,0A0h,000h,000h,000h ; mulps	xmm5, xmmword ptr [eax + 0xa0]
 db 00Fh,028h,0CBh ; movaps	xmm1, xmm3
 db 00Fh,059h,04Ch,024h,050h ; mulps	xmm1, xmmword ptr [esp + 0x50]
 db 00Fh,058h,0FCh ; addps	xmm7, xmm4
 db 00Fh,028h,0A4h,024h,0D0h,000h,000h,000h ; movaps	xmm4, xmmword ptr [esp + 0xd0]
 db 00Fh,058h,0F2h ; addps	xmm6, xmm2
 db 00Fh,058h,0E8h ; addps	xmm5, xmm0
 db 00Fh,028h,054h,024h,050h ; movaps	xmm2, xmmword ptr [esp + 0x50]
 db 00Fh,058h,0B8h,0C0h,000h,000h,000h ; addps	xmm7, xmmword ptr [eax + 0xc0]
 db 00Fh,058h,0B0h,0D0h,000h,000h,000h ; addps	xmm6, xmmword ptr [eax + 0xd0]
 db 00Fh,058h,0A8h,0E0h,000h,000h,000h ; addps	xmm5, xmmword ptr [eax + 0xe0]
 db 00Fh,05Ch,0E1h ; subps	xmm4, xmm1
 db 00Fh,029h,03Ch,0BBh ; movaps	xmmword ptr [ebx + 4*edi], xmm7
 db 08Bh,05Ch,024h,020h ; mov	ebx, dword ptr [esp + 0x20]
 db 00Fh,028h,0CFh ; movaps	xmm1, xmm7
 db 00Fh,029h,07Ch,024h,040h ; movaps	xmmword ptr [esp + 0x40], xmm7
 db 00Fh,028h,0BCh,024h,0E0h,000h,000h,000h ; movaps	xmm7, xmmword ptr [esp + 0xe0]
 db 00Fh,029h,034h,0BBh ; movaps	xmmword ptr [ebx + 4*edi], xmm6
 db 08Bh,05Ch,024h,024h ; mov	ebx, dword ptr [esp + 0x24]
 db 00Fh,059h,0E3h ; mulps	xmm4, xmm3
 db 00Fh,029h,0B4h,024h,080h,000h,000h,000h ; movaps	xmmword ptr [esp + 0x80], xmm6
 db 00Fh,028h,0B4h,024h,090h,000h,000h,000h ; movaps	xmm6, xmmword ptr [esp + 0x90]
 db 00Fh,029h,0ACh,024h,0B0h,000h,000h,000h ; movaps	xmmword ptr [esp + 0xb0], xmm5
 db 00Fh,029h,02Ch,0BBh ; movaps	xmmword ptr [ebx + 4*edi], xmm5
 db 08Bh,05Ch,024h,028h ; mov	ebx, dword ptr [esp + 0x28]
 db 00Fh,028h,0EAh ; movaps	xmm5, xmm2
 db 00Fh,029h,014h,0BBh ; movaps	xmmword ptr [ebx + 4*edi], xmm2
 db 08Bh,05Ch,024h,02Ch ; mov	ebx, dword ptr [esp + 0x2c]
 db 00Fh,028h,080h,0F0h,023h,000h,000h ; movaps	xmm0, xmmword ptr [eax + 0x23f0]
 db 00Fh,059h,0C2h ; mulps	xmm0, xmm2
 db 00Fh,028h,0D8h ; movaps	xmm3, xmm0
 db 00Fh,029h,084h,024h,0A0h,000h,000h,000h ; movaps	xmmword ptr [esp + 0xa0], xmm0
 db 00Fh,028h,0C2h ; movaps	xmm0, xmm2
 db 00Fh,028h,0D6h ; movaps	xmm2, xmm6
 db 00Fh,059h,0C4h ; mulps	xmm0, xmm4
 db 00Fh,05Ch,0D3h ; subps	xmm2, xmm3
 db 00Fh,028h,0DDh ; movaps	xmm3, xmm5
 db 00Fh,05Ch,0F8h ; subps	xmm7, xmm0
 db 00Fh,0C2h,0CAh,001h ; cmpltps	xmm1, xmm2
 db 00Fh,028h,090h,010h,024h,000h,000h ; movaps	xmm2, xmmword ptr [eax + 0x2410]
 db 00Fh,028h,0C3h ; movaps	xmm0, xmm3
 db 00Fh,059h,0D5h ; mulps	xmm2, xmm5
 db 00Fh,028h,0ACh,024h,0B0h,000h,000h,000h ; movaps	xmm5, xmmword ptr [esp + 0xb0]
 db 00Fh,0C2h,0C6h,002h ; cmpleps	xmm0, xmm6
 db 00Fh,0C2h,0EEh,001h ; cmpltps	xmm5, xmm6
 db 00Fh,0C2h,0F3h,001h ; cmpltps	xmm6, xmm3
 db 00Fh,059h,0FCh ; mulps	xmm7, xmm4
 db 00Fh,029h,04Ch,024h,070h ; movaps	xmmword ptr [esp + 0x70], xmm1
 db 00Fh,028h,08Ch,024h,0A0h,000h,000h,000h ; movaps	xmm1, xmmword ptr [esp + 0xa0]
 db 00Fh,0C2h,04Ch,024h,040h,001h ; cmpltps	xmm1, xmmword ptr [esp + 0x40]
 db 00Fh,056h,0C5h ; orps	xmm0, xmm5
 db 00Fh,028h,0ACh,024h,090h,000h,000h,000h ; movaps	xmm5, xmmword ptr [esp + 0x90]
 db 00Fh,029h,0B4h,024h,000h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x100], xmm6
 db 00Fh,054h,080h,070h,009h,000h,000h ; andps	xmm0, xmmword ptr [eax + 0x970]
 db 00Fh,058h,0FCh ; addps	xmm7, xmm4
 db 00Fh,028h,0A0h,000h,024h,000h,000h ; movaps	xmm4, xmmword ptr [eax + 0x2400]
 db 00Fh,059h,0E3h ; mulps	xmm4, xmm3
 db 00Fh,028h,09Ch,024h,0B0h,000h,000h,000h ; movaps	xmm3, xmmword ptr [esp + 0xb0]
 db 00Fh,0C2h,0D3h,001h ; cmpltps	xmm2, xmm3
 db 00Fh,054h,090h,080h,009h,000h,000h ; andps	xmm2, xmmword ptr [eax + 0x980]
 db 00Fh,054h,0FEh ; andps	xmm7, xmm6
 db 00Fh,056h,0D0h ; orps	xmm2, xmm0
 db 00Fh,028h,0C1h ; movaps	xmm0, xmm1
 db 00Fh,028h,04Ch,024h,070h ; movaps	xmm1, xmmword ptr [esp + 0x70]
 db 00Fh,05Ch,0ECh ; subps	xmm5, xmm4
 db 00Fh,029h,07Ch,024h,070h ; movaps	xmmword ptr [esp + 0x70], xmm7
 db 00Fh,054h,080h,0A0h,009h,000h,000h ; andps	xmm0, xmmword ptr [eax + 0x9a0]
 db 00Fh,054h,088h,090h,009h,000h,000h ; andps	xmm1, xmmword ptr [eax + 0x990]
 db 00Fh,056h,0C2h ; orps	xmm0, xmm2
 db 00Fh,056h,0C1h ; orps	xmm0, xmm1
 db 00Fh,029h,084h,024h,0A0h,000h,000h,000h ; movaps	xmmword ptr [esp + 0xa0], xmm0
 db 00Fh,028h,084h,024h,080h,000h,000h,000h ; movaps	xmm0, xmmword ptr [esp + 0x80]
 db 00Fh,028h,0C8h ; movaps	xmm1, xmm0
 db 00Fh,0C2h,0E0h,001h ; cmpltps	xmm4, xmm0
 db 00Fh,0C2h,0CDh,001h ; cmpltps	xmm1, xmm5
 db 00Fh,028h,0E8h ; movaps	xmm5, xmm0
 db 00Fh,028h,084h,024h,0C0h,000h,000h,000h ; movaps	xmm0, xmmword ptr [esp + 0xc0]
 db 00Fh,028h,0D0h ; movaps	xmm2, xmm0
 db 00Fh,028h,0F0h ; movaps	xmm6, xmm0
 db 00Fh,054h,0D5h ; andps	xmm2, xmm5
 db 00Fh,028h,0E8h ; movaps	xmm5, xmm0
 db 00Fh,054h,0A0h,0C0h,009h,000h,000h ; andps	xmm4, xmmword ptr [eax + 0x9c0]
 db 066h,00Fh,076h,0D0h ; pcmpeqd	xmm2, xmm0
 db 00Fh,054h,06Ch,024h,050h ; andps	xmm5, xmmword ptr [esp + 0x50]
 db 066h,00Fh,076h,0E8h ; pcmpeqd	xmm5, xmm0
 db 00Fh,029h,08Ch,024h,0F0h,000h,000h,000h ; movaps	xmmword ptr [esp + 0xf0], xmm1
 db 00Fh,028h,088h,070h,024h,000h,000h ; movaps	xmm1, xmmword ptr [eax + 0x2470]
 db 00Fh,059h,0CFh ; mulps	xmm1, xmm7
 db 00Fh,028h,0F8h ; movaps	xmm7, xmm0
 db 00Fh,054h,0FBh ; andps	xmm7, xmm3
 db 066h,00Fh,076h,0F8h ; pcmpeqd	xmm7, xmm0
 db 066h,00Fh,0EBh,0FAh ; por	xmm7, xmm2
 db 066h,00Fh,06Fh,0D0h ; movdqa	xmm2, xmm0
 db 066h,00Fh,0DBh,054h,024h,040h ; pand	xmm2, xmmword ptr [esp + 0x40]
 db 00Fh,028h,0D9h ; movaps	xmm3, xmm1
 db 066h,00Fh,076h,0D0h ; pcmpeqd	xmm2, xmm0
 db 00Fh,054h,0F1h ; andps	xmm6, xmm1
 db 00Fh,029h,08Ch,024h,010h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x110], xmm1
 db 00Fh,0C2h,09Ch,024h,090h,000h,000h,000h,002h ; cmpleps	xmm3, xmmword ptr [esp + 0x90]
 db 066h,00Fh,0EBh,0EAh ; por	xmm5, xmm2
 db 066h,00Fh,076h,0F0h ; pcmpeqd	xmm6, xmm0
 db 00Fh,028h,084h,024h,0F0h,000h,000h,000h ; movaps	xmm0, xmmword ptr [esp + 0xf0]
 db 066h,00Fh,0EBh,0EFh ; por	xmm5, xmm7
 db 00Fh,054h,080h,0B0h,009h,000h,000h ; andps	xmm0, xmmword ptr [eax + 0x9b0]
 db 066h,00Fh,0EBh,0F5h ; por	xmm6, xmm5
 db 00Fh,056h,0E0h ; orps	xmm4, xmm0
 db 00Fh,056h,0A4h,024h,0A0h,000h,000h,000h ; orps	xmm4, xmmword ptr [esp + 0xa0]
 db 00Fh,054h,09Ch,024h,000h,001h,000h,000h ; andps	xmm3, xmmword ptr [esp + 0x100]
 db 00Fh,056h,0DEh ; orps	xmm3, xmm6
 db 00Fh,028h,0C3h ; movaps	xmm0, xmm3
 db 00Fh,054h,098h,0D0h,009h,000h,000h ; andps	xmm3, xmmword ptr [eax + 0x9d0]
 db 00Fh,055h,0C4h ; andnps	xmm0, xmm4
 db 00Fh,056h,0D8h ; orps	xmm3, xmm0
 db 066h,00Fh,06Bh,0DBh ; packssdw	xmm3, xmm3
 db 066h,00Fh,067h,0DBh ; packuswb	xmm3, xmm3
 db 066h,00Fh,07Eh,01Ch,03Bh ; movd	dword ptr [ebx + edi], xmm3
 db 00Fh,085h,061h,0FCh,0FFh,0FFh ; jne	0x119 <_tnq_gpos2+0x119>
 db 00Fh,028h,05Ch,024h,040h ; movaps	xmm3, xmmword ptr [esp + 0x40]
 db 00Fh,028h,0A4h,024h,080h,000h,000h,000h ; movaps	xmm4, xmmword ptr [esp + 0x80]
 db 0E9h,0A0h,0FCh,0FFh,0FFh ; jmp	0x16a <_tnq_gpos2+0x16a>
 db 083h,07Ch,024h,00Ch,000h ; cmp	dword ptr [esp + 0xc], 0x0
 db 074h,00Ch ; je	0x4dd <_tnq_gpos2+0x4dd>
 db 00Fh,028h,044h,024h,060h ; movaps	xmm0, xmmword ptr [esp + 0x60]
 db 00Fh,029h,080h,030h,023h,000h,000h ; movaps	xmmword ptr [eax + 0x2330], xmm0
 db 08Dh,065h,0F4h ; lea	esp, [ebp - 0xc]
 db 05Eh ; pop	esi
 db 05Fh ; pop	edi
 db 05Bh ; pop	ebx
 db 05Dh ; pop	ebp
 db 0C3h ; ret
_tnq_gpos2 endp
 db 0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh
 db 0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh
public _tnq_vcodes2
_tnq_vcodes2 proc near
 db 055h ; push	ebp
 db 089h,0E5h ; mov	ebp, esp
 db 053h ; push	ebx
 db 057h ; push	edi
 db 056h ; push	esi
 db 083h,0E4h,0F0h ; and	esp, -0x10
 db 08Dh,064h,024h,0B0h ; lea	esp, [esp - 0x50]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 08Bh,082h,0ACh,007h,000h,000h ; mov	eax, dword ptr [edx + 0x7ac]
 db 085h,0C0h ; test	eax, eax
 db 00Fh,084h,0D0h,000h,000h,000h ; je	0xee <_tnq_vcodes2+0xee>
 db 00Fh,028h,08Ah,040h,024h,000h,000h ; movaps	xmm1, xmmword ptr [edx + 0x2440]
 db 00Fh,028h,082h,030h,024h,000h,000h ; movaps	xmm0, xmmword ptr [edx + 0x2430]
 db 00Fh,028h,092h,040h,023h,000h,000h ; movaps	xmm2, xmmword ptr [edx + 0x2340]
 db 08Bh,0BAh,0B0h,007h,000h,000h ; mov	edi, dword ptr [edx + 0x7b0]
 db 08Bh,0B2h,0F0h,009h,000h,000h ; mov	esi, dword ptr [edx + 0x9f0]
 db 08Bh,08Ah,014h,023h,000h,000h ; mov	ecx, dword ptr [edx + 0x2314]
 db 08Bh,09Ah,0ECh,009h,000h,000h ; mov	ebx, dword ptr [edx + 0x9ec]
 db 00Fh,028h,0A2h,060h,001h,000h,000h ; movaps	xmm4, xmmword ptr [edx + 0x160]
 db 00Fh,028h,0AAh,060h,023h,000h,000h ; movaps	xmm5, xmmword ptr [edx + 0x2360]
 db 00Fh,028h,0B2h,070h,023h,000h,000h ; movaps	xmm6, xmmword ptr [edx + 0x2370]
 db 00Fh,029h,04Ch,024h,020h ; movaps	xmmword ptr [esp + 0x20], xmm1
 db 00Fh,028h,08Ah,050h,023h,000h,000h ; movaps	xmm1, xmmword ptr [edx + 0x2350]
 db 08Bh,092h,0F8h,009h,000h,000h ; mov	edx, dword ptr [edx + 0x9f8]
 db 001h,0F9h ; add	ecx, edi
 db 08Dh,034h,0BEh ; lea	esi, [esi + 4*edi]
 db 00Fh,029h,044h,024h,030h ; movaps	xmmword ptr [esp + 0x30], xmm0
 db 00Fh,029h,054h,024h,010h ; movaps	xmmword ptr [esp + 0x10], xmm2
 db 08Dh,014h,0BAh ; lea	edx, [edx + 4*edi]
 db 08Dh,03Ch,0BBh ; lea	edi, [ebx + 4*edi]
 db 031h,0DBh ; xor	ebx, ebx
 db 00Fh,029h,00Ch,024h ; movaps	xmmword ptr [esp], xmm1
 db 00Fh,028h,03Ch,09Ah ; movaps	xmm7, xmmword ptr [edx + 4*ebx]
 db 00Fh,028h,04Ch,024h,030h ; movaps	xmm1, xmmword ptr [esp + 0x30]
 db 00Fh,028h,0DCh ; movaps	xmm3, xmm4
 db 00Fh,028h,0C4h ; movaps	xmm0, xmm4
 db 00Fh,028h,014h,09Fh ; movaps	xmm2, xmmword ptr [edi + 4*ebx]
 db 00Fh,059h,0CFh ; mulps	xmm1, xmm7
 db 00Fh,059h,07Ch,024h,020h ; mulps	xmm7, xmmword ptr [esp + 0x20]
 db 00Fh,05Ch,0D9h ; subps	xmm3, xmm1
 db 00Fh,05Ch,0C7h ; subps	xmm0, xmm7
 db 00Fh,0C2h,0CAh,001h ; cmpltps	xmm1, xmm2
 db 00Fh,054h,00Ch,024h ; andps	xmm1, xmmword ptr [esp]
 db 00Fh,0C2h,0D3h,001h ; cmpltps	xmm2, xmm3
 db 00Fh,028h,01Ch,09Eh ; movaps	xmm3, xmmword ptr [esi + 4*ebx]
 db 00Fh,0C2h,0FBh,001h ; cmpltps	xmm7, xmm3
 db 00Fh,0C2h,0D8h,001h ; cmpltps	xmm3, xmm0
 db 00Fh,054h,054h,024h,010h ; andps	xmm2, xmmword ptr [esp + 0x10]
 db 00Fh,054h,0FEh ; andps	xmm7, xmm6
 db 00Fh,054h,0DDh ; andps	xmm3, xmm5
 db 00Fh,056h,0F9h ; orps	xmm7, xmm1
 db 00Fh,056h,0FAh ; orps	xmm7, xmm2
 db 00Fh,056h,0FBh ; orps	xmm7, xmm3
 db 066h,00Fh,06Bh,0FFh ; packssdw	xmm7, xmm7
 db 066h,00Fh,067h,0FFh ; packuswb	xmm7, xmm7
 db 066h,00Fh,07Eh,03Ch,019h ; movd	dword ptr [ecx + ebx], xmm7
 db 08Dh,05Bh,004h ; lea	ebx, [ebx + 0x4]
 db 039h,0C3h ; cmp	ebx, eax
 db 072h,09Fh ; jb	0x8d <_tnq_vcodes2+0x8d>
 db 08Dh,065h,0F4h ; lea	esp, [ebp - 0xc]
 db 05Eh ; pop	esi
 db 05Fh ; pop	edi
 db 05Bh ; pop	ebx
 db 05Dh ; pop	ebp
 db 0C3h ; ret
_tnq_vcodes2 endp
 db 0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh
public _tnq_ixadd
_tnq_ixadd proc near
 db 055h ; push	ebp
 db 08Dh,02Ch,024h ; lea	ebp, [esp]
 db 053h ; push	ebx
 db 057h ; push	edi
 db 056h ; push	esi
 db 083h,0E4h,0FCh ; and	esp, -0x4
 db 08Bh,045h,010h ; mov	eax, dword ptr [ebp + 0x10]
 db 031h,0FFh ; xor	edi, edi
 db 08Bh,04Dh,014h ; mov	ecx, dword ptr [ebp + 0x14]
 db 08Bh,055h,00Ch ; mov	edx, dword ptr [ebp + 0xc]
 db 08Bh,075h,008h ; mov	esi, dword ptr [ebp + 0x8]
 db 083h,0F8h,004h ; cmp	eax, 0x4
 db 072h,02Ah ; jb	0x47 <_tnq_ixadd+0x47>
 db 066h,00Fh,06Eh,0C1h ; movd	xmm0, ecx
 db 031h,0DBh ; xor	ebx, ebx
 db 0F2h,00Fh,070h,0C0h,000h ; pshuflw	xmm0, xmm0, 0x0
 db 066h,00Fh,070h,0C0h,000h ; pshufd	xmm0, xmm0, 0x0
 db 0F3h,00Fh,07Eh,00Ch,05Ah ; movq	xmm1, qword ptr [edx + 2*ebx]
 db 08Dh,07Bh,004h ; lea	edi, [ebx + 0x4]
 db 066h,00Fh,0FDh,0C8h ; paddw	xmm1, xmm0
 db 066h,00Fh,0D6h,00Ch,05Eh ; movq	qword ptr [esi + 2*ebx], xmm1
 db 083h,0C3h,008h ; add	ebx, 0x8
 db 039h,0C3h ; cmp	ebx, eax
 db 08Dh,01Fh ; lea	ebx, [edi]
 db 076h,0E6h ; jbe	0x2d <_tnq_ixadd+0x2d>
 db 039h,0C7h ; cmp	edi, eax
 db 073h,012h ; jae	0x5d <_tnq_ixadd+0x5d>
 db 00Fh,0B7h,01Ch,07Ah ; movzx	ebx, word ptr [edx + 2*edi]
 db 066h,001h,0CBh ; add	bx, cx
 db 066h,089h,01Ch,07Eh ; mov	word ptr [esi + 2*edi], bx
 db 08Dh,07Fh,001h ; lea	edi, [edi + 0x1]
 db 039h,0F8h ; cmp	eax, edi
 db 075h,0EEh ; jne	0x4b <_tnq_ixadd+0x4b>
 db 08Dh,065h,0F4h ; lea	esp, [ebp - 0xc]
 db 05Eh ; pop	esi
 db 05Fh ; pop	edi
 db 05Bh ; pop	ebx
 db 05Dh ; pop	ebp
 db 0C3h ; ret
_tnq_ixadd endp
 db 0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh
 db 0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh
public _tnq_ixmap
_tnq_ixmap proc near
 db 055h ; push	ebp
 db 08Dh,02Ch,024h ; lea	ebp, [esp]
 db 053h ; push	ebx
 db 057h ; push	edi
 db 056h ; push	esi
 db 083h,0E4h,0FCh ; and	esp, -0x4
 db 08Bh,045h,010h ; mov	eax, dword ptr [ebp + 0x10]
 db 085h,0C0h ; test	eax, eax
 db 074h,025h ; je	0x36 <_tnq_ixmap+0x36>
 db 08Bh,07Dh,018h ; mov	edi, dword ptr [ebp + 0x18]
 db 08Bh,075h,014h ; mov	esi, dword ptr [ebp + 0x14]
 db 08Bh,04Dh,00Ch ; mov	ecx, dword ptr [ebp + 0xc]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 001h,0FFh ; add	edi, edi
 db 029h,0FEh ; sub	esi, edi
 db 031h,0FFh ; xor	edi, edi
 db 00Fh,0B7h,01Ch,079h ; movzx	ebx, word ptr [ecx + 2*edi]
 db 00Fh,0B7h,01Ch,05Eh ; movzx	ebx, word ptr [esi + 2*ebx]
 db 066h,089h,01Ch,07Ah ; mov	word ptr [edx + 2*edi], bx
 db 08Dh,07Fh,001h ; lea	edi, [edi + 0x1]
 db 039h,0F8h ; cmp	eax, edi
 db 075h,0EDh ; jne	0x23 <_tnq_ixmap+0x23>
 db 08Dh,065h,0F4h ; lea	esp, [ebp - 0xc]
 db 05Eh ; pop	esi
 db 05Fh ; pop	edi
 db 05Bh ; pop	ebx
 db 05Dh ; pop	ebp
 db 0C3h ; ret
_tnq_ixmap endp
 db 0CCh,0CCh
public _tnq_pack
_tnq_pack proc near
 db 055h ; push	ebp
 db 089h,0E5h ; mov	ebp, esp
 db 053h ; push	ebx
 db 057h ; push	edi
 db 056h ; push	esi
 db 083h,0E4h,0FCh ; and	esp, -0x4
 db 08Dh,064h,024h,0F4h ; lea	esp, [esp - 0xc]
 db 00Fh,0B6h,045h,01Ch ; movzx	eax, byte ptr [ebp + 0x1c]
 db 08Bh,04Dh,014h ; mov	ecx, dword ptr [ebp + 0x14]
 db 08Bh,075h,008h ; mov	esi, dword ptr [ebp + 0x8]
 db 08Bh,055h,00Ch ; mov	edx, dword ptr [ebp + 0xc]
 db 024h,002h ; and	al, 0x2
 db 089h,074h,024h,004h ; mov	dword ptr [esp + 0x4], esi
 db 0D0h,0E8h ; shr	al
 db 00Fh,0B6h,0C0h ; movzx	eax, al
 db 085h,0C9h ; test	ecx, ecx
 db 08Dh,004h,0C5h,018h,000h,000h,000h ; lea	eax, [8*eax + 0x18]
 db 089h,044h,024h,008h ; mov	dword ptr [esp + 0x8], eax
 db 089h,0C8h ; mov	eax, ecx
 db 074h,076h ; je	0xac <_tnq_pack+0xac>
 db 083h,07Dh,020h,000h ; cmp	dword ptr [ebp + 0x20], 0x0
 db 074h,070h ; je	0xac <_tnq_pack+0xac>
 db 083h,07Dh,018h,000h ; cmp	dword ptr [ebp + 0x18], 0x0
 db 08Bh,04Dh,024h ; mov	ecx, dword ptr [ebp + 0x24]
 db 00Fh,084h,0D7h,000h,000h,000h ; je	0x120 <_tnq_pack+0x120>
 db 031h,0F6h ; xor	esi, esi
 db 08Bh,05Dh,014h ; mov	ebx, dword ptr [ebp + 0x14]
 db 0EBh,00Dh ; jmp	0x5d <_tnq_pack+0x5d>
 db 046h ; inc	esi
 db 003h,055h,010h ; add	edx, dword ptr [ebp + 0x10]
 db 039h,075h,018h ; cmp	dword ptr [ebp + 0x18], esi
 db 00Fh,084h,0C3h,000h,000h,000h ; je	0x120 <_tnq_pack+0x120>
 db 080h,03Ch,033h,000h ; cmp	byte ptr [ebx + esi], 0x0
 db 074h,0EDh ; je	0x50 <_tnq_pack+0x50>
 db 0F2h,00Fh,010h,002h ; movsd	xmm0, qword ptr [edx]
 db 0F2h,00Fh,010h,04Ah,008h ; movsd	xmm1, qword ptr [edx + 0x8]
 db 0F2h,00Fh,010h,052h,010h ; movsd	xmm2, qword ptr [edx + 0x10]
 db 0F2h,00Fh,010h,05Ah,018h ; movsd	xmm3, qword ptr [edx + 0x18]
 db 08Bh,044h,024h,004h ; mov	eax, dword ptr [esp + 0x4]
 db 08Bh,07Ch,024h,008h ; mov	edi, dword ptr [esp + 0x8]
 db 0F2h,00Fh,011h,000h ; movsd	qword ptr [eax], xmm0
 db 0F2h,00Fh,011h,048h,008h ; movsd	qword ptr [eax + 0x8], xmm1
 db 0F2h,00Fh,011h,050h,010h ; movsd	qword ptr [eax + 0x10], xmm2
 db 0F2h,00Fh,011h,058h,018h ; movsd	qword ptr [eax + 0x18], xmm3
 db 0F2h,00Fh,010h,004h,03Ah ; movsd	xmm0, qword ptr [edx + edi]
 db 08Bh,07Dh,020h ; mov	edi, dword ptr [ebp + 0x20]
 db 0F2h,00Fh,011h,040h,020h ; movsd	qword ptr [eax + 0x20], xmm0
 db 083h,0C0h,028h ; add	eax, 0x28
 db 066h,089h,00Ch,077h ; mov	word ptr [edi + 2*esi], cx
 db 041h ; inc	ecx
 db 089h,044h,024h,004h ; mov	dword ptr [esp + 0x4], eax
 db 0EBh,0A4h ; jmp	0x50 <_tnq_pack+0x50>
 db 083h,07Dh,018h,000h ; cmp	dword ptr [ebp + 0x18], 0x0
 db 074h,073h ; je	0x125 <_tnq_pack+0x125>
 db 031h,0F6h ; xor	esi, esi
 db 031h,0C9h ; xor	ecx, ecx
 db 0EBh,00Fh ; jmp	0xc7 <_tnq_pack+0xc7>
 db 041h ; inc	ecx
 db 083h,044h,024h,004h,028h ; add	dword ptr [esp + 0x4], 0x28
 db 046h ; inc	esi
 db 003h,055h,010h ; add	edx, dword ptr [ebp + 0x10]
 db 039h,075h,018h ; cmp	dword ptr [ebp + 0x18], esi
 db 074h,060h ; je	0x127 <_tnq_pack+0x127>
 db 085h,0C0h ; test	eax, eax
 db 074h,006h ; je	0xd1 <_tnq_pack+0xd1>
 db 080h,03Ch,030h,000h ; cmp	byte ptr [eax + esi], 0x0
 db 074h,0EDh ; je	0xbe <_tnq_pack+0xbe>
 db 0F2h,00Fh,010h,002h ; movsd	xmm0, qword ptr [edx]
 db 0F2h,00Fh,010h,04Ah,008h ; movsd	xmm1, qword ptr [edx + 0x8]
 db 0F2h,00Fh,010h,052h,010h ; movsd	xmm2, qword ptr [edx + 0x10]
 db 0F2h,00Fh,010h,05Ah,018h ; movsd	xmm3, qword ptr [edx + 0x18]
 db 08Bh,05Ch,024h,004h ; mov	ebx, dword ptr [esp + 0x4]
 db 08Bh,07Ch,024h,008h ; mov	edi, dword ptr [esp + 0x8]
 db 083h,07Dh,020h,000h ; cmp	dword ptr [ebp + 0x20], 0x0
 db 0F2h,00Fh,011h,003h ; movsd	qword ptr [ebx], xmm0
 db 0F2h,00Fh,011h,04Bh,008h ; movsd	qword ptr [ebx + 0x8], xmm1
 db 0F2h,00Fh,011h,053h,010h ; movsd	qword ptr [ebx + 0x10], xmm2
 db 0F2h,00Fh,011h,05Bh,018h ; movsd	qword ptr [ebx + 0x18], xmm3
 db 0F2h,00Fh,010h,004h,03Ah ; movsd	xmm0, qword ptr [edx + edi]
 db 0F2h,00Fh,011h,043h,020h ; movsd	qword ptr [ebx + 0x20], xmm0
 db 074h,0A9h ; je	0xb8 <_tnq_pack+0xb8>
 db 08Bh,07Dh,024h ; mov	edi, dword ptr [ebp + 0x24]
 db 08Bh,045h,014h ; mov	eax, dword ptr [ebp + 0x14]
 db 08Bh,05Dh,020h ; mov	ebx, dword ptr [ebp + 0x20]
 db 001h,0CFh ; add	edi, ecx
 db 066h,089h,03Ch,073h ; mov	word ptr [ebx + 2*esi], di
 db 0EBh,098h ; jmp	0xb8 <_tnq_pack+0xb8>
 db 02Bh,04Dh,024h ; sub	ecx, dword ptr [ebp + 0x24]
 db 0EBh,002h ; jmp	0x127 <_tnq_pack+0x127>
 db 031h,0C9h ; xor	ecx, ecx
 db 089h,0C8h ; mov	eax, ecx
 db 08Dh,065h,0F4h ; lea	esp, [ebp - 0xc]
 db 05Eh ; pop	esi
 db 05Fh ; pop	edi
 db 05Bh ; pop	ebx
 db 05Dh ; pop	ebp
 db 0C3h ; ret
_tnq_pack endp
 db 0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh
public _tnq_cull4
_tnq_cull4 proc near
 db 055h ; push	ebp
 db 089h,0E5h ; mov	ebp, esp
 db 053h ; push	ebx
 db 057h ; push	edi
 db 056h ; push	esi
 db 083h,0E4h,0FCh ; and	esp, -0x4
 db 08Dh,064h,024h,0C4h ; lea	esp, [esp - 0x3c]
 db 08Bh,075h,008h ; mov	esi, dword ptr [ebp + 0x8]
 db 031h,0C9h ; xor	ecx, ecx
 db 08Bh,086h,02Ch,029h,000h,000h ; mov	eax, dword ptr [esi + 0x292c]
 db 08Bh,0BEh,058h,029h,000h,000h ; mov	edi, dword ptr [esi + 0x2958]
 db 08Bh,09Eh,028h,029h,000h,000h ; mov	ebx, dword ptr [esi + 0x2928]
 db 08Bh,096h,050h,029h,000h,000h ; mov	edx, dword ptr [esi + 0x2950]
 db 083h,0F8h,003h ; cmp	eax, 0x3
 db 089h,07Ch,024h,020h ; mov	dword ptr [esp + 0x20], edi
 db 08Bh,0BEh,020h,029h,000h,000h ; mov	edi, dword ptr [esi + 0x2920]
 db 00Fh,094h,0C1h ; sete	cl
 db 083h,0FBh,028h ; cmp	ebx, 0x28
 db 066h,00Fh,06Eh,0C1h ; movd	xmm0, ecx
 db 08Bh,08Eh,05Ch,029h,000h,000h ; mov	ecx, dword ptr [esi + 0x295c]
 db 089h,04Ch,024h,018h ; mov	dword ptr [esp + 0x18], ecx
 db 08Bh,08Eh,060h,029h,000h,000h ; mov	ecx, dword ptr [esi + 0x2960]
 db 066h,00Fh,073h,0F0h,03Fh ; psllq	xmm0, 0x3f
 db 089h,04Ch,024h,024h ; mov	dword ptr [esp + 0x24], ecx
 db 08Bh,08Eh,064h,029h,000h,000h ; mov	ecx, dword ptr [esi + 0x2964]
 db 089h,04Ch,024h,02Ch ; mov	dword ptr [esp + 0x2c], ecx
 db 08Bh,08Eh,054h,029h,000h,000h ; mov	ecx, dword ptr [esi + 0x2954]
 db 08Bh,0B6h,024h,029h,000h,000h ; mov	esi, dword ptr [esi + 0x2924]
 db 089h,074h,024h,028h ; mov	dword ptr [esp + 0x28], esi
 db 089h,04Ch,024h,01Ch ; mov	dword ptr [esp + 0x1c], ecx
 db 00Fh,084h,016h,001h,000h,000h ; je	0x194 <_tnq_cull4+0x194>
 db 083h,0FBh,020h ; cmp	ebx, 0x20
 db 00Fh,085h,014h,002h,000h,000h ; jne	0x29b <_tnq_cull4+0x29b>
 db 083h,07Ch,024h,018h,000h ; cmp	dword ptr [esp + 0x18], 0x0
 db 00Fh,084h,01Ah,003h,000h,000h ; je	0x3ac <_tnq_cull4+0x3ac>
 db 085h,0C0h ; test	eax, eax
 db 00Fh,084h,09Dh,005h,000h,000h ; je	0x637 <_tnq_cull4+0x637>
 db 085h,0FFh ; test	edi, edi
 db 089h,0C8h ; mov	eax, ecx
 db 00Fh,084h,0F7h,007h,000h,000h ; je	0x89b <_tnq_cull4+0x89b>
 db 083h,0C2h,004h ; add	edx, 0x4
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 0EBh,03Eh ; jmp	0xeb <_tnq_cull4+0xeb>
 db 08Bh,07Ch,024h,030h ; mov	edi, dword ptr [esp + 0x30]
 db 08Bh,04Ch,024h,014h ; mov	ecx, dword ptr [esp + 0x14]
 db 003h,054h,024h,028h ; add	edx, dword ptr [esp + 0x28]
 db 089h,0FBh ; mov	ebx, edi
 db 0C1h,0E3h,010h ; shl	ebx, 0x10
 db 009h,0CBh ; or	ebx, ecx
 db 089h,018h ; mov	dword ptr [eax], ebx
 db 08Bh,05Ch,024h,010h ; mov	ebx, dword ptr [esp + 0x10]
 db 066h,089h,058h,004h ; mov	word ptr [eax + 0x4], bx
 db 0C6h,004h,00Eh,001h ; mov	byte ptr [esi + ecx], 0x1
 db 08Bh,04Ch,024h,034h ; mov	ecx, dword ptr [esp + 0x34]
 db 0C6h,004h,03Eh,001h ; mov	byte ptr [esi + edi], 0x1
 db 08Bh,07Ch,024h,00Ch ; mov	edi, dword ptr [esp + 0xc]
 db 0C6h,004h,01Eh,001h ; mov	byte ptr [esi + ebx], 0x1
 db 08Dh,00Ch,049h ; lea	ecx, [ecx + 2*ecx]
 db 04Fh ; dec	edi
 db 08Dh,004h,048h ; lea	eax, [eax + 2*ecx]
 db 00Fh,084h,0B0h,007h,000h,000h ; je	0x89b <_tnq_cull4+0x89b>
 db 089h,07Ch,024h,00Ch ; mov	dword ptr [esp + 0xc], edi
 db 00Fh,0B7h,05Ah,0FEh ; movzx	ebx, word ptr [edx - 0x2]
 db 08Bh,07Ch,024h,018h ; mov	edi, dword ptr [esp + 0x18]
 db 00Fh,0B7h,00Ah ; movzx	ecx, word ptr [edx]
 db 00Fh,0B7h,072h,0FCh ; movzx	esi, word ptr [edx - 0x4]
 db 0C7h,044h,024h,034h,000h,000h,000h,000h ; mov	dword ptr [esp + 0x34], 0x0
 db 089h,05Ch,024h,030h ; mov	dword ptr [esp + 0x30], ebx
 db 00Fh,0B6h,01Ch,01Fh ; movzx	ebx, byte ptr [edi + ebx]
 db 00Fh,0B7h,0C9h ; movzx	ecx, cx
 db 089h,074h,024h,014h ; mov	dword ptr [esp + 0x14], esi
 db 022h,01Ch,037h ; and	bl, byte ptr [edi + esi]
 db 08Bh,074h,024h,02Ch ; mov	esi, dword ptr [esp + 0x2c]
 db 089h,04Ch,024h,010h ; mov	dword ptr [esp + 0x10], ecx
 db 084h,01Ch,00Fh ; test	byte ptr [edi + ecx], bl
 db 075h,088h ; jne	0xad <_tnq_cull4+0xad>
 db 08Bh,04Ch,024h,014h ; mov	ecx, dword ptr [esp + 0x14]
 db 08Bh,074h,024h,010h ; mov	esi, dword ptr [esp + 0x10]
 db 08Bh,05Ch,024h,020h ; mov	ebx, dword ptr [esp + 0x20]
 db 0C1h,0E1h,005h ; shl	ecx, 0x5
 db 0C1h,0E6h,005h ; shl	esi, 0x5
 db 00Fh,05Ah,014h,00Bh ; cvtps2pd	xmm2, qword ptr [ebx + ecx]
 db 08Bh,04Ch,024h,030h ; mov	ecx, dword ptr [esp + 0x30]
 db 00Fh,05Ah,00Ch,033h ; cvtps2pd	xmm1, qword ptr [ebx + esi]
 db 08Bh,074h,024h,024h ; mov	esi, dword ptr [esp + 0x24]
 db 0C1h,0E1h,005h ; shl	ecx, 0x5
 db 00Fh,05Ah,01Ch,00Bh ; cvtps2pd	xmm3, qword ptr [ebx + ecx]
 db 066h,00Fh,05Ch,0CAh ; subpd	xmm1, xmm2
 db 066h,00Fh,05Ch,0DAh ; subpd	xmm3, xmm2
 db 066h,00Fh,0C6h,0C9h,001h ; shufpd	xmm1, xmm1, 0x1
 db 066h,00Fh,059h,0CBh ; mulpd	xmm1, xmm3
 db 066h,00Fh,028h,0D1h ; movapd	xmm2, xmm1
 db 066h,00Fh,015h,0D1h ; unpckhpd	xmm2, xmm1
 db 066h,00Fh,05Ch,0CAh ; subpd	xmm1, xmm2
 db 066h,00Fh,057h,0D2h ; xorpd	xmm2, xmm2
 db 066h,00Fh,057h,0C8h ; xorpd	xmm1, xmm0
 db 0F2h,00Fh,0C2h,0D1h,002h ; cmplesd	xmm2, xmm1
 db 066h,00Fh,07Eh,0D3h ; movd	ebx, xmm2
 db 089h,0D9h ; mov	ecx, ebx
 db 0F7h,0D1h ; not	ecx
 db 083h,0E1h,001h ; and	ecx, 0x1
 db 0F6h,0C3h,001h ; test	bl, 0x1
 db 089h,04Ch,024h,034h ; mov	dword ptr [esp + 0x34], ecx
 db 00Fh,045h,074h,024h,02Ch ; cmovne	esi, dword ptr [esp + 0x2c]
 db 0E9h,019h,0FFh,0FFh,0FFh ; jmp	0xad <_tnq_cull4+0xad>
 db 083h,07Ch,024h,018h,000h ; cmp	dword ptr [esp + 0x18], 0x0
 db 00Fh,084h,0E4h,002h,000h,000h ; je	0x483 <_tnq_cull4+0x483>
 db 085h,0C0h ; test	eax, eax
 db 00Fh,084h,010h,005h,000h,000h ; je	0x6b7 <_tnq_cull4+0x6b7>
 db 085h,0FFh ; test	edi, edi
 db 089h,0C8h ; mov	eax, ecx
 db 00Fh,084h,0EAh,006h,000h,000h ; je	0x89b <_tnq_cull4+0x89b>
 db 083h,0C2h,004h ; add	edx, 0x4
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 0EBh,03Ch ; jmp	0x1f6 <_tnq_cull4+0x1f6>
 db 08Bh,074h,024h,010h ; mov	esi, dword ptr [esp + 0x10]
 db 089h,0F7h ; mov	edi, esi
 db 0C1h,0E7h,010h ; shl	edi, 0x10
 db 009h,0CFh ; or	edi, ecx
 db 089h,038h ; mov	dword ptr [eax], edi
 db 066h,089h,050h,004h ; mov	word ptr [eax + 0x4], dx
 db 0C6h,004h,00Bh,001h ; mov	byte ptr [ebx + ecx], 0x1
 db 0C6h,004h,033h,001h ; mov	byte ptr [ebx + esi], 0x1
 db 089h,0D1h ; mov	ecx, edx
 db 08Bh,054h,024h,014h ; mov	edx, dword ptr [esp + 0x14]
 db 08Bh,074h,024h,030h ; mov	esi, dword ptr [esp + 0x30]
 db 08Bh,07Ch,024h,00Ch ; mov	edi, dword ptr [esp + 0xc]
 db 003h,054h,024h,028h ; add	edx, dword ptr [esp + 0x28]
 db 08Dh,034h,076h ; lea	esi, [esi + 2*esi]
 db 0C6h,004h,00Bh,001h ; mov	byte ptr [ebx + ecx], 0x1
 db 04Fh ; dec	edi
 db 08Dh,004h,070h ; lea	eax, [eax + 2*esi]
 db 00Fh,084h,0A5h,006h,000h,000h ; je	0x89b <_tnq_cull4+0x89b>
 db 00Fh,0B7h,05Ah,0FEh ; movzx	ebx, word ptr [edx - 0x2]
 db 089h,054h,024h,014h ; mov	dword ptr [esp + 0x14], edx
 db 00Fh,0B7h,072h,0FCh ; movzx	esi, word ptr [edx - 0x4]
 db 00Fh,0B7h,00Ah ; movzx	ecx, word ptr [edx]
 db 08Bh,054h,024h,018h ; mov	edx, dword ptr [esp + 0x18]
 db 089h,07Ch,024h,00Ch ; mov	dword ptr [esp + 0xc], edi
 db 0C7h,044h,024h,030h,000h,000h,000h,000h ; mov	dword ptr [esp + 0x30], 0x0
 db 089h,05Ch,024h,010h ; mov	dword ptr [esp + 0x10], ebx
 db 00Fh,0B6h,01Ch,01Ah ; movzx	ebx, byte ptr [edx + ebx]
 db 00Fh,0B7h,0F9h ; movzx	edi, cx
 db 089h,0F1h ; mov	ecx, esi
 db 022h,01Ch,032h ; and	bl, byte ptr [edx + esi]
 db 08Bh,074h,024h,02Ch ; mov	esi, dword ptr [esp + 0x2c]
 db 084h,01Ch,03Ah ; test	byte ptr [edx + edi], bl
 db 089h,0FAh ; mov	edx, edi
 db 089h,0F3h ; mov	ebx, esi
 db 075h,088h ; jne	0x1ba <_tnq_cull4+0x1ba>
 db 089h,0CBh ; mov	ebx, ecx
 db 08Dh,00Ch,089h ; lea	ecx, [ecx + 4*ecx]
 db 08Bh,07Ch,024h,020h ; mov	edi, dword ptr [esp + 0x20]
 db 00Fh,05Ah,014h,0CFh ; cvtps2pd	xmm2, qword ptr [edi + 8*ecx]
 db 08Dh,00Ch,092h ; lea	ecx, [edx + 4*edx]
 db 00Fh,05Ah,00Ch,0CFh ; cvtps2pd	xmm1, qword ptr [edi + 8*ecx]
 db 08Bh,04Ch,024h,010h ; mov	ecx, dword ptr [esp + 0x10]
 db 08Dh,00Ch,089h ; lea	ecx, [ecx + 4*ecx]
 db 00Fh,05Ah,01Ch,0CFh ; cvtps2pd	xmm3, qword ptr [edi + 8*ecx]
 db 089h,0D9h ; mov	ecx, ebx
 db 066h,00Fh,05Ch,0CAh ; subpd	xmm1, xmm2
 db 066h,00Fh,05Ch,0DAh ; subpd	xmm3, xmm2
 db 066h,00Fh,0C6h,0C9h,001h ; shufpd	xmm1, xmm1, 0x1
 db 066h,00Fh,059h,0CBh ; mulpd	xmm1, xmm3
 db 066h,00Fh,028h,0D1h ; movapd	xmm2, xmm1
 db 066h,00Fh,015h,0D1h ; unpckhpd	xmm2, xmm1
 db 066h,00Fh,05Ch,0CAh ; subpd	xmm1, xmm2
 db 066h,00Fh,057h,0D2h ; xorpd	xmm2, xmm2
 db 066h,00Fh,057h,0C8h ; xorpd	xmm1, xmm0
 db 0F2h,00Fh,0C2h,0D1h,002h ; cmplesd	xmm2, xmm1
 db 066h,00Fh,07Eh,0D3h ; movd	ebx, xmm2
 db 089h,0DFh ; mov	edi, ebx
 db 0F7h,0D7h ; not	edi
 db 083h,0E7h,001h ; and	edi, 0x1
 db 0F6h,0C3h,001h ; test	bl, 0x1
 db 08Bh,05Ch,024h,024h ; mov	ebx, dword ptr [esp + 0x24]
 db 089h,07Ch,024h,030h ; mov	dword ptr [esp + 0x30], edi
 db 00Fh,045h,0DEh ; cmovne	ebx, esi
 db 0E9h,01Fh,0FFh,0FFh,0FFh ; jmp	0x1ba <_tnq_cull4+0x1ba>
 db 083h,07Ch,024h,018h,000h ; cmp	dword ptr [esp + 0x18], 0x0
 db 089h,05Ch,024h,038h ; mov	dword ptr [esp + 0x38], ebx
 db 00Fh,084h,0ACh,002h,000h,000h ; je	0x556 <_tnq_cull4+0x556>
 db 085h,0C0h ; test	eax, eax
 db 00Fh,084h,085h,004h,000h,000h ; je	0x737 <_tnq_cull4+0x737>
 db 085h,0FFh ; test	edi, edi
 db 089h,0C8h ; mov	eax, ecx
 db 00Fh,084h,0DFh,005h,000h,000h ; je	0x89b <_tnq_cull4+0x89b>
 db 083h,0C2h,004h ; add	edx, 0x4
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 0EBh,040h ; jmp	0x305 <_tnq_cull4+0x305>
 db 08Bh,04Ch,024h,034h ; mov	ecx, dword ptr [esp + 0x34]
 db 08Bh,054h,024h,030h ; mov	edx, dword ptr [esp + 0x30]
 db 089h,0CFh ; mov	edi, ecx
 db 0C1h,0E7h,010h ; shl	edi, 0x10
 db 009h,0D7h ; or	edi, edx
 db 089h,038h ; mov	dword ptr [eax], edi
 db 089h,0F7h ; mov	edi, esi
 db 08Bh,074h,024h,010h ; mov	esi, dword ptr [esp + 0x10]
 db 066h,089h,070h,004h ; mov	word ptr [eax + 0x4], si
 db 0C6h,004h,013h,001h ; mov	byte ptr [ebx + edx], 0x1
 db 08Bh,054h,024h,014h ; mov	edx, dword ptr [esp + 0x14]
 db 0C6h,004h,00Bh,001h ; mov	byte ptr [ebx + ecx], 0x1
 db 08Dh,00Ch,07Fh ; lea	ecx, [edi + 2*edi]
 db 08Bh,07Ch,024h,00Ch ; mov	edi, dword ptr [esp + 0xc]
 db 0C6h,004h,033h,001h ; mov	byte ptr [ebx + esi], 0x1
 db 003h,054h,024h,028h ; add	edx, dword ptr [esp + 0x28]
 db 08Dh,004h,048h ; lea	eax, [eax + 2*ecx]
 db 04Fh ; dec	edi
 db 00Fh,084h,096h,005h,000h,000h ; je	0x89b <_tnq_cull4+0x89b>
 db 00Fh,0B7h,04Ah,0FCh ; movzx	ecx, word ptr [edx - 0x4]
 db 00Fh,0B7h,05Ah,0FEh ; movzx	ebx, word ptr [edx - 0x2]
 db 089h,054h,024h,014h ; mov	dword ptr [esp + 0x14], edx
 db 00Fh,0B7h,032h ; movzx	esi, word ptr [edx]
 db 08Bh,054h,024h,018h ; mov	edx, dword ptr [esp + 0x18]
 db 089h,07Ch,024h,00Ch ; mov	dword ptr [esp + 0xc], edi
 db 089h,05Ch,024h,034h ; mov	dword ptr [esp + 0x34], ebx
 db 00Fh,0B6h,01Ch,01Ah ; movzx	ebx, byte ptr [edx + ebx]
 db 00Fh,0B7h,0FEh ; movzx	edi, si
 db 089h,04Ch,024h,030h ; mov	dword ptr [esp + 0x30], ecx
 db 031h,0F6h ; xor	esi, esi
 db 022h,01Ch,00Ah ; and	bl, byte ptr [edx + ecx]
 db 08Bh,04Ch,024h,02Ch ; mov	ecx, dword ptr [esp + 0x2c]
 db 089h,07Ch,024h,010h ; mov	dword ptr [esp + 0x10], edi
 db 084h,01Ch,03Ah ; test	byte ptr [edx + edi], bl
 db 089h,0CBh ; mov	ebx, ecx
 db 075h,086h ; jne	0x2c5 <_tnq_cull4+0x2c5>
 db 08Bh,054h,024h,038h ; mov	edx, dword ptr [esp + 0x38]
 db 08Bh,07Ch,024h,020h ; mov	edi, dword ptr [esp + 0x20]
 db 089h,0D6h ; mov	esi, edx
 db 089h,0D3h ; mov	ebx, edx
 db 00Fh,0AFh,074h,024h,030h ; imul	esi, dword ptr [esp + 0x30]
 db 00Fh,0AFh,05Ch,024h,010h ; imul	ebx, dword ptr [esp + 0x10]
 db 00Fh,05Ah,00Ch,037h ; cvtps2pd	xmm1, qword ptr [edi + esi]
 db 089h,0D6h ; mov	esi, edx
 db 00Fh,05Ah,014h,01Fh ; cvtps2pd	xmm2, qword ptr [edi + ebx]
 db 00Fh,0AFh,074h,024h,034h ; imul	esi, dword ptr [esp + 0x34]
 db 00Fh,05Ah,01Ch,037h ; cvtps2pd	xmm3, qword ptr [edi + esi]
 db 066h,00Fh,05Ch,0D1h ; subpd	xmm2, xmm1
 db 066h,00Fh,05Ch,0D9h ; subpd	xmm3, xmm1
 db 066h,00Fh,0C6h,0D2h,001h ; shufpd	xmm2, xmm2, 0x1
 db 066h,00Fh,059h,0D3h ; mulpd	xmm2, xmm3
 db 066h,00Fh,028h,0CAh ; movapd	xmm1, xmm2
 db 066h,00Fh,015h,0CAh ; unpckhpd	xmm1, xmm2
 db 066h,00Fh,05Ch,0D1h ; subpd	xmm2, xmm1
 db 066h,00Fh,057h,0C9h ; xorpd	xmm1, xmm1
 db 066h,00Fh,057h,0D0h ; xorpd	xmm2, xmm0
 db 0F2h,00Fh,0C2h,0CAh,002h ; cmplesd	xmm1, xmm2
 db 066h,00Fh,07Eh,0CBh ; movd	ebx, xmm1
 db 089h,0DEh ; mov	esi, ebx
 db 0F7h,0D6h ; not	esi
 db 083h,0E6h,001h ; and	esi, 0x1
 db 0F6h,0C3h,001h ; test	bl, 0x1
 db 08Bh,05Ch,024h,024h ; mov	ebx, dword ptr [esp + 0x24]
 db 00Fh,045h,0D9h ; cmovne	ebx, ecx
 db 0E9h,019h,0FFh,0FFh,0FFh ; jmp	0x2c5 <_tnq_cull4+0x2c5>
 db 085h,0C0h ; test	eax, eax
 db 00Fh,084h,003h,004h,000h,000h ; je	0x7b7 <_tnq_cull4+0x7b7>
 db 085h,0FFh ; test	edi, edi
 db 089h,0C8h ; mov	eax, ecx
 db 00Fh,084h,0DDh,004h,000h,000h ; je	0x89b <_tnq_cull4+0x89b>
 db 083h,0C2h,004h ; add	edx, 0x4
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 00Fh,0B7h,04Ah,0FCh ; movzx	ecx, word ptr [edx - 0x4]
 db 089h,07Ch,024h,00Ch ; mov	dword ptr [esp + 0xc], edi
 db 00Fh,0B7h,05Ah,0FEh ; movzx	ebx, word ptr [edx - 0x2]
 db 00Fh,0B7h,032h ; movzx	esi, word ptr [edx]
 db 08Bh,07Ch,024h,020h ; mov	edi, dword ptr [esp + 0x20]
 db 089h,04Ch,024h,018h ; mov	dword ptr [esp + 0x18], ecx
 db 0C1h,0E1h,005h ; shl	ecx, 0x5
 db 089h,074h,024h,014h ; mov	dword ptr [esp + 0x14], esi
 db 0C1h,0E6h,005h ; shl	esi, 0x5
 db 089h,05Ch,024h,010h ; mov	dword ptr [esp + 0x10], ebx
 db 00Fh,05Ah,014h,00Fh ; cvtps2pd	xmm2, qword ptr [edi + ecx]
 db 089h,0D9h ; mov	ecx, ebx
 db 00Fh,05Ah,00Ch,037h ; cvtps2pd	xmm1, qword ptr [edi + esi]
 db 08Bh,074h,024h,014h ; mov	esi, dword ptr [esp + 0x14]
 db 0C1h,0E1h,005h ; shl	ecx, 0x5
 db 00Fh,05Ah,01Ch,00Fh ; cvtps2pd	xmm3, qword ptr [edi + ecx]
 db 08Bh,07Ch,024h,010h ; mov	edi, dword ptr [esp + 0x10]
 db 0C1h,0E7h,010h ; shl	edi, 0x10
 db 003h,07Ch,024h,018h ; add	edi, dword ptr [esp + 0x18]
 db 089h,038h ; mov	dword ptr [eax], edi
 db 066h,089h,070h,004h ; mov	word ptr [eax + 0x4], si
 db 08Bh,074h,024h,018h ; mov	esi, dword ptr [esp + 0x18]
 db 08Bh,07Ch,024h,00Ch ; mov	edi, dword ptr [esp + 0xc]
 db 066h,00Fh,05Ch,0CAh ; subpd	xmm1, xmm2
 db 066h,00Fh,05Ch,0DAh ; subpd	xmm3, xmm2
 db 066h,00Fh,0C6h,0C9h,001h ; shufpd	xmm1, xmm1, 0x1
 db 066h,00Fh,059h,0CBh ; mulpd	xmm1, xmm3
 db 066h,00Fh,028h,0D1h ; movapd	xmm2, xmm1
 db 066h,00Fh,015h,0D1h ; unpckhpd	xmm2, xmm1
 db 066h,00Fh,05Ch,0CAh ; subpd	xmm1, xmm2
 db 066h,00Fh,057h,0D2h ; xorpd	xmm2, xmm2
 db 066h,00Fh,057h,0C8h ; xorpd	xmm1, xmm0
 db 0F2h,00Fh,0C2h,0D1h,002h ; cmplesd	xmm2, xmm1
 db 066h,00Fh,07Eh,0D1h ; movd	ecx, xmm2
 db 089h,0CBh ; mov	ebx, ecx
 db 0F7h,0D3h ; not	ebx
 db 083h,0E3h,001h ; and	ebx, 0x1
 db 0F6h,0C1h,001h ; test	cl, 0x1
 db 08Bh,04Ch,024h,024h ; mov	ecx, dword ptr [esp + 0x24]
 db 00Fh,045h,04Ch,024h,02Ch ; cmovne	ecx, dword ptr [esp + 0x2c]
 db 003h,054h,024h,028h ; add	edx, dword ptr [esp + 0x28]
 db 0C6h,004h,031h,001h ; mov	byte ptr [ecx + esi], 0x1
 db 08Bh,074h,024h,010h ; mov	esi, dword ptr [esp + 0x10]
 db 04Fh ; dec	edi
 db 0C6h,004h,031h,001h ; mov	byte ptr [ecx + esi], 0x1
 db 08Dh,034h,05Bh ; lea	esi, [ebx + 2*ebx]
 db 08Bh,05Ch,024h,014h ; mov	ebx, dword ptr [esp + 0x14]
 db 08Dh,004h,070h ; lea	eax, [eax + 2*esi]
 db 0C6h,004h,019h,001h ; mov	byte ptr [ecx + ebx], 0x1
 db 00Fh,085h,047h,0FFh,0FFh,0FFh ; jne	0x3c5 <_tnq_cull4+0x3c5>
 db 0E9h,018h,004h,000h,000h ; jmp	0x89b <_tnq_cull4+0x89b>
 db 085h,0C0h ; test	eax, eax
 db 00Fh,084h,07Ch,003h,000h,000h ; je	0x807 <_tnq_cull4+0x807>
 db 085h,0FFh ; test	edi, edi
 db 089h,0C8h ; mov	eax, ecx
 db 00Fh,084h,006h,004h,000h,000h ; je	0x89b <_tnq_cull4+0x89b>
 db 083h,0C2h,004h ; add	edx, 0x4
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 00Fh,0B7h,04Ah,0FCh ; movzx	ecx, word ptr [edx - 0x4]
 db 089h,07Ch,024h,00Ch ; mov	dword ptr [esp + 0xc], edi
 db 00Fh,0B7h,01Ah ; movzx	ebx, word ptr [edx]
 db 08Bh,07Ch,024h,020h ; mov	edi, dword ptr [esp + 0x20]
 db 00Fh,0B7h,072h,0FEh ; movzx	esi, word ptr [edx - 0x2]
 db 089h,04Ch,024h,014h ; mov	dword ptr [esp + 0x14], ecx
 db 08Dh,00Ch,089h ; lea	ecx, [ecx + 4*ecx]
 db 089h,05Ch,024h,018h ; mov	dword ptr [esp + 0x18], ebx
 db 089h,074h,024h,010h ; mov	dword ptr [esp + 0x10], esi
 db 00Fh,05Ah,014h,0CFh ; cvtps2pd	xmm2, qword ptr [edi + 8*ecx]
 db 08Dh,00Ch,09Bh ; lea	ecx, [ebx + 4*ebx]
 db 00Fh,05Ah,00Ch,0CFh ; cvtps2pd	xmm1, qword ptr [edi + 8*ecx]
 db 08Dh,00Ch,0B6h ; lea	ecx, [esi + 4*esi]
 db 00Fh,05Ah,01Ch,0CFh ; cvtps2pd	xmm3, qword ptr [edi + 8*ecx]
 db 089h,0F7h ; mov	edi, esi
 db 08Bh,074h,024h,018h ; mov	esi, dword ptr [esp + 0x18]
 db 0C1h,0E7h,010h ; shl	edi, 0x10
 db 003h,07Ch,024h,014h ; add	edi, dword ptr [esp + 0x14]
 db 089h,038h ; mov	dword ptr [eax], edi
 db 066h,089h,070h,004h ; mov	word ptr [eax + 0x4], si
 db 08Bh,074h,024h,014h ; mov	esi, dword ptr [esp + 0x14]
 db 08Bh,07Ch,024h,00Ch ; mov	edi, dword ptr [esp + 0xc]
 db 066h,00Fh,05Ch,0CAh ; subpd	xmm1, xmm2
 db 066h,00Fh,05Ch,0DAh ; subpd	xmm3, xmm2
 db 066h,00Fh,0C6h,0C9h,001h ; shufpd	xmm1, xmm1, 0x1
 db 066h,00Fh,059h,0CBh ; mulpd	xmm1, xmm3
 db 066h,00Fh,028h,0D1h ; movapd	xmm2, xmm1
 db 066h,00Fh,015h,0D1h ; unpckhpd	xmm2, xmm1
 db 066h,00Fh,05Ch,0CAh ; subpd	xmm1, xmm2
 db 066h,00Fh,057h,0D2h ; xorpd	xmm2, xmm2
 db 066h,00Fh,057h,0C8h ; xorpd	xmm1, xmm0
 db 0F2h,00Fh,0C2h,0D1h,002h ; cmplesd	xmm2, xmm1
 db 066h,00Fh,07Eh,0D1h ; movd	ecx, xmm2
 db 089h,0CBh ; mov	ebx, ecx
 db 0F7h,0D3h ; not	ebx
 db 083h,0E3h,001h ; and	ebx, 0x1
 db 0F6h,0C1h,001h ; test	cl, 0x1
 db 08Bh,04Ch,024h,024h ; mov	ecx, dword ptr [esp + 0x24]
 db 08Dh,01Ch,05Bh ; lea	ebx, [ebx + 2*ebx]
 db 00Fh,045h,04Ch,024h,02Ch ; cmovne	ecx, dword ptr [esp + 0x2c]
 db 003h,054h,024h,028h ; add	edx, dword ptr [esp + 0x28]
 db 08Dh,004h,058h ; lea	eax, [eax + 2*ebx]
 db 0C6h,004h,031h,001h ; mov	byte ptr [ecx + esi], 0x1
 db 08Bh,074h,024h,010h ; mov	esi, dword ptr [esp + 0x10]
 db 04Fh ; dec	edi
 db 0C6h,004h,031h,001h ; mov	byte ptr [ecx + esi], 0x1
 db 08Bh,074h,024h,018h ; mov	esi, dword ptr [esp + 0x18]
 db 0C6h,004h,031h,001h ; mov	byte ptr [ecx + esi], 0x1
 db 00Fh,085h,04Bh,0FFh,0FFh,0FFh ; jne	0x49c <_tnq_cull4+0x49c>
 db 0E9h,045h,003h,000h,000h ; jmp	0x89b <_tnq_cull4+0x89b>
 db 085h,0C0h ; test	eax, eax
 db 00Fh,084h,0F6h,002h,000h,000h ; je	0x854 <_tnq_cull4+0x854>
 db 085h,0FFh ; test	edi, edi
 db 089h,0C8h ; mov	eax, ecx
 db 00Fh,084h,033h,003h,000h,000h ; je	0x89b <_tnq_cull4+0x89b>
 db 083h,0C2h,004h ; add	edx, 0x4
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 08Bh,074h,024h,038h ; mov	esi, dword ptr [esp + 0x38]
 db 089h,07Ch,024h,00Ch ; mov	dword ptr [esp + 0xc], edi
 db 00Fh,0B7h,07Ah,0FCh ; movzx	edi, word ptr [edx - 0x4]
 db 089h,0F1h ; mov	ecx, esi
 db 089h,07Ch,024h,014h ; mov	dword ptr [esp + 0x14], edi
 db 089h,0F3h ; mov	ebx, esi
 db 00Fh,0AFh,0CFh ; imul	ecx, edi
 db 00Fh,0B7h,03Ah ; movzx	edi, word ptr [edx]
 db 089h,07Ch,024h,018h ; mov	dword ptr [esp + 0x18], edi
 db 00Fh,0AFh,0DFh ; imul	ebx, edi
 db 08Bh,07Ch,024h,020h ; mov	edi, dword ptr [esp + 0x20]
 db 00Fh,05Ah,00Ch,00Fh ; cvtps2pd	xmm1, qword ptr [edi + ecx]
 db 00Fh,0B7h,04Ah,0FEh ; movzx	ecx, word ptr [edx - 0x2]
 db 089h,04Ch,024h,010h ; mov	dword ptr [esp + 0x10], ecx
 db 089h,0F1h ; mov	ecx, esi
 db 00Fh,05Ah,014h,01Fh ; cvtps2pd	xmm2, qword ptr [edi + ebx]
 db 08Bh,074h,024h,010h ; mov	esi, dword ptr [esp + 0x10]
 db 00Fh,0AFh,0CEh ; imul	ecx, esi
 db 00Fh,05Ah,01Ch,00Fh ; cvtps2pd	xmm3, qword ptr [edi + ecx]
 db 089h,0F7h ; mov	edi, esi
 db 08Bh,074h,024h,018h ; mov	esi, dword ptr [esp + 0x18]
 db 066h,00Fh,05Ch,0D1h ; subpd	xmm2, xmm1
 db 0C1h,0E7h,010h ; shl	edi, 0x10
 db 003h,07Ch,024h,014h ; add	edi, dword ptr [esp + 0x14]
 db 089h,038h ; mov	dword ptr [eax], edi
 db 066h,089h,070h,004h ; mov	word ptr [eax + 0x4], si
 db 08Bh,074h,024h,014h ; mov	esi, dword ptr [esp + 0x14]
 db 08Bh,07Ch,024h,00Ch ; mov	edi, dword ptr [esp + 0xc]
 db 066h,00Fh,0C6h,0D2h,001h ; shufpd	xmm2, xmm2, 0x1
 db 066h,00Fh,05Ch,0D9h ; subpd	xmm3, xmm1
 db 066h,00Fh,059h,0D3h ; mulpd	xmm2, xmm3
 db 066h,00Fh,028h,0CAh ; movapd	xmm1, xmm2
 db 066h,00Fh,015h,0CAh ; unpckhpd	xmm1, xmm2
 db 066h,00Fh,05Ch,0D1h ; subpd	xmm2, xmm1
 db 066h,00Fh,057h,0C9h ; xorpd	xmm1, xmm1
 db 066h,00Fh,057h,0D0h ; xorpd	xmm2, xmm0
 db 0F2h,00Fh,0C2h,0CAh,002h ; cmplesd	xmm1, xmm2
 db 066h,00Fh,07Eh,0C9h ; movd	ecx, xmm1
 db 089h,0CBh ; mov	ebx, ecx
 db 0F7h,0D3h ; not	ebx
 db 083h,0E3h,001h ; and	ebx, 0x1
 db 0F6h,0C1h,001h ; test	cl, 0x1
 db 08Bh,04Ch,024h,024h ; mov	ecx, dword ptr [esp + 0x24]
 db 08Dh,01Ch,05Bh ; lea	ebx, [ebx + 2*ebx]
 db 00Fh,045h,04Ch,024h,02Ch ; cmovne	ecx, dword ptr [esp + 0x2c]
 db 003h,054h,024h,028h ; add	edx, dword ptr [esp + 0x28]
 db 08Dh,004h,058h ; lea	eax, [eax + 2*ebx]
 db 0C6h,004h,031h,001h ; mov	byte ptr [ecx + esi], 0x1
 db 08Bh,074h,024h,010h ; mov	esi, dword ptr [esp + 0x10]
 db 04Fh ; dec	edi
 db 0C6h,004h,031h,001h ; mov	byte ptr [ecx + esi], 0x1
 db 08Bh,074h,024h,018h ; mov	esi, dword ptr [esp + 0x18]
 db 0C6h,004h,031h,001h ; mov	byte ptr [ecx + esi], 0x1
 db 00Fh,085h,03Dh,0FFh,0FFh,0FFh ; jne	0x56f <_tnq_cull4+0x56f>
 db 0E9h,064h,002h,000h,000h ; jmp	0x89b <_tnq_cull4+0x89b>
 db 085h,0FFh ; test	edi, edi
 db 089h,0C8h ; mov	eax, ecx
 db 00Fh,084h,05Ah,002h,000h,000h ; je	0x89b <_tnq_cull4+0x89b>
 db 083h,0C2h,004h ; add	edx, 0x4
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 00Fh,0B7h,04Ah,0FEh ; movzx	ecx, word ptr [edx - 0x2]
 db 089h,07Ch,024h,00Ch ; mov	dword ptr [esp + 0xc], edi
 db 00Fh,0B7h,03Ah ; movzx	edi, word ptr [edx]
 db 089h,054h,024h,014h ; mov	dword ptr [esp + 0x14], edx
 db 00Fh,0B7h,072h,0FCh ; movzx	esi, word ptr [edx - 0x4]
 db 08Bh,054h,024h,018h ; mov	edx, dword ptr [esp + 0x18]
 db 089h,0CBh ; mov	ebx, ecx
 db 089h,04Ch,024h,020h ; mov	dword ptr [esp + 0x20], ecx
 db 00Fh,0B6h,00Ch,00Ah ; movzx	ecx, byte ptr [edx + ecx]
 db 089h,07Ch,024h,010h ; mov	dword ptr [esp + 0x10], edi
 db 0C1h,0E3h,010h ; shl	ebx, 0x10
 db 022h,00Ch,032h ; and	cl, byte ptr [edx + esi]
 db 009h,0F3h ; or	ebx, esi
 db 084h,00Ch,03Ah ; test	byte ptr [edx + edi], cl
 db 08Dh,048h,006h ; lea	ecx, [eax + 0x6]
 db 089h,018h ; mov	dword ptr [eax], ebx
 db 066h,089h,078h,004h ; mov	word ptr [eax + 0x4], di
 db 08Bh,054h,024h,014h ; mov	edx, dword ptr [esp + 0x14]
 db 08Bh,05Ch,024h,028h ; mov	ebx, dword ptr [esp + 0x28]
 db 08Bh,07Ch,024h,00Ch ; mov	edi, dword ptr [esp + 0xc]
 db 00Fh,044h,0C1h ; cmove	eax, ecx
 db 08Bh,04Ch,024h,02Ch ; mov	ecx, dword ptr [esp + 0x2c]
 db 00Fh,044h,04Ch,024h,024h ; cmove	ecx, dword ptr [esp + 0x24]
 db 001h,0DAh ; add	edx, ebx
 db 0C6h,004h,031h,001h ; mov	byte ptr [ecx + esi], 0x1
 db 08Bh,074h,024h,020h ; mov	esi, dword ptr [esp + 0x20]
 db 04Fh ; dec	edi
 db 0C6h,004h,031h,001h ; mov	byte ptr [ecx + esi], 0x1
 db 08Bh,074h,024h,010h ; mov	esi, dword ptr [esp + 0x10]
 db 0C6h,004h,031h,001h ; mov	byte ptr [ecx + esi], 0x1
 db 075h,096h ; jne	0x648 <_tnq_cull4+0x648>
 db 0E9h,0E4h,001h,000h,000h ; jmp	0x89b <_tnq_cull4+0x89b>
 db 085h,0FFh ; test	edi, edi
 db 089h,0C8h ; mov	eax, ecx
 db 00Fh,084h,0DAh,001h,000h,000h ; je	0x89b <_tnq_cull4+0x89b>
 db 083h,0C2h,004h ; add	edx, 0x4
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 00Fh,0B7h,04Ah,0FEh ; movzx	ecx, word ptr [edx - 0x2]
 db 089h,07Ch,024h,00Ch ; mov	dword ptr [esp + 0xc], edi
 db 00Fh,0B7h,03Ah ; movzx	edi, word ptr [edx]
 db 089h,054h,024h,014h ; mov	dword ptr [esp + 0x14], edx
 db 00Fh,0B7h,072h,0FCh ; movzx	esi, word ptr [edx - 0x4]
 db 08Bh,054h,024h,018h ; mov	edx, dword ptr [esp + 0x18]
 db 089h,0CBh ; mov	ebx, ecx
 db 089h,04Ch,024h,020h ; mov	dword ptr [esp + 0x20], ecx
 db 00Fh,0B6h,00Ch,00Ah ; movzx	ecx, byte ptr [edx + ecx]
 db 089h,07Ch,024h,010h ; mov	dword ptr [esp + 0x10], edi
 db 0C1h,0E3h,010h ; shl	ebx, 0x10
 db 022h,00Ch,032h ; and	cl, byte ptr [edx + esi]
 db 009h,0F3h ; or	ebx, esi
 db 084h,00Ch,03Ah ; test	byte ptr [edx + edi], cl
 db 08Dh,048h,006h ; lea	ecx, [eax + 0x6]
 db 089h,018h ; mov	dword ptr [eax], ebx
 db 066h,089h,078h,004h ; mov	word ptr [eax + 0x4], di
 db 08Bh,054h,024h,014h ; mov	edx, dword ptr [esp + 0x14]
 db 08Bh,05Ch,024h,028h ; mov	ebx, dword ptr [esp + 0x28]
 db 08Bh,07Ch,024h,00Ch ; mov	edi, dword ptr [esp + 0xc]
 db 00Fh,044h,0C1h ; cmove	eax, ecx
 db 08Bh,04Ch,024h,02Ch ; mov	ecx, dword ptr [esp + 0x2c]
 db 00Fh,044h,04Ch,024h,024h ; cmove	ecx, dword ptr [esp + 0x24]
 db 001h,0DAh ; add	edx, ebx
 db 0C6h,004h,031h,001h ; mov	byte ptr [ecx + esi], 0x1
 db 08Bh,074h,024h,020h ; mov	esi, dword ptr [esp + 0x20]
 db 04Fh ; dec	edi
 db 0C6h,004h,031h,001h ; mov	byte ptr [ecx + esi], 0x1
 db 08Bh,074h,024h,010h ; mov	esi, dword ptr [esp + 0x10]
 db 0C6h,004h,031h,001h ; mov	byte ptr [ecx + esi], 0x1
 db 075h,096h ; jne	0x6c8 <_tnq_cull4+0x6c8>
 db 0E9h,064h,001h,000h,000h ; jmp	0x89b <_tnq_cull4+0x89b>
 db 085h,0FFh ; test	edi, edi
 db 089h,0C8h ; mov	eax, ecx
 db 00Fh,084h,05Ah,001h,000h,000h ; je	0x89b <_tnq_cull4+0x89b>
 db 083h,0C2h,004h ; add	edx, 0x4
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 00Fh,0B7h,04Ah,0FEh ; movzx	ecx, word ptr [edx - 0x2]
 db 089h,07Ch,024h,00Ch ; mov	dword ptr [esp + 0xc], edi
 db 00Fh,0B7h,03Ah ; movzx	edi, word ptr [edx]
 db 089h,054h,024h,014h ; mov	dword ptr [esp + 0x14], edx
 db 00Fh,0B7h,072h,0FCh ; movzx	esi, word ptr [edx - 0x4]
 db 08Bh,054h,024h,018h ; mov	edx, dword ptr [esp + 0x18]
 db 089h,0CBh ; mov	ebx, ecx
 db 089h,04Ch,024h,020h ; mov	dword ptr [esp + 0x20], ecx
 db 00Fh,0B6h,00Ch,00Ah ; movzx	ecx, byte ptr [edx + ecx]
 db 089h,07Ch,024h,010h ; mov	dword ptr [esp + 0x10], edi
 db 0C1h,0E3h,010h ; shl	ebx, 0x10
 db 022h,00Ch,032h ; and	cl, byte ptr [edx + esi]
 db 009h,0F3h ; or	ebx, esi
 db 084h,00Ch,03Ah ; test	byte ptr [edx + edi], cl
 db 08Dh,048h,006h ; lea	ecx, [eax + 0x6]
 db 089h,018h ; mov	dword ptr [eax], ebx
 db 066h,089h,078h,004h ; mov	word ptr [eax + 0x4], di
 db 08Bh,054h,024h,014h ; mov	edx, dword ptr [esp + 0x14]
 db 08Bh,05Ch,024h,028h ; mov	ebx, dword ptr [esp + 0x28]
 db 08Bh,07Ch,024h,00Ch ; mov	edi, dword ptr [esp + 0xc]
 db 00Fh,044h,0C1h ; cmove	eax, ecx
 db 08Bh,04Ch,024h,02Ch ; mov	ecx, dword ptr [esp + 0x2c]
 db 00Fh,044h,04Ch,024h,024h ; cmove	ecx, dword ptr [esp + 0x24]
 db 001h,0DAh ; add	edx, ebx
 db 0C6h,004h,031h,001h ; mov	byte ptr [ecx + esi], 0x1
 db 08Bh,074h,024h,020h ; mov	esi, dword ptr [esp + 0x20]
 db 04Fh ; dec	edi
 db 0C6h,004h,031h,001h ; mov	byte ptr [ecx + esi], 0x1
 db 08Bh,074h,024h,010h ; mov	esi, dword ptr [esp + 0x10]
 db 0C6h,004h,031h,001h ; mov	byte ptr [ecx + esi], 0x1
 db 075h,096h ; jne	0x748 <_tnq_cull4+0x748>
 db 0E9h,0E4h,000h,000h,000h ; jmp	0x89b <_tnq_cull4+0x89b>
 db 085h,0FFh ; test	edi, edi
 db 089h,0C8h ; mov	eax, ecx
 db 00Fh,084h,0DAh,000h,000h,000h ; je	0x89b <_tnq_cull4+0x89b>
 db 083h,0C2h,004h ; add	edx, 0x4
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 00Fh,0B7h,04Ah,0FEh ; movzx	ecx, word ptr [edx - 0x2]
 db 089h,07Ch,024h,00Ch ; mov	dword ptr [esp + 0xc], edi
 db 00Fh,0B7h,07Ah,0FCh ; movzx	edi, word ptr [edx - 0x4]
 db 00Fh,0B7h,032h ; movzx	esi, word ptr [edx]
 db 003h,054h,024h,028h ; add	edx, dword ptr [esp + 0x28]
 db 089h,0CBh ; mov	ebx, ecx
 db 0C1h,0E3h,010h ; shl	ebx, 0x10
 db 009h,0FBh ; or	ebx, edi
 db 089h,018h ; mov	dword ptr [eax], ebx
 db 08Bh,05Ch,024h,024h ; mov	ebx, dword ptr [esp + 0x24]
 db 066h,089h,070h,004h ; mov	word ptr [eax + 0x4], si
 db 083h,0C0h,006h ; add	eax, 0x6
 db 0C6h,004h,03Bh,001h ; mov	byte ptr [ebx + edi], 0x1
 db 08Bh,07Ch,024h,00Ch ; mov	edi, dword ptr [esp + 0xc]
 db 0C6h,004h,00Bh,001h ; mov	byte ptr [ebx + ecx], 0x1
 db 0C6h,004h,033h,001h ; mov	byte ptr [ebx + esi], 0x1
 db 04Fh ; dec	edi
 db 075h,0C6h ; jne	0x7c8 <_tnq_cull4+0x7c8>
 db 0E9h,094h,000h,000h,000h ; jmp	0x89b <_tnq_cull4+0x89b>
 db 085h,0FFh ; test	edi, edi
 db 089h,0C8h ; mov	eax, ecx
 db 00Fh,084h,08Ah,000h,000h,000h ; je	0x89b <_tnq_cull4+0x89b>
 db 083h,0C2h,004h ; add	edx, 0x4
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 00Fh,0B7h,04Ah,0FEh ; movzx	ecx, word ptr [edx - 0x2]
 db 089h,07Ch,024h,00Ch ; mov	dword ptr [esp + 0xc], edi
 db 00Fh,0B7h,07Ah,0FCh ; movzx	edi, word ptr [edx - 0x4]
 db 00Fh,0B7h,032h ; movzx	esi, word ptr [edx]
 db 003h,054h,024h,028h ; add	edx, dword ptr [esp + 0x28]
 db 089h,0CBh ; mov	ebx, ecx
 db 0C1h,0E3h,010h ; shl	ebx, 0x10
 db 009h,0FBh ; or	ebx, edi
 db 089h,018h ; mov	dword ptr [eax], ebx
 db 08Bh,05Ch,024h,024h ; mov	ebx, dword ptr [esp + 0x24]
 db 066h,089h,070h,004h ; mov	word ptr [eax + 0x4], si
 db 083h,0C0h,006h ; add	eax, 0x6
 db 0C6h,004h,03Bh,001h ; mov	byte ptr [ebx + edi], 0x1
 db 08Bh,07Ch,024h,00Ch ; mov	edi, dword ptr [esp + 0xc]
 db 0C6h,004h,00Bh,001h ; mov	byte ptr [ebx + ecx], 0x1
 db 0C6h,004h,033h,001h ; mov	byte ptr [ebx + esi], 0x1
 db 04Fh ; dec	edi
 db 075h,0C6h ; jne	0x818 <_tnq_cull4+0x818>
 db 0EBh,047h ; jmp	0x89b <_tnq_cull4+0x89b>
 db 085h,0FFh ; test	edi, edi
 db 089h,0C8h ; mov	eax, ecx
 db 074h,041h ; je	0x89b <_tnq_cull4+0x89b>
 db 083h,0C2h,004h ; add	edx, 0x4
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 00Fh,0B7h,04Ah,0FEh ; movzx	ecx, word ptr [edx - 0x2]
 db 089h,07Ch,024h,00Ch ; mov	dword ptr [esp + 0xc], edi
 db 00Fh,0B7h,07Ah,0FCh ; movzx	edi, word ptr [edx - 0x4]
 db 00Fh,0B7h,032h ; movzx	esi, word ptr [edx]
 db 003h,054h,024h,028h ; add	edx, dword ptr [esp + 0x28]
 db 089h,0CBh ; mov	ebx, ecx
 db 0C1h,0E3h,010h ; shl	ebx, 0x10
 db 009h,0FBh ; or	ebx, edi
 db 089h,018h ; mov	dword ptr [eax], ebx
 db 08Bh,05Ch,024h,024h ; mov	ebx, dword ptr [esp + 0x24]
 db 066h,089h,070h,004h ; mov	word ptr [eax + 0x4], si
 db 083h,0C0h,006h ; add	eax, 0x6
 db 0C6h,004h,03Bh,001h ; mov	byte ptr [ebx + edi], 0x1
 db 08Bh,07Ch,024h,00Ch ; mov	edi, dword ptr [esp + 0xc]
 db 0C6h,004h,00Bh,001h ; mov	byte ptr [ebx + ecx], 0x1
 db 0C6h,004h,033h,001h ; mov	byte ptr [ebx + esi], 0x1
 db 04Fh ; dec	edi
 db 075h,0C6h ; jne	0x861 <_tnq_cull4+0x861>
 db 02Bh,044h,024h,01Ch ; sub	eax, dword ptr [esp + 0x1c]
 db 0B9h,0ABh,0AAh,0AAh,0AAh ; mov	ecx, 0xaaaaaaab
 db 0D1h,0F8h ; sar	eax
 db 0F7h,0E1h ; mul	ecx
 db 0D1h,0EAh ; shr	edx
 db 08Bh,045h,008h ; mov	eax, dword ptr [ebp + 0x8]
 db 089h,090h,030h,029h,000h,000h ; mov	dword ptr [eax + 0x2930], edx
 db 08Dh,065h,0F4h ; lea	esp, [ebp - 0xc]
 db 05Eh ; pop	esi
 db 05Fh ; pop	edi
 db 05Bh ; pop	ebx
 db 05Dh ; pop	ebp
 db 0C3h ; ret
_tnq_cull4 endp
 db 0CCh,0CCh,0CCh,0CCh,0CCh
public _tnq_attr3
_tnq_attr3 proc near
 db 055h ; push	ebp
 db 089h,0E5h ; mov	ebp, esp
 db 053h ; push	ebx
 db 057h ; push	edi
 db 056h ; push	esi
 db 083h,0E4h,0FCh ; and	esp, -0x4
 db 08Dh,064h,024h,0C4h ; lea	esp, [esp - 0x3c]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 08Bh,08Ah,0E8h,028h,000h,000h ; mov	ecx, dword ptr [edx + 0x28e8]
 db 08Bh,0B2h,0BCh,028h,000h,000h ; mov	esi, dword ptr [edx + 0x28bc]
 db 08Bh,082h,048h,029h,000h,000h ; mov	eax, dword ptr [edx + 0x2948]
 db 08Bh,0BAh,040h,029h,000h,000h ; mov	edi, dword ptr [edx + 0x2940]
 db 08Bh,09Ah,044h,029h,000h,000h ; mov	ebx, dword ptr [edx + 0x2944]
 db 089h,04Ch,024h,024h ; mov	dword ptr [esp + 0x24], ecx
 db 083h,0F9h,001h ; cmp	ecx, 0x1
 db 08Bh,08Ah,0C0h,028h,000h,000h ; mov	ecx, dword ptr [edx + 0x28c0]
 db 089h,034h,024h ; mov	dword ptr [esp], esi
 db 08Bh,0B2h,0C4h,028h,000h,000h ; mov	esi, dword ptr [edx + 0x28c4]
 db 089h,044h,024h,004h ; mov	dword ptr [esp + 0x4], eax
 db 089h,04Ch,024h,00Ch ; mov	dword ptr [esp + 0xc], ecx
 db 08Bh,08Ah,0D0h,028h,000h,000h ; mov	ecx, dword ptr [edx + 0x28d0]
 db 089h,074h,024h,008h ; mov	dword ptr [esp + 0x8], esi
 db 08Bh,0B2h,0DCh,028h,000h,000h ; mov	esi, dword ptr [edx + 0x28dc]
 db 089h,04Ch,024h,02Ch ; mov	dword ptr [esp + 0x2c], ecx
 db 08Bh,08Ah,0D8h,028h,000h,000h ; mov	ecx, dword ptr [edx + 0x28d8]
 db 089h,074h,024h,020h ; mov	dword ptr [esp + 0x20], esi
 db 08Bh,0B2h,0D4h,028h,000h,000h ; mov	esi, dword ptr [edx + 0x28d4]
 db 089h,04Ch,024h,014h ; mov	dword ptr [esp + 0x14], ecx
 db 08Bh,08Ah,0E0h,028h,000h,000h ; mov	ecx, dword ptr [edx + 0x28e0]
 db 089h,074h,024h,018h ; mov	dword ptr [esp + 0x18], esi
 db 08Bh,0B2h,0F4h,028h,000h,000h ; mov	esi, dword ptr [edx + 0x28f4]
 db 089h,04Ch,024h,010h ; mov	dword ptr [esp + 0x10], ecx
 db 08Bh,08Ah,0F0h,028h,000h,000h ; mov	ecx, dword ptr [edx + 0x28f0]
 db 00Fh,085h,092h,000h,000h,000h ; jne	0x126 <_tnq_attr3+0x126>
 db 083h,0F9h,0FFh ; cmp	ecx, -0x1
 db 00Fh,084h,089h,000h,000h,000h ; je	0x126 <_tnq_attr3+0x126>
 db 08Bh,045h,008h ; mov	eax, dword ptr [ebp + 0x8]
 db 083h,0B8h,000h,029h,000h,000h,000h ; cmp	dword ptr [eax + 0x2900], 0x0
 db 00Fh,084h,0BCh,000h,000h,000h ; je	0x169 <_tnq_attr3+0x169>
 db 083h,0B8h,010h,029h,000h,000h,006h ; cmp	dword ptr [eax + 0x2910], 0x6
 db 00Fh,094h,0C0h ; sete	al
 db 031h,0D2h ; xor	edx, edx
 db 084h,0C0h ; test	al, al
 db 00Fh,084h,0A8h,000h,000h,000h ; je	0x169 <_tnq_attr3+0x169>
 db 083h,07Ch,024h,020h,002h ; cmp	dword ptr [esp + 0x20], 0x2
 db 00Fh,083h,09Dh,000h,000h,000h ; jae	0x169 <_tnq_attr3+0x169>
 db 089h,054h,024h,01Ch ; mov	dword ptr [esp + 0x1c], edx
 db 089h,0F2h ; mov	edx, esi
 db 08Bh,074h,024h,02Ch ; mov	esi, dword ptr [esp + 0x2c]
 db 08Bh,045h,008h ; mov	eax, dword ptr [ebp + 0x8]
 db 083h,0FEh,002h ; cmp	esi, 0x2
 db 066h,00Fh,06Fh,080h,030h,009h,000h,000h ; movdqa	xmm0, xmmword ptr [eax + 0x930]
 db 00Fh,084h,0EEh,002h,000h,000h ; je	0x3d8 <_tnq_attr3+0x3d8>
 db 083h,0FEh,001h ; cmp	esi, 0x1
 db 00Fh,085h,06Ah,003h,000h,000h ; jne	0x45d <_tnq_attr3+0x45d>
 db 083h,07Ch,024h,020h,000h ; cmp	dword ptr [esp + 0x20], 0x0
 db 00Fh,084h,0DDh,003h,000h,000h ; je	0x4db <_tnq_attr3+0x4db>
 db 080h,07Ch,024h,01Ch,000h ; cmp	byte ptr [esp + 0x1c], 0x0
 db 00Fh,084h,027h,005h,000h,000h ; je	0x630 <_tnq_attr3+0x630>
 db 083h,07Ch,024h,004h,000h ; cmp	dword ptr [esp + 0x4], 0x0
 db 00Fh,084h,049h,007h,000h,000h ; je	0x85d <_tnq_attr3+0x85d>
 db 083h,03Ch,024h,000h ; cmp	dword ptr [esp], 0x0
 db 00Fh,084h,092h,00Ah,000h,000h ; je	0xbb0 <_tnq_attr3+0xbb0>
 db 083h,0C3h,020h ; add	ebx, 0x20
 db 0E9h,06Fh,002h,000h,000h ; jmp	0x395 <_tnq_attr3+0x395>
 db 083h,07Ch,024h,024h,002h ; cmp	dword ptr [esp + 0x24], 0x2
 db 075h,03Ch ; jne	0x169 <_tnq_attr3+0x169>
 db 083h,0F9h,0FFh ; cmp	ecx, -0x1
 db 074h,037h ; je	0x169 <_tnq_attr3+0x169>
 db 083h,0FEh,0FFh ; cmp	esi, -0x1
 db 074h,032h ; je	0x169 <_tnq_attr3+0x169>
 db 08Bh,045h,008h ; mov	eax, dword ptr [ebp + 0x8]
 db 083h,0B8h,000h,029h,000h,000h,000h ; cmp	dword ptr [eax + 0x2900], 0x0
 db 074h,026h ; je	0x169 <_tnq_attr3+0x169>
 db 083h,0B8h,004h,029h,000h,000h,000h ; cmp	dword ptr [eax + 0x2904], 0x0
 db 074h,01Dh ; je	0x169 <_tnq_attr3+0x169>
 db 083h,0B8h,010h,029h,000h,000h,006h ; cmp	dword ptr [eax + 0x2910], 0x6
 db 075h,014h ; jne	0x169 <_tnq_attr3+0x169>
 db 083h,0B8h,014h,029h,000h,000h,008h ; cmp	dword ptr [eax + 0x2914], 0x8
 db 00Fh,094h,0C0h ; sete	al
 db 089h,0C2h ; mov	edx, eax
 db 084h,0C0h ; test	al, al
 db 00Fh,085h,058h,0FFh,0FFh,0FFh ; jne	0xc1 <_tnq_attr3+0xc1>
 db 083h,07Ch,024h,004h,000h ; cmp	dword ptr [esp + 0x4], 0x0
 db 00Fh,084h,00Bh,001h,000h,000h ; je	0x27f <_tnq_attr3+0x27f>
 db 083h,03Ch,024h,000h ; cmp	dword ptr [esp], 0x0
 db 00Fh,084h,032h,00Ah,000h,000h ; je	0xbb0 <_tnq_attr3+0xbb0>
 db 08Bh,045h,008h ; mov	eax, dword ptr [ebp + 0x8]
 db 031h,0C9h ; xor	ecx, ecx
 db 005h,010h,029h,000h,000h ; add	eax, 0x2910
 db 089h,044h,024h,038h ; mov	dword ptr [esp + 0x38], eax
 db 0EBh,016h ; jmp	0x1a4 <_tnq_attr3+0x1a4>
 db 08Bh,04Ch,024h,030h ; mov	ecx, dword ptr [esp + 0x30]
 db 003h,07Ch,024h,00Ch ; add	edi, dword ptr [esp + 0xc]
 db 003h,05Ch,024h,008h ; add	ebx, dword ptr [esp + 0x8]
 db 041h ; inc	ecx
 db 03Bh,00Ch,024h ; cmp	ecx, dword ptr [esp]
 db 00Fh,084h,00Ch,00Ah,000h,000h ; je	0xbb0 <_tnq_attr3+0xbb0>
 db 08Bh,044h,024h,004h ; mov	eax, dword ptr [esp + 0x4]
 db 089h,04Ch,024h,030h ; mov	dword ptr [esp + 0x30], ecx
 db 080h,03Ch,008h,000h ; cmp	byte ptr [eax + ecx], 0x0
 db 074h,0DCh ; je	0x18e <_tnq_attr3+0x18e>
 db 08Bh,054h,024h,02Ch ; mov	edx, dword ptr [esp + 0x2c]
 db 08Bh,044h,024h,018h ; mov	eax, dword ptr [esp + 0x18]
 db 08Bh,04Ch,024h,020h ; mov	ecx, dword ptr [esp + 0x20]
 db 083h,0FAh,002h ; cmp	edx, 0x2
 db 074h,00Ch ; je	0x1cf <_tnq_attr3+0x1cf>
 db 083h,0FAh,001h ; cmp	edx, 0x1
 db 075h,00Ah ; jne	0x1d2 <_tnq_attr3+0x1d2>
 db 08Bh,044h,024h,014h ; mov	eax, dword ptr [esp + 0x14]
 db 08Bh,004h,007h ; mov	eax, dword ptr [edi + eax]
 db 089h,043h,010h ; mov	dword ptr [ebx + 0x10], eax
 db 083h,0F9h,001h ; cmp	ecx, 0x1
 db 08Bh,044h,024h,010h ; mov	eax, dword ptr [esp + 0x10]
 db 074h,02Bh ; je	0x206 <_tnq_attr3+0x206>
 db 083h,0F9h,003h ; cmp	ecx, 0x3
 db 074h,01Ah ; je	0x1fa <_tnq_attr3+0x1fa>
 db 083h,0F9h,002h ; cmp	ecx, 0x2
 db 075h,024h ; jne	0x209 <_tnq_attr3+0x209>
 db 08Bh,045h,008h ; mov	eax, dword ptr [ebp + 0x8]
 db 0B9h,000h,000h,000h,0FFh ; mov	ecx, 0xff000000
 db 08Bh,080h,0E4h,028h,000h,000h ; mov	eax, dword ptr [eax + 0x28e4]
 db 08Bh,004h,007h ; mov	eax, dword ptr [edi + eax]
 db 009h,0C8h ; or	eax, ecx
 db 0EBh,00Ch ; jmp	0x206 <_tnq_attr3+0x206>
 db 08Bh,045h,008h ; mov	eax, dword ptr [ebp + 0x8]
 db 08Bh,080h,0E4h,028h,000h,000h ; mov	eax, dword ptr [eax + 0x28e4]
 db 08Bh,004h,007h ; mov	eax, dword ptr [edi + eax]
 db 089h,043h,014h ; mov	dword ptr [ebx + 0x14], eax
 db 083h,07Ch,024h,024h,000h ; cmp	dword ptr [esp + 0x24], 0x0
 db 00Fh,084h,07Ah,0FFh,0FFh,0FFh ; je	0x18e <_tnq_attr3+0x18e>
 db 08Bh,074h,024h,038h ; mov	esi, dword ptr [esp + 0x38]
 db 08Bh,054h,024h,024h ; mov	edx, dword ptr [esp + 0x24]
 db 089h,07Ch,024h,028h ; mov	dword ptr [esp + 0x28], edi
 db 089h,05Ch,024h,01Ch ; mov	dword ptr [esp + 0x1c], ebx
 db 0EBh,040h ; jmp	0x266 <_tnq_attr3+0x266>
 db 031h,0DBh ; xor	ebx, ebx
 db 089h,0D8h ; mov	eax, ebx
 db 089h,0CFh ; mov	edi, ecx
 db 089h,04Ch,024h,034h ; mov	dword ptr [esp + 0x34], ecx
 db 08Bh,04Ch,024h,01Ch ; mov	ecx, dword ptr [esp + 0x1c]
 db 0F7h,0D0h ; not	eax
 db 0F7h,0D7h ; not	edi
 db 025h,000h,000h,080h,07Fh ; and	eax, 0x7f800000
 db 00Fh,045h,0C3h ; cmovne	eax, ebx
 db 08Bh,01Eh ; mov	ebx, dword ptr [esi]
 db 081h,0E7h,000h,000h,080h,07Fh ; and	edi, 0x7f800000
 db 089h,004h,099h ; mov	dword ptr [ecx + 4*ebx], eax
 db 00Fh,045h,07Ch,024h,034h ; cmovne	edi, dword ptr [esp + 0x34]
 db 089h,0CBh ; mov	ebx, ecx
 db 08Bh,006h ; mov	eax, dword ptr [esi]
 db 083h,0C6h,004h ; add	esi, 0x4
 db 089h,07Ch,081h,004h ; mov	dword ptr [ecx + 4*eax + 0x4], edi
 db 04Ah ; dec	edx
 db 08Bh,07Ch,024h,028h ; mov	edi, dword ptr [esp + 0x28]
 db 00Fh,084h,028h,0FFh,0FFh,0FFh ; je	0x18e <_tnq_attr3+0x18e>
 db 08Bh,046h,0E0h ; mov	eax, dword ptr [esi - 0x20]
 db 031h,0C9h ; xor	ecx, ecx
 db 083h,0F8h,0FFh ; cmp	eax, -0x1
 db 074h,0B6h ; je	0x226 <_tnq_attr3+0x226>
 db 083h,07Eh,0F0h,000h ; cmp	dword ptr [esi - 0x10], 0x0
 db 08Bh,01Ch,007h ; mov	ebx, dword ptr [edi + eax]
 db 074h,0AFh ; je	0x228 <_tnq_attr3+0x228>
 db 08Bh,04Ch,007h,004h ; mov	ecx, dword ptr [edi + eax + 0x4]
 db 0EBh,0A9h ; jmp	0x228 <_tnq_attr3+0x228>
 db 083h,03Ch,024h,000h ; cmp	dword ptr [esp], 0x0
 db 00Fh,084h,027h,009h,000h,000h ; je	0xbb0 <_tnq_attr3+0xbb0>
 db 08Bh,045h,008h ; mov	eax, dword ptr [ebp + 0x8]
 db 005h,010h,029h,000h,000h ; add	eax, 0x2910
 db 089h,044h,024h,004h ; mov	dword ptr [esp + 0x4], eax
 db 031h,0C0h ; xor	eax, eax
 db 0EBh,01Ah ; jmp	0x2b3 <_tnq_attr3+0x2b3>
 db 08Bh,044h,024h,030h ; mov	eax, dword ptr [esp + 0x30]
 db 08Bh,07Ch,024h,028h ; mov	edi, dword ptr [esp + 0x28]
 db 003h,05Ch,024h,008h ; add	ebx, dword ptr [esp + 0x8]
 db 040h ; inc	eax
 db 003h,07Ch,024h,00Ch ; add	edi, dword ptr [esp + 0xc]
 db 03Bh,004h,024h ; cmp	eax, dword ptr [esp]
 db 00Fh,084h,0FDh,008h,000h,000h ; je	0xbb0 <_tnq_attr3+0xbb0>
 db 08Bh,054h,024h,02Ch ; mov	edx, dword ptr [esp + 0x2c]
 db 089h,044h,024h,030h ; mov	dword ptr [esp + 0x30], eax
 db 08Bh,044h,024h,018h ; mov	eax, dword ptr [esp + 0x18]
 db 08Bh,04Ch,024h,020h ; mov	ecx, dword ptr [esp + 0x20]
 db 083h,0FAh,002h ; cmp	edx, 0x2
 db 074h,00Ch ; je	0x2d4 <_tnq_attr3+0x2d4>
 db 083h,0FAh,001h ; cmp	edx, 0x1
 db 075h,00Ah ; jne	0x2d7 <_tnq_attr3+0x2d7>
 db 08Bh,044h,024h,014h ; mov	eax, dword ptr [esp + 0x14]
 db 08Bh,004h,007h ; mov	eax, dword ptr [edi + eax]
 db 089h,043h,010h ; mov	dword ptr [ebx + 0x10], eax
 db 083h,0F9h,001h ; cmp	ecx, 0x1
 db 08Bh,044h,024h,010h ; mov	eax, dword ptr [esp + 0x10]
 db 074h,02Bh ; je	0x30b <_tnq_attr3+0x30b>
 db 083h,0F9h,003h ; cmp	ecx, 0x3
 db 074h,01Ah ; je	0x2ff <_tnq_attr3+0x2ff>
 db 083h,0F9h,002h ; cmp	ecx, 0x2
 db 075h,024h ; jne	0x30e <_tnq_attr3+0x30e>
 db 08Bh,045h,008h ; mov	eax, dword ptr [ebp + 0x8]
 db 0B9h,000h,000h,000h,0FFh ; mov	ecx, 0xff000000
 db 08Bh,080h,0E4h,028h,000h,000h ; mov	eax, dword ptr [eax + 0x28e4]
 db 08Bh,004h,007h ; mov	eax, dword ptr [edi + eax]
 db 009h,0C8h ; or	eax, ecx
 db 0EBh,00Ch ; jmp	0x30b <_tnq_attr3+0x30b>
 db 08Bh,045h,008h ; mov	eax, dword ptr [ebp + 0x8]
 db 08Bh,080h,0E4h,028h,000h,000h ; mov	eax, dword ptr [eax + 0x28e4]
 db 08Bh,004h,007h ; mov	eax, dword ptr [edi + eax]
 db 089h,043h,014h ; mov	dword ptr [ebx + 0x14], eax
 db 083h,07Ch,024h,024h,000h ; cmp	dword ptr [esp + 0x24], 0x0
 db 089h,07Ch,024h,028h ; mov	dword ptr [esp + 0x28], edi
 db 074h,080h ; je	0x299 <_tnq_attr3+0x299>
 db 08Bh,074h,024h,004h ; mov	esi, dword ptr [esp + 0x4]
 db 08Bh,054h,024h,024h ; mov	edx, dword ptr [esp + 0x24]
 db 089h,05Ch,024h,01Ch ; mov	dword ptr [esp + 0x1c], ebx
 db 0EBh,03Ch ; jmp	0x363 <_tnq_attr3+0x363>
 db 031h,0DBh ; xor	ebx, ebx
 db 089h,0D8h ; mov	eax, ebx
 db 089h,0F9h ; mov	ecx, edi
 db 089h,07Ch,024h,034h ; mov	dword ptr [esp + 0x34], edi
 db 08Bh,07Ch,024h,01Ch ; mov	edi, dword ptr [esp + 0x1c]
 db 0F7h,0D0h ; not	eax
 db 0F7h,0D1h ; not	ecx
 db 025h,000h,000h,080h,07Fh ; and	eax, 0x7f800000
 db 00Fh,045h,0C3h ; cmovne	eax, ebx
 db 08Bh,01Eh ; mov	ebx, dword ptr [esi]
 db 081h,0E1h,000h,000h,080h,07Fh ; and	ecx, 0x7f800000
 db 089h,004h,09Fh ; mov	dword ptr [edi + 4*ebx], eax
 db 00Fh,045h,04Ch,024h,034h ; cmovne	ecx, dword ptr [esp + 0x34]
 db 089h,0FBh ; mov	ebx, edi
 db 08Bh,006h ; mov	eax, dword ptr [esi]
 db 083h,0C6h,004h ; add	esi, 0x4
 db 04Ah ; dec	edx
 db 089h,04Ch,087h,004h ; mov	dword ptr [edi + 4*eax + 0x4], ecx
 db 00Fh,084h,036h,0FFh,0FFh,0FFh ; je	0x299 <_tnq_attr3+0x299>
 db 08Bh,046h,0E0h ; mov	eax, dword ptr [esi - 0x20]
 db 031h,0FFh ; xor	edi, edi
 db 083h,0F8h,0FFh ; cmp	eax, -0x1
 db 074h,0BAh ; je	0x327 <_tnq_attr3+0x327>
 db 08Bh,04Ch,024h,028h ; mov	ecx, dword ptr [esp + 0x28]
 db 083h,07Eh,0F0h,000h ; cmp	dword ptr [esi - 0x10], 0x0
 db 08Bh,01Ch,001h ; mov	ebx, dword ptr [ecx + eax]
 db 074h,0AFh ; je	0x329 <_tnq_attr3+0x329>
 db 08Bh,07Ch,001h,004h ; mov	edi, dword ptr [ecx + eax + 0x4]
 db 0EBh,0A9h ; jmp	0x329 <_tnq_attr3+0x329>
 db 003h,07Ch,024h,00Ch ; add	edi, dword ptr [esp + 0xc]
 db 003h,05Ch,024h,008h ; add	ebx, dword ptr [esp + 0x8]
 db 0FFh,044h,024h,004h ; inc	dword ptr [esp + 0x4]
 db 0FFh,00Ch,024h ; dec	dword ptr [esp]
 db 00Fh,084h,01Bh,008h,000h,000h ; je	0xbb0 <_tnq_attr3+0xbb0>
 db 08Bh,044h,024h,004h ; mov	eax, dword ptr [esp + 0x4]
 db 080h,038h,000h ; cmp	byte ptr [eax], 0x0
 db 074h,0E2h ; je	0x380 <_tnq_attr3+0x380>
 db 08Bh,044h,024h,014h ; mov	eax, dword ptr [esp + 0x14]
 db 08Bh,074h,024h,010h ; mov	esi, dword ptr [esp + 0x10]
 db 066h,00Fh,06Fh,0D0h ; movdqa	xmm2, xmm0
 db 08Bh,004h,007h ; mov	eax, dword ptr [edi + eax]
 db 089h,043h,0F0h ; mov	dword ptr [ebx - 0x10], eax
 db 089h,073h,0F4h ; mov	dword ptr [ebx - 0xc], esi
 db 0F2h,00Fh,010h,00Ch,00Fh ; movsd	xmm1, qword ptr [edi + ecx]
 db 00Fh,016h,00Ch,017h ; movhps	xmm1, qword ptr [edi + edx]
 db 066h,00Fh,0DBh,0D1h ; pand	xmm2, xmm1
 db 066h,00Fh,076h,0D0h ; pcmpeqd	xmm2, xmm0
 db 066h,00Fh,0DFh,0D1h ; pandn	xmm2, xmm1
 db 066h,00Fh,070h,0CAh,0EEh ; pshufd	xmm1, xmm2, 0xee
 db 066h,00Fh,0D6h,053h,0F8h ; movq	qword ptr [ebx - 0x8], xmm2
 db 066h,00Fh,0D6h,00Bh ; movq	qword ptr [ebx], xmm1
 db 0EBh,0A8h ; jmp	0x380 <_tnq_attr3+0x380>
 db 083h,07Ch,024h,020h,000h ; cmp	dword ptr [esp + 0x20], 0x0
 db 00Fh,084h,06Eh,001h,000h,000h ; je	0x551 <_tnq_attr3+0x551>
 db 080h,07Ch,024h,01Ch,000h ; cmp	byte ptr [esp + 0x1c], 0x0
 db 00Fh,084h,0A6h,002h,000h,000h ; je	0x694 <_tnq_attr3+0x694>
 db 083h,07Ch,024h,004h,000h ; cmp	dword ptr [esp + 0x4], 0x0
 db 00Fh,084h,004h,005h,000h,000h ; je	0x8fd <_tnq_attr3+0x8fd>
 db 083h,03Ch,024h,000h ; cmp	dword ptr [esp], 0x0
 db 00Fh,084h,0ADh,007h,000h,000h ; je	0xbb0 <_tnq_attr3+0xbb0>
 db 083h,0C3h,020h ; add	ebx, 0x20
 db 0EBh,015h ; jmp	0x41d <_tnq_attr3+0x41d>
 db 003h,07Ch,024h,00Ch ; add	edi, dword ptr [esp + 0xc]
 db 003h,05Ch,024h,008h ; add	ebx, dword ptr [esp + 0x8]
 db 0FFh,044h,024h,004h ; inc	dword ptr [esp + 0x4]
 db 0FFh,00Ch,024h ; dec	dword ptr [esp]
 db 00Fh,084h,093h,007h,000h,000h ; je	0xbb0 <_tnq_attr3+0xbb0>
 db 08Bh,044h,024h,004h ; mov	eax, dword ptr [esp + 0x4]
 db 080h,038h,000h ; cmp	byte ptr [eax], 0x0
 db 074h,0E2h ; je	0x408 <_tnq_attr3+0x408>
 db 08Bh,044h,024h,018h ; mov	eax, dword ptr [esp + 0x18]
 db 08Bh,074h,024h,010h ; mov	esi, dword ptr [esp + 0x10]
 db 066h,00Fh,06Fh,0D0h ; movdqa	xmm2, xmm0
 db 089h,043h,0F0h ; mov	dword ptr [ebx - 0x10], eax
 db 089h,073h,0F4h ; mov	dword ptr [ebx - 0xc], esi
 db 0F2h,00Fh,010h,00Ch,00Fh ; movsd	xmm1, qword ptr [edi + ecx]
 db 00Fh,016h,00Ch,017h ; movhps	xmm1, qword ptr [edi + edx]
 db 066h,00Fh,0DBh,0D1h ; pand	xmm2, xmm1
 db 066h,00Fh,076h,0D0h ; pcmpeqd	xmm2, xmm0
 db 066h,00Fh,0DFh,0D1h ; pandn	xmm2, xmm1
 db 066h,00Fh,070h,0CAh,0EEh ; pshufd	xmm1, xmm2, 0xee
 db 066h,00Fh,0D6h,053h,0F8h ; movq	qword ptr [ebx - 0x8], xmm2
 db 066h,00Fh,0D6h,00Bh ; movq	qword ptr [ebx], xmm1
 db 0EBh,0ABh ; jmp	0x408 <_tnq_attr3+0x408>
 db 083h,07Ch,024h,020h,000h ; cmp	dword ptr [esp + 0x20], 0x0
 db 00Fh,084h,05Ch,001h,000h,000h ; je	0x5c4 <_tnq_attr3+0x5c4>
 db 080h,07Ch,024h,01Ch,000h ; cmp	byte ptr [esp + 0x1c], 0x0
 db 00Fh,084h,083h,002h,000h,000h ; je	0x6f6 <_tnq_attr3+0x6f6>
 db 083h,07Ch,024h,004h,000h ; cmp	dword ptr [esp + 0x4], 0x0
 db 00Fh,084h,01Ah,005h,000h,000h ; je	0x998 <_tnq_attr3+0x998>
 db 083h,03Ch,024h,000h ; cmp	dword ptr [esp], 0x0
 db 00Fh,084h,028h,007h,000h,000h ; je	0xbb0 <_tnq_attr3+0xbb0>
 db 083h,0C3h,020h ; add	ebx, 0x20
 db 0EBh,015h ; jmp	0x4a2 <_tnq_attr3+0x4a2>
 db 003h,07Ch,024h,00Ch ; add	edi, dword ptr [esp + 0xc]
 db 003h,05Ch,024h,008h ; add	ebx, dword ptr [esp + 0x8]
 db 0FFh,044h,024h,004h ; inc	dword ptr [esp + 0x4]
 db 0FFh,00Ch,024h ; dec	dword ptr [esp]
 db 00Fh,084h,00Eh,007h,000h,000h ; je	0xbb0 <_tnq_attr3+0xbb0>
 db 08Bh,044h,024h,004h ; mov	eax, dword ptr [esp + 0x4]
 db 080h,038h,000h ; cmp	byte ptr [eax], 0x0
 db 074h,0E2h ; je	0x48d <_tnq_attr3+0x48d>
 db 08Bh,044h,024h,010h ; mov	eax, dword ptr [esp + 0x10]
 db 066h,00Fh,06Fh,0D0h ; movdqa	xmm2, xmm0
 db 089h,043h,0F4h ; mov	dword ptr [ebx - 0xc], eax
 db 0F2h,00Fh,010h,00Ch,00Fh ; movsd	xmm1, qword ptr [edi + ecx]
 db 00Fh,016h,00Ch,017h ; movhps	xmm1, qword ptr [edi + edx]
 db 066h,00Fh,0DBh,0D1h ; pand	xmm2, xmm1
 db 066h,00Fh,076h,0D0h ; pcmpeqd	xmm2, xmm0
 db 066h,00Fh,0DFh,0D1h ; pandn	xmm2, xmm1
 db 066h,00Fh,070h,0CAh,0EEh ; pshufd	xmm1, xmm2, 0xee
 db 066h,00Fh,0D6h,053h,0F8h ; movq	qword ptr [ebx - 0x8], xmm2
 db 066h,00Fh,0D6h,00Bh ; movq	qword ptr [ebx], xmm1
 db 0EBh,0B2h ; jmp	0x48d <_tnq_attr3+0x48d>
 db 080h,07Ch,024h,01Ch,000h ; cmp	byte ptr [esp + 0x1c], 0x0
 db 00Fh,084h,06Bh,002h,000h,000h ; je	0x751 <_tnq_attr3+0x751>
 db 083h,07Ch,024h,004h,000h ; cmp	dword ptr [esp + 0x4], 0x0
 db 00Fh,084h,034h,005h,000h,000h ; je	0xa25 <_tnq_attr3+0xa25>
 db 083h,03Ch,024h,000h ; cmp	dword ptr [esp], 0x0
 db 00Fh,084h,0B5h,006h,000h,000h ; je	0xbb0 <_tnq_attr3+0xbb0>
 db 083h,0C3h,020h ; add	ebx, 0x20
 db 0EBh,015h ; jmp	0x515 <_tnq_attr3+0x515>
 db 003h,07Ch,024h,00Ch ; add	edi, dword ptr [esp + 0xc]
 db 003h,05Ch,024h,008h ; add	ebx, dword ptr [esp + 0x8]
 db 0FFh,044h,024h,004h ; inc	dword ptr [esp + 0x4]
 db 0FFh,00Ch,024h ; dec	dword ptr [esp]
 db 00Fh,084h,09Bh,006h,000h,000h ; je	0xbb0 <_tnq_attr3+0xbb0>
 db 08Bh,044h,024h,004h ; mov	eax, dword ptr [esp + 0x4]
 db 080h,038h,000h ; cmp	byte ptr [eax], 0x0
 db 074h,0E2h ; je	0x500 <_tnq_attr3+0x500>
 db 08Bh,044h,024h,014h ; mov	eax, dword ptr [esp + 0x14]
 db 066h,00Fh,06Fh,0D0h ; movdqa	xmm2, xmm0
 db 08Bh,004h,007h ; mov	eax, dword ptr [edi + eax]
 db 089h,043h,0F0h ; mov	dword ptr [ebx - 0x10], eax
 db 0F2h,00Fh,010h,00Ch,00Fh ; movsd	xmm1, qword ptr [edi + ecx]
 db 00Fh,016h,00Ch,017h ; movhps	xmm1, qword ptr [edi + edx]
 db 066h,00Fh,0DBh,0D1h ; pand	xmm2, xmm1
 db 066h,00Fh,076h,0D0h ; pcmpeqd	xmm2, xmm0
 db 066h,00Fh,0DFh,0D1h ; pandn	xmm2, xmm1
 db 066h,00Fh,070h,0CAh,0EEh ; pshufd	xmm1, xmm2, 0xee
 db 066h,00Fh,0D6h,053h,0F8h ; movq	qword ptr [ebx - 0x8], xmm2
 db 066h,00Fh,0D6h,00Bh ; movq	qword ptr [ebx], xmm1
 db 0EBh,0AFh ; jmp	0x500 <_tnq_attr3+0x500>
 db 080h,07Ch,024h,01Ch,000h ; cmp	byte ptr [esp + 0x1c], 0x0
 db 00Fh,084h,052h,002h,000h,000h ; je	0x7ae <_tnq_attr3+0x7ae>
 db 083h,07Ch,024h,004h,000h ; cmp	dword ptr [esp + 0x4], 0x0
 db 00Fh,084h,050h,005h,000h,000h ; je	0xab7 <_tnq_attr3+0xab7>
 db 083h,03Ch,024h,000h ; cmp	dword ptr [esp], 0x0
 db 00Fh,084h,03Fh,006h,000h,000h ; je	0xbb0 <_tnq_attr3+0xbb0>
 db 083h,0C3h,020h ; add	ebx, 0x20
 db 0EBh,015h ; jmp	0x58b <_tnq_attr3+0x58b>
 db 003h,07Ch,024h,00Ch ; add	edi, dword ptr [esp + 0xc]
 db 003h,05Ch,024h,008h ; add	ebx, dword ptr [esp + 0x8]
 db 0FFh,044h,024h,004h ; inc	dword ptr [esp + 0x4]
 db 0FFh,00Ch,024h ; dec	dword ptr [esp]
 db 00Fh,084h,025h,006h,000h,000h ; je	0xbb0 <_tnq_attr3+0xbb0>
 db 08Bh,044h,024h,004h ; mov	eax, dword ptr [esp + 0x4]
 db 080h,038h,000h ; cmp	byte ptr [eax], 0x0
 db 074h,0E2h ; je	0x576 <_tnq_attr3+0x576>
 db 08Bh,044h,024h,018h ; mov	eax, dword ptr [esp + 0x18]
 db 066h,00Fh,06Fh,0D0h ; movdqa	xmm2, xmm0
 db 089h,043h,0F0h ; mov	dword ptr [ebx - 0x10], eax
 db 0F2h,00Fh,010h,00Ch,00Fh ; movsd	xmm1, qword ptr [edi + ecx]
 db 00Fh,016h,00Ch,017h ; movhps	xmm1, qword ptr [edi + edx]
 db 066h,00Fh,0DBh,0D1h ; pand	xmm2, xmm1
 db 066h,00Fh,076h,0D0h ; pcmpeqd	xmm2, xmm0
 db 066h,00Fh,0DFh,0D1h ; pandn	xmm2, xmm1
 db 066h,00Fh,070h,0CAh,0EEh ; pshufd	xmm1, xmm2, 0xee
 db 066h,00Fh,0D6h,053h,0F8h ; movq	qword ptr [ebx - 0x8], xmm2
 db 066h,00Fh,0D6h,00Bh ; movq	qword ptr [ebx], xmm1
 db 0EBh,0B2h ; jmp	0x576 <_tnq_attr3+0x576>
 db 080h,07Ch,024h,01Ch,000h ; cmp	byte ptr [esp + 0x1c], 0x0
 db 00Fh,084h,03Ah,002h,000h,000h ; je	0x809 <_tnq_attr3+0x809>
 db 083h,07Ch,024h,004h,000h ; cmp	dword ptr [esp + 0x4], 0x0
 db 00Fh,084h,067h,005h,000h,000h ; je	0xb41 <_tnq_attr3+0xb41>
 db 083h,03Ch,024h,000h ; cmp	dword ptr [esp], 0x0
 db 00Fh,084h,0CCh,005h,000h,000h ; je	0xbb0 <_tnq_attr3+0xbb0>
 db 083h,0C3h,020h ; add	ebx, 0x20
 db 0EBh,015h ; jmp	0x5fe <_tnq_attr3+0x5fe>
 db 003h,07Ch,024h,00Ch ; add	edi, dword ptr [esp + 0xc]
 db 003h,05Ch,024h,008h ; add	ebx, dword ptr [esp + 0x8]
 db 0FFh,044h,024h,004h ; inc	dword ptr [esp + 0x4]
 db 0FFh,00Ch,024h ; dec	dword ptr [esp]
 db 00Fh,084h,0B2h,005h,000h,000h ; je	0xbb0 <_tnq_attr3+0xbb0>
 db 08Bh,044h,024h,004h ; mov	eax, dword ptr [esp + 0x4]
 db 080h,038h,000h ; cmp	byte ptr [eax], 0x0
 db 074h,0E2h ; je	0x5e9 <_tnq_attr3+0x5e9>
 db 0F2h,00Fh,010h,00Ch,00Fh ; movsd	xmm1, qword ptr [edi + ecx]
 db 066h,00Fh,06Fh,0D0h ; movdqa	xmm2, xmm0
 db 00Fh,016h,00Ch,017h ; movhps	xmm1, qword ptr [edi + edx]
 db 066h,00Fh,0DBh,0D1h ; pand	xmm2, xmm1
 db 066h,00Fh,076h,0D0h ; pcmpeqd	xmm2, xmm0
 db 066h,00Fh,0DFh,0D1h ; pandn	xmm2, xmm1
 db 066h,00Fh,070h,0CAh,0EEh ; pshufd	xmm1, xmm2, 0xee
 db 066h,00Fh,0D6h,053h,0F8h ; movq	qword ptr [ebx - 0x8], xmm2
 db 066h,00Fh,0D6h,00Bh ; movq	qword ptr [ebx], xmm1
 db 0EBh,0B9h ; jmp	0x5e9 <_tnq_attr3+0x5e9>
 db 083h,07Ch,024h,004h,000h ; cmp	dword ptr [esp + 0x4], 0x0
 db 00Fh,084h,079h,002h,000h,000h ; je	0x8b4 <_tnq_attr3+0x8b4>
 db 083h,03Ch,024h,000h ; cmp	dword ptr [esp], 0x0
 db 00Fh,084h,06Bh,005h,000h,000h ; je	0xbb0 <_tnq_attr3+0xbb0>
 db 083h,0C3h,018h ; add	ebx, 0x18
 db 0EBh,015h ; jmp	0x65f <_tnq_attr3+0x65f>
 db 003h,07Ch,024h,00Ch ; add	edi, dword ptr [esp + 0xc]
 db 003h,05Ch,024h,008h ; add	ebx, dword ptr [esp + 0x8]
 db 0FFh,044h,024h,004h ; inc	dword ptr [esp + 0x4]
 db 0FFh,00Ch,024h ; dec	dword ptr [esp]
 db 00Fh,084h,051h,005h,000h,000h ; je	0xbb0 <_tnq_attr3+0xbb0>
 db 08Bh,044h,024h,004h ; mov	eax, dword ptr [esp + 0x4]
 db 080h,038h,000h ; cmp	byte ptr [eax], 0x0
 db 074h,0E2h ; je	0x64a <_tnq_attr3+0x64a>
 db 08Bh,044h,024h,014h ; mov	eax, dword ptr [esp + 0x14]
 db 08Bh,054h,024h,010h ; mov	edx, dword ptr [esp + 0x10]
 db 08Bh,004h,007h ; mov	eax, dword ptr [edi + eax]
 db 089h,043h,0F8h ; mov	dword ptr [ebx - 0x8], eax
 db 089h,053h,0FCh ; mov	dword ptr [ebx - 0x4], edx
 db 0F3h,00Fh,07Eh,00Ch,00Fh ; movq	xmm1, qword ptr [edi + ecx]
 db 066h,00Fh,06Fh,0D1h ; movdqa	xmm2, xmm1
 db 066h,00Fh,0DBh,0D0h ; pand	xmm2, xmm0
 db 066h,00Fh,076h,0D0h ; pcmpeqd	xmm2, xmm0
 db 066h,00Fh,0DFh,0D1h ; pandn	xmm2, xmm1
 db 066h,00Fh,0D6h,013h ; movq	qword ptr [ebx], xmm2
 db 0EBh,0B6h ; jmp	0x64a <_tnq_attr3+0x64a>
 db 083h,07Ch,024h,004h,000h ; cmp	dword ptr [esp + 0x4], 0x0
 db 00Fh,084h,0B2h,002h,000h,000h ; je	0x951 <_tnq_attr3+0x951>
 db 083h,03Ch,024h,000h ; cmp	dword ptr [esp], 0x0
 db 00Fh,084h,007h,005h,000h,000h ; je	0xbb0 <_tnq_attr3+0xbb0>
 db 001h,0CFh ; add	edi, ecx
 db 083h,0C3h,018h ; add	ebx, 0x18
 db 0EBh,015h ; jmp	0x6c5 <_tnq_attr3+0x6c5>
 db 003h,07Ch,024h,00Ch ; add	edi, dword ptr [esp + 0xc]
 db 003h,05Ch,024h,008h ; add	ebx, dword ptr [esp + 0x8]
 db 0FFh,044h,024h,004h ; inc	dword ptr [esp + 0x4]
 db 0FFh,00Ch,024h ; dec	dword ptr [esp]
 db 00Fh,084h,0EBh,004h,000h,000h ; je	0xbb0 <_tnq_attr3+0xbb0>
 db 08Bh,044h,024h,004h ; mov	eax, dword ptr [esp + 0x4]
 db 080h,038h,000h ; cmp	byte ptr [eax], 0x0
 db 074h,0E2h ; je	0x6b0 <_tnq_attr3+0x6b0>
 db 08Bh,044h,024h,018h ; mov	eax, dword ptr [esp + 0x18]
 db 08Bh,04Ch,024h,010h ; mov	ecx, dword ptr [esp + 0x10]
 db 089h,043h,0F8h ; mov	dword ptr [ebx - 0x8], eax
 db 089h,04Bh,0FCh ; mov	dword ptr [ebx - 0x4], ecx
 db 0F3h,00Fh,07Eh,00Fh ; movq	xmm1, qword ptr [edi]
 db 066h,00Fh,06Fh,0D1h ; movdqa	xmm2, xmm1
 db 066h,00Fh,0DBh,0D0h ; pand	xmm2, xmm0
 db 066h,00Fh,076h,0D0h ; pcmpeqd	xmm2, xmm0
 db 066h,00Fh,0DFh,0D1h ; pandn	xmm2, xmm1
 db 066h,00Fh,0D6h,013h ; movq	qword ptr [ebx], xmm2
 db 0EBh,0BAh ; jmp	0x6b0 <_tnq_attr3+0x6b0>
 db 083h,07Ch,024h,004h,000h ; cmp	dword ptr [esp + 0x4], 0x0
 db 00Fh,084h,0E4h,002h,000h,000h ; je	0x9e5 <_tnq_attr3+0x9e5>
 db 083h,03Ch,024h,000h ; cmp	dword ptr [esp], 0x0
 db 00Fh,084h,0A5h,004h,000h,000h ; je	0xbb0 <_tnq_attr3+0xbb0>
 db 001h,0CFh ; add	edi, ecx
 db 083h,0C3h,018h ; add	ebx, 0x18
 db 0EBh,015h ; jmp	0x727 <_tnq_attr3+0x727>
 db 003h,07Ch,024h,00Ch ; add	edi, dword ptr [esp + 0xc]
 db 003h,05Ch,024h,008h ; add	ebx, dword ptr [esp + 0x8]
 db 0FFh,044h,024h,004h ; inc	dword ptr [esp + 0x4]
 db 0FFh,00Ch,024h ; dec	dword ptr [esp]
 db 00Fh,084h,089h,004h,000h,000h ; je	0xbb0 <_tnq_attr3+0xbb0>
 db 08Bh,044h,024h,004h ; mov	eax, dword ptr [esp + 0x4]
 db 080h,038h,000h ; cmp	byte ptr [eax], 0x0
 db 074h,0E2h ; je	0x712 <_tnq_attr3+0x712>
 db 08Bh,044h,024h,010h ; mov	eax, dword ptr [esp + 0x10]
 db 089h,043h,0FCh ; mov	dword ptr [ebx - 0x4], eax
 db 0F3h,00Fh,07Eh,00Fh ; movq	xmm1, qword ptr [edi]
 db 066h,00Fh,06Fh,0D1h ; movdqa	xmm2, xmm1
 db 066h,00Fh,0DBh,0D0h ; pand	xmm2, xmm0
 db 066h,00Fh,076h,0D0h ; pcmpeqd	xmm2, xmm0
 db 066h,00Fh,0DFh,0D1h ; pandn	xmm2, xmm1
 db 066h,00Fh,0D6h,013h ; movq	qword ptr [ebx], xmm2
 db 0EBh,0C1h ; jmp	0x712 <_tnq_attr3+0x712>
 db 083h,07Ch,024h,004h,000h ; cmp	dword ptr [esp + 0x4], 0x0
 db 00Fh,084h,019h,003h,000h,000h ; je	0xa75 <_tnq_attr3+0xa75>
 db 083h,03Ch,024h,000h ; cmp	dword ptr [esp], 0x0
 db 00Fh,084h,04Ah,004h,000h,000h ; je	0xbb0 <_tnq_attr3+0xbb0>
 db 083h,0C3h,018h ; add	ebx, 0x18
 db 0EBh,015h ; jmp	0x780 <_tnq_attr3+0x780>
 db 003h,07Ch,024h,00Ch ; add	edi, dword ptr [esp + 0xc]
 db 003h,05Ch,024h,008h ; add	ebx, dword ptr [esp + 0x8]
 db 0FFh,044h,024h,004h ; inc	dword ptr [esp + 0x4]
 db 0FFh,00Ch,024h ; dec	dword ptr [esp]
 db 00Fh,084h,030h,004h,000h,000h ; je	0xbb0 <_tnq_attr3+0xbb0>
 db 08Bh,044h,024h,004h ; mov	eax, dword ptr [esp + 0x4]
 db 080h,038h,000h ; cmp	byte ptr [eax], 0x0
 db 074h,0E2h ; je	0x76b <_tnq_attr3+0x76b>
 db 08Bh,044h,024h,014h ; mov	eax, dword ptr [esp + 0x14]
 db 08Bh,004h,007h ; mov	eax, dword ptr [edi + eax]
 db 089h,043h,0F8h ; mov	dword ptr [ebx - 0x8], eax
 db 0F3h,00Fh,07Eh,00Ch,00Fh ; movq	xmm1, qword ptr [edi + ecx]
 db 066h,00Fh,06Fh,0D1h ; movdqa	xmm2, xmm1
 db 066h,00Fh,0DBh,0D0h ; pand	xmm2, xmm0
 db 066h,00Fh,076h,0D0h ; pcmpeqd	xmm2, xmm0
 db 066h,00Fh,0DFh,0D1h ; pandn	xmm2, xmm1
 db 066h,00Fh,0D6h,013h ; movq	qword ptr [ebx], xmm2
 db 0EBh,0BDh ; jmp	0x76b <_tnq_attr3+0x76b>
 db 083h,07Ch,024h,004h,000h ; cmp	dword ptr [esp + 0x4], 0x0
 db 00Fh,084h,04Bh,003h,000h,000h ; je	0xb04 <_tnq_attr3+0xb04>
 db 083h,03Ch,024h,000h ; cmp	dword ptr [esp], 0x0
 db 00Fh,084h,0EDh,003h,000h,000h ; je	0xbb0 <_tnq_attr3+0xbb0>
 db 001h,0CFh ; add	edi, ecx
 db 083h,0C3h,018h ; add	ebx, 0x18
 db 0EBh,015h ; jmp	0x7df <_tnq_attr3+0x7df>
 db 003h,07Ch,024h,00Ch ; add	edi, dword ptr [esp + 0xc]
 db 003h,05Ch,024h,008h ; add	ebx, dword ptr [esp + 0x8]
 db 0FFh,044h,024h,004h ; inc	dword ptr [esp + 0x4]
 db 0FFh,00Ch,024h ; dec	dword ptr [esp]
 db 00Fh,084h,0D1h,003h,000h,000h ; je	0xbb0 <_tnq_attr3+0xbb0>
 db 08Bh,044h,024h,004h ; mov	eax, dword ptr [esp + 0x4]
 db 080h,038h,000h ; cmp	byte ptr [eax], 0x0
 db 074h,0E2h ; je	0x7ca <_tnq_attr3+0x7ca>
 db 08Bh,044h,024h,018h ; mov	eax, dword ptr [esp + 0x18]
 db 089h,043h,0F8h ; mov	dword ptr [ebx - 0x8], eax
 db 0F3h,00Fh,07Eh,00Fh ; movq	xmm1, qword ptr [edi]
 db 066h,00Fh,06Fh,0D1h ; movdqa	xmm2, xmm1
 db 066h,00Fh,0DBh,0D0h ; pand	xmm2, xmm0
 db 066h,00Fh,076h,0D0h ; pcmpeqd	xmm2, xmm0
 db 066h,00Fh,0DFh,0D1h ; pandn	xmm2, xmm1
 db 066h,00Fh,0D6h,013h ; movq	qword ptr [ebx], xmm2
 db 0EBh,0C1h ; jmp	0x7ca <_tnq_attr3+0x7ca>
 db 083h,07Ch,024h,004h,000h ; cmp	dword ptr [esp + 0x4], 0x0
 db 00Fh,084h,06Ch,003h,000h,000h ; je	0xb80 <_tnq_attr3+0xb80>
 db 083h,03Ch,024h,000h ; cmp	dword ptr [esp], 0x0
 db 00Fh,084h,092h,003h,000h,000h ; je	0xbb0 <_tnq_attr3+0xbb0>
 db 001h,0CFh ; add	edi, ecx
 db 083h,0C3h,018h ; add	ebx, 0x18
 db 0EBh,015h ; jmp	0x83a <_tnq_attr3+0x83a>
 db 003h,07Ch,024h,00Ch ; add	edi, dword ptr [esp + 0xc]
 db 003h,05Ch,024h,008h ; add	ebx, dword ptr [esp + 0x8]
 db 0FFh,044h,024h,004h ; inc	dword ptr [esp + 0x4]
 db 0FFh,00Ch,024h ; dec	dword ptr [esp]
 db 00Fh,084h,076h,003h,000h,000h ; je	0xbb0 <_tnq_attr3+0xbb0>
 db 08Bh,044h,024h,004h ; mov	eax, dword ptr [esp + 0x4]
 db 080h,038h,000h ; cmp	byte ptr [eax], 0x0
 db 074h,0E2h ; je	0x825 <_tnq_attr3+0x825>
 db 0F3h,00Fh,07Eh,00Fh ; movq	xmm1, qword ptr [edi]
 db 066h,00Fh,06Fh,0D1h ; movdqa	xmm2, xmm1
 db 066h,00Fh,0DBh,0D0h ; pand	xmm2, xmm0
 db 066h,00Fh,076h,0D0h ; pcmpeqd	xmm2, xmm0
 db 066h,00Fh,0DFh,0D1h ; pandn	xmm2, xmm1
 db 066h,00Fh,0D6h,013h ; movq	qword ptr [ebx], xmm2
 db 0EBh,0C8h ; jmp	0x825 <_tnq_attr3+0x825>
 db 083h,03Ch,024h,000h ; cmp	dword ptr [esp], 0x0
 db 00Fh,084h,049h,003h,000h,000h ; je	0xbb0 <_tnq_attr3+0xbb0>
 db 083h,0C3h,020h ; add	ebx, 0x20
 db 08Bh,044h,024h,014h ; mov	eax, dword ptr [esp + 0x14]
 db 08Bh,074h,024h,010h ; mov	esi, dword ptr [esp + 0x10]
 db 066h,00Fh,06Fh,0D0h ; movdqa	xmm2, xmm0
 db 08Bh,004h,007h ; mov	eax, dword ptr [edi + eax]
 db 089h,043h,0F0h ; mov	dword ptr [ebx - 0x10], eax
 db 089h,073h,0F4h ; mov	dword ptr [ebx - 0xc], esi
 db 0F2h,00Fh,010h,00Ch,00Fh ; movsd	xmm1, qword ptr [edi + ecx]
 db 00Fh,016h,00Ch,017h ; movhps	xmm1, qword ptr [edi + edx]
 db 003h,07Ch,024h,00Ch ; add	edi, dword ptr [esp + 0xc]
 db 066h,00Fh,0DBh,0D1h ; pand	xmm2, xmm1
 db 066h,00Fh,076h,0D0h ; pcmpeqd	xmm2, xmm0
 db 066h,00Fh,0DFh,0D1h ; pandn	xmm2, xmm1
 db 066h,00Fh,070h,0CAh,0EEh ; pshufd	xmm1, xmm2, 0xee
 db 066h,00Fh,0D6h,053h,0F8h ; movq	qword ptr [ebx - 0x8], xmm2
 db 066h,00Fh,0D6h,00Bh ; movq	qword ptr [ebx], xmm1
 db 003h,05Ch,024h,008h ; add	ebx, dword ptr [esp + 0x8]
 db 0FFh,00Ch,024h ; dec	dword ptr [esp]
 db 075h,0BBh ; jne	0x86a <_tnq_attr3+0x86a>
 db 0E9h,0FCh,002h,000h,000h ; jmp	0xbb0 <_tnq_attr3+0xbb0>
 db 083h,03Ch,024h,000h ; cmp	dword ptr [esp], 0x0
 db 00Fh,084h,0F2h,002h,000h,000h ; je	0xbb0 <_tnq_attr3+0xbb0>
 db 083h,0C3h,018h ; add	ebx, 0x18
 db 08Bh,044h,024h,014h ; mov	eax, dword ptr [esp + 0x14]
 db 08Bh,054h,024h,010h ; mov	edx, dword ptr [esp + 0x10]
 db 08Bh,004h,007h ; mov	eax, dword ptr [edi + eax]
 db 089h,043h,0F8h ; mov	dword ptr [ebx - 0x8], eax
 db 089h,053h,0FCh ; mov	dword ptr [ebx - 0x4], edx
 db 0F3h,00Fh,07Eh,00Ch,00Fh ; movq	xmm1, qword ptr [edi + ecx]
 db 003h,07Ch,024h,00Ch ; add	edi, dword ptr [esp + 0xc]
 db 066h,00Fh,06Fh,0D1h ; movdqa	xmm2, xmm1
 db 066h,00Fh,0DBh,0D0h ; pand	xmm2, xmm0
 db 066h,00Fh,076h,0D0h ; pcmpeqd	xmm2, xmm0
 db 066h,00Fh,0DFh,0D1h ; pandn	xmm2, xmm1
 db 066h,00Fh,0D6h,013h ; movq	qword ptr [ebx], xmm2
 db 003h,05Ch,024h,008h ; add	ebx, dword ptr [esp + 0x8]
 db 0FFh,00Ch,024h ; dec	dword ptr [esp]
 db 075h,0C9h ; jne	0x8c1 <_tnq_attr3+0x8c1>
 db 0E9h,0B3h,002h,000h,000h ; jmp	0xbb0 <_tnq_attr3+0xbb0>
 db 083h,03Ch,024h,000h ; cmp	dword ptr [esp], 0x0
 db 00Fh,084h,0A9h,002h,000h,000h ; je	0xbb0 <_tnq_attr3+0xbb0>
 db 083h,0C3h,020h ; add	ebx, 0x20
 db 08Bh,044h,024h,018h ; mov	eax, dword ptr [esp + 0x18]
 db 08Bh,074h,024h,010h ; mov	esi, dword ptr [esp + 0x10]
 db 066h,00Fh,06Fh,0D0h ; movdqa	xmm2, xmm0
 db 089h,043h,0F0h ; mov	dword ptr [ebx - 0x10], eax
 db 089h,073h,0F4h ; mov	dword ptr [ebx - 0xc], esi
 db 0F2h,00Fh,010h,00Ch,00Fh ; movsd	xmm1, qword ptr [edi + ecx]
 db 00Fh,016h,00Ch,017h ; movhps	xmm1, qword ptr [edi + edx]
 db 003h,07Ch,024h,00Ch ; add	edi, dword ptr [esp + 0xc]
 db 066h,00Fh,0DBh,0D1h ; pand	xmm2, xmm1
 db 066h,00Fh,076h,0D0h ; pcmpeqd	xmm2, xmm0
 db 066h,00Fh,0DFh,0D1h ; pandn	xmm2, xmm1
 db 066h,00Fh,070h,0CAh,0EEh ; pshufd	xmm1, xmm2, 0xee
 db 066h,00Fh,0D6h,053h,0F8h ; movq	qword ptr [ebx - 0x8], xmm2
 db 066h,00Fh,0D6h,00Bh ; movq	qword ptr [ebx], xmm1
 db 003h,05Ch,024h,008h ; add	ebx, dword ptr [esp + 0x8]
 db 0FFh,00Ch,024h ; dec	dword ptr [esp]
 db 075h,0BEh ; jne	0x90a <_tnq_attr3+0x90a>
 db 0E9h,05Fh,002h,000h,000h ; jmp	0xbb0 <_tnq_attr3+0xbb0>
 db 083h,03Ch,024h,000h ; cmp	dword ptr [esp], 0x0
 db 00Fh,084h,055h,002h,000h,000h ; je	0xbb0 <_tnq_attr3+0xbb0>
 db 001h,0CFh ; add	edi, ecx
 db 083h,0C3h,018h ; add	ebx, 0x18
 db 08Bh,044h,024h,018h ; mov	eax, dword ptr [esp + 0x18]
 db 08Bh,04Ch,024h,010h ; mov	ecx, dword ptr [esp + 0x10]
 db 089h,043h,0F8h ; mov	dword ptr [ebx - 0x8], eax
 db 089h,04Bh,0FCh ; mov	dword ptr [ebx - 0x4], ecx
 db 0F3h,00Fh,07Eh,00Fh ; movq	xmm1, qword ptr [edi]
 db 003h,07Ch,024h,00Ch ; add	edi, dword ptr [esp + 0xc]
 db 066h,00Fh,06Fh,0D1h ; movdqa	xmm2, xmm1
 db 066h,00Fh,0DBh,0D0h ; pand	xmm2, xmm0
 db 066h,00Fh,076h,0D0h ; pcmpeqd	xmm2, xmm0
 db 066h,00Fh,0DFh,0D1h ; pandn	xmm2, xmm1
 db 066h,00Fh,0D6h,013h ; movq	qword ptr [ebx], xmm2
 db 003h,05Ch,024h,008h ; add	ebx, dword ptr [esp + 0x8]
 db 0FFh,00Ch,024h ; dec	dword ptr [esp]
 db 075h,0CDh ; jne	0x960 <_tnq_attr3+0x960>
 db 0E9h,018h,002h,000h,000h ; jmp	0xbb0 <_tnq_attr3+0xbb0>
 db 083h,03Ch,024h,000h ; cmp	dword ptr [esp], 0x0
 db 00Fh,084h,00Eh,002h,000h,000h ; je	0xbb0 <_tnq_attr3+0xbb0>
 db 083h,0C3h,020h ; add	ebx, 0x20
 db 08Bh,044h,024h,010h ; mov	eax, dword ptr [esp + 0x10]
 db 089h,043h,0F4h ; mov	dword ptr [ebx - 0xc], eax
 db 066h,00Fh,06Fh,0D0h ; movdqa	xmm2, xmm0
 db 0F2h,00Fh,010h,00Ch,00Fh ; movsd	xmm1, qword ptr [edi + ecx]
 db 00Fh,016h,00Ch,017h ; movhps	xmm1, qword ptr [edi + edx]
 db 003h,07Ch,024h,00Ch ; add	edi, dword ptr [esp + 0xc]
 db 066h,00Fh,0DBh,0D1h ; pand	xmm2, xmm1
 db 066h,00Fh,076h,0D0h ; pcmpeqd	xmm2, xmm0
 db 066h,00Fh,0DFh,0D1h ; pandn	xmm2, xmm1
 db 066h,00Fh,070h,0CAh,0EEh ; pshufd	xmm1, xmm2, 0xee
 db 066h,00Fh,0D6h,053h,0F8h ; movq	qword ptr [ebx - 0x8], xmm2
 db 066h,00Fh,0D6h,00Bh ; movq	qword ptr [ebx], xmm1
 db 003h,05Ch,024h,008h ; add	ebx, dword ptr [esp + 0x8]
 db 0FFh,00Ch,024h ; dec	dword ptr [esp]
 db 075h,0C9h ; jne	0x9a9 <_tnq_attr3+0x9a9>
 db 0E9h,0CBh,001h,000h,000h ; jmp	0xbb0 <_tnq_attr3+0xbb0>
 db 083h,03Ch,024h,000h ; cmp	dword ptr [esp], 0x0
 db 00Fh,084h,0C1h,001h,000h,000h ; je	0xbb0 <_tnq_attr3+0xbb0>
 db 001h,0CFh ; add	edi, ecx
 db 083h,0C3h,018h ; add	ebx, 0x18
 db 08Bh,044h,024h,010h ; mov	eax, dword ptr [esp + 0x10]
 db 089h,043h,0FCh ; mov	dword ptr [ebx - 0x4], eax
 db 0F3h,00Fh,07Eh,00Fh ; movq	xmm1, qword ptr [edi]
 db 003h,07Ch,024h,00Ch ; add	edi, dword ptr [esp + 0xc]
 db 066h,00Fh,06Fh,0D1h ; movdqa	xmm2, xmm1
 db 066h,00Fh,0DBh,0D0h ; pand	xmm2, xmm0
 db 066h,00Fh,076h,0D0h ; pcmpeqd	xmm2, xmm0
 db 066h,00Fh,0DFh,0D1h ; pandn	xmm2, xmm1
 db 066h,00Fh,0D6h,013h ; movq	qword ptr [ebx], xmm2
 db 003h,05Ch,024h,008h ; add	ebx, dword ptr [esp + 0x8]
 db 0FFh,00Ch,024h ; dec	dword ptr [esp]
 db 075h,0D8h ; jne	0x9f8 <_tnq_attr3+0x9f8>
 db 0E9h,08Bh,001h,000h,000h ; jmp	0xbb0 <_tnq_attr3+0xbb0>
 db 083h,03Ch,024h,000h ; cmp	dword ptr [esp], 0x0
 db 00Fh,084h,081h,001h,000h,000h ; je	0xbb0 <_tnq_attr3+0xbb0>
 db 083h,0C3h,020h ; add	ebx, 0x20
 db 08Bh,044h,024h,014h ; mov	eax, dword ptr [esp + 0x14]
 db 066h,00Fh,06Fh,0D0h ; movdqa	xmm2, xmm0
 db 08Bh,004h,007h ; mov	eax, dword ptr [edi + eax]
 db 089h,043h,0F0h ; mov	dword ptr [ebx - 0x10], eax
 db 0F2h,00Fh,010h,00Ch,00Fh ; movsd	xmm1, qword ptr [edi + ecx]
 db 00Fh,016h,00Ch,017h ; movhps	xmm1, qword ptr [edi + edx]
 db 003h,07Ch,024h,00Ch ; add	edi, dword ptr [esp + 0xc]
 db 066h,00Fh,0DBh,0D1h ; pand	xmm2, xmm1
 db 066h,00Fh,076h,0D0h ; pcmpeqd	xmm2, xmm0
 db 066h,00Fh,0DFh,0D1h ; pandn	xmm2, xmm1
 db 066h,00Fh,070h,0CAh,0EEh ; pshufd	xmm1, xmm2, 0xee
 db 066h,00Fh,0D6h,053h,0F8h ; movq	qword ptr [ebx - 0x8], xmm2
 db 066h,00Fh,0D6h,00Bh ; movq	qword ptr [ebx], xmm1
 db 003h,05Ch,024h,008h ; add	ebx, dword ptr [esp + 0x8]
 db 0FFh,00Ch,024h ; dec	dword ptr [esp]
 db 075h,0C2h ; jne	0xa32 <_tnq_attr3+0xa32>
 db 0E9h,03Bh,001h,000h,000h ; jmp	0xbb0 <_tnq_attr3+0xbb0>
 db 083h,03Ch,024h,000h ; cmp	dword ptr [esp], 0x0
 db 00Fh,084h,031h,001h,000h,000h ; je	0xbb0 <_tnq_attr3+0xbb0>
 db 083h,0C3h,018h ; add	ebx, 0x18
 db 08Bh,044h,024h,014h ; mov	eax, dword ptr [esp + 0x14]
 db 08Bh,004h,007h ; mov	eax, dword ptr [edi + eax]
 db 089h,043h,0F8h ; mov	dword ptr [ebx - 0x8], eax
 db 0F3h,00Fh,07Eh,00Ch,00Fh ; movq	xmm1, qword ptr [edi + ecx]
 db 003h,07Ch,024h,00Ch ; add	edi, dword ptr [esp + 0xc]
 db 066h,00Fh,06Fh,0D1h ; movdqa	xmm2, xmm1
 db 066h,00Fh,0DBh,0D0h ; pand	xmm2, xmm0
 db 066h,00Fh,076h,0D0h ; pcmpeqd	xmm2, xmm0
 db 066h,00Fh,0DFh,0D1h ; pandn	xmm2, xmm1
 db 066h,00Fh,0D6h,013h ; movq	qword ptr [ebx], xmm2
 db 003h,05Ch,024h,008h ; add	ebx, dword ptr [esp + 0x8]
 db 0FFh,00Ch,024h ; dec	dword ptr [esp]
 db 075h,0D0h ; jne	0xa82 <_tnq_attr3+0xa82>
 db 0E9h,0F9h,000h,000h,000h ; jmp	0xbb0 <_tnq_attr3+0xbb0>
 db 083h,03Ch,024h,000h ; cmp	dword ptr [esp], 0x0
 db 00Fh,084h,0EFh,000h,000h,000h ; je	0xbb0 <_tnq_attr3+0xbb0>
 db 083h,0C3h,020h ; add	ebx, 0x20
 db 08Bh,044h,024h,018h ; mov	eax, dword ptr [esp + 0x18]
 db 089h,043h,0F0h ; mov	dword ptr [ebx - 0x10], eax
 db 066h,00Fh,06Fh,0D0h ; movdqa	xmm2, xmm0
 db 0F2h,00Fh,010h,00Ch,00Fh ; movsd	xmm1, qword ptr [edi + ecx]
 db 00Fh,016h,00Ch,017h ; movhps	xmm1, qword ptr [edi + edx]
 db 003h,07Ch,024h,00Ch ; add	edi, dword ptr [esp + 0xc]
 db 066h,00Fh,0DBh,0D1h ; pand	xmm2, xmm1
 db 066h,00Fh,076h,0D0h ; pcmpeqd	xmm2, xmm0
 db 066h,00Fh,0DFh,0D1h ; pandn	xmm2, xmm1
 db 066h,00Fh,070h,0CAh,0EEh ; pshufd	xmm1, xmm2, 0xee
 db 066h,00Fh,0D6h,053h,0F8h ; movq	qword ptr [ebx - 0x8], xmm2
 db 066h,00Fh,0D6h,00Bh ; movq	qword ptr [ebx], xmm1
 db 003h,05Ch,024h,008h ; add	ebx, dword ptr [esp + 0x8]
 db 0FFh,00Ch,024h ; dec	dword ptr [esp]
 db 075h,0C9h ; jne	0xac8 <_tnq_attr3+0xac8>
 db 0E9h,0ACh,000h,000h,000h ; jmp	0xbb0 <_tnq_attr3+0xbb0>
 db 083h,03Ch,024h,000h ; cmp	dword ptr [esp], 0x0
 db 00Fh,084h,0A2h,000h,000h,000h ; je	0xbb0 <_tnq_attr3+0xbb0>
 db 001h,0CFh ; add	edi, ecx
 db 083h,0C3h,018h ; add	ebx, 0x18
 db 08Bh,044h,024h,018h ; mov	eax, dword ptr [esp + 0x18]
 db 089h,043h,0F8h ; mov	dword ptr [ebx - 0x8], eax
 db 0F3h,00Fh,07Eh,00Fh ; movq	xmm1, qword ptr [edi]
 db 003h,07Ch,024h,00Ch ; add	edi, dword ptr [esp + 0xc]
 db 066h,00Fh,06Fh,0D1h ; movdqa	xmm2, xmm1
 db 066h,00Fh,0DBh,0D0h ; pand	xmm2, xmm0
 db 066h,00Fh,076h,0D0h ; pcmpeqd	xmm2, xmm0
 db 066h,00Fh,0DFh,0D1h ; pandn	xmm2, xmm1
 db 066h,00Fh,0D6h,013h ; movq	qword ptr [ebx], xmm2
 db 003h,05Ch,024h,008h ; add	ebx, dword ptr [esp + 0x8]
 db 0FFh,00Ch,024h ; dec	dword ptr [esp]
 db 075h,0D8h ; jne	0xb17 <_tnq_attr3+0xb17>
 db 0EBh,06Fh ; jmp	0xbb0 <_tnq_attr3+0xbb0>
 db 083h,03Ch,024h,000h ; cmp	dword ptr [esp], 0x0
 db 074h,069h ; je	0xbb0 <_tnq_attr3+0xbb0>
 db 083h,0C3h,020h ; add	ebx, 0x20
 db 0F2h,00Fh,010h,00Ch,00Fh ; movsd	xmm1, qword ptr [edi + ecx]
 db 066h,00Fh,06Fh,0D0h ; movdqa	xmm2, xmm0
 db 00Fh,016h,00Ch,017h ; movhps	xmm1, qword ptr [edi + edx]
 db 003h,07Ch,024h,00Ch ; add	edi, dword ptr [esp + 0xc]
 db 066h,00Fh,0DBh,0D1h ; pand	xmm2, xmm1
 db 066h,00Fh,076h,0D0h ; pcmpeqd	xmm2, xmm0
 db 066h,00Fh,0DFh,0D1h ; pandn	xmm2, xmm1
 db 066h,00Fh,070h,0CAh,0EEh ; pshufd	xmm1, xmm2, 0xee
 db 066h,00Fh,0D6h,053h,0F8h ; movq	qword ptr [ebx - 0x8], xmm2
 db 066h,00Fh,0D6h,00Bh ; movq	qword ptr [ebx], xmm1
 db 003h,05Ch,024h,008h ; add	ebx, dword ptr [esp + 0x8]
 db 0FFh,00Ch,024h ; dec	dword ptr [esp]
 db 075h,0CCh ; jne	0xb4a <_tnq_attr3+0xb4a>
 db 0EBh,030h ; jmp	0xbb0 <_tnq_attr3+0xbb0>
 db 083h,03Ch,024h,000h ; cmp	dword ptr [esp], 0x0
 db 074h,02Ah ; je	0xbb0 <_tnq_attr3+0xbb0>
 db 001h,0CFh ; add	edi, ecx
 db 083h,0C3h,018h ; add	ebx, 0x18
 db 0F3h,00Fh,07Eh,00Fh ; movq	xmm1, qword ptr [edi]
 db 003h,07Ch,024h,00Ch ; add	edi, dword ptr [esp + 0xc]
 db 066h,00Fh,06Fh,0D1h ; movdqa	xmm2, xmm1
 db 066h,00Fh,0DBh,0D0h ; pand	xmm2, xmm0
 db 066h,00Fh,076h,0D0h ; pcmpeqd	xmm2, xmm0
 db 066h,00Fh,0DFh,0D1h ; pandn	xmm2, xmm1
 db 066h,00Fh,0D6h,013h ; movq	qword ptr [ebx], xmm2
 db 003h,05Ch,024h,008h ; add	ebx, dword ptr [esp + 0x8]
 db 0FFh,00Ch,024h ; dec	dword ptr [esp]
 db 075h,0DBh ; jne	0xb8b <_tnq_attr3+0xb8b>
 db 08Dh,065h,0F4h ; lea	esp, [ebp - 0xc]
 db 05Eh ; pop	esi
 db 05Fh ; pop	edi
 db 05Bh ; pop	ebx
 db 05Dh ; pop	ebp
 db 0C3h ; ret
_tnq_attr3 endp
 db 0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh
public _tnq_packs3
_tnq_packs3 proc near
 db 055h ; push	ebp
 db 08Dh,02Ch,024h ; lea	ebp, [esp]
 db 053h ; push	ebx
 db 057h ; push	edi
 db 056h ; push	esi
 db 083h,0E4h,0FCh ; and	esp, -0x4
 db 08Bh,045h,024h ; mov	eax, dword ptr [ebp + 0x24]
 db 08Bh,075h,018h ; mov	esi, dword ptr [ebp + 0x18]
 db 0F6h,045h,01Ch,002h ; test	byte ptr [ebp + 0x1c], 0x2
 db 08Bh,04Dh,00Ch ; mov	ecx, dword ptr [ebp + 0xc]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 075h,05Ch ; jne	0x78 <_tnq_packs3+0x78>
 db 085h,0F6h ; test	esi, esi
 db 00Fh,084h,0ADh,000h,000h,000h ; je	0xd1 <_tnq_packs3+0xd1>
 db 083h,0C1h,018h ; add	ecx, 0x18
 db 031h,0FFh ; xor	edi, edi
 db 0EBh,00Ch ; jmp	0x37 <_tnq_packs3+0x37>
 db 047h ; inc	edi
 db 003h,04Dh,010h ; add	ecx, dword ptr [ebp + 0x10]
 db 039h,0FEh ; cmp	esi, edi
 db 00Fh,084h,09Ah,000h,000h,000h ; je	0xd1 <_tnq_packs3+0xd1>
 db 08Bh,05Dh,014h ; mov	ebx, dword ptr [ebp + 0x14]
 db 080h,03Ch,03Bh,000h ; cmp	byte ptr [ebx + edi], 0x0
 db 074h,0EBh ; je	0x2b <_tnq_packs3+0x2b>
 db 0F2h,00Fh,010h,041h,0E8h ; movsd	xmm0, qword ptr [ecx - 0x18]
 db 0F2h,00Fh,010h,049h,0F0h ; movsd	xmm1, qword ptr [ecx - 0x10]
 db 0F2h,00Fh,010h,051h,0F8h ; movsd	xmm2, qword ptr [ecx - 0x8]
 db 0F2h,00Fh,010h,019h ; movsd	xmm3, qword ptr [ecx]
 db 08Bh,05Dh,020h ; mov	ebx, dword ptr [ebp + 0x20]
 db 0F2h,00Fh,011h,002h ; movsd	qword ptr [edx], xmm0
 db 0F2h,00Fh,011h,04Ah,008h ; movsd	qword ptr [edx + 0x8], xmm1
 db 0F2h,00Fh,011h,052h,010h ; movsd	qword ptr [edx + 0x10], xmm2
 db 0F2h,00Fh,011h,05Ah,018h ; movsd	qword ptr [edx + 0x18], xmm3
 db 0F2h,00Fh,011h,05Ah,020h ; movsd	qword ptr [edx + 0x20], xmm3
 db 066h,089h,004h,07Bh ; mov	word ptr [ebx + 2*edi], ax
 db 083h,0C2h,028h ; add	edx, 0x28
 db 040h ; inc	eax
 db 0EBh,0B3h ; jmp	0x2b <_tnq_packs3+0x2b>
 db 085h,0F6h ; test	esi, esi
 db 074h,055h ; je	0xd1 <_tnq_packs3+0xd1>
 db 083h,0C1h,020h ; add	ecx, 0x20
 db 031h,0FFh ; xor	edi, edi
 db 0EBh,008h ; jmp	0x8b <_tnq_packs3+0x8b>
 db 047h ; inc	edi
 db 003h,04Dh,010h ; add	ecx, dword ptr [ebp + 0x10]
 db 039h,0FEh ; cmp	esi, edi
 db 074h,046h ; je	0xd1 <_tnq_packs3+0xd1>
 db 08Bh,05Dh,014h ; mov	ebx, dword ptr [ebp + 0x14]
 db 080h,03Ch,03Bh,000h ; cmp	byte ptr [ebx + edi], 0x0
 db 074h,0EFh ; je	0x83 <_tnq_packs3+0x83>
 db 0F2h,00Fh,010h,041h,0E0h ; movsd	xmm0, qword ptr [ecx - 0x20]
 db 0F2h,00Fh,010h,049h,0E8h ; movsd	xmm1, qword ptr [ecx - 0x18]
 db 0F2h,00Fh,010h,051h,0F0h ; movsd	xmm2, qword ptr [ecx - 0x10]
 db 0F2h,00Fh,010h,059h,0F8h ; movsd	xmm3, qword ptr [ecx - 0x8]
 db 08Bh,05Dh,020h ; mov	ebx, dword ptr [ebp + 0x20]
 db 0F2h,00Fh,011h,002h ; movsd	qword ptr [edx], xmm0
 db 0F2h,00Fh,011h,04Ah,008h ; movsd	qword ptr [edx + 0x8], xmm1
 db 0F2h,00Fh,011h,052h,010h ; movsd	qword ptr [edx + 0x10], xmm2
 db 0F2h,00Fh,011h,05Ah,018h ; movsd	qword ptr [edx + 0x18], xmm3
 db 0F2h,00Fh,010h,001h ; movsd	xmm0, qword ptr [ecx]
 db 0F2h,00Fh,011h,042h,020h ; movsd	qword ptr [edx + 0x20], xmm0
 db 066h,089h,004h,07Bh ; mov	word ptr [ebx + 2*edi], ax
 db 083h,0C2h,028h ; add	edx, 0x28
 db 040h ; inc	eax
 db 0EBh,0B2h ; jmp	0x83 <_tnq_packs3+0x83>
 db 02Bh,045h,024h ; sub	eax, dword ptr [ebp + 0x24]
 db 08Dh,065h,0F4h ; lea	esp, [ebp - 0xc]
 db 05Eh ; pop	esi
 db 05Fh ; pop	edi
 db 05Bh ; pop	ebx
 db 05Dh ; pop	ebp
 db 0C3h ; ret
_tnq_packs3 endp
 db 0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh
 db 0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh
 db 0CCh,0CCh,0CCh,0CCh
public _tnq_packv3
_tnq_packv3 proc near
 db 055h ; push	ebp
 db 08Dh,02Ch,024h ; lea	ebp, [esp]
 db 053h ; push	ebx
 db 057h ; push	edi
 db 056h ; push	esi
 db 083h,0E4h,0FCh ; and	esp, -0x4
 db 08Bh,04Dh,028h ; mov	ecx, dword ptr [ebp + 0x28]
 db 08Bh,07Dh,014h ; mov	edi, dword ptr [ebp + 0x14]
 db 08Bh,05Dh,024h ; mov	ebx, dword ptr [ebp + 0x24]
 db 08Bh,045h,01Ch ; mov	eax, dword ptr [ebp + 0x1c]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 00Fh,010h,001h ; movups	xmm0, xmmword ptr [ecx]
 db 00Fh,010h,049h,010h ; movups	xmm1, xmmword ptr [ecx + 0x10]
 db 00Fh,010h,051h,020h ; movups	xmm2, xmmword ptr [ecx + 0x20]
 db 085h,0FFh ; test	edi, edi
 db 08Bh,04Dh,00Ch ; mov	ecx, dword ptr [ebp + 0xc]
 db 074h,079h ; je	0xa4 <_tnq_packv3+0xa4>
 db 083h,07Dh,020h,000h ; cmp	dword ptr [ebp + 0x20], 0x0
 db 074h,073h ; je	0xa4 <_tnq_packv3+0xa4>
 db 0A8h,002h ; test	al, 0x2
 db 00Fh,085h,050h,001h,000h,000h ; jne	0x189 <_tnq_packv3+0x189>
 db 083h,07Dh,018h,000h ; cmp	dword ptr [ebp + 0x18], 0x0
 db 089h,0D8h ; mov	eax, ebx
 db 00Fh,084h,0A4h,001h,000h,000h ; je	0x1e9 <_tnq_packv3+0x1e9>
 db 083h,0C1h,018h ; add	ecx, 0x18
 db 031h,0DBh ; xor	ebx, ebx
 db 08Bh,045h,024h ; mov	eax, dword ptr [ebp + 0x24]
 db 0EBh,00Dh ; jmp	0x5c <_tnq_packv3+0x5c>
 db 043h ; inc	ebx
 db 003h,04Dh,010h ; add	ecx, dword ptr [ebp + 0x10]
 db 039h,05Dh,018h ; cmp	dword ptr [ebp + 0x18], ebx
 db 00Fh,084h,08Dh,001h,000h,000h ; je	0x1e9 <_tnq_packv3+0x1e9>
 db 080h,03Ch,01Fh,000h ; cmp	byte ptr [edi + ebx], 0x0
 db 074h,0EDh ; je	0x4f <_tnq_packv3+0x4f>
 db 00Fh,010h,059h,0E8h ; movups	xmm3, xmmword ptr [ecx - 0x18]
 db 0F3h,00Fh,07Eh,021h ; movq	xmm4, qword ptr [ecx]
 db 066h,00Fh,06Fh,0EAh ; movdqa	xmm5, xmm2
 db 08Bh,075h,020h ; mov	esi, dword ptr [ebp + 0x20]
 db 066h,00Fh,070h,0E4h,044h ; pshufd	xmm4, xmm4, 0x44
 db 066h,00Fh,0DBh,0ECh ; pand	xmm5, xmm4
 db 00Fh,05Fh,0D8h ; maxps	xmm3, xmm0
 db 066h,00Fh,076h,0EAh ; pcmpeqd	xmm5, xmm2
 db 066h,00Fh,0DFh,0ECh ; pandn	xmm5, xmm4
 db 00Fh,05Dh,0D9h ; minps	xmm3, xmm1
 db 00Fh,011h,01Ah ; movups	xmmword ptr [edx], xmm3
 db 0F2h,00Fh,010h,059h,0F8h ; movsd	xmm3, qword ptr [ecx - 0x8]
 db 0F2h,00Fh,011h,05Ah,010h ; movsd	qword ptr [edx + 0x10], xmm3
 db 0F3h,00Fh,07Fh,06Ah,018h ; movdqu	xmmword ptr [edx + 0x18], xmm5
 db 066h,089h,004h,05Eh ; mov	word ptr [esi + 2*ebx], ax
 db 083h,0C2h,028h ; add	edx, 0x28
 db 040h ; inc	eax
 db 0EBh,0ABh ; jmp	0x4f <_tnq_packv3+0x4f>
 db 0A8h,002h ; test	al, 0x2
 db 075h,071h ; jne	0x119 <_tnq_packv3+0x119>
 db 083h,07Dh,018h,000h ; cmp	dword ptr [ebp + 0x18], 0x0
 db 089h,0D8h ; mov	eax, ebx
 db 00Fh,084h,035h,001h,000h,000h ; je	0x1e9 <_tnq_packv3+0x1e9>
 db 083h,0C1h,018h ; add	ecx, 0x18
 db 031h,0DBh ; xor	ebx, ebx
 db 08Bh,045h,024h ; mov	eax, dword ptr [ebp + 0x24]
 db 0EBh,011h ; jmp	0xcf <_tnq_packv3+0xcf>
 db 083h,0C2h,028h ; add	edx, 0x28
 db 040h ; inc	eax
 db 043h ; inc	ebx
 db 003h,04Dh,010h ; add	ecx, dword ptr [ebp + 0x10]
 db 039h,05Dh,018h ; cmp	dword ptr [ebp + 0x18], ebx
 db 00Fh,084h,01Ah,001h,000h,000h ; je	0x1e9 <_tnq_packv3+0x1e9>
 db 085h,0FFh ; test	edi, edi
 db 074h,006h ; je	0xd9 <_tnq_packv3+0xd9>
 db 080h,03Ch,01Fh,000h ; cmp	byte ptr [edi + ebx], 0x0
 db 074h,0E9h ; je	0xc2 <_tnq_packv3+0xc2>
 db 00Fh,010h,059h,0E8h ; movups	xmm3, xmmword ptr [ecx - 0x18]
 db 0F3h,00Fh,07Eh,021h ; movq	xmm4, qword ptr [ecx]
 db 00Fh,028h,0EAh ; movaps	xmm5, xmm2
 db 08Bh,075h,020h ; mov	esi, dword ptr [ebp + 0x20]
 db 066h,00Fh,070h,0E4h,044h ; pshufd	xmm4, xmm4, 0x44
 db 085h,0F6h ; test	esi, esi
 db 00Fh,054h,0ECh ; andps	xmm5, xmm4
 db 00Fh,05Fh,0D8h ; maxps	xmm3, xmm0
 db 066h,00Fh,076h,0EAh ; pcmpeqd	xmm5, xmm2
 db 066h,00Fh,0DFh,0ECh ; pandn	xmm5, xmm4
 db 00Fh,05Dh,0D9h ; minps	xmm3, xmm1
 db 00Fh,011h,01Ah ; movups	xmmword ptr [edx], xmm3
 db 0F2h,00Fh,010h,059h,0F8h ; movsd	xmm3, qword ptr [ecx - 0x8]
 db 0F2h,00Fh,011h,05Ah,010h ; movsd	qword ptr [edx + 0x10], xmm3
 db 0F3h,00Fh,07Fh,06Ah,018h ; movdqu	xmmword ptr [edx + 0x18], xmm5
 db 074h,0ABh ; je	0xbe <_tnq_packv3+0xbe>
 db 066h,089h,004h,05Eh ; mov	word ptr [esi + 2*ebx], ax
 db 0EBh,0A5h ; jmp	0xbe <_tnq_packv3+0xbe>
 db 083h,07Dh,018h,000h ; cmp	dword ptr [ebp + 0x18], 0x0
 db 089h,0D8h ; mov	eax, ebx
 db 00Fh,084h,0C4h,000h,000h,000h ; je	0x1e9 <_tnq_packv3+0x1e9>
 db 083h,0C1h,020h ; add	ecx, 0x20
 db 031h,0DBh ; xor	ebx, ebx
 db 08Bh,045h,024h ; mov	eax, dword ptr [ebp + 0x24]
 db 0EBh,011h ; jmp	0x140 <_tnq_packv3+0x140>
 db 083h,0C2h,028h ; add	edx, 0x28
 db 040h ; inc	eax
 db 043h ; inc	ebx
 db 003h,04Dh,010h ; add	ecx, dword ptr [ebp + 0x10]
 db 039h,05Dh,018h ; cmp	dword ptr [ebp + 0x18], ebx
 db 00Fh,084h,0A9h,000h,000h,000h ; je	0x1e9 <_tnq_packv3+0x1e9>
 db 085h,0FFh ; test	edi, edi
 db 074h,006h ; je	0x14a <_tnq_packv3+0x14a>
 db 080h,03Ch,01Fh,000h ; cmp	byte ptr [edi + ebx], 0x0
 db 074h,0E9h ; je	0x133 <_tnq_packv3+0x133>
 db 00Fh,010h,059h,0E0h ; movups	xmm3, xmmword ptr [ecx - 0x20]
 db 0F2h,00Fh,010h,061h,0F8h ; movsd	xmm4, qword ptr [ecx - 0x8]
 db 00Fh,028h,0EAh ; movaps	xmm5, xmm2
 db 08Bh,075h,020h ; mov	esi, dword ptr [ebp + 0x20]
 db 00Fh,016h,021h ; movhps	xmm4, qword ptr [ecx]
 db 085h,0F6h ; test	esi, esi
 db 00Fh,054h,0ECh ; andps	xmm5, xmm4
 db 00Fh,05Fh,0D8h ; maxps	xmm3, xmm0
 db 066h,00Fh,076h,0EAh ; pcmpeqd	xmm5, xmm2
 db 066h,00Fh,0DFh,0ECh ; pandn	xmm5, xmm4
 db 00Fh,05Dh,0D9h ; minps	xmm3, xmm1
 db 00Fh,011h,01Ah ; movups	xmmword ptr [edx], xmm3
 db 0F2h,00Fh,010h,059h,0F0h ; movsd	xmm3, qword ptr [ecx - 0x10]
 db 0F2h,00Fh,011h,05Ah,010h ; movsd	qword ptr [edx + 0x10], xmm3
 db 0F3h,00Fh,07Fh,06Ah,018h ; movdqu	xmmword ptr [edx + 0x18], xmm5
 db 074h,0ACh ; je	0x12f <_tnq_packv3+0x12f>
 db 066h,089h,004h,05Eh ; mov	word ptr [esi + 2*ebx], ax
 db 0EBh,0A6h ; jmp	0x12f <_tnq_packv3+0x12f>
 db 083h,07Dh,018h,000h ; cmp	dword ptr [ebp + 0x18], 0x0
 db 089h,0D8h ; mov	eax, ebx
 db 074h,058h ; je	0x1e9 <_tnq_packv3+0x1e9>
 db 083h,0C1h,020h ; add	ecx, 0x20
 db 031h,0DBh ; xor	ebx, ebx
 db 08Bh,045h,024h ; mov	eax, dword ptr [ebp + 0x24]
 db 0EBh,009h ; jmp	0x1a4 <_tnq_packv3+0x1a4>
 db 043h ; inc	ebx
 db 003h,04Dh,010h ; add	ecx, dword ptr [ebp + 0x10]
 db 039h,05Dh,018h ; cmp	dword ptr [ebp + 0x18], ebx
 db 074h,045h ; je	0x1e9 <_tnq_packv3+0x1e9>
 db 080h,03Ch,01Fh,000h ; cmp	byte ptr [edi + ebx], 0x0
 db 074h,0F1h ; je	0x19b <_tnq_packv3+0x19b>
 db 00Fh,010h,059h,0E0h ; movups	xmm3, xmmword ptr [ecx - 0x20]
 db 0F2h,00Fh,010h,061h,0F8h ; movsd	xmm4, qword ptr [ecx - 0x8]
 db 00Fh,028h,0EAh ; movaps	xmm5, xmm2
 db 08Bh,075h,020h ; mov	esi, dword ptr [ebp + 0x20]
 db 00Fh,016h,021h ; movhps	xmm4, qword ptr [ecx]
 db 00Fh,054h,0ECh ; andps	xmm5, xmm4
 db 00Fh,05Fh,0D8h ; maxps	xmm3, xmm0
 db 066h,00Fh,076h,0EAh ; pcmpeqd	xmm5, xmm2
 db 066h,00Fh,0DFh,0ECh ; pandn	xmm5, xmm4
 db 00Fh,05Dh,0D9h ; minps	xmm3, xmm1
 db 00Fh,011h,01Ah ; movups	xmmword ptr [edx], xmm3
 db 0F2h,00Fh,010h,059h,0F0h ; movsd	xmm3, qword ptr [ecx - 0x10]
 db 0F2h,00Fh,011h,05Ah,010h ; movsd	qword ptr [edx + 0x10], xmm3
 db 0F3h,00Fh,07Fh,06Ah,018h ; movdqu	xmmword ptr [edx + 0x18], xmm5
 db 066h,089h,004h,05Eh ; mov	word ptr [esi + 2*ebx], ax
 db 083h,0C2h,028h ; add	edx, 0x28
 db 040h ; inc	eax
 db 0EBh,0B2h ; jmp	0x19b <_tnq_packv3+0x19b>
 db 02Bh,045h,024h ; sub	eax, dword ptr [ebp + 0x24]
 db 08Dh,065h,0F4h ; lea	esp, [ebp - 0xc]
 db 05Eh ; pop	esi
 db 05Fh ; pop	edi
 db 05Bh ; pop	ebx
 db 05Dh ; pop	ebp
 db 0C3h ; ret
_tnq_packv3 endp
 db 0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh
public _tnq_mm4
_tnq_mm4 proc near
 db 055h ; push	ebp
 db 08Dh,02Ch,024h ; lea	ebp, [esp]
 db 083h,0E4h,0FCh ; and	esp, -0x4
 db 08Bh,04Dh,010h ; mov	ecx, dword ptr [ebp + 0x10]
 db 08Bh,045h,00Ch ; mov	eax, dword ptr [ebp + 0xc]
 db 00Fh,010h,009h ; movups	xmm1, xmmword ptr [ecx]
 db 00Fh,010h,041h,010h ; movups	xmm0, xmmword ptr [ecx + 0x10]
 db 0F3h,00Fh,010h,018h ; movss	xmm3, dword ptr [eax]
 db 0F3h,00Fh,010h,060h,004h ; movss	xmm4, dword ptr [eax + 0x4]
 db 00Fh,010h,051h,020h ; movups	xmm2, xmmword ptr [ecx + 0x20]
 db 0F3h,00Fh,010h,068h,008h ; movss	xmm5, dword ptr [eax + 0x8]
 db 0F3h,00Fh,010h,070h,00Ch ; movss	xmm6, dword ptr [eax + 0xc]
 db 00Fh,0C6h,0DBh,000h ; shufps	xmm3, xmm3, 0x0
 db 00Fh,0C6h,0E4h,000h ; shufps	xmm4, xmm4, 0x0
 db 00Fh,0C6h,0EDh,000h ; shufps	xmm5, xmm5, 0x0
 db 00Fh,0C6h,0F6h,000h ; shufps	xmm6, xmm6, 0x0
 db 00Fh,059h,0D9h ; mulps	xmm3, xmm1
 db 00Fh,059h,0E0h ; mulps	xmm4, xmm0
 db 00Fh,059h,0EAh ; mulps	xmm5, xmm2
 db 00Fh,058h,0E3h ; addps	xmm4, xmm3
 db 00Fh,010h,059h,030h ; movups	xmm3, xmmword ptr [ecx + 0x30]
 db 08Bh,04Dh,008h ; mov	ecx, dword ptr [ebp + 0x8]
 db 00Fh,059h,0F3h ; mulps	xmm6, xmm3
 db 00Fh,058h,0ECh ; addps	xmm5, xmm4
 db 00Fh,058h,0F5h ; addps	xmm6, xmm5
 db 00Fh,011h,031h ; movups	xmmword ptr [ecx], xmm6
 db 0F3h,00Fh,010h,068h,010h ; movss	xmm5, dword ptr [eax + 0x10]
 db 0F3h,00Fh,010h,060h,014h ; movss	xmm4, dword ptr [eax + 0x14]
 db 0F3h,00Fh,010h,070h,018h ; movss	xmm6, dword ptr [eax + 0x18]
 db 00Fh,0C6h,0EDh,000h ; shufps	xmm5, xmm5, 0x0
 db 00Fh,0C6h,0E4h,000h ; shufps	xmm4, xmm4, 0x0
 db 00Fh,0C6h,0F6h,000h ; shufps	xmm6, xmm6, 0x0
 db 00Fh,059h,0E9h ; mulps	xmm5, xmm1
 db 00Fh,059h,0E0h ; mulps	xmm4, xmm0
 db 00Fh,059h,0F2h ; mulps	xmm6, xmm2
 db 00Fh,058h,0E5h ; addps	xmm4, xmm5
 db 0F3h,00Fh,010h,068h,01Ch ; movss	xmm5, dword ptr [eax + 0x1c]
 db 00Fh,0C6h,0EDh,000h ; shufps	xmm5, xmm5, 0x0
 db 00Fh,059h,0EBh ; mulps	xmm5, xmm3
 db 00Fh,058h,0F4h ; addps	xmm6, xmm4
 db 00Fh,058h,0EEh ; addps	xmm5, xmm6
 db 00Fh,011h,069h,010h ; movups	xmmword ptr [ecx + 0x10], xmm5
 db 0F3h,00Fh,010h,068h,020h ; movss	xmm5, dword ptr [eax + 0x20]
 db 0F3h,00Fh,010h,060h,024h ; movss	xmm4, dword ptr [eax + 0x24]
 db 0F3h,00Fh,010h,070h,028h ; movss	xmm6, dword ptr [eax + 0x28]
 db 00Fh,0C6h,0EDh,000h ; shufps	xmm5, xmm5, 0x0
 db 00Fh,0C6h,0E4h,000h ; shufps	xmm4, xmm4, 0x0
 db 00Fh,0C6h,0F6h,000h ; shufps	xmm6, xmm6, 0x0
 db 00Fh,059h,0E9h ; mulps	xmm5, xmm1
 db 00Fh,059h,0E0h ; mulps	xmm4, xmm0
 db 00Fh,059h,0F2h ; mulps	xmm6, xmm2
 db 00Fh,058h,0E5h ; addps	xmm4, xmm5
 db 0F3h,00Fh,010h,068h,02Ch ; movss	xmm5, dword ptr [eax + 0x2c]
 db 00Fh,0C6h,0EDh,000h ; shufps	xmm5, xmm5, 0x0
 db 00Fh,059h,0EBh ; mulps	xmm5, xmm3
 db 00Fh,058h,0F4h ; addps	xmm6, xmm4
 db 00Fh,058h,0EEh ; addps	xmm5, xmm6
 db 00Fh,011h,069h,020h ; movups	xmmword ptr [ecx + 0x20], xmm5
 db 0F3h,00Fh,010h,068h,030h ; movss	xmm5, dword ptr [eax + 0x30]
 db 0F3h,00Fh,010h,060h,034h ; movss	xmm4, dword ptr [eax + 0x34]
 db 00Fh,0C6h,0EDh,000h ; shufps	xmm5, xmm5, 0x0
 db 00Fh,0C6h,0E4h,000h ; shufps	xmm4, xmm4, 0x0
 db 00Fh,059h,0E9h ; mulps	xmm5, xmm1
 db 00Fh,059h,0E0h ; mulps	xmm4, xmm0
 db 0F3h,00Fh,010h,040h,038h ; movss	xmm0, dword ptr [eax + 0x38]
 db 0F3h,00Fh,010h,048h,03Ch ; movss	xmm1, dword ptr [eax + 0x3c]
 db 00Fh,0C6h,0C0h,000h ; shufps	xmm0, xmm0, 0x0
 db 00Fh,0C6h,0C9h,000h ; shufps	xmm1, xmm1, 0x0
 db 00Fh,059h,0C2h ; mulps	xmm0, xmm2
 db 00Fh,059h,0CBh ; mulps	xmm1, xmm3
 db 00Fh,058h,0E5h ; addps	xmm4, xmm5
 db 00Fh,058h,0C4h ; addps	xmm0, xmm4
 db 00Fh,058h,0C8h ; addps	xmm1, xmm0
 db 00Fh,011h,049h,030h ; movups	xmmword ptr [ecx + 0x30], xmm1
 db 089h,0ECh ; mov	esp, ebp
 db 05Dh ; pop	ebp
 db 0C3h ; ret
_tnq_mm4 endp
 db 0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh
 db 0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh
 db 0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh,0CCh
public _vsq_run
_vsq_run proc near
 db 055h ; push	ebp
 db 089h,0E5h ; mov	ebp, esp
 db 053h ; push	ebx
 db 057h ; push	edi
 db 056h ; push	esi
 db 083h,0E4h,0F0h ; and	esp, -0x10
 db 08Dh,0A4h,024h,0E0h,0FDh,0FFh,0FFh ; lea	esp, [esp - 0x220]
 db 08Bh,05Dh,008h ; mov	ebx, dword ptr [ebp + 0x8]
 db 08Dh,083h,0C0h,00Ah,000h,000h ; lea	eax, [ebx + 0xac0]
 db 00Fh,028h,083h,040h,00Ah,000h,000h ; movaps	xmm0, xmmword ptr [ebx + 0xa40]
 db 00Fh,028h,08Bh,0C0h,00Ah,000h,000h ; movaps	xmm1, xmmword ptr [ebx + 0xac0]
 db 089h,044h,024h,048h ; mov	dword ptr [esp + 0x48], eax
 db 0B8h,000h,0FDh,0FFh,0FFh ; mov	eax, 0xfffffd00
 db 00Fh,029h,084h,024h,060h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x160], xmm0
 db 00Fh,029h,08Ch,003h,000h,003h,000h,000h ; movaps	xmmword ptr [ebx + eax + 0x300], xmm1
 db 00Fh,029h,08Ch,003h,010h,003h,000h,000h ; movaps	xmmword ptr [ebx + eax + 0x310], xmm1
 db 00Fh,029h,08Ch,003h,020h,003h,000h,000h ; movaps	xmmword ptr [ebx + eax + 0x320], xmm1
 db 00Fh,029h,08Ch,003h,030h,003h,000h,000h ; movaps	xmmword ptr [ebx + eax + 0x330], xmm1
 db 083h,0C0h,040h ; add	eax, 0x40
 db 075h,0DBh ; jne	0x38 <_vsq_run+0x38>
 db 08Dh,083h,000h,007h,000h,000h ; lea	eax, [ebx + 0x700]
 db 00Fh,028h,084h,024h,060h,001h,000h,000h ; movaps	xmm0, xmmword ptr [esp + 0x160]
 db 00Fh,029h,08Bh,000h,007h,000h,000h ; movaps	xmmword ptr [ebx + 0x700], xmm1
 db 00Fh,029h,08Bh,010h,007h,000h,000h ; movaps	xmmword ptr [ebx + 0x710], xmm1
 db 00Fh,029h,08Bh,020h,007h,000h,000h ; movaps	xmmword ptr [ebx + 0x720], xmm1
 db 00Fh,029h,08Bh,030h,007h,000h,000h ; movaps	xmmword ptr [ebx + 0x730], xmm1
 db 089h,084h,024h,078h,001h,000h,000h ; mov	dword ptr [esp + 0x178], eax
 db 0B8h,040h,0FDh,0FFh,0FFh ; mov	eax, 0xfffffd40
 db 00Fh,029h,083h,040h,007h,000h,000h ; movaps	xmmword ptr [ebx + 0x740], xmm0
 db 00Fh,029h,083h,050h,007h,000h,000h ; movaps	xmmword ptr [ebx + 0x750], xmm0
 db 00Fh,029h,083h,060h,007h,000h,000h ; movaps	xmmword ptr [ebx + 0x760], xmm0
 db 00Fh,029h,083h,070h,007h,000h,000h ; movaps	xmmword ptr [ebx + 0x770], xmm0
 db 0EBh,025h ; jmp	0xd6 <_vsq_run+0xd6>
 db 00Fh,029h,084h,003h,040h,00Ah,000h,000h ; movaps	xmmword ptr [ebx + eax + 0xa40], xmm0
 db 00Fh,029h,084h,003h,050h,00Ah,000h,000h ; movaps	xmmword ptr [ebx + eax + 0xa50], xmm0
 db 00Fh,029h,084h,003h,060h,00Ah,000h,000h ; movaps	xmmword ptr [ebx + eax + 0xa60], xmm0
 db 00Fh,029h,084h,003h,070h,00Ah,000h,000h ; movaps	xmmword ptr [ebx + eax + 0xa70], xmm0
 db 083h,0C0h,040h ; add	eax, 0x40
 db 074h,012h ; je	0xe8 <_vsq_run+0xe8>
 db 083h,0F8h,080h ; cmp	eax, -0x80
 db 00Fh,028h,084h,024h,060h,001h,000h,000h ; movaps	xmm0, xmmword ptr [esp + 0x160]
 db 074h,0CEh ; je	0xb1 <_vsq_run+0xb1>
 db 00Fh,028h,0C1h ; movaps	xmm0, xmm1
 db 0EBh,0C9h ; jmp	0xb1 <_vsq_run+0xb1>
 db 00Fh,057h,0C0h ; xorps	xmm0, xmm0
 db 00Fh,029h,083h,0D0h,00Ah,000h,000h ; movaps	xmmword ptr [ebx + 0xad0], xmm0
 db 08Bh,08Bh,0E8h,00Ah,000h,000h ; mov	ecx, dword ptr [ebx + 0xae8]
 db 085h,0C9h ; test	ecx, ecx
 db 00Fh,084h,015h,015h,000h,000h ; je	0x1615 <_vsq_run+0x1615>
 db 00Fh,05Ah,084h,024h,060h,001h,000h,000h ; cvtps2pd	xmm0, qword ptr [esp + 0x160]
 db 08Dh,083h,0C4h,00Ah,000h,000h ; lea	eax, [ebx + 0xac4]
 db 00Fh,029h,08Ch,024h,080h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x180], xmm1
 db 089h,044h,024h,044h ; mov	dword ptr [esp + 0x44], eax
 db 08Dh,083h,0C8h,00Ah,000h,000h ; lea	eax, [ebx + 0xac8]
 db 089h,044h,024h,040h ; mov	dword ptr [esp + 0x40], eax
 db 08Dh,083h,0CCh,00Ah,000h,000h ; lea	eax, [ebx + 0xacc]
 db 089h,044h,024h,03Ch ; mov	dword ptr [esp + 0x3c], eax
 db 031h,0C0h ; xor	eax, eax
 db 066h,00Fh,029h,084h,024h,0A0h,001h,000h,000h ; movapd	xmmword ptr [esp + 0x1a0], xmm0
 db 0EBh,016h ; jmp	0x151 <_vsq_run+0x151>
 db 08Bh,08Bh,0E8h,00Ah,000h,000h ; mov	ecx, dword ptr [ebx + 0xae8]
 db 08Bh,084h,024h,07Ch,001h,000h,000h ; mov	eax, dword ptr [esp + 0x17c]
 db 040h ; inc	eax
 db 039h,0C8h ; cmp	eax, ecx
 db 00Fh,083h,0C4h,014h,000h,000h ; jae	0x1615 <_vsq_run+0x1615>
 db 089h,04Ch,024h,04Ch ; mov	dword ptr [esp + 0x4c], ecx
 db 06Bh,0C8h,04Ch ; imul	ecx, eax, 0x4c
 db 08Bh,093h,0E4h,00Ah,000h,000h ; mov	edx, dword ptr [ebx + 0xae4]
 db 089h,084h,024h,07Ch,001h,000h,000h ; mov	dword ptr [esp + 0x17c], eax
 db 089h,054h,024h,018h ; mov	dword ptr [esp + 0x18], edx
 db 08Bh,034h,00Ah ; mov	esi, dword ptr [edx + ecx]
 db 089h,04Ch,024h,01Ch ; mov	dword ptr [esp + 0x1c], ecx
 db 08Dh,046h,0ECh ; lea	eax, [esi - 0x14]
 db 089h,0B4h,024h,0F0h,000h,000h,000h ; mov	dword ptr [esp + 0xf0], esi
 db 083h,0F8h,004h ; cmp	eax, 0x4
 db 00Fh,087h,0B8h,001h,000h,000h ; ja	0x33b <_vsq_run+0x33b>
 db 08Dh,044h,00Ah,010h ; lea	eax, [edx + ecx + 0x10]
 db 083h,0E6h,01Eh ; and	esi, 0x1e
 db 08Bh,05Ch,00Ah,01Ch ; mov	ebx, dword ptr [edx + ecx + 0x1c]
 db 08Bh,07Ch,00Ah,010h ; mov	edi, dword ptr [edx + ecx + 0x10]
 db 089h,044h,024h,020h ; mov	dword ptr [esp + 0x20], eax
 db 08Bh,044h,00Ah,014h ; mov	eax, dword ptr [edx + ecx + 0x14]
 db 089h,0B4h,024h,050h,001h,000h,000h ; mov	dword ptr [esp + 0x150], esi
 db 08Bh,074h,00Ah,020h ; mov	esi, dword ptr [edx + ecx + 0x20]
 db 031h,0C9h ; xor	ecx, ecx
 db 089h,05Ch,024h,060h ; mov	dword ptr [esp + 0x60], ebx
 db 089h,004h,024h ; mov	dword ptr [esp], eax
 db 08Dh,004h,085h,000h,000h,000h,000h ; lea	eax, [4*eax]
 db 089h,074h,024h,050h ; mov	dword ptr [esp + 0x50], esi
 db 089h,084h,024h,040h,001h,000h,000h ; mov	dword ptr [esp + 0x140], eax
 db 0EBh,014h ; jmp	0x1d6 <_vsq_run+0x1d6>
 db 00Fh,029h,084h,0CCh,0B0h,000h,000h,000h ; movaps	xmmword ptr [esp + 8*ecx + 0xb0], xmm0
 db 083h,0C1h,002h ; add	ecx, 0x2
 db 083h,0F9h,008h ; cmp	ecx, 0x8
 db 00Fh,084h,012h,003h,000h,000h ; je	0x4e8 <_vsq_run+0x4e8>
 db 089h,0F2h ; mov	edx, esi
 db 0D3h,0EAh ; shr	edx, cl
 db 083h,0E2h,003h ; and	edx, 0x3
 db 083h,0FFh,002h ; cmp	edi, 0x2
 db 074h,045h ; je	0x227 <_vsq_run+0x227>
 db 083h,0FFh,001h ; cmp	edi, 0x1
 db 074h,022h ; je	0x209 <_vsq_run+0x209>
 db 085h,0FFh ; test	edi, edi
 db 00Fh,085h,009h,001h,000h,000h ; jne	0x2f8 <_vsq_run+0x2f8>
 db 08Bh,004h,024h ; mov	eax, dword ptr [esp]
 db 0C1h,0E2h,004h ; shl	edx, 0x4
 db 0C1h,0E0h,006h ; shl	eax, 0x6
 db 003h,045h,008h ; add	eax, dword ptr [ebp + 0x8]
 db 00Fh,028h,004h,002h ; movaps	xmm0, xmmword ptr [edx + eax]
 db 085h,0DBh ; test	ebx, ebx
 db 00Fh,085h,025h,001h,000h,000h ; jne	0x32c <_vsq_run+0x32c>
 db 0EBh,0B9h ; jmp	0x1c2 <_vsq_run+0x1c2>
 db 08Bh,004h,024h ; mov	eax, dword ptr [esp]
 db 0C1h,0E2h,004h ; shl	edx, 0x4
 db 0C1h,0E0h,006h ; shl	eax, 0x6
 db 003h,045h,008h ; add	eax, dword ptr [ebp + 0x8]
 db 00Fh,028h,084h,002h,000h,003h,000h,000h ; movaps	xmm0, xmmword ptr [edx + eax + 0x300]
 db 085h,0DBh ; test	ebx, ebx
 db 00Fh,085h,007h,001h,000h,000h ; jne	0x32c <_vsq_run+0x32c>
 db 0EBh,09Bh ; jmp	0x1c2 <_vsq_run+0x1c2>
 db 08Bh,044h,024h,020h ; mov	eax, dword ptr [esp + 0x20]
 db 083h,078h,008h,000h ; cmp	dword ptr [eax + 0x8], 0x0
 db 00Fh,084h,0D6h,000h,000h,000h ; je	0x30b <_vsq_run+0x30b>
 db 08Bh,05Dh,008h ; mov	ebx, dword ptr [ebp + 0x8]
 db 08Bh,074h,024h,048h ; mov	esi, dword ptr [esp + 0x48]
 db 08Bh,083h,0D0h,00Ah,000h,000h ; mov	eax, dword ptr [ebx + 0xad0]
 db 003h,004h,024h ; add	eax, dword ptr [esp]
 db 083h,0F8h,060h ; cmp	eax, 0x60
 db 073h,00Ch ; jae	0x256 <_vsq_run+0x256>
 db 0C1h,0E0h,004h ; shl	eax, 0x4
 db 08Dh,034h,090h ; lea	esi, [eax + 4*edx]
 db 003h,0B3h,0E0h,00Ah,000h,000h ; add	esi, dword ptr [ebx + 0xae0]
 db 0F3h,00Fh,010h,006h ; movss	xmm0, dword ptr [esi]
 db 08Bh,074h,024h,044h ; mov	esi, dword ptr [esp + 0x44]
 db 0F3h,00Fh,011h,083h,0B0h,00Ah,000h,000h ; movss	dword ptr [ebx + 0xab0], xmm0
 db 08Bh,083h,0D4h,00Ah,000h,000h ; mov	eax, dword ptr [ebx + 0xad4]
 db 003h,004h,024h ; add	eax, dword ptr [esp]
 db 083h,0F8h,05Fh ; cmp	eax, 0x5f
 db 077h,00Ch ; ja	0x280 <_vsq_run+0x280>
 db 0C1h,0E0h,004h ; shl	eax, 0x4
 db 08Dh,034h,090h ; lea	esi, [eax + 4*edx]
 db 003h,0B3h,0E0h,00Ah,000h,000h ; add	esi, dword ptr [ebx + 0xae0]
 db 0F3h,00Fh,010h,006h ; movss	xmm0, dword ptr [esi]
 db 08Bh,074h,024h,040h ; mov	esi, dword ptr [esp + 0x40]
 db 0F3h,00Fh,011h,083h,0B4h,00Ah,000h,000h ; movss	dword ptr [ebx + 0xab4], xmm0
 db 08Bh,083h,0D8h,00Ah,000h,000h ; mov	eax, dword ptr [ebx + 0xad8]
 db 003h,004h,024h ; add	eax, dword ptr [esp]
 db 083h,0F8h,05Fh ; cmp	eax, 0x5f
 db 077h,00Ch ; ja	0x2aa <_vsq_run+0x2aa>
 db 0C1h,0E0h,004h ; shl	eax, 0x4
 db 08Dh,034h,090h ; lea	esi, [eax + 4*edx]
 db 003h,0B3h,0E0h,00Ah,000h,000h ; add	esi, dword ptr [ebx + 0xae0]
 db 0F3h,00Fh,010h,006h ; movss	xmm0, dword ptr [esi]
 db 08Bh,074h,024h,03Ch ; mov	esi, dword ptr [esp + 0x3c]
 db 0F3h,00Fh,011h,083h,0B8h,00Ah,000h,000h ; movss	dword ptr [ebx + 0xab8], xmm0
 db 08Bh,083h,0DCh,00Ah,000h,000h ; mov	eax, dword ptr [ebx + 0xadc]
 db 003h,004h,024h ; add	eax, dword ptr [esp]
 db 083h,0F8h,05Fh ; cmp	eax, 0x5f
 db 077h,00Ch ; ja	0x2d4 <_vsq_run+0x2d4>
 db 0C1h,0E0h,004h ; shl	eax, 0x4
 db 08Dh,034h,090h ; lea	esi, [eax + 4*edx]
 db 003h,0B3h,0E0h,00Ah,000h,000h ; add	esi, dword ptr [ebx + 0xae0]
 db 0F3h,00Fh,010h,006h ; movss	xmm0, dword ptr [esi]
 db 08Bh,074h,024h,050h ; mov	esi, dword ptr [esp + 0x50]
 db 0F3h,00Fh,011h,083h,0BCh,00Ah,000h,000h ; movss	dword ptr [ebx + 0xabc], xmm0
 db 00Fh,028h,083h,0B0h,00Ah,000h,000h ; movaps	xmm0, xmmword ptr [ebx + 0xab0]
 db 08Bh,05Ch,024h,060h ; mov	ebx, dword ptr [esp + 0x60]
 db 085h,0DBh ; test	ebx, ebx
 db 075h,039h ; jne	0x32c <_vsq_run+0x32c>
 db 0E9h,0CAh,0FEh,0FFh,0FFh ; jmp	0x1c2 <_vsq_run+0x1c2>
 db 08Bh,045h,008h ; mov	eax, dword ptr [ebp + 0x8]
 db 00Fh,05Bh,080h,0D0h,00Ah,000h,000h ; cvtdq2ps	xmm0, xmmword ptr [eax + 0xad0]
 db 085h,0DBh ; test	ebx, ebx
 db 075h,026h ; jne	0x32c <_vsq_run+0x32c>
 db 0E9h,0B7h,0FEh,0FFh,0FFh ; jmp	0x1c2 <_vsq_run+0x1c2>
 db 08Bh,045h,008h ; mov	eax, dword ptr [ebp + 0x8]
 db 00Bh,094h,024h,040h,001h,000h,000h ; or	edx, dword ptr [esp + 0x140]
 db 08Bh,080h,0E0h,00Ah,000h,000h ; mov	eax, dword ptr [eax + 0xae0]
 db 0F3h,00Fh,010h,004h,090h ; movss	xmm0, dword ptr [eax + 4*edx]
 db 00Fh,0C6h,0C0h,000h ; shufps	xmm0, xmm0, 0x0
 db 085h,0DBh ; test	ebx, ebx
 db 00Fh,084h,096h,0FEh,0FFh,0FFh ; je	0x1c2 <_vsq_run+0x1c2>
 db 08Bh,045h,008h ; mov	eax, dword ptr [ebp + 0x8]
 db 00Fh,057h,080h,050h,00Ah,000h,000h ; xorps	xmm0, xmmword ptr [eax + 0xa50]
 db 0E9h,087h,0FEh,0FFh,0FFh ; jmp	0x1c2 <_vsq_run+0x1c2>
 db 08Dh,044h,00Ah,010h ; lea	eax, [edx + ecx + 0x10]
 db 08Bh,07Ch,00Ah,020h ; mov	edi, dword ptr [edx + ecx + 0x20]
 db 08Bh,074h,00Ah,010h ; mov	esi, dword ptr [edx + ecx + 0x10]
 db 089h,044h,024h,050h ; mov	dword ptr [esp + 0x50], eax
 db 08Bh,044h,00Ah,014h ; mov	eax, dword ptr [edx + ecx + 0x14]
 db 08Bh,04Ch,00Ah,01Ch ; mov	ecx, dword ptr [edx + ecx + 0x1c]
 db 089h,07Ch,024h,060h ; mov	dword ptr [esp + 0x60], edi
 db 089h,04Ch,024h,020h ; mov	dword ptr [esp + 0x20], ecx
 db 089h,004h,024h ; mov	dword ptr [esp], eax
 db 08Dh,004h,085h,000h,000h,000h,000h ; lea	eax, [4*eax]
 db 031h,0C9h ; xor	ecx, ecx
 db 089h,084h,024h,040h,001h,000h,000h ; mov	dword ptr [esp + 0x140], eax
 db 0EBh,014h ; jmp	0x384 <_vsq_run+0x384>
 db 00Fh,029h,084h,0CCh,0B0h,000h,000h,000h ; movaps	xmmword ptr [esp + 8*ecx + 0xb0], xmm0
 db 083h,0C1h,002h ; add	ecx, 0x2
 db 083h,0F9h,008h ; cmp	ecx, 0x8
 db 00Fh,084h,001h,004h,000h,000h ; je	0x785 <_vsq_run+0x785>
 db 089h,0F8h ; mov	eax, edi
 db 0D3h,0E8h ; shr	eax, cl
 db 083h,0E0h,003h ; and	eax, 0x3
 db 083h,0FEh,002h ; cmp	esi, 0x2
 db 074h,04Bh ; je	0x3db <_vsq_run+0x3db>
 db 083h,0FEh,001h ; cmp	esi, 0x1
 db 074h,025h ; je	0x3ba <_vsq_run+0x3ba>
 db 085h,0F6h ; test	esi, esi
 db 00Fh,085h,00Bh,001h,000h,000h ; jne	0x4a8 <_vsq_run+0x4a8>
 db 08Bh,014h,024h ; mov	edx, dword ptr [esp]
 db 0C1h,0E0h,004h ; shl	eax, 0x4
 db 0C1h,0E2h,006h ; shl	edx, 0x6
 db 08Dh,014h,01Ah ; lea	edx, [edx + ebx]
 db 00Fh,028h,004h,010h ; movaps	xmm0, xmmword ptr [eax + edx]
 db 083h,07Ch,024h,020h,000h ; cmp	dword ptr [esp + 0x20], 0x0
 db 00Fh,085h,024h,001h,000h,000h ; jne	0x4dc <_vsq_run+0x4dc>
 db 0EBh,0B6h ; jmp	0x370 <_vsq_run+0x370>
 db 08Bh,014h,024h ; mov	edx, dword ptr [esp]
 db 0C1h,0E0h,004h ; shl	eax, 0x4
 db 0C1h,0E2h,006h ; shl	edx, 0x6
 db 08Dh,014h,01Ah ; lea	edx, [edx + ebx]
 db 00Fh,028h,084h,010h,000h,003h,000h,000h ; movaps	xmm0, xmmword ptr [eax + edx + 0x300]
 db 083h,07Ch,024h,020h,000h ; cmp	dword ptr [esp + 0x20], 0x0
 db 00Fh,085h,003h,001h,000h,000h ; jne	0x4dc <_vsq_run+0x4dc>
 db 0EBh,095h ; jmp	0x370 <_vsq_run+0x370>
 db 08Bh,054h,024h,050h ; mov	edx, dword ptr [esp + 0x50]
 db 083h,07Ah,008h,000h ; cmp	dword ptr [edx + 0x8], 0x0
 db 00Fh,084h,0D2h,000h,000h,000h ; je	0x4bb <_vsq_run+0x4bb>
 db 08Bh,093h,0D0h,00Ah,000h,000h ; mov	edx, dword ptr [ebx + 0xad0]
 db 08Bh,07Ch,024h,048h ; mov	edi, dword ptr [esp + 0x48]
 db 003h,014h,024h ; add	edx, dword ptr [esp]
 db 083h,0FAh,060h ; cmp	edx, 0x60
 db 073h,00Ch ; jae	0x407 <_vsq_run+0x407>
 db 0C1h,0E2h,004h ; shl	edx, 0x4
 db 08Dh,03Ch,082h ; lea	edi, [edx + 4*eax]
 db 003h,0BBh,0E0h,00Ah,000h,000h ; add	edi, dword ptr [ebx + 0xae0]
 db 0F3h,00Fh,010h,007h ; movss	xmm0, dword ptr [edi]
 db 08Bh,07Ch,024h,044h ; mov	edi, dword ptr [esp + 0x44]
 db 0F3h,00Fh,011h,083h,0B0h,00Ah,000h,000h ; movss	dword ptr [ebx + 0xab0], xmm0
 db 08Bh,093h,0D4h,00Ah,000h,000h ; mov	edx, dword ptr [ebx + 0xad4]
 db 003h,014h,024h ; add	edx, dword ptr [esp]
 db 083h,0FAh,05Fh ; cmp	edx, 0x5f
 db 077h,00Ch ; ja	0x431 <_vsq_run+0x431>
 db 0C1h,0E2h,004h ; shl	edx, 0x4
 db 08Dh,03Ch,082h ; lea	edi, [edx + 4*eax]
 db 003h,0BBh,0E0h,00Ah,000h,000h ; add	edi, dword ptr [ebx + 0xae0]
 db 0F3h,00Fh,010h,007h ; movss	xmm0, dword ptr [edi]
 db 08Bh,07Ch,024h,040h ; mov	edi, dword ptr [esp + 0x40]
 db 0F3h,00Fh,011h,083h,0B4h,00Ah,000h,000h ; movss	dword ptr [ebx + 0xab4], xmm0
 db 08Bh,093h,0D8h,00Ah,000h,000h ; mov	edx, dword ptr [ebx + 0xad8]
 db 003h,014h,024h ; add	edx, dword ptr [esp]
 db 083h,0FAh,05Fh ; cmp	edx, 0x5f
 db 077h,00Ch ; ja	0x45b <_vsq_run+0x45b>
 db 0C1h,0E2h,004h ; shl	edx, 0x4
 db 08Dh,03Ch,082h ; lea	edi, [edx + 4*eax]
 db 003h,0BBh,0E0h,00Ah,000h,000h ; add	edi, dword ptr [ebx + 0xae0]
 db 0F3h,00Fh,010h,007h ; movss	xmm0, dword ptr [edi]
 db 08Bh,07Ch,024h,03Ch ; mov	edi, dword ptr [esp + 0x3c]
 db 0F3h,00Fh,011h,083h,0B8h,00Ah,000h,000h ; movss	dword ptr [ebx + 0xab8], xmm0
 db 08Bh,093h,0DCh,00Ah,000h,000h ; mov	edx, dword ptr [ebx + 0xadc]
 db 003h,014h,024h ; add	edx, dword ptr [esp]
 db 083h,0FAh,05Fh ; cmp	edx, 0x5f
 db 077h,00Ch ; ja	0x485 <_vsq_run+0x485>
 db 0C1h,0E2h,004h ; shl	edx, 0x4
 db 08Dh,03Ch,082h ; lea	edi, [edx + 4*eax]
 db 003h,0BBh,0E0h,00Ah,000h,000h ; add	edi, dword ptr [ebx + 0xae0]
 db 0F3h,00Fh,010h,007h ; movss	xmm0, dword ptr [edi]
 db 08Bh,07Ch,024h,060h ; mov	edi, dword ptr [esp + 0x60]
 db 0F3h,00Fh,011h,083h,0BCh,00Ah,000h,000h ; movss	dword ptr [ebx + 0xabc], xmm0
 db 00Fh,028h,083h,0B0h,00Ah,000h,000h ; movaps	xmm0, xmmword ptr [ebx + 0xab0]
 db 083h,07Ch,024h,020h,000h ; cmp	dword ptr [esp + 0x20], 0x0
 db 075h,039h ; jne	0x4dc <_vsq_run+0x4dc>
 db 0E9h,0C8h,0FEh,0FFh,0FFh ; jmp	0x370 <_vsq_run+0x370>
 db 00Fh,05Bh,083h,0D0h,00Ah,000h,000h ; cvtdq2ps	xmm0, xmmword ptr [ebx + 0xad0]
 db 083h,07Ch,024h,020h,000h ; cmp	dword ptr [esp + 0x20], 0x0
 db 075h,026h ; jne	0x4dc <_vsq_run+0x4dc>
 db 0E9h,0B5h,0FEh,0FFh,0FFh ; jmp	0x370 <_vsq_run+0x370>
 db 08Bh,093h,0E0h,00Ah,000h,000h ; mov	edx, dword ptr [ebx + 0xae0]
 db 00Bh,084h,024h,040h,001h,000h,000h ; or	eax, dword ptr [esp + 0x140]
 db 0F3h,00Fh,010h,004h,082h ; movss	xmm0, dword ptr [edx + 4*eax]
 db 00Fh,0C6h,0C0h,000h ; shufps	xmm0, xmm0, 0x0
 db 083h,07Ch,024h,020h,000h ; cmp	dword ptr [esp + 0x20], 0x0
 db 00Fh,084h,094h,0FEh,0FFh,0FFh ; je	0x370 <_vsq_run+0x370>
 db 00Fh,057h,083h,050h,00Ah,000h,000h ; xorps	xmm0, xmmword ptr [ebx + 0xa50]
 db 0E9h,088h,0FEh,0FFh,0FFh ; jmp	0x370 <_vsq_run+0x370>
 db 031h,0C9h ; xor	ecx, ecx
 db 08Bh,084h,024h,0F0h,000h,000h,000h ; mov	eax, dword ptr [esp + 0xf0]
 db 00Fh,029h,04Ch,024h,070h ; movaps	xmmword ptr [esp + 0x70], xmm1
 db 00Fh,029h,08Ch,024h,080h,000h,000h,000h ; movaps	xmmword ptr [esp + 0x80], xmm1
 db 00Fh,029h,08Ch,024h,090h,000h,000h,000h ; movaps	xmmword ptr [esp + 0x90], xmm1
 db 00Fh,029h,08Ch,024h,0A0h,000h,000h,000h ; movaps	xmmword ptr [esp + 0xa0], xmm1
 db 08Bh,05Ch,024h,018h ; mov	ebx, dword ptr [esp + 0x18]
 db 00Fh,028h,09Ch,024h,0B0h,000h,000h,000h ; movaps	xmm3, xmmword ptr [esp + 0xb0]
 db 00Fh,028h,0A4h,024h,0C0h,000h,000h,000h ; movaps	xmm4, xmmword ptr [esp + 0xc0]
 db 00Fh,028h,0ACh,024h,0D0h,000h,000h,000h ; movaps	xmm5, xmmword ptr [esp + 0xd0]
 db 083h,0F8h,018h ; cmp	eax, 0x18
 db 00Fh,094h,0C1h ; sete	cl
 db 083h,0E0h,01Dh ; and	eax, 0x1d
 db 083h,0F1h,003h ; xor	ecx, 0x3
 db 083h,0F8h,014h ; cmp	eax, 0x14
 db 0B8h,004h,000h,000h,000h ; mov	eax, 0x4
 db 00Fh,044h,0C8h ; cmove	ecx, eax
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 083h,0BCh,024h,050h,001h,000h,000h,014h ; cmp	dword ptr [esp + 0x150], 0x14
 db 08Bh,074h,003h,028h ; mov	esi, dword ptr [ebx + eax + 0x28]
 db 08Bh,07Ch,003h,030h ; mov	edi, dword ptr [ebx + eax + 0x30]
 db 08Bh,054h,003h,024h ; mov	edx, dword ptr [ebx + eax + 0x24]
 db 089h,08Ch,024h,040h,001h,000h,000h ; mov	dword ptr [esp + 0x140], ecx
 db 089h,0B4h,024h,050h,001h,000h,000h ; mov	dword ptr [esp + 0x150], esi
 db 08Bh,074h,003h,034h ; mov	esi, dword ptr [ebx + eax + 0x34]
 db 08Dh,044h,003h,02Ch ; lea	eax, [ebx + eax + 0x2c]
 db 089h,03Ch,024h ; mov	dword ptr [esp], edi
 db 089h,044h,024h,050h ; mov	dword ptr [esp + 0x50], eax
 db 089h,074h,024h,060h ; mov	dword ptr [esp + 0x60], esi
 db 00Fh,085h,072h,002h,000h,000h ; jne	0x7f2 <_vsq_run+0x7f2>
 db 031h,0C9h ; xor	ecx, ecx
 db 00Fh,028h,0B4h,024h,0E0h,000h,000h,000h ; movaps	xmm6, xmmword ptr [esp + 0xe0]
 db 08Bh,05Dh,008h ; mov	ebx, dword ptr [ebp + 0x8]
 db 0EBh,054h ; jmp	0x5e3 <_vsq_run+0x5e3>
 db 00Fh,028h,084h,024h,000h,001h,000h,000h ; movaps	xmm0, xmmword ptr [esp + 0x100]
 db 00Fh,028h,08Ch,024h,010h,001h,000h,000h ; movaps	xmm1, xmmword ptr [esp + 0x110]
 db 00Fh,028h,094h,024h,020h,001h,000h,000h ; movaps	xmm2, xmmword ptr [esp + 0x120]
 db 08Bh,08Ch,024h,090h,001h,000h,000h ; mov	ecx, dword ptr [esp + 0x190]
 db 00Fh,059h,0C3h ; mulps	xmm0, xmm3
 db 00Fh,059h,0CCh ; mulps	xmm1, xmm4
 db 00Fh,059h,0D5h ; mulps	xmm2, xmm5
 db 089h,0C8h ; mov	eax, ecx
 db 041h ; inc	ecx
 db 0C1h,0E0h,004h ; shl	eax, 0x4
 db 03Bh,08Ch,024h,040h,001h,000h,000h ; cmp	ecx, dword ptr [esp + 0x140]
 db 00Fh,058h,0C8h ; addps	xmm1, xmm0
 db 00Fh,028h,084h,024h,030h,001h,000h,000h ; movaps	xmm0, xmmword ptr [esp + 0x130]
 db 00Fh,059h,0C6h ; mulps	xmm0, xmm6
 db 00Fh,058h,0D1h ; addps	xmm2, xmm1
 db 00Fh,058h,0C2h ; addps	xmm0, xmm2
 db 00Fh,029h,044h,004h,070h ; movaps	xmmword ptr [esp + eax + 0x70], xmm0
 db 00Fh,084h,063h,00Eh,000h,000h ; je	0x1446 <_vsq_run+0x1446>
 db 08Bh,084h,024h,050h,001h,000h,000h ; mov	eax, dword ptr [esp + 0x150]
 db 089h,08Ch,024h,090h,001h,000h,000h ; mov	dword ptr [esp + 0x190], ecx
 db 001h,0C8h ; add	eax, ecx
 db 031h,0C9h ; xor	ecx, ecx
 db 089h,044h,024h,020h ; mov	dword ptr [esp + 0x20], eax
 db 08Dh,004h,085h,000h,000h,000h,000h ; lea	eax, [4*eax]
 db 089h,084h,024h,0F0h,000h,000h,000h ; mov	dword ptr [esp + 0xf0], eax
 db 0EBh,014h ; jmp	0x61d <_vsq_run+0x61d>
 db 00Fh,029h,084h,0CCh,000h,001h,000h,000h ; movaps	xmmword ptr [esp + 8*ecx + 0x100], xmm0
 db 083h,0C1h,002h ; add	ecx, 0x2
 db 083h,0F9h,008h ; cmp	ecx, 0x8
 db 00Fh,084h,072h,0FFh,0FFh,0FFh ; je	0x58f <_vsq_run+0x58f>
 db 089h,0F7h ; mov	edi, esi
 db 0D3h,0EFh ; shr	edi, cl
 db 083h,0E7h,003h ; and	edi, 0x3
 db 083h,0FAh,002h ; cmp	edx, 0x2
 db 074h,04Bh ; je	0x674 <_vsq_run+0x674>
 db 083h,0FAh,001h ; cmp	edx, 0x1
 db 074h,025h ; je	0x653 <_vsq_run+0x653>
 db 085h,0D2h ; test	edx, edx
 db 00Fh,085h,011h,001h,000h,000h ; jne	0x747 <_vsq_run+0x747>
 db 08Bh,044h,024h,020h ; mov	eax, dword ptr [esp + 0x20]
 db 0C1h,0E7h,004h ; shl	edi, 0x4
 db 0C1h,0E0h,006h ; shl	eax, 0x6
 db 08Dh,004h,018h ; lea	eax, [eax + ebx]
 db 00Fh,028h,004h,007h ; movaps	xmm0, xmmword ptr [edi + eax]
 db 083h,03Ch,024h,000h ; cmp	dword ptr [esp], 0x0
 db 00Fh,085h,028h,001h,000h,000h ; jne	0x779 <_vsq_run+0x779>
 db 0EBh,0B6h ; jmp	0x609 <_vsq_run+0x609>
 db 08Bh,044h,024h,020h ; mov	eax, dword ptr [esp + 0x20]
 db 0C1h,0E7h,004h ; shl	edi, 0x4
 db 0C1h,0E0h,006h ; shl	eax, 0x6
 db 08Dh,004h,018h ; lea	eax, [eax + ebx]
 db 00Fh,028h,084h,007h,000h,003h,000h,000h ; movaps	xmm0, xmmword ptr [edi + eax + 0x300]
 db 083h,03Ch,024h,000h ; cmp	dword ptr [esp], 0x0
 db 00Fh,085h,007h,001h,000h,000h ; jne	0x779 <_vsq_run+0x779>
 db 0EBh,095h ; jmp	0x609 <_vsq_run+0x609>
 db 08Bh,044h,024h,050h ; mov	eax, dword ptr [esp + 0x50]
 db 083h,038h,000h ; cmp	dword ptr [eax], 0x0
 db 00Fh,084h,0D8h,000h,000h,000h ; je	0x759 <_vsq_run+0x759>
 db 089h,0DEh ; mov	esi, ebx
 db 08Bh,09Bh,0D0h,00Ah,000h,000h ; mov	ebx, dword ptr [ebx + 0xad0]
 db 08Bh,044h,024h,048h ; mov	eax, dword ptr [esp + 0x48]
 db 003h,05Ch,024h,020h ; add	ebx, dword ptr [esp + 0x20]
 db 083h,0FBh,060h ; cmp	ebx, 0x60
 db 073h,00Ch ; jae	0x6a2 <_vsq_run+0x6a2>
 db 0C1h,0E3h,004h ; shl	ebx, 0x4
 db 08Dh,004h,0BBh ; lea	eax, [ebx + 4*edi]
 db 003h,086h,0E0h,00Ah,000h,000h ; add	eax, dword ptr [esi + 0xae0]
 db 0F3h,00Fh,010h,000h ; movss	xmm0, dword ptr [eax]
 db 08Bh,044h,024h,044h ; mov	eax, dword ptr [esp + 0x44]
 db 0F3h,00Fh,011h,086h,0B0h,00Ah,000h,000h ; movss	dword ptr [esi + 0xab0], xmm0
 db 08Bh,09Eh,0D4h,00Ah,000h,000h ; mov	ebx, dword ptr [esi + 0xad4]
 db 003h,05Ch,024h,020h ; add	ebx, dword ptr [esp + 0x20]
 db 083h,0FBh,05Fh ; cmp	ebx, 0x5f
 db 077h,00Ch ; ja	0x6cd <_vsq_run+0x6cd>
 db 0C1h,0E3h,004h ; shl	ebx, 0x4
 db 08Dh,004h,0BBh ; lea	eax, [ebx + 4*edi]
 db 003h,086h,0E0h,00Ah,000h,000h ; add	eax, dword ptr [esi + 0xae0]
 db 0F3h,00Fh,010h,000h ; movss	xmm0, dword ptr [eax]
 db 08Bh,044h,024h,040h ; mov	eax, dword ptr [esp + 0x40]
 db 0F3h,00Fh,011h,086h,0B4h,00Ah,000h,000h ; movss	dword ptr [esi + 0xab4], xmm0
 db 08Bh,09Eh,0D8h,00Ah,000h,000h ; mov	ebx, dword ptr [esi + 0xad8]
 db 003h,05Ch,024h,020h ; add	ebx, dword ptr [esp + 0x20]
 db 083h,0FBh,05Fh ; cmp	ebx, 0x5f
 db 077h,00Ch ; ja	0x6f8 <_vsq_run+0x6f8>
 db 0C1h,0E3h,004h ; shl	ebx, 0x4
 db 08Dh,004h,0BBh ; lea	eax, [ebx + 4*edi]
 db 003h,086h,0E0h,00Ah,000h,000h ; add	eax, dword ptr [esi + 0xae0]
 db 0F3h,00Fh,010h,000h ; movss	xmm0, dword ptr [eax]
 db 08Bh,044h,024h,03Ch ; mov	eax, dword ptr [esp + 0x3c]
 db 0F3h,00Fh,011h,086h,0B8h,00Ah,000h,000h ; movss	dword ptr [esi + 0xab8], xmm0
 db 08Bh,09Eh,0DCh,00Ah,000h,000h ; mov	ebx, dword ptr [esi + 0xadc]
 db 003h,05Ch,024h,020h ; add	ebx, dword ptr [esp + 0x20]
 db 083h,0FBh,05Fh ; cmp	ebx, 0x5f
 db 077h,00Ch ; ja	0x723 <_vsq_run+0x723>
 db 0C1h,0E3h,004h ; shl	ebx, 0x4
 db 08Dh,004h,0BBh ; lea	eax, [ebx + 4*edi]
 db 003h,086h,0E0h,00Ah,000h,000h ; add	eax, dword ptr [esi + 0xae0]
 db 0F3h,00Fh,010h,000h ; movss	xmm0, dword ptr [eax]
 db 089h,0F3h ; mov	ebx, esi
 db 0F3h,00Fh,011h,086h,0BCh,00Ah,000h,000h ; movss	dword ptr [esi + 0xabc], xmm0
 db 00Fh,028h,086h,0B0h,00Ah,000h,000h ; movaps	xmm0, xmmword ptr [esi + 0xab0]
 db 08Bh,074h,024h,060h ; mov	esi, dword ptr [esp + 0x60]
 db 083h,03Ch,024h,000h ; cmp	dword ptr [esp], 0x0
 db 075h,037h ; jne	0x779 <_vsq_run+0x779>
 db 0E9h,0C2h,0FEh,0FFh,0FFh ; jmp	0x609 <_vsq_run+0x609>
 db 00Fh,05Bh,083h,0D0h,00Ah,000h,000h ; cvtdq2ps	xmm0, xmmword ptr [ebx + 0xad0]
 db 083h,03Ch,024h,000h ; cmp	dword ptr [esp], 0x0
 db 075h,025h ; jne	0x779 <_vsq_run+0x779>
 db 0E9h,0B0h,0FEh,0FFh,0FFh ; jmp	0x609 <_vsq_run+0x609>
 db 08Bh,083h,0E0h,00Ah,000h,000h ; mov	eax, dword ptr [ebx + 0xae0]
 db 00Bh,0BCh,024h,0F0h,000h,000h,000h ; or	edi, dword ptr [esp + 0xf0]
 db 0F3h,00Fh,010h,004h,0B8h ; movss	xmm0, dword ptr [eax + 4*edi]
 db 00Fh,0C6h,0C0h,000h ; shufps	xmm0, xmm0, 0x0
 db 083h,03Ch,024h,000h ; cmp	dword ptr [esp], 0x0
 db 00Fh,084h,090h,0FEh,0FFh,0FFh ; je	0x609 <_vsq_run+0x609>
 db 00Fh,057h,083h,050h,00Ah,000h,000h ; xorps	xmm0, xmmword ptr [ebx + 0xa50]
 db 0E9h,084h,0FEh,0FFh,0FFh ; jmp	0x609 <_vsq_run+0x609>
 db 08Bh,08Ch,024h,0F0h,000h,000h,000h ; mov	ecx, dword ptr [esp + 0xf0]
 db 083h,0F9h,006h ; cmp	ecx, 0x6
 db 00Fh,08Fh,048h,002h,000h,000h ; jg	0x9dd <_vsq_run+0x9dd>
 db 083h,0F9h,001h ; cmp	ecx, 0x1
 db 089h,0CAh ; mov	edx, ecx
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 08Bh,04Ch,024h,018h ; mov	ecx, dword ptr [esp + 0x18]
 db 00Fh,084h,0C0h,006h,000h,000h ; je	0xe68 <_vsq_run+0xe68>
 db 083h,0FAh,006h ; cmp	edx, 0x6
 db 00Fh,085h,028h,004h,000h,000h ; jne	0xbd9 <_vsq_run+0xbd9>
 db 00Fh,028h,09Ch,024h,0E0h,000h,000h,000h ; movaps	xmm3, xmmword ptr [esp + 0xe0]
 db 00Fh,028h,084h,024h,060h,001h,000h,000h ; movaps	xmm0, xmmword ptr [esp + 0x160]
 db 00Fh,05Eh,0C3h ; divps	xmm0, xmm3
 db 00Fh,0C2h,0D9h,000h ; cmpeqps	xmm3, xmm1
 db 00Fh,028h,0CBh ; movaps	xmm1, xmm3
 db 00Fh,054h,09Bh,060h,00Ah,000h,000h ; andps	xmm3, xmmword ptr [ebx + 0xa60]
 db 00Fh,055h,0C8h ; andnps	xmm1, xmm0
 db 00Fh,056h,0D9h ; orps	xmm3, xmm1
 db 00Fh,029h,05Ch,024h,070h ; movaps	xmmword ptr [esp + 0x70], xmm3
 db 00Fh,029h,09Ch,024h,080h,000h,000h,000h ; movaps	xmmword ptr [esp + 0x80], xmm3
 db 00Fh,029h,09Ch,024h,090h,000h,000h,000h ; movaps	xmmword ptr [esp + 0x90], xmm3
 db 0E9h,04Ch,00Ch,000h,000h ; jmp	0x143e <_vsq_run+0x143e>
 db 031h,0C9h ; xor	ecx, ecx
 db 08Bh,05Dh,008h ; mov	ebx, dword ptr [ebp + 0x8]
 db 0EBh,046h ; jmp	0x83f <_vsq_run+0x83f>
 db 00Fh,028h,084h,024h,000h,001h,000h,000h ; movaps	xmm0, xmmword ptr [esp + 0x100]
 db 00Fh,028h,08Ch,024h,010h,001h,000h,000h ; movaps	xmm1, xmmword ptr [esp + 0x110]
 db 00Fh,028h,094h,024h,020h,001h,000h,000h ; movaps	xmm2, xmmword ptr [esp + 0x120]
 db 08Bh,08Ch,024h,090h,001h,000h,000h ; mov	ecx, dword ptr [esp + 0x190]
 db 00Fh,059h,0C3h ; mulps	xmm0, xmm3
 db 00Fh,059h,0CCh ; mulps	xmm1, xmm4
 db 00Fh,059h,0D5h ; mulps	xmm2, xmm5
 db 089h,0C8h ; mov	eax, ecx
 db 041h ; inc	ecx
 db 0C1h,0E0h,004h ; shl	eax, 0x4
 db 03Bh,08Ch,024h,040h,001h,000h,000h ; cmp	ecx, dword ptr [esp + 0x140]
 db 00Fh,058h,0C8h ; addps	xmm1, xmm0
 db 00Fh,058h,0D1h ; addps	xmm2, xmm1
 db 00Fh,029h,054h,004h,070h ; movaps	xmmword ptr [esp + eax + 0x70], xmm2
 db 00Fh,084h,007h,00Ch,000h,000h ; je	0x1446 <_vsq_run+0x1446>
 db 08Bh,084h,024h,050h,001h,000h,000h ; mov	eax, dword ptr [esp + 0x150]
 db 089h,08Ch,024h,090h,001h,000h,000h ; mov	dword ptr [esp + 0x190], ecx
 db 001h,0C8h ; add	eax, ecx
 db 031h,0C9h ; xor	ecx, ecx
 db 089h,044h,024h,020h ; mov	dword ptr [esp + 0x20], eax
 db 08Dh,004h,085h,000h,000h,000h,000h ; lea	eax, [4*eax]
 db 089h,084h,024h,0F0h,000h,000h,000h ; mov	dword ptr [esp + 0xf0], eax
 db 0EBh,010h ; jmp	0x875 <_vsq_run+0x875>
 db 00Fh,029h,084h,0CCh,000h,001h,000h,000h ; movaps	xmmword ptr [esp + 8*ecx + 0x100], xmm0
 db 083h,0C1h,002h ; add	ecx, 0x2
 db 083h,0F9h,008h ; cmp	ecx, 0x8
 db 074h,084h ; je	0x7f9 <_vsq_run+0x7f9>
 db 089h,0F7h ; mov	edi, esi
 db 0D3h,0EFh ; shr	edi, cl
 db 083h,0E7h,003h ; and	edi, 0x3
 db 083h,0FAh,002h ; cmp	edx, 0x2
 db 074h,04Bh ; je	0x8cc <_vsq_run+0x8cc>
 db 083h,0FAh,001h ; cmp	edx, 0x1
 db 074h,025h ; je	0x8ab <_vsq_run+0x8ab>
 db 085h,0D2h ; test	edx, edx
 db 00Fh,085h,011h,001h,000h,000h ; jne	0x99f <_vsq_run+0x99f>
 db 08Bh,044h,024h,020h ; mov	eax, dword ptr [esp + 0x20]
 db 0C1h,0E7h,004h ; shl	edi, 0x4
 db 0C1h,0E0h,006h ; shl	eax, 0x6
 db 08Dh,004h,018h ; lea	eax, [eax + ebx]
 db 00Fh,028h,004h,007h ; movaps	xmm0, xmmword ptr [edi + eax]
 db 083h,03Ch,024h,000h ; cmp	dword ptr [esp], 0x0
 db 00Fh,085h,028h,001h,000h,000h ; jne	0x9d1 <_vsq_run+0x9d1>
 db 0EBh,0BAh ; jmp	0x865 <_vsq_run+0x865>
 db 08Bh,044h,024h,020h ; mov	eax, dword ptr [esp + 0x20]
 db 0C1h,0E7h,004h ; shl	edi, 0x4
 db 0C1h,0E0h,006h ; shl	eax, 0x6
 db 08Dh,004h,018h ; lea	eax, [eax + ebx]
 db 00Fh,028h,084h,007h,000h,003h,000h,000h ; movaps	xmm0, xmmword ptr [edi + eax + 0x300]
 db 083h,03Ch,024h,000h ; cmp	dword ptr [esp], 0x0
 db 00Fh,085h,007h,001h,000h,000h ; jne	0x9d1 <_vsq_run+0x9d1>
 db 0EBh,099h ; jmp	0x865 <_vsq_run+0x865>
 db 08Bh,044h,024h,050h ; mov	eax, dword ptr [esp + 0x50]
 db 083h,038h,000h ; cmp	dword ptr [eax], 0x0
 db 00Fh,084h,0D8h,000h,000h,000h ; je	0x9b1 <_vsq_run+0x9b1>
 db 089h,0DEh ; mov	esi, ebx
 db 08Bh,09Bh,0D0h,00Ah,000h,000h ; mov	ebx, dword ptr [ebx + 0xad0]
 db 08Bh,044h,024h,048h ; mov	eax, dword ptr [esp + 0x48]
 db 003h,05Ch,024h,020h ; add	ebx, dword ptr [esp + 0x20]
 db 083h,0FBh,060h ; cmp	ebx, 0x60
 db 073h,00Ch ; jae	0x8fa <_vsq_run+0x8fa>
 db 0C1h,0E3h,004h ; shl	ebx, 0x4
 db 08Dh,004h,0BBh ; lea	eax, [ebx + 4*edi]
 db 003h,086h,0E0h,00Ah,000h,000h ; add	eax, dword ptr [esi + 0xae0]
 db 0F3h,00Fh,010h,000h ; movss	xmm0, dword ptr [eax]
 db 08Bh,044h,024h,044h ; mov	eax, dword ptr [esp + 0x44]
 db 0F3h,00Fh,011h,086h,0B0h,00Ah,000h,000h ; movss	dword ptr [esi + 0xab0], xmm0
 db 08Bh,09Eh,0D4h,00Ah,000h,000h ; mov	ebx, dword ptr [esi + 0xad4]
 db 003h,05Ch,024h,020h ; add	ebx, dword ptr [esp + 0x20]
 db 083h,0FBh,05Fh ; cmp	ebx, 0x5f
 db 077h,00Ch ; ja	0x925 <_vsq_run+0x925>
 db 0C1h,0E3h,004h ; shl	ebx, 0x4
 db 08Dh,004h,0BBh ; lea	eax, [ebx + 4*edi]
 db 003h,086h,0E0h,00Ah,000h,000h ; add	eax, dword ptr [esi + 0xae0]
 db 0F3h,00Fh,010h,000h ; movss	xmm0, dword ptr [eax]
 db 08Bh,044h,024h,040h ; mov	eax, dword ptr [esp + 0x40]
 db 0F3h,00Fh,011h,086h,0B4h,00Ah,000h,000h ; movss	dword ptr [esi + 0xab4], xmm0
 db 08Bh,09Eh,0D8h,00Ah,000h,000h ; mov	ebx, dword ptr [esi + 0xad8]
 db 003h,05Ch,024h,020h ; add	ebx, dword ptr [esp + 0x20]
 db 083h,0FBh,05Fh ; cmp	ebx, 0x5f
 db 077h,00Ch ; ja	0x950 <_vsq_run+0x950>
 db 0C1h,0E3h,004h ; shl	ebx, 0x4
 db 08Dh,004h,0BBh ; lea	eax, [ebx + 4*edi]
 db 003h,086h,0E0h,00Ah,000h,000h ; add	eax, dword ptr [esi + 0xae0]
 db 0F3h,00Fh,010h,000h ; movss	xmm0, dword ptr [eax]
 db 08Bh,044h,024h,03Ch ; mov	eax, dword ptr [esp + 0x3c]
 db 0F3h,00Fh,011h,086h,0B8h,00Ah,000h,000h ; movss	dword ptr [esi + 0xab8], xmm0
 db 08Bh,09Eh,0DCh,00Ah,000h,000h ; mov	ebx, dword ptr [esi + 0xadc]
 db 003h,05Ch,024h,020h ; add	ebx, dword ptr [esp + 0x20]
 db 083h,0FBh,05Fh ; cmp	ebx, 0x5f
 db 077h,00Ch ; ja	0x97b <_vsq_run+0x97b>
 db 0C1h,0E3h,004h ; shl	ebx, 0x4
 db 08Dh,004h,0BBh ; lea	eax, [ebx + 4*edi]
 db 003h,086h,0E0h,00Ah,000h,000h ; add	eax, dword ptr [esi + 0xae0]
 db 0F3h,00Fh,010h,000h ; movss	xmm0, dword ptr [eax]
 db 089h,0F3h ; mov	ebx, esi
 db 0F3h,00Fh,011h,086h,0BCh,00Ah,000h,000h ; movss	dword ptr [esi + 0xabc], xmm0
 db 00Fh,028h,086h,0B0h,00Ah,000h,000h ; movaps	xmm0, xmmword ptr [esi + 0xab0]
 db 08Bh,074h,024h,060h ; mov	esi, dword ptr [esp + 0x60]
 db 083h,03Ch,024h,000h ; cmp	dword ptr [esp], 0x0
 db 075h,037h ; jne	0x9d1 <_vsq_run+0x9d1>
 db 0E9h,0C6h,0FEh,0FFh,0FFh ; jmp	0x865 <_vsq_run+0x865>
 db 00Fh,05Bh,083h,0D0h,00Ah,000h,000h ; cvtdq2ps	xmm0, xmmword ptr [ebx + 0xad0]
 db 083h,03Ch,024h,000h ; cmp	dword ptr [esp], 0x0
 db 075h,025h ; jne	0x9d1 <_vsq_run+0x9d1>
 db 0E9h,0B4h,0FEh,0FFh,0FFh ; jmp	0x865 <_vsq_run+0x865>
 db 08Bh,083h,0E0h,00Ah,000h,000h ; mov	eax, dword ptr [ebx + 0xae0]
 db 00Bh,0BCh,024h,0F0h,000h,000h,000h ; or	edi, dword ptr [esp + 0xf0]
 db 0F3h,00Fh,010h,004h,0B8h ; movss	xmm0, dword ptr [eax + 4*edi]
 db 00Fh,0C6h,0C0h,000h ; shufps	xmm0, xmm0, 0x0
 db 083h,03Ch,024h,000h ; cmp	dword ptr [esp], 0x0
 db 00Fh,084h,094h,0FEh,0FFh,0FFh ; je	0x865 <_vsq_run+0x865>
 db 00Fh,057h,083h,050h,00Ah,000h,000h ; xorps	xmm0, xmmword ptr [ebx + 0xa50]
 db 0E9h,088h,0FEh,0FFh,0FFh ; jmp	0x865 <_vsq_run+0x865>
 db 083h,0F9h,007h ; cmp	ecx, 0x7
 db 089h,0CAh ; mov	edx, ecx
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 08Bh,04Ch,024h,018h ; mov	ecx, dword ptr [esp + 0x18]
 db 00Fh,084h,0B4h,004h,000h,000h ; je	0xea4 <_vsq_run+0xea4>
 db 083h,0FAh,013h ; cmp	edx, 0x13
 db 00Fh,085h,0E0h,001h,000h,000h ; jne	0xbd9 <_vsq_run+0xbd9>
 db 00Fh,028h,09Ch,024h,0B0h,000h,000h,000h ; movaps	xmm3, xmmword ptr [esp + 0xb0]
 db 00Fh,028h,0BBh,050h,00Ah,000h,000h ; movaps	xmm7, xmmword ptr [ebx + 0xa50]
 db 00Fh,028h,0ACh,024h,0C0h,000h,000h,000h ; movaps	xmm5, xmmword ptr [esp + 0xc0]
 db 00Fh,028h,0B3h,090h,00Ah,000h,000h ; movaps	xmm6, xmmword ptr [ebx + 0xa90]
 db 0F3h,00Fh,05Bh,0C3h ; cvttps2dq	xmm0, xmm3
 db 00Fh,028h,0CBh ; movaps	xmm1, xmm3
 db 00Fh,028h,0D7h ; movaps	xmm2, xmm7
 db 00Fh,029h,05Ch,024h,020h ; movaps	xmmword ptr [esp + 0x20], xmm3
 db 00Fh,029h,074h,024h,050h ; movaps	xmmword ptr [esp + 0x50], xmm6
 db 00Fh,029h,03Ch,024h ; movaps	xmmword ptr [esp], xmm7
 db 00Fh,029h,0ACh,024h,0F0h,000h,000h,000h ; movaps	xmmword ptr [esp + 0xf0], xmm5
 db 00Fh,055h,0D3h ; andnps	xmm2, xmm3
 db 0F3h,00Fh,05Bh,0DDh ; cvttps2dq	xmm3, xmm5
 db 00Fh,0C2h,0F2h,002h ; cmpleps	xmm6, xmm2
 db 00Fh,028h,054h,024h,020h ; movaps	xmm2, xmmword ptr [esp + 0x20]
 db 00Fh,05Bh,0E0h ; cvtdq2ps	xmm4, xmm0
 db 00Fh,028h,083h,0A0h,00Ah,000h,000h ; movaps	xmm0, xmmword ptr [ebx + 0xaa0]
 db 00Fh,029h,044h,024h,060h ; movaps	xmmword ptr [esp + 0x60], xmm0
 db 00Fh,0C2h,0CCh,001h ; cmpltps	xmm1, xmm4
 db 00Fh,054h,0C8h ; andps	xmm1, xmm0
 db 00Fh,028h,0C7h ; movaps	xmm0, xmm7
 db 00Fh,055h,0FDh ; andnps	xmm7, xmm5
 db 00Fh,058h,0CCh ; addps	xmm1, xmm4
 db 00Fh,05Bh,0E3h ; cvtdq2ps	xmm4, xmm3
 db 00Fh,054h,0C2h ; andps	xmm0, xmm2
 db 00Fh,054h,0D6h ; andps	xmm2, xmm6
 db 00Fh,028h,09Ch,024h,0E0h,000h,000h,000h ; movaps	xmm3, xmmword ptr [esp + 0xe0]
 db 00Fh,029h,0BCh,024h,050h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x150], xmm7
 db 00Fh,056h,0C1h ; orps	xmm0, xmm1
 db 00Fh,0C2h,0ECh,001h ; cmpltps	xmm5, xmm4
 db 00Fh,055h,0F0h ; andnps	xmm6, xmm0
 db 00Fh,028h,084h,024h,0D0h,000h,000h,000h ; movaps	xmm0, xmmword ptr [esp + 0xd0]
 db 00Fh,056h,0F2h ; orps	xmm6, xmm2
 db 0F3h,00Fh,05Bh,0C8h ; cvttps2dq	xmm1, xmm0
 db 00Fh,029h,084h,024h,040h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x140], xmm0
 db 00Fh,029h,0B4h,024h,090h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x190], xmm6
 db 0F3h,00Fh,05Bh,0F3h ; cvttps2dq	xmm6, xmm3
 db 00Fh,028h,0FDh ; movaps	xmm7, xmm5
 db 00Fh,028h,06Ch,024h,050h ; movaps	xmm5, xmmword ptr [esp + 0x50]
 db 00Fh,054h,07Ch,024h,060h ; andps	xmm7, xmmword ptr [esp + 0x60]
 db 00Fh,05Bh,0C1h ; cvtdq2ps	xmm0, xmm1
 db 00Fh,028h,0D5h ; movaps	xmm2, xmm5
 db 00Fh,028h,08Ch,024h,040h,001h,000h,000h ; movaps	xmm1, xmmword ptr [esp + 0x140]
 db 00Fh,058h,0FCh ; addps	xmm7, xmm4
 db 00Fh,05Bh,0F6h ; cvtdq2ps	xmm6, xmm6
 db 00Fh,028h,024h,024h ; movaps	xmm4, xmmword ptr [esp]
 db 00Fh,0C2h,094h,024h,050h,001h,000h,000h,002h ; cmpleps	xmm2, xmmword ptr [esp + 0x150]
 db 00Fh,055h,0E1h ; andnps	xmm4, xmm1
 db 00Fh,029h,0BCh,024h,0C0h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x1c0], xmm7
 db 00Fh,028h,0FDh ; movaps	xmm7, xmm5
 db 00Fh,028h,06Ch,024h,020h ; movaps	xmm5, xmmword ptr [esp + 0x20]
 db 00Fh,029h,084h,024h,0B0h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x1b0], xmm0
 db 00Fh,0C2h,0FCh,002h ; cmpleps	xmm7, xmm4
 db 00Fh,028h,0E1h ; movaps	xmm4, xmm1
 db 00Fh,05Ch,0ACh,024h,090h,001h,000h,000h ; subps	xmm5, xmmword ptr [esp + 0x190]
 db 00Fh,029h,0B4h,024h,050h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x150], xmm6
 db 00Fh,028h,08Ch,024h,0F0h,000h,000h,000h ; movaps	xmm1, xmmword ptr [esp + 0xf0]
 db 00Fh,0C2h,0E0h,001h ; cmpltps	xmm4, xmm0
 db 00Fh,028h,0C3h ; movaps	xmm0, xmm3
 db 00Fh,0C2h,0C6h,001h ; cmpltps	xmm0, xmm6
 db 00Fh,028h,034h,024h ; movaps	xmm6, xmmword ptr [esp]
 db 00Fh,054h,0F1h ; andps	xmm6, xmm1
 db 00Fh,054h,0CAh ; andps	xmm1, xmm2
 db 00Fh,056h,0B4h,024h,0C0h,001h,000h,000h ; orps	xmm6, xmmword ptr [esp + 0x1c0]
 db 00Fh,054h,064h,024h,060h ; andps	xmm4, xmmword ptr [esp + 0x60]
 db 00Fh,055h,0D6h ; andnps	xmm2, xmm6
 db 00Fh,028h,034h,024h ; movaps	xmm6, xmmword ptr [esp]
 db 00Fh,029h,06Ch,024h,020h ; movaps	xmmword ptr [esp + 0x20], xmm5
 db 00Fh,028h,06Ch,024h,050h ; movaps	xmm5, xmmword ptr [esp + 0x50]
 db 00Fh,058h,0A4h,024h,0B0h,001h,000h,000h ; addps	xmm4, xmmword ptr [esp + 0x1b0]
 db 00Fh,054h,044h,024h,060h ; andps	xmm0, xmmword ptr [esp + 0x60]
 db 00Fh,055h,0F3h ; andnps	xmm6, xmm3
 db 00Fh,056h,0D1h ; orps	xmm2, xmm1
 db 00Fh,028h,08Ch,024h,040h,001h,000h,000h ; movaps	xmm1, xmmword ptr [esp + 0x140]
 db 00Fh,058h,084h,024h,050h,001h,000h,000h ; addps	xmm0, xmmword ptr [esp + 0x150]
 db 00Fh,0C2h,0EEh,002h ; cmpleps	xmm5, xmm6
 db 00Fh,028h,0B4h,024h,0F0h,000h,000h,000h ; movaps	xmm6, xmmword ptr [esp + 0xf0]
 db 00Fh,05Ch,0F2h ; subps	xmm6, xmm2
 db 00Fh,028h,0D1h ; movaps	xmm2, xmm1
 db 00Fh,054h,0D7h ; andps	xmm2, xmm7
 db 00Fh,029h,06Ch,024h,050h ; movaps	xmmword ptr [esp + 0x50], xmm5
 db 00Fh,028h,02Ch,024h ; movaps	xmm5, xmmword ptr [esp]
 db 00Fh,054h,0E9h ; andps	xmm5, xmm1
 db 00Fh,056h,0ECh ; orps	xmm5, xmm4
 db 00Fh,028h,024h,024h ; movaps	xmm4, xmmword ptr [esp]
 db 00Fh,055h,0FDh ; andnps	xmm7, xmm5
 db 00Fh,054h,0E3h ; andps	xmm4, xmm3
 db 00Fh,028h,06Ch,024h,050h ; movaps	xmm5, xmmword ptr [esp + 0x50]
 db 00Fh,056h,0FAh ; orps	xmm7, xmm2
 db 00Fh,056h,0E0h ; orps	xmm4, xmm0
 db 00Fh,028h,0C3h ; movaps	xmm0, xmm3
 db 00Fh,05Ch,0CFh ; subps	xmm1, xmm7
 db 00Fh,028h,0E4h ; movaps	xmm4, xmm4
 db 00Fh,054h,0C5h ; andps	xmm0, xmm5
 db 00Fh,055h,0ECh ; andnps	xmm5, xmm4
 db 00Fh,056h,0E8h ; orps	xmm5, xmm0
 db 066h,00Fh,028h,044h,024h,020h ; movapd	xmm0, xmmword ptr [esp + 0x20]
 db 066h,00Fh,029h,044h,024h,070h ; movapd	xmmword ptr [esp + 0x70], xmm0
 db 00Fh,029h,0B4h,024h,080h,000h,000h,000h ; movaps	xmmword ptr [esp + 0x80], xmm6
 db 00Fh,05Ch,0DDh ; subps	xmm3, xmm5
 db 00Fh,029h,08Ch,024h,090h,000h,000h,000h ; movaps	xmmword ptr [esp + 0x90], xmm1
 db 0E9h,065h,008h,000h,000h ; jmp	0x143e <_vsq_run+0x143e>
 db 08Bh,07Ch,001h,034h ; mov	edi, dword ptr [ecx + eax + 0x34]
 db 08Bh,074h,001h,028h ; mov	esi, dword ptr [ecx + eax + 0x28]
 db 08Bh,054h,001h,024h ; mov	edx, dword ptr [ecx + eax + 0x24]
 db 089h,07Ch,024h,060h ; mov	dword ptr [esp + 0x60], edi
 db 08Bh,07Ch,001h,030h ; mov	edi, dword ptr [ecx + eax + 0x30]
 db 08Dh,044h,001h,02Ch ; lea	eax, [ecx + eax + 0x2c]
 db 089h,034h,024h ; mov	dword ptr [esp], esi
 db 031h,0C9h ; xor	ecx, ecx
 db 089h,07Ch,024h,020h ; mov	dword ptr [esp + 0x20], edi
 db 08Dh,03Ch,0B5h,000h,000h,000h,000h ; lea	edi, [4*esi]
 db 08Bh,074h,024h,060h ; mov	esi, dword ptr [esp + 0x60]
 db 089h,044h,024h,050h ; mov	dword ptr [esp + 0x50], eax
 db 089h,0BCh,024h,040h,001h,000h,000h ; mov	dword ptr [esp + 0x140], edi
 db 0EBh,014h ; jmp	0xc26 <_vsq_run+0xc26>
 db 00Fh,029h,084h,0CCh,000h,001h,000h,000h ; movaps	xmmword ptr [esp + 8*ecx + 0x100], xmm0
 db 083h,0C1h,002h ; add	ecx, 0x2
 db 083h,0F9h,008h ; cmp	ecx, 0x8
 db 00Fh,084h,067h,001h,000h,000h ; je	0xd8d <_vsq_run+0xd8d>
 db 089h,0F0h ; mov	eax, esi
 db 0D3h,0E8h ; shr	eax, cl
 db 083h,0E0h,003h ; and	eax, 0x3
 db 083h,0FAh,002h ; cmp	edx, 0x2
 db 074h,04Bh ; je	0xc7d <_vsq_run+0xc7d>
 db 083h,0FAh,001h ; cmp	edx, 0x1
 db 074h,025h ; je	0xc5c <_vsq_run+0xc5c>
 db 085h,0D2h ; test	edx, edx
 db 00Fh,085h,00Eh,001h,000h,000h ; jne	0xd4d <_vsq_run+0xd4d>
 db 08Bh,03Ch,024h ; mov	edi, dword ptr [esp]
 db 0C1h,0E0h,004h ; shl	eax, 0x4
 db 0C1h,0E7h,006h ; shl	edi, 0x6
 db 08Dh,03Ch,01Fh ; lea	edi, [edi + ebx]
 db 00Fh,028h,004h,038h ; movaps	xmm0, xmmword ptr [eax + edi]
 db 083h,07Ch,024h,020h,000h ; cmp	dword ptr [esp + 0x20], 0x0
 db 00Fh,085h,027h,001h,000h,000h ; jne	0xd81 <_vsq_run+0xd81>
 db 0EBh,0B6h ; jmp	0xc12 <_vsq_run+0xc12>
 db 08Bh,03Ch,024h ; mov	edi, dword ptr [esp]
 db 0C1h,0E0h,004h ; shl	eax, 0x4
 db 0C1h,0E7h,006h ; shl	edi, 0x6
 db 08Dh,03Ch,01Fh ; lea	edi, [edi + ebx]
 db 00Fh,028h,084h,038h,000h,003h,000h,000h ; movaps	xmm0, xmmword ptr [eax + edi + 0x300]
 db 083h,07Ch,024h,020h,000h ; cmp	dword ptr [esp + 0x20], 0x0
 db 00Fh,085h,006h,001h,000h,000h ; jne	0xd81 <_vsq_run+0xd81>
 db 0EBh,095h ; jmp	0xc12 <_vsq_run+0xc12>
 db 08Bh,07Ch,024h,050h ; mov	edi, dword ptr [esp + 0x50]
 db 083h,03Fh,000h ; cmp	dword ptr [edi], 0x0
 db 00Fh,084h,0D6h,000h,000h,000h ; je	0xd60 <_vsq_run+0xd60>
 db 089h,0DEh ; mov	esi, ebx
 db 08Bh,09Bh,0D0h,00Ah,000h,000h ; mov	ebx, dword ptr [ebx + 0xad0]
 db 08Bh,07Ch,024h,048h ; mov	edi, dword ptr [esp + 0x48]
 db 003h,01Ch,024h ; add	ebx, dword ptr [esp]
 db 083h,0FBh,060h ; cmp	ebx, 0x60
 db 073h,00Ch ; jae	0xcaa <_vsq_run+0xcaa>
 db 0C1h,0E3h,004h ; shl	ebx, 0x4
 db 08Dh,03Ch,083h ; lea	edi, [ebx + 4*eax]
 db 003h,0BEh,0E0h,00Ah,000h,000h ; add	edi, dword ptr [esi + 0xae0]
 db 0F3h,00Fh,010h,007h ; movss	xmm0, dword ptr [edi]
 db 08Bh,07Ch,024h,044h ; mov	edi, dword ptr [esp + 0x44]
 db 0F3h,00Fh,011h,086h,0B0h,00Ah,000h,000h ; movss	dword ptr [esi + 0xab0], xmm0
 db 08Bh,09Eh,0D4h,00Ah,000h,000h ; mov	ebx, dword ptr [esi + 0xad4]
 db 003h,01Ch,024h ; add	ebx, dword ptr [esp]
 db 083h,0FBh,05Fh ; cmp	ebx, 0x5f
 db 077h,00Ch ; ja	0xcd4 <_vsq_run+0xcd4>
 db 0C1h,0E3h,004h ; shl	ebx, 0x4
 db 08Dh,03Ch,083h ; lea	edi, [ebx + 4*eax]
 db 003h,0BEh,0E0h,00Ah,000h,000h ; add	edi, dword ptr [esi + 0xae0]
 db 0F3h,00Fh,010h,007h ; movss	xmm0, dword ptr [edi]
 db 08Bh,07Ch,024h,040h ; mov	edi, dword ptr [esp + 0x40]
 db 0F3h,00Fh,011h,086h,0B4h,00Ah,000h,000h ; movss	dword ptr [esi + 0xab4], xmm0
 db 08Bh,09Eh,0D8h,00Ah,000h,000h ; mov	ebx, dword ptr [esi + 0xad8]
 db 003h,01Ch,024h ; add	ebx, dword ptr [esp]
 db 083h,0FBh,05Fh ; cmp	ebx, 0x5f
 db 077h,00Ch ; ja	0xcfe <_vsq_run+0xcfe>
 db 0C1h,0E3h,004h ; shl	ebx, 0x4
 db 08Dh,03Ch,083h ; lea	edi, [ebx + 4*eax]
 db 003h,0BEh,0E0h,00Ah,000h,000h ; add	edi, dword ptr [esi + 0xae0]
 db 0F3h,00Fh,010h,007h ; movss	xmm0, dword ptr [edi]
 db 08Bh,07Ch,024h,03Ch ; mov	edi, dword ptr [esp + 0x3c]
 db 0F3h,00Fh,011h,086h,0B8h,00Ah,000h,000h ; movss	dword ptr [esi + 0xab8], xmm0
 db 08Bh,09Eh,0DCh,00Ah,000h,000h ; mov	ebx, dword ptr [esi + 0xadc]
 db 003h,01Ch,024h ; add	ebx, dword ptr [esp]
 db 083h,0FBh,05Fh ; cmp	ebx, 0x5f
 db 077h,00Ch ; ja	0xd28 <_vsq_run+0xd28>
 db 0C1h,0E3h,004h ; shl	ebx, 0x4
 db 08Dh,03Ch,083h ; lea	edi, [ebx + 4*eax]
 db 003h,0BEh,0E0h,00Ah,000h,000h ; add	edi, dword ptr [esi + 0xae0]
 db 0F3h,00Fh,010h,007h ; movss	xmm0, dword ptr [edi]
 db 089h,0F3h ; mov	ebx, esi
 db 0F3h,00Fh,011h,086h,0BCh,00Ah,000h,000h ; movss	dword ptr [esi + 0xabc], xmm0
 db 00Fh,028h,086h,0B0h,00Ah,000h,000h ; movaps	xmm0, xmmword ptr [esi + 0xab0]
 db 08Bh,074h,024h,060h ; mov	esi, dword ptr [esp + 0x60]
 db 083h,07Ch,024h,020h,000h ; cmp	dword ptr [esp + 0x20], 0x0
 db 075h,039h ; jne	0xd81 <_vsq_run+0xd81>
 db 0E9h,0C5h,0FEh,0FFh,0FFh ; jmp	0xc12 <_vsq_run+0xc12>
 db 00Fh,05Bh,083h,0D0h,00Ah,000h,000h ; cvtdq2ps	xmm0, xmmword ptr [ebx + 0xad0]
 db 083h,07Ch,024h,020h,000h ; cmp	dword ptr [esp + 0x20], 0x0
 db 075h,026h ; jne	0xd81 <_vsq_run+0xd81>
 db 0E9h,0B2h,0FEh,0FFh,0FFh ; jmp	0xc12 <_vsq_run+0xc12>
 db 08Bh,0BBh,0E0h,00Ah,000h,000h ; mov	edi, dword ptr [ebx + 0xae0]
 db 00Bh,084h,024h,040h,001h,000h,000h ; or	eax, dword ptr [esp + 0x140]
 db 0F3h,00Fh,010h,004h,087h ; movss	xmm0, dword ptr [edi + 4*eax]
 db 00Fh,0C6h,0C0h,000h ; shufps	xmm0, xmm0, 0x0
 db 083h,07Ch,024h,020h,000h ; cmp	dword ptr [esp + 0x20], 0x0
 db 00Fh,084h,091h,0FEh,0FFh,0FFh ; je	0xc12 <_vsq_run+0xc12>
 db 00Fh,057h,083h,050h,00Ah,000h,000h ; xorps	xmm0, xmmword ptr [ebx + 0xa50]
 db 0E9h,085h,0FEh,0FFh,0FFh ; jmp	0xc12 <_vsq_run+0xc12>
 db 08Bh,08Ch,024h,0F0h,000h,000h,000h ; mov	ecx, dword ptr [esp + 0xf0]
 db 083h,0F9h,008h ; cmp	ecx, 0x8
 db 00Fh,08Eh,06Dh,001h,000h,000h ; jle	0xf0a <_vsq_run+0xf0a>
 db 083h,0F9h,00Bh ; cmp	ecx, 0xb
 db 00Fh,08Fh,0CDh,001h,000h,000h ; jg	0xf73 <_vsq_run+0xf73>
 db 083h,0F9h,009h ; cmp	ecx, 0x9
 db 00Fh,084h,0BAh,005h,000h,000h ; je	0x1369 <_vsq_run+0x1369>
 db 083h,0F9h,00Ah ; cmp	ecx, 0xa
 db 00Fh,084h,0F5h,002h,000h,000h ; je	0x10ad <_vsq_run+0x10ad>
 db 083h,0F9h,00Bh ; cmp	ecx, 0xb
 db 00Fh,085h,065h,006h,000h,000h ; jne	0x1426 <_vsq_run+0x1426>
 db 00Fh,028h,084h,024h,000h,001h,000h,000h ; movaps	xmm0, xmmword ptr [esp + 0x100]
 db 00Fh,028h,094h,024h,0B0h,000h,000h,000h ; movaps	xmm2, xmmword ptr [esp + 0xb0]
 db 00Fh,028h,0ACh,024h,010h,001h,000h,000h ; movaps	xmm5, xmmword ptr [esp + 0x110]
 db 00Fh,028h,0B4h,024h,020h,001h,000h,000h ; movaps	xmm6, xmmword ptr [esp + 0x120]
 db 00Fh,028h,0A4h,024h,0C0h,000h,000h,000h ; movaps	xmm4, xmmword ptr [esp + 0xc0]
 db 00Fh,028h,0BCh,024h,0D0h,000h,000h,000h ; movaps	xmm7, xmmword ptr [esp + 0xd0]
 db 00Fh,028h,0C8h ; movaps	xmm1, xmm0
 db 00Fh,029h,02Ch,024h ; movaps	xmmword ptr [esp], xmm5
 db 00Fh,0C2h,0ECh,002h ; cmpleps	xmm5, xmm4
 db 00Fh,029h,074h,024h,020h ; movaps	xmmword ptr [esp + 0x20], xmm6
 db 00Fh,0C2h,0F7h,002h ; cmpleps	xmm6, xmm7
 db 00Fh,0C2h,0CAh,002h ; cmpleps	xmm1, xmm2
 db 00Fh,054h,0E5h ; andps	xmm4, xmm5
 db 00Fh,055h,02Ch,024h ; andnps	xmm5, xmmword ptr [esp]
 db 00Fh,054h,0FEh ; andps	xmm7, xmm6
 db 00Fh,055h,074h,024h,020h ; andnps	xmm6, xmmword ptr [esp + 0x20]
 db 00Fh,054h,0D1h ; andps	xmm2, xmm1
 db 00Fh,055h,0C8h ; andnps	xmm1, xmm0
 db 00Fh,028h,084h,024h,030h,001h,000h,000h ; movaps	xmm0, xmmword ptr [esp + 0x130]
 db 00Fh,056h,0ECh ; orps	xmm5, xmm4
 db 00Fh,056h,0F7h ; orps	xmm6, xmm7
 db 00Fh,029h,054h,024h,050h ; movaps	xmmword ptr [esp + 0x50], xmm2
 db 00Fh,028h,094h,024h,0E0h,000h,000h,000h ; movaps	xmm2, xmmword ptr [esp + 0xe0]
 db 00Fh,028h,0D8h ; movaps	xmm3, xmm0
 db 00Fh,0C2h,0DAh,002h ; cmpleps	xmm3, xmm2
 db 00Fh,056h,04Ch,024h,050h ; orps	xmm1, xmmword ptr [esp + 0x50]
 db 00Fh,029h,04Ch,024h,070h ; movaps	xmmword ptr [esp + 0x70], xmm1
 db 00Fh,029h,0ACh,024h,080h,000h,000h,000h ; movaps	xmmword ptr [esp + 0x80], xmm5
 db 00Fh,029h,0B4h,024h,090h,000h,000h,000h ; movaps	xmmword ptr [esp + 0x90], xmm6
 db 00Fh,054h,0D3h ; andps	xmm2, xmm3
 db 00Fh,055h,0D8h ; andnps	xmm3, xmm0
 db 00Fh,056h,0DAh ; orps	xmm3, xmm2
 db 0E9h,0D6h,005h,000h,000h ; jmp	0x143e <_vsq_run+0x143e>
 db 066h,00Fh,028h,084h,024h,0B0h,000h,000h,000h ; movapd	xmm0, xmmword ptr [esp + 0xb0]
 db 00Fh,028h,08Ch,024h,0C0h,000h,000h,000h ; movaps	xmm1, xmmword ptr [esp + 0xc0]
 db 00Fh,028h,09Ch,024h,0E0h,000h,000h,000h ; movaps	xmm3, xmmword ptr [esp + 0xe0]
 db 066h,00Fh,029h,044h,024h,070h ; movapd	xmmword ptr [esp + 0x70], xmm0
 db 00Fh,029h,08Ch,024h,080h,000h,000h,000h ; movaps	xmmword ptr [esp + 0x80], xmm1
 db 00Fh,028h,08Ch,024h,0D0h,000h,000h,000h ; movaps	xmm1, xmmword ptr [esp + 0xd0]
 db 00Fh,029h,08Ch,024h,090h,000h,000h,000h ; movaps	xmmword ptr [esp + 0x90], xmm1
 db 0E9h,09Ah,005h,000h,000h ; jmp	0x143e <_vsq_run+0x143e>
 db 066h,00Fh,06Fh,083h,050h,00Ah,000h,000h ; movdqa	xmm0, xmmword ptr [ebx + 0xa50]
 db 066h,00Fh,028h,09Ch,024h,0A0h,001h,000h,000h ; movapd	xmm3, xmmword ptr [esp + 0x1a0]
 db 066h,00Fh,0DFh,084h,024h,0E0h,000h,000h,000h ; pandn	xmm0, xmmword ptr [esp + 0xe0]
 db 066h,00Fh,028h,0D3h ; movapd	xmm2, xmm3
 db 066h,00Fh,028h,0E3h ; movapd	xmm4, xmm3
 db 00Fh,05Ah,0C8h ; cvtps2pd	xmm1, xmm0
 db 066h,00Fh,070h,0C0h,0EEh ; pshufd	xmm0, xmm0, 0xee
 db 00Fh,05Ah,0C0h ; cvtps2pd	xmm0, xmm0
 db 066h,00Fh,051h,0C9h ; sqrtpd	xmm1, xmm1
 db 066h,00Fh,051h,0C0h ; sqrtpd	xmm0, xmm0
 db 066h,00Fh,05Eh,0D1h ; divpd	xmm2, xmm1
 db 066h,00Fh,05Eh,0E0h ; divpd	xmm4, xmm0
 db 066h,00Fh,05Ah,0DAh ; cvtpd2ps	xmm3, xmm2
 db 066h,00Fh,05Ah,0C4h ; cvtpd2ps	xmm0, xmm4
 db 066h,00Fh,014h,0D8h ; unpcklpd	xmm3, xmm0
 db 066h,00Fh,029h,05Ch,024h,070h ; movapd	xmmword ptr [esp + 0x70], xmm3
 db 066h,00Fh,029h,09Ch,024h,080h,000h,000h,000h ; movapd	xmmword ptr [esp + 0x80], xmm3
 db 066h,00Fh,029h,09Ch,024h,090h,000h,000h,000h ; movapd	xmmword ptr [esp + 0x90], xmm3
 db 0E9h,034h,005h,000h,000h ; jmp	0x143e <_vsq_run+0x143e>
 db 083h,0F9h,003h ; cmp	ecx, 0x3
 db 089h,0CAh ; mov	edx, ecx
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 08Bh,04Ch,024h,018h ; mov	ecx, dword ptr [esp + 0x18]
 db 00Fh,08Eh,0B3h,000h,000h,000h ; jle	0xfd0 <_vsq_run+0xfd0>
 db 083h,0FAh,004h ; cmp	edx, 0x4
 db 00Fh,084h,015h,002h,000h,000h ; je	0x113b <_vsq_run+0x113b>
 db 083h,0FAh,005h ; cmp	edx, 0x5
 db 00Fh,084h,039h,001h,000h,000h ; je	0x1068 <_vsq_run+0x1068>
 db 083h,0FAh,008h ; cmp	edx, 0x8
 db 00Fh,085h,0EEh,004h,000h,000h ; jne	0x1426 <_vsq_run+0x1426>
 db 00Fh,028h,084h,024h,0B0h,000h,000h,000h ; movaps	xmm0, xmmword ptr [esp + 0xb0]
 db 00Fh,028h,08Ch,024h,0C0h,000h,000h,000h ; movaps	xmm1, xmmword ptr [esp + 0xc0]
 db 00Fh,028h,09Ch,024h,0D0h,000h,000h,000h ; movaps	xmm3, xmmword ptr [esp + 0xd0]
 db 00Fh,059h,084h,024h,000h,001h,000h,000h ; mulps	xmm0, xmmword ptr [esp + 0x100]
 db 00Fh,059h,08Ch,024h,010h,001h,000h,000h ; mulps	xmm1, xmmword ptr [esp + 0x110]
 db 00Fh,059h,09Ch,024h,020h,001h,000h,000h ; mulps	xmm3, xmmword ptr [esp + 0x120]
 db 00Fh,058h,0C8h ; addps	xmm1, xmm0
 db 00Fh,058h,0D9h ; addps	xmm3, xmm1
 db 0E9h,065h,0F8h,0FFh,0FFh ; jmp	0x7d8 <_vsq_run+0x7d8>
 db 083h,0F9h,00Ch ; cmp	ecx, 0xc
 db 00Fh,084h,03Bh,004h,000h,000h ; je	0x13b7 <_vsq_run+0x13b7>
 db 083h,0F9h,00Dh ; cmp	ecx, 0xd
 db 00Fh,084h,06Dh,001h,000h,000h ; je	0x10f2 <_vsq_run+0x10f2>
 db 083h,0F9h,011h ; cmp	ecx, 0x11
 db 00Fh,085h,098h,004h,000h,000h ; jne	0x1426 <_vsq_run+0x1426>
 db 00Fh,028h,084h,024h,0C0h,000h,000h,000h ; movaps	xmm0, xmmword ptr [esp + 0xc0]
 db 00Fh,028h,08Ch,024h,060h,001h,000h,000h ; movaps	xmm1, xmmword ptr [esp + 0x160]
 db 00Fh,028h,09Ch,024h,030h,001h,000h,000h ; movaps	xmm3, xmmword ptr [esp + 0x130]
 db 00Fh,059h,084h,024h,010h,001h,000h,000h ; mulps	xmm0, xmmword ptr [esp + 0x110]
 db 00Fh,029h,04Ch,024h,070h ; movaps	xmmword ptr [esp + 0x70], xmm1
 db 00Fh,028h,08Ch,024h,0D0h,000h,000h,000h ; movaps	xmm1, xmmword ptr [esp + 0xd0]
 db 00Fh,029h,084h,024h,080h,000h,000h,000h ; movaps	xmmword ptr [esp + 0x80], xmm0
 db 00Fh,029h,08Ch,024h,090h,000h,000h,000h ; movaps	xmmword ptr [esp + 0x90], xmm1
 db 0E9h,06Eh,004h,000h,000h ; jmp	0x143e <_vsq_run+0x143e>
 db 083h,0FAh,002h ; cmp	edx, 0x2
 db 074h,04Eh ; je	0x1023 <_vsq_run+0x1023>
 db 083h,0FAh,003h ; cmp	edx, 0x3
 db 00Fh,085h,048h,004h,000h,000h ; jne	0x1426 <_vsq_run+0x1426>
 db 00Fh,028h,084h,024h,0B0h,000h,000h,000h ; movaps	xmm0, xmmword ptr [esp + 0xb0]
 db 00Fh,028h,08Ch,024h,0C0h,000h,000h,000h ; movaps	xmm1, xmmword ptr [esp + 0xc0]
 db 00Fh,028h,094h,024h,0D0h,000h,000h,000h ; movaps	xmm2, xmmword ptr [esp + 0xd0]
 db 00Fh,028h,09Ch,024h,0E0h,000h,000h,000h ; movaps	xmm3, xmmword ptr [esp + 0xe0]
 db 00Fh,05Ch,084h,024h,000h,001h,000h,000h ; subps	xmm0, xmmword ptr [esp + 0x100]
 db 00Fh,05Ch,08Ch,024h,010h,001h,000h,000h ; subps	xmm1, xmmword ptr [esp + 0x110]
 db 00Fh,05Ch,094h,024h,020h,001h,000h,000h ; subps	xmm2, xmmword ptr [esp + 0x120]
 db 00Fh,05Ch,09Ch,024h,030h,001h,000h,000h ; subps	xmm3, xmmword ptr [esp + 0x130]
 db 0E9h,02Ch,003h,000h,000h ; jmp	0x134f <_vsq_run+0x134f>
 db 00Fh,028h,084h,024h,0B0h,000h,000h,000h ; movaps	xmm0, xmmword ptr [esp + 0xb0]
 db 00Fh,028h,08Ch,024h,0C0h,000h,000h,000h ; movaps	xmm1, xmmword ptr [esp + 0xc0]
 db 00Fh,028h,094h,024h,0D0h,000h,000h,000h ; movaps	xmm2, xmmword ptr [esp + 0xd0]
 db 00Fh,028h,09Ch,024h,0E0h,000h,000h,000h ; movaps	xmm3, xmmword ptr [esp + 0xe0]
 db 00Fh,058h,084h,024h,000h,001h,000h,000h ; addps	xmm0, xmmword ptr [esp + 0x100]
 db 00Fh,058h,08Ch,024h,010h,001h,000h,000h ; addps	xmm1, xmmword ptr [esp + 0x110]
 db 00Fh,058h,094h,024h,020h,001h,000h,000h ; addps	xmm2, xmmword ptr [esp + 0x120]
 db 00Fh,058h,09Ch,024h,030h,001h,000h,000h ; addps	xmm3, xmmword ptr [esp + 0x130]
 db 0E9h,0E7h,002h,000h,000h ; jmp	0x134f <_vsq_run+0x134f>
 db 00Fh,028h,084h,024h,0B0h,000h,000h,000h ; movaps	xmm0, xmmword ptr [esp + 0xb0]
 db 00Fh,028h,08Ch,024h,0C0h,000h,000h,000h ; movaps	xmm1, xmmword ptr [esp + 0xc0]
 db 00Fh,028h,094h,024h,0D0h,000h,000h,000h ; movaps	xmm2, xmmword ptr [esp + 0xd0]
 db 00Fh,028h,09Ch,024h,0E0h,000h,000h,000h ; movaps	xmm3, xmmword ptr [esp + 0xe0]
 db 00Fh,059h,084h,024h,000h,001h,000h,000h ; mulps	xmm0, xmmword ptr [esp + 0x100]
 db 00Fh,059h,08Ch,024h,010h,001h,000h,000h ; mulps	xmm1, xmmword ptr [esp + 0x110]
 db 00Fh,059h,094h,024h,020h,001h,000h,000h ; mulps	xmm2, xmmword ptr [esp + 0x120]
 db 00Fh,059h,09Ch,024h,030h,001h,000h,000h ; mulps	xmm3, xmmword ptr [esp + 0x130]
 db 0E9h,0A2h,002h,000h,000h ; jmp	0x134f <_vsq_run+0x134f>
 db 00Fh,028h,084h,024h,0B0h,000h,000h,000h ; movaps	xmm0, xmmword ptr [esp + 0xb0]
 db 00Fh,028h,08Ch,024h,0C0h,000h,000h,000h ; movaps	xmm1, xmmword ptr [esp + 0xc0]
 db 00Fh,028h,094h,024h,0D0h,000h,000h,000h ; movaps	xmm2, xmmword ptr [esp + 0xd0]
 db 00Fh,028h,09Ch,024h,0E0h,000h,000h,000h ; movaps	xmm3, xmmword ptr [esp + 0xe0]
 db 00Fh,05Dh,084h,024h,000h,001h,000h,000h ; minps	xmm0, xmmword ptr [esp + 0x100]
 db 00Fh,05Dh,08Ch,024h,010h,001h,000h,000h ; minps	xmm1, xmmword ptr [esp + 0x110]
 db 00Fh,05Dh,094h,024h,020h,001h,000h,000h ; minps	xmm2, xmmword ptr [esp + 0x120]
 db 00Fh,05Dh,09Ch,024h,030h,001h,000h,000h ; minps	xmm3, xmmword ptr [esp + 0x130]
 db 0E9h,05Dh,002h,000h,000h ; jmp	0x134f <_vsq_run+0x134f>
 db 00Fh,028h,08Ch,024h,000h,001h,000h,000h ; movaps	xmm1, xmmword ptr [esp + 0x100]
 db 00Fh,028h,084h,024h,010h,001h,000h,000h ; movaps	xmm0, xmmword ptr [esp + 0x110]
 db 00Fh,028h,094h,024h,020h,001h,000h,000h ; movaps	xmm2, xmmword ptr [esp + 0x120]
 db 00Fh,028h,09Ch,024h,030h,001h,000h,000h ; movaps	xmm3, xmmword ptr [esp + 0x130]
 db 00Fh,0C2h,08Ch,024h,0B0h,000h,000h,000h,002h ; cmpleps	xmm1, xmmword ptr [esp + 0xb0]
 db 00Fh,0C2h,084h,024h,0C0h,000h,000h,000h,002h ; cmpleps	xmm0, xmmword ptr [esp + 0xc0]
 db 00Fh,0C2h,094h,024h,0D0h,000h,000h,000h,002h ; cmpleps	xmm2, xmmword ptr [esp + 0xd0]
 db 00Fh,0C2h,09Ch,024h,0E0h,000h,000h,000h,002h ; cmpleps	xmm3, xmmword ptr [esp + 0xe0]
 db 0E9h,0C0h,002h,000h,000h ; jmp	0x13fb <_vsq_run+0x13fb>
 db 08Bh,07Ch,001h,048h ; mov	edi, dword ptr [ecx + eax + 0x48]
 db 08Bh,074h,001h,03Ch ; mov	esi, dword ptr [ecx + eax + 0x3c]
 db 08Bh,054h,001h,038h ; mov	edx, dword ptr [ecx + eax + 0x38]
 db 089h,07Ch,024h,060h ; mov	dword ptr [esp + 0x60], edi
 db 08Bh,07Ch,001h,044h ; mov	edi, dword ptr [ecx + eax + 0x44]
 db 08Dh,044h,001h,040h ; lea	eax, [ecx + eax + 0x40]
 db 089h,034h,024h ; mov	dword ptr [esp], esi
 db 031h,0C9h ; xor	ecx, ecx
 db 089h,07Ch,024h,020h ; mov	dword ptr [esp + 0x20], edi
 db 08Dh,03Ch,0B5h,000h,000h,000h,000h ; lea	edi, [4*esi]
 db 08Bh,074h,024h,060h ; mov	esi, dword ptr [esp + 0x60]
 db 089h,044h,024h,050h ; mov	dword ptr [esp + 0x50], eax
 db 089h,0BCh,024h,0F0h,000h,000h,000h ; mov	dword ptr [esp + 0xf0], edi
 db 0EBh,014h ; jmp	0x1188 <_vsq_run+0x1188>
 db 00Fh,029h,084h,0CCh,0D0h,001h,000h,000h ; movaps	xmmword ptr [esp + 8*ecx + 0x1d0], xmm0
 db 083h,0C1h,002h ; add	ecx, 0x2
 db 083h,0F9h,008h ; cmp	ecx, 0x8
 db 00Fh,084h,067h,001h,000h,000h ; je	0x12ef <_vsq_run+0x12ef>
 db 089h,0F0h ; mov	eax, esi
 db 0D3h,0E8h ; shr	eax, cl
 db 083h,0E0h,003h ; and	eax, 0x3
 db 083h,0FAh,002h ; cmp	edx, 0x2
 db 074h,04Bh ; je	0x11df <_vsq_run+0x11df>
 db 083h,0FAh,001h ; cmp	edx, 0x1
 db 074h,025h ; je	0x11be <_vsq_run+0x11be>
 db 085h,0D2h ; test	edx, edx
 db 00Fh,085h,00Eh,001h,000h,000h ; jne	0x12af <_vsq_run+0x12af>
 db 08Bh,03Ch,024h ; mov	edi, dword ptr [esp]
 db 0C1h,0E0h,004h ; shl	eax, 0x4
 db 0C1h,0E7h,006h ; shl	edi, 0x6
 db 08Dh,03Ch,01Fh ; lea	edi, [edi + ebx]
 db 00Fh,028h,004h,038h ; movaps	xmm0, xmmword ptr [eax + edi]
 db 083h,07Ch,024h,020h,000h ; cmp	dword ptr [esp + 0x20], 0x0
 db 00Fh,085h,027h,001h,000h,000h ; jne	0x12e3 <_vsq_run+0x12e3>
 db 0EBh,0B6h ; jmp	0x1174 <_vsq_run+0x1174>
 db 08Bh,03Ch,024h ; mov	edi, dword ptr [esp]
 db 0C1h,0E0h,004h ; shl	eax, 0x4
 db 0C1h,0E7h,006h ; shl	edi, 0x6
 db 08Dh,03Ch,01Fh ; lea	edi, [edi + ebx]
 db 00Fh,028h,084h,038h,000h,003h,000h,000h ; movaps	xmm0, xmmword ptr [eax + edi + 0x300]
 db 083h,07Ch,024h,020h,000h ; cmp	dword ptr [esp + 0x20], 0x0
 db 00Fh,085h,006h,001h,000h,000h ; jne	0x12e3 <_vsq_run+0x12e3>
 db 0EBh,095h ; jmp	0x1174 <_vsq_run+0x1174>
 db 08Bh,07Ch,024h,050h ; mov	edi, dword ptr [esp + 0x50]
 db 083h,03Fh,000h ; cmp	dword ptr [edi], 0x0
 db 00Fh,084h,0D6h,000h,000h,000h ; je	0x12c2 <_vsq_run+0x12c2>
 db 089h,0DEh ; mov	esi, ebx
 db 08Bh,09Bh,0D0h,00Ah,000h,000h ; mov	ebx, dword ptr [ebx + 0xad0]
 db 08Bh,07Ch,024h,048h ; mov	edi, dword ptr [esp + 0x48]
 db 003h,01Ch,024h ; add	ebx, dword ptr [esp]
 db 083h,0FBh,060h ; cmp	ebx, 0x60
 db 073h,00Ch ; jae	0x120c <_vsq_run+0x120c>
 db 0C1h,0E3h,004h ; shl	ebx, 0x4
 db 08Dh,03Ch,083h ; lea	edi, [ebx + 4*eax]
 db 003h,0BEh,0E0h,00Ah,000h,000h ; add	edi, dword ptr [esi + 0xae0]
 db 0F3h,00Fh,010h,007h ; movss	xmm0, dword ptr [edi]
 db 08Bh,07Ch,024h,044h ; mov	edi, dword ptr [esp + 0x44]
 db 0F3h,00Fh,011h,086h,0B0h,00Ah,000h,000h ; movss	dword ptr [esi + 0xab0], xmm0
 db 08Bh,09Eh,0D4h,00Ah,000h,000h ; mov	ebx, dword ptr [esi + 0xad4]
 db 003h,01Ch,024h ; add	ebx, dword ptr [esp]
 db 083h,0FBh,05Fh ; cmp	ebx, 0x5f
 db 077h,00Ch ; ja	0x1236 <_vsq_run+0x1236>
 db 0C1h,0E3h,004h ; shl	ebx, 0x4
 db 08Dh,03Ch,083h ; lea	edi, [ebx + 4*eax]
 db 003h,0BEh,0E0h,00Ah,000h,000h ; add	edi, dword ptr [esi + 0xae0]
 db 0F3h,00Fh,010h,007h ; movss	xmm0, dword ptr [edi]
 db 08Bh,07Ch,024h,040h ; mov	edi, dword ptr [esp + 0x40]
 db 0F3h,00Fh,011h,086h,0B4h,00Ah,000h,000h ; movss	dword ptr [esi + 0xab4], xmm0
 db 08Bh,09Eh,0D8h,00Ah,000h,000h ; mov	ebx, dword ptr [esi + 0xad8]
 db 003h,01Ch,024h ; add	ebx, dword ptr [esp]
 db 083h,0FBh,05Fh ; cmp	ebx, 0x5f
 db 077h,00Ch ; ja	0x1260 <_vsq_run+0x1260>
 db 0C1h,0E3h,004h ; shl	ebx, 0x4
 db 08Dh,03Ch,083h ; lea	edi, [ebx + 4*eax]
 db 003h,0BEh,0E0h,00Ah,000h,000h ; add	edi, dword ptr [esi + 0xae0]
 db 0F3h,00Fh,010h,007h ; movss	xmm0, dword ptr [edi]
 db 08Bh,07Ch,024h,03Ch ; mov	edi, dword ptr [esp + 0x3c]
 db 0F3h,00Fh,011h,086h,0B8h,00Ah,000h,000h ; movss	dword ptr [esi + 0xab8], xmm0
 db 08Bh,09Eh,0DCh,00Ah,000h,000h ; mov	ebx, dword ptr [esi + 0xadc]
 db 003h,01Ch,024h ; add	ebx, dword ptr [esp]
 db 083h,0FBh,05Fh ; cmp	ebx, 0x5f
 db 077h,00Ch ; ja	0x128a <_vsq_run+0x128a>
 db 0C1h,0E3h,004h ; shl	ebx, 0x4
 db 08Dh,03Ch,083h ; lea	edi, [ebx + 4*eax]
 db 003h,0BEh,0E0h,00Ah,000h,000h ; add	edi, dword ptr [esi + 0xae0]
 db 0F3h,00Fh,010h,007h ; movss	xmm0, dword ptr [edi]
 db 089h,0F3h ; mov	ebx, esi
 db 0F3h,00Fh,011h,086h,0BCh,00Ah,000h,000h ; movss	dword ptr [esi + 0xabc], xmm0
 db 00Fh,028h,086h,0B0h,00Ah,000h,000h ; movaps	xmm0, xmmword ptr [esi + 0xab0]
 db 08Bh,074h,024h,060h ; mov	esi, dword ptr [esp + 0x60]
 db 083h,07Ch,024h,020h,000h ; cmp	dword ptr [esp + 0x20], 0x0
 db 075h,039h ; jne	0x12e3 <_vsq_run+0x12e3>
 db 0E9h,0C5h,0FEh,0FFh,0FFh ; jmp	0x1174 <_vsq_run+0x1174>
 db 00Fh,05Bh,083h,0D0h,00Ah,000h,000h ; cvtdq2ps	xmm0, xmmword ptr [ebx + 0xad0]
 db 083h,07Ch,024h,020h,000h ; cmp	dword ptr [esp + 0x20], 0x0
 db 075h,026h ; jne	0x12e3 <_vsq_run+0x12e3>
 db 0E9h,0B2h,0FEh,0FFh,0FFh ; jmp	0x1174 <_vsq_run+0x1174>
 db 08Bh,0BBh,0E0h,00Ah,000h,000h ; mov	edi, dword ptr [ebx + 0xae0]
 db 00Bh,084h,024h,0F0h,000h,000h,000h ; or	eax, dword ptr [esp + 0xf0]
 db 0F3h,00Fh,010h,004h,087h ; movss	xmm0, dword ptr [edi + 4*eax]
 db 00Fh,0C6h,0C0h,000h ; shufps	xmm0, xmm0, 0x0
 db 083h,07Ch,024h,020h,000h ; cmp	dword ptr [esp + 0x20], 0x0
 db 00Fh,084h,091h,0FEh,0FFh,0FFh ; je	0x1174 <_vsq_run+0x1174>
 db 00Fh,057h,083h,050h,00Ah,000h,000h ; xorps	xmm0, xmmword ptr [ebx + 0xa50]
 db 0E9h,085h,0FEh,0FFh,0FFh ; jmp	0x1174 <_vsq_run+0x1174>
 db 00Fh,028h,084h,024h,0B0h,000h,000h,000h ; movaps	xmm0, xmmword ptr [esp + 0xb0]
 db 00Fh,028h,08Ch,024h,0C0h,000h,000h,000h ; movaps	xmm1, xmmword ptr [esp + 0xc0]
 db 00Fh,028h,094h,024h,0D0h,000h,000h,000h ; movaps	xmm2, xmmword ptr [esp + 0xd0]
 db 00Fh,028h,09Ch,024h,0E0h,000h,000h,000h ; movaps	xmm3, xmmword ptr [esp + 0xe0]
 db 00Fh,059h,084h,024h,000h,001h,000h,000h ; mulps	xmm0, xmmword ptr [esp + 0x100]
 db 00Fh,059h,08Ch,024h,010h,001h,000h,000h ; mulps	xmm1, xmmword ptr [esp + 0x110]
 db 00Fh,059h,094h,024h,020h,001h,000h,000h ; mulps	xmm2, xmmword ptr [esp + 0x120]
 db 00Fh,059h,09Ch,024h,030h,001h,000h,000h ; mulps	xmm3, xmmword ptr [esp + 0x130]
 db 00Fh,058h,084h,024h,0D0h,001h,000h,000h ; addps	xmm0, xmmword ptr [esp + 0x1d0]
 db 00Fh,058h,08Ch,024h,0E0h,001h,000h,000h ; addps	xmm1, xmmword ptr [esp + 0x1e0]
 db 00Fh,058h,094h,024h,0F0h,001h,000h,000h ; addps	xmm2, xmmword ptr [esp + 0x1f0]
 db 00Fh,058h,09Ch,024h,000h,002h,000h,000h ; addps	xmm3, xmmword ptr [esp + 0x200]
 db 00Fh,029h,044h,024h,070h ; movaps	xmmword ptr [esp + 0x70], xmm0
 db 00Fh,029h,08Ch,024h,080h,000h,000h,000h ; movaps	xmmword ptr [esp + 0x80], xmm1
 db 00Fh,029h,094h,024h,090h,000h,000h,000h ; movaps	xmmword ptr [esp + 0x90], xmm2
 db 0E9h,0D5h,000h,000h,000h ; jmp	0x143e <_vsq_run+0x143e>
 db 00Fh,028h,084h,024h,0B0h,000h,000h,000h ; movaps	xmm0, xmmword ptr [esp + 0xb0]
 db 00Fh,028h,08Ch,024h,0C0h,000h,000h,000h ; movaps	xmm1, xmmword ptr [esp + 0xc0]
 db 00Fh,028h,094h,024h,0D0h,000h,000h,000h ; movaps	xmm2, xmmword ptr [esp + 0xd0]
 db 00Fh,028h,09Ch,024h,0E0h,000h,000h,000h ; movaps	xmm3, xmmword ptr [esp + 0xe0]
 db 00Fh,059h,084h,024h,000h,001h,000h,000h ; mulps	xmm0, xmmword ptr [esp + 0x100]
 db 00Fh,059h,08Ch,024h,010h,001h,000h,000h ; mulps	xmm1, xmmword ptr [esp + 0x110]
 db 00Fh,059h,094h,024h,020h,001h,000h,000h ; mulps	xmm2, xmmword ptr [esp + 0x120]
 db 00Fh,059h,09Ch,024h,030h,001h,000h,000h ; mulps	xmm3, xmmword ptr [esp + 0x130]
 db 00Fh,058h,0C8h ; addps	xmm1, xmm0
 db 00Fh,058h,0D1h ; addps	xmm2, xmm1
 db 00Fh,058h,0DAh ; addps	xmm3, xmm2
 db 0E9h,021h,0F4h,0FFh,0FFh ; jmp	0x7d8 <_vsq_run+0x7d8>
 db 00Fh,028h,08Ch,024h,0B0h,000h,000h,000h ; movaps	xmm1, xmmword ptr [esp + 0xb0]
 db 00Fh,028h,084h,024h,0C0h,000h,000h,000h ; movaps	xmm0, xmmword ptr [esp + 0xc0]
 db 00Fh,028h,094h,024h,0D0h,000h,000h,000h ; movaps	xmm2, xmmword ptr [esp + 0xd0]
 db 00Fh,028h,09Ch,024h,0E0h,000h,000h,000h ; movaps	xmm3, xmmword ptr [esp + 0xe0]
 db 00Fh,0C2h,08Ch,024h,000h,001h,000h,000h,001h ; cmpltps	xmm1, xmmword ptr [esp + 0x100]
 db 00Fh,0C2h,084h,024h,010h,001h,000h,000h,001h ; cmpltps	xmm0, xmmword ptr [esp + 0x110]
 db 00Fh,0C2h,094h,024h,020h,001h,000h,000h,001h ; cmpltps	xmm2, xmmword ptr [esp + 0x120]
 db 00Fh,0C2h,09Ch,024h,030h,001h,000h,000h,001h ; cmpltps	xmm3, xmmword ptr [esp + 0x130]
 db 00Fh,028h,0A4h,024h,060h,001h,000h,000h ; movaps	xmm4, xmmword ptr [esp + 0x160]
 db 00Fh,054h,0CCh ; andps	xmm1, xmm4
 db 00Fh,054h,0C4h ; andps	xmm0, xmm4
 db 00Fh,054h,0D4h ; andps	xmm2, xmm4
 db 00Fh,054h,0DCh ; andps	xmm3, xmm4
 db 00Fh,029h,04Ch,024h,070h ; movaps	xmmword ptr [esp + 0x70], xmm1
 db 00Fh,029h,084h,024h,080h,000h,000h,000h ; movaps	xmmword ptr [esp + 0x80], xmm0
 db 00Fh,029h,094h,024h,090h,000h,000h,000h ; movaps	xmmword ptr [esp + 0x90], xmm2
 db 0EBh,018h ; jmp	0x143e <_vsq_run+0x143e>
 db 00Fh,029h,04Ch,024h,070h ; movaps	xmmword ptr [esp + 0x70], xmm1
 db 00Fh,029h,08Ch,024h,080h,000h,000h,000h ; movaps	xmmword ptr [esp + 0x80], xmm1
 db 00Fh,029h,08Ch,024h,090h,000h,000h,000h ; movaps	xmmword ptr [esp + 0x90], xmm1
 db 00Fh,028h,0D9h ; movaps	xmm3, xmm1
 db 00Fh,029h,09Ch,024h,0A0h,000h,000h,000h ; movaps	xmmword ptr [esp + 0xa0], xmm3
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 08Bh,054h,024h,018h ; mov	edx, dword ptr [esp + 0x18]
 db 08Bh,04Ch,002h,004h ; mov	ecx, dword ptr [edx + eax + 0x4]
 db 08Bh,044h,002h,00Ch ; mov	eax, dword ptr [edx + eax + 0xc]
 db 083h,0F9h,003h ; cmp	ecx, 0x3
 db 07Eh,04Dh ; jle	0x14a8 <_vsq_run+0x14a8>
 db 083h,0F9h,004h ; cmp	ecx, 0x4
 db 074h,06Eh ; je	0x14ce <_vsq_run+0x14ce>
 db 083h,0F9h,005h ; cmp	ecx, 0x5
 db 0BAh,001h,000h,000h,000h ; mov	edx, 0x1
 db 0BEh,001h,000h,000h,000h ; mov	esi, 0x1
 db 00Fh,028h,08Ch,024h,080h,001h,000h,000h ; movaps	xmm1, xmmword ptr [esp + 0x180]
 db 074h,017h ; je	0x148e <_vsq_run+0x148e>
 db 083h,0F9h,006h ; cmp	ecx, 0x6
 db 08Bh,04Ch,024h,04Ch ; mov	ecx, dword ptr [esp + 0x4c]
 db 00Fh,085h,0BDh,0ECh,0FFh,0FFh ; jne	0x141 <_vsq_run+0x141>
 db 0BEh,003h,000h,000h,000h ; mov	esi, 0x3
 db 0BAh,007h,000h,000h,000h ; mov	edx, 0x7
 db 08Bh,04Ch,024h,01Ch ; mov	ecx, dword ptr [esp + 0x1c]
 db 08Bh,07Ch,024h,018h ; mov	edi, dword ptr [esp + 0x18]
 db 023h,054h,00Fh,008h ; and	edx, dword ptr [edi + ecx + 0x8]
 db 001h,0F2h ; add	edx, esi
 db 0C1h,0E2h,006h ; shl	edx, 0x6
 db 08Dh,08Ch,013h,000h,007h,000h,000h ; lea	ecx, [ebx + edx + 0x700]
 db 0EBh,06Fh ; jmp	0x1517 <_vsq_run+0x1517>
 db 085h,0C9h ; test	ecx, ecx
 db 074h,052h ; je	0x14fe <_vsq_run+0x14fe>
 db 083h,0F9h,003h ; cmp	ecx, 0x3
 db 00Fh,085h,02Ch,001h,000h,000h ; jne	0x15e1 <_vsq_run+0x15e1>
 db 0A8h,001h ; test	al, 0x1
 db 08Bh,04Ch,024h,04Ch ; mov	ecx, dword ptr [esp + 0x4c]
 db 00Fh,085h,0B5h,000h,000h,000h ; jne	0x1576 <_vsq_run+0x1576>
 db 00Fh,028h,08Ch,024h,080h,001h,000h,000h ; movaps	xmm1, xmmword ptr [esp + 0x180]
 db 0E9h,073h,0ECh,0FFh,0FFh ; jmp	0x141 <_vsq_run+0x141>
 db 08Bh,04Ch,024h,01Ch ; mov	ecx, dword ptr [esp + 0x1c]
 db 08Bh,054h,024h,018h ; mov	edx, dword ptr [esp + 0x18]
 db 00Fh,028h,08Ch,024h,080h,001h,000h,000h ; movaps	xmm1, xmmword ptr [esp + 0x180]
 db 08Bh,054h,00Ah,008h ; mov	edx, dword ptr [edx + ecx + 0x8]
 db 08Bh,08Ch,024h,078h,001h,000h,000h ; mov	ecx, dword ptr [esp + 0x178]
 db 085h,0D2h ; test	edx, edx
 db 074h,02Ah ; je	0x1517 <_vsq_run+0x1517>
 db 0A8h,001h ; test	al, 0x1
 db 00Fh,085h,0FDh,000h,000h,000h ; jne	0x15f2 <_vsq_run+0x15f2>
 db 08Bh,04Ch,024h,04Ch ; mov	ecx, dword ptr [esp + 0x4c]
 db 0E9h,043h,0ECh,0FFh,0FFh ; jmp	0x141 <_vsq_run+0x141>
 db 08Bh,04Ch,024h,01Ch ; mov	ecx, dword ptr [esp + 0x1c]
 db 08Bh,054h,024h,018h ; mov	edx, dword ptr [esp + 0x18]
 db 00Fh,028h,08Ch,024h,080h,001h,000h,000h ; movaps	xmm1, xmmword ptr [esp + 0x180]
 db 08Bh,04Ch,00Ah,008h ; mov	ecx, dword ptr [edx + ecx + 0x8]
 db 0C1h,0E1h,006h ; shl	ecx, 0x6
 db 001h,0D9h ; add	ecx, ebx
 db 0A8h,001h ; test	al, 0x1
 db 075h,012h ; jne	0x152d <_vsq_run+0x152d>
 db 0A8h,002h ; test	al, 0x2
 db 075h,01Ch ; jne	0x153b <_vsq_run+0x153b>
 db 0A8h,004h ; test	al, 0x4
 db 075h,02Ah ; jne	0x154d <_vsq_run+0x154d>
 db 0A8h,008h ; test	al, 0x8
 db 00Fh,084h,010h,0ECh,0FFh,0FFh ; je	0x13b <_vsq_run+0x13b>
 db 0EBh,036h ; jmp	0x1563 <_vsq_run+0x1563>
 db 066h,00Fh,028h,044h,024h,070h ; movapd	xmm0, xmmword ptr [esp + 0x70]
 db 066h,00Fh,029h,001h ; movapd	xmmword ptr [ecx], xmm0
 db 0A8h,002h ; test	al, 0x2
 db 074h,0E4h ; je	0x151f <_vsq_run+0x151f>
 db 066h,00Fh,028h,084h,024h,080h,000h,000h,000h ; movapd	xmm0, xmmword ptr [esp + 0x80]
 db 066h,00Fh,029h,041h,010h ; movapd	xmmword ptr [ecx + 0x10], xmm0
 db 0A8h,004h ; test	al, 0x4
 db 074h,0D6h ; je	0x1523 <_vsq_run+0x1523>
 db 066h,00Fh,028h,084h,024h,090h,000h,000h,000h ; movapd	xmm0, xmmword ptr [esp + 0x90]
 db 066h,00Fh,029h,041h,020h ; movapd	xmmword ptr [ecx + 0x20], xmm0
 db 0A8h,008h ; test	al, 0x8
 db 00Fh,084h,0D8h,0EBh,0FFh,0FFh ; je	0x13b <_vsq_run+0x13b>
 db 066h,00Fh,028h,084h,024h,0A0h,000h,000h,000h ; movapd	xmm0, xmmword ptr [esp + 0xa0]
 db 066h,00Fh,029h,041h,030h ; movapd	xmmword ptr [ecx + 0x30], xmm0
 db 0E9h,0C5h,0EBh,0FFh,0FFh ; jmp	0x13b <_vsq_run+0x13b>
 db 00Fh,028h,044h,024h,070h ; movaps	xmm0, xmmword ptr [esp + 0x70]
 db 00Fh,028h,093h,050h,00Ah,000h,000h ; movaps	xmm2, xmmword ptr [ebx + 0xa50]
 db 0F3h,00Fh,05Bh,0C8h ; cvttps2dq	xmm1, xmm0
 db 00Fh,028h,0E8h ; movaps	xmm5, xmm0
 db 00Fh,028h,0E2h ; movaps	xmm4, xmm2
 db 00Fh,054h,0D0h ; andps	xmm2, xmm0
 db 00Fh,055h,0E0h ; andnps	xmm4, xmm0
 db 00Fh,05Bh,0D9h ; cvtdq2ps	xmm3, xmm1
 db 00Fh,028h,08Bh,090h,00Ah,000h,000h ; movaps	xmm1, xmmword ptr [ebx + 0xa90]
 db 00Fh,0C2h,0CCh,002h ; cmpleps	xmm1, xmm4
 db 00Fh,0C2h,0EBh,001h ; cmpltps	xmm5, xmm3
 db 00Fh,054h,0C1h ; andps	xmm0, xmm1
 db 00Fh,054h,0ABh,0A0h,00Ah,000h,000h ; andps	xmm5, xmmword ptr [ebx + 0xaa0]
 db 00Fh,058h,0EBh ; addps	xmm5, xmm3
 db 00Fh,056h,0D5h ; orps	xmm2, xmm5
 db 00Fh,055h,0CAh ; andnps	xmm1, xmm2
 db 00Fh,056h,0C8h ; orps	xmm1, xmm0
 db 00Fh,05Fh,08Bh,070h,00Ah,000h,000h ; maxps	xmm1, xmmword ptr [ebx + 0xa70]
 db 00Fh,05Dh,08Bh,080h,00Ah,000h,000h ; minps	xmm1, xmmword ptr [ebx + 0xa80]
 db 0F3h,00Fh,05Bh,0C1h ; cvttps2dq	xmm0, xmm1
 db 00Fh,028h,08Ch,024h,080h,001h,000h,000h ; movaps	xmm1, xmmword ptr [esp + 0x180]
 db 066h,00Fh,029h,083h,0D0h,00Ah,000h,000h ; movapd	xmmword ptr [ebx + 0xad0], xmm0
 db 0E9h,060h,0EBh,0FFh,0FFh ; jmp	0x141 <_vsq_run+0x141>
 db 00Fh,028h,08Ch,024h,080h,001h,000h,000h ; movaps	xmm1, xmmword ptr [esp + 0x180]
 db 08Bh,04Ch,024h,04Ch ; mov	ecx, dword ptr [esp + 0x4c]
 db 0E9h,04Fh,0EBh,0FFh,0FFh ; jmp	0x141 <_vsq_run+0x141>
 db 031h,0C0h ; xor	eax, eax
 db 066h,00Fh,028h,044h,024h,070h ; movapd	xmm0, xmmword ptr [esp + 0x70]
 db 08Bh,04Ch,024h,04Ch ; mov	ecx, dword ptr [esp + 0x4c]
 db 083h,0FAh,001h ; cmp	edx, 0x1
 db 00Fh,095h,0C0h ; setne	al
 db 0C1h,0E0h,006h ; shl	eax, 0x6
 db 066h,00Fh,029h,084h,018h,0C0h,009h,000h,000h ; movapd	xmmword ptr [eax + ebx + 0x9c0], xmm0
 db 0E9h,02Ch,0EBh,0FFh,0FFh ; jmp	0x141 <_vsq_run+0x141>
 db 08Dh,065h,0F4h ; lea	esp, [ebp - 0xc]
 db 05Eh ; pop	esi
 db 05Fh ; pop	edi
 db 05Bh ; pop	ebx
 db 05Dh ; pop	ebp
 db 0C3h ; ret
_vsq_run endp
_TEXT ends
end
