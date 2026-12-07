! ============================================================================
!  PUNTO
! ============================================================================
	.globl	_ql3d_plot

!  plot_core: pinta un pixel (sin comprobar limites) y anota la fila y la palabra en el rectangulo sucio.
!    entrada: a0 = _ql3d_s, d0.w = x, d1.w = y, d2.w = palabra de 4 pixeles del color (solid_tab)
!    Destruye d1, d3, a1 (d0 queda alterado). No usa la convencion C.
	.align	2
plot_core:
	move.w	d0,d3
	lsr.w	#2,d3			! palabra de la fila
	cmp.w	S_DWL(a0),d3
	bge.b	pk_1
	move.w	d3,S_DWL(a0)
pk_1:	cmp.w	S_DWR(a0),d3
	ble.b	pk_2
	move.w	d3,S_DWR(a0)
pk_2:	cmp.w	S_DMIN(a0),d1
	bge.b	pk_3
	move.w	d1,S_DMIN(a0)
pk_3:	cmp.w	S_DMAX(a0),d1
	ble.b	pk_4
	move.w	d1,S_DMAX(a0)
pk_4:	movea.l	S_BASE(a0),a1
	lsl.w	#7,d1
	adda.w	d1,a1
	add.w	d3,d3
	adda.w	d3,a1			! a1 = palabra que contiene el pixel
	and.w	#3,d0
	add.w	d0,d0
	move.w	#$c0c0,d3
	lsr.w	d0,d3			! d3 = mascara del pixel (0xC0C0 >> 2*(x&3))
	move.w	(a1),d0
	eor.w	d2,d0
	and.w	d3,d0
	eor.w	d0,(a1)
	rts

!  void ql3d_plot(i16 x, i16 y, i16 colour)
	.align	2
_ql3d_plot:
	movem.l	d2-d3,-(a7)
	lea	_ql3d_s,a0
	move.w	12(a7),d0
	bmi.b	pl_x
	cmp.w	S_W(a0),d0
	bge.b	pl_x
	move.w	14(a7),d1
	bmi.b	pl_x
	cmp.w	S_H(a0),d1
	bge.b	pl_x
	move.w	16(a7),d2
	and.w	#7,d2
	add.w	d2,d2
	lea	solid_tab(pc),a1
	move.w	0(a1,d2.w),d2
	bsr	plot_core
pl_x:	movem.l	(a7)+,d2-d3
	rts

