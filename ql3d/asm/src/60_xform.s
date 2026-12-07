! ============================================================================
!  TRANSFORMACION + PROYECCION
! ============================================================================
	.globl	_ql3d_xform

!  void ql3d_xform(const u8 *model): transforma y proyecta todos los vertices a ql3d_proj[] (x, y, z, sin usar)
!    z = ((m6*vx + m7*vy + m8*vz) >> shz) + tz ;  x = clamp(((m0*vx + m1*vy + m2*vz) >> shx) + tx) / z + cx ; y igual con m3..m5, ty, cy
!  Registros: a0 = vertices, a1 = salida, a2 = ql3d_o, a3 = 16384, a5 = cx, a6 = cy
!             d7 = contador, d6/d5/d4 = vx/vy/vz, d3 = z, d2 = shx, d0/d1 = temporales
!  Las multiplicaciones llevan como fuente la coordenada del vertice (pocos bits distintos): muls.w es mas rapido.
	.align	2
_ql3d_xform:
	movem.l	d2-d7/a2-a6,-(a7)
	movea.l	48(a7),a0
	lea	_ql3d_o,a2
	lea	_ql3d_proj,a1
	lea	_ql3d_s,a3
	movea.w	S_CX(a3),a5
	movea.w	S_CY(a3),a6
	movea.w	#16384,a3
	move.w	O_SHX(a2),d2
	moveq	#0,d7
	move.b	(a0),d7
	subq.w	#1,d7
	bmi	xf_end
	lea	6(a0),a0
!   copia de la matriz en la pila en el orden z, x, y (m6..m8, m0..m2, m3..m5): se recorre con (a4)+ (2 palabras menos por producto)
	lea	-18(a7),a7
	move.w	O_M+12(a2),(a7)
	move.w	O_M+14(a2),2(a7)
	move.w	O_M+16(a2),4(a7)
	move.l	O_M(a2),6(a7)
	move.w	O_M+4(a2),10(a7)
	move.l	O_M+6(a2),12(a7)
	move.w	O_M+10(a2),16(a7)
xf_v:	movea.l	a7,a4
	move.b	(a0)+,d6
	ext.w	d6
	move.b	(a0)+,d5
	ext.w	d5
	move.b	(a0)+,d4
	ext.w	d4
!   z
	move.w	(a4)+,d0
	muls.w	d6,d0
	move.w	(a4)+,d1
	muls.w	d5,d1
	add.l	d1,d0
	move.w	(a4)+,d1
	muls.w	d4,d1
	add.l	d1,d0
	move.w	O_SHZ(a2),d1
	asr.l	d1,d0
	add.w	O_TZ(a2),d0
	move.w	d0,d3
!   x
	move.w	(a4)+,d0
	muls.w	d6,d0
	move.w	(a4)+,d1
	muls.w	d5,d1
	add.l	d1,d0
	move.w	(a4)+,d1
	muls.w	d4,d1
	add.l	d1,d0
	asr.l	d2,d0
	add.l	O_TX(a2),d0
	divs.w	d3,d0
	bvc.b	xf_x1
	tst.l	d0
	bmi.b	xf_xn
	move.w	#16383,d0
	bra.b	xf_x3
xf_xn:	move.w	#-16384,d0
	bra.b	xf_x3
xf_x1:	move.w	d0,d1
	add.w	a3,d1
	bpl.b	xf_x3
	tst.w	d0
	bmi.b	xf_xn
	move.w	#16383,d0
xf_x3:	add.w	a5,d0
	move.w	d0,(a1)+
!   y
	move.w	(a4)+,d0
	muls.w	d6,d0
	move.w	(a4)+,d1
	muls.w	d5,d1
	add.l	d1,d0
	move.w	(a4)+,d1
	muls.w	d4,d1
	add.l	d1,d0
	asr.l	d2,d0
	add.l	O_TY(a2),d0
	divs.w	d3,d0
	bvc.b	xf_y1
	tst.l	d0
	bmi.b	xf_yn
	move.w	#16383,d0
	bra.b	xf_y3
xf_yn:	move.w	#-16384,d0
	bra.b	xf_y3
xf_y1:	move.w	d0,d1
	add.w	a3,d1
	bpl.b	xf_y3
	tst.w	d0
	bmi.b	xf_yn
	move.w	#16383,d0
xf_y3:	add.w	a6,d0
	move.w	d0,(a1)+
	move.w	d3,(a1)+
	addq.l	#2,a1
	dbra	d7,xf_v
	lea	18(a7),a7
xf_end:	movem.l	(a7)+,d2-d7/a2-a6
	rts

