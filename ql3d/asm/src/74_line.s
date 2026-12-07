! ============================================================================
!  LINEAS
! ============================================================================
	.globl	_ql3d_line

!  clamp14: d0.w saturado a [-16384, 16383]
	.align	2
clamp14:
	cmp.w	#-16384,d0
	bge.b	cl_1
	move.w	#-16384,d0
cl_1:	cmp.w	#16383,d0
	ble.b	cl_2
	move.w	#16383,d0
cl_2:	rts

!  line_core: recorta (Cohen-Sutherland) y dibuja (Bresenham) una linea de color solido.
!    entrada: d0.w=x0 d1.w=y0 d2.w=x1 d3.w=y1 (se saturan a [-16384,16383]), d4.w = palabra de 4 pixeles del color (solid_tab)
!    salida: d0 = 1 si dibujo algo, 0 si quedo fuera. Anota filas y palabras tocadas. Destruye todos los registros salvo a7.
!    Registros del recorte: d0,d1 = extremo a ; d2,d3 = extremo b ; d4/d5 = codigos de salida (a usa d6 de paso) ; a2 = w ; a3 = h
!    Registros del trazado: d0 = mascara del pixel (0xC0C0 >> 2*(x&3)), d1 = palabra de color, d2 = sentido en x (+1/-1),
!      d3 = temporal, d4 = error, d5 = dx, d6 = dy, d7 = pixeles restantes-1 ; a1 = palabra actual, a2 = salto de fila (+-128), a3 = -dy
	.align	2
line_core:
	movea.w	d4,a4			! color
	bsr	clamp14			! d0
	exg	d0,d1
	bsr	clamp14			! d1
	exg	d0,d1
	exg	d0,d2
	bsr	clamp14			! d2
	exg	d0,d2
	exg	d0,d3
	bsr	clamp14			! d3
	exg	d0,d3
	lea	_ql3d_s,a0
	movea.w	S_W(a0),a2
	movea.w	S_H(a0),a3
	bsr	oc_a
	bsr	oc_b
lc_loop:
	move.w	d4,d6
	or.w	d5,d6
	beq	lc_done
	move.w	d4,d6
	and.w	d5,d6
	bne	lc_rej
	tst.w	d4
	bne.b	lc_a
	exg	d0,d2
	exg	d1,d3
	exg	d4,d5			! se trabaja con el extremo que esta fuera
lc_a:	btst	#2,d4
	beq.b	lc_nt
!   arriba: ax += (bx-ax)*(0-ay)/(by-ay) ; ay = 0
	move.w	d2,d6
	sub.w	d0,d6
	move.w	d1,d7
	neg.w	d7
	muls.w	d7,d6
	move.w	d3,d7
	sub.w	d1,d7
	divs.w	d7,d6
	add.w	d6,d0
	moveq	#0,d1
	bra	lc_re
lc_nt:	btst	#3,d4
	beq.b	lc_nb
!   abajo: ax += (bx-ax)*((h-1)-ay)/(by-ay) ; ay = h-1
	move.w	d2,d6
	sub.w	d0,d6
	move.w	a3,d7
	subq.w	#1,d7
	sub.w	d1,d7
	muls.w	d7,d6
	move.w	d3,d7
	sub.w	d1,d7
	divs.w	d7,d6
	add.w	d6,d0
	move.w	a3,d1
	subq.w	#1,d1
	bra.b	lc_re
lc_nb:	btst	#0,d4
	beq.b	lc_nl
!   izquierda: ay += (by-ay)*(0-ax)/(bx-ax) ; ax = 0
	move.w	d3,d6
	sub.w	d1,d6
	move.w	d0,d7
	neg.w	d7
	muls.w	d7,d6
	move.w	d2,d7
	sub.w	d0,d7
	divs.w	d7,d6
	add.w	d6,d1
	moveq	#0,d0
	bra.b	lc_re
!   derecha: ay += (by-ay)*((w-1)-ax)/(bx-ax) ; ax = w-1
lc_nl:	move.w	d3,d6
	sub.w	d1,d6
	move.w	a2,d7
	subq.w	#1,d7
	sub.w	d0,d7
	muls.w	d7,d6
	move.w	d2,d7
	sub.w	d0,d7
	divs.w	d7,d6
	add.w	d6,d1
	move.w	a2,d0
	subq.w	#1,d0
lc_re:	bsr	oc_a
	bra	lc_loop
lc_rej:	moveq	#0,d0
	rts
!   ----- dentro de la ventana: filas y palabras tocadas -----
lc_done:
	move.w	d0,d6
	lsr.w	#2,d6
	cmp.w	S_DWL(a0),d6
	bge.b	ld_1
	move.w	d6,S_DWL(a0)
ld_1:	cmp.w	S_DWR(a0),d6
	ble.b	ld_2
	move.w	d6,S_DWR(a0)
ld_2:	cmp.w	S_DMIN(a0),d1
	bge.b	ld_3
	move.w	d1,S_DMIN(a0)
ld_3:	cmp.w	S_DMAX(a0),d1
	ble.b	ld_4
	move.w	d1,S_DMAX(a0)
ld_4:	move.w	d2,d6
	lsr.w	#2,d6
	cmp.w	S_DWL(a0),d6
	bge.b	ld_5
	move.w	d6,S_DWL(a0)
ld_5:	cmp.w	S_DWR(a0),d6
	ble.b	ld_6
	move.w	d6,S_DWR(a0)
ld_6:	cmp.w	S_DMIN(a0),d3
	bge.b	ld_7
	move.w	d3,S_DMIN(a0)
ld_7:	cmp.w	S_DMAX(a0),d3
	ble.b	ld_8
	move.w	d3,S_DMAX(a0)
!   dx, sentido en x ; dy, salto de fila
ld_8:	move.w	d2,d5
	sub.w	d0,d5
	moveq	#1,d6
	tst.w	d5
	bpl.b	ld_s1
	moveq	#-1,d6
	neg.w	d5
ld_s1:	move.w	d3,d7
	sub.w	d1,d7
	movea.w	#128,a2
	tst.w	d7
	bpl.b	ld_s2
	movea.w	#-128,a2
	neg.w	d7
!   puntero de la palabra y mascara del pixel inicial
ld_s2:	movea.l	S_BASE(a0),a1
	move.w	d1,d3
	lsl.w	#7,d3
	adda.w	d3,a1
	move.w	d0,d3
	lsr.w	#2,d3
	add.w	d3,d3
	adda.w	d3,a1
	and.w	#3,d0
	add.w	d0,d0
	move.w	#$c0c0,d3
	lsr.w	d0,d3
	move.w	d3,d0			! d0 = mascara
	move.w	a4,d1			! d1 = color
	move.w	d6,d2			! d2 = sentido en x
	move.w	d7,d6			! d6 = dy
	move.w	d5,d3
	add.w	d3,d3
	movea.w	d3,a5			! a5 = 2*dx
	move.w	d6,d3
	add.w	d3,d3
	movea.w	d3,a6			! a6 = 2*dy
	move.w	d6,d3
	neg.w	d3
	movea.w	d3,a3			! a3 = -dy
	move.w	a5,d4
	sub.w	a6,d4			! d4 = e2 = 2*(dx-dy)
!   Bresenham de dos errores: si dx >= dy el paso en x se da siempre; si dy > dx el paso en y se da siempre (comprobado
!   por fuerza bruta para dx,dy < 200): cuatro bucles especializados con los mismos pixeles que el general.
	cmp.w	d7,d5
	blt.b	ln_ym
	move.w	d5,d7			! x dominante: pixeles-1 = dx
	tst.w	d2
	bmi.b	ln_xml
ln_xmr:	move.w	(a1),d3
	eor.w	d1,d3
	and.w	d0,d3
	eor.w	d3,(a1)
	cmp.w	d5,d4			! e2 < dx ?  -> paso en y
	bge.b	ln_xr1
	add.w	a5,d4
	adda.w	a2,a1
ln_xr1:	sub.w	a6,d4			! paso en x (siempre)
	ror.w	#2,d0
	bpl.b	ln_xr2
	addq.l	#2,a1
ln_xr2:	dbra	d7,ln_xmr
	moveq	#1,d0
	rts
ln_xml:	move.w	(a1),d3
	eor.w	d1,d3
	and.w	d0,d3
	eor.w	d3,(a1)
	cmp.w	d5,d4
	bge.b	ln_xl1
	add.w	a5,d4
	adda.w	a2,a1
ln_xl1:	sub.w	a6,d4
	rol.w	#2,d0
	bcc.b	ln_xl2			! envuelve ($c0c0 -> $0303): bit 0 = 1
	subq.l	#2,a1
ln_xl2:	dbra	d7,ln_xml
	moveq	#1,d0
	rts
ln_ym:	tst.w	d2
	bmi.b	ln_yml
ln_ymr:	move.w	(a1),d3
	eor.w	d1,d3
	and.w	d0,d3
	eor.w	d3,(a1)
	cmp.w	a3,d4			! e2 > -dy ?  -> paso en x
	ble.b	ln_yr1
	sub.w	a6,d4
	ror.w	#2,d0
	bpl.b	ln_yr1
	addq.l	#2,a1
ln_yr1:	add.w	a5,d4			! paso en y (siempre)
	adda.w	a2,a1
	dbra	d7,ln_ymr
	moveq	#1,d0
	rts
ln_yml:	move.w	(a1),d3
	eor.w	d1,d3
	and.w	d0,d3
	eor.w	d3,(a1)
	cmp.w	a3,d4
	ble.b	ln_yl1
	sub.w	a6,d4
	rol.w	#2,d0
	bcc.b	ln_yl1
	subq.l	#2,a1
ln_yl1:	add.w	a5,d4
	adda.w	a2,a1
	dbra	d7,ln_yml
	moveq	#1,d0
	rts

!  oc_a / oc_b: codigo de salida del punto (d0,d1) -> d4 / del punto (d2,d3) -> d5  (a2 = w, a3 = h)
!    bit0 x<0, bit1 x>=w, bit2 y<0, bit3 y>=h
	.align	2
oc_a:	moveq	#0,d4
	tst.w	d0
	bpl.b	oa_1
	moveq	#1,d4
	bra.b	oa_y
oa_1:	cmp.w	a2,d0
	blt.b	oa_y
	moveq	#2,d4
oa_y:	tst.w	d1
	bpl.b	oa_2
	or.w	#4,d4
	rts
oa_2:	cmp.w	a3,d1
	blt.b	oa_r
	or.w	#8,d4
oa_r:	rts

	.align	2
oc_b:	moveq	#0,d5
	tst.w	d2
	bpl.b	ob_1
	moveq	#1,d5
	bra.b	ob_y
ob_1:	cmp.w	a2,d2
	blt.b	ob_y
	moveq	#2,d5
ob_y:	tst.w	d3
	bpl.b	ob_2
	or.w	#4,d5
	rts
ob_2:	cmp.w	a3,d3
	blt.b	ob_r
	or.w	#8,d5
ob_r:	rts

!  void ql3d_line(i16 x0, i16 y0, i16 x1, i16 y1, i16 colour)
	.align	2
_ql3d_line:
	movem.l	d2-d7/a2-a6,-(a7)
	move.w	48(a7),d0
	move.w	50(a7),d1
	move.w	52(a7),d2
	move.w	54(a7),d3
	move.w	56(a7),d4
	and.w	#7,d4
	add.w	d4,d4
	lea	solid_tab(pc),a0
	move.w	0(a0,d4.w),d4
	bsr	line_core
	movem.l	(a7)+,d2-d7/a2-a6
	rts

