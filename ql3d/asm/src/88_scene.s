! ============================================================================
!  ESCENA (orden del pintor)
! ============================================================================
	.globl	_ql3d_scene_reset
	.globl	_ql3d_scene_add
	.globl	_ql3d_scene_draw

!  void ql3d_scene_reset(void)
	.align	2
_ql3d_scene_reset:
	clr.w	_ql3d_nscene
	rts

!  i16 ql3d_scene_add(const u8 *model, const i16 *rot, i16 px, i16 py, i16 pz)  -> indice o -1 si llena
!    insercion ordenada en ql3d_order: z descendente (lejos primero)
	.align	2
_ql3d_scene_add:
	movem.l	d2-d3,-(a7)
	move.w	_ql3d_nscene,d0
	cmp.w	#32,d0
	blt.b	sa_ok
	moveq	#-1,d0
	movem.l	(a7)+,d2-d3
	rts
sa_ok:	lea	_ql3d_scene,a0
	move.w	d0,d1
	lsl.w	#4,d1
	adda.w	d1,a0			! a0 = &scene[n]
	move.l	12(a7),(a0)+		! model
	move.l	16(a7),(a0)+		! rot
	move.w	20(a7),(a0)+		! x
	move.w	22(a7),(a0)+		! y
	move.w	24(a7),d2		! z
	move.w	d2,(a0)
	lea	_ql3d_order,a1
	move.w	d0,d1			! i = n
sa_l:	tst.w	d1
	beq.b	sa_e
	moveq	#0,d3
	move.b	-1(a1,d1.w),d3		! order[i-1]
	lsl.w	#4,d3
	lea	_ql3d_scene,a0
	cmp.w	SO_Z(a0,d3.w),d2	! pz - scene[order[i-1]].z
	ble.b	sa_e			! si no es mayor, ya esta en su sitio
	move.b	-1(a1,d1.w),0(a1,d1.w)
	subq.w	#1,d1
	bra.b	sa_l
sa_e:	move.b	d0,0(a1,d1.w)		! order[i] = n
	addq.w	#1,_ql3d_nscene
	movem.l	(a7)+,d2-d3
	rts

!  i32 ql3d_scene_draw(void): dibuja los objetos de lejos a cerca; devuelve cuantos se dibujaron (draw >= 0)
	.align	2
_ql3d_scene_draw:
	movem.l	d2-d3,-(a7)
	moveq	#0,d3
	moveq	#0,d2
sd_l:	cmp.w	_ql3d_nscene,d2
	bge.b	sd_x
	lea	_ql3d_order,a0
	moveq	#0,d0
	move.b	0(a0,d2.w),d0
	lsl.w	#4,d0
	lea	_ql3d_scene,a0
	adda.w	d0,a0
	move.w	SO_Z(a0),-(a7)
	move.w	SO_Y(a0),-(a7)
	move.w	SO_X(a0),-(a7)
	move.l	SO_ROT(a0),-(a7)
	move.l	SO_MODEL(a0),-(a7)
	bsr	_ql3d_draw
	lea	14(a7),a7
	tst.l	d0
	blt.b	sd_n
	addq.l	#1,d3
sd_n:	addq.w	#1,d2
	bra.b	sd_l
sd_x:	move.l	d3,d0
	movem.l	(a7)+,d2-d3
	rts

