! ============================================================================
!  PEQUENAS: pixels, pat_set, pat_default, set_projection, set_znear
! ============================================================================
	.globl	_ql3d_pixels
	.globl	_ql3d_pat_set
	.globl	_ql3d_pat_default
	.globl	_ql3d_set_projection
	.globl	_ql3d_set_znear

!  u16 ql3d_pixels(i16 c0, i16 c1, i16 c2, i16 c3): palabra de modo 8 con 4 pixeles
!  (el pixel k es la palabra del pixel 0 desplazada 2k bits: G en el bit 15, R en el 7, B en el 6)
	.align	2
_ql3d_pixels:
	lea	px_tab(pc),a0
	move.w	4(a7),d0
	and.w	#7,d0
	add.w	d0,d0
	move.w	0(a0,d0.w),d0
	move.w	6(a7),d1
	and.w	#7,d1
	add.w	d1,d1
	move.w	0(a0,d1.w),d1
	lsr.w	#2,d1
	or.w	d1,d0
	move.w	8(a7),d1
	and.w	#7,d1
	add.w	d1,d1
	move.w	0(a0,d1.w),d1
	lsr.w	#4,d1
	or.w	d1,d0
	move.w	10(a7),d1
	and.w	#7,d1
	add.w	d1,d1
	move.w	0(a0,d1.w),d1
	lsr.w	#6,d1
	or.w	d1,d0
	rts
!  pixel 0 de cada color 0..7 (G=4 -> bit 15, R=2 -> bit 7, B=1 -> bit 6)
px_tab:	dc.w	$0000,$0040,$0080,$00c0,$8000,$8040,$8080,$80c0
!  palabra de 4 pixeles del mismo color 0..7 (solido)
solid_tab:
	dc.w	$0000,$0055,$00aa,$00ff,$aa00,$aa55,$aaaa,$aaff
!  mascara de un pixel suelto segun x&3
pmask_tab:
	dc.w	$c0c0,$3030,$0c0c,$0303

!  void ql3d_pat_set(i16 idx, u16 even, u16 odd)
	.align	2
_ql3d_pat_set:
	move.w	4(a7),d0
	lsl.w	#3,d0
	lea	_ql3d_pat,a0
	adda.w	d0,a0
	move.w	6(a7),d0
	move.w	d0,(a0)+
	move.w	d0,(a0)+
	move.w	8(a7),d0
	move.w	d0,(a0)+
	move.w	d0,(a0)+
	rts

!  void ql3d_pat_default(void): 0..7 solidos, 8..35 mezclas 50% (tabla precalculada), 36..63 a cero
	.align	2
_ql3d_pat_default:
	lea	pat_def_tab(pc),a0
	lea	_ql3d_pat,a1
	move.w	#127,d0
pd_l:	move.l	(a0)+,(a1)+
	dbra	d0,pd_l
	rts
@@PATDEF@@

!  void ql3d_set_projection(i16 focal, i16 aspect256)
	.align	2
_ql3d_set_projection:
	move.l	d2,-(a7)
	move.w	8(a7),d0
	move.w	10(a7),d1
	lea	_ql3d_s,a0
	move.w	d0,S_FY(a0)
	muls.w	d0,d1
	asr.l	#8,d1
	move.w	d1,S_FX(a0)
	cmp.w	d1,d0
	bge.b	sp_m
	move.w	d1,d0
sp_m:	ext.l	d0
	moveq	#0,d2
	moveq	#2,d1
sp_l:	cmp.l	d0,d1
	bgt.b	sp_e
	addq.w	#1,d2
	add.l	d1,d1
	bra.b	sp_l
sp_e:	move.w	d2,S_FS(a0)
	move.l	(a7)+,d2
	rts

!  void ql3d_set_znear(i16 z)
	.align	2
_ql3d_set_znear:
	move.w	4(a7),d0
	cmp.w	#16,d0
	bge.b	sz_o
	moveq	#16,d0
sz_o:	move.w	d0,_ql3d_s+S_ZNEAR
	rts

