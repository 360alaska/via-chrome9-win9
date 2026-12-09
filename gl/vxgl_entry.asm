; .818 (findings after VXCRACK on .816, F5): VXGL.DLL's entry point. The C runtime's start (__DLLstart_ -> __chk8087: fninit, fldcw 127Fh)
; reset the loading program's x87 control word (its precision and rounding) when opengl32 loaded the ICD. This entry keeps the caller's
; control word across the runtime's start and every later call of it (thread attach and detach too).
.386
.model flat
extrn __DLLstart_:near
public _vxgl_entry@12
_TEXT segment dword public use32 'CODE'
_vxgl_entry@12 proc near
	sub	esp,8
	fnstcw	word ptr [esp]
	fnstsw	word ptr [esp+2]	; .900L (R18_900K Q04 B9): the program's status word (its exception flags) before the call
	mov	eax,dword ptr [esp+16]	; .894 (CRITIQUE_R16C_890 R10-367b): the reason kept (the call pops its arguments)
	mov	dword ptr [esp+4],eax
	push	dword ptr [esp+20]
	push	dword ptr [esp+20]
	push	dword ptr [esp+20]
	call	__DLLstart_
	; .900L (R18_900K Q04 B9): the program's own exception flags put back for every reason (thread attach and detach
	; too: the runtime's code may raise one there, and with the program's control word, unmasked, it trapped at the next
	; x87 instruction). The flags, the summary and busy bits from before the call; the condition codes and the stack top
	; from after (.880 R10-122's fnclex at the process attach did this for the start's own flags only)
	sub	esp,28
	fnstenv	[esp]
	mov	cx,word ptr [esp+4]	; (EAX holds the runtime's answer)
	and	cx,7F00h
	mov	dx,word ptr [esp+30]
	and	dx,80FFh
	or	cx,dx
	mov	word ptr [esp+4],cx
	fldenv	[esp]
	add	esp,28
	fldcw	word ptr [esp]
	add	esp,8
	ret	12
_vxgl_entry@12 endp
_TEXT ends
end
