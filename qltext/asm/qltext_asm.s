! AUTOGENERADO por tools/gen_asm.py -- no editar a mano.
! qltext: nucleo en ensamblador (as68). Referencia: src/qltext.c (qt_layout_c, qt_rows8_c/qt_rows4_c, qt_cells8_c/qt_cells4_c).

	.globl	_qt_layout_a
	.globl	_qt_rows8_a
	.globl	_qt_rows4_a
	.globl	_qt_cells8_a
	.globl	_qt_cells4_a
	.text

! ---- busqueda de glifo: a0 = blob, d5.w = primer codigo, d6.w = numero de glifos; d0.l = codigo -> d1.l = desplazamiento (0 = ausente)
! (pliega a-z si la fuente lo pide y cae en el glifo por omision, como glyph_rec de qltext.c). Destruye d0, d1.
qtl_rec:
	btst	#1,4(a0)
	beq	qtl_1
	cmp.w	#97,d0
	bcs	qtl_1
	cmp.w	#122,d0
	bhi	qtl_1
	sub.w	#32,d0
qtl_1:
	bsr	qtl_t
	tst.w	d1
	bne	qtl_ok
	moveq	#0,d0
	move.b	11(a0),d0
	beq	qtl_ok
	bsr	qtl_t
qtl_ok:
	and.l	#$FFFF,d1
	rts
qtl_t:
	move.w	d0,d1
	sub.w	d5,d1
	cmp.w	d6,d1
	bcc	qtl_n
	add.w	d1,d1
	move.w	16(a0,d1.w),d1
	rts
qtl_n:
	moveq	#0,d1
	rts

! prepara d5/d6 desde la cabecera de a0
qtl_hdr:
	moveq	#0,d5
	move.b	8(a0),d5
	moveq	#0,d6
	move.b	9(a0),d6
	bne	qtl_h1
	move.w	#256,d6
qtl_h1:
	rts

! ---- long qt_layout_a(const u8 *blob, const u8 *s, long n, long x, qt_js *js, qt_glyph *out)
_qt_layout_a:
	movem.l	d2-d6/a2-a5,-(a7)
	move.l	40(a7),a0
	move.l	44(a7),a1
	move.l	48(a7),d3
	move.l	52(a7),d4
	move.l	56(a7),a2
	move.l	60(a7),a3
	bsr	qtl_hdr
	subq.l	#1,d3
	blt	qly_end
qly_loop:
	moveq	#0,d0
	move.b	(a1)+,d0
	move.w	d0,d2
	bsr	qtl_rec
	tst.l	d1
	beq	qly_sp
	move.l	a0,a5
	adda.l	d1,a5
	tst.b	2(a5)
	beq	qly_noink
	move.b	1(a5),d1
	ext.w	d1
	ext.l	d1
	add.l	d4,d1
	move.l	a5,(a3)+
	move.w	d1,(a3)+
	clr.w	(a3)+
qly_noink:
	moveq	#0,d1
	move.b	(a5),d1
	add.l	d1,d4
qly_sp:
	cmp.b	#32,d2
	bne	qly_next
	add.l	0(a2),d4
	move.l	4(a2),d0
	beq	qly_next
	add.l	d0,12(a2)
	move.l	12(a2),d1
	cmp.l	8(a2),d1
	blt	qly_next
	sub.l	8(a2),d1
	move.l	d1,12(a2)
	add.l	16(a2),d4
qly_next:
	dbra	d3,qly_loop
qly_end:
	clr.l	(a3)
	move.l	d4,d0
	movem.l	(a7)+,d2-d6/a2-a5
	rts

! ---- void qt_rows8_a(qt_job *j)
_qt_rows8_a:
	movem.l	d2-d7/a2-a6,-(a7)
	lea	-12(a7),a7
	move.l	56(a7),a6
	move.l	16(a6),0(a7)
	move.l	12(a6),d0
	mulu	22(a6),d0
	move.l	d0,8(a7)
	move.l	0(a6),a5
	lea	qtm_mask(pc),a0
	tst.l	0(a7)
	ble	qr8_end
qr8_row:
	move.l	56(a6),a2
	move.l	24(a6),d1
	move.l	a2,a3
qr8_z:
	clr.l	(a3)+
	dbra	d1,qr8_z
	moveq	#-1,d7
	cmp.l	#2,20(a6)
	bne	qr8_m4
	move.l	#$FFFF0000,d7
qr8_m4:
	move.l	24(a6),d5
	lsl.l	#5,d5
	move.l	8(a7),d6
	move.l	8(a6),a3
qr8_g:
	move.l	(a3),d0
	beq	qr8_gd
	move.l	d0,a1
	move.l	4(a1,d6.l),d1
	and.l	d7,d1
	beq	qr8_gn
	move.w	4(a3),d0
	ext.l	d0
	cmp.l	d5,d0
	bge	qr8_gn
	tst.l	d0
	bpl	qr8_gp
	cmp.l	#-32,d0
	ble	qr8_gn
	neg.l	d0
	lsl.l	d0,d1
	beq	qr8_gn
	moveq	#0,d0
qr8_gp:
	move.l	d0,d2
	lsr.l	#5,d2
	lsl.l	#2,d2
	and.l	#31,d0
	move.l	d1,d3
	lsr.l	d0,d3
	or.l	d3,0(a2,d2.l)
	tst.l	d0
	beq	qr8_gn
	moveq	#32,d3
	sub.l	d0,d3
	lsl.l	d3,d1
	or.l	d1,4(a2,d2.l)
qr8_gn:
	addq.l	#8,a3
	bra	qr8_g
qr8_gd:
	move.l	36(a6),a4
	move.l	a2,a3
	move.l	24(a6),d1
	subq.l	#1,d1
qr8_c:
	move.l	(a4)+,d0
	and.l	d0,(a3)+
	dbra	d1,qr8_c
	move.l	28(a6),d0
	move.l	32(a6),d1
	sub.l	d0,d1
	move.l	d1,4(a7)
	move.l	56(a6),a2
	move.l	d0,d1
	lsl.l	#2,d1
	adda.l	d1,a2
	lsl.l	#4,d0
	move.l	a5,a3
	adda.l	d0,a3
	move.l	48(a6),d4
	move.l	52(a6),d5
	move.l	44(a6),d0
	beq	qr8_T
	cmp.l	#1,d0
	beq	qr8_O
qr8_X:
	move.l	(a2)+,d0
	beq	qr8_Xs
	moveq	#7,d2
	move.l	a3,a1
qr8_Xn:
	rol.l	#4,d0
	move.w	d0,d1
	and.w	#15,d1
	beq	qr8_Xz
	add.w	d1,d1
	move.w	0(a0,d1.w),d1
	move.w	d4,d3
	and.w	d1,d3
	eor.w	d3,(a1)
qr8_Xz:
	addq.l	#2,a1
	dbra	d2,qr8_Xn
qr8_Xs:
	lea	16(a3),a3
	subq.l	#1,4(a7)
	bpl	qr8_X
	bra	qr8_nx
qr8_T:
	move.l	(a2)+,d0
	beq	qr8_Ts
	moveq	#7,d2
	move.l	a3,a1
qr8_Tn:
	rol.l	#4,d0
	move.w	d0,d1
	and.w	#15,d1
	beq	qr8_Tz
	add.w	d1,d1
	move.w	0(a0,d1.w),d1
	move.w	(a1),d3
	eor.w	d4,d3
	and.w	d1,d3
	eor.w	d3,(a1)
qr8_Tz:
	addq.l	#2,a1
	dbra	d2,qr8_Tn
qr8_Ts:
	lea	16(a3),a3
	subq.l	#1,4(a7)
	bpl	qr8_T
	bra	qr8_nx
qr8_O:
	move.l	40(a6),a4
	move.l	28(a6),d0
	lsl.l	#2,d0
	adda.l	d0,a4
qr8_Ol:
	move.l	(a2)+,d0
	move.l	(a4)+,d1
	or.l	d0,d1
	beq	qr8_Os
	moveq	#7,d2
	move.l	a3,a1
qr8_On:
	rol.l	#4,d0
	rol.l	#4,d1
	move.w	d1,d3
	and.w	#15,d3
	beq	qr8_Oz
	move.w	d0,d6
	and.w	#15,d6
	add.w	d6,d6
	move.w	0(a0,d6.w),d6
	move.w	d4,d7
	eor.w	d5,d7
	and.w	d6,d7
	eor.w	d5,d7
	cmp.w	#15,d3
	beq	qr8_Of
	add.w	d3,d3
	move.w	0(a0,d3.w),d3
	move.w	d3,d6
	not.w	d6
	and.w	(a1),d6
	and.w	d3,d7
	or.w	d7,d6
	move.w	d6,(a1)
	bra	qr8_Oz
qr8_Of:
	move.w	d7,(a1)
qr8_Oz:
	addq.l	#2,a1
	dbra	d2,qr8_On
qr8_Os:
	lea	16(a3),a3
	subq.l	#1,4(a7)
	bpl	qr8_Ol
qr8_nx:
	add.l	4(a6),a5
	move.l	20(a6),d0
	add.l	d0,8(a7)
	subq.l	#1,0(a7)
	bgt	qr8_row
qr8_end:
	lea	12(a7),a7
	movem.l	(a7)+,d2-d7/a2-a6
	rts

! ---- void qt_rows4_a(qt_job *j)
_qt_rows4_a:
	movem.l	d2-d7/a2-a6,-(a7)
	lea	-12(a7),a7
	move.l	56(a7),a6
	move.l	16(a6),0(a7)
	move.l	12(a6),d0
	mulu	22(a6),d0
	move.l	d0,8(a7)
	move.l	0(a6),a5
	lea	qtm_mask(pc),a0
	tst.l	0(a7)
	ble	qr4_end
qr4_row:
	move.l	56(a6),a2
	move.l	24(a6),d1
	move.l	a2,a3
qr4_z:
	clr.l	(a3)+
	dbra	d1,qr4_z
	moveq	#-1,d7
	cmp.l	#2,20(a6)
	bne	qr4_m4
	move.l	#$FFFF0000,d7
qr4_m4:
	move.l	24(a6),d5
	lsl.l	#5,d5
	move.l	8(a7),d6
	move.l	8(a6),a3
qr4_g:
	move.l	(a3),d0
	beq	qr4_gd
	move.l	d0,a1
	move.l	4(a1,d6.l),d1
	and.l	d7,d1
	beq	qr4_gn
	move.w	4(a3),d0
	ext.l	d0
	cmp.l	d5,d0
	bge	qr4_gn
	tst.l	d0
	bpl	qr4_gp
	cmp.l	#-32,d0
	ble	qr4_gn
	neg.l	d0
	lsl.l	d0,d1
	beq	qr4_gn
	moveq	#0,d0
qr4_gp:
	move.l	d0,d2
	lsr.l	#5,d2
	lsl.l	#2,d2
	and.l	#31,d0
	move.l	d1,d3
	lsr.l	d0,d3
	or.l	d3,0(a2,d2.l)
	tst.l	d0
	beq	qr4_gn
	moveq	#32,d3
	sub.l	d0,d3
	lsl.l	d3,d1
	or.l	d1,4(a2,d2.l)
qr4_gn:
	addq.l	#8,a3
	bra	qr4_g
qr4_gd:
	move.l	36(a6),a4
	move.l	a2,a3
	move.l	24(a6),d1
	subq.l	#1,d1
qr4_c:
	move.l	(a4)+,d0
	and.l	d0,(a3)+
	dbra	d1,qr4_c
	move.l	28(a6),d0
	move.l	32(a6),d1
	sub.l	d0,d1
	move.l	d1,4(a7)
	move.l	56(a6),a2
	move.l	d0,d1
	lsl.l	#2,d1
	adda.l	d1,a2
	lsl.l	#3,d0
	move.l	a5,a3
	adda.l	d0,a3
	move.l	48(a6),d4
	move.l	52(a6),d5
	move.l	44(a6),d0
	beq	qr4_T
	cmp.l	#1,d0
	beq	qr4_O
qr4_X:
	move.l	(a2)+,d0
	beq	qr4_Xs
	moveq	#3,d2
	move.l	a3,a1
qr4_Xn:
	rol.l	#8,d0
	move.b	d0,d1
	beq	qr4_Xz
	lsl.w	#8,d1
	move.b	d0,d1
	move.w	d4,d3
	and.w	d1,d3
	eor.w	d3,(a1)
qr4_Xz:
	addq.l	#2,a1
	dbra	d2,qr4_Xn
qr4_Xs:
	lea	8(a3),a3
	subq.l	#1,4(a7)
	bpl	qr4_X
	bra	qr4_nx
qr4_T:
	move.l	(a2)+,d0
	beq	qr4_Ts
	moveq	#3,d2
	move.l	a3,a1
qr4_Tn:
	rol.l	#8,d0
	move.b	d0,d1
	beq	qr4_Tz
	lsl.w	#8,d1
	move.b	d0,d1
	move.w	(a1),d3
	eor.w	d4,d3
	and.w	d1,d3
	eor.w	d3,(a1)
qr4_Tz:
	addq.l	#2,a1
	dbra	d2,qr4_Tn
qr4_Ts:
	lea	8(a3),a3
	subq.l	#1,4(a7)
	bpl	qr4_T
	bra	qr4_nx
qr4_O:
	move.l	40(a6),a4
	move.l	28(a6),d0
	lsl.l	#2,d0
	adda.l	d0,a4
qr4_Ol:
	move.l	(a2)+,d0
	move.l	(a4)+,d1
	or.l	d0,d1
	beq	qr4_Os
	moveq	#3,d2
	move.l	a3,a1
qr4_On:
	rol.l	#8,d0
	rol.l	#8,d1
	move.b	d1,d3
	beq	qr4_Oz
	move.b	d0,d6
	lsl.w	#8,d6
	move.b	d0,d6
	move.w	d4,d7
	eor.w	d5,d7
	and.w	d6,d7
	eor.w	d5,d7
	cmp.b	#255,d3
	beq	qr4_Of
	lsl.w	#8,d3
	move.b	d1,d3
	move.w	d3,d6
	not.w	d6
	and.w	(a1),d6
	and.w	d3,d7
	or.w	d7,d6
	move.w	d6,(a1)
	bra	qr4_Oz
qr4_Of:
	move.w	d7,(a1)
qr4_Oz:
	addq.l	#2,a1
	dbra	d2,qr4_On
qr4_Os:
	lea	8(a3),a3
	subq.l	#1,4(a7)
	bpl	qr4_Ol
qr4_nx:
	add.l	4(a6),a5
	move.l	20(a6),d0
	add.l	d0,8(a7)
	subq.l	#1,0(a7)
	bgt	qr4_row
qr4_end:
	lea	12(a7),a7
	movem.l	(a7)+,d2-d7/a2-a6
	rts

! ---- long qt_cells8_a(qt_cjob *j)
_qt_cells8_a:
	movem.l	d2-d7/a2-a6,-(a7)
	move.l	48(a7),a6
	move.l	8(a6),a0
	move.l	12(a6),a2
	move.l	0(a6),a4
	move.l	36(a6),a3
	move.w	30(a6),d4
	move.w	34(a6),d2
	move.w	d4,d0
	swap	d4
	move.w	d0,d4
	move.w	d2,d0
	swap	d2
	move.w	d0,d2
	move.l	d4,d3
	eor.l	d2,d3
	moveq	#0,d7
qc8_ch:
	cmp.l	16(a6),d7
	bge	qc8_done
	bsr	qtl_hdr
	moveq	#0,d0
	move.b	(a2),d0
	bsr	qtl_rec
	tst.l	d1
	beq	qc8_done
	move.l	a0,a1
	adda.l	d1,a1
	addq.l	#4,a1
	moveq	#0,d6
	move.b	5(a0),d6
	move.l	20(a6),d5
	subq.l	#1,d5
	move.l	a4,a5
	move.l	24(a6),d0
	beq	qc8_T
	cmp.l	#1,d0
	beq	qc8_O
qc8_X:
	moveq	#0,d1
	move.b	(a1),d1
	adda.l	d6,a1
	add.w	d1,d1
	add.w	d1,d1
	move.l	0(a3,d1.w),d1
	and.l	d4,d1
	eor.l	d1,(a5)
	add.l	4(a6),a5
	dbra	d5,qc8_X
	bra	qc8_nx
qc8_O:
	moveq	#0,d1
	move.b	(a1),d1
	adda.l	d6,a1
	add.w	d1,d1
	add.w	d1,d1
	move.l	0(a3,d1.w),d1
	and.l	d3,d1
	eor.l	d2,d1
	move.l	d1,(a5)
	add.l	4(a6),a5
	dbra	d5,qc8_O
	bra	qc8_nx
qc8_T:
	moveq	#0,d1
	move.b	(a1),d1
	adda.l	d6,a1
	add.w	d1,d1
	add.w	d1,d1
	move.l	0(a3,d1.w),d1
	move.l	(a5),d0
	eor.l	d4,d0
	and.l	d1,d0
	eor.l	d0,(a5)
	add.l	4(a6),a5
	dbra	d5,qc8_T
qc8_nx:
	addq.l	#1,a2
	addq.l	#4,a4
	addq.l	#1,d7
	bra	qc8_ch
qc8_done:
	move.l	d7,d0
	movem.l	(a7)+,d2-d7/a2-a6
	rts

! ---- long qt_cells4_a(qt_cjob *j)
_qt_cells4_a:
	movem.l	d2-d7/a2-a6,-(a7)
	move.l	48(a7),a6
	move.l	8(a6),a0
	move.l	12(a6),a2
	move.l	0(a6),a4
	move.l	36(a6),a3
	move.w	30(a6),d4
	move.w	34(a6),d2
	move.l	d4,d3
	eor.l	d2,d3
	moveq	#0,d7
qc4_ch:
	cmp.l	16(a6),d7
	bge	qc4_done
	bsr	qtl_hdr
	moveq	#0,d0
	move.b	(a2),d0
	bsr	qtl_rec
	tst.l	d1
	beq	qc4_done
	move.l	a0,a1
	adda.l	d1,a1
	addq.l	#4,a1
	moveq	#0,d6
	move.b	5(a0),d6
	move.l	20(a6),d5
	subq.l	#1,d5
	move.l	a4,a5
	move.l	24(a6),d0
	beq	qc4_T
	cmp.l	#1,d0
	beq	qc4_O
qc4_X:
	moveq	#0,d1
	move.b	(a1),d1
	adda.l	d6,a1
	move.w	d1,d0
	lsl.w	#8,d1
	move.b	d0,d1
	and.w	d4,d1
	eor.w	d1,(a5)
	add.l	4(a6),a5
	dbra	d5,qc4_X
	bra	qc4_nx
qc4_O:
	moveq	#0,d1
	move.b	(a1),d1
	adda.l	d6,a1
	move.w	d1,d0
	lsl.w	#8,d1
	move.b	d0,d1
	and.w	d3,d1
	eor.w	d2,d1
	move.w	d1,(a5)
	add.l	4(a6),a5
	dbra	d5,qc4_O
	bra	qc4_nx
qc4_T:
	moveq	#0,d1
	move.b	(a1),d1
	adda.l	d6,a1
	move.w	d1,d0
	lsl.w	#8,d1
	move.b	d0,d1
	move.w	(a5),d0
	eor.w	d4,d0
	and.w	d1,d0
	eor.w	d0,(a5)
	add.l	4(a6),a5
	dbra	d5,qc4_T
qc4_nx:
	addq.l	#1,a2
	addq.l	#2,a4
	addq.l	#1,d7
	bra	qc4_ch
qc4_done:
	move.l	d7,d0
	movem.l	(a7)+,d2-d7/a2-a6
	rts

qtm_mask:
	dc.w	$0000,$0303,$0C0C,$0F0F,$3030,$3333,$3C3C,$3F3F
	dc.w	$C0C0,$C3C3,$CCCC,$CFCF,$F0F0,$F3F3,$FCFC,$FFFF
