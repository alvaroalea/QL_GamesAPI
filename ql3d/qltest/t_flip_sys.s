! soporte "bare metal" para t_flip.c: se queda en modo supervisor con las interrupciones enmascaradas (no vuelve a QDOS)
	.globl	_t_super
	.globl	_ql3d_hw_page
	.sect	.text
	.align	2
_t_super:
	move.l	(a7)+,a1
	move.l	a7,a0
	trap	#0
	move.l	a0,a7
	or.w	#$0700,sr
	jmp	(a1)
	.align	2
_ql3d_hw_page:				! version desnuda: solo el bit 7 de $18063 (el modo 8 es el bit 3)
	move.l	4(a7),d1
	moveq	#8,d0
	tst.l	d1
	beq.b	hp_0
	or.b	#$80,d0
hp_0:	move.b	d0,$18063
	rts
