; vxgl_fuse_k.asm (.802): the OpenGL ICD's fused vertex kernel (gl/vxgl_fuse_k.inc) as bytes for wasm.
; Written by tools/gl_fuse_asm.py from clang's i686 SSE2 code: do not edit; change the C and run the tool.
; vxgl_fuse_kernel: 41105 bytes, entry at 0; cdecl uint32_t vxgl_fuse_kernel(vxk_frame *).
; source sha256 9a0d1fad5c38b3fa97a04d9959c01e6e3af2399030ca0203308432ed9167a66a  (gl/vxgl_fuse_k.inc and this tool: build.py stops when they no longer match, .882)
.386
_TEXT segment page public use32 'CODE'
assume cs:_TEXT
public _vxgl_fuse_kernel
_vxgl_fuse_kernel proc near
 db 055h ; push	ebp
 db 089h,0E5h ; mov	ebp, esp
 db 053h ; push	ebx
 db 057h ; push	edi
 db 056h ; push	esi
 db 083h,0E4h,0F0h ; and	esp, -0x10
 db 08Dh,0A4h,024h,0B0h,0FCh,0FFh,0FFh ; lea	esp, [esp - 0x350]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0C7h,084h,024h,05Ch,001h,000h,000h,080h,01Fh,000h,000h ; mov	dword ptr [esp + 0x15c], 0x1f80
 db 08Bh,082h,060h,006h,000h,000h ; mov	eax, dword ptr [edx + 0x660]
 db 085h,0C0h ; test	eax, eax
 db 089h,084h,024h,09Ch,001h,000h,000h ; mov	dword ptr [esp + 0x19c], eax
 db 075h,035h ; jne	0x64 <vxgl_fuse_kernel+0x64>
 db 00Fh,0AEh,09Ch,024h,0ACh,001h,000h,000h ; stmxcsr	dword ptr [esp + 0x1ac]
 db 08Bh,084h,024h,0ACh,001h,000h,000h ; mov	eax, dword ptr [esp + 0x1ac]
 db 089h,084h,024h,05Ch,001h,000h,000h ; mov	dword ptr [esp + 0x15c], eax
 db 025h,0C0h,0FFh,000h,000h ; and	eax, 0xffc0
 db 03Dh,080h,01Fh,000h,000h ; cmp	eax, 0x1f80
 db 074h,013h ; je	0x64 <vxgl_fuse_kernel+0x64>
 db 0C7h,084h,024h,0A8h,001h,000h,000h,080h,01Fh,000h,000h ; mov	dword ptr [esp + 0x1a8], 0x1f80
 db 00Fh,0AEh,094h,024h,0A8h,001h,000h,000h ; ldmxcsr	dword ptr [esp + 0x1a8]
 db 08Bh,042h,004h ; mov	eax, dword ptr [edx + 0x4]
 db 08Bh,032h ; mov	esi, dword ptr [edx]
 db 0F3h,00Fh,010h,042h,038h ; movss	xmm0, dword ptr [edx + 0x38]
 db 0F3h,00Fh,010h,04Ah,034h ; movss	xmm1, dword ptr [edx + 0x34]
 db 08Bh,05Ah,030h ; mov	ebx, dword ptr [edx + 0x30]
 db 08Bh,04Ah,008h ; mov	ecx, dword ptr [edx + 0x8]
 db 089h,044h,024h,03Ch ; mov	dword ptr [esp + 0x3c], eax
 db 08Bh,042h,010h ; mov	eax, dword ptr [edx + 0x10]
 db 089h,074h,024h,010h ; mov	dword ptr [esp + 0x10], esi
 db 00Fh,029h,084h,024h,0F0h,000h,000h,000h ; movaps	xmmword ptr [esp + 0xf0], xmm0
 db 0F3h,00Fh,010h,042h,03Ch ; movss	xmm0, dword ptr [edx + 0x3c]
 db 00Fh,029h,08Ch,024h,030h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x130], xmm1
 db 089h,09Ch,024h,0DCh,000h,000h,000h ; mov	dword ptr [esp + 0xdc], ebx
 db 089h,044h,024h,064h ; mov	dword ptr [esp + 0x64], eax
 db 00Fh,0AFh,0C6h ; imul	eax, esi
 db 08Bh,072h,01Ch ; mov	esi, dword ptr [edx + 0x1c]
 db 00Fh,029h,084h,024h,0E0h,000h,000h,000h ; movaps	xmmword ptr [esp + 0xe0], xmm0
 db 0F3h,00Fh,010h,042h,040h ; movss	xmm0, dword ptr [edx + 0x40]
 db 089h,074h,024h,028h ; mov	dword ptr [esp + 0x28], esi
 db 08Bh,072h,014h ; mov	esi, dword ptr [edx + 0x14]
 db 00Fh,029h,084h,024h,010h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x110], xmm0
 db 0F3h,00Fh,010h,042h,044h ; movss	xmm0, dword ptr [edx + 0x44]
 db 085h,0C9h ; test	ecx, ecx
 db 089h,074h,024h,050h ; mov	dword ptr [esp + 0x50], esi
 db 08Bh,072h,018h ; mov	esi, dword ptr [edx + 0x18]
 db 00Fh,029h,084h,024h,0B0h,000h,000h,000h ; movaps	xmmword ptr [esp + 0xb0], xmm0
 db 0F3h,00Fh,010h,042h,048h ; movss	xmm0, dword ptr [edx + 0x48]
 db 089h,074h,024h,060h ; mov	dword ptr [esp + 0x60], esi
 db 08Dh,0B2h,0FCh,005h,000h,000h ; lea	esi, [edx + 0x5fc]
 db 00Fh,029h,044h,024h,070h ; movaps	xmmword ptr [esp + 0x70], xmm0
 db 0F3h,00Fh,010h,082h,0FCh,005h,000h,000h ; movss	xmm0, dword ptr [edx + 0x5fc]
 db 089h,074h,024h,01Ch ; mov	dword ptr [esp + 0x1c], esi
 db 08Bh,072h,028h ; mov	esi, dword ptr [edx + 0x28]
 db 0F3h,00Fh,011h,044h,024h,048h ; movss	dword ptr [esp + 0x48], xmm0
 db 0F3h,00Fh,010h,082h,000h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x600]
 db 089h,074h,024h,054h ; mov	dword ptr [esp + 0x54], esi
 db 08Bh,0B2h,084h,000h,000h,000h ; mov	esi, dword ptr [edx + 0x84]
 db 0F3h,00Fh,011h,044h,024h,038h ; movss	dword ptr [esp + 0x38], xmm0
 db 089h,074h,024h,020h ; mov	dword ptr [esp + 0x20], esi
 db 08Bh,0B2h,088h,000h,000h,000h ; mov	esi, dword ptr [edx + 0x88]
 db 089h,074h,024h,040h ; mov	dword ptr [esp + 0x40], esi
 db 08Bh,072h,02Ch ; mov	esi, dword ptr [edx + 0x2c]
 db 089h,074h,024h,058h ; mov	dword ptr [esp + 0x58], esi
 db 08Dh,032h ; lea	esi, [edx]
 db 08Bh,092h,08Ch,000h,000h,000h ; mov	edx, dword ptr [edx + 0x8c]
 db 089h,054h,024h,044h ; mov	dword ptr [esp + 0x44], edx
 db 08Bh,096h,090h,000h,000h,000h ; mov	edx, dword ptr [esi + 0x90]
 db 08Bh,07Eh,00Ch ; mov	edi, dword ptr [esi + 0xc]
 db 0F3h,00Fh,010h,086h,004h,006h,000h,000h ; movss	xmm0, dword ptr [esi + 0x604]
 db 089h,054h,024h,05Ch ; mov	dword ptr [esp + 0x5c], edx
 db 08Bh,096h,094h,000h,000h,000h ; mov	edx, dword ptr [esi + 0x94]
 db 0F3h,00Fh,011h,044h,024h,030h ; movss	dword ptr [esp + 0x30], xmm0
 db 089h,094h,024h,09Ch,000h,000h,000h ; mov	dword ptr [esp + 0x9c], edx
 db 08Bh,096h,098h,000h,000h,000h ; mov	edx, dword ptr [esi + 0x98]
 db 089h,094h,024h,098h,000h,000h,000h ; mov	dword ptr [esp + 0x98], edx
 db 08Dh,014h,007h ; lea	edx, [edi + eax]
 db 089h,054h,024h,00Ch ; mov	dword ptr [esp + 0xc], edx
 db 074h,054h ; je	0x1d0 <vxgl_fuse_kernel+0x1d0>
 db 083h,0FBh,004h ; cmp	ebx, 0x4
 db 0C7h,084h,024h,0CCh,000h,000h,000h,000h,000h,000h,000h ; mov	dword ptr [esp + 0xcc], 0x0
 db 00Fh,085h,0BFh,001h,000h,000h ; jne	0x34f <vxgl_fuse_kernel+0x34f>
 db 083h,07Ch,024h,050h,000h ; cmp	dword ptr [esp + 0x50], 0x0
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 08Bh,044h,024h,028h ; mov	eax, dword ptr [esp + 0x28]
 db 08Bh,07Ch,024h,020h ; mov	edi, dword ptr [esp + 0x20]
 db 00Fh,085h,0CCh,001h,000h,000h ; jne	0x376 <vxgl_fuse_kernel+0x376>
 db 085h,0C0h ; test	eax, eax
 db 00Fh,084h,0AAh,001h,000h,000h ; je	0x35c <vxgl_fuse_kernel+0x35c>
 db 083h,0BCh,024h,09Ch,000h,000h,000h,002h ; cmp	dword ptr [esp + 0x9c], 0x2
 db 00Fh,083h,09Ch,001h,000h,000h ; jae	0x35c <vxgl_fuse_kernel+0x35c>
 db 0C7h,084h,024h,0CCh,000h,000h,000h,000h,000h,000h,000h ; mov	dword ptr [esp + 0xcc], 0x0
 db 0E9h,0A6h,001h,000h,000h ; jmp	0x376 <vxgl_fuse_kernel+0x376>
 db 08Bh,04Eh,070h ; mov	ecx, dword ptr [esi + 0x70]
 db 08Bh,056h,074h ; mov	edx, dword ptr [esi + 0x74]
 db 083h,0FBh,004h ; cmp	ebx, 0x4
 db 08Bh,076h,078h ; mov	esi, dword ptr [esi + 0x78]
 db 089h,07Ch,024h,034h ; mov	dword ptr [esp + 0x34], edi
 db 089h,04Ch,024h,014h ; mov	dword ptr [esp + 0x14], ecx
 db 089h,054h,024h,024h ; mov	dword ptr [esp + 0x24], edx
 db 00Fh,085h,036h,07Dh,000h,000h ; jne	0x7f24 <vxgl_fuse_kernel+0x7f24>
 db 083h,07Ch,024h,050h,000h ; cmp	dword ptr [esp + 0x50], 0x0
 db 00Fh,085h,02Bh,07Dh,000h,000h ; jne	0x7f24 <vxgl_fuse_kernel+0x7f24>
 db 083h,07Ch,024h,060h,000h ; cmp	dword ptr [esp + 0x60], 0x0
 db 00Fh,085h,020h,07Dh,000h,000h ; jne	0x7f24 <vxgl_fuse_kernel+0x7f24>
 db 083h,07Ch,024h,028h,000h ; cmp	dword ptr [esp + 0x28], 0x0
 db 074h,026h ; je	0x231 <vxgl_fuse_kernel+0x231>
 db 083h,0BCh,024h,09Ch,000h,000h,000h,002h ; cmp	dword ptr [esp + 0x9c], 0x2
 db 00Fh,082h,00Bh,07Dh,000h,000h ; jb	0x7f24 <vxgl_fuse_kernel+0x7f24>
 db 08Bh,04Dh,008h ; mov	ecx, dword ptr [ebp + 0x8]
 db 083h,079h,020h,014h ; cmp	dword ptr [ecx + 0x20], 0x14
 db 00Fh,085h,0FEh,07Ch,000h,000h ; jne	0x7f24 <vxgl_fuse_kernel+0x7f24>
 db 083h,07Ch,024h,028h,001h ; cmp	dword ptr [esp + 0x28], 0x1
 db 00Fh,085h,0DFh,07Ch,000h,000h ; jne	0x7f10 <vxgl_fuse_kernel+0x7f10>
 db 08Bh,04Dh,008h ; mov	ecx, dword ptr [ebp + 0x8]
 db 08Bh,05Ch,024h,054h ; mov	ebx, dword ptr [esp + 0x54]
 db 083h,079h,054h,000h ; cmp	dword ptr [ecx + 0x54], 0x0
 db 00Fh,084h,006h,06Ch,000h,000h ; je	0x6e48 <vxgl_fuse_kernel+0x6e48>
 db 00Fh,028h,0A4h,024h,010h,001h,000h,000h ; movaps	xmm4, xmmword ptr [esp + 0x110]
 db 0F3h,00Fh,010h,081h,034h,006h,000h,000h ; movss	xmm0, dword ptr [ecx + 0x634]
 db 00Fh,028h,0ACh,024h,0E0h,000h,000h,000h ; movaps	xmm5, xmmword ptr [esp + 0xe0]
 db 00Fh,028h,05Ch,024h,070h ; movaps	xmm3, xmmword ptr [esp + 0x70]
 db 0F3h,00Fh,010h,091h,038h,006h,000h,000h ; movss	xmm2, dword ptr [ecx + 0x638]
 db 08Bh,079h,04Ch ; mov	edi, dword ptr [ecx + 0x4c]
 db 08Bh,059h,050h ; mov	ebx, dword ptr [ecx + 0x50]
 db 00Fh,014h,08Ch,024h,0F0h,000h,000h,000h ; unpcklps	xmm1, xmmword ptr [esp + 0xf0]
 db 083h,0FEh,004h ; cmp	esi, 0x4
 db 00Fh,014h,0E8h ; unpcklps	xmm5, xmm0
 db 00Fh,014h,0D8h ; unpcklps	xmm3, xmm0
 db 00Fh,014h,0A4h,024h,0B0h,000h,000h,000h ; unpcklps	xmm4, xmmword ptr [esp + 0xb0]
 db 089h,07Ch,024h,018h ; mov	dword ptr [esp + 0x18], edi
 db 089h,05Ch,024h,02Ch ; mov	dword ptr [esp + 0x2c], ebx
 db 08Bh,059h,058h ; mov	ebx, dword ptr [ecx + 0x58]
 db 00Fh,0C6h,0D2h,000h ; shufps	xmm2, xmm2, 0x0
 db 08Bh,07Ch,024h,020h ; mov	edi, dword ptr [esp + 0x20]
 db 00Fh,016h,0CDh ; movlhps	xmm1, xmm5
 db 00Fh,016h,0E3h ; movlhps	xmm4, xmm3
 db 089h,05Ch,024h,01Ch ; mov	dword ptr [esp + 0x1c], ebx
 db 00Fh,029h,094h,024h,0A0h,000h,000h,000h ; movaps	xmmword ptr [esp + 0xa0], xmm2
 db 00Fh,029h,0A4h,024h,010h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x110], xmm4
 db 00Fh,084h,070h,077h,000h,000h ; je	0x7a29 <vxgl_fuse_kernel+0x7a29>
 db 085h,0F6h ; test	esi, esi
 db 08Bh,04Ch,024h,028h ; mov	ecx, dword ptr [esp + 0x28]
 db 00Fh,085h,0EAh,079h,000h,000h ; jne	0x7caf <vxgl_fuse_kernel+0x7caf>
 db 085h,0C9h ; test	ecx, ecx
 db 00Fh,084h,01Eh,088h,000h,000h ; je	0x8aeb <vxgl_fuse_kernel+0x8aeb>
 db 083h,0F9h,001h ; cmp	ecx, 0x1
 db 00Fh,085h,0B7h,08Bh,000h,000h ; jne	0x8e8d <vxgl_fuse_kernel+0x8e8d>
 db 08Bh,04Ch,024h,03Ch ; mov	ecx, dword ptr [esp + 0x3c]
 db 08Bh,074h,024h,010h ; mov	esi, dword ptr [esp + 0x10]
 db 029h,0F1h ; sub	ecx, esi
 db 00Fh,086h,08Ch,094h,000h,000h ; jbe	0x9772 <vxgl_fuse_kernel+0x9772>
 db 08Bh,05Ch,024h,02Ch ; mov	ebx, dword ptr [esp + 0x2c]
 db 001h,074h,024h,01Ch ; add	dword ptr [esp + 0x1c], esi
 db 089h,04Ch,024h,030h ; mov	dword ptr [esp + 0x30], ecx
 db 08Bh,04Ch,024h,014h ; mov	ecx, dword ptr [esp + 0x14]
 db 00Fh,028h,0E1h ; movaps	xmm4, xmm1
 db 0C7h,044h,024h,014h,03Fh,000h,000h,000h ; mov	dword ptr [esp + 0x14], 0x3f
 db 0C7h,044h,024h,010h,000h,000h,000h,000h ; mov	dword ptr [esp + 0x10], 0x0
 db 089h,05Ch,024h,00Ch ; mov	dword ptr [esp + 0xc], ebx
 db 08Bh,05Ch,024h,00Ch ; mov	ebx, dword ptr [esp + 0xc]
 db 00Fh,0AFh,0DEh ; imul	ebx, esi
 db 089h,05Ch,024h,00Ch ; mov	dword ptr [esp + 0xc], ebx
 db 089h,0FBh ; mov	ebx, edi
 db 089h,0D7h ; mov	edi, edx
 db 08Bh,054h,024h,018h ; mov	edx, dword ptr [esp + 0x18]
 db 00Fh,0AFh,0FEh ; imul	edi, esi
 db 00Fh,0AFh,074h,024h,044h ; imul	esi, dword ptr [esp + 0x44]
 db 003h,054h,024h,00Ch ; add	edx, dword ptr [esp + 0xc]
 db 0C7h,044h,024h,00Ch,000h,000h,000h,000h ; mov	dword ptr [esp + 0xc], 0x0
 db 08Dh,07Ch,00Fh,003h ; lea	edi, [edi + ecx + 0x3]
 db 001h,0F3h ; add	ebx, esi
 db 08Bh,04Ch,024h,034h ; mov	ecx, dword ptr [esp + 0x34]
 db 089h,05Ch,024h,020h ; mov	dword ptr [esp + 0x20], ebx
 db 08Dh,05Ch,008h,014h ; lea	ebx, [eax + ecx + 0x14]
 db 08Bh,04Ch,024h,030h ; mov	ecx, dword ptr [esp + 0x30]
 db 0E9h,08Bh,032h,000h,000h ; jmp	0x35da <vxgl_fuse_kernel+0x35da>
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 08Bh,07Ch,024h,020h ; mov	edi, dword ptr [esp + 0x20]
 db 0EBh,01Ah ; jmp	0x376 <vxgl_fuse_kernel+0x376>
 db 083h,0F8h,002h ; cmp	eax, 0x2
 db 00Fh,092h,0C0h ; setb	al
 db 083h,0BCh,024h,098h,000h,000h,000h,002h ; cmp	dword ptr [esp + 0x98], 0x2
 db 00Fh,093h,0C3h ; setae	bl
 db 008h,0C3h ; or	bl, al
 db 089h,09Ch,024h,0CCh,000h,000h,000h ; mov	dword ptr [esp + 0xcc], ebx
 db 08Bh,05Ah,020h ; mov	ebx, dword ptr [edx + 0x20]
 db 08Bh,082h,0F0h,000h,000h,000h ; mov	eax, dword ptr [edx + 0xf0]
 db 083h,0F9h,003h ; cmp	ecx, 0x3
 db 089h,09Ch,024h,00Ch,001h,000h,000h ; mov	dword ptr [esp + 0x10c], ebx
 db 08Bh,05Ah,024h ; mov	ebx, dword ptr [edx + 0x24]
 db 089h,09Ch,024h,008h,001h,000h,000h ; mov	dword ptr [esp + 0x108], ebx
 db 00Fh,084h,093h,000h,000h,000h ; je	0x42c <vxgl_fuse_kernel+0x42c>
 db 083h,0F9h,002h ; cmp	ecx, 0x2
 db 074h,042h ; je	0x3e0 <vxgl_fuse_kernel+0x3e0>
 db 083h,0F9h,001h ; cmp	ecx, 0x1
 db 00Fh,085h,0E1h,000h,000h,000h ; jne	0x488 <vxgl_fuse_kernel+0x488>
 db 085h,0C0h ; test	eax, eax
 db 00Fh,084h,0FDh,032h,000h,000h ; je	0x36ac <vxgl_fuse_kernel+0x36ac>
 db 08Bh,07Ch,024h,010h ; mov	edi, dword ptr [esp + 0x10]
 db 039h,07Ch,024h,03Ch ; cmp	dword ptr [esp + 0x3c], edi
 db 00Fh,086h,0EDh,093h,000h,000h ; jbe	0x97aa <vxgl_fuse_kernel+0x97aa>
 db 08Dh,082h,020h,001h,000h,000h ; lea	eax, [edx + 0x120]
 db 08Dh,09Ah,014h,001h,000h,000h ; lea	ebx, [edx + 0x114]
 db 08Dh,08Ah,0CCh,001h,000h,000h ; lea	ecx, [edx + 0x1cc]
 db 089h,044h,024h,04Ch ; mov	dword ptr [esp + 0x4c], eax
 db 089h,05Ch,024h,06Ch ; mov	dword ptr [esp + 0x6c], ebx
 db 089h,04Ch,024h,034h ; mov	dword ptr [esp + 0x34], ecx
 db 0E9h,02Dh,001h,000h,000h ; jmp	0x50d <vxgl_fuse_kernel+0x50d>
 db 085h,0C0h ; test	eax, eax
 db 00Fh,084h,07Ah,032h,000h,000h ; je	0x3662 <vxgl_fuse_kernel+0x3662>
 db 08Bh,07Ch,024h,010h ; mov	edi, dword ptr [esp + 0x10]
 db 039h,07Ch,024h,03Ch ; cmp	dword ptr [esp + 0x3c], edi
 db 00Fh,086h,0B4h,093h,000h,000h ; jbe	0x97aa <vxgl_fuse_kernel+0x97aa>
 db 08Dh,08Ah,014h,001h,000h,000h ; lea	ecx, [edx + 0x114]
 db 08Dh,082h,020h,001h,000h,000h ; lea	eax, [edx + 0x120]
 db 08Dh,09Ah,0CCh,001h,000h,000h ; lea	ebx, [edx + 0x1cc]
 db 089h,08Ch,024h,08Ch,000h,000h,000h ; mov	dword ptr [esp + 0x8c], ecx
 db 08Dh,08Ah,058h,001h,000h,000h ; lea	ecx, [edx + 0x158]
 db 089h,084h,024h,0D4h,000h,000h,000h ; mov	dword ptr [esp + 0xd4], eax
 db 089h,09Ch,024h,090h,000h,000h,000h ; mov	dword ptr [esp + 0x90], ebx
 db 089h,04Ch,024h,068h ; mov	dword ptr [esp + 0x68], ecx
 db 0E9h,0CAh,03Ch,000h,000h ; jmp	0x40f6 <vxgl_fuse_kernel+0x40f6>
 db 085h,0C0h ; test	eax, eax
 db 00Fh,084h,04Bh,032h,000h,000h ; je	0x367f <vxgl_fuse_kernel+0x367f>
 db 08Bh,07Ch,024h,010h ; mov	edi, dword ptr [esp + 0x10]
 db 039h,07Ch,024h,03Ch ; cmp	dword ptr [esp + 0x3c], edi
 db 00Fh,086h,068h,093h,000h,000h ; jbe	0x97aa <vxgl_fuse_kernel+0x97aa>
 db 08Dh,09Ah,014h,001h,000h,000h ; lea	ebx, [edx + 0x114]
 db 08Dh,08Ah,034h,006h,000h,000h ; lea	ecx, [edx + 0x634]
 db 08Dh,082h,020h,001h,000h,000h ; lea	eax, [edx + 0x120]
 db 089h,09Ch,024h,054h,001h,000h,000h ; mov	dword ptr [esp + 0x154], ebx
 db 089h,08Ch,024h,0A0h,000h,000h,000h ; mov	dword ptr [esp + 0xa0], ecx
 db 08Dh,09Ah,0CCh,001h,000h,000h ; lea	ebx, [edx + 0x1cc]
 db 08Dh,08Ah,03Ch,001h,000h,000h ; lea	ecx, [edx + 0x13c]
 db 089h,084h,024h,058h,001h,000h,000h ; mov	dword ptr [esp + 0x158], eax
 db 089h,09Ch,024h,050h,001h,000h,000h ; mov	dword ptr [esp + 0x150], ebx
 db 089h,08Ch,024h,098h,001h,000h,000h ; mov	dword ptr [esp + 0x198], ecx
 db 0E9h,036h,01Fh,000h,000h ; jmp	0x23be <vxgl_fuse_kernel+0x23be>
 db 085h,0C0h ; test	eax, eax
 db 00Fh,084h,010h,03Ch,000h,000h ; je	0x40a0 <vxgl_fuse_kernel+0x40a0>
 db 08Bh,04Ch,024h,010h ; mov	ecx, dword ptr [esp + 0x10]
 db 039h,04Ch,024h,03Ch ; cmp	dword ptr [esp + 0x3c], ecx
 db 00Fh,086h,00Ch,093h,000h,000h ; jbe	0x97aa <vxgl_fuse_kernel+0x97aa>
 db 08Dh,09Ah,014h,001h,000h,000h ; lea	ebx, [edx + 0x114]
 db 08Dh,0BAh,034h,006h,000h,000h ; lea	edi, [edx + 0x634]
 db 08Dh,082h,020h,001h,000h,000h ; lea	eax, [edx + 0x120]
 db 089h,09Ch,024h,058h,001h,000h,000h ; mov	dword ptr [esp + 0x158], ebx
 db 089h,0BCh,024h,02Ch,001h,000h,000h ; mov	dword ptr [esp + 0x12c], edi
 db 08Dh,09Ah,0CCh,001h,000h,000h ; lea	ebx, [edx + 0x1cc]
 db 08Dh,0BAh,03Ch,001h,000h,000h ; lea	edi, [edx + 0x13c]
 db 089h,084h,024h,0B0h,001h,000h,000h ; mov	dword ptr [esp + 0x1b0], eax
 db 089h,09Ch,024h,054h,001h,000h,000h ; mov	dword ptr [esp + 0x154], ebx
 db 089h,0BCh,024h,050h,001h,000h,000h ; mov	dword ptr [esp + 0x150], edi
 db 0E9h,02Ch,00Ch,000h,000h ; jmp	0x1110 <vxgl_fuse_kernel+0x1110>
 db 08Bh,074h,024h,040h ; mov	esi, dword ptr [esp + 0x40]
 db 08Bh,05Ch,024h,00Ch ; mov	ebx, dword ptr [esp + 0xc]
 db 08Bh,004h,006h ; mov	eax, dword ptr [esi + eax]
 db 089h,004h,00Bh ; mov	dword ptr [ebx + ecx], eax
 db 0C7h,044h,00Bh,004h,000h,000h,000h,000h ; mov	dword ptr [ebx + ecx + 0x4], 0x0
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 047h ; inc	edi
 db 003h,074h,024h,064h ; add	esi, dword ptr [esp + 0x64]
 db 03Bh,07Ch,024h,03Ch ; cmp	edi, dword ptr [esp + 0x3c]
 db 00Fh,084h,09Dh,092h,000h,000h ; je	0x97aa <vxgl_fuse_kernel+0x97aa>
 db 08Bh,042h,074h ; mov	eax, dword ptr [edx + 0x74]
 db 08Bh,08Ah,0F0h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xf0]
 db 089h,074h,024h,00Ch ; mov	dword ptr [esp + 0xc], esi
 db 089h,07Ch,024h,010h ; mov	dword ptr [esp + 0x10], edi
 db 00Fh,0AFh,0C7h ; imul	eax, edi
 db 003h,042h,070h ; add	eax, dword ptr [edx + 0x70]
 db 0F6h,0C1h,009h ; test	cl, 0x9
 db 074h,04Ch ; je	0x575 <vxgl_fuse_kernel+0x575>
 db 0F6h,0C1h,008h ; test	cl, 0x8
 db 089h,0C3h ; mov	ebx, eax
 db 089h,0C6h ; mov	esi, eax
 db 089h,0D7h ; mov	edi, edx
 db 00Fh,044h,05Ch,024h,04Ch ; cmove	ebx, dword ptr [esp + 0x4c]
 db 0F6h,0C1h,001h ; test	cl, 0x1
 db 00Fh,044h,074h,024h,06Ch ; cmove	esi, dword ptr [esp + 0x6c]
 db 0F3h,00Fh,010h,006h ; movss	xmm0, dword ptr [esi]
 db 0F3h,00Fh,010h,04Eh,004h ; movss	xmm1, dword ptr [esi + 0x4]
 db 0F3h,00Fh,010h,056h,008h ; movss	xmm2, dword ptr [esi + 0x8]
 db 0F3h,00Fh,059h,087h,02Ch,001h,000h,000h ; mulss	xmm0, dword ptr [edi + 0x12c]
 db 0F3h,00Fh,059h,08Fh,030h,001h,000h,000h ; mulss	xmm1, dword ptr [edi + 0x130]
 db 0F3h,00Fh,059h,097h,034h,001h,000h,000h ; mulss	xmm2, dword ptr [edi + 0x134]
 db 0F3h,00Fh,058h,003h ; addss	xmm0, dword ptr [ebx]
 db 0F3h,00Fh,058h,04Bh,004h ; addss	xmm1, dword ptr [ebx + 0x4]
 db 0F3h,00Fh,058h,053h,008h ; addss	xmm2, dword ptr [ebx + 0x8]
 db 0EBh,018h ; jmp	0x58d <vxgl_fuse_kernel+0x58d>
 db 0F3h,00Fh,010h,082h,0F4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xf4]
 db 0F3h,00Fh,010h,08Ah,0F8h,000h,000h,000h ; movss	xmm1, dword ptr [edx + 0xf8]
 db 0F3h,00Fh,010h,092h,0FCh,000h,000h,000h ; movss	xmm2, dword ptr [edx + 0xfc]
 db 0F6h,0C1h,002h ; test	cl, 0x2
 db 089h,04Ch,024h,018h ; mov	dword ptr [esp + 0x18], ecx
 db 075h,00Dh ; jne	0x5a3 <vxgl_fuse_kernel+0x5a3>
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,010h,09Ah,000h,001h,000h,000h ; movss	xmm3, dword ptr [edx + 0x100]
 db 0EBh,015h ; jmp	0x5b8 <vxgl_fuse_kernel+0x5b8>
 db 08Bh,04Dh,008h ; mov	ecx, dword ptr [ebp + 0x8]
 db 08Dh,050h,00Ch ; lea	edx, [eax + 0xc]
 db 083h,079h,078h,004h ; cmp	dword ptr [ecx + 0x78], 0x4
 db 00Fh,045h,054h,024h,01Ch ; cmovne	edx, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,01Ah ; movss	xmm3, dword ptr [edx]
 db 089h,0CAh ; mov	edx, ecx
 db 0F3h,00Fh,011h,09Ch,024h,0A0h,000h,000h,000h ; movss	dword ptr [esp + 0xa0], xmm3
 db 08Bh,04Ch,024h,010h ; mov	ecx, dword ptr [esp + 0x10]
 db 08Bh,0B2h,0D0h,000h,000h,000h ; mov	esi, dword ptr [edx + 0xd0]
 db 031h,0DBh ; xor	ebx, ebx
 db 00Fh,0AFh,0F1h ; imul	esi, ecx
 db 08Bh,08Ah,0CCh,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xcc]
 db 089h,04Ch,024h,02Ch ; mov	dword ptr [esp + 0x2c], ecx
 db 08Bh,08Ah,0E0h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xe0]
 db 031h,0D2h ; xor	edx, edx
 db 089h,04Ch,024h,014h ; mov	dword ptr [esp + 0x14], ecx
 db 08Bh,04Ch,024h,018h ; mov	ecx, dword ptr [esp + 0x18]
 db 089h,074h,024h,024h ; mov	dword ptr [esp + 0x24], esi
 db 08Bh,074h,024h,034h ; mov	esi, dword ptr [esp + 0x34]
 db 0EBh,02Fh ; jmp	0x623 <vxgl_fuse_kernel+0x623>
 db 069h,0FAh,098h,000h,000h,000h ; imul	edi, edx, 0x98
 db 08Bh,04Dh,008h ; mov	ecx, dword ptr [ebp + 0x8]
 db 08Dh,0BCh,039h,0A0h,001h,000h,000h ; lea	edi, [ecx + edi + 0x1a0]
 db 08Bh,04Ch,024h,018h ; mov	ecx, dword ptr [esp + 0x18]
 db 089h,0BCh,094h,0CCh,001h,000h,000h ; mov	dword ptr [esp + 4*edx + 0x1cc], edi
 db 042h ; inc	edx
 db 081h,0C6h,098h,000h,000h,000h ; add	esi, 0x98
 db 083h,0C3h,024h ; add	ebx, 0x24
 db 039h,054h,024h,014h ; cmp	dword ptr [esp + 0x14], edx
 db 00Fh,084h,00Eh,001h,000h,000h ; je	0x731 <vxgl_fuse_kernel+0x731>
 db 0F6h,0C1h,001h ; test	cl, 0x1
 db 075h,016h ; jne	0x63e <vxgl_fuse_kernel+0x63e>
 db 069h,0FAh,098h,000h,000h,000h ; imul	edi, edx, 0x98
 db 08Bh,04Dh,008h ; mov	ecx, dword ptr [ebp + 0x8]
 db 08Dh,0BCh,039h,088h,001h,000h,000h ; lea	edi, [ecx + edi + 0x188]
 db 08Bh,04Ch,024h,018h ; mov	ecx, dword ptr [esp + 0x18]
 db 0EBh,03Fh ; jmp	0x67d <vxgl_fuse_kernel+0x67d>
 db 0F3h,00Fh,010h,05Eh,0E0h ; movss	xmm3, dword ptr [esi - 0x20]
 db 08Dh,0BCh,01Ch,02Ch,002h,000h,000h ; lea	edi, [esp + ebx + 0x22c]
 db 0F3h,00Fh,059h,018h ; mulss	xmm3, dword ptr [eax]
 db 0F3h,00Fh,011h,09Ch,01Ch,02Ch,002h,000h,000h ; movss	dword ptr [esp + ebx + 0x22c], xmm3
 db 0F3h,00Fh,010h,05Eh,0E4h ; movss	xmm3, dword ptr [esi - 0x1c]
 db 0F3h,00Fh,059h,058h,004h ; mulss	xmm3, dword ptr [eax + 0x4]
 db 0F3h,00Fh,011h,09Ch,01Ch,030h,002h,000h,000h ; movss	dword ptr [esp + ebx + 0x230], xmm3
 db 0F3h,00Fh,010h,05Eh,0E8h ; movss	xmm3, dword ptr [esi - 0x18]
 db 0F3h,00Fh,059h,058h,008h ; mulss	xmm3, dword ptr [eax + 0x8]
 db 0F3h,00Fh,011h,09Ch,01Ch,034h,002h,000h,000h ; movss	dword ptr [esp + ebx + 0x234], xmm3
 db 0F6h,0C1h,002h ; test	cl, 0x2
 db 089h,0BCh,094h,00Ch,002h,000h,000h ; mov	dword ptr [esp + 4*edx + 0x20c], edi
 db 075h,016h ; jne	0x69f <vxgl_fuse_kernel+0x69f>
 db 069h,0FAh,098h,000h,000h,000h ; imul	edi, edx, 0x98
 db 08Bh,04Dh,008h ; mov	ecx, dword ptr [ebp + 0x8]
 db 08Dh,0BCh,039h,094h,001h,000h,000h ; lea	edi, [ecx + edi + 0x194]
 db 08Bh,04Ch,024h,018h ; mov	ecx, dword ptr [esp + 0x18]
 db 0EBh,03Fh ; jmp	0x6de <vxgl_fuse_kernel+0x6de>
 db 0F3h,00Fh,010h,05Eh,0ECh ; movss	xmm3, dword ptr [esi - 0x14]
 db 08Dh,0BCh,01Ch,038h,002h,000h,000h ; lea	edi, [esp + ebx + 0x238]
 db 0F3h,00Fh,059h,018h ; mulss	xmm3, dword ptr [eax]
 db 0F3h,00Fh,011h,09Ch,01Ch,038h,002h,000h,000h ; movss	dword ptr [esp + ebx + 0x238], xmm3
 db 0F3h,00Fh,010h,05Eh,0F0h ; movss	xmm3, dword ptr [esi - 0x10]
 db 0F3h,00Fh,059h,058h,004h ; mulss	xmm3, dword ptr [eax + 0x4]
 db 0F3h,00Fh,011h,09Ch,01Ch,03Ch,002h,000h,000h ; movss	dword ptr [esp + ebx + 0x23c], xmm3
 db 0F3h,00Fh,010h,05Eh,0F4h ; movss	xmm3, dword ptr [esi - 0xc]
 db 0F3h,00Fh,059h,058h,008h ; mulss	xmm3, dword ptr [eax + 0x8]
 db 0F3h,00Fh,011h,09Ch,01Ch,040h,002h,000h,000h ; movss	dword ptr [esp + ebx + 0x240], xmm3
 db 0F6h,0C1h,004h ; test	cl, 0x4
 db 089h,0BCh,094h,0ECh,001h,000h,000h ; mov	dword ptr [esp + 4*edx + 0x1ec], edi
 db 00Fh,084h,006h,0FFh,0FFh,0FFh ; je	0x5f4 <vxgl_fuse_kernel+0x5f4>
 db 0F3h,00Fh,010h,05Eh,0F8h ; movss	xmm3, dword ptr [esi - 0x8]
 db 08Dh,0BCh,01Ch,044h,002h,000h,000h ; lea	edi, [esp + ebx + 0x244]
 db 0F3h,00Fh,059h,018h ; mulss	xmm3, dword ptr [eax]
 db 0F3h,00Fh,011h,09Ch,01Ch,044h,002h,000h,000h ; movss	dword ptr [esp + ebx + 0x244], xmm3
 db 0F3h,00Fh,010h,05Eh,0FCh ; movss	xmm3, dword ptr [esi - 0x4]
 db 0F3h,00Fh,059h,058h,004h ; mulss	xmm3, dword ptr [eax + 0x4]
 db 0F3h,00Fh,011h,09Ch,01Ch,048h,002h,000h,000h ; movss	dword ptr [esp + ebx + 0x248], xmm3
 db 0F3h,00Fh,010h,01Eh ; movss	xmm3, dword ptr [esi]
 db 0F3h,00Fh,059h,058h,008h ; mulss	xmm3, dword ptr [eax + 0x8]
 db 0F3h,00Fh,011h,09Ch,01Ch,04Ch,002h,000h,000h ; movss	dword ptr [esp + ebx + 0x24c], xmm3
 db 0E9h,0D7h,0FEh,0FFh,0FFh ; jmp	0x608 <vxgl_fuse_kernel+0x608>
 db 08Bh,04Dh,008h ; mov	ecx, dword ptr [ebp + 0x8]
 db 08Bh,044h,024h,024h ; mov	eax, dword ptr [esp + 0x24]
 db 08Bh,054h,024h,02Ch ; mov	edx, dword ptr [esp + 0x2c]
 db 0F3h,00Fh,010h,01Ch,002h ; movss	xmm3, dword ptr [edx + eax]
 db 0F3h,00Fh,010h,0A1h,044h,001h,000h,000h ; movss	xmm4, dword ptr [ecx + 0x144]
 db 0F3h,00Fh,010h,07Ch,002h,004h ; movss	xmm7, dword ptr [edx + eax + 0x4]
 db 0F3h,00Fh,010h,0B1h,048h,001h,000h,000h ; movss	xmm6, dword ptr [ecx + 0x148]
 db 0F3h,00Fh,010h,0A9h,04Ch,001h,000h,000h ; movss	xmm5, dword ptr [ecx + 0x14c]
 db 0F3h,00Fh,059h,0E3h ; mulss	xmm4, xmm3
 db 0F3h,00Fh,059h,0F7h ; mulss	xmm6, xmm7
 db 0F3h,00Fh,058h,0F4h ; addss	xmm6, xmm4
 db 0F3h,00Fh,010h,064h,002h,008h ; movss	xmm4, dword ptr [edx + eax + 0x8]
 db 08Bh,084h,024h,00Ch,002h,000h,000h ; mov	eax, dword ptr [esp + 0x20c]
 db 0F3h,00Fh,059h,0ECh ; mulss	xmm5, xmm4
 db 0F3h,00Fh,058h,000h ; addss	xmm0, dword ptr [eax]
 db 0F3h,00Fh,058h,048h,004h ; addss	xmm1, dword ptr [eax + 0x4]
 db 0F3h,00Fh,058h,050h,008h ; addss	xmm2, dword ptr [eax + 0x8]
 db 0F3h,00Fh,058h,0EEh ; addss	xmm5, xmm6
 db 0F3h,00Fh,010h,0B1h,034h,006h,000h,000h ; movss	xmm6, dword ptr [ecx + 0x634]
 db 00Fh,02Eh,0F5h ; ucomiss	xmm6, xmm5
 db 00Fh,087h,094h,000h,000h,000h ; ja	0x833 <vxgl_fuse_kernel+0x833>
 db 0F3h,00Fh,059h,099h,050h,001h,000h,000h ; mulss	xmm3, dword ptr [ecx + 0x150]
 db 0F3h,00Fh,059h,0B9h,054h,001h,000h,000h ; mulss	xmm7, dword ptr [ecx + 0x154]
 db 0F3h,00Fh,059h,0A1h,058h,001h,000h,000h ; mulss	xmm4, dword ptr [ecx + 0x158]
 db 08Bh,084h,024h,0ECh,001h,000h,000h ; mov	eax, dword ptr [esp + 0x1ec]
 db 0F3h,00Fh,058h,0FBh ; addss	xmm7, xmm3
 db 0F3h,00Fh,010h,018h ; movss	xmm3, dword ptr [eax]
 db 0F3h,00Fh,059h,0DDh ; mulss	xmm3, xmm5
 db 0F3h,00Fh,058h,0E7h ; addss	xmm4, xmm7
 db 0F3h,00Fh,010h,078h,004h ; movss	xmm7, dword ptr [eax + 0x4]
 db 0F3h,00Fh,058h,0C3h ; addss	xmm0, xmm3
 db 0F3h,00Fh,059h,0FDh ; mulss	xmm7, xmm5
 db 0F3h,00Fh,059h,068h,008h ; mulss	xmm5, dword ptr [eax + 0x8]
 db 00Fh,02Eh,0E6h ; ucomiss	xmm4, xmm6
 db 0F3h,00Fh,058h,0CFh ; addss	xmm1, xmm7
 db 0F3h,00Fh,058h,0D5h ; addss	xmm2, xmm5
 db 076h,046h ; jbe	0x833 <vxgl_fuse_kernel+0x833>
 db 083h,0B9h,0ECh,000h,000h,000h,000h ; cmp	dword ptr [ecx + 0xec], 0x0
 db 0F3h,00Fh,010h,07Ch,024h,038h ; movss	xmm7, dword ptr [esp + 0x38]
 db 075h,03Dh ; jne	0x839 <vxgl_fuse_kernel+0x839>
 db 0F3h,00Fh,010h,099h,010h,006h,000h,000h ; movss	xmm3, dword ptr [ecx + 0x610]
 db 0F3h,00Fh,059h,0DCh ; mulss	xmm3, xmm4
 db 0F3h,00Fh,02Ch,0C3h ; cvttss2si	eax, xmm3
 db 03Dh,0FFh,000h,000h,000h ; cmp	eax, 0xff
 db 00Fh,085h,06Dh,005h,000h,000h ; jne	0xd84 <vxgl_fuse_kernel+0xd84>
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,028h ; movss	xmm5, dword ptr [eax]
 db 00Fh,02Eh,0ECh ; ucomiss	xmm5, xmm4
 db 00Fh,085h,013h,066h,000h,000h ; jne	0x6e3b <vxgl_fuse_kernel+0x6e3b>
 db 00Fh,08Bh,084h,005h,000h,000h ; jnp	0xdb2 <vxgl_fuse_kernel+0xdb2>
 db 0E9h,008h,066h,000h,000h ; jmp	0x6e3b <vxgl_fuse_kernel+0x6e3b>
 db 0F3h,00Fh,010h,07Ch,024h,038h ; movss	xmm7, dword ptr [esp + 0x38]
 db 00Fh,028h,0EFh ; movaps	xmm5, xmm7
 db 00Fh,028h,0E7h ; movaps	xmm4, xmm7
 db 0F3h,00Fh,010h,074h,024h,030h ; movss	xmm6, dword ptr [esp + 0x30]
 db 00Fh,028h,0DFh ; movaps	xmm3, xmm7
 db 066h,00Fh,07Eh,0D3h ; movd	ebx, xmm2
 db 066h,00Fh,07Eh,0CFh ; movd	edi, xmm1
 db 066h,00Fh,07Eh,0C1h ; movd	ecx, xmm0
 db 0F3h,00Fh,059h,0EAh ; mulss	xmm5, xmm2
 db 0F3h,00Fh,059h,0E1h ; mulss	xmm4, xmm1
 db 0F3h,00Fh,059h,0D8h ; mulss	xmm3, xmm0
 db 0F3h,00Fh,010h,094h,024h,0A0h,000h,000h,000h ; movss	xmm2, dword ptr [esp + 0xa0]
 db 081h,0FBh,000h,000h,07Fh,03Fh ; cmp	ebx, 0x3f7f0000
 db 089h,04Ch,024h,014h ; mov	dword ptr [esp + 0x14], ecx
 db 0F3h,00Fh,058h,0EEh ; addss	xmm5, xmm6
 db 0F3h,00Fh,058h,0E6h ; addss	xmm4, xmm6
 db 0F3h,00Fh,058h,0DEh ; addss	xmm3, xmm6
 db 066h,00Fh,07Eh,0E8h ; movd	eax, xmm5
 db 00Fh,028h,0EFh ; movaps	xmm5, xmm7
 db 066h,00Fh,07Eh,0E6h ; movd	esi, xmm4
 db 0F3h,00Fh,011h,05Ch,024h,018h ; movss	dword ptr [esp + 0x18], xmm3
 db 0F3h,00Fh,059h,0EAh ; mulss	xmm5, xmm2
 db 00Fh,0B6h,0D0h ; movzx	edx, al
 db 0B8h,0FFh,000h,000h,000h ; mov	eax, 0xff
 db 00Fh,04Dh,0D0h ; cmovge	edx, eax
 db 085h,0DBh ; test	ebx, ebx
 db 0BBh,000h,000h,000h,000h ; mov	ebx, 0x0
 db 0B8h,000h,0FFh,000h,000h ; mov	eax, 0xff00
 db 0F3h,00Fh,058h,0EEh ; addss	xmm5, xmm6
 db 00Fh,048h,0D3h ; cmovs	edx, ebx
 db 0C1h,0E6h,008h ; shl	esi, 0x8
 db 081h,0FFh,000h,000h,07Fh,03Fh ; cmp	edi, 0x3f7f0000
 db 00Fh,0B7h,0F6h ; movzx	esi, si
 db 00Fh,04Dh,0F0h ; cmovge	esi, eax
 db 085h,0FFh ; test	edi, edi
 db 00Fh,0B6h,07Ch,024h,018h ; movzx	edi, byte ptr [esp + 0x18]
 db 00Fh,048h,0F3h ; cmovs	esi, ebx
 db 0C1h,0E7h,010h ; shl	edi, 0x10
 db 0BBh,000h,000h,0FFh,000h ; mov	ebx, 0xff0000
 db 081h,0F9h,000h,000h,07Fh,03Fh ; cmp	ecx, 0x3f7f0000
 db 066h,00Fh,07Eh,0D1h ; movd	ecx, xmm2
 db 066h,00Fh,07Eh,0E8h ; movd	eax, xmm5
 db 00Fh,04Dh,0FBh ; cmovge	edi, ebx
 db 083h,07Ch,024h,014h,000h ; cmp	dword ptr [esp + 0x14], 0x0
 db 0BBh,000h,000h,000h,000h ; mov	ebx, 0x0
 db 00Fh,048h,0FBh ; cmovs	edi, ebx
 db 0BBh,000h,000h,000h,0FFh ; mov	ebx, 0xff000000
 db 0C1h,0E0h,018h ; shl	eax, 0x18
 db 081h,0F9h,000h,000h,07Fh,03Fh ; cmp	ecx, 0x3f7f0000
 db 00Fh,04Dh,0C3h ; cmovge	eax, ebx
 db 085h,0C9h ; test	ecx, ecx
 db 0BBh,000h,000h,000h,000h ; mov	ebx, 0x0
 db 08Bh,04Ch,024h,010h ; mov	ecx, dword ptr [esp + 0x10]
 db 00Fh,048h,0C3h ; cmovs	eax, ebx
 db 00Fh,0AFh,04Ch,024h,058h ; imul	ecx, dword ptr [esp + 0x58]
 db 08Bh,05Ch,024h,054h ; mov	ebx, dword ptr [esp + 0x54]
 db 009h,0D0h ; or	eax, edx
 db 08Bh,054h,024h,00Ch ; mov	edx, dword ptr [esp + 0xc]
 db 009h,0F0h ; or	eax, esi
 db 009h,0F8h ; or	eax, edi
 db 080h,0BCh,024h,0CCh,000h,000h,000h,000h ; cmp	byte ptr [esp + 0xcc], 0x0
 db 0F3h,00Fh,010h,004h,00Bh ; movss	xmm0, dword ptr [ebx + ecx]
 db 0F3h,00Fh,059h,084h,024h,030h,001h,000h,000h ; mulss	xmm0, dword ptr [esp + 0x130]
 db 0F3h,00Fh,058h,084h,024h,010h,001h,000h,000h ; addss	xmm0, dword ptr [esp + 0x110]
 db 0F3h,00Fh,011h,002h ; movss	dword ptr [edx], xmm0
 db 00Fh,084h,0C2h,000h,000h,000h ; je	0xa0e <vxgl_fuse_kernel+0xa0e>
 db 0F3h,00Fh,010h,044h,00Bh,004h ; movss	xmm0, dword ptr [ebx + ecx + 0x4]
 db 083h,07Ch,024h,060h,000h ; cmp	dword ptr [esp + 0x60], 0x0
 db 08Bh,074h,024h,020h ; mov	esi, dword ptr [esp + 0x20]
 db 08Bh,07Ch,024h,010h ; mov	edi, dword ptr [esp + 0x10]
 db 0F3h,00Fh,059h,084h,024h,0F0h,000h,000h,000h ; mulss	xmm0, dword ptr [esp + 0xf0]
 db 0F3h,00Fh,058h,084h,024h,0B0h,000h,000h,000h ; addss	xmm0, dword ptr [esp + 0xb0]
 db 0F3h,00Fh,011h,042h,004h ; movss	dword ptr [edx + 0x4], xmm0
 db 0F3h,00Fh,010h,044h,00Bh,008h ; movss	xmm0, dword ptr [ebx + ecx + 0x8]
 db 0F3h,00Fh,059h,084h,024h,0E0h,000h,000h,000h ; mulss	xmm0, dword ptr [esp + 0xe0]
 db 0F3h,00Fh,058h,044h,024h,070h ; addss	xmm0, dword ptr [esp + 0x70]
 db 0F3h,00Fh,011h,042h,008h ; movss	dword ptr [edx + 0x8], xmm0
 db 0F3h,00Fh,010h,044h,00Bh,00Ch ; movss	xmm0, dword ptr [ebx + ecx + 0xc]
 db 08Bh,05Ch,024h,028h ; mov	ebx, dword ptr [esp + 0x28]
 db 0F3h,00Fh,011h,042h,00Ch ; movss	dword ptr [edx + 0xc], xmm0
 db 089h,042h,010h ; mov	dword ptr [edx + 0x10], eax
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 00Fh,084h,087h,003h,000h,000h ; je	0xd32 <vxgl_fuse_kernel+0xd32>
 db 08Bh,082h,0A8h,000h,000h,000h ; mov	eax, dword ptr [edx + 0xa8]
 db 08Bh,08Ah,0A4h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xa4]
 db 00Fh,0AFh,0C7h ; imul	eax, edi
 db 083h,0BAh,0A0h,000h,000h,000h,000h ; cmp	dword ptr [edx + 0xa0], 0x0
 db 00Fh,084h,004h,002h,000h,000h ; je	0xbcb <vxgl_fuse_kernel+0xbcb>
 db 0F3h,00Fh,010h,00Ch,001h ; movss	xmm1, dword ptr [ecx + eax]
 db 0F3h,00Fh,010h,044h,001h,004h ; movss	xmm0, dword ptr [ecx + eax + 0x4]
 db 0F3h,00Fh,059h,08Ah,0B0h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb0]
 db 0F3h,00Fh,059h,082h,0B4h,000h,000h,000h ; mulss	xmm0, dword ptr [edx + 0xb4]
 db 08Bh,092h,0ACh,000h,000h,000h ; mov	edx, dword ptr [edx + 0xac]
 db 083h,0FAh,003h ; cmp	edx, 0x3
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 00Fh,084h,002h,002h,000h,000h ; je	0xbf7 <vxgl_fuse_kernel+0xbf7>
 db 083h,0FAh,002h ; cmp	edx, 0x2
 db 00Fh,085h,018h,002h,000h,000h ; jne	0xc16 <vxgl_fuse_kernel+0xc16>
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,058h,082h,0BCh,000h,000h,000h ; addss	xmm0, dword ptr [edx + 0xbc]
 db 0E9h,02Fh,002h,000h,000h ; jmp	0xc3d <vxgl_fuse_kernel+0xc3d>
 db 08Bh,0BCh,024h,0DCh,000h,000h,000h ; mov	edi, dword ptr [esp + 0xdc]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 08Bh,05Ch,024h,028h ; mov	ebx, dword ptr [esp + 0x28]
 db 083h,0FFh,004h ; cmp	edi, 0x4
 db 072h,047h ; jb	0xa68 <vxgl_fuse_kernel+0xa68>
 db 08Bh,074h,024h,054h ; mov	esi, dword ptr [esp + 0x54]
 db 08Bh,07Ch,024h,00Ch ; mov	edi, dword ptr [esp + 0xc]
 db 0F3h,00Fh,010h,044h,00Eh,004h ; movss	xmm0, dword ptr [esi + ecx + 0x4]
 db 0F3h,00Fh,059h,084h,024h,0F0h,000h,000h,000h ; mulss	xmm0, dword ptr [esp + 0xf0]
 db 0F3h,00Fh,058h,084h,024h,0B0h,000h,000h,000h ; addss	xmm0, dword ptr [esp + 0xb0]
 db 0F3h,00Fh,011h,047h,004h ; movss	dword ptr [edi + 0x4], xmm0
 db 0F3h,00Fh,010h,044h,00Eh,008h ; movss	xmm0, dword ptr [esi + ecx + 0x8]
 db 0F3h,00Fh,059h,084h,024h,0E0h,000h,000h,000h ; mulss	xmm0, dword ptr [esp + 0xe0]
 db 0F3h,00Fh,058h,044h,024h,070h ; addss	xmm0, dword ptr [esp + 0x70]
 db 0F3h,00Fh,011h,047h,008h ; movss	dword ptr [edi + 0x8], xmm0
 db 0F3h,00Fh,010h,044h,00Eh,00Ch ; movss	xmm0, dword ptr [esi + ecx + 0xc]
 db 0EBh,070h ; jmp	0xad8 <vxgl_fuse_kernel+0xad8>
 db 083h,0FFh,001h ; cmp	edi, 0x1
 db 076h,04Ah ; jbe	0xab7 <vxgl_fuse_kernel+0xab7>
 db 08Bh,074h,024h,054h ; mov	esi, dword ptr [esp + 0x54]
 db 083h,0FFh,003h ; cmp	edi, 0x3
 db 08Bh,07Ch,024h,00Ch ; mov	edi, dword ptr [esp + 0xc]
 db 0F3h,00Fh,010h,044h,00Eh,004h ; movss	xmm0, dword ptr [esi + ecx + 0x4]
 db 0F3h,00Fh,059h,084h,024h,0F0h,000h,000h,000h ; mulss	xmm0, dword ptr [esp + 0xf0]
 db 0F3h,00Fh,058h,084h,024h,0B0h,000h,000h,000h ; addss	xmm0, dword ptr [esp + 0xb0]
 db 0F3h,00Fh,011h,047h,004h ; movss	dword ptr [edi + 0x4], xmm0
 db 00Fh,028h,044h,024h,070h ; movaps	xmm0, xmmword ptr [esp + 0x70]
 db 075h,031h ; jne	0xacd <vxgl_fuse_kernel+0xacd>
 db 08Bh,074h,024h,054h ; mov	esi, dword ptr [esp + 0x54]
 db 0F3h,00Fh,010h,044h,00Eh,008h ; movss	xmm0, dword ptr [esi + ecx + 0x8]
 db 0F3h,00Fh,059h,084h,024h,0E0h,000h,000h,000h ; mulss	xmm0, dword ptr [esp + 0xe0]
 db 0F3h,00Fh,058h,044h,024h,070h ; addss	xmm0, dword ptr [esp + 0x70]
 db 0EBh,016h ; jmp	0xacd <vxgl_fuse_kernel+0xacd>
 db 00Fh,028h,084h,024h,0B0h,000h,000h,000h ; movaps	xmm0, xmmword ptr [esp + 0xb0]
 db 08Bh,07Ch,024h,00Ch ; mov	edi, dword ptr [esp + 0xc]
 db 0F3h,00Fh,011h,047h,004h ; movss	dword ptr [edi + 0x4], xmm0
 db 00Fh,028h,044h,024h,070h ; movaps	xmm0, xmmword ptr [esp + 0x70]
 db 0F3h,00Fh,011h,047h,008h ; movss	dword ptr [edi + 0x8], xmm0
 db 0F3h,00Fh,010h,044h,024h,048h ; movss	xmm0, dword ptr [esp + 0x48]
 db 083h,07Ch,024h,050h,000h ; cmp	dword ptr [esp + 0x50], 0x0
 db 0F3h,00Fh,011h,047h,00Ch ; movss	dword ptr [edi + 0xc], xmm0
 db 089h,047h,010h ; mov	dword ptr [edi + 0x10], eax
 db 074h,072h ; je	0xb59 <vxgl_fuse_kernel+0xb59>
 db 083h,07Ch,024h,060h,000h ; cmp	dword ptr [esp + 0x60], 0x0
 db 08Bh,07Ch,024h,010h ; mov	edi, dword ptr [esp + 0x10]
 db 00Fh,084h,0DCh,000h,000h,000h ; je	0xbd2 <vxgl_fuse_kernel+0xbd2>
 db 08Bh,082h,0A8h,000h,000h,000h ; mov	eax, dword ptr [edx + 0xa8]
 db 08Bh,08Ah,0A4h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xa4]
 db 00Fh,0AFh,0C7h ; imul	eax, edi
 db 083h,0BAh,0A0h,000h,000h,000h,000h ; cmp	dword ptr [edx + 0xa0], 0x0
 db 00Fh,084h,0DBh,000h,000h,000h ; je	0xbed <vxgl_fuse_kernel+0xbed>
 db 0F3h,00Fh,010h,00Ch,001h ; movss	xmm1, dword ptr [ecx + eax]
 db 0F3h,00Fh,010h,044h,001h,004h ; movss	xmm0, dword ptr [ecx + eax + 0x4]
 db 0F3h,00Fh,059h,08Ah,0B0h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb0]
 db 0F3h,00Fh,059h,082h,0B4h,000h,000h,000h ; mulss	xmm0, dword ptr [edx + 0xb4]
 db 08Bh,092h,0ACh,000h,000h,000h ; mov	edx, dword ptr [edx + 0xac]
 db 083h,0FAh,003h ; cmp	edx, 0x3
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 00Fh,084h,0AAh,002h,000h,000h ; je	0xdea <vxgl_fuse_kernel+0xdea>
 db 083h,0FAh,002h ; cmp	edx, 0x2
 db 00Fh,085h,0C0h,002h,000h,000h ; jne	0xe09 <vxgl_fuse_kernel+0xe09>
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,058h,082h,0BCh,000h,000h,000h ; addss	xmm0, dword ptr [edx + 0xbc]
 db 0E9h,0D7h,002h,000h,000h ; jmp	0xe30 <vxgl_fuse_kernel+0xe30>
 db 083h,07Ch,024h,060h,000h ; cmp	dword ptr [esp + 0x60], 0x0
 db 08Bh,07Ch,024h,010h ; mov	edi, dword ptr [esp + 0x10]
 db 00Fh,084h,0B6h,003h,000h,000h ; je	0xf1e <vxgl_fuse_kernel+0xf1e>
 db 08Bh,082h,0A8h,000h,000h,000h ; mov	eax, dword ptr [edx + 0xa8]
 db 08Bh,08Ah,0A4h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xa4]
 db 00Fh,0AFh,0C7h ; imul	eax, edi
 db 083h,0BAh,0A0h,000h,000h,000h,000h ; cmp	dword ptr [edx + 0xa0], 0x0
 db 00Fh,084h,05Ch,002h,000h,000h ; je	0xde0 <vxgl_fuse_kernel+0xde0>
 db 0F3h,00Fh,010h,00Ch,001h ; movss	xmm1, dword ptr [ecx + eax]
 db 0F3h,00Fh,010h,044h,001h,004h ; movss	xmm0, dword ptr [ecx + eax + 0x4]
 db 0F3h,00Fh,059h,08Ah,0B0h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb0]
 db 0F3h,00Fh,059h,082h,0B4h,000h,000h,000h ; mulss	xmm0, dword ptr [edx + 0xb4]
 db 08Bh,092h,0ACh,000h,000h,000h ; mov	edx, dword ptr [edx + 0xac]
 db 083h,0FAh,003h ; cmp	edx, 0x3
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 00Fh,084h,0F3h,003h,000h,000h ; je	0xfa5 <vxgl_fuse_kernel+0xfa5>
 db 083h,0FAh,002h ; cmp	edx, 0x2
 db 00Fh,085h,009h,004h,000h,000h ; jne	0xfc4 <vxgl_fuse_kernel+0xfc4>
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,058h,082h,0BCh,000h,000h,000h ; addss	xmm0, dword ptr [edx + 0xbc]
 db 0E9h,020h,004h,000h,000h ; jmp	0xfeb <vxgl_fuse_kernel+0xfeb>
 db 0F3h,00Fh,010h,004h,001h ; movss	xmm0, dword ptr [ecx + eax]
 db 0EBh,06Bh ; jmp	0xc3d <vxgl_fuse_kernel+0xc3d>
 db 08Bh,044h,024h,00Ch ; mov	eax, dword ptr [esp + 0xc]
 db 066h,0C7h,040h,014h,000h,000h ; mov	word ptr [eax + 0x14], 0x0
 db 0C6h,040h,016h,000h ; mov	byte ptr [eax + 0x16], 0x0
 db 085h,0DBh ; test	ebx, ebx
 db 00Fh,085h,03Eh,003h,000h,000h ; jne	0xf26 <vxgl_fuse_kernel+0xf26>
 db 0E9h,00Dh,0F9h,0FFh,0FFh ; jmp	0x4fa <vxgl_fuse_kernel+0x4fa>
 db 0F3h,00Fh,010h,004h,001h ; movss	xmm0, dword ptr [ecx + eax]
 db 0E9h,039h,002h,000h,000h ; jmp	0xe30 <vxgl_fuse_kernel+0xe30>
 db 0F3h,00Fh,010h,04Ch,001h,008h ; movss	xmm1, dword ptr [ecx + eax + 0x8]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,059h,08Ah,0B8h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb8]
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,058h,082h,0BCh,000h,000h,000h ; addss	xmm0, dword ptr [edx + 0xbc]
 db 0EBh,027h ; jmp	0xc3d <vxgl_fuse_kernel+0xc3d>
 db 0F3h,00Fh,010h,04Ch,001h,008h ; movss	xmm1, dword ptr [ecx + eax + 0x8]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,010h,054h,001h,00Ch ; movss	xmm2, dword ptr [ecx + eax + 0xc]
 db 0F3h,00Fh,059h,08Ah,0B8h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb8]
 db 0F3h,00Fh,059h,092h,0BCh,000h,000h,000h ; mulss	xmm2, dword ptr [edx + 0xbc]
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,058h,0C2h ; addss	xmm0, xmm2
 db 0F3h,00Fh,010h,08Ah,03Ch,006h,000h,000h ; movss	xmm1, dword ptr [edx + 0x63c]
 db 08Bh,082h,09Ch,000h,000h,000h ; mov	eax, dword ptr [edx + 0x9c]
 db 083h,0F8h,002h ; cmp	eax, 0x2
 db 00Fh,054h,0C8h ; andps	xmm1, xmm0
 db 074h,036h ; je	0xc89 <vxgl_fuse_kernel+0xc89>
 db 083h,0F8h,001h ; cmp	eax, 0x1
 db 075h,03Bh ; jne	0xc93 <vxgl_fuse_kernel+0xc93>
 db 0F3h,00Fh,010h,092h,0C0h,000h,000h,000h ; movss	xmm2, dword ptr [edx + 0xc0]
 db 0F3h,00Fh,010h,082h,034h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x634]
 db 089h,0F3h ; mov	ebx, esi
 db 0F3h,00Fh,05Ch,0D1h ; subss	xmm2, xmm1
 db 0F3h,00Fh,059h,092h,0C4h,000h,000h,000h ; mulss	xmm2, dword ptr [edx + 0xc4]
 db 00Fh,02Eh,0C2h ; ucomiss	xmm0, xmm2
 db 077h,07Dh ; ja	0xcf8 <vxgl_fuse_kernel+0xcf8>
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,000h ; movss	xmm0, dword ptr [eax]
 db 0F3h,00Fh,05Dh,0C2h ; minss	xmm0, xmm2
 db 0EBh,06Fh ; jmp	0xcf8 <vxgl_fuse_kernel+0xcf8>
 db 0F3h,00Fh,010h,082h,0C4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xc4]
 db 0EBh,00Ch ; jmp	0xc9f <vxgl_fuse_kernel+0xc9f>
 db 0F3h,00Fh,010h,082h,0C4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xc4]
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 089h,0F3h ; mov	ebx, esi
 db 00Fh,057h,0C0h ; xorps	xmm0, xmm0
 db 0F3h,00Fh,05Ah,0C1h ; cvtss2sd	xmm0, xmm1
 db 0F2h,00Fh,059h,082h,040h,006h,000h,000h ; mulsd	xmm0, qword ptr [edx + 0x640]
 db 00Fh,057h,0C9h ; xorps	xmm1, xmm1
 db 0F2h,00Fh,05Ah,0C8h ; cvtsd2ss	xmm1, xmm0
 db 0F3h,00Fh,02Ch,0C1h ; cvttss2si	eax, xmm1
 db 03Dh,0FFh,000h,000h,000h ; cmp	eax, 0xff
 db 072h,00Ah ; jb	0xcd0 <vxgl_fuse_kernel+0xcd0>
 db 0F3h,00Fh,010h,082h,030h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x630]
 db 0EBh,028h ; jmp	0xcf8 <vxgl_fuse_kernel+0xcf8>
 db 00Fh,057h,0D2h ; xorps	xmm2, xmm2
 db 0F3h,00Fh,02Ah,0D0h ; cvtsi2ss	xmm2, eax
 db 08Bh,08Ah,0C8h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xc8]
 db 0F3h,00Fh,010h,01Ch,081h ; movss	xmm3, dword ptr [ecx + 4*eax]
 db 0F3h,00Fh,010h,044h,081h,004h ; movss	xmm0, dword ptr [ecx + 4*eax + 0x4]
 db 0F3h,00Fh,05Ch,0C3h ; subss	xmm0, xmm3
 db 0F3h,00Fh,05Ch,0CAh ; subss	xmm1, xmm2
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,058h,0C3h ; addss	xmm0, xmm3
 db 00Fh,028h,0CFh ; movaps	xmm1, xmm7
 db 066h,00Fh,07Eh,0C1h ; movd	ecx, xmm0
 db 0BEh,0FFh,000h,000h,000h ; mov	esi, 0xff
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 0F3h,00Fh,058h,04Ch,024h,030h ; addss	xmm1, dword ptr [esp + 0x30]
 db 081h,0F9h,000h,000h,07Fh,03Fh ; cmp	ecx, 0x3f7f0000
 db 066h,00Fh,07Eh,0C8h ; movd	eax, xmm1
 db 00Fh,04Dh,0C6h ; cmovge	eax, esi
 db 085h,0C9h ; test	ecx, ecx
 db 0B9h,000h,000h,000h,000h ; mov	ecx, 0x0
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 00Fh,048h,0C1h ; cmovs	eax, ecx
 db 088h,046h,017h ; mov	byte ptr [esi + 0x17], al
 db 089h,0DEh ; mov	esi, ebx
 db 08Bh,05Ch,024h,028h ; mov	ebx, dword ptr [esp + 0x28]
 db 085h,0DBh ; test	ebx, ebx
 db 00Fh,084h,0C0h,0F7h,0FFh,0FFh ; je	0x4fa <vxgl_fuse_kernel+0x4fa>
 db 089h,0F8h ; mov	eax, edi
 db 08Bh,08Ch,024h,00Ch,001h,000h,000h ; mov	ecx, dword ptr [esp + 0x10c]
 db 00Fh,0AFh,044h,024h,044h ; imul	eax, dword ptr [esp + 0x44]
 db 083h,0FBh,001h ; cmp	ebx, 0x1
 db 0F2h,00Fh,010h,004h,006h ; movsd	xmm0, qword ptr [esi + eax]
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 0F2h,00Fh,011h,004h,00Eh ; movsd	qword ptr [esi + ecx], xmm0
 db 00Fh,084h,09Bh,0F7h,0FFh,0FFh ; je	0x4fa <vxgl_fuse_kernel+0x4fa>
 db 089h,0F8h ; mov	eax, edi
 db 08Bh,04Ch,024h,040h ; mov	ecx, dword ptr [esp + 0x40]
 db 00Fh,0AFh,044h,024h,05Ch ; imul	eax, dword ptr [esp + 0x5c]
 db 0F2h,00Fh,010h,004h,001h ; movsd	xmm0, qword ptr [ecx + eax]
 db 08Bh,044h,024h,00Ch ; mov	eax, dword ptr [esp + 0xc]
 db 08Bh,08Ch,024h,008h,001h,000h,000h ; mov	ecx, dword ptr [esp + 0x108]
 db 0F2h,00Fh,011h,004h,008h ; movsd	qword ptr [eax + ecx], xmm0
 db 0E9h,076h,0F7h,0FFh,0FFh ; jmp	0x4fa <vxgl_fuse_kernel+0x4fa>
 db 00Fh,083h,0B1h,060h,000h,000h ; jae	0x6e3b <vxgl_fuse_kernel+0x6e3b>
 db 00Fh,057h,0E4h ; xorps	xmm4, xmm4
 db 0F3h,00Fh,02Ah,0E0h ; cvtsi2ss	xmm4, eax
 db 08Bh,089h,038h,001h,000h,000h ; mov	ecx, dword ptr [ecx + 0x138]
 db 0F3h,00Fh,010h,034h,081h ; movss	xmm6, dword ptr [ecx + 4*eax]
 db 0F3h,00Fh,010h,06Ch,081h,004h ; movss	xmm5, dword ptr [ecx + 4*eax + 0x4]
 db 0F3h,00Fh,05Ch,0EEh ; subss	xmm5, xmm6
 db 0F3h,00Fh,05Ch,0DCh ; subss	xmm3, xmm4
 db 0F3h,00Fh,059h,0EBh ; mulss	xmm5, xmm3
 db 0F3h,00Fh,058h,0EEh ; addss	xmm5, xmm6
 db 08Bh,084h,024h,0CCh,001h,000h,000h ; mov	eax, dword ptr [esp + 0x1cc]
 db 0F3h,00Fh,010h,018h ; movss	xmm3, dword ptr [eax]
 db 0F3h,00Fh,010h,060h,004h ; movss	xmm4, dword ptr [eax + 0x4]
 db 0F3h,00Fh,059h,0DDh ; mulss	xmm3, xmm5
 db 0F3h,00Fh,059h,0E5h ; mulss	xmm4, xmm5
 db 0F3h,00Fh,059h,068h,008h ; mulss	xmm5, dword ptr [eax + 0x8]
 db 0F3h,00Fh,058h,0C3h ; addss	xmm0, xmm3
 db 0F3h,00Fh,058h,0CCh ; addss	xmm1, xmm4
 db 0F3h,00Fh,058h,0D5h ; addss	xmm2, xmm5
 db 0E9h,059h,0FAh,0FFh,0FFh ; jmp	0x839 <vxgl_fuse_kernel+0x839>
 db 0F3h,00Fh,010h,004h,001h ; movss	xmm0, dword ptr [ecx + eax]
 db 0E9h,001h,002h,000h,000h ; jmp	0xfeb <vxgl_fuse_kernel+0xfeb>
 db 0F3h,00Fh,010h,04Ch,001h,008h ; movss	xmm1, dword ptr [ecx + eax + 0x8]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,059h,08Ah,0B8h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb8]
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,058h,082h,0BCh,000h,000h,000h ; addss	xmm0, dword ptr [edx + 0xbc]
 db 0EBh,027h ; jmp	0xe30 <vxgl_fuse_kernel+0xe30>
 db 0F3h,00Fh,010h,04Ch,001h,008h ; movss	xmm1, dword ptr [ecx + eax + 0x8]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,010h,054h,001h,00Ch ; movss	xmm2, dword ptr [ecx + eax + 0xc]
 db 0F3h,00Fh,059h,08Ah,0B8h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb8]
 db 0F3h,00Fh,059h,092h,0BCh,000h,000h,000h ; mulss	xmm2, dword ptr [edx + 0xbc]
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,058h,0C2h ; addss	xmm0, xmm2
 db 0F3h,00Fh,010h,08Ah,03Ch,006h,000h,000h ; movss	xmm1, dword ptr [edx + 0x63c]
 db 08Bh,082h,09Ch,000h,000h,000h ; mov	eax, dword ptr [edx + 0x9c]
 db 083h,0F8h,002h ; cmp	eax, 0x2
 db 00Fh,054h,0C8h ; andps	xmm1, xmm0
 db 074h,034h ; je	0xe7a <vxgl_fuse_kernel+0xe7a>
 db 083h,0F8h,001h ; cmp	eax, 0x1
 db 075h,039h ; jne	0xe84 <vxgl_fuse_kernel+0xe84>
 db 0F3h,00Fh,010h,092h,0C0h,000h,000h,000h ; movss	xmm2, dword ptr [edx + 0xc0]
 db 0F3h,00Fh,010h,082h,034h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x634]
 db 0F3h,00Fh,05Ch,0D1h ; subss	xmm2, xmm1
 db 0F3h,00Fh,059h,092h,0C4h,000h,000h,000h ; mulss	xmm2, dword ptr [edx + 0xc4]
 db 00Fh,02Eh,0C2h ; ucomiss	xmm0, xmm2
 db 077h,07Bh ; ja	0xee7 <vxgl_fuse_kernel+0xee7>
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,000h ; movss	xmm0, dword ptr [eax]
 db 0F3h,00Fh,05Dh,0C2h ; minss	xmm0, xmm2
 db 0EBh,06Dh ; jmp	0xee7 <vxgl_fuse_kernel+0xee7>
 db 0F3h,00Fh,010h,082h,0C4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xc4]
 db 0EBh,00Ch ; jmp	0xe90 <vxgl_fuse_kernel+0xe90>
 db 0F3h,00Fh,010h,082h,0C4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xc4]
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 00Fh,057h,0C0h ; xorps	xmm0, xmm0
 db 0F3h,00Fh,05Ah,0C1h ; cvtss2sd	xmm0, xmm1
 db 0F2h,00Fh,059h,082h,040h,006h,000h,000h ; mulsd	xmm0, qword ptr [edx + 0x640]
 db 00Fh,057h,0C9h ; xorps	xmm1, xmm1
 db 0F2h,00Fh,05Ah,0C8h ; cvtsd2ss	xmm1, xmm0
 db 0F3h,00Fh,02Ch,0C1h ; cvttss2si	eax, xmm1
 db 03Dh,0FFh,000h,000h,000h ; cmp	eax, 0xff
 db 072h,00Ah ; jb	0xebf <vxgl_fuse_kernel+0xebf>
 db 0F3h,00Fh,010h,082h,030h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x630]
 db 0EBh,028h ; jmp	0xee7 <vxgl_fuse_kernel+0xee7>
 db 00Fh,057h,0D2h ; xorps	xmm2, xmm2
 db 0F3h,00Fh,02Ah,0D0h ; cvtsi2ss	xmm2, eax
 db 08Bh,08Ah,0C8h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xc8]
 db 0F3h,00Fh,010h,01Ch,081h ; movss	xmm3, dword ptr [ecx + 4*eax]
 db 0F3h,00Fh,010h,044h,081h,004h ; movss	xmm0, dword ptr [ecx + 4*eax + 0x4]
 db 0F3h,00Fh,05Ch,0C3h ; subss	xmm0, xmm3
 db 0F3h,00Fh,05Ch,0CAh ; subss	xmm1, xmm2
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,058h,0C3h ; addss	xmm0, xmm3
 db 00Fh,028h,0CFh ; movaps	xmm1, xmm7
 db 066h,00Fh,07Eh,0C1h ; movd	ecx, xmm0
 db 0BEh,000h,000h,000h,0FFh ; mov	esi, 0xff000000
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 0F3h,00Fh,058h,04Ch,024h,030h ; addss	xmm1, dword ptr [esp + 0x30]
 db 066h,00Fh,07Eh,0C8h ; movd	eax, xmm1
 db 0C1h,0E0h,018h ; shl	eax, 0x18
 db 081h,0F9h,000h,000h,07Fh,03Fh ; cmp	ecx, 0x3f7f0000
 db 00Fh,04Dh,0C6h ; cmovge	eax, esi
 db 085h,0C9h ; test	ecx, ecx
 db 0B9h,000h,000h,000h,000h ; mov	ecx, 0x0
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 00Fh,048h,0C1h ; cmovs	eax, ecx
 db 089h,046h,014h ; mov	dword ptr [esi + 0x14], eax
 db 085h,0DBh ; test	ebx, ebx
 db 00Fh,084h,0D4h,0F5h,0FFh,0FFh ; je	0x4fa <vxgl_fuse_kernel+0x4fa>
 db 089h,0F8h ; mov	eax, edi
 db 08Bh,04Ah,020h ; mov	ecx, dword ptr [edx + 0x20]
 db 00Fh,0AFh,044h,024h,044h ; imul	eax, dword ptr [esp + 0x44]
 db 083h,0BCh,024h,09Ch,000h,000h,000h,002h ; cmp	dword ptr [esp + 0x9c], 0x2
 db 072h,01Dh ; jb	0xf57 <vxgl_fuse_kernel+0xf57>
 db 08Bh,074h,024h,020h ; mov	esi, dword ptr [esp + 0x20]
 db 0F2h,00Fh,010h,004h,006h ; movsd	xmm0, qword ptr [esi + eax]
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 0F2h,00Fh,011h,004h,00Eh ; movsd	qword ptr [esi + ecx], xmm0
 db 083h,0FBh,001h ; cmp	ebx, 0x1
 db 00Fh,084h,0A5h,0F5h,0FFh,0FFh ; je	0x4fa <vxgl_fuse_kernel+0x4fa>
 db 0EBh,01Fh ; jmp	0xf76 <vxgl_fuse_kernel+0xf76>
 db 08Bh,074h,024h,020h ; mov	esi, dword ptr [esp + 0x20]
 db 08Bh,004h,006h ; mov	eax, dword ptr [esi + eax]
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 089h,004h,00Eh ; mov	dword ptr [esi + ecx], eax
 db 0C7h,044h,00Eh,004h,000h,000h,000h,000h ; mov	dword ptr [esi + ecx + 0x4], 0x0
 db 083h,0FBh,001h ; cmp	ebx, 0x1
 db 00Fh,084h,084h,0F5h,0FFh,0FFh ; je	0x4fa <vxgl_fuse_kernel+0x4fa>
 db 089h,0F8h ; mov	eax, edi
 db 08Bh,04Ah,024h ; mov	ecx, dword ptr [edx + 0x24]
 db 00Fh,0AFh,044h,024h,05Ch ; imul	eax, dword ptr [esp + 0x5c]
 db 083h,0BCh,024h,098h,000h,000h,000h,002h ; cmp	dword ptr [esp + 0x98], 0x2
 db 00Fh,082h,056h,0F5h,0FFh,0FFh ; jb	0x4e4 <vxgl_fuse_kernel+0x4e4>
 db 08Bh,074h,024h,040h ; mov	esi, dword ptr [esp + 0x40]
 db 0F2h,00Fh,010h,004h,006h ; movsd	xmm0, qword ptr [esi + eax]
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 0F2h,00Fh,011h,004h,00Eh ; movsd	qword ptr [esi + ecx], xmm0
 db 0E9h,055h,0F5h,0FFh,0FFh ; jmp	0x4fa <vxgl_fuse_kernel+0x4fa>
 db 0F3h,00Fh,010h,04Ch,001h,008h ; movss	xmm1, dword ptr [ecx + eax + 0x8]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,059h,08Ah,0B8h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb8]
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,058h,082h,0BCh,000h,000h,000h ; addss	xmm0, dword ptr [edx + 0xbc]
 db 0EBh,027h ; jmp	0xfeb <vxgl_fuse_kernel+0xfeb>
 db 0F3h,00Fh,010h,04Ch,001h,008h ; movss	xmm1, dword ptr [ecx + eax + 0x8]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,010h,054h,001h,00Ch ; movss	xmm2, dword ptr [ecx + eax + 0xc]
 db 0F3h,00Fh,059h,08Ah,0B8h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb8]
 db 0F3h,00Fh,059h,092h,0BCh,000h,000h,000h ; mulss	xmm2, dword ptr [edx + 0xbc]
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,058h,0C2h ; addss	xmm0, xmm2
 db 0F3h,00Fh,010h,08Ah,03Ch,006h,000h,000h ; movss	xmm1, dword ptr [edx + 0x63c]
 db 08Bh,082h,09Ch,000h,000h,000h ; mov	eax, dword ptr [edx + 0x9c]
 db 083h,0F8h,002h ; cmp	eax, 0x2
 db 00Fh,054h,0C8h ; andps	xmm1, xmm0
 db 074h,034h ; je	0x1035 <vxgl_fuse_kernel+0x1035>
 db 083h,0F8h,001h ; cmp	eax, 0x1
 db 075h,039h ; jne	0x103f <vxgl_fuse_kernel+0x103f>
 db 0F3h,00Fh,010h,092h,0C0h,000h,000h,000h ; movss	xmm2, dword ptr [edx + 0xc0]
 db 0F3h,00Fh,010h,082h,034h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x634]
 db 0F3h,00Fh,05Ch,0D1h ; subss	xmm2, xmm1
 db 0F3h,00Fh,059h,092h,0C4h,000h,000h,000h ; mulss	xmm2, dword ptr [edx + 0xc4]
 db 00Fh,02Eh,0C2h ; ucomiss	xmm0, xmm2
 db 077h,07Bh ; ja	0x10a2 <vxgl_fuse_kernel+0x10a2>
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,000h ; movss	xmm0, dword ptr [eax]
 db 0F3h,00Fh,05Dh,0C2h ; minss	xmm0, xmm2
 db 0EBh,06Dh ; jmp	0x10a2 <vxgl_fuse_kernel+0x10a2>
 db 0F3h,00Fh,010h,082h,0C4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xc4]
 db 0EBh,00Ch ; jmp	0x104b <vxgl_fuse_kernel+0x104b>
 db 0F3h,00Fh,010h,082h,0C4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xc4]
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 00Fh,057h,0C0h ; xorps	xmm0, xmm0
 db 0F3h,00Fh,05Ah,0C1h ; cvtss2sd	xmm0, xmm1
 db 0F2h,00Fh,059h,082h,040h,006h,000h,000h ; mulsd	xmm0, qword ptr [edx + 0x640]
 db 00Fh,057h,0C9h ; xorps	xmm1, xmm1
 db 0F2h,00Fh,05Ah,0C8h ; cvtsd2ss	xmm1, xmm0
 db 0F3h,00Fh,02Ch,0C1h ; cvttss2si	eax, xmm1
 db 03Dh,0FFh,000h,000h,000h ; cmp	eax, 0xff
 db 072h,00Ah ; jb	0x107a <vxgl_fuse_kernel+0x107a>
 db 0F3h,00Fh,010h,082h,030h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x630]
 db 0EBh,028h ; jmp	0x10a2 <vxgl_fuse_kernel+0x10a2>
 db 00Fh,057h,0D2h ; xorps	xmm2, xmm2
 db 0F3h,00Fh,02Ah,0D0h ; cvtsi2ss	xmm2, eax
 db 08Bh,08Ah,0C8h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xc8]
 db 0F3h,00Fh,010h,01Ch,081h ; movss	xmm3, dword ptr [ecx + 4*eax]
 db 0F3h,00Fh,010h,044h,081h,004h ; movss	xmm0, dword ptr [ecx + 4*eax + 0x4]
 db 0F3h,00Fh,05Ch,0C3h ; subss	xmm0, xmm3
 db 0F3h,00Fh,05Ch,0CAh ; subss	xmm1, xmm2
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,058h,0C3h ; addss	xmm0, xmm3
 db 00Fh,028h,0CFh ; movaps	xmm1, xmm7
 db 066h,00Fh,07Eh,0C1h ; movd	ecx, xmm0
 db 0BEh,0FFh,000h,000h,000h ; mov	esi, 0xff
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 0F3h,00Fh,058h,04Ch,024h,030h ; addss	xmm1, dword ptr [esp + 0x30]
 db 081h,0F9h,000h,000h,07Fh,03Fh ; cmp	ecx, 0x3f7f0000
 db 066h,00Fh,07Eh,0C8h ; movd	eax, xmm1
 db 00Fh,04Dh,0C6h ; cmovge	eax, esi
 db 085h,0C9h ; test	ecx, ecx
 db 0B9h,000h,000h,000h,000h ; mov	ecx, 0x0
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 00Fh,048h,0C1h ; cmovs	eax, ecx
 db 088h,046h,017h ; mov	byte ptr [esi + 0x17], al
 db 085h,0DBh ; test	ebx, ebx
 db 00Fh,085h,048h,0FEh,0FFh,0FFh ; jne	0xf26 <vxgl_fuse_kernel+0xf26>
 db 0E9h,017h,0F4h,0FFh,0FFh ; jmp	0x4fa <vxgl_fuse_kernel+0x4fa>
 db 08Bh,074h,024h,040h ; mov	esi, dword ptr [esp + 0x40]
 db 08Bh,07Ch,024h,00Ch ; mov	edi, dword ptr [esp + 0xc]
 db 08Bh,004h,006h ; mov	eax, dword ptr [esi + eax]
 db 089h,004h,00Fh ; mov	dword ptr [edi + ecx], eax
 db 0C7h,044h,00Fh,004h,000h,000h,000h,000h ; mov	dword ptr [edi + ecx + 0x4], 0x0
 db 08Bh,04Ch,024h,010h ; mov	ecx, dword ptr [esp + 0x10]
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 041h ; inc	ecx
 db 003h,074h,024h,064h ; add	esi, dword ptr [esp + 0x64]
 db 03Bh,04Ch,024h,03Ch ; cmp	ecx, dword ptr [esp + 0x3c]
 db 00Fh,084h,09Ah,086h,000h,000h ; je	0x97aa <vxgl_fuse_kernel+0x97aa>
 db 08Bh,042h,074h ; mov	eax, dword ptr [edx + 0x74]
 db 089h,04Ch,024h,010h ; mov	dword ptr [esp + 0x10], ecx
 db 089h,074h,024h,00Ch ; mov	dword ptr [esp + 0xc], esi
 db 00Fh,0AFh,0C1h ; imul	eax, ecx
 db 08Bh,08Ah,0F0h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xf0]
 db 003h,042h,070h ; add	eax, dword ptr [edx + 0x70]
 db 0F6h,0C1h,009h ; test	cl, 0x9
 db 074h,061h ; je	0x118d <vxgl_fuse_kernel+0x118d>
 db 0F6h,0C1h,008h ; test	cl, 0x8
 db 089h,0C3h ; mov	ebx, eax
 db 089h,0C6h ; mov	esi, eax
 db 089h,0D7h ; mov	edi, edx
 db 00Fh,044h,09Ch,024h,0B0h,001h,000h,000h ; cmove	ebx, dword ptr [esp + 0x1b0]
 db 0F6h,0C1h,001h ; test	cl, 0x1
 db 00Fh,044h,0B4h,024h,058h,001h,000h,000h ; cmove	esi, dword ptr [esp + 0x158]
 db 0F3h,00Fh,010h,016h ; movss	xmm2, dword ptr [esi]
 db 0F3h,00Fh,010h,046h,004h ; movss	xmm0, dword ptr [esi + 0x4]
 db 0F3h,00Fh,010h,04Eh,008h ; movss	xmm1, dword ptr [esi + 0x8]
 db 0F3h,00Fh,059h,097h,02Ch,001h,000h,000h ; mulss	xmm2, dword ptr [edi + 0x12c]
 db 0F3h,00Fh,059h,087h,030h,001h,000h,000h ; mulss	xmm0, dword ptr [edi + 0x130]
 db 0F3h,00Fh,059h,08Fh,034h,001h,000h,000h ; mulss	xmm1, dword ptr [edi + 0x134]
 db 0F3h,00Fh,058h,013h ; addss	xmm2, dword ptr [ebx]
 db 0F3h,00Fh,058h,043h,004h ; addss	xmm0, dword ptr [ebx + 0x4]
 db 0F3h,00Fh,058h,04Bh,008h ; addss	xmm1, dword ptr [ebx + 0x8]
 db 0F3h,00Fh,011h,094h,024h,0A0h,000h,000h,000h ; movss	dword ptr [esp + 0xa0], xmm2
 db 0F3h,00Fh,011h,044h,024h,024h ; movss	dword ptr [esp + 0x24], xmm0
 db 0EBh,027h ; jmp	0x11b4 <vxgl_fuse_kernel+0x11b4>
 db 0F3h,00Fh,010h,082h,0F4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xf4]
 db 0F3h,00Fh,010h,092h,0F8h,000h,000h,000h ; movss	xmm2, dword ptr [edx + 0xf8]
 db 0F3h,00Fh,010h,08Ah,0FCh,000h,000h,000h ; movss	xmm1, dword ptr [edx + 0xfc]
 db 0F3h,00Fh,011h,084h,024h,0A0h,000h,000h,000h ; movss	dword ptr [esp + 0xa0], xmm0
 db 0F3h,00Fh,011h,054h,024h,024h ; movss	dword ptr [esp + 0x24], xmm2
 db 0F3h,00Fh,011h,04Ch,024h,02Ch ; movss	dword ptr [esp + 0x2c], xmm1
 db 0F6h,0C1h,002h ; test	cl, 0x2
 db 089h,04Ch,024h,014h ; mov	dword ptr [esp + 0x14], ecx
 db 075h,00Dh ; jne	0x11d0 <vxgl_fuse_kernel+0x11d0>
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,010h,082h,000h,001h,000h,000h ; movss	xmm0, dword ptr [edx + 0x100]
 db 0EBh,015h ; jmp	0x11e5 <vxgl_fuse_kernel+0x11e5>
 db 08Bh,04Dh,008h ; mov	ecx, dword ptr [ebp + 0x8]
 db 08Dh,050h,00Ch ; lea	edx, [eax + 0xc]
 db 083h,079h,078h,004h ; cmp	dword ptr [ecx + 0x78], 0x4
 db 00Fh,045h,054h,024h,01Ch ; cmovne	edx, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,002h ; movss	xmm0, dword ptr [edx]
 db 089h,0CAh ; mov	edx, ecx
 db 0F3h,00Fh,011h,084h,024h,070h,001h,000h,000h ; movss	dword ptr [esp + 0x170], xmm0
 db 08Bh,08Ah,0E0h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xe0]
 db 089h,04Ch,024h,018h ; mov	dword ptr [esp + 0x18], ecx
 db 085h,0C9h ; test	ecx, ecx
 db 08Bh,04Ch,024h,014h ; mov	ecx, dword ptr [esp + 0x14]
 db 00Fh,084h,01Dh,001h,000h,000h ; je	0x1321 <vxgl_fuse_kernel+0x1321>
 db 031h,0D2h ; xor	edx, edx
 db 08Dh,0B4h,024h,044h,002h,000h,000h ; lea	esi, [esp + 0x244]
 db 08Bh,09Ch,024h,054h,001h,000h,000h ; mov	ebx, dword ptr [esp + 0x154]
 db 0EBh,02Fh ; jmp	0x1245 <vxgl_fuse_kernel+0x1245>
 db 069h,0FAh,098h,000h,000h,000h ; imul	edi, edx, 0x98
 db 08Bh,04Dh,008h ; mov	ecx, dword ptr [ebp + 0x8]
 db 08Dh,0BCh,039h,0A0h,001h,000h,000h ; lea	edi, [ecx + edi + 0x1a0]
 db 08Bh,04Ch,024h,014h ; mov	ecx, dword ptr [esp + 0x14]
 db 089h,0BCh,094h,0CCh,001h,000h,000h ; mov	dword ptr [esp + 4*edx + 0x1cc], edi
 db 042h ; inc	edx
 db 081h,0C3h,098h,000h,000h,000h ; add	ebx, 0x98
 db 083h,0C6h,024h ; add	esi, 0x24
 db 039h,054h,024h,018h ; cmp	dword ptr [esp + 0x18], edx
 db 00Fh,084h,0DCh,000h,000h,000h ; je	0x1321 <vxgl_fuse_kernel+0x1321>
 db 0F6h,0C1h,001h ; test	cl, 0x1
 db 075h,016h ; jne	0x1260 <vxgl_fuse_kernel+0x1260>
 db 069h,0FAh,098h,000h,000h,000h ; imul	edi, edx, 0x98
 db 08Bh,04Dh,008h ; mov	ecx, dword ptr [ebp + 0x8]
 db 08Dh,0BCh,039h,088h,001h,000h,000h ; lea	edi, [ecx + edi + 0x188]
 db 08Bh,04Ch,024h,014h ; mov	ecx, dword ptr [esp + 0x14]
 db 0EBh,02Fh ; jmp	0x128f <vxgl_fuse_kernel+0x128f>
 db 0F3h,00Fh,010h,043h,0E0h ; movss	xmm0, dword ptr [ebx - 0x20]
 db 08Dh,07Eh,0E8h ; lea	edi, [esi - 0x18]
 db 0F3h,00Fh,059h,000h ; mulss	xmm0, dword ptr [eax]
 db 0F3h,00Fh,011h,046h,0E8h ; movss	dword ptr [esi - 0x18], xmm0
 db 0F3h,00Fh,010h,043h,0E4h ; movss	xmm0, dword ptr [ebx - 0x1c]
 db 0F3h,00Fh,059h,040h,004h ; mulss	xmm0, dword ptr [eax + 0x4]
 db 0F3h,00Fh,011h,046h,0ECh ; movss	dword ptr [esi - 0x14], xmm0
 db 0F3h,00Fh,010h,043h,0E8h ; movss	xmm0, dword ptr [ebx - 0x18]
 db 0F3h,00Fh,059h,040h,008h ; mulss	xmm0, dword ptr [eax + 0x8]
 db 0F3h,00Fh,011h,046h,0F0h ; movss	dword ptr [esi - 0x10], xmm0
 db 0F6h,0C1h,002h ; test	cl, 0x2
 db 089h,0BCh,094h,00Ch,002h,000h,000h ; mov	dword ptr [esp + 4*edx + 0x20c], edi
 db 075h,016h ; jne	0x12b1 <vxgl_fuse_kernel+0x12b1>
 db 069h,0FAh,098h,000h,000h,000h ; imul	edi, edx, 0x98
 db 08Bh,04Dh,008h ; mov	ecx, dword ptr [ebp + 0x8]
 db 08Dh,0BCh,039h,094h,001h,000h,000h ; lea	edi, [ecx + edi + 0x194]
 db 08Bh,04Ch,024h,014h ; mov	ecx, dword ptr [esp + 0x14]
 db 0EBh,02Fh ; jmp	0x12e0 <vxgl_fuse_kernel+0x12e0>
 db 0F3h,00Fh,010h,043h,0ECh ; movss	xmm0, dword ptr [ebx - 0x14]
 db 08Dh,07Eh,0F4h ; lea	edi, [esi - 0xc]
 db 0F3h,00Fh,059h,000h ; mulss	xmm0, dword ptr [eax]
 db 0F3h,00Fh,011h,046h,0F4h ; movss	dword ptr [esi - 0xc], xmm0
 db 0F3h,00Fh,010h,043h,0F0h ; movss	xmm0, dword ptr [ebx - 0x10]
 db 0F3h,00Fh,059h,040h,004h ; mulss	xmm0, dword ptr [eax + 0x4]
 db 0F3h,00Fh,011h,046h,0F8h ; movss	dword ptr [esi - 0x8], xmm0
 db 0F3h,00Fh,010h,043h,0F4h ; movss	xmm0, dword ptr [ebx - 0xc]
 db 0F3h,00Fh,059h,040h,008h ; mulss	xmm0, dword ptr [eax + 0x8]
 db 0F3h,00Fh,011h,046h,0FCh ; movss	dword ptr [esi - 0x4], xmm0
 db 0F6h,0C1h,004h ; test	cl, 0x4
 db 089h,0BCh,094h,0ECh,001h,000h,000h ; mov	dword ptr [esp + 4*edx + 0x1ec], edi
 db 00Fh,084h,026h,0FFh,0FFh,0FFh ; je	0x1216 <vxgl_fuse_kernel+0x1216>
 db 0F3h,00Fh,010h,043h,0F8h ; movss	xmm0, dword ptr [ebx - 0x8]
 db 089h,0F7h ; mov	edi, esi
 db 0F3h,00Fh,059h,000h ; mulss	xmm0, dword ptr [eax]
 db 0F3h,00Fh,011h,006h ; movss	dword ptr [esi], xmm0
 db 0F3h,00Fh,010h,043h,0FCh ; movss	xmm0, dword ptr [ebx - 0x4]
 db 0F3h,00Fh,059h,040h,004h ; mulss	xmm0, dword ptr [eax + 0x4]
 db 0F3h,00Fh,011h,046h,004h ; movss	dword ptr [esi + 0x4], xmm0
 db 0F3h,00Fh,010h,003h ; movss	xmm0, dword ptr [ebx]
 db 0F3h,00Fh,059h,040h,008h ; mulss	xmm0, dword ptr [eax + 0x8]
 db 0F3h,00Fh,011h,046h,008h ; movss	dword ptr [esi + 0x8], xmm0
 db 0E9h,009h,0FFh,0FFh,0FFh ; jmp	0x122a <vxgl_fuse_kernel+0x122a>
 db 08Bh,07Dh,008h ; mov	edi, dword ptr [ebp + 0x8]
 db 08Bh,05Ch,024h,010h ; mov	ebx, dword ptr [esp + 0x10]
 db 08Bh,08Fh,0D8h,000h,000h,000h ; mov	ecx, dword ptr [edi + 0xd8]
 db 08Bh,097h,0D4h,000h,000h,000h ; mov	edx, dword ptr [edi + 0xd4]
 db 0F3h,00Fh,010h,0BFh,034h,006h,000h,000h ; movss	xmm7, dword ptr [edi + 0x634]
 db 00Fh,0AFh,0CBh ; imul	ecx, ebx
 db 083h,0BFh,0DCh,000h,000h,000h,003h ; cmp	dword ptr [edi + 0xdc], 0x3
 db 08Dh,044h,00Ah,008h ; lea	eax, [edx + ecx + 0x8]
 db 00Fh,042h,084h,024h,02Ch,001h,000h,000h ; cmovb	eax, dword ptr [esp + 0x12c]
 db 083h,07Ch,024h,018h,000h ; cmp	dword ptr [esp + 0x18], 0x0
 db 00Fh,084h,0EBh,006h,000h,000h ; je	0x1a48 <vxgl_fuse_kernel+0x1a48>
 db 0F3h,00Fh,010h,004h,00Ah ; movss	xmm0, dword ptr [edx + ecx]
 db 0F3h,00Fh,010h,04Ch,00Ah,004h ; movss	xmm1, dword ptr [edx + ecx + 0x4]
 db 0F3h,00Fh,010h,018h ; movss	xmm3, dword ptr [eax]
 db 08Bh,087h,0D0h,000h,000h,000h ; mov	eax, dword ptr [edi + 0xd0]
 db 08Bh,08Fh,0CCh,000h,000h,000h ; mov	ecx, dword ptr [edi + 0xcc]
 db 089h,0FAh ; mov	edx, edi
 db 08Bh,0B4h,024h,050h,001h,000h,000h ; mov	esi, dword ptr [esp + 0x150]
 db 0BFh,0FFh,000h,000h,000h ; mov	edi, 0xff
 db 0F3h,00Fh,011h,0BCh,024h,040h,001h,000h,000h ; movss	dword ptr [esp + 0x140], xmm7
 db 0F3h,00Fh,011h,0BCh,024h,094h,000h,000h,000h ; movss	dword ptr [esp + 0x94], xmm7
 db 0F3h,00Fh,011h,07Ch,024h,068h ; movss	dword ptr [esp + 0x68], xmm7
 db 0F3h,00Fh,011h,07Ch,024h,06Ch ; movss	dword ptr [esp + 0x6c], xmm7
 db 0F3h,00Fh,011h,044h,024h,014h ; movss	dword ptr [esp + 0x14], xmm0
 db 0F3h,00Fh,011h,04Ch,024h,034h ; movss	dword ptr [esp + 0x34], xmm1
 db 0F3h,00Fh,059h,0C0h ; mulss	xmm0, xmm0
 db 0F3h,00Fh,059h,0C9h ; mulss	xmm1, xmm1
 db 0F3h,00Fh,011h,05Ch,024h,04Ch ; movss	dword ptr [esp + 0x4c], xmm3
 db 0F3h,00Fh,059h,0DBh ; mulss	xmm3, xmm3
 db 00Fh,0AFh,0C3h ; imul	eax, ebx
 db 0BBh,000h,0FFh,000h,000h ; mov	ebx, 0xff00
 db 089h,08Ch,024h,090h,000h,000h,000h ; mov	dword ptr [esp + 0x90], ecx
 db 0F3h,00Fh,058h,0C8h ; addss	xmm1, xmm0
 db 089h,084h,024h,08Ch,000h,000h,000h ; mov	dword ptr [esp + 0x8c], eax
 db 031h,0C0h ; xor	eax, eax
 db 0F3h,00Fh,058h,0D9h ; addss	xmm3, xmm1
 db 0F3h,00Fh,010h,00Dh ; movss	xmm1, dword ptr [0x0]
 dd offset vxk_k+0 ; (the constant at .rodata.cst4+0)
 db 00Fh,057h,0C0h ; xorps	xmm0, xmm0
 db 0F3h,00Fh,051h,0C3h ; sqrtss	xmm0, xmm3
 db 0F3h,00Fh,0C2h,0DFh,004h ; cmpneqss	xmm3, xmm7
 db 00Fh,054h,0C3h ; andps	xmm0, xmm3
 db 00Fh,055h,0D9h ; andnps	xmm3, xmm1
 db 00Fh,056h,0D8h ; orps	xmm3, xmm0
 db 00Fh,029h,09Ch,024h,080h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x180], xmm3
 db 0EBh,062h ; jmp	0x146b <vxgl_fuse_kernel+0x146b>
 db 0F3h,00Fh,010h,003h ; movss	xmm0, dword ptr [ebx]
 db 0F3h,00Fh,010h,094h,024h,0A0h,000h,000h,000h ; movss	xmm2, dword ptr [esp + 0xa0]
 db 0F3h,00Fh,059h,0CBh ; mulss	xmm1, xmm3
 db 0BFh,0FFh,000h,000h,000h ; mov	edi, 0xff
 db 0F3h,00Fh,059h,0C3h ; mulss	xmm0, xmm3
 db 0F3h,00Fh,059h,05Bh,008h ; mulss	xmm3, dword ptr [ebx + 0x8]
 db 0BBh,000h,0FFh,000h,000h ; mov	ebx, 0xff00
 db 0F3h,00Fh,058h,0D0h ; addss	xmm2, xmm0
 db 0F3h,00Fh,011h,094h,024h,0A0h,000h,000h,000h ; movss	dword ptr [esp + 0xa0], xmm2
 db 0F3h,00Fh,010h,054h,024h,024h ; movss	xmm2, dword ptr [esp + 0x24]
 db 0F3h,00Fh,058h,0D1h ; addss	xmm2, xmm1
 db 0F3h,00Fh,010h,04Ch,024h,02Ch ; movss	xmm1, dword ptr [esp + 0x2c]
 db 0F3h,00Fh,058h,0CBh ; addss	xmm1, xmm3
 db 0F3h,00Fh,011h,054h,024h,024h ; movss	dword ptr [esp + 0x24], xmm2
 db 0F3h,00Fh,011h,04Ch,024h,02Ch ; movss	dword ptr [esp + 0x2c], xmm1
 db 040h ; inc	eax
 db 081h,0C6h,098h,000h,000h,000h ; add	esi, 0x98
 db 039h,044h,024h,018h ; cmp	dword ptr [esp + 0x18], eax
 db 00Fh,084h,0FFh,005h,000h,000h ; je	0x1a6a <vxgl_fuse_kernel+0x1a6a>
 db 08Bh,00Eh ; mov	ecx, dword ptr [esi]
 db 085h,0C9h ; test	ecx, ecx
 db 00Fh,084h,0A1h,000h,000h,000h ; je	0x1516 <vxgl_fuse_kernel+0x1516>
 db 0F3h,00Fh,010h,066h,020h ; movss	xmm4, dword ptr [esi + 0x20]
 db 0F3h,00Fh,010h,06Eh,024h ; movss	xmm5, dword ptr [esi + 0x24]
 db 0F3h,00Fh,010h,076h,028h ; movss	xmm6, dword ptr [esi + 0x28]
 db 08Bh,09Ah,0E8h,000h,000h,000h ; mov	ebx, dword ptr [edx + 0xe8]
 db 0F3h,00Fh,05Ch,064h,024h,014h ; subss	xmm4, dword ptr [esp + 0x14]
 db 0F3h,00Fh,05Ch,06Ch,024h,034h ; subss	xmm5, dword ptr [esp + 0x34]
 db 0F3h,00Fh,05Ch,074h,024h,04Ch ; subss	xmm6, dword ptr [esp + 0x4c]
 db 085h,0DBh ; test	ebx, ebx
 db 00Fh,028h,0C4h ; movaps	xmm0, xmm4
 db 00Fh,028h,0CDh ; movaps	xmm1, xmm5
 db 0F3h,00Fh,059h,0C4h ; mulss	xmm0, xmm4
 db 0F3h,00Fh,059h,0CDh ; mulss	xmm1, xmm5
 db 0F3h,00Fh,058h,0C8h ; addss	xmm1, xmm0
 db 00Fh,028h,0C6h ; movaps	xmm0, xmm6
 db 0F3h,00Fh,059h,0C6h ; mulss	xmm0, xmm6
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 074h,072h ; je	0x152f <vxgl_fuse_kernel+0x152f>
 db 00Fh,02Eh,082h,01Ch,006h,000h,000h ; ucomiss	xmm0, dword ptr [edx + 0x61c]
 db 00Fh,086h,08Dh,000h,000h,000h ; jbe	0x1557 <vxgl_fuse_kernel+0x1557>
 db 00Fh,02Eh,082h,020h,006h,000h,000h ; ucomiss	xmm0, dword ptr [edx + 0x620]
 db 00Fh,086h,089h,000h,000h,000h ; jbe	0x1560 <vxgl_fuse_kernel+0x1560>
 db 0F3h,00Fh,010h,08Ah,024h,006h,000h,000h ; movss	xmm1, dword ptr [edx + 0x624]
 db 00Fh,02Eh,0C8h ; ucomiss	xmm1, xmm0
 db 076h,07Ch ; jbe	0x1560 <vxgl_fuse_kernel+0x1560>
 db 00Fh,028h,0D8h ; movaps	xmm3, xmm0
 db 00Fh,028h,0D4h ; movaps	xmm2, xmm4
 db 0F3h,00Fh,010h,08Ah,00Ch,006h,000h,000h ; movss	xmm1, dword ptr [edx + 0x60c]
 db 0F3h,00Fh,052h,0D8h ; rsqrtss	xmm3, xmm0
 db 00Fh,028h,0E3h ; movaps	xmm4, xmm3
 db 0F3h,00Fh,059h,0E3h ; mulss	xmm4, xmm3
 db 0F3h,00Fh,059h,0E0h ; mulss	xmm4, xmm0
 db 0F3h,00Fh,05Ch,0CCh ; subss	xmm1, xmm4
 db 00Fh,028h,0E2h ; movaps	xmm4, xmm2
 db 0F3h,00Fh,059h,0CBh ; mulss	xmm1, xmm3
 db 0F3h,00Fh,059h,08Ah,008h,006h,000h,000h ; mulss	xmm1, dword ptr [edx + 0x608]
 db 0EBh,062h ; jmp	0x1578 <vxgl_fuse_kernel+0x1578>
 db 0F3h,00Fh,010h,066h,008h ; movss	xmm4, dword ptr [esi + 0x8]
 db 0F3h,00Fh,010h,06Eh,00Ch ; movss	xmm5, dword ptr [esi + 0xc]
 db 0F3h,00Fh,010h,076h,010h ; movss	xmm6, dword ptr [esi + 0x10]
 db 0F3h,00Fh,010h,05Eh,03Ch ; movss	xmm3, dword ptr [esi + 0x3c]
 db 0E9h,0CCh,001h,000h,000h ; jmp	0x16fb <vxgl_fuse_kernel+0x16fb>
 db 0F3h,00Fh,051h,0C0h ; sqrtss	xmm0, xmm0
 db 00Fh,057h,0C9h ; xorps	xmm1, xmm1
 db 0F3h,00Fh,05Ah,0C8h ; cvtss2sd	xmm1, xmm0
 db 066h,00Fh,02Eh,08Ah,050h,006h,000h,000h ; ucomisd	xmm1, qword ptr [edx + 0x650]
 db 076h,044h ; jbe	0x1588 <vxgl_fuse_kernel+0x1588>
 db 08Bh,07Ch,024h,01Ch ; mov	edi, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,00Fh ; movss	xmm1, dword ptr [edi]
 db 0BFh,0FFh,000h,000h,000h ; mov	edi, 0xff
 db 0F3h,00Fh,05Eh,0C8h ; divss	xmm1, xmm0
 db 0EBh,025h ; jmp	0x157c <vxgl_fuse_kernel+0x157c>
 db 00Fh,028h,0D4h ; movaps	xmm2, xmm4
 db 0F3h,00Fh,051h,0C0h ; sqrtss	xmm0, xmm0
 db 0EBh,02Bh ; jmp	0x158b <vxgl_fuse_kernel+0x158b>
 db 00Fh,057h,0DBh ; xorps	xmm3, xmm3
 db 0F3h,00Fh,051h,0D8h ; sqrtss	xmm3, xmm0
 db 08Bh,07Ch,024h,01Ch ; mov	edi, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,00Fh ; movss	xmm1, dword ptr [edi]
 db 0BFh,0FFh,000h,000h,000h ; mov	edi, 0xff
 db 0F3h,00Fh,05Eh,0CBh ; divss	xmm1, xmm3
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,059h,0E1h ; mulss	xmm4, xmm1
 db 0F3h,00Fh,059h,0E9h ; mulss	xmm5, xmm1
 db 0F3h,00Fh,059h,0F1h ; mulss	xmm6, xmm1
 db 00Fh,028h,0D4h ; movaps	xmm2, xmm4
 db 0F3h,00Fh,010h,05Eh,044h ; movss	xmm3, dword ptr [esi + 0x44]
 db 0F3h,00Fh,010h,04Eh,040h ; movss	xmm1, dword ptr [esi + 0x40]
 db 0F3h,00Fh,010h,066h,048h ; movss	xmm4, dword ptr [esi + 0x48]
 db 00Fh,02Eh,0DFh ; ucomiss	xmm3, xmm7
 db 075h,03Eh ; jne	0x15dd <vxgl_fuse_kernel+0x15dd>
 db 07Ah,03Ch ; jp	0x15dd <vxgl_fuse_kernel+0x15dd>
 db 00Fh,02Eh,0E7h ; ucomiss	xmm4, xmm7
 db 075h,037h ; jne	0x15dd <vxgl_fuse_kernel+0x15dd>
 db 07Ah,035h ; jp	0x15dd <vxgl_fuse_kernel+0x15dd>
 db 08Bh,07Ch,024h,01Ch ; mov	edi, dword ptr [esp + 0x1c]
 db 00Fh,028h,0C1h ; movaps	xmm0, xmm1
 db 0F3h,00Fh,010h,03Dh ; movss	xmm7, dword ptr [0x0]
 dd offset vxk_k+0 ; (the constant at .rodata.cst4+0)
 db 0F3h,00Fh,010h,01Fh ; movss	xmm3, dword ptr [edi]
 db 0BFh,0FFh,000h,000h,000h ; mov	edi, 0xff
 db 0F3h,00Fh,0C2h,0C3h,000h ; cmpeqss	xmm0, xmm3
 db 00Fh,028h,0E0h ; movaps	xmm4, xmm0
 db 00Fh,055h,0C1h ; andnps	xmm0, xmm1
 db 00Fh,054h,0E7h ; andps	xmm4, xmm7
 db 0F3h,00Fh,010h,07Ch,024h,06Ch ; movss	xmm7, dword ptr [esp + 0x6c]
 db 00Fh,056h,0C4h ; orps	xmm0, xmm4
 db 0F3h,00Fh,05Eh,0D8h ; divss	xmm3, xmm0
 db 0EBh,06Ah ; jmp	0x1647 <vxgl_fuse_kernel+0x1647>
 db 0F3h,00Fh,059h,0E0h ; mulss	xmm4, xmm0
 db 085h,0DBh ; test	ebx, ebx
 db 0F3h,00Fh,058h,0DCh ; addss	xmm3, xmm4
 db 0F3h,00Fh,059h,0D8h ; mulss	xmm3, xmm0
 db 0F3h,00Fh,058h,0CBh ; addss	xmm1, xmm3
 db 074h,045h ; je	0x1636 <vxgl_fuse_kernel+0x1636>
 db 00Fh,02Eh,08Ah,020h,006h,000h,000h ; ucomiss	xmm1, dword ptr [edx + 0x620]
 db 076h,00Dh ; jbe	0x1607 <vxgl_fuse_kernel+0x1607>
 db 0F3h,00Fh,010h,082h,024h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x624]
 db 00Fh,02Eh,0C1h ; ucomiss	xmm0, xmm1
 db 077h,016h ; ja	0x161d <vxgl_fuse_kernel+0x161d>
 db 0F3h,00Fh,010h,082h,028h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x628]
 db 00Fh,02Eh,0C1h ; ucomiss	xmm0, xmm1
 db 076h,022h ; jbe	0x1636 <vxgl_fuse_kernel+0x1636>
 db 00Fh,02Eh,08Ah,02Ch,006h,000h,000h ; ucomiss	xmm1, dword ptr [edx + 0x62c]
 db 076h,019h ; jbe	0x1636 <vxgl_fuse_kernel+0x1636>
 db 00Fh,028h,0D9h ; movaps	xmm3, xmm1
 db 0F3h,00Fh,053h,0D9h ; rcpss	xmm3, xmm1
 db 0F3h,00Fh,059h,0CBh ; mulss	xmm1, xmm3
 db 0F3h,00Fh,059h,0CBh ; mulss	xmm1, xmm3
 db 0F3h,00Fh,058h,0DBh ; addss	xmm3, xmm3
 db 0F3h,00Fh,05Ch,0D9h ; subss	xmm3, xmm1
 db 0EBh,011h ; jmp	0x1647 <vxgl_fuse_kernel+0x1647>
 db 08Bh,07Ch,024h,01Ch ; mov	edi, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,01Fh ; movss	xmm3, dword ptr [edi]
 db 0BFh,0FFh,000h,000h,000h ; mov	edi, 0xff
 db 0F3h,00Fh,05Eh,0D9h ; divss	xmm3, xmm1
 db 0BBh,000h,0FFh,000h,000h ; mov	ebx, 0xff00
 db 00Fh,028h,0E2h ; movaps	xmm4, xmm2
 db 083h,07Eh,004h,000h ; cmp	dword ptr [esi + 0x4], 0x0
 db 00Fh,084h,0A2h,000h,000h,000h ; je	0x16fb <vxgl_fuse_kernel+0x16fb>
 db 0F3h,00Fh,010h,046h,02Ch ; movss	xmm0, dword ptr [esi + 0x2c]
 db 0F3h,00Fh,010h,04Eh,030h ; movss	xmm1, dword ptr [esi + 0x30]
 db 0F3h,00Fh,059h,0C4h ; mulss	xmm0, xmm4
 db 0F3h,00Fh,059h,0CDh ; mulss	xmm1, xmm5
 db 0F3h,00Fh,010h,066h,034h ; movss	xmm4, dword ptr [esi + 0x34]
 db 0F3h,00Fh,059h,0E6h ; mulss	xmm4, xmm6
 db 0F3h,00Fh,058h,0C8h ; addss	xmm1, xmm0
 db 0F3h,00Fh,010h,082h,038h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x638]
 db 0F3h,00Fh,058h,0E1h ; addss	xmm4, xmm1
 db 00Fh,057h,0C4h ; xorps	xmm0, xmm4
 db 00Fh,02Eh,046h,038h ; ucomiss	xmm0, dword ptr [esi + 0x38]
 db 00Fh,082h,0C9h,0FDh,0FFh,0FFh ; jb	0x145a <vxgl_fuse_kernel+0x145a>
 db 0F3h,00Fh,059h,082h,014h,006h,000h,000h ; mulss	xmm0, dword ptr [edx + 0x614]
 db 0BAh,0FFh,001h,000h,000h ; mov	edx, 0x1ff
 db 0F3h,00Fh,05Ah,0C0h ; cvtss2sd	xmm0, xmm0
 db 0F2h,00Fh,02Ch,0D8h ; cvttsd2si	ebx, xmm0
 db 081h,0FBh,0FFh,001h,000h,000h ; cmp	ebx, 0x1ff
 db 00Fh,04Dh,0DAh ; cmovge	ebx, edx
 db 0BAh,000h,000h,000h,000h ; mov	edx, 0x0
 db 085h,0DBh ; test	ebx, ebx
 db 00Fh,04Eh,0DAh ; cmovle	ebx, edx
 db 08Bh,096h,094h,000h,000h,000h ; mov	edx, dword ptr [esi + 0x94]
 db 00Fh,057h,0C9h ; xorps	xmm1, xmm1
 db 0F2h,00Fh,02Ah,0CBh ; cvtsi2sd	xmm1, ebx
 db 0F3h,00Fh,010h,064h,0DAh,004h ; movss	xmm4, dword ptr [edx + 8*ebx + 0x4]
 db 0F3h,00Fh,05Ah,0E4h ; cvtss2sd	xmm4, xmm4
 db 0F2h,00Fh,05Ch,0C1h ; subsd	xmm0, xmm1
 db 0F3h,00Fh,010h,00Ch,0DAh ; movss	xmm1, dword ptr [edx + 8*ebx]
 db 0BBh,000h,0FFh,000h,000h ; mov	ebx, 0xff00
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,05Ah,0C9h ; cvtss2sd	xmm1, xmm1
 db 0F2h,00Fh,059h,0E0h ; mulsd	xmm4, xmm0
 db 0F2h,00Fh,058h,0E1h ; addsd	xmm4, xmm1
 db 00Fh,057h,0C0h ; xorps	xmm0, xmm0
 db 0F2h,00Fh,05Ah,0C4h ; cvtsd2ss	xmm0, xmm4
 db 00Fh,028h,0E2h ; movaps	xmm4, xmm2
 db 0F3h,00Fh,059h,0D8h ; mulss	xmm3, xmm0
 db 00Fh,057h,0C0h ; xorps	xmm0, xmm0
 db 0F3h,00Fh,05Ah,0C3h ; cvtss2sd	xmm0, xmm3
 db 0F2h,00Fh,010h,08Ah,058h,006h,000h,000h ; movsd	xmm1, qword ptr [edx + 0x658]
 db 066h,00Fh,02Eh,0C8h ; ucomisd	xmm1, xmm0
 db 00Fh,087h,046h,0FDh,0FFh,0FFh ; ja	0x145a <vxgl_fuse_kernel+0x145a>
 db 08Bh,09Ch,024h,08Ch,000h,000h,000h ; mov	ebx, dword ptr [esp + 0x8c]
 db 08Bh,0BCh,024h,090h,000h,000h,000h ; mov	edi, dword ptr [esp + 0x90]
 db 00Fh,028h,0D4h ; movaps	xmm2, xmm4
 db 0F3h,00Fh,010h,004h,01Fh ; movss	xmm0, dword ptr [edi + ebx]
 db 0F3h,00Fh,010h,04Ch,01Fh,004h ; movss	xmm1, dword ptr [edi + ebx + 0x4]
 db 0F3h,00Fh,011h,084h,024h,0D4h,000h,000h,000h ; movss	dword ptr [esp + 0xd4], xmm0
 db 0F3h,00Fh,011h,08Ch,024h,0D8h,000h,000h,000h ; movss	dword ptr [esp + 0xd8], xmm1
 db 0F3h,00Fh,059h,0C4h ; mulss	xmm0, xmm4
 db 0F3h,00Fh,059h,0CDh ; mulss	xmm1, xmm5
 db 0F3h,00Fh,010h,064h,01Fh,008h ; movss	xmm4, dword ptr [edi + ebx + 0x8]
 db 08Bh,09Ch,084h,00Ch,002h,000h,000h ; mov	ebx, dword ptr [esp + 4*eax + 0x20c]
 db 0F3h,00Fh,011h,0A4h,024h,0D0h,000h,000h,000h ; movss	dword ptr [esp + 0xd0], xmm4
 db 0F3h,00Fh,059h,0E6h ; mulss	xmm4, xmm6
 db 0F3h,00Fh,058h,0C8h ; addss	xmm1, xmm0
 db 0F3h,00Fh,058h,0E1h ; addss	xmm4, xmm1
 db 0F3h,00Fh,010h,04Bh,004h ; movss	xmm1, dword ptr [ebx + 0x4]
 db 00Fh,02Eh,0FCh ; ucomiss	xmm7, xmm4
 db 00Fh,087h,08Fh,0FCh,0FFh,0FFh ; ja	0x1409 <vxgl_fuse_kernel+0x1409>
 db 08Bh,094h,084h,0ECh,001h,000h,000h ; mov	edx, dword ptr [esp + 4*eax + 0x1ec]
 db 0BFh,0FFh,000h,000h,000h ; mov	edi, 0xff
 db 0F3h,00Fh,010h,07Ah,004h ; movss	xmm7, dword ptr [edx + 0x4]
 db 0F3h,00Fh,010h,002h ; movss	xmm0, dword ptr [edx]
 db 0F3h,00Fh,059h,0FCh ; mulss	xmm7, xmm4
 db 0F3h,00Fh,059h,0C4h ; mulss	xmm0, xmm4
 db 0F3h,00Fh,059h,062h,008h ; mulss	xmm4, dword ptr [edx + 0x8]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,058h,003h ; addss	xmm0, dword ptr [ebx]
 db 0F3h,00Fh,058h,063h,008h ; addss	xmm4, dword ptr [ebx + 0x8]
 db 083h,0BAh,0ECh,000h,000h,000h,000h ; cmp	dword ptr [edx + 0xec], 0x0
 db 0F3h,00Fh,058h,0CFh ; addss	xmm1, xmm7
 db 0F3h,00Fh,010h,0BCh,024h,0A0h,000h,000h,000h ; movss	xmm7, dword ptr [esp + 0xa0]
 db 0F3h,00Fh,059h,0C3h ; mulss	xmm0, xmm3
 db 0F3h,00Fh,059h,0E3h ; mulss	xmm4, xmm3
 db 0F3h,00Fh,059h,0CBh ; mulss	xmm1, xmm3
 db 0F3h,00Fh,058h,0F8h ; addss	xmm7, xmm0
 db 0F3h,00Fh,010h,044h,024h,024h ; movss	xmm0, dword ptr [esp + 0x24]
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,010h,04Ch,024h,02Ch ; movss	xmm1, dword ptr [esp + 0x2c]
 db 0F3h,00Fh,058h,0CCh ; addss	xmm1, xmm4
 db 0F3h,00Fh,011h,0BCh,024h,0A0h,000h,000h,000h ; movss	dword ptr [esp + 0xa0], xmm7
 db 0F3h,00Fh,011h,044h,024h,024h ; movss	dword ptr [esp + 0x24], xmm0
 db 0F3h,00Fh,011h,04Ch,024h,02Ch ; movss	dword ptr [esp + 0x2c], xmm1
 db 074h,010h ; je	0x1807 <vxgl_fuse_kernel+0x1807>
 db 0BBh,000h,0FFh,000h,000h ; mov	ebx, 0xff00
 db 0F3h,00Fh,010h,07Ch,024h,06Ch ; movss	xmm7, dword ptr [esp + 0x6c]
 db 0E9h,053h,0FCh,0FFh,0FFh ; jmp	0x145a <vxgl_fuse_kernel+0x145a>
 db 083h,0BAh,0E4h,000h,000h,000h,000h ; cmp	dword ptr [edx + 0xe4], 0x0
 db 0BBh,000h,0FFh,000h,000h ; mov	ebx, 0xff00
 db 00Fh,084h,088h,000h,000h,000h ; je	0x18a1 <vxgl_fuse_kernel+0x18a1>
 db 08Bh,04Ch,024h,01Ch ; mov	ecx, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,04Ch,024h,014h ; movss	xmm1, dword ptr [esp + 0x14]
 db 0F3h,00Fh,010h,064h,024h,034h ; movss	xmm4, dword ptr [esp + 0x34]
 db 0F3h,00Fh,010h,07Ch,024h,06Ch ; movss	xmm7, dword ptr [esp + 0x6c]
 db 0F3h,00Fh,010h,001h ; movss	xmm0, dword ptr [ecx]
 db 0F3h,00Fh,011h,084h,024h,060h,001h,000h,000h ; movss	dword ptr [esp + 0x160], xmm0
 db 0F3h,00Fh,05Eh,084h,024h,080h,001h,000h,000h ; divss	xmm0, dword ptr [esp + 0x180]
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 0F3h,00Fh,059h,0E0h ; mulss	xmm4, xmm0
 db 0F3h,00Fh,059h,044h,024h,04Ch ; mulss	xmm0, dword ptr [esp + 0x4c]
 db 0F3h,00Fh,05Ch,0ECh ; subss	xmm5, xmm4
 db 0F3h,00Fh,05Ch,0D1h ; subss	xmm2, xmm1
 db 0F3h,00Fh,05Ch,0F0h ; subss	xmm6, xmm0
 db 0F3h,00Fh,010h,025h ; movss	xmm4, dword ptr [0x0]
 dd offset vxk_k+0 ; (the constant at .rodata.cst4+0)
 db 00Fh,028h,0C2h ; movaps	xmm0, xmm2
 db 00Fh,028h,0CDh ; movaps	xmm1, xmm5
 db 0F3h,00Fh,059h,0C2h ; mulss	xmm0, xmm2
 db 0F3h,00Fh,059h,0CDh ; mulss	xmm1, xmm5
 db 0F3h,00Fh,058h,0C8h ; addss	xmm1, xmm0
 db 00Fh,028h,0C6h ; movaps	xmm0, xmm6
 db 0F3h,00Fh,059h,0C6h ; mulss	xmm0, xmm6
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 00Fh,057h,0C9h ; xorps	xmm1, xmm1
 db 0F3h,00Fh,051h,0C8h ; sqrtss	xmm1, xmm0
 db 0F3h,00Fh,0C2h,0C7h,004h ; cmpneqss	xmm0, xmm7
 db 00Fh,054h,0C8h ; andps	xmm1, xmm0
 db 00Fh,055h,0C4h ; andnps	xmm0, xmm4
 db 0F3h,00Fh,010h,0A4h,024h,060h,001h,000h,000h ; movss	xmm4, dword ptr [esp + 0x160]
 db 0EBh,065h ; jmp	0x1906 <vxgl_fuse_kernel+0x1906>
 db 085h,0C9h ; test	ecx, ecx
 db 0F3h,00Fh,010h,07Ch,024h,06Ch ; movss	xmm7, dword ptr [esp + 0x6c]
 db 00Fh,084h,07Dh,001h,000h,000h ; je	0x1a2c <vxgl_fuse_kernel+0x1a2c>
 db 0F3h,00Fh,058h,092h,004h,001h,000h,000h ; addss	xmm2, dword ptr [edx + 0x104]
 db 0F3h,00Fh,058h,0AAh,008h,001h,000h,000h ; addss	xmm5, dword ptr [edx + 0x108]
 db 0F3h,00Fh,058h,0B2h,00Ch,001h,000h,000h ; addss	xmm6, dword ptr [edx + 0x10c]
 db 0F3h,00Fh,010h,025h ; movss	xmm4, dword ptr [0x0]
 dd offset vxk_k+0 ; (the constant at .rodata.cst4+0)
 db 00Fh,028h,0C2h ; movaps	xmm0, xmm2
 db 00Fh,028h,0CDh ; movaps	xmm1, xmm5
 db 0F3h,00Fh,059h,0C2h ; mulss	xmm0, xmm2
 db 0F3h,00Fh,059h,0CDh ; mulss	xmm1, xmm5
 db 0F3h,00Fh,058h,0C8h ; addss	xmm1, xmm0
 db 00Fh,028h,0C6h ; movaps	xmm0, xmm6
 db 0F3h,00Fh,059h,0C6h ; mulss	xmm0, xmm6
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 00Fh,057h,0C9h ; xorps	xmm1, xmm1
 db 0F3h,00Fh,051h,0C8h ; sqrtss	xmm1, xmm0
 db 0F3h,00Fh,0C2h,0C7h,004h ; cmpneqss	xmm0, xmm7
 db 00Fh,054h,0C8h ; andps	xmm1, xmm0
 db 00Fh,055h,0C4h ; andnps	xmm0, xmm4
 db 0F3h,00Fh,010h,0A2h,0FCh,005h,000h,000h ; movss	xmm4, dword ptr [edx + 0x5fc]
 db 00Fh,056h,0C1h ; orps	xmm0, xmm1
 db 00Fh,028h,0CCh ; movaps	xmm1, xmm4
 db 0F3h,00Fh,05Eh,0C8h ; divss	xmm1, xmm0
 db 0F3h,00Fh,059h,0D1h ; mulss	xmm2, xmm1
 db 0F3h,00Fh,059h,0E9h ; mulss	xmm5, xmm1
 db 0F3h,00Fh,059h,0CEh ; mulss	xmm1, xmm6
 db 00Fh,028h,0F4h ; movaps	xmm6, xmm4
 db 0F3h,00Fh,010h,0A4h,024h,0D4h,000h,000h,000h ; movss	xmm4, dword ptr [esp + 0xd4]
 db 0F3h,00Fh,010h,084h,024h,0D8h,000h,000h,000h ; movss	xmm0, dword ptr [esp + 0xd8]
 db 0F3h,00Fh,059h,0E2h ; mulss	xmm4, xmm2
 db 0F3h,00Fh,059h,0C5h ; mulss	xmm0, xmm5
 db 0F3h,00Fh,010h,094h,024h,0D0h,000h,000h,000h ; movss	xmm2, dword ptr [esp + 0xd0]
 db 0F3h,00Fh,059h,0D1h ; mulss	xmm2, xmm1
 db 0F3h,00Fh,058h,0C4h ; addss	xmm0, xmm4
 db 0F3h,00Fh,058h,0D0h ; addss	xmm2, xmm0
 db 0F3h,00Fh,059h,0D6h ; mulss	xmm2, xmm6
 db 00Fh,02Eh,0D7h ; ucomiss	xmm2, xmm7
 db 00Fh,086h,0FFh,0FAh,0FFh,0FFh ; jbe	0x145a <vxgl_fuse_kernel+0x145a>
 db 0F3h,00Fh,010h,082h,010h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x610]
 db 08Bh,08Ch,084h,0CCh,001h,000h,000h ; mov	ecx, dword ptr [esp + 4*eax + 0x1cc]
 db 0F3h,00Fh,059h,0C2h ; mulss	xmm0, xmm2
 db 0F3h,00Fh,02Ch,0D8h ; cvttss2si	ebx, xmm0
 db 081h,0FBh,0FFh,000h,000h,000h ; cmp	ebx, 0xff
 db 075h,010h ; jne	0x198a <vxgl_fuse_kernel+0x198a>
 db 00Fh,02Eh,0F2h ; ucomiss	xmm6, xmm2
 db 00Fh,085h,0B8h,054h,000h,000h ; jne	0x6e3b <vxgl_fuse_kernel+0x6e3b>
 db 07Bh,036h ; jnp	0x19bb <vxgl_fuse_kernel+0x19bb>
 db 0E9h,0B1h,054h,000h,000h ; jmp	0x6e3b <vxgl_fuse_kernel+0x6e3b>
 db 00Fh,083h,0ABh,054h,000h,000h ; jae	0x6e3b <vxgl_fuse_kernel+0x6e3b>
 db 00Fh,057h,0C9h ; xorps	xmm1, xmm1
 db 0F3h,00Fh,02Ah,0CBh ; cvtsi2ss	xmm1, ebx
 db 08Bh,092h,038h,001h,000h,000h ; mov	edx, dword ptr [edx + 0x138]
 db 0F3h,00Fh,010h,014h,09Ah ; movss	xmm2, dword ptr [edx + 4*ebx]
 db 0F3h,00Fh,010h,074h,09Ah,004h ; movss	xmm6, dword ptr [edx + 4*ebx + 0x4]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,05Ch,0F2h ; subss	xmm6, xmm2
 db 0F3h,00Fh,05Ch,0C1h ; subss	xmm0, xmm1
 db 0F3h,00Fh,059h,0F0h ; mulss	xmm6, xmm0
 db 0F3h,00Fh,058h,0F2h ; addss	xmm6, xmm2
 db 00Fh,057h,0C0h ; xorps	xmm0, xmm0
 db 0F3h,00Fh,05Ah,0C6h ; cvtss2sd	xmm0, xmm6
 db 066h,00Fh,02Eh,082h,048h,006h,000h,000h ; ucomisd	xmm0, qword ptr [edx + 0x648]
 db 076h,056h ; jbe	0x1a22 <vxgl_fuse_kernel+0x1a22>
 db 0F3h,00Fh,059h,0DEh ; mulss	xmm3, xmm6
 db 0F3h,00Fh,010h,049h,004h ; movss	xmm1, dword ptr [ecx + 0x4]
 db 0F3h,00Fh,010h,001h ; movss	xmm0, dword ptr [ecx]
 db 0F3h,00Fh,010h,094h,024h,094h,000h,000h,000h ; movss	xmm2, dword ptr [esp + 0x94]
 db 0F3h,00Fh,010h,064h,024h,068h ; movss	xmm4, dword ptr [esp + 0x68]
 db 0F3h,00Fh,059h,0CBh ; mulss	xmm1, xmm3
 db 0F3h,00Fh,059h,0C3h ; mulss	xmm0, xmm3
 db 0F3h,00Fh,059h,059h,008h ; mulss	xmm3, dword ptr [ecx + 0x8]
 db 0F3h,00Fh,058h,0D1h ; addss	xmm2, xmm1
 db 0F3h,00Fh,010h,08Ch,024h,040h,001h,000h,000h ; movss	xmm1, dword ptr [esp + 0x140]
 db 0F3h,00Fh,058h,0E0h ; addss	xmm4, xmm0
 db 0F3h,00Fh,058h,0CBh ; addss	xmm1, xmm3
 db 0F3h,00Fh,011h,064h,024h,068h ; movss	dword ptr [esp + 0x68], xmm4
 db 0F3h,00Fh,011h,094h,024h,094h,000h,000h,000h ; movss	dword ptr [esp + 0x94], xmm2
 db 0F3h,00Fh,011h,08Ch,024h,040h,001h,000h,000h ; movss	dword ptr [esp + 0x140], xmm1
 db 0BBh,000h,0FFh,000h,000h ; mov	ebx, 0xff00
 db 0E9h,02Eh,0FAh,0FFh,0FFh ; jmp	0x145a <vxgl_fuse_kernel+0x145a>
 db 08Bh,04Ch,024h,01Ch ; mov	ecx, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,056h,014h ; movss	xmm2, dword ptr [esi + 0x14]
 db 0F3h,00Fh,010h,06Eh,018h ; movss	xmm5, dword ptr [esi + 0x18]
 db 0F3h,00Fh,010h,04Eh,01Ch ; movss	xmm1, dword ptr [esi + 0x1c]
 db 0F3h,00Fh,010h,031h ; movss	xmm6, dword ptr [ecx]
 db 0E9h,0D7h,0FEh,0FFh,0FFh ; jmp	0x191f <vxgl_fuse_kernel+0x191f>
 db 0F3h,00Fh,011h,07Ch,024h,068h ; movss	dword ptr [esp + 0x68], xmm7
 db 0F3h,00Fh,011h,0BCh,024h,094h,000h,000h,000h ; movss	dword ptr [esp + 0x94], xmm7
 db 0F3h,00Fh,011h,0BCh,024h,040h,001h,000h,000h ; movss	dword ptr [esp + 0x140], xmm7
 db 0BFh,0FFh,000h,000h,000h ; mov	edi, 0xff
 db 0BBh,000h,0FFh,000h,000h ; mov	ebx, 0xff00
 db 0F3h,00Fh,010h,054h,024h,038h ; movss	xmm2, dword ptr [esp + 0x38]
 db 066h,00Fh,06Eh,074h,024h,02Ch ; movd	xmm6, dword ptr [esp + 0x2c]
 db 066h,00Fh,06Eh,06Ch,024h,024h ; movd	xmm5, dword ptr [esp + 0x24]
 db 0F3h,00Fh,010h,05Ch,024h,030h ; movss	xmm3, dword ptr [esp + 0x30]
 db 0F3h,00Fh,010h,0A4h,024h,0A0h,000h,000h,000h ; movss	xmm4, dword ptr [esp + 0xa0]
 db 0C7h,044h,024h,024h,000h,000h,000h,000h ; mov	dword ptr [esp + 0x24], 0x0
 db 00Fh,028h,0C2h ; movaps	xmm0, xmm2
 db 00Fh,028h,0CAh ; movaps	xmm1, xmm2
 db 066h,00Fh,07Eh,0F1h ; movd	ecx, xmm6
 db 066h,00Fh,07Eh,0EAh ; movd	edx, xmm5
 db 0F3h,00Fh,059h,0C6h ; mulss	xmm0, xmm6
 db 0F3h,00Fh,059h,0CDh ; mulss	xmm1, xmm5
 db 081h,0F9h,000h,000h,07Fh,03Fh ; cmp	ecx, 0x3f7f0000
 db 0F3h,00Fh,058h,0C3h ; addss	xmm0, xmm3
 db 0F3h,00Fh,058h,0CBh ; addss	xmm1, xmm3
 db 066h,00Fh,07Eh,0C0h ; movd	eax, xmm0
 db 00Fh,028h,0C2h ; movaps	xmm0, xmm2
 db 066h,00Fh,07Eh,0CEh ; movd	esi, xmm1
 db 00Fh,028h,0CAh ; movaps	xmm1, xmm2
 db 0F3h,00Fh,010h,094h,024h,070h,001h,000h,000h ; movss	xmm2, dword ptr [esp + 0x170]
 db 0F3h,00Fh,059h,0C4h ; mulss	xmm0, xmm4
 db 0F3h,00Fh,059h,0CAh ; mulss	xmm1, xmm2
 db 00Fh,0B6h,0C0h ; movzx	eax, al
 db 00Fh,04Dh,0C7h ; cmovge	eax, edi
 db 031h,0FFh ; xor	edi, edi
 db 0F3h,00Fh,058h,0C3h ; addss	xmm0, xmm3
 db 085h,0C9h ; test	ecx, ecx
 db 0F3h,00Fh,058h,0CBh ; addss	xmm1, xmm3
 db 00Fh,048h,0C7h ; cmovs	eax, edi
 db 0C1h,0E6h,008h ; shl	esi, 0x8
 db 089h,044h,024h,018h ; mov	dword ptr [esp + 0x18], eax
 db 081h,0FAh,000h,000h,07Fh,03Fh ; cmp	edx, 0x3f7f0000
 db 00Fh,0B7h,0C6h ; movzx	eax, si
 db 00Fh,04Dh,0C3h ; cmovge	eax, ebx
 db 085h,0D2h ; test	edx, edx
 db 066h,00Fh,07Eh,0E2h ; movd	edx, xmm4
 db 066h,00Fh,07Eh,0D3h ; movd	ebx, xmm2
 db 00Fh,048h,0C7h ; cmovs	eax, edi
 db 031h,0F6h ; xor	esi, esi
 db 066h,00Fh,07Eh,0C1h ; movd	ecx, xmm0
 db 066h,00Fh,07Eh,0CFh ; movd	edi, xmm1
 db 089h,044h,024h,014h ; mov	dword ptr [esp + 0x14], eax
 db 0B8h,000h,000h,0FFh,000h ; mov	eax, 0xff0000
 db 00Fh,0B6h,0C9h ; movzx	ecx, cl
 db 0C1h,0E1h,010h ; shl	ecx, 0x10
 db 081h,0FAh,000h,000h,07Fh,03Fh ; cmp	edx, 0x3f7f0000
 db 00Fh,04Dh,0C8h ; cmovge	ecx, eax
 db 085h,0D2h ; test	edx, edx
 db 0B8h,000h,000h,000h,0FFh ; mov	eax, 0xff000000
 db 00Fh,048h,0CEh ; cmovs	ecx, esi
 db 0C1h,0E7h,018h ; shl	edi, 0x18
 db 081h,0FBh,000h,000h,07Fh,03Fh ; cmp	ebx, 0x3f7f0000
 db 00Fh,04Dh,0F8h ; cmovge	edi, eax
 db 085h,0DBh ; test	ebx, ebx
 db 00Fh,048h,0FEh ; cmovs	edi, esi
 db 083h,07Ch,024h,050h,000h ; cmp	dword ptr [esp + 0x50], 0x0
 db 00Fh,084h,0BFh,000h,000h,000h ; je	0x1c12 <vxgl_fuse_kernel+0x1c12>
 db 0F3h,00Fh,010h,054h,024h,038h ; movss	xmm2, dword ptr [esp + 0x38]
 db 066h,00Fh,06Eh,0B4h,024h,040h,001h,000h,000h ; movd	xmm6, dword ptr [esp + 0x140]
 db 066h,00Fh,06Eh,0ACh,024h,094h,000h,000h,000h ; movd	xmm5, dword ptr [esp + 0x94]
 db 0F3h,00Fh,010h,064h,024h,068h ; movss	xmm4, dword ptr [esp + 0x68]
 db 089h,07Ch,024h,02Ch ; mov	dword ptr [esp + 0x2c], edi
 db 00Fh,028h,0C2h ; movaps	xmm0, xmm2
 db 00Fh,028h,0CAh ; movaps	xmm1, xmm2
 db 0F3h,00Fh,059h,0D4h ; mulss	xmm2, xmm4
 db 066h,00Fh,07Eh,0F2h ; movd	edx, xmm6
 db 066h,00Fh,07Eh,0EEh ; movd	esi, xmm5
 db 066h,00Fh,07Eh,0E7h ; movd	edi, xmm4
 db 0F3h,00Fh,059h,0C6h ; mulss	xmm0, xmm6
 db 0F3h,00Fh,059h,0CDh ; mulss	xmm1, xmm5
 db 081h,0FAh,000h,000h,07Fh,03Fh ; cmp	edx, 0x3f7f0000
 db 0F3h,00Fh,058h,0D3h ; addss	xmm2, xmm3
 db 0F3h,00Fh,058h,0C3h ; addss	xmm0, xmm3
 db 0F3h,00Fh,058h,0CBh ; addss	xmm1, xmm3
 db 0F3h,00Fh,011h,054h,024h,024h ; movss	dword ptr [esp + 0x24], xmm2
 db 066h,00Fh,07Eh,0C0h ; movd	eax, xmm0
 db 00Fh,0B6h,0D8h ; movzx	ebx, al
 db 0B8h,0FFh,000h,000h,000h ; mov	eax, 0xff
 db 00Fh,04Dh,0D8h ; cmovge	ebx, eax
 db 066h,00Fh,07Eh,0C8h ; movd	eax, xmm1
 db 085h,0D2h ; test	edx, edx
 db 0BAh,000h,000h,000h,000h ; mov	edx, 0x0
 db 00Fh,048h,0DAh ; cmovs	ebx, edx
 db 0C1h,0E0h,008h ; shl	eax, 0x8
 db 00Fh,0B7h,0D0h ; movzx	edx, ax
 db 081h,0FEh,000h,000h,07Fh,03Fh ; cmp	esi, 0x3f7f0000
 db 0B8h,000h,0FFh,000h,000h ; mov	eax, 0xff00
 db 00Fh,04Dh,0D0h ; cmovge	edx, eax
 db 085h,0F6h ; test	esi, esi
 db 0B8h,000h,000h,000h,000h ; mov	eax, 0x0
 db 00Fh,0B6h,074h,024h,024h ; movzx	esi, byte ptr [esp + 0x24]
 db 00Fh,048h,0D0h ; cmovs	edx, eax
 db 0C1h,0E6h,010h ; shl	esi, 0x10
 db 0B8h,000h,000h,0FFh,000h ; mov	eax, 0xff0000
 db 081h,0FFh,000h,000h,07Fh,03Fh ; cmp	edi, 0x3f7f0000
 db 00Fh,04Dh,0F0h ; cmovge	esi, eax
 db 085h,0FFh ; test	edi, edi
 db 0B8h,000h,000h,000h,000h ; mov	eax, 0x0
 db 08Bh,07Ch,024h,02Ch ; mov	edi, dword ptr [esp + 0x2c]
 db 00Fh,048h,0F0h ; cmovs	esi, eax
 db 009h,0D6h ; or	esi, edx
 db 009h,0DEh ; or	esi, ebx
 db 089h,074h,024h,024h ; mov	dword ptr [esp + 0x24], esi
 db 08Bh,05Ch,024h,010h ; mov	ebx, dword ptr [esp + 0x10]
 db 08Bh,044h,024h,054h ; mov	eax, dword ptr [esp + 0x54]
 db 009h,0F9h ; or	ecx, edi
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 00Fh,0AFh,05Ch,024h,058h ; imul	ebx, dword ptr [esp + 0x58]
 db 003h,04Ch,024h,014h ; add	ecx, dword ptr [esp + 0x14]
 db 003h,04Ch,024h,018h ; add	ecx, dword ptr [esp + 0x18]
 db 080h,0BCh,024h,0CCh,000h,000h,000h,000h ; cmp	byte ptr [esp + 0xcc], 0x0
 db 0F3h,00Fh,010h,004h,018h ; movss	xmm0, dword ptr [eax + ebx]
 db 0F3h,00Fh,059h,084h,024h,030h,001h,000h,000h ; mulss	xmm0, dword ptr [esp + 0x130]
 db 0F3h,00Fh,058h,084h,024h,010h,001h,000h,000h ; addss	xmm0, dword ptr [esp + 0x110]
 db 0F3h,00Fh,011h,006h ; movss	dword ptr [esi], xmm0
 db 00Fh,084h,0C0h,000h,000h,000h ; je	0x1d16 <vxgl_fuse_kernel+0x1d16>
 db 0F3h,00Fh,010h,044h,018h,004h ; movss	xmm0, dword ptr [eax + ebx + 0x4]
 db 083h,07Ch,024h,060h,000h ; cmp	dword ptr [esp + 0x60], 0x0
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 08Bh,07Ch,024h,028h ; mov	edi, dword ptr [esp + 0x28]
 db 0F3h,00Fh,059h,084h,024h,0F0h,000h,000h,000h ; mulss	xmm0, dword ptr [esp + 0xf0]
 db 0F3h,00Fh,058h,084h,024h,0B0h,000h,000h,000h ; addss	xmm0, dword ptr [esp + 0xb0]
 db 0F3h,00Fh,011h,046h,004h ; movss	dword ptr [esi + 0x4], xmm0
 db 0F3h,00Fh,010h,044h,018h,008h ; movss	xmm0, dword ptr [eax + ebx + 0x8]
 db 0F3h,00Fh,059h,084h,024h,0E0h,000h,000h,000h ; mulss	xmm0, dword ptr [esp + 0xe0]
 db 0F3h,00Fh,058h,044h,024h,070h ; addss	xmm0, dword ptr [esp + 0x70]
 db 0F3h,00Fh,011h,046h,008h ; movss	dword ptr [esi + 0x8], xmm0
 db 0F3h,00Fh,010h,044h,018h,00Ch ; movss	xmm0, dword ptr [eax + ebx + 0xc]
 db 0F3h,00Fh,011h,046h,00Ch ; movss	dword ptr [esi + 0xc], xmm0
 db 089h,04Eh,010h ; mov	dword ptr [esi + 0x10], ecx
 db 08Bh,074h,024h,020h ; mov	esi, dword ptr [esp + 0x20]
 db 00Fh,084h,07Fh,003h,000h,000h ; je	0x2030 <vxgl_fuse_kernel+0x2030>
 db 08Bh,082h,0A8h,000h,000h,000h ; mov	eax, dword ptr [edx + 0xa8]
 db 08Bh,08Ah,0A4h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xa4]
 db 00Fh,0AFh,044h,024h,010h ; imul	eax, dword ptr [esp + 0x10]
 db 083h,0BAh,0A0h,000h,000h,000h,000h ; cmp	dword ptr [edx + 0xa0], 0x0
 db 00Fh,084h,0FDh,001h,000h,000h ; je	0x1ecc <vxgl_fuse_kernel+0x1ecc>
 db 0F3h,00Fh,010h,00Ch,001h ; movss	xmm1, dword ptr [ecx + eax]
 db 0F3h,00Fh,010h,044h,001h,004h ; movss	xmm0, dword ptr [ecx + eax + 0x4]
 db 0F3h,00Fh,059h,08Ah,0B0h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb0]
 db 0F3h,00Fh,059h,082h,0B4h,000h,000h,000h ; mulss	xmm0, dword ptr [edx + 0xb4]
 db 08Bh,092h,0ACh,000h,000h,000h ; mov	edx, dword ptr [edx + 0xac]
 db 083h,0FAh,003h ; cmp	edx, 0x3
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 00Fh,084h,0FFh,001h,000h,000h ; je	0x1efc <vxgl_fuse_kernel+0x1efc>
 db 083h,0FAh,002h ; cmp	edx, 0x2
 db 00Fh,085h,015h,002h,000h,000h ; jne	0x1f1b <vxgl_fuse_kernel+0x1f1b>
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,058h,082h,0BCh,000h,000h,000h ; addss	xmm0, dword ptr [edx + 0xbc]
 db 0E9h,02Ch,002h,000h,000h ; jmp	0x1f42 <vxgl_fuse_kernel+0x1f42>
 db 08Bh,084h,024h,0DCh,000h,000h,000h ; mov	eax, dword ptr [esp + 0xdc]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 083h,0F8h,004h ; cmp	eax, 0x4
 db 072h,048h ; jb	0x1d6d <vxgl_fuse_kernel+0x1d6d>
 db 08Bh,044h,024h,054h ; mov	eax, dword ptr [esp + 0x54]
 db 0BFh,0FFh,000h,000h,000h ; mov	edi, 0xff
 db 0F3h,00Fh,010h,044h,018h,004h ; movss	xmm0, dword ptr [eax + ebx + 0x4]
 db 0F3h,00Fh,059h,084h,024h,0F0h,000h,000h,000h ; mulss	xmm0, dword ptr [esp + 0xf0]
 db 0F3h,00Fh,058h,084h,024h,0B0h,000h,000h,000h ; addss	xmm0, dword ptr [esp + 0xb0]
 db 0F3h,00Fh,011h,046h,004h ; movss	dword ptr [esi + 0x4], xmm0
 db 0F3h,00Fh,010h,044h,018h,008h ; movss	xmm0, dword ptr [eax + ebx + 0x8]
 db 0F3h,00Fh,059h,084h,024h,0E0h,000h,000h,000h ; mulss	xmm0, dword ptr [esp + 0xe0]
 db 0F3h,00Fh,058h,044h,024h,070h ; addss	xmm0, dword ptr [esp + 0x70]
 db 0F3h,00Fh,011h,046h,008h ; movss	dword ptr [esi + 0x8], xmm0
 db 0F3h,00Fh,010h,044h,018h,00Ch ; movss	xmm0, dword ptr [eax + ebx + 0xc]
 db 0EBh,072h ; jmp	0x1ddf <vxgl_fuse_kernel+0x1ddf>
 db 083h,0F8h,001h ; cmp	eax, 0x1
 db 076h,04Bh ; jbe	0x1dbd <vxgl_fuse_kernel+0x1dbd>
 db 08Bh,07Ch,024h,054h ; mov	edi, dword ptr [esp + 0x54]
 db 083h,0F8h,003h ; cmp	eax, 0x3
 db 0F3h,00Fh,010h,044h,01Fh,004h ; movss	xmm0, dword ptr [edi + ebx + 0x4]
 db 0BFh,0FFh,000h,000h,000h ; mov	edi, 0xff
 db 0F3h,00Fh,059h,084h,024h,0F0h,000h,000h,000h ; mulss	xmm0, dword ptr [esp + 0xf0]
 db 0F3h,00Fh,058h,084h,024h,0B0h,000h,000h,000h ; addss	xmm0, dword ptr [esp + 0xb0]
 db 0F3h,00Fh,011h,046h,004h ; movss	dword ptr [esi + 0x4], xmm0
 db 00Fh,028h,044h,024h,070h ; movaps	xmm0, xmmword ptr [esp + 0x70]
 db 075h,032h ; jne	0x1dd4 <vxgl_fuse_kernel+0x1dd4>
 db 08Bh,044h,024h,054h ; mov	eax, dword ptr [esp + 0x54]
 db 0F3h,00Fh,010h,044h,018h,008h ; movss	xmm0, dword ptr [eax + ebx + 0x8]
 db 0F3h,00Fh,059h,084h,024h,0E0h,000h,000h,000h ; mulss	xmm0, dword ptr [esp + 0xe0]
 db 0F3h,00Fh,058h,044h,024h,070h ; addss	xmm0, dword ptr [esp + 0x70]
 db 0EBh,017h ; jmp	0x1dd4 <vxgl_fuse_kernel+0x1dd4>
 db 00Fh,028h,084h,024h,0B0h,000h,000h,000h ; movaps	xmm0, xmmword ptr [esp + 0xb0]
 db 0BFh,0FFh,000h,000h,000h ; mov	edi, 0xff
 db 0F3h,00Fh,011h,046h,004h ; movss	dword ptr [esi + 0x4], xmm0
 db 00Fh,028h,044h,024h,070h ; movaps	xmm0, xmmword ptr [esp + 0x70]
 db 0F3h,00Fh,011h,046h,008h ; movss	dword ptr [esi + 0x8], xmm0
 db 0F3h,00Fh,010h,044h,024h,048h ; movss	xmm0, dword ptr [esp + 0x48]
 db 083h,07Ch,024h,050h,000h ; cmp	dword ptr [esp + 0x50], 0x0
 db 08Bh,05Ch,024h,028h ; mov	ebx, dword ptr [esp + 0x28]
 db 0F3h,00Fh,011h,046h,00Ch ; movss	dword ptr [esi + 0xc], xmm0
 db 089h,04Eh,010h ; mov	dword ptr [esi + 0x10], ecx
 db 074h,06Ah ; je	0x1e5c <vxgl_fuse_kernel+0x1e5c>
 db 083h,07Ch,024h,060h,000h ; cmp	dword ptr [esp + 0x60], 0x0
 db 00Fh,084h,0D6h,000h,000h,000h ; je	0x1ed3 <vxgl_fuse_kernel+0x1ed3>
 db 08Bh,08Ah,0A8h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xa8]
 db 089h,0D0h ; mov	eax, edx
 db 00Fh,0AFh,04Ch,024h,010h ; imul	ecx, dword ptr [esp + 0x10]
 db 083h,0BAh,0A0h,000h,000h,000h,000h ; cmp	dword ptr [edx + 0xa0], 0x0
 db 08Bh,092h,0A4h,000h,000h,000h ; mov	edx, dword ptr [edx + 0xa4]
 db 00Fh,084h,0D3h,000h,000h,000h ; je	0x1ef0 <vxgl_fuse_kernel+0x1ef0>
 db 0F3h,00Fh,010h,00Ch,00Ah ; movss	xmm1, dword ptr [edx + ecx]
 db 0F3h,00Fh,010h,044h,00Ah,004h ; movss	xmm0, dword ptr [edx + ecx + 0x4]
 db 08Bh,0B0h,0ACh,000h,000h,000h ; mov	esi, dword ptr [eax + 0xac]
 db 0F3h,00Fh,059h,088h,0B0h,000h,000h,000h ; mulss	xmm1, dword ptr [eax + 0xb0]
 db 0F3h,00Fh,059h,080h,0B4h,000h,000h,000h ; mulss	xmm0, dword ptr [eax + 0xb4]
 db 083h,0FEh,003h ; cmp	esi, 0x3
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 00Fh,084h,045h,002h,000h,000h ; je	0x2090 <vxgl_fuse_kernel+0x2090>
 db 083h,0FEh,002h ; cmp	esi, 0x2
 db 00Fh,085h,05Fh,002h,000h,000h ; jne	0x20b3 <vxgl_fuse_kernel+0x20b3>
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0E9h,049h,002h,000h,000h ; jmp	0x20a5 <vxgl_fuse_kernel+0x20a5>
 db 083h,07Ch,024h,060h,000h ; cmp	dword ptr [esp + 0x60], 0x0
 db 00Fh,084h,06Bh,003h,000h,000h ; je	0x21d2 <vxgl_fuse_kernel+0x21d2>
 db 08Bh,082h,0A8h,000h,000h,000h ; mov	eax, dword ptr [edx + 0xa8]
 db 08Bh,08Ah,0A4h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xa4]
 db 00Fh,0AFh,044h,024h,010h ; imul	eax, dword ptr [esp + 0x10]
 db 083h,0BAh,0A0h,000h,000h,000h,000h ; cmp	dword ptr [edx + 0xa0], 0x0
 db 00Fh,084h,001h,002h,000h,000h ; je	0x2086 <vxgl_fuse_kernel+0x2086>
 db 0F3h,00Fh,010h,00Ch,001h ; movss	xmm1, dword ptr [ecx + eax]
 db 0F3h,00Fh,010h,044h,001h,004h ; movss	xmm0, dword ptr [ecx + eax + 0x4]
 db 0F3h,00Fh,059h,08Ah,0B0h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb0]
 db 0F3h,00Fh,059h,082h,0B4h,000h,000h,000h ; mulss	xmm0, dword ptr [edx + 0xb4]
 db 08Bh,092h,0ACh,000h,000h,000h ; mov	edx, dword ptr [edx + 0xac]
 db 083h,0FAh,003h ; cmp	edx, 0x3
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 00Fh,084h,0AAh,003h,000h,000h ; je	0x225d <vxgl_fuse_kernel+0x225d>
 db 083h,0FAh,002h ; cmp	edx, 0x2
 db 00Fh,085h,0C0h,003h,000h,000h ; jne	0x227c <vxgl_fuse_kernel+0x227c>
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,058h,082h,0BCh,000h,000h,000h ; addss	xmm0, dword ptr [edx + 0xbc]
 db 0E9h,0D7h,003h,000h,000h ; jmp	0x22a3 <vxgl_fuse_kernel+0x22a3>
 db 0F3h,00Fh,010h,004h,001h ; movss	xmm0, dword ptr [ecx + eax]
 db 0EBh,06Fh ; jmp	0x1f42 <vxgl_fuse_kernel+0x1f42>
 db 08Bh,044h,024h,024h ; mov	eax, dword ptr [esp + 0x24]
 db 088h,046h,014h ; mov	byte ptr [esi + 0x14], al
 db 088h,066h,015h ; mov	byte ptr [esi + 0x15], ah
 db 0C1h,0E8h,010h ; shr	eax, 0x10
 db 088h,046h,016h ; mov	byte ptr [esi + 0x16], al
 db 085h,0DBh ; test	ebx, ebx
 db 00Fh,085h,0EFh,002h,000h,000h ; jne	0x21da <vxgl_fuse_kernel+0x21da>
 db 0E9h,009h,0F2h,0FFh,0FFh ; jmp	0x10f9 <vxgl_fuse_kernel+0x10f9>
 db 0F3h,00Fh,010h,004h,00Ah ; movss	xmm0, dword ptr [edx + ecx]
 db 089h,0C2h ; mov	edx, eax
 db 0E9h,0E4h,001h,000h,000h ; jmp	0x20e0 <vxgl_fuse_kernel+0x20e0>
 db 0F3h,00Fh,010h,04Ch,001h,008h ; movss	xmm1, dword ptr [ecx + eax + 0x8]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,059h,08Ah,0B8h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb8]
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,058h,082h,0BCh,000h,000h,000h ; addss	xmm0, dword ptr [edx + 0xbc]
 db 0EBh,027h ; jmp	0x1f42 <vxgl_fuse_kernel+0x1f42>
 db 0F3h,00Fh,010h,04Ch,001h,008h ; movss	xmm1, dword ptr [ecx + eax + 0x8]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,010h,054h,001h,00Ch ; movss	xmm2, dword ptr [ecx + eax + 0xc]
 db 0F3h,00Fh,059h,08Ah,0B8h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb8]
 db 0F3h,00Fh,059h,092h,0BCh,000h,000h,000h ; mulss	xmm2, dword ptr [edx + 0xbc]
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,058h,0C2h ; addss	xmm0, xmm2
 db 0F3h,00Fh,010h,08Ah,03Ch,006h,000h,000h ; movss	xmm1, dword ptr [edx + 0x63c]
 db 08Bh,082h,09Ch,000h,000h,000h ; mov	eax, dword ptr [edx + 0x9c]
 db 083h,0F8h,002h ; cmp	eax, 0x2
 db 00Fh,054h,0C8h ; andps	xmm1, xmm0
 db 074h,034h ; je	0x1f8c <vxgl_fuse_kernel+0x1f8c>
 db 083h,0F8h,001h ; cmp	eax, 0x1
 db 075h,039h ; jne	0x1f96 <vxgl_fuse_kernel+0x1f96>
 db 0F3h,00Fh,010h,092h,0C0h,000h,000h,000h ; movss	xmm2, dword ptr [edx + 0xc0]
 db 0F3h,00Fh,010h,082h,034h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x634]
 db 0F3h,00Fh,05Ch,0D1h ; subss	xmm2, xmm1
 db 0F3h,00Fh,059h,092h,0C4h,000h,000h,000h ; mulss	xmm2, dword ptr [edx + 0xc4]
 db 00Fh,02Eh,0C2h ; ucomiss	xmm0, xmm2
 db 077h,07Bh ; ja	0x1ff9 <vxgl_fuse_kernel+0x1ff9>
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,000h ; movss	xmm0, dword ptr [eax]
 db 0F3h,00Fh,05Dh,0C2h ; minss	xmm0, xmm2
 db 0EBh,06Dh ; jmp	0x1ff9 <vxgl_fuse_kernel+0x1ff9>
 db 0F3h,00Fh,010h,082h,0C4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xc4]
 db 0EBh,00Ch ; jmp	0x1fa2 <vxgl_fuse_kernel+0x1fa2>
 db 0F3h,00Fh,010h,082h,0C4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xc4]
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 00Fh,057h,0C0h ; xorps	xmm0, xmm0
 db 0F3h,00Fh,05Ah,0C1h ; cvtss2sd	xmm0, xmm1
 db 0F2h,00Fh,059h,082h,040h,006h,000h,000h ; mulsd	xmm0, qword ptr [edx + 0x640]
 db 00Fh,057h,0C9h ; xorps	xmm1, xmm1
 db 0F2h,00Fh,05Ah,0C8h ; cvtsd2ss	xmm1, xmm0
 db 0F3h,00Fh,02Ch,0C1h ; cvttss2si	eax, xmm1
 db 03Dh,0FFh,000h,000h,000h ; cmp	eax, 0xff
 db 072h,00Ah ; jb	0x1fd1 <vxgl_fuse_kernel+0x1fd1>
 db 0F3h,00Fh,010h,082h,030h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x630]
 db 0EBh,028h ; jmp	0x1ff9 <vxgl_fuse_kernel+0x1ff9>
 db 00Fh,057h,0D2h ; xorps	xmm2, xmm2
 db 0F3h,00Fh,02Ah,0D0h ; cvtsi2ss	xmm2, eax
 db 08Bh,08Ah,0C8h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xc8]
 db 0F3h,00Fh,010h,01Ch,081h ; movss	xmm3, dword ptr [ecx + 4*eax]
 db 0F3h,00Fh,010h,044h,081h,004h ; movss	xmm0, dword ptr [ecx + 4*eax + 0x4]
 db 0F3h,00Fh,05Ch,0C3h ; subss	xmm0, xmm3
 db 0F3h,00Fh,05Ch,0CAh ; subss	xmm1, xmm2
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,058h,0C3h ; addss	xmm0, xmm3
 db 0F3h,00Fh,010h,04Ch,024h,038h ; movss	xmm1, dword ptr [esp + 0x38]
 db 066h,00Fh,07Eh,0C1h ; movd	ecx, xmm0
 db 0BBh,0FFh,000h,000h,000h ; mov	ebx, 0xff
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 0F3h,00Fh,058h,04Ch,024h,030h ; addss	xmm1, dword ptr [esp + 0x30]
 db 081h,0F9h,000h,000h,07Fh,03Fh ; cmp	ecx, 0x3f7f0000
 db 066h,00Fh,07Eh,0C8h ; movd	eax, xmm1
 db 00Fh,04Dh,0C3h ; cmovge	eax, ebx
 db 085h,0C9h ; test	ecx, ecx
 db 0B9h,000h,000h,000h,000h ; mov	ecx, 0x0
 db 08Bh,05Ch,024h,00Ch ; mov	ebx, dword ptr [esp + 0xc]
 db 00Fh,048h,0C1h ; cmovs	eax, ecx
 db 088h,043h,017h ; mov	byte ptr [ebx + 0x17], al
 db 085h,0FFh ; test	edi, edi
 db 00Fh,084h,0C1h,0F0h,0FFh,0FFh ; je	0x10f9 <vxgl_fuse_kernel+0x10f9>
 db 08Bh,044h,024h,010h ; mov	eax, dword ptr [esp + 0x10]
 db 08Bh,08Ch,024h,00Ch,001h,000h,000h ; mov	ecx, dword ptr [esp + 0x10c]
 db 00Fh,0AFh,044h,024h,044h ; imul	eax, dword ptr [esp + 0x44]
 db 083h,0FFh,001h ; cmp	edi, 0x1
 db 0F2h,00Fh,010h,004h,006h ; movsd	xmm0, qword ptr [esi + eax]
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 0F2h,00Fh,011h,004h,00Eh ; movsd	qword ptr [esi + ecx], xmm0
 db 00Fh,084h,09Ah,0F0h,0FFh,0FFh ; je	0x10f9 <vxgl_fuse_kernel+0x10f9>
 db 08Bh,044h,024h,010h ; mov	eax, dword ptr [esp + 0x10]
 db 08Bh,04Ch,024h,040h ; mov	ecx, dword ptr [esp + 0x40]
 db 00Fh,0AFh,044h,024h,05Ch ; imul	eax, dword ptr [esp + 0x5c]
 db 0F2h,00Fh,010h,004h,001h ; movsd	xmm0, qword ptr [ecx + eax]
 db 08Bh,044h,024h,00Ch ; mov	eax, dword ptr [esp + 0xc]
 db 08Bh,08Ch,024h,008h,001h,000h,000h ; mov	ecx, dword ptr [esp + 0x108]
 db 0F2h,00Fh,011h,004h,008h ; movsd	qword ptr [eax + ecx], xmm0
 db 0E9h,073h,0F0h,0FFh,0FFh ; jmp	0x10f9 <vxgl_fuse_kernel+0x10f9>
 db 0F3h,00Fh,010h,004h,001h ; movss	xmm0, dword ptr [ecx + eax]
 db 0E9h,013h,002h,000h,000h ; jmp	0x22a3 <vxgl_fuse_kernel+0x22a3>
 db 0F3h,00Fh,010h,04Ch,00Ah,008h ; movss	xmm1, dword ptr [edx + ecx + 0x8]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,059h,08Ah,0B8h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb8]
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,058h,082h,0BCh,000h,000h,000h ; addss	xmm0, dword ptr [edx + 0xbc]
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 0EBh,02Dh ; jmp	0x20e0 <vxgl_fuse_kernel+0x20e0>
 db 0F3h,00Fh,010h,04Ch,00Ah,008h ; movss	xmm1, dword ptr [edx + ecx + 0x8]
 db 08Bh,045h,008h ; mov	eax, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,010h,054h,00Ah,00Ch ; movss	xmm2, dword ptr [edx + ecx + 0xc]
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 0F3h,00Fh,059h,088h,0B8h,000h,000h,000h ; mulss	xmm1, dword ptr [eax + 0xb8]
 db 0F3h,00Fh,059h,090h,0BCh,000h,000h,000h ; mulss	xmm2, dword ptr [eax + 0xbc]
 db 089h,0C2h ; mov	edx, eax
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,058h,0C2h ; addss	xmm0, xmm2
 db 0F3h,00Fh,010h,08Ah,03Ch,006h,000h,000h ; movss	xmm1, dword ptr [edx + 0x63c]
 db 08Bh,08Ah,09Ch,000h,000h,000h ; mov	ecx, dword ptr [edx + 0x9c]
 db 083h,0F9h,002h ; cmp	ecx, 0x2
 db 00Fh,054h,0C8h ; andps	xmm1, xmm0
 db 074h,034h ; je	0x212a <vxgl_fuse_kernel+0x212a>
 db 083h,0F9h,001h ; cmp	ecx, 0x1
 db 075h,039h ; jne	0x2134 <vxgl_fuse_kernel+0x2134>
 db 0F3h,00Fh,010h,092h,0C0h,000h,000h,000h ; movss	xmm2, dword ptr [edx + 0xc0]
 db 0F3h,00Fh,010h,082h,034h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x634]
 db 0F3h,00Fh,05Ch,0D1h ; subss	xmm2, xmm1
 db 0F3h,00Fh,059h,092h,0C4h,000h,000h,000h ; mulss	xmm2, dword ptr [edx + 0xc4]
 db 00Fh,02Eh,0C2h ; ucomiss	xmm0, xmm2
 db 077h,07Ch ; ja	0x2198 <vxgl_fuse_kernel+0x2198>
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,000h ; movss	xmm0, dword ptr [eax]
 db 0F3h,00Fh,05Dh,0C2h ; minss	xmm0, xmm2
 db 0EBh,06Eh ; jmp	0x2198 <vxgl_fuse_kernel+0x2198>
 db 0F3h,00Fh,010h,082h,0C4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xc4]
 db 0EBh,00Ch ; jmp	0x2140 <vxgl_fuse_kernel+0x2140>
 db 0F3h,00Fh,010h,082h,0C4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xc4]
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 00Fh,057h,0C0h ; xorps	xmm0, xmm0
 db 0F3h,00Fh,05Ah,0C1h ; cvtss2sd	xmm0, xmm1
 db 0F2h,00Fh,059h,082h,040h,006h,000h,000h ; mulsd	xmm0, qword ptr [edx + 0x640]
 db 00Fh,057h,0C9h ; xorps	xmm1, xmm1
 db 0F2h,00Fh,05Ah,0C8h ; cvtsd2ss	xmm1, xmm0
 db 0F3h,00Fh,02Ch,0C9h ; cvttss2si	ecx, xmm1
 db 081h,0F9h,0FFh,000h,000h,000h ; cmp	ecx, 0xff
 db 072h,00Ah ; jb	0x2170 <vxgl_fuse_kernel+0x2170>
 db 0F3h,00Fh,010h,082h,030h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x630]
 db 0EBh,028h ; jmp	0x2198 <vxgl_fuse_kernel+0x2198>
 db 00Fh,057h,0D2h ; xorps	xmm2, xmm2
 db 0F3h,00Fh,02Ah,0D1h ; cvtsi2ss	xmm2, ecx
 db 08Bh,082h,0C8h,000h,000h,000h ; mov	eax, dword ptr [edx + 0xc8]
 db 0F3h,00Fh,010h,01Ch,088h ; movss	xmm3, dword ptr [eax + 4*ecx]
 db 0F3h,00Fh,010h,044h,088h,004h ; movss	xmm0, dword ptr [eax + 4*ecx + 0x4]
 db 0F3h,00Fh,05Ch,0C3h ; subss	xmm0, xmm3
 db 0F3h,00Fh,05Ch,0CAh ; subss	xmm1, xmm2
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,058h,0C3h ; addss	xmm0, xmm3
 db 0F3h,00Fh,010h,04Ch,024h,038h ; movss	xmm1, dword ptr [esp + 0x38]
 db 066h,00Fh,07Eh,0C1h ; movd	ecx, xmm0
 db 0BFh,000h,000h,000h,0FFh ; mov	edi, 0xff000000
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 0F3h,00Fh,058h,04Ch,024h,030h ; addss	xmm1, dword ptr [esp + 0x30]
 db 066h,00Fh,07Eh,0C8h ; movd	eax, xmm1
 db 0C1h,0E0h,018h ; shl	eax, 0x18
 db 081h,0F9h,000h,000h,07Fh,03Fh ; cmp	ecx, 0x3f7f0000
 db 00Fh,04Dh,0C7h ; cmovge	eax, edi
 db 085h,0C9h ; test	ecx, ecx
 db 0BFh,000h,000h,000h,000h ; mov	edi, 0x0
 db 00Fh,048h,0C7h ; cmovs	eax, edi
 db 003h,044h,024h,024h ; add	eax, dword ptr [esp + 0x24]
 db 089h,046h,014h ; mov	dword ptr [esi + 0x14], eax
 db 085h,0DBh ; test	ebx, ebx
 db 00Fh,084h,01Fh,0EFh,0FFh,0FFh ; je	0x10f9 <vxgl_fuse_kernel+0x10f9>
 db 08Bh,044h,024h,010h ; mov	eax, dword ptr [esp + 0x10]
 db 08Bh,04Ah,020h ; mov	ecx, dword ptr [edx + 0x20]
 db 00Fh,0AFh,044h,024h,044h ; imul	eax, dword ptr [esp + 0x44]
 db 083h,0BCh,024h,09Ch,000h,000h,000h,002h ; cmp	dword ptr [esp + 0x9c], 0x2
 db 072h,01Dh ; jb	0x220d <vxgl_fuse_kernel+0x220d>
 db 08Bh,074h,024h,020h ; mov	esi, dword ptr [esp + 0x20]
 db 0F2h,00Fh,010h,004h,006h ; movsd	xmm0, qword ptr [esi + eax]
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 0F2h,00Fh,011h,004h,00Eh ; movsd	qword ptr [esi + ecx], xmm0
 db 083h,0FBh,001h ; cmp	ebx, 0x1
 db 00Fh,084h,0EEh,0EEh,0FFh,0FFh ; je	0x10f9 <vxgl_fuse_kernel+0x10f9>
 db 0EBh,01Fh ; jmp	0x222c <vxgl_fuse_kernel+0x222c>
 db 08Bh,074h,024h,020h ; mov	esi, dword ptr [esp + 0x20]
 db 08Bh,07Ch,024h,00Ch ; mov	edi, dword ptr [esp + 0xc]
 db 08Bh,004h,006h ; mov	eax, dword ptr [esi + eax]
 db 089h,004h,00Fh ; mov	dword ptr [edi + ecx], eax
 db 0C7h,044h,00Fh,004h,000h,000h,000h,000h ; mov	dword ptr [edi + ecx + 0x4], 0x0
 db 083h,0FBh,001h ; cmp	ebx, 0x1
 db 00Fh,084h,0CDh,0EEh,0FFh,0FFh ; je	0x10f9 <vxgl_fuse_kernel+0x10f9>
 db 08Bh,044h,024h,010h ; mov	eax, dword ptr [esp + 0x10]
 db 08Bh,04Ah,024h ; mov	ecx, dword ptr [edx + 0x24]
 db 00Fh,0AFh,044h,024h,05Ch ; imul	eax, dword ptr [esp + 0x5c]
 db 083h,0BCh,024h,098h,000h,000h,000h,002h ; cmp	dword ptr [esp + 0x98], 0x2
 db 00Fh,082h,09Dh,0EEh,0FFh,0FFh ; jb	0x10e3 <vxgl_fuse_kernel+0x10e3>
 db 08Bh,074h,024h,040h ; mov	esi, dword ptr [esp + 0x40]
 db 0F2h,00Fh,010h,004h,006h ; movsd	xmm0, qword ptr [esi + eax]
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 0F2h,00Fh,011h,004h,00Eh ; movsd	qword ptr [esi + ecx], xmm0
 db 0E9h,09Ch,0EEh,0FFh,0FFh ; jmp	0x10f9 <vxgl_fuse_kernel+0x10f9>
 db 0F3h,00Fh,010h,04Ch,001h,008h ; movss	xmm1, dword ptr [ecx + eax + 0x8]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,059h,08Ah,0B8h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb8]
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,058h,082h,0BCh,000h,000h,000h ; addss	xmm0, dword ptr [edx + 0xbc]
 db 0EBh,027h ; jmp	0x22a3 <vxgl_fuse_kernel+0x22a3>
 db 0F3h,00Fh,010h,04Ch,001h,008h ; movss	xmm1, dword ptr [ecx + eax + 0x8]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,010h,054h,001h,00Ch ; movss	xmm2, dword ptr [ecx + eax + 0xc]
 db 0F3h,00Fh,059h,08Ah,0B8h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb8]
 db 0F3h,00Fh,059h,092h,0BCh,000h,000h,000h ; mulss	xmm2, dword ptr [edx + 0xbc]
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,058h,0C2h ; addss	xmm0, xmm2
 db 0F3h,00Fh,010h,08Ah,03Ch,006h,000h,000h ; movss	xmm1, dword ptr [edx + 0x63c]
 db 08Bh,082h,09Ch,000h,000h,000h ; mov	eax, dword ptr [edx + 0x9c]
 db 083h,0F8h,002h ; cmp	eax, 0x2
 db 00Fh,054h,0C8h ; andps	xmm1, xmm0
 db 074h,034h ; je	0x22ed <vxgl_fuse_kernel+0x22ed>
 db 083h,0F8h,001h ; cmp	eax, 0x1
 db 075h,039h ; jne	0x22f7 <vxgl_fuse_kernel+0x22f7>
 db 0F3h,00Fh,010h,092h,0C0h,000h,000h,000h ; movss	xmm2, dword ptr [edx + 0xc0]
 db 0F3h,00Fh,010h,082h,034h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x634]
 db 0F3h,00Fh,05Ch,0D1h ; subss	xmm2, xmm1
 db 0F3h,00Fh,059h,092h,0C4h,000h,000h,000h ; mulss	xmm2, dword ptr [edx + 0xc4]
 db 00Fh,02Eh,0C2h ; ucomiss	xmm0, xmm2
 db 077h,07Bh ; ja	0x235a <vxgl_fuse_kernel+0x235a>
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,000h ; movss	xmm0, dword ptr [eax]
 db 0F3h,00Fh,05Dh,0C2h ; minss	xmm0, xmm2
 db 0EBh,06Dh ; jmp	0x235a <vxgl_fuse_kernel+0x235a>
 db 0F3h,00Fh,010h,082h,0C4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xc4]
 db 0EBh,00Ch ; jmp	0x2303 <vxgl_fuse_kernel+0x2303>
 db 0F3h,00Fh,010h,082h,0C4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xc4]
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 00Fh,057h,0C0h ; xorps	xmm0, xmm0
 db 0F3h,00Fh,05Ah,0C1h ; cvtss2sd	xmm0, xmm1
 db 0F2h,00Fh,059h,082h,040h,006h,000h,000h ; mulsd	xmm0, qword ptr [edx + 0x640]
 db 00Fh,057h,0C9h ; xorps	xmm1, xmm1
 db 0F2h,00Fh,05Ah,0C8h ; cvtsd2ss	xmm1, xmm0
 db 0F3h,00Fh,02Ch,0C1h ; cvttss2si	eax, xmm1
 db 03Dh,0FFh,000h,000h,000h ; cmp	eax, 0xff
 db 072h,00Ah ; jb	0x2332 <vxgl_fuse_kernel+0x2332>
 db 0F3h,00Fh,010h,082h,030h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x630]
 db 0EBh,028h ; jmp	0x235a <vxgl_fuse_kernel+0x235a>
 db 00Fh,057h,0D2h ; xorps	xmm2, xmm2
 db 0F3h,00Fh,02Ah,0D0h ; cvtsi2ss	xmm2, eax
 db 08Bh,08Ah,0C8h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xc8]
 db 0F3h,00Fh,010h,01Ch,081h ; movss	xmm3, dword ptr [ecx + 4*eax]
 db 0F3h,00Fh,010h,044h,081h,004h ; movss	xmm0, dword ptr [ecx + 4*eax + 0x4]
 db 0F3h,00Fh,05Ch,0C3h ; subss	xmm0, xmm3
 db 0F3h,00Fh,05Ch,0CAh ; subss	xmm1, xmm2
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,058h,0C3h ; addss	xmm0, xmm3
 db 0F3h,00Fh,010h,04Ch,024h,038h ; movss	xmm1, dword ptr [esp + 0x38]
 db 066h,00Fh,07Eh,0C1h ; movd	ecx, xmm0
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 0F3h,00Fh,058h,04Ch,024h,030h ; addss	xmm1, dword ptr [esp + 0x30]
 db 081h,0F9h,000h,000h,07Fh,03Fh ; cmp	ecx, 0x3f7f0000
 db 066h,00Fh,07Eh,0C8h ; movd	eax, xmm1
 db 00Fh,04Dh,0C7h ; cmovge	eax, edi
 db 085h,0C9h ; test	ecx, ecx
 db 0BFh,000h,000h,000h,000h ; mov	edi, 0x0
 db 00Fh,048h,0C7h ; cmovs	eax, edi
 db 088h,046h,017h ; mov	byte ptr [esi + 0x17], al
 db 085h,0DBh ; test	ebx, ebx
 db 00Fh,085h,04Ah,0FEh,0FFh,0FFh ; jne	0x21da <vxgl_fuse_kernel+0x21da>
 db 0E9h,064h,0EDh,0FFh,0FFh ; jmp	0x10f9 <vxgl_fuse_kernel+0x10f9>
 db 08Bh,074h,024h,040h ; mov	esi, dword ptr [esp + 0x40]
 db 08Bh,05Ch,024h,00Ch ; mov	ebx, dword ptr [esp + 0xc]
 db 08Bh,004h,006h ; mov	eax, dword ptr [esi + eax]
 db 089h,004h,00Bh ; mov	dword ptr [ebx + ecx], eax
 db 0C7h,044h,00Bh,004h,000h,000h,000h,000h ; mov	dword ptr [ebx + ecx + 0x4], 0x0
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 047h ; inc	edi
 db 003h,074h,024h,064h ; add	esi, dword ptr [esp + 0x64]
 db 03Bh,07Ch,024h,03Ch ; cmp	edi, dword ptr [esp + 0x3c]
 db 00Fh,084h,0ECh,073h,000h,000h ; je	0x97aa <vxgl_fuse_kernel+0x97aa>
 db 08Bh,042h,074h ; mov	eax, dword ptr [edx + 0x74]
 db 08Bh,08Ah,0F0h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xf0]
 db 089h,074h,024h,00Ch ; mov	dword ptr [esp + 0xc], esi
 db 089h,07Ch,024h,010h ; mov	dword ptr [esp + 0x10], edi
 db 00Fh,0AFh,0C7h ; imul	eax, edi
 db 003h,042h,070h ; add	eax, dword ptr [edx + 0x70]
 db 0F6h,0C1h,009h ; test	cl, 0x9
 db 074h,052h ; je	0x242c <vxgl_fuse_kernel+0x242c>
 db 0F6h,0C1h,008h ; test	cl, 0x8
 db 089h,0C3h ; mov	ebx, eax
 db 089h,0C6h ; mov	esi, eax
 db 089h,0D7h ; mov	edi, edx
 db 00Fh,044h,09Ch,024h,058h,001h,000h,000h ; cmove	ebx, dword ptr [esp + 0x158]
 db 0F6h,0C1h,001h ; test	cl, 0x1
 db 00Fh,044h,0B4h,024h,054h,001h,000h,000h ; cmove	esi, dword ptr [esp + 0x154]
 db 0F3h,00Fh,010h,006h ; movss	xmm0, dword ptr [esi]
 db 0F3h,00Fh,010h,056h,004h ; movss	xmm2, dword ptr [esi + 0x4]
 db 0F3h,00Fh,010h,04Eh,008h ; movss	xmm1, dword ptr [esi + 0x8]
 db 0F3h,00Fh,059h,087h,02Ch,001h,000h,000h ; mulss	xmm0, dword ptr [edi + 0x12c]
 db 0F3h,00Fh,059h,097h,030h,001h,000h,000h ; mulss	xmm2, dword ptr [edi + 0x130]
 db 0F3h,00Fh,059h,08Fh,034h,001h,000h,000h ; mulss	xmm1, dword ptr [edi + 0x134]
 db 0F3h,00Fh,058h,003h ; addss	xmm0, dword ptr [ebx]
 db 0F3h,00Fh,058h,053h,004h ; addss	xmm2, dword ptr [ebx + 0x4]
 db 0F3h,00Fh,058h,04Bh,008h ; addss	xmm1, dword ptr [ebx + 0x8]
 db 0EBh,018h ; jmp	0x2444 <vxgl_fuse_kernel+0x2444>
 db 0F3h,00Fh,010h,082h,0F4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xf4]
 db 0F3h,00Fh,010h,08Ah,0FCh,000h,000h,000h ; movss	xmm1, dword ptr [edx + 0xfc]
 db 0F3h,00Fh,010h,092h,0F8h,000h,000h,000h ; movss	xmm2, dword ptr [edx + 0xf8]
 db 0F3h,00Fh,011h,044h,024h,024h ; movss	dword ptr [esp + 0x24], xmm0
 db 0F3h,00Fh,011h,04Ch,024h,02Ch ; movss	dword ptr [esp + 0x2c], xmm1
 db 0F6h,0C1h,002h ; test	cl, 0x2
 db 089h,04Ch,024h,014h ; mov	dword ptr [esp + 0x14], ecx
 db 075h,00Dh ; jne	0x2466 <vxgl_fuse_kernel+0x2466>
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,010h,082h,000h,001h,000h,000h ; movss	xmm0, dword ptr [edx + 0x100]
 db 0EBh,015h ; jmp	0x247b <vxgl_fuse_kernel+0x247b>
 db 08Bh,04Dh,008h ; mov	ecx, dword ptr [ebp + 0x8]
 db 08Dh,050h,00Ch ; lea	edx, [eax + 0xc]
 db 083h,079h,078h,004h ; cmp	dword ptr [ecx + 0x78], 0x4
 db 00Fh,045h,054h,024h,01Ch ; cmovne	edx, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,002h ; movss	xmm0, dword ptr [edx]
 db 089h,0CAh ; mov	edx, ecx
 db 0F3h,00Fh,011h,084h,024h,070h,001h,000h,000h ; movss	dword ptr [esp + 0x170], xmm0
 db 08Bh,08Ah,0E0h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xe0]
 db 089h,04Ch,024h,018h ; mov	dword ptr [esp + 0x18], ecx
 db 085h,0C9h ; test	ecx, ecx
 db 08Bh,04Ch,024h,014h ; mov	ecx, dword ptr [esp + 0x14]
 db 00Fh,084h,01Dh,001h,000h,000h ; je	0x25b7 <vxgl_fuse_kernel+0x25b7>
 db 031h,0F6h ; xor	esi, esi
 db 08Dh,0BCh,024h,044h,002h,000h,000h ; lea	edi, [esp + 0x244]
 db 08Bh,09Ch,024h,050h,001h,000h,000h ; mov	ebx, dword ptr [esp + 0x150]
 db 0EBh,02Fh ; jmp	0x24db <vxgl_fuse_kernel+0x24db>
 db 069h,0D6h,098h,000h,000h,000h ; imul	edx, esi, 0x98
 db 08Bh,04Dh,008h ; mov	ecx, dword ptr [ebp + 0x8]
 db 08Dh,094h,011h,0A0h,001h,000h,000h ; lea	edx, [ecx + edx + 0x1a0]
 db 08Bh,04Ch,024h,014h ; mov	ecx, dword ptr [esp + 0x14]
 db 089h,094h,0B4h,0CCh,001h,000h,000h ; mov	dword ptr [esp + 4*esi + 0x1cc], edx
 db 046h ; inc	esi
 db 081h,0C3h,098h,000h,000h,000h ; add	ebx, 0x98
 db 083h,0C7h,024h ; add	edi, 0x24
 db 039h,074h,024h,018h ; cmp	dword ptr [esp + 0x18], esi
 db 00Fh,084h,0DCh,000h,000h,000h ; je	0x25b7 <vxgl_fuse_kernel+0x25b7>
 db 0F6h,0C1h,001h ; test	cl, 0x1
 db 075h,016h ; jne	0x24f6 <vxgl_fuse_kernel+0x24f6>
 db 069h,0D6h,098h,000h,000h,000h ; imul	edx, esi, 0x98
 db 08Bh,04Dh,008h ; mov	ecx, dword ptr [ebp + 0x8]
 db 08Dh,094h,011h,088h,001h,000h,000h ; lea	edx, [ecx + edx + 0x188]
 db 08Bh,04Ch,024h,014h ; mov	ecx, dword ptr [esp + 0x14]
 db 0EBh,02Fh ; jmp	0x2525 <vxgl_fuse_kernel+0x2525>
 db 0F3h,00Fh,010h,043h,0E0h ; movss	xmm0, dword ptr [ebx - 0x20]
 db 08Dh,057h,0E8h ; lea	edx, [edi - 0x18]
 db 0F3h,00Fh,059h,000h ; mulss	xmm0, dword ptr [eax]
 db 0F3h,00Fh,011h,047h,0E8h ; movss	dword ptr [edi - 0x18], xmm0
 db 0F3h,00Fh,010h,043h,0E4h ; movss	xmm0, dword ptr [ebx - 0x1c]
 db 0F3h,00Fh,059h,040h,004h ; mulss	xmm0, dword ptr [eax + 0x4]
 db 0F3h,00Fh,011h,047h,0ECh ; movss	dword ptr [edi - 0x14], xmm0
 db 0F3h,00Fh,010h,043h,0E8h ; movss	xmm0, dword ptr [ebx - 0x18]
 db 0F3h,00Fh,059h,040h,008h ; mulss	xmm0, dword ptr [eax + 0x8]
 db 0F3h,00Fh,011h,047h,0F0h ; movss	dword ptr [edi - 0x10], xmm0
 db 0F6h,0C1h,002h ; test	cl, 0x2
 db 089h,094h,0B4h,00Ch,002h,000h,000h ; mov	dword ptr [esp + 4*esi + 0x20c], edx
 db 075h,016h ; jne	0x2547 <vxgl_fuse_kernel+0x2547>
 db 069h,0D6h,098h,000h,000h,000h ; imul	edx, esi, 0x98
 db 08Bh,04Dh,008h ; mov	ecx, dword ptr [ebp + 0x8]
 db 08Dh,094h,011h,094h,001h,000h,000h ; lea	edx, [ecx + edx + 0x194]
 db 08Bh,04Ch,024h,014h ; mov	ecx, dword ptr [esp + 0x14]
 db 0EBh,02Fh ; jmp	0x2576 <vxgl_fuse_kernel+0x2576>
 db 0F3h,00Fh,010h,043h,0ECh ; movss	xmm0, dword ptr [ebx - 0x14]
 db 08Dh,057h,0F4h ; lea	edx, [edi - 0xc]
 db 0F3h,00Fh,059h,000h ; mulss	xmm0, dword ptr [eax]
 db 0F3h,00Fh,011h,047h,0F4h ; movss	dword ptr [edi - 0xc], xmm0
 db 0F3h,00Fh,010h,043h,0F0h ; movss	xmm0, dword ptr [ebx - 0x10]
 db 0F3h,00Fh,059h,040h,004h ; mulss	xmm0, dword ptr [eax + 0x4]
 db 0F3h,00Fh,011h,047h,0F8h ; movss	dword ptr [edi - 0x8], xmm0
 db 0F3h,00Fh,010h,043h,0F4h ; movss	xmm0, dword ptr [ebx - 0xc]
 db 0F3h,00Fh,059h,040h,008h ; mulss	xmm0, dword ptr [eax + 0x8]
 db 0F3h,00Fh,011h,047h,0FCh ; movss	dword ptr [edi - 0x4], xmm0
 db 0F6h,0C1h,004h ; test	cl, 0x4
 db 089h,094h,0B4h,0ECh,001h,000h,000h ; mov	dword ptr [esp + 4*esi + 0x1ec], edx
 db 00Fh,084h,026h,0FFh,0FFh,0FFh ; je	0x24ac <vxgl_fuse_kernel+0x24ac>
 db 0F3h,00Fh,010h,043h,0F8h ; movss	xmm0, dword ptr [ebx - 0x8]
 db 089h,0FAh ; mov	edx, edi
 db 0F3h,00Fh,059h,000h ; mulss	xmm0, dword ptr [eax]
 db 0F3h,00Fh,011h,007h ; movss	dword ptr [edi], xmm0
 db 0F3h,00Fh,010h,043h,0FCh ; movss	xmm0, dword ptr [ebx - 0x4]
 db 0F3h,00Fh,059h,040h,004h ; mulss	xmm0, dword ptr [eax + 0x4]
 db 0F3h,00Fh,011h,047h,004h ; movss	dword ptr [edi + 0x4], xmm0
 db 0F3h,00Fh,010h,003h ; movss	xmm0, dword ptr [ebx]
 db 0F3h,00Fh,059h,040h,008h ; mulss	xmm0, dword ptr [eax + 0x8]
 db 0F3h,00Fh,011h,047h,008h ; movss	dword ptr [edi + 0x8], xmm0
 db 0E9h,009h,0FFh,0FFh,0FFh ; jmp	0x24c0 <vxgl_fuse_kernel+0x24c0>
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 08Bh,07Ch,024h,010h ; mov	edi, dword ptr [esp + 0x10]
 db 08Bh,08Ah,0D8h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xd8]
 db 08Bh,0B2h,0D4h,000h,000h,000h ; mov	esi, dword ptr [edx + 0xd4]
 db 00Fh,0AFh,0CFh ; imul	ecx, edi
 db 083h,0BAh,0DCh,000h,000h,000h,003h ; cmp	dword ptr [edx + 0xdc], 0x3
 db 08Dh,044h,00Eh,008h ; lea	eax, [esi + ecx + 0x8]
 db 00Fh,042h,084h,024h,0A0h,000h,000h,000h ; cmovb	eax, dword ptr [esp + 0xa0]
 db 083h,07Ch,024h,018h,000h ; cmp	dword ptr [esp + 0x18], 0x0
 db 00Fh,084h,0E7h,006h,000h,000h ; je	0x2cd2 <vxgl_fuse_kernel+0x2cd2>
 db 0F3h,00Fh,010h,004h,00Eh ; movss	xmm0, dword ptr [esi + ecx]
 db 0F3h,00Fh,010h,04Ch,00Eh,004h ; movss	xmm1, dword ptr [esi + ecx + 0x4]
 db 0F3h,00Fh,010h,018h ; movss	xmm3, dword ptr [eax]
 db 08Bh,082h,0D0h,000h,000h,000h ; mov	eax, dword ptr [edx + 0xd0]
 db 08Bh,09Ch,024h,098h,001h,000h,000h ; mov	ebx, dword ptr [esp + 0x198]
 db 0F3h,00Fh,011h,044h,024h,034h ; movss	dword ptr [esp + 0x34], xmm0
 db 0F3h,00Fh,011h,04Ch,024h,04Ch ; movss	dword ptr [esp + 0x4c], xmm1
 db 0F3h,00Fh,059h,0C0h ; mulss	xmm0, xmm0
 db 0F3h,00Fh,059h,0C9h ; mulss	xmm1, xmm1
 db 0F3h,00Fh,011h,05Ch,024h,06Ch ; movss	dword ptr [esp + 0x6c], xmm3
 db 0F3h,00Fh,059h,0DBh ; mulss	xmm3, xmm3
 db 00Fh,0AFh,0C7h ; imul	eax, edi
 db 031h,0FFh ; xor	edi, edi
 db 0F3h,00Fh,058h,0C8h ; addss	xmm1, xmm0
 db 089h,084h,024h,0D4h,000h,000h,000h ; mov	dword ptr [esp + 0xd4], eax
 db 08Bh,082h,0CCh,000h,000h,000h ; mov	eax, dword ptr [edx + 0xcc]
 db 089h,084h,024h,08Ch,000h,000h,000h ; mov	dword ptr [esp + 0x8c], eax
 db 0F3h,00Fh,058h,0D9h ; addss	xmm3, xmm1
 db 00Fh,057h,0C0h ; xorps	xmm0, xmm0
 db 0F3h,00Fh,051h,0C3h ; sqrtss	xmm0, xmm3
 db 0F3h,00Fh,011h,09Ch,024h,02Ch,001h,000h,000h ; movss	dword ptr [esp + 0x12c], xmm3
 db 00Fh,029h,084h,024h,0B0h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x1b0], xmm0
 db 0EBh,046h ; jmp	0x26a6 <vxgl_fuse_kernel+0x26a6>
 db 0F3h,00Fh,010h,006h ; movss	xmm0, dword ptr [esi]
 db 0F3h,00Fh,010h,04Ch,024h,024h ; movss	xmm1, dword ptr [esp + 0x24]
 db 0F3h,00Fh,059h,0F3h ; mulss	xmm6, xmm3
 db 0F3h,00Fh,059h,0C3h ; mulss	xmm0, xmm3
 db 0F3h,00Fh,059h,05Eh,008h ; mulss	xmm3, dword ptr [esi + 0x8]
 db 0F3h,00Fh,058h,0D6h ; addss	xmm2, xmm6
 db 0F3h,00Fh,058h,0C8h ; addss	xmm1, xmm0
 db 0F3h,00Fh,011h,04Ch,024h,024h ; movss	dword ptr [esp + 0x24], xmm1
 db 0F3h,00Fh,010h,04Ch,024h,02Ch ; movss	xmm1, dword ptr [esp + 0x2c]
 db 0F3h,00Fh,058h,0CBh ; addss	xmm1, xmm3
 db 0F3h,00Fh,011h,04Ch,024h,02Ch ; movss	dword ptr [esp + 0x2c], xmm1
 db 047h ; inc	edi
 db 081h,0C3h,098h,000h,000h,000h ; add	ebx, 0x98
 db 039h,07Ch,024h,018h ; cmp	dword ptr [esp + 0x18], edi
 db 00Fh,084h,02Ch,006h,000h,000h ; je	0x2cd2 <vxgl_fuse_kernel+0x2cd2>
 db 08Bh,00Bh ; mov	ecx, dword ptr [ebx]
 db 085h,0C9h ; test	ecx, ecx
 db 00Fh,084h,09Bh,000h,000h,000h ; je	0x274b <vxgl_fuse_kernel+0x274b>
 db 0F3h,00Fh,010h,073h,020h ; movss	xmm6, dword ptr [ebx + 0x20]
 db 0F3h,00Fh,010h,06Bh,024h ; movss	xmm5, dword ptr [ebx + 0x24]
 db 0F3h,00Fh,010h,07Bh,028h ; movss	xmm7, dword ptr [ebx + 0x28]
 db 08Bh,0B2h,0E8h,000h,000h,000h ; mov	esi, dword ptr [edx + 0xe8]
 db 0F3h,00Fh,05Ch,074h,024h,034h ; subss	xmm6, dword ptr [esp + 0x34]
 db 0F3h,00Fh,05Ch,06Ch,024h,04Ch ; subss	xmm5, dword ptr [esp + 0x4c]
 db 0F3h,00Fh,05Ch,07Ch,024h,06Ch ; subss	xmm7, dword ptr [esp + 0x6c]
 db 085h,0F6h ; test	esi, esi
 db 00Fh,028h,0C6h ; movaps	xmm0, xmm6
 db 00Fh,028h,0CDh ; movaps	xmm1, xmm5
 db 0F3h,00Fh,059h,0C6h ; mulss	xmm0, xmm6
 db 0F3h,00Fh,059h,0CDh ; mulss	xmm1, xmm5
 db 0F3h,00Fh,058h,0C8h ; addss	xmm1, xmm0
 db 00Fh,028h,0C7h ; movaps	xmm0, xmm7
 db 0F3h,00Fh,059h,0C7h ; mulss	xmm0, xmm7
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 074h,06Ch ; je	0x2764 <vxgl_fuse_kernel+0x2764>
 db 00Fh,02Eh,082h,01Ch,006h,000h,000h ; ucomiss	xmm0, dword ptr [edx + 0x61c]
 db 00Fh,086h,082h,000h,000h,000h ; jbe	0x2787 <vxgl_fuse_kernel+0x2787>
 db 00Fh,02Eh,082h,020h,006h,000h,000h ; ucomiss	xmm0, dword ptr [edx + 0x620]
 db 00Fh,086h,081h,000h,000h,000h ; jbe	0x2793 <vxgl_fuse_kernel+0x2793>
 db 0F3h,00Fh,010h,08Ah,024h,006h,000h,000h ; movss	xmm1, dword ptr [edx + 0x624]
 db 00Fh,02Eh,0C8h ; ucomiss	xmm1, xmm0
 db 076h,074h ; jbe	0x2793 <vxgl_fuse_kernel+0x2793>
 db 00Fh,028h,0D8h ; movaps	xmm3, xmm0
 db 0F3h,00Fh,010h,08Ah,00Ch,006h,000h,000h ; movss	xmm1, dword ptr [edx + 0x60c]
 db 0F3h,00Fh,052h,0D8h ; rsqrtss	xmm3, xmm0
 db 00Fh,028h,0E3h ; movaps	xmm4, xmm3
 db 0F3h,00Fh,059h,0E3h ; mulss	xmm4, xmm3
 db 0F3h,00Fh,059h,0E0h ; mulss	xmm4, xmm0
 db 0F3h,00Fh,05Ch,0CCh ; subss	xmm1, xmm4
 db 0F3h,00Fh,059h,0CBh ; mulss	xmm1, xmm3
 db 0F3h,00Fh,059h,08Ah,008h,006h,000h,000h ; mulss	xmm1, dword ptr [edx + 0x608]
 db 0EBh,05Bh ; jmp	0x27a6 <vxgl_fuse_kernel+0x27a6>
 db 0F3h,00Fh,010h,073h,008h ; movss	xmm6, dword ptr [ebx + 0x8]
 db 0F3h,00Fh,010h,06Bh,00Ch ; movss	xmm5, dword ptr [ebx + 0xc]
 db 0F3h,00Fh,010h,07Bh,010h ; movss	xmm7, dword ptr [ebx + 0x10]
 db 0F3h,00Fh,010h,05Bh,03Ch ; movss	xmm3, dword ptr [ebx + 0x3c]
 db 0E9h,0BCh,001h,000h,000h ; jmp	0x2920 <vxgl_fuse_kernel+0x2920>
 db 0F3h,00Fh,051h,0C0h ; sqrtss	xmm0, xmm0
 db 00Fh,057h,0C9h ; xorps	xmm1, xmm1
 db 0F3h,00Fh,05Ah,0C8h ; cvtss2sd	xmm1, xmm0
 db 066h,00Fh,02Eh,08Ah,050h,006h,000h,000h ; ucomisd	xmm1, qword ptr [edx + 0x650]
 db 076h,03Dh ; jbe	0x27b6 <vxgl_fuse_kernel+0x27b6>
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,008h ; movss	xmm1, dword ptr [eax]
 db 0F3h,00Fh,05Eh,0C8h ; divss	xmm1, xmm0
 db 0EBh,023h ; jmp	0x27aa <vxgl_fuse_kernel+0x27aa>
 db 0F3h,00Fh,011h,074h,024h,014h ; movss	dword ptr [esp + 0x14], xmm6
 db 0F3h,00Fh,051h,0C0h ; sqrtss	xmm0, xmm0
 db 0EBh,029h ; jmp	0x27bc <vxgl_fuse_kernel+0x27bc>
 db 00Fh,057h,0DBh ; xorps	xmm3, xmm3
 db 0F3h,00Fh,051h,0D8h ; sqrtss	xmm3, xmm0
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,008h ; movss	xmm1, dword ptr [eax]
 db 0F3h,00Fh,05Eh,0CBh ; divss	xmm1, xmm3
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,059h,0F1h ; mulss	xmm6, xmm1
 db 0F3h,00Fh,059h,0E9h ; mulss	xmm5, xmm1
 db 0F3h,00Fh,059h,0F9h ; mulss	xmm7, xmm1
 db 0F3h,00Fh,011h,074h,024h,014h ; movss	dword ptr [esp + 0x14], xmm6
 db 08Bh,084h,024h,0A0h,000h,000h,000h ; mov	eax, dword ptr [esp + 0xa0]
 db 0F3h,00Fh,010h,05Bh,044h ; movss	xmm3, dword ptr [ebx + 0x44]
 db 0F3h,00Fh,010h,04Bh,040h ; movss	xmm1, dword ptr [ebx + 0x40]
 db 0F3h,00Fh,010h,063h,048h ; movss	xmm4, dword ptr [ebx + 0x48]
 db 0F3h,00Fh,010h,030h ; movss	xmm6, dword ptr [eax]
 db 00Fh,02Eh,0DEh ; ucomiss	xmm3, xmm6
 db 075h,039h ; jne	0x2814 <vxgl_fuse_kernel+0x2814>
 db 07Ah,037h ; jp	0x2814 <vxgl_fuse_kernel+0x2814>
 db 00Fh,02Eh,0E6h ; ucomiss	xmm4, xmm6
 db 075h,032h ; jne	0x2814 <vxgl_fuse_kernel+0x2814>
 db 07Ah,030h ; jp	0x2814 <vxgl_fuse_kernel+0x2814>
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 00Fh,028h,0C1h ; movaps	xmm0, xmm1
 db 00Fh,028h,0F2h ; movaps	xmm6, xmm2
 db 0F3h,00Fh,010h,015h ; movss	xmm2, dword ptr [0x0]
 dd offset vxk_k+0 ; (the constant at .rodata.cst4+0)
 db 0F3h,00Fh,010h,018h ; movss	xmm3, dword ptr [eax]
 db 0F3h,00Fh,0C2h,0C3h,000h ; cmpeqss	xmm0, xmm3
 db 00Fh,028h,0E0h ; movaps	xmm4, xmm0
 db 00Fh,055h,0C1h ; andnps	xmm0, xmm1
 db 00Fh,054h,0E2h ; andps	xmm4, xmm2
 db 00Fh,028h,0D6h ; movaps	xmm2, xmm6
 db 00Fh,056h,0C4h ; orps	xmm0, xmm4
 db 0F3h,00Fh,05Eh,0D8h ; divss	xmm3, xmm0
 db 0EBh,065h ; jmp	0x2879 <vxgl_fuse_kernel+0x2879>
 db 0F3h,00Fh,059h,0E0h ; mulss	xmm4, xmm0
 db 085h,0F6h ; test	esi, esi
 db 0F3h,00Fh,058h,0DCh ; addss	xmm3, xmm4
 db 0F3h,00Fh,059h,0D8h ; mulss	xmm3, xmm0
 db 0F3h,00Fh,058h,0CBh ; addss	xmm1, xmm3
 db 074h,045h ; je	0x286d <vxgl_fuse_kernel+0x286d>
 db 00Fh,02Eh,08Ah,020h,006h,000h,000h ; ucomiss	xmm1, dword ptr [edx + 0x620]
 db 076h,00Dh ; jbe	0x283e <vxgl_fuse_kernel+0x283e>
 db 0F3h,00Fh,010h,082h,024h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x624]
 db 00Fh,02Eh,0C1h ; ucomiss	xmm0, xmm1
 db 077h,016h ; ja	0x2854 <vxgl_fuse_kernel+0x2854>
 db 0F3h,00Fh,010h,082h,028h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x628]
 db 00Fh,02Eh,0C1h ; ucomiss	xmm0, xmm1
 db 076h,022h ; jbe	0x286d <vxgl_fuse_kernel+0x286d>
 db 00Fh,02Eh,08Ah,02Ch,006h,000h,000h ; ucomiss	xmm1, dword ptr [edx + 0x62c]
 db 076h,019h ; jbe	0x286d <vxgl_fuse_kernel+0x286d>
 db 00Fh,028h,0D9h ; movaps	xmm3, xmm1
 db 0F3h,00Fh,053h,0D9h ; rcpss	xmm3, xmm1
 db 0F3h,00Fh,059h,0CBh ; mulss	xmm1, xmm3
 db 0F3h,00Fh,059h,0CBh ; mulss	xmm1, xmm3
 db 0F3h,00Fh,058h,0DBh ; addss	xmm3, xmm3
 db 0F3h,00Fh,05Ch,0D9h ; subss	xmm3, xmm1
 db 0EBh,00Ch ; jmp	0x2879 <vxgl_fuse_kernel+0x2879>
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,018h ; movss	xmm3, dword ptr [eax]
 db 0F3h,00Fh,05Eh,0D9h ; divss	xmm3, xmm1
 db 0F3h,00Fh,010h,074h,024h,014h ; movss	xmm6, dword ptr [esp + 0x14]
 db 083h,07Bh,004h,000h ; cmp	dword ptr [ebx + 0x4], 0x0
 db 00Fh,084h,097h,000h,000h,000h ; je	0x2920 <vxgl_fuse_kernel+0x2920>
 db 0F3h,00Fh,010h,043h,02Ch ; movss	xmm0, dword ptr [ebx + 0x2c]
 db 0F3h,00Fh,010h,04Bh,030h ; movss	xmm1, dword ptr [ebx + 0x30]
 db 0F3h,00Fh,010h,063h,034h ; movss	xmm4, dword ptr [ebx + 0x34]
 db 0F3h,00Fh,059h,0C6h ; mulss	xmm0, xmm6
 db 0F3h,00Fh,059h,0CDh ; mulss	xmm1, xmm5
 db 0F3h,00Fh,059h,0E7h ; mulss	xmm4, xmm7
 db 0F3h,00Fh,058h,0C8h ; addss	xmm1, xmm0
 db 0F3h,00Fh,010h,082h,038h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x638]
 db 0F3h,00Fh,058h,0E1h ; addss	xmm4, xmm1
 db 00Fh,057h,0C4h ; xorps	xmm0, xmm4
 db 00Fh,02Eh,043h,038h ; ucomiss	xmm0, dword ptr [ebx + 0x38]
 db 00Fh,082h,0D4h,0FDh,0FFh,0FFh ; jb	0x2695 <vxgl_fuse_kernel+0x2695>
 db 0F3h,00Fh,059h,082h,014h,006h,000h,000h ; mulss	xmm0, dword ptr [edx + 0x614]
 db 0B8h,0FFh,001h,000h,000h ; mov	eax, 0x1ff
 db 0F3h,00Fh,05Ah,0C0h ; cvtss2sd	xmm0, xmm0
 db 0F2h,00Fh,02Ch,0F0h ; cvttsd2si	esi, xmm0
 db 081h,0FEh,0FFh,001h,000h,000h ; cmp	esi, 0x1ff
 db 00Fh,04Dh,0F0h ; cmovge	esi, eax
 db 0B8h,000h,000h,000h,000h ; mov	eax, 0x0
 db 085h,0F6h ; test	esi, esi
 db 00Fh,04Eh,0F0h ; cmovle	esi, eax
 db 08Bh,083h,094h,000h,000h,000h ; mov	eax, dword ptr [ebx + 0x94]
 db 00Fh,057h,0C9h ; xorps	xmm1, xmm1
 db 0F2h,00Fh,02Ah,0CEh ; cvtsi2sd	xmm1, esi
 db 0F3h,00Fh,010h,064h,0F0h,004h ; movss	xmm4, dword ptr [eax + 8*esi + 0x4]
 db 0F3h,00Fh,05Ah,0E4h ; cvtss2sd	xmm4, xmm4
 db 0F2h,00Fh,05Ch,0C1h ; subsd	xmm0, xmm1
 db 0F3h,00Fh,010h,00Ch,0F0h ; movss	xmm1, dword ptr [eax + 8*esi]
 db 0F3h,00Fh,05Ah,0C9h ; cvtss2sd	xmm1, xmm1
 db 0F2h,00Fh,059h,0E0h ; mulsd	xmm4, xmm0
 db 0F2h,00Fh,058h,0E1h ; addsd	xmm4, xmm1
 db 00Fh,057h,0C0h ; xorps	xmm0, xmm0
 db 0F2h,00Fh,05Ah,0C4h ; cvtsd2ss	xmm0, xmm4
 db 0F3h,00Fh,059h,0D8h ; mulss	xmm3, xmm0
 db 066h,00Fh,07Eh,0D8h ; movd	eax, xmm3
 db 039h,082h,018h,006h,000h,000h ; cmp	dword ptr [edx + 0x618], eax
 db 00Fh,08Fh,065h,0FDh,0FFh,0FFh ; jg	0x2695 <vxgl_fuse_kernel+0x2695>
 db 08Bh,084h,024h,0D4h,000h,000h,000h ; mov	eax, dword ptr [esp + 0xd4]
 db 08Bh,0B4h,024h,08Ch,000h,000h,000h ; mov	esi, dword ptr [esp + 0x8c]
 db 0F3h,00Fh,011h,074h,024h,014h ; movss	dword ptr [esp + 0x14], xmm6
 db 0F3h,00Fh,010h,004h,006h ; movss	xmm0, dword ptr [esi + eax]
 db 0F3h,00Fh,010h,04Ch,006h,004h ; movss	xmm1, dword ptr [esi + eax + 0x4]
 db 0F3h,00Fh,010h,064h,006h,008h ; movss	xmm4, dword ptr [esi + eax + 0x8]
 db 08Bh,0B4h,0BCh,00Ch,002h,000h,000h ; mov	esi, dword ptr [esp + 4*edi + 0x20c]
 db 0F3h,00Fh,011h,084h,024h,0D8h,000h,000h,000h ; movss	dword ptr [esp + 0xd8], xmm0
 db 0F3h,00Fh,011h,08Ch,024h,0D0h,000h,000h,000h ; movss	dword ptr [esp + 0xd0], xmm1
 db 0F3h,00Fh,059h,0C6h ; mulss	xmm0, xmm6
 db 0F3h,00Fh,059h,0CDh ; mulss	xmm1, xmm5
 db 0F3h,00Fh,010h,076h,004h ; movss	xmm6, dword ptr [esi + 0x4]
 db 0F3h,00Fh,058h,0C8h ; addss	xmm1, xmm0
 db 00Fh,028h,0C4h ; movaps	xmm0, xmm4
 db 0F3h,00Fh,059h,0C7h ; mulss	xmm0, xmm7
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 066h,00Fh,07Eh,0C0h ; movd	eax, xmm0
 db 03Dh,001h,000h,000h,080h ; cmp	eax, 0x80000001
 db 00Fh,083h,0C7h,0FCh,0FFh,0FFh ; jae	0x2660 <vxgl_fuse_kernel+0x2660>
 db 08Bh,084h,0BCh,0ECh,001h,000h,000h ; mov	eax, dword ptr [esp + 4*edi + 0x1ec]
 db 0F3h,00Fh,011h,0A4h,024h,090h,000h,000h,000h ; movss	dword ptr [esp + 0x90], xmm4
 db 083h,0BAh,0ECh,000h,000h,000h,000h ; cmp	dword ptr [edx + 0xec], 0x0
 db 0F3h,00Fh,010h,048h,004h ; movss	xmm1, dword ptr [eax + 0x4]
 db 0F3h,00Fh,010h,020h ; movss	xmm4, dword ptr [eax]
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 0F3h,00Fh,059h,0E0h ; mulss	xmm4, xmm0
 db 0F3h,00Fh,059h,040h,008h ; mulss	xmm0, dword ptr [eax + 0x8]
 db 0F3h,00Fh,058h,026h ; addss	xmm4, dword ptr [esi]
 db 0F3h,00Fh,058h,046h,008h ; addss	xmm0, dword ptr [esi + 0x8]
 db 0F3h,00Fh,058h,0F1h ; addss	xmm6, xmm1
 db 00Fh,085h,0A2h,002h,000h,000h ; jne	0x2c7b <vxgl_fuse_kernel+0x2c7b>
 db 083h,0BAh,0E4h,000h,000h,000h,000h ; cmp	dword ptr [edx + 0xe4], 0x0
 db 0F3h,00Fh,011h,094h,024h,094h,000h,000h,000h ; movss	dword ptr [esp + 0x94], xmm2
 db 00Fh,084h,010h,001h,000h,000h ; je	0x2aff <vxgl_fuse_kernel+0x2aff>
 db 08Bh,084h,024h,0A0h,000h,000h,000h ; mov	eax, dword ptr [esp + 0xa0]
 db 0F3h,00Fh,010h,08Ch,024h,02Ch,001h,000h,000h ; movss	xmm1, dword ptr [esp + 0x12c]
 db 0F3h,00Fh,010h,010h ; movss	xmm2, dword ptr [eax]
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,0C2h,0CAh,004h ; cmpneqss	xmm1, xmm2
 db 0F3h,00Fh,011h,094h,024h,060h,001h,000h,000h ; movss	dword ptr [esp + 0x160], xmm2
 db 00Fh,028h,0D1h ; movaps	xmm2, xmm1
 db 00Fh,054h,094h,024h,0B0h,001h,000h,000h ; andps	xmm2, xmmword ptr [esp + 0x1b0]
 db 00Fh,029h,094h,024h,040h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x140], xmm2
 db 0F3h,00Fh,010h,015h ; movss	xmm2, dword ptr [0x0]
 dd offset vxk_k+0 ; (the constant at .rodata.cst4+0)
 db 00Fh,055h,0CAh ; andnps	xmm1, xmm2
 db 0F3h,00Fh,010h,010h ; movss	xmm2, dword ptr [eax]
 db 00Fh,056h,08Ch,024h,040h,001h,000h,000h ; orps	xmm1, xmmword ptr [esp + 0x140]
 db 0F3h,00Fh,011h,0A4h,024h,040h,001h,000h,000h ; movss	dword ptr [esp + 0x140], xmm4
 db 00Fh,028h,0E2h ; movaps	xmm4, xmm2
 db 0F3h,00Fh,011h,054h,024h,068h ; movss	dword ptr [esp + 0x68], xmm2
 db 0F3h,00Fh,010h,054h,024h,04Ch ; movss	xmm2, dword ptr [esp + 0x4c]
 db 0F3h,00Fh,05Eh,0E1h ; divss	xmm4, xmm1
 db 0F3h,00Fh,010h,04Ch,024h,034h ; movss	xmm1, dword ptr [esp + 0x34]
 db 0F3h,00Fh,059h,0D4h ; mulss	xmm2, xmm4
 db 0F3h,00Fh,059h,0CCh ; mulss	xmm1, xmm4
 db 0F3h,00Fh,059h,064h,024h,06Ch ; mulss	xmm4, dword ptr [esp + 0x6c]
 db 0F3h,00Fh,011h,094h,024h,080h,001h,000h,000h ; movss	dword ptr [esp + 0x180], xmm2
 db 0F3h,00Fh,010h,054h,024h,014h ; movss	xmm2, dword ptr [esp + 0x14]
 db 0F3h,00Fh,05Ch,0FCh ; subss	xmm7, xmm4
 db 0F3h,00Fh,05Ch,0D1h ; subss	xmm2, xmm1
 db 0F3h,00Fh,05Ch,0ACh,024h,080h,001h,000h,000h ; subss	xmm5, dword ptr [esp + 0x180]
 db 00Fh,028h,0CAh ; movaps	xmm1, xmm2
 db 00Fh,028h,0E5h ; movaps	xmm4, xmm5
 db 0F3h,00Fh,011h,054h,024h,014h ; movss	dword ptr [esp + 0x14], xmm2
 db 0F3h,00Fh,059h,0CAh ; mulss	xmm1, xmm2
 db 0F3h,00Fh,059h,0E5h ; mulss	xmm4, xmm5
 db 00Fh,028h,0D7h ; movaps	xmm2, xmm7
 db 0F3h,00Fh,059h,0D7h ; mulss	xmm2, xmm7
 db 0F3h,00Fh,058h,0E1h ; addss	xmm4, xmm1
 db 0F3h,00Fh,058h,0D4h ; addss	xmm2, xmm4
 db 0F3h,00Fh,010h,0A4h,024h,040h,001h,000h,000h ; movss	xmm4, dword ptr [esp + 0x140]
 db 00Fh,057h,0C9h ; xorps	xmm1, xmm1
 db 0F3h,00Fh,051h,0CAh ; sqrtss	xmm1, xmm2
 db 0F3h,00Fh,0C2h,094h,024h,060h,001h,000h,000h,004h ; cmpneqss	xmm2, dword ptr [esp + 0x160]
 db 00Fh,054h,0CAh ; andps	xmm1, xmm2
 db 00Fh,029h,08Ch,024h,060h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x160], xmm1
 db 0F3h,00Fh,010h,00Dh ; movss	xmm1, dword ptr [0x0]
 dd offset vxk_k+0 ; (the constant at .rodata.cst4+0)
 db 00Fh,055h,0D1h ; andnps	xmm2, xmm1
 db 0F3h,00Fh,010h,04Ch,024h,068h ; movss	xmm1, dword ptr [esp + 0x68]
 db 00Fh,056h,094h,024h,060h,001h,000h,000h ; orps	xmm2, xmmword ptr [esp + 0x160]
 db 0F3h,00Fh,05Eh,0CAh ; divss	xmm1, xmm2
 db 0F3h,00Fh,010h,054h,024h,014h ; movss	xmm2, dword ptr [esp + 0x14]
 db 0E9h,09Ah,000h,000h,000h ; jmp	0x2b99 <vxgl_fuse_kernel+0x2b99>
 db 085h,0C9h ; test	ecx, ecx
 db 00Fh,084h,0A9h,001h,000h,000h ; je	0x2cb0 <vxgl_fuse_kernel+0x2cb0>
 db 0F3h,00Fh,010h,04Ch,024h,014h ; movss	xmm1, dword ptr [esp + 0x14]
 db 0F3h,00Fh,058h,0AAh,008h,001h,000h,000h ; addss	xmm5, dword ptr [edx + 0x108]
 db 0F3h,00Fh,058h,0BAh,00Ch,001h,000h,000h ; addss	xmm7, dword ptr [edx + 0x10c]
 db 0F3h,00Fh,011h,0A4h,024h,040h,001h,000h,000h ; movss	dword ptr [esp + 0x140], xmm4
 db 0F3h,00Fh,058h,08Ah,004h,001h,000h,000h ; addss	xmm1, dword ptr [edx + 0x104]
 db 00Fh,028h,0D5h ; movaps	xmm2, xmm5
 db 00Fh,028h,0E7h ; movaps	xmm4, xmm7
 db 0F3h,00Fh,011h,04Ch,024h,014h ; movss	dword ptr [esp + 0x14], xmm1
 db 0F3h,00Fh,059h,0D5h ; mulss	xmm2, xmm5
 db 0F3h,00Fh,059h,0E7h ; mulss	xmm4, xmm7
 db 0F3h,00Fh,010h,04Ch,024h,014h ; movss	xmm1, dword ptr [esp + 0x14]
 db 0F3h,00Fh,059h,0C9h ; mulss	xmm1, xmm1
 db 0F3h,00Fh,058h,0D1h ; addss	xmm2, xmm1
 db 0F3h,00Fh,058h,0E2h ; addss	xmm4, xmm2
 db 0F3h,00Fh,010h,015h ; movss	xmm2, dword ptr [0x0]
 dd offset vxk_k+0 ; (the constant at .rodata.cst4+0)
 db 00Fh,057h,0C9h ; xorps	xmm1, xmm1
 db 0F3h,00Fh,051h,0CCh ; sqrtss	xmm1, xmm4
 db 0F3h,00Fh,0C2h,0A2h,034h,006h,000h,000h,004h ; cmpneqss	xmm4, dword ptr [edx + 0x634]
 db 00Fh,054h,0CCh ; andps	xmm1, xmm4
 db 00Fh,055h,0E2h ; andnps	xmm4, xmm2
 db 0F3h,00Fh,010h,092h,0FCh,005h,000h,000h ; movss	xmm2, dword ptr [edx + 0x5fc]
 db 00Fh,056h,0E1h ; orps	xmm4, xmm1
 db 00Fh,028h,0CAh ; movaps	xmm1, xmm2
 db 0F3h,00Fh,011h,054h,024h,068h ; movss	dword ptr [esp + 0x68], xmm2
 db 0F3h,00Fh,010h,054h,024h,014h ; movss	xmm2, dword ptr [esp + 0x14]
 db 0F3h,00Fh,05Eh,0CCh ; divss	xmm1, xmm4
 db 0F3h,00Fh,010h,0A4h,024h,040h,001h,000h,000h ; movss	xmm4, dword ptr [esp + 0x140]
 db 0F3h,00Fh,059h,0D1h ; mulss	xmm2, xmm1
 db 0F3h,00Fh,059h,0E9h ; mulss	xmm5, xmm1
 db 0F3h,00Fh,059h,0CFh ; mulss	xmm1, xmm7
 db 0F3h,00Fh,010h,0BCh,024h,0D8h,000h,000h,000h ; movss	xmm7, dword ptr [esp + 0xd8]
 db 0F3h,00Fh,059h,0FAh ; mulss	xmm7, xmm2
 db 0F3h,00Fh,010h,094h,024h,0D0h,000h,000h,000h ; movss	xmm2, dword ptr [esp + 0xd0]
 db 0F3h,00Fh,059h,0D5h ; mulss	xmm2, xmm5
 db 0F3h,00Fh,058h,0D7h ; addss	xmm2, xmm7
 db 0F3h,00Fh,010h,0BCh,024h,090h,000h,000h,000h ; movss	xmm7, dword ptr [esp + 0x90]
 db 0F3h,00Fh,059h,0F9h ; mulss	xmm7, xmm1
 db 0F3h,00Fh,058h,0FAh ; addss	xmm7, xmm2
 db 0F3h,00Fh,010h,054h,024h,068h ; movss	xmm2, dword ptr [esp + 0x68]
 db 0F3h,00Fh,059h,0FAh ; mulss	xmm7, xmm2
 db 066h,00Fh,07Eh,0F8h ; movd	eax, xmm7
 db 085h,0C0h ; test	eax, eax
 db 00Fh,08Eh,088h,000h,000h,000h ; jle	0x2c72 <vxgl_fuse_kernel+0x2c72>
 db 0F3h,00Fh,010h,08Ah,010h,006h,000h,000h ; movss	xmm1, dword ptr [edx + 0x610]
 db 08Bh,08Ch,0BCh,0CCh,001h,000h,000h ; mov	ecx, dword ptr [esp + 4*edi + 0x1cc]
 db 0F3h,00Fh,059h,0CFh ; mulss	xmm1, xmm7
 db 0F3h,00Fh,02Ch,0F1h ; cvttss2si	esi, xmm1
 db 081h,0FEh,0FFh,000h,000h,000h ; cmp	esi, 0xff
 db 075h,010h ; jne	0x2c19 <vxgl_fuse_kernel+0x2c19>
 db 00Fh,02Eh,0D7h ; ucomiss	xmm2, xmm7
 db 00Fh,085h,029h,042h,000h,000h ; jne	0x6e3b <vxgl_fuse_kernel+0x6e3b>
 db 07Bh,039h ; jnp	0x2c4d <vxgl_fuse_kernel+0x2c4d>
 db 0E9h,022h,042h,000h,000h ; jmp	0x6e3b <vxgl_fuse_kernel+0x6e3b>
 db 00Fh,083h,01Ch,042h,000h,000h ; jae	0x6e3b <vxgl_fuse_kernel+0x6e3b>
 db 00Fh,057h,0EDh ; xorps	xmm5, xmm5
 db 0F3h,00Fh,02Ah,0EEh ; cvtsi2ss	xmm5, esi
 db 08Bh,082h,038h,001h,000h,000h ; mov	eax, dword ptr [edx + 0x138]
 db 00Fh,028h,0FCh ; movaps	xmm7, xmm4
 db 0F3h,00Fh,010h,024h,0B0h ; movss	xmm4, dword ptr [eax + 4*esi]
 db 0F3h,00Fh,010h,054h,0B0h,004h ; movss	xmm2, dword ptr [eax + 4*esi + 0x4]
 db 0F3h,00Fh,05Ch,0D4h ; subss	xmm2, xmm4
 db 0F3h,00Fh,05Ch,0CDh ; subss	xmm1, xmm5
 db 0F3h,00Fh,059h,0D1h ; mulss	xmm2, xmm1
 db 0F3h,00Fh,058h,0D4h ; addss	xmm2, xmm4
 db 00Fh,028h,0E7h ; movaps	xmm4, xmm7
 db 0F3h,00Fh,010h,009h ; movss	xmm1, dword ptr [ecx]
 db 00Fh,028h,0EAh ; movaps	xmm5, xmm2
 db 0F3h,00Fh,010h,079h,004h ; movss	xmm7, dword ptr [ecx + 0x4]
 db 0F3h,00Fh,059h,0FDh ; mulss	xmm7, xmm5
 db 0F3h,00Fh,059h,0CAh ; mulss	xmm1, xmm2
 db 0F3h,00Fh,059h,069h,008h ; mulss	xmm5, dword ptr [ecx + 0x8]
 db 0F3h,00Fh,058h,0E1h ; addss	xmm4, xmm1
 db 0F3h,00Fh,058h,0F7h ; addss	xmm6, xmm7
 db 0F3h,00Fh,058h,0C5h ; addss	xmm0, xmm5
 db 0F3h,00Fh,010h,094h,024h,094h,000h,000h,000h ; movss	xmm2, dword ptr [esp + 0x94]
 db 0F3h,00Fh,059h,0F3h ; mulss	xmm6, xmm3
 db 0F3h,00Fh,059h,0E3h ; mulss	xmm4, xmm3
 db 0F3h,00Fh,059h,0C3h ; mulss	xmm0, xmm3
 db 0F3h,00Fh,010h,04Ch,024h,024h ; movss	xmm1, dword ptr [esp + 0x24]
 db 0F3h,00Fh,010h,05Ch,024h,02Ch ; movss	xmm3, dword ptr [esp + 0x2c]
 db 0F3h,00Fh,058h,0CCh ; addss	xmm1, xmm4
 db 0F3h,00Fh,058h,0D6h ; addss	xmm2, xmm6
 db 0F3h,00Fh,058h,0D8h ; addss	xmm3, xmm0
 db 0F3h,00Fh,011h,04Ch,024h,024h ; movss	dword ptr [esp + 0x24], xmm1
 db 0F3h,00Fh,011h,05Ch,024h,02Ch ; movss	dword ptr [esp + 0x2c], xmm3
 db 0E9h,0E5h,0F9h,0FFh,0FFh ; jmp	0x2695 <vxgl_fuse_kernel+0x2695>
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,053h,014h ; movss	xmm2, dword ptr [ebx + 0x14]
 db 0F3h,00Fh,010h,06Bh,018h ; movss	xmm5, dword ptr [ebx + 0x18]
 db 0F3h,00Fh,010h,008h ; movss	xmm1, dword ptr [eax]
 db 0F3h,00Fh,011h,04Ch,024h,068h ; movss	dword ptr [esp + 0x68], xmm1
 db 0F3h,00Fh,010h,04Bh,01Ch ; movss	xmm1, dword ptr [ebx + 0x1c]
 db 0E9h,0D3h,0FEh,0FFh,0FFh ; jmp	0x2ba5 <vxgl_fuse_kernel+0x2ba5>
 db 0F3h,00Fh,010h,064h,024h,038h ; movss	xmm4, dword ptr [esp + 0x38]
 db 066h,00Fh,06Eh,07Ch,024h,02Ch ; movd	xmm7, dword ptr [esp + 0x2c]
 db 0F3h,00Fh,010h,05Ch,024h,030h ; movss	xmm3, dword ptr [esp + 0x30]
 db 00Fh,028h,0F2h ; movaps	xmm6, xmm2
 db 066h,00Fh,06Eh,06Ch,024h,024h ; movd	xmm5, dword ptr [esp + 0x24]
 db 00Fh,028h,0CCh ; movaps	xmm1, xmm4
 db 00Fh,028h,0C4h ; movaps	xmm0, xmm4
 db 066h,00Fh,07Eh,0FBh ; movd	ebx, xmm7
 db 066h,00Fh,07Eh,0F7h ; movd	edi, xmm6
 db 066h,00Fh,07Eh,0E9h ; movd	ecx, xmm5
 db 0F3h,00Fh,059h,0CFh ; mulss	xmm1, xmm7
 db 0F3h,00Fh,059h,0C2h ; mulss	xmm0, xmm2
 db 00Fh,028h,0D4h ; movaps	xmm2, xmm4
 db 0F3h,00Fh,010h,0BCh,024h,070h,001h,000h,000h ; movss	xmm7, dword ptr [esp + 0x170]
 db 0F3h,00Fh,059h,0D5h ; mulss	xmm2, xmm5
 db 081h,0FBh,000h,000h,07Fh,03Fh ; cmp	ebx, 0x3f7f0000
 db 089h,04Ch,024h,014h ; mov	dword ptr [esp + 0x14], ecx
 db 0F3h,00Fh,058h,0CBh ; addss	xmm1, xmm3
 db 0F3h,00Fh,058h,0C3h ; addss	xmm0, xmm3
 db 0F3h,00Fh,058h,0D3h ; addss	xmm2, xmm3
 db 066h,00Fh,07Eh,0C8h ; movd	eax, xmm1
 db 00Fh,028h,0CCh ; movaps	xmm1, xmm4
 db 066h,00Fh,07Eh,0C6h ; movd	esi, xmm0
 db 0F3h,00Fh,059h,0CFh ; mulss	xmm1, xmm7
 db 0F3h,00Fh,011h,054h,024h,018h ; movss	dword ptr [esp + 0x18], xmm2
 db 00Fh,0B6h,0D0h ; movzx	edx, al
 db 0B8h,0FFh,000h,000h,000h ; mov	eax, 0xff
 db 00Fh,04Dh,0D0h ; cmovge	edx, eax
 db 085h,0DBh ; test	ebx, ebx
 db 0BBh,000h,000h,000h,000h ; mov	ebx, 0x0
 db 0B8h,000h,0FFh,000h,000h ; mov	eax, 0xff00
 db 0F3h,00Fh,058h,0CBh ; addss	xmm1, xmm3
 db 00Fh,048h,0D3h ; cmovs	edx, ebx
 db 0C1h,0E6h,008h ; shl	esi, 0x8
 db 081h,0FFh,000h,000h,07Fh,03Fh ; cmp	edi, 0x3f7f0000
 db 00Fh,0B7h,0F6h ; movzx	esi, si
 db 00Fh,04Dh,0F0h ; cmovge	esi, eax
 db 085h,0FFh ; test	edi, edi
 db 00Fh,0B6h,07Ch,024h,018h ; movzx	edi, byte ptr [esp + 0x18]
 db 00Fh,048h,0F3h ; cmovs	esi, ebx
 db 0C1h,0E7h,010h ; shl	edi, 0x10
 db 0BBh,000h,000h,0FFh,000h ; mov	ebx, 0xff0000
 db 081h,0F9h,000h,000h,07Fh,03Fh ; cmp	ecx, 0x3f7f0000
 db 066h,00Fh,07Eh,0F9h ; movd	ecx, xmm7
 db 066h,00Fh,07Eh,0C8h ; movd	eax, xmm1
 db 00Fh,04Dh,0FBh ; cmovge	edi, ebx
 db 083h,07Ch,024h,014h,000h ; cmp	dword ptr [esp + 0x14], 0x0
 db 0BBh,000h,000h,000h,000h ; mov	ebx, 0x0
 db 00Fh,048h,0FBh ; cmovs	edi, ebx
 db 0BBh,000h,000h,000h,0FFh ; mov	ebx, 0xff000000
 db 0C1h,0E0h,018h ; shl	eax, 0x18
 db 081h,0F9h,000h,000h,07Fh,03Fh ; cmp	ecx, 0x3f7f0000
 db 00Fh,04Dh,0C3h ; cmovge	eax, ebx
 db 085h,0C9h ; test	ecx, ecx
 db 0BBh,000h,000h,000h,000h ; mov	ebx, 0x0
 db 08Bh,04Ch,024h,010h ; mov	ecx, dword ptr [esp + 0x10]
 db 00Fh,048h,0C3h ; cmovs	eax, ebx
 db 00Fh,0AFh,04Ch,024h,058h ; imul	ecx, dword ptr [esp + 0x58]
 db 08Bh,05Ch,024h,054h ; mov	ebx, dword ptr [esp + 0x54]
 db 009h,0D0h ; or	eax, edx
 db 08Bh,054h,024h,00Ch ; mov	edx, dword ptr [esp + 0xc]
 db 009h,0F0h ; or	eax, esi
 db 009h,0F8h ; or	eax, edi
 db 080h,0BCh,024h,0CCh,000h,000h,000h,000h ; cmp	byte ptr [esp + 0xcc], 0x0
 db 0F3h,00Fh,010h,004h,00Bh ; movss	xmm0, dword ptr [ebx + ecx]
 db 0F3h,00Fh,059h,084h,024h,030h,001h,000h,000h ; mulss	xmm0, dword ptr [esp + 0x130]
 db 0F3h,00Fh,058h,084h,024h,010h,001h,000h,000h ; addss	xmm0, dword ptr [esp + 0x110]
 db 0F3h,00Fh,011h,002h ; movss	dword ptr [edx], xmm0
 db 00Fh,084h,0C2h,000h,000h,000h ; je	0x2ebc <vxgl_fuse_kernel+0x2ebc>
 db 0F3h,00Fh,010h,044h,00Bh,004h ; movss	xmm0, dword ptr [ebx + ecx + 0x4]
 db 083h,07Ch,024h,060h,000h ; cmp	dword ptr [esp + 0x60], 0x0
 db 08Bh,07Ch,024h,010h ; mov	edi, dword ptr [esp + 0x10]
 db 0F3h,00Fh,059h,084h,024h,0F0h,000h,000h,000h ; mulss	xmm0, dword ptr [esp + 0xf0]
 db 0F3h,00Fh,058h,084h,024h,0B0h,000h,000h,000h ; addss	xmm0, dword ptr [esp + 0xb0]
 db 0F3h,00Fh,011h,042h,004h ; movss	dword ptr [edx + 0x4], xmm0
 db 0F3h,00Fh,010h,044h,00Bh,008h ; movss	xmm0, dword ptr [ebx + ecx + 0x8]
 db 0F3h,00Fh,059h,084h,024h,0E0h,000h,000h,000h ; mulss	xmm0, dword ptr [esp + 0xe0]
 db 0F3h,00Fh,058h,044h,024h,070h ; addss	xmm0, dword ptr [esp + 0x70]
 db 0F3h,00Fh,011h,042h,008h ; movss	dword ptr [edx + 0x8], xmm0
 db 0F3h,00Fh,010h,044h,00Bh,00Ch ; movss	xmm0, dword ptr [ebx + ecx + 0xc]
 db 08Bh,04Ch,024h,020h ; mov	ecx, dword ptr [esp + 0x20]
 db 08Bh,05Ch,024h,028h ; mov	ebx, dword ptr [esp + 0x28]
 db 0F3h,00Fh,011h,042h,00Ch ; movss	dword ptr [edx + 0xc], xmm0
 db 089h,042h,010h ; mov	dword ptr [edx + 0x10], eax
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 00Fh,084h,096h,003h,000h,000h ; je	0x31ef <vxgl_fuse_kernel+0x31ef>
 db 08Bh,082h,0A8h,000h,000h,000h ; mov	eax, dword ptr [edx + 0xa8]
 db 08Bh,08Ah,0A4h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xa4]
 db 00Fh,0AFh,0C7h ; imul	eax, edi
 db 083h,0BAh,0A0h,000h,000h,000h,000h ; cmp	dword ptr [edx + 0xa0], 0x0
 db 00Fh,084h,016h,002h,000h,000h ; je	0x308b <vxgl_fuse_kernel+0x308b>
 db 0F3h,00Fh,010h,00Ch,001h ; movss	xmm1, dword ptr [ecx + eax]
 db 0F3h,00Fh,010h,044h,001h,004h ; movss	xmm0, dword ptr [ecx + eax + 0x4]
 db 0F3h,00Fh,059h,08Ah,0B0h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb0]
 db 0F3h,00Fh,059h,082h,0B4h,000h,000h,000h ; mulss	xmm0, dword ptr [edx + 0xb4]
 db 08Bh,092h,0ACh,000h,000h,000h ; mov	edx, dword ptr [edx + 0xac]
 db 083h,0FAh,003h ; cmp	edx, 0x3
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 00Fh,084h,014h,002h,000h,000h ; je	0x30b7 <vxgl_fuse_kernel+0x30b7>
 db 083h,0FAh,002h ; cmp	edx, 0x2
 db 00Fh,085h,02Ah,002h,000h,000h ; jne	0x30d6 <vxgl_fuse_kernel+0x30d6>
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,058h,082h,0BCh,000h,000h,000h ; addss	xmm0, dword ptr [edx + 0xbc]
 db 0E9h,041h,002h,000h,000h ; jmp	0x30fd <vxgl_fuse_kernel+0x30fd>
 db 08Bh,094h,024h,0DCh,000h,000h,000h ; mov	edx, dword ptr [esp + 0xdc]
 db 08Bh,074h,024h,020h ; mov	esi, dword ptr [esp + 0x20]
 db 08Bh,05Ch,024h,028h ; mov	ebx, dword ptr [esp + 0x28]
 db 083h,0FAh,004h ; cmp	edx, 0x4
 db 072h,04Ah ; jb	0x2f1a <vxgl_fuse_kernel+0x2f1a>
 db 08Bh,054h,024h,054h ; mov	edx, dword ptr [esp + 0x54]
 db 08Bh,07Ch,024h,00Ch ; mov	edi, dword ptr [esp + 0xc]
 db 0F3h,00Fh,010h,044h,00Ah,004h ; movss	xmm0, dword ptr [edx + ecx + 0x4]
 db 0F3h,00Fh,059h,084h,024h,0F0h,000h,000h,000h ; mulss	xmm0, dword ptr [esp + 0xf0]
 db 0F3h,00Fh,058h,084h,024h,0B0h,000h,000h,000h ; addss	xmm0, dword ptr [esp + 0xb0]
 db 0F3h,00Fh,011h,047h,004h ; movss	dword ptr [edi + 0x4], xmm0
 db 0F3h,00Fh,010h,044h,00Ah,008h ; movss	xmm0, dword ptr [edx + ecx + 0x8]
 db 0F3h,00Fh,059h,084h,024h,0E0h,000h,000h,000h ; mulss	xmm0, dword ptr [esp + 0xe0]
 db 0F3h,00Fh,058h,044h,024h,070h ; addss	xmm0, dword ptr [esp + 0x70]
 db 0F3h,00Fh,011h,047h,008h ; movss	dword ptr [edi + 0x8], xmm0
 db 0F3h,00Fh,010h,044h,00Ah,00Ch ; movss	xmm0, dword ptr [edx + ecx + 0xc]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0EBh,07Eh ; jmp	0x2f98 <vxgl_fuse_kernel+0x2f98>
 db 083h,0FAh,001h ; cmp	edx, 0x1
 db 076h,055h ; jbe	0x2f74 <vxgl_fuse_kernel+0x2f74>
 db 08Bh,07Ch,024h,054h ; mov	edi, dword ptr [esp + 0x54]
 db 083h,0FAh,003h ; cmp	edx, 0x3
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,010h,044h,00Fh,004h ; movss	xmm0, dword ptr [edi + ecx + 0x4]
 db 08Bh,07Ch,024h,00Ch ; mov	edi, dword ptr [esp + 0xc]
 db 0F3h,00Fh,059h,084h,024h,0F0h,000h,000h,000h ; mulss	xmm0, dword ptr [esp + 0xf0]
 db 0F3h,00Fh,058h,084h,024h,0B0h,000h,000h,000h ; addss	xmm0, dword ptr [esp + 0xb0]
 db 0F3h,00Fh,011h,047h,004h ; movss	dword ptr [edi + 0x4], xmm0
 db 00Fh,028h,044h,024h,070h ; movaps	xmm0, xmmword ptr [esp + 0x70]
 db 075h,03Ch ; jne	0x2f8d <vxgl_fuse_kernel+0x2f8d>
 db 089h,0F3h ; mov	ebx, esi
 db 08Bh,074h,024h,054h ; mov	esi, dword ptr [esp + 0x54]
 db 0F3h,00Fh,010h,044h,00Eh,008h ; movss	xmm0, dword ptr [esi + ecx + 0x8]
 db 089h,0DEh ; mov	esi, ebx
 db 08Bh,05Ch,024h,028h ; mov	ebx, dword ptr [esp + 0x28]
 db 0F3h,00Fh,059h,084h,024h,0E0h,000h,000h,000h ; mulss	xmm0, dword ptr [esp + 0xe0]
 db 0F3h,00Fh,058h,044h,024h,070h ; addss	xmm0, dword ptr [esp + 0x70]
 db 0EBh,019h ; jmp	0x2f8d <vxgl_fuse_kernel+0x2f8d>
 db 00Fh,028h,084h,024h,0B0h,000h,000h,000h ; movaps	xmm0, xmmword ptr [esp + 0xb0]
 db 08Bh,07Ch,024h,00Ch ; mov	edi, dword ptr [esp + 0xc]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,011h,047h,004h ; movss	dword ptr [edi + 0x4], xmm0
 db 00Fh,028h,044h,024h,070h ; movaps	xmm0, xmmword ptr [esp + 0x70]
 db 0F3h,00Fh,011h,047h,008h ; movss	dword ptr [edi + 0x8], xmm0
 db 0F3h,00Fh,010h,044h,024h,048h ; movss	xmm0, dword ptr [esp + 0x48]
 db 083h,07Ch,024h,050h,000h ; cmp	dword ptr [esp + 0x50], 0x0
 db 0F3h,00Fh,011h,047h,00Ch ; movss	dword ptr [edi + 0xc], xmm0
 db 089h,047h,010h ; mov	dword ptr [edi + 0x10], eax
 db 074h,072h ; je	0x3019 <vxgl_fuse_kernel+0x3019>
 db 083h,07Ch,024h,060h,000h ; cmp	dword ptr [esp + 0x60], 0x0
 db 08Bh,07Ch,024h,010h ; mov	edi, dword ptr [esp + 0x10]
 db 00Fh,084h,0DCh,000h,000h,000h ; je	0x3092 <vxgl_fuse_kernel+0x3092>
 db 08Bh,082h,0A8h,000h,000h,000h ; mov	eax, dword ptr [edx + 0xa8]
 db 08Bh,08Ah,0A4h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xa4]
 db 00Fh,0AFh,0C7h ; imul	eax, edi
 db 083h,0BAh,0A0h,000h,000h,000h,000h ; cmp	dword ptr [edx + 0xa0], 0x0
 db 00Fh,084h,0DBh,000h,000h,000h ; je	0x30ad <vxgl_fuse_kernel+0x30ad>
 db 0F3h,00Fh,010h,00Ch,001h ; movss	xmm1, dword ptr [ecx + eax]
 db 0F3h,00Fh,010h,044h,001h,004h ; movss	xmm0, dword ptr [ecx + eax + 0x4]
 db 0F3h,00Fh,059h,08Ah,0B0h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb0]
 db 0F3h,00Fh,059h,082h,0B4h,000h,000h,000h ; mulss	xmm0, dword ptr [edx + 0xb4]
 db 08Bh,092h,0ACh,000h,000h,000h ; mov	edx, dword ptr [edx + 0xac]
 db 083h,0FAh,003h ; cmp	edx, 0x3
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 00Fh,084h,04Bh,002h,000h,000h ; je	0x324b <vxgl_fuse_kernel+0x324b>
 db 083h,0FAh,002h ; cmp	edx, 0x2
 db 00Fh,085h,061h,002h,000h,000h ; jne	0x326a <vxgl_fuse_kernel+0x326a>
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,058h,082h,0BCh,000h,000h,000h ; addss	xmm0, dword ptr [edx + 0xbc]
 db 0E9h,078h,002h,000h,000h ; jmp	0x3291 <vxgl_fuse_kernel+0x3291>
 db 083h,07Ch,024h,060h,000h ; cmp	dword ptr [esp + 0x60], 0x0
 db 08Bh,07Ch,024h,010h ; mov	edi, dword ptr [esp + 0x10]
 db 00Fh,084h,064h,003h,000h,000h ; je	0x338c <vxgl_fuse_kernel+0x338c>
 db 08Bh,082h,0A8h,000h,000h,000h ; mov	eax, dword ptr [edx + 0xa8]
 db 08Bh,08Ah,0A4h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xa4]
 db 00Fh,0AFh,0C7h ; imul	eax, edi
 db 083h,0BAh,0A0h,000h,000h,000h,000h ; cmp	dword ptr [edx + 0xa0], 0x0
 db 00Fh,084h,0FDh,001h,000h,000h ; je	0x3241 <vxgl_fuse_kernel+0x3241>
 db 0F3h,00Fh,010h,00Ch,001h ; movss	xmm1, dword ptr [ecx + eax]
 db 0F3h,00Fh,010h,044h,001h,004h ; movss	xmm0, dword ptr [ecx + eax + 0x4]
 db 0F3h,00Fh,059h,08Ah,0B0h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb0]
 db 0F3h,00Fh,059h,082h,0B4h,000h,000h,000h ; mulss	xmm0, dword ptr [edx + 0xb4]
 db 08Bh,092h,0ACh,000h,000h,000h ; mov	edx, dword ptr [edx + 0xac]
 db 083h,0FAh,003h ; cmp	edx, 0x3
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 00Fh,084h,099h,003h,000h,000h ; je	0x340b <vxgl_fuse_kernel+0x340b>
 db 083h,0FAh,002h ; cmp	edx, 0x2
 db 00Fh,085h,0AFh,003h,000h,000h ; jne	0x342a <vxgl_fuse_kernel+0x342a>
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,058h,082h,0BCh,000h,000h,000h ; addss	xmm0, dword ptr [edx + 0xbc]
 db 0E9h,0C6h,003h,000h,000h ; jmp	0x3451 <vxgl_fuse_kernel+0x3451>
 db 0F3h,00Fh,010h,004h,001h ; movss	xmm0, dword ptr [ecx + eax]
 db 0EBh,06Bh ; jmp	0x30fd <vxgl_fuse_kernel+0x30fd>
 db 08Bh,044h,024h,00Ch ; mov	eax, dword ptr [esp + 0xc]
 db 066h,0C7h,040h,014h,000h,000h ; mov	word ptr [eax + 0x14], 0x0
 db 0C6h,040h,016h,000h ; mov	byte ptr [eax + 0x16], 0x0
 db 085h,0DBh ; test	ebx, ebx
 db 00Fh,085h,0ECh,002h,000h,000h ; jne	0x3394 <vxgl_fuse_kernel+0x3394>
 db 0E9h,0FEh,0F2h,0FFh,0FFh ; jmp	0x23ab <vxgl_fuse_kernel+0x23ab>
 db 0F3h,00Fh,010h,004h,001h ; movss	xmm0, dword ptr [ecx + eax]
 db 0E9h,0DAh,001h,000h,000h ; jmp	0x3291 <vxgl_fuse_kernel+0x3291>
 db 0F3h,00Fh,010h,04Ch,001h,008h ; movss	xmm1, dword ptr [ecx + eax + 0x8]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,059h,08Ah,0B8h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb8]
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,058h,082h,0BCh,000h,000h,000h ; addss	xmm0, dword ptr [edx + 0xbc]
 db 0EBh,027h ; jmp	0x30fd <vxgl_fuse_kernel+0x30fd>
 db 0F3h,00Fh,010h,04Ch,001h,008h ; movss	xmm1, dword ptr [ecx + eax + 0x8]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,010h,054h,001h,00Ch ; movss	xmm2, dword ptr [ecx + eax + 0xc]
 db 0F3h,00Fh,059h,08Ah,0B8h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb8]
 db 0F3h,00Fh,059h,092h,0BCh,000h,000h,000h ; mulss	xmm2, dword ptr [edx + 0xbc]
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,058h,0C2h ; addss	xmm0, xmm2
 db 0F3h,00Fh,010h,08Ah,03Ch,006h,000h,000h ; movss	xmm1, dword ptr [edx + 0x63c]
 db 08Bh,082h,09Ch,000h,000h,000h ; mov	eax, dword ptr [edx + 0x9c]
 db 083h,0F8h,002h ; cmp	eax, 0x2
 db 00Fh,054h,0C8h ; andps	xmm1, xmm0
 db 074h,034h ; je	0x3147 <vxgl_fuse_kernel+0x3147>
 db 083h,0F8h,001h ; cmp	eax, 0x1
 db 075h,039h ; jne	0x3151 <vxgl_fuse_kernel+0x3151>
 db 0F3h,00Fh,010h,092h,0C0h,000h,000h,000h ; movss	xmm2, dword ptr [edx + 0xc0]
 db 0F3h,00Fh,010h,082h,034h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x634]
 db 0F3h,00Fh,05Ch,0D1h ; subss	xmm2, xmm1
 db 0F3h,00Fh,059h,092h,0C4h,000h,000h,000h ; mulss	xmm2, dword ptr [edx + 0xc4]
 db 00Fh,02Eh,0C2h ; ucomiss	xmm0, xmm2
 db 077h,07Bh ; ja	0x31b4 <vxgl_fuse_kernel+0x31b4>
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,000h ; movss	xmm0, dword ptr [eax]
 db 0F3h,00Fh,05Dh,0C2h ; minss	xmm0, xmm2
 db 0EBh,06Dh ; jmp	0x31b4 <vxgl_fuse_kernel+0x31b4>
 db 0F3h,00Fh,010h,082h,0C4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xc4]
 db 0EBh,00Ch ; jmp	0x315d <vxgl_fuse_kernel+0x315d>
 db 0F3h,00Fh,010h,082h,0C4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xc4]
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 00Fh,057h,0C0h ; xorps	xmm0, xmm0
 db 0F3h,00Fh,05Ah,0C1h ; cvtss2sd	xmm0, xmm1
 db 0F2h,00Fh,059h,082h,040h,006h,000h,000h ; mulsd	xmm0, qword ptr [edx + 0x640]
 db 00Fh,057h,0C9h ; xorps	xmm1, xmm1
 db 0F2h,00Fh,05Ah,0C8h ; cvtsd2ss	xmm1, xmm0
 db 0F3h,00Fh,02Ch,0C1h ; cvttss2si	eax, xmm1
 db 03Dh,0FFh,000h,000h,000h ; cmp	eax, 0xff
 db 072h,00Ah ; jb	0x318c <vxgl_fuse_kernel+0x318c>
 db 0F3h,00Fh,010h,082h,030h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x630]
 db 0EBh,028h ; jmp	0x31b4 <vxgl_fuse_kernel+0x31b4>
 db 00Fh,057h,0D2h ; xorps	xmm2, xmm2
 db 0F3h,00Fh,02Ah,0D0h ; cvtsi2ss	xmm2, eax
 db 08Bh,08Ah,0C8h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xc8]
 db 0F3h,00Fh,010h,01Ch,081h ; movss	xmm3, dword ptr [ecx + 4*eax]
 db 0F3h,00Fh,010h,044h,081h,004h ; movss	xmm0, dword ptr [ecx + 4*eax + 0x4]
 db 0F3h,00Fh,05Ch,0C3h ; subss	xmm0, xmm3
 db 0F3h,00Fh,05Ch,0CAh ; subss	xmm1, xmm2
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,058h,0C3h ; addss	xmm0, xmm3
 db 0F3h,00Fh,010h,04Ch,024h,038h ; movss	xmm1, dword ptr [esp + 0x38]
 db 066h,00Fh,07Eh,0C1h ; movd	ecx, xmm0
 db 0BEh,0FFh,000h,000h,000h ; mov	esi, 0xff
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 0F3h,00Fh,058h,04Ch,024h,030h ; addss	xmm1, dword ptr [esp + 0x30]
 db 081h,0F9h,000h,000h,07Fh,03Fh ; cmp	ecx, 0x3f7f0000
 db 066h,00Fh,07Eh,0C8h ; movd	eax, xmm1
 db 00Fh,04Dh,0C6h ; cmovge	eax, esi
 db 085h,0C9h ; test	ecx, ecx
 db 0B9h,000h,000h,000h,000h ; mov	ecx, 0x0
 db 00Fh,048h,0C1h ; cmovs	eax, ecx
 db 08Bh,04Ch,024h,00Ch ; mov	ecx, dword ptr [esp + 0xc]
 db 088h,041h,017h ; mov	byte ptr [ecx + 0x17], al
 db 08Bh,04Ch,024h,020h ; mov	ecx, dword ptr [esp + 0x20]
 db 085h,0DBh ; test	ebx, ebx
 db 00Fh,084h,0B4h,0F1h,0FFh,0FFh ; je	0x23ab <vxgl_fuse_kernel+0x23ab>
 db 089h,0F8h ; mov	eax, edi
 db 00Fh,0AFh,044h,024h,044h ; imul	eax, dword ptr [esp + 0x44]
 db 083h,0FBh,001h ; cmp	ebx, 0x1
 db 0F2h,00Fh,010h,004h,001h ; movsd	xmm0, qword ptr [ecx + eax]
 db 08Bh,044h,024h,00Ch ; mov	eax, dword ptr [esp + 0xc]
 db 08Bh,08Ch,024h,00Ch,001h,000h,000h ; mov	ecx, dword ptr [esp + 0x10c]
 db 0F2h,00Fh,011h,004h,008h ; movsd	qword ptr [eax + ecx], xmm0
 db 00Fh,084h,08Fh,0F1h,0FFh,0FFh ; je	0x23ab <vxgl_fuse_kernel+0x23ab>
 db 089h,0F8h ; mov	eax, edi
 db 08Bh,04Ch,024h,040h ; mov	ecx, dword ptr [esp + 0x40]
 db 00Fh,0AFh,044h,024h,05Ch ; imul	eax, dword ptr [esp + 0x5c]
 db 0F2h,00Fh,010h,004h,001h ; movsd	xmm0, qword ptr [ecx + eax]
 db 08Bh,044h,024h,00Ch ; mov	eax, dword ptr [esp + 0xc]
 db 08Bh,08Ch,024h,008h,001h,000h,000h ; mov	ecx, dword ptr [esp + 0x108]
 db 0F2h,00Fh,011h,004h,008h ; movsd	qword ptr [eax + ecx], xmm0
 db 0E9h,06Ah,0F1h,0FFh,0FFh ; jmp	0x23ab <vxgl_fuse_kernel+0x23ab>
 db 0F3h,00Fh,010h,004h,001h ; movss	xmm0, dword ptr [ecx + eax]
 db 0E9h,006h,002h,000h,000h ; jmp	0x3451 <vxgl_fuse_kernel+0x3451>
 db 0F3h,00Fh,010h,04Ch,001h,008h ; movss	xmm1, dword ptr [ecx + eax + 0x8]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,059h,08Ah,0B8h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb8]
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,058h,082h,0BCh,000h,000h,000h ; addss	xmm0, dword ptr [edx + 0xbc]
 db 0EBh,027h ; jmp	0x3291 <vxgl_fuse_kernel+0x3291>
 db 0F3h,00Fh,010h,04Ch,001h,008h ; movss	xmm1, dword ptr [ecx + eax + 0x8]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,010h,054h,001h,00Ch ; movss	xmm2, dword ptr [ecx + eax + 0xc]
 db 0F3h,00Fh,059h,08Ah,0B8h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb8]
 db 0F3h,00Fh,059h,092h,0BCh,000h,000h,000h ; mulss	xmm2, dword ptr [edx + 0xbc]
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,058h,0C2h ; addss	xmm0, xmm2
 db 0F3h,00Fh,010h,08Ah,03Ch,006h,000h,000h ; movss	xmm1, dword ptr [edx + 0x63c]
 db 08Bh,082h,09Ch,000h,000h,000h ; mov	eax, dword ptr [edx + 0x9c]
 db 083h,0F8h,002h ; cmp	eax, 0x2
 db 00Fh,054h,0C8h ; andps	xmm1, xmm0
 db 074h,036h ; je	0x32dd <vxgl_fuse_kernel+0x32dd>
 db 083h,0F8h,001h ; cmp	eax, 0x1
 db 075h,03Bh ; jne	0x32e7 <vxgl_fuse_kernel+0x32e7>
 db 0F3h,00Fh,010h,092h,0C0h,000h,000h,000h ; movss	xmm2, dword ptr [edx + 0xc0]
 db 0F3h,00Fh,010h,082h,034h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x634]
 db 089h,0F3h ; mov	ebx, esi
 db 0F3h,00Fh,05Ch,0D1h ; subss	xmm2, xmm1
 db 0F3h,00Fh,059h,092h,0C4h,000h,000h,000h ; mulss	xmm2, dword ptr [edx + 0xc4]
 db 00Fh,02Eh,0C2h ; ucomiss	xmm0, xmm2
 db 077h,07Dh ; ja	0x334c <vxgl_fuse_kernel+0x334c>
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,000h ; movss	xmm0, dword ptr [eax]
 db 0F3h,00Fh,05Dh,0C2h ; minss	xmm0, xmm2
 db 0EBh,06Fh ; jmp	0x334c <vxgl_fuse_kernel+0x334c>
 db 0F3h,00Fh,010h,082h,0C4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xc4]
 db 0EBh,00Ch ; jmp	0x32f3 <vxgl_fuse_kernel+0x32f3>
 db 0F3h,00Fh,010h,082h,0C4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xc4]
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 089h,0F3h ; mov	ebx, esi
 db 00Fh,057h,0C0h ; xorps	xmm0, xmm0
 db 0F3h,00Fh,05Ah,0C1h ; cvtss2sd	xmm0, xmm1
 db 0F2h,00Fh,059h,082h,040h,006h,000h,000h ; mulsd	xmm0, qword ptr [edx + 0x640]
 db 00Fh,057h,0C9h ; xorps	xmm1, xmm1
 db 0F2h,00Fh,05Ah,0C8h ; cvtsd2ss	xmm1, xmm0
 db 0F3h,00Fh,02Ch,0C1h ; cvttss2si	eax, xmm1
 db 03Dh,0FFh,000h,000h,000h ; cmp	eax, 0xff
 db 072h,00Ah ; jb	0x3324 <vxgl_fuse_kernel+0x3324>
 db 0F3h,00Fh,010h,082h,030h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x630]
 db 0EBh,028h ; jmp	0x334c <vxgl_fuse_kernel+0x334c>
 db 00Fh,057h,0D2h ; xorps	xmm2, xmm2
 db 0F3h,00Fh,02Ah,0D0h ; cvtsi2ss	xmm2, eax
 db 08Bh,08Ah,0C8h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xc8]
 db 0F3h,00Fh,010h,01Ch,081h ; movss	xmm3, dword ptr [ecx + 4*eax]
 db 0F3h,00Fh,010h,044h,081h,004h ; movss	xmm0, dword ptr [ecx + 4*eax + 0x4]
 db 0F3h,00Fh,05Ch,0C3h ; subss	xmm0, xmm3
 db 0F3h,00Fh,05Ch,0CAh ; subss	xmm1, xmm2
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,058h,0C3h ; addss	xmm0, xmm3
 db 0F3h,00Fh,010h,04Ch,024h,038h ; movss	xmm1, dword ptr [esp + 0x38]
 db 066h,00Fh,07Eh,0C1h ; movd	ecx, xmm0
 db 0BEh,000h,000h,000h,0FFh ; mov	esi, 0xff000000
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 0F3h,00Fh,058h,04Ch,024h,030h ; addss	xmm1, dword ptr [esp + 0x30]
 db 066h,00Fh,07Eh,0C8h ; movd	eax, xmm1
 db 0C1h,0E0h,018h ; shl	eax, 0x18
 db 081h,0F9h,000h,000h,07Fh,03Fh ; cmp	ecx, 0x3f7f0000
 db 00Fh,04Dh,0C6h ; cmovge	eax, esi
 db 085h,0C9h ; test	ecx, ecx
 db 0B9h,000h,000h,000h,000h ; mov	ecx, 0x0
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 00Fh,048h,0C1h ; cmovs	eax, ecx
 db 089h,046h,014h ; mov	dword ptr [esi + 0x14], eax
 db 089h,0DEh ; mov	esi, ebx
 db 08Bh,05Ch,024h,028h ; mov	ebx, dword ptr [esp + 0x28]
 db 085h,0DBh ; test	ebx, ebx
 db 00Fh,084h,017h,0F0h,0FFh,0FFh ; je	0x23ab <vxgl_fuse_kernel+0x23ab>
 db 089h,0F8h ; mov	eax, edi
 db 08Bh,04Ah,020h ; mov	ecx, dword ptr [edx + 0x20]
 db 00Fh,0AFh,044h,024h,044h ; imul	eax, dword ptr [esp + 0x44]
 db 083h,0BCh,024h,09Ch,000h,000h,000h,002h ; cmp	dword ptr [esp + 0x9c], 0x2
 db 072h,019h ; jb	0x33c1 <vxgl_fuse_kernel+0x33c1>
 db 0F2h,00Fh,010h,004h,006h ; movsd	xmm0, qword ptr [esi + eax]
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 0F2h,00Fh,011h,004h,00Eh ; movsd	qword ptr [esi + ecx], xmm0
 db 083h,0FBh,001h ; cmp	ebx, 0x1
 db 00Fh,084h,0ECh,0EFh,0FFh,0FFh ; je	0x23ab <vxgl_fuse_kernel+0x23ab>
 db 0EBh,01Bh ; jmp	0x33dc <vxgl_fuse_kernel+0x33dc>
 db 08Bh,004h,006h ; mov	eax, dword ptr [esi + eax]
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 089h,004h,00Eh ; mov	dword ptr [esi + ecx], eax
 db 0C7h,044h,00Eh,004h,000h,000h,000h,000h ; mov	dword ptr [esi + ecx + 0x4], 0x0
 db 083h,0FBh,001h ; cmp	ebx, 0x1
 db 00Fh,084h,0CFh,0EFh,0FFh,0FFh ; je	0x23ab <vxgl_fuse_kernel+0x23ab>
 db 089h,0F8h ; mov	eax, edi
 db 08Bh,04Ah,024h ; mov	ecx, dword ptr [edx + 0x24]
 db 00Fh,0AFh,044h,024h,05Ch ; imul	eax, dword ptr [esp + 0x5c]
 db 083h,0BCh,024h,098h,000h,000h,000h,002h ; cmp	dword ptr [esp + 0x98], 0x2
 db 00Fh,082h,0A1h,0EFh,0FFh,0FFh ; jb	0x2395 <vxgl_fuse_kernel+0x2395>
 db 08Bh,074h,024h,040h ; mov	esi, dword ptr [esp + 0x40]
 db 0F2h,00Fh,010h,004h,006h ; movsd	xmm0, qword ptr [esi + eax]
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 0F2h,00Fh,011h,004h,00Eh ; movsd	qword ptr [esi + ecx], xmm0
 db 0E9h,0A0h,0EFh,0FFh,0FFh ; jmp	0x23ab <vxgl_fuse_kernel+0x23ab>
 db 0F3h,00Fh,010h,04Ch,001h,008h ; movss	xmm1, dword ptr [ecx + eax + 0x8]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,059h,08Ah,0B8h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb8]
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,058h,082h,0BCh,000h,000h,000h ; addss	xmm0, dword ptr [edx + 0xbc]
 db 0EBh,027h ; jmp	0x3451 <vxgl_fuse_kernel+0x3451>
 db 0F3h,00Fh,010h,04Ch,001h,008h ; movss	xmm1, dword ptr [ecx + eax + 0x8]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,010h,054h,001h,00Ch ; movss	xmm2, dword ptr [ecx + eax + 0xc]
 db 0F3h,00Fh,059h,08Ah,0B8h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb8]
 db 0F3h,00Fh,059h,092h,0BCh,000h,000h,000h ; mulss	xmm2, dword ptr [edx + 0xbc]
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,058h,0C2h ; addss	xmm0, xmm2
 db 0F3h,00Fh,010h,08Ah,03Ch,006h,000h,000h ; movss	xmm1, dword ptr [edx + 0x63c]
 db 08Bh,082h,09Ch,000h,000h,000h ; mov	eax, dword ptr [edx + 0x9c]
 db 083h,0F8h,002h ; cmp	eax, 0x2
 db 00Fh,054h,0C8h ; andps	xmm1, xmm0
 db 074h,034h ; je	0x349b <vxgl_fuse_kernel+0x349b>
 db 083h,0F8h,001h ; cmp	eax, 0x1
 db 075h,039h ; jne	0x34a5 <vxgl_fuse_kernel+0x34a5>
 db 0F3h,00Fh,010h,092h,0C0h,000h,000h,000h ; movss	xmm2, dword ptr [edx + 0xc0]
 db 0F3h,00Fh,010h,082h,034h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x634]
 db 0F3h,00Fh,05Ch,0D1h ; subss	xmm2, xmm1
 db 0F3h,00Fh,059h,092h,0C4h,000h,000h,000h ; mulss	xmm2, dword ptr [edx + 0xc4]
 db 00Fh,02Eh,0C2h ; ucomiss	xmm0, xmm2
 db 077h,07Bh ; ja	0x3508 <vxgl_fuse_kernel+0x3508>
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,000h ; movss	xmm0, dword ptr [eax]
 db 0F3h,00Fh,05Dh,0C2h ; minss	xmm0, xmm2
 db 0EBh,06Dh ; jmp	0x3508 <vxgl_fuse_kernel+0x3508>
 db 0F3h,00Fh,010h,082h,0C4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xc4]
 db 0EBh,00Ch ; jmp	0x34b1 <vxgl_fuse_kernel+0x34b1>
 db 0F3h,00Fh,010h,082h,0C4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xc4]
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 00Fh,057h,0C0h ; xorps	xmm0, xmm0
 db 0F3h,00Fh,05Ah,0C1h ; cvtss2sd	xmm0, xmm1
 db 0F2h,00Fh,059h,082h,040h,006h,000h,000h ; mulsd	xmm0, qword ptr [edx + 0x640]
 db 00Fh,057h,0C9h ; xorps	xmm1, xmm1
 db 0F2h,00Fh,05Ah,0C8h ; cvtsd2ss	xmm1, xmm0
 db 0F3h,00Fh,02Ch,0C1h ; cvttss2si	eax, xmm1
 db 03Dh,0FFh,000h,000h,000h ; cmp	eax, 0xff
 db 072h,00Ah ; jb	0x34e0 <vxgl_fuse_kernel+0x34e0>
 db 0F3h,00Fh,010h,082h,030h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x630]
 db 0EBh,028h ; jmp	0x3508 <vxgl_fuse_kernel+0x3508>
 db 00Fh,057h,0D2h ; xorps	xmm2, xmm2
 db 0F3h,00Fh,02Ah,0D0h ; cvtsi2ss	xmm2, eax
 db 08Bh,08Ah,0C8h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xc8]
 db 0F3h,00Fh,010h,01Ch,081h ; movss	xmm3, dword ptr [ecx + 4*eax]
 db 0F3h,00Fh,010h,044h,081h,004h ; movss	xmm0, dword ptr [ecx + 4*eax + 0x4]
 db 0F3h,00Fh,05Ch,0C3h ; subss	xmm0, xmm3
 db 0F3h,00Fh,05Ch,0CAh ; subss	xmm1, xmm2
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,058h,0C3h ; addss	xmm0, xmm3
 db 0F3h,00Fh,010h,04Ch,024h,038h ; movss	xmm1, dword ptr [esp + 0x38]
 db 066h,00Fh,07Eh,0C1h ; movd	ecx, xmm0
 db 0BEh,0FFh,000h,000h,000h ; mov	esi, 0xff
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 0F3h,00Fh,058h,04Ch,024h,030h ; addss	xmm1, dword ptr [esp + 0x30]
 db 081h,0F9h,000h,000h,07Fh,03Fh ; cmp	ecx, 0x3f7f0000
 db 066h,00Fh,07Eh,0C8h ; movd	eax, xmm1
 db 00Fh,04Dh,0C6h ; cmovge	eax, esi
 db 085h,0C9h ; test	ecx, ecx
 db 0B9h,000h,000h,000h,000h ; mov	ecx, 0x0
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 00Fh,048h,0C1h ; cmovs	eax, ecx
 db 088h,046h,017h ; mov	byte ptr [esi + 0x17], al
 db 08Bh,074h,024h,020h ; mov	esi, dword ptr [esp + 0x20]
 db 085h,0DBh ; test	ebx, ebx
 db 00Fh,085h,049h,0FEh,0FFh,0FFh ; jne	0x3394 <vxgl_fuse_kernel+0x3394>
 db 0E9h,05Bh,0EEh,0FFh,0FFh ; jmp	0x23ab <vxgl_fuse_kernel+0x23ab>
 db 089h,074h,024h,038h ; mov	dword ptr [esp + 0x38], esi
 db 0F3h,00Fh,010h,05Ch,024h,048h ; movss	xmm3, dword ptr [esp + 0x48]
 db 00Fh,059h,0D4h ; mulps	xmm2, xmm4
 db 08Bh,04Ch,024h,01Ch ; mov	ecx, dword ptr [esp + 0x1c]
 db 009h,074h,024h,010h ; or	dword ptr [esp + 0x10], esi
 db 03Ch,001h ; cmp	al, 0x1
 db 00Fh,058h,094h,024h,010h,001h,000h,000h ; addps	xmm2, xmmword ptr [esp + 0x110]
 db 083h,05Ch,024h,00Ch,0FFh ; sbb	dword ptr [esp + 0xc], -0x1
 db 00Fh,011h,053h,0ECh ; movups	xmmword ptr [ebx - 0x14], xmm2
 db 0F3h,00Fh,011h,05Bh,0F8h ; movss	dword ptr [ebx - 0x8], xmm3
 db 088h,001h ; mov	byte ptr [ecx], al
 db 041h ; inc	ecx
 db 00Fh,0B7h,047h,0FEh ; movzx	eax, word ptr [edi - 0x2]
 db 00Fh,0B6h,057h,0FDh ; movzx	edx, byte ptr [edi - 0x3]
 db 00Fh,0B6h,037h ; movzx	esi, byte ptr [edi]
 db 089h,04Ch,024h,01Ch ; mov	dword ptr [esp + 0x1c], ecx
 db 003h,07Ch,024h,024h ; add	edi, dword ptr [esp + 0x24]
 db 08Bh,04Ch,024h,030h ; mov	ecx, dword ptr [esp + 0x30]
 db 066h,0C1h,0C0h,008h ; rol	ax, 0x8
 db 0C1h,0E2h,010h ; shl	edx, 0x10
 db 0C1h,0E6h,018h ; shl	esi, 0x18
 db 00Fh,0B7h,0C0h ; movzx	eax, ax
 db 009h,0C2h ; or	edx, eax
 db 08Bh,044h,024h,038h ; mov	eax, dword ptr [esp + 0x38]
 db 009h,0D6h ; or	esi, edx
 db 021h,044h,024h,014h ; and	dword ptr [esp + 0x14], eax
 db 08Bh,044h,024h,020h ; mov	eax, dword ptr [esp + 0x20]
 db 08Bh,054h,024h,018h ; mov	edx, dword ptr [esp + 0x18]
 db 089h,073h,0FCh ; mov	dword ptr [ebx - 0x4], esi
 db 003h,054h,024h,02Ch ; add	edx, dword ptr [esp + 0x2c]
 db 0F2h,00Fh,010h,000h ; movsd	xmm0, qword ptr [eax]
 db 003h,044h,024h,044h ; add	eax, dword ptr [esp + 0x44]
 db 0F2h,00Fh,011h,003h ; movsd	qword ptr [ebx], xmm0
 db 003h,05Ch,024h,064h ; add	ebx, dword ptr [esp + 0x64]
 db 089h,044h,024h,020h ; mov	dword ptr [esp + 0x20], eax
 db 049h ; dec	ecx
 db 00Fh,084h,0B0h,061h,000h,000h ; je	0x978a <vxgl_fuse_kernel+0x978a>
 db 00Fh,010h,002h ; movups	xmm0, xmmword ptr [edx]
 db 089h,054h,024h,018h ; mov	dword ptr [esp + 0x18], edx
 db 08Bh,075h,008h ; mov	esi, dword ptr [ebp + 0x8]
 db 089h,04Ch,024h,030h ; mov	dword ptr [esp + 0x30], ecx
 db 00Fh,028h,0C8h ; movaps	xmm1, xmm0
 db 00Fh,028h,0D0h ; movaps	xmm2, xmm0
 db 00Fh,0C6h,0C8h,0FFh ; shufps	xmm1, xmm0, 0xff
 db 00Fh,057h,094h,024h,0A0h,000h,000h,000h ; xorps	xmm2, xmmword ptr [esp + 0xa0]
 db 00Fh,028h,0D9h ; movaps	xmm3, xmm1
 db 00Fh,0C2h,0DAh,001h ; cmpltps	xmm3, xmm2
 db 00Fh,028h,0D1h ; movaps	xmm2, xmm1
 db 00Fh,0C2h,0D0h,001h ; cmpltps	xmm2, xmm0
 db 00Fh,050h,0C3h ; movmskps	eax, xmm3
 db 00Fh,050h,0D2h ; movmskps	edx, xmm2
 db 00Fh,057h,0D2h ; xorps	xmm2, xmm2
 db 083h,0C8h,008h ; or	eax, 0x8
 db 083h,0E2h,007h ; and	edx, 0x7
 db 00Fh,0B6h,044h,006h,060h ; movzx	eax, byte ptr [esi + eax + 0x60]
 db 00Ah,044h,016h,060h ; or	al, byte ptr [esi + edx + 0x60]
 db 089h,0F2h ; mov	edx, esi
 db 00Fh,0B6h,0F0h ; movzx	esi, al
 db 00Fh,085h,025h,0FFh,0FFh,0FFh ; jne	0x3550 <vxgl_fuse_kernel+0x3550>
 db 00Fh,02Eh,08Ah,034h,006h,000h,000h ; ucomiss	xmm1, dword ptr [edx + 0x634]
 db 075h,00Ah ; jne	0x363e <vxgl_fuse_kernel+0x363e>
 db 07Ah,008h ; jp	0x363e <vxgl_fuse_kernel+0x363e>
 db 0F3h,00Fh,010h,05Ch,024h,048h ; movss	xmm3, dword ptr [esp + 0x48]
 db 0EBh,017h ; jmp	0x3655 <vxgl_fuse_kernel+0x3655>
 db 0F3h,00Fh,010h,05Ch,024h,048h ; movss	xmm3, dword ptr [esp + 0x48]
 db 0F3h,00Fh,05Eh,0D9h ; divss	xmm3, xmm1
 db 00Fh,028h,0CBh ; movaps	xmm1, xmm3
 db 00Fh,0C6h,0CBh,000h ; shufps	xmm1, xmm3, 0x0
 db 00Fh,059h,0C1h ; mulps	xmm0, xmm1
 db 00Fh,028h,0D0h ; movaps	xmm2, xmm0
 db 0C7h,044h,024h,038h,0FFh,0FFh,0FFh,0FFh ; mov	dword ptr [esp + 0x38], 0xffffffff
 db 0E9h,0F8h,0FEh,0FFh,0FFh ; jmp	0x355a <vxgl_fuse_kernel+0x355a>
 db 08Bh,07Ch,024h,010h ; mov	edi, dword ptr [esp + 0x10]
 db 039h,07Ch,024h,03Ch ; cmp	dword ptr [esp + 0x3c], edi
 db 00Fh,086h,03Ah,061h,000h,000h ; jbe	0x97aa <vxgl_fuse_kernel+0x97aa>
 db 08Dh,082h,0A8h,001h,000h,000h ; lea	eax, [edx + 0x1a8]
 db 089h,044h,024h,06Ch ; mov	dword ptr [esp + 0x6c], eax
 db 0E9h,00Fh,039h,000h,000h ; jmp	0x6f8e <vxgl_fuse_kernel+0x6f8e>
 db 08Bh,07Ch,024h,010h ; mov	edi, dword ptr [esp + 0x10]
 db 039h,07Ch,024h,03Ch ; cmp	dword ptr [esp + 0x3c], edi
 db 00Fh,086h,01Dh,061h,000h,000h ; jbe	0x97aa <vxgl_fuse_kernel+0x97aa>
 db 08Dh,082h,034h,006h,000h,000h ; lea	eax, [edx + 0x634]
 db 08Dh,08Ah,03Ch,001h,000h,000h ; lea	ecx, [edx + 0x13c]
 db 089h,084h,024h,0A0h,000h,000h,000h ; mov	dword ptr [esp + 0xa0], eax
 db 089h,08Ch,024h,02Ch,001h,000h,000h ; mov	dword ptr [esp + 0x12c], ecx
 db 0E9h,0DFh,027h,000h,000h ; jmp	0x5e8b <vxgl_fuse_kernel+0x5e8b>
 db 08Bh,05Ch,024h,010h ; mov	ebx, dword ptr [esp + 0x10]
 db 08Bh,044h,024h,05Ch ; mov	eax, dword ptr [esp + 0x5c]
 db 039h,05Ch,024h,03Ch ; cmp	dword ptr [esp + 0x3c], ebx
 db 00Fh,086h,0ECh,060h,000h,000h ; jbe	0x97aa <vxgl_fuse_kernel+0x97aa>
 db 08Bh,04Ch,024h,044h ; mov	ecx, dword ptr [esp + 0x44]
 db 08Bh,054h,024h,058h ; mov	edx, dword ptr [esp + 0x58]
 db 00Fh,0AFh,0C3h ; imul	eax, ebx
 db 00Fh,0AFh,0CBh ; imul	ecx, ebx
 db 00Fh,0AFh,0D3h ; imul	edx, ebx
 db 001h,044h,024h,040h ; add	dword ptr [esp + 0x40], eax
 db 08Bh,044h,024h,054h ; mov	eax, dword ptr [esp + 0x54]
 db 08Dh,044h,002h,00Ch ; lea	eax, [edx + eax + 0xc]
 db 001h,0CFh ; add	edi, ecx
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0EBh,038h ; jmp	0x371a <vxgl_fuse_kernel+0x371a>
 db 08Bh,04Ch,024h,040h ; mov	ecx, dword ptr [esp + 0x40]
 db 08Bh,009h ; mov	ecx, dword ptr [ecx]
 db 089h,00Ch,006h ; mov	dword ptr [esi + eax], ecx
 db 0C7h,044h,006h,004h,000h,000h,000h,000h ; mov	dword ptr [esi + eax + 0x4], 0x0
 db 08Bh,044h,024h,05Ch ; mov	eax, dword ptr [esp + 0x5c]
 db 08Bh,05Ch,024h,010h ; mov	ebx, dword ptr [esp + 0x10]
 db 003h,074h,024h,064h ; add	esi, dword ptr [esp + 0x64]
 db 003h,07Ch,024h,044h ; add	edi, dword ptr [esp + 0x44]
 db 001h,044h,024h,040h ; add	dword ptr [esp + 0x40], eax
 db 08Bh,044h,024h,018h ; mov	eax, dword ptr [esp + 0x18]
 db 043h ; inc	ebx
 db 003h,044h,024h,058h ; add	eax, dword ptr [esp + 0x58]
 db 039h,05Ch,024h,03Ch ; cmp	dword ptr [esp + 0x3c], ebx
 db 00Fh,084h,090h,060h,000h,000h ; je	0x97aa <vxgl_fuse_kernel+0x97aa>
 db 089h,044h,024h,018h ; mov	dword ptr [esp + 0x18], eax
 db 08Bh,082h,0D0h,000h,000h,000h ; mov	eax, dword ptr [edx + 0xd0]
 db 08Bh,08Ah,0CCh,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xcc]
 db 0F3h,00Fh,010h,08Ah,044h,001h,000h,000h ; movss	xmm1, dword ptr [edx + 0x144]
 db 0F3h,00Fh,010h,092h,048h,001h,000h,000h ; movss	xmm2, dword ptr [edx + 0x148]
 db 0F3h,00Fh,010h,0AAh,04Ch,001h,000h,000h ; movss	xmm5, dword ptr [edx + 0x14c]
 db 0F3h,00Fh,010h,0BAh,0F4h,000h,000h,000h ; movss	xmm7, dword ptr [edx + 0xf4]
 db 0F3h,00Fh,010h,09Ah,0FCh,000h,000h,000h ; movss	xmm3, dword ptr [edx + 0xfc]
 db 089h,05Ch,024h,010h ; mov	dword ptr [esp + 0x10], ebx
 db 089h,07Ch,024h,020h ; mov	dword ptr [esp + 0x20], edi
 db 089h,074h,024h,00Ch ; mov	dword ptr [esp + 0xc], esi
 db 00Fh,0AFh,0C3h ; imul	eax, ebx
 db 0F3h,00Fh,058h,0BAh,088h,001h,000h,000h ; addss	xmm7, dword ptr [edx + 0x188]
 db 0F3h,00Fh,058h,09Ah,090h,001h,000h,000h ; addss	xmm3, dword ptr [edx + 0x190]
 db 0F3h,00Fh,010h,004h,001h ; movss	xmm0, dword ptr [ecx + eax]
 db 0F3h,00Fh,010h,074h,001h,004h ; movss	xmm6, dword ptr [ecx + eax + 0x4]
 db 0F3h,00Fh,010h,064h,001h,008h ; movss	xmm4, dword ptr [ecx + eax + 0x8]
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 0F3h,00Fh,059h,0D6h ; mulss	xmm2, xmm6
 db 0F3h,00Fh,059h,0ECh ; mulss	xmm5, xmm4
 db 0F3h,00Fh,058h,0D1h ; addss	xmm2, xmm1
 db 0F3h,00Fh,010h,08Ah,034h,006h,000h,000h ; movss	xmm1, dword ptr [edx + 0x634]
 db 0F3h,00Fh,011h,04Ch,024h,024h ; movss	dword ptr [esp + 0x24], xmm1
 db 0F3h,00Fh,058h,0EAh ; addss	xmm5, xmm2
 db 0F3h,00Fh,010h,092h,0F8h,000h,000h,000h ; movss	xmm2, dword ptr [edx + 0xf8]
 db 0F3h,00Fh,058h,092h,08Ch,001h,000h,000h ; addss	xmm2, dword ptr [edx + 0x18c]
 db 00Fh,02Eh,0CDh ; ucomiss	xmm1, xmm5
 db 0F3h,00Fh,010h,08Ah,000h,001h,000h,000h ; movss	xmm1, dword ptr [edx + 0x100]
 db 0F3h,00Fh,011h,04Ch,024h,014h ; movss	dword ptr [esp + 0x14], xmm1
 db 076h,011h ; jbe	0x37d8 <vxgl_fuse_kernel+0x37d8>
 db 0F3h,00Fh,010h,044h,024h,038h ; movss	xmm0, dword ptr [esp + 0x38]
 db 00Fh,028h,0CFh ; movaps	xmm1, xmm7
 db 00Fh,028h,0F8h ; movaps	xmm7, xmm0
 db 0E9h,0FAh,000h,000h,000h ; jmp	0x38d2 <vxgl_fuse_kernel+0x38d2>
 db 0F3h,00Fh,059h,082h,050h,001h,000h,000h ; mulss	xmm0, dword ptr [edx + 0x150]
 db 0F3h,00Fh,059h,0B2h,054h,001h,000h,000h ; mulss	xmm6, dword ptr [edx + 0x154]
 db 0F3h,00Fh,059h,0A2h,058h,001h,000h,000h ; mulss	xmm4, dword ptr [edx + 0x158]
 db 0F3h,00Fh,058h,0F0h ; addss	xmm6, xmm0
 db 0F3h,00Fh,010h,082h,094h,001h,000h,000h ; movss	xmm0, dword ptr [edx + 0x194]
 db 0F3h,00Fh,059h,0C5h ; mulss	xmm0, xmm5
 db 0F3h,00Fh,058h,0E6h ; addss	xmm4, xmm6
 db 0F3h,00Fh,010h,0B2h,098h,001h,000h,000h ; movss	xmm6, dword ptr [edx + 0x198]
 db 0F3h,00Fh,058h,0F8h ; addss	xmm7, xmm0
 db 0F3h,00Fh,059h,0F5h ; mulss	xmm6, xmm5
 db 0F3h,00Fh,059h,0AAh,09Ch,001h,000h,000h ; mulss	xmm5, dword ptr [edx + 0x19c]
 db 00Fh,02Eh,064h,024h,024h ; ucomiss	xmm4, dword ptr [esp + 0x24]
 db 0F3h,00Fh,058h,0D6h ; addss	xmm2, xmm6
 db 0F3h,00Fh,058h,0DDh ; addss	xmm3, xmm5
 db 00Fh,028h,0CFh ; movaps	xmm1, xmm7
 db 076h,042h ; jbe	0x3870 <vxgl_fuse_kernel+0x3870>
 db 083h,0BAh,0ECh,000h,000h,000h,000h ; cmp	dword ptr [edx + 0xec], 0x0
 db 0F3h,00Fh,010h,07Ch,024h,038h ; movss	xmm7, dword ptr [esp + 0x38]
 db 00Fh,085h,091h,000h,000h,000h ; jne	0x38d2 <vxgl_fuse_kernel+0x38d2>
 db 0F3h,00Fh,010h,0AAh,010h,006h,000h,000h ; movss	xmm5, dword ptr [edx + 0x610]
 db 0F3h,00Fh,059h,0ECh ; mulss	xmm5, xmm4
 db 0F3h,00Fh,02Ch,0C5h ; cvttss2si	eax, xmm5
 db 03Dh,0FFh,000h,000h,000h ; cmp	eax, 0xff
 db 075h,020h ; jne	0x3878 <vxgl_fuse_kernel+0x3878>
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,000h ; movss	xmm0, dword ptr [eax]
 db 00Fh,02Eh,0C4h ; ucomiss	xmm0, xmm4
 db 00Fh,085h,0D2h,035h,000h,000h ; jne	0x6e3b <vxgl_fuse_kernel+0x6e3b>
 db 07Bh,03Bh ; jnp	0x38a6 <vxgl_fuse_kernel+0x38a6>
 db 0E9h,0CBh,035h,000h,000h ; jmp	0x6e3b <vxgl_fuse_kernel+0x6e3b>
 db 0F3h,00Fh,010h,07Ch,024h,038h ; movss	xmm7, dword ptr [esp + 0x38]
 db 0EBh,05Ah ; jmp	0x38d2 <vxgl_fuse_kernel+0x38d2>
 db 00Fh,083h,0BDh,035h,000h,000h ; jae	0x6e3b <vxgl_fuse_kernel+0x6e3b>
 db 00Fh,057h,0E4h ; xorps	xmm4, xmm4
 db 0F3h,00Fh,02Ah,0E0h ; cvtsi2ss	xmm4, eax
 db 08Bh,08Ah,038h,001h,000h,000h ; mov	ecx, dword ptr [edx + 0x138]
 db 0F3h,00Fh,010h,034h,081h ; movss	xmm6, dword ptr [ecx + 4*eax]
 db 0F3h,00Fh,010h,044h,081h,004h ; movss	xmm0, dword ptr [ecx + 4*eax + 0x4]
 db 0F3h,00Fh,05Ch,0C6h ; subss	xmm0, xmm6
 db 0F3h,00Fh,05Ch,0ECh ; subss	xmm5, xmm4
 db 0F3h,00Fh,059h,0C5h ; mulss	xmm0, xmm5
 db 0F3h,00Fh,058h,0C6h ; addss	xmm0, xmm6
 db 0F3h,00Fh,010h,0A2h,0A0h,001h,000h,000h ; movss	xmm4, dword ptr [edx + 0x1a0]
 db 0F3h,00Fh,010h,0AAh,0A4h,001h,000h,000h ; movss	xmm5, dword ptr [edx + 0x1a4]
 db 0F3h,00Fh,059h,0E0h ; mulss	xmm4, xmm0
 db 0F3h,00Fh,059h,0E8h ; mulss	xmm5, xmm0
 db 0F3h,00Fh,059h,082h,0A8h,001h,000h,000h ; mulss	xmm0, dword ptr [edx + 0x1a8]
 db 0F3h,00Fh,058h,0CCh ; addss	xmm1, xmm4
 db 0F3h,00Fh,058h,0D5h ; addss	xmm2, xmm5
 db 0F3h,00Fh,058h,0D8h ; addss	xmm3, xmm0
 db 00Fh,028h,0C7h ; movaps	xmm0, xmm7
 db 00Fh,028h,0EFh ; movaps	xmm5, xmm7
 db 00Fh,028h,0E7h ; movaps	xmm4, xmm7
 db 0F3h,00Fh,010h,074h,024h,030h ; movss	xmm6, dword ptr [esp + 0x30]
 db 066h,00Fh,07Eh,0DEh ; movd	esi, xmm3
 db 0BFh,0FFh,000h,000h,000h ; mov	edi, 0xff
 db 0F3h,00Fh,059h,0C3h ; mulss	xmm0, xmm3
 db 0F3h,00Fh,059h,0EAh ; mulss	xmm5, xmm2
 db 0F3h,00Fh,059h,0E1h ; mulss	xmm4, xmm1
 db 0F3h,00Fh,010h,05Ch,024h,014h ; movss	xmm3, dword ptr [esp + 0x14]
 db 081h,0FEh,000h,000h,07Fh,03Fh ; cmp	esi, 0x3f7f0000
 db 0F3h,00Fh,058h,0C6h ; addss	xmm0, xmm6
 db 0F3h,00Fh,058h,0EEh ; addss	xmm5, xmm6
 db 0F3h,00Fh,058h,0E6h ; addss	xmm4, xmm6
 db 066h,00Fh,07Eh,0C0h ; movd	eax, xmm0
 db 00Fh,028h,0C7h ; movaps	xmm0, xmm7
 db 066h,00Fh,07Eh,0EAh ; movd	edx, xmm5
 db 066h,00Fh,07Eh,0E3h ; movd	ebx, xmm4
 db 0F3h,00Fh,059h,0C3h ; mulss	xmm0, xmm3
 db 00Fh,0B6h,0C8h ; movzx	ecx, al
 db 066h,00Fh,07Eh,0D0h ; movd	eax, xmm2
 db 00Fh,04Dh,0CFh ; cmovge	ecx, edi
 db 085h,0F6h ; test	esi, esi
 db 0BEh,000h,000h,000h,000h ; mov	esi, 0x0
 db 066h,00Fh,07Eh,0CFh ; movd	edi, xmm1
 db 00Fh,048h,0CEh ; cmovs	ecx, esi
 db 0C1h,0E2h,008h ; shl	edx, 0x8
 db 0F3h,00Fh,058h,0C6h ; addss	xmm0, xmm6
 db 0BEh,000h,0FFh,000h,000h ; mov	esi, 0xff00
 db 03Dh,000h,000h,07Fh,03Fh ; cmp	eax, 0x3f7f0000
 db 00Fh,0B7h,0D2h ; movzx	edx, dx
 db 00Fh,04Dh,0D6h ; cmovge	edx, esi
 db 085h,0C0h ; test	eax, eax
 db 00Fh,0B6h,0F3h ; movzx	esi, bl
 db 0B8h,000h,000h,000h,000h ; mov	eax, 0x0
 db 08Bh,05Ch,024h,018h ; mov	ebx, dword ptr [esp + 0x18]
 db 00Fh,048h,0D0h ; cmovs	edx, eax
 db 0C1h,0E6h,010h ; shl	esi, 0x10
 db 0B8h,000h,000h,0FFh,000h ; mov	eax, 0xff0000
 db 081h,0FFh,000h,000h,07Fh,03Fh ; cmp	edi, 0x3f7f0000
 db 00Fh,04Dh,0F0h ; cmovge	esi, eax
 db 066h,00Fh,07Eh,0C0h ; movd	eax, xmm0
 db 0F3h,00Fh,010h,043h,0F4h ; movss	xmm0, dword ptr [ebx - 0xc]
 db 066h,00Fh,07Eh,0DBh ; movd	ebx, xmm3
 db 085h,0FFh ; test	edi, edi
 db 0BFh,000h,000h,000h,000h ; mov	edi, 0x0
 db 00Fh,048h,0F7h ; cmovs	esi, edi
 db 0BFh,000h,000h,000h,0FFh ; mov	edi, 0xff000000
 db 0F3h,00Fh,059h,084h,024h,030h,001h,000h,000h ; mulss	xmm0, dword ptr [esp + 0x130]
 db 0F3h,00Fh,058h,084h,024h,010h,001h,000h,000h ; addss	xmm0, dword ptr [esp + 0x110]
 db 0C1h,0E0h,018h ; shl	eax, 0x18
 db 081h,0FBh,000h,000h,07Fh,03Fh ; cmp	ebx, 0x3f7f0000
 db 00Fh,04Dh,0C7h ; cmovge	eax, edi
 db 085h,0DBh ; test	ebx, ebx
 db 0BBh,000h,000h,000h,000h ; mov	ebx, 0x0
 db 00Fh,048h,0C3h ; cmovs	eax, ebx
 db 009h,0C8h ; or	eax, ecx
 db 009h,0D0h ; or	eax, edx
 db 009h,0F0h ; or	eax, esi
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 080h,0BCh,024h,0CCh,000h,000h,000h,000h ; cmp	byte ptr [esp + 0xcc], 0x0
 db 0F3h,00Fh,011h,006h ; movss	dword ptr [esi], xmm0
 db 00Fh,084h,0C0h,000h,000h,000h ; je	0x3a92 <vxgl_fuse_kernel+0x3a92>
 db 08Bh,04Ch,024h,018h ; mov	ecx, dword ptr [esp + 0x18]
 db 083h,07Ch,024h,060h,000h ; cmp	dword ptr [esp + 0x60], 0x0
 db 08Bh,07Ch,024h,020h ; mov	edi, dword ptr [esp + 0x20]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,010h,041h,0F8h ; movss	xmm0, dword ptr [ecx - 0x8]
 db 0F3h,00Fh,059h,084h,024h,0F0h,000h,000h,000h ; mulss	xmm0, dword ptr [esp + 0xf0]
 db 0F3h,00Fh,058h,084h,024h,0B0h,000h,000h,000h ; addss	xmm0, dword ptr [esp + 0xb0]
 db 0F3h,00Fh,011h,046h,004h ; movss	dword ptr [esi + 0x4], xmm0
 db 0F3h,00Fh,010h,041h,0FCh ; movss	xmm0, dword ptr [ecx - 0x4]
 db 0F3h,00Fh,059h,084h,024h,0E0h,000h,000h,000h ; mulss	xmm0, dword ptr [esp + 0xe0]
 db 0F3h,00Fh,058h,044h,024h,070h ; addss	xmm0, dword ptr [esp + 0x70]
 db 0F3h,00Fh,011h,046h,008h ; movss	dword ptr [esi + 0x8], xmm0
 db 0F3h,00Fh,010h,001h ; movss	xmm0, dword ptr [ecx]
 db 0F3h,00Fh,011h,046h,00Ch ; movss	dword ptr [esi + 0xc], xmm0
 db 089h,046h,010h ; mov	dword ptr [esi + 0x10], eax
 db 08Bh,044h,024h,028h ; mov	eax, dword ptr [esp + 0x28]
 db 00Fh,084h,067h,003h,000h,000h ; je	0x3d94 <vxgl_fuse_kernel+0x3d94>
 db 08Bh,082h,0A8h,000h,000h,000h ; mov	eax, dword ptr [edx + 0xa8]
 db 08Bh,08Ah,0A4h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xa4]
 db 00Fh,0AFh,044h,024h,010h ; imul	eax, dword ptr [esp + 0x10]
 db 083h,0BAh,0A0h,000h,000h,000h,000h ; cmp	dword ptr [edx + 0xa0], 0x0
 db 00Fh,084h,0F8h,001h,000h,000h ; je	0x3c43 <vxgl_fuse_kernel+0x3c43>
 db 0F3h,00Fh,010h,00Ch,001h ; movss	xmm1, dword ptr [ecx + eax]
 db 0F3h,00Fh,010h,044h,001h,004h ; movss	xmm0, dword ptr [ecx + eax + 0x4]
 db 0F3h,00Fh,059h,08Ah,0B0h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb0]
 db 0F3h,00Fh,059h,082h,0B4h,000h,000h,000h ; mulss	xmm0, dword ptr [edx + 0xb4]
 db 08Bh,092h,0ACh,000h,000h,000h ; mov	edx, dword ptr [edx + 0xac]
 db 083h,0FAh,003h ; cmp	edx, 0x3
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 00Fh,084h,0EAh,001h,000h,000h ; je	0x3c63 <vxgl_fuse_kernel+0x3c63>
 db 083h,0FAh,002h ; cmp	edx, 0x2
 db 00Fh,085h,000h,002h,000h,000h ; jne	0x3c82 <vxgl_fuse_kernel+0x3c82>
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,058h,082h,0BCh,000h,000h,000h ; addss	xmm0, dword ptr [edx + 0xbc]
 db 0E9h,017h,002h,000h,000h ; jmp	0x3ca9 <vxgl_fuse_kernel+0x3ca9>
 db 08Bh,08Ch,024h,0DCh,000h,000h,000h ; mov	ecx, dword ptr [esp + 0xdc]
 db 08Bh,07Ch,024h,020h ; mov	edi, dword ptr [esp + 0x20]
 db 08Bh,05Ch,024h,028h ; mov	ebx, dword ptr [esp + 0x28]
 db 083h,0F9h,004h ; cmp	ecx, 0x4
 db 072h,042h ; jb	0x3ae8 <vxgl_fuse_kernel+0x3ae8>
 db 08Bh,04Ch,024h,018h ; mov	ecx, dword ptr [esp + 0x18]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,010h,041h,0F8h ; movss	xmm0, dword ptr [ecx - 0x8]
 db 0F3h,00Fh,059h,084h,024h,0F0h,000h,000h,000h ; mulss	xmm0, dword ptr [esp + 0xf0]
 db 0F3h,00Fh,058h,084h,024h,0B0h,000h,000h,000h ; addss	xmm0, dword ptr [esp + 0xb0]
 db 0F3h,00Fh,011h,046h,004h ; movss	dword ptr [esi + 0x4], xmm0
 db 0F3h,00Fh,010h,041h,0FCh ; movss	xmm0, dword ptr [ecx - 0x4]
 db 0F3h,00Fh,059h,084h,024h,0E0h,000h,000h,000h ; mulss	xmm0, dword ptr [esp + 0xe0]
 db 0F3h,00Fh,058h,044h,024h,070h ; addss	xmm0, dword ptr [esp + 0x70]
 db 0F3h,00Fh,011h,046h,008h ; movss	dword ptr [esi + 0x8], xmm0
 db 0F3h,00Fh,010h,001h ; movss	xmm0, dword ptr [ecx]
 db 0EBh,06Ch ; jmp	0x3b54 <vxgl_fuse_kernel+0x3b54>
 db 083h,0F9h,001h ; cmp	ecx, 0x1
 db 076h,047h ; jbe	0x3b34 <vxgl_fuse_kernel+0x3b34>
 db 08Bh,054h,024h,018h ; mov	edx, dword ptr [esp + 0x18]
 db 083h,0F9h,003h ; cmp	ecx, 0x3
 db 0F3h,00Fh,010h,042h,0F8h ; movss	xmm0, dword ptr [edx - 0x8]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,059h,084h,024h,0F0h,000h,000h,000h ; mulss	xmm0, dword ptr [esp + 0xf0]
 db 0F3h,00Fh,058h,084h,024h,0B0h,000h,000h,000h ; addss	xmm0, dword ptr [esp + 0xb0]
 db 0F3h,00Fh,011h,046h,004h ; movss	dword ptr [esi + 0x4], xmm0
 db 00Fh,028h,044h,024h,070h ; movaps	xmm0, xmmword ptr [esp + 0x70]
 db 075h,02Fh ; jne	0x3b49 <vxgl_fuse_kernel+0x3b49>
 db 08Bh,04Ch,024h,018h ; mov	ecx, dword ptr [esp + 0x18]
 db 0F3h,00Fh,010h,041h,0FCh ; movss	xmm0, dword ptr [ecx - 0x4]
 db 0F3h,00Fh,059h,084h,024h,0E0h,000h,000h,000h ; mulss	xmm0, dword ptr [esp + 0xe0]
 db 0F3h,00Fh,058h,044h,024h,070h ; addss	xmm0, dword ptr [esp + 0x70]
 db 0EBh,015h ; jmp	0x3b49 <vxgl_fuse_kernel+0x3b49>
 db 00Fh,028h,084h,024h,0B0h,000h,000h,000h ; movaps	xmm0, xmmword ptr [esp + 0xb0]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,011h,046h,004h ; movss	dword ptr [esi + 0x4], xmm0
 db 00Fh,028h,044h,024h,070h ; movaps	xmm0, xmmword ptr [esp + 0x70]
 db 0F3h,00Fh,011h,046h,008h ; movss	dword ptr [esi + 0x8], xmm0
 db 0F3h,00Fh,010h,044h,024h,048h ; movss	xmm0, dword ptr [esp + 0x48]
 db 083h,07Ch,024h,050h,000h ; cmp	dword ptr [esp + 0x50], 0x0
 db 0F3h,00Fh,011h,046h,00Ch ; movss	dword ptr [esi + 0xc], xmm0
 db 089h,046h,010h ; mov	dword ptr [esi + 0x10], eax
 db 074h,070h ; je	0x3bd3 <vxgl_fuse_kernel+0x3bd3>
 db 083h,07Ch,024h,060h,000h ; cmp	dword ptr [esp + 0x60], 0x0
 db 00Fh,084h,0DCh,000h,000h,000h ; je	0x3c4a <vxgl_fuse_kernel+0x3c4a>
 db 08Bh,082h,0A8h,000h,000h,000h ; mov	eax, dword ptr [edx + 0xa8]
 db 08Bh,08Ah,0A4h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xa4]
 db 00Fh,0AFh,044h,024h,010h ; imul	eax, dword ptr [esp + 0x10]
 db 083h,0BAh,0A0h,000h,000h,000h,000h ; cmp	dword ptr [edx + 0xa0], 0x0
 db 00Fh,084h,0CDh,000h,000h,000h ; je	0x3c59 <vxgl_fuse_kernel+0x3c59>
 db 0F3h,00Fh,010h,00Ch,001h ; movss	xmm1, dword ptr [ecx + eax]
 db 0F3h,00Fh,010h,044h,001h,004h ; movss	xmm0, dword ptr [ecx + eax + 0x4]
 db 0F3h,00Fh,059h,08Ah,0B0h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb0]
 db 0F3h,00Fh,059h,082h,0B4h,000h,000h,000h ; mulss	xmm0, dword ptr [edx + 0xb4]
 db 08Bh,092h,0ACh,000h,000h,000h ; mov	edx, dword ptr [edx + 0xac]
 db 083h,0FAh,003h ; cmp	edx, 0x3
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 00Fh,084h,01Eh,002h,000h,000h ; je	0x3dd8 <vxgl_fuse_kernel+0x3dd8>
 db 083h,0FAh,002h ; cmp	edx, 0x2
 db 00Fh,085h,034h,002h,000h,000h ; jne	0x3df7 <vxgl_fuse_kernel+0x3df7>
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,058h,082h,0BCh,000h,000h,000h ; addss	xmm0, dword ptr [edx + 0xbc]
 db 0E9h,04Bh,002h,000h,000h ; jmp	0x3e1e <vxgl_fuse_kernel+0x3e1e>
 db 083h,07Ch,024h,060h,000h ; cmp	dword ptr [esp + 0x60], 0x0
 db 00Fh,084h,060h,004h,000h,000h ; je	0x403e <vxgl_fuse_kernel+0x403e>
 db 08Bh,082h,0A8h,000h,000h,000h ; mov	eax, dword ptr [edx + 0xa8]
 db 08Bh,08Ah,0A4h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xa4]
 db 00Fh,0AFh,044h,024h,010h ; imul	eax, dword ptr [esp + 0x10]
 db 083h,0BAh,0A0h,000h,000h,000h,000h ; cmp	dword ptr [edx + 0xa0], 0x0
 db 00Fh,084h,0D2h,001h,000h,000h ; je	0x3dce <vxgl_fuse_kernel+0x3dce>
 db 0F3h,00Fh,010h,00Ch,001h ; movss	xmm1, dword ptr [ecx + eax]
 db 0F3h,00Fh,010h,044h,001h,004h ; movss	xmm0, dword ptr [ecx + eax + 0x4]
 db 0F3h,00Fh,059h,08Ah,0B0h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb0]
 db 0F3h,00Fh,059h,082h,0B4h,000h,000h,000h ; mulss	xmm0, dword ptr [edx + 0xb4]
 db 08Bh,092h,0ACh,000h,000h,000h ; mov	edx, dword ptr [edx + 0xac]
 db 083h,0FAh,003h ; cmp	edx, 0x3
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 00Fh,084h,0E3h,002h,000h,000h ; je	0x3f0d <vxgl_fuse_kernel+0x3f0d>
 db 083h,0FAh,002h ; cmp	edx, 0x2
 db 00Fh,085h,0F9h,002h,000h,000h ; jne	0x3f2c <vxgl_fuse_kernel+0x3f2c>
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,058h,082h,0BCh,000h,000h,000h ; addss	xmm0, dword ptr [edx + 0xbc]
 db 0E9h,010h,003h,000h,000h ; jmp	0x3f53 <vxgl_fuse_kernel+0x3f53>
 db 0F3h,00Fh,010h,004h,001h ; movss	xmm0, dword ptr [ecx + eax]
 db 0EBh,05Fh ; jmp	0x3ca9 <vxgl_fuse_kernel+0x3ca9>
 db 066h,0C7h,046h,014h,000h,000h ; mov	word ptr [esi + 0x14], 0x0
 db 0C6h,046h,016h,000h ; mov	byte ptr [esi + 0x16], 0x0
 db 0E9h,0E5h,003h,000h,000h ; jmp	0x403e <vxgl_fuse_kernel+0x403e>
 db 0F3h,00Fh,010h,004h,001h ; movss	xmm0, dword ptr [ecx + eax]
 db 0E9h,0BBh,001h,000h,000h ; jmp	0x3e1e <vxgl_fuse_kernel+0x3e1e>
 db 0F3h,00Fh,010h,04Ch,001h,008h ; movss	xmm1, dword ptr [ecx + eax + 0x8]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,059h,08Ah,0B8h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb8]
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,058h,082h,0BCh,000h,000h,000h ; addss	xmm0, dword ptr [edx + 0xbc]
 db 0EBh,027h ; jmp	0x3ca9 <vxgl_fuse_kernel+0x3ca9>
 db 0F3h,00Fh,010h,04Ch,001h,008h ; movss	xmm1, dword ptr [ecx + eax + 0x8]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,010h,054h,001h,00Ch ; movss	xmm2, dword ptr [ecx + eax + 0xc]
 db 0F3h,00Fh,059h,08Ah,0B8h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb8]
 db 0F3h,00Fh,059h,092h,0BCh,000h,000h,000h ; mulss	xmm2, dword ptr [edx + 0xbc]
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,058h,0C2h ; addss	xmm0, xmm2
 db 0F3h,00Fh,010h,08Ah,03Ch,006h,000h,000h ; movss	xmm1, dword ptr [edx + 0x63c]
 db 08Bh,082h,09Ch,000h,000h,000h ; mov	eax, dword ptr [edx + 0x9c]
 db 083h,0F8h,002h ; cmp	eax, 0x2
 db 00Fh,054h,0C8h ; andps	xmm1, xmm0
 db 074h,034h ; je	0x3cf3 <vxgl_fuse_kernel+0x3cf3>
 db 083h,0F8h,001h ; cmp	eax, 0x1
 db 075h,039h ; jne	0x3cfd <vxgl_fuse_kernel+0x3cfd>
 db 0F3h,00Fh,010h,092h,0C0h,000h,000h,000h ; movss	xmm2, dword ptr [edx + 0xc0]
 db 0F3h,00Fh,010h,082h,034h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x634]
 db 0F3h,00Fh,05Ch,0D1h ; subss	xmm2, xmm1
 db 0F3h,00Fh,059h,092h,0C4h,000h,000h,000h ; mulss	xmm2, dword ptr [edx + 0xc4]
 db 00Fh,02Eh,0C2h ; ucomiss	xmm0, xmm2
 db 077h,07Bh ; ja	0x3d60 <vxgl_fuse_kernel+0x3d60>
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,000h ; movss	xmm0, dword ptr [eax]
 db 0F3h,00Fh,05Dh,0C2h ; minss	xmm0, xmm2
 db 0EBh,06Dh ; jmp	0x3d60 <vxgl_fuse_kernel+0x3d60>
 db 0F3h,00Fh,010h,082h,0C4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xc4]
 db 0EBh,00Ch ; jmp	0x3d09 <vxgl_fuse_kernel+0x3d09>
 db 0F3h,00Fh,010h,082h,0C4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xc4]
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 00Fh,057h,0C0h ; xorps	xmm0, xmm0
 db 0F3h,00Fh,05Ah,0C1h ; cvtss2sd	xmm0, xmm1
 db 0F2h,00Fh,059h,082h,040h,006h,000h,000h ; mulsd	xmm0, qword ptr [edx + 0x640]
 db 00Fh,057h,0C9h ; xorps	xmm1, xmm1
 db 0F2h,00Fh,05Ah,0C8h ; cvtsd2ss	xmm1, xmm0
 db 0F3h,00Fh,02Ch,0C1h ; cvttss2si	eax, xmm1
 db 03Dh,0FFh,000h,000h,000h ; cmp	eax, 0xff
 db 072h,00Ah ; jb	0x3d38 <vxgl_fuse_kernel+0x3d38>
 db 0F3h,00Fh,010h,082h,030h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x630]
 db 0EBh,028h ; jmp	0x3d60 <vxgl_fuse_kernel+0x3d60>
 db 00Fh,057h,0D2h ; xorps	xmm2, xmm2
 db 0F3h,00Fh,02Ah,0D0h ; cvtsi2ss	xmm2, eax
 db 08Bh,08Ah,0C8h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xc8]
 db 0F3h,00Fh,010h,01Ch,081h ; movss	xmm3, dword ptr [ecx + 4*eax]
 db 0F3h,00Fh,010h,044h,081h,004h ; movss	xmm0, dword ptr [ecx + 4*eax + 0x4]
 db 0F3h,00Fh,05Ch,0C3h ; subss	xmm0, xmm3
 db 0F3h,00Fh,05Ch,0CAh ; subss	xmm1, xmm2
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,058h,0C3h ; addss	xmm0, xmm3
 db 00Fh,028h,0CFh ; movaps	xmm1, xmm7
 db 066h,00Fh,07Eh,0C1h ; movd	ecx, xmm0
 db 0BBh,0FFh,000h,000h,000h ; mov	ebx, 0xff
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 0F3h,00Fh,058h,04Ch,024h,030h ; addss	xmm1, dword ptr [esp + 0x30]
 db 081h,0F9h,000h,000h,07Fh,03Fh ; cmp	ecx, 0x3f7f0000
 db 066h,00Fh,07Eh,0C8h ; movd	eax, xmm1
 db 00Fh,04Dh,0C3h ; cmovge	eax, ebx
 db 085h,0C9h ; test	ecx, ecx
 db 0BBh,000h,000h,000h,000h ; mov	ebx, 0x0
 db 00Fh,048h,0C3h ; cmovs	eax, ebx
 db 088h,046h,017h ; mov	byte ptr [esi + 0x17], al
 db 08Bh,044h,024h,028h ; mov	eax, dword ptr [esp + 0x28]
 db 085h,0C0h ; test	eax, eax
 db 00Fh,084h,057h,0F9h,0FFh,0FFh ; je	0x36f3 <vxgl_fuse_kernel+0x36f3>
 db 083h,0F8h,001h ; cmp	eax, 0x1
 db 0F2h,00Fh,010h,007h ; movsd	xmm0, qword ptr [edi]
 db 08Bh,084h,024h,00Ch,001h,000h,000h ; mov	eax, dword ptr [esp + 0x10c]
 db 0F2h,00Fh,011h,004h,006h ; movsd	qword ptr [esi + eax], xmm0
 db 00Fh,084h,03Eh,0F9h,0FFh,0FFh ; je	0x36f3 <vxgl_fuse_kernel+0x36f3>
 db 08Bh,044h,024h,040h ; mov	eax, dword ptr [esp + 0x40]
 db 0F2h,00Fh,010h,000h ; movsd	xmm0, qword ptr [eax]
 db 08Bh,084h,024h,008h,001h,000h,000h ; mov	eax, dword ptr [esp + 0x108]
 db 0F2h,00Fh,011h,004h,006h ; movsd	qword ptr [esi + eax], xmm0
 db 0E9h,025h,0F9h,0FFh,0FFh ; jmp	0x36f3 <vxgl_fuse_kernel+0x36f3>
 db 0F3h,00Fh,010h,004h,001h ; movss	xmm0, dword ptr [ecx + eax]
 db 0E9h,07Bh,001h,000h,000h ; jmp	0x3f53 <vxgl_fuse_kernel+0x3f53>
 db 0F3h,00Fh,010h,04Ch,001h,008h ; movss	xmm1, dword ptr [ecx + eax + 0x8]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,059h,08Ah,0B8h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb8]
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,058h,082h,0BCh,000h,000h,000h ; addss	xmm0, dword ptr [edx + 0xbc]
 db 0EBh,027h ; jmp	0x3e1e <vxgl_fuse_kernel+0x3e1e>
 db 0F3h,00Fh,010h,04Ch,001h,008h ; movss	xmm1, dword ptr [ecx + eax + 0x8]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,010h,054h,001h,00Ch ; movss	xmm2, dword ptr [ecx + eax + 0xc]
 db 0F3h,00Fh,059h,08Ah,0B8h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb8]
 db 0F3h,00Fh,059h,092h,0BCh,000h,000h,000h ; mulss	xmm2, dword ptr [edx + 0xbc]
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,058h,0C2h ; addss	xmm0, xmm2
 db 0F3h,00Fh,010h,08Ah,03Ch,006h,000h,000h ; movss	xmm1, dword ptr [edx + 0x63c]
 db 08Bh,082h,09Ch,000h,000h,000h ; mov	eax, dword ptr [edx + 0x9c]
 db 083h,0F8h,002h ; cmp	eax, 0x2
 db 00Fh,054h,0C8h ; andps	xmm1, xmm0
 db 074h,034h ; je	0x3e68 <vxgl_fuse_kernel+0x3e68>
 db 083h,0F8h,001h ; cmp	eax, 0x1
 db 075h,039h ; jne	0x3e72 <vxgl_fuse_kernel+0x3e72>
 db 0F3h,00Fh,010h,092h,0C0h,000h,000h,000h ; movss	xmm2, dword ptr [edx + 0xc0]
 db 0F3h,00Fh,010h,082h,034h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x634]
 db 0F3h,00Fh,05Ch,0D1h ; subss	xmm2, xmm1
 db 0F3h,00Fh,059h,092h,0C4h,000h,000h,000h ; mulss	xmm2, dword ptr [edx + 0xc4]
 db 00Fh,02Eh,0C2h ; ucomiss	xmm0, xmm2
 db 077h,07Bh ; ja	0x3ed5 <vxgl_fuse_kernel+0x3ed5>
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,000h ; movss	xmm0, dword ptr [eax]
 db 0F3h,00Fh,05Dh,0C2h ; minss	xmm0, xmm2
 db 0EBh,06Dh ; jmp	0x3ed5 <vxgl_fuse_kernel+0x3ed5>
 db 0F3h,00Fh,010h,082h,0C4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xc4]
 db 0EBh,00Ch ; jmp	0x3e7e <vxgl_fuse_kernel+0x3e7e>
 db 0F3h,00Fh,010h,082h,0C4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xc4]
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 00Fh,057h,0C0h ; xorps	xmm0, xmm0
 db 0F3h,00Fh,05Ah,0C1h ; cvtss2sd	xmm0, xmm1
 db 0F2h,00Fh,059h,082h,040h,006h,000h,000h ; mulsd	xmm0, qword ptr [edx + 0x640]
 db 00Fh,057h,0C9h ; xorps	xmm1, xmm1
 db 0F2h,00Fh,05Ah,0C8h ; cvtsd2ss	xmm1, xmm0
 db 0F3h,00Fh,02Ch,0C1h ; cvttss2si	eax, xmm1
 db 03Dh,0FFh,000h,000h,000h ; cmp	eax, 0xff
 db 072h,00Ah ; jb	0x3ead <vxgl_fuse_kernel+0x3ead>
 db 0F3h,00Fh,010h,082h,030h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x630]
 db 0EBh,028h ; jmp	0x3ed5 <vxgl_fuse_kernel+0x3ed5>
 db 00Fh,057h,0D2h ; xorps	xmm2, xmm2
 db 0F3h,00Fh,02Ah,0D0h ; cvtsi2ss	xmm2, eax
 db 08Bh,08Ah,0C8h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xc8]
 db 0F3h,00Fh,010h,01Ch,081h ; movss	xmm3, dword ptr [ecx + 4*eax]
 db 0F3h,00Fh,010h,044h,081h,004h ; movss	xmm0, dword ptr [ecx + 4*eax + 0x4]
 db 0F3h,00Fh,05Ch,0C3h ; subss	xmm0, xmm3
 db 0F3h,00Fh,05Ch,0CAh ; subss	xmm1, xmm2
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,058h,0C3h ; addss	xmm0, xmm3
 db 00Fh,028h,0CFh ; movaps	xmm1, xmm7
 db 066h,00Fh,07Eh,0C1h ; movd	ecx, xmm0
 db 0BBh,000h,000h,000h,0FFh ; mov	ebx, 0xff000000
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 0F3h,00Fh,058h,04Ch,024h,030h ; addss	xmm1, dword ptr [esp + 0x30]
 db 066h,00Fh,07Eh,0C8h ; movd	eax, xmm1
 db 0C1h,0E0h,018h ; shl	eax, 0x18
 db 081h,0F9h,000h,000h,07Fh,03Fh ; cmp	ecx, 0x3f7f0000
 db 00Fh,04Dh,0C3h ; cmovge	eax, ebx
 db 085h,0C9h ; test	ecx, ecx
 db 0BBh,000h,000h,000h,000h ; mov	ebx, 0x0
 db 00Fh,048h,0C3h ; cmovs	eax, ebx
 db 089h,046h,014h ; mov	dword ptr [esi + 0x14], eax
 db 0E9h,02Dh,001h,000h,000h ; jmp	0x403a <vxgl_fuse_kernel+0x403a>
 db 0F3h,00Fh,010h,04Ch,001h,008h ; movss	xmm1, dword ptr [ecx + eax + 0x8]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,059h,08Ah,0B8h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb8]
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,058h,082h,0BCh,000h,000h,000h ; addss	xmm0, dword ptr [edx + 0xbc]
 db 0EBh,027h ; jmp	0x3f53 <vxgl_fuse_kernel+0x3f53>
 db 0F3h,00Fh,010h,04Ch,001h,008h ; movss	xmm1, dword ptr [ecx + eax + 0x8]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,010h,054h,001h,00Ch ; movss	xmm2, dword ptr [ecx + eax + 0xc]
 db 0F3h,00Fh,059h,08Ah,0B8h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb8]
 db 0F3h,00Fh,059h,092h,0BCh,000h,000h,000h ; mulss	xmm2, dword ptr [edx + 0xbc]
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,058h,0C2h ; addss	xmm0, xmm2
 db 0F3h,00Fh,010h,08Ah,03Ch,006h,000h,000h ; movss	xmm1, dword ptr [edx + 0x63c]
 db 08Bh,082h,09Ch,000h,000h,000h ; mov	eax, dword ptr [edx + 0x9c]
 db 083h,0F8h,002h ; cmp	eax, 0x2
 db 00Fh,054h,0C8h ; andps	xmm1, xmm0
 db 074h,034h ; je	0x3f9d <vxgl_fuse_kernel+0x3f9d>
 db 083h,0F8h,001h ; cmp	eax, 0x1
 db 075h,039h ; jne	0x3fa7 <vxgl_fuse_kernel+0x3fa7>
 db 0F3h,00Fh,010h,092h,0C0h,000h,000h,000h ; movss	xmm2, dword ptr [edx + 0xc0]
 db 0F3h,00Fh,010h,082h,034h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x634]
 db 0F3h,00Fh,05Ch,0D1h ; subss	xmm2, xmm1
 db 0F3h,00Fh,059h,092h,0C4h,000h,000h,000h ; mulss	xmm2, dword ptr [edx + 0xc4]
 db 00Fh,02Eh,0C2h ; ucomiss	xmm0, xmm2
 db 077h,07Bh ; ja	0x400a <vxgl_fuse_kernel+0x400a>
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,000h ; movss	xmm0, dword ptr [eax]
 db 0F3h,00Fh,05Dh,0C2h ; minss	xmm0, xmm2
 db 0EBh,06Dh ; jmp	0x400a <vxgl_fuse_kernel+0x400a>
 db 0F3h,00Fh,010h,082h,0C4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xc4]
 db 0EBh,00Ch ; jmp	0x3fb3 <vxgl_fuse_kernel+0x3fb3>
 db 0F3h,00Fh,010h,082h,0C4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xc4]
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 00Fh,057h,0C0h ; xorps	xmm0, xmm0
 db 0F3h,00Fh,05Ah,0C1h ; cvtss2sd	xmm0, xmm1
 db 0F2h,00Fh,059h,082h,040h,006h,000h,000h ; mulsd	xmm0, qword ptr [edx + 0x640]
 db 00Fh,057h,0C9h ; xorps	xmm1, xmm1
 db 0F2h,00Fh,05Ah,0C8h ; cvtsd2ss	xmm1, xmm0
 db 0F3h,00Fh,02Ch,0C1h ; cvttss2si	eax, xmm1
 db 03Dh,0FFh,000h,000h,000h ; cmp	eax, 0xff
 db 072h,00Ah ; jb	0x3fe2 <vxgl_fuse_kernel+0x3fe2>
 db 0F3h,00Fh,010h,082h,030h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x630]
 db 0EBh,028h ; jmp	0x400a <vxgl_fuse_kernel+0x400a>
 db 00Fh,057h,0D2h ; xorps	xmm2, xmm2
 db 0F3h,00Fh,02Ah,0D0h ; cvtsi2ss	xmm2, eax
 db 08Bh,08Ah,0C8h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xc8]
 db 0F3h,00Fh,010h,01Ch,081h ; movss	xmm3, dword ptr [ecx + 4*eax]
 db 0F3h,00Fh,010h,044h,081h,004h ; movss	xmm0, dword ptr [ecx + 4*eax + 0x4]
 db 0F3h,00Fh,05Ch,0C3h ; subss	xmm0, xmm3
 db 0F3h,00Fh,05Ch,0CAh ; subss	xmm1, xmm2
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,058h,0C3h ; addss	xmm0, xmm3
 db 00Fh,028h,0CFh ; movaps	xmm1, xmm7
 db 066h,00Fh,07Eh,0C1h ; movd	ecx, xmm0
 db 0BBh,0FFh,000h,000h,000h ; mov	ebx, 0xff
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 0F3h,00Fh,058h,04Ch,024h,030h ; addss	xmm1, dword ptr [esp + 0x30]
 db 081h,0F9h,000h,000h,07Fh,03Fh ; cmp	ecx, 0x3f7f0000
 db 066h,00Fh,07Eh,0C8h ; movd	eax, xmm1
 db 00Fh,04Dh,0C3h ; cmovge	eax, ebx
 db 085h,0C9h ; test	ecx, ecx
 db 0BBh,000h,000h,000h,000h ; mov	ebx, 0x0
 db 00Fh,048h,0C3h ; cmovs	eax, ebx
 db 088h,046h,017h ; mov	byte ptr [esi + 0x17], al
 db 08Bh,05Ch,024h,028h ; mov	ebx, dword ptr [esp + 0x28]
 db 085h,0DBh ; test	ebx, ebx
 db 00Fh,084h,0ADh,0F6h,0FFh,0FFh ; je	0x36f3 <vxgl_fuse_kernel+0x36f3>
 db 083h,0BCh,024h,09Ch,000h,000h,000h,002h ; cmp	dword ptr [esp + 0x9c], 0x2
 db 08Bh,042h,020h ; mov	eax, dword ptr [edx + 0x20]
 db 072h,014h ; jb	0x4067 <vxgl_fuse_kernel+0x4067>
 db 0F2h,00Fh,010h,007h ; movsd	xmm0, qword ptr [edi]
 db 0F2h,00Fh,011h,004h,006h ; movsd	qword ptr [esi + eax], xmm0
 db 083h,0FBh,001h ; cmp	ebx, 0x1
 db 00Fh,084h,08Eh,0F6h,0FFh,0FFh ; je	0x36f3 <vxgl_fuse_kernel+0x36f3>
 db 0EBh,016h ; jmp	0x407d <vxgl_fuse_kernel+0x407d>
 db 08Bh,00Fh ; mov	ecx, dword ptr [edi]
 db 089h,00Ch,006h ; mov	dword ptr [esi + eax], ecx
 db 0C7h,044h,006h,004h,000h,000h,000h,000h ; mov	dword ptr [esi + eax + 0x4], 0x0
 db 083h,0FBh,001h ; cmp	ebx, 0x1
 db 00Fh,084h,076h,0F6h,0FFh,0FFh ; je	0x36f3 <vxgl_fuse_kernel+0x36f3>
 db 083h,0BCh,024h,098h,000h,000h,000h,002h ; cmp	dword ptr [esp + 0x98], 0x2
 db 08Bh,042h,024h ; mov	eax, dword ptr [edx + 0x24]
 db 00Fh,082h,054h,0F6h,0FFh,0FFh ; jb	0x36e2 <vxgl_fuse_kernel+0x36e2>
 db 08Bh,04Ch,024h,040h ; mov	ecx, dword ptr [esp + 0x40]
 db 0F2h,00Fh,010h,001h ; movsd	xmm0, qword ptr [ecx]
 db 0F2h,00Fh,011h,004h,006h ; movsd	qword ptr [esi + eax], xmm0
 db 0E9h,053h,0F6h,0FFh,0FFh ; jmp	0x36f3 <vxgl_fuse_kernel+0x36f3>
 db 08Bh,05Ch,024h,010h ; mov	ebx, dword ptr [esp + 0x10]
 db 039h,05Ch,024h,03Ch ; cmp	dword ptr [esp + 0x3c], ebx
 db 00Fh,086h,0FCh,056h,000h,000h ; jbe	0x97aa <vxgl_fuse_kernel+0x97aa>
 db 08Dh,082h,034h,006h,000h,000h ; lea	eax, [edx + 0x634]
 db 08Dh,08Ah,03Ch,001h,000h,000h ; lea	ecx, [edx + 0x13c]
 db 089h,084h,024h,060h,001h,000h,000h ; mov	dword ptr [esp + 0x160], eax
 db 089h,08Ch,024h,080h,001h,000h,000h ; mov	dword ptr [esp + 0x180], ecx
 db 0E9h,045h,00Dh,000h,000h ; jmp	0x4e12 <vxgl_fuse_kernel+0x4e12>
 db 08Bh,074h,024h,040h ; mov	esi, dword ptr [esp + 0x40]
 db 08Bh,05Ch,024h,00Ch ; mov	ebx, dword ptr [esp + 0xc]
 db 08Bh,004h,006h ; mov	eax, dword ptr [esi + eax]
 db 089h,004h,00Bh ; mov	dword ptr [ebx + ecx], eax
 db 0C7h,044h,00Bh,004h,000h,000h,000h,000h ; mov	dword ptr [ebx + ecx + 0x4], 0x0
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 047h ; inc	edi
 db 003h,074h,024h,064h ; add	esi, dword ptr [esp + 0x64]
 db 03Bh,07Ch,024h,03Ch ; cmp	edi, dword ptr [esp + 0x3c]
 db 00Fh,084h,0B4h,056h,000h,000h ; je	0x97aa <vxgl_fuse_kernel+0x97aa>
 db 08Bh,04Ah,074h ; mov	ecx, dword ptr [edx + 0x74]
 db 089h,07Ch,024h,010h ; mov	dword ptr [esp + 0x10], edi
 db 089h,074h,024h,00Ch ; mov	dword ptr [esp + 0xc], esi
 db 00Fh,0AFh,0CFh ; imul	ecx, edi
 db 089h,0D7h ; mov	edi, edx
 db 003h,04Ah,070h ; add	ecx, dword ptr [edx + 0x70]
 db 08Bh,092h,0F0h,000h,000h,000h ; mov	edx, dword ptr [edx + 0xf0]
 db 0F6h,0C2h,009h ; test	dl, 0x9
 db 074h,050h ; je	0x4164 <vxgl_fuse_kernel+0x4164>
 db 0F6h,0C2h,008h ; test	dl, 0x8
 db 089h,0C8h ; mov	eax, ecx
 db 089h,0CEh ; mov	esi, ecx
 db 00Fh,044h,084h,024h,0D4h,000h,000h,000h ; cmove	eax, dword ptr [esp + 0xd4]
 db 0F6h,0C2h,001h ; test	dl, 0x1
 db 00Fh,044h,0B4h,024h,08Ch,000h,000h,000h ; cmove	esi, dword ptr [esp + 0x8c]
 db 0F3h,00Fh,010h,006h ; movss	xmm0, dword ptr [esi]
 db 0F3h,00Fh,010h,056h,004h ; movss	xmm2, dword ptr [esi + 0x4]
 db 0F3h,00Fh,010h,04Eh,008h ; movss	xmm1, dword ptr [esi + 0x8]
 db 0F3h,00Fh,059h,087h,02Ch,001h,000h,000h ; mulss	xmm0, dword ptr [edi + 0x12c]
 db 0F3h,00Fh,059h,097h,030h,001h,000h,000h ; mulss	xmm2, dword ptr [edi + 0x130]
 db 0F3h,00Fh,059h,08Fh,034h,001h,000h,000h ; mulss	xmm1, dword ptr [edi + 0x134]
 db 0F3h,00Fh,058h,000h ; addss	xmm0, dword ptr [eax]
 db 0F3h,00Fh,058h,050h,004h ; addss	xmm2, dword ptr [eax + 0x4]
 db 0F3h,00Fh,058h,048h,008h ; addss	xmm1, dword ptr [eax + 0x8]
 db 0EBh,018h ; jmp	0x417c <vxgl_fuse_kernel+0x417c>
 db 0F3h,00Fh,010h,087h,0F4h,000h,000h,000h ; movss	xmm0, dword ptr [edi + 0xf4]
 db 0F3h,00Fh,010h,097h,0F8h,000h,000h,000h ; movss	xmm2, dword ptr [edi + 0xf8]
 db 0F3h,00Fh,010h,08Fh,0FCh,000h,000h,000h ; movss	xmm1, dword ptr [edi + 0xfc]
 db 0F3h,00Fh,011h,044h,024h,018h ; movss	dword ptr [esp + 0x18], xmm0
 db 0F3h,00Fh,011h,054h,024h,014h ; movss	dword ptr [esp + 0x14], xmm2
 db 0F3h,00Fh,011h,04Ch,024h,024h ; movss	dword ptr [esp + 0x24], xmm1
 db 089h,094h,024h,0A0h,000h,000h,000h ; mov	dword ptr [esp + 0xa0], edx
 db 0F6h,0C2h,002h ; test	dl, 0x2
 db 08Bh,054h,024h,010h ; mov	edx, dword ptr [esp + 0x10]
 db 075h,00Dh ; jne	0x41ab <vxgl_fuse_kernel+0x41ab>
 db 08Bh,075h,008h ; mov	esi, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,010h,09Eh,000h,001h,000h,000h ; movss	xmm3, dword ptr [esi + 0x100]
 db 0EBh,013h ; jmp	0x41be <vxgl_fuse_kernel+0x41be>
 db 08Bh,075h,008h ; mov	esi, dword ptr [ebp + 0x8]
 db 08Dh,041h,00Ch ; lea	eax, [ecx + 0xc]
 db 083h,07Eh,078h,004h ; cmp	dword ptr [esi + 0x78], 0x4
 db 00Fh,045h,044h,024h,01Ch ; cmovne	eax, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,018h ; movss	xmm3, dword ptr [eax]
 db 08Bh,086h,0E0h,000h,000h,000h ; mov	eax, dword ptr [esi + 0xe0]
 db 0F3h,00Fh,011h,09Ch,024h,0D0h,000h,000h,000h ; movss	dword ptr [esp + 0xd0], xmm3
 db 085h,0C0h ; test	eax, eax
 db 089h,044h,024h,02Ch ; mov	dword ptr [esp + 0x2c], eax
 db 00Fh,084h,0A9h,003h,000h,000h ; je	0x4582 <vxgl_fuse_kernel+0x4582>
 db 08Bh,086h,0D0h,000h,000h,000h ; mov	eax, dword ptr [esi + 0xd0]
 db 031h,0DBh ; xor	ebx, ebx
 db 08Bh,0BCh,024h,090h,000h,000h,000h ; mov	edi, dword ptr [esp + 0x90]
 db 00Fh,0AFh,0C2h ; imul	eax, edx
 db 08Bh,096h,0CCh,000h,000h,000h ; mov	edx, dword ptr [esi + 0xcc]
 db 031h,0F6h ; xor	esi, esi
 db 089h,094h,024h,0D8h,000h,000h,000h ; mov	dword ptr [esp + 0xd8], edx
 db 08Bh,094h,024h,0A0h,000h,000h,000h ; mov	edx, dword ptr [esp + 0xa0]
 db 089h,044h,024h,034h ; mov	dword ptr [esp + 0x34], eax
 db 0EBh,032h ; jmp	0x4239 <vxgl_fuse_kernel+0x4239>
 db 069h,0C6h,098h,000h,000h,000h ; imul	eax, esi, 0x98
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 08Dh,084h,002h,0A0h,001h,000h,000h ; lea	eax, [edx + eax + 0x1a0]
 db 08Bh,094h,024h,0A0h,000h,000h,000h ; mov	edx, dword ptr [esp + 0xa0]
 db 089h,084h,0B4h,0CCh,001h,000h,000h ; mov	dword ptr [esp + 4*esi + 0x1cc], eax
 db 046h ; inc	esi
 db 081h,0C7h,098h,000h,000h,000h ; add	edi, 0x98
 db 083h,0C3h,024h ; add	ebx, 0x24
 db 039h,074h,024h,02Ch ; cmp	dword ptr [esp + 0x2c], esi
 db 00Fh,084h,014h,001h,000h,000h ; je	0x434d <vxgl_fuse_kernel+0x434d>
 db 0F6h,0C2h,001h ; test	dl, 0x1
 db 075h,019h ; jne	0x4257 <vxgl_fuse_kernel+0x4257>
 db 069h,0C6h,098h,000h,000h,000h ; imul	eax, esi, 0x98
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 08Dh,084h,002h,088h,001h,000h,000h ; lea	eax, [edx + eax + 0x188]
 db 08Bh,094h,024h,0A0h,000h,000h,000h ; mov	edx, dword ptr [esp + 0xa0]
 db 0EBh,03Fh ; jmp	0x4296 <vxgl_fuse_kernel+0x4296>
 db 0F3h,00Fh,010h,05Fh,0E0h ; movss	xmm3, dword ptr [edi - 0x20]
 db 08Dh,084h,01Ch,02Ch,002h,000h,000h ; lea	eax, [esp + ebx + 0x22c]
 db 0F3h,00Fh,059h,019h ; mulss	xmm3, dword ptr [ecx]
 db 0F3h,00Fh,011h,09Ch,01Ch,02Ch,002h,000h,000h ; movss	dword ptr [esp + ebx + 0x22c], xmm3
 db 0F3h,00Fh,010h,05Fh,0E4h ; movss	xmm3, dword ptr [edi - 0x1c]
 db 0F3h,00Fh,059h,059h,004h ; mulss	xmm3, dword ptr [ecx + 0x4]
 db 0F3h,00Fh,011h,09Ch,01Ch,030h,002h,000h,000h ; movss	dword ptr [esp + ebx + 0x230], xmm3
 db 0F3h,00Fh,010h,05Fh,0E8h ; movss	xmm3, dword ptr [edi - 0x18]
 db 0F3h,00Fh,059h,059h,008h ; mulss	xmm3, dword ptr [ecx + 0x8]
 db 0F3h,00Fh,011h,09Ch,01Ch,034h,002h,000h,000h ; movss	dword ptr [esp + ebx + 0x234], xmm3
 db 0F6h,0C2h,002h ; test	dl, 0x2
 db 089h,084h,0B4h,00Ch,002h,000h,000h ; mov	dword ptr [esp + 4*esi + 0x20c], eax
 db 075h,019h ; jne	0x42bb <vxgl_fuse_kernel+0x42bb>
 db 069h,0C6h,098h,000h,000h,000h ; imul	eax, esi, 0x98
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 08Dh,084h,002h,094h,001h,000h,000h ; lea	eax, [edx + eax + 0x194]
 db 08Bh,094h,024h,0A0h,000h,000h,000h ; mov	edx, dword ptr [esp + 0xa0]
 db 0EBh,03Fh ; jmp	0x42fa <vxgl_fuse_kernel+0x42fa>
 db 0F3h,00Fh,010h,05Fh,0ECh ; movss	xmm3, dword ptr [edi - 0x14]
 db 08Dh,084h,01Ch,038h,002h,000h,000h ; lea	eax, [esp + ebx + 0x238]
 db 0F3h,00Fh,059h,019h ; mulss	xmm3, dword ptr [ecx]
 db 0F3h,00Fh,011h,09Ch,01Ch,038h,002h,000h,000h ; movss	dword ptr [esp + ebx + 0x238], xmm3
 db 0F3h,00Fh,010h,05Fh,0F0h ; movss	xmm3, dword ptr [edi - 0x10]
 db 0F3h,00Fh,059h,059h,004h ; mulss	xmm3, dword ptr [ecx + 0x4]
 db 0F3h,00Fh,011h,09Ch,01Ch,03Ch,002h,000h,000h ; movss	dword ptr [esp + ebx + 0x23c], xmm3
 db 0F3h,00Fh,010h,05Fh,0F4h ; movss	xmm3, dword ptr [edi - 0xc]
 db 0F3h,00Fh,059h,059h,008h ; mulss	xmm3, dword ptr [ecx + 0x8]
 db 0F3h,00Fh,011h,09Ch,01Ch,040h,002h,000h,000h ; movss	dword ptr [esp + ebx + 0x240], xmm3
 db 0F6h,0C2h,004h ; test	dl, 0x4
 db 089h,084h,0B4h,0ECh,001h,000h,000h ; mov	dword ptr [esp + 4*esi + 0x1ec], eax
 db 00Fh,084h,0FDh,0FEh,0FFh,0FFh ; je	0x4207 <vxgl_fuse_kernel+0x4207>
 db 0F3h,00Fh,010h,05Fh,0F8h ; movss	xmm3, dword ptr [edi - 0x8]
 db 08Dh,084h,01Ch,044h,002h,000h,000h ; lea	eax, [esp + ebx + 0x244]
 db 0F3h,00Fh,059h,019h ; mulss	xmm3, dword ptr [ecx]
 db 0F3h,00Fh,011h,09Ch,01Ch,044h,002h,000h,000h ; movss	dword ptr [esp + ebx + 0x244], xmm3
 db 0F3h,00Fh,010h,05Fh,0FCh ; movss	xmm3, dword ptr [edi - 0x4]
 db 0F3h,00Fh,059h,059h,004h ; mulss	xmm3, dword ptr [ecx + 0x4]
 db 0F3h,00Fh,011h,09Ch,01Ch,048h,002h,000h,000h ; movss	dword ptr [esp + ebx + 0x248], xmm3
 db 0F3h,00Fh,010h,01Fh ; movss	xmm3, dword ptr [edi]
 db 0F3h,00Fh,059h,059h,008h ; mulss	xmm3, dword ptr [ecx + 0x8]
 db 0F3h,00Fh,011h,09Ch,01Ch,04Ch,002h,000h,000h ; movss	dword ptr [esp + ebx + 0x24c], xmm3
 db 0E9h,0D1h,0FEh,0FFh,0FFh ; jmp	0x421e <vxgl_fuse_kernel+0x421e>
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 08Bh,044h,024h,034h ; mov	eax, dword ptr [esp + 0x34]
 db 08Bh,08Ch,024h,0D8h,000h,000h,000h ; mov	ecx, dword ptr [esp + 0xd8]
 db 0F3h,00Fh,010h,0BAh,034h,006h,000h,000h ; movss	xmm7, dword ptr [edx + 0x634]
 db 0F3h,00Fh,010h,00Ch,001h ; movss	xmm1, dword ptr [ecx + eax]
 db 0F3h,00Fh,010h,054h,001h,004h ; movss	xmm2, dword ptr [ecx + eax + 0x4]
 db 0F3h,00Fh,010h,074h,001h,008h ; movss	xmm6, dword ptr [ecx + eax + 0x8]
 db 031h,0C9h ; xor	ecx, ecx
 db 08Bh,054h,024h,068h ; mov	edx, dword ptr [esp + 0x68]
 db 0F3h,00Fh,011h,054h,024h,04Ch ; movss	dword ptr [esp + 0x4c], xmm2
 db 0F3h,00Fh,011h,04Ch,024h,06Ch ; movss	dword ptr [esp + 0x6c], xmm1
 db 0F3h,00Fh,011h,074h,024h,034h ; movss	dword ptr [esp + 0x34], xmm6
 db 0F3h,00Fh,011h,0BCh,024h,0A0h,000h,000h,000h ; movss	dword ptr [esp + 0xa0], xmm7
 db 0EBh,02Ch ; jmp	0x43c3 <vxgl_fuse_kernel+0x43c3>
 db 0F3h,00Fh,010h,04Ch,024h,06Ch ; movss	xmm1, dword ptr [esp + 0x6c]
 db 0F3h,00Fh,010h,054h,024h,04Ch ; movss	xmm2, dword ptr [esp + 0x4c]
 db 0F3h,00Fh,010h,074h,024h,034h ; movss	xmm6, dword ptr [esp + 0x34]
 db 0F3h,00Fh,010h,0BCh,024h,0A0h,000h,000h,000h ; movss	xmm7, dword ptr [esp + 0xa0]
 db 041h ; inc	ecx
 db 081h,0C2h,098h,000h,000h,000h ; add	edx, 0x98
 db 039h,04Ch,024h,02Ch ; cmp	dword ptr [esp + 0x2c], ecx
 db 00Fh,084h,0BFh,001h,000h,000h ; je	0x4582 <vxgl_fuse_kernel+0x4582>
 db 0F3h,00Fh,010h,05Ah,0ECh ; movss	xmm3, dword ptr [edx - 0x14]
 db 0F3h,00Fh,010h,062h,0F0h ; movss	xmm4, dword ptr [edx - 0x10]
 db 08Bh,084h,08Ch,00Ch,002h,000h,000h ; mov	eax, dword ptr [esp + 4*ecx + 0x20c]
 db 0F3h,00Fh,010h,044h,024h,018h ; movss	xmm0, dword ptr [esp + 0x18]
 db 0F3h,00Fh,059h,0D9h ; mulss	xmm3, xmm1
 db 0F3h,00Fh,059h,0E2h ; mulss	xmm4, xmm2
 db 0F3h,00Fh,058h,000h ; addss	xmm0, dword ptr [eax]
 db 0F3h,00Fh,058h,0E3h ; addss	xmm4, xmm3
 db 0F3h,00Fh,010h,05Ah,0F4h ; movss	xmm3, dword ptr [edx - 0xc]
 db 0F3h,00Fh,059h,0DEh ; mulss	xmm3, xmm6
 db 0F3h,00Fh,011h,044h,024h,018h ; movss	dword ptr [esp + 0x18], xmm0
 db 0F3h,00Fh,010h,044h,024h,014h ; movss	xmm0, dword ptr [esp + 0x14]
 db 0F3h,00Fh,058h,040h,004h ; addss	xmm0, dword ptr [eax + 0x4]
 db 0F3h,00Fh,058h,0DCh ; addss	xmm3, xmm4
 db 0F3h,00Fh,011h,044h,024h,014h ; movss	dword ptr [esp + 0x14], xmm0
 db 0F3h,00Fh,010h,044h,024h,024h ; movss	xmm0, dword ptr [esp + 0x24]
 db 0F3h,00Fh,058h,040h,008h ; addss	xmm0, dword ptr [eax + 0x8]
 db 00Fh,02Eh,0DFh ; ucomiss	xmm3, xmm7
 db 0F3h,00Fh,011h,044h,024h,024h ; movss	dword ptr [esp + 0x24], xmm0
 db 076h,08Eh ; jbe	0x43b2 <vxgl_fuse_kernel+0x43b2>
 db 0F3h,00Fh,010h,062h,0F8h ; movss	xmm4, dword ptr [edx - 0x8]
 db 0F3h,00Fh,010h,06Ah,0FCh ; movss	xmm5, dword ptr [edx - 0x4]
 db 08Bh,084h,08Ch,0ECh,001h,000h,000h ; mov	eax, dword ptr [esp + 4*ecx + 0x1ec]
 db 0F3h,00Fh,010h,07Ch,024h,024h ; movss	xmm7, dword ptr [esp + 0x24]
 db 0F3h,00Fh,059h,0E1h ; mulss	xmm4, xmm1
 db 0F3h,00Fh,059h,0EAh ; mulss	xmm5, xmm2
 db 0F3h,00Fh,010h,054h,024h,018h ; movss	xmm2, dword ptr [esp + 0x18]
 db 0F3h,00Fh,010h,04Ch,024h,014h ; movss	xmm1, dword ptr [esp + 0x14]
 db 0F3h,00Fh,058h,0ECh ; addss	xmm5, xmm4
 db 0F3h,00Fh,010h,022h ; movss	xmm4, dword ptr [edx]
 db 0F3h,00Fh,059h,0E6h ; mulss	xmm4, xmm6
 db 0F3h,00Fh,010h,070h,004h ; movss	xmm6, dword ptr [eax + 0x4]
 db 0F3h,00Fh,059h,0F3h ; mulss	xmm6, xmm3
 db 0F3h,00Fh,058h,0E5h ; addss	xmm4, xmm5
 db 0F3h,00Fh,010h,028h ; movss	xmm5, dword ptr [eax]
 db 0F3h,00Fh,059h,0EBh ; mulss	xmm5, xmm3
 db 0F3h,00Fh,059h,058h,008h ; mulss	xmm3, dword ptr [eax + 0x8]
 db 0F3h,00Fh,058h,0CEh ; addss	xmm1, xmm6
 db 00Fh,02Eh,0A4h,024h,0A0h,000h,000h,000h ; ucomiss	xmm4, dword ptr [esp + 0xa0]
 db 0F3h,00Fh,058h,0D5h ; addss	xmm2, xmm5
 db 0F3h,00Fh,058h,0FBh ; addss	xmm7, xmm3
 db 0F3h,00Fh,011h,04Ch,024h,014h ; movss	dword ptr [esp + 0x14], xmm1
 db 0F3h,00Fh,011h,054h,024h,018h ; movss	dword ptr [esp + 0x18], xmm2
 db 0F3h,00Fh,011h,07Ch,024h,024h ; movss	dword ptr [esp + 0x24], xmm7
 db 00Fh,086h,0F6h,0FEh,0FFh,0FFh ; jbe	0x4397 <vxgl_fuse_kernel+0x4397>
 db 08Bh,045h,008h ; mov	eax, dword ptr [ebp + 0x8]
 db 083h,0B8h,0ECh,000h,000h,000h,000h ; cmp	dword ptr [eax + 0xec], 0x0
 db 00Fh,085h,0E6h,0FEh,0FFh,0FFh ; jne	0x4397 <vxgl_fuse_kernel+0x4397>
 db 0F3h,00Fh,010h,0A8h,010h,006h,000h,000h ; movss	xmm5, dword ptr [eax + 0x610]
 db 08Bh,0B4h,08Ch,0CCh,001h,000h,000h ; mov	esi, dword ptr [esp + 4*ecx + 0x1cc]
 db 0F3h,00Fh,010h,074h,024h,034h ; movss	xmm6, dword ptr [esp + 0x34]
 db 0F3h,00Fh,010h,0BCh,024h,0A0h,000h,000h,000h ; movss	xmm7, dword ptr [esp + 0xa0]
 db 0F3h,00Fh,059h,0ECh ; mulss	xmm5, xmm4
 db 0F3h,00Fh,02Ch,0FDh ; cvttss2si	edi, xmm5
 db 081h,0FFh,0FFh,000h,000h,000h ; cmp	edi, 0xff
 db 075h,018h ; jne	0x44f7 <vxgl_fuse_kernel+0x44f7>
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,018h ; movss	xmm3, dword ptr [eax]
 db 00Fh,02Eh,0DCh ; ucomiss	xmm3, xmm4
 db 00Fh,085h,04Bh,029h,000h,000h ; jne	0x6e3b <vxgl_fuse_kernel+0x6e3b>
 db 07Bh,039h ; jnp	0x452b <vxgl_fuse_kernel+0x452b>
 db 0E9h,044h,029h,000h,000h ; jmp	0x6e3b <vxgl_fuse_kernel+0x6e3b>
 db 00Fh,083h,03Eh,029h,000h,000h ; jae	0x6e3b <vxgl_fuse_kernel+0x6e3b>
 db 00Fh,057h,0E4h ; xorps	xmm4, xmm4
 db 0F3h,00Fh,02Ah,0E7h ; cvtsi2ss	xmm4, edi
 db 08Bh,080h,038h,001h,000h,000h ; mov	eax, dword ptr [eax + 0x138]
 db 0F3h,00Fh,010h,034h,0B8h ; movss	xmm6, dword ptr [eax + 4*edi]
 db 0F3h,00Fh,010h,05Ch,0B8h,004h ; movss	xmm3, dword ptr [eax + 4*edi + 0x4]
 db 0F3h,00Fh,05Ch,0DEh ; subss	xmm3, xmm6
 db 0F3h,00Fh,05Ch,0ECh ; subss	xmm5, xmm4
 db 0F3h,00Fh,059h,0DDh ; mulss	xmm3, xmm5
 db 0F3h,00Fh,058h,0DEh ; addss	xmm3, xmm6
 db 0F3h,00Fh,010h,074h,024h,034h ; movss	xmm6, dword ptr [esp + 0x34]
 db 0F3h,00Fh,010h,026h ; movss	xmm4, dword ptr [esi]
 db 0F3h,00Fh,010h,06Eh,004h ; movss	xmm5, dword ptr [esi + 0x4]
 db 0F3h,00Fh,010h,054h,024h,014h ; movss	xmm2, dword ptr [esp + 0x14]
 db 0F3h,00Fh,010h,04Ch,024h,024h ; movss	xmm1, dword ptr [esp + 0x24]
 db 0F3h,00Fh,010h,044h,024h,018h ; movss	xmm0, dword ptr [esp + 0x18]
 db 0F3h,00Fh,059h,0E3h ; mulss	xmm4, xmm3
 db 0F3h,00Fh,059h,0EBh ; mulss	xmm5, xmm3
 db 0F3h,00Fh,059h,05Eh,008h ; mulss	xmm3, dword ptr [esi + 0x8]
 db 0F3h,00Fh,058h,0D5h ; addss	xmm2, xmm5
 db 0F3h,00Fh,058h,0CBh ; addss	xmm1, xmm3
 db 0F3h,00Fh,058h,0C4h ; addss	xmm0, xmm4
 db 0F3h,00Fh,011h,054h,024h,014h ; movss	dword ptr [esp + 0x14], xmm2
 db 0F3h,00Fh,011h,04Ch,024h,024h ; movss	dword ptr [esp + 0x24], xmm1
 db 0F3h,00Fh,010h,054h,024h,04Ch ; movss	xmm2, dword ptr [esp + 0x4c]
 db 0F3h,00Fh,010h,04Ch,024h,06Ch ; movss	xmm1, dword ptr [esp + 0x6c]
 db 0F3h,00Fh,011h,044h,024h,018h ; movss	dword ptr [esp + 0x18], xmm0
 db 0E9h,030h,0FEh,0FFh,0FFh ; jmp	0x43b2 <vxgl_fuse_kernel+0x43b2>
 db 0F3h,00Fh,010h,074h,024h,038h ; movss	xmm6, dword ptr [esp + 0x38]
 db 066h,00Fh,06Eh,04Ch,024h,024h ; movd	xmm1, dword ptr [esp + 0x24]
 db 0F3h,00Fh,010h,054h,024h,014h ; movss	xmm2, dword ptr [esp + 0x14]
 db 0F3h,00Fh,010h,07Ch,024h,030h ; movss	xmm7, dword ptr [esp + 0x30]
 db 066h,00Fh,06Eh,044h,024h,018h ; movd	xmm0, dword ptr [esp + 0x18]
 db 00Fh,028h,0E6h ; movaps	xmm4, xmm6
 db 00Fh,028h,0DEh ; movaps	xmm3, xmm6
 db 00Fh,028h,0EEh ; movaps	xmm5, xmm6
 db 066h,00Fh,07Eh,0CBh ; movd	ebx, xmm1
 db 066h,00Fh,07Eh,0C1h ; movd	ecx, xmm0
 db 0F3h,00Fh,059h,0E1h ; mulss	xmm4, xmm1
 db 0F3h,00Fh,059h,0DAh ; mulss	xmm3, xmm2
 db 0F3h,00Fh,059h,0E8h ; mulss	xmm5, xmm0
 db 00Fh,028h,0CAh ; movaps	xmm1, xmm2
 db 0F3h,00Fh,010h,094h,024h,0D0h,000h,000h,000h ; movss	xmm2, dword ptr [esp + 0xd0]
 db 066h,00Fh,07Eh,0CFh ; movd	edi, xmm1
 db 081h,0FBh,000h,000h,07Fh,03Fh ; cmp	ebx, 0x3f7f0000
 db 089h,04Ch,024h,018h ; mov	dword ptr [esp + 0x18], ecx
 db 0F3h,00Fh,058h,0E7h ; addss	xmm4, xmm7
 db 0F3h,00Fh,058h,0DFh ; addss	xmm3, xmm7
 db 0F3h,00Fh,058h,0EFh ; addss	xmm5, xmm7
 db 066h,00Fh,07Eh,0E0h ; movd	eax, xmm4
 db 00Fh,028h,0E6h ; movaps	xmm4, xmm6
 db 066h,00Fh,07Eh,0DEh ; movd	esi, xmm3
 db 0F3h,00Fh,011h,06Ch,024h,014h ; movss	dword ptr [esp + 0x14], xmm5
 db 0F3h,00Fh,059h,0E2h ; mulss	xmm4, xmm2
 db 00Fh,0B6h,0D0h ; movzx	edx, al
 db 0B8h,0FFh,000h,000h,000h ; mov	eax, 0xff
 db 00Fh,04Dh,0D0h ; cmovge	edx, eax
 db 085h,0DBh ; test	ebx, ebx
 db 0BBh,000h,000h,000h,000h ; mov	ebx, 0x0
 db 0B8h,000h,0FFh,000h,000h ; mov	eax, 0xff00
 db 0F3h,00Fh,058h,0E7h ; addss	xmm4, xmm7
 db 00Fh,048h,0D3h ; cmovs	edx, ebx
 db 0C1h,0E6h,008h ; shl	esi, 0x8
 db 081h,0FFh,000h,000h,07Fh,03Fh ; cmp	edi, 0x3f7f0000
 db 00Fh,0B7h,0F6h ; movzx	esi, si
 db 00Fh,04Dh,0F0h ; cmovge	esi, eax
 db 085h,0FFh ; test	edi, edi
 db 00Fh,0B6h,07Ch,024h,014h ; movzx	edi, byte ptr [esp + 0x14]
 db 00Fh,048h,0F3h ; cmovs	esi, ebx
 db 0C1h,0E7h,010h ; shl	edi, 0x10
 db 0BBh,000h,000h,0FFh,000h ; mov	ebx, 0xff0000
 db 081h,0F9h,000h,000h,07Fh,03Fh ; cmp	ecx, 0x3f7f0000
 db 066h,00Fh,07Eh,0D1h ; movd	ecx, xmm2
 db 066h,00Fh,07Eh,0E0h ; movd	eax, xmm4
 db 00Fh,04Dh,0FBh ; cmovge	edi, ebx
 db 083h,07Ch,024h,018h,000h ; cmp	dword ptr [esp + 0x18], 0x0
 db 0BBh,000h,000h,000h,000h ; mov	ebx, 0x0
 db 00Fh,048h,0FBh ; cmovs	edi, ebx
 db 0BBh,000h,000h,000h,0FFh ; mov	ebx, 0xff000000
 db 0C1h,0E0h,018h ; shl	eax, 0x18
 db 081h,0F9h,000h,000h,07Fh,03Fh ; cmp	ecx, 0x3f7f0000
 db 00Fh,04Dh,0C3h ; cmovge	eax, ebx
 db 085h,0C9h ; test	ecx, ecx
 db 0BBh,000h,000h,000h,000h ; mov	ebx, 0x0
 db 08Bh,04Ch,024h,010h ; mov	ecx, dword ptr [esp + 0x10]
 db 00Fh,048h,0C3h ; cmovs	eax, ebx
 db 00Fh,0AFh,04Ch,024h,058h ; imul	ecx, dword ptr [esp + 0x58]
 db 08Bh,05Ch,024h,054h ; mov	ebx, dword ptr [esp + 0x54]
 db 009h,0D0h ; or	eax, edx
 db 08Bh,054h,024h,00Ch ; mov	edx, dword ptr [esp + 0xc]
 db 009h,0F0h ; or	eax, esi
 db 009h,0F8h ; or	eax, edi
 db 080h,0BCh,024h,0CCh,000h,000h,000h,000h ; cmp	byte ptr [esp + 0xcc], 0x0
 db 0F3h,00Fh,010h,004h,00Bh ; movss	xmm0, dword ptr [ebx + ecx]
 db 0F3h,00Fh,059h,084h,024h,030h,001h,000h,000h ; mulss	xmm0, dword ptr [esp + 0x130]
 db 0F3h,00Fh,058h,084h,024h,010h,001h,000h,000h ; addss	xmm0, dword ptr [esp + 0x110]
 db 0F3h,00Fh,011h,002h ; movss	dword ptr [edx], xmm0
 db 00Fh,084h,0C2h,000h,000h,000h ; je	0x4772 <vxgl_fuse_kernel+0x4772>
 db 0F3h,00Fh,010h,044h,00Bh,004h ; movss	xmm0, dword ptr [ebx + ecx + 0x4]
 db 083h,07Ch,024h,060h,000h ; cmp	dword ptr [esp + 0x60], 0x0
 db 08Bh,074h,024h,020h ; mov	esi, dword ptr [esp + 0x20]
 db 08Bh,07Ch,024h,010h ; mov	edi, dword ptr [esp + 0x10]
 db 0F3h,00Fh,059h,084h,024h,0F0h,000h,000h,000h ; mulss	xmm0, dword ptr [esp + 0xf0]
 db 0F3h,00Fh,058h,084h,024h,0B0h,000h,000h,000h ; addss	xmm0, dword ptr [esp + 0xb0]
 db 0F3h,00Fh,011h,042h,004h ; movss	dword ptr [edx + 0x4], xmm0
 db 0F3h,00Fh,010h,044h,00Bh,008h ; movss	xmm0, dword ptr [ebx + ecx + 0x8]
 db 0F3h,00Fh,059h,084h,024h,0E0h,000h,000h,000h ; mulss	xmm0, dword ptr [esp + 0xe0]
 db 0F3h,00Fh,058h,044h,024h,070h ; addss	xmm0, dword ptr [esp + 0x70]
 db 0F3h,00Fh,011h,042h,008h ; movss	dword ptr [edx + 0x8], xmm0
 db 0F3h,00Fh,010h,044h,00Bh,00Ch ; movss	xmm0, dword ptr [ebx + ecx + 0xc]
 db 08Bh,05Ch,024h,028h ; mov	ebx, dword ptr [esp + 0x28]
 db 0F3h,00Fh,011h,042h,00Ch ; movss	dword ptr [edx + 0xc], xmm0
 db 089h,042h,010h ; mov	dword ptr [edx + 0x10], eax
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 00Fh,084h,085h,003h,000h,000h ; je	0x4a94 <vxgl_fuse_kernel+0x4a94>
 db 08Bh,082h,0A8h,000h,000h,000h ; mov	eax, dword ptr [edx + 0xa8]
 db 08Bh,08Ah,0A4h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xa4]
 db 00Fh,0AFh,0C7h ; imul	eax, edi
 db 083h,0BAh,0A0h,000h,000h,000h,000h ; cmp	dword ptr [edx + 0xa0], 0x0
 db 00Fh,084h,004h,002h,000h,000h ; je	0x492f <vxgl_fuse_kernel+0x492f>
 db 0F3h,00Fh,010h,00Ch,001h ; movss	xmm1, dword ptr [ecx + eax]
 db 0F3h,00Fh,010h,044h,001h,004h ; movss	xmm0, dword ptr [ecx + eax + 0x4]
 db 0F3h,00Fh,059h,08Ah,0B0h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb0]
 db 0F3h,00Fh,059h,082h,0B4h,000h,000h,000h ; mulss	xmm0, dword ptr [edx + 0xb4]
 db 08Bh,092h,0ACh,000h,000h,000h ; mov	edx, dword ptr [edx + 0xac]
 db 083h,0FAh,003h ; cmp	edx, 0x3
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 00Fh,084h,002h,002h,000h,000h ; je	0x495b <vxgl_fuse_kernel+0x495b>
 db 083h,0FAh,002h ; cmp	edx, 0x2
 db 00Fh,085h,018h,002h,000h,000h ; jne	0x497a <vxgl_fuse_kernel+0x497a>
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,058h,082h,0BCh,000h,000h,000h ; addss	xmm0, dword ptr [edx + 0xbc]
 db 0E9h,02Fh,002h,000h,000h ; jmp	0x49a1 <vxgl_fuse_kernel+0x49a1>
 db 08Bh,0BCh,024h,0DCh,000h,000h,000h ; mov	edi, dword ptr [esp + 0xdc]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 08Bh,05Ch,024h,028h ; mov	ebx, dword ptr [esp + 0x28]
 db 083h,0FFh,004h ; cmp	edi, 0x4
 db 072h,047h ; jb	0x47cc <vxgl_fuse_kernel+0x47cc>
 db 08Bh,074h,024h,054h ; mov	esi, dword ptr [esp + 0x54]
 db 08Bh,07Ch,024h,00Ch ; mov	edi, dword ptr [esp + 0xc]
 db 0F3h,00Fh,010h,044h,00Eh,004h ; movss	xmm0, dword ptr [esi + ecx + 0x4]
 db 0F3h,00Fh,059h,084h,024h,0F0h,000h,000h,000h ; mulss	xmm0, dword ptr [esp + 0xf0]
 db 0F3h,00Fh,058h,084h,024h,0B0h,000h,000h,000h ; addss	xmm0, dword ptr [esp + 0xb0]
 db 0F3h,00Fh,011h,047h,004h ; movss	dword ptr [edi + 0x4], xmm0
 db 0F3h,00Fh,010h,044h,00Eh,008h ; movss	xmm0, dword ptr [esi + ecx + 0x8]
 db 0F3h,00Fh,059h,084h,024h,0E0h,000h,000h,000h ; mulss	xmm0, dword ptr [esp + 0xe0]
 db 0F3h,00Fh,058h,044h,024h,070h ; addss	xmm0, dword ptr [esp + 0x70]
 db 0F3h,00Fh,011h,047h,008h ; movss	dword ptr [edi + 0x8], xmm0
 db 0F3h,00Fh,010h,044h,00Eh,00Ch ; movss	xmm0, dword ptr [esi + ecx + 0xc]
 db 0EBh,070h ; jmp	0x483c <vxgl_fuse_kernel+0x483c>
 db 083h,0FFh,001h ; cmp	edi, 0x1
 db 076h,04Ah ; jbe	0x481b <vxgl_fuse_kernel+0x481b>
 db 08Bh,074h,024h,054h ; mov	esi, dword ptr [esp + 0x54]
 db 083h,0FFh,003h ; cmp	edi, 0x3
 db 08Bh,07Ch,024h,00Ch ; mov	edi, dword ptr [esp + 0xc]
 db 0F3h,00Fh,010h,044h,00Eh,004h ; movss	xmm0, dword ptr [esi + ecx + 0x4]
 db 0F3h,00Fh,059h,084h,024h,0F0h,000h,000h,000h ; mulss	xmm0, dword ptr [esp + 0xf0]
 db 0F3h,00Fh,058h,084h,024h,0B0h,000h,000h,000h ; addss	xmm0, dword ptr [esp + 0xb0]
 db 0F3h,00Fh,011h,047h,004h ; movss	dword ptr [edi + 0x4], xmm0
 db 00Fh,028h,044h,024h,070h ; movaps	xmm0, xmmword ptr [esp + 0x70]
 db 075h,031h ; jne	0x4831 <vxgl_fuse_kernel+0x4831>
 db 08Bh,074h,024h,054h ; mov	esi, dword ptr [esp + 0x54]
 db 0F3h,00Fh,010h,044h,00Eh,008h ; movss	xmm0, dword ptr [esi + ecx + 0x8]
 db 0F3h,00Fh,059h,084h,024h,0E0h,000h,000h,000h ; mulss	xmm0, dword ptr [esp + 0xe0]
 db 0F3h,00Fh,058h,044h,024h,070h ; addss	xmm0, dword ptr [esp + 0x70]
 db 0EBh,016h ; jmp	0x4831 <vxgl_fuse_kernel+0x4831>
 db 00Fh,028h,084h,024h,0B0h,000h,000h,000h ; movaps	xmm0, xmmword ptr [esp + 0xb0]
 db 08Bh,07Ch,024h,00Ch ; mov	edi, dword ptr [esp + 0xc]
 db 0F3h,00Fh,011h,047h,004h ; movss	dword ptr [edi + 0x4], xmm0
 db 00Fh,028h,044h,024h,070h ; movaps	xmm0, xmmword ptr [esp + 0x70]
 db 0F3h,00Fh,011h,047h,008h ; movss	dword ptr [edi + 0x8], xmm0
 db 0F3h,00Fh,010h,044h,024h,048h ; movss	xmm0, dword ptr [esp + 0x48]
 db 083h,07Ch,024h,050h,000h ; cmp	dword ptr [esp + 0x50], 0x0
 db 0F3h,00Fh,011h,047h,00Ch ; movss	dword ptr [edi + 0xc], xmm0
 db 089h,047h,010h ; mov	dword ptr [edi + 0x10], eax
 db 074h,072h ; je	0x48bd <vxgl_fuse_kernel+0x48bd>
 db 083h,07Ch,024h,060h,000h ; cmp	dword ptr [esp + 0x60], 0x0
 db 08Bh,07Ch,024h,010h ; mov	edi, dword ptr [esp + 0x10]
 db 00Fh,084h,0DCh,000h,000h,000h ; je	0x4936 <vxgl_fuse_kernel+0x4936>
 db 08Bh,082h,0A8h,000h,000h,000h ; mov	eax, dword ptr [edx + 0xa8]
 db 08Bh,08Ah,0A4h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xa4]
 db 00Fh,0AFh,0C7h ; imul	eax, edi
 db 083h,0BAh,0A0h,000h,000h,000h,000h ; cmp	dword ptr [edx + 0xa0], 0x0
 db 00Fh,084h,0DBh,000h,000h,000h ; je	0x4951 <vxgl_fuse_kernel+0x4951>
 db 0F3h,00Fh,010h,00Ch,001h ; movss	xmm1, dword ptr [ecx + eax]
 db 0F3h,00Fh,010h,044h,001h,004h ; movss	xmm0, dword ptr [ecx + eax + 0x4]
 db 0F3h,00Fh,059h,08Ah,0B0h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb0]
 db 0F3h,00Fh,059h,082h,0B4h,000h,000h,000h ; mulss	xmm0, dword ptr [edx + 0xb4]
 db 08Bh,092h,0ACh,000h,000h,000h ; mov	edx, dword ptr [edx + 0xac]
 db 083h,0FAh,003h ; cmp	edx, 0x3
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 00Fh,084h,04Ch,002h,000h,000h ; je	0x4af0 <vxgl_fuse_kernel+0x4af0>
 db 083h,0FAh,002h ; cmp	edx, 0x2
 db 00Fh,085h,062h,002h,000h,000h ; jne	0x4b0f <vxgl_fuse_kernel+0x4b0f>
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,058h,082h,0BCh,000h,000h,000h ; addss	xmm0, dword ptr [edx + 0xbc]
 db 0E9h,079h,002h,000h,000h ; jmp	0x4b36 <vxgl_fuse_kernel+0x4b36>
 db 083h,07Ch,024h,060h,000h ; cmp	dword ptr [esp + 0x60], 0x0
 db 08Bh,07Ch,024h,010h ; mov	edi, dword ptr [esp + 0x10]
 db 00Fh,084h,056h,003h,000h,000h ; je	0x4c22 <vxgl_fuse_kernel+0x4c22>
 db 08Bh,082h,0A8h,000h,000h,000h ; mov	eax, dword ptr [edx + 0xa8]
 db 08Bh,08Ah,0A4h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xa4]
 db 00Fh,0AFh,0C7h ; imul	eax, edi
 db 083h,0BAh,0A0h,000h,000h,000h,000h ; cmp	dword ptr [edx + 0xa0], 0x0
 db 00Fh,084h,0FEh,001h,000h,000h ; je	0x4ae6 <vxgl_fuse_kernel+0x4ae6>
 db 0F3h,00Fh,010h,00Ch,001h ; movss	xmm1, dword ptr [ecx + eax]
 db 0F3h,00Fh,010h,044h,001h,004h ; movss	xmm0, dword ptr [ecx + eax + 0x4]
 db 0F3h,00Fh,059h,08Ah,0B0h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb0]
 db 0F3h,00Fh,059h,082h,0B4h,000h,000h,000h ; mulss	xmm0, dword ptr [edx + 0xb4]
 db 08Bh,092h,0ACh,000h,000h,000h ; mov	edx, dword ptr [edx + 0xac]
 db 083h,0FAh,003h ; cmp	edx, 0x3
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 00Fh,084h,093h,003h,000h,000h ; je	0x4ca9 <vxgl_fuse_kernel+0x4ca9>
 db 083h,0FAh,002h ; cmp	edx, 0x2
 db 00Fh,085h,0A9h,003h,000h,000h ; jne	0x4cc8 <vxgl_fuse_kernel+0x4cc8>
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,058h,082h,0BCh,000h,000h,000h ; addss	xmm0, dword ptr [edx + 0xbc]
 db 0E9h,0C0h,003h,000h,000h ; jmp	0x4cef <vxgl_fuse_kernel+0x4cef>
 db 0F3h,00Fh,010h,004h,001h ; movss	xmm0, dword ptr [ecx + eax]
 db 0EBh,06Bh ; jmp	0x49a1 <vxgl_fuse_kernel+0x49a1>
 db 08Bh,044h,024h,00Ch ; mov	eax, dword ptr [esp + 0xc]
 db 066h,0C7h,040h,014h,000h,000h ; mov	word ptr [eax + 0x14], 0x0
 db 0C6h,040h,016h,000h ; mov	byte ptr [eax + 0x16], 0x0
 db 085h,0DBh ; test	ebx, ebx
 db 00Fh,085h,0DEh,002h,000h,000h ; jne	0x4c2a <vxgl_fuse_kernel+0x4c2a>
 db 0E9h,092h,0F7h,0FFh,0FFh ; jmp	0x40e3 <vxgl_fuse_kernel+0x40e3>
 db 0F3h,00Fh,010h,004h,001h ; movss	xmm0, dword ptr [ecx + eax]
 db 0E9h,0DBh,001h,000h,000h ; jmp	0x4b36 <vxgl_fuse_kernel+0x4b36>
 db 0F3h,00Fh,010h,04Ch,001h,008h ; movss	xmm1, dword ptr [ecx + eax + 0x8]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,059h,08Ah,0B8h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb8]
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,058h,082h,0BCh,000h,000h,000h ; addss	xmm0, dword ptr [edx + 0xbc]
 db 0EBh,027h ; jmp	0x49a1 <vxgl_fuse_kernel+0x49a1>
 db 0F3h,00Fh,010h,04Ch,001h,008h ; movss	xmm1, dword ptr [ecx + eax + 0x8]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,010h,054h,001h,00Ch ; movss	xmm2, dword ptr [ecx + eax + 0xc]
 db 0F3h,00Fh,059h,08Ah,0B8h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb8]
 db 0F3h,00Fh,059h,092h,0BCh,000h,000h,000h ; mulss	xmm2, dword ptr [edx + 0xbc]
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,058h,0C2h ; addss	xmm0, xmm2
 db 0F3h,00Fh,010h,08Ah,03Ch,006h,000h,000h ; movss	xmm1, dword ptr [edx + 0x63c]
 db 08Bh,082h,09Ch,000h,000h,000h ; mov	eax, dword ptr [edx + 0x9c]
 db 083h,0F8h,002h ; cmp	eax, 0x2
 db 00Fh,054h,0C8h ; andps	xmm1, xmm0
 db 074h,036h ; je	0x49ed <vxgl_fuse_kernel+0x49ed>
 db 083h,0F8h,001h ; cmp	eax, 0x1
 db 075h,03Bh ; jne	0x49f7 <vxgl_fuse_kernel+0x49f7>
 db 0F3h,00Fh,010h,092h,0C0h,000h,000h,000h ; movss	xmm2, dword ptr [edx + 0xc0]
 db 0F3h,00Fh,010h,082h,034h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x634]
 db 089h,0F3h ; mov	ebx, esi
 db 0F3h,00Fh,05Ch,0D1h ; subss	xmm2, xmm1
 db 0F3h,00Fh,059h,092h,0C4h,000h,000h,000h ; mulss	xmm2, dword ptr [edx + 0xc4]
 db 00Fh,02Eh,0C2h ; ucomiss	xmm0, xmm2
 db 077h,07Dh ; ja	0x4a5c <vxgl_fuse_kernel+0x4a5c>
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,000h ; movss	xmm0, dword ptr [eax]
 db 0F3h,00Fh,05Dh,0C2h ; minss	xmm0, xmm2
 db 0EBh,06Fh ; jmp	0x4a5c <vxgl_fuse_kernel+0x4a5c>
 db 0F3h,00Fh,010h,082h,0C4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xc4]
 db 0EBh,00Ch ; jmp	0x4a03 <vxgl_fuse_kernel+0x4a03>
 db 0F3h,00Fh,010h,082h,0C4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xc4]
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 089h,0F3h ; mov	ebx, esi
 db 00Fh,057h,0C0h ; xorps	xmm0, xmm0
 db 0F3h,00Fh,05Ah,0C1h ; cvtss2sd	xmm0, xmm1
 db 0F2h,00Fh,059h,082h,040h,006h,000h,000h ; mulsd	xmm0, qword ptr [edx + 0x640]
 db 00Fh,057h,0C9h ; xorps	xmm1, xmm1
 db 0F2h,00Fh,05Ah,0C8h ; cvtsd2ss	xmm1, xmm0
 db 0F3h,00Fh,02Ch,0C1h ; cvttss2si	eax, xmm1
 db 03Dh,0FFh,000h,000h,000h ; cmp	eax, 0xff
 db 072h,00Ah ; jb	0x4a34 <vxgl_fuse_kernel+0x4a34>
 db 0F3h,00Fh,010h,082h,030h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x630]
 db 0EBh,028h ; jmp	0x4a5c <vxgl_fuse_kernel+0x4a5c>
 db 00Fh,057h,0D2h ; xorps	xmm2, xmm2
 db 0F3h,00Fh,02Ah,0D0h ; cvtsi2ss	xmm2, eax
 db 08Bh,08Ah,0C8h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xc8]
 db 0F3h,00Fh,010h,01Ch,081h ; movss	xmm3, dword ptr [ecx + 4*eax]
 db 0F3h,00Fh,010h,044h,081h,004h ; movss	xmm0, dword ptr [ecx + 4*eax + 0x4]
 db 0F3h,00Fh,05Ch,0C3h ; subss	xmm0, xmm3
 db 0F3h,00Fh,05Ch,0CAh ; subss	xmm1, xmm2
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,058h,0C3h ; addss	xmm0, xmm3
 db 00Fh,028h,0CEh ; movaps	xmm1, xmm6
 db 066h,00Fh,07Eh,0C1h ; movd	ecx, xmm0
 db 0BEh,0FFh,000h,000h,000h ; mov	esi, 0xff
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 081h,0F9h,000h,000h,07Fh,03Fh ; cmp	ecx, 0x3f7f0000
 db 0F3h,00Fh,058h,0CFh ; addss	xmm1, xmm7
 db 066h,00Fh,07Eh,0C8h ; movd	eax, xmm1
 db 00Fh,04Dh,0C6h ; cmovge	eax, esi
 db 085h,0C9h ; test	ecx, ecx
 db 0B9h,000h,000h,000h,000h ; mov	ecx, 0x0
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 00Fh,048h,0C1h ; cmovs	eax, ecx
 db 088h,046h,017h ; mov	byte ptr [esi + 0x17], al
 db 089h,0DEh ; mov	esi, ebx
 db 08Bh,05Ch,024h,028h ; mov	ebx, dword ptr [esp + 0x28]
 db 085h,0DBh ; test	ebx, ebx
 db 00Fh,084h,047h,0F6h,0FFh,0FFh ; je	0x40e3 <vxgl_fuse_kernel+0x40e3>
 db 089h,0F8h ; mov	eax, edi
 db 08Bh,08Ch,024h,00Ch,001h,000h,000h ; mov	ecx, dword ptr [esp + 0x10c]
 db 00Fh,0AFh,044h,024h,044h ; imul	eax, dword ptr [esp + 0x44]
 db 083h,0FBh,001h ; cmp	ebx, 0x1
 db 0F2h,00Fh,010h,004h,006h ; movsd	xmm0, qword ptr [esi + eax]
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 0F2h,00Fh,011h,004h,00Eh ; movsd	qword ptr [esi + ecx], xmm0
 db 00Fh,084h,022h,0F6h,0FFh,0FFh ; je	0x40e3 <vxgl_fuse_kernel+0x40e3>
 db 089h,0F8h ; mov	eax, edi
 db 08Bh,04Ch,024h,040h ; mov	ecx, dword ptr [esp + 0x40]
 db 00Fh,0AFh,044h,024h,05Ch ; imul	eax, dword ptr [esp + 0x5c]
 db 0F2h,00Fh,010h,004h,001h ; movsd	xmm0, qword ptr [ecx + eax]
 db 08Bh,044h,024h,00Ch ; mov	eax, dword ptr [esp + 0xc]
 db 08Bh,08Ch,024h,008h,001h,000h,000h ; mov	ecx, dword ptr [esp + 0x108]
 db 0F2h,00Fh,011h,004h,008h ; movsd	qword ptr [eax + ecx], xmm0
 db 0E9h,0FDh,0F5h,0FFh,0FFh ; jmp	0x40e3 <vxgl_fuse_kernel+0x40e3>
 db 0F3h,00Fh,010h,004h,001h ; movss	xmm0, dword ptr [ecx + eax]
 db 0E9h,0FFh,001h,000h,000h ; jmp	0x4cef <vxgl_fuse_kernel+0x4cef>
 db 0F3h,00Fh,010h,04Ch,001h,008h ; movss	xmm1, dword ptr [ecx + eax + 0x8]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,059h,08Ah,0B8h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb8]
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,058h,082h,0BCh,000h,000h,000h ; addss	xmm0, dword ptr [edx + 0xbc]
 db 0EBh,027h ; jmp	0x4b36 <vxgl_fuse_kernel+0x4b36>
 db 0F3h,00Fh,010h,04Ch,001h,008h ; movss	xmm1, dword ptr [ecx + eax + 0x8]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,010h,054h,001h,00Ch ; movss	xmm2, dword ptr [ecx + eax + 0xc]
 db 0F3h,00Fh,059h,08Ah,0B8h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb8]
 db 0F3h,00Fh,059h,092h,0BCh,000h,000h,000h ; mulss	xmm2, dword ptr [edx + 0xbc]
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,058h,0C2h ; addss	xmm0, xmm2
 db 0F3h,00Fh,010h,08Ah,03Ch,006h,000h,000h ; movss	xmm1, dword ptr [edx + 0x63c]
 db 08Bh,082h,09Ch,000h,000h,000h ; mov	eax, dword ptr [edx + 0x9c]
 db 083h,0F8h,002h ; cmp	eax, 0x2
 db 00Fh,054h,0C8h ; andps	xmm1, xmm0
 db 074h,034h ; je	0x4b80 <vxgl_fuse_kernel+0x4b80>
 db 083h,0F8h,001h ; cmp	eax, 0x1
 db 075h,039h ; jne	0x4b8a <vxgl_fuse_kernel+0x4b8a>
 db 0F3h,00Fh,010h,092h,0C0h,000h,000h,000h ; movss	xmm2, dword ptr [edx + 0xc0]
 db 0F3h,00Fh,010h,082h,034h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x634]
 db 0F3h,00Fh,05Ch,0D1h ; subss	xmm2, xmm1
 db 0F3h,00Fh,059h,092h,0C4h,000h,000h,000h ; mulss	xmm2, dword ptr [edx + 0xc4]
 db 00Fh,02Eh,0C2h ; ucomiss	xmm0, xmm2
 db 077h,07Bh ; ja	0x4bed <vxgl_fuse_kernel+0x4bed>
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,000h ; movss	xmm0, dword ptr [eax]
 db 0F3h,00Fh,05Dh,0C2h ; minss	xmm0, xmm2
 db 0EBh,06Dh ; jmp	0x4bed <vxgl_fuse_kernel+0x4bed>
 db 0F3h,00Fh,010h,082h,0C4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xc4]
 db 0EBh,00Ch ; jmp	0x4b96 <vxgl_fuse_kernel+0x4b96>
 db 0F3h,00Fh,010h,082h,0C4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xc4]
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 00Fh,057h,0C0h ; xorps	xmm0, xmm0
 db 0F3h,00Fh,05Ah,0C1h ; cvtss2sd	xmm0, xmm1
 db 0F2h,00Fh,059h,082h,040h,006h,000h,000h ; mulsd	xmm0, qword ptr [edx + 0x640]
 db 00Fh,057h,0C9h ; xorps	xmm1, xmm1
 db 0F2h,00Fh,05Ah,0C8h ; cvtsd2ss	xmm1, xmm0
 db 0F3h,00Fh,02Ch,0C1h ; cvttss2si	eax, xmm1
 db 03Dh,0FFh,000h,000h,000h ; cmp	eax, 0xff
 db 072h,00Ah ; jb	0x4bc5 <vxgl_fuse_kernel+0x4bc5>
 db 0F3h,00Fh,010h,082h,030h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x630]
 db 0EBh,028h ; jmp	0x4bed <vxgl_fuse_kernel+0x4bed>
 db 00Fh,057h,0D2h ; xorps	xmm2, xmm2
 db 0F3h,00Fh,02Ah,0D0h ; cvtsi2ss	xmm2, eax
 db 08Bh,08Ah,0C8h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xc8]
 db 0F3h,00Fh,010h,01Ch,081h ; movss	xmm3, dword ptr [ecx + 4*eax]
 db 0F3h,00Fh,010h,044h,081h,004h ; movss	xmm0, dword ptr [ecx + 4*eax + 0x4]
 db 0F3h,00Fh,05Ch,0C3h ; subss	xmm0, xmm3
 db 0F3h,00Fh,05Ch,0CAh ; subss	xmm1, xmm2
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,058h,0C3h ; addss	xmm0, xmm3
 db 00Fh,028h,0CEh ; movaps	xmm1, xmm6
 db 066h,00Fh,07Eh,0C1h ; movd	ecx, xmm0
 db 0BEh,000h,000h,000h,0FFh ; mov	esi, 0xff000000
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 0F3h,00Fh,058h,0CFh ; addss	xmm1, xmm7
 db 066h,00Fh,07Eh,0C8h ; movd	eax, xmm1
 db 0C1h,0E0h,018h ; shl	eax, 0x18
 db 081h,0F9h,000h,000h,07Fh,03Fh ; cmp	ecx, 0x3f7f0000
 db 00Fh,04Dh,0C6h ; cmovge	eax, esi
 db 085h,0C9h ; test	ecx, ecx
 db 0B9h,000h,000h,000h,000h ; mov	ecx, 0x0
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 00Fh,048h,0C1h ; cmovs	eax, ecx
 db 089h,046h,014h ; mov	dword ptr [esi + 0x14], eax
 db 085h,0DBh ; test	ebx, ebx
 db 00Fh,084h,0B9h,0F4h,0FFh,0FFh ; je	0x40e3 <vxgl_fuse_kernel+0x40e3>
 db 089h,0F8h ; mov	eax, edi
 db 08Bh,04Ah,020h ; mov	ecx, dword ptr [edx + 0x20]
 db 00Fh,0AFh,044h,024h,044h ; imul	eax, dword ptr [esp + 0x44]
 db 083h,0BCh,024h,09Ch,000h,000h,000h,002h ; cmp	dword ptr [esp + 0x9c], 0x2
 db 072h,01Dh ; jb	0x4c5b <vxgl_fuse_kernel+0x4c5b>
 db 08Bh,074h,024h,020h ; mov	esi, dword ptr [esp + 0x20]
 db 0F2h,00Fh,010h,004h,006h ; movsd	xmm0, qword ptr [esi + eax]
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 0F2h,00Fh,011h,004h,00Eh ; movsd	qword ptr [esi + ecx], xmm0
 db 083h,0FBh,001h ; cmp	ebx, 0x1
 db 00Fh,084h,08Ah,0F4h,0FFh,0FFh ; je	0x40e3 <vxgl_fuse_kernel+0x40e3>
 db 0EBh,01Fh ; jmp	0x4c7a <vxgl_fuse_kernel+0x4c7a>
 db 08Bh,074h,024h,020h ; mov	esi, dword ptr [esp + 0x20]
 db 08Bh,004h,006h ; mov	eax, dword ptr [esi + eax]
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 089h,004h,00Eh ; mov	dword ptr [esi + ecx], eax
 db 0C7h,044h,00Eh,004h,000h,000h,000h,000h ; mov	dword ptr [esi + ecx + 0x4], 0x0
 db 083h,0FBh,001h ; cmp	ebx, 0x1
 db 00Fh,084h,069h,0F4h,0FFh,0FFh ; je	0x40e3 <vxgl_fuse_kernel+0x40e3>
 db 089h,0F8h ; mov	eax, edi
 db 08Bh,04Ah,024h ; mov	ecx, dword ptr [edx + 0x24]
 db 00Fh,0AFh,044h,024h,05Ch ; imul	eax, dword ptr [esp + 0x5c]
 db 083h,0BCh,024h,098h,000h,000h,000h,002h ; cmp	dword ptr [esp + 0x98], 0x2
 db 00Fh,082h,03Bh,0F4h,0FFh,0FFh ; jb	0x40cd <vxgl_fuse_kernel+0x40cd>
 db 08Bh,074h,024h,040h ; mov	esi, dword ptr [esp + 0x40]
 db 0F2h,00Fh,010h,004h,006h ; movsd	xmm0, qword ptr [esi + eax]
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 0F2h,00Fh,011h,004h,00Eh ; movsd	qword ptr [esi + ecx], xmm0
 db 0E9h,03Ah,0F4h,0FFh,0FFh ; jmp	0x40e3 <vxgl_fuse_kernel+0x40e3>
 db 0F3h,00Fh,010h,04Ch,001h,008h ; movss	xmm1, dword ptr [ecx + eax + 0x8]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,059h,08Ah,0B8h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb8]
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,058h,082h,0BCh,000h,000h,000h ; addss	xmm0, dword ptr [edx + 0xbc]
 db 0EBh,027h ; jmp	0x4cef <vxgl_fuse_kernel+0x4cef>
 db 0F3h,00Fh,010h,04Ch,001h,008h ; movss	xmm1, dword ptr [ecx + eax + 0x8]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,010h,054h,001h,00Ch ; movss	xmm2, dword ptr [ecx + eax + 0xc]
 db 0F3h,00Fh,059h,08Ah,0B8h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb8]
 db 0F3h,00Fh,059h,092h,0BCh,000h,000h,000h ; mulss	xmm2, dword ptr [edx + 0xbc]
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,058h,0C2h ; addss	xmm0, xmm2
 db 0F3h,00Fh,010h,08Ah,03Ch,006h,000h,000h ; movss	xmm1, dword ptr [edx + 0x63c]
 db 08Bh,082h,09Ch,000h,000h,000h ; mov	eax, dword ptr [edx + 0x9c]
 db 083h,0F8h,002h ; cmp	eax, 0x2
 db 00Fh,054h,0C8h ; andps	xmm1, xmm0
 db 074h,034h ; je	0x4d39 <vxgl_fuse_kernel+0x4d39>
 db 083h,0F8h,001h ; cmp	eax, 0x1
 db 075h,039h ; jne	0x4d43 <vxgl_fuse_kernel+0x4d43>
 db 0F3h,00Fh,010h,092h,0C0h,000h,000h,000h ; movss	xmm2, dword ptr [edx + 0xc0]
 db 0F3h,00Fh,010h,082h,034h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x634]
 db 0F3h,00Fh,05Ch,0D1h ; subss	xmm2, xmm1
 db 0F3h,00Fh,059h,092h,0C4h,000h,000h,000h ; mulss	xmm2, dword ptr [edx + 0xc4]
 db 00Fh,02Eh,0C2h ; ucomiss	xmm0, xmm2
 db 077h,07Bh ; ja	0x4da6 <vxgl_fuse_kernel+0x4da6>
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,000h ; movss	xmm0, dword ptr [eax]
 db 0F3h,00Fh,05Dh,0C2h ; minss	xmm0, xmm2
 db 0EBh,06Dh ; jmp	0x4da6 <vxgl_fuse_kernel+0x4da6>
 db 0F3h,00Fh,010h,082h,0C4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xc4]
 db 0EBh,00Ch ; jmp	0x4d4f <vxgl_fuse_kernel+0x4d4f>
 db 0F3h,00Fh,010h,082h,0C4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xc4]
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 00Fh,057h,0C0h ; xorps	xmm0, xmm0
 db 0F3h,00Fh,05Ah,0C1h ; cvtss2sd	xmm0, xmm1
 db 0F2h,00Fh,059h,082h,040h,006h,000h,000h ; mulsd	xmm0, qword ptr [edx + 0x640]
 db 00Fh,057h,0C9h ; xorps	xmm1, xmm1
 db 0F2h,00Fh,05Ah,0C8h ; cvtsd2ss	xmm1, xmm0
 db 0F3h,00Fh,02Ch,0C1h ; cvttss2si	eax, xmm1
 db 03Dh,0FFh,000h,000h,000h ; cmp	eax, 0xff
 db 072h,00Ah ; jb	0x4d7e <vxgl_fuse_kernel+0x4d7e>
 db 0F3h,00Fh,010h,082h,030h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x630]
 db 0EBh,028h ; jmp	0x4da6 <vxgl_fuse_kernel+0x4da6>
 db 00Fh,057h,0D2h ; xorps	xmm2, xmm2
 db 0F3h,00Fh,02Ah,0D0h ; cvtsi2ss	xmm2, eax
 db 08Bh,08Ah,0C8h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xc8]
 db 0F3h,00Fh,010h,01Ch,081h ; movss	xmm3, dword ptr [ecx + 4*eax]
 db 0F3h,00Fh,010h,044h,081h,004h ; movss	xmm0, dword ptr [ecx + 4*eax + 0x4]
 db 0F3h,00Fh,05Ch,0C3h ; subss	xmm0, xmm3
 db 0F3h,00Fh,05Ch,0CAh ; subss	xmm1, xmm2
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,058h,0C3h ; addss	xmm0, xmm3
 db 00Fh,028h,0CEh ; movaps	xmm1, xmm6
 db 066h,00Fh,07Eh,0C1h ; movd	ecx, xmm0
 db 0BEh,0FFh,000h,000h,000h ; mov	esi, 0xff
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 081h,0F9h,000h,000h,07Fh,03Fh ; cmp	ecx, 0x3f7f0000
 db 0F3h,00Fh,058h,0CFh ; addss	xmm1, xmm7
 db 066h,00Fh,07Eh,0C8h ; movd	eax, xmm1
 db 00Fh,04Dh,0C6h ; cmovge	eax, esi
 db 085h,0C9h ; test	ecx, ecx
 db 0B9h,000h,000h,000h,000h ; mov	ecx, 0x0
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 00Fh,048h,0C1h ; cmovs	eax, ecx
 db 088h,046h,017h ; mov	byte ptr [esi + 0x17], al
 db 085h,0DBh ; test	ebx, ebx
 db 00Fh,085h,04Ah,0FEh,0FFh,0FFh ; jne	0x4c2a <vxgl_fuse_kernel+0x4c2a>
 db 0E9h,0FEh,0F2h,0FFh,0FFh ; jmp	0x40e3 <vxgl_fuse_kernel+0x40e3>
 db 08Bh,074h,024h,040h ; mov	esi, dword ptr [esp + 0x40]
 db 08Bh,07Ch,024h,00Ch ; mov	edi, dword ptr [esp + 0xc]
 db 08Bh,004h,006h ; mov	eax, dword ptr [esi + eax]
 db 089h,004h,00Fh ; mov	dword ptr [edi + ecx], eax
 db 0C7h,044h,00Fh,004h,000h,000h,000h,000h ; mov	dword ptr [edi + ecx + 0x4], 0x0
 db 08Bh,05Ch,024h,010h ; mov	ebx, dword ptr [esp + 0x10]
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 043h ; inc	ebx
 db 003h,074h,024h,064h ; add	esi, dword ptr [esp + 0x64]
 db 03Bh,05Ch,024h,03Ch ; cmp	ebx, dword ptr [esp + 0x3c]
 db 00Fh,084h,098h,049h,000h,000h ; je	0x97aa <vxgl_fuse_kernel+0x97aa>
 db 08Bh,082h,0D8h,000h,000h,000h ; mov	eax, dword ptr [edx + 0xd8]
 db 089h,0D7h ; mov	edi, edx
 db 089h,074h,024h,00Ch ; mov	dword ptr [esp + 0xc], esi
 db 08Bh,0B2h,0D4h,000h,000h,000h ; mov	esi, dword ptr [edx + 0xd4]
 db 08Bh,092h,0E0h,000h,000h,000h ; mov	edx, dword ptr [edx + 0xe0]
 db 089h,05Ch,024h,010h ; mov	dword ptr [esp + 0x10], ebx
 db 00Fh,0AFh,0C3h ; imul	eax, ebx
 db 0F3h,00Fh,010h,087h,000h,001h,000h,000h ; movss	xmm0, dword ptr [edi + 0x100]
 db 0F3h,00Fh,010h,0BFh,034h,006h,000h,000h ; movss	xmm7, dword ptr [edi + 0x634]
 db 0F3h,00Fh,011h,084h,024h,094h,000h,000h,000h ; movss	dword ptr [esp + 0x94], xmm0
 db 0F3h,00Fh,010h,087h,0F4h,000h,000h,000h ; movss	xmm0, dword ptr [edi + 0xf4]
 db 083h,0BFh,0DCh,000h,000h,000h,003h ; cmp	dword ptr [edi + 0xdc], 0x3
 db 0F3h,00Fh,011h,044h,024h,018h ; movss	dword ptr [esp + 0x18], xmm0
 db 0F3h,00Fh,010h,087h,0F8h,000h,000h,000h ; movss	xmm0, dword ptr [edi + 0xf8]
 db 0F3h,00Fh,011h,044h,024h,014h ; movss	dword ptr [esp + 0x14], xmm0
 db 0F3h,00Fh,010h,087h,0FCh,000h,000h,000h ; movss	xmm0, dword ptr [edi + 0xfc]
 db 0F3h,00Fh,011h,044h,024h,024h ; movss	dword ptr [esp + 0x24], xmm0
 db 08Dh,04Ch,006h,008h ; lea	ecx, [esi + eax + 0x8]
 db 00Fh,042h,08Ch,024h,060h,001h,000h,000h ; cmovb	ecx, dword ptr [esp + 0x160]
 db 085h,0D2h ; test	edx, edx
 db 00Fh,084h,082h,006h,000h,000h ; je	0x5511 <vxgl_fuse_kernel+0x5511>
 db 0F3h,00Fh,010h,004h,006h ; movss	xmm0, dword ptr [esi + eax]
 db 0F3h,00Fh,010h,04Ch,006h,004h ; movss	xmm1, dword ptr [esi + eax + 0x4]
 db 0F3h,00Fh,010h,011h ; movss	xmm2, dword ptr [ecx]
 db 08Bh,087h,0D0h,000h,000h,000h ; mov	eax, dword ptr [edi + 0xd0]
 db 08Bh,08Fh,0CCh,000h,000h,000h ; mov	ecx, dword ptr [edi + 0xcc]
 db 08Bh,0BCh,024h,080h,001h,000h,000h ; mov	edi, dword ptr [esp + 0x180]
 db 0F3h,00Fh,011h,07Ch,024h,068h ; movss	dword ptr [esp + 0x68], xmm7
 db 0F3h,00Fh,011h,0BCh,024h,090h,000h,000h,000h ; movss	dword ptr [esp + 0x90], xmm7
 db 0F3h,00Fh,011h,0BCh,024h,08Ch,000h,000h,000h ; movss	dword ptr [esp + 0x8c], xmm7
 db 0F3h,00Fh,011h,07Ch,024h,04Ch ; movss	dword ptr [esp + 0x4c], xmm7
 db 0F3h,00Fh,011h,044h,024h,02Ch ; movss	dword ptr [esp + 0x2c], xmm0
 db 0F3h,00Fh,011h,08Ch,024h,0A0h,000h,000h,000h ; movss	dword ptr [esp + 0xa0], xmm1
 db 0F3h,00Fh,059h,0C0h ; mulss	xmm0, xmm0
 db 0F3h,00Fh,059h,0C9h ; mulss	xmm1, xmm1
 db 0F3h,00Fh,011h,054h,024h,034h ; movss	dword ptr [esp + 0x34], xmm2
 db 0F3h,00Fh,059h,0D2h ; mulss	xmm2, xmm2
 db 00Fh,0AFh,0C3h ; imul	eax, ebx
 db 0BBh,000h,0FFh,000h,000h ; mov	ebx, 0xff00
 db 089h,08Ch,024h,0D4h,000h,000h,000h ; mov	dword ptr [esp + 0xd4], ecx
 db 0F3h,00Fh,058h,0C8h ; addss	xmm1, xmm0
 db 0F3h,00Fh,058h,0D1h ; addss	xmm2, xmm1
 db 0F3h,00Fh,010h,00Dh ; movss	xmm1, dword ptr [0x0]
 dd offset vxk_k+0 ; (the constant at .rodata.cst4+0)
 db 00Fh,057h,0C0h ; xorps	xmm0, xmm0
 db 0F3h,00Fh,051h,0C2h ; sqrtss	xmm0, xmm2
 db 0F3h,00Fh,0C2h,0D7h,004h ; cmpneqss	xmm2, xmm7
 db 00Fh,054h,0C2h ; andps	xmm0, xmm2
 db 00Fh,055h,0D1h ; andnps	xmm2, xmm1
 db 00Fh,056h,0D0h ; orps	xmm2, xmm0
 db 00Fh,029h,094h,024h,070h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x170], xmm2
 db 0EBh,054h ; jmp	0x4f82 <vxgl_fuse_kernel+0x4f82>
 db 0F3h,00Fh,010h,047h,04Ch ; movss	xmm0, dword ptr [edi + 0x4c]
 db 0F3h,00Fh,010h,054h,024h,018h ; movss	xmm2, dword ptr [esp + 0x18]
 db 0F3h,00Fh,010h,04Fh,050h ; movss	xmm1, dword ptr [edi + 0x50]
 db 0F3h,00Fh,059h,0C4h ; mulss	xmm0, xmm4
 db 0F3h,00Fh,059h,0CCh ; mulss	xmm1, xmm4
 db 0F3h,00Fh,059h,067h,054h ; mulss	xmm4, dword ptr [edi + 0x54]
 db 0F3h,00Fh,058h,0D0h ; addss	xmm2, xmm0
 db 0F3h,00Fh,011h,054h,024h,018h ; movss	dword ptr [esp + 0x18], xmm2
 db 0F3h,00Fh,010h,054h,024h,014h ; movss	xmm2, dword ptr [esp + 0x14]
 db 0F3h,00Fh,058h,0D1h ; addss	xmm2, xmm1
 db 0F3h,00Fh,010h,04Ch,024h,024h ; movss	xmm1, dword ptr [esp + 0x24]
 db 0F3h,00Fh,058h,0CCh ; addss	xmm1, xmm4
 db 0F3h,00Fh,011h,054h,024h,014h ; movss	dword ptr [esp + 0x14], xmm2
 db 0F3h,00Fh,011h,04Ch,024h,024h ; movss	dword ptr [esp + 0x24], xmm1
 db 081h,0C7h,098h,000h,000h,000h ; add	edi, 0x98
 db 04Ah ; dec	edx
 db 00Fh,084h,0ACh,005h,000h,000h ; je	0x552e <vxgl_fuse_kernel+0x552e>
 db 08Bh,00Fh ; mov	ecx, dword ptr [edi]
 db 085h,0C9h ; test	ecx, ecx
 db 00Fh,084h,099h,000h,000h,000h ; je	0x5025 <vxgl_fuse_kernel+0x5025>
 db 0F3h,00Fh,010h,04Fh,020h ; movss	xmm1, dword ptr [edi + 0x20]
 db 0F3h,00Fh,010h,057h,024h ; movss	xmm2, dword ptr [edi + 0x24]
 db 0F3h,00Fh,010h,05Fh,028h ; movss	xmm3, dword ptr [edi + 0x28]
 db 08Bh,075h,008h ; mov	esi, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,05Ch,04Ch,024h,02Ch ; subss	xmm1, dword ptr [esp + 0x2c]
 db 0F3h,00Fh,05Ch,094h,024h,0A0h,000h,000h,000h ; subss	xmm2, dword ptr [esp + 0xa0]
 db 0F3h,00Fh,05Ch,05Ch,024h,034h ; subss	xmm3, dword ptr [esp + 0x34]
 db 08Bh,09Eh,0E8h,000h,000h,000h ; mov	ebx, dword ptr [esi + 0xe8]
 db 085h,0DBh ; test	ebx, ebx
 db 00Fh,028h,0C1h ; movaps	xmm0, xmm1
 db 00Fh,028h,0E2h ; movaps	xmm4, xmm2
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,059h,0E2h ; mulss	xmm4, xmm2
 db 0F3h,00Fh,058h,0E0h ; addss	xmm4, xmm0
 db 00Fh,028h,0C3h ; movaps	xmm0, xmm3
 db 0F3h,00Fh,059h,0C3h ; mulss	xmm0, xmm3
 db 0F3h,00Fh,058h,0C4h ; addss	xmm0, xmm4
 db 074h,064h ; je	0x503e <vxgl_fuse_kernel+0x503e>
 db 00Fh,02Eh,086h,01Ch,006h,000h,000h ; ucomiss	xmm0, dword ptr [esi + 0x61c]
 db 076h,07Eh ; jbe	0x5061 <vxgl_fuse_kernel+0x5061>
 db 00Fh,02Eh,086h,020h,006h,000h,000h ; ucomiss	xmm0, dword ptr [esi + 0x620]
 db 076h,07Bh ; jbe	0x5067 <vxgl_fuse_kernel+0x5067>
 db 0F3h,00Fh,010h,0A6h,024h,006h,000h,000h ; movss	xmm4, dword ptr [esi + 0x624]
 db 00Fh,02Eh,0E0h ; ucomiss	xmm4, xmm0
 db 076h,06Eh ; jbe	0x5067 <vxgl_fuse_kernel+0x5067>
 db 00Fh,028h,0E8h ; movaps	xmm5, xmm0
 db 0F3h,00Fh,010h,0A6h,00Ch,006h,000h,000h ; movss	xmm4, dword ptr [esi + 0x60c]
 db 0F3h,00Fh,052h,0E8h ; rsqrtss	xmm5, xmm0
 db 00Fh,028h,0F5h ; movaps	xmm6, xmm5
 db 0F3h,00Fh,059h,0F5h ; mulss	xmm6, xmm5
 db 0F3h,00Fh,059h,0F0h ; mulss	xmm6, xmm0
 db 0F3h,00Fh,05Ch,0E6h ; subss	xmm4, xmm6
 db 0F3h,00Fh,059h,0E5h ; mulss	xmm4, xmm5
 db 0F3h,00Fh,059h,0A6h,008h,006h,000h,000h ; mulss	xmm4, dword ptr [esi + 0x608]
 db 0EBh,055h ; jmp	0x507a <vxgl_fuse_kernel+0x507a>
 db 0F3h,00Fh,010h,04Fh,008h ; movss	xmm1, dword ptr [edi + 0x8]
 db 0F3h,00Fh,010h,057h,00Ch ; movss	xmm2, dword ptr [edi + 0xc]
 db 0F3h,00Fh,010h,05Fh,010h ; movss	xmm3, dword ptr [edi + 0x10]
 db 0F3h,00Fh,010h,067h,03Ch ; movss	xmm4, dword ptr [edi + 0x3c]
 db 0E9h,0AFh,001h,000h,000h ; jmp	0x51ed <vxgl_fuse_kernel+0x51ed>
 db 0F3h,00Fh,051h,0C0h ; sqrtss	xmm0, xmm0
 db 00Fh,057h,0E4h ; xorps	xmm4, xmm4
 db 0F3h,00Fh,05Ah,0E0h ; cvtss2sd	xmm4, xmm0
 db 066h,00Fh,02Eh,0A6h,050h,006h,000h,000h ; ucomisd	xmm4, qword ptr [esi + 0x650]
 db 076h,037h ; jbe	0x508a <vxgl_fuse_kernel+0x508a>
 db 08Bh,074h,024h,01Ch ; mov	esi, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,026h ; movss	xmm4, dword ptr [esi]
 db 0F3h,00Fh,05Eh,0E0h ; divss	xmm4, xmm0
 db 0EBh,01Dh ; jmp	0x507e <vxgl_fuse_kernel+0x507e>
 db 0F3h,00Fh,051h,0C0h ; sqrtss	xmm0, xmm0
 db 0EBh,023h ; jmp	0x508a <vxgl_fuse_kernel+0x508a>
 db 00Fh,057h,0EDh ; xorps	xmm5, xmm5
 db 0F3h,00Fh,051h,0E8h ; sqrtss	xmm5, xmm0
 db 08Bh,074h,024h,01Ch ; mov	esi, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,026h ; movss	xmm4, dword ptr [esi]
 db 0F3h,00Fh,05Eh,0E5h ; divss	xmm4, xmm5
 db 0F3h,00Fh,059h,0C4h ; mulss	xmm0, xmm4
 db 0F3h,00Fh,059h,0CCh ; mulss	xmm1, xmm4
 db 0F3h,00Fh,059h,0D4h ; mulss	xmm2, xmm4
 db 0F3h,00Fh,059h,0DCh ; mulss	xmm3, xmm4
 db 0F3h,00Fh,010h,067h,044h ; movss	xmm4, dword ptr [edi + 0x44]
 db 0F3h,00Fh,010h,06Fh,040h ; movss	xmm5, dword ptr [edi + 0x40]
 db 0F3h,00Fh,010h,077h,048h ; movss	xmm6, dword ptr [edi + 0x48]
 db 00Fh,02Eh,0E7h ; ucomiss	xmm4, xmm7
 db 075h,039h ; jne	0x50d7 <vxgl_fuse_kernel+0x50d7>
 db 07Ah,037h ; jp	0x50d7 <vxgl_fuse_kernel+0x50d7>
 db 00Fh,02Eh,0F7h ; ucomiss	xmm6, xmm7
 db 075h,032h ; jne	0x50d7 <vxgl_fuse_kernel+0x50d7>
 db 07Ah,030h ; jp	0x50d7 <vxgl_fuse_kernel+0x50d7>
 db 08Bh,074h,024h,01Ch ; mov	esi, dword ptr [esp + 0x1c]
 db 00Fh,028h,0C5h ; movaps	xmm0, xmm5
 db 0F3h,00Fh,010h,03Dh ; movss	xmm7, dword ptr [0x0]
 dd offset vxk_k+0 ; (the constant at .rodata.cst4+0)
 db 0F3h,00Fh,010h,026h ; movss	xmm4, dword ptr [esi]
 db 0F3h,00Fh,0C2h,0C4h,000h ; cmpeqss	xmm0, xmm4
 db 00Fh,028h,0F0h ; movaps	xmm6, xmm0
 db 00Fh,055h,0C5h ; andnps	xmm0, xmm5
 db 00Fh,054h,0F7h ; andps	xmm6, xmm7
 db 0F3h,00Fh,010h,07Ch,024h,04Ch ; movss	xmm7, dword ptr [esp + 0x4c]
 db 00Fh,056h,0C6h ; orps	xmm0, xmm6
 db 0F3h,00Fh,05Eh,0E0h ; divss	xmm4, xmm0
 db 0EBh,068h ; jmp	0x513f <vxgl_fuse_kernel+0x513f>
 db 0F3h,00Fh,059h,0F0h ; mulss	xmm6, xmm0
 db 085h,0DBh ; test	ebx, ebx
 db 0F3h,00Fh,058h,0E6h ; addss	xmm4, xmm6
 db 0F3h,00Fh,059h,0E0h ; mulss	xmm4, xmm0
 db 0F3h,00Fh,058h,0ECh ; addss	xmm5, xmm4
 db 074h,048h ; je	0x5133 <vxgl_fuse_kernel+0x5133>
 db 08Bh,075h,008h ; mov	esi, dword ptr [ebp + 0x8]
 db 00Fh,02Eh,0AEh,020h,006h,000h,000h ; ucomiss	xmm5, dword ptr [esi + 0x620]
 db 076h,00Dh ; jbe	0x5104 <vxgl_fuse_kernel+0x5104>
 db 0F3h,00Fh,010h,086h,024h,006h,000h,000h ; movss	xmm0, dword ptr [esi + 0x624]
 db 00Fh,02Eh,0C5h ; ucomiss	xmm0, xmm5
 db 077h,016h ; ja	0x511a <vxgl_fuse_kernel+0x511a>
 db 0F3h,00Fh,010h,086h,028h,006h,000h,000h ; movss	xmm0, dword ptr [esi + 0x628]
 db 00Fh,02Eh,0C5h ; ucomiss	xmm0, xmm5
 db 076h,022h ; jbe	0x5133 <vxgl_fuse_kernel+0x5133>
 db 00Fh,02Eh,0AEh,02Ch,006h,000h,000h ; ucomiss	xmm5, dword ptr [esi + 0x62c]
 db 076h,019h ; jbe	0x5133 <vxgl_fuse_kernel+0x5133>
 db 00Fh,028h,0E5h ; movaps	xmm4, xmm5
 db 0F3h,00Fh,053h,0E5h ; rcpss	xmm4, xmm5
 db 0F3h,00Fh,059h,0ECh ; mulss	xmm5, xmm4
 db 0F3h,00Fh,059h,0ECh ; mulss	xmm5, xmm4
 db 0F3h,00Fh,058h,0E4h ; addss	xmm4, xmm4
 db 0F3h,00Fh,05Ch,0E5h ; subss	xmm4, xmm5
 db 0EBh,00Ch ; jmp	0x513f <vxgl_fuse_kernel+0x513f>
 db 08Bh,074h,024h,01Ch ; mov	esi, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,026h ; movss	xmm4, dword ptr [esi]
 db 0F3h,00Fh,05Eh,0E5h ; divss	xmm4, xmm5
 db 0BBh,000h,0FFh,000h,000h ; mov	ebx, 0xff00
 db 083h,07Fh,004h,000h ; cmp	dword ptr [edi + 0x4], 0x0
 db 00Fh,084h,09Fh,000h,000h,000h ; je	0x51ed <vxgl_fuse_kernel+0x51ed>
 db 0F3h,00Fh,010h,047h,02Ch ; movss	xmm0, dword ptr [edi + 0x2c]
 db 0F3h,00Fh,010h,06Fh,030h ; movss	xmm5, dword ptr [edi + 0x30]
 db 0F3h,00Fh,010h,077h,034h ; movss	xmm6, dword ptr [edi + 0x34]
 db 08Bh,075h,008h ; mov	esi, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,059h,0EAh ; mulss	xmm5, xmm2
 db 0F3h,00Fh,059h,0F3h ; mulss	xmm6, xmm3
 db 0F3h,00Fh,058h,0E8h ; addss	xmm5, xmm0
 db 0F3h,00Fh,010h,086h,038h,006h,000h,000h ; movss	xmm0, dword ptr [esi + 0x638]
 db 0F3h,00Fh,058h,0F5h ; addss	xmm6, xmm5
 db 00Fh,057h,0C6h ; xorps	xmm0, xmm6
 db 00Fh,02Eh,047h,038h ; ucomiss	xmm0, dword ptr [edi + 0x38]
 db 00Fh,082h,0ECh,0FDh,0FFh,0FFh ; jb	0x4f75 <vxgl_fuse_kernel+0x4f75>
 db 0F3h,00Fh,059h,086h,014h,006h,000h,000h ; mulss	xmm0, dword ptr [esi + 0x614]
 db 0BEh,0FFh,001h,000h,000h ; mov	esi, 0x1ff
 db 0F3h,00Fh,05Ah,0C0h ; cvtss2sd	xmm0, xmm0
 db 0F2h,00Fh,02Ch,0D8h ; cvttsd2si	ebx, xmm0
 db 081h,0FBh,0FFh,001h,000h,000h ; cmp	ebx, 0x1ff
 db 00Fh,04Dh,0DEh ; cmovge	ebx, esi
 db 0BEh,000h,000h,000h,000h ; mov	esi, 0x0
 db 085h,0DBh ; test	ebx, ebx
 db 00Fh,04Eh,0DEh ; cmovle	ebx, esi
 db 08Bh,0B7h,094h,000h,000h,000h ; mov	esi, dword ptr [edi + 0x94]
 db 00Fh,057h,0EDh ; xorps	xmm5, xmm5
 db 0F2h,00Fh,02Ah,0EBh ; cvtsi2sd	xmm5, ebx
 db 0F3h,00Fh,010h,074h,0DEh,004h ; movss	xmm6, dword ptr [esi + 8*ebx + 0x4]
 db 0F3h,00Fh,05Ah,0F6h ; cvtss2sd	xmm6, xmm6
 db 0F2h,00Fh,05Ch,0C5h ; subsd	xmm0, xmm5
 db 0F3h,00Fh,010h,02Ch,0DEh ; movss	xmm5, dword ptr [esi + 8*ebx]
 db 0BBh,000h,0FFh,000h,000h ; mov	ebx, 0xff00
 db 0F3h,00Fh,05Ah,0EDh ; cvtss2sd	xmm5, xmm5
 db 0F2h,00Fh,059h,0F0h ; mulsd	xmm6, xmm0
 db 0F2h,00Fh,058h,0F5h ; addsd	xmm6, xmm5
 db 00Fh,057h,0C0h ; xorps	xmm0, xmm0
 db 0F2h,00Fh,05Ah,0C6h ; cvtsd2ss	xmm0, xmm6
 db 0F3h,00Fh,059h,0E0h ; mulss	xmm4, xmm0
 db 00Fh,057h,0C0h ; xorps	xmm0, xmm0
 db 0F3h,00Fh,05Ah,0C4h ; cvtss2sd	xmm0, xmm4
 db 08Bh,075h,008h ; mov	esi, dword ptr [ebp + 0x8]
 db 0F2h,00Fh,010h,0AEh,058h,006h,000h,000h ; movsd	xmm5, qword ptr [esi + 0x658]
 db 066h,00Fh,02Eh,0E8h ; ucomisd	xmm5, xmm0
 db 00Fh,087h,06Ch,0FDh,0FFh,0FFh ; ja	0x4f75 <vxgl_fuse_kernel+0x4f75>
 db 08Bh,0B4h,024h,0D4h,000h,000h,000h ; mov	esi, dword ptr [esp + 0xd4]
 db 0F3h,00Fh,010h,004h,006h ; movss	xmm0, dword ptr [esi + eax]
 db 0F3h,00Fh,010h,06Ch,006h,004h ; movss	xmm5, dword ptr [esi + eax + 0x4]
 db 0F3h,00Fh,010h,074h,006h,008h ; movss	xmm6, dword ptr [esi + eax + 0x8]
 db 0F3h,00Fh,011h,084h,024h,0D8h,000h,000h,000h ; movss	dword ptr [esp + 0xd8], xmm0
 db 0F3h,00Fh,011h,0ACh,024h,0D0h,000h,000h,000h ; movss	dword ptr [esp + 0xd0], xmm5
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,059h,0EAh ; mulss	xmm5, xmm2
 db 0F3h,00Fh,011h,074h,024h,06Ch ; movss	dword ptr [esp + 0x6c], xmm6
 db 0F3h,00Fh,059h,0F3h ; mulss	xmm6, xmm3
 db 0F3h,00Fh,058h,0E8h ; addss	xmm5, xmm0
 db 0F3h,00Fh,058h,0F5h ; addss	xmm6, xmm5
 db 00Fh,02Eh,0FEh ; ucomiss	xmm7, xmm6
 db 00Fh,087h,0D8h,0FCh,0FFh,0FFh ; ja	0x4f2e <vxgl_fuse_kernel+0x4f2e>
 db 0F3h,00Fh,010h,047h,058h ; movss	xmm0, dword ptr [edi + 0x58]
 db 0F3h,00Fh,010h,06Fh,05Ch ; movss	xmm5, dword ptr [edi + 0x5c]
 db 0F3h,00Fh,010h,07Ch,024h,018h ; movss	xmm7, dword ptr [esp + 0x18]
 db 08Bh,075h,008h ; mov	esi, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,059h,0C6h ; mulss	xmm0, xmm6
 db 0F3h,00Fh,059h,0EEh ; mulss	xmm5, xmm6
 db 0F3h,00Fh,059h,077h,060h ; mulss	xmm6, dword ptr [edi + 0x60]
 db 083h,0BEh,0ECh,000h,000h,000h,000h ; cmp	dword ptr [esi + 0xec], 0x0
 db 0F3h,00Fh,058h,047h,04Ch ; addss	xmm0, dword ptr [edi + 0x4c]
 db 0F3h,00Fh,058h,06Fh,050h ; addss	xmm5, dword ptr [edi + 0x50]
 db 0F3h,00Fh,058h,077h,054h ; addss	xmm6, dword ptr [edi + 0x54]
 db 0F3h,00Fh,059h,0C4h ; mulss	xmm0, xmm4
 db 0F3h,00Fh,059h,0ECh ; mulss	xmm5, xmm4
 db 0F3h,00Fh,059h,0F4h ; mulss	xmm6, xmm4
 db 0F3h,00Fh,058h,0F8h ; addss	xmm7, xmm0
 db 0F3h,00Fh,011h,07Ch,024h,018h ; movss	dword ptr [esp + 0x18], xmm7
 db 0F3h,00Fh,010h,07Ch,024h,014h ; movss	xmm7, dword ptr [esp + 0x14]
 db 0F3h,00Fh,058h,0FDh ; addss	xmm7, xmm5
 db 0F3h,00Fh,010h,06Ch,024h,024h ; movss	xmm5, dword ptr [esp + 0x24]
 db 0F3h,00Fh,058h,0EEh ; addss	xmm5, xmm6
 db 0F3h,00Fh,011h,07Ch,024h,014h ; movss	dword ptr [esp + 0x14], xmm7
 db 0F3h,00Fh,011h,06Ch,024h,024h ; movss	dword ptr [esp + 0x24], xmm5
 db 074h,00Bh ; je	0x52cf <vxgl_fuse_kernel+0x52cf>
 db 0F3h,00Fh,010h,07Ch,024h,04Ch ; movss	xmm7, dword ptr [esp + 0x4c]
 db 0E9h,0A6h,0FCh,0FFh,0FFh ; jmp	0x4f75 <vxgl_fuse_kernel+0x4f75>
 db 083h,0BEh,0E4h,000h,000h,000h,000h ; cmp	dword ptr [esi + 0xe4], 0x0
 db 00Fh,084h,091h,000h,000h,000h ; je	0x536d <vxgl_fuse_kernel+0x536d>
 db 08Bh,04Ch,024h,01Ch ; mov	ecx, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,06Ch,024h,02Ch ; movss	xmm5, dword ptr [esp + 0x2c]
 db 0F3h,00Fh,010h,0B4h,024h,0A0h,000h,000h,000h ; movss	xmm6, dword ptr [esp + 0xa0]
 db 0F3h,00Fh,010h,07Ch,024h,04Ch ; movss	xmm7, dword ptr [esp + 0x4c]
 db 0F3h,00Fh,010h,001h ; movss	xmm0, dword ptr [ecx]
 db 0F3h,00Fh,011h,084h,024h,040h,001h,000h,000h ; movss	dword ptr [esp + 0x140], xmm0
 db 0F3h,00Fh,05Eh,084h,024h,070h,001h,000h,000h ; divss	xmm0, dword ptr [esp + 0x170]
 db 0F3h,00Fh,059h,0E8h ; mulss	xmm5, xmm0
 db 0F3h,00Fh,059h,0F0h ; mulss	xmm6, xmm0
 db 0F3h,00Fh,059h,044h,024h,034h ; mulss	xmm0, dword ptr [esp + 0x34]
 db 0F3h,00Fh,05Ch,0D6h ; subss	xmm2, xmm6
 db 0F3h,00Fh,05Ch,0CDh ; subss	xmm1, xmm5
 db 0F3h,00Fh,05Ch,0D8h ; subss	xmm3, xmm0
 db 0F3h,00Fh,010h,035h ; movss	xmm6, dword ptr [0x0]
 dd offset vxk_k+0 ; (the constant at .rodata.cst4+0)
 db 00Fh,028h,0C1h ; movaps	xmm0, xmm1
 db 00Fh,028h,0EAh ; movaps	xmm5, xmm2
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,059h,0EAh ; mulss	xmm5, xmm2
 db 0F3h,00Fh,058h,0E8h ; addss	xmm5, xmm0
 db 00Fh,028h,0C3h ; movaps	xmm0, xmm3
 db 0F3h,00Fh,059h,0C3h ; mulss	xmm0, xmm3
 db 0F3h,00Fh,058h,0C5h ; addss	xmm0, xmm5
 db 00Fh,057h,0EDh ; xorps	xmm5, xmm5
 db 0F3h,00Fh,051h,0E8h ; sqrtss	xmm5, xmm0
 db 0F3h,00Fh,0C2h,0C7h,004h ; cmpneqss	xmm0, xmm7
 db 00Fh,054h,0E8h ; andps	xmm5, xmm0
 db 00Fh,055h,0C6h ; andnps	xmm0, xmm6
 db 00Fh,056h,0C5h ; orps	xmm0, xmm5
 db 0F3h,00Fh,010h,0ACh,024h,040h,001h,000h,000h ; movss	xmm5, dword ptr [esp + 0x140]
 db 00Fh,028h,0F5h ; movaps	xmm6, xmm5
 db 0EBh,06Eh ; jmp	0x53db <vxgl_fuse_kernel+0x53db>
 db 085h,0C9h ; test	ecx, ecx
 db 0F3h,00Fh,010h,07Ch,024h,04Ch ; movss	xmm7, dword ptr [esp + 0x4c]
 db 00Fh,084h,07Ah,001h,000h,000h ; je	0x54f5 <vxgl_fuse_kernel+0x54f5>
 db 08Bh,04Dh,008h ; mov	ecx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,010h,035h ; movss	xmm6, dword ptr [0x0]
 dd offset vxk_k+0 ; (the constant at .rodata.cst4+0)
 db 0F3h,00Fh,058h,089h,004h,001h,000h,000h ; addss	xmm1, dword ptr [ecx + 0x104]
 db 0F3h,00Fh,058h,091h,008h,001h,000h,000h ; addss	xmm2, dword ptr [ecx + 0x108]
 db 0F3h,00Fh,058h,099h,00Ch,001h,000h,000h ; addss	xmm3, dword ptr [ecx + 0x10c]
 db 00Fh,028h,0C1h ; movaps	xmm0, xmm1
 db 00Fh,028h,0EAh ; movaps	xmm5, xmm2
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,059h,0EAh ; mulss	xmm5, xmm2
 db 0F3h,00Fh,058h,0E8h ; addss	xmm5, xmm0
 db 00Fh,028h,0C3h ; movaps	xmm0, xmm3
 db 0F3h,00Fh,059h,0C3h ; mulss	xmm0, xmm3
 db 0F3h,00Fh,058h,0C5h ; addss	xmm0, xmm5
 db 00Fh,057h,0EDh ; xorps	xmm5, xmm5
 db 0F3h,00Fh,051h,0E8h ; sqrtss	xmm5, xmm0
 db 0F3h,00Fh,0C2h,0C7h,004h ; cmpneqss	xmm0, xmm7
 db 00Fh,054h,0E8h ; andps	xmm5, xmm0
 db 00Fh,055h,0C6h ; andnps	xmm0, xmm6
 db 0F3h,00Fh,010h,0B1h,0FCh,005h,000h,000h ; movss	xmm6, dword ptr [ecx + 0x5fc]
 db 00Fh,056h,0C5h ; orps	xmm0, xmm5
 db 00Fh,028h,0EEh ; movaps	xmm5, xmm6
 db 0F3h,00Fh,05Eh,0F0h ; divss	xmm6, xmm0
 db 0F3h,00Fh,059h,0CEh ; mulss	xmm1, xmm6
 db 0F3h,00Fh,059h,0D6h ; mulss	xmm2, xmm6
 db 0F3h,00Fh,059h,0F3h ; mulss	xmm6, xmm3
 db 0F3h,00Fh,010h,09Ch,024h,0D8h,000h,000h,000h ; movss	xmm3, dword ptr [esp + 0xd8]
 db 0F3h,00Fh,010h,084h,024h,0D0h,000h,000h,000h ; movss	xmm0, dword ptr [esp + 0xd0]
 db 0F3h,00Fh,059h,0D9h ; mulss	xmm3, xmm1
 db 0F3h,00Fh,059h,0C2h ; mulss	xmm0, xmm2
 db 0F3h,00Fh,010h,04Ch,024h,06Ch ; movss	xmm1, dword ptr [esp + 0x6c]
 db 0F3h,00Fh,059h,0CEh ; mulss	xmm1, xmm6
 db 0F3h,00Fh,058h,0C3h ; addss	xmm0, xmm3
 db 0F3h,00Fh,058h,0C8h ; addss	xmm1, xmm0
 db 0F3h,00Fh,059h,0CDh ; mulss	xmm1, xmm5
 db 00Fh,02Eh,0CFh ; ucomiss	xmm1, xmm7
 db 00Fh,086h,051h,0FBh,0FFh,0FFh ; jbe	0x4f75 <vxgl_fuse_kernel+0x4f75>
 db 08Bh,04Dh,008h ; mov	ecx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,010h,081h,010h,006h,000h,000h ; movss	xmm0, dword ptr [ecx + 0x610]
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,02Ch,0C8h ; cvttss2si	ecx, xmm0
 db 081h,0F9h,0FFh,000h,000h,000h ; cmp	ecx, 0xff
 db 075h,013h ; jne	0x5452 <vxgl_fuse_kernel+0x5452>
 db 00Fh,02Eh,0E9h ; ucomiss	xmm5, xmm1
 db 08Bh,05Dh,008h ; mov	ebx, dword ptr [ebp + 0x8]
 db 00Fh,085h,0F0h,019h,000h,000h ; jne	0x6e3b <vxgl_fuse_kernel+0x6e3b>
 db 07Bh,036h ; jnp	0x5483 <vxgl_fuse_kernel+0x5483>
 db 0E9h,0E9h,019h,000h,000h ; jmp	0x6e3b <vxgl_fuse_kernel+0x6e3b>
 db 00Fh,083h,0E3h,019h,000h,000h ; jae	0x6e3b <vxgl_fuse_kernel+0x6e3b>
 db 00Fh,057h,0C9h ; xorps	xmm1, xmm1
 db 0F3h,00Fh,02Ah,0C9h ; cvtsi2ss	xmm1, ecx
 db 08Bh,05Dh,008h ; mov	ebx, dword ptr [ebp + 0x8]
 db 08Bh,0B3h,038h,001h,000h,000h ; mov	esi, dword ptr [ebx + 0x138]
 db 0F3h,00Fh,010h,014h,08Eh ; movss	xmm2, dword ptr [esi + 4*ecx]
 db 0F3h,00Fh,010h,06Ch,08Eh,004h ; movss	xmm5, dword ptr [esi + 4*ecx + 0x4]
 db 0F3h,00Fh,05Ch,0EAh ; subss	xmm5, xmm2
 db 0F3h,00Fh,05Ch,0C1h ; subss	xmm0, xmm1
 db 0F3h,00Fh,059h,0E8h ; mulss	xmm5, xmm0
 db 0F3h,00Fh,058h,0EAh ; addss	xmm5, xmm2
 db 00Fh,057h,0C0h ; xorps	xmm0, xmm0
 db 0F3h,00Fh,05Ah,0C5h ; cvtss2sd	xmm0, xmm5
 db 066h,00Fh,02Eh,083h,048h,006h,000h,000h ; ucomisd	xmm0, qword ptr [ebx + 0x648]
 db 076h,057h ; jbe	0x54eb <vxgl_fuse_kernel+0x54eb>
 db 0F3h,00Fh,059h,0E5h ; mulss	xmm4, xmm5
 db 0F3h,00Fh,010h,047h,064h ; movss	xmm0, dword ptr [edi + 0x64]
 db 0F3h,00Fh,010h,094h,024h,08Ch,000h,000h,000h ; movss	xmm2, dword ptr [esp + 0x8c]
 db 0F3h,00Fh,010h,04Fh,068h ; movss	xmm1, dword ptr [edi + 0x68]
 db 0F3h,00Fh,059h,0C4h ; mulss	xmm0, xmm4
 db 0F3h,00Fh,059h,0CCh ; mulss	xmm1, xmm4
 db 0F3h,00Fh,059h,067h,06Ch ; mulss	xmm4, dword ptr [edi + 0x6c]
 db 0F3h,00Fh,058h,0D0h ; addss	xmm2, xmm0
 db 0F3h,00Fh,011h,094h,024h,08Ch,000h,000h,000h ; movss	dword ptr [esp + 0x8c], xmm2
 db 0F3h,00Fh,010h,094h,024h,090h,000h,000h,000h ; movss	xmm2, dword ptr [esp + 0x90]
 db 0F3h,00Fh,058h,0D1h ; addss	xmm2, xmm1
 db 0F3h,00Fh,010h,04Ch,024h,068h ; movss	xmm1, dword ptr [esp + 0x68]
 db 0F3h,00Fh,058h,0CCh ; addss	xmm1, xmm4
 db 0F3h,00Fh,011h,094h,024h,090h,000h,000h,000h ; movss	dword ptr [esp + 0x90], xmm2
 db 0F3h,00Fh,011h,04Ch,024h,068h ; movss	dword ptr [esp + 0x68], xmm1
 db 0BBh,000h,0FFh,000h,000h ; mov	ebx, 0xff00
 db 0E9h,080h,0FAh,0FFh,0FFh ; jmp	0x4f75 <vxgl_fuse_kernel+0x4f75>
 db 08Bh,04Ch,024h,01Ch ; mov	ecx, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,04Fh,014h ; movss	xmm1, dword ptr [edi + 0x14]
 db 0F3h,00Fh,010h,057h,018h ; movss	xmm2, dword ptr [edi + 0x18]
 db 0F3h,00Fh,010h,077h,01Ch ; movss	xmm6, dword ptr [edi + 0x1c]
 db 0F3h,00Fh,010h,029h ; movss	xmm5, dword ptr [ecx]
 db 0E9h,0DAh,0FEh,0FFh,0FFh ; jmp	0x53eb <vxgl_fuse_kernel+0x53eb>
 db 0F3h,00Fh,011h,0BCh,024h,08Ch,000h,000h,000h ; movss	dword ptr [esp + 0x8c], xmm7
 db 0F3h,00Fh,011h,0BCh,024h,090h,000h,000h,000h ; movss	dword ptr [esp + 0x90], xmm7
 db 0F3h,00Fh,011h,07Ch,024h,068h ; movss	dword ptr [esp + 0x68], xmm7
 db 0BBh,000h,0FFh,000h,000h ; mov	ebx, 0xff00
 db 0F3h,00Fh,010h,054h,024h,038h ; movss	xmm2, dword ptr [esp + 0x38]
 db 066h,00Fh,06Eh,064h,024h,024h ; movd	xmm4, dword ptr [esp + 0x24]
 db 0F3h,00Fh,010h,05Ch,024h,030h ; movss	xmm3, dword ptr [esp + 0x30]
 db 0F3h,00Fh,010h,06Ch,024h,014h ; movss	xmm5, dword ptr [esp + 0x14]
 db 0BAh,0FFh,000h,000h,000h ; mov	edx, 0xff
 db 00Fh,028h,0C2h ; movaps	xmm0, xmm2
 db 00Fh,028h,0CAh ; movaps	xmm1, xmm2
 db 066h,00Fh,07Eh,0E1h ; movd	ecx, xmm4
 db 0F3h,00Fh,059h,0C4h ; mulss	xmm0, xmm4
 db 0F3h,00Fh,059h,0CDh ; mulss	xmm1, xmm5
 db 0F3h,00Fh,010h,064h,024h,018h ; movss	xmm4, dword ptr [esp + 0x18]
 db 0C7h,044h,024h,018h,000h,000h,000h,000h ; mov	dword ptr [esp + 0x18], 0x0
 db 081h,0F9h,000h,000h,07Fh,03Fh ; cmp	ecx, 0x3f7f0000
 db 0F3h,00Fh,058h,0C3h ; addss	xmm0, xmm3
 db 0F3h,00Fh,058h,0CBh ; addss	xmm1, xmm3
 db 066h,00Fh,07Eh,0C0h ; movd	eax, xmm0
 db 00Fh,028h,0C2h ; movaps	xmm0, xmm2
 db 066h,00Fh,07Eh,0CEh ; movd	esi, xmm1
 db 00Fh,028h,0CAh ; movaps	xmm1, xmm2
 db 0F3h,00Fh,010h,094h,024h,094h,000h,000h,000h ; movss	xmm2, dword ptr [esp + 0x94]
 db 0F3h,00Fh,059h,0C4h ; mulss	xmm0, xmm4
 db 0F3h,00Fh,059h,0CAh ; mulss	xmm1, xmm2
 db 00Fh,0B6h,0C0h ; movzx	eax, al
 db 00Fh,04Dh,0C2h ; cmovge	eax, edx
 db 031h,0FFh ; xor	edi, edi
 db 066h,00Fh,07Eh,0EAh ; movd	edx, xmm5
 db 0F3h,00Fh,058h,0C3h ; addss	xmm0, xmm3
 db 085h,0C9h ; test	ecx, ecx
 db 0F3h,00Fh,058h,0CBh ; addss	xmm1, xmm3
 db 00Fh,048h,0C7h ; cmovs	eax, edi
 db 0C1h,0E6h,008h ; shl	esi, 0x8
 db 081h,0FAh,000h,000h,07Fh,03Fh ; cmp	edx, 0x3f7f0000
 db 00Fh,0B7h,0F6h ; movzx	esi, si
 db 089h,044h,024h,014h ; mov	dword ptr [esp + 0x14], eax
 db 0B8h,000h,000h,0FFh,000h ; mov	eax, 0xff0000
 db 00Fh,04Dh,0F3h ; cmovge	esi, ebx
 db 085h,0D2h ; test	edx, edx
 db 066h,00Fh,07Eh,0E2h ; movd	edx, xmm4
 db 066h,00Fh,07Eh,0D3h ; movd	ebx, xmm2
 db 00Fh,048h,0F7h ; cmovs	esi, edi
 db 066h,00Fh,07Eh,0C1h ; movd	ecx, xmm0
 db 066h,00Fh,07Eh,0CFh ; movd	edi, xmm1
 db 00Fh,0B6h,0C9h ; movzx	ecx, cl
 db 0C1h,0E1h,010h ; shl	ecx, 0x10
 db 081h,0FAh,000h,000h,07Fh,03Fh ; cmp	edx, 0x3f7f0000
 db 00Fh,04Dh,0C8h ; cmovge	ecx, eax
 db 085h,0D2h ; test	edx, edx
 db 0BAh,000h,000h,000h,000h ; mov	edx, 0x0
 db 0B8h,000h,000h,000h,0FFh ; mov	eax, 0xff000000
 db 00Fh,048h,0CAh ; cmovs	ecx, edx
 db 0C1h,0E7h,018h ; shl	edi, 0x18
 db 081h,0FBh,000h,000h,07Fh,03Fh ; cmp	ebx, 0x3f7f0000
 db 00Fh,04Dh,0F8h ; cmovge	edi, eax
 db 085h,0DBh ; test	ebx, ebx
 db 00Fh,048h,0FAh ; cmovs	edi, edx
 db 083h,07Ch,024h,050h,000h ; cmp	dword ptr [esp + 0x50], 0x0
 db 00Fh,084h,0C7h,000h,000h,000h ; je	0x56df <vxgl_fuse_kernel+0x56df>
 db 0F3h,00Fh,010h,054h,024h,038h ; movss	xmm2, dword ptr [esp + 0x38]
 db 066h,00Fh,06Eh,074h,024h,068h ; movd	xmm6, dword ptr [esp + 0x68]
 db 066h,00Fh,06Eh,0ACh,024h,090h,000h,000h,000h ; movd	xmm5, dword ptr [esp + 0x90]
 db 0F3h,00Fh,010h,0A4h,024h,08Ch,000h,000h,000h ; movss	xmm4, dword ptr [esp + 0x8c]
 db 089h,074h,024h,024h ; mov	dword ptr [esp + 0x24], esi
 db 089h,07Ch,024h,02Ch ; mov	dword ptr [esp + 0x2c], edi
 db 00Fh,028h,0C2h ; movaps	xmm0, xmm2
 db 00Fh,028h,0CAh ; movaps	xmm1, xmm2
 db 0F3h,00Fh,059h,0D4h ; mulss	xmm2, xmm4
 db 066h,00Fh,07Eh,0F2h ; movd	edx, xmm6
 db 066h,00Fh,07Eh,0EEh ; movd	esi, xmm5
 db 066h,00Fh,07Eh,0E7h ; movd	edi, xmm4
 db 0F3h,00Fh,059h,0C6h ; mulss	xmm0, xmm6
 db 0F3h,00Fh,059h,0CDh ; mulss	xmm1, xmm5
 db 081h,0FAh,000h,000h,07Fh,03Fh ; cmp	edx, 0x3f7f0000
 db 0F3h,00Fh,058h,0D3h ; addss	xmm2, xmm3
 db 0F3h,00Fh,058h,0C3h ; addss	xmm0, xmm3
 db 0F3h,00Fh,058h,0CBh ; addss	xmm1, xmm3
 db 0F3h,00Fh,011h,054h,024h,018h ; movss	dword ptr [esp + 0x18], xmm2
 db 066h,00Fh,07Eh,0C0h ; movd	eax, xmm0
 db 00Fh,0B6h,0D8h ; movzx	ebx, al
 db 0B8h,0FFh,000h,000h,000h ; mov	eax, 0xff
 db 00Fh,04Dh,0D8h ; cmovge	ebx, eax
 db 066h,00Fh,07Eh,0C8h ; movd	eax, xmm1
 db 085h,0D2h ; test	edx, edx
 db 0BAh,000h,000h,000h,000h ; mov	edx, 0x0
 db 00Fh,048h,0DAh ; cmovs	ebx, edx
 db 0C1h,0E0h,008h ; shl	eax, 0x8
 db 00Fh,0B7h,0D0h ; movzx	edx, ax
 db 081h,0FEh,000h,000h,07Fh,03Fh ; cmp	esi, 0x3f7f0000
 db 0B8h,000h,0FFh,000h,000h ; mov	eax, 0xff00
 db 00Fh,04Dh,0D0h ; cmovge	edx, eax
 db 085h,0F6h ; test	esi, esi
 db 0B8h,000h,000h,000h,000h ; mov	eax, 0x0
 db 00Fh,0B6h,074h,024h,018h ; movzx	esi, byte ptr [esp + 0x18]
 db 00Fh,048h,0D0h ; cmovs	edx, eax
 db 0C1h,0E6h,010h ; shl	esi, 0x10
 db 0B8h,000h,000h,0FFh,000h ; mov	eax, 0xff0000
 db 081h,0FFh,000h,000h,07Fh,03Fh ; cmp	edi, 0x3f7f0000
 db 00Fh,04Dh,0F0h ; cmovge	esi, eax
 db 085h,0FFh ; test	edi, edi
 db 0B8h,000h,000h,000h,000h ; mov	eax, 0x0
 db 08Bh,07Ch,024h,02Ch ; mov	edi, dword ptr [esp + 0x2c]
 db 00Fh,048h,0F0h ; cmovs	esi, eax
 db 009h,0D6h ; or	esi, edx
 db 009h,0DEh ; or	esi, ebx
 db 089h,074h,024h,018h ; mov	dword ptr [esp + 0x18], esi
 db 08Bh,074h,024h,024h ; mov	esi, dword ptr [esp + 0x24]
 db 08Bh,05Ch,024h,010h ; mov	ebx, dword ptr [esp + 0x10]
 db 08Bh,044h,024h,054h ; mov	eax, dword ptr [esp + 0x54]
 db 009h,0F9h ; or	ecx, edi
 db 00Fh,0AFh,05Ch,024h,058h ; imul	ebx, dword ptr [esp + 0x58]
 db 009h,0F1h ; or	ecx, esi
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 003h,04Ch,024h,014h ; add	ecx, dword ptr [esp + 0x14]
 db 080h,0BCh,024h,0CCh,000h,000h,000h,000h ; cmp	byte ptr [esp + 0xcc], 0x0
 db 0F3h,00Fh,010h,004h,018h ; movss	xmm0, dword ptr [eax + ebx]
 db 0F3h,00Fh,059h,084h,024h,030h,001h,000h,000h ; mulss	xmm0, dword ptr [esp + 0x130]
 db 0F3h,00Fh,058h,084h,024h,010h,001h,000h,000h ; addss	xmm0, dword ptr [esp + 0x110]
 db 0F3h,00Fh,011h,006h ; movss	dword ptr [esi], xmm0
 db 00Fh,084h,0C2h,000h,000h,000h ; je	0x57e3 <vxgl_fuse_kernel+0x57e3>
 db 0F3h,00Fh,010h,044h,018h,004h ; movss	xmm0, dword ptr [eax + ebx + 0x4]
 db 083h,07Ch,024h,060h,000h ; cmp	dword ptr [esp + 0x60], 0x0
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 08Bh,07Ch,024h,028h ; mov	edi, dword ptr [esp + 0x28]
 db 0F3h,00Fh,059h,084h,024h,0F0h,000h,000h,000h ; mulss	xmm0, dword ptr [esp + 0xf0]
 db 0F3h,00Fh,058h,084h,024h,0B0h,000h,000h,000h ; addss	xmm0, dword ptr [esp + 0xb0]
 db 0F3h,00Fh,011h,046h,004h ; movss	dword ptr [esi + 0x4], xmm0
 db 0F3h,00Fh,010h,044h,018h,008h ; movss	xmm0, dword ptr [eax + ebx + 0x8]
 db 0F3h,00Fh,059h,084h,024h,0E0h,000h,000h,000h ; mulss	xmm0, dword ptr [esp + 0xe0]
 db 0F3h,00Fh,058h,044h,024h,070h ; addss	xmm0, dword ptr [esp + 0x70]
 db 0F3h,00Fh,011h,046h,008h ; movss	dword ptr [esi + 0x8], xmm0
 db 0F3h,00Fh,010h,044h,018h,00Ch ; movss	xmm0, dword ptr [eax + ebx + 0xc]
 db 0F3h,00Fh,011h,046h,00Ch ; movss	dword ptr [esi + 0xc], xmm0
 db 089h,04Eh,010h ; mov	dword ptr [esi + 0x10], ecx
 db 08Bh,074h,024h,020h ; mov	esi, dword ptr [esp + 0x20]
 db 00Fh,084h,081h,003h,000h,000h ; je	0x5afd <vxgl_fuse_kernel+0x5afd>
 db 08Bh,082h,0A8h,000h,000h,000h ; mov	eax, dword ptr [edx + 0xa8]
 db 08Bh,04Ch,024h,010h ; mov	ecx, dword ptr [esp + 0x10]
 db 00Fh,0AFh,0C1h ; imul	eax, ecx
 db 08Bh,08Ah,0A4h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xa4]
 db 083h,0BAh,0A0h,000h,000h,000h,000h ; cmp	dword ptr [edx + 0xa0], 0x0
 db 00Fh,084h,0FDh,001h,000h,000h ; je	0x5999 <vxgl_fuse_kernel+0x5999>
 db 0F3h,00Fh,010h,00Ch,001h ; movss	xmm1, dword ptr [ecx + eax]
 db 0F3h,00Fh,010h,044h,001h,004h ; movss	xmm0, dword ptr [ecx + eax + 0x4]
 db 0F3h,00Fh,059h,08Ah,0B0h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb0]
 db 0F3h,00Fh,059h,082h,0B4h,000h,000h,000h ; mulss	xmm0, dword ptr [edx + 0xb4]
 db 08Bh,092h,0ACh,000h,000h,000h ; mov	edx, dword ptr [edx + 0xac]
 db 083h,0FAh,003h ; cmp	edx, 0x3
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 00Fh,084h,0FFh,001h,000h,000h ; je	0x59c9 <vxgl_fuse_kernel+0x59c9>
 db 083h,0FAh,002h ; cmp	edx, 0x2
 db 00Fh,085h,015h,002h,000h,000h ; jne	0x59e8 <vxgl_fuse_kernel+0x59e8>
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,058h,082h,0BCh,000h,000h,000h ; addss	xmm0, dword ptr [edx + 0xbc]
 db 0E9h,02Ch,002h,000h,000h ; jmp	0x5a0f <vxgl_fuse_kernel+0x5a0f>
 db 08Bh,084h,024h,0DCh,000h,000h,000h ; mov	eax, dword ptr [esp + 0xdc]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 083h,0F8h,004h ; cmp	eax, 0x4
 db 072h,048h ; jb	0x583a <vxgl_fuse_kernel+0x583a>
 db 08Bh,044h,024h,054h ; mov	eax, dword ptr [esp + 0x54]
 db 0BFh,0FFh,000h,000h,000h ; mov	edi, 0xff
 db 0F3h,00Fh,010h,044h,018h,004h ; movss	xmm0, dword ptr [eax + ebx + 0x4]
 db 0F3h,00Fh,059h,084h,024h,0F0h,000h,000h,000h ; mulss	xmm0, dword ptr [esp + 0xf0]
 db 0F3h,00Fh,058h,084h,024h,0B0h,000h,000h,000h ; addss	xmm0, dword ptr [esp + 0xb0]
 db 0F3h,00Fh,011h,046h,004h ; movss	dword ptr [esi + 0x4], xmm0
 db 0F3h,00Fh,010h,044h,018h,008h ; movss	xmm0, dword ptr [eax + ebx + 0x8]
 db 0F3h,00Fh,059h,084h,024h,0E0h,000h,000h,000h ; mulss	xmm0, dword ptr [esp + 0xe0]
 db 0F3h,00Fh,058h,044h,024h,070h ; addss	xmm0, dword ptr [esp + 0x70]
 db 0F3h,00Fh,011h,046h,008h ; movss	dword ptr [esi + 0x8], xmm0
 db 0F3h,00Fh,010h,044h,018h,00Ch ; movss	xmm0, dword ptr [eax + ebx + 0xc]
 db 0EBh,072h ; jmp	0x58ac <vxgl_fuse_kernel+0x58ac>
 db 083h,0F8h,001h ; cmp	eax, 0x1
 db 076h,04Bh ; jbe	0x588a <vxgl_fuse_kernel+0x588a>
 db 08Bh,07Ch,024h,054h ; mov	edi, dword ptr [esp + 0x54]
 db 083h,0F8h,003h ; cmp	eax, 0x3
 db 0F3h,00Fh,010h,044h,01Fh,004h ; movss	xmm0, dword ptr [edi + ebx + 0x4]
 db 0BFh,0FFh,000h,000h,000h ; mov	edi, 0xff
 db 0F3h,00Fh,059h,084h,024h,0F0h,000h,000h,000h ; mulss	xmm0, dword ptr [esp + 0xf0]
 db 0F3h,00Fh,058h,084h,024h,0B0h,000h,000h,000h ; addss	xmm0, dword ptr [esp + 0xb0]
 db 0F3h,00Fh,011h,046h,004h ; movss	dword ptr [esi + 0x4], xmm0
 db 00Fh,028h,044h,024h,070h ; movaps	xmm0, xmmword ptr [esp + 0x70]
 db 075h,032h ; jne	0x58a1 <vxgl_fuse_kernel+0x58a1>
 db 08Bh,044h,024h,054h ; mov	eax, dword ptr [esp + 0x54]
 db 0F3h,00Fh,010h,044h,018h,008h ; movss	xmm0, dword ptr [eax + ebx + 0x8]
 db 0F3h,00Fh,059h,084h,024h,0E0h,000h,000h,000h ; mulss	xmm0, dword ptr [esp + 0xe0]
 db 0F3h,00Fh,058h,044h,024h,070h ; addss	xmm0, dword ptr [esp + 0x70]
 db 0EBh,017h ; jmp	0x58a1 <vxgl_fuse_kernel+0x58a1>
 db 00Fh,028h,084h,024h,0B0h,000h,000h,000h ; movaps	xmm0, xmmword ptr [esp + 0xb0]
 db 0BFh,0FFh,000h,000h,000h ; mov	edi, 0xff
 db 0F3h,00Fh,011h,046h,004h ; movss	dword ptr [esi + 0x4], xmm0
 db 00Fh,028h,044h,024h,070h ; movaps	xmm0, xmmword ptr [esp + 0x70]
 db 0F3h,00Fh,011h,046h,008h ; movss	dword ptr [esi + 0x8], xmm0
 db 0F3h,00Fh,010h,044h,024h,048h ; movss	xmm0, dword ptr [esp + 0x48]
 db 083h,07Ch,024h,050h,000h ; cmp	dword ptr [esp + 0x50], 0x0
 db 08Bh,05Ch,024h,028h ; mov	ebx, dword ptr [esp + 0x28]
 db 0F3h,00Fh,011h,046h,00Ch ; movss	dword ptr [esi + 0xc], xmm0
 db 089h,04Eh,010h ; mov	dword ptr [esi + 0x10], ecx
 db 074h,06Ah ; je	0x5929 <vxgl_fuse_kernel+0x5929>
 db 083h,07Ch,024h,060h,000h ; cmp	dword ptr [esp + 0x60], 0x0
 db 00Fh,084h,0D6h,000h,000h,000h ; je	0x59a0 <vxgl_fuse_kernel+0x59a0>
 db 08Bh,08Ah,0A8h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xa8]
 db 089h,0D0h ; mov	eax, edx
 db 00Fh,0AFh,04Ch,024h,010h ; imul	ecx, dword ptr [esp + 0x10]
 db 083h,0BAh,0A0h,000h,000h,000h,000h ; cmp	dword ptr [edx + 0xa0], 0x0
 db 08Bh,092h,0A4h,000h,000h,000h ; mov	edx, dword ptr [edx + 0xa4]
 db 00Fh,084h,0D3h,000h,000h,000h ; je	0x59bd <vxgl_fuse_kernel+0x59bd>
 db 0F3h,00Fh,010h,00Ch,00Ah ; movss	xmm1, dword ptr [edx + ecx]
 db 0F3h,00Fh,010h,044h,00Ah,004h ; movss	xmm0, dword ptr [edx + ecx + 0x4]
 db 08Bh,0B0h,0ACh,000h,000h,000h ; mov	esi, dword ptr [eax + 0xac]
 db 0F3h,00Fh,059h,088h,0B0h,000h,000h,000h ; mulss	xmm1, dword ptr [eax + 0xb0]
 db 0F3h,00Fh,059h,080h,0B4h,000h,000h,000h ; mulss	xmm0, dword ptr [eax + 0xb4]
 db 083h,0FEh,003h ; cmp	esi, 0x3
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 00Fh,084h,045h,002h,000h,000h ; je	0x5b5d <vxgl_fuse_kernel+0x5b5d>
 db 083h,0FEh,002h ; cmp	esi, 0x2
 db 00Fh,085h,05Fh,002h,000h,000h ; jne	0x5b80 <vxgl_fuse_kernel+0x5b80>
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0E9h,049h,002h,000h,000h ; jmp	0x5b72 <vxgl_fuse_kernel+0x5b72>
 db 083h,07Ch,024h,060h,000h ; cmp	dword ptr [esp + 0x60], 0x0
 db 00Fh,084h,06Bh,003h,000h,000h ; je	0x5c9f <vxgl_fuse_kernel+0x5c9f>
 db 08Bh,082h,0A8h,000h,000h,000h ; mov	eax, dword ptr [edx + 0xa8]
 db 08Bh,08Ah,0A4h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xa4]
 db 00Fh,0AFh,044h,024h,010h ; imul	eax, dword ptr [esp + 0x10]
 db 083h,0BAh,0A0h,000h,000h,000h,000h ; cmp	dword ptr [edx + 0xa0], 0x0
 db 00Fh,084h,001h,002h,000h,000h ; je	0x5b53 <vxgl_fuse_kernel+0x5b53>
 db 0F3h,00Fh,010h,00Ch,001h ; movss	xmm1, dword ptr [ecx + eax]
 db 0F3h,00Fh,010h,044h,001h,004h ; movss	xmm0, dword ptr [ecx + eax + 0x4]
 db 0F3h,00Fh,059h,08Ah,0B0h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb0]
 db 0F3h,00Fh,059h,082h,0B4h,000h,000h,000h ; mulss	xmm0, dword ptr [edx + 0xb4]
 db 08Bh,092h,0ACh,000h,000h,000h ; mov	edx, dword ptr [edx + 0xac]
 db 083h,0FAh,003h ; cmp	edx, 0x3
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 00Fh,084h,0AAh,003h,000h,000h ; je	0x5d2a <vxgl_fuse_kernel+0x5d2a>
 db 083h,0FAh,002h ; cmp	edx, 0x2
 db 00Fh,085h,0C0h,003h,000h,000h ; jne	0x5d49 <vxgl_fuse_kernel+0x5d49>
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,058h,082h,0BCh,000h,000h,000h ; addss	xmm0, dword ptr [edx + 0xbc]
 db 0E9h,0D7h,003h,000h,000h ; jmp	0x5d70 <vxgl_fuse_kernel+0x5d70>
 db 0F3h,00Fh,010h,004h,001h ; movss	xmm0, dword ptr [ecx + eax]
 db 0EBh,06Fh ; jmp	0x5a0f <vxgl_fuse_kernel+0x5a0f>
 db 08Bh,044h,024h,018h ; mov	eax, dword ptr [esp + 0x18]
 db 088h,046h,014h ; mov	byte ptr [esi + 0x14], al
 db 088h,066h,015h ; mov	byte ptr [esi + 0x15], ah
 db 0C1h,0E8h,010h ; shr	eax, 0x10
 db 088h,046h,016h ; mov	byte ptr [esi + 0x16], al
 db 085h,0DBh ; test	ebx, ebx
 db 00Fh,085h,0EFh,002h,000h,000h ; jne	0x5ca7 <vxgl_fuse_kernel+0x5ca7>
 db 0E9h,03Eh,0F4h,0FFh,0FFh ; jmp	0x4dfb <vxgl_fuse_kernel+0x4dfb>
 db 0F3h,00Fh,010h,004h,00Ah ; movss	xmm0, dword ptr [edx + ecx]
 db 089h,0C2h ; mov	edx, eax
 db 0E9h,0E4h,001h,000h,000h ; jmp	0x5bad <vxgl_fuse_kernel+0x5bad>
 db 0F3h,00Fh,010h,04Ch,001h,008h ; movss	xmm1, dword ptr [ecx + eax + 0x8]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,059h,08Ah,0B8h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb8]
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,058h,082h,0BCh,000h,000h,000h ; addss	xmm0, dword ptr [edx + 0xbc]
 db 0EBh,027h ; jmp	0x5a0f <vxgl_fuse_kernel+0x5a0f>
 db 0F3h,00Fh,010h,04Ch,001h,008h ; movss	xmm1, dword ptr [ecx + eax + 0x8]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,010h,054h,001h,00Ch ; movss	xmm2, dword ptr [ecx + eax + 0xc]
 db 0F3h,00Fh,059h,08Ah,0B8h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb8]
 db 0F3h,00Fh,059h,092h,0BCh,000h,000h,000h ; mulss	xmm2, dword ptr [edx + 0xbc]
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,058h,0C2h ; addss	xmm0, xmm2
 db 0F3h,00Fh,010h,08Ah,03Ch,006h,000h,000h ; movss	xmm1, dword ptr [edx + 0x63c]
 db 08Bh,082h,09Ch,000h,000h,000h ; mov	eax, dword ptr [edx + 0x9c]
 db 083h,0F8h,002h ; cmp	eax, 0x2
 db 00Fh,054h,0C8h ; andps	xmm1, xmm0
 db 074h,034h ; je	0x5a59 <vxgl_fuse_kernel+0x5a59>
 db 083h,0F8h,001h ; cmp	eax, 0x1
 db 075h,039h ; jne	0x5a63 <vxgl_fuse_kernel+0x5a63>
 db 0F3h,00Fh,010h,092h,0C0h,000h,000h,000h ; movss	xmm2, dword ptr [edx + 0xc0]
 db 0F3h,00Fh,010h,082h,034h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x634]
 db 0F3h,00Fh,05Ch,0D1h ; subss	xmm2, xmm1
 db 0F3h,00Fh,059h,092h,0C4h,000h,000h,000h ; mulss	xmm2, dword ptr [edx + 0xc4]
 db 00Fh,02Eh,0C2h ; ucomiss	xmm0, xmm2
 db 077h,07Bh ; ja	0x5ac6 <vxgl_fuse_kernel+0x5ac6>
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,000h ; movss	xmm0, dword ptr [eax]
 db 0F3h,00Fh,05Dh,0C2h ; minss	xmm0, xmm2
 db 0EBh,06Dh ; jmp	0x5ac6 <vxgl_fuse_kernel+0x5ac6>
 db 0F3h,00Fh,010h,082h,0C4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xc4]
 db 0EBh,00Ch ; jmp	0x5a6f <vxgl_fuse_kernel+0x5a6f>
 db 0F3h,00Fh,010h,082h,0C4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xc4]
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 00Fh,057h,0C0h ; xorps	xmm0, xmm0
 db 0F3h,00Fh,05Ah,0C1h ; cvtss2sd	xmm0, xmm1
 db 0F2h,00Fh,059h,082h,040h,006h,000h,000h ; mulsd	xmm0, qword ptr [edx + 0x640]
 db 00Fh,057h,0C9h ; xorps	xmm1, xmm1
 db 0F2h,00Fh,05Ah,0C8h ; cvtsd2ss	xmm1, xmm0
 db 0F3h,00Fh,02Ch,0C1h ; cvttss2si	eax, xmm1
 db 03Dh,0FFh,000h,000h,000h ; cmp	eax, 0xff
 db 072h,00Ah ; jb	0x5a9e <vxgl_fuse_kernel+0x5a9e>
 db 0F3h,00Fh,010h,082h,030h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x630]
 db 0EBh,028h ; jmp	0x5ac6 <vxgl_fuse_kernel+0x5ac6>
 db 00Fh,057h,0D2h ; xorps	xmm2, xmm2
 db 0F3h,00Fh,02Ah,0D0h ; cvtsi2ss	xmm2, eax
 db 08Bh,08Ah,0C8h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xc8]
 db 0F3h,00Fh,010h,01Ch,081h ; movss	xmm3, dword ptr [ecx + 4*eax]
 db 0F3h,00Fh,010h,044h,081h,004h ; movss	xmm0, dword ptr [ecx + 4*eax + 0x4]
 db 0F3h,00Fh,05Ch,0C3h ; subss	xmm0, xmm3
 db 0F3h,00Fh,05Ch,0CAh ; subss	xmm1, xmm2
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,058h,0C3h ; addss	xmm0, xmm3
 db 0F3h,00Fh,010h,04Ch,024h,038h ; movss	xmm1, dword ptr [esp + 0x38]
 db 066h,00Fh,07Eh,0C1h ; movd	ecx, xmm0
 db 0BBh,0FFh,000h,000h,000h ; mov	ebx, 0xff
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 0F3h,00Fh,058h,04Ch,024h,030h ; addss	xmm1, dword ptr [esp + 0x30]
 db 081h,0F9h,000h,000h,07Fh,03Fh ; cmp	ecx, 0x3f7f0000
 db 066h,00Fh,07Eh,0C8h ; movd	eax, xmm1
 db 00Fh,04Dh,0C3h ; cmovge	eax, ebx
 db 085h,0C9h ; test	ecx, ecx
 db 0B9h,000h,000h,000h,000h ; mov	ecx, 0x0
 db 08Bh,05Ch,024h,00Ch ; mov	ebx, dword ptr [esp + 0xc]
 db 00Fh,048h,0C1h ; cmovs	eax, ecx
 db 088h,043h,017h ; mov	byte ptr [ebx + 0x17], al
 db 085h,0FFh ; test	edi, edi
 db 00Fh,084h,0F6h,0F2h,0FFh,0FFh ; je	0x4dfb <vxgl_fuse_kernel+0x4dfb>
 db 08Bh,044h,024h,010h ; mov	eax, dword ptr [esp + 0x10]
 db 08Bh,08Ch,024h,00Ch,001h,000h,000h ; mov	ecx, dword ptr [esp + 0x10c]
 db 00Fh,0AFh,044h,024h,044h ; imul	eax, dword ptr [esp + 0x44]
 db 083h,0FFh,001h ; cmp	edi, 0x1
 db 0F2h,00Fh,010h,004h,006h ; movsd	xmm0, qword ptr [esi + eax]
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 0F2h,00Fh,011h,004h,00Eh ; movsd	qword ptr [esi + ecx], xmm0
 db 00Fh,084h,0CFh,0F2h,0FFh,0FFh ; je	0x4dfb <vxgl_fuse_kernel+0x4dfb>
 db 08Bh,044h,024h,010h ; mov	eax, dword ptr [esp + 0x10]
 db 08Bh,04Ch,024h,040h ; mov	ecx, dword ptr [esp + 0x40]
 db 00Fh,0AFh,044h,024h,05Ch ; imul	eax, dword ptr [esp + 0x5c]
 db 0F2h,00Fh,010h,004h,001h ; movsd	xmm0, qword ptr [ecx + eax]
 db 08Bh,044h,024h,00Ch ; mov	eax, dword ptr [esp + 0xc]
 db 08Bh,08Ch,024h,008h,001h,000h,000h ; mov	ecx, dword ptr [esp + 0x108]
 db 0F2h,00Fh,011h,004h,008h ; movsd	qword ptr [eax + ecx], xmm0
 db 0E9h,0A8h,0F2h,0FFh,0FFh ; jmp	0x4dfb <vxgl_fuse_kernel+0x4dfb>
 db 0F3h,00Fh,010h,004h,001h ; movss	xmm0, dword ptr [ecx + eax]
 db 0E9h,013h,002h,000h,000h ; jmp	0x5d70 <vxgl_fuse_kernel+0x5d70>
 db 0F3h,00Fh,010h,04Ch,00Ah,008h ; movss	xmm1, dword ptr [edx + ecx + 0x8]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,059h,08Ah,0B8h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb8]
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,058h,082h,0BCh,000h,000h,000h ; addss	xmm0, dword ptr [edx + 0xbc]
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 0EBh,02Dh ; jmp	0x5bad <vxgl_fuse_kernel+0x5bad>
 db 0F3h,00Fh,010h,04Ch,00Ah,008h ; movss	xmm1, dword ptr [edx + ecx + 0x8]
 db 08Bh,045h,008h ; mov	eax, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,010h,054h,00Ah,00Ch ; movss	xmm2, dword ptr [edx + ecx + 0xc]
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 0F3h,00Fh,059h,088h,0B8h,000h,000h,000h ; mulss	xmm1, dword ptr [eax + 0xb8]
 db 0F3h,00Fh,059h,090h,0BCh,000h,000h,000h ; mulss	xmm2, dword ptr [eax + 0xbc]
 db 089h,0C2h ; mov	edx, eax
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,058h,0C2h ; addss	xmm0, xmm2
 db 0F3h,00Fh,010h,08Ah,03Ch,006h,000h,000h ; movss	xmm1, dword ptr [edx + 0x63c]
 db 08Bh,08Ah,09Ch,000h,000h,000h ; mov	ecx, dword ptr [edx + 0x9c]
 db 083h,0F9h,002h ; cmp	ecx, 0x2
 db 00Fh,054h,0C8h ; andps	xmm1, xmm0
 db 074h,034h ; je	0x5bf7 <vxgl_fuse_kernel+0x5bf7>
 db 083h,0F9h,001h ; cmp	ecx, 0x1
 db 075h,039h ; jne	0x5c01 <vxgl_fuse_kernel+0x5c01>
 db 0F3h,00Fh,010h,092h,0C0h,000h,000h,000h ; movss	xmm2, dword ptr [edx + 0xc0]
 db 0F3h,00Fh,010h,082h,034h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x634]
 db 0F3h,00Fh,05Ch,0D1h ; subss	xmm2, xmm1
 db 0F3h,00Fh,059h,092h,0C4h,000h,000h,000h ; mulss	xmm2, dword ptr [edx + 0xc4]
 db 00Fh,02Eh,0C2h ; ucomiss	xmm0, xmm2
 db 077h,07Ch ; ja	0x5c65 <vxgl_fuse_kernel+0x5c65>
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,000h ; movss	xmm0, dword ptr [eax]
 db 0F3h,00Fh,05Dh,0C2h ; minss	xmm0, xmm2
 db 0EBh,06Eh ; jmp	0x5c65 <vxgl_fuse_kernel+0x5c65>
 db 0F3h,00Fh,010h,082h,0C4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xc4]
 db 0EBh,00Ch ; jmp	0x5c0d <vxgl_fuse_kernel+0x5c0d>
 db 0F3h,00Fh,010h,082h,0C4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xc4]
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 00Fh,057h,0C0h ; xorps	xmm0, xmm0
 db 0F3h,00Fh,05Ah,0C1h ; cvtss2sd	xmm0, xmm1
 db 0F2h,00Fh,059h,082h,040h,006h,000h,000h ; mulsd	xmm0, qword ptr [edx + 0x640]
 db 00Fh,057h,0C9h ; xorps	xmm1, xmm1
 db 0F2h,00Fh,05Ah,0C8h ; cvtsd2ss	xmm1, xmm0
 db 0F3h,00Fh,02Ch,0C9h ; cvttss2si	ecx, xmm1
 db 081h,0F9h,0FFh,000h,000h,000h ; cmp	ecx, 0xff
 db 072h,00Ah ; jb	0x5c3d <vxgl_fuse_kernel+0x5c3d>
 db 0F3h,00Fh,010h,082h,030h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x630]
 db 0EBh,028h ; jmp	0x5c65 <vxgl_fuse_kernel+0x5c65>
 db 00Fh,057h,0D2h ; xorps	xmm2, xmm2
 db 0F3h,00Fh,02Ah,0D1h ; cvtsi2ss	xmm2, ecx
 db 08Bh,082h,0C8h,000h,000h,000h ; mov	eax, dword ptr [edx + 0xc8]
 db 0F3h,00Fh,010h,01Ch,088h ; movss	xmm3, dword ptr [eax + 4*ecx]
 db 0F3h,00Fh,010h,044h,088h,004h ; movss	xmm0, dword ptr [eax + 4*ecx + 0x4]
 db 0F3h,00Fh,05Ch,0C3h ; subss	xmm0, xmm3
 db 0F3h,00Fh,05Ch,0CAh ; subss	xmm1, xmm2
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,058h,0C3h ; addss	xmm0, xmm3
 db 0F3h,00Fh,010h,04Ch,024h,038h ; movss	xmm1, dword ptr [esp + 0x38]
 db 066h,00Fh,07Eh,0C1h ; movd	ecx, xmm0
 db 0BFh,000h,000h,000h,0FFh ; mov	edi, 0xff000000
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 0F3h,00Fh,058h,04Ch,024h,030h ; addss	xmm1, dword ptr [esp + 0x30]
 db 066h,00Fh,07Eh,0C8h ; movd	eax, xmm1
 db 0C1h,0E0h,018h ; shl	eax, 0x18
 db 081h,0F9h,000h,000h,07Fh,03Fh ; cmp	ecx, 0x3f7f0000
 db 00Fh,04Dh,0C7h ; cmovge	eax, edi
 db 085h,0C9h ; test	ecx, ecx
 db 0BFh,000h,000h,000h,000h ; mov	edi, 0x0
 db 00Fh,048h,0C7h ; cmovs	eax, edi
 db 003h,044h,024h,018h ; add	eax, dword ptr [esp + 0x18]
 db 089h,046h,014h ; mov	dword ptr [esi + 0x14], eax
 db 085h,0DBh ; test	ebx, ebx
 db 00Fh,084h,054h,0F1h,0FFh,0FFh ; je	0x4dfb <vxgl_fuse_kernel+0x4dfb>
 db 08Bh,044h,024h,010h ; mov	eax, dword ptr [esp + 0x10]
 db 08Bh,04Ah,020h ; mov	ecx, dword ptr [edx + 0x20]
 db 00Fh,0AFh,044h,024h,044h ; imul	eax, dword ptr [esp + 0x44]
 db 083h,0BCh,024h,09Ch,000h,000h,000h,002h ; cmp	dword ptr [esp + 0x9c], 0x2
 db 072h,01Dh ; jb	0x5cda <vxgl_fuse_kernel+0x5cda>
 db 08Bh,074h,024h,020h ; mov	esi, dword ptr [esp + 0x20]
 db 0F2h,00Fh,010h,004h,006h ; movsd	xmm0, qword ptr [esi + eax]
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 0F2h,00Fh,011h,004h,00Eh ; movsd	qword ptr [esi + ecx], xmm0
 db 083h,0FBh,001h ; cmp	ebx, 0x1
 db 00Fh,084h,023h,0F1h,0FFh,0FFh ; je	0x4dfb <vxgl_fuse_kernel+0x4dfb>
 db 0EBh,01Fh ; jmp	0x5cf9 <vxgl_fuse_kernel+0x5cf9>
 db 08Bh,074h,024h,020h ; mov	esi, dword ptr [esp + 0x20]
 db 08Bh,07Ch,024h,00Ch ; mov	edi, dword ptr [esp + 0xc]
 db 08Bh,004h,006h ; mov	eax, dword ptr [esi + eax]
 db 089h,004h,00Fh ; mov	dword ptr [edi + ecx], eax
 db 0C7h,044h,00Fh,004h,000h,000h,000h,000h ; mov	dword ptr [edi + ecx + 0x4], 0x0
 db 083h,0FBh,001h ; cmp	ebx, 0x1
 db 00Fh,084h,002h,0F1h,0FFh,0FFh ; je	0x4dfb <vxgl_fuse_kernel+0x4dfb>
 db 08Bh,044h,024h,010h ; mov	eax, dword ptr [esp + 0x10]
 db 08Bh,04Ah,024h ; mov	ecx, dword ptr [edx + 0x24]
 db 00Fh,0AFh,044h,024h,05Ch ; imul	eax, dword ptr [esp + 0x5c]
 db 083h,0BCh,024h,098h,000h,000h,000h,002h ; cmp	dword ptr [esp + 0x98], 0x2
 db 00Fh,082h,0D2h,0F0h,0FFh,0FFh ; jb	0x4de5 <vxgl_fuse_kernel+0x4de5>
 db 08Bh,074h,024h,040h ; mov	esi, dword ptr [esp + 0x40]
 db 0F2h,00Fh,010h,004h,006h ; movsd	xmm0, qword ptr [esi + eax]
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 0F2h,00Fh,011h,004h,00Eh ; movsd	qword ptr [esi + ecx], xmm0
 db 0E9h,0D1h,0F0h,0FFh,0FFh ; jmp	0x4dfb <vxgl_fuse_kernel+0x4dfb>
 db 0F3h,00Fh,010h,04Ch,001h,008h ; movss	xmm1, dword ptr [ecx + eax + 0x8]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,059h,08Ah,0B8h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb8]
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,058h,082h,0BCh,000h,000h,000h ; addss	xmm0, dword ptr [edx + 0xbc]
 db 0EBh,027h ; jmp	0x5d70 <vxgl_fuse_kernel+0x5d70>
 db 0F3h,00Fh,010h,04Ch,001h,008h ; movss	xmm1, dword ptr [ecx + eax + 0x8]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,010h,054h,001h,00Ch ; movss	xmm2, dword ptr [ecx + eax + 0xc]
 db 0F3h,00Fh,059h,08Ah,0B8h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb8]
 db 0F3h,00Fh,059h,092h,0BCh,000h,000h,000h ; mulss	xmm2, dword ptr [edx + 0xbc]
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,058h,0C2h ; addss	xmm0, xmm2
 db 0F3h,00Fh,010h,08Ah,03Ch,006h,000h,000h ; movss	xmm1, dword ptr [edx + 0x63c]
 db 08Bh,082h,09Ch,000h,000h,000h ; mov	eax, dword ptr [edx + 0x9c]
 db 083h,0F8h,002h ; cmp	eax, 0x2
 db 00Fh,054h,0C8h ; andps	xmm1, xmm0
 db 074h,034h ; je	0x5dba <vxgl_fuse_kernel+0x5dba>
 db 083h,0F8h,001h ; cmp	eax, 0x1
 db 075h,039h ; jne	0x5dc4 <vxgl_fuse_kernel+0x5dc4>
 db 0F3h,00Fh,010h,092h,0C0h,000h,000h,000h ; movss	xmm2, dword ptr [edx + 0xc0]
 db 0F3h,00Fh,010h,082h,034h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x634]
 db 0F3h,00Fh,05Ch,0D1h ; subss	xmm2, xmm1
 db 0F3h,00Fh,059h,092h,0C4h,000h,000h,000h ; mulss	xmm2, dword ptr [edx + 0xc4]
 db 00Fh,02Eh,0C2h ; ucomiss	xmm0, xmm2
 db 077h,07Bh ; ja	0x5e27 <vxgl_fuse_kernel+0x5e27>
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,000h ; movss	xmm0, dword ptr [eax]
 db 0F3h,00Fh,05Dh,0C2h ; minss	xmm0, xmm2
 db 0EBh,06Dh ; jmp	0x5e27 <vxgl_fuse_kernel+0x5e27>
 db 0F3h,00Fh,010h,082h,0C4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xc4]
 db 0EBh,00Ch ; jmp	0x5dd0 <vxgl_fuse_kernel+0x5dd0>
 db 0F3h,00Fh,010h,082h,0C4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xc4]
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 00Fh,057h,0C0h ; xorps	xmm0, xmm0
 db 0F3h,00Fh,05Ah,0C1h ; cvtss2sd	xmm0, xmm1
 db 0F2h,00Fh,059h,082h,040h,006h,000h,000h ; mulsd	xmm0, qword ptr [edx + 0x640]
 db 00Fh,057h,0C9h ; xorps	xmm1, xmm1
 db 0F2h,00Fh,05Ah,0C8h ; cvtsd2ss	xmm1, xmm0
 db 0F3h,00Fh,02Ch,0C1h ; cvttss2si	eax, xmm1
 db 03Dh,0FFh,000h,000h,000h ; cmp	eax, 0xff
 db 072h,00Ah ; jb	0x5dff <vxgl_fuse_kernel+0x5dff>
 db 0F3h,00Fh,010h,082h,030h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x630]
 db 0EBh,028h ; jmp	0x5e27 <vxgl_fuse_kernel+0x5e27>
 db 00Fh,057h,0D2h ; xorps	xmm2, xmm2
 db 0F3h,00Fh,02Ah,0D0h ; cvtsi2ss	xmm2, eax
 db 08Bh,08Ah,0C8h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xc8]
 db 0F3h,00Fh,010h,01Ch,081h ; movss	xmm3, dword ptr [ecx + 4*eax]
 db 0F3h,00Fh,010h,044h,081h,004h ; movss	xmm0, dword ptr [ecx + 4*eax + 0x4]
 db 0F3h,00Fh,05Ch,0C3h ; subss	xmm0, xmm3
 db 0F3h,00Fh,05Ch,0CAh ; subss	xmm1, xmm2
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,058h,0C3h ; addss	xmm0, xmm3
 db 0F3h,00Fh,010h,04Ch,024h,038h ; movss	xmm1, dword ptr [esp + 0x38]
 db 066h,00Fh,07Eh,0C1h ; movd	ecx, xmm0
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 0F3h,00Fh,058h,04Ch,024h,030h ; addss	xmm1, dword ptr [esp + 0x30]
 db 081h,0F9h,000h,000h,07Fh,03Fh ; cmp	ecx, 0x3f7f0000
 db 066h,00Fh,07Eh,0C8h ; movd	eax, xmm1
 db 00Fh,04Dh,0C7h ; cmovge	eax, edi
 db 085h,0C9h ; test	ecx, ecx
 db 0BFh,000h,000h,000h,000h ; mov	edi, 0x0
 db 00Fh,048h,0C7h ; cmovs	eax, edi
 db 088h,046h,017h ; mov	byte ptr [esi + 0x17], al
 db 085h,0DBh ; test	ebx, ebx
 db 00Fh,085h,04Ah,0FEh,0FFh,0FFh ; jne	0x5ca7 <vxgl_fuse_kernel+0x5ca7>
 db 0E9h,099h,0EFh,0FFh,0FFh ; jmp	0x4dfb <vxgl_fuse_kernel+0x4dfb>
 db 08Bh,074h,024h,040h ; mov	esi, dword ptr [esp + 0x40]
 db 08Bh,05Ch,024h,00Ch ; mov	ebx, dword ptr [esp + 0xc]
 db 08Bh,004h,006h ; mov	eax, dword ptr [esi + eax]
 db 089h,004h,00Bh ; mov	dword ptr [ebx + ecx], eax
 db 0C7h,044h,00Bh,004h,000h,000h,000h,000h ; mov	dword ptr [ebx + ecx + 0x4], 0x0
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 047h ; inc	edi
 db 003h,074h,024h,064h ; add	esi, dword ptr [esp + 0x64]
 db 03Bh,07Ch,024h,03Ch ; cmp	edi, dword ptr [esp + 0x3c]
 db 00Fh,084h,01Fh,039h,000h,000h ; je	0x97aa <vxgl_fuse_kernel+0x97aa>
 db 08Bh,08Ah,0D8h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xd8]
 db 0F3h,00Fh,010h,082h,000h,001h,000h,000h ; movss	xmm0, dword ptr [edx + 0x100]
 db 089h,074h,024h,00Ch ; mov	dword ptr [esp + 0xc], esi
 db 089h,0FBh ; mov	ebx, edi
 db 08Bh,0B2h,0D4h,000h,000h,000h ; mov	esi, dword ptr [edx + 0xd4]
 db 08Bh,082h,0E0h,000h,000h,000h ; mov	eax, dword ptr [edx + 0xe0]
 db 00Fh,0AFh,0CFh ; imul	ecx, edi
 db 0F3h,00Fh,011h,084h,024h,094h,000h,000h,000h ; movss	dword ptr [esp + 0x94], xmm0
 db 0F3h,00Fh,010h,082h,0F4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xf4]
 db 08Dh,03Ah ; lea	edi, [edx]
 db 089h,05Ch,024h,010h ; mov	dword ptr [esp + 0x10], ebx
 db 0F3h,00Fh,011h,044h,024h,014h ; movss	dword ptr [esp + 0x14], xmm0
 db 083h,0BAh,0DCh,000h,000h,000h,003h ; cmp	dword ptr [edx + 0xdc], 0x3
 db 0F3h,00Fh,010h,087h,0F8h,000h,000h,000h ; movss	xmm0, dword ptr [edi + 0xf8]
 db 0F3h,00Fh,011h,044h,024h,024h ; movss	dword ptr [esp + 0x24], xmm0
 db 0F3h,00Fh,010h,087h,0FCh,000h,000h,000h ; movss	xmm0, dword ptr [edi + 0xfc]
 db 0F3h,00Fh,011h,044h,024h,02Ch ; movss	dword ptr [esp + 0x2c], xmm0
 db 08Dh,054h,00Eh,008h ; lea	edx, [esi + ecx + 0x8]
 db 00Fh,042h,094h,024h,0A0h,000h,000h,000h ; cmovb	edx, dword ptr [esp + 0xa0]
 db 085h,0C0h ; test	eax, eax
 db 00Fh,084h,0CAh,006h,000h,000h ; je	0x65cc <vxgl_fuse_kernel+0x65cc>
 db 0F3h,00Fh,010h,004h,00Eh ; movss	xmm0, dword ptr [esi + ecx]
 db 0F3h,00Fh,010h,04Ch,00Eh,004h ; movss	xmm1, dword ptr [esi + ecx + 0x4]
 db 0F3h,00Fh,010h,01Ah ; movss	xmm3, dword ptr [edx]
 db 08Bh,097h,0D0h,000h,000h,000h ; mov	edx, dword ptr [edi + 0xd0]
 db 08Bh,08Fh,0CCh,000h,000h,000h ; mov	ecx, dword ptr [edi + 0xcc]
 db 08Bh,0BCh,024h,02Ch,001h,000h,000h ; mov	edi, dword ptr [esp + 0x12c]
 db 0F3h,00Fh,011h,044h,024h,034h ; movss	dword ptr [esp + 0x34], xmm0
 db 0F3h,00Fh,011h,04Ch,024h,04Ch ; movss	dword ptr [esp + 0x4c], xmm1
 db 0F3h,00Fh,059h,0C0h ; mulss	xmm0, xmm0
 db 0F3h,00Fh,059h,0C9h ; mulss	xmm1, xmm1
 db 0F3h,00Fh,011h,05Ch,024h,06Ch ; movss	dword ptr [esp + 0x6c], xmm3
 db 0F3h,00Fh,059h,0DBh ; mulss	xmm3, xmm3
 db 00Fh,0AFh,0D3h ; imul	edx, ebx
 db 089h,08Ch,024h,0D4h,000h,000h,000h ; mov	dword ptr [esp + 0xd4], ecx
 db 0F3h,00Fh,058h,0C8h ; addss	xmm1, xmm0
 db 0F3h,00Fh,058h,0D9h ; addss	xmm3, xmm1
 db 00Fh,057h,0C0h ; xorps	xmm0, xmm0
 db 0F3h,00Fh,051h,0C3h ; sqrtss	xmm0, xmm3
 db 0F3h,00Fh,011h,09Ch,024h,060h,001h,000h,000h ; movss	dword ptr [esp + 0x160], xmm3
 db 00Fh,029h,084h,024h,080h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x180], xmm0
 db 0EBh,054h ; jmp	0x5fc2 <vxgl_fuse_kernel+0x5fc2>
 db 0F3h,00Fh,010h,047h,04Ch ; movss	xmm0, dword ptr [edi + 0x4c]
 db 0F3h,00Fh,010h,04Fh,050h ; movss	xmm1, dword ptr [edi + 0x50]
 db 0F3h,00Fh,010h,054h,024h,014h ; movss	xmm2, dword ptr [esp + 0x14]
 db 0F3h,00Fh,059h,0C3h ; mulss	xmm0, xmm3
 db 0F3h,00Fh,059h,0CBh ; mulss	xmm1, xmm3
 db 0F3h,00Fh,059h,05Fh,054h ; mulss	xmm3, dword ptr [edi + 0x54]
 db 0F3h,00Fh,058h,0D0h ; addss	xmm2, xmm0
 db 0F3h,00Fh,010h,044h,024h,024h ; movss	xmm0, dword ptr [esp + 0x24]
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,011h,054h,024h,014h ; movss	dword ptr [esp + 0x14], xmm2
 db 0F3h,00Fh,011h,044h,024h,024h ; movss	dword ptr [esp + 0x24], xmm0
 db 0F3h,00Fh,010h,044h,024h,02Ch ; movss	xmm0, dword ptr [esp + 0x2c]
 db 0F3h,00Fh,058h,0C3h ; addss	xmm0, xmm3
 db 0F3h,00Fh,011h,044h,024h,02Ch ; movss	dword ptr [esp + 0x2c], xmm0
 db 081h,0C7h,098h,000h,000h,000h ; add	edi, 0x98
 db 048h ; dec	eax
 db 00Fh,084h,00Ah,006h,000h,000h ; je	0x65cc <vxgl_fuse_kernel+0x65cc>
 db 08Bh,00Fh ; mov	ecx, dword ptr [edi]
 db 085h,0C9h ; test	ecx, ecx
 db 00Fh,084h,09Eh,000h,000h,000h ; je	0x606a <vxgl_fuse_kernel+0x606a>
 db 0F3h,00Fh,010h,07Fh,020h ; movss	xmm7, dword ptr [edi + 0x20]
 db 0F3h,00Fh,010h,06Fh,024h ; movss	xmm5, dword ptr [edi + 0x24]
 db 0F3h,00Fh,010h,047h,028h ; movss	xmm0, dword ptr [edi + 0x28]
 db 08Bh,075h,008h ; mov	esi, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,05Ch,07Ch,024h,034h ; subss	xmm7, dword ptr [esp + 0x34]
 db 0F3h,00Fh,05Ch,06Ch,024h,04Ch ; subss	xmm5, dword ptr [esp + 0x4c]
 db 0F3h,00Fh,05Ch,044h,024h,06Ch ; subss	xmm0, dword ptr [esp + 0x6c]
 db 08Bh,09Eh,0E8h,000h,000h,000h ; mov	ebx, dword ptr [esi + 0xe8]
 db 085h,0DBh ; test	ebx, ebx
 db 00Fh,028h,0CFh ; movaps	xmm1, xmm7
 db 00Fh,028h,0DDh ; movaps	xmm3, xmm5
 db 0F3h,00Fh,059h,0CFh ; mulss	xmm1, xmm7
 db 0F3h,00Fh,059h,0DDh ; mulss	xmm3, xmm5
 db 0F3h,00Fh,058h,0D9h ; addss	xmm3, xmm1
 db 00Fh,028h,0C8h ; movaps	xmm1, xmm0
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 0F3h,00Fh,058h,0CBh ; addss	xmm1, xmm3
 db 074h,06Ch ; je	0x6083 <vxgl_fuse_kernel+0x6083>
 db 00Fh,02Eh,08Eh,01Ch,006h,000h,000h ; ucomiss	xmm1, dword ptr [esi + 0x61c]
 db 00Fh,086h,082h,000h,000h,000h ; jbe	0x60a6 <vxgl_fuse_kernel+0x60a6>
 db 00Fh,02Eh,08Eh,020h,006h,000h,000h ; ucomiss	xmm1, dword ptr [esi + 0x620]
 db 00Fh,086h,081h,000h,000h,000h ; jbe	0x60b2 <vxgl_fuse_kernel+0x60b2>
 db 0F3h,00Fh,010h,09Eh,024h,006h,000h,000h ; movss	xmm3, dword ptr [esi + 0x624]
 db 00Fh,02Eh,0D9h ; ucomiss	xmm3, xmm1
 db 076h,074h ; jbe	0x60b2 <vxgl_fuse_kernel+0x60b2>
 db 00Fh,028h,0E1h ; movaps	xmm4, xmm1
 db 0F3h,00Fh,010h,09Eh,00Ch,006h,000h,000h ; movss	xmm3, dword ptr [esi + 0x60c]
 db 0F3h,00Fh,052h,0E1h ; rsqrtss	xmm4, xmm1
 db 00Fh,028h,0F4h ; movaps	xmm6, xmm4
 db 0F3h,00Fh,059h,0F4h ; mulss	xmm6, xmm4
 db 0F3h,00Fh,059h,0F1h ; mulss	xmm6, xmm1
 db 0F3h,00Fh,05Ch,0DEh ; subss	xmm3, xmm6
 db 0F3h,00Fh,059h,0DCh ; mulss	xmm3, xmm4
 db 0F3h,00Fh,059h,09Eh,008h,006h,000h,000h ; mulss	xmm3, dword ptr [esi + 0x608]
 db 0EBh,05Bh ; jmp	0x60c5 <vxgl_fuse_kernel+0x60c5>
 db 0F3h,00Fh,010h,07Fh,008h ; movss	xmm7, dword ptr [edi + 0x8]
 db 0F3h,00Fh,010h,06Fh,00Ch ; movss	xmm5, dword ptr [edi + 0xc]
 db 0F3h,00Fh,010h,047h,010h ; movss	xmm0, dword ptr [edi + 0x10]
 db 0F3h,00Fh,010h,05Fh,03Ch ; movss	xmm3, dword ptr [edi + 0x3c]
 db 0E9h,0BCh,001h,000h,000h ; jmp	0x623f <vxgl_fuse_kernel+0x623f>
 db 0F3h,00Fh,051h,0C9h ; sqrtss	xmm1, xmm1
 db 00Fh,057h,0DBh ; xorps	xmm3, xmm3
 db 0F3h,00Fh,05Ah,0D9h ; cvtss2sd	xmm3, xmm1
 db 066h,00Fh,02Eh,09Eh,050h,006h,000h,000h ; ucomisd	xmm3, qword ptr [esi + 0x650]
 db 076h,03Dh ; jbe	0x60d5 <vxgl_fuse_kernel+0x60d5>
 db 08Bh,074h,024h,01Ch ; mov	esi, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,01Eh ; movss	xmm3, dword ptr [esi]
 db 0F3h,00Fh,05Eh,0D9h ; divss	xmm3, xmm1
 db 0EBh,023h ; jmp	0x60c9 <vxgl_fuse_kernel+0x60c9>
 db 0F3h,00Fh,011h,07Ch,024h,018h ; movss	dword ptr [esp + 0x18], xmm7
 db 0F3h,00Fh,051h,0C9h ; sqrtss	xmm1, xmm1
 db 0EBh,029h ; jmp	0x60db <vxgl_fuse_kernel+0x60db>
 db 00Fh,057h,0E4h ; xorps	xmm4, xmm4
 db 0F3h,00Fh,051h,0E1h ; sqrtss	xmm4, xmm1
 db 08Bh,074h,024h,01Ch ; mov	esi, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,01Eh ; movss	xmm3, dword ptr [esi]
 db 0F3h,00Fh,05Eh,0DCh ; divss	xmm3, xmm4
 db 0F3h,00Fh,059h,0CBh ; mulss	xmm1, xmm3
 db 0F3h,00Fh,059h,0FBh ; mulss	xmm7, xmm3
 db 0F3h,00Fh,059h,0EBh ; mulss	xmm5, xmm3
 db 0F3h,00Fh,059h,0C3h ; mulss	xmm0, xmm3
 db 0F3h,00Fh,011h,07Ch,024h,018h ; movss	dword ptr [esp + 0x18], xmm7
 db 08Bh,0B4h,024h,0A0h,000h,000h,000h ; mov	esi, dword ptr [esp + 0xa0]
 db 0F3h,00Fh,010h,05Fh,044h ; movss	xmm3, dword ptr [edi + 0x44]
 db 0F3h,00Fh,010h,067h,040h ; movss	xmm4, dword ptr [edi + 0x40]
 db 0F3h,00Fh,010h,077h,048h ; movss	xmm6, dword ptr [edi + 0x48]
 db 0F3h,00Fh,010h,03Eh ; movss	xmm7, dword ptr [esi]
 db 00Fh,02Eh,0DFh ; ucomiss	xmm3, xmm7
 db 075h,033h ; jne	0x612d <vxgl_fuse_kernel+0x612d>
 db 07Ah,031h ; jp	0x612d <vxgl_fuse_kernel+0x612d>
 db 00Fh,02Eh,0F7h ; ucomiss	xmm6, xmm7
 db 075h,02Ch ; jne	0x612d <vxgl_fuse_kernel+0x612d>
 db 07Ah,02Ah ; jp	0x612d <vxgl_fuse_kernel+0x612d>
 db 08Bh,074h,024h,01Ch ; mov	esi, dword ptr [esp + 0x1c]
 db 00Fh,028h,0CCh ; movaps	xmm1, xmm4
 db 0F3h,00Fh,010h,015h ; movss	xmm2, dword ptr [0x0]
 dd offset vxk_k+0 ; (the constant at .rodata.cst4+0)
 db 0F3h,00Fh,010h,01Eh ; movss	xmm3, dword ptr [esi]
 db 0F3h,00Fh,0C2h,0CBh,000h ; cmpeqss	xmm1, xmm3
 db 00Fh,028h,0F1h ; movaps	xmm6, xmm1
 db 00Fh,055h,0CCh ; andnps	xmm1, xmm4
 db 00Fh,054h,0F2h ; andps	xmm6, xmm2
 db 00Fh,056h,0CEh ; orps	xmm1, xmm6
 db 0F3h,00Fh,05Eh,0D9h ; divss	xmm3, xmm1
 db 0EBh,068h ; jmp	0x6195 <vxgl_fuse_kernel+0x6195>
 db 0F3h,00Fh,059h,0F1h ; mulss	xmm6, xmm1
 db 085h,0DBh ; test	ebx, ebx
 db 0F3h,00Fh,058h,0DEh ; addss	xmm3, xmm6
 db 0F3h,00Fh,059h,0D9h ; mulss	xmm3, xmm1
 db 0F3h,00Fh,058h,0E3h ; addss	xmm4, xmm3
 db 074h,048h ; je	0x6189 <vxgl_fuse_kernel+0x6189>
 db 08Bh,075h,008h ; mov	esi, dword ptr [ebp + 0x8]
 db 00Fh,02Eh,0A6h,020h,006h,000h,000h ; ucomiss	xmm4, dword ptr [esi + 0x620]
 db 076h,00Dh ; jbe	0x615a <vxgl_fuse_kernel+0x615a>
 db 0F3h,00Fh,010h,08Eh,024h,006h,000h,000h ; movss	xmm1, dword ptr [esi + 0x624]
 db 00Fh,02Eh,0CCh ; ucomiss	xmm1, xmm4
 db 077h,016h ; ja	0x6170 <vxgl_fuse_kernel+0x6170>
 db 0F3h,00Fh,010h,08Eh,028h,006h,000h,000h ; movss	xmm1, dword ptr [esi + 0x628]
 db 00Fh,02Eh,0CCh ; ucomiss	xmm1, xmm4
 db 076h,022h ; jbe	0x6189 <vxgl_fuse_kernel+0x6189>
 db 00Fh,02Eh,0A6h,02Ch,006h,000h,000h ; ucomiss	xmm4, dword ptr [esi + 0x62c]
 db 076h,019h ; jbe	0x6189 <vxgl_fuse_kernel+0x6189>
 db 00Fh,028h,0DCh ; movaps	xmm3, xmm4
 db 0F3h,00Fh,053h,0DCh ; rcpss	xmm3, xmm4
 db 0F3h,00Fh,059h,0E3h ; mulss	xmm4, xmm3
 db 0F3h,00Fh,059h,0E3h ; mulss	xmm4, xmm3
 db 0F3h,00Fh,058h,0DBh ; addss	xmm3, xmm3
 db 0F3h,00Fh,05Ch,0DCh ; subss	xmm3, xmm4
 db 0EBh,00Ch ; jmp	0x6195 <vxgl_fuse_kernel+0x6195>
 db 08Bh,074h,024h,01Ch ; mov	esi, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,01Eh ; movss	xmm3, dword ptr [esi]
 db 0F3h,00Fh,05Eh,0DCh ; divss	xmm3, xmm4
 db 0F3h,00Fh,010h,07Ch,024h,018h ; movss	xmm7, dword ptr [esp + 0x18]
 db 083h,07Fh,004h,000h ; cmp	dword ptr [edi + 0x4], 0x0
 db 00Fh,084h,09Ah,000h,000h,000h ; je	0x623f <vxgl_fuse_kernel+0x623f>
 db 0F3h,00Fh,010h,04Fh,02Ch ; movss	xmm1, dword ptr [edi + 0x2c]
 db 0F3h,00Fh,010h,067h,030h ; movss	xmm4, dword ptr [edi + 0x30]
 db 0F3h,00Fh,010h,077h,034h ; movss	xmm6, dword ptr [edi + 0x34]
 db 08Bh,075h,008h ; mov	esi, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,059h,0CFh ; mulss	xmm1, xmm7
 db 0F3h,00Fh,059h,0E5h ; mulss	xmm4, xmm5
 db 0F3h,00Fh,059h,0F0h ; mulss	xmm6, xmm0
 db 0F3h,00Fh,058h,0E1h ; addss	xmm4, xmm1
 db 0F3h,00Fh,010h,08Eh,038h,006h,000h,000h ; movss	xmm1, dword ptr [esi + 0x638]
 db 0F3h,00Fh,058h,0F4h ; addss	xmm6, xmm4
 db 00Fh,057h,0CEh ; xorps	xmm1, xmm6
 db 00Fh,02Eh,04Fh,038h ; ucomiss	xmm1, dword ptr [edi + 0x38]
 db 00Fh,082h,0D5h,0FDh,0FFh,0FFh ; jb	0x5fb5 <vxgl_fuse_kernel+0x5fb5>
 db 0F3h,00Fh,059h,08Eh,014h,006h,000h,000h ; mulss	xmm1, dword ptr [esi + 0x614]
 db 0BEh,0FFh,001h,000h,000h ; mov	esi, 0x1ff
 db 0F3h,00Fh,05Ah,0C9h ; cvtss2sd	xmm1, xmm1
 db 0F2h,00Fh,02Ch,0D9h ; cvttsd2si	ebx, xmm1
 db 081h,0FBh,0FFh,001h,000h,000h ; cmp	ebx, 0x1ff
 db 00Fh,04Dh,0DEh ; cmovge	ebx, esi
 db 0BEh,000h,000h,000h,000h ; mov	esi, 0x0
 db 085h,0DBh ; test	ebx, ebx
 db 00Fh,04Eh,0DEh ; cmovle	ebx, esi
 db 08Bh,0B7h,094h,000h,000h,000h ; mov	esi, dword ptr [edi + 0x94]
 db 00Fh,057h,0E4h ; xorps	xmm4, xmm4
 db 0F2h,00Fh,02Ah,0E3h ; cvtsi2sd	xmm4, ebx
 db 0F3h,00Fh,010h,074h,0DEh,004h ; movss	xmm6, dword ptr [esi + 8*ebx + 0x4]
 db 0F3h,00Fh,05Ah,0F6h ; cvtss2sd	xmm6, xmm6
 db 0F2h,00Fh,05Ch,0CCh ; subsd	xmm1, xmm4
 db 0F3h,00Fh,010h,024h,0DEh ; movss	xmm4, dword ptr [esi + 8*ebx]
 db 0F3h,00Fh,05Ah,0E4h ; cvtss2sd	xmm4, xmm4
 db 0F2h,00Fh,059h,0F1h ; mulsd	xmm6, xmm1
 db 0F2h,00Fh,058h,0F4h ; addsd	xmm6, xmm4
 db 00Fh,057h,0C9h ; xorps	xmm1, xmm1
 db 0F2h,00Fh,05Ah,0CEh ; cvtsd2ss	xmm1, xmm6
 db 0F3h,00Fh,059h,0D9h ; mulss	xmm3, xmm1
 db 066h,00Fh,07Eh,0DEh ; movd	esi, xmm3
 db 08Bh,05Dh,008h ; mov	ebx, dword ptr [ebp + 0x8]
 db 039h,0B3h,018h,006h,000h,000h ; cmp	dword ptr [ebx + 0x618], esi
 db 00Fh,08Fh,063h,0FDh,0FFh,0FFh ; jg	0x5fb5 <vxgl_fuse_kernel+0x5fb5>
 db 08Bh,0B4h,024h,0D4h,000h,000h,000h ; mov	esi, dword ptr [esp + 0xd4]
 db 0F3h,00Fh,011h,07Ch,024h,018h ; movss	dword ptr [esp + 0x18], xmm7
 db 0F3h,00Fh,010h,00Ch,016h ; movss	xmm1, dword ptr [esi + edx]
 db 0F3h,00Fh,010h,064h,016h,004h ; movss	xmm4, dword ptr [esi + edx + 0x4]
 db 0F3h,00Fh,010h,074h,016h,008h ; movss	xmm6, dword ptr [esi + edx + 0x8]
 db 0F3h,00Fh,011h,08Ch,024h,0D8h,000h,000h,000h ; movss	dword ptr [esp + 0xd8], xmm1
 db 0F3h,00Fh,011h,0A4h,024h,0D0h,000h,000h,000h ; movss	dword ptr [esp + 0xd0], xmm4
 db 0F3h,00Fh,059h,0CFh ; mulss	xmm1, xmm7
 db 0F3h,00Fh,059h,0E5h ; mulss	xmm4, xmm5
 db 00Fh,028h,0FEh ; movaps	xmm7, xmm6
 db 0F3h,00Fh,059h,0F8h ; mulss	xmm7, xmm0
 db 0F3h,00Fh,058h,0E1h ; addss	xmm4, xmm1
 db 0F3h,00Fh,058h,0FCh ; addss	xmm7, xmm4
 db 066h,00Fh,07Eh,0FEh ; movd	esi, xmm7
 db 081h,0FEh,001h,000h,000h,080h ; cmp	esi, 0x80000001
 db 00Fh,083h,0C5h,0FCh,0FFh,0FFh ; jae	0x5f6e <vxgl_fuse_kernel+0x5f6e>
 db 0F3h,00Fh,010h,067h,058h ; movss	xmm4, dword ptr [edi + 0x58]
 db 0F3h,00Fh,010h,04Fh,05Ch ; movss	xmm1, dword ptr [edi + 0x5c]
 db 08Bh,075h,008h ; mov	esi, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,059h,0E7h ; mulss	xmm4, xmm7
 db 0F3h,00Fh,059h,0CFh ; mulss	xmm1, xmm7
 db 0F3h,00Fh,059h,07Fh,060h ; mulss	xmm7, dword ptr [edi + 0x60]
 db 083h,0BEh,0ECh,000h,000h,000h,000h ; cmp	dword ptr [esi + 0xec], 0x0
 db 0F3h,00Fh,058h,067h,04Ch ; addss	xmm4, dword ptr [edi + 0x4c]
 db 0F3h,00Fh,058h,04Fh,050h ; addss	xmm1, dword ptr [edi + 0x50]
 db 0F3h,00Fh,058h,07Fh,054h ; addss	xmm7, dword ptr [edi + 0x54]
 db 00Fh,085h,08Dh,002h,000h,000h ; jne	0x656c <vxgl_fuse_kernel+0x656c>
 db 083h,0BEh,0E4h,000h,000h,000h,000h ; cmp	dword ptr [esi + 0xe4], 0x0
 db 0F3h,00Fh,011h,08Ch,024h,090h,000h,000h,000h ; movss	dword ptr [esp + 0x90], xmm1
 db 00Fh,084h,0FDh,000h,000h,000h ; je	0x63f2 <vxgl_fuse_kernel+0x63f2>
 db 08Bh,08Ch,024h,0A0h,000h,000h,000h ; mov	ecx, dword ptr [esp + 0xa0]
 db 0F3h,00Fh,011h,064h,024h,068h ; movss	dword ptr [esp + 0x68], xmm4
 db 0F3h,00Fh,010h,0A4h,024h,060h,001h,000h,000h ; movss	xmm4, dword ptr [esp + 0x160]
 db 0F3h,00Fh,010h,015h ; movss	xmm2, dword ptr [0x0]
 dd offset vxk_k+0 ; (the constant at .rodata.cst4+0)
 db 0F3h,00Fh,010h,009h ; movss	xmm1, dword ptr [ecx]
 db 08Bh,04Ch,024h,01Ch ; mov	ecx, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,0C2h,0E1h,004h ; cmpneqss	xmm4, xmm1
 db 0F3h,00Fh,011h,08Ch,024h,040h,001h,000h,000h ; movss	dword ptr [esp + 0x140], xmm1
 db 00Fh,028h,0CCh ; movaps	xmm1, xmm4
 db 00Fh,055h,0E2h ; andnps	xmm4, xmm2
 db 0F3h,00Fh,010h,011h ; movss	xmm2, dword ptr [ecx]
 db 00Fh,054h,08Ch,024h,080h,001h,000h,000h ; andps	xmm1, xmmword ptr [esp + 0x180]
 db 0F3h,00Fh,011h,094h,024h,08Ch,000h,000h,000h ; movss	dword ptr [esp + 0x8c], xmm2
 db 00Fh,056h,0E1h ; orps	xmm4, xmm1
 db 00Fh,028h,0CAh ; movaps	xmm1, xmm2
 db 0F3h,00Fh,010h,054h,024h,04Ch ; movss	xmm2, dword ptr [esp + 0x4c]
 db 0F3h,00Fh,05Eh,0CCh ; divss	xmm1, xmm4
 db 0F3h,00Fh,010h,064h,024h,034h ; movss	xmm4, dword ptr [esp + 0x34]
 db 0F3h,00Fh,059h,0D1h ; mulss	xmm2, xmm1
 db 0F3h,00Fh,059h,0E1h ; mulss	xmm4, xmm1
 db 0F3h,00Fh,059h,04Ch,024h,06Ch ; mulss	xmm1, dword ptr [esp + 0x6c]
 db 0F3h,00Fh,011h,094h,024h,070h,001h,000h,000h ; movss	dword ptr [esp + 0x170], xmm2
 db 0F3h,00Fh,010h,054h,024h,018h ; movss	xmm2, dword ptr [esp + 0x18]
 db 0F3h,00Fh,05Ch,0C1h ; subss	xmm0, xmm1
 db 0F3h,00Fh,05Ch,0D4h ; subss	xmm2, xmm4
 db 0F3h,00Fh,05Ch,0ACh,024h,070h,001h,000h,000h ; subss	xmm5, dword ptr [esp + 0x170]
 db 00Fh,028h,0CAh ; movaps	xmm1, xmm2
 db 00Fh,028h,0E5h ; movaps	xmm4, xmm5
 db 0F3h,00Fh,011h,054h,024h,018h ; movss	dword ptr [esp + 0x18], xmm2
 db 0F3h,00Fh,059h,0CAh ; mulss	xmm1, xmm2
 db 0F3h,00Fh,059h,0E5h ; mulss	xmm4, xmm5
 db 00Fh,028h,0D0h ; movaps	xmm2, xmm0
 db 0F3h,00Fh,059h,0D0h ; mulss	xmm2, xmm0
 db 0F3h,00Fh,058h,0E1h ; addss	xmm4, xmm1
 db 0F3h,00Fh,058h,0D4h ; addss	xmm2, xmm4
 db 0F3h,00Fh,010h,064h,024h,068h ; movss	xmm4, dword ptr [esp + 0x68]
 db 00Fh,057h,0C9h ; xorps	xmm1, xmm1
 db 0F3h,00Fh,051h,0CAh ; sqrtss	xmm1, xmm2
 db 0F3h,00Fh,0C2h,094h,024h,040h,001h,000h,000h,004h ; cmpneqss	xmm2, dword ptr [esp + 0x140]
 db 00Fh,054h,0CAh ; andps	xmm1, xmm2
 db 00Fh,029h,08Ch,024h,040h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x140], xmm1
 db 0F3h,00Fh,010h,00Dh ; movss	xmm1, dword ptr [0x0]
 dd offset vxk_k+0 ; (the constant at .rodata.cst4+0)
 db 00Fh,055h,0D1h ; andnps	xmm2, xmm1
 db 0F3h,00Fh,010h,08Ch,024h,08Ch,000h,000h,000h ; movss	xmm1, dword ptr [esp + 0x8c]
 db 00Fh,056h,094h,024h,040h,001h,000h,000h ; orps	xmm2, xmmword ptr [esp + 0x140]
 db 0F3h,00Fh,05Eh,0CAh ; divss	xmm1, xmm2
 db 0E9h,08Eh,000h,000h,000h ; jmp	0x6480 <vxgl_fuse_kernel+0x6480>
 db 085h,0C9h ; test	ecx, ecx
 db 00Fh,084h,0ADh,001h,000h,000h ; je	0x65a7 <vxgl_fuse_kernel+0x65a7>
 db 08Bh,04Dh,008h ; mov	ecx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,010h,04Ch,024h,018h ; movss	xmm1, dword ptr [esp + 0x18]
 db 0F3h,00Fh,011h,064h,024h,068h ; movss	dword ptr [esp + 0x68], xmm4
 db 0F3h,00Fh,058h,0A9h,008h,001h,000h,000h ; addss	xmm5, dword ptr [ecx + 0x108]
 db 0F3h,00Fh,058h,089h,004h,001h,000h,000h ; addss	xmm1, dword ptr [ecx + 0x104]
 db 0F3h,00Fh,058h,081h,00Ch,001h,000h,000h ; addss	xmm0, dword ptr [ecx + 0x10c]
 db 00Fh,028h,0D5h ; movaps	xmm2, xmm5
 db 0F3h,00Fh,011h,04Ch,024h,018h ; movss	dword ptr [esp + 0x18], xmm1
 db 0F3h,00Fh,059h,0C9h ; mulss	xmm1, xmm1
 db 00Fh,028h,0E0h ; movaps	xmm4, xmm0
 db 0F3h,00Fh,059h,0D5h ; mulss	xmm2, xmm5
 db 0F3h,00Fh,059h,0E0h ; mulss	xmm4, xmm0
 db 0F3h,00Fh,058h,0D1h ; addss	xmm2, xmm1
 db 0F3h,00Fh,058h,0E2h ; addss	xmm4, xmm2
 db 0F3h,00Fh,010h,015h ; movss	xmm2, dword ptr [0x0]
 dd offset vxk_k+0 ; (the constant at .rodata.cst4+0)
 db 00Fh,057h,0C9h ; xorps	xmm1, xmm1
 db 0F3h,00Fh,051h,0CCh ; sqrtss	xmm1, xmm4
 db 0F3h,00Fh,0C2h,0A1h,034h,006h,000h,000h,004h ; cmpneqss	xmm4, dword ptr [ecx + 0x634]
 db 00Fh,054h,0CCh ; andps	xmm1, xmm4
 db 00Fh,055h,0E2h ; andnps	xmm4, xmm2
 db 0F3h,00Fh,010h,091h,0FCh,005h,000h,000h ; movss	xmm2, dword ptr [ecx + 0x5fc]
 db 00Fh,056h,0E1h ; orps	xmm4, xmm1
 db 00Fh,028h,0CAh ; movaps	xmm1, xmm2
 db 0F3h,00Fh,011h,094h,024h,08Ch,000h,000h,000h ; movss	dword ptr [esp + 0x8c], xmm2
 db 0F3h,00Fh,05Eh,0CCh ; divss	xmm1, xmm4
 db 0F3h,00Fh,010h,064h,024h,068h ; movss	xmm4, dword ptr [esp + 0x68]
 db 0F3h,00Fh,010h,054h,024h,018h ; movss	xmm2, dword ptr [esp + 0x18]
 db 0F3h,00Fh,059h,0E9h ; mulss	xmm5, xmm1
 db 0F3h,00Fh,059h,0D1h ; mulss	xmm2, xmm1
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 00Fh,028h,0C2h ; movaps	xmm0, xmm2
 db 0F3h,00Fh,010h,094h,024h,0D8h,000h,000h,000h ; movss	xmm2, dword ptr [esp + 0xd8]
 db 0F3h,00Fh,059h,0F1h ; mulss	xmm6, xmm1
 db 0F3h,00Fh,059h,0D0h ; mulss	xmm2, xmm0
 db 0F3h,00Fh,010h,084h,024h,0D0h,000h,000h,000h ; movss	xmm0, dword ptr [esp + 0xd0]
 db 0F3h,00Fh,059h,0C5h ; mulss	xmm0, xmm5
 db 0F3h,00Fh,058h,0C2h ; addss	xmm0, xmm2
 db 0F3h,00Fh,010h,094h,024h,08Ch,000h,000h,000h ; movss	xmm2, dword ptr [esp + 0x8c]
 db 0F3h,00Fh,058h,0F0h ; addss	xmm6, xmm0
 db 0F3h,00Fh,059h,0F2h ; mulss	xmm6, xmm2
 db 066h,00Fh,07Eh,0F1h ; movd	ecx, xmm6
 db 085h,0C9h ; test	ecx, ecx
 db 07Eh,02Bh ; jle	0x64fb <vxgl_fuse_kernel+0x64fb>
 db 08Bh,04Dh,008h ; mov	ecx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,010h,081h,010h,006h,000h,000h ; movss	xmm0, dword ptr [ecx + 0x610]
 db 0F3h,00Fh,059h,0C6h ; mulss	xmm0, xmm6
 db 0F3h,00Fh,02Ch,0C8h ; cvttss2si	ecx, xmm0
 db 081h,0F9h,0FFh,000h,000h,000h ; cmp	ecx, 0xff
 db 075h,01Bh ; jne	0x6506 <vxgl_fuse_kernel+0x6506>
 db 00Fh,02Eh,0D6h ; ucomiss	xmm2, xmm6
 db 00Fh,085h,047h,009h,000h,000h ; jne	0x6e3b <vxgl_fuse_kernel+0x6e3b>
 db 07Bh,047h ; jnp	0x653d <vxgl_fuse_kernel+0x653d>
 db 0E9h,040h,009h,000h,000h ; jmp	0x6e3b <vxgl_fuse_kernel+0x6e3b>
 db 0F3h,00Fh,010h,08Ch,024h,090h,000h,000h,000h ; movss	xmm1, dword ptr [esp + 0x90]
 db 0EBh,066h ; jmp	0x656c <vxgl_fuse_kernel+0x656c>
 db 00Fh,083h,02Fh,009h,000h,000h ; jae	0x6e3b <vxgl_fuse_kernel+0x6e3b>
 db 00Fh,057h,0C9h ; xorps	xmm1, xmm1
 db 0F3h,00Fh,02Ah,0C9h ; cvtsi2ss	xmm1, ecx
 db 08Bh,0B6h,038h,001h,000h,000h ; mov	esi, dword ptr [esi + 0x138]
 db 00Fh,028h,0ECh ; movaps	xmm5, xmm4
 db 0F3h,00Fh,010h,014h,08Eh ; movss	xmm2, dword ptr [esi + 4*ecx]
 db 0F3h,00Fh,010h,064h,08Eh,004h ; movss	xmm4, dword ptr [esi + 4*ecx + 0x4]
 db 0F3h,00Fh,05Ch,0E2h ; subss	xmm4, xmm2
 db 0F3h,00Fh,05Ch,0C1h ; subss	xmm0, xmm1
 db 0F3h,00Fh,059h,0E0h ; mulss	xmm4, xmm0
 db 0F3h,00Fh,058h,0E2h ; addss	xmm4, xmm2
 db 00Fh,028h,0D4h ; movaps	xmm2, xmm4
 db 00Fh,028h,0E5h ; movaps	xmm4, xmm5
 db 0F3h,00Fh,010h,047h,064h ; movss	xmm0, dword ptr [edi + 0x64]
 db 0F3h,00Fh,010h,04Fh,068h ; movss	xmm1, dword ptr [edi + 0x68]
 db 0F3h,00Fh,059h,0C2h ; mulss	xmm0, xmm2
 db 0F3h,00Fh,059h,0CAh ; mulss	xmm1, xmm2
 db 0F3h,00Fh,059h,057h,06Ch ; mulss	xmm2, dword ptr [edi + 0x6c]
 db 0F3h,00Fh,058h,0E0h ; addss	xmm4, xmm0
 db 0F3h,00Fh,010h,084h,024h,090h,000h,000h,000h ; movss	xmm0, dword ptr [esp + 0x90]
 db 0F3h,00Fh,058h,0FAh ; addss	xmm7, xmm2
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 00Fh,028h,0C8h ; movaps	xmm1, xmm0
 db 0F3h,00Fh,059h,0E3h ; mulss	xmm4, xmm3
 db 0F3h,00Fh,010h,044h,024h,014h ; movss	xmm0, dword ptr [esp + 0x14]
 db 0F3h,00Fh,059h,0CBh ; mulss	xmm1, xmm3
 db 0F3h,00Fh,059h,0FBh ; mulss	xmm7, xmm3
 db 0F3h,00Fh,058h,0C4h ; addss	xmm0, xmm4
 db 0F3h,00Fh,011h,044h,024h,014h ; movss	dword ptr [esp + 0x14], xmm0
 db 0F3h,00Fh,010h,044h,024h,024h ; movss	xmm0, dword ptr [esp + 0x24]
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,011h,044h,024h,024h ; movss	dword ptr [esp + 0x24], xmm0
 db 0F3h,00Fh,010h,044h,024h,02Ch ; movss	xmm0, dword ptr [esp + 0x2c]
 db 0F3h,00Fh,058h,0C7h ; addss	xmm0, xmm7
 db 0E9h,008h,0FAh,0FFh,0FFh ; jmp	0x5faf <vxgl_fuse_kernel+0x5faf>
 db 08Bh,04Ch,024h,01Ch ; mov	ecx, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,06Fh,018h ; movss	xmm5, dword ptr [edi + 0x18]
 db 0F3h,00Fh,010h,04Fh,01Ch ; movss	xmm1, dword ptr [edi + 0x1c]
 db 0F3h,00Fh,010h,001h ; movss	xmm0, dword ptr [ecx]
 db 0F3h,00Fh,011h,084h,024h,08Ch,000h,000h,000h ; movss	dword ptr [esp + 0x8c], xmm0
 db 0F3h,00Fh,010h,047h,014h ; movss	xmm0, dword ptr [edi + 0x14]
 db 0E9h,0C9h,0FEh,0FFh,0FFh ; jmp	0x6495 <vxgl_fuse_kernel+0x6495>
 db 0F3h,00Fh,010h,064h,024h,038h ; movss	xmm4, dword ptr [esp + 0x38]
 db 066h,00Fh,06Eh,07Ch,024h,02Ch ; movd	xmm7, dword ptr [esp + 0x2c]
 db 066h,00Fh,06Eh,074h,024h,024h ; movd	xmm6, dword ptr [esp + 0x24]
 db 0F3h,00Fh,010h,05Ch,024h,030h ; movss	xmm3, dword ptr [esp + 0x30]
 db 066h,00Fh,06Eh,06Ch,024h,014h ; movd	xmm5, dword ptr [esp + 0x14]
 db 00Fh,028h,0CCh ; movaps	xmm1, xmm4
 db 00Fh,028h,0C4h ; movaps	xmm0, xmm4
 db 00Fh,028h,0D4h ; movaps	xmm2, xmm4
 db 066h,00Fh,07Eh,0FBh ; movd	ebx, xmm7
 db 066h,00Fh,07Eh,0F7h ; movd	edi, xmm6
 db 066h,00Fh,07Eh,0E9h ; movd	ecx, xmm5
 db 0F3h,00Fh,059h,0CFh ; mulss	xmm1, xmm7
 db 0F3h,00Fh,059h,0C6h ; mulss	xmm0, xmm6
 db 0F3h,00Fh,059h,0D5h ; mulss	xmm2, xmm5
 db 0F3h,00Fh,010h,0BCh,024h,094h,000h,000h,000h ; movss	xmm7, dword ptr [esp + 0x94]
 db 081h,0FBh,000h,000h,07Fh,03Fh ; cmp	ebx, 0x3f7f0000
 db 089h,04Ch,024h,014h ; mov	dword ptr [esp + 0x14], ecx
 db 0F3h,00Fh,058h,0CBh ; addss	xmm1, xmm3
 db 0F3h,00Fh,058h,0C3h ; addss	xmm0, xmm3
 db 0F3h,00Fh,058h,0D3h ; addss	xmm2, xmm3
 db 066h,00Fh,07Eh,0C8h ; movd	eax, xmm1
 db 00Fh,028h,0CCh ; movaps	xmm1, xmm4
 db 066h,00Fh,07Eh,0C6h ; movd	esi, xmm0
 db 0F3h,00Fh,011h,054h,024h,018h ; movss	dword ptr [esp + 0x18], xmm2
 db 0F3h,00Fh,059h,0CFh ; mulss	xmm1, xmm7
 db 00Fh,0B6h,0D0h ; movzx	edx, al
 db 0B8h,0FFh,000h,000h,000h ; mov	eax, 0xff
 db 00Fh,04Dh,0D0h ; cmovge	edx, eax
 db 085h,0DBh ; test	ebx, ebx
 db 0BBh,000h,000h,000h,000h ; mov	ebx, 0x0
 db 0B8h,000h,0FFh,000h,000h ; mov	eax, 0xff00
 db 0F3h,00Fh,058h,0CBh ; addss	xmm1, xmm3
 db 00Fh,048h,0D3h ; cmovs	edx, ebx
 db 0C1h,0E6h,008h ; shl	esi, 0x8
 db 081h,0FFh,000h,000h,07Fh,03Fh ; cmp	edi, 0x3f7f0000
 db 00Fh,0B7h,0F6h ; movzx	esi, si
 db 00Fh,04Dh,0F0h ; cmovge	esi, eax
 db 085h,0FFh ; test	edi, edi
 db 00Fh,0B6h,07Ch,024h,018h ; movzx	edi, byte ptr [esp + 0x18]
 db 00Fh,048h,0F3h ; cmovs	esi, ebx
 db 0C1h,0E7h,010h ; shl	edi, 0x10
 db 0BBh,000h,000h,0FFh,000h ; mov	ebx, 0xff0000
 db 081h,0F9h,000h,000h,07Fh,03Fh ; cmp	ecx, 0x3f7f0000
 db 066h,00Fh,07Eh,0F9h ; movd	ecx, xmm7
 db 066h,00Fh,07Eh,0C8h ; movd	eax, xmm1
 db 00Fh,04Dh,0FBh ; cmovge	edi, ebx
 db 083h,07Ch,024h,014h,000h ; cmp	dword ptr [esp + 0x14], 0x0
 db 0BBh,000h,000h,000h,000h ; mov	ebx, 0x0
 db 00Fh,048h,0FBh ; cmovs	edi, ebx
 db 0BBh,000h,000h,000h,0FFh ; mov	ebx, 0xff000000
 db 0C1h,0E0h,018h ; shl	eax, 0x18
 db 081h,0F9h,000h,000h,07Fh,03Fh ; cmp	ecx, 0x3f7f0000
 db 00Fh,04Dh,0C3h ; cmovge	eax, ebx
 db 085h,0C9h ; test	ecx, ecx
 db 0BBh,000h,000h,000h,000h ; mov	ebx, 0x0
 db 08Bh,04Ch,024h,010h ; mov	ecx, dword ptr [esp + 0x10]
 db 00Fh,048h,0C3h ; cmovs	eax, ebx
 db 00Fh,0AFh,04Ch,024h,058h ; imul	ecx, dword ptr [esp + 0x58]
 db 08Bh,05Ch,024h,054h ; mov	ebx, dword ptr [esp + 0x54]
 db 009h,0D0h ; or	eax, edx
 db 08Bh,054h,024h,00Ch ; mov	edx, dword ptr [esp + 0xc]
 db 009h,0F0h ; or	eax, esi
 db 009h,0F8h ; or	eax, edi
 db 080h,0BCh,024h,0CCh,000h,000h,000h,000h ; cmp	byte ptr [esp + 0xcc], 0x0
 db 0F3h,00Fh,010h,004h,00Bh ; movss	xmm0, dword ptr [ebx + ecx]
 db 0F3h,00Fh,059h,084h,024h,030h,001h,000h,000h ; mulss	xmm0, dword ptr [esp + 0x130]
 db 0F3h,00Fh,058h,084h,024h,010h,001h,000h,000h ; addss	xmm0, dword ptr [esp + 0x110]
 db 0F3h,00Fh,011h,002h ; movss	dword ptr [edx], xmm0
 db 00Fh,084h,0C2h,000h,000h,000h ; je	0x67b9 <vxgl_fuse_kernel+0x67b9>
 db 0F3h,00Fh,010h,044h,00Bh,004h ; movss	xmm0, dword ptr [ebx + ecx + 0x4]
 db 083h,07Ch,024h,060h,000h ; cmp	dword ptr [esp + 0x60], 0x0
 db 08Bh,074h,024h,020h ; mov	esi, dword ptr [esp + 0x20]
 db 08Bh,07Ch,024h,010h ; mov	edi, dword ptr [esp + 0x10]
 db 0F3h,00Fh,059h,084h,024h,0F0h,000h,000h,000h ; mulss	xmm0, dword ptr [esp + 0xf0]
 db 0F3h,00Fh,058h,084h,024h,0B0h,000h,000h,000h ; addss	xmm0, dword ptr [esp + 0xb0]
 db 0F3h,00Fh,011h,042h,004h ; movss	dword ptr [edx + 0x4], xmm0
 db 0F3h,00Fh,010h,044h,00Bh,008h ; movss	xmm0, dword ptr [ebx + ecx + 0x8]
 db 0F3h,00Fh,059h,084h,024h,0E0h,000h,000h,000h ; mulss	xmm0, dword ptr [esp + 0xe0]
 db 0F3h,00Fh,058h,044h,024h,070h ; addss	xmm0, dword ptr [esp + 0x70]
 db 0F3h,00Fh,011h,042h,008h ; movss	dword ptr [edx + 0x8], xmm0
 db 0F3h,00Fh,010h,044h,00Bh,00Ch ; movss	xmm0, dword ptr [ebx + ecx + 0xc]
 db 08Bh,05Ch,024h,028h ; mov	ebx, dword ptr [esp + 0x28]
 db 0F3h,00Fh,011h,042h,00Ch ; movss	dword ptr [edx + 0xc], xmm0
 db 089h,042h,010h ; mov	dword ptr [edx + 0x10], eax
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 00Fh,084h,08Ah,003h,000h,000h ; je	0x6ae0 <vxgl_fuse_kernel+0x6ae0>
 db 08Bh,082h,0A8h,000h,000h,000h ; mov	eax, dword ptr [edx + 0xa8]
 db 08Bh,08Ah,0A4h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xa4]
 db 00Fh,0AFh,0C7h ; imul	eax, edi
 db 083h,0BAh,0A0h,000h,000h,000h,000h ; cmp	dword ptr [edx + 0xa0], 0x0
 db 00Fh,084h,004h,002h,000h,000h ; je	0x6976 <vxgl_fuse_kernel+0x6976>
 db 0F3h,00Fh,010h,00Ch,001h ; movss	xmm1, dword ptr [ecx + eax]
 db 0F3h,00Fh,010h,044h,001h,004h ; movss	xmm0, dword ptr [ecx + eax + 0x4]
 db 0F3h,00Fh,059h,08Ah,0B0h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb0]
 db 0F3h,00Fh,059h,082h,0B4h,000h,000h,000h ; mulss	xmm0, dword ptr [edx + 0xb4]
 db 08Bh,092h,0ACh,000h,000h,000h ; mov	edx, dword ptr [edx + 0xac]
 db 083h,0FAh,003h ; cmp	edx, 0x3
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 00Fh,084h,002h,002h,000h,000h ; je	0x69a2 <vxgl_fuse_kernel+0x69a2>
 db 083h,0FAh,002h ; cmp	edx, 0x2
 db 00Fh,085h,018h,002h,000h,000h ; jne	0x69c1 <vxgl_fuse_kernel+0x69c1>
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,058h,082h,0BCh,000h,000h,000h ; addss	xmm0, dword ptr [edx + 0xbc]
 db 0E9h,02Fh,002h,000h,000h ; jmp	0x69e8 <vxgl_fuse_kernel+0x69e8>
 db 08Bh,0BCh,024h,0DCh,000h,000h,000h ; mov	edi, dword ptr [esp + 0xdc]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 08Bh,05Ch,024h,028h ; mov	ebx, dword ptr [esp + 0x28]
 db 083h,0FFh,004h ; cmp	edi, 0x4
 db 072h,047h ; jb	0x6813 <vxgl_fuse_kernel+0x6813>
 db 08Bh,074h,024h,054h ; mov	esi, dword ptr [esp + 0x54]
 db 08Bh,07Ch,024h,00Ch ; mov	edi, dword ptr [esp + 0xc]
 db 0F3h,00Fh,010h,044h,00Eh,004h ; movss	xmm0, dword ptr [esi + ecx + 0x4]
 db 0F3h,00Fh,059h,084h,024h,0F0h,000h,000h,000h ; mulss	xmm0, dword ptr [esp + 0xf0]
 db 0F3h,00Fh,058h,084h,024h,0B0h,000h,000h,000h ; addss	xmm0, dword ptr [esp + 0xb0]
 db 0F3h,00Fh,011h,047h,004h ; movss	dword ptr [edi + 0x4], xmm0
 db 0F3h,00Fh,010h,044h,00Eh,008h ; movss	xmm0, dword ptr [esi + ecx + 0x8]
 db 0F3h,00Fh,059h,084h,024h,0E0h,000h,000h,000h ; mulss	xmm0, dword ptr [esp + 0xe0]
 db 0F3h,00Fh,058h,044h,024h,070h ; addss	xmm0, dword ptr [esp + 0x70]
 db 0F3h,00Fh,011h,047h,008h ; movss	dword ptr [edi + 0x8], xmm0
 db 0F3h,00Fh,010h,044h,00Eh,00Ch ; movss	xmm0, dword ptr [esi + ecx + 0xc]
 db 0EBh,070h ; jmp	0x6883 <vxgl_fuse_kernel+0x6883>
 db 083h,0FFh,001h ; cmp	edi, 0x1
 db 076h,04Ah ; jbe	0x6862 <vxgl_fuse_kernel+0x6862>
 db 08Bh,074h,024h,054h ; mov	esi, dword ptr [esp + 0x54]
 db 083h,0FFh,003h ; cmp	edi, 0x3
 db 08Bh,07Ch,024h,00Ch ; mov	edi, dword ptr [esp + 0xc]
 db 0F3h,00Fh,010h,044h,00Eh,004h ; movss	xmm0, dword ptr [esi + ecx + 0x4]
 db 0F3h,00Fh,059h,084h,024h,0F0h,000h,000h,000h ; mulss	xmm0, dword ptr [esp + 0xf0]
 db 0F3h,00Fh,058h,084h,024h,0B0h,000h,000h,000h ; addss	xmm0, dword ptr [esp + 0xb0]
 db 0F3h,00Fh,011h,047h,004h ; movss	dword ptr [edi + 0x4], xmm0
 db 00Fh,028h,044h,024h,070h ; movaps	xmm0, xmmword ptr [esp + 0x70]
 db 075h,031h ; jne	0x6878 <vxgl_fuse_kernel+0x6878>
 db 08Bh,074h,024h,054h ; mov	esi, dword ptr [esp + 0x54]
 db 0F3h,00Fh,010h,044h,00Eh,008h ; movss	xmm0, dword ptr [esi + ecx + 0x8]
 db 0F3h,00Fh,059h,084h,024h,0E0h,000h,000h,000h ; mulss	xmm0, dword ptr [esp + 0xe0]
 db 0F3h,00Fh,058h,044h,024h,070h ; addss	xmm0, dword ptr [esp + 0x70]
 db 0EBh,016h ; jmp	0x6878 <vxgl_fuse_kernel+0x6878>
 db 00Fh,028h,084h,024h,0B0h,000h,000h,000h ; movaps	xmm0, xmmword ptr [esp + 0xb0]
 db 08Bh,07Ch,024h,00Ch ; mov	edi, dword ptr [esp + 0xc]
 db 0F3h,00Fh,011h,047h,004h ; movss	dword ptr [edi + 0x4], xmm0
 db 00Fh,028h,044h,024h,070h ; movaps	xmm0, xmmword ptr [esp + 0x70]
 db 0F3h,00Fh,011h,047h,008h ; movss	dword ptr [edi + 0x8], xmm0
 db 0F3h,00Fh,010h,044h,024h,048h ; movss	xmm0, dword ptr [esp + 0x48]
 db 083h,07Ch,024h,050h,000h ; cmp	dword ptr [esp + 0x50], 0x0
 db 0F3h,00Fh,011h,047h,00Ch ; movss	dword ptr [edi + 0xc], xmm0
 db 089h,047h,010h ; mov	dword ptr [edi + 0x10], eax
 db 074h,072h ; je	0x6904 <vxgl_fuse_kernel+0x6904>
 db 083h,07Ch,024h,060h,000h ; cmp	dword ptr [esp + 0x60], 0x0
 db 08Bh,07Ch,024h,010h ; mov	edi, dword ptr [esp + 0x10]
 db 00Fh,084h,0DCh,000h,000h,000h ; je	0x697d <vxgl_fuse_kernel+0x697d>
 db 08Bh,082h,0A8h,000h,000h,000h ; mov	eax, dword ptr [edx + 0xa8]
 db 08Bh,08Ah,0A4h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xa4]
 db 00Fh,0AFh,0C7h ; imul	eax, edi
 db 083h,0BAh,0A0h,000h,000h,000h,000h ; cmp	dword ptr [edx + 0xa0], 0x0
 db 00Fh,084h,0DBh,000h,000h,000h ; je	0x6998 <vxgl_fuse_kernel+0x6998>
 db 0F3h,00Fh,010h,00Ch,001h ; movss	xmm1, dword ptr [ecx + eax]
 db 0F3h,00Fh,010h,044h,001h,004h ; movss	xmm0, dword ptr [ecx + eax + 0x4]
 db 0F3h,00Fh,059h,08Ah,0B0h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb0]
 db 0F3h,00Fh,059h,082h,0B4h,000h,000h,000h ; mulss	xmm0, dword ptr [edx + 0xb4]
 db 08Bh,092h,0ACh,000h,000h,000h ; mov	edx, dword ptr [edx + 0xac]
 db 083h,0FAh,003h ; cmp	edx, 0x3
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 00Fh,084h,051h,002h,000h,000h ; je	0x6b3c <vxgl_fuse_kernel+0x6b3c>
 db 083h,0FAh,002h ; cmp	edx, 0x2
 db 00Fh,085h,067h,002h,000h,000h ; jne	0x6b5b <vxgl_fuse_kernel+0x6b5b>
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,058h,082h,0BCh,000h,000h,000h ; addss	xmm0, dword ptr [edx + 0xbc]
 db 0E9h,07Eh,002h,000h,000h ; jmp	0x6b82 <vxgl_fuse_kernel+0x6b82>
 db 083h,07Ch,024h,060h,000h ; cmp	dword ptr [esp + 0x60], 0x0
 db 08Bh,07Ch,024h,010h ; mov	edi, dword ptr [esp + 0x10]
 db 00Fh,084h,060h,003h,000h,000h ; je	0x6c73 <vxgl_fuse_kernel+0x6c73>
 db 08Bh,082h,0A8h,000h,000h,000h ; mov	eax, dword ptr [edx + 0xa8]
 db 08Bh,08Ah,0A4h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xa4]
 db 00Fh,0AFh,0C7h ; imul	eax, edi
 db 083h,0BAh,0A0h,000h,000h,000h,000h ; cmp	dword ptr [edx + 0xa0], 0x0
 db 00Fh,084h,003h,002h,000h,000h ; je	0x6b32 <vxgl_fuse_kernel+0x6b32>
 db 0F3h,00Fh,010h,00Ch,001h ; movss	xmm1, dword ptr [ecx + eax]
 db 0F3h,00Fh,010h,044h,001h,004h ; movss	xmm0, dword ptr [ecx + eax + 0x4]
 db 0F3h,00Fh,059h,08Ah,0B0h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb0]
 db 0F3h,00Fh,059h,082h,0B4h,000h,000h,000h ; mulss	xmm0, dword ptr [edx + 0xb4]
 db 08Bh,092h,0ACh,000h,000h,000h ; mov	edx, dword ptr [edx + 0xac]
 db 083h,0FAh,003h ; cmp	edx, 0x3
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 00Fh,084h,09Dh,003h,000h,000h ; je	0x6cfa <vxgl_fuse_kernel+0x6cfa>
 db 083h,0FAh,002h ; cmp	edx, 0x2
 db 00Fh,085h,0B3h,003h,000h,000h ; jne	0x6d19 <vxgl_fuse_kernel+0x6d19>
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,058h,082h,0BCh,000h,000h,000h ; addss	xmm0, dword ptr [edx + 0xbc]
 db 0E9h,0CAh,003h,000h,000h ; jmp	0x6d40 <vxgl_fuse_kernel+0x6d40>
 db 0F3h,00Fh,010h,004h,001h ; movss	xmm0, dword ptr [ecx + eax]
 db 0EBh,06Bh ; jmp	0x69e8 <vxgl_fuse_kernel+0x69e8>
 db 08Bh,044h,024h,00Ch ; mov	eax, dword ptr [esp + 0xc]
 db 066h,0C7h,040h,014h,000h,000h ; mov	word ptr [eax + 0x14], 0x0
 db 0C6h,040h,016h,000h ; mov	byte ptr [eax + 0x16], 0x0
 db 085h,0DBh ; test	ebx, ebx
 db 00Fh,085h,0E8h,002h,000h,000h ; jne	0x6c7b <vxgl_fuse_kernel+0x6c7b>
 db 0E9h,0E0h,0F4h,0FFh,0FFh ; jmp	0x5e78 <vxgl_fuse_kernel+0x5e78>
 db 0F3h,00Fh,010h,004h,001h ; movss	xmm0, dword ptr [ecx + eax]
 db 0E9h,0E0h,001h,000h,000h ; jmp	0x6b82 <vxgl_fuse_kernel+0x6b82>
 db 0F3h,00Fh,010h,04Ch,001h,008h ; movss	xmm1, dword ptr [ecx + eax + 0x8]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,059h,08Ah,0B8h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb8]
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,058h,082h,0BCh,000h,000h,000h ; addss	xmm0, dword ptr [edx + 0xbc]
 db 0EBh,027h ; jmp	0x69e8 <vxgl_fuse_kernel+0x69e8>
 db 0F3h,00Fh,010h,04Ch,001h,008h ; movss	xmm1, dword ptr [ecx + eax + 0x8]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,010h,054h,001h,00Ch ; movss	xmm2, dword ptr [ecx + eax + 0xc]
 db 0F3h,00Fh,059h,08Ah,0B8h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb8]
 db 0F3h,00Fh,059h,092h,0BCh,000h,000h,000h ; mulss	xmm2, dword ptr [edx + 0xbc]
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,058h,0C2h ; addss	xmm0, xmm2
 db 0F3h,00Fh,010h,08Ah,03Ch,006h,000h,000h ; movss	xmm1, dword ptr [edx + 0x63c]
 db 08Bh,082h,09Ch,000h,000h,000h ; mov	eax, dword ptr [edx + 0x9c]
 db 083h,0F8h,002h ; cmp	eax, 0x2
 db 00Fh,054h,0C8h ; andps	xmm1, xmm0
 db 074h,036h ; je	0x6a34 <vxgl_fuse_kernel+0x6a34>
 db 083h,0F8h,001h ; cmp	eax, 0x1
 db 075h,03Bh ; jne	0x6a3e <vxgl_fuse_kernel+0x6a3e>
 db 0F3h,00Fh,010h,092h,0C0h,000h,000h,000h ; movss	xmm2, dword ptr [edx + 0xc0]
 db 0F3h,00Fh,010h,082h,034h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x634]
 db 089h,0F3h ; mov	ebx, esi
 db 0F3h,00Fh,05Ch,0D1h ; subss	xmm2, xmm1
 db 0F3h,00Fh,059h,092h,0C4h,000h,000h,000h ; mulss	xmm2, dword ptr [edx + 0xc4]
 db 00Fh,02Eh,0C2h ; ucomiss	xmm0, xmm2
 db 077h,07Dh ; ja	0x6aa3 <vxgl_fuse_kernel+0x6aa3>
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,000h ; movss	xmm0, dword ptr [eax]
 db 0F3h,00Fh,05Dh,0C2h ; minss	xmm0, xmm2
 db 0EBh,06Fh ; jmp	0x6aa3 <vxgl_fuse_kernel+0x6aa3>
 db 0F3h,00Fh,010h,082h,0C4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xc4]
 db 0EBh,00Ch ; jmp	0x6a4a <vxgl_fuse_kernel+0x6a4a>
 db 0F3h,00Fh,010h,082h,0C4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xc4]
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 089h,0F3h ; mov	ebx, esi
 db 00Fh,057h,0C0h ; xorps	xmm0, xmm0
 db 0F3h,00Fh,05Ah,0C1h ; cvtss2sd	xmm0, xmm1
 db 0F2h,00Fh,059h,082h,040h,006h,000h,000h ; mulsd	xmm0, qword ptr [edx + 0x640]
 db 00Fh,057h,0C9h ; xorps	xmm1, xmm1
 db 0F2h,00Fh,05Ah,0C8h ; cvtsd2ss	xmm1, xmm0
 db 0F3h,00Fh,02Ch,0C1h ; cvttss2si	eax, xmm1
 db 03Dh,0FFh,000h,000h,000h ; cmp	eax, 0xff
 db 072h,00Ah ; jb	0x6a7b <vxgl_fuse_kernel+0x6a7b>
 db 0F3h,00Fh,010h,082h,030h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x630]
 db 0EBh,028h ; jmp	0x6aa3 <vxgl_fuse_kernel+0x6aa3>
 db 00Fh,057h,0D2h ; xorps	xmm2, xmm2
 db 0F3h,00Fh,02Ah,0D0h ; cvtsi2ss	xmm2, eax
 db 08Bh,08Ah,0C8h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xc8]
 db 0F3h,00Fh,010h,01Ch,081h ; movss	xmm3, dword ptr [ecx + 4*eax]
 db 0F3h,00Fh,010h,044h,081h,004h ; movss	xmm0, dword ptr [ecx + 4*eax + 0x4]
 db 0F3h,00Fh,05Ch,0C3h ; subss	xmm0, xmm3
 db 0F3h,00Fh,05Ch,0CAh ; subss	xmm1, xmm2
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,058h,0C3h ; addss	xmm0, xmm3
 db 0F3h,00Fh,010h,04Ch,024h,038h ; movss	xmm1, dword ptr [esp + 0x38]
 db 066h,00Fh,07Eh,0C1h ; movd	ecx, xmm0
 db 0BEh,0FFh,000h,000h,000h ; mov	esi, 0xff
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 0F3h,00Fh,058h,04Ch,024h,030h ; addss	xmm1, dword ptr [esp + 0x30]
 db 081h,0F9h,000h,000h,07Fh,03Fh ; cmp	ecx, 0x3f7f0000
 db 066h,00Fh,07Eh,0C8h ; movd	eax, xmm1
 db 00Fh,04Dh,0C6h ; cmovge	eax, esi
 db 085h,0C9h ; test	ecx, ecx
 db 0B9h,000h,000h,000h,000h ; mov	ecx, 0x0
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 00Fh,048h,0C1h ; cmovs	eax, ecx
 db 088h,046h,017h ; mov	byte ptr [esi + 0x17], al
 db 089h,0DEh ; mov	esi, ebx
 db 08Bh,05Ch,024h,028h ; mov	ebx, dword ptr [esp + 0x28]
 db 085h,0DBh ; test	ebx, ebx
 db 00Fh,084h,090h,0F3h,0FFh,0FFh ; je	0x5e78 <vxgl_fuse_kernel+0x5e78>
 db 089h,0F8h ; mov	eax, edi
 db 08Bh,08Ch,024h,00Ch,001h,000h,000h ; mov	ecx, dword ptr [esp + 0x10c]
 db 00Fh,0AFh,044h,024h,044h ; imul	eax, dword ptr [esp + 0x44]
 db 083h,0FBh,001h ; cmp	ebx, 0x1
 db 0F2h,00Fh,010h,004h,006h ; movsd	xmm0, qword ptr [esi + eax]
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 0F2h,00Fh,011h,004h,00Eh ; movsd	qword ptr [esi + ecx], xmm0
 db 00Fh,084h,06Bh,0F3h,0FFh,0FFh ; je	0x5e78 <vxgl_fuse_kernel+0x5e78>
 db 089h,0F8h ; mov	eax, edi
 db 08Bh,04Ch,024h,040h ; mov	ecx, dword ptr [esp + 0x40]
 db 00Fh,0AFh,044h,024h,05Ch ; imul	eax, dword ptr [esp + 0x5c]
 db 0F2h,00Fh,010h,004h,001h ; movsd	xmm0, qword ptr [ecx + eax]
 db 08Bh,044h,024h,00Ch ; mov	eax, dword ptr [esp + 0xc]
 db 08Bh,08Ch,024h,008h,001h,000h,000h ; mov	ecx, dword ptr [esp + 0x108]
 db 0F2h,00Fh,011h,004h,008h ; movsd	qword ptr [eax + ecx], xmm0
 db 0E9h,046h,0F3h,0FFh,0FFh ; jmp	0x5e78 <vxgl_fuse_kernel+0x5e78>
 db 0F3h,00Fh,010h,004h,001h ; movss	xmm0, dword ptr [ecx + eax]
 db 0E9h,004h,002h,000h,000h ; jmp	0x6d40 <vxgl_fuse_kernel+0x6d40>
 db 0F3h,00Fh,010h,04Ch,001h,008h ; movss	xmm1, dword ptr [ecx + eax + 0x8]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,059h,08Ah,0B8h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb8]
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,058h,082h,0BCh,000h,000h,000h ; addss	xmm0, dword ptr [edx + 0xbc]
 db 0EBh,027h ; jmp	0x6b82 <vxgl_fuse_kernel+0x6b82>
 db 0F3h,00Fh,010h,04Ch,001h,008h ; movss	xmm1, dword ptr [ecx + eax + 0x8]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,010h,054h,001h,00Ch ; movss	xmm2, dword ptr [ecx + eax + 0xc]
 db 0F3h,00Fh,059h,08Ah,0B8h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb8]
 db 0F3h,00Fh,059h,092h,0BCh,000h,000h,000h ; mulss	xmm2, dword ptr [edx + 0xbc]
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,058h,0C2h ; addss	xmm0, xmm2
 db 0F3h,00Fh,010h,08Ah,03Ch,006h,000h,000h ; movss	xmm1, dword ptr [edx + 0x63c]
 db 08Bh,082h,09Ch,000h,000h,000h ; mov	eax, dword ptr [edx + 0x9c]
 db 083h,0F8h,002h ; cmp	eax, 0x2
 db 00Fh,054h,0C8h ; andps	xmm1, xmm0
 db 074h,034h ; je	0x6bcc <vxgl_fuse_kernel+0x6bcc>
 db 083h,0F8h,001h ; cmp	eax, 0x1
 db 075h,039h ; jne	0x6bd6 <vxgl_fuse_kernel+0x6bd6>
 db 0F3h,00Fh,010h,092h,0C0h,000h,000h,000h ; movss	xmm2, dword ptr [edx + 0xc0]
 db 0F3h,00Fh,010h,082h,034h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x634]
 db 0F3h,00Fh,05Ch,0D1h ; subss	xmm2, xmm1
 db 0F3h,00Fh,059h,092h,0C4h,000h,000h,000h ; mulss	xmm2, dword ptr [edx + 0xc4]
 db 00Fh,02Eh,0C2h ; ucomiss	xmm0, xmm2
 db 077h,07Bh ; ja	0x6c39 <vxgl_fuse_kernel+0x6c39>
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,000h ; movss	xmm0, dword ptr [eax]
 db 0F3h,00Fh,05Dh,0C2h ; minss	xmm0, xmm2
 db 0EBh,06Dh ; jmp	0x6c39 <vxgl_fuse_kernel+0x6c39>
 db 0F3h,00Fh,010h,082h,0C4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xc4]
 db 0EBh,00Ch ; jmp	0x6be2 <vxgl_fuse_kernel+0x6be2>
 db 0F3h,00Fh,010h,082h,0C4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xc4]
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 00Fh,057h,0C0h ; xorps	xmm0, xmm0
 db 0F3h,00Fh,05Ah,0C1h ; cvtss2sd	xmm0, xmm1
 db 0F2h,00Fh,059h,082h,040h,006h,000h,000h ; mulsd	xmm0, qword ptr [edx + 0x640]
 db 00Fh,057h,0C9h ; xorps	xmm1, xmm1
 db 0F2h,00Fh,05Ah,0C8h ; cvtsd2ss	xmm1, xmm0
 db 0F3h,00Fh,02Ch,0C1h ; cvttss2si	eax, xmm1
 db 03Dh,0FFh,000h,000h,000h ; cmp	eax, 0xff
 db 072h,00Ah ; jb	0x6c11 <vxgl_fuse_kernel+0x6c11>
 db 0F3h,00Fh,010h,082h,030h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x630]
 db 0EBh,028h ; jmp	0x6c39 <vxgl_fuse_kernel+0x6c39>
 db 00Fh,057h,0D2h ; xorps	xmm2, xmm2
 db 0F3h,00Fh,02Ah,0D0h ; cvtsi2ss	xmm2, eax
 db 08Bh,08Ah,0C8h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xc8]
 db 0F3h,00Fh,010h,01Ch,081h ; movss	xmm3, dword ptr [ecx + 4*eax]
 db 0F3h,00Fh,010h,044h,081h,004h ; movss	xmm0, dword ptr [ecx + 4*eax + 0x4]
 db 0F3h,00Fh,05Ch,0C3h ; subss	xmm0, xmm3
 db 0F3h,00Fh,05Ch,0CAh ; subss	xmm1, xmm2
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,058h,0C3h ; addss	xmm0, xmm3
 db 0F3h,00Fh,010h,04Ch,024h,038h ; movss	xmm1, dword ptr [esp + 0x38]
 db 066h,00Fh,07Eh,0C1h ; movd	ecx, xmm0
 db 0BEh,000h,000h,000h,0FFh ; mov	esi, 0xff000000
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 0F3h,00Fh,058h,04Ch,024h,030h ; addss	xmm1, dword ptr [esp + 0x30]
 db 066h,00Fh,07Eh,0C8h ; movd	eax, xmm1
 db 0C1h,0E0h,018h ; shl	eax, 0x18
 db 081h,0F9h,000h,000h,07Fh,03Fh ; cmp	ecx, 0x3f7f0000
 db 00Fh,04Dh,0C6h ; cmovge	eax, esi
 db 085h,0C9h ; test	ecx, ecx
 db 0B9h,000h,000h,000h,000h ; mov	ecx, 0x0
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 00Fh,048h,0C1h ; cmovs	eax, ecx
 db 089h,046h,014h ; mov	dword ptr [esi + 0x14], eax
 db 085h,0DBh ; test	ebx, ebx
 db 00Fh,084h,0FDh,0F1h,0FFh,0FFh ; je	0x5e78 <vxgl_fuse_kernel+0x5e78>
 db 089h,0F8h ; mov	eax, edi
 db 08Bh,04Ah,020h ; mov	ecx, dword ptr [edx + 0x20]
 db 00Fh,0AFh,044h,024h,044h ; imul	eax, dword ptr [esp + 0x44]
 db 083h,0BCh,024h,09Ch,000h,000h,000h,002h ; cmp	dword ptr [esp + 0x9c], 0x2
 db 072h,01Dh ; jb	0x6cac <vxgl_fuse_kernel+0x6cac>
 db 08Bh,074h,024h,020h ; mov	esi, dword ptr [esp + 0x20]
 db 0F2h,00Fh,010h,004h,006h ; movsd	xmm0, qword ptr [esi + eax]
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 0F2h,00Fh,011h,004h,00Eh ; movsd	qword ptr [esi + ecx], xmm0
 db 083h,0FBh,001h ; cmp	ebx, 0x1
 db 00Fh,084h,0CEh,0F1h,0FFh,0FFh ; je	0x5e78 <vxgl_fuse_kernel+0x5e78>
 db 0EBh,01Fh ; jmp	0x6ccb <vxgl_fuse_kernel+0x6ccb>
 db 08Bh,074h,024h,020h ; mov	esi, dword ptr [esp + 0x20]
 db 08Bh,004h,006h ; mov	eax, dword ptr [esi + eax]
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 089h,004h,00Eh ; mov	dword ptr [esi + ecx], eax
 db 0C7h,044h,00Eh,004h,000h,000h,000h,000h ; mov	dword ptr [esi + ecx + 0x4], 0x0
 db 083h,0FBh,001h ; cmp	ebx, 0x1
 db 00Fh,084h,0ADh,0F1h,0FFh,0FFh ; je	0x5e78 <vxgl_fuse_kernel+0x5e78>
 db 089h,0F8h ; mov	eax, edi
 db 08Bh,04Ah,024h ; mov	ecx, dword ptr [edx + 0x24]
 db 00Fh,0AFh,044h,024h,05Ch ; imul	eax, dword ptr [esp + 0x5c]
 db 083h,0BCh,024h,098h,000h,000h,000h,002h ; cmp	dword ptr [esp + 0x98], 0x2
 db 00Fh,082h,07Fh,0F1h,0FFh,0FFh ; jb	0x5e62 <vxgl_fuse_kernel+0x5e62>
 db 08Bh,074h,024h,040h ; mov	esi, dword ptr [esp + 0x40]
 db 0F2h,00Fh,010h,004h,006h ; movsd	xmm0, qword ptr [esi + eax]
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 0F2h,00Fh,011h,004h,00Eh ; movsd	qword ptr [esi + ecx], xmm0
 db 0E9h,07Eh,0F1h,0FFh,0FFh ; jmp	0x5e78 <vxgl_fuse_kernel+0x5e78>
 db 0F3h,00Fh,010h,04Ch,001h,008h ; movss	xmm1, dword ptr [ecx + eax + 0x8]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,059h,08Ah,0B8h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb8]
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,058h,082h,0BCh,000h,000h,000h ; addss	xmm0, dword ptr [edx + 0xbc]
 db 0EBh,027h ; jmp	0x6d40 <vxgl_fuse_kernel+0x6d40>
 db 0F3h,00Fh,010h,04Ch,001h,008h ; movss	xmm1, dword ptr [ecx + eax + 0x8]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,010h,054h,001h,00Ch ; movss	xmm2, dword ptr [ecx + eax + 0xc]
 db 0F3h,00Fh,059h,08Ah,0B8h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb8]
 db 0F3h,00Fh,059h,092h,0BCh,000h,000h,000h ; mulss	xmm2, dword ptr [edx + 0xbc]
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,058h,0C2h ; addss	xmm0, xmm2
 db 0F3h,00Fh,010h,08Ah,03Ch,006h,000h,000h ; movss	xmm1, dword ptr [edx + 0x63c]
 db 08Bh,082h,09Ch,000h,000h,000h ; mov	eax, dword ptr [edx + 0x9c]
 db 083h,0F8h,002h ; cmp	eax, 0x2
 db 00Fh,054h,0C8h ; andps	xmm1, xmm0
 db 074h,034h ; je	0x6d8a <vxgl_fuse_kernel+0x6d8a>
 db 083h,0F8h,001h ; cmp	eax, 0x1
 db 075h,039h ; jne	0x6d94 <vxgl_fuse_kernel+0x6d94>
 db 0F3h,00Fh,010h,092h,0C0h,000h,000h,000h ; movss	xmm2, dword ptr [edx + 0xc0]
 db 0F3h,00Fh,010h,082h,034h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x634]
 db 0F3h,00Fh,05Ch,0D1h ; subss	xmm2, xmm1
 db 0F3h,00Fh,059h,092h,0C4h,000h,000h,000h ; mulss	xmm2, dword ptr [edx + 0xc4]
 db 00Fh,02Eh,0C2h ; ucomiss	xmm0, xmm2
 db 077h,07Bh ; ja	0x6df7 <vxgl_fuse_kernel+0x6df7>
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,000h ; movss	xmm0, dword ptr [eax]
 db 0F3h,00Fh,05Dh,0C2h ; minss	xmm0, xmm2
 db 0EBh,06Dh ; jmp	0x6df7 <vxgl_fuse_kernel+0x6df7>
 db 0F3h,00Fh,010h,082h,0C4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xc4]
 db 0EBh,00Ch ; jmp	0x6da0 <vxgl_fuse_kernel+0x6da0>
 db 0F3h,00Fh,010h,082h,0C4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xc4]
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 00Fh,057h,0C0h ; xorps	xmm0, xmm0
 db 0F3h,00Fh,05Ah,0C1h ; cvtss2sd	xmm0, xmm1
 db 0F2h,00Fh,059h,082h,040h,006h,000h,000h ; mulsd	xmm0, qword ptr [edx + 0x640]
 db 00Fh,057h,0C9h ; xorps	xmm1, xmm1
 db 0F2h,00Fh,05Ah,0C8h ; cvtsd2ss	xmm1, xmm0
 db 0F3h,00Fh,02Ch,0C1h ; cvttss2si	eax, xmm1
 db 03Dh,0FFh,000h,000h,000h ; cmp	eax, 0xff
 db 072h,00Ah ; jb	0x6dcf <vxgl_fuse_kernel+0x6dcf>
 db 0F3h,00Fh,010h,082h,030h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x630]
 db 0EBh,028h ; jmp	0x6df7 <vxgl_fuse_kernel+0x6df7>
 db 00Fh,057h,0D2h ; xorps	xmm2, xmm2
 db 0F3h,00Fh,02Ah,0D0h ; cvtsi2ss	xmm2, eax
 db 08Bh,08Ah,0C8h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xc8]
 db 0F3h,00Fh,010h,01Ch,081h ; movss	xmm3, dword ptr [ecx + 4*eax]
 db 0F3h,00Fh,010h,044h,081h,004h ; movss	xmm0, dword ptr [ecx + 4*eax + 0x4]
 db 0F3h,00Fh,05Ch,0C3h ; subss	xmm0, xmm3
 db 0F3h,00Fh,05Ch,0CAh ; subss	xmm1, xmm2
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,058h,0C3h ; addss	xmm0, xmm3
 db 0F3h,00Fh,010h,04Ch,024h,038h ; movss	xmm1, dword ptr [esp + 0x38]
 db 066h,00Fh,07Eh,0C1h ; movd	ecx, xmm0
 db 0BEh,0FFh,000h,000h,000h ; mov	esi, 0xff
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 0F3h,00Fh,058h,04Ch,024h,030h ; addss	xmm1, dword ptr [esp + 0x30]
 db 081h,0F9h,000h,000h,07Fh,03Fh ; cmp	ecx, 0x3f7f0000
 db 066h,00Fh,07Eh,0C8h ; movd	eax, xmm1
 db 00Fh,04Dh,0C6h ; cmovge	eax, esi
 db 085h,0C9h ; test	ecx, ecx
 db 0B9h,000h,000h,000h,000h ; mov	ecx, 0x0
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 00Fh,048h,0C1h ; cmovs	eax, ecx
 db 088h,046h,017h ; mov	byte ptr [esi + 0x17], al
 db 085h,0DBh ; test	ebx, ebx
 db 00Fh,085h,045h,0FEh,0FFh,0FFh ; jne	0x6c7b <vxgl_fuse_kernel+0x6c7b>
 db 0E9h,03Dh,0F0h,0FFh,0FFh ; jmp	0x5e78 <vxgl_fuse_kernel+0x5e78>
 db 08Bh,044h,024h,010h ; mov	eax, dword ptr [esp + 0x10]
 db 089h,044h,024h,03Ch ; mov	dword ptr [esp + 0x3c], eax
 db 0E9h,062h,029h,000h,000h ; jmp	0x97aa <vxgl_fuse_kernel+0x97aa>
 db 083h,0FEh,004h ; cmp	esi, 0x4
 db 08Bh,07Ch,024h,020h ; mov	edi, dword ptr [esp + 0x20]
 db 00Fh,084h,0E4h,018h,000h,000h ; je	0x8739 <vxgl_fuse_kernel+0x8739>
 db 085h,0F6h ; test	esi, esi
 db 00Fh,085h,0D6h,01Ah,000h,000h ; jne	0x8933 <vxgl_fuse_kernel+0x8933>
 db 08Bh,04Ch,024h,028h ; mov	ecx, dword ptr [esp + 0x28]
 db 085h,0C9h ; test	ecx, ecx
 db 00Fh,084h,08Ah,029h,000h,000h ; je	0x97f3 <vxgl_fuse_kernel+0x97f3>
 db 083h,0F9h,001h ; cmp	ecx, 0x1
 db 00Fh,028h,09Ch,024h,0E0h,000h,000h,000h ; movaps	xmm3, xmmword ptr [esp + 0xe0]
 db 00Fh,028h,064h,024h,070h ; movaps	xmm4, xmmword ptr [esp + 0x70]
 db 00Fh,028h,0ACh,024h,0B0h,000h,000h,000h ; movaps	xmm5, xmmword ptr [esp + 0xb0]
 db 00Fh,028h,0B4h,024h,0F0h,000h,000h,000h ; movaps	xmm6, xmmword ptr [esp + 0xf0]
 db 00Fh,085h,0EBh,02Bh,000h,000h ; jne	0x9a7a <vxgl_fuse_kernel+0x9a7a>
 db 08Bh,04Ch,024h,03Ch ; mov	ecx, dword ptr [esp + 0x3c]
 db 08Bh,05Ch,024h,010h ; mov	ebx, dword ptr [esp + 0x10]
 db 029h,0D9h ; sub	ecx, ebx
 db 00Fh,086h,00Bh,029h,000h,000h ; jbe	0x97aa <vxgl_fuse_kernel+0x97aa>
 db 089h,04Ch,024h,018h ; mov	dword ptr [esp + 0x18], ecx
 db 08Bh,04Ch,024h,058h ; mov	ecx, dword ptr [esp + 0x58]
 db 089h,0D7h ; mov	edi, edx
 db 08Bh,054h,024h,054h ; mov	edx, dword ptr [esp + 0x54]
 db 00Fh,028h,094h,024h,010h,001h,000h,000h ; movaps	xmm2, xmmword ptr [esp + 0x110]
 db 00Fh,0AFh,0CBh ; imul	ecx, ebx
 db 00Fh,0AFh,0FBh ; imul	edi, ebx
 db 00Fh,0AFh,05Ch,024h,044h ; imul	ebx, dword ptr [esp + 0x44]
 db 08Dh,074h,011h,00Ch ; lea	esi, [ecx + edx + 0xc]
 db 08Bh,04Ch,024h,014h ; mov	ecx, dword ptr [esp + 0x14]
 db 001h,05Ch,024h,020h ; add	dword ptr [esp + 0x20], ebx
 db 08Dh,07Ch,00Fh,003h ; lea	edi, [edi + ecx + 0x3]
 db 08Bh,04Ch,024h,034h ; mov	ecx, dword ptr [esp + 0x34]
 db 08Dh,044h,008h,014h ; lea	eax, [eax + ecx + 0x14]
 db 0F3h,00Fh,010h,046h,0F4h ; movss	xmm0, dword ptr [esi - 0xc]
 db 00Fh,0B7h,04Fh,0FEh ; movzx	ecx, word ptr [edi - 0x2]
 db 00Fh,0B6h,05Fh,0FDh ; movzx	ebx, byte ptr [edi - 0x3]
 db 00Fh,0B6h,017h ; movzx	edx, byte ptr [edi]
 db 003h,07Ch,024h,024h ; add	edi, dword ptr [esp + 0x24]
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 066h,0C1h,0C1h,008h ; rol	cx, 0x8
 db 0C1h,0E3h,010h ; shl	ebx, 0x10
 db 0C1h,0E2h,018h ; shl	edx, 0x18
 db 00Fh,0B7h,0C9h ; movzx	ecx, cx
 db 009h,0CBh ; or	ebx, ecx
 db 08Bh,04Ch,024h,020h ; mov	ecx, dword ptr [esp + 0x20]
 db 009h,0DAh ; or	edx, ebx
 db 0F3h,00Fh,058h,0C2h ; addss	xmm0, xmm2
 db 0F3h,00Fh,011h,040h,0ECh ; movss	dword ptr [eax - 0x14], xmm0
 db 0F3h,00Fh,010h,046h,0F8h ; movss	xmm0, dword ptr [esi - 0x8]
 db 0F3h,00Fh,059h,0C6h ; mulss	xmm0, xmm6
 db 0F3h,00Fh,058h,0C5h ; addss	xmm0, xmm5
 db 0F3h,00Fh,011h,040h,0F0h ; movss	dword ptr [eax - 0x10], xmm0
 db 0F3h,00Fh,010h,046h,0FCh ; movss	xmm0, dword ptr [esi - 0x4]
 db 0F3h,00Fh,059h,0C3h ; mulss	xmm0, xmm3
 db 0F3h,00Fh,058h,0C4h ; addss	xmm0, xmm4
 db 0F3h,00Fh,011h,040h,0F4h ; movss	dword ptr [eax - 0xc], xmm0
 db 0F3h,00Fh,010h,006h ; movss	xmm0, dword ptr [esi]
 db 003h,074h,024h,058h ; add	esi, dword ptr [esp + 0x58]
 db 0F3h,00Fh,011h,040h,0F8h ; movss	dword ptr [eax - 0x8], xmm0
 db 089h,050h,0FCh ; mov	dword ptr [eax - 0x4], edx
 db 0F2h,00Fh,010h,001h ; movsd	xmm0, qword ptr [ecx]
 db 003h,04Ch,024h,044h ; add	ecx, dword ptr [esp + 0x44]
 db 0F2h,00Fh,011h,000h ; movsd	qword ptr [eax], xmm0
 db 003h,044h,024h,064h ; add	eax, dword ptr [esp + 0x64]
 db 089h,04Ch,024h,020h ; mov	dword ptr [esp + 0x20], ecx
 db 0FFh,04Ch,024h,018h ; dec	dword ptr [esp + 0x18]
 db 00Fh,085h,078h,0FFh,0FFh,0FFh ; jne	0x6ed8 <vxgl_fuse_kernel+0x6ed8>
 db 0E9h,045h,028h,000h,000h ; jmp	0x97aa <vxgl_fuse_kernel+0x97aa>
 db 08Bh,074h,024h,040h ; mov	esi, dword ptr [esp + 0x40]
 db 08Bh,05Ch,024h,00Ch ; mov	ebx, dword ptr [esp + 0xc]
 db 08Bh,004h,006h ; mov	eax, dword ptr [esi + eax]
 db 089h,004h,00Bh ; mov	dword ptr [ebx + ecx], eax
 db 0C7h,044h,00Bh,004h,000h,000h,000h,000h ; mov	dword ptr [ebx + ecx + 0x4], 0x0
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 047h ; inc	edi
 db 003h,074h,024h,064h ; add	esi, dword ptr [esp + 0x64]
 db 03Bh,07Ch,024h,03Ch ; cmp	edi, dword ptr [esp + 0x3c]
 db 00Fh,084h,01Ch,028h,000h,000h ; je	0x97aa <vxgl_fuse_kernel+0x97aa>
 db 08Bh,082h,0E0h,000h,000h,000h ; mov	eax, dword ptr [edx + 0xe0]
 db 0F3h,00Fh,010h,082h,000h,001h,000h,000h ; movss	xmm0, dword ptr [edx + 0x100]
 db 0F3h,00Fh,010h,0AAh,0F4h,000h,000h,000h ; movss	xmm5, dword ptr [edx + 0xf4]
 db 0F3h,00Fh,010h,08Ah,0F8h,000h,000h,000h ; movss	xmm1, dword ptr [edx + 0xf8]
 db 0F3h,00Fh,010h,09Ah,0FCh,000h,000h,000h ; movss	xmm3, dword ptr [edx + 0xfc]
 db 089h,074h,024h,00Ch ; mov	dword ptr [esp + 0xc], esi
 db 085h,0C0h ; test	eax, eax
 db 0F3h,00Fh,011h,044h,024h,04Ch ; movss	dword ptr [esp + 0x4c], xmm0
 db 00Fh,084h,0F1h,001h,000h,000h ; je	0x71b7 <vxgl_fuse_kernel+0x71b7>
 db 08Bh,08Ah,0D0h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xd0]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 00Fh,0AFh,0CFh ; imul	ecx, edi
 db 08Bh,092h,0CCh,000h,000h,000h ; mov	edx, dword ptr [edx + 0xcc]
 db 0F3h,00Fh,010h,034h,00Ah ; movss	xmm6, dword ptr [edx + ecx]
 db 0F3h,00Fh,010h,07Ch,00Ah,004h ; movss	xmm7, dword ptr [edx + ecx + 0x4]
 db 0F3h,00Fh,010h,054h,00Ah,008h ; movss	xmm2, dword ptr [edx + ecx + 0x8]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 08Bh,04Ch,024h,06Ch ; mov	ecx, dword ptr [esp + 0x6c]
 db 0F3h,00Fh,010h,082h,034h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x634]
 db 0F3h,00Fh,011h,0BCh,024h,0A0h,000h,000h,000h ; movss	dword ptr [esp + 0xa0], xmm7
 db 0F3h,00Fh,011h,074h,024h,02Ch ; movss	dword ptr [esp + 0x2c], xmm6
 db 0F3h,00Fh,011h,054h,024h,034h ; movss	dword ptr [esp + 0x34], xmm2
 db 0F3h,00Fh,011h,044h,024h,014h ; movss	dword ptr [esp + 0x14], xmm0
 db 0EBh,02Eh ; jmp	0x7043 <vxgl_fuse_kernel+0x7043>
 db 0F3h,00Fh,010h,074h,024h,02Ch ; movss	xmm6, dword ptr [esp + 0x2c]
 db 0F3h,00Fh,010h,0BCh,024h,0A0h,000h,000h,000h ; movss	xmm7, dword ptr [esp + 0xa0]
 db 0F3h,00Fh,010h,04Ch,024h,010h ; movss	xmm1, dword ptr [esp + 0x10]
 db 0F3h,00Fh,010h,05Ch,024h,024h ; movss	xmm3, dword ptr [esp + 0x24]
 db 0F3h,00Fh,010h,054h,024h,034h ; movss	xmm2, dword ptr [esp + 0x34]
 db 081h,0C1h,098h,000h,000h,000h ; add	ecx, 0x98
 db 048h ; dec	eax
 db 00Fh,084h,074h,001h,000h,000h ; je	0x71b7 <vxgl_fuse_kernel+0x71b7>
 db 0F3h,00Fh,010h,041h,09Ch ; movss	xmm0, dword ptr [ecx - 0x64]
 db 0F3h,00Fh,010h,061h,0A0h ; movss	xmm4, dword ptr [ecx - 0x60]
 db 0F3h,00Fh,058h,069h,0E0h ; addss	xmm5, dword ptr [ecx - 0x20]
 db 0F3h,00Fh,058h,049h,0E4h ; addss	xmm1, dword ptr [ecx - 0x1c]
 db 0F3h,00Fh,058h,059h,0E8h ; addss	xmm3, dword ptr [ecx - 0x18]
 db 0F3h,00Fh,059h,0C6h ; mulss	xmm0, xmm6
 db 0F3h,00Fh,059h,0E7h ; mulss	xmm4, xmm7
 db 0F3h,00Fh,058h,0E0h ; addss	xmm4, xmm0
 db 0F3h,00Fh,010h,041h,0A4h ; movss	xmm0, dword ptr [ecx - 0x5c]
 db 0F3h,00Fh,059h,0C2h ; mulss	xmm0, xmm2
 db 0F3h,00Fh,058h,0C4h ; addss	xmm0, xmm4
 db 0F3h,00Fh,010h,064h,024h,014h ; movss	xmm4, dword ptr [esp + 0x14]
 db 00Fh,02Eh,0C4h ; ucomiss	xmm0, xmm4
 db 076h,0B6h ; jbe	0x7036 <vxgl_fuse_kernel+0x7036>
 db 0F3h,00Fh,010h,061h,0A8h ; movss	xmm4, dword ptr [ecx - 0x58]
 db 0F3h,00Fh,011h,06Ch,024h,018h ; movss	dword ptr [esp + 0x18], xmm5
 db 0F3h,00Fh,010h,069h,0ACh ; movss	xmm5, dword ptr [ecx - 0x54]
 db 0F3h,00Fh,059h,0E6h ; mulss	xmm4, xmm6
 db 0F3h,00Fh,059h,0EFh ; mulss	xmm5, xmm7
 db 0F3h,00Fh,010h,071h,0F0h ; movss	xmm6, dword ptr [ecx - 0x10]
 db 0F3h,00Fh,059h,0F0h ; mulss	xmm6, xmm0
 db 0F3h,00Fh,058h,0ECh ; addss	xmm5, xmm4
 db 0F3h,00Fh,010h,061h,0B0h ; movss	xmm4, dword ptr [ecx - 0x50]
 db 0F3h,00Fh,059h,0E2h ; mulss	xmm4, xmm2
 db 0F3h,00Fh,010h,054h,024h,018h ; movss	xmm2, dword ptr [esp + 0x18]
 db 0F3h,00Fh,058h,0CEh ; addss	xmm1, xmm6
 db 0F3h,00Fh,058h,0E5h ; addss	xmm4, xmm5
 db 0F3h,00Fh,010h,069h,0ECh ; movss	xmm5, dword ptr [ecx - 0x14]
 db 0F3h,00Fh,059h,0E8h ; mulss	xmm5, xmm0
 db 0F3h,00Fh,059h,041h,0F4h ; mulss	xmm0, dword ptr [ecx - 0xc]
 db 0F3h,00Fh,011h,04Ch,024h,010h ; movss	dword ptr [esp + 0x10], xmm1
 db 00Fh,02Eh,064h,024h,014h ; ucomiss	xmm4, dword ptr [esp + 0x14]
 db 0F3h,00Fh,058h,0D5h ; addss	xmm2, xmm5
 db 0F3h,00Fh,058h,0D8h ; addss	xmm3, xmm0
 db 0F3h,00Fh,011h,054h,024h,018h ; movss	dword ptr [esp + 0x18], xmm2
 db 0F3h,00Fh,011h,05Ch,024h,024h ; movss	dword ptr [esp + 0x24], xmm3
 db 0F3h,00Fh,010h,06Ch,024h,018h ; movss	xmm5, dword ptr [esp + 0x18]
 db 00Fh,086h,020h,0FFh,0FFh,0FFh ; jbe	0x7015 <vxgl_fuse_kernel+0x7015>
 db 083h,0BAh,0ECh,000h,000h,000h,000h ; cmp	dword ptr [edx + 0xec], 0x0
 db 00Fh,085h,013h,0FFh,0FFh,0FFh ; jne	0x7015 <vxgl_fuse_kernel+0x7015>
 db 0F3h,00Fh,010h,0AAh,010h,006h,000h,000h ; movss	xmm5, dword ptr [edx + 0x610]
 db 0F3h,00Fh,010h,074h,024h,02Ch ; movss	xmm6, dword ptr [esp + 0x2c]
 db 0F3h,00Fh,059h,0ECh ; mulss	xmm5, xmm4
 db 0F3h,00Fh,02Ch,0D5h ; cvttss2si	edx, xmm5
 db 081h,0FAh,0FFh,000h,000h,000h ; cmp	edx, 0xff
 db 075h,018h ; jne	0x7138 <vxgl_fuse_kernel+0x7138>
 db 08Bh,054h,024h,01Ch ; mov	edx, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,002h ; movss	xmm0, dword ptr [edx]
 db 00Fh,02Eh,0C4h ; ucomiss	xmm0, xmm4
 db 00Fh,085h,0EFh,008h,000h,000h ; jne	0x7a20 <vxgl_fuse_kernel+0x7a20>
 db 07Bh,03Ch ; jnp	0x716f <vxgl_fuse_kernel+0x716f>
 db 0E9h,0E8h,008h,000h,000h ; jmp	0x7a20 <vxgl_fuse_kernel+0x7a20>
 db 00Fh,083h,0E2h,008h,000h,000h ; jae	0x7a20 <vxgl_fuse_kernel+0x7a20>
 db 00Fh,057h,0E4h ; xorps	xmm4, xmm4
 db 0F3h,00Fh,02Ah,0E2h ; cvtsi2ss	xmm4, edx
 db 08Bh,075h,008h ; mov	esi, dword ptr [ebp + 0x8]
 db 08Bh,0B6h,038h,001h,000h,000h ; mov	esi, dword ptr [esi + 0x138]
 db 0F3h,00Fh,010h,034h,096h ; movss	xmm6, dword ptr [esi + 4*edx]
 db 0F3h,00Fh,010h,044h,096h,004h ; movss	xmm0, dword ptr [esi + 4*edx + 0x4]
 db 0F3h,00Fh,05Ch,0C6h ; subss	xmm0, xmm6
 db 0F3h,00Fh,05Ch,0ECh ; subss	xmm5, xmm4
 db 0F3h,00Fh,059h,0C5h ; mulss	xmm0, xmm5
 db 0F3h,00Fh,058h,0C6h ; addss	xmm0, xmm6
 db 0F3h,00Fh,010h,074h,024h,02Ch ; movss	xmm6, dword ptr [esp + 0x2c]
 db 0F3h,00Fh,010h,061h,0F8h ; movss	xmm4, dword ptr [ecx - 0x8]
 db 0F3h,00Fh,010h,069h,0FCh ; movss	xmm5, dword ptr [ecx - 0x4]
 db 0F3h,00Fh,010h,054h,024h,018h ; movss	xmm2, dword ptr [esp + 0x18]
 db 0F3h,00Fh,010h,04Ch,024h,010h ; movss	xmm1, dword ptr [esp + 0x10]
 db 0F3h,00Fh,010h,05Ch,024h,024h ; movss	xmm3, dword ptr [esp + 0x24]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,010h,0BCh,024h,0A0h,000h,000h,000h ; movss	xmm7, dword ptr [esp + 0xa0]
 db 0F3h,00Fh,059h,0E0h ; mulss	xmm4, xmm0
 db 0F3h,00Fh,059h,0E8h ; mulss	xmm5, xmm0
 db 0F3h,00Fh,059h,001h ; mulss	xmm0, dword ptr [ecx]
 db 0F3h,00Fh,058h,0D4h ; addss	xmm2, xmm4
 db 0F3h,00Fh,058h,0CDh ; addss	xmm1, xmm5
 db 0F3h,00Fh,058h,0D8h ; addss	xmm3, xmm0
 db 00Fh,028h,0EAh ; movaps	xmm5, xmm2
 db 0E9h,079h,0FEh,0FFh,0FFh ; jmp	0x7030 <vxgl_fuse_kernel+0x7030>
 db 0F3h,00Fh,010h,074h,024h,038h ; movss	xmm6, dword ptr [esp + 0x38]
 db 0F3h,00Fh,010h,07Ch,024h,030h ; movss	xmm7, dword ptr [esp + 0x30]
 db 00Fh,028h,0D1h ; movaps	xmm2, xmm1
 db 066h,00Fh,07Eh,0DBh ; movd	ebx, xmm3
 db 089h,07Ch,024h,010h ; mov	dword ptr [esp + 0x10], edi
 db 00Fh,028h,0E6h ; movaps	xmm4, xmm6
 db 00Fh,028h,0C6h ; movaps	xmm0, xmm6
 db 066h,00Fh,07Eh,0D7h ; movd	edi, xmm2
 db 0F3h,00Fh,059h,0E3h ; mulss	xmm4, xmm3
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 00Fh,028h,0CDh ; movaps	xmm1, xmm5
 db 00Fh,028h,0EEh ; movaps	xmm5, xmm6
 db 0F3h,00Fh,010h,05Ch,024h,04Ch ; movss	xmm3, dword ptr [esp + 0x4c]
 db 0F3h,00Fh,059h,0E9h ; mulss	xmm5, xmm1
 db 081h,0FBh,000h,000h,07Fh,03Fh ; cmp	ebx, 0x3f7f0000
 db 066h,00Fh,07Eh,0C9h ; movd	ecx, xmm1
 db 0F3h,00Fh,058h,0E7h ; addss	xmm4, xmm7
 db 0F3h,00Fh,058h,0C7h ; addss	xmm0, xmm7
 db 089h,04Ch,024h,014h ; mov	dword ptr [esp + 0x14], ecx
 db 0F3h,00Fh,058h,0EFh ; addss	xmm5, xmm7
 db 066h,00Fh,07Eh,0E0h ; movd	eax, xmm4
 db 00Fh,028h,0E6h ; movaps	xmm4, xmm6
 db 066h,00Fh,07Eh,0C6h ; movd	esi, xmm0
 db 0F3h,00Fh,059h,0E3h ; mulss	xmm4, xmm3
 db 0F3h,00Fh,011h,06Ch,024h,018h ; movss	dword ptr [esp + 0x18], xmm5
 db 00Fh,0B6h,0D0h ; movzx	edx, al
 db 0B8h,0FFh,000h,000h,000h ; mov	eax, 0xff
 db 00Fh,04Dh,0D0h ; cmovge	edx, eax
 db 085h,0DBh ; test	ebx, ebx
 db 0BBh,000h,000h,000h,000h ; mov	ebx, 0x0
 db 0B8h,000h,0FFh,000h,000h ; mov	eax, 0xff00
 db 0F3h,00Fh,058h,0E7h ; addss	xmm4, xmm7
 db 00Fh,048h,0D3h ; cmovs	edx, ebx
 db 0C1h,0E6h,008h ; shl	esi, 0x8
 db 081h,0FFh,000h,000h,07Fh,03Fh ; cmp	edi, 0x3f7f0000
 db 00Fh,0B7h,0F6h ; movzx	esi, si
 db 00Fh,04Dh,0F0h ; cmovge	esi, eax
 db 085h,0FFh ; test	edi, edi
 db 00Fh,0B6h,07Ch,024h,018h ; movzx	edi, byte ptr [esp + 0x18]
 db 00Fh,048h,0F3h ; cmovs	esi, ebx
 db 0C1h,0E7h,010h ; shl	edi, 0x10
 db 0BBh,000h,000h,0FFh,000h ; mov	ebx, 0xff0000
 db 081h,0F9h,000h,000h,07Fh,03Fh ; cmp	ecx, 0x3f7f0000
 db 066h,00Fh,07Eh,0D9h ; movd	ecx, xmm3
 db 066h,00Fh,07Eh,0E0h ; movd	eax, xmm4
 db 00Fh,04Dh,0FBh ; cmovge	edi, ebx
 db 083h,07Ch,024h,014h,000h ; cmp	dword ptr [esp + 0x14], 0x0
 db 0BBh,000h,000h,000h,000h ; mov	ebx, 0x0
 db 00Fh,048h,0FBh ; cmovs	edi, ebx
 db 0BBh,000h,000h,000h,0FFh ; mov	ebx, 0xff000000
 db 0C1h,0E0h,018h ; shl	eax, 0x18
 db 081h,0F9h,000h,000h,07Fh,03Fh ; cmp	ecx, 0x3f7f0000
 db 00Fh,04Dh,0C3h ; cmovge	eax, ebx
 db 085h,0C9h ; test	ecx, ecx
 db 0BBh,000h,000h,000h,000h ; mov	ebx, 0x0
 db 08Bh,04Ch,024h,010h ; mov	ecx, dword ptr [esp + 0x10]
 db 00Fh,048h,0C3h ; cmovs	eax, ebx
 db 00Fh,0AFh,04Ch,024h,058h ; imul	ecx, dword ptr [esp + 0x58]
 db 08Bh,05Ch,024h,054h ; mov	ebx, dword ptr [esp + 0x54]
 db 009h,0D0h ; or	eax, edx
 db 08Bh,054h,024h,00Ch ; mov	edx, dword ptr [esp + 0xc]
 db 009h,0F0h ; or	eax, esi
 db 009h,0F8h ; or	eax, edi
 db 080h,0BCh,024h,0CCh,000h,000h,000h,000h ; cmp	byte ptr [esp + 0xcc], 0x0
 db 0F3h,00Fh,010h,004h,00Bh ; movss	xmm0, dword ptr [ebx + ecx]
 db 0F3h,00Fh,059h,084h,024h,030h,001h,000h,000h ; mulss	xmm0, dword ptr [esp + 0x130]
 db 0F3h,00Fh,058h,084h,024h,010h,001h,000h,000h ; addss	xmm0, dword ptr [esp + 0x110]
 db 0F3h,00Fh,011h,002h ; movss	dword ptr [edx], xmm0
 db 00Fh,084h,0C2h,000h,000h,000h ; je	0x7399 <vxgl_fuse_kernel+0x7399>
 db 0F3h,00Fh,010h,044h,00Bh,004h ; movss	xmm0, dword ptr [ebx + ecx + 0x4]
 db 083h,07Ch,024h,060h,000h ; cmp	dword ptr [esp + 0x60], 0x0
 db 08Bh,074h,024h,020h ; mov	esi, dword ptr [esp + 0x20]
 db 08Bh,07Ch,024h,010h ; mov	edi, dword ptr [esp + 0x10]
 db 0F3h,00Fh,059h,084h,024h,0F0h,000h,000h,000h ; mulss	xmm0, dword ptr [esp + 0xf0]
 db 0F3h,00Fh,058h,084h,024h,0B0h,000h,000h,000h ; addss	xmm0, dword ptr [esp + 0xb0]
 db 0F3h,00Fh,011h,042h,004h ; movss	dword ptr [edx + 0x4], xmm0
 db 0F3h,00Fh,010h,044h,00Bh,008h ; movss	xmm0, dword ptr [ebx + ecx + 0x8]
 db 0F3h,00Fh,059h,084h,024h,0E0h,000h,000h,000h ; mulss	xmm0, dword ptr [esp + 0xe0]
 db 0F3h,00Fh,058h,044h,024h,070h ; addss	xmm0, dword ptr [esp + 0x70]
 db 0F3h,00Fh,011h,042h,008h ; movss	dword ptr [edx + 0x8], xmm0
 db 0F3h,00Fh,010h,044h,00Bh,00Ch ; movss	xmm0, dword ptr [ebx + ecx + 0xc]
 db 08Bh,05Ch,024h,028h ; mov	ebx, dword ptr [esp + 0x28]
 db 0F3h,00Fh,011h,042h,00Ch ; movss	dword ptr [edx + 0xc], xmm0
 db 089h,042h,010h ; mov	dword ptr [edx + 0x10], eax
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 00Fh,084h,093h,003h,000h,000h ; je	0x76c9 <vxgl_fuse_kernel+0x76c9>
 db 08Bh,082h,0A8h,000h,000h,000h ; mov	eax, dword ptr [edx + 0xa8]
 db 08Bh,08Ah,0A4h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xa4]
 db 00Fh,0AFh,0C7h ; imul	eax, edi
 db 083h,0BAh,0A0h,000h,000h,000h,000h ; cmp	dword ptr [edx + 0xa0], 0x0
 db 00Fh,084h,00Eh,002h,000h,000h ; je	0x7560 <vxgl_fuse_kernel+0x7560>
 db 0F3h,00Fh,010h,00Ch,001h ; movss	xmm1, dword ptr [ecx + eax]
 db 0F3h,00Fh,010h,044h,001h,004h ; movss	xmm0, dword ptr [ecx + eax + 0x4]
 db 0F3h,00Fh,059h,08Ah,0B0h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb0]
 db 0F3h,00Fh,059h,082h,0B4h,000h,000h,000h ; mulss	xmm0, dword ptr [edx + 0xb4]
 db 08Bh,092h,0ACh,000h,000h,000h ; mov	edx, dword ptr [edx + 0xac]
 db 083h,0FAh,003h ; cmp	edx, 0x3
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 00Fh,084h,010h,002h,000h,000h ; je	0x7590 <vxgl_fuse_kernel+0x7590>
 db 083h,0FAh,002h ; cmp	edx, 0x2
 db 00Fh,085h,026h,002h,000h,000h ; jne	0x75af <vxgl_fuse_kernel+0x75af>
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,058h,082h,0BCh,000h,000h,000h ; addss	xmm0, dword ptr [edx + 0xbc]
 db 0E9h,03Dh,002h,000h,000h ; jmp	0x75d6 <vxgl_fuse_kernel+0x75d6>
 db 08Bh,094h,024h,0DCh,000h,000h,000h ; mov	edx, dword ptr [esp + 0xdc]
 db 08Bh,074h,024h,020h ; mov	esi, dword ptr [esp + 0x20]
 db 083h,0FAh,004h ; cmp	edx, 0x4
 db 072h,04Ah ; jb	0x73f3 <vxgl_fuse_kernel+0x73f3>
 db 08Bh,054h,024h,054h ; mov	edx, dword ptr [esp + 0x54]
 db 08Bh,07Ch,024h,00Ch ; mov	edi, dword ptr [esp + 0xc]
 db 0F3h,00Fh,010h,044h,00Ah,004h ; movss	xmm0, dword ptr [edx + ecx + 0x4]
 db 0F3h,00Fh,059h,084h,024h,0F0h,000h,000h,000h ; mulss	xmm0, dword ptr [esp + 0xf0]
 db 0F3h,00Fh,058h,084h,024h,0B0h,000h,000h,000h ; addss	xmm0, dword ptr [esp + 0xb0]
 db 0F3h,00Fh,011h,047h,004h ; movss	dword ptr [edi + 0x4], xmm0
 db 0F3h,00Fh,010h,044h,00Ah,008h ; movss	xmm0, dword ptr [edx + ecx + 0x8]
 db 0F3h,00Fh,059h,084h,024h,0E0h,000h,000h,000h ; mulss	xmm0, dword ptr [esp + 0xe0]
 db 0F3h,00Fh,058h,044h,024h,070h ; addss	xmm0, dword ptr [esp + 0x70]
 db 0F3h,00Fh,011h,047h,008h ; movss	dword ptr [edi + 0x8], xmm0
 db 0F3h,00Fh,010h,044h,00Ah,00Ch ; movss	xmm0, dword ptr [edx + ecx + 0xc]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0EBh,076h ; jmp	0x7469 <vxgl_fuse_kernel+0x7469>
 db 083h,0FAh,001h ; cmp	edx, 0x1
 db 076h,04Dh ; jbe	0x7445 <vxgl_fuse_kernel+0x7445>
 db 08Bh,07Ch,024h,054h ; mov	edi, dword ptr [esp + 0x54]
 db 083h,0FAh,003h ; cmp	edx, 0x3
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,010h,044h,00Fh,004h ; movss	xmm0, dword ptr [edi + ecx + 0x4]
 db 08Bh,07Ch,024h,00Ch ; mov	edi, dword ptr [esp + 0xc]
 db 0F3h,00Fh,059h,084h,024h,0F0h,000h,000h,000h ; mulss	xmm0, dword ptr [esp + 0xf0]
 db 0F3h,00Fh,058h,084h,024h,0B0h,000h,000h,000h ; addss	xmm0, dword ptr [esp + 0xb0]
 db 0F3h,00Fh,011h,047h,004h ; movss	dword ptr [edi + 0x4], xmm0
 db 00Fh,028h,044h,024h,070h ; movaps	xmm0, xmmword ptr [esp + 0x70]
 db 075h,034h ; jne	0x745e <vxgl_fuse_kernel+0x745e>
 db 08Bh,05Ch,024h,054h ; mov	ebx, dword ptr [esp + 0x54]
 db 0F3h,00Fh,010h,044h,00Bh,008h ; movss	xmm0, dword ptr [ebx + ecx + 0x8]
 db 0F3h,00Fh,059h,084h,024h,0E0h,000h,000h,000h ; mulss	xmm0, dword ptr [esp + 0xe0]
 db 0F3h,00Fh,058h,044h,024h,070h ; addss	xmm0, dword ptr [esp + 0x70]
 db 0EBh,019h ; jmp	0x745e <vxgl_fuse_kernel+0x745e>
 db 00Fh,028h,084h,024h,0B0h,000h,000h,000h ; movaps	xmm0, xmmword ptr [esp + 0xb0]
 db 08Bh,07Ch,024h,00Ch ; mov	edi, dword ptr [esp + 0xc]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,011h,047h,004h ; movss	dword ptr [edi + 0x4], xmm0
 db 00Fh,028h,044h,024h,070h ; movaps	xmm0, xmmword ptr [esp + 0x70]
 db 0F3h,00Fh,011h,047h,008h ; movss	dword ptr [edi + 0x8], xmm0
 db 0F3h,00Fh,010h,044h,024h,048h ; movss	xmm0, dword ptr [esp + 0x48]
 db 083h,07Ch,024h,050h,000h ; cmp	dword ptr [esp + 0x50], 0x0
 db 0F3h,00Fh,011h,047h,00Ch ; movss	dword ptr [edi + 0xc], xmm0
 db 089h,047h,010h ; mov	dword ptr [edi + 0x10], eax
 db 074h,072h ; je	0x74ea <vxgl_fuse_kernel+0x74ea>
 db 083h,07Ch,024h,060h,000h ; cmp	dword ptr [esp + 0x60], 0x0
 db 08Bh,07Ch,024h,010h ; mov	edi, dword ptr [esp + 0x10]
 db 00Fh,084h,0E0h,000h,000h,000h ; je	0x7567 <vxgl_fuse_kernel+0x7567>
 db 08Bh,082h,0A8h,000h,000h,000h ; mov	eax, dword ptr [edx + 0xa8]
 db 08Bh,08Ah,0A4h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xa4]
 db 00Fh,0AFh,0C7h ; imul	eax, edi
 db 083h,0BAh,0A0h,000h,000h,000h,000h ; cmp	dword ptr [edx + 0xa0], 0x0
 db 00Fh,084h,0E3h,000h,000h,000h ; je	0x7586 <vxgl_fuse_kernel+0x7586>
 db 0F3h,00Fh,010h,00Ch,001h ; movss	xmm1, dword ptr [ecx + eax]
 db 0F3h,00Fh,010h,044h,001h,004h ; movss	xmm0, dword ptr [ecx + eax + 0x4]
 db 0F3h,00Fh,059h,08Ah,0B0h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb0]
 db 0F3h,00Fh,059h,082h,0B4h,000h,000h,000h ; mulss	xmm0, dword ptr [edx + 0xb4]
 db 08Bh,092h,0ACh,000h,000h,000h ; mov	edx, dword ptr [edx + 0xac]
 db 083h,0FAh,003h ; cmp	edx, 0x3
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 00Fh,084h,054h,002h,000h,000h ; je	0x7725 <vxgl_fuse_kernel+0x7725>
 db 083h,0FAh,002h ; cmp	edx, 0x2
 db 00Fh,085h,06Ah,002h,000h,000h ; jne	0x7744 <vxgl_fuse_kernel+0x7744>
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,058h,082h,0BCh,000h,000h,000h ; addss	xmm0, dword ptr [edx + 0xbc]
 db 0E9h,081h,002h,000h,000h ; jmp	0x776b <vxgl_fuse_kernel+0x776b>
 db 083h,07Ch,024h,060h,000h ; cmp	dword ptr [esp + 0x60], 0x0
 db 08Bh,07Ch,024h,010h ; mov	edi, dword ptr [esp + 0x10]
 db 08Bh,05Ch,024h,028h ; mov	ebx, dword ptr [esp + 0x28]
 db 00Fh,084h,064h,003h,000h,000h ; je	0x7861 <vxgl_fuse_kernel+0x7861>
 db 08Bh,082h,0A8h,000h,000h,000h ; mov	eax, dword ptr [edx + 0xa8]
 db 08Bh,08Ah,0A4h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xa4]
 db 00Fh,0AFh,0C7h ; imul	eax, edi
 db 083h,0BAh,0A0h,000h,000h,000h,000h ; cmp	dword ptr [edx + 0xa0], 0x0
 db 00Fh,084h,002h,002h,000h,000h ; je	0x771b <vxgl_fuse_kernel+0x771b>
 db 0F3h,00Fh,010h,00Ch,001h ; movss	xmm1, dword ptr [ecx + eax]
 db 0F3h,00Fh,010h,044h,001h,004h ; movss	xmm0, dword ptr [ecx + eax + 0x4]
 db 0F3h,00Fh,059h,08Ah,0B0h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb0]
 db 0F3h,00Fh,059h,082h,0B4h,000h,000h,000h ; mulss	xmm0, dword ptr [edx + 0xb4]
 db 08Bh,092h,0ACh,000h,000h,000h ; mov	edx, dword ptr [edx + 0xac]
 db 083h,0FAh,003h ; cmp	edx, 0x3
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 00Fh,084h,099h,003h,000h,000h ; je	0x78e0 <vxgl_fuse_kernel+0x78e0>
 db 083h,0FAh,002h ; cmp	edx, 0x2
 db 00Fh,085h,0AFh,003h,000h,000h ; jne	0x78ff <vxgl_fuse_kernel+0x78ff>
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,058h,082h,0BCh,000h,000h,000h ; addss	xmm0, dword ptr [edx + 0xbc]
 db 0E9h,0C6h,003h,000h,000h ; jmp	0x7926 <vxgl_fuse_kernel+0x7926>
 db 0F3h,00Fh,010h,004h,001h ; movss	xmm0, dword ptr [ecx + eax]
 db 0EBh,06Fh ; jmp	0x75d6 <vxgl_fuse_kernel+0x75d6>
 db 08Bh,044h,024h,00Ch ; mov	eax, dword ptr [esp + 0xc]
 db 08Bh,05Ch,024h,028h ; mov	ebx, dword ptr [esp + 0x28]
 db 066h,0C7h,040h,014h,000h,000h ; mov	word ptr [eax + 0x14], 0x0
 db 0C6h,040h,016h,000h ; mov	byte ptr [eax + 0x16], 0x0
 db 085h,0DBh ; test	ebx, ebx
 db 00Fh,085h,0E8h,002h,000h,000h ; jne	0x7869 <vxgl_fuse_kernel+0x7869>
 db 0E9h,0F5h,0F9h,0FFh,0FFh ; jmp	0x6f7b <vxgl_fuse_kernel+0x6f7b>
 db 0F3h,00Fh,010h,004h,001h ; movss	xmm0, dword ptr [ecx + eax]
 db 0E9h,0DBh,001h,000h,000h ; jmp	0x776b <vxgl_fuse_kernel+0x776b>
 db 0F3h,00Fh,010h,04Ch,001h,008h ; movss	xmm1, dword ptr [ecx + eax + 0x8]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,059h,08Ah,0B8h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb8]
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,058h,082h,0BCh,000h,000h,000h ; addss	xmm0, dword ptr [edx + 0xbc]
 db 0EBh,027h ; jmp	0x75d6 <vxgl_fuse_kernel+0x75d6>
 db 0F3h,00Fh,010h,04Ch,001h,008h ; movss	xmm1, dword ptr [ecx + eax + 0x8]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,010h,054h,001h,00Ch ; movss	xmm2, dword ptr [ecx + eax + 0xc]
 db 0F3h,00Fh,059h,08Ah,0B8h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb8]
 db 0F3h,00Fh,059h,092h,0BCh,000h,000h,000h ; mulss	xmm2, dword ptr [edx + 0xbc]
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,058h,0C2h ; addss	xmm0, xmm2
 db 0F3h,00Fh,010h,08Ah,03Ch,006h,000h,000h ; movss	xmm1, dword ptr [edx + 0x63c]
 db 08Bh,082h,09Ch,000h,000h,000h ; mov	eax, dword ptr [edx + 0x9c]
 db 083h,0F8h,002h ; cmp	eax, 0x2
 db 00Fh,054h,0C8h ; andps	xmm1, xmm0
 db 074h,036h ; je	0x7622 <vxgl_fuse_kernel+0x7622>
 db 083h,0F8h,001h ; cmp	eax, 0x1
 db 075h,03Bh ; jne	0x762c <vxgl_fuse_kernel+0x762c>
 db 0F3h,00Fh,010h,092h,0C0h,000h,000h,000h ; movss	xmm2, dword ptr [edx + 0xc0]
 db 0F3h,00Fh,010h,082h,034h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x634]
 db 089h,0F3h ; mov	ebx, esi
 db 0F3h,00Fh,05Ch,0D1h ; subss	xmm2, xmm1
 db 0F3h,00Fh,059h,092h,0C4h,000h,000h,000h ; mulss	xmm2, dword ptr [edx + 0xc4]
 db 00Fh,02Eh,0C2h ; ucomiss	xmm0, xmm2
 db 077h,07Dh ; ja	0x7691 <vxgl_fuse_kernel+0x7691>
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,000h ; movss	xmm0, dword ptr [eax]
 db 0F3h,00Fh,05Dh,0C2h ; minss	xmm0, xmm2
 db 0EBh,06Fh ; jmp	0x7691 <vxgl_fuse_kernel+0x7691>
 db 0F3h,00Fh,010h,082h,0C4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xc4]
 db 0EBh,00Ch ; jmp	0x7638 <vxgl_fuse_kernel+0x7638>
 db 0F3h,00Fh,010h,082h,0C4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xc4]
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 089h,0F3h ; mov	ebx, esi
 db 00Fh,057h,0C0h ; xorps	xmm0, xmm0
 db 0F3h,00Fh,05Ah,0C1h ; cvtss2sd	xmm0, xmm1
 db 0F2h,00Fh,059h,082h,040h,006h,000h,000h ; mulsd	xmm0, qword ptr [edx + 0x640]
 db 00Fh,057h,0C9h ; xorps	xmm1, xmm1
 db 0F2h,00Fh,05Ah,0C8h ; cvtsd2ss	xmm1, xmm0
 db 0F3h,00Fh,02Ch,0C1h ; cvttss2si	eax, xmm1
 db 03Dh,0FFh,000h,000h,000h ; cmp	eax, 0xff
 db 072h,00Ah ; jb	0x7669 <vxgl_fuse_kernel+0x7669>
 db 0F3h,00Fh,010h,082h,030h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x630]
 db 0EBh,028h ; jmp	0x7691 <vxgl_fuse_kernel+0x7691>
 db 00Fh,057h,0D2h ; xorps	xmm2, xmm2
 db 0F3h,00Fh,02Ah,0D0h ; cvtsi2ss	xmm2, eax
 db 08Bh,08Ah,0C8h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xc8]
 db 0F3h,00Fh,010h,01Ch,081h ; movss	xmm3, dword ptr [ecx + 4*eax]
 db 0F3h,00Fh,010h,044h,081h,004h ; movss	xmm0, dword ptr [ecx + 4*eax + 0x4]
 db 0F3h,00Fh,05Ch,0C3h ; subss	xmm0, xmm3
 db 0F3h,00Fh,05Ch,0CAh ; subss	xmm1, xmm2
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,058h,0C3h ; addss	xmm0, xmm3
 db 00Fh,028h,0CEh ; movaps	xmm1, xmm6
 db 066h,00Fh,07Eh,0C1h ; movd	ecx, xmm0
 db 0BEh,0FFh,000h,000h,000h ; mov	esi, 0xff
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 081h,0F9h,000h,000h,07Fh,03Fh ; cmp	ecx, 0x3f7f0000
 db 0F3h,00Fh,058h,0CFh ; addss	xmm1, xmm7
 db 066h,00Fh,07Eh,0C8h ; movd	eax, xmm1
 db 00Fh,04Dh,0C6h ; cmovge	eax, esi
 db 085h,0C9h ; test	ecx, ecx
 db 0B9h,000h,000h,000h,000h ; mov	ecx, 0x0
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 00Fh,048h,0C1h ; cmovs	eax, ecx
 db 088h,046h,017h ; mov	byte ptr [esi + 0x17], al
 db 089h,0DEh ; mov	esi, ebx
 db 08Bh,05Ch,024h,028h ; mov	ebx, dword ptr [esp + 0x28]
 db 085h,0DBh ; test	ebx, ebx
 db 00Fh,084h,0AAh,0F8h,0FFh,0FFh ; je	0x6f7b <vxgl_fuse_kernel+0x6f7b>
 db 089h,0F8h ; mov	eax, edi
 db 08Bh,08Ch,024h,00Ch,001h,000h,000h ; mov	ecx, dword ptr [esp + 0x10c]
 db 00Fh,0AFh,044h,024h,044h ; imul	eax, dword ptr [esp + 0x44]
 db 083h,0FBh,001h ; cmp	ebx, 0x1
 db 0F2h,00Fh,010h,004h,006h ; movsd	xmm0, qword ptr [esi + eax]
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 0F2h,00Fh,011h,004h,00Eh ; movsd	qword ptr [esi + ecx], xmm0
 db 00Fh,084h,085h,0F8h,0FFh,0FFh ; je	0x6f7b <vxgl_fuse_kernel+0x6f7b>
 db 089h,0F8h ; mov	eax, edi
 db 08Bh,04Ch,024h,040h ; mov	ecx, dword ptr [esp + 0x40]
 db 00Fh,0AFh,044h,024h,05Ch ; imul	eax, dword ptr [esp + 0x5c]
 db 0F2h,00Fh,010h,004h,001h ; movsd	xmm0, qword ptr [ecx + eax]
 db 08Bh,044h,024h,00Ch ; mov	eax, dword ptr [esp + 0xc]
 db 08Bh,08Ch,024h,008h,001h,000h,000h ; mov	ecx, dword ptr [esp + 0x108]
 db 0F2h,00Fh,011h,004h,008h ; movsd	qword ptr [eax + ecx], xmm0
 db 0E9h,060h,0F8h,0FFh,0FFh ; jmp	0x6f7b <vxgl_fuse_kernel+0x6f7b>
 db 0F3h,00Fh,010h,004h,001h ; movss	xmm0, dword ptr [ecx + eax]
 db 0E9h,001h,002h,000h,000h ; jmp	0x7926 <vxgl_fuse_kernel+0x7926>
 db 0F3h,00Fh,010h,04Ch,001h,008h ; movss	xmm1, dword ptr [ecx + eax + 0x8]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,059h,08Ah,0B8h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb8]
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,058h,082h,0BCh,000h,000h,000h ; addss	xmm0, dword ptr [edx + 0xbc]
 db 0EBh,027h ; jmp	0x776b <vxgl_fuse_kernel+0x776b>
 db 0F3h,00Fh,010h,04Ch,001h,008h ; movss	xmm1, dword ptr [ecx + eax + 0x8]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,010h,054h,001h,00Ch ; movss	xmm2, dword ptr [ecx + eax + 0xc]
 db 0F3h,00Fh,059h,08Ah,0B8h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb8]
 db 0F3h,00Fh,059h,092h,0BCh,000h,000h,000h ; mulss	xmm2, dword ptr [edx + 0xbc]
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,058h,0C2h ; addss	xmm0, xmm2
 db 0F3h,00Fh,010h,08Ah,03Ch,006h,000h,000h ; movss	xmm1, dword ptr [edx + 0x63c]
 db 08Bh,082h,09Ch,000h,000h,000h ; mov	eax, dword ptr [edx + 0x9c]
 db 083h,0F8h,002h ; cmp	eax, 0x2
 db 00Fh,054h,0C8h ; andps	xmm1, xmm0
 db 074h,036h ; je	0x77b7 <vxgl_fuse_kernel+0x77b7>
 db 083h,0F8h,001h ; cmp	eax, 0x1
 db 075h,03Bh ; jne	0x77c1 <vxgl_fuse_kernel+0x77c1>
 db 0F3h,00Fh,010h,092h,0C0h,000h,000h,000h ; movss	xmm2, dword ptr [edx + 0xc0]
 db 0F3h,00Fh,010h,082h,034h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x634]
 db 089h,0F3h ; mov	ebx, esi
 db 0F3h,00Fh,05Ch,0D1h ; subss	xmm2, xmm1
 db 0F3h,00Fh,059h,092h,0C4h,000h,000h,000h ; mulss	xmm2, dword ptr [edx + 0xc4]
 db 00Fh,02Eh,0C2h ; ucomiss	xmm0, xmm2
 db 077h,07Dh ; ja	0x7826 <vxgl_fuse_kernel+0x7826>
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,000h ; movss	xmm0, dword ptr [eax]
 db 0F3h,00Fh,05Dh,0C2h ; minss	xmm0, xmm2
 db 0EBh,06Fh ; jmp	0x7826 <vxgl_fuse_kernel+0x7826>
 db 0F3h,00Fh,010h,082h,0C4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xc4]
 db 0EBh,00Ch ; jmp	0x77cd <vxgl_fuse_kernel+0x77cd>
 db 0F3h,00Fh,010h,082h,0C4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xc4]
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 089h,0F3h ; mov	ebx, esi
 db 00Fh,057h,0C0h ; xorps	xmm0, xmm0
 db 0F3h,00Fh,05Ah,0C1h ; cvtss2sd	xmm0, xmm1
 db 0F2h,00Fh,059h,082h,040h,006h,000h,000h ; mulsd	xmm0, qword ptr [edx + 0x640]
 db 00Fh,057h,0C9h ; xorps	xmm1, xmm1
 db 0F2h,00Fh,05Ah,0C8h ; cvtsd2ss	xmm1, xmm0
 db 0F3h,00Fh,02Ch,0C1h ; cvttss2si	eax, xmm1
 db 03Dh,0FFh,000h,000h,000h ; cmp	eax, 0xff
 db 072h,00Ah ; jb	0x77fe <vxgl_fuse_kernel+0x77fe>
 db 0F3h,00Fh,010h,082h,030h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x630]
 db 0EBh,028h ; jmp	0x7826 <vxgl_fuse_kernel+0x7826>
 db 00Fh,057h,0D2h ; xorps	xmm2, xmm2
 db 0F3h,00Fh,02Ah,0D0h ; cvtsi2ss	xmm2, eax
 db 08Bh,08Ah,0C8h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xc8]
 db 0F3h,00Fh,010h,01Ch,081h ; movss	xmm3, dword ptr [ecx + 4*eax]
 db 0F3h,00Fh,010h,044h,081h,004h ; movss	xmm0, dword ptr [ecx + 4*eax + 0x4]
 db 0F3h,00Fh,05Ch,0C3h ; subss	xmm0, xmm3
 db 0F3h,00Fh,05Ch,0CAh ; subss	xmm1, xmm2
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,058h,0C3h ; addss	xmm0, xmm3
 db 00Fh,028h,0CEh ; movaps	xmm1, xmm6
 db 066h,00Fh,07Eh,0C1h ; movd	ecx, xmm0
 db 0BEh,000h,000h,000h,0FFh ; mov	esi, 0xff000000
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 0F3h,00Fh,058h,0CFh ; addss	xmm1, xmm7
 db 066h,00Fh,07Eh,0C8h ; movd	eax, xmm1
 db 0C1h,0E0h,018h ; shl	eax, 0x18
 db 081h,0F9h,000h,000h,07Fh,03Fh ; cmp	ecx, 0x3f7f0000
 db 00Fh,04Dh,0C6h ; cmovge	eax, esi
 db 085h,0C9h ; test	ecx, ecx
 db 0B9h,000h,000h,000h,000h ; mov	ecx, 0x0
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 00Fh,048h,0C1h ; cmovs	eax, ecx
 db 089h,046h,014h ; mov	dword ptr [esi + 0x14], eax
 db 089h,0DEh ; mov	esi, ebx
 db 08Bh,05Ch,024h,028h ; mov	ebx, dword ptr [esp + 0x28]
 db 085h,0DBh ; test	ebx, ebx
 db 00Fh,084h,012h,0F7h,0FFh,0FFh ; je	0x6f7b <vxgl_fuse_kernel+0x6f7b>
 db 089h,0F8h ; mov	eax, edi
 db 08Bh,04Ah,020h ; mov	ecx, dword ptr [edx + 0x20]
 db 00Fh,0AFh,044h,024h,044h ; imul	eax, dword ptr [esp + 0x44]
 db 083h,0BCh,024h,09Ch,000h,000h,000h,002h ; cmp	dword ptr [esp + 0x9c], 0x2
 db 072h,019h ; jb	0x7896 <vxgl_fuse_kernel+0x7896>
 db 0F2h,00Fh,010h,004h,006h ; movsd	xmm0, qword ptr [esi + eax]
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 0F2h,00Fh,011h,004h,00Eh ; movsd	qword ptr [esi + ecx], xmm0
 db 083h,0FBh,001h ; cmp	ebx, 0x1
 db 00Fh,084h,0E7h,0F6h,0FFh,0FFh ; je	0x6f7b <vxgl_fuse_kernel+0x6f7b>
 db 0EBh,01Bh ; jmp	0x78b1 <vxgl_fuse_kernel+0x78b1>
 db 08Bh,004h,006h ; mov	eax, dword ptr [esi + eax]
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 089h,004h,00Eh ; mov	dword ptr [esi + ecx], eax
 db 0C7h,044h,00Eh,004h,000h,000h,000h,000h ; mov	dword ptr [esi + ecx + 0x4], 0x0
 db 083h,0FBh,001h ; cmp	ebx, 0x1
 db 00Fh,084h,0CAh,0F6h,0FFh,0FFh ; je	0x6f7b <vxgl_fuse_kernel+0x6f7b>
 db 089h,0F8h ; mov	eax, edi
 db 08Bh,04Ah,024h ; mov	ecx, dword ptr [edx + 0x24]
 db 00Fh,0AFh,044h,024h,05Ch ; imul	eax, dword ptr [esp + 0x5c]
 db 083h,0BCh,024h,098h,000h,000h,000h,002h ; cmp	dword ptr [esp + 0x98], 0x2
 db 00Fh,082h,09Ch,0F6h,0FFh,0FFh ; jb	0x6f65 <vxgl_fuse_kernel+0x6f65>
 db 08Bh,074h,024h,040h ; mov	esi, dword ptr [esp + 0x40]
 db 0F2h,00Fh,010h,004h,006h ; movsd	xmm0, qword ptr [esi + eax]
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 0F2h,00Fh,011h,004h,00Eh ; movsd	qword ptr [esi + ecx], xmm0
 db 0E9h,09Bh,0F6h,0FFh,0FFh ; jmp	0x6f7b <vxgl_fuse_kernel+0x6f7b>
 db 0F3h,00Fh,010h,04Ch,001h,008h ; movss	xmm1, dword ptr [ecx + eax + 0x8]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,059h,08Ah,0B8h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb8]
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,058h,082h,0BCh,000h,000h,000h ; addss	xmm0, dword ptr [edx + 0xbc]
 db 0EBh,027h ; jmp	0x7926 <vxgl_fuse_kernel+0x7926>
 db 0F3h,00Fh,010h,04Ch,001h,008h ; movss	xmm1, dword ptr [ecx + eax + 0x8]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,010h,054h,001h,00Ch ; movss	xmm2, dword ptr [ecx + eax + 0xc]
 db 0F3h,00Fh,059h,08Ah,0B8h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb8]
 db 0F3h,00Fh,059h,092h,0BCh,000h,000h,000h ; mulss	xmm2, dword ptr [edx + 0xbc]
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,058h,0C2h ; addss	xmm0, xmm2
 db 0F3h,00Fh,010h,08Ah,03Ch,006h,000h,000h ; movss	xmm1, dword ptr [edx + 0x63c]
 db 08Bh,082h,09Ch,000h,000h,000h ; mov	eax, dword ptr [edx + 0x9c]
 db 083h,0F8h,002h ; cmp	eax, 0x2
 db 00Fh,054h,0C8h ; andps	xmm1, xmm0
 db 074h,034h ; je	0x7970 <vxgl_fuse_kernel+0x7970>
 db 083h,0F8h,001h ; cmp	eax, 0x1
 db 075h,039h ; jne	0x797a <vxgl_fuse_kernel+0x797a>
 db 0F3h,00Fh,010h,092h,0C0h,000h,000h,000h ; movss	xmm2, dword ptr [edx + 0xc0]
 db 0F3h,00Fh,010h,082h,034h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x634]
 db 0F3h,00Fh,05Ch,0D1h ; subss	xmm2, xmm1
 db 0F3h,00Fh,059h,092h,0C4h,000h,000h,000h ; mulss	xmm2, dword ptr [edx + 0xc4]
 db 00Fh,02Eh,0C2h ; ucomiss	xmm0, xmm2
 db 077h,07Bh ; ja	0x79dd <vxgl_fuse_kernel+0x79dd>
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,000h ; movss	xmm0, dword ptr [eax]
 db 0F3h,00Fh,05Dh,0C2h ; minss	xmm0, xmm2
 db 0EBh,06Dh ; jmp	0x79dd <vxgl_fuse_kernel+0x79dd>
 db 0F3h,00Fh,010h,082h,0C4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xc4]
 db 0EBh,00Ch ; jmp	0x7986 <vxgl_fuse_kernel+0x7986>
 db 0F3h,00Fh,010h,082h,0C4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xc4]
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 00Fh,057h,0C0h ; xorps	xmm0, xmm0
 db 0F3h,00Fh,05Ah,0C1h ; cvtss2sd	xmm0, xmm1
 db 0F2h,00Fh,059h,082h,040h,006h,000h,000h ; mulsd	xmm0, qword ptr [edx + 0x640]
 db 00Fh,057h,0C9h ; xorps	xmm1, xmm1
 db 0F2h,00Fh,05Ah,0C8h ; cvtsd2ss	xmm1, xmm0
 db 0F3h,00Fh,02Ch,0C1h ; cvttss2si	eax, xmm1
 db 03Dh,0FFh,000h,000h,000h ; cmp	eax, 0xff
 db 072h,00Ah ; jb	0x79b5 <vxgl_fuse_kernel+0x79b5>
 db 0F3h,00Fh,010h,082h,030h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x630]
 db 0EBh,028h ; jmp	0x79dd <vxgl_fuse_kernel+0x79dd>
 db 00Fh,057h,0D2h ; xorps	xmm2, xmm2
 db 0F3h,00Fh,02Ah,0D0h ; cvtsi2ss	xmm2, eax
 db 08Bh,08Ah,0C8h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xc8]
 db 0F3h,00Fh,010h,01Ch,081h ; movss	xmm3, dword ptr [ecx + 4*eax]
 db 0F3h,00Fh,010h,044h,081h,004h ; movss	xmm0, dword ptr [ecx + 4*eax + 0x4]
 db 0F3h,00Fh,05Ch,0C3h ; subss	xmm0, xmm3
 db 0F3h,00Fh,05Ch,0CAh ; subss	xmm1, xmm2
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,058h,0C3h ; addss	xmm0, xmm3
 db 00Fh,028h,0CEh ; movaps	xmm1, xmm6
 db 066h,00Fh,07Eh,0C1h ; movd	ecx, xmm0
 db 0BEh,0FFh,000h,000h,000h ; mov	esi, 0xff
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 081h,0F9h,000h,000h,07Fh,03Fh ; cmp	ecx, 0x3f7f0000
 db 0F3h,00Fh,058h,0CFh ; addss	xmm1, xmm7
 db 066h,00Fh,07Eh,0C8h ; movd	eax, xmm1
 db 00Fh,04Dh,0C6h ; cmovge	eax, esi
 db 085h,0C9h ; test	ecx, ecx
 db 0B9h,000h,000h,000h,000h ; mov	ecx, 0x0
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 00Fh,048h,0C1h ; cmovs	eax, ecx
 db 088h,046h,017h ; mov	byte ptr [esi + 0x17], al
 db 08Bh,074h,024h,020h ; mov	esi, dword ptr [esp + 0x20]
 db 085h,0DBh ; test	ebx, ebx
 db 00Fh,085h,04Eh,0FEh,0FFh,0FFh ; jne	0x7869 <vxgl_fuse_kernel+0x7869>
 db 0E9h,05Bh,0F5h,0FFh,0FFh ; jmp	0x6f7b <vxgl_fuse_kernel+0x6f7b>
 db 089h,07Ch,024h,03Ch ; mov	dword ptr [esp + 0x3c], edi
 db 0E9h,081h,01Dh,000h,000h ; jmp	0x97aa <vxgl_fuse_kernel+0x97aa>
 db 08Bh,04Ch,024h,028h ; mov	ecx, dword ptr [esp + 0x28]
 db 08Bh,05Ch,024h,014h ; mov	ebx, dword ptr [esp + 0x14]
 db 085h,0C9h ; test	ecx, ecx
 db 00Fh,084h,001h,012h,000h,000h ; je	0x8c3a <vxgl_fuse_kernel+0x8c3a>
 db 083h,0F9h,001h ; cmp	ecx, 0x1
 db 00Fh,085h,0F4h,015h,000h,000h ; jne	0x9036 <vxgl_fuse_kernel+0x9036>
 db 08Bh,04Ch,024h,03Ch ; mov	ecx, dword ptr [esp + 0x3c]
 db 08Bh,05Ch,024h,010h ; mov	ebx, dword ptr [esp + 0x10]
 db 029h,0D9h ; sub	ecx, ebx
 db 00Fh,086h,020h,01Dh,000h,000h ; jbe	0x9772 <vxgl_fuse_kernel+0x9772>
 db 089h,04Ch,024h,04Ch ; mov	dword ptr [esp + 0x4c], ecx
 db 08Bh,04Ch,024h,02Ch ; mov	ecx, dword ptr [esp + 0x2c]
 db 089h,0D6h ; mov	esi, edx
 db 001h,05Ch,024h,01Ch ; add	dword ptr [esp + 0x1c], ebx
 db 08Bh,054h,024h,034h ; mov	edx, dword ptr [esp + 0x34]
 db 00Fh,029h,08Ch,024h,030h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x130], xmm1
 db 0C7h,044h,024h,010h,000h,000h,000h,000h ; mov	dword ptr [esp + 0x10], 0x0
 db 0C7h,044h,024h,00Ch,000h,000h,000h,000h ; mov	dword ptr [esp + 0xc], 0x0
 db 00Fh,0AFh,0CBh ; imul	ecx, ebx
 db 00Fh,0AFh,0F3h ; imul	esi, ebx
 db 00Fh,0AFh,05Ch,024h,044h ; imul	ebx, dword ptr [esp + 0x44]
 db 08Dh,044h,010h,014h ; lea	eax, [eax + edx + 0x14]
 db 001h,04Ch,024h,018h ; add	dword ptr [esp + 0x18], ecx
 db 08Bh,04Ch,024h,014h ; mov	ecx, dword ptr [esp + 0x14]
 db 001h,0DFh ; add	edi, ebx
 db 0C7h,044h,024h,014h,03Fh,000h,000h,000h ; mov	dword ptr [esp + 0x14], 0x3f
 db 08Dh,074h,00Eh,00Ch ; lea	esi, [esi + ecx + 0xc]
 db 08Bh,04Ch,024h,018h ; mov	ecx, dword ptr [esp + 0x18]
 db 089h,07Ch,024h,020h ; mov	dword ptr [esp + 0x20], edi
 db 0E9h,067h,001h,000h,000h ; jmp	0x7c15 <vxgl_fuse_kernel+0x7c15>
 db 089h,054h,024h,034h ; mov	dword ptr [esp + 0x34], edx
 db 0F3h,00Fh,010h,05Ch,024h,048h ; movss	xmm3, dword ptr [esp + 0x48]
 db 08Bh,074h,024h,010h ; mov	esi, dword ptr [esp + 0x10]
 db 08Bh,05Ch,024h,00Ch ; mov	ebx, dword ptr [esp + 0xc]
 db 08Bh,044h,024h,028h ; mov	eax, dword ptr [esp + 0x28]
 db 00Fh,059h,094h,024h,030h,001h,000h,000h ; mulps	xmm2, xmmword ptr [esp + 0x130]
 db 08Bh,054h,024h,01Ch ; mov	edx, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,074h,024h,038h ; movss	xmm6, dword ptr [esp + 0x38]
 db 0F3h,00Fh,010h,044h,024h,030h ; movss	xmm0, dword ptr [esp + 0x30]
 db 00Bh,074h,024h,050h ; or	esi, dword ptr [esp + 0x50]
 db 089h,07Ch,024h,070h ; mov	dword ptr [esp + 0x70], edi
 db 00Fh,028h,0EEh ; movaps	xmm5, xmm6
 db 00Fh,028h,0E6h ; movaps	xmm4, xmm6
 db 089h,074h,024h,010h ; mov	dword ptr [esp + 0x10], esi
 db 080h,0F9h,001h ; cmp	cl, 0x1
 db 00Fh,058h,094h,024h,010h,001h,000h,000h ; addps	xmm2, xmmword ptr [esp + 0x110]
 db 083h,0DBh,0FFh ; sbb	ebx, -0x1
 db 089h,05Ch,024h,00Ch ; mov	dword ptr [esp + 0xc], ebx
 db 00Fh,011h,050h,0ECh ; movups	xmmword ptr [eax - 0x14], xmm2
 db 0F3h,00Fh,011h,058h,0F8h ; movss	dword ptr [eax - 0x8], xmm3
 db 088h,00Ah ; mov	byte ptr [edx], cl
 db 00Fh,028h,0D6h ; movaps	xmm2, xmm6
 db 08Bh,04Ch,024h,014h ; mov	ecx, dword ptr [esp + 0x14]
 db 0F3h,00Fh,010h,04Fh,0FCh ; movss	xmm1, dword ptr [edi - 0x4]
 db 0F3h,00Fh,010h,05Fh,0F8h ; movss	xmm3, dword ptr [edi - 0x8]
 db 0F3h,00Fh,010h,07Fh,0F4h ; movss	xmm7, dword ptr [edi - 0xc]
 db 023h,04Ch,024h,034h ; and	ecx, dword ptr [esp + 0x34]
 db 0F3h,00Fh,059h,0D1h ; mulss	xmm2, xmm1
 db 0F3h,00Fh,059h,0EBh ; mulss	xmm5, xmm3
 db 0F3h,00Fh,059h,0E7h ; mulss	xmm4, xmm7
 db 066h,00Fh,07Eh,0CEh ; movd	esi, xmm1
 db 0F3h,00Fh,010h,00Fh ; movss	xmm1, dword ptr [edi]
 db 089h,04Ch,024h,014h ; mov	dword ptr [esp + 0x14], ecx
 db 066h,00Fh,07Eh,0D9h ; movd	ecx, xmm3
 db 0BFh,0FFh,000h,000h,000h ; mov	edi, 0xff
 db 0F3h,00Fh,059h,0F1h ; mulss	xmm6, xmm1
 db 081h,0FEh,000h,000h,07Fh,03Fh ; cmp	esi, 0x3f7f0000
 db 0F3h,00Fh,058h,0D0h ; addss	xmm2, xmm0
 db 0F3h,00Fh,058h,0E8h ; addss	xmm5, xmm0
 db 0F3h,00Fh,058h,0E0h ; addss	xmm4, xmm0
 db 0F3h,00Fh,058h,0F0h ; addss	xmm6, xmm0
 db 066h,00Fh,07Eh,0D0h ; movd	eax, xmm2
 db 066h,00Fh,07Eh,0EAh ; movd	edx, xmm5
 db 066h,00Fh,07Eh,0E3h ; movd	ebx, xmm4
 db 00Fh,0B6h,0C0h ; movzx	eax, al
 db 00Fh,04Dh,0C7h ; cmovge	eax, edi
 db 085h,0F6h ; test	esi, esi
 db 0BFh,000h,000h,000h,000h ; mov	edi, 0x0
 db 0BEh,000h,0FFh,000h,000h ; mov	esi, 0xff00
 db 00Fh,048h,0C7h ; cmovs	eax, edi
 db 0C1h,0E2h,008h ; shl	edx, 0x8
 db 081h,0F9h,000h,000h,07Fh,03Fh ; cmp	ecx, 0x3f7f0000
 db 00Fh,0B7h,0D2h ; movzx	edx, dx
 db 00Fh,04Dh,0D6h ; cmovge	edx, esi
 db 085h,0C9h ; test	ecx, ecx
 db 066h,00Fh,07Eh,0FEh ; movd	esi, xmm7
 db 00Fh,0B6h,0CBh ; movzx	ecx, bl
 db 00Fh,048h,0D7h ; cmovs	edx, edi
 db 0C1h,0E1h,010h ; shl	ecx, 0x10
 db 009h,0C2h ; or	edx, eax
 db 0B8h,000h,000h,0FFh,000h ; mov	eax, 0xff0000
 db 081h,0FEh,000h,000h,07Fh,03Fh ; cmp	esi, 0x3f7f0000
 db 00Fh,04Dh,0C8h ; cmovge	ecx, eax
 db 066h,00Fh,07Eh,0F0h ; movd	eax, xmm6
 db 085h,0F6h ; test	esi, esi
 db 066h,00Fh,07Eh,0CEh ; movd	esi, xmm1
 db 00Fh,048h,0CFh ; cmovs	ecx, edi
 db 009h,0D1h ; or	ecx, edx
 db 0BAh,000h,000h,000h,0FFh ; mov	edx, 0xff000000
 db 0C1h,0E0h,018h ; shl	eax, 0x18
 db 081h,0FEh,000h,000h,07Fh,03Fh ; cmp	esi, 0x3f7f0000
 db 00Fh,04Dh,0C2h ; cmovge	eax, edx
 db 085h,0F6h ; test	esi, esi
 db 08Bh,054h,024h,028h ; mov	edx, dword ptr [esp + 0x28]
 db 08Bh,074h,024h,070h ; mov	esi, dword ptr [esp + 0x70]
 db 00Fh,048h,0C7h ; cmovs	eax, edi
 db 0FFh,044h,024h,01Ch ; inc	dword ptr [esp + 0x1c]
 db 003h,074h,024h,024h ; add	esi, dword ptr [esp + 0x24]
 db 009h,0C8h ; or	eax, ecx
 db 08Bh,04Ch,024h,018h ; mov	ecx, dword ptr [esp + 0x18]
 db 089h,042h,0FCh ; mov	dword ptr [edx - 0x4], eax
 db 08Bh,044h,024h,020h ; mov	eax, dword ptr [esp + 0x20]
 db 003h,04Ch,024h,02Ch ; add	ecx, dword ptr [esp + 0x2c]
 db 0F2h,00Fh,010h,000h ; movsd	xmm0, qword ptr [eax]
 db 003h,044h,024h,044h ; add	eax, dword ptr [esp + 0x44]
 db 0F2h,00Fh,011h,002h ; movsd	qword ptr [edx], xmm0
 db 003h,054h,024h,064h ; add	edx, dword ptr [esp + 0x64]
 db 089h,044h,024h,020h ; mov	dword ptr [esp + 0x20], eax
 db 0FFh,04Ch,024h,04Ch ; dec	dword ptr [esp + 0x4c]
 db 089h,0D0h ; mov	eax, edx
 db 00Fh,084h,075h,01Bh,000h,000h ; je	0x978a <vxgl_fuse_kernel+0x978a>
 db 00Fh,010h,001h ; movups	xmm0, xmmword ptr [ecx]
 db 089h,044h,024h,028h ; mov	dword ptr [esp + 0x28], eax
 db 089h,0F7h ; mov	edi, esi
 db 08Bh,075h,008h ; mov	esi, dword ptr [ebp + 0x8]
 db 089h,04Ch,024h,018h ; mov	dword ptr [esp + 0x18], ecx
 db 00Fh,028h,0C8h ; movaps	xmm1, xmm0
 db 00Fh,028h,0D0h ; movaps	xmm2, xmm0
 db 00Fh,0C6h,0C8h,0FFh ; shufps	xmm1, xmm0, 0xff
 db 00Fh,057h,094h,024h,0A0h,000h,000h,000h ; xorps	xmm2, xmmword ptr [esp + 0xa0]
 db 00Fh,028h,0D9h ; movaps	xmm3, xmm1
 db 00Fh,0C2h,0DAh,001h ; cmpltps	xmm3, xmm2
 db 00Fh,028h,0D1h ; movaps	xmm2, xmm1
 db 00Fh,0C2h,0D0h,001h ; cmpltps	xmm2, xmm0
 db 00Fh,050h,0C3h ; movmskps	eax, xmm3
 db 00Fh,050h,0D2h ; movmskps	edx, xmm2
 db 00Fh,057h,0D2h ; xorps	xmm2, xmm2
 db 083h,0C8h,008h ; or	eax, 0x8
 db 083h,0E2h,007h ; and	edx, 0x7
 db 00Fh,0B6h,04Ch,006h,060h ; movzx	ecx, byte ptr [esi + eax + 0x60]
 db 00Ah,04Ch,016h,060h ; or	cl, byte ptr [esi + edx + 0x60]
 db 00Fh,0B6h,0D1h ; movzx	edx, cl
 db 089h,054h,024h,050h ; mov	dword ptr [esp + 0x50], edx
 db 00Fh,085h,044h,0FEh,0FFh,0FFh ; jne	0x7aae <vxgl_fuse_kernel+0x7aae>
 db 00Fh,02Eh,08Eh,034h,006h,000h,000h ; ucomiss	xmm1, dword ptr [esi + 0x634]
 db 089h,0F0h ; mov	eax, esi
 db 08Bh,074h,024h,010h ; mov	esi, dword ptr [esp + 0x10]
 db 08Bh,05Ch,024h,00Ch ; mov	ebx, dword ptr [esp + 0xc]
 db 075h,00Ah ; jne	0x7c87 <vxgl_fuse_kernel+0x7c87>
 db 07Ah,008h ; jp	0x7c87 <vxgl_fuse_kernel+0x7c87>
 db 0F3h,00Fh,010h,05Ch,024h,048h ; movss	xmm3, dword ptr [esp + 0x48]
 db 0EBh,017h ; jmp	0x7c9e <vxgl_fuse_kernel+0x7c9e>
 db 0F3h,00Fh,010h,05Ch,024h,048h ; movss	xmm3, dword ptr [esp + 0x48]
 db 0F3h,00Fh,05Eh,0D9h ; divss	xmm3, xmm1
 db 00Fh,028h,0CBh ; movaps	xmm1, xmm3
 db 00Fh,0C6h,0CBh,000h ; shufps	xmm1, xmm3, 0x0
 db 00Fh,059h,0C1h ; mulps	xmm0, xmm1
 db 00Fh,028h,0D0h ; movaps	xmm2, xmm0
 db 08Bh,044h,024h,028h ; mov	eax, dword ptr [esp + 0x28]
 db 0C7h,044h,024h,034h,0FFh,0FFh,0FFh,0FFh ; mov	dword ptr [esp + 0x34], 0xffffffff
 db 0E9h,015h,0FEh,0FFh,0FFh ; jmp	0x7ac4 <vxgl_fuse_kernel+0x7ac4>
 db 085h,0C9h ; test	ecx, ecx
 db 00Fh,084h,00Eh,016h,000h,000h ; je	0x92c5 <vxgl_fuse_kernel+0x92c5>
 db 083h,0F9h,001h ; cmp	ecx, 0x1
 db 00Fh,085h,031h,018h,000h,000h ; jne	0x94f1 <vxgl_fuse_kernel+0x94f1>
 db 08Bh,04Ch,024h,03Ch ; mov	ecx, dword ptr [esp + 0x3c]
 db 08Bh,05Ch,024h,010h ; mov	ebx, dword ptr [esp + 0x10]
 db 029h,0D9h ; sub	ecx, ebx
 db 00Fh,086h,0A2h,01Ah,000h,000h ; jbe	0x9772 <vxgl_fuse_kernel+0x9772>
 db 089h,04Ch,024h,058h ; mov	dword ptr [esp + 0x58], ecx
 db 08Bh,04Ch,024h,02Ch ; mov	ecx, dword ptr [esp + 0x2c]
 db 089h,0D6h ; mov	esi, edx
 db 001h,05Ch,024h,01Ch ; add	dword ptr [esp + 0x1c], ebx
 db 08Bh,054h,024h,034h ; mov	edx, dword ptr [esp + 0x34]
 db 00Fh,028h,0F1h ; movaps	xmm6, xmm1
 db 0F3h,00Fh,010h,07Ch,024h,030h ; movss	xmm7, dword ptr [esp + 0x30]
 db 0C7h,044h,024h,010h,000h,000h,000h,000h ; mov	dword ptr [esp + 0x10], 0x0
 db 0C7h,044h,024h,00Ch,000h,000h,000h,000h ; mov	dword ptr [esp + 0xc], 0x0
 db 00Fh,0AFh,0CBh ; imul	ecx, ebx
 db 00Fh,0AFh,0F3h ; imul	esi, ebx
 db 00Fh,0AFh,05Ch,024h,044h ; imul	ebx, dword ptr [esp + 0x44]
 db 08Dh,044h,010h,014h ; lea	eax, [eax + edx + 0x14]
 db 001h,04Ch,024h,018h ; add	dword ptr [esp + 0x18], ecx
 db 08Bh,04Ch,024h,014h ; mov	ecx, dword ptr [esp + 0x14]
 db 001h,0DFh ; add	edi, ebx
 db 0C7h,044h,024h,014h,03Fh,000h,000h,000h ; mov	dword ptr [esp + 0x14], 0x3f
 db 08Dh,074h,00Eh,008h ; lea	esi, [esi + ecx + 0x8]
 db 08Bh,04Ch,024h,018h ; mov	ecx, dword ptr [esp + 0x18]
 db 089h,07Ch,024h,020h ; mov	dword ptr [esp + 0x20], edi
 db 0E9h,035h,001h,000h,000h ; jmp	0x7e62 <vxgl_fuse_kernel+0x7e62>
 db 089h,07Ch,024h,04Ch ; mov	dword ptr [esp + 0x4c], edi
 db 0F3h,00Fh,010h,05Ch,024h,048h ; movss	xmm3, dword ptr [esp + 0x48]
 db 08Bh,044h,024h,010h ; mov	eax, dword ptr [esp + 0x10]
 db 08Bh,054h,024h,028h ; mov	edx, dword ptr [esp + 0x28]
 db 08Bh,074h,024h,050h ; mov	esi, dword ptr [esp + 0x50]
 db 00Fh,059h,0D6h ; mulps	xmm2, xmm6
 db 08Bh,07Ch,024h,01Ch ; mov	edi, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,06Ch,024h,038h ; movss	xmm5, dword ptr [esp + 0x38]
 db 00Bh,044h,024h,070h ; or	eax, dword ptr [esp + 0x70]
 db 00Fh,028h,0CDh ; movaps	xmm1, xmm5
 db 00Fh,028h,0E5h ; movaps	xmm4, xmm5
 db 080h,0F9h,001h ; cmp	cl, 0x1
 db 089h,044h,024h,010h ; mov	dword ptr [esp + 0x10], eax
 db 08Bh,044h,024h,014h ; mov	eax, dword ptr [esp + 0x14]
 db 00Fh,058h,094h,024h,010h,001h,000h,000h ; addps	xmm2, xmmword ptr [esp + 0x110]
 db 083h,05Ch,024h,00Ch,0FFh ; sbb	dword ptr [esp + 0xc], -0x1
 db 023h,044h,024h,04Ch ; and	eax, dword ptr [esp + 0x4c]
 db 089h,044h,024h,014h ; mov	dword ptr [esp + 0x14], eax
 db 0B8h,000h,0FFh,000h,000h ; mov	eax, 0xff00
 db 00Fh,011h,056h,0ECh ; movups	xmmword ptr [esi - 0x14], xmm2
 db 0F3h,00Fh,011h,05Eh,0F8h ; movss	dword ptr [esi - 0x8], xmm3
 db 088h,00Fh ; mov	byte ptr [edi], cl
 db 0F3h,00Fh,010h,002h ; movss	xmm0, dword ptr [edx]
 db 0F3h,00Fh,010h,05Ah,0FCh ; movss	xmm3, dword ptr [edx - 0x4]
 db 0F3h,00Fh,010h,052h,0F8h ; movss	xmm2, dword ptr [edx - 0x8]
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 0F3h,00Fh,059h,0E3h ; mulss	xmm4, xmm3
 db 0F3h,00Fh,059h,0EAh ; mulss	xmm5, xmm2
 db 066h,00Fh,07Eh,0C3h ; movd	ebx, xmm0
 db 066h,00Fh,07Eh,0DFh ; movd	edi, xmm3
 db 089h,05Ch,024h,034h ; mov	dword ptr [esp + 0x34], ebx
 db 0F3h,00Fh,058h,0CFh ; addss	xmm1, xmm7
 db 0F3h,00Fh,058h,0E7h ; addss	xmm4, xmm7
 db 0F3h,00Fh,058h,0EFh ; addss	xmm5, xmm7
 db 066h,00Fh,07Eh,0CAh ; movd	edx, xmm1
 db 066h,00Fh,07Eh,0E6h ; movd	esi, xmm4
 db 00Fh,0B6h,0CAh ; movzx	ecx, dl
 db 0BAh,0FFh,000h,000h,0FFh ; mov	edx, 0xff0000ff
 db 081h,0C9h,000h,000h,000h,0FFh ; or	ecx, 0xff000000
 db 081h,0FBh,000h,000h,07Fh,03Fh ; cmp	ebx, 0x3f7f0000
 db 066h,00Fh,07Eh,0D3h ; movd	ebx, xmm2
 db 00Fh,04Dh,0CAh ; cmovge	ecx, edx
 db 0C1h,0E6h,008h ; shl	esi, 0x8
 db 066h,00Fh,07Eh,0EAh ; movd	edx, xmm5
 db 081h,0FFh,000h,000h,07Fh,03Fh ; cmp	edi, 0x3f7f0000
 db 00Fh,0B7h,0F6h ; movzx	esi, si
 db 00Fh,04Dh,0F0h ; cmovge	esi, eax
 db 085h,0FFh ; test	edi, edi
 db 0BFh,000h,000h,000h,000h ; mov	edi, 0x0
 db 0B8h,000h,000h,0FFh,000h ; mov	eax, 0xff0000
 db 00Fh,048h,0F7h ; cmovs	esi, edi
 db 0C1h,0E2h,010h ; shl	edx, 0x10
 db 081h,0FBh,000h,000h,07Fh,03Fh ; cmp	ebx, 0x3f7f0000
 db 00Fh,04Dh,0D0h ; cmovge	edx, eax
 db 085h,0DBh ; test	ebx, ebx
 db 0B8h,000h,000h,000h,0FFh ; mov	eax, 0xff000000
 db 00Fh,048h,0D7h ; cmovs	edx, edi
 db 083h,07Ch,024h,034h,000h ; cmp	dword ptr [esp + 0x34], 0x0
 db 08Bh,07Ch,024h,050h ; mov	edi, dword ptr [esp + 0x50]
 db 00Fh,048h,0C8h ; cmovs	ecx, eax
 db 08Bh,044h,024h,020h ; mov	eax, dword ptr [esp + 0x20]
 db 0FFh,044h,024h,01Ch ; inc	dword ptr [esp + 0x1c]
 db 009h,0F1h ; or	ecx, esi
 db 08Bh,074h,024h,028h ; mov	esi, dword ptr [esp + 0x28]
 db 009h,0D1h ; or	ecx, edx
 db 003h,074h,024h,024h ; add	esi, dword ptr [esp + 0x24]
 db 089h,04Fh,0FCh ; mov	dword ptr [edi - 0x4], ecx
 db 08Bh,04Ch,024h,018h ; mov	ecx, dword ptr [esp + 0x18]
 db 0F2h,00Fh,010h,000h ; movsd	xmm0, qword ptr [eax]
 db 003h,044h,024h,044h ; add	eax, dword ptr [esp + 0x44]
 db 003h,04Ch,024h,02Ch ; add	ecx, dword ptr [esp + 0x2c]
 db 0F2h,00Fh,011h,007h ; movsd	qword ptr [edi], xmm0
 db 003h,07Ch,024h,064h ; add	edi, dword ptr [esp + 0x64]
 db 089h,044h,024h,020h ; mov	dword ptr [esp + 0x20], eax
 db 0FFh,04Ch,024h,058h ; dec	dword ptr [esp + 0x58]
 db 089h,0F8h ; mov	eax, edi
 db 00Fh,084h,028h,019h,000h,000h ; je	0x978a <vxgl_fuse_kernel+0x978a>
 db 00Fh,010h,001h ; movups	xmm0, xmmword ptr [ecx]
 db 089h,044h,024h,050h ; mov	dword ptr [esp + 0x50], eax
 db 089h,074h,024h,028h ; mov	dword ptr [esp + 0x28], esi
 db 08Bh,075h,008h ; mov	esi, dword ptr [ebp + 0x8]
 db 089h,04Ch,024h,018h ; mov	dword ptr [esp + 0x18], ecx
 db 00Fh,028h,0C8h ; movaps	xmm1, xmm0
 db 00Fh,028h,0D0h ; movaps	xmm2, xmm0
 db 00Fh,0C6h,0C8h,0FFh ; shufps	xmm1, xmm0, 0xff
 db 00Fh,057h,094h,024h,0A0h,000h,000h,000h ; xorps	xmm2, xmmword ptr [esp + 0xa0]
 db 00Fh,028h,0D9h ; movaps	xmm3, xmm1
 db 00Fh,0C2h,0DAh,001h ; cmpltps	xmm3, xmm2
 db 00Fh,028h,0D1h ; movaps	xmm2, xmm1
 db 00Fh,0C2h,0D0h,001h ; cmpltps	xmm2, xmm0
 db 00Fh,050h,0C3h ; movmskps	eax, xmm3
 db 00Fh,050h,0D2h ; movmskps	edx, xmm2
 db 00Fh,057h,0D2h ; xorps	xmm2, xmm2
 db 083h,0C8h,008h ; or	eax, 0x8
 db 083h,0E2h,007h ; and	edx, 0x7
 db 00Fh,0B6h,04Ch,006h,060h ; movzx	ecx, byte ptr [esi + eax + 0x60]
 db 00Ah,04Ch,016h,060h ; or	cl, byte ptr [esi + edx + 0x60]
 db 00Fh,0B6h,0F9h ; movzx	edi, cl
 db 089h,07Ch,024h,070h ; mov	dword ptr [esp + 0x70], edi
 db 00Fh,085h,074h,0FEh,0FFh,0FFh ; jne	0x7d2d <vxgl_fuse_kernel+0x7d2d>
 db 00Fh,02Eh,08Eh,034h,006h,000h,000h ; ucomiss	xmm1, dword ptr [esi + 0x634]
 db 089h,0F0h ; mov	eax, esi
 db 08Bh,05Ch,024h,014h ; mov	ebx, dword ptr [esp + 0x14]
 db 08Bh,07Ch,024h,010h ; mov	edi, dword ptr [esp + 0x10]
 db 08Bh,044h,024h,00Ch ; mov	eax, dword ptr [esp + 0xc]
 db 089h,05Ch,024h,014h ; mov	dword ptr [esp + 0x14], ebx
 db 089h,044h,024h,00Ch ; mov	dword ptr [esp + 0xc], eax
 db 075h,00Ah ; jne	0x7ee2 <vxgl_fuse_kernel+0x7ee2>
 db 07Ah,008h ; jp	0x7ee2 <vxgl_fuse_kernel+0x7ee2>
 db 0F3h,00Fh,010h,05Ch,024h,048h ; movss	xmm3, dword ptr [esp + 0x48]
 db 0EBh,017h ; jmp	0x7ef9 <vxgl_fuse_kernel+0x7ef9>
 db 0F3h,00Fh,010h,05Ch,024h,048h ; movss	xmm3, dword ptr [esp + 0x48]
 db 0F3h,00Fh,05Eh,0D9h ; divss	xmm3, xmm1
 db 00Fh,028h,0CBh ; movaps	xmm1, xmm3
 db 00Fh,0C6h,0CBh,000h ; shufps	xmm1, xmm3, 0x0
 db 00Fh,059h,0C1h ; mulps	xmm0, xmm1
 db 00Fh,028h,0D0h ; movaps	xmm2, xmm0
 db 08Bh,054h,024h,028h ; mov	edx, dword ptr [esp + 0x28]
 db 08Bh,074h,024h,050h ; mov	esi, dword ptr [esp + 0x50]
 db 089h,0F8h ; mov	eax, edi
 db 0C7h,044h,024h,04Ch,0FFh,0FFh,0FFh,0FFh ; mov	dword ptr [esp + 0x4c], 0xffffffff
 db 0E9h,033h,0FEh,0FFh,0FFh ; jmp	0x7d43 <vxgl_fuse_kernel+0x7d43>
 db 083h,0BCh,024h,098h,000h,000h,000h,002h ; cmp	dword ptr [esp + 0x98], 0x2
 db 072h,00Ah ; jb	0x7f24 <vxgl_fuse_kernel+0x7f24>
 db 083h,079h,024h,01Ch ; cmp	dword ptr [ecx + 0x24], 0x1c
 db 00Fh,084h,00Dh,083h,0FFh,0FFh ; je	0x231 <vxgl_fuse_kernel+0x231>
 db 08Bh,054h,024h,010h ; mov	edx, dword ptr [esp + 0x10]
 db 08Bh,05Ch,024h,054h ; mov	ebx, dword ptr [esp + 0x54]
 db 039h,054h,024h,03Ch ; cmp	dword ptr [esp + 0x3c], edx
 db 00Fh,086h,074h,018h,000h,000h ; jbe	0x97aa <vxgl_fuse_kernel+0x97aa>
 db 08Bh,044h,024h,058h ; mov	eax, dword ptr [esp + 0x58]
 db 08Bh,04Ch,024h,044h ; mov	ecx, dword ptr [esp + 0x44]
 db 08Bh,07Ch,024h,024h ; mov	edi, dword ptr [esp + 0x24]
 db 089h,074h,024h,02Ch ; mov	dword ptr [esp + 0x2c], esi
 db 08Bh,074h,024h,05Ch ; mov	esi, dword ptr [esp + 0x5c]
 db 0F3h,00Fh,010h,07Ch,024h,038h ; movss	xmm7, dword ptr [esp + 0x38]
 db 00Fh,0AFh,0C2h ; imul	eax, edx
 db 00Fh,0AFh,0CAh ; imul	ecx, edx
 db 00Fh,0AFh,0F2h ; imul	esi, edx
 db 00Fh,0AFh,0FAh ; imul	edi, edx
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 08Dh,044h,018h,00Ch ; lea	eax, [eax + ebx + 0xc]
 db 08Bh,05Ch,024h,014h ; mov	ebx, dword ptr [esp + 0x14]
 db 001h,04Ch,024h,020h ; add	dword ptr [esp + 0x20], ecx
 db 001h,074h,024h,040h ; add	dword ptr [esp + 0x40], esi
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 001h,0FBh ; add	ebx, edi
 db 08Bh,07Ch,024h,020h ; mov	edi, dword ptr [esp + 0x20]
 db 089h,044h,024h,018h ; mov	dword ptr [esp + 0x18], eax
 db 0EBh,048h ; jmp	0x7fc7 <vxgl_fuse_kernel+0x7fc7>
 db 08Bh,04Ch,024h,040h ; mov	ecx, dword ptr [esp + 0x40]
 db 08Bh,009h ; mov	ecx, dword ptr [ecx]
 db 089h,00Ch,006h ; mov	dword ptr [esi + eax], ecx
 db 0C7h,044h,006h,004h,000h,000h,000h,000h ; mov	dword ptr [esi + eax + 0x4], 0x0
 db 08Bh,05Ch,024h,05Ch ; mov	ebx, dword ptr [esp + 0x5c]
 db 08Bh,04Ch,024h,010h ; mov	ecx, dword ptr [esp + 0x10]
 db 08Bh,044h,024h,018h ; mov	eax, dword ptr [esp + 0x18]
 db 003h,074h,024h,064h ; add	esi, dword ptr [esp + 0x64]
 db 003h,07Ch,024h,044h ; add	edi, dword ptr [esp + 0x44]
 db 001h,05Ch,024h,040h ; add	dword ptr [esp + 0x40], ebx
 db 08Bh,05Ch,024h,014h ; mov	ebx, dword ptr [esp + 0x14]
 db 041h ; inc	ecx
 db 003h,044h,024h,058h ; add	eax, dword ptr [esp + 0x58]
 db 003h,05Ch,024h,024h ; add	ebx, dword ptr [esp + 0x24]
 db 089h,044h,024h,018h ; mov	dword ptr [esp + 0x18], eax
 db 089h,04Ch,024h,010h ; mov	dword ptr [esp + 0x10], ecx
 db 039h,04Ch,024h,03Ch ; cmp	dword ptr [esp + 0x3c], ecx
 db 00Fh,084h,0E3h,017h,000h,000h ; je	0x97aa <vxgl_fuse_kernel+0x97aa>
 db 08Bh,044h,024h,02Ch ; mov	eax, dword ptr [esp + 0x2c]
 db 089h,074h,024h,00Ch ; mov	dword ptr [esp + 0xc], esi
 db 089h,07Ch,024h,020h ; mov	dword ptr [esp + 0x20], edi
 db 089h,05Ch,024h,014h ; mov	dword ptr [esp + 0x14], ebx
 db 083h,0F8h,004h ; cmp	eax, 0x4
 db 074h,027h ; je	0x8003 <vxgl_fuse_kernel+0x8003>
 db 085h,0C0h ; test	eax, eax
 db 00Fh,085h,0F9h,000h,000h,000h ; jne	0x80dd <vxgl_fuse_kernel+0x80dd>
 db 00Fh,0B7h,043h,001h ; movzx	eax, word ptr [ebx + 0x1]
 db 00Fh,0B6h,033h ; movzx	esi, byte ptr [ebx]
 db 00Fh,0B6h,04Bh,003h ; movzx	ecx, byte ptr [ebx + 0x3]
 db 066h,0C1h,0C0h,008h ; rol	ax, 0x8
 db 0C1h,0E6h,010h ; shl	esi, 0x10
 db 0C1h,0E1h,018h ; shl	ecx, 0x18
 db 00Fh,0B7h,0C0h ; movzx	eax, ax
 db 009h,0C6h ; or	esi, eax
 db 0E9h,090h,001h,000h,000h ; jmp	0x8193 <vxgl_fuse_kernel+0x8193>
 db 0F3h,00Fh,010h,04Bh,008h ; movss	xmm1, dword ptr [ebx + 0x8]
 db 00Fh,028h,0D7h ; movaps	xmm2, xmm7
 db 0F3h,00Fh,010h,05Bh,004h ; movss	xmm3, dword ptr [ebx + 0x4]
 db 00Fh,028h,0EFh ; movaps	xmm5, xmm7
 db 0F3h,00Fh,010h,074h,024h,030h ; movss	xmm6, dword ptr [esp + 0x30]
 db 0F3h,00Fh,010h,003h ; movss	xmm0, dword ptr [ebx]
 db 00Fh,028h,0E7h ; movaps	xmm4, xmm7
 db 0BAh,0FFh,000h,000h,000h ; mov	edx, 0xff
 db 0F3h,00Fh,059h,0D1h ; mulss	xmm2, xmm1
 db 0F3h,00Fh,059h,0EBh ; mulss	xmm5, xmm3
 db 0F3h,00Fh,059h,0E0h ; mulss	xmm4, xmm0
 db 066h,00Fh,07Eh,0CEh ; movd	esi, xmm1
 db 0F3h,00Fh,010h,04Bh,00Ch ; movss	xmm1, dword ptr [ebx + 0xc]
 db 066h,00Fh,07Eh,0D9h ; movd	ecx, xmm3
 db 081h,0FEh,000h,000h,07Fh,03Fh ; cmp	esi, 0x3f7f0000
 db 0F3h,00Fh,058h,0D6h ; addss	xmm2, xmm6
 db 0F3h,00Fh,058h,0EEh ; addss	xmm5, xmm6
 db 0F3h,00Fh,058h,0E6h ; addss	xmm4, xmm6
 db 066h,00Fh,07Eh,0D0h ; movd	eax, xmm2
 db 00Fh,028h,0D7h ; movaps	xmm2, xmm7
 db 066h,00Fh,07Eh,0EFh ; movd	edi, xmm5
 db 066h,00Fh,07Eh,0E3h ; movd	ebx, xmm4
 db 0F3h,00Fh,059h,0D1h ; mulss	xmm2, xmm1
 db 00Fh,0B6h,0C0h ; movzx	eax, al
 db 00Fh,04Dh,0C2h ; cmovge	eax, edx
 db 085h,0F6h ; test	esi, esi
 db 0BEh,000h,000h,000h,000h ; mov	esi, 0x0
 db 0BAh,000h,0FFh,000h,000h ; mov	edx, 0xff00
 db 00Fh,048h,0C6h ; cmovs	eax, esi
 db 0C1h,0E7h,008h ; shl	edi, 0x8
 db 0F3h,00Fh,058h,0D6h ; addss	xmm2, xmm6
 db 081h,0F9h,000h,000h,07Fh,03Fh ; cmp	ecx, 0x3f7f0000
 db 00Fh,0B7h,0FFh ; movzx	edi, di
 db 00Fh,04Dh,0FAh ; cmovge	edi, edx
 db 085h,0C9h ; test	ecx, ecx
 db 066h,00Fh,07Eh,0C2h ; movd	edx, xmm0
 db 00Fh,048h,0FEh ; cmovs	edi, esi
 db 00Fh,0B6h,0F3h ; movzx	esi, bl
 db 0BBh,000h,000h,000h,000h ; mov	ebx, 0x0
 db 009h,0C7h ; or	edi, eax
 db 0C1h,0E6h,010h ; shl	esi, 0x10
 db 0B8h,000h,000h,0FFh,000h ; mov	eax, 0xff0000
 db 081h,0FAh,000h,000h,07Fh,03Fh ; cmp	edx, 0x3f7f0000
 db 066h,00Fh,07Eh,0D1h ; movd	ecx, xmm2
 db 00Fh,04Dh,0F0h ; cmovge	esi, eax
 db 085h,0D2h ; test	edx, edx
 db 066h,00Fh,07Eh,0C8h ; movd	eax, xmm1
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 00Fh,048h,0F3h ; cmovs	esi, ebx
 db 031h,0DBh ; xor	ebx, ebx
 db 009h,0FEh ; or	esi, edi
 db 0C1h,0E1h,018h ; shl	ecx, 0x18
 db 0BFh,000h,000h,000h,0FFh ; mov	edi, 0xff000000
 db 03Dh,000h,000h,07Fh,03Fh ; cmp	eax, 0x3f7f0000
 db 00Fh,04Dh,0CFh ; cmovge	ecx, edi
 db 085h,0C0h ; test	eax, eax
 db 00Fh,048h,0CBh ; cmovs	ecx, ebx
 db 0E9h,0B6h,000h,000h,000h ; jmp	0x8193 <vxgl_fuse_kernel+0x8193>
 db 0F3h,00Fh,010h,06Ch,024h,038h ; movss	xmm5, dword ptr [esp + 0x38]
 db 066h,00Fh,06Eh,043h,008h ; movd	xmm0, dword ptr [ebx + 0x8]
 db 066h,00Fh,06Eh,05Bh,004h ; movd	xmm3, dword ptr [ebx + 0x4]
 db 0F3h,00Fh,010h,074h,024h,030h ; movss	xmm6, dword ptr [esp + 0x30]
 db 0F3h,00Fh,010h,013h ; movss	xmm2, dword ptr [ebx]
 db 00Fh,028h,0CDh ; movaps	xmm1, xmm5
 db 00Fh,028h,0E5h ; movaps	xmm4, xmm5
 db 0F3h,00Fh,059h,0EAh ; mulss	xmm5, xmm2
 db 066h,00Fh,07Eh,0C0h ; movd	eax, xmm0
 db 066h,00Fh,07Eh,0DBh ; movd	ebx, xmm3
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 0F3h,00Fh,059h,0E3h ; mulss	xmm4, xmm3
 db 089h,084h,024h,0A0h,000h,000h,000h ; mov	dword ptr [esp + 0xa0], eax
 db 0F3h,00Fh,058h,0EEh ; addss	xmm5, xmm6
 db 0F3h,00Fh,058h,0CEh ; addss	xmm1, xmm6
 db 0F3h,00Fh,058h,0E6h ; addss	xmm4, xmm6
 db 066h,00Fh,07Eh,0EEh ; movd	esi, xmm5
 db 066h,00Fh,07Eh,0C9h ; movd	ecx, xmm1
 db 066h,00Fh,07Eh,0E2h ; movd	edx, xmm4
 db 00Fh,0B6h,0C9h ; movzx	ecx, cl
 db 081h,0C9h,000h,000h,000h,0FFh ; or	ecx, 0xff000000
 db 03Dh,000h,000h,07Fh,03Fh ; cmp	eax, 0x3f7f0000
 db 0B8h,0FFh,000h,000h,0FFh ; mov	eax, 0xff0000ff
 db 00Fh,04Dh,0C8h ; cmovge	ecx, eax
 db 0C1h,0E2h,008h ; shl	edx, 0x8
 db 0B8h,000h,0FFh,000h,000h ; mov	eax, 0xff00
 db 00Fh,0B7h,0FAh ; movzx	edi, dx
 db 081h,0FBh,000h,000h,07Fh,03Fh ; cmp	ebx, 0x3f7f0000
 db 066h,00Fh,07Eh,0D2h ; movd	edx, xmm2
 db 00Fh,04Dh,0F8h ; cmovge	edi, eax
 db 085h,0DBh ; test	ebx, ebx
 db 0BBh,000h,000h,000h,000h ; mov	ebx, 0x0
 db 0B8h,000h,000h,0FFh,000h ; mov	eax, 0xff0000
 db 00Fh,048h,0FBh ; cmovs	edi, ebx
 db 0C1h,0E6h,010h ; shl	esi, 0x10
 db 081h,0FAh,000h,000h,07Fh,03Fh ; cmp	edx, 0x3f7f0000
 db 00Fh,04Dh,0F0h ; cmovge	esi, eax
 db 085h,0D2h ; test	edx, edx
 db 0B8h,000h,000h,000h,0FFh ; mov	eax, 0xff000000
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 00Fh,048h,0F3h ; cmovs	esi, ebx
 db 083h,0BCh,024h,0A0h,000h,000h,000h,000h ; cmp	dword ptr [esp + 0xa0], 0x0
 db 00Fh,048h,0C8h ; cmovs	ecx, eax
 db 009h,0F9h ; or	ecx, edi
 db 009h,0F1h ; or	ecx, esi
 db 08Bh,074h,024h,010h ; mov	esi, dword ptr [esp + 0x10]
 db 083h,07Ch,024h,050h,000h ; cmp	dword ptr [esp + 0x50], 0x0
 db 00Fh,084h,0BBh,000h,000h,000h ; je	0x825f <vxgl_fuse_kernel+0x825f>
 db 08Bh,082h,080h,000h,000h,000h ; mov	eax, dword ptr [edx + 0x80]
 db 0F3h,00Fh,010h,06Ch,024h,038h ; movss	xmm5, dword ptr [esp + 0x38]
 db 0F3h,00Fh,010h,074h,024h,030h ; movss	xmm6, dword ptr [esp + 0x30]
 db 0BBh,0FFh,000h,000h,000h ; mov	ebx, 0xff
 db 00Fh,0AFh,0C6h ; imul	eax, esi
 db 08Bh,072h,07Ch ; mov	esi, dword ptr [edx + 0x7c]
 db 00Fh,028h,0CDh ; movaps	xmm1, xmm5
 db 00Fh,028h,0E5h ; movaps	xmm4, xmm5
 db 0F3h,00Fh,010h,044h,006h,008h ; movss	xmm0, dword ptr [esi + eax + 0x8]
 db 0F3h,00Fh,010h,05Ch,006h,004h ; movss	xmm3, dword ptr [esi + eax + 0x4]
 db 0F3h,00Fh,010h,014h,006h ; movss	xmm2, dword ptr [esi + eax]
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 0F3h,00Fh,059h,0E3h ; mulss	xmm4, xmm3
 db 0F3h,00Fh,059h,0EAh ; mulss	xmm5, xmm2
 db 066h,00Fh,07Eh,0C2h ; movd	edx, xmm0
 db 081h,0FAh,000h,000h,07Fh,03Fh ; cmp	edx, 0x3f7f0000
 db 0F3h,00Fh,058h,0CEh ; addss	xmm1, xmm6
 db 0F3h,00Fh,058h,0E6h ; addss	xmm4, xmm6
 db 0F3h,00Fh,058h,0EEh ; addss	xmm5, xmm6
 db 066h,00Fh,07Eh,0C8h ; movd	eax, xmm1
 db 066h,00Fh,07Eh,0E7h ; movd	edi, xmm4
 db 00Fh,0B6h,0F0h ; movzx	esi, al
 db 066h,00Fh,07Eh,0D8h ; movd	eax, xmm3
 db 00Fh,04Dh,0F3h ; cmovge	esi, ebx
 db 085h,0D2h ; test	edx, edx
 db 0BAh,000h,000h,000h,000h ; mov	edx, 0x0
 db 0BBh,000h,0FFh,000h,000h ; mov	ebx, 0xff00
 db 00Fh,048h,0F2h ; cmovs	esi, edx
 db 0C1h,0E7h,008h ; shl	edi, 0x8
 db 066h,00Fh,07Eh,0EAh ; movd	edx, xmm5
 db 03Dh,000h,000h,07Fh,03Fh ; cmp	eax, 0x3f7f0000
 db 00Fh,0B7h,0FFh ; movzx	edi, di
 db 00Fh,04Dh,0FBh ; cmovge	edi, ebx
 db 085h,0C0h ; test	eax, eax
 db 0B8h,000h,000h,000h,000h ; mov	eax, 0x0
 db 066h,00Fh,07Eh,0D3h ; movd	ebx, xmm2
 db 00Fh,048h,0F8h ; cmovs	edi, eax
 db 00Fh,0B6h,0C2h ; movzx	eax, dl
 db 0BAh,000h,000h,0FFh,000h ; mov	edx, 0xff0000
 db 009h,0F7h ; or	edi, esi
 db 0C1h,0E0h,010h ; shl	eax, 0x10
 db 0BEh,000h,000h,000h,000h ; mov	esi, 0x0
 db 081h,0FBh,000h,000h,07Fh,03Fh ; cmp	ebx, 0x3f7f0000
 db 00Fh,04Dh,0C2h ; cmovge	eax, edx
 db 085h,0DBh ; test	ebx, ebx
 db 00Fh,048h,0C6h ; cmovs	eax, esi
 db 009h,0F8h ; or	eax, edi
 db 0EBh,002h ; jmp	0x8261 <vxgl_fuse_kernel+0x8261>
 db 031h,0C0h ; xor	eax, eax
 db 08Bh,05Ch,024h,018h ; mov	ebx, dword ptr [esp + 0x18]
 db 08Bh,094h,024h,0DCh,000h,000h,000h ; mov	edx, dword ptr [esp + 0xdc]
 db 08Bh,07Ch,024h,020h ; mov	edi, dword ptr [esp + 0x20]
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 0F3h,00Fh,010h,043h,0F4h ; movss	xmm0, dword ptr [ebx - 0xc]
 db 083h,0FAh,004h ; cmp	edx, 0x4
 db 0F3h,00Fh,059h,084h,024h,030h,001h,000h,000h ; mulss	xmm0, dword ptr [esp + 0x130]
 db 0F3h,00Fh,058h,084h,024h,010h,001h,000h,000h ; addss	xmm0, dword ptr [esp + 0x110]
 db 0F3h,00Fh,011h,006h ; movss	dword ptr [esi], xmm0
 db 072h,03Eh ; jb	0x82d2 <vxgl_fuse_kernel+0x82d2>
 db 0F3h,00Fh,010h,043h,0F8h ; movss	xmm0, dword ptr [ebx - 0x8]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,059h,084h,024h,0F0h,000h,000h,000h ; mulss	xmm0, dword ptr [esp + 0xf0]
 db 0F3h,00Fh,058h,084h,024h,0B0h,000h,000h,000h ; addss	xmm0, dword ptr [esp + 0xb0]
 db 0F3h,00Fh,011h,046h,004h ; movss	dword ptr [esi + 0x4], xmm0
 db 0F3h,00Fh,010h,043h,0FCh ; movss	xmm0, dword ptr [ebx - 0x4]
 db 0F3h,00Fh,059h,084h,024h,0E0h,000h,000h,000h ; mulss	xmm0, dword ptr [esp + 0xe0]
 db 0F3h,00Fh,058h,044h,024h,070h ; addss	xmm0, dword ptr [esp + 0x70]
 db 0F3h,00Fh,011h,046h,008h ; movss	dword ptr [esi + 0x8], xmm0
 db 0F3h,00Fh,010h,003h ; movss	xmm0, dword ptr [ebx]
 db 0EBh,06Ch ; jmp	0x833e <vxgl_fuse_kernel+0x833e>
 db 083h,0FAh,001h ; cmp	edx, 0x1
 db 076h,047h ; jbe	0x831e <vxgl_fuse_kernel+0x831e>
 db 08Bh,05Ch,024h,018h ; mov	ebx, dword ptr [esp + 0x18]
 db 083h,0FAh,003h ; cmp	edx, 0x3
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,010h,043h,0F8h ; movss	xmm0, dword ptr [ebx - 0x8]
 db 0F3h,00Fh,059h,084h,024h,0F0h,000h,000h,000h ; mulss	xmm0, dword ptr [esp + 0xf0]
 db 0F3h,00Fh,058h,084h,024h,0B0h,000h,000h,000h ; addss	xmm0, dword ptr [esp + 0xb0]
 db 0F3h,00Fh,011h,046h,004h ; movss	dword ptr [esi + 0x4], xmm0
 db 00Fh,028h,044h,024h,070h ; movaps	xmm0, xmmword ptr [esp + 0x70]
 db 075h,02Fh ; jne	0x8333 <vxgl_fuse_kernel+0x8333>
 db 08Bh,05Ch,024h,018h ; mov	ebx, dword ptr [esp + 0x18]
 db 0F3h,00Fh,010h,043h,0FCh ; movss	xmm0, dword ptr [ebx - 0x4]
 db 0F3h,00Fh,059h,084h,024h,0E0h,000h,000h,000h ; mulss	xmm0, dword ptr [esp + 0xe0]
 db 0F3h,00Fh,058h,044h,024h,070h ; addss	xmm0, dword ptr [esp + 0x70]
 db 0EBh,015h ; jmp	0x8333 <vxgl_fuse_kernel+0x8333>
 db 00Fh,028h,084h,024h,0B0h,000h,000h,000h ; movaps	xmm0, xmmword ptr [esp + 0xb0]
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,011h,046h,004h ; movss	dword ptr [esi + 0x4], xmm0
 db 00Fh,028h,044h,024h,070h ; movaps	xmm0, xmmword ptr [esp + 0x70]
 db 0F3h,00Fh,011h,046h,008h ; movss	dword ptr [esi + 0x8], xmm0
 db 0F3h,00Fh,010h,044h,024h,048h ; movss	xmm0, dword ptr [esp + 0x48]
 db 083h,07Ch,024h,050h,000h ; cmp	dword ptr [esp + 0x50], 0x0
 db 0F3h,00Fh,011h,046h,00Ch ; movss	dword ptr [esi + 0xc], xmm0
 db 089h,04Eh,010h ; mov	dword ptr [esi + 0x10], ecx
 db 074h,06Ch ; je	0x83b9 <vxgl_fuse_kernel+0x83b9>
 db 083h,07Ch,024h,060h,000h ; cmp	dword ptr [esp + 0x60], 0x0
 db 00Fh,084h,0EEh,000h,000h,000h ; je	0x8446 <vxgl_fuse_kernel+0x8446>
 db 08Bh,08Ah,0A8h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xa8]
 db 08Bh,0B2h,0A4h,000h,000h,000h ; mov	esi, dword ptr [edx + 0xa4]
 db 00Fh,0AFh,04Ch,024h,010h ; imul	ecx, dword ptr [esp + 0x10]
 db 083h,0BAh,0A0h,000h,000h,000h,000h ; cmp	dword ptr [edx + 0xa0], 0x0
 db 00Fh,084h,0ECh,000h,000h,000h ; je	0x8462 <vxgl_fuse_kernel+0x8462>
 db 08Dh,01Ah ; lea	ebx, [edx]
 db 0F3h,00Fh,010h,00Ch,00Eh ; movss	xmm1, dword ptr [esi + ecx]
 db 0F3h,00Fh,010h,044h,00Eh,004h ; movss	xmm0, dword ptr [esi + ecx + 0x4]
 db 089h,0FAh ; mov	edx, edi
 db 0F3h,00Fh,059h,08Bh,0B0h,000h,000h,000h ; mulss	xmm1, dword ptr [ebx + 0xb0]
 db 0F3h,00Fh,059h,083h,0B4h,000h,000h,000h ; mulss	xmm0, dword ptr [ebx + 0xb4]
 db 08Bh,0BBh,0ACh,000h,000h,000h ; mov	edi, dword ptr [ebx + 0xac]
 db 083h,0FFh,003h ; cmp	edi, 0x3
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 00Fh,084h,0CBh,000h,000h,000h ; je	0x8473 <vxgl_fuse_kernel+0x8473>
 db 083h,0FFh,002h ; cmp	edi, 0x2
 db 00Fh,085h,0E5h,000h,000h,000h ; jne	0x8496 <vxgl_fuse_kernel+0x8496>
 db 08Bh,04Dh,008h ; mov	ecx, dword ptr [ebp + 0x8]
 db 0E9h,0CFh,000h,000h,000h ; jmp	0x8488 <vxgl_fuse_kernel+0x8488>
 db 083h,07Ch,024h,060h,000h ; cmp	dword ptr [esp + 0x60], 0x0
 db 00Fh,084h,0F4h,001h,000h,000h ; je	0x85b8 <vxgl_fuse_kernel+0x85b8>
 db 08Bh,082h,0A8h,000h,000h,000h ; mov	eax, dword ptr [edx + 0xa8]
 db 08Bh,08Ah,0A4h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xa4]
 db 00Fh,0AFh,044h,024h,010h ; imul	eax, dword ptr [esp + 0x10]
 db 083h,0BAh,0A0h,000h,000h,000h,000h ; cmp	dword ptr [edx + 0xa0], 0x0
 db 00Fh,084h,087h,000h,000h,000h ; je	0x8469 <vxgl_fuse_kernel+0x8469>
 db 0F3h,00Fh,010h,00Ch,001h ; movss	xmm1, dword ptr [ecx + eax]
 db 0F3h,00Fh,010h,044h,001h,004h ; movss	xmm0, dword ptr [ecx + eax + 0x4]
 db 08Bh,0B2h,0ACh,000h,000h,000h ; mov	esi, dword ptr [edx + 0xac]
 db 0F3h,00Fh,059h,08Ah,0B0h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb0]
 db 0F3h,00Fh,059h,082h,0B4h,000h,000h,000h ; mulss	xmm0, dword ptr [edx + 0xb4]
 db 083h,0FEh,003h ; cmp	esi, 0x3
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 00Fh,084h,011h,002h,000h,000h ; je	0x8621 <vxgl_fuse_kernel+0x8621>
 db 083h,0FEh,002h ; cmp	esi, 0x2
 db 00Fh,084h,01Ah,002h,000h,000h ; je	0x8633 <vxgl_fuse_kernel+0x8633>
 db 0F3h,00Fh,010h,04Ch,001h,008h ; movss	xmm1, dword ptr [ecx + eax + 0x8]
 db 0F3h,00Fh,010h,054h,001h,00Ch ; movss	xmm2, dword ptr [ecx + eax + 0xc]
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 0F3h,00Fh,059h,08Ah,0B8h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb8]
 db 0F3h,00Fh,059h,092h,0BCh,000h,000h,000h ; mulss	xmm2, dword ptr [edx + 0xbc]
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,058h,0C2h ; addss	xmm0, xmm2
 db 0E9h,0F9h,001h,000h,000h ; jmp	0x863f <vxgl_fuse_kernel+0x863f>
 db 088h,046h,014h ; mov	byte ptr [esi + 0x14], al
 db 088h,066h,015h ; mov	byte ptr [esi + 0x15], ah
 db 0C1h,0E8h,010h ; shr	eax, 0x10
 db 088h,046h,016h ; mov	byte ptr [esi + 0x16], al
 db 083h,07Ch,024h,028h,000h ; cmp	dword ptr [esp + 0x28], 0x0
 db 00Fh,085h,066h,001h,000h,000h ; jne	0x85c3 <vxgl_fuse_kernel+0x85c3>
 db 0E9h,02Eh,0FBh,0FFh,0FFh ; jmp	0x7f90 <vxgl_fuse_kernel+0x7f90>
 db 0F3h,00Fh,010h,004h,00Eh ; movss	xmm0, dword ptr [esi + ecx]
 db 0EBh,058h ; jmp	0x84c1 <vxgl_fuse_kernel+0x84c1>
 db 0F3h,00Fh,010h,004h,001h ; movss	xmm0, dword ptr [ecx + eax]
 db 0E9h,0CCh,001h,000h,000h ; jmp	0x863f <vxgl_fuse_kernel+0x863f>
 db 0F3h,00Fh,010h,04Ch,00Eh,008h ; movss	xmm1, dword ptr [esi + ecx + 0x8]
 db 08Bh,04Dh,008h ; mov	ecx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,059h,089h,0B8h,000h,000h,000h ; mulss	xmm1, dword ptr [ecx + 0xb8]
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,058h,081h,0BCh,000h,000h,000h ; addss	xmm0, dword ptr [ecx + 0xbc]
 db 089h,0D7h ; mov	edi, edx
 db 089h,0CAh ; mov	edx, ecx
 db 0EBh,02Bh ; jmp	0x84c1 <vxgl_fuse_kernel+0x84c1>
 db 0F3h,00Fh,010h,04Ch,00Eh,008h ; movss	xmm1, dword ptr [esi + ecx + 0x8]
 db 08Bh,05Dh,008h ; mov	ebx, dword ptr [ebp + 0x8]
 db 0F3h,00Fh,010h,054h,00Eh,00Ch ; movss	xmm2, dword ptr [esi + ecx + 0xc]
 db 089h,0D7h ; mov	edi, edx
 db 0F3h,00Fh,059h,08Bh,0B8h,000h,000h,000h ; mulss	xmm1, dword ptr [ebx + 0xb8]
 db 0F3h,00Fh,059h,093h,0BCh,000h,000h,000h ; mulss	xmm2, dword ptr [ebx + 0xbc]
 db 089h,0DAh ; mov	edx, ebx
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,058h,0C2h ; addss	xmm0, xmm2
 db 0F3h,00Fh,010h,08Ah,03Ch,006h,000h,000h ; movss	xmm1, dword ptr [edx + 0x63c]
 db 08Bh,08Ah,09Ch,000h,000h,000h ; mov	ecx, dword ptr [edx + 0x9c]
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 083h,0F9h,002h ; cmp	ecx, 0x2
 db 00Fh,054h,0C8h ; andps	xmm1, xmm0
 db 074h,034h ; je	0x850f <vxgl_fuse_kernel+0x850f>
 db 083h,0F9h,001h ; cmp	ecx, 0x1
 db 075h,039h ; jne	0x8519 <vxgl_fuse_kernel+0x8519>
 db 0F3h,00Fh,010h,092h,0C0h,000h,000h,000h ; movss	xmm2, dword ptr [edx + 0xc0]
 db 0F3h,00Fh,010h,082h,034h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x634]
 db 0F3h,00Fh,05Ch,0D1h ; subss	xmm2, xmm1
 db 0F3h,00Fh,059h,092h,0C4h,000h,000h,000h ; mulss	xmm2, dword ptr [edx + 0xc4]
 db 00Fh,02Eh,0C2h ; ucomiss	xmm0, xmm2
 db 077h,07Ch ; ja	0x857d <vxgl_fuse_kernel+0x857d>
 db 08Bh,04Ch,024h,01Ch ; mov	ecx, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,001h ; movss	xmm0, dword ptr [ecx]
 db 0F3h,00Fh,05Dh,0C2h ; minss	xmm0, xmm2
 db 0EBh,06Eh ; jmp	0x857d <vxgl_fuse_kernel+0x857d>
 db 0F3h,00Fh,010h,082h,0C4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xc4]
 db 0EBh,00Ch ; jmp	0x8525 <vxgl_fuse_kernel+0x8525>
 db 0F3h,00Fh,010h,082h,0C4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xc4]
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 00Fh,057h,0C0h ; xorps	xmm0, xmm0
 db 0F3h,00Fh,05Ah,0C1h ; cvtss2sd	xmm0, xmm1
 db 0F2h,00Fh,059h,082h,040h,006h,000h,000h ; mulsd	xmm0, qword ptr [edx + 0x640]
 db 00Fh,057h,0C9h ; xorps	xmm1, xmm1
 db 0F2h,00Fh,05Ah,0C8h ; cvtsd2ss	xmm1, xmm0
 db 0F3h,00Fh,02Ch,0C9h ; cvttss2si	ecx, xmm1
 db 081h,0F9h,0FFh,000h,000h,000h ; cmp	ecx, 0xff
 db 072h,00Ah ; jb	0x8555 <vxgl_fuse_kernel+0x8555>
 db 0F3h,00Fh,010h,082h,030h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x630]
 db 0EBh,028h ; jmp	0x857d <vxgl_fuse_kernel+0x857d>
 db 00Fh,057h,0D2h ; xorps	xmm2, xmm2
 db 0F3h,00Fh,02Ah,0D1h ; cvtsi2ss	xmm2, ecx
 db 08Bh,092h,0C8h,000h,000h,000h ; mov	edx, dword ptr [edx + 0xc8]
 db 0F3h,00Fh,010h,01Ch,08Ah ; movss	xmm3, dword ptr [edx + 4*ecx]
 db 0F3h,00Fh,010h,044h,08Ah,004h ; movss	xmm0, dword ptr [edx + 4*ecx + 0x4]
 db 0F3h,00Fh,05Ch,0C3h ; subss	xmm0, xmm3
 db 0F3h,00Fh,05Ch,0CAh ; subss	xmm1, xmm2
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,058h,0C3h ; addss	xmm0, xmm3
 db 0F3h,00Fh,010h,04Ch,024h,038h ; movss	xmm1, dword ptr [esp + 0x38]
 db 066h,00Fh,07Eh,0C2h ; movd	edx, xmm0
 db 0BBh,000h,000h,000h,0FFh ; mov	ebx, 0xff000000
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 0F3h,00Fh,058h,04Ch,024h,030h ; addss	xmm1, dword ptr [esp + 0x30]
 db 066h,00Fh,07Eh,0C9h ; movd	ecx, xmm1
 db 0C1h,0E1h,018h ; shl	ecx, 0x18
 db 081h,0FAh,000h,000h,07Fh,03Fh ; cmp	edx, 0x3f7f0000
 db 00Fh,04Dh,0CBh ; cmovge	ecx, ebx
 db 085h,0D2h ; test	edx, edx
 db 0BAh,000h,000h,000h,000h ; mov	edx, 0x0
 db 00Fh,048h,0CAh ; cmovs	ecx, edx
 db 08Bh,055h,008h ; mov	edx, dword ptr [ebp + 0x8]
 db 009h,0C1h ; or	ecx, eax
 db 089h,04Eh,014h ; mov	dword ptr [esi + 0x14], ecx
 db 083h,07Ch,024h,028h,000h ; cmp	dword ptr [esp + 0x28], 0x0
 db 00Fh,084h,0CDh,0F9h,0FFh,0FFh ; je	0x7f90 <vxgl_fuse_kernel+0x7f90>
 db 083h,0BCh,024h,09Ch,000h,000h,000h,002h ; cmp	dword ptr [esp + 0x9c], 0x2
 db 08Bh,042h,020h ; mov	eax, dword ptr [edx + 0x20]
 db 072h,016h ; jb	0x85e6 <vxgl_fuse_kernel+0x85e6>
 db 0F2h,00Fh,010h,007h ; movsd	xmm0, qword ptr [edi]
 db 0F2h,00Fh,011h,004h,006h ; movsd	qword ptr [esi + eax], xmm0
 db 083h,07Ch,024h,028h,001h ; cmp	dword ptr [esp + 0x28], 0x1
 db 00Fh,084h,0ACh,0F9h,0FFh,0FFh ; je	0x7f90 <vxgl_fuse_kernel+0x7f90>
 db 0EBh,018h ; jmp	0x85fe <vxgl_fuse_kernel+0x85fe>
 db 08Bh,00Fh ; mov	ecx, dword ptr [edi]
 db 089h,00Ch,006h ; mov	dword ptr [esi + eax], ecx
 db 0C7h,044h,006h,004h,000h,000h,000h,000h ; mov	dword ptr [esi + eax + 0x4], 0x0
 db 083h,07Ch,024h,028h,001h ; cmp	dword ptr [esp + 0x28], 0x1
 db 00Fh,084h,092h,0F9h,0FFh,0FFh ; je	0x7f90 <vxgl_fuse_kernel+0x7f90>
 db 083h,0BCh,024h,098h,000h,000h,000h,002h ; cmp	dword ptr [esp + 0x98], 0x2
 db 08Bh,042h,024h ; mov	eax, dword ptr [edx + 0x24]
 db 00Fh,082h,070h,0F9h,0FFh,0FFh ; jb	0x7f7f <vxgl_fuse_kernel+0x7f7f>
 db 08Bh,04Ch,024h,040h ; mov	ecx, dword ptr [esp + 0x40]
 db 0F2h,00Fh,010h,001h ; movsd	xmm0, qword ptr [ecx]
 db 0F2h,00Fh,011h,004h,006h ; movsd	qword ptr [esi + eax], xmm0
 db 0E9h,06Fh,0F9h,0FFh,0FFh ; jmp	0x7f90 <vxgl_fuse_kernel+0x7f90>
 db 0F3h,00Fh,010h,04Ch,001h,008h ; movss	xmm1, dword ptr [ecx + eax + 0x8]
 db 0F3h,00Fh,059h,08Ah,0B8h,000h,000h,000h ; mulss	xmm1, dword ptr [edx + 0xb8]
 db 0F3h,00Fh,058h,0C1h ; addss	xmm0, xmm1
 db 0F3h,00Fh,058h,082h,0BCh,000h,000h,000h ; addss	xmm0, dword ptr [edx + 0xbc]
 db 08Bh,074h,024h,00Ch ; mov	esi, dword ptr [esp + 0xc]
 db 0F3h,00Fh,010h,08Ah,03Ch,006h,000h,000h ; movss	xmm1, dword ptr [edx + 0x63c]
 db 08Bh,082h,09Ch,000h,000h,000h ; mov	eax, dword ptr [edx + 0x9c]
 db 083h,0F8h,002h ; cmp	eax, 0x2
 db 00Fh,054h,0C8h ; andps	xmm1, xmm0
 db 074h,034h ; je	0x8689 <vxgl_fuse_kernel+0x8689>
 db 083h,0F8h,001h ; cmp	eax, 0x1
 db 075h,039h ; jne	0x8693 <vxgl_fuse_kernel+0x8693>
 db 0F3h,00Fh,010h,092h,0C0h,000h,000h,000h ; movss	xmm2, dword ptr [edx + 0xc0]
 db 0F3h,00Fh,010h,082h,034h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x634]
 db 0F3h,00Fh,05Ch,0D1h ; subss	xmm2, xmm1
 db 0F3h,00Fh,059h,092h,0C4h,000h,000h,000h ; mulss	xmm2, dword ptr [edx + 0xc4]
 db 00Fh,02Eh,0C2h ; ucomiss	xmm0, xmm2
 db 077h,07Bh ; ja	0x86f6 <vxgl_fuse_kernel+0x86f6>
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,000h ; movss	xmm0, dword ptr [eax]
 db 0F3h,00Fh,05Dh,0C2h ; minss	xmm0, xmm2
 db 0EBh,06Dh ; jmp	0x86f6 <vxgl_fuse_kernel+0x86f6>
 db 0F3h,00Fh,010h,082h,0C4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xc4]
 db 0EBh,00Ch ; jmp	0x869f <vxgl_fuse_kernel+0x869f>
 db 0F3h,00Fh,010h,082h,0C4h,000h,000h,000h ; movss	xmm0, dword ptr [edx + 0xc4]
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 00Fh,057h,0C0h ; xorps	xmm0, xmm0
 db 0F3h,00Fh,05Ah,0C1h ; cvtss2sd	xmm0, xmm1
 db 0F2h,00Fh,059h,082h,040h,006h,000h,000h ; mulsd	xmm0, qword ptr [edx + 0x640]
 db 00Fh,057h,0C9h ; xorps	xmm1, xmm1
 db 0F2h,00Fh,05Ah,0C8h ; cvtsd2ss	xmm1, xmm0
 db 0F3h,00Fh,02Ch,0C1h ; cvttss2si	eax, xmm1
 db 03Dh,0FFh,000h,000h,000h ; cmp	eax, 0xff
 db 072h,00Ah ; jb	0x86ce <vxgl_fuse_kernel+0x86ce>
 db 0F3h,00Fh,010h,082h,030h,006h,000h,000h ; movss	xmm0, dword ptr [edx + 0x630]
 db 0EBh,028h ; jmp	0x86f6 <vxgl_fuse_kernel+0x86f6>
 db 00Fh,057h,0D2h ; xorps	xmm2, xmm2
 db 0F3h,00Fh,02Ah,0D0h ; cvtsi2ss	xmm2, eax
 db 08Bh,08Ah,0C8h,000h,000h,000h ; mov	ecx, dword ptr [edx + 0xc8]
 db 0F3h,00Fh,010h,01Ch,081h ; movss	xmm3, dword ptr [ecx + 4*eax]
 db 0F3h,00Fh,010h,044h,081h,004h ; movss	xmm0, dword ptr [ecx + 4*eax + 0x4]
 db 0F3h,00Fh,05Ch,0C3h ; subss	xmm0, xmm3
 db 0F3h,00Fh,05Ch,0CAh ; subss	xmm1, xmm2
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 0F3h,00Fh,058h,0C3h ; addss	xmm0, xmm3
 db 0F3h,00Fh,010h,04Ch,024h,038h ; movss	xmm1, dword ptr [esp + 0x38]
 db 066h,00Fh,07Eh,0C1h ; movd	ecx, xmm0
 db 0BBh,0FFh,000h,000h,000h ; mov	ebx, 0xff
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 0F3h,00Fh,058h,04Ch,024h,030h ; addss	xmm1, dword ptr [esp + 0x30]
 db 081h,0F9h,000h,000h,07Fh,03Fh ; cmp	ecx, 0x3f7f0000
 db 066h,00Fh,07Eh,0C8h ; movd	eax, xmm1
 db 00Fh,04Dh,0C3h ; cmovge	eax, ebx
 db 085h,0C9h ; test	ecx, ecx
 db 0BBh,000h,000h,000h,000h ; mov	ebx, 0x0
 db 00Fh,048h,0C3h ; cmovs	eax, ebx
 db 088h,046h,017h ; mov	byte ptr [esi + 0x17], al
 db 083h,07Ch,024h,028h,000h ; cmp	dword ptr [esp + 0x28], 0x0
 db 00Fh,085h,08Fh,0FEh,0FFh,0FFh ; jne	0x85c3 <vxgl_fuse_kernel+0x85c3>
 db 0E9h,057h,0F8h,0FFh,0FFh ; jmp	0x7f90 <vxgl_fuse_kernel+0x7f90>
 db 08Bh,04Ch,024h,028h ; mov	ecx, dword ptr [esp + 0x28]
 db 085h,0C9h ; test	ecx, ecx
 db 00Fh,084h,075h,011h,000h,000h ; je	0x98ba <vxgl_fuse_kernel+0x98ba>
 db 083h,0F9h,001h ; cmp	ecx, 0x1
 db 00Fh,085h,018h,014h,000h,000h ; jne	0x9b66 <vxgl_fuse_kernel+0x9b66>
 db 08Bh,04Ch,024h,03Ch ; mov	ecx, dword ptr [esp + 0x3c]
 db 08Bh,074h,024h,010h ; mov	esi, dword ptr [esp + 0x10]
 db 029h,0F1h ; sub	ecx, esi
 db 00Fh,086h,04Ch,010h,000h,000h ; jbe	0x97aa <vxgl_fuse_kernel+0x97aa>
 db 089h,04Ch,024h,00Ch ; mov	dword ptr [esp + 0xc], ecx
 db 08Bh,04Ch,024h,058h ; mov	ecx, dword ptr [esp + 0x58]
 db 089h,0D7h ; mov	edi, edx
 db 089h,0DAh ; mov	edx, ebx
 db 089h,0F3h ; mov	ebx, esi
 db 0F3h,00Fh,010h,074h,024h,038h ; movss	xmm6, dword ptr [esp + 0x38]
 db 0F3h,00Fh,010h,07Ch,024h,030h ; movss	xmm7, dword ptr [esp + 0x30]
 db 00Fh,0AFh,0CEh ; imul	ecx, esi
 db 00Fh,0AFh,0FEh ; imul	edi, esi
 db 00Fh,0AFh,05Ch,024h,044h ; imul	ebx, dword ptr [esp + 0x44]
 db 08Bh,074h,024h,020h ; mov	esi, dword ptr [esp + 0x20]
 db 08Dh,054h,011h,00Ch ; lea	edx, [ecx + edx + 0xc]
 db 08Bh,04Ch,024h,014h ; mov	ecx, dword ptr [esp + 0x14]
 db 001h,0DEh ; add	esi, ebx
 db 08Dh,07Ch,00Fh,00Ch ; lea	edi, [edi + ecx + 0xc]
 db 08Bh,04Ch,024h,034h ; mov	ecx, dword ptr [esp + 0x34]
 db 08Dh,044h,008h,014h ; lea	eax, [eax + ecx + 0x14]
 db 0F3h,00Fh,010h,047h,0FCh ; movss	xmm0, dword ptr [edi - 0x4]
 db 00Fh,028h,0CEh ; movaps	xmm1, xmm6
 db 0F3h,00Fh,010h,062h,0F4h ; movss	xmm4, dword ptr [edx - 0xc]
 db 0F3h,00Fh,010h,05Fh,0F8h ; movss	xmm3, dword ptr [edi - 0x8]
 db 00Fh,028h,0EEh ; movaps	xmm5, xmm6
 db 00Fh,028h,0D6h ; movaps	xmm2, xmm6
 db 089h,054h,024h,01Ch ; mov	dword ptr [esp + 0x1c], edx
 db 089h,074h,024h,020h ; mov	dword ptr [esp + 0x20], esi
 db 0BEh,0FFh,000h,000h,000h ; mov	esi, 0xff
 db 089h,044h,024h,018h ; mov	dword ptr [esp + 0x18], eax
 db 089h,07Ch,024h,014h ; mov	dword ptr [esp + 0x14], edi
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 0F3h,00Fh,059h,0A4h,024h,030h,001h,000h,000h ; mulss	xmm4, dword ptr [esp + 0x130]
 db 0F3h,00Fh,059h,0EBh ; mulss	xmm5, xmm3
 db 066h,00Fh,07Eh,0C3h ; movd	ebx, xmm0
 db 0F3h,00Fh,010h,007h ; movss	xmm0, dword ptr [edi]
 db 0F3h,00Fh,058h,0A4h,024h,010h,001h,000h,000h ; addss	xmm4, dword ptr [esp + 0x110]
 db 081h,0FBh,000h,000h,07Fh,03Fh ; cmp	ebx, 0x3f7f0000
 db 0F3h,00Fh,058h,0CFh ; addss	xmm1, xmm7
 db 0F3h,00Fh,058h,0EFh ; addss	xmm5, xmm7
 db 066h,00Fh,07Eh,0C9h ; movd	ecx, xmm1
 db 0F3h,00Fh,010h,04Fh,0F4h ; movss	xmm1, dword ptr [edi - 0xc]
 db 0F3h,00Fh,011h,060h,0ECh ; movss	dword ptr [eax - 0x14], xmm4
 db 0B8h,000h,000h,000h,000h ; mov	eax, 0x0
 db 0BFh,000h,0FFh,000h,000h ; mov	edi, 0xff00
 db 0F3h,00Fh,059h,0D1h ; mulss	xmm2, xmm1
 db 00Fh,0B6h,0D1h ; movzx	edx, cl
 db 08Bh,04Ch,024h,01Ch ; mov	ecx, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,061h,0F8h ; movss	xmm4, dword ptr [ecx - 0x8]
 db 00Fh,04Dh,0D6h ; cmovge	edx, esi
 db 066h,00Fh,07Eh,0DEh ; movd	esi, xmm3
 db 00Fh,028h,0DEh ; movaps	xmm3, xmm6
 db 066h,00Fh,07Eh,0E9h ; movd	ecx, xmm5
 db 085h,0DBh ; test	ebx, ebx
 db 0F3h,00Fh,059h,0A4h,024h,0F0h,000h,000h,000h ; mulss	xmm4, dword ptr [esp + 0xf0]
 db 0F3h,00Fh,058h,0D7h ; addss	xmm2, xmm7
 db 0F3h,00Fh,059h,0D8h ; mulss	xmm3, xmm0
 db 00Fh,048h,0D0h ; cmovs	edx, eax
 db 08Bh,044h,024h,018h ; mov	eax, dword ptr [esp + 0x18]
 db 0F3h,00Fh,058h,0A4h,024h,0B0h,000h,000h,000h ; addss	xmm4, dword ptr [esp + 0xb0]
 db 0C1h,0E1h,008h ; shl	ecx, 0x8
 db 00Fh,0B7h,0D9h ; movzx	ebx, cx
 db 081h,0FEh,000h,000h,07Fh,03Fh ; cmp	esi, 0x3f7f0000
 db 0F3h,00Fh,058h,0DFh ; addss	xmm3, xmm7
 db 00Fh,04Dh,0DFh ; cmovge	ebx, edi
 db 085h,0F6h ; test	esi, esi
 db 08Bh,07Ch,024h,01Ch ; mov	edi, dword ptr [esp + 0x1c]
 db 0BEh,000h,000h,0FFh,000h ; mov	esi, 0xff0000
 db 066h,00Fh,07Eh,0D1h ; movd	ecx, xmm2
 db 0F3h,00Fh,011h,060h,0F0h ; movss	dword ptr [eax - 0x10], xmm4
 db 0B8h,000h,000h,000h,000h ; mov	eax, 0x0
 db 00Fh,048h,0D8h ; cmovs	ebx, eax
 db 066h,00Fh,07Eh,0C8h ; movd	eax, xmm1
 db 0F3h,00Fh,010h,04Fh,0FCh ; movss	xmm1, dword ptr [edi - 0x4]
 db 066h,00Fh,07Eh,0C7h ; movd	edi, xmm0
 db 00Fh,0B6h,0C9h ; movzx	ecx, cl
 db 009h,0D3h ; or	ebx, edx
 db 0F3h,00Fh,059h,08Ch,024h,0E0h,000h,000h,000h ; mulss	xmm1, dword ptr [esp + 0xe0]
 db 0C1h,0E1h,010h ; shl	ecx, 0x10
 db 066h,00Fh,07Eh,0DAh ; movd	edx, xmm3
 db 0F3h,00Fh,058h,04Ch,024h,070h ; addss	xmm1, dword ptr [esp + 0x70]
 db 03Dh,000h,000h,07Fh,03Fh ; cmp	eax, 0x3f7f0000
 db 00Fh,04Dh,0CEh ; cmovge	ecx, esi
 db 085h,0C0h ; test	eax, eax
 db 0B8h,000h,000h,000h,000h ; mov	eax, 0x0
 db 08Bh,074h,024h,020h ; mov	esi, dword ptr [esp + 0x20]
 db 00Fh,048h,0C8h ; cmovs	ecx, eax
 db 0C1h,0E2h,018h ; shl	edx, 0x18
 db 0B8h,000h,000h,000h,0FFh ; mov	eax, 0xff000000
 db 009h,0D9h ; or	ecx, ebx
 db 081h,0FFh,000h,000h,07Fh,03Fh ; cmp	edi, 0x3f7f0000
 db 00Fh,04Dh,0D0h ; cmovge	edx, eax
 db 085h,0FFh ; test	edi, edi
 db 0B8h,000h,000h,000h,000h ; mov	eax, 0x0
 db 08Bh,07Ch,024h,014h ; mov	edi, dword ptr [esp + 0x14]
 db 00Fh,048h,0D0h ; cmovs	edx, eax
 db 08Bh,044h,024h,018h ; mov	eax, dword ptr [esp + 0x18]
 db 003h,07Ch,024h,024h ; add	edi, dword ptr [esp + 0x24]
 db 0F3h,00Fh,011h,048h,0F4h ; movss	dword ptr [eax - 0xc], xmm1
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 009h,0CAh ; or	edx, ecx
 db 0F3h,00Fh,010h,000h ; movss	xmm0, dword ptr [eax]
 db 08Bh,044h,024h,018h ; mov	eax, dword ptr [esp + 0x18]
 db 0F3h,00Fh,011h,040h,0F8h ; movss	dword ptr [eax - 0x8], xmm0
 db 08Bh,044h,024h,018h ; mov	eax, dword ptr [esp + 0x18]
 db 089h,050h,0FCh ; mov	dword ptr [eax - 0x4], edx
 db 08Bh,054h,024h,01Ch ; mov	edx, dword ptr [esp + 0x1c]
 db 08Bh,044h,024h,018h ; mov	eax, dword ptr [esp + 0x18]
 db 0F2h,00Fh,010h,006h ; movsd	xmm0, qword ptr [esi]
 db 003h,054h,024h,058h ; add	edx, dword ptr [esp + 0x58]
 db 003h,074h,024h,044h ; add	esi, dword ptr [esp + 0x44]
 db 0F2h,00Fh,011h,000h ; movsd	qword ptr [eax], xmm0
 db 003h,044h,024h,064h ; add	eax, dword ptr [esp + 0x64]
 db 0FFh,04Ch,024h,00Ch ; dec	dword ptr [esp + 0xc]
 db 00Fh,085h,06Fh,0FEh,0FFh,0FFh ; jne	0x879d <vxgl_fuse_kernel+0x879d>
 db 0E9h,077h,00Eh,000h,000h ; jmp	0x97aa <vxgl_fuse_kernel+0x97aa>
 db 08Bh,04Ch,024h,028h ; mov	ecx, dword ptr [esp + 0x28]
 db 085h,0C9h ; test	ecx, ecx
 db 00Fh,084h,017h,014h,000h,000h ; je	0x9d56 <vxgl_fuse_kernel+0x9d56>
 db 083h,0F9h,001h ; cmp	ecx, 0x1
 db 00Fh,085h,091h,015h,000h,000h ; jne	0x9ed9 <vxgl_fuse_kernel+0x9ed9>
 db 08Bh,04Ch,024h,03Ch ; mov	ecx, dword ptr [esp + 0x3c]
 db 08Bh,05Ch,024h,010h ; mov	ebx, dword ptr [esp + 0x10]
 db 029h,0D9h ; sub	ecx, ebx
 db 00Fh,086h,052h,00Eh,000h,000h ; jbe	0x97aa <vxgl_fuse_kernel+0x97aa>
 db 089h,04Ch,024h,02Ch ; mov	dword ptr [esp + 0x2c], ecx
 db 08Bh,04Ch,024h,058h ; mov	ecx, dword ptr [esp + 0x58]
 db 089h,0D6h ; mov	esi, edx
 db 08Bh,054h,024h,054h ; mov	edx, dword ptr [esp + 0x54]
 db 00Fh,0AFh,0CBh ; imul	ecx, ebx
 db 00Fh,0AFh,0F3h ; imul	esi, ebx
 db 00Fh,0AFh,05Ch,024h,044h ; imul	ebx, dword ptr [esp + 0x44]
 db 08Dh,054h,011h,00Ch ; lea	edx, [ecx + edx + 0xc]
 db 08Bh,04Ch,024h,014h ; mov	ecx, dword ptr [esp + 0x14]
 db 001h,0DFh ; add	edi, ebx
 db 08Dh,074h,00Eh,008h ; lea	esi, [esi + ecx + 0x8]
 db 08Bh,04Ch,024h,034h ; mov	ecx, dword ptr [esp + 0x34]
 db 08Dh,044h,008h,014h ; lea	eax, [eax + ecx + 0x14]
 db 0F3h,00Fh,010h,07Ch,024h,038h ; movss	xmm7, dword ptr [esp + 0x38]
 db 0F3h,00Fh,010h,04Ah,0F4h ; movss	xmm1, dword ptr [edx - 0xc]
 db 0F3h,00Fh,010h,016h ; movss	xmm2, dword ptr [esi]
 db 066h,00Fh,06Eh,05Eh,0FCh ; movd	xmm3, dword ptr [esi - 0x4]
 db 0F3h,00Fh,010h,044h,024h,030h ; movss	xmm0, dword ptr [esp + 0x30]
 db 0F3h,00Fh,010h,066h,0F8h ; movss	xmm4, dword ptr [esi - 0x8]
 db 089h,054h,024h,018h ; mov	dword ptr [esp + 0x18], edx
 db 089h,07Ch,024h,020h ; mov	dword ptr [esp + 0x20], edi
 db 089h,074h,024h,01Ch ; mov	dword ptr [esp + 0x1c], esi
 db 089h,044h,024h,014h ; mov	dword ptr [esp + 0x14], eax
 db 00Fh,028h,0EFh ; movaps	xmm5, xmm7
 db 0F3h,00Fh,059h,08Ch,024h,030h,001h,000h,000h ; mulss	xmm1, dword ptr [esp + 0x130]
 db 00Fh,028h,0F7h ; movaps	xmm6, xmm7
 db 0F3h,00Fh,011h,064h,024h,00Ch ; movss	dword ptr [esp + 0xc], xmm4
 db 066h,00Fh,07Eh,0DEh ; movd	esi, xmm3
 db 0F3h,00Fh,059h,0EAh ; mulss	xmm5, xmm2
 db 0F3h,00Fh,058h,08Ch,024h,010h,001h,000h,000h ; addss	xmm1, dword ptr [esp + 0x110]
 db 0F3h,00Fh,059h,0F3h ; mulss	xmm6, xmm3
 db 0F3h,00Fh,058h,0E8h ; addss	xmm5, xmm0
 db 0F3h,00Fh,058h,0F0h ; addss	xmm6, xmm0
 db 0F3h,00Fh,011h,048h,0ECh ; movss	dword ptr [eax - 0x14], xmm1
 db 0F3h,00Fh,010h,04Ch,024h,00Ch ; movss	xmm1, dword ptr [esp + 0xc]
 db 0F3h,00Fh,059h,0F9h ; mulss	xmm7, xmm1
 db 0F3h,00Fh,010h,062h,0F8h ; movss	xmm4, dword ptr [edx - 0x8]
 db 066h,00Fh,07Eh,0D2h ; movd	edx, xmm2
 db 0F3h,00Fh,059h,0A4h,024h,0F0h,000h,000h,000h ; mulss	xmm4, dword ptr [esp + 0xf0]
 db 0F3h,00Fh,058h,0A4h,024h,0B0h,000h,000h,000h ; addss	xmm4, dword ptr [esp + 0xb0]
 db 066h,00Fh,07Eh,0E9h ; movd	ecx, xmm5
 db 066h,00Fh,07Eh,0F7h ; movd	edi, xmm6
 db 089h,054h,024h,010h ; mov	dword ptr [esp + 0x10], edx
 db 0F3h,00Fh,058h,0F8h ; addss	xmm7, xmm0
 db 00Fh,0B6h,0D9h ; movzx	ebx, cl
 db 0B9h,0FFh,000h,000h,0FFh ; mov	ecx, 0xff0000ff
 db 081h,0CBh,000h,000h,000h,0FFh ; or	ebx, 0xff000000
 db 0F3h,00Fh,011h,060h,0F0h ; movss	dword ptr [eax - 0x10], xmm4
 db 0B8h,000h,000h,000h,000h ; mov	eax, 0x0
 db 081h,0FAh,000h,000h,07Fh,03Fh ; cmp	edx, 0x3f7f0000
 db 0BAh,000h,0FFh,000h,000h ; mov	edx, 0xff00
 db 00Fh,04Dh,0D9h ; cmovge	ebx, ecx
 db 0C1h,0E7h,008h ; shl	edi, 0x8
 db 08Bh,04Ch,024h,018h ; mov	ecx, dword ptr [esp + 0x18]
 db 0F3h,00Fh,010h,051h,0FCh ; movss	xmm2, dword ptr [ecx - 0x4]
 db 00Fh,0B7h,0CFh ; movzx	ecx, di
 db 081h,0FEh,000h,000h,07Fh,03Fh ; cmp	esi, 0x3f7f0000
 db 066h,00Fh,07Eh,0FFh ; movd	edi, xmm7
 db 00Fh,04Dh,0CAh ; cmovge	ecx, edx
 db 085h,0F6h ; test	esi, esi
 db 066h,00Fh,07Eh,0CEh ; movd	esi, xmm1
 db 0F3h,00Fh,059h,094h,024h,0E0h,000h,000h,000h ; mulss	xmm2, dword ptr [esp + 0xe0]
 db 0BAh,000h,000h,0FFh,000h ; mov	edx, 0xff0000
 db 00Fh,048h,0C8h ; cmovs	ecx, eax
 db 0F3h,00Fh,058h,054h,024h,070h ; addss	xmm2, dword ptr [esp + 0x70]
 db 0C1h,0E7h,010h ; shl	edi, 0x10
 db 081h,0FEh,000h,000h,07Fh,03Fh ; cmp	esi, 0x3f7f0000
 db 00Fh,04Dh,0FAh ; cmovge	edi, edx
 db 085h,0F6h ; test	esi, esi
 db 08Bh,054h,024h,018h ; mov	edx, dword ptr [esp + 0x18]
 db 08Bh,074h,024h,01Ch ; mov	esi, dword ptr [esp + 0x1c]
 db 00Fh,048h,0F8h ; cmovs	edi, eax
 db 083h,07Ch,024h,010h,000h ; cmp	dword ptr [esp + 0x10], 0x0
 db 0B8h,000h,000h,000h,0FFh ; mov	eax, 0xff000000
 db 00Fh,048h,0D8h ; cmovs	ebx, eax
 db 08Bh,044h,024h,014h ; mov	eax, dword ptr [esp + 0x14]
 db 003h,074h,024h,024h ; add	esi, dword ptr [esp + 0x24]
 db 009h,0CBh ; or	ebx, ecx
 db 0F3h,00Fh,011h,050h,0F4h ; movss	dword ptr [eax - 0xc], xmm2
 db 0F3h,00Fh,010h,002h ; movss	xmm0, dword ptr [edx]
 db 009h,0FBh ; or	ebx, edi
 db 08Bh,07Ch,024h,020h ; mov	edi, dword ptr [esp + 0x20]
 db 003h,054h,024h,058h ; add	edx, dword ptr [esp + 0x58]
 db 0F3h,00Fh,011h,040h,0F8h ; movss	dword ptr [eax - 0x8], xmm0
 db 089h,058h,0FCh ; mov	dword ptr [eax - 0x4], ebx
 db 0F2h,00Fh,010h,007h ; movsd	xmm0, qword ptr [edi]
 db 003h,07Ch,024h,044h ; add	edi, dword ptr [esp + 0x44]
 db 0F2h,00Fh,011h,000h ; movsd	qword ptr [eax], xmm0
 db 003h,044h,024h,064h ; add	eax, dword ptr [esp + 0x64]
 db 0FFh,04Ch,024h,02Ch ; dec	dword ptr [esp + 0x2c]
 db 00Fh,085h,0A1h,0FEh,0FFh,0FFh ; jne	0x8987 <vxgl_fuse_kernel+0x8987>
 db 0E9h,0BFh,00Ch,000h,000h ; jmp	0x97aa <vxgl_fuse_kernel+0x97aa>
 db 08Bh,04Ch,024h,03Ch ; mov	ecx, dword ptr [esp + 0x3c]
 db 08Bh,07Ch,024h,010h ; mov	edi, dword ptr [esp + 0x10]
 db 029h,0F9h ; sub	ecx, edi
 db 00Fh,086h,077h,00Ch,000h,000h ; jbe	0x9772 <vxgl_fuse_kernel+0x9772>
 db 08Bh,074h,024h,02Ch ; mov	esi, dword ptr [esp + 0x2c]
 db 001h,07Ch,024h,01Ch ; add	dword ptr [esp + 0x1c], edi
 db 089h,04Ch,024h,020h ; mov	dword ptr [esp + 0x20], ecx
 db 08Bh,04Ch,024h,014h ; mov	ecx, dword ptr [esp + 0x14]
 db 08Bh,05Ch,024h,018h ; mov	ebx, dword ptr [esp + 0x18]
 db 00Fh,028h,0E1h ; movaps	xmm4, xmm1
 db 0C7h,044h,024h,014h,03Fh,000h,000h,000h ; mov	dword ptr [esp + 0x14], 0x3f
 db 0C7h,044h,024h,010h,000h,000h,000h,000h ; mov	dword ptr [esp + 0x10], 0x0
 db 0C7h,044h,024h,00Ch,000h,000h,000h,000h ; mov	dword ptr [esp + 0xc], 0x0
 db 00Fh,0AFh,0F7h ; imul	esi, edi
 db 00Fh,0AFh,0FAh ; imul	edi, edx
 db 001h,0F3h ; add	ebx, esi
 db 08Dh,07Ch,00Fh,003h ; lea	edi, [edi + ecx + 0x3]
 db 08Bh,04Ch,024h,034h ; mov	ecx, dword ptr [esp + 0x34]
 db 089h,0DAh ; mov	edx, ebx
 db 08Dh,05Ch,008h,010h ; lea	ebx, [eax + ecx + 0x10]
 db 0EBh,074h ; jmp	0x8bb6 <vxgl_fuse_kernel+0x8bb6>
 db 089h,074h,024h,030h ; mov	dword ptr [esp + 0x30], esi
 db 0F3h,00Fh,010h,05Ch,024h,048h ; movss	xmm3, dword ptr [esp + 0x48]
 db 00Fh,059h,0D4h ; mulps	xmm2, xmm4
 db 08Bh,04Ch,024h,01Ch ; mov	ecx, dword ptr [esp + 0x1c]
 db 009h,074h,024h,010h ; or	dword ptr [esp + 0x10], esi
 db 03Ch,001h ; cmp	al, 0x1
 db 00Fh,058h,094h,024h,010h,001h,000h,000h ; addps	xmm2, xmmword ptr [esp + 0x110]
 db 083h,05Ch,024h,00Ch,0FFh ; sbb	dword ptr [esp + 0xc], -0x1
 db 00Fh,011h,053h,0F0h ; movups	xmmword ptr [ebx - 0x10], xmm2
 db 0F3h,00Fh,011h,05Bh,0FCh ; movss	dword ptr [ebx - 0x4], xmm3
 db 088h,001h ; mov	byte ptr [ecx], al
 db 041h ; inc	ecx
 db 00Fh,0B7h,047h,0FEh ; movzx	eax, word ptr [edi - 0x2]
 db 00Fh,0B6h,057h,0FDh ; movzx	edx, byte ptr [edi - 0x3]
 db 00Fh,0B6h,037h ; movzx	esi, byte ptr [edi]
 db 003h,07Ch,024h,024h ; add	edi, dword ptr [esp + 0x24]
 db 089h,04Ch,024h,01Ch ; mov	dword ptr [esp + 0x1c], ecx
 db 066h,0C1h,0C0h,008h ; rol	ax, 0x8
 db 0C1h,0E2h,010h ; shl	edx, 0x10
 db 0C1h,0E6h,018h ; shl	esi, 0x18
 db 00Fh,0B7h,0C0h ; movzx	eax, ax
 db 009h,0C2h ; or	edx, eax
 db 08Bh,044h,024h,030h ; mov	eax, dword ptr [esp + 0x30]
 db 009h,0D6h ; or	esi, edx
 db 08Bh,054h,024h,018h ; mov	edx, dword ptr [esp + 0x18]
 db 021h,044h,024h,014h ; and	dword ptr [esp + 0x14], eax
 db 089h,033h ; mov	dword ptr [ebx], esi
 db 003h,054h,024h,02Ch ; add	edx, dword ptr [esp + 0x2c]
 db 003h,05Ch,024h,064h ; add	ebx, dword ptr [esp + 0x64]
 db 0FFh,04Ch,024h,020h ; dec	dword ptr [esp + 0x20]
 db 00Fh,084h,0D4h,00Bh,000h,000h ; je	0x978a <vxgl_fuse_kernel+0x978a>
 db 00Fh,010h,002h ; movups	xmm0, xmmword ptr [edx]
 db 089h,054h,024h,018h ; mov	dword ptr [esp + 0x18], edx
 db 08Bh,075h,008h ; mov	esi, dword ptr [ebp + 0x8]
 db 00Fh,028h,0C8h ; movaps	xmm1, xmm0
 db 00Fh,028h,0D0h ; movaps	xmm2, xmm0
 db 00Fh,0C6h,0C8h,0FFh ; shufps	xmm1, xmm0, 0xff
 db 00Fh,057h,094h,024h,0A0h,000h,000h,000h ; xorps	xmm2, xmmword ptr [esp + 0xa0]
 db 00Fh,028h,0D9h ; movaps	xmm3, xmm1
 db 00Fh,0C2h,0DAh,001h ; cmpltps	xmm3, xmm2
 db 00Fh,028h,0D1h ; movaps	xmm2, xmm1
 db 00Fh,0C2h,0D0h,001h ; cmpltps	xmm2, xmm0
 db 00Fh,050h,0C3h ; movmskps	eax, xmm3
 db 00Fh,050h,0D2h ; movmskps	edx, xmm2
 db 00Fh,057h,0D2h ; xorps	xmm2, xmm2
 db 083h,0C8h,008h ; or	eax, 0x8
 db 083h,0E2h,007h ; and	edx, 0x7
 db 00Fh,0B6h,044h,006h,060h ; movzx	eax, byte ptr [esi + eax + 0x60]
 db 00Ah,044h,016h,060h ; or	al, byte ptr [esi + edx + 0x60]
 db 089h,0F2h ; mov	edx, esi
 db 00Fh,0B6h,0F0h ; movzx	esi, al
 db 00Fh,085h,03Fh,0FFh,0FFh,0FFh ; jne	0x8b42 <vxgl_fuse_kernel+0x8b42>
 db 00Fh,02Eh,08Ah,034h,006h,000h,000h ; ucomiss	xmm1, dword ptr [edx + 0x634]
 db 075h,00Ah ; jne	0x8c16 <vxgl_fuse_kernel+0x8c16>
 db 07Ah,008h ; jp	0x8c16 <vxgl_fuse_kernel+0x8c16>
 db 0F3h,00Fh,010h,05Ch,024h,048h ; movss	xmm3, dword ptr [esp + 0x48]
 db 0EBh,017h ; jmp	0x8c2d <vxgl_fuse_kernel+0x8c2d>
 db 0F3h,00Fh,010h,05Ch,024h,048h ; movss	xmm3, dword ptr [esp + 0x48]
 db 0F3h,00Fh,05Eh,0D9h ; divss	xmm3, xmm1
 db 00Fh,028h,0CBh ; movaps	xmm1, xmm3
 db 00Fh,0C6h,0CBh,000h ; shufps	xmm1, xmm3, 0x0
 db 00Fh,059h,0C1h ; mulps	xmm0, xmm1
 db 00Fh,028h,0D0h ; movaps	xmm2, xmm0
 db 0C7h,044h,024h,030h,0FFh,0FFh,0FFh,0FFh ; mov	dword ptr [esp + 0x30], 0xffffffff
 db 0E9h,012h,0FFh,0FFh,0FFh ; jmp	0x8b4c <vxgl_fuse_kernel+0x8b4c>
 db 08Bh,04Ch,024h,03Ch ; mov	ecx, dword ptr [esp + 0x3c]
 db 08Bh,074h,024h,010h ; mov	esi, dword ptr [esp + 0x10]
 db 08Bh,07Ch,024h,018h ; mov	edi, dword ptr [esp + 0x18]
 db 029h,0F1h ; sub	ecx, esi
 db 00Fh,086h,024h,00Bh,000h,000h ; jbe	0x9772 <vxgl_fuse_kernel+0x9772>
 db 089h,04Ch,024h,070h ; mov	dword ptr [esp + 0x70], ecx
 db 08Bh,04Ch,024h,02Ch ; mov	ecx, dword ptr [esp + 0x2c]
 db 001h,074h,024h,01Ch ; add	dword ptr [esp + 0x1c], esi
 db 00Fh,029h,08Ch,024h,030h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x130], xmm1
 db 0C7h,044h,024h,014h,03Fh,000h,000h,000h ; mov	dword ptr [esp + 0x14], 0x3f
 db 0C7h,044h,024h,010h,000h,000h,000h,000h ; mov	dword ptr [esp + 0x10], 0x0
 db 0C7h,044h,024h,00Ch,000h,000h,000h,000h ; mov	dword ptr [esp + 0xc], 0x0
 db 00Fh,0AFh,0CEh ; imul	ecx, esi
 db 00Fh,0AFh,0F2h ; imul	esi, edx
 db 089h,0FAh ; mov	edx, edi
 db 001h,0CAh ; add	edx, ecx
 db 08Dh,074h,01Eh,00Ch ; lea	esi, [esi + ebx + 0xc]
 db 089h,0D1h ; mov	ecx, edx
 db 08Bh,054h,024h,034h ; mov	edx, dword ptr [esp + 0x34]
 db 08Dh,05Ch,010h,010h ; lea	ebx, [eax + edx + 0x10]
 db 0E9h,05Eh,001h,000h,000h ; jmp	0x8df5 <vxgl_fuse_kernel+0x8df5>
 db 089h,054h,024h,050h ; mov	dword ptr [esp + 0x50], edx
 db 0F3h,00Fh,010h,05Ch,024h,048h ; movss	xmm3, dword ptr [esp + 0x48]
 db 08Bh,074h,024h,010h ; mov	esi, dword ptr [esp + 0x10]
 db 08Bh,054h,024h,00Ch ; mov	edx, dword ptr [esp + 0xc]
 db 08Bh,044h,024h,020h ; mov	eax, dword ptr [esp + 0x20]
 db 00Fh,059h,094h,024h,030h,001h,000h,000h ; mulps	xmm2, xmmword ptr [esp + 0x130]
 db 08Bh,07Ch,024h,01Ch ; mov	edi, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,074h,024h,038h ; movss	xmm6, dword ptr [esp + 0x38]
 db 0F3h,00Fh,010h,044h,024h,030h ; movss	xmm0, dword ptr [esp + 0x30]
 db 00Bh,074h,024h,028h ; or	esi, dword ptr [esp + 0x28]
 db 00Fh,028h,0EEh ; movaps	xmm5, xmm6
 db 00Fh,028h,0E6h ; movaps	xmm4, xmm6
 db 080h,0F9h,001h ; cmp	cl, 0x1
 db 089h,074h,024h,010h ; mov	dword ptr [esp + 0x10], esi
 db 00Fh,058h,094h,024h,010h,001h,000h,000h ; addps	xmm2, xmmword ptr [esp + 0x110]
 db 083h,0DAh,0FFh ; sbb	edx, -0x1
 db 089h,054h,024h,00Ch ; mov	dword ptr [esp + 0xc], edx
 db 00Fh,011h,053h,0F0h ; movups	xmmword ptr [ebx - 0x10], xmm2
 db 0F3h,00Fh,011h,05Bh,0FCh ; movss	dword ptr [ebx - 0x4], xmm3
 db 088h,00Fh ; mov	byte ptr [edi], cl
 db 00Fh,028h,0D6h ; movaps	xmm2, xmm6
 db 089h,0C7h ; mov	edi, eax
 db 08Bh,04Ch,024h,014h ; mov	ecx, dword ptr [esp + 0x14]
 db 0F3h,00Fh,010h,048h,0FCh ; movss	xmm1, dword ptr [eax - 0x4]
 db 0F3h,00Fh,010h,058h,0F8h ; movss	xmm3, dword ptr [eax - 0x8]
 db 0F3h,00Fh,010h,078h,0F4h ; movss	xmm7, dword ptr [eax - 0xc]
 db 023h,04Ch,024h,050h ; and	ecx, dword ptr [esp + 0x50]
 db 0F3h,00Fh,059h,0D1h ; mulss	xmm2, xmm1
 db 0F3h,00Fh,059h,0EBh ; mulss	xmm5, xmm3
 db 0F3h,00Fh,059h,0E7h ; mulss	xmm4, xmm7
 db 066h,00Fh,07Eh,0CEh ; movd	esi, xmm1
 db 0F3h,00Fh,010h,00Fh ; movss	xmm1, dword ptr [edi]
 db 0BFh,0FFh,000h,000h,000h ; mov	edi, 0xff
 db 089h,04Ch,024h,014h ; mov	dword ptr [esp + 0x14], ecx
 db 0F3h,00Fh,011h,05Ch,024h,028h ; movss	dword ptr [esp + 0x28], xmm3
 db 0B9h,000h,000h,000h,000h ; mov	ecx, 0x0
 db 0F3h,00Fh,059h,0F1h ; mulss	xmm6, xmm1
 db 081h,0FEh,000h,000h,07Fh,03Fh ; cmp	esi, 0x3f7f0000
 db 0F3h,00Fh,058h,0D0h ; addss	xmm2, xmm0
 db 0F3h,00Fh,058h,0E8h ; addss	xmm5, xmm0
 db 0F3h,00Fh,058h,0E0h ; addss	xmm4, xmm0
 db 0F3h,00Fh,058h,0F0h ; addss	xmm6, xmm0
 db 066h,00Fh,07Eh,0D0h ; movd	eax, xmm2
 db 066h,00Fh,07Eh,0EAh ; movd	edx, xmm5
 db 00Fh,0B6h,0C0h ; movzx	eax, al
 db 00Fh,04Dh,0C7h ; cmovge	eax, edi
 db 085h,0F6h ; test	esi, esi
 db 066h,00Fh,07Eh,0E7h ; movd	edi, xmm4
 db 0BEh,000h,0FFh,000h,000h ; mov	esi, 0xff00
 db 00Fh,048h,0C1h ; cmovs	eax, ecx
 db 0C1h,0E2h,008h ; shl	edx, 0x8
 db 08Bh,04Ch,024h,028h ; mov	ecx, dword ptr [esp + 0x28]
 db 081h,0F9h,000h,000h,07Fh,03Fh ; cmp	ecx, 0x3f7f0000
 db 00Fh,0B7h,0D2h ; movzx	edx, dx
 db 00Fh,04Dh,0D6h ; cmovge	edx, esi
 db 085h,0C9h ; test	ecx, ecx
 db 0B9h,000h,000h,000h,000h ; mov	ecx, 0x0
 db 066h,00Fh,07Eh,0FEh ; movd	esi, xmm7
 db 00Fh,048h,0D1h ; cmovs	edx, ecx
 db 089h,0F9h ; mov	ecx, edi
 db 0BFh,000h,000h,000h,000h ; mov	edi, 0x0
 db 00Fh,0B6h,0C9h ; movzx	ecx, cl
 db 009h,0C2h ; or	edx, eax
 db 0B8h,000h,000h,0FFh,000h ; mov	eax, 0xff0000
 db 0C1h,0E1h,010h ; shl	ecx, 0x10
 db 081h,0FEh,000h,000h,07Fh,03Fh ; cmp	esi, 0x3f7f0000
 db 00Fh,04Dh,0C8h ; cmovge	ecx, eax
 db 066h,00Fh,07Eh,0F0h ; movd	eax, xmm6
 db 085h,0F6h ; test	esi, esi
 db 066h,00Fh,07Eh,0CEh ; movd	esi, xmm1
 db 00Fh,048h,0CFh ; cmovs	ecx, edi
 db 031h,0FFh ; xor	edi, edi
 db 009h,0D1h ; or	ecx, edx
 db 0BAh,000h,000h,000h,0FFh ; mov	edx, 0xff000000
 db 0C1h,0E0h,018h ; shl	eax, 0x18
 db 081h,0FEh,000h,000h,07Fh,03Fh ; cmp	esi, 0x3f7f0000
 db 00Fh,04Dh,0C2h ; cmovge	eax, edx
 db 085h,0F6h ; test	esi, esi
 db 08Bh,074h,024h,020h ; mov	esi, dword ptr [esp + 0x20]
 db 00Fh,048h,0C7h ; cmovs	eax, edi
 db 0FFh,044h,024h,01Ch ; inc	dword ptr [esp + 0x1c]
 db 003h,074h,024h,024h ; add	esi, dword ptr [esp + 0x24]
 db 009h,0C8h ; or	eax, ecx
 db 08Bh,04Ch,024h,018h ; mov	ecx, dword ptr [esp + 0x18]
 db 089h,003h ; mov	dword ptr [ebx], eax
 db 003h,04Ch,024h,02Ch ; add	ecx, dword ptr [esp + 0x2c]
 db 003h,05Ch,024h,064h ; add	ebx, dword ptr [esp + 0x64]
 db 0FFh,04Ch,024h,070h ; dec	dword ptr [esp + 0x70]
 db 00Fh,084h,095h,009h,000h,000h ; je	0x978a <vxgl_fuse_kernel+0x978a>
 db 00Fh,010h,001h ; movups	xmm0, xmmword ptr [ecx]
 db 089h,074h,024h,020h ; mov	dword ptr [esp + 0x20], esi
 db 08Bh,075h,008h ; mov	esi, dword ptr [ebp + 0x8]
 db 089h,04Ch,024h,018h ; mov	dword ptr [esp + 0x18], ecx
 db 00Fh,028h,0C8h ; movaps	xmm1, xmm0
 db 00Fh,028h,0D0h ; movaps	xmm2, xmm0
 db 00Fh,0C6h,0C8h,0FFh ; shufps	xmm1, xmm0, 0xff
 db 00Fh,057h,094h,024h,0A0h,000h,000h,000h ; xorps	xmm2, xmmword ptr [esp + 0xa0]
 db 00Fh,028h,0D9h ; movaps	xmm3, xmm1
 db 00Fh,0C2h,0DAh,001h ; cmpltps	xmm3, xmm2
 db 00Fh,028h,0D1h ; movaps	xmm2, xmm1
 db 00Fh,0C2h,0D0h,001h ; cmpltps	xmm2, xmm0
 db 00Fh,050h,0C3h ; movmskps	eax, xmm3
 db 00Fh,050h,0D2h ; movmskps	edx, xmm2
 db 00Fh,057h,0D2h ; xorps	xmm2, xmm2
 db 083h,0C8h,008h ; or	eax, 0x8
 db 083h,0E2h,007h ; and	edx, 0x7
 db 00Fh,0B6h,04Ch,006h,060h ; movzx	ecx, byte ptr [esi + eax + 0x60]
 db 00Ah,04Ch,016h,060h ; or	cl, byte ptr [esi + edx + 0x60]
 db 00Fh,0B6h,0D1h ; movzx	edx, cl
 db 089h,054h,024h,028h ; mov	dword ptr [esp + 0x28], edx
 db 00Fh,085h,04Fh,0FEh,0FFh,0FFh ; jne	0x8c97 <vxgl_fuse_kernel+0x8c97>
 db 00Fh,02Eh,08Eh,034h,006h,000h,000h ; ucomiss	xmm1, dword ptr [esi + 0x634]
 db 089h,0F0h ; mov	eax, esi
 db 08Bh,074h,024h,010h ; mov	esi, dword ptr [esp + 0x10]
 db 08Bh,054h,024h,00Ch ; mov	edx, dword ptr [esp + 0xc]
 db 075h,00Ah ; jne	0x8e65 <vxgl_fuse_kernel+0x8e65>
 db 07Ah,008h ; jp	0x8e65 <vxgl_fuse_kernel+0x8e65>
 db 0F3h,00Fh,010h,05Ch,024h,048h ; movss	xmm3, dword ptr [esp + 0x48]
 db 0EBh,017h ; jmp	0x8e7c <vxgl_fuse_kernel+0x8e7c>
 db 0F3h,00Fh,010h,05Ch,024h,048h ; movss	xmm3, dword ptr [esp + 0x48]
 db 0F3h,00Fh,05Eh,0D9h ; divss	xmm3, xmm1
 db 00Fh,028h,0CBh ; movaps	xmm1, xmm3
 db 00Fh,0C6h,0CBh,000h ; shufps	xmm1, xmm3, 0x0
 db 00Fh,059h,0C1h ; mulps	xmm0, xmm1
 db 00Fh,028h,0D0h ; movaps	xmm2, xmm0
 db 08Bh,044h,024h,020h ; mov	eax, dword ptr [esp + 0x20]
 db 0C7h,044h,024h,050h,0FFh,0FFh,0FFh,0FFh ; mov	dword ptr [esp + 0x50], 0xffffffff
 db 0E9h,020h,0FEh,0FFh,0FFh ; jmp	0x8cad <vxgl_fuse_kernel+0x8cad>
 db 08Bh,04Ch,024h,03Ch ; mov	ecx, dword ptr [esp + 0x3c]
 db 08Bh,074h,024h,010h ; mov	esi, dword ptr [esp + 0x10]
 db 029h,0F1h ; sub	ecx, esi
 db 00Fh,086h,0D5h,008h,000h,000h ; jbe	0x9772 <vxgl_fuse_kernel+0x9772>
 db 08Bh,05Ch,024h,02Ch ; mov	ebx, dword ptr [esp + 0x2c]
 db 089h,0D7h ; mov	edi, edx
 db 001h,074h,024h,01Ch ; add	dword ptr [esp + 0x1c], esi
 db 089h,04Ch,024h,030h ; mov	dword ptr [esp + 0x30], ecx
 db 08Bh,04Ch,024h,014h ; mov	ecx, dword ptr [esp + 0x14]
 db 08Bh,054h,024h,018h ; mov	edx, dword ptr [esp + 0x18]
 db 00Fh,028h,0E1h ; movaps	xmm4, xmm1
 db 0C7h,044h,024h,014h,03Fh,000h,000h,000h ; mov	dword ptr [esp + 0x14], 0x3f
 db 0C7h,044h,024h,010h,000h,000h,000h,000h ; mov	dword ptr [esp + 0x10], 0x0
 db 089h,05Ch,024h,00Ch ; mov	dword ptr [esp + 0xc], ebx
 db 00Fh,0AFh,0FEh ; imul	edi, esi
 db 08Bh,05Ch,024h,00Ch ; mov	ebx, dword ptr [esp + 0xc]
 db 00Fh,0AFh,0DEh ; imul	ebx, esi
 db 08Dh,07Ch,00Fh,003h ; lea	edi, [edi + ecx + 0x3]
 db 08Bh,04Ch,024h,034h ; mov	ecx, dword ptr [esp + 0x34]
 db 089h,05Ch,024h,00Ch ; mov	dword ptr [esp + 0xc], ebx
 db 08Bh,05Ch,024h,044h ; mov	ebx, dword ptr [esp + 0x44]
 db 00Fh,0AFh,0DEh ; imul	ebx, esi
 db 00Fh,0AFh,074h,024h,05Ch ; imul	esi, dword ptr [esp + 0x5c]
 db 003h,054h,024h,00Ch ; add	edx, dword ptr [esp + 0xc]
 db 0C7h,044h,024h,00Ch,000h,000h,000h,000h ; mov	dword ptr [esp + 0xc], 0x0
 db 001h,05Ch,024h,020h ; add	dword ptr [esp + 0x20], ebx
 db 001h,074h,024h,040h ; add	dword ptr [esp + 0x40], esi
 db 08Dh,05Ch,008h,01Ch ; lea	ebx, [eax + ecx + 0x1c]
 db 089h,0D6h ; mov	esi, edx
 db 08Bh,04Ch,024h,030h ; mov	ecx, dword ptr [esp + 0x30]
 db 0E9h,09Fh,000h,000h,000h ; jmp	0x8fae <vxgl_fuse_kernel+0x8fae>
 db 089h,074h,024h,038h ; mov	dword ptr [esp + 0x38], esi
 db 0F3h,00Fh,010h,05Ch,024h,048h ; movss	xmm3, dword ptr [esp + 0x48]
 db 00Fh,059h,0D4h ; mulps	xmm2, xmm4
 db 08Bh,04Ch,024h,01Ch ; mov	ecx, dword ptr [esp + 0x1c]
 db 009h,074h,024h,010h ; or	dword ptr [esp + 0x10], esi
 db 03Ch,001h ; cmp	al, 0x1
 db 00Fh,058h,094h,024h,010h,001h,000h,000h ; addps	xmm2, xmmword ptr [esp + 0x110]
 db 083h,05Ch,024h,00Ch,0FFh ; sbb	dword ptr [esp + 0xc], -0x1
 db 00Fh,011h,053h,0E4h ; movups	xmmword ptr [ebx - 0x1c], xmm2
 db 0F3h,00Fh,011h,05Bh,0F0h ; movss	dword ptr [ebx - 0x10], xmm3
 db 088h,001h ; mov	byte ptr [ecx], al
 db 041h ; inc	ecx
 db 00Fh,0B7h,047h,0FEh ; movzx	eax, word ptr [edi - 0x2]
 db 00Fh,0B6h,057h,0FDh ; movzx	edx, byte ptr [edi - 0x3]
 db 00Fh,0B6h,037h ; movzx	esi, byte ptr [edi]
 db 089h,04Ch,024h,01Ch ; mov	dword ptr [esp + 0x1c], ecx
 db 003h,07Ch,024h,024h ; add	edi, dword ptr [esp + 0x24]
 db 08Bh,04Ch,024h,030h ; mov	ecx, dword ptr [esp + 0x30]
 db 066h,0C1h,0C0h,008h ; rol	ax, 0x8
 db 0C1h,0E2h,010h ; shl	edx, 0x10
 db 0C1h,0E6h,018h ; shl	esi, 0x18
 db 00Fh,0B7h,0C0h ; movzx	eax, ax
 db 009h,0C2h ; or	edx, eax
 db 08Bh,044h,024h,020h ; mov	eax, dword ptr [esp + 0x20]
 db 009h,0D6h ; or	esi, edx
 db 08Bh,054h,024h,040h ; mov	edx, dword ptr [esp + 0x40]
 db 089h,073h,0F4h ; mov	dword ptr [ebx - 0xc], esi
 db 08Bh,074h,024h,038h ; mov	esi, dword ptr [esp + 0x38]
 db 0F2h,00Fh,010h,000h ; movsd	xmm0, qword ptr [eax]
 db 021h,074h,024h,014h ; and	dword ptr [esp + 0x14], esi
 db 08Bh,074h,024h,018h ; mov	esi, dword ptr [esp + 0x18]
 db 003h,044h,024h,044h ; add	eax, dword ptr [esp + 0x44]
 db 0F2h,00Fh,011h,043h,0F8h ; movsd	qword ptr [ebx - 0x8], xmm0
 db 003h,074h,024h,02Ch ; add	esi, dword ptr [esp + 0x2c]
 db 089h,044h,024h,020h ; mov	dword ptr [esp + 0x20], eax
 db 0F2h,00Fh,010h,002h ; movsd	xmm0, qword ptr [edx]
 db 003h,054h,024h,05Ch ; add	edx, dword ptr [esp + 0x5c]
 db 0F2h,00Fh,011h,003h ; movsd	qword ptr [ebx], xmm0
 db 003h,05Ch,024h,064h ; add	ebx, dword ptr [esp + 0x64]
 db 089h,054h,024h,040h ; mov	dword ptr [esp + 0x40], edx
 db 049h ; dec	ecx
 db 00Fh,084h,0DCh,007h,000h,000h ; je	0x978a <vxgl_fuse_kernel+0x978a>
 db 00Fh,010h,006h ; movups	xmm0, xmmword ptr [esi]
 db 089h,074h,024h,018h ; mov	dword ptr [esp + 0x18], esi
 db 08Bh,075h,008h ; mov	esi, dword ptr [ebp + 0x8]
 db 089h,04Ch,024h,030h ; mov	dword ptr [esp + 0x30], ecx
 db 00Fh,028h,0C8h ; movaps	xmm1, xmm0
 db 00Fh,028h,0D0h ; movaps	xmm2, xmm0
 db 00Fh,0C6h,0C8h,0FFh ; shufps	xmm1, xmm0, 0xff
 db 00Fh,057h,094h,024h,0A0h,000h,000h,000h ; xorps	xmm2, xmmword ptr [esp + 0xa0]
 db 00Fh,028h,0D9h ; movaps	xmm3, xmm1
 db 00Fh,0C2h,0DAh,001h ; cmpltps	xmm3, xmm2
 db 00Fh,028h,0D1h ; movaps	xmm2, xmm1
 db 00Fh,0C2h,0D0h,001h ; cmpltps	xmm2, xmm0
 db 00Fh,050h,0C3h ; movmskps	eax, xmm3
 db 00Fh,050h,0D2h ; movmskps	edx, xmm2
 db 00Fh,057h,0D2h ; xorps	xmm2, xmm2
 db 083h,0C8h,008h ; or	eax, 0x8
 db 083h,0E2h,007h ; and	edx, 0x7
 db 00Fh,0B6h,044h,006h,060h ; movzx	eax, byte ptr [esi + eax + 0x60]
 db 00Ah,044h,016h,060h ; or	al, byte ptr [esi + edx + 0x60]
 db 089h,0F2h ; mov	edx, esi
 db 00Fh,0B6h,0F0h ; movzx	esi, al
 db 00Fh,085h,010h,0FFh,0FFh,0FFh ; jne	0x8f0f <vxgl_fuse_kernel+0x8f0f>
 db 00Fh,02Eh,08Ah,034h,006h,000h,000h ; ucomiss	xmm1, dword ptr [edx + 0x634]
 db 075h,00Ah ; jne	0x9012 <vxgl_fuse_kernel+0x9012>
 db 07Ah,008h ; jp	0x9012 <vxgl_fuse_kernel+0x9012>
 db 0F3h,00Fh,010h,05Ch,024h,048h ; movss	xmm3, dword ptr [esp + 0x48]
 db 0EBh,017h ; jmp	0x9029 <vxgl_fuse_kernel+0x9029>
 db 0F3h,00Fh,010h,05Ch,024h,048h ; movss	xmm3, dword ptr [esp + 0x48]
 db 0F3h,00Fh,05Eh,0D9h ; divss	xmm3, xmm1
 db 00Fh,028h,0CBh ; movaps	xmm1, xmm3
 db 00Fh,0C6h,0CBh,000h ; shufps	xmm1, xmm3, 0x0
 db 00Fh,059h,0C1h ; mulps	xmm0, xmm1
 db 00Fh,028h,0D0h ; movaps	xmm2, xmm0
 db 0C7h,044h,024h,038h,0FFh,0FFh,0FFh,0FFh ; mov	dword ptr [esp + 0x38], 0xffffffff
 db 0E9h,0E3h,0FEh,0FFh,0FFh ; jmp	0x8f19 <vxgl_fuse_kernel+0x8f19>
 db 08Bh,074h,024h,03Ch ; mov	esi, dword ptr [esp + 0x3c]
 db 08Bh,04Ch,024h,010h ; mov	ecx, dword ptr [esp + 0x10]
 db 029h,0CEh ; sub	esi, ecx
 db 00Fh,086h,02Ch,007h,000h,000h ; jbe	0x9772 <vxgl_fuse_kernel+0x9772>
 db 089h,074h,024h,04Ch ; mov	dword ptr [esp + 0x4c], esi
 db 08Bh,074h,024h,02Ch ; mov	esi, dword ptr [esp + 0x2c]
 db 089h,0FBh ; mov	ebx, edi
 db 08Bh,07Ch,024h,044h ; mov	edi, dword ptr [esp + 0x44]
 db 001h,04Ch,024h,01Ch ; add	dword ptr [esp + 0x1c], ecx
 db 00Fh,029h,08Ch,024h,030h,001h,000h,000h ; movaps	xmmword ptr [esp + 0x130], xmm1
 db 0C7h,044h,024h,010h,000h,000h,000h,000h ; mov	dword ptr [esp + 0x10], 0x0
 db 00Fh,0AFh,0F1h ; imul	esi, ecx
 db 00Fh,0AFh,0F9h ; imul	edi, ecx
 db 089h,074h,024h,00Ch ; mov	dword ptr [esp + 0xc], esi
 db 089h,0D6h ; mov	esi, edx
 db 001h,0FBh ; add	ebx, edi
 db 00Fh,0AFh,0F1h ; imul	esi, ecx
 db 00Fh,0AFh,04Ch,024h,05Ch ; imul	ecx, dword ptr [esp + 0x5c]
 db 08Bh,054h,024h,00Ch ; mov	edx, dword ptr [esp + 0xc]
 db 089h,05Ch,024h,020h ; mov	dword ptr [esp + 0x20], ebx
 db 0C7h,044h,024h,00Ch,000h,000h,000h,000h ; mov	dword ptr [esp + 0xc], 0x0
 db 001h,054h,024h,018h ; add	dword ptr [esp + 0x18], edx
 db 08Bh,054h,024h,014h ; mov	edx, dword ptr [esp + 0x14]
 db 0C7h,044h,024h,014h,03Fh,000h,000h,000h ; mov	dword ptr [esp + 0x14], 0x3f
 db 001h,04Ch,024h,040h ; add	dword ptr [esp + 0x40], ecx
 db 08Bh,04Ch,024h,034h ; mov	ecx, dword ptr [esp + 0x34]
 db 08Dh,074h,016h,00Ch ; lea	esi, [esi + edx + 0xc]
 db 08Bh,054h,024h,018h ; mov	edx, dword ptr [esp + 0x18]
 db 08Dh,07Ch,008h,01Ch ; lea	edi, [eax + ecx + 0x1c]
 db 0E9h,07Ah,001h,000h,000h ; jmp	0x9231 <vxgl_fuse_kernel+0x9231>
 db 089h,054h,024h,070h ; mov	dword ptr [esp + 0x70], edx
 db 0F3h,00Fh,010h,05Ch,024h,048h ; movss	xmm3, dword ptr [esp + 0x48]
 db 08Bh,074h,024h,010h ; mov	esi, dword ptr [esp + 0x10]
 db 08Bh,044h,024h,028h ; mov	eax, dword ptr [esp + 0x28]
 db 00Fh,059h,094h,024h,030h,001h,000h,000h ; mulps	xmm2, xmmword ptr [esp + 0x130]
 db 08Bh,054h,024h,01Ch ; mov	edx, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,074h,024h,038h ; movss	xmm6, dword ptr [esp + 0x38]
 db 0F3h,00Fh,010h,044h,024h,030h ; movss	xmm0, dword ptr [esp + 0x30]
 db 00Bh,074h,024h,050h ; or	esi, dword ptr [esp + 0x50]
 db 089h,0C3h ; mov	ebx, eax
 db 00Fh,028h,0EEh ; movaps	xmm5, xmm6
 db 00Fh,028h,0E6h ; movaps	xmm4, xmm6
 db 089h,074h,024h,010h ; mov	dword ptr [esp + 0x10], esi
 db 080h,0F9h,001h ; cmp	cl, 0x1
 db 00Fh,058h,094h,024h,010h,001h,000h,000h ; addps	xmm2, xmmword ptr [esp + 0x110]
 db 083h,05Ch,024h,00Ch,0FFh ; sbb	dword ptr [esp + 0xc], -0x1
 db 00Fh,011h,057h,0E4h ; movups	xmmword ptr [edi - 0x1c], xmm2
 db 0F3h,00Fh,011h,05Fh,0F0h ; movss	dword ptr [edi - 0x10], xmm3
 db 088h,00Ah ; mov	byte ptr [edx], cl
 db 00Fh,028h,0D6h ; movaps	xmm2, xmm6
 db 08Bh,04Ch,024h,014h ; mov	ecx, dword ptr [esp + 0x14]
 db 0F3h,00Fh,010h,048h,0FCh ; movss	xmm1, dword ptr [eax - 0x4]
 db 0F3h,00Fh,010h,058h,0F8h ; movss	xmm3, dword ptr [eax - 0x8]
 db 0F3h,00Fh,010h,078h,0F4h ; movss	xmm7, dword ptr [eax - 0xc]
 db 023h,04Ch,024h,070h ; and	ecx, dword ptr [esp + 0x70]
 db 0F3h,00Fh,059h,0D1h ; mulss	xmm2, xmm1
 db 0F3h,00Fh,059h,0EBh ; mulss	xmm5, xmm3
 db 0F3h,00Fh,059h,0E7h ; mulss	xmm4, xmm7
 db 066h,00Fh,07Eh,0CEh ; movd	esi, xmm1
 db 0F3h,00Fh,010h,00Bh ; movss	xmm1, dword ptr [ebx]
 db 089h,04Ch,024h,014h ; mov	dword ptr [esp + 0x14], ecx
 db 066h,00Fh,07Eh,0D9h ; movd	ecx, xmm3
 db 0BBh,0FFh,000h,000h,000h ; mov	ebx, 0xff
 db 0F3h,00Fh,059h,0F1h ; mulss	xmm6, xmm1
 db 081h,0FEh,000h,000h,07Fh,03Fh ; cmp	esi, 0x3f7f0000
 db 0F3h,00Fh,058h,0D0h ; addss	xmm2, xmm0
 db 0F3h,00Fh,058h,0E8h ; addss	xmm5, xmm0
 db 0F3h,00Fh,058h,0E0h ; addss	xmm4, xmm0
 db 0F3h,00Fh,058h,0F0h ; addss	xmm6, xmm0
 db 066h,00Fh,07Eh,0D0h ; movd	eax, xmm2
 db 066h,00Fh,07Eh,0EAh ; movd	edx, xmm5
 db 00Fh,0B6h,0C0h ; movzx	eax, al
 db 00Fh,04Dh,0C3h ; cmovge	eax, ebx
 db 085h,0F6h ; test	esi, esi
 db 0BEh,000h,000h,000h,000h ; mov	esi, 0x0
 db 066h,00Fh,07Eh,0E3h ; movd	ebx, xmm4
 db 00Fh,048h,0C6h ; cmovs	eax, esi
 db 0C1h,0E2h,008h ; shl	edx, 0x8
 db 0BEh,000h,0FFh,000h,000h ; mov	esi, 0xff00
 db 081h,0F9h,000h,000h,07Fh,03Fh ; cmp	ecx, 0x3f7f0000
 db 00Fh,0B7h,0D2h ; movzx	edx, dx
 db 00Fh,04Dh,0D6h ; cmovge	edx, esi
 db 085h,0C9h ; test	ecx, ecx
 db 0B9h,000h,000h,000h,000h ; mov	ecx, 0x0
 db 066h,00Fh,07Eh,0FEh ; movd	esi, xmm7
 db 00Fh,048h,0D1h ; cmovs	edx, ecx
 db 00Fh,0B6h,0CBh ; movzx	ecx, bl
 db 0BBh,000h,000h,000h,000h ; mov	ebx, 0x0
 db 009h,0C2h ; or	edx, eax
 db 0C1h,0E1h,010h ; shl	ecx, 0x10
 db 0B8h,000h,000h,0FFh,000h ; mov	eax, 0xff0000
 db 081h,0FEh,000h,000h,07Fh,03Fh ; cmp	esi, 0x3f7f0000
 db 00Fh,04Dh,0C8h ; cmovge	ecx, eax
 db 066h,00Fh,07Eh,0F0h ; movd	eax, xmm6
 db 085h,0F6h ; test	esi, esi
 db 066h,00Fh,07Eh,0CEh ; movd	esi, xmm1
 db 00Fh,048h,0CBh ; cmovs	ecx, ebx
 db 031h,0DBh ; xor	ebx, ebx
 db 009h,0D1h ; or	ecx, edx
 db 0BAh,000h,000h,000h,0FFh ; mov	edx, 0xff000000
 db 0C1h,0E0h,018h ; shl	eax, 0x18
 db 081h,0FEh,000h,000h,07Fh,03Fh ; cmp	esi, 0x3f7f0000
 db 00Fh,04Dh,0C2h ; cmovge	eax, edx
 db 085h,0F6h ; test	esi, esi
 db 08Bh,054h,024h,018h ; mov	edx, dword ptr [esp + 0x18]
 db 08Bh,074h,024h,028h ; mov	esi, dword ptr [esp + 0x28]
 db 00Fh,048h,0C3h ; cmovs	eax, ebx
 db 08Bh,05Ch,024h,020h ; mov	ebx, dword ptr [esp + 0x20]
 db 003h,054h,024h,02Ch ; add	edx, dword ptr [esp + 0x2c]
 db 0FFh,044h,024h,01Ch ; inc	dword ptr [esp + 0x1c]
 db 003h,074h,024h,024h ; add	esi, dword ptr [esp + 0x24]
 db 009h,0C8h ; or	eax, ecx
 db 08Bh,04Ch,024h,040h ; mov	ecx, dword ptr [esp + 0x40]
 db 089h,047h,0F4h ; mov	dword ptr [edi - 0xc], eax
 db 0F2h,00Fh,010h,003h ; movsd	xmm0, qword ptr [ebx]
 db 003h,05Ch,024h,044h ; add	ebx, dword ptr [esp + 0x44]
 db 0F2h,00Fh,011h,047h,0F8h ; movsd	qword ptr [edi - 0x8], xmm0
 db 089h,05Ch,024h,020h ; mov	dword ptr [esp + 0x20], ebx
 db 0F2h,00Fh,010h,001h ; movsd	xmm0, qword ptr [ecx]
 db 003h,04Ch,024h,05Ch ; add	ecx, dword ptr [esp + 0x5c]
 db 0F2h,00Fh,011h,007h ; movsd	qword ptr [edi], xmm0
 db 003h,07Ch,024h,064h ; add	edi, dword ptr [esp + 0x64]
 db 089h,04Ch,024h,040h ; mov	dword ptr [esp + 0x40], ecx
 db 0FFh,04Ch,024h,04Ch ; dec	dword ptr [esp + 0x4c]
 db 00Fh,084h,059h,005h,000h,000h ; je	0x978a <vxgl_fuse_kernel+0x978a>
 db 00Fh,010h,002h ; movups	xmm0, xmmword ptr [edx]
 db 089h,054h,024h,018h ; mov	dword ptr [esp + 0x18], edx
 db 089h,074h,024h,028h ; mov	dword ptr [esp + 0x28], esi
 db 08Bh,075h,008h ; mov	esi, dword ptr [ebp + 0x8]
 db 00Fh,028h,0C8h ; movaps	xmm1, xmm0
 db 00Fh,028h,0D0h ; movaps	xmm2, xmm0
 db 00Fh,0C6h,0C8h,0FFh ; shufps	xmm1, xmm0, 0xff
 db 00Fh,057h,094h,024h,0A0h,000h,000h,000h ; xorps	xmm2, xmmword ptr [esp + 0xa0]
 db 00Fh,028h,0D9h ; movaps	xmm3, xmm1
 db 00Fh,0C2h,0DAh,001h ; cmpltps	xmm3, xmm2
 db 00Fh,028h,0D1h ; movaps	xmm2, xmm1
 db 00Fh,0C2h,0D0h,001h ; cmpltps	xmm2, xmm0
 db 00Fh,050h,0C3h ; movmskps	eax, xmm3
 db 00Fh,050h,0D2h ; movmskps	edx, xmm2
 db 00Fh,057h,0D2h ; xorps	xmm2, xmm2
 db 083h,0C8h,008h ; or	eax, 0x8
 db 083h,0E2h,007h ; and	edx, 0x7
 db 00Fh,0B6h,04Ch,006h,060h ; movzx	ecx, byte ptr [esi + eax + 0x60]
 db 00Ah,04Ch,016h,060h ; or	cl, byte ptr [esi + edx + 0x60]
 db 00Fh,0B6h,0D1h ; movzx	edx, cl
 db 089h,054h,024h,050h ; mov	dword ptr [esp + 0x50], edx
 db 00Fh,085h,033h,0FEh,0FFh,0FFh ; jne	0x90b7 <vxgl_fuse_kernel+0x90b7>
 db 00Fh,02Eh,08Eh,034h,006h,000h,000h ; ucomiss	xmm1, dword ptr [esi + 0x634]
 db 089h,0F0h ; mov	eax, esi
 db 08Bh,074h,024h,010h ; mov	esi, dword ptr [esp + 0x10]
 db 075h,00Ah ; jne	0x929d <vxgl_fuse_kernel+0x929d>
 db 07Ah,008h ; jp	0x929d <vxgl_fuse_kernel+0x929d>
 db 0F3h,00Fh,010h,05Ch,024h,048h ; movss	xmm3, dword ptr [esp + 0x48]
 db 0EBh,017h ; jmp	0x92b4 <vxgl_fuse_kernel+0x92b4>
 db 0F3h,00Fh,010h,05Ch,024h,048h ; movss	xmm3, dword ptr [esp + 0x48]
 db 0F3h,00Fh,05Eh,0D9h ; divss	xmm3, xmm1
 db 00Fh,028h,0CBh ; movaps	xmm1, xmm3
 db 00Fh,0C6h,0CBh,000h ; shufps	xmm1, xmm3, 0x0
 db 00Fh,059h,0C1h ; mulps	xmm0, xmm1
 db 00Fh,028h,0D0h ; movaps	xmm2, xmm0
 db 08Bh,044h,024h,028h ; mov	eax, dword ptr [esp + 0x28]
 db 0C7h,044h,024h,070h,0FFh,0FFh,0FFh,0FFh ; mov	dword ptr [esp + 0x70], 0xffffffff
 db 0E9h,004h,0FEh,0FFh,0FFh ; jmp	0x90c9 <vxgl_fuse_kernel+0x90c9>
 db 08Bh,04Ch,024h,03Ch ; mov	ecx, dword ptr [esp + 0x3c]
 db 08Bh,074h,024h,010h ; mov	esi, dword ptr [esp + 0x10]
 db 08Bh,07Ch,024h,018h ; mov	edi, dword ptr [esp + 0x18]
 db 029h,0F1h ; sub	ecx, esi
 db 00Fh,086h,099h,004h,000h,000h ; jbe	0x9772 <vxgl_fuse_kernel+0x9772>
 db 089h,04Ch,024h,04Ch ; mov	dword ptr [esp + 0x4c], ecx
 db 08Bh,04Ch,024h,02Ch ; mov	ecx, dword ptr [esp + 0x2c]
 db 001h,074h,024h,01Ch ; add	dword ptr [esp + 0x1c], esi
 db 00Fh,028h,0F1h ; movaps	xmm6, xmm1
 db 0F3h,00Fh,010h,07Ch,024h,030h ; movss	xmm7, dword ptr [esp + 0x30]
 db 0C7h,044h,024h,010h,000h,000h,000h,000h ; mov	dword ptr [esp + 0x10], 0x0
 db 0C7h,044h,024h,00Ch,000h,000h,000h,000h ; mov	dword ptr [esp + 0xc], 0x0
 db 00Fh,0AFh,0CEh ; imul	ecx, esi
 db 00Fh,0AFh,0F2h ; imul	esi, edx
 db 08Bh,054h,024h,034h ; mov	edx, dword ptr [esp + 0x34]
 db 08Dh,044h,010h,010h ; lea	eax, [eax + edx + 0x10]
 db 001h,0CFh ; add	edi, ecx
 db 08Bh,04Ch,024h,014h ; mov	ecx, dword ptr [esp + 0x14]
 db 0C7h,044h,024h,014h,03Fh,000h,000h,000h ; mov	dword ptr [esp + 0x14], 0x3f
 db 08Dh,074h,00Eh,008h ; lea	esi, [esi + ecx + 0x8]
 db 089h,0F9h ; mov	ecx, edi
 db 0E9h,024h,001h,000h,000h ; jmp	0x9449 <vxgl_fuse_kernel+0x9449>
 db 089h,054h,024h,034h ; mov	dword ptr [esp + 0x34], edx
 db 0F3h,00Fh,010h,05Ch,024h,048h ; movss	xmm3, dword ptr [esp + 0x48]
 db 08Bh,074h,024h,010h ; mov	esi, dword ptr [esp + 0x10]
 db 08Bh,044h,024h,00Ch ; mov	eax, dword ptr [esp + 0xc]
 db 08Bh,054h,024h,020h ; mov	edx, dword ptr [esp + 0x20]
 db 08Bh,07Ch,024h,028h ; mov	edi, dword ptr [esp + 0x28]
 db 00Fh,059h,0D6h ; mulps	xmm2, xmm6
 db 0F3h,00Fh,010h,06Ch,024h,038h ; movss	xmm5, dword ptr [esp + 0x38]
 db 00Bh,074h,024h,050h ; or	esi, dword ptr [esp + 0x50]
 db 00Fh,028h,0CDh ; movaps	xmm1, xmm5
 db 00Fh,028h,0E5h ; movaps	xmm4, xmm5
 db 080h,0F9h,001h ; cmp	cl, 0x1
 db 089h,074h,024h,010h ; mov	dword ptr [esp + 0x10], esi
 db 00Fh,058h,094h,024h,010h,001h,000h,000h ; addps	xmm2, xmmword ptr [esp + 0x110]
 db 083h,0D8h,0FFh ; sbb	eax, -0x1
 db 089h,044h,024h,00Ch ; mov	dword ptr [esp + 0xc], eax
 db 08Bh,044h,024h,014h ; mov	eax, dword ptr [esp + 0x14]
 db 023h,044h,024h,034h ; and	eax, dword ptr [esp + 0x34]
 db 089h,044h,024h,014h ; mov	dword ptr [esp + 0x14], eax
 db 0B8h,000h,0FFh,000h,000h ; mov	eax, 0xff00
 db 00Fh,011h,057h,0F0h ; movups	xmmword ptr [edi - 0x10], xmm2
 db 0F3h,00Fh,011h,05Fh,0FCh ; movss	dword ptr [edi - 0x4], xmm3
 db 08Bh,07Ch,024h,01Ch ; mov	edi, dword ptr [esp + 0x1c]
 db 088h,00Fh ; mov	byte ptr [edi], cl
 db 0F3h,00Fh,010h,002h ; movss	xmm0, dword ptr [edx]
 db 0F3h,00Fh,010h,05Ah,0FCh ; movss	xmm3, dword ptr [edx - 0x4]
 db 0F3h,00Fh,010h,052h,0F8h ; movss	xmm2, dword ptr [edx - 0x8]
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 0F3h,00Fh,059h,0E3h ; mulss	xmm4, xmm3
 db 0F3h,00Fh,059h,0EAh ; mulss	xmm5, xmm2
 db 066h,00Fh,07Eh,0C3h ; movd	ebx, xmm0
 db 066h,00Fh,07Eh,0DFh ; movd	edi, xmm3
 db 089h,05Ch,024h,070h ; mov	dword ptr [esp + 0x70], ebx
 db 0F3h,00Fh,058h,0CFh ; addss	xmm1, xmm7
 db 0F3h,00Fh,058h,0E7h ; addss	xmm4, xmm7
 db 0F3h,00Fh,058h,0EFh ; addss	xmm5, xmm7
 db 066h,00Fh,07Eh,0CAh ; movd	edx, xmm1
 db 066h,00Fh,07Eh,0E6h ; movd	esi, xmm4
 db 00Fh,0B6h,0CAh ; movzx	ecx, dl
 db 0BAh,0FFh,000h,000h,0FFh ; mov	edx, 0xff0000ff
 db 081h,0C9h,000h,000h,000h,0FFh ; or	ecx, 0xff000000
 db 081h,0FBh,000h,000h,07Fh,03Fh ; cmp	ebx, 0x3f7f0000
 db 066h,00Fh,07Eh,0D3h ; movd	ebx, xmm2
 db 00Fh,04Dh,0CAh ; cmovge	ecx, edx
 db 0C1h,0E6h,008h ; shl	esi, 0x8
 db 066h,00Fh,07Eh,0EAh ; movd	edx, xmm5
 db 081h,0FFh,000h,000h,07Fh,03Fh ; cmp	edi, 0x3f7f0000
 db 00Fh,0B7h,0F6h ; movzx	esi, si
 db 00Fh,04Dh,0F0h ; cmovge	esi, eax
 db 085h,0FFh ; test	edi, edi
 db 0BFh,000h,000h,000h,000h ; mov	edi, 0x0
 db 0B8h,000h,000h,0FFh,000h ; mov	eax, 0xff0000
 db 00Fh,048h,0F7h ; cmovs	esi, edi
 db 0C1h,0E2h,010h ; shl	edx, 0x10
 db 081h,0FBh,000h,000h,07Fh,03Fh ; cmp	ebx, 0x3f7f0000
 db 00Fh,04Dh,0D0h ; cmovge	edx, eax
 db 085h,0DBh ; test	ebx, ebx
 db 0B8h,000h,000h,000h,0FFh ; mov	eax, 0xff000000
 db 00Fh,048h,0D7h ; cmovs	edx, edi
 db 083h,07Ch,024h,070h,000h ; cmp	dword ptr [esp + 0x70], 0x0
 db 00Fh,048h,0C8h ; cmovs	ecx, eax
 db 08Bh,044h,024h,028h ; mov	eax, dword ptr [esp + 0x28]
 db 0FFh,044h,024h,01Ch ; inc	dword ptr [esp + 0x1c]
 db 009h,0F1h ; or	ecx, esi
 db 08Bh,074h,024h,020h ; mov	esi, dword ptr [esp + 0x20]
 db 009h,0D1h ; or	ecx, edx
 db 003h,074h,024h,024h ; add	esi, dword ptr [esp + 0x24]
 db 089h,008h ; mov	dword ptr [eax], ecx
 db 08Bh,04Ch,024h,018h ; mov	ecx, dword ptr [esp + 0x18]
 db 003h,044h,024h,064h ; add	eax, dword ptr [esp + 0x64]
 db 003h,04Ch,024h,02Ch ; add	ecx, dword ptr [esp + 0x2c]
 db 0FFh,04Ch,024h,04Ch ; dec	dword ptr [esp + 0x4c]
 db 00Fh,084h,041h,003h,000h,000h ; je	0x978a <vxgl_fuse_kernel+0x978a>
 db 00Fh,010h,001h ; movups	xmm0, xmmword ptr [ecx]
 db 089h,044h,024h,028h ; mov	dword ptr [esp + 0x28], eax
 db 089h,074h,024h,020h ; mov	dword ptr [esp + 0x20], esi
 db 08Bh,075h,008h ; mov	esi, dword ptr [ebp + 0x8]
 db 089h,04Ch,024h,018h ; mov	dword ptr [esp + 0x18], ecx
 db 00Fh,028h,0C8h ; movaps	xmm1, xmm0
 db 00Fh,028h,0D0h ; movaps	xmm2, xmm0
 db 00Fh,0C6h,0C8h,0FFh ; shufps	xmm1, xmm0, 0xff
 db 00Fh,057h,094h,024h,0A0h,000h,000h,000h ; xorps	xmm2, xmmword ptr [esp + 0xa0]
 db 00Fh,028h,0D9h ; movaps	xmm3, xmm1
 db 00Fh,0C2h,0DAh,001h ; cmpltps	xmm3, xmm2
 db 00Fh,028h,0D1h ; movaps	xmm2, xmm1
 db 00Fh,0C2h,0D0h,001h ; cmpltps	xmm2, xmm0
 db 00Fh,050h,0C3h ; movmskps	eax, xmm3
 db 00Fh,050h,0D2h ; movmskps	edx, xmm2
 db 00Fh,057h,0D2h ; xorps	xmm2, xmm2
 db 083h,0C8h,008h ; or	eax, 0x8
 db 083h,0E2h,007h ; and	edx, 0x7
 db 00Fh,0B6h,04Ch,006h,060h ; movzx	ecx, byte ptr [esi + eax + 0x60]
 db 00Ah,04Ch,016h,060h ; or	cl, byte ptr [esi + edx + 0x60]
 db 00Fh,0B6h,0D1h ; movzx	edx, cl
 db 089h,054h,024h,050h ; mov	dword ptr [esp + 0x50], edx
 db 00Fh,085h,085h,0FEh,0FFh,0FFh ; jne	0x9325 <vxgl_fuse_kernel+0x9325>
 db 00Fh,02Eh,08Eh,034h,006h,000h,000h ; ucomiss	xmm1, dword ptr [esi + 0x634]
 db 089h,0F0h ; mov	eax, esi
 db 08Bh,05Ch,024h,014h ; mov	ebx, dword ptr [esp + 0x14]
 db 08Bh,074h,024h,010h ; mov	esi, dword ptr [esp + 0x10]
 db 08Bh,044h,024h,00Ch ; mov	eax, dword ptr [esp + 0xc]
 db 089h,05Ch,024h,014h ; mov	dword ptr [esp + 0x14], ebx
 db 075h,00Ah ; jne	0x94c5 <vxgl_fuse_kernel+0x94c5>
 db 07Ah,008h ; jp	0x94c5 <vxgl_fuse_kernel+0x94c5>
 db 0F3h,00Fh,010h,05Ch,024h,048h ; movss	xmm3, dword ptr [esp + 0x48]
 db 0EBh,017h ; jmp	0x94dc <vxgl_fuse_kernel+0x94dc>
 db 0F3h,00Fh,010h,05Ch,024h,048h ; movss	xmm3, dword ptr [esp + 0x48]
 db 0F3h,00Fh,05Eh,0D9h ; divss	xmm3, xmm1
 db 00Fh,028h,0CBh ; movaps	xmm1, xmm3
 db 00Fh,0C6h,0CBh,000h ; shufps	xmm1, xmm3, 0x0
 db 00Fh,059h,0C1h ; mulps	xmm0, xmm1
 db 00Fh,028h,0D0h ; movaps	xmm2, xmm0
 db 08Bh,054h,024h,020h ; mov	edx, dword ptr [esp + 0x20]
 db 08Bh,07Ch,024h,028h ; mov	edi, dword ptr [esp + 0x28]
 db 0C7h,044h,024h,034h,0FFh,0FFh,0FFh,0FFh ; mov	dword ptr [esp + 0x34], 0xffffffff
 db 0E9h,04Eh,0FEh,0FFh,0FFh ; jmp	0x933f <vxgl_fuse_kernel+0x933f>
 db 08Bh,074h,024h,03Ch ; mov	esi, dword ptr [esp + 0x3c]
 db 08Bh,04Ch,024h,010h ; mov	ecx, dword ptr [esp + 0x10]
 db 029h,0CEh ; sub	esi, ecx
 db 00Fh,086h,071h,002h,000h,000h ; jbe	0x9772 <vxgl_fuse_kernel+0x9772>
 db 089h,074h,024h,058h ; mov	dword ptr [esp + 0x58], esi
 db 08Bh,074h,024h,02Ch ; mov	esi, dword ptr [esp + 0x2c]
 db 08Bh,05Ch,024h,044h ; mov	ebx, dword ptr [esp + 0x44]
 db 001h,04Ch,024h,01Ch ; add	dword ptr [esp + 0x1c], ecx
 db 00Fh,028h,0F1h ; movaps	xmm6, xmm1
 db 0F3h,00Fh,010h,07Ch,024h,030h ; movss	xmm7, dword ptr [esp + 0x30]
 db 0C7h,044h,024h,010h,000h,000h,000h,000h ; mov	dword ptr [esp + 0x10], 0x0
 db 00Fh,0AFh,0F1h ; imul	esi, ecx
 db 00Fh,0AFh,0D9h ; imul	ebx, ecx
 db 089h,074h,024h,00Ch ; mov	dword ptr [esp + 0xc], esi
 db 089h,0D6h ; mov	esi, edx
 db 001h,0DFh ; add	edi, ebx
 db 00Fh,0AFh,0F1h ; imul	esi, ecx
 db 00Fh,0AFh,04Ch,024h,05Ch ; imul	ecx, dword ptr [esp + 0x5c]
 db 08Bh,054h,024h,00Ch ; mov	edx, dword ptr [esp + 0xc]
 db 089h,07Ch,024h,020h ; mov	dword ptr [esp + 0x20], edi
 db 0C7h,044h,024h,00Ch,000h,000h,000h,000h ; mov	dword ptr [esp + 0xc], 0x0
 db 001h,054h,024h,018h ; add	dword ptr [esp + 0x18], edx
 db 08Bh,054h,024h,014h ; mov	edx, dword ptr [esp + 0x14]
 db 0C7h,044h,024h,014h,03Fh,000h,000h,000h ; mov	dword ptr [esp + 0x14], 0x3f
 db 001h,04Ch,024h,040h ; add	dword ptr [esp + 0x40], ecx
 db 08Bh,04Ch,024h,034h ; mov	ecx, dword ptr [esp + 0x34]
 db 08Dh,074h,016h,008h ; lea	esi, [esi + edx + 0x8]
 db 08Bh,054h,024h,018h ; mov	edx, dword ptr [esp + 0x18]
 db 08Dh,07Ch,008h,01Ch ; lea	edi, [eax + ecx + 0x1c]
 db 0E9h,059h,001h,000h,000h ; jmp	0x96ca <vxgl_fuse_kernel+0x96ca>
 db 089h,07Ch,024h,04Ch ; mov	dword ptr [esp + 0x4c], edi
 db 0F3h,00Fh,010h,05Ch,024h,048h ; movss	xmm3, dword ptr [esp + 0x48]
 db 08Bh,05Ch,024h,010h ; mov	ebx, dword ptr [esp + 0x10]
 db 08Bh,044h,024h,00Ch ; mov	eax, dword ptr [esp + 0xc]
 db 08Bh,054h,024h,028h ; mov	edx, dword ptr [esp + 0x28]
 db 08Bh,074h,024h,050h ; mov	esi, dword ptr [esp + 0x50]
 db 00Fh,059h,0D6h ; mulps	xmm2, xmm6
 db 08Bh,07Ch,024h,01Ch ; mov	edi, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,06Ch,024h,038h ; movss	xmm5, dword ptr [esp + 0x38]
 db 00Bh,05Ch,024h,070h ; or	ebx, dword ptr [esp + 0x70]
 db 00Fh,028h,0CDh ; movaps	xmm1, xmm5
 db 00Fh,028h,0E5h ; movaps	xmm4, xmm5
 db 080h,0F9h,001h ; cmp	cl, 0x1
 db 089h,05Ch,024h,010h ; mov	dword ptr [esp + 0x10], ebx
 db 00Fh,058h,094h,024h,010h,001h,000h,000h ; addps	xmm2, xmmword ptr [esp + 0x110]
 db 083h,0D8h,0FFh ; sbb	eax, -0x1
 db 089h,044h,024h,00Ch ; mov	dword ptr [esp + 0xc], eax
 db 08Bh,044h,024h,014h ; mov	eax, dword ptr [esp + 0x14]
 db 023h,044h,024h,04Ch ; and	eax, dword ptr [esp + 0x4c]
 db 089h,044h,024h,014h ; mov	dword ptr [esp + 0x14], eax
 db 00Fh,011h,056h,0E4h ; movups	xmmword ptr [esi - 0x1c], xmm2
 db 0F3h,00Fh,011h,05Eh,0F0h ; movss	dword ptr [esi - 0x10], xmm3
 db 088h,00Fh ; mov	byte ptr [edi], cl
 db 0F3h,00Fh,010h,002h ; movss	xmm0, dword ptr [edx]
 db 0F3h,00Fh,010h,05Ah,0FCh ; movss	xmm3, dword ptr [edx - 0x4]
 db 0F3h,00Fh,010h,052h,0F8h ; movss	xmm2, dword ptr [edx - 0x8]
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 0F3h,00Fh,059h,0E3h ; mulss	xmm4, xmm3
 db 0F3h,00Fh,059h,0EAh ; mulss	xmm5, xmm2
 db 066h,00Fh,07Eh,0C7h ; movd	edi, xmm0
 db 066h,00Fh,07Eh,0D8h ; movd	eax, xmm3
 db 066h,00Fh,07Eh,0D3h ; movd	ebx, xmm2
 db 089h,044h,024h,070h ; mov	dword ptr [esp + 0x70], eax
 db 089h,07Ch,024h,034h ; mov	dword ptr [esp + 0x34], edi
 db 0F3h,00Fh,058h,0CFh ; addss	xmm1, xmm7
 db 0F3h,00Fh,058h,0E7h ; addss	xmm4, xmm7
 db 0F3h,00Fh,058h,0EFh ; addss	xmm5, xmm7
 db 066h,00Fh,07Eh,0CAh ; movd	edx, xmm1
 db 066h,00Fh,07Eh,0E6h ; movd	esi, xmm4
 db 00Fh,0B6h,0CAh ; movzx	ecx, dl
 db 0BAh,0FFh,000h,000h,0FFh ; mov	edx, 0xff0000ff
 db 081h,0C9h,000h,000h,000h,0FFh ; or	ecx, 0xff000000
 db 081h,0FFh,000h,000h,07Fh,03Fh ; cmp	edi, 0x3f7f0000
 db 08Bh,07Ch,024h,050h ; mov	edi, dword ptr [esp + 0x50]
 db 00Fh,04Dh,0CAh ; cmovge	ecx, edx
 db 0C1h,0E6h,008h ; shl	esi, 0x8
 db 066h,00Fh,07Eh,0EAh ; movd	edx, xmm5
 db 03Dh,000h,000h,07Fh,03Fh ; cmp	eax, 0x3f7f0000
 db 00Fh,0B7h,0F6h ; movzx	esi, si
 db 0B8h,000h,0FFh,000h,000h ; mov	eax, 0xff00
 db 00Fh,04Dh,0F0h ; cmovge	esi, eax
 db 083h,07Ch,024h,070h,000h ; cmp	dword ptr [esp + 0x70], 0x0
 db 0B8h,000h,000h,000h,000h ; mov	eax, 0x0
 db 00Fh,048h,0F0h ; cmovs	esi, eax
 db 0C1h,0E2h,010h ; shl	edx, 0x10
 db 0B8h,000h,000h,0FFh,000h ; mov	eax, 0xff0000
 db 081h,0FBh,000h,000h,07Fh,03Fh ; cmp	ebx, 0x3f7f0000
 db 00Fh,04Dh,0D0h ; cmovge	edx, eax
 db 085h,0DBh ; test	ebx, ebx
 db 0B8h,000h,000h,000h,000h ; mov	eax, 0x0
 db 00Fh,048h,0D0h ; cmovs	edx, eax
 db 083h,07Ch,024h,034h,000h ; cmp	dword ptr [esp + 0x34], 0x0
 db 0B8h,000h,000h,000h,0FFh ; mov	eax, 0xff000000
 db 00Fh,048h,0C8h ; cmovs	ecx, eax
 db 08Bh,044h,024h,020h ; mov	eax, dword ptr [esp + 0x20]
 db 0FFh,044h,024h,01Ch ; inc	dword ptr [esp + 0x1c]
 db 009h,0F1h ; or	ecx, esi
 db 08Bh,074h,024h,028h ; mov	esi, dword ptr [esp + 0x28]
 db 009h,0D1h ; or	ecx, edx
 db 08Bh,054h,024h,018h ; mov	edx, dword ptr [esp + 0x18]
 db 003h,074h,024h,024h ; add	esi, dword ptr [esp + 0x24]
 db 089h,04Fh,0F4h ; mov	dword ptr [edi - 0xc], ecx
 db 08Bh,04Ch,024h,040h ; mov	ecx, dword ptr [esp + 0x40]
 db 003h,054h,024h,02Ch ; add	edx, dword ptr [esp + 0x2c]
 db 0F2h,00Fh,010h,000h ; movsd	xmm0, qword ptr [eax]
 db 003h,044h,024h,044h ; add	eax, dword ptr [esp + 0x44]
 db 0F2h,00Fh,011h,047h,0F8h ; movsd	qword ptr [edi - 0x8], xmm0
 db 089h,044h,024h,020h ; mov	dword ptr [esp + 0x20], eax
 db 0F2h,00Fh,010h,001h ; movsd	xmm0, qword ptr [ecx]
 db 003h,04Ch,024h,05Ch ; add	ecx, dword ptr [esp + 0x5c]
 db 0F2h,00Fh,011h,007h ; movsd	qword ptr [edi], xmm0
 db 003h,07Ch,024h,064h ; add	edi, dword ptr [esp + 0x64]
 db 089h,04Ch,024h,040h ; mov	dword ptr [esp + 0x40], ecx
 db 0FFh,04Ch,024h,058h ; dec	dword ptr [esp + 0x58]
 db 00Fh,084h,0C0h,000h,000h,000h ; je	0x978a <vxgl_fuse_kernel+0x978a>
 db 00Fh,010h,002h ; movups	xmm0, xmmword ptr [edx]
 db 089h,054h,024h,018h ; mov	dword ptr [esp + 0x18], edx
 db 089h,074h,024h,028h ; mov	dword ptr [esp + 0x28], esi
 db 08Bh,075h,008h ; mov	esi, dword ptr [ebp + 0x8]
 db 089h,07Ch,024h,050h ; mov	dword ptr [esp + 0x50], edi
 db 00Fh,028h,0C8h ; movaps	xmm1, xmm0
 db 00Fh,028h,0D0h ; movaps	xmm2, xmm0
 db 00Fh,0C6h,0C8h,0FFh ; shufps	xmm1, xmm0, 0xff
 db 00Fh,057h,094h,024h,0A0h,000h,000h,000h ; xorps	xmm2, xmmword ptr [esp + 0xa0]
 db 00Fh,028h,0D9h ; movaps	xmm3, xmm1
 db 00Fh,0C2h,0DAh,001h ; cmpltps	xmm3, xmm2
 db 00Fh,028h,0D1h ; movaps	xmm2, xmm1
 db 00Fh,0C2h,0D0h,001h ; cmpltps	xmm2, xmm0
 db 00Fh,050h,0C3h ; movmskps	eax, xmm3
 db 00Fh,050h,0D2h ; movmskps	edx, xmm2
 db 00Fh,057h,0D2h ; xorps	xmm2, xmm2
 db 083h,0C8h,008h ; or	eax, 0x8
 db 083h,0E2h,007h ; and	edx, 0x7
 db 00Fh,0B6h,04Ch,006h,060h ; movzx	ecx, byte ptr [esi + eax + 0x60]
 db 00Ah,04Ch,016h,060h ; or	cl, byte ptr [esi + edx + 0x60]
 db 00Fh,0B6h,0F9h ; movzx	edi, cl
 db 089h,07Ch,024h,070h ; mov	dword ptr [esp + 0x70], edi
 db 00Fh,085h,050h,0FEh,0FFh,0FFh ; jne	0x9571 <vxgl_fuse_kernel+0x9571>
 db 00Fh,02Eh,08Eh,034h,006h,000h,000h ; ucomiss	xmm1, dword ptr [esi + 0x634]
 db 089h,0F0h ; mov	eax, esi
 db 08Bh,05Ch,024h,014h ; mov	ebx, dword ptr [esp + 0x14]
 db 08Bh,044h,024h,00Ch ; mov	eax, dword ptr [esp + 0xc]
 db 089h,05Ch,024h,014h ; mov	dword ptr [esp + 0x14], ebx
 db 075h,00Ah ; jne	0x9742 <vxgl_fuse_kernel+0x9742>
 db 07Ah,008h ; jp	0x9742 <vxgl_fuse_kernel+0x9742>
 db 0F3h,00Fh,010h,05Ch,024h,048h ; movss	xmm3, dword ptr [esp + 0x48]
 db 0EBh,017h ; jmp	0x9759 <vxgl_fuse_kernel+0x9759>
 db 0F3h,00Fh,010h,05Ch,024h,048h ; movss	xmm3, dword ptr [esp + 0x48]
 db 0F3h,00Fh,05Eh,0D9h ; divss	xmm3, xmm1
 db 00Fh,028h,0CBh ; movaps	xmm1, xmm3
 db 00Fh,0C6h,0CBh,000h ; shufps	xmm1, xmm3, 0x0
 db 00Fh,059h,0C1h ; mulps	xmm0, xmm1
 db 00Fh,028h,0D0h ; movaps	xmm2, xmm0
 db 08Bh,054h,024h,028h ; mov	edx, dword ptr [esp + 0x28]
 db 08Bh,074h,024h,050h ; mov	esi, dword ptr [esp + 0x50]
 db 08Bh,05Ch,024h,010h ; mov	ebx, dword ptr [esp + 0x10]
 db 0C7h,044h,024h,04Ch,0FFh,0FFh,0FFh,0FFh ; mov	dword ptr [esp + 0x4c], 0xffffffff
 db 0E9h,019h,0FEh,0FFh,0FFh ; jmp	0x958b <vxgl_fuse_kernel+0x958b>
 db 0C7h,044h,024h,014h,03Fh,000h,000h,000h ; mov	dword ptr [esp + 0x14], 0x3f
 db 0C7h,044h,024h,00Ch,000h,000h,000h,000h ; mov	dword ptr [esp + 0xc], 0x0
 db 0C7h,044h,024h,010h,000h,000h,000h,000h ; mov	dword ptr [esp + 0x10], 0x0
 db 08Bh,04Dh,008h ; mov	ecx, dword ptr [ebp + 0x8]
 db 08Bh,054h,024h,010h ; mov	edx, dword ptr [esp + 0x10]
 db 08Bh,041h,05Ch ; mov	eax, dword ptr [ecx + 0x5c]
 db 009h,010h ; or	dword ptr [eax], edx
 db 08Bh,054h,024h,014h ; mov	edx, dword ptr [esp + 0x14]
 db 08Bh,041h,05Ch ; mov	eax, dword ptr [ecx + 0x5c]
 db 021h,050h,004h ; and	dword ptr [eax + 0x4], edx
 db 08Bh,054h,024h,00Ch ; mov	edx, dword ptr [esp + 0xc]
 db 08Bh,041h,05Ch ; mov	eax, dword ptr [ecx + 0x5c]
 db 001h,050h,008h ; add	dword ptr [eax + 0x8], edx
 db 083h,0BCh,024h,09Ch,001h,000h,000h,000h ; cmp	dword ptr [esp + 0x19c], 0x0
 db 075h,033h ; jne	0x97e7 <vxgl_fuse_kernel+0x97e7>
 db 00Fh,0AEh,09Ch,024h,0A4h,001h,000h,000h ; stmxcsr	dword ptr [esp + 0x1a4]
 db 08Bh,084h,024h,0A4h,001h,000h,000h ; mov	eax, dword ptr [esp + 0x1a4]
 db 033h,084h,024h,05Ch,001h,000h,000h ; xor	eax, dword ptr [esp + 0x15c]
 db 0A9h,0C0h,0FFh,000h,000h ; test	eax, 0xffc0
 db 074h,016h ; je	0x97e7 <vxgl_fuse_kernel+0x97e7>
 db 08Bh,084h,024h,05Ch,001h,000h,000h ; mov	eax, dword ptr [esp + 0x15c]
 db 089h,084h,024h,0A0h,001h,000h,000h ; mov	dword ptr [esp + 0x1a0], eax
 db 00Fh,0AEh,094h,024h,0A0h,001h,000h,000h ; ldmxcsr	dword ptr [esp + 0x1a0]
 db 08Bh,044h,024h,03Ch ; mov	eax, dword ptr [esp + 0x3c]
 db 08Dh,065h,0F4h ; lea	esp, [ebp - 0xc]
 db 05Eh ; pop	esi
 db 05Fh ; pop	edi
 db 05Bh ; pop	ebx
 db 05Dh ; pop	ebp
 db 0C3h ; ret
 db 08Bh,04Ch,024h,03Ch ; mov	ecx, dword ptr [esp + 0x3c]
 db 08Bh,07Ch,024h,010h ; mov	edi, dword ptr [esp + 0x10]
 db 00Fh,028h,09Ch,024h,0E0h,000h,000h,000h ; movaps	xmm3, xmmword ptr [esp + 0xe0]
 db 00Fh,028h,064h,024h,070h ; movaps	xmm4, xmmword ptr [esp + 0x70]
 db 00Fh,028h,0ACh,024h,0B0h,000h,000h,000h ; movaps	xmm5, xmmword ptr [esp + 0xb0]
 db 00Fh,028h,0B4h,024h,0F0h,000h,000h,000h ; movaps	xmm6, xmmword ptr [esp + 0xf0]
 db 029h,0F9h ; sub	ecx, edi
 db 076h,08Eh ; jbe	0x97aa <vxgl_fuse_kernel+0x97aa>
 db 089h,04Ch,024h,018h ; mov	dword ptr [esp + 0x18], ecx
 db 08Bh,04Ch,024h,058h ; mov	ecx, dword ptr [esp + 0x58]
 db 00Fh,028h,094h,024h,010h,001h,000h,000h ; movaps	xmm2, xmmword ptr [esp + 0x110]
 db 00Fh,0AFh,0CFh ; imul	ecx, edi
 db 00Fh,0AFh,0FAh ; imul	edi, edx
 db 08Dh,074h,019h,00Ch ; lea	esi, [ecx + ebx + 0xc]
 db 08Bh,04Ch,024h,014h ; mov	ecx, dword ptr [esp + 0x14]
 db 08Dh,07Ch,00Fh,003h ; lea	edi, [edi + ecx + 0x3]
 db 08Bh,04Ch,024h,034h ; mov	ecx, dword ptr [esp + 0x34]
 db 08Dh,044h,008h,010h ; lea	eax, [eax + ecx + 0x10]
 db 0F3h,00Fh,010h,046h,0F4h ; movss	xmm0, dword ptr [esi - 0xc]
 db 00Fh,0B7h,04Fh,0FEh ; movzx	ecx, word ptr [edi - 0x2]
 db 00Fh,0B6h,05Fh,0FDh ; movzx	ebx, byte ptr [edi - 0x3]
 db 00Fh,0B6h,017h ; movzx	edx, byte ptr [edi]
 db 003h,07Ch,024h,024h ; add	edi, dword ptr [esp + 0x24]
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 066h,0C1h,0C1h,008h ; rol	cx, 0x8
 db 0C1h,0E3h,010h ; shl	ebx, 0x10
 db 0C1h,0E2h,018h ; shl	edx, 0x18
 db 00Fh,0B7h,0C9h ; movzx	ecx, cx
 db 009h,0CBh ; or	ebx, ecx
 db 009h,0DAh ; or	edx, ebx
 db 0F3h,00Fh,058h,0C2h ; addss	xmm0, xmm2
 db 0F3h,00Fh,011h,040h,0F0h ; movss	dword ptr [eax - 0x10], xmm0
 db 0F3h,00Fh,010h,046h,0F8h ; movss	xmm0, dword ptr [esi - 0x8]
 db 0F3h,00Fh,059h,0C6h ; mulss	xmm0, xmm6
 db 0F3h,00Fh,058h,0C5h ; addss	xmm0, xmm5
 db 0F3h,00Fh,011h,040h,0F4h ; movss	dword ptr [eax - 0xc], xmm0
 db 0F3h,00Fh,010h,046h,0FCh ; movss	xmm0, dword ptr [esi - 0x4]
 db 0F3h,00Fh,059h,0C3h ; mulss	xmm0, xmm3
 db 0F3h,00Fh,058h,0C4h ; addss	xmm0, xmm4
 db 0F3h,00Fh,011h,040h,0F8h ; movss	dword ptr [eax - 0x8], xmm0
 db 0F3h,00Fh,010h,006h ; movss	xmm0, dword ptr [esi]
 db 003h,074h,024h,058h ; add	esi, dword ptr [esp + 0x58]
 db 0F3h,00Fh,011h,040h,0FCh ; movss	dword ptr [eax - 0x4], xmm0
 db 089h,010h ; mov	dword ptr [eax], edx
 db 003h,044h,024h,064h ; add	eax, dword ptr [esp + 0x64]
 db 0FFh,04Ch,024h,018h ; dec	dword ptr [esp + 0x18]
 db 075h,091h ; jne	0x9846 <vxgl_fuse_kernel+0x9846>
 db 0E9h,0F0h,0FEh,0FFh,0FFh ; jmp	0x97aa <vxgl_fuse_kernel+0x97aa>
 db 08Bh,07Ch,024h,03Ch ; mov	edi, dword ptr [esp + 0x3c]
 db 08Bh,074h,024h,010h ; mov	esi, dword ptr [esp + 0x10]
 db 029h,0F7h ; sub	edi, esi
 db 00Fh,086h,0E0h,0FEh,0FFh,0FFh ; jbe	0x97aa <vxgl_fuse_kernel+0x97aa>
 db 08Bh,04Ch,024h,058h ; mov	ecx, dword ptr [esp + 0x58]
 db 0F3h,00Fh,010h,074h,024h,038h ; movss	xmm6, dword ptr [esp + 0x38]
 db 0F3h,00Fh,010h,07Ch,024h,030h ; movss	xmm7, dword ptr [esp + 0x30]
 db 00Fh,0AFh,0CEh ; imul	ecx, esi
 db 00Fh,0AFh,0F2h ; imul	esi, edx
 db 08Dh,054h,019h,00Ch ; lea	edx, [ecx + ebx + 0xc]
 db 08Bh,04Ch,024h,014h ; mov	ecx, dword ptr [esp + 0x14]
 db 08Dh,074h,00Eh,00Ch ; lea	esi, [esi + ecx + 0xc]
 db 08Bh,04Ch,024h,034h ; mov	ecx, dword ptr [esp + 0x34]
 db 08Dh,044h,008h,010h ; lea	eax, [eax + ecx + 0x10]
 db 0F3h,00Fh,010h,046h,0FCh ; movss	xmm0, dword ptr [esi - 0x4]
 db 00Fh,028h,0CEh ; movaps	xmm1, xmm6
 db 0F3h,00Fh,010h,062h,0F4h ; movss	xmm4, dword ptr [edx - 0xc]
 db 0F3h,00Fh,010h,05Eh,0F8h ; movss	xmm3, dword ptr [esi - 0x8]
 db 00Fh,028h,0EEh ; movaps	xmm5, xmm6
 db 00Fh,028h,0D6h ; movaps	xmm2, xmm6
 db 089h,054h,024h,01Ch ; mov	dword ptr [esp + 0x1c], edx
 db 089h,074h,024h,010h ; mov	dword ptr [esp + 0x10], esi
 db 089h,044h,024h,018h ; mov	dword ptr [esp + 0x18], eax
 db 089h,07Ch,024h,014h ; mov	dword ptr [esp + 0x14], edi
 db 0BFh,000h,0FFh,000h,000h ; mov	edi, 0xff00
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 0F3h,00Fh,059h,0A4h,024h,030h,001h,000h,000h ; mulss	xmm4, dword ptr [esp + 0x130]
 db 0F3h,00Fh,059h,0EBh ; mulss	xmm5, xmm3
 db 066h,00Fh,07Eh,0C3h ; movd	ebx, xmm0
 db 0F3h,00Fh,010h,006h ; movss	xmm0, dword ptr [esi]
 db 0F3h,00Fh,058h,0A4h,024h,010h,001h,000h,000h ; addss	xmm4, dword ptr [esp + 0x110]
 db 081h,0FBh,000h,000h,07Fh,03Fh ; cmp	ebx, 0x3f7f0000
 db 0F3h,00Fh,058h,0CFh ; addss	xmm1, xmm7
 db 0F3h,00Fh,058h,0EFh ; addss	xmm5, xmm7
 db 066h,00Fh,07Eh,0C9h ; movd	ecx, xmm1
 db 0F3h,00Fh,010h,04Eh,0F4h ; movss	xmm1, dword ptr [esi - 0xc]
 db 0F3h,00Fh,011h,060h,0F0h ; movss	dword ptr [eax - 0x10], xmm4
 db 0BEh,0FFh,000h,000h,000h ; mov	esi, 0xff
 db 0B8h,000h,000h,000h,000h ; mov	eax, 0x0
 db 0F3h,00Fh,059h,0D1h ; mulss	xmm2, xmm1
 db 00Fh,0B6h,0D1h ; movzx	edx, cl
 db 08Bh,04Ch,024h,01Ch ; mov	ecx, dword ptr [esp + 0x1c]
 db 0F3h,00Fh,010h,061h,0F8h ; movss	xmm4, dword ptr [ecx - 0x8]
 db 00Fh,04Dh,0D6h ; cmovge	edx, esi
 db 066h,00Fh,07Eh,0DEh ; movd	esi, xmm3
 db 00Fh,028h,0DEh ; movaps	xmm3, xmm6
 db 066h,00Fh,07Eh,0E9h ; movd	ecx, xmm5
 db 085h,0DBh ; test	ebx, ebx
 db 0F3h,00Fh,059h,0A4h,024h,0F0h,000h,000h,000h ; mulss	xmm4, dword ptr [esp + 0xf0]
 db 0F3h,00Fh,058h,0D7h ; addss	xmm2, xmm7
 db 0F3h,00Fh,059h,0D8h ; mulss	xmm3, xmm0
 db 00Fh,048h,0D0h ; cmovs	edx, eax
 db 08Bh,044h,024h,018h ; mov	eax, dword ptr [esp + 0x18]
 db 0F3h,00Fh,058h,0A4h,024h,0B0h,000h,000h,000h ; addss	xmm4, dword ptr [esp + 0xb0]
 db 0C1h,0E1h,008h ; shl	ecx, 0x8
 db 00Fh,0B7h,0D9h ; movzx	ebx, cx
 db 081h,0FEh,000h,000h,07Fh,03Fh ; cmp	esi, 0x3f7f0000
 db 0F3h,00Fh,058h,0DFh ; addss	xmm3, xmm7
 db 00Fh,04Dh,0DFh ; cmovge	ebx, edi
 db 085h,0F6h ; test	esi, esi
 db 08Bh,07Ch,024h,01Ch ; mov	edi, dword ptr [esp + 0x1c]
 db 0BEh,000h,000h,0FFh,000h ; mov	esi, 0xff0000
 db 066h,00Fh,07Eh,0D1h ; movd	ecx, xmm2
 db 0F3h,00Fh,011h,060h,0F4h ; movss	dword ptr [eax - 0xc], xmm4
 db 0B8h,000h,000h,000h,000h ; mov	eax, 0x0
 db 00Fh,048h,0D8h ; cmovs	ebx, eax
 db 066h,00Fh,07Eh,0C8h ; movd	eax, xmm1
 db 0F3h,00Fh,010h,04Fh,0FCh ; movss	xmm1, dword ptr [edi - 0x4]
 db 066h,00Fh,07Eh,0C7h ; movd	edi, xmm0
 db 00Fh,0B6h,0C9h ; movzx	ecx, cl
 db 009h,0D3h ; or	ebx, edx
 db 0F3h,00Fh,059h,08Ch,024h,0E0h,000h,000h,000h ; mulss	xmm1, dword ptr [esp + 0xe0]
 db 0C1h,0E1h,010h ; shl	ecx, 0x10
 db 066h,00Fh,07Eh,0DAh ; movd	edx, xmm3
 db 0F3h,00Fh,058h,04Ch,024h,070h ; addss	xmm1, dword ptr [esp + 0x70]
 db 03Dh,000h,000h,07Fh,03Fh ; cmp	eax, 0x3f7f0000
 db 00Fh,04Dh,0CEh ; cmovge	ecx, esi
 db 085h,0C0h ; test	eax, eax
 db 0B8h,000h,000h,000h,000h ; mov	eax, 0x0
 db 08Bh,074h,024h,010h ; mov	esi, dword ptr [esp + 0x10]
 db 00Fh,048h,0C8h ; cmovs	ecx, eax
 db 0C1h,0E2h,018h ; shl	edx, 0x18
 db 0B8h,000h,000h,000h,0FFh ; mov	eax, 0xff000000
 db 009h,0D9h ; or	ecx, ebx
 db 08Bh,05Ch,024h,01Ch ; mov	ebx, dword ptr [esp + 0x1c]
 db 081h,0FFh,000h,000h,07Fh,03Fh ; cmp	edi, 0x3f7f0000
 db 00Fh,04Dh,0D0h ; cmovge	edx, eax
 db 08Bh,044h,024h,018h ; mov	eax, dword ptr [esp + 0x18]
 db 085h,0FFh ; test	edi, edi
 db 08Bh,07Ch,024h,014h ; mov	edi, dword ptr [esp + 0x14]
 db 0F3h,00Fh,011h,048h,0F8h ; movss	dword ptr [eax - 0x8], xmm1
 db 0B8h,000h,000h,000h,000h ; mov	eax, 0x0
 db 00Fh,048h,0D0h ; cmovs	edx, eax
 db 0F3h,00Fh,010h,003h ; movss	xmm0, dword ptr [ebx]
 db 08Bh,044h,024h,018h ; mov	eax, dword ptr [esp + 0x18]
 db 003h,074h,024h,024h ; add	esi, dword ptr [esp + 0x24]
 db 0F3h,00Fh,011h,040h,0FCh ; movss	dword ptr [eax - 0x4], xmm0
 db 009h,0CAh ; or	edx, ecx
 db 08Bh,044h,024h,018h ; mov	eax, dword ptr [esp + 0x18]
 db 089h,010h ; mov	dword ptr [eax], edx
 db 08Bh,054h,024h,01Ch ; mov	edx, dword ptr [esp + 0x1c]
 db 08Bh,044h,024h,018h ; mov	eax, dword ptr [esp + 0x18]
 db 003h,054h,024h,058h ; add	edx, dword ptr [esp + 0x58]
 db 003h,044h,024h,064h ; add	eax, dword ptr [esp + 0x64]
 db 04Fh ; dec	edi
 db 00Fh,085h,07Fh,0FEh,0FFh,0FFh ; jne	0x98f4 <vxgl_fuse_kernel+0x98f4>
 db 0E9h,030h,0FDh,0FFh,0FFh ; jmp	0x97aa <vxgl_fuse_kernel+0x97aa>
 db 08Bh,04Ch,024h,03Ch ; mov	ecx, dword ptr [esp + 0x3c]
 db 08Bh,044h,024h,010h ; mov	eax, dword ptr [esp + 0x10]
 db 029h,0C1h ; sub	ecx, eax
 db 00Fh,086h,020h,0FDh,0FFh,0FFh ; jbe	0x97aa <vxgl_fuse_kernel+0x97aa>
 db 08Bh,074h,024h,044h ; mov	esi, dword ptr [esp + 0x44]
 db 089h,04Ch,024h,018h ; mov	dword ptr [esp + 0x18], ecx
 db 08Bh,04Ch,024h,058h ; mov	ecx, dword ptr [esp + 0x58]
 db 00Fh,0AFh,0D0h ; imul	edx, eax
 db 00Fh,028h,094h,024h,010h,001h,000h,000h ; movaps	xmm2, xmmword ptr [esp + 0x110]
 db 00Fh,0AFh,0C8h ; imul	ecx, eax
 db 00Fh,0AFh,0F0h ; imul	esi, eax
 db 00Fh,0AFh,044h,024h,05Ch ; imul	eax, dword ptr [esp + 0x5c]
 db 08Dh,04Ch,019h,00Ch ; lea	ecx, [ecx + ebx + 0xc]
 db 08Bh,05Ch,024h,014h ; mov	ebx, dword ptr [esp + 0x14]
 db 001h,0F7h ; add	edi, esi
 db 08Bh,074h,024h,040h ; mov	esi, dword ptr [esp + 0x40]
 db 08Dh,054h,01Ah,003h ; lea	edx, [edx + ebx + 0x3]
 db 001h,0C6h ; add	esi, eax
 db 08Bh,05Ch,024h,00Ch ; mov	ebx, dword ptr [esp + 0xc]
 db 0F3h,00Fh,010h,041h,0F4h ; movss	xmm0, dword ptr [ecx - 0xc]
 db 00Fh,0B7h,042h,0FEh ; movzx	eax, word ptr [edx - 0x2]
 db 089h,074h,024h,040h ; mov	dword ptr [esp + 0x40], esi
 db 00Fh,0B6h,032h ; movzx	esi, byte ptr [edx]
 db 089h,07Ch,024h,020h ; mov	dword ptr [esp + 0x20], edi
 db 00Fh,0B6h,07Ah,0FDh ; movzx	edi, byte ptr [edx - 0x3]
 db 003h,054h,024h,024h ; add	edx, dword ptr [esp + 0x24]
 db 0F3h,00Fh,059h,0C1h ; mulss	xmm0, xmm1
 db 066h,0C1h,0C0h,008h ; rol	ax, 0x8
 db 0C1h,0E7h,010h ; shl	edi, 0x10
 db 0C1h,0E6h,018h ; shl	esi, 0x18
 db 00Fh,0B7h,0C0h ; movzx	eax, ax
 db 009h,0C7h ; or	edi, eax
 db 009h,0FEh ; or	esi, edi
 db 08Bh,07Ch,024h,020h ; mov	edi, dword ptr [esp + 0x20]
 db 0F3h,00Fh,058h,0C2h ; addss	xmm0, xmm2
 db 0F3h,00Fh,011h,003h ; movss	dword ptr [ebx], xmm0
 db 0F3h,00Fh,010h,041h,0F8h ; movss	xmm0, dword ptr [ecx - 0x8]
 db 0F3h,00Fh,059h,0C6h ; mulss	xmm0, xmm6
 db 0F3h,00Fh,058h,0C5h ; addss	xmm0, xmm5
 db 0F3h,00Fh,011h,043h,004h ; movss	dword ptr [ebx + 0x4], xmm0
 db 0F3h,00Fh,010h,041h,0FCh ; movss	xmm0, dword ptr [ecx - 0x4]
 db 0F3h,00Fh,059h,0C3h ; mulss	xmm0, xmm3
 db 0F3h,00Fh,058h,0C4h ; addss	xmm0, xmm4
 db 0F3h,00Fh,011h,043h,008h ; movss	dword ptr [ebx + 0x8], xmm0
 db 0F3h,00Fh,010h,001h ; movss	xmm0, dword ptr [ecx]
 db 003h,04Ch,024h,058h ; add	ecx, dword ptr [esp + 0x58]
 db 0F3h,00Fh,011h,043h,00Ch ; movss	dword ptr [ebx + 0xc], xmm0
 db 089h,073h,010h ; mov	dword ptr [ebx + 0x10], esi
 db 08Bh,074h,024h,040h ; mov	esi, dword ptr [esp + 0x40]
 db 0F2h,00Fh,010h,007h ; movsd	xmm0, qword ptr [edi]
 db 003h,07Ch,024h,044h ; add	edi, dword ptr [esp + 0x44]
 db 0F2h,00Fh,011h,043h,014h ; movsd	qword ptr [ebx + 0x14], xmm0
 db 0F2h,00Fh,010h,006h ; movsd	xmm0, qword ptr [esi]
 db 003h,074h,024h,05Ch ; add	esi, dword ptr [esp + 0x5c]
 db 0F2h,00Fh,011h,043h,01Ch ; movsd	qword ptr [ebx + 0x1c], xmm0
 db 003h,05Ch,024h,064h ; add	ebx, dword ptr [esp + 0x64]
 db 0FFh,04Ch,024h,018h ; dec	dword ptr [esp + 0x18]
 db 00Fh,085h,063h,0FFh,0FFh,0FFh ; jne	0x9ac4 <vxgl_fuse_kernel+0x9ac4>
 db 0E9h,044h,0FCh,0FFh,0FFh ; jmp	0x97aa <vxgl_fuse_kernel+0x97aa>
 db 08Bh,04Ch,024h,03Ch ; mov	ecx, dword ptr [esp + 0x3c]
 db 08Bh,044h,024h,010h ; mov	eax, dword ptr [esp + 0x10]
 db 029h,0C1h ; sub	ecx, eax
 db 00Fh,086h,034h,0FCh,0FFh,0FFh ; jbe	0x97aa <vxgl_fuse_kernel+0x97aa>
 db 089h,04Ch,024h,02Ch ; mov	dword ptr [esp + 0x2c], ecx
 db 08Bh,04Ch,024h,058h ; mov	ecx, dword ptr [esp + 0x58]
 db 08Bh,074h,024h,044h ; mov	esi, dword ptr [esp + 0x44]
 db 00Fh,0AFh,0D0h ; imul	edx, eax
 db 0F3h,00Fh,010h,074h,024h,038h ; movss	xmm6, dword ptr [esp + 0x38]
 db 0F3h,00Fh,010h,07Ch,024h,030h ; movss	xmm7, dword ptr [esp + 0x30]
 db 00Fh,0AFh,0C8h ; imul	ecx, eax
 db 00Fh,0AFh,0F0h ; imul	esi, eax
 db 00Fh,0AFh,044h,024h,05Ch ; imul	eax, dword ptr [esp + 0x5c]
 db 08Dh,05Ch,019h,00Ch ; lea	ebx, [ecx + ebx + 0xc]
 db 08Bh,04Ch,024h,014h ; mov	ecx, dword ptr [esp + 0x14]
 db 001h,0F7h ; add	edi, esi
 db 08Dh,04Ch,00Ah,00Ch ; lea	ecx, [edx + ecx + 0xc]
 db 08Bh,054h,024h,040h ; mov	edx, dword ptr [esp + 0x40]
 db 001h,0C2h ; add	edx, eax
 db 08Bh,044h,024h,00Ch ; mov	eax, dword ptr [esp + 0xc]
 db 0F3h,00Fh,010h,041h,0FCh ; movss	xmm0, dword ptr [ecx - 0x4]
 db 00Fh,028h,0CEh ; movaps	xmm1, xmm6
 db 0F3h,00Fh,010h,063h,0F4h ; movss	xmm4, dword ptr [ebx - 0xc]
 db 0F3h,00Fh,010h,059h,0F8h ; movss	xmm3, dword ptr [ecx - 0x8]
 db 00Fh,028h,0EEh ; movaps	xmm5, xmm6
 db 089h,05Ch,024h,018h ; mov	dword ptr [esp + 0x18], ebx
 db 00Fh,028h,0D6h ; movaps	xmm2, xmm6
 db 089h,07Ch,024h,020h ; mov	dword ptr [esp + 0x20], edi
 db 089h,044h,024h,00Ch ; mov	dword ptr [esp + 0xc], eax
 db 089h,054h,024h,040h ; mov	dword ptr [esp + 0x40], edx
 db 0BAh,000h,000h,000h,000h ; mov	edx, 0x0
 db 089h,04Ch,024h,01Ch ; mov	dword ptr [esp + 0x1c], ecx
 db 0F3h,00Fh,059h,0C8h ; mulss	xmm1, xmm0
 db 0F3h,00Fh,059h,0A4h,024h,030h,001h,000h,000h ; mulss	xmm4, dword ptr [esp + 0x130]
 db 0F3h,00Fh,059h,0EBh ; mulss	xmm5, xmm3
 db 066h,00Fh,07Eh,0C7h ; movd	edi, xmm0
 db 0F3h,00Fh,010h,001h ; movss	xmm0, dword ptr [ecx]
 db 0F3h,00Fh,058h,0A4h,024h,010h,001h,000h,000h ; addss	xmm4, dword ptr [esp + 0x110]
 db 081h,0FFh,000h,000h,07Fh,03Fh ; cmp	edi, 0x3f7f0000
 db 0F3h,00Fh,058h,0CFh ; addss	xmm1, xmm7
 db 0F3h,00Fh,058h,0EFh ; addss	xmm5, xmm7
 db 066h,00Fh,07Eh,0CBh ; movd	ebx, xmm1
 db 0F3h,00Fh,010h,049h,0F4h ; movss	xmm1, dword ptr [ecx - 0xc]
 db 0F3h,00Fh,011h,020h ; movss	dword ptr [eax], xmm4
 db 08Bh,044h,024h,018h ; mov	eax, dword ptr [esp + 0x18]
 db 0B9h,000h,0FFh,000h,000h ; mov	ecx, 0xff00
 db 0F3h,00Fh,059h,0D1h ; mulss	xmm2, xmm1
 db 0F3h,00Fh,010h,060h,0F8h ; movss	xmm4, dword ptr [eax - 0x8]
 db 0B8h,0FFh,000h,000h,000h ; mov	eax, 0xff
 db 0F3h,00Fh,059h,0A4h,024h,0F0h,000h,000h,000h ; mulss	xmm4, dword ptr [esp + 0xf0]
 db 00Fh,0B6h,0F3h ; movzx	esi, bl
 db 066h,00Fh,07Eh,0EBh ; movd	ebx, xmm5
 db 0F3h,00Fh,058h,0A4h,024h,0B0h,000h,000h,000h ; addss	xmm4, dword ptr [esp + 0xb0]
 db 00Fh,04Dh,0F0h ; cmovge	esi, eax
 db 085h,0FFh ; test	edi, edi
 db 066h,00Fh,07Eh,0DFh ; movd	edi, xmm3
 db 00Fh,028h,0DEh ; movaps	xmm3, xmm6
 db 0F3h,00Fh,058h,0D7h ; addss	xmm2, xmm7
 db 0F3h,00Fh,059h,0D8h ; mulss	xmm3, xmm0
 db 00Fh,048h,0F2h ; cmovs	esi, edx
 db 0C1h,0E3h,008h ; shl	ebx, 0x8
 db 081h,0FFh,000h,000h,07Fh,03Fh ; cmp	edi, 0x3f7f0000
 db 00Fh,0B7h,0DBh ; movzx	ebx, bx
 db 00Fh,04Dh,0D9h ; cmovge	ebx, ecx
 db 08Bh,04Ch,024h,00Ch ; mov	ecx, dword ptr [esp + 0xc]
 db 085h,0FFh ; test	edi, edi
 db 08Bh,07Ch,024h,018h ; mov	edi, dword ptr [esp + 0x18]
 db 0F3h,00Fh,058h,0DFh ; addss	xmm3, xmm7
 db 0F3h,00Fh,011h,061h,004h ; movss	dword ptr [ecx + 0x4], xmm4
 db 066h,00Fh,07Eh,0C9h ; movd	ecx, xmm1
 db 00Fh,048h,0DAh ; cmovs	ebx, edx
 db 0BAh,000h,000h,0FFh,000h ; mov	edx, 0xff0000
 db 066h,00Fh,07Eh,0D0h ; movd	eax, xmm2
 db 0F3h,00Fh,010h,04Fh,0FCh ; movss	xmm1, dword ptr [edi - 0x4]
 db 009h,0F3h ; or	ebx, esi
 db 0F3h,00Fh,059h,08Ch,024h,0E0h,000h,000h,000h ; mulss	xmm1, dword ptr [esp + 0xe0]
 db 0F3h,00Fh,058h,04Ch,024h,070h ; addss	xmm1, dword ptr [esp + 0x70]
 db 00Fh,0B6h,0F8h ; movzx	edi, al
 db 066h,00Fh,07Eh,0C0h ; movd	eax, xmm0
 db 0C1h,0E7h,010h ; shl	edi, 0x10
 db 066h,00Fh,07Eh,0DEh ; movd	esi, xmm3
 db 081h,0F9h,000h,000h,07Fh,03Fh ; cmp	ecx, 0x3f7f0000
 db 00Fh,04Dh,0FAh ; cmovge	edi, edx
 db 085h,0C9h ; test	ecx, ecx
 db 0BAh,000h,000h,000h,000h ; mov	edx, 0x0
 db 08Bh,04Ch,024h,01Ch ; mov	ecx, dword ptr [esp + 0x1c]
 db 00Fh,048h,0FAh ; cmovs	edi, edx
 db 0C1h,0E6h,018h ; shl	esi, 0x18
 db 0BAh,000h,000h,000h,0FFh ; mov	edx, 0xff000000
 db 009h,0DFh ; or	edi, ebx
 db 08Bh,05Ch,024h,018h ; mov	ebx, dword ptr [esp + 0x18]
 db 03Dh,000h,000h,07Fh,03Fh ; cmp	eax, 0x3f7f0000
 db 00Fh,04Dh,0F2h ; cmovge	esi, edx
 db 085h,0C0h ; test	eax, eax
 db 0B8h,000h,000h,000h,000h ; mov	eax, 0x0
 db 08Bh,054h,024h,040h ; mov	edx, dword ptr [esp + 0x40]
 db 00Fh,048h,0F0h ; cmovs	esi, eax
 db 08Bh,044h,024h,00Ch ; mov	eax, dword ptr [esp + 0xc]
 db 003h,04Ch,024h,024h ; add	ecx, dword ptr [esp + 0x24]
 db 0F3h,00Fh,011h,048h,008h ; movss	dword ptr [eax + 0x8], xmm1
 db 08Bh,044h,024h,00Ch ; mov	eax, dword ptr [esp + 0xc]
 db 009h,0FEh ; or	esi, edi
 db 08Bh,07Ch,024h,020h ; mov	edi, dword ptr [esp + 0x20]
 db 0F3h,00Fh,010h,003h ; movss	xmm0, dword ptr [ebx]
 db 003h,05Ch,024h,058h ; add	ebx, dword ptr [esp + 0x58]
 db 0F3h,00Fh,011h,040h,00Ch ; movss	dword ptr [eax + 0xc], xmm0
 db 08Bh,044h,024h,00Ch ; mov	eax, dword ptr [esp + 0xc]
 db 089h,070h,010h ; mov	dword ptr [eax + 0x10], esi
 db 08Bh,044h,024h,00Ch ; mov	eax, dword ptr [esp + 0xc]
 db 0F2h,00Fh,010h,007h ; movsd	xmm0, qword ptr [edi]
 db 003h,07Ch,024h,044h ; add	edi, dword ptr [esp + 0x44]
 db 0F2h,00Fh,011h,040h,014h ; movsd	qword ptr [eax + 0x14], xmm0
 db 0F2h,00Fh,010h,002h ; movsd	xmm0, qword ptr [edx]
 db 003h,054h,024h,05Ch ; add	edx, dword ptr [esp + 0x5c]
 db 0F2h,00Fh,011h,040h,01Ch ; movsd	qword ptr [eax + 0x1c], xmm0
 db 003h,044h,024h,064h ; add	eax, dword ptr [esp + 0x64]
 db 0FFh,04Ch,024h,02Ch ; dec	dword ptr [esp + 0x2c]
 db 00Fh,085h,063h,0FEh,0FFh,0FFh ; jne	0x9bb4 <vxgl_fuse_kernel+0x9bb4>
 db 0E9h,054h,0FAh,0FFh,0FFh ; jmp	0x97aa <vxgl_fuse_kernel+0x97aa>
 db 08Bh,07Ch,024h,03Ch ; mov	edi, dword ptr [esp + 0x3c]
 db 08Bh,074h,024h,010h ; mov	esi, dword ptr [esp + 0x10]
 db 029h,0F7h ; sub	edi, esi
 db 00Fh,086h,044h,0FAh,0FFh,0FFh ; jbe	0x97aa <vxgl_fuse_kernel+0x97aa>
 db 08Bh,04Ch,024h,058h ; mov	ecx, dword ptr [esp + 0x58]
 db 0F3h,00Fh,010h,07Ch,024h,030h ; movss	xmm7, dword ptr [esp + 0x30]
 db 00Fh,0AFh,0CEh ; imul	ecx, esi
 db 00Fh,0AFh,0F2h ; imul	esi, edx
 db 08Dh,05Ch,019h,00Ch ; lea	ebx, [ecx + ebx + 0xc]
 db 08Bh,04Ch,024h,014h ; mov	ecx, dword ptr [esp + 0x14]
 db 08Dh,074h,00Eh,008h ; lea	esi, [esi + ecx + 0x8]
 db 08Bh,04Ch,024h,034h ; mov	ecx, dword ptr [esp + 0x34]
 db 08Dh,044h,008h,010h ; lea	eax, [eax + ecx + 0x10]
 db 0F3h,00Fh,010h,05Bh,0F4h ; movss	xmm3, dword ptr [ebx - 0xc]
 db 0F3h,00Fh,010h,074h,024h,038h ; movss	xmm6, dword ptr [esp + 0x38]
 db 066h,00Fh,06Eh,056h,0FCh ; movd	xmm2, dword ptr [esi - 0x4]
 db 0F3h,00Fh,010h,046h,0F8h ; movss	xmm0, dword ptr [esi - 0x8]
 db 089h,05Ch,024h,018h ; mov	dword ptr [esp + 0x18], ebx
 db 089h,074h,024h,014h ; mov	dword ptr [esp + 0x14], esi
 db 089h,07Ch,024h,01Ch ; mov	dword ptr [esp + 0x1c], edi
 db 089h,044h,024h,010h ; mov	dword ptr [esp + 0x10], eax
 db 0F3h,00Fh,059h,0D9h ; mulss	xmm3, xmm1
 db 0F3h,00Fh,010h,00Eh ; movss	xmm1, dword ptr [esi]
 db 00Fh,028h,0E6h ; movaps	xmm4, xmm6
 db 00Fh,028h,0EEh ; movaps	xmm5, xmm6
 db 0F3h,00Fh,059h,0F0h ; mulss	xmm6, xmm0
 db 066h,00Fh,07Eh,0D7h ; movd	edi, xmm2
 db 0F3h,00Fh,059h,0E1h ; mulss	xmm4, xmm1
 db 0F3h,00Fh,058h,09Ch,024h,010h,001h,000h,000h ; addss	xmm3, dword ptr [esp + 0x110]
 db 0F3h,00Fh,059h,0EAh ; mulss	xmm5, xmm2
 db 066h,00Fh,07Eh,0CAh ; movd	edx, xmm1
 db 0F3h,00Fh,058h,0F7h ; addss	xmm6, xmm7
 db 089h,054h,024h,00Ch ; mov	dword ptr [esp + 0xc], edx
 db 0F3h,00Fh,058h,0E7h ; addss	xmm4, xmm7
 db 0F3h,00Fh,058h,0EFh ; addss	xmm5, xmm7
 db 0F3h,00Fh,011h,058h,0F0h ; movss	dword ptr [eax - 0x10], xmm3
 db 0F3h,00Fh,010h,05Bh,0F8h ; movss	xmm3, dword ptr [ebx - 0x8]
 db 0F3h,00Fh,059h,09Ch,024h,0F0h,000h,000h,000h ; mulss	xmm3, dword ptr [esp + 0xf0]
 db 0F3h,00Fh,058h,09Ch,024h,0B0h,000h,000h,000h ; addss	xmm3, dword ptr [esp + 0xb0]
 db 066h,00Fh,07Eh,0E1h ; movd	ecx, xmm4
 db 066h,00Fh,07Eh,0EEh ; movd	esi, xmm5
 db 00Fh,0B6h,0D9h ; movzx	ebx, cl
 db 066h,00Fh,07Eh,0F1h ; movd	ecx, xmm6
 db 0F3h,00Fh,011h,058h,0F4h ; movss	dword ptr [eax - 0xc], xmm3
 db 081h,0CBh,000h,000h,000h,0FFh ; or	ebx, 0xff000000
 db 08Bh,044h,024h,018h ; mov	eax, dword ptr [esp + 0x18]
 db 0F3h,00Fh,010h,048h,0FCh ; movss	xmm1, dword ptr [eax - 0x4]
 db 081h,0FAh,000h,000h,07Fh,03Fh ; cmp	edx, 0x3f7f0000
 db 0B8h,0FFh,000h,000h,0FFh ; mov	eax, 0xff0000ff
 db 08Bh,054h,024h,01Ch ; mov	edx, dword ptr [esp + 0x1c]
 db 00Fh,04Dh,0D8h ; cmovge	ebx, eax
 db 0C1h,0E6h,008h ; shl	esi, 0x8
 db 0B8h,000h,0FFh,000h,000h ; mov	eax, 0xff00
 db 0F3h,00Fh,059h,08Ch,024h,0E0h,000h,000h,000h ; mulss	xmm1, dword ptr [esp + 0xe0]
 db 081h,0FFh,000h,000h,07Fh,03Fh ; cmp	edi, 0x3f7f0000
 db 00Fh,0B7h,0F6h ; movzx	esi, si
 db 0F3h,00Fh,058h,04Ch,024h,070h ; addss	xmm1, dword ptr [esp + 0x70]
 db 00Fh,04Dh,0F0h ; cmovge	esi, eax
 db 066h,00Fh,07Eh,0C0h ; movd	eax, xmm0
 db 085h,0FFh ; test	edi, edi
 db 0BFh,000h,000h,000h,000h ; mov	edi, 0x0
 db 00Fh,048h,0F7h ; cmovs	esi, edi
 db 0C1h,0E1h,010h ; shl	ecx, 0x10
 db 0BFh,000h,000h,0FFh,000h ; mov	edi, 0xff0000
 db 03Dh,000h,000h,07Fh,03Fh ; cmp	eax, 0x3f7f0000
 db 00Fh,04Dh,0CFh ; cmovge	ecx, edi
 db 085h,0C0h ; test	eax, eax
 db 0BFh,000h,000h,000h,000h ; mov	edi, 0x0
 db 08Bh,044h,024h,010h ; mov	eax, dword ptr [esp + 0x10]
 db 00Fh,048h,0CFh ; cmovs	ecx, edi
 db 083h,07Ch,024h,00Ch,000h ; cmp	dword ptr [esp + 0xc], 0x0
 db 0BFh,000h,000h,000h,0FFh ; mov	edi, 0xff000000
 db 0F3h,00Fh,011h,048h,0F8h ; movss	dword ptr [eax - 0x8], xmm1
 db 00Fh,028h,08Ch,024h,030h,001h,000h,000h ; movaps	xmm1, xmmword ptr [esp + 0x130]
 db 00Fh,048h,0DFh ; cmovs	ebx, edi
 db 08Bh,07Ch,024h,018h ; mov	edi, dword ptr [esp + 0x18]
 db 009h,0F3h ; or	ebx, esi
 db 0F3h,00Fh,010h,007h ; movss	xmm0, dword ptr [edi]
 db 08Bh,074h,024h,014h ; mov	esi, dword ptr [esp + 0x14]
 db 009h,0CBh ; or	ebx, ecx
 db 0F3h,00Fh,011h,040h,0FCh ; movss	dword ptr [eax - 0x4], xmm0
 db 003h,074h,024h,024h ; add	esi, dword ptr [esp + 0x24]
 db 089h,018h ; mov	dword ptr [eax], ebx
 db 08Bh,05Ch,024h,018h ; mov	ebx, dword ptr [esp + 0x18]
 db 003h,044h,024h,064h ; add	eax, dword ptr [esp + 0x64]
 db 003h,05Ch,024h,058h ; add	ebx, dword ptr [esp + 0x58]
 db 04Ah ; dec	edx
 db 089h,0D7h ; mov	edi, edx
 db 00Fh,085h,0B6h,0FEh,0FFh,0FFh ; jne	0x9d8a <vxgl_fuse_kernel+0x9d8a>
 db 0E9h,0D1h,0F8h,0FFh,0FFh ; jmp	0x97aa <vxgl_fuse_kernel+0x97aa>
 db 08Bh,044h,024h,03Ch ; mov	eax, dword ptr [esp + 0x3c]
 db 08Bh,04Ch,024h,010h ; mov	ecx, dword ptr [esp + 0x10]
 db 029h,0C8h ; sub	eax, ecx
 db 00Fh,086h,0C1h,0F8h,0FFh,0FFh ; jbe	0x97aa <vxgl_fuse_kernel+0x97aa>
 db 089h,044h,024h,02Ch ; mov	dword ptr [esp + 0x2c], eax
 db 08Bh,044h,024h,058h ; mov	eax, dword ptr [esp + 0x58]
 db 08Bh,074h,024h,044h ; mov	esi, dword ptr [esp + 0x44]
 db 00Fh,0AFh,0D1h ; imul	edx, ecx
 db 00Fh,0AFh,0C1h ; imul	eax, ecx
 db 00Fh,0AFh,0F1h ; imul	esi, ecx
 db 00Fh,0AFh,04Ch,024h,05Ch ; imul	ecx, dword ptr [esp + 0x5c]
 db 08Dh,05Ch,018h,00Ch ; lea	ebx, [eax + ebx + 0xc]
 db 08Bh,044h,024h,014h ; mov	eax, dword ptr [esp + 0x14]
 db 001h,0F7h ; add	edi, esi
 db 08Dh,044h,002h,008h ; lea	eax, [edx + eax + 0x8]
 db 08Bh,054h,024h,040h ; mov	edx, dword ptr [esp + 0x40]
 db 001h,0CAh ; add	edx, ecx
 db 08Bh,04Ch,024h,00Ch ; mov	ecx, dword ptr [esp + 0xc]
 db 0F3h,00Fh,010h,07Ch,024h,038h ; movss	xmm7, dword ptr [esp + 0x38]
 db 0F3h,00Fh,010h,04Bh,0F4h ; movss	xmm1, dword ptr [ebx - 0xc]
 db 066h,00Fh,06Eh,010h ; movd	xmm2, dword ptr [eax]
 db 066h,00Fh,06Eh,058h,0FCh ; movd	xmm3, dword ptr [eax - 0x4]
 db 0F3h,00Fh,010h,044h,024h,030h ; movss	xmm0, dword ptr [esp + 0x30]
 db 0F3h,00Fh,010h,060h,0F8h ; movss	xmm4, dword ptr [eax - 0x8]
 db 089h,044h,024h,01Ch ; mov	dword ptr [esp + 0x1c], eax
 db 089h,07Ch,024h,020h ; mov	dword ptr [esp + 0x20], edi
 db 089h,05Ch,024h,018h ; mov	dword ptr [esp + 0x18], ebx
 db 089h,054h,024h,040h ; mov	dword ptr [esp + 0x40], edx
 db 00Fh,028h,0EFh ; movaps	xmm5, xmm7
 db 0F3h,00Fh,059h,08Ch,024h,030h,001h,000h,000h ; mulss	xmm1, dword ptr [esp + 0x130]
 db 00Fh,028h,0F7h ; movaps	xmm6, xmm7
 db 0F3h,00Fh,011h,064h,024h,010h ; movss	dword ptr [esp + 0x10], xmm4
 db 066h,00Fh,07Eh,0D7h ; movd	edi, xmm2
 db 066h,00Fh,07Eh,0DAh ; movd	edx, xmm3
 db 0F3h,00Fh,059h,0EAh ; mulss	xmm5, xmm2
 db 0F3h,00Fh,058h,08Ch,024h,010h,001h,000h,000h ; addss	xmm1, dword ptr [esp + 0x110]
 db 0F3h,00Fh,059h,0F3h ; mulss	xmm6, xmm3
 db 089h,07Ch,024h,014h ; mov	dword ptr [esp + 0x14], edi
 db 0F3h,00Fh,058h,0E8h ; addss	xmm5, xmm0
 db 0F3h,00Fh,058h,0F0h ; addss	xmm6, xmm0
 db 0F3h,00Fh,011h,009h ; movss	dword ptr [ecx], xmm1
 db 0F3h,00Fh,010h,04Ch,024h,010h ; movss	xmm1, dword ptr [esp + 0x10]
 db 0F3h,00Fh,059h,0F9h ; mulss	xmm7, xmm1
 db 0F3h,00Fh,010h,063h,0F8h ; movss	xmm4, dword ptr [ebx - 0x8]
 db 0F3h,00Fh,059h,0A4h,024h,0F0h,000h,000h,000h ; mulss	xmm4, dword ptr [esp + 0xf0]
 db 0F3h,00Fh,058h,0A4h,024h,0B0h,000h,000h,000h ; addss	xmm4, dword ptr [esp + 0xb0]
 db 066h,00Fh,07Eh,0E8h ; movd	eax, xmm5
 db 066h,00Fh,07Eh,0F3h ; movd	ebx, xmm6
 db 0F3h,00Fh,058h,0F8h ; addss	xmm7, xmm0
 db 00Fh,0B6h,0F0h ; movzx	esi, al
 db 0B8h,0FFh,000h,000h,0FFh ; mov	eax, 0xff0000ff
 db 081h,0CEh,000h,000h,000h,0FFh ; or	esi, 0xff000000
 db 0F3h,00Fh,011h,061h,004h ; movss	dword ptr [ecx + 0x4], xmm4
 db 081h,0FFh,000h,000h,07Fh,03Fh ; cmp	edi, 0x3f7f0000
 db 0BFh,000h,0FFh,000h,000h ; mov	edi, 0xff00
 db 00Fh,04Dh,0F0h ; cmovge	esi, eax
 db 0C1h,0E3h,008h ; shl	ebx, 0x8
 db 08Bh,044h,024h,018h ; mov	eax, dword ptr [esp + 0x18]
 db 0F3h,00Fh,010h,050h,0FCh ; movss	xmm2, dword ptr [eax - 0x4]
 db 081h,0FAh,000h,000h,07Fh,03Fh ; cmp	edx, 0x3f7f0000
 db 00Fh,0B7h,0DBh ; movzx	ebx, bx
 db 066h,00Fh,07Eh,0F8h ; movd	eax, xmm7
 db 00Fh,04Dh,0DFh ; cmovge	ebx, edi
 db 085h,0D2h ; test	edx, edx
 db 066h,00Fh,07Eh,0CAh ; movd	edx, xmm1
 db 0F3h,00Fh,059h,094h,024h,0E0h,000h,000h,000h ; mulss	xmm2, dword ptr [esp + 0xe0]
 db 0BFh,000h,000h,000h,000h ; mov	edi, 0x0
 db 00Fh,048h,0DFh ; cmovs	ebx, edi
 db 0F3h,00Fh,058h,054h,024h,070h ; addss	xmm2, dword ptr [esp + 0x70]
 db 0BFh,000h,000h,0FFh,000h ; mov	edi, 0xff0000
 db 0C1h,0E0h,010h ; shl	eax, 0x10
 db 081h,0FAh,000h,000h,07Fh,03Fh ; cmp	edx, 0x3f7f0000
 db 00Fh,04Dh,0C7h ; cmovge	eax, edi
 db 085h,0D2h ; test	edx, edx
 db 0BAh,000h,000h,000h,000h ; mov	edx, 0x0
 db 08Bh,07Ch,024h,020h ; mov	edi, dword ptr [esp + 0x20]
 db 00Fh,048h,0C2h ; cmovs	eax, edx
 db 083h,07Ch,024h,014h,000h ; cmp	dword ptr [esp + 0x14], 0x0
 db 0BAh,000h,000h,000h,0FFh ; mov	edx, 0xff000000
 db 00Fh,048h,0F2h ; cmovs	esi, edx
 db 0F3h,00Fh,011h,051h,008h ; movss	dword ptr [ecx + 0x8], xmm2
 db 08Bh,054h,024h,040h ; mov	edx, dword ptr [esp + 0x40]
 db 009h,0DEh ; or	esi, ebx
 db 08Bh,05Ch,024h,018h ; mov	ebx, dword ptr [esp + 0x18]
 db 0F3h,00Fh,010h,003h ; movss	xmm0, dword ptr [ebx]
 db 009h,0C6h ; or	esi, eax
 db 08Bh,044h,024h,01Ch ; mov	eax, dword ptr [esp + 0x1c]
 db 003h,05Ch,024h,058h ; add	ebx, dword ptr [esp + 0x58]
 db 0F3h,00Fh,011h,041h,00Ch ; movss	dword ptr [ecx + 0xc], xmm0
 db 089h,071h,010h ; mov	dword ptr [ecx + 0x10], esi
 db 003h,044h,024h,024h ; add	eax, dword ptr [esp + 0x24]
 db 0F2h,00Fh,010h,007h ; movsd	xmm0, qword ptr [edi]
 db 003h,07Ch,024h,044h ; add	edi, dword ptr [esp + 0x44]
 db 0F2h,00Fh,011h,041h,014h ; movsd	qword ptr [ecx + 0x14], xmm0
 db 0F2h,00Fh,010h,002h ; movsd	xmm0, qword ptr [edx]
 db 003h,054h,024h,05Ch ; add	edx, dword ptr [esp + 0x5c]
 db 0F2h,00Fh,011h,041h,01Ch ; movsd	qword ptr [ecx + 0x1c], xmm0
 db 003h,04Ch,024h,064h ; add	ecx, dword ptr [esp + 0x64]
 db 0FFh,04Ch,024h,02Ch ; dec	dword ptr [esp + 0x2c]
 db 00Fh,085h,08Fh,0FEh,0FFh,0FFh ; jne	0x9f1b <vxgl_fuse_kernel+0x9f1b>
 db 0E9h,019h,0F7h,0FFh,0FFh ; jmp	0x97aa <vxgl_fuse_kernel+0x97aa>
_vxgl_fuse_kernel endp
 align 16
vxk_k label byte ; the compiler's own constants (4 bytes)
 db 000h,000h,080h,03Fh
_TEXT ends
end
