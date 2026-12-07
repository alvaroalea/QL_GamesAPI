! ============================================================================
!  INICIALIZACION Y FOTOGRAMA
! ============================================================================
	.globl	_ql3d_init
	.globl	_ql3d_begin
	.globl	_ql3d_end
	.globl	_ql3d_blit_to

!  void ql3d_init(u8 *screen0, u8 *screen1, i16 x0, i16 y0, i16 w, i16 h)
	.align	2
_ql3d_init:
	lea	_ql3d_s,a0
	move.l	4(a7),S_SCR(a0)
	move.l	8(a7),d1
	moveq	#2,d0
	tst.l	d1
	bne.b	in_2
	move.l	4(a7),d1
	moveq	#1,d0
in_2:	move.l	d1,S_SCR+4(a0)
	move.w	d0,S_NBUF(a0)
	move.w	12(a7),S_X0(a0)
	move.w	14(a7),S_Y0(a0)
	move.w	16(a7),d0
	move.w	d0,S_W(a0)
	move.w	18(a7),d1
	move.w	d1,S_H(a0)
	asr.w	#1,d0
	move.w	d0,S_CX(a0)
	asr.w	#1,d1
	move.w	d1,S_CY(a0)
	clr.w	S_ALT(a0)
	move.w	18(a7),d1
	move.w	16(a7),d0
	asr.w	#2,d0
	lea	S_DIRTY(a0),a1
	subq.w	#1,d1
	subq.w	#1,d0
	clr.w	(a1)+
	move.w	d1,(a1)+
	clr.w	(a1)+
	move.w	d0,(a1)+
	clr.w	(a1)+
	move.w	d1,(a1)+
	clr.w	(a1)+
	move.w	d0,(a1)+
	addq.w	#1,d1
	addq.w	#1,d0
	move.w	d1,(a1)+
	move.w	#-1,(a1)+
	move.w	d0,(a1)+
	move.w	#-1,(a1)+
	moveq	#0,d0
	cmp.w	#2,S_NBUF(a0)
	bne.b	in_c
	moveq	#1,d0
in_c:	move.w	d0,S_CUR(a0)
	clr.w	S_STARTED(a0)
	move.w	#64,S_ZNEAR(a0)
	bsr	_ql3d_pat_default
	move.w	_ql3d_s+S_W,d0
	asr.w	#1,d0
	move.w	#192,-(a7)
	move.w	d0,-(a7)
	bsr	_ql3d_set_projection
	addq.l	#4,a7
	rts

!  void ql3d_begin(u16 bg): elige el buffer, borra el rectangulo sucio, reinicia el del frame
	.align	2
_ql3d_begin:
	movem.l	d2-d7/a2-a6,-(a7)
	lea	_ql3d_s,a0
	move.w	48(a7),d4
	move.w	d4,d0
	swap	d4
	move.w	d0,d4
	move.l	d4,S_BGPAT(a0)
	moveq	#0,d1
	cmp.w	#2,S_NBUF(a0)
	bne.b	bg_1
	moveq	#1,d1
	sub.w	S_CUR(a0),d1
bg_1:	move.w	d1,S_CUR(a0)
	move.w	d1,d2
	lsl.w	#2,d2
	movea.l	S_SCR(a0,d2.w),a1
	move.w	S_Y0(a0),d2
	lsl.w	#7,d2
	adda.w	d2,a1
	move.w	S_X0(a0),d2
	lsr.w	#1,d2
	adda.w	d2,a1
	move.l	a1,(a0)
	lsl.w	#3,d1
	lea	S_DIRTY(a0,d1.w),a1
	move.w	(a1)+,d0
	move.w	(a1)+,d1
	cmp.w	d1,d0
	bgt.b	bg_nc
	move.w	(a1)+,d2
	move.w	(a1),d3
	movea.l	(a0),a0
	bsr	clear_core
bg_nc:	lea	_ql3d_s,a0
	move.w	S_H(a0),S_DMIN(a0)
	move.w	#-1,S_DMAX(a0)
	move.w	S_W(a0),d0
	asr.w	#2,d0
	move.w	d0,S_DWL(a0)
	move.w	#-1,S_DWR(a0)
	moveq	#1,d0
	eor.w	d0,S_ALT(a0)
	move.w	#1,S_STARTED(a0)
	movem.l	(a7)+,d2-d7/a2-a6
	rts

!  u8 *ql3d_end(void): guarda el rectangulo de este frame y el del anterior; devuelve la pantalla dibujada
	.align	2
_ql3d_end:
	lea	_ql3d_s,a0
	move.w	S_CUR(a0),d1
	move.w	d1,d0
	lsl.w	#3,d1
	lea	S_DIRTY(a0,d1.w),a1
	move.l	(a1),S_LAST(a0)
	move.l	4(a1),S_LAST+4(a0)
	move.w	S_DMIN(a0),(a1)+
	move.w	S_DMAX(a0),(a1)+
	move.w	S_DWL(a0),(a1)+
	move.w	S_DWR(a0),(a1)+
	lsl.w	#2,d0
	move.l	S_SCR(a0,d0.w),d0
	rts

!  void ql3d_blit_to(u8 *dst): copia a dst la union del rectangulo de este frame y el del anterior
!  d0..d3 = r0 r1 c0 c1 de este frame (vacio si r0>r1); d4,d5,d6 = los del frame anterior
	.align	2
_ql3d_blit_to:
	movem.l	d2-d7/a2-a6,-(a7)
	lea	_ql3d_s,a0
	move.w	S_CUR(a0),d1
	lsl.w	#3,d1
	lea	S_DIRTY(a0,d1.w),a1
	movem.w	(a1),d0-d3
	lea	S_LAST(a0),a1
	move.w	(a1)+,d4
	move.w	(a1)+,d5
	cmp.w	d5,d4
	bgt.b	bt_u
	cmp.w	d1,d0
	ble.b	bt_m
	move.w	d4,d0
	move.w	d5,d1
	move.w	(a1)+,d2
	move.w	(a1)+,d3
	bra.b	bt_u
bt_m:	cmp.w	d0,d4
	bge.b	bt_1
	move.w	d4,d0
bt_1:	cmp.w	d1,d5
	ble.b	bt_2
	move.w	d5,d1
bt_2:	move.w	(a1)+,d6
	cmp.w	d2,d6
	bge.b	bt_3
	move.w	d6,d2
bt_3:	move.w	(a1)+,d6
	cmp.w	d3,d6
	ble.b	bt_u
	move.w	d6,d3
bt_u:	cmp.w	d1,d0
	bgt.b	bt_x
	movea.l	48(a7),a1
	move.w	S_Y0(a0),d4
	lsl.w	#7,d4
	adda.w	d4,a1
	move.w	S_X0(a0),d4
	lsr.w	#1,d4
	adda.w	d4,a1
	movea.l	(a0),a0
	bsr	blit_core
bt_x:	movem.l	(a7)+,d2-d7/a2-a6
	rts

