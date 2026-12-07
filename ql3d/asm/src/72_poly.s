! ============================================================================
!  RELLENO DE POLIGONOS CONVEXOS (n >= 4; con n = 3 se usa tri_core)
! ============================================================================
	.globl	_ql3d_poly

!  Marco de poly_core (desde a7). Cadena = idx (w, en bytes: 4 por punto), rows (w), x (l), slope (l)
P_A		equ	0
P_B		equ	12
P_PTS		equ	24
P_N4		equ	28
P_YCUR		equ	30
P_Y1C		equ	32
P_CLIP		equ	34
P_SIZE		equ	36

!  poly_core: rellena un poligono convexo de n puntos.  Sin comprobar orientacion: la hace el llamador.
!    entrada: a1 = puntos (x,y) words, 4 bytes por punto ; d7.w = n (3..15) ; a4 = puntero al par de patrones (par @0, impar @4)
!    salida: d0 = 1 si escribio algun pixel. Anota filas y palabras tocadas. Destruye todos los registros salvo a7.
!    Dos cadenas desde el vertice superior (A hacia delante, B hacia atras) avanzadas con edge_next (el mismo algoritmo que la
!    referencia C); los tramos entre cambios de borde los rellena el motor de filas.
	.align	2
poly_core:
	lea	_ql3d_s,a6
	movea.l	a1,a0
	move.w	d7,d0
	subq.w	#2,d0
	move.w	(a0)+,d1		! xmin
	move.w	d1,d2			! xmax
	move.w	(a0)+,d3		! ymin
	move.w	d3,d5			! ymax
pb_l:	move.w	(a0)+,d6
	cmp.w	d1,d6
	bge.b	pb_1
	move.w	d6,d1
	bra.b	pb_2
pb_1:	cmp.w	d2,d6
	ble.b	pb_2
	move.w	d6,d2
pb_2:	move.w	(a0)+,d6
	cmp.w	d3,d6
	bge.b	pb_3
	move.w	d6,d3
	bra.b	pb_4
pb_3:	cmp.w	d5,d6
	ble.b	pb_4
	move.w	d6,d5
pb_4:	dbra	d0,pb_l
	cmp.w	d3,d5
	beq	pc_rej
	tst.w	d2
	bmi	pc_rej
	cmp.w	S_W(a6),d1
	bge	pc_rej
	tst.w	d5
	bmi	pc_rej
	cmp.w	S_H(a6),d3
	bge	pc_rej
	lea	-P_SIZE(a7),a7
	move.l	a1,P_PTS(a7)
	move.w	d7,d0
	lsl.w	#2,d0
	move.w	d0,P_N4(a7)
!   y0c -> d6 ; y1c -> d0 ; filas sucias
	move.w	d3,d6
	bpl.b	pc_y0
	moveq	#0,d6
pc_y0:	move.w	d5,d0
	cmp.w	S_H(a6),d0
	ble.b	pc_y1
	move.w	S_H(a6),d0
pc_y1:	move.w	d6,P_YCUR(a7)
	move.w	d0,P_Y1C(a7)
	cmp.w	S_DMIN(a6),d6
	bge.b	pc_d1
	move.w	d6,S_DMIN(a6)
pc_d1:	subq.w	#1,d0
	cmp.w	S_DMAX(a6),d0
	ble.b	pc_d2
	move.w	d0,S_DMAX(a6)
!   columnas sucias
pc_d2:	move.w	d1,d0
	bpl.b	pc_c1
	moveq	#0,d0
pc_c1:	lsr.w	#2,d0
	cmp.w	S_DWL(a6),d0
	bge.b	pc_c2
	move.w	d0,S_DWL(a6)
pc_c2:	move.w	d2,d0
	move.w	S_W(a6),d7
	cmp.w	d7,d0
	blt.b	pc_c3
	move.w	d7,d0
	subq.w	#1,d0
pc_c3:	lsr.w	#2,d0
	cmp.w	S_DWR(a6),d0
	ble.b	pc_c4
	move.w	d0,S_DWR(a6)
!   recorte en x necesario? (xmin < 1 o xmax >= w)
pc_c4:	moveq	#1,d0
	cmp.w	#1,d1
	blt.b	pc_cl
	cmp.w	d7,d2
	bge.b	pc_cl
	moveq	#0,d0
pc_cl:	move.w	d0,P_CLIP(a7)
!   vertice superior: primer indice con y == ymin
	movea.l	P_PTS(a7),a0
	addq.l	#2,a0
	moveq	#0,d0
pc_t:	cmp.w	(a0),d3
	beq.b	pc_tf
	addq.w	#4,d0
	addq.l	#4,a0
	bra.b	pc_t
pc_tf:	move.w	d0,P_A(a7)
	move.w	d0,P_B(a7)
	clr.w	P_A+2(a7)
	clr.w	P_B+2(a7)
!   puntero de fila, patrones, mascaras, flag de dibujo
	movea.l	S_BASE(a6),a0
	move.w	d6,d0
	lsl.w	#7,d0
	adda.w	d0,a0
	move.l	(a4),d4
	movea.l	4(a4),a2
	btst	#0,d6
	beq.b	pc_pp
	exg	d4,a2
pc_pp:	lea	pr_masks(pc),a3
	suba.l	a4,a4
!   ----- bucle de tramos -----
pm_top:	move.w	P_YCUR(a7),d0
	cmp.w	P_Y1C(a7),d0
	bge	pm_end
	tst.w	P_A+2(a7)
	bgt.b	pm_a
	lea	P_A(a7),a1
	moveq	#4,d5
	bsr	edge_next
	tst.w	d0
	beq	pm_end
pm_a:	tst.w	P_B+2(a7)
	bgt.b	pm_b
	lea	P_B(a7),a1
	moveq	#-4,d5
	bsr	edge_next
	tst.w	d0
	beq	pm_end
pm_b:	move.w	P_A+2(a7),d7
	cmp.w	P_B+2(a7),d7
	ble.b	pm_c1
	move.w	P_B+2(a7),d7
pm_c1:	move.w	P_Y1C(a7),d0
	sub.w	P_YCUR(a7),d0
	cmp.w	d0,d7
	ble.b	pm_c2
	move.w	d0,d7			! d7 = cnt
pm_c2:	sub.w	d7,P_A+2(a7)
	sub.w	d7,P_B+2(a7)
	add.w	d7,P_YCUR(a7)
	subq.w	#1,d7
	move.l	P_A+4(a7),d0
	move.l	P_B+4(a7),d1
	movea.l	P_A+8(a7),a5
	movea.l	P_B+8(a7),a6
	tst.w	P_CLIP(a7)
	bne.b	pm_rc
	movea.w	#1,a4
	bsr	span_sf
	bra.b	pm_sv
pm_rc:	bsr	span_sc
pm_sv:	move.l	d0,P_A+4(a7)
	move.l	d1,P_B+4(a7)
	bra	pm_top
pm_end:	move.l	a4,d0
	lea	P_SIZE(a7),a7
	rts
pc_rej:	moveq	#0,d0
	rts

!  edge_next: avanza una cadena al siguiente borde util (misma logica que edge_next de la referencia C).
!    entrada: a1 = cadena (en el marco de poly_core), d5.w = direccion (+4 / -4), el resto se lee del marco (P_PTS, P_N4, P_YCUR)
!    salida: d0 = 1 (cadena actualizada: x, slope, rows >= 1, idx) o 0 (cadena terminada).
!    Conserva a0, a2, a3, a4, d4 ; destruye d0-d3, d5-d7, a1, a5, a6. El marco esta 4 bytes mas arriba (por la direccion de retorno).
	.align	2
edge_next:
	movea.l	a1,a6
	movea.l	P_PTS+4(a7),a5
	move.w	P_N4+4(a7),d7
	lsr.w	#2,d7
	subq.w	#1,d7			! d7 = guarda-1: n vueltas como maximo
	move.w	P_YCUR+4(a7),d0
en_lp:	move.w	(a6),d1			! idx
	move.w	d1,d2
	add.w	d5,d2
	bpl.b	en_p
	move.w	P_N4+4(a7),d2
	subq.w	#4,d2
	bra.b	en_ok
en_p:	cmp.w	P_N4+4(a7),d2
	blt.b	en_ok
	moveq	#0,d2
en_ok:	move.w	2(a5,d1.w),d3		! ys
	move.w	2(a5,d2.w),d6		! ye
	cmp.w	d3,d6
	blt.b	en_fail			! ye < ys: cadena terminada
	beq.b	en_skip			! borde plano
	cmp.w	d0,d6
	ble.b	en_skip			! ye <= ycur: ya pasado
	move.w	0(a5,d1.w),d7		! xs
	move.w	d3,d5			! ys
	move.w	d2,(a6)			! idx = j
	move.w	0(a5,d2.w),d2
	sub.w	d7,d2			! dx
	move.w	d6,d3
	sub.w	d5,d3			! dy
	bsr	slope_calc
	move.l	d2,8(a6)
	move.w	d0,d3
	sub.w	d5,d3			! ycur - ys
	ble.b	en_k0
	bsr	slope_k			! d2 = pendiente * k
	move.w	d7,d3
	swap	d3
	clr.w	d3
	add.l	d2,d3
	move.l	d3,4(a6)
	sub.w	d0,d6
	move.w	d6,2(a6)		! rows = ye - ycur
	moveq	#1,d0
	rts
en_k0:	move.w	d7,d3
	swap	d3
	clr.w	d3
	move.l	d3,4(a6)
	sub.w	d5,d6
	move.w	d6,2(a6)		! rows = ye - ys
	moveq	#1,d0
	rts
en_skip:
	move.w	d2,(a6)
	dbra	d7,en_lp
en_fail:
	moveq	#0,d0
	rts

!  i32 ql3d_poly(i32 n, const i16 *pts, u32 pat_even, u32 pat_odd, i32 twosided)
	.align	2
_ql3d_poly:
	movem.l	d2-d7/a2-a6,-(a7)
	move.l	48(a7),d7
	movea.l	52(a7),a1
	lea	56(a7),a4
	tst.l	64(a7)
	bne.b	pw_go
	move.w	4(a1),d0
	sub.w	(a1),d0			! x1-x0
	move.w	10(a1),d1
	sub.w	2(a1),d1		! y2-y0
	muls.w	d1,d0
	move.w	8(a1),d1
	sub.w	(a1),d1			! x2-x0
	move.w	6(a1),d2
	sub.w	2(a1),d2		! y1-y0
	muls.w	d2,d1
	sub.l	d1,d0
	ble.b	pw_rej
pw_go:	cmp.w	#3,d7
	bne.b	pw_n
	lea	4(a1),a2
	lea	8(a1),a3
	bsr	tri_core
	bra.b	pw_x
pw_n:	bsr	poly_core
	bra.b	pw_x
pw_rej:	moveq	#0,d0
pw_x:	movem.l	(a7)+,d2-d7/a2-a6
	rts

