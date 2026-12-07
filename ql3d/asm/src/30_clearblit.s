! ============================================================================
!  BORRADO Y COPIA
! ============================================================================
	.globl	_ql3d_clear
	.globl	_ql3d_blit

!  clear_core: borra filas d0..d1 y palabras d2..d3 de la ventana con el patron (long, d4).
!    entrada: a0 = base de la ventana, d0=y0 d1=y1 (0<=y0<=y1) d2=wl d3=wr (wl<=wr) d4=patron
!    Destruye d0-d7, a0-a6. No usa la convencion C.
!    Bloques de 8 registros (32 bytes) escritos hacia atras con movem.l -(a0); cola de 0..7 longs por salto calculado;
!    palabra impar en una segunda pasada. Con ancho completo (64 palabras desde la 0) las filas son contiguas: una sola tira.
	.align	2
clear_core:
	sub.w	d0,d1			! d1 = filas-1
	lsl.w	#7,d0
	adda.w	d0,a0			! a0 = inicio de la fila y0
	sub.w	d2,d3
	addq.w	#1,d3			! d3 = palabras por fila
	move.l	d4,d5
	move.l	d4,d6
	move.l	d4,d7
	movea.l	d4,a2
	movea.l	d4,a3
	movea.l	d4,a4
	movea.l	d4,a5
	tst.w	d2
	bne.b	cc_gen
	cmp.w	#64,d3
	bne.b	cc_gen
!   ancho completo: filas contiguas -> una sola tira de filas*4 bloques, escrita hacia atras desde su final
	addq.w	#1,d1			! filas
	moveq	#0,d0
	move.w	d1,d0
	lsl.l	#7,d0
	adda.l	d0,a0			! a0 = final de la tira
	lsl.w	#2,d1
	subq.w	#1,d1			! bloques-1
cc_s:	movem.l	d4-d7/a2-a5,-(a0)
	dbra	d1,cc_s
	rts
cc_gen:	add.w	d2,d2
	adda.w	d2,a0			! a0 = inicio del tramo en la fila y0
	move.w	d3,-(a7)		! palabras por fila (2a pasada)
	move.w	d1,-(a7)		! filas-1
	move.l	a0,-(a7)		! inicio
	move.w	d1,d0			! d0 = filas-1
	move.w	d3,d1
	and.w	#$fffe,d1
	add.w	d1,d1			! d1 = bytes de la parte par
	movea.w	#128,a6
	adda.w	d1,a6			! a6 = 128 + bytes: del final de una fila (ya escrita hacia atras) al final de la siguiente
	adda.w	d1,a0			! a0 = final del tramo par (se escribe hacia atras)
	move.w	d3,d1
	lsr.w	#4,d1
	subq.w	#1,d1			! d1 = bloques-1 (-1: ninguno)
	lsr.w	#1,d3
	and.w	#7,d3			! d3 = cola (longs sueltos)
	add.w	d3,d3			! d3 = 2*cola (entrada de la tabla de saltos; 8 sin bloques, 8 con bloques)
	tst.w	d1
	bmi.b	cc_nb
	add.w	#16,d3
cc_nb:	lea	cc_d(pc),a1
	move.w	0(a1,d3.w),d3
	jmp	0(a1,d3.w)
!   un bucle de filas por cada cola 0..7, sin y con bloques (sin saltos calculados dentro de la fila)
cc_d:
	dc.w	cc_l00-cc_d
	dc.w	cc_l01-cc_d
	dc.w	cc_l02-cc_d
	dc.w	cc_l03-cc_d
	dc.w	cc_l04-cc_d
	dc.w	cc_l05-cc_d
	dc.w	cc_l06-cc_d
	dc.w	cc_l07-cc_d
	dc.w	cc_l10-cc_d
	dc.w	cc_l11-cc_d
	dc.w	cc_l12-cc_d
	dc.w	cc_l13-cc_d
	dc.w	cc_l14-cc_d
	dc.w	cc_l15-cc_d
	dc.w	cc_l16-cc_d
	dc.w	cc_l17-cc_d
cc_l00:
	adda.w	a6,a0
	dbra	d0,cc_l00
	bra.w	cc_p2
cc_l01:
	move.l	d4,-(a0)
	adda.w	a6,a0
	dbra	d0,cc_l01
	bra.w	cc_p2
cc_l02:
	move.l	d4,-(a0)
	move.l	d4,-(a0)
	adda.w	a6,a0
	dbra	d0,cc_l02
	bra.w	cc_p2
cc_l03:
	move.l	d4,-(a0)
	move.l	d4,-(a0)
	move.l	d4,-(a0)
	adda.w	a6,a0
	dbra	d0,cc_l03
	bra.w	cc_p2
cc_l04:
	move.l	d4,-(a0)
	move.l	d4,-(a0)
	move.l	d4,-(a0)
	move.l	d4,-(a0)
	adda.w	a6,a0
	dbra	d0,cc_l04
	bra.w	cc_p2
cc_l05:
	move.l	d4,-(a0)
	move.l	d4,-(a0)
	move.l	d4,-(a0)
	move.l	d4,-(a0)
	move.l	d4,-(a0)
	adda.w	a6,a0
	dbra	d0,cc_l05
	bra.w	cc_p2
cc_l06:
	move.l	d4,-(a0)
	move.l	d4,-(a0)
	move.l	d4,-(a0)
	move.l	d4,-(a0)
	move.l	d4,-(a0)
	move.l	d4,-(a0)
	adda.w	a6,a0
	dbra	d0,cc_l06
	bra.w	cc_p2
cc_l07:
	move.l	d4,-(a0)
	move.l	d4,-(a0)
	move.l	d4,-(a0)
	move.l	d4,-(a0)
	move.l	d4,-(a0)
	move.l	d4,-(a0)
	move.l	d4,-(a0)
	adda.w	a6,a0
	dbra	d0,cc_l07
	bra.w	cc_p2
cc_l10:	move.w	d1,d2
cc_b10:	movem.l	d4-d7/a2-a5,-(a0)
	dbra	d2,cc_b10
	adda.w	a6,a0
	dbra	d0,cc_l10
	bra.w	cc_p2
cc_l11:	move.w	d1,d2
cc_b11:	movem.l	d4-d7/a2-a5,-(a0)
	dbra	d2,cc_b11
	move.l	d4,-(a0)
	adda.w	a6,a0
	dbra	d0,cc_l11
	bra.w	cc_p2
cc_l12:	move.w	d1,d2
cc_b12:	movem.l	d4-d7/a2-a5,-(a0)
	dbra	d2,cc_b12
	move.l	d4,-(a0)
	move.l	d4,-(a0)
	adda.w	a6,a0
	dbra	d0,cc_l12
	bra.w	cc_p2
cc_l13:	move.w	d1,d2
cc_b13:	movem.l	d4-d7/a2-a5,-(a0)
	dbra	d2,cc_b13
	move.l	d4,-(a0)
	move.l	d4,-(a0)
	move.l	d4,-(a0)
	adda.w	a6,a0
	dbra	d0,cc_l13
	bra.w	cc_p2
cc_l14:	move.w	d1,d2
cc_b14:	movem.l	d4-d7/a2-a5,-(a0)
	dbra	d2,cc_b14
	move.l	d4,-(a0)
	move.l	d4,-(a0)
	move.l	d4,-(a0)
	move.l	d4,-(a0)
	adda.w	a6,a0
	dbra	d0,cc_l14
	bra.w	cc_p2
cc_l15:	move.w	d1,d2
cc_b15:	movem.l	d4-d7/a2-a5,-(a0)
	dbra	d2,cc_b15
	move.l	d4,-(a0)
	move.l	d4,-(a0)
	move.l	d4,-(a0)
	move.l	d4,-(a0)
	move.l	d4,-(a0)
	adda.w	a6,a0
	dbra	d0,cc_l15
	bra.w	cc_p2
cc_l16:	move.w	d1,d2
cc_b16:	movem.l	d4-d7/a2-a5,-(a0)
	dbra	d2,cc_b16
	move.l	d4,-(a0)
	move.l	d4,-(a0)
	move.l	d4,-(a0)
	move.l	d4,-(a0)
	move.l	d4,-(a0)
	move.l	d4,-(a0)
	adda.w	a6,a0
	dbra	d0,cc_l16
	bra.w	cc_p2
cc_l17:	move.w	d1,d2
cc_b17:	movem.l	d4-d7/a2-a5,-(a0)
	dbra	d2,cc_b17
	move.l	d4,-(a0)
	move.l	d4,-(a0)
	move.l	d4,-(a0)
	move.l	d4,-(a0)
	move.l	d4,-(a0)
	move.l	d4,-(a0)
	move.l	d4,-(a0)
	adda.w	a6,a0
	dbra	d0,cc_l17
	bra.w	cc_p2
cc_p2:
!   segunda pasada: la palabra impar del final de cada fila
	movea.l	(a7)+,a0
	move.w	(a7)+,d0
	move.w	(a7)+,d3
	btst	#0,d3
	beq.b	cc_end
	subq.w	#1,d3
	add.w	d3,d3
	adda.w	d3,a0
cc_o:	move.w	d4,(a0)
	lea	128(a0),a0
	dbra	d0,cc_o
cc_end:	rts

!  blit_core: copia filas d0..d1 y palabras d2..d3 de la ventana a0 (origen) a la a1 (destino).
!    entrada: a0 = base de la ventana origen, a1 = base de la ventana destino, d0=y0 d1=y1 d2=wl d3=wr
!    Destruye d0-d7, a0-a6. Misma estructura que clear_core, leyendo con movem.l (a0)+.
	.align	2
blit_core:
	sub.w	d0,d1			! d1 = filas-1
	lsl.w	#7,d0
	adda.w	d0,a0
	adda.w	d0,a1
	sub.w	d2,d3
	addq.w	#1,d3			! d3 = palabras por fila
	tst.w	d2
	bne.b	bc_gen
	cmp.w	#64,d3
	bne.b	bc_gen
!   ancho completo: una sola tira
	addq.w	#1,d1
	lsl.w	#2,d1
	subq.w	#1,d1
bc_s:	movem.l	(a0)+,d4-d7/a2-a5
	movem.l	d4-d7/a2-a5,(a1)
	lea	32(a1),a1
	dbra	d1,bc_s
	rts
bc_gen:	add.w	d2,d2
	adda.w	d2,a0
	adda.w	d2,a1
	move.w	d3,-(a7)
	move.w	d1,-(a7)
	move.l	a1,-(a7)
	move.l	a0,-(a7)
	move.w	d1,d0			! d0 = filas-1
	move.w	d3,d1
	and.w	#$fffe,d1
	add.w	d1,d1			! bytes de la parte par
	movea.w	#128,a6
	suba.w	d1,a6			! a6 = 128 - bytes: salto de una fila a la siguiente
	move.w	d3,d1
	lsr.w	#4,d1
	subq.w	#1,d1			! d1 = bloques-1
	lsr.w	#1,d3
	and.w	#7,d3			! d3 = cola
	add.w	d3,d3			! d3 = 2*cola (entrada de la tabla de saltos; 8 sin bloques, 8 con bloques)
	tst.w	d1
	bmi.b	bc_nb
	add.w	#16,d3
bc_nb:	lea	bc_d(pc),a3
	move.w	0(a3,d3.w),d3
	jmp	0(a3,d3.w)
!   un bucle de filas por cada cola 0..7, sin y con bloques (sin saltos calculados dentro de la fila)
bc_d:
	dc.w	bc_l00-bc_d
	dc.w	bc_l01-bc_d
	dc.w	bc_l02-bc_d
	dc.w	bc_l03-bc_d
	dc.w	bc_l04-bc_d
	dc.w	bc_l05-bc_d
	dc.w	bc_l06-bc_d
	dc.w	bc_l07-bc_d
	dc.w	bc_l10-bc_d
	dc.w	bc_l11-bc_d
	dc.w	bc_l12-bc_d
	dc.w	bc_l13-bc_d
	dc.w	bc_l14-bc_d
	dc.w	bc_l15-bc_d
	dc.w	bc_l16-bc_d
	dc.w	bc_l17-bc_d
bc_l00:
	adda.w	a6,a0
	adda.w	a6,a1
	dbra	d0,bc_l00
	bra.w	bc_p2
bc_l01:
	move.l	(a0)+,(a1)+
	adda.w	a6,a0
	adda.w	a6,a1
	dbra	d0,bc_l01
	bra.w	bc_p2
bc_l02:
	move.l	(a0)+,(a1)+
	move.l	(a0)+,(a1)+
	adda.w	a6,a0
	adda.w	a6,a1
	dbra	d0,bc_l02
	bra.w	bc_p2
bc_l03:
	move.l	(a0)+,(a1)+
	move.l	(a0)+,(a1)+
	move.l	(a0)+,(a1)+
	adda.w	a6,a0
	adda.w	a6,a1
	dbra	d0,bc_l03
	bra.w	bc_p2
bc_l04:
	move.l	(a0)+,(a1)+
	move.l	(a0)+,(a1)+
	move.l	(a0)+,(a1)+
	move.l	(a0)+,(a1)+
	adda.w	a6,a0
	adda.w	a6,a1
	dbra	d0,bc_l04
	bra.w	bc_p2
bc_l05:
	move.l	(a0)+,(a1)+
	move.l	(a0)+,(a1)+
	move.l	(a0)+,(a1)+
	move.l	(a0)+,(a1)+
	move.l	(a0)+,(a1)+
	adda.w	a6,a0
	adda.w	a6,a1
	dbra	d0,bc_l05
	bra.w	bc_p2
bc_l06:
	move.l	(a0)+,(a1)+
	move.l	(a0)+,(a1)+
	move.l	(a0)+,(a1)+
	move.l	(a0)+,(a1)+
	move.l	(a0)+,(a1)+
	move.l	(a0)+,(a1)+
	adda.w	a6,a0
	adda.w	a6,a1
	dbra	d0,bc_l06
	bra.w	bc_p2
bc_l07:
	move.l	(a0)+,(a1)+
	move.l	(a0)+,(a1)+
	move.l	(a0)+,(a1)+
	move.l	(a0)+,(a1)+
	move.l	(a0)+,(a1)+
	move.l	(a0)+,(a1)+
	move.l	(a0)+,(a1)+
	adda.w	a6,a0
	adda.w	a6,a1
	dbra	d0,bc_l07
	bra.w	bc_p2
bc_l10:	move.w	d1,d2
bc_b10:	movem.l	(a0)+,d4-d7/a2-a5
	movem.l	d4-d7/a2-a5,(a1)
	lea	32(a1),a1
	dbra	d2,bc_b10
	adda.w	a6,a0
	adda.w	a6,a1
	dbra	d0,bc_l10
	bra.w	bc_p2
bc_l11:	move.w	d1,d2
bc_b11:	movem.l	(a0)+,d4-d7/a2-a5
	movem.l	d4-d7/a2-a5,(a1)
	lea	32(a1),a1
	dbra	d2,bc_b11
	move.l	(a0)+,(a1)+
	adda.w	a6,a0
	adda.w	a6,a1
	dbra	d0,bc_l11
	bra.w	bc_p2
bc_l12:	move.w	d1,d2
bc_b12:	movem.l	(a0)+,d4-d7/a2-a5
	movem.l	d4-d7/a2-a5,(a1)
	lea	32(a1),a1
	dbra	d2,bc_b12
	move.l	(a0)+,(a1)+
	move.l	(a0)+,(a1)+
	adda.w	a6,a0
	adda.w	a6,a1
	dbra	d0,bc_l12
	bra.w	bc_p2
bc_l13:	move.w	d1,d2
bc_b13:	movem.l	(a0)+,d4-d7/a2-a5
	movem.l	d4-d7/a2-a5,(a1)
	lea	32(a1),a1
	dbra	d2,bc_b13
	move.l	(a0)+,(a1)+
	move.l	(a0)+,(a1)+
	move.l	(a0)+,(a1)+
	adda.w	a6,a0
	adda.w	a6,a1
	dbra	d0,bc_l13
	bra.w	bc_p2
bc_l14:	move.w	d1,d2
bc_b14:	movem.l	(a0)+,d4-d7/a2-a5
	movem.l	d4-d7/a2-a5,(a1)
	lea	32(a1),a1
	dbra	d2,bc_b14
	move.l	(a0)+,(a1)+
	move.l	(a0)+,(a1)+
	move.l	(a0)+,(a1)+
	move.l	(a0)+,(a1)+
	adda.w	a6,a0
	adda.w	a6,a1
	dbra	d0,bc_l14
	bra.w	bc_p2
bc_l15:	move.w	d1,d2
bc_b15:	movem.l	(a0)+,d4-d7/a2-a5
	movem.l	d4-d7/a2-a5,(a1)
	lea	32(a1),a1
	dbra	d2,bc_b15
	move.l	(a0)+,(a1)+
	move.l	(a0)+,(a1)+
	move.l	(a0)+,(a1)+
	move.l	(a0)+,(a1)+
	move.l	(a0)+,(a1)+
	adda.w	a6,a0
	adda.w	a6,a1
	dbra	d0,bc_l15
	bra.w	bc_p2
bc_l16:	move.w	d1,d2
bc_b16:	movem.l	(a0)+,d4-d7/a2-a5
	movem.l	d4-d7/a2-a5,(a1)
	lea	32(a1),a1
	dbra	d2,bc_b16
	move.l	(a0)+,(a1)+
	move.l	(a0)+,(a1)+
	move.l	(a0)+,(a1)+
	move.l	(a0)+,(a1)+
	move.l	(a0)+,(a1)+
	move.l	(a0)+,(a1)+
	adda.w	a6,a0
	adda.w	a6,a1
	dbra	d0,bc_l16
	bra.w	bc_p2
bc_l17:	move.w	d1,d2
bc_b17:	movem.l	(a0)+,d4-d7/a2-a5
	movem.l	d4-d7/a2-a5,(a1)
	lea	32(a1),a1
	dbra	d2,bc_b17
	move.l	(a0)+,(a1)+
	move.l	(a0)+,(a1)+
	move.l	(a0)+,(a1)+
	move.l	(a0)+,(a1)+
	move.l	(a0)+,(a1)+
	move.l	(a0)+,(a1)+
	move.l	(a0)+,(a1)+
	adda.w	a6,a0
	adda.w	a6,a1
	dbra	d0,bc_l17
	bra.w	bc_p2
bc_p2:
!   segunda pasada: la palabra impar del final de cada fila
	movea.l	(a7)+,a0
	movea.l	(a7)+,a1
	move.w	(a7)+,d0
	move.w	(a7)+,d3
	btst	#0,d3
	beq.b	bc_end
	subq.w	#1,d3
	add.w	d3,d3
	adda.w	d3,a0
	adda.w	d3,a1
bc_o:	move.w	(a0),(a1)
	lea	128(a0),a0
	lea	128(a1),a1
	dbra	d0,bc_o
bc_end:	rts

!  void ql3d_clear(i32 y0, i32 y1, i32 wl, i32 wr, u32 pat)
	.align	2
_ql3d_clear:
	movem.l	d2-d7/a2-a6,-(a7)
	move.l	48(a7),d0
	move.l	52(a7),d1
	move.l	56(a7),d2
	move.l	60(a7),d3
	move.l	64(a7),d4
	movea.l	_ql3d_s,a0
	cmp.w	d0,d1
	blt.b	ccl_x
	cmp.w	d2,d3
	blt.b	ccl_x
	bsr	clear_core
ccl_x:	movem.l	(a7)+,d2-d7/a2-a6
	rts

!  void ql3d_blit(u8 *dst, i32 y0, i32 y1, i32 wl, i32 wr)
	.align	2
_ql3d_blit:
	movem.l	d2-d7/a2-a6,-(a7)
	movea.l	48(a7),a1
	move.l	52(a7),d0
	move.l	56(a7),d1
	move.l	60(a7),d2
	move.l	64(a7),d3
	movea.l	_ql3d_s,a0
	cmp.w	d0,d1
	blt.b	bl_x
	cmp.w	d2,d3
	blt.b	bl_x
	bsr	blit_core
bl_x:	movem.l	(a7)+,d2-d7/a2-a6
	rts

