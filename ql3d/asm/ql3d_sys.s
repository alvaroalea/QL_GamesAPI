! ============================================================================
!  ql3d_sys.s - soporte OPCIONAL de QDOS/Minerva para el doble buffer por hardware (no forma parte de ql3d_asm.s).
!    long ql3d_hw_sysvars(void)             MT.INF (trap #1, D0=0): direccion de las variables del sistema (A0)
!    void ql3d_hw_page(long page, long sv)  muestra la pagina 0 ($20000) o 1 ($28000): bit 7 de $18063 (en modo supervisor,
!                                           con trap #0) y la copia que QDOS guarda en SV_MCSTA ($34) de las variables (sv)
!  Convencion de c68: argumentos por la pila; el llamador solo salva d0-d1/a0-a1.
! ============================================================================
SV_MCSTA	equ	$34
	.globl	_ql3d_hw_sysvars
	.globl	_ql3d_hw_page
	.sect	.text
	.align	2
_ql3d_hw_sysvars:
	move.l	d2,-(a7)
	moveq	#0,d0
	trap	#1
	move.l	a0,d0
	move.l	(a7)+,d2
	rts

	.align	2
_ql3d_hw_page:
	movem.l	d2/a2,-(a7)
	move.l	12(a7),d1
	movea.l	16(a7),a2
	trap	#0			! modo supervisor (el codigo siguiente va con S=1)
	move.b	SV_MCSTA(a2),d0
	and.b	#$7f,d0
	tst.l	d1
	beq.b	hp_0
	or.b	#$80,d0
hp_0:	move.b	d0,SV_MCSTA(a2)
	move.b	d0,$18063
	and.w	#$d8ff,sr		! de vuelta a modo usuario
	movem.l	(a7)+,d2/a2
	rts
