;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;
; Copyright (c) 2022  Michal Necasek
; Copyright (c) 2026 360ALASKA
;
; Permission is hereby granted, free of charge, to any person obtaining a copy
; of this software and associated documentation files (the "Software"), to deal
; in the Software without restriction, including without limitation the rights
; to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
; copies of the Software, and to permit persons to whom the Software is
; furnished to do so, subject to the following conditions:
;
; The above copyright notice and this permission notice shall be included in
; all copies or substantial portions of the Software.
;
; THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
; IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
; FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
; AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
; LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
; OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
; THE SOFTWARE.
;
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

; .804: the DDI entry points that go straight to Microsoft's DIB engine (DIBENG.DLL). The hooks that
; draw anything themselves are in dibcall.c. Three kinds of entry, sorted by export ordinal below:
;
;   DIBTHK   the DIB engine's DIB_xxxExt takes one more parameter than the DDI call (the screen's
;            PDEVICE or the palettized flag). The 16:16 return address comes off the stack, the
;            parameter goes on as the last Pascal parameter, the return address goes back, and the
;            call jumps on. AX, ECX and ES are free in the Pascal convention.
;   DIBFWD   a jump.
;   DIBFWDN  a jump under another public name (dibcall.c hooks DibToDevice and StretchDIBits and hands what it does not draw to
;            these: DibToDevice_fwd, StretchDIBits_fwd).
; .900A (CRITIQUE_R17B_897 S166, the owner's call): DIBCAP / DIBCAPN, the call capture (VXH_ARM_CALLS) that every Pixel, Strblt, ScanLR,
; FastBorder, DibToDevice and StretchDIBits paid about 20 instructions for while it was off, deleted: those entries are plain jumps.

DIBTHK	macro	name, param
extrn	DIB_&name&Ext : far
public	name
name:
	mov	ax, DGROUP
	mov	es, ax
	assume	es:DGROUP
	pop	ecx
	push	param
	push	ecx
	assume	es:nothing
	jmp	DIB_&name&Ext
	endm

DIBFWD	macro	name
extrn	DIB_&name : far
public	name
name:
	jmp	DIB_&name
	endm

DIBFWDN	macro	name, label
extrn	DIB_&name : far
public	label
label:
	jmp	DIB_&name
	endm

_DATA	segment public 'DATA'
extrn	_lpDriverPDevice : dword
extrn	_wPalettized : word
_DATA	ends

DGROUP	group	_DATA

_TEXT	segment	public 'CODE'

.386
assume	ds:nothing, es:nothing

DIBTHK	EnumObj,		_lpDriverPDevice
DIBTHK	RealizeObject,		_lpDriverPDevice
DIBTHK	DibBlt,			_wPalettized
DIBTHK	GetPalette,		_lpDriverPDevice
DIBTHK	SetPaletteTranslate,	_lpDriverPDevice
DIBTHK	GetPaletteTranslate,	_lpDriverPDevice
DIBTHK	UpdateColors,		_lpDriverPDevice

;; The DDI's SetCursor shares its name with USER's SetCursor in the Windows headers: dibcall.c
;; implements it as SetCursor_driver and the export name is made here.
extrn	SetCursor_driver : far
public	SetCursor
SetCursor:
	jmp	SetCursor_driver

DIBFWD	ColorInfo
DIBFWD	EnumDFonts
DIBFWD	Pixel
DIBFWD	Strblt
DIBFWD	ScanLR
DIBFWD	DeviceMode
DIBFWD	GetCharWidth
DIBFWD	DeviceBitmap
DIBFWD	FastBorder
DIBFWD	SetAttribute
DIBFWD	CreateDIBitmap
DIBFWDN	DibToDevice, DibToDevice_fwd
DIBFWDN	StretchDIBits, StretchDIBits_fwd
DIBFWD	SelectBitmap
DIBFWD	BitmapBits
DIBFWD	Inquire

_TEXT	ends

end
