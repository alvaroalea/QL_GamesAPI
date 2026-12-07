! ============================================================================
!  RELLENO DE TRIANGULOS
! ============================================================================
	.globl	_ql3d_tri

!  tabla por x (0..255), 8 bytes por x: long (mascara izquierda << 16) | desplazamiento en bytes de la palabra (x>>2)*2,
!  long (mascara derecha << 16) | el mismo desplazamiento
	.align	2
pr_masks:
@@XTAB@@

!  Marco de tri_core (desde a7): coordenadas ya ordenadas por y, y variables locales
F_X0		equ	0
F_Y0		equ	2
F_X1		equ	4
F_Y1		equ	6
F_X2		equ	8
F_Y2		equ	10
F_XMIN		equ	12
F_XMAX		equ	14
F_CLIP		equ	16
F_C2		equ	18
F_XS2		equ	20
F_S2		equ	24
F_T		equ	28
F_C1		equ	30
F_SIZE		equ	32

!  tri_core: rellena un triangulo (convexo, siempre).  Sin comprobar orientacion: la hace el llamador.
!    entrada: a1, a2, a3 = punteros a (x,y) (words) de los 3 vertices ; a4 = puntero al par de patrones (long par @0, long impar @4)
!    salida: d0 = 1 si escribio algun pixel, 0 si no. Anota filas y palabras tocadas. Destruye todos los registros salvo a7.
!    Se ordenan los vertices por y: T (arriba), M (medio), F (abajo). Bordes de arriba abajo, igual que el poligono general:
!      L = T->F (largo)   S1 = T->M   S2 = M->F ;  tramo 1: filas de T a M con (L, S1) ; tramo 2: filas de M a F con (L, S2).
!    Cada borde: x(y) = (xs<<16) + pendiente*(y-ys), con la pendiente de slope_calc (la misma que usa el poligono general).
	.align	2
tri_core:
	movem.w	(a1),d0-d1
	movem.w	(a2),d2-d3
	movem.w	(a3),d4-d5
	cmp.w	d1,d3
	bge.b	tc_s1
	exg	d0,d2
	exg	d1,d3
tc_s1:	cmp.w	d3,d5
	bge.b	tc_s3
	exg	d2,d4
	exg	d3,d5
	cmp.w	d1,d3
	bge.b	tc_s3
	exg	d0,d2
	exg	d1,d3
tc_s3:	lea	_ql3d_s,a6
	cmp.w	d1,d5
	beq	tc_rej			! sin altura
	tst.w	d5
	bmi	tc_rej			! ymax < 0
	cmp.w	S_H(a6),d1
	bge	tc_rej			! ymin >= h
	move.w	d0,d6
	move.w	d0,d7
	cmp.w	d6,d2
	bge.b	tc_a1
	move.w	d2,d6
tc_a1:	cmp.w	d7,d2
	ble.b	tc_a2
	move.w	d2,d7
tc_a2:	cmp.w	d6,d4
	bge.b	tc_a3
	move.w	d4,d6
tc_a3:	cmp.w	d7,d4
	ble.b	tc_a4
	move.w	d4,d7
tc_a4:	tst.w	d7
	bmi	tc_rej			! xmax < 0
	cmp.w	S_W(a6),d6
	bge	tc_rej			! xmin >= w
	lea	-16(a7),a7
	movem.w	d0-d7,-(a7)
!   y0c = max(y0,0) -> d6 ; y1c = min(y2,h) -> d7 ; filas sucias
	move.w	F_Y0(a7),d6
	bpl.b	tc_y0
	moveq	#0,d6
tc_y0:	move.w	F_Y2(a7),d7
	cmp.w	S_H(a6),d7
	ble.b	tc_y1
	move.w	S_H(a6),d7
tc_y1:	cmp.w	S_DMIN(a6),d6
	bge.b	tc_d1
	move.w	d6,S_DMIN(a6)
tc_d1:	move.w	d7,d0
	subq.w	#1,d0
	cmp.w	S_DMAX(a6),d0
	ble.b	tc_d2
	move.w	d0,S_DMAX(a6)
!   columnas sucias
tc_d2:	move.w	F_XMIN(a7),d0
	bpl.b	tc_c1
	moveq	#0,d0
tc_c1:	lsr.w	#2,d0
	cmp.w	S_DWL(a6),d0
	bge.b	tc_c2
	move.w	d0,S_DWL(a6)
tc_c2:	move.w	F_XMAX(a7),d0
	move.w	S_W(a6),d1
	cmp.w	d1,d0
	blt.b	tc_c3
	move.w	d1,d0
	subq.w	#1,d0
tc_c3:	lsr.w	#2,d0
	cmp.w	S_DWR(a6),d0
	ble.b	tc_c4
	move.w	d0,S_DWR(a6)
!   hace falta recortar en x?  (xmin < 1 o xmax >= w); si no, las filas no pueden salirse (error de pendiente < 1 px)
tc_c4:	moveq	#1,d2
	cmp.w	#1,F_XMIN(a7)
	blt.b	tc_cl
	move.w	S_W(a6),d0
	cmp.w	F_XMAX(a7),d0
	ble.b	tc_cl
	moveq	#0,d2
tc_cl:	move.w	d2,F_CLIP(a7)
!   puntero de fila, patrones (segun la paridad de la fila y0c), mascaras, flag de dibujo
	movea.l	S_BASE(a6),a0
	move.w	d6,d0
	lsl.w	#7,d0
	adda.w	d0,a0
	move.l	(a4),d4
	movea.l	4(a4),a2
	btst	#0,d6
	beq.b	tc_pp
	exg	d4,a2
tc_pp:	lea	pr_masks(pc),a3
	suba.l	a4,a4
!   borde L: pendiente (a5) y x en la fila y0c (d0)
	move.w	F_X2(a7),d2
	sub.w	F_X0(a7),d2
	move.w	F_Y2(a7),d3
	sub.w	F_Y0(a7),d3
	bsr	slope_calc
	movea.l	d2,a5
	move.w	F_X0(a7),d0
	swap	d0
	clr.w	d0
	move.w	d6,d3
	sub.w	F_Y0(a7),d3		! k = y0c - y0
	beq.b	tc_k1
	bsr	slope_k
	add.l	d2,d0
!   tramo 2 (de max(y0c,y1) a y1c): se prepara ahora, se ejecuta despues
tc_k1:	move.w	F_Y1(a7),d3
	cmp.w	d6,d3
	bge.b	tc_m1
	move.w	d6,d3
tc_m1:	move.w	d3,F_T(a7)
	move.w	d7,d5
	sub.w	d3,d5			! c2
	ble.b	tc_c2z
	move.w	d5,F_C2(a7)
	move.w	F_X2(a7),d2
	sub.w	F_X1(a7),d2
	move.w	F_Y2(a7),d3
	sub.w	F_Y1(a7),d3
	bsr	slope_calc
	move.l	d2,F_S2(a7)
	move.w	F_T(a7),d3
	sub.w	F_Y1(a7),d3		! k2
	beq.b	tc_k20
	bsr	slope_k
	move.w	F_X1(a7),d3
	swap	d3
	clr.w	d3
	add.l	d2,d3
	move.l	d3,F_XS2(a7)
	bra.b	tc_s1x
tc_k20:	move.w	F_X1(a7),d3
	swap	d3
	clr.w	d3
	move.l	d3,F_XS2(a7)
	bra.b	tc_s1x
tc_c2z:	clr.w	F_C2(a7)
!   tramo 1: filas de y0c a min(y1,y1c)-1, bordes L y S1
tc_s1x:	move.w	F_Y1(a7),d3
	cmp.w	d7,d3
	ble.b	tc_m2
	move.w	d7,d3
tc_m2:	sub.w	d6,d3			! c1
	ble	tc_seg2
	move.w	d3,F_C1(a7)
	move.w	F_X1(a7),d2
	sub.w	F_X0(a7),d2
	move.w	F_Y1(a7),d3
	sub.w	F_Y0(a7),d3
	bsr	slope_calc
	movea.l	d2,a6			! a6 = pendiente de S1
	move.w	d6,d3
	sub.w	F_Y0(a7),d3
	beq.b	tc_k3
	bsr	slope_k
	bra.b	tc_k4
tc_k3:	moveq	#0,d2
tc_k4:	move.w	F_X0(a7),d1
	swap	d1
	clr.w	d1
	add.l	d2,d1			! x de S1 en la fila y0c
	move.w	F_C1(a7),d7
	subq.w	#1,d7
	tst.w	F_CLIP(a7)
	bne.b	tc_r1c
	movea.w	#1,a4
	bsr	span_sf
	bra.b	tc_seg2
tc_r1c:	bsr	span_sc
tc_seg2:
	move.w	F_C2(a7),d7
	ble.b	tc_fin
	subq.w	#1,d7
	move.l	F_XS2(a7),d1
	movea.l	F_S2(a7),a6
	tst.w	F_CLIP(a7)
	bne.b	tc_r2c
	movea.w	#1,a4
	bsr	span_sf
	bra.b	tc_fin
tc_r2c:	bsr	span_sc
tc_fin:	move.l	a4,d0
	lea	F_SIZE(a7),a7
	rts
tc_rej:	moveq	#0,d0
	rts

!  i32 ql3d_tri(const i16 *p0, const i16 *p1, const i16 *p2, u32 pat_even, u32 pat_odd, i32 twosided)
	.align	2
_ql3d_tri:
	movem.l	d2-d7/a2-a6,-(a7)
	movea.l	48(a7),a1
	movea.l	52(a7),a2
	movea.l	56(a7),a3
	lea	60(a7),a4
	tst.l	68(a7)
	bne.b	tr_go
	move.w	(a2),d0
	sub.w	(a1),d0			! x1-x0
	move.w	2(a3),d1
	sub.w	2(a1),d1		! y2-y0
	muls.w	d1,d0
	move.w	(a3),d1
	sub.w	(a1),d1			! x2-x0
	move.w	2(a2),d2
	sub.w	2(a1),d2		! y1-y0
	muls.w	d2,d1
	sub.l	d1,d0
	ble.b	tr_rej
tr_go:	bsr	tri_core
	bra.b	tr_x
tr_rej:	moveq	#0,d0
tr_x:	movem.l	(a7)+,d2-d7/a2-a6
	rts

