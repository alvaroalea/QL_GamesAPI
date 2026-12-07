! ============================================================================
!  CARAS
! ============================================================================
	.globl	_ql3d_faces

!  Marco de faces (desde a7)
FA_P		equ	0		! puntero a la cara actual (l)
FA_DRAWN	equ	4		! caras dibujadas (w)
FA_PREV		equ	6		! la ultima cara no dependiente se dibujo (w)
FA_ALT		equ	8		! ql3d_s.alt (w)
FA_B		equ	10		! flags de la cara actual (w)
FA_SIZE		equ	12

!  i32 ql3d_faces(const u8 *model): recorre las caras (vertices ya proyectados en ql3d_proj) y las dibuja
!    n=1 punto, n=2 linea, n=3 triangulo (tri_core), n>=4 poligono (poly_core).  La orientacion (producto vectorial de los tres
!    primeros puntos) se comprueba aqui, salvo QL3D_F_2SIDED.  Una cara dependiente solo se procesa si la ultima no dependiente se dibujo.
!    En el bucle: d0 = flags, d1 = n, d2 = color, a1 = indices de vertice, a6 = inicio de los indices
	.align	2
_ql3d_faces:
	movem.l	d2-d7/a2-a6,-(a7)
	lea	-FA_SIZE(a7),a7
	movea.l	FA_SIZE+48(a7),a0
	moveq	#0,d0
	move.b	(a0),d0
	move.w	d0,d1
	add.w	d0,d0
	add.w	d1,d0			! 3*nverts
	lea	6(a0,d0.w),a0
	move.l	a0,FA_P(a7)
	clr.w	FA_DRAWN(a7)
	clr.w	FA_PREV(a7)
	move.w	_ql3d_s+S_ALT,FA_ALT(a7)
fl_loop:
	movea.l	FA_P(a7),a0
	moveq	#0,d0
	move.b	(a0)+,d0		! flags
	beq	fl_done
	move.w	d0,FA_B(a7)
	moveq	#15,d1
	and.w	d0,d1			! n
	moveq	#0,d2
	move.b	(a0)+,d2		! color
	btst	#6,d0
	beq.b	fl_na
	tst.w	FA_ALT(a7)
	beq.b	fl_a0
	move.b	(a0),d2			! color alterno
fl_a0:	addq.l	#1,a0
fl_na:	movea.l	a0,a1			! a1 = indices
	movea.l	a0,a6
	adda.w	d1,a0
	move.l	a0,FA_P(a7)
	btst	#5,d0
	beq.b	fl_nd
	tst.w	FA_PREV(a7)
	beq.b	fl_loop			! dependiente y la anterior no se dibujo
fl_nd:	tst.w	d1
	beq.b	fl_loop			! n = 0
	cmp.w	#2,d1
	beq	fl_ln
	blt	fl_pt
!   ----- poligono / triangulo -----
	lea	_ql3d_proj,a5
	moveq	#0,d3
	move.b	(a1)+,d3
	lsl.w	#3,d3
	lea	0(a5,d3.w),a2		! q0
	moveq	#0,d3
	move.b	(a1)+,d3
	lsl.w	#3,d3
	lea	0(a5,d3.w),a3		! q1
	moveq	#0,d3
	move.b	(a1)+,d3
	lsl.w	#3,d3
	lea	0(a5,d3.w),a4		! q2
	btst	#4,d0
	bne.b	fl_ok			! doble cara: sin descarte
!   cross = (x1-x0)*(y2-y0) - (x2-x0)*(y1-y0) > 0 ?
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
	ble	fl_nodraw
fl_ok:	lsl.w	#3,d2
	lea	_ql3d_pat,a0
	adda.w	d2,a0			! a0 = patrones de este color
	cmp.w	#3,d1
	bne.b	fl_poly
	movea.l	a2,a1
	movea.l	a3,a2
	movea.l	a4,a3
	movea.l	a0,a4
	bsr	tri_core
	bra.b	fl_res
!   n >= 4: copia los puntos (x,y) a ql3d_pts y rellena
fl_poly:
	move.w	d1,d7			! n
	move.w	d1,d6
	subq.w	#1,d6
	lea	_ql3d_pts,a3
	movea.l	a3,a2
	movea.l	a6,a1
fl_cp:	moveq	#0,d3
	move.b	(a1)+,d3
	lsl.w	#3,d3
	move.l	0(a5,d3.w),(a2)+
	dbra	d6,fl_cp
	movea.l	a3,a1
	movea.l	a0,a4
	bsr	poly_core
	bra.b	fl_res
!   ----- punto -----
fl_pt:	moveq	#0,d3
	move.b	(a1),d3
	lsl.w	#3,d3
	lea	_ql3d_proj,a5
	move.w	0(a5,d3.w),d0
	move.w	2(a5,d3.w),d1
	lea	_ql3d_s,a0
	cmp.w	S_W(a0),d0
	bcc.b	fl_nodraw		! x < 0 o x >= w (sin signo)
	cmp.w	S_H(a0),d1
	bcc.b	fl_nodraw
	and.w	#7,d2
	add.w	d2,d2
	lea	solid_tab(pc),a1
	move.w	0(a1,d2.w),d2
	bsr	plot_core
	moveq	#1,d0
	bra.b	fl_res
!   ----- linea -----
fl_ln:	moveq	#7,d4
	and.w	d2,d4
	add.w	d4,d4
	lea	solid_tab(pc),a0
	move.w	0(a0,d4.w),d4		! palabra de color
	lea	_ql3d_proj,a5
	moveq	#0,d3
	move.b	(a1)+,d3
	lsl.w	#3,d3
	move.w	0(a5,d3.w),d0
	move.w	2(a5,d3.w),d1
	moveq	#0,d3
	move.b	(a1),d3
	lsl.w	#3,d3
	move.w	0(a5,d3.w),d2
	move.w	2(a5,d3.w),d3
	bsr	line_core
	bra.b	fl_res
fl_nodraw:
	moveq	#0,d0
fl_res:	move.w	FA_B(a7),d1
	btst	#5,d1
	bne.b	fl_dep
	move.w	d0,FA_PREV(a7)
fl_dep:	add.w	d0,FA_DRAWN(a7)
	bra	fl_loop
fl_done:
	moveq	#0,d0
	move.w	FA_DRAWN(a7),d0
	lea	FA_SIZE(a7),a7
	movem.l	(a7)+,d2-d7/a2-a6
	rts

