! ============================================================================
!  MALLA DE ALAMBRE
! ============================================================================
	.globl	_ql3d_wire

!  Marco de wire (desde a7)
WR_P		equ	0		! puntero a la cara actual (l)
WR_IDX		equ	4		! indices de la cara (l)
WR_COLW		equ	8		! palabra de 4 pixeles del color (w)
WR_N		equ	10		! n (w)
WR_K		equ	12		! arista actual (w)
WR_B		equ	14		! flags (w)
WR_SIZE		equ	16

!  void ql3d_wire(const u8 *model, i16 colour): aristas de las caras frontales del ultimo ql3d_xform
!    (las dobles caras y las lineas siempre; los puntos se pintan). Color solido (colour & 7), el de las caras se ignora.
	.align	2
_ql3d_wire:
	movem.l	d2-d7/a2-a6,-(a7)
	lea	-WR_SIZE(a7),a7
	movea.l	WR_SIZE+48(a7),a0
	move.w	WR_SIZE+52(a7),d0
	and.w	#7,d0
	add.w	d0,d0
	lea	solid_tab(pc),a1
	move.w	0(a1,d0.w),WR_COLW(a7)
	moveq	#0,d0
	move.b	(a0),d0
	move.w	d0,d1
	add.w	d0,d0
	add.w	d1,d0
	lea	6(a0,d0.w),a0
	move.l	a0,WR_P(a7)
wr_loop:
	movea.l	WR_P(a7),a0
	moveq	#0,d0
	move.b	(a0)+,d0
	beq	wr_done
	move.w	d0,WR_B(a7)
	moveq	#15,d1
	and.w	d0,d1
	move.w	d1,WR_N(a7)
	addq.l	#1,a0			! color de la cara (no se usa)
	btst	#6,d0
	beq.b	wr_na
	addq.l	#1,a0
wr_na:	move.l	a0,WR_IDX(a7)
	adda.w	d1,a0
	move.l	a0,WR_P(a7)
	tst.w	d1
	beq.b	wr_loop
	cmp.w	#1,d1
	beq	wr_pt
	cmp.w	#3,d1
	blt.b	wr_lines		! n = 2: una linea
	btst	#4,d0
	bne.b	wr_lines		! doble cara: sin descarte
!   orientacion de los tres primeros puntos
	movea.l	WR_IDX(a7),a1
	lea	_ql3d_proj,a5
	moveq	#0,d3
	move.b	(a1)+,d3
	lsl.w	#3,d3
	lea	0(a5,d3.w),a2
	moveq	#0,d3
	move.b	(a1)+,d3
	lsl.w	#3,d3
	lea	0(a5,d3.w),a3
	moveq	#0,d3
	move.b	(a1),d3
	lsl.w	#3,d3
	lea	0(a5,d3.w),a4
	move.w	(a3),d3
	sub.w	(a2),d3
	move.w	2(a4),d4
	sub.w	2(a2),d4
	muls.w	d4,d3
	move.w	(a4),d4
	sub.w	(a2),d4
	move.w	2(a3),d5
	sub.w	2(a2),d5
	muls.w	d5,d4
	sub.l	d4,d3
	ble	wr_loop
!   aristas k = 0..n-1 (n = 2: solo la 0)
wr_lines:
	clr.w	WR_K(a7)
wr_k:	move.w	WR_N(a7),d0
	move.w	WR_K(a7),d1
	cmp.w	#2,d0
	bne.b	wr_k1
	cmp.w	#1,d1
	bge	wr_loop
wr_k1:	cmp.w	d0,d1
	bge	wr_loop
	movea.l	WR_IDX(a7),a1
	lea	_ql3d_proj,a5
	moveq	#0,d2
	move.b	0(a1,d1.w),d2		! a
	addq.w	#1,d1
	cmp.w	d0,d1
	bne.b	wr_k2
	moveq	#0,d1			! la ultima arista vuelve al primer vertice
wr_k2:	moveq	#0,d3
	move.b	0(a1,d1.w),d3		! c2
	lsl.w	#3,d2
	lsl.w	#3,d3
	move.w	0(a5,d2.w),d0
	move.w	2(a5,d2.w),d1
	move.w	0(a5,d3.w),d2
	move.w	2(a5,d3.w),d3
	move.w	WR_COLW(a7),d4
	bsr	line_core
	addq.w	#1,WR_K(a7)
	bra.b	wr_k
!   punto
wr_pt:	movea.l	WR_IDX(a7),a1
	moveq	#0,d3
	move.b	(a1),d3
	lsl.w	#3,d3
	lea	_ql3d_proj,a5
	move.w	0(a5,d3.w),d0
	move.w	2(a5,d3.w),d1
	lea	_ql3d_s,a0
	cmp.w	S_W(a0),d0
	bcc	wr_loop
	cmp.w	S_H(a0),d1
	bcc	wr_loop
	move.w	WR_COLW(a7),d2
	bsr	plot_core
	bra	wr_loop
wr_done:
	lea	WR_SIZE(a7),a7
	movem.l	(a7)+,d2-d7/a2-a6
	rts

