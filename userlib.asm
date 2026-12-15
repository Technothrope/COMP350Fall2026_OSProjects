; userlib.asm as modified by TC Connors for COMP350 Fall 2026
; Margaret Black, 2019
; Contains assembly functions for user programs such as shell

	.global _syscall

; void syscall (int AX, int BX, int CX, int DX)
_syscall:
	push bp
	mov bp, sp
	mov ax, [bp+4]		; get the parameters AX, BX, CX, and DX
	mov bx, [bp+6]
	mov cx, [bp+8]
	mov dx, [bp+10]
	int #0x21		; invoke kernel interrupt 0x21
	pop bp
	ret
