! ============================================================================
!  OBJETOS: prepare, draw, draw_wire
! ============================================================================
	.globl	_ql3d_prepare
	.globl	_ql3d_draw
	.globl	_ql3d_draw_wire

!  prep_body: cuerpo de ql3d_prepare. Lo llaman con bsr las funciones que ya han guardado d2-d7/a2-a6 (44 bytes):
!    argumentos en la pila: model 52(a7), rot 56, px 60 (w), py 62 (w), pz 64 (w).
!    Devuelve d0 = -1 (descartado), 0 (objeto de menos de 1 pixel: ya pintado) o 1 (ql3d_o listo). Destruye todo menos a7.
!    Las divisiones saturan como divs.w/divu.w al desbordar (la referencia C hace lo mismo): solo se comparan con tamanos de ventana.
	.align	2
prep_body:
	movea.l	52(a7),a0		! modelo
	moveq	#0,d6
	move.b	2(a0),d6
	lsl.w	#8,d6
	move.b	3(a0),d6		! d6 = radio
	move.w	64(a7),d7
	ext.l	d7			! d7 = pz
	lea	_ql3d_s,a1
	move.l	d7,d0
	sub.l	d6,d0
	move.w	S_ZNEAR(a1),d1
	ext.l	d1
	cmp.l	d1,d0
	blt	pp_rej			! pz - radio < znear
	move.l	d7,d0
	add.l	d6,d0
	cmp.l	#32000,d0
	bgt	pp_rej			! pz + radio > ZMAX
	moveq	#0,d0
	move.b	1(a0),d0		! sh
	moveq	#14,d1
	sub.w	d0,d1
	sub.w	S_FS(a1),d1
	bmi	pp_rej			! shx < 0
!   fmax, sx, sy, rp
	move.w	S_FX(a1),d3
	cmp.w	S_FY(a1),d3
	bge.b	pp_f
	move.w	S_FY(a1),d3		! d3 = fmax
pp_f:	move.w	60(a7),d0
	muls.w	S_FX(a1),d0
	divs.w	d7,d0
	bvc.b	pp_x1
	tst.l	d0
	bmi.b	pp_xn
	move.l	#32767,d0
	bra.b	pp_x2
pp_xn:	move.l	#-32768,d0
	bra.b	pp_x2
pp_x1:	ext.l	d0
pp_x2:	movea.l	d0,a2			! a2 = sx
	move.w	62(a7),d0
	muls.w	S_FY(a1),d0
	divs.w	d7,d0
	bvc.b	pp_y1
	tst.l	d0
	bmi.b	pp_yn
	move.l	#32767,d0
	bra.b	pp_y2
pp_yn:	move.l	#-32768,d0
	bra.b	pp_y2
pp_y1:	ext.l	d0
pp_y2:	movea.l	d0,a3			! a3 = sy
	moveq	#0,d0
	move.w	d3,d0
	mulu.w	d6,d0			! radio * fmax
	movea.l	d0,a4
	divu.w	d7,d0
	bvc.b	pp_r1
	move.l	#65535,d0
	bra.b	pp_r2
pp_r1:	and.l	#$ffff,d0
pp_r2:	addq.l	#1,d0
	move.l	d0,d2			! d2 = rp
!   fuera del campo visual?
	move.w	S_CX(a1),d0
	ext.l	d0
	add.l	a2,d0
	move.l	d0,d1
	add.l	d2,d1
	bmi	pp_rej			! cx + sx + rp < 0
	sub.l	d2,d0
	move.w	S_W(a1),d1
	ext.l	d1
	cmp.l	d1,d0
	bge	pp_rej			! cx + sx - rp >= w
	move.w	S_CY(a1),d0
	ext.l	d0
	sub.l	a3,d0
	move.l	d0,d1
	add.l	d2,d1
	bmi	pp_rej			! cy - sy + rp < 0
	sub.l	d2,d0
	move.w	S_H(a1),d1
	ext.l	d1
	cmp.l	d1,d0
	bge	pp_rej			! cy - sy - rp >= h
!   menos de 1 pixel: un punto
	move.l	a4,d0
	cmp.l	d7,d0
	bge.b	pp_fill
	move.w	S_CX(a1),d0
	add.w	a2,d0			! x = cx + sx
	move.w	S_CY(a1),d1
	sub.w	a3,d1			! y = cy - sy
	movea.l	a1,a0
	cmp.w	S_W(a0),d0
	bcc.b	pp_pz
	cmp.w	S_H(a0),d1
	bcc.b	pp_pz
	moveq	#0,d2
	movea.l	52(a7),a1
	move.b	4(a1),d2
	and.w	#7,d2
	add.w	d2,d2
	lea	solid_tab(pc),a1
	move.w	0(a1,d2.w),d2
	bsr	plot_core
pp_pz:	moveq	#0,d0
	rts
!   rellena ql3d_o
pp_fill:
	movea.l	56(a7),a0		! rot
	lea	_ql3d_o,a5
	move.w	S_FX(a1),d4
	move.w	S_FY(a1),d5
	move.w	S_FS(a1),d3
	moveq	#2,d6
pf_l:	move.w	(a0),d0
	muls.w	d4,d0
	asr.l	d3,d0
	cmp.l	#32767,d0
	ble.b	pf_1
	move.l	#32767,d0
pf_1:	cmp.l	#-32768,d0
	bge.b	pf_2
	move.l	#-32768,d0
pf_2:	move.w	d0,(a5)
	move.w	6(a0),d0
	muls.w	d5,d0
	asr.l	d3,d0
	neg.l	d0
	cmp.l	#32767,d0
	ble.b	pf_3
	move.l	#32767,d0
pf_3:	cmp.l	#-32768,d0
	bge.b	pf_4
	move.l	#-32768,d0
pf_4:	move.w	d0,6(a5)
	move.w	12(a0),12(a5)
	addq.l	#2,a0
	addq.l	#2,a5
	dbra	d6,pf_l
	lea	_ql3d_o,a5
	movea.l	52(a7),a0
	moveq	#0,d2
	move.b	1(a0),d2		! sh
	move.w	60(a7),d0
	muls.w	S_FX(a1),d0
	move.l	d0,O_TX(a5)
	move.w	62(a7),d0
	muls.w	S_FY(a1),d0
	neg.l	d0
	move.l	d0,O_TY(a5)
	move.w	64(a7),O_TZ(a5)
	moveq	#14,d0
	sub.w	d2,d0
	move.w	d0,O_SHZ(a5)
	sub.w	S_FS(a1),d0
	move.w	d0,O_SHX(a5)
	moveq	#1,d0
	rts
pp_rej:	moveq	#-1,d0
	rts

!  i32 ql3d_prepare(const u8 *model, const i16 *rot, i16 px, i16 py, i16 pz)
	.align	2
_ql3d_prepare:
	movem.l	d2-d7/a2-a6,-(a7)
	bsr	prep_body
	movem.l	(a7)+,d2-d7/a2-a6
	rts

!  i32 ql3d_draw(const u8 *model, const i16 *rot, i16 px, i16 py, i16 pz)
	.align	2
_ql3d_draw:
	movem.l	d2-d7/a2-a6,-(a7)
	bsr	prep_body
	tst.l	d0
	ble.b	dw_x
	move.l	48(a7),-(a7)
	bsr	_ql3d_xform
	bsr	_ql3d_faces
	addq.l	#4,a7
dw_x:	movem.l	(a7)+,d2-d7/a2-a6
	rts

!  i32 ql3d_draw_wire(const u8 *model, const i16 *rot, i16 px, i16 py, i16 pz, i16 colour)
	.align	2
_ql3d_draw_wire:
	movem.l	d2-d7/a2-a6,-(a7)
	bsr	prep_body
	tst.l	d0
	ble.b	dww_x
	move.l	48(a7),-(a7)
	bsr	_ql3d_xform
	addq.l	#4,a7
	move.w	62(a7),-(a7)		! colour
	move.l	50(a7),-(a7)		! model (48 + 2)
	bsr	_ql3d_wire
	addq.l	#6,a7
	moveq	#1,d0
dww_x:	movem.l	(a7)+,d2-d7/a2-a6
	rts

