! ============================================================================
!  MATRICES (2.14)
! ============================================================================
	.globl	_ql3d_mat_identity
	.globl	_ql3d_mat_rotx
	.globl	_ql3d_mat_roty
	.globl	_ql3d_mat_rotz
	.globl	_ql3d_mat_mul
	.globl	_ql3d_mat_euler
	.globl	_ql3d_mat_transpose
	.globl	_ql3d_mat_vec

!  void ql3d_mat_identity(i16 *m)
	.align	2
_ql3d_mat_identity:
	movea.l	4(a7),a0
	move.l	#$40000000,(a0)+
	clr.l	(a0)+
	move.l	#$40000000,(a0)+
	clr.l	(a0)+
	move.w	#$4000,(a0)
	rts

!  sincos: d0.w = angulo (0..255) -> d0.w = coseno, d1.w = seno ; destruye a1
	.align	2
sincos:
	and.w	#255,d0
	add.w	d0,d0
	lea	_ql3d_sintab,a1
	move.w	0(a1,d0.w),d1
	lea	128(a1),a1			! (el desplazamiento del modo indexado es de 8 bits: no cabe 128)
	move.w	0(a1,d0.w),d0
	rts

!  void ql3d_mat_rotx(i16 *m, u8 a)
	.align	2
_ql3d_mat_rotx:
	movea.l	4(a7),a0
	move.w	8(a7),d0
	bsr	sincos
	move.w	#16384,(a0)+
	clr.w	(a0)+
	clr.w	(a0)+
	clr.w	(a0)+
	move.w	d0,(a0)+
	neg.w	d1
	move.w	d1,(a0)+
	clr.w	(a0)+
	neg.w	d1
	move.w	d1,(a0)+
	move.w	d0,(a0)
	rts

!  void ql3d_mat_roty(i16 *m, u8 a)
	.align	2
_ql3d_mat_roty:
	movea.l	4(a7),a0
	move.w	8(a7),d0
	bsr	sincos
	move.w	d0,(a0)+
	clr.w	(a0)+
	move.w	d1,(a0)+
	clr.w	(a0)+
	move.w	#16384,(a0)+
	clr.w	(a0)+
	neg.w	d1
	move.w	d1,(a0)+
	clr.w	(a0)+
	move.w	d0,(a0)
	rts

!  void ql3d_mat_rotz(i16 *m, u8 a)
	.align	2
_ql3d_mat_rotz:
	movea.l	4(a7),a0
	move.w	8(a7),d0
	bsr	sincos
	move.w	d0,(a0)+
	neg.w	d1
	move.w	d1,(a0)+
	clr.w	(a0)+
	neg.w	d1
	move.w	d1,(a0)+
	move.w	d0,(a0)+
	clr.w	(a0)+
	clr.w	(a0)+
	clr.w	(a0)+
	move.w	#16384,(a0)
	rts

!  rc14: d0.l = suma de productos -> d0.l = (d0+8192)>>14 saturado a [-16384, 16384]. Destruye d1.
!  (el desplazamiento inmediato de asr solo llega a 8: el 14 va en un registro)
	.align	2
rc14:
	add.l	#8192,d0
	moveq	#14,d1
	asr.l	d1,d0
	cmp.l	#16384,d0
	ble.b	rc_a
	move.l	#16384,d0
	rts
rc_a:	cmp.l	#-16384,d0
	bge.b	rc_b
	move.l	#-16384,d0
rc_b:	rts

!  void ql3d_mat_mul(i16 *r, const i16 *a, const i16 *b)   (r puede coincidir con a o b)
!  t[i][j] = rc14(a[i][0]*b[0][j] + a[i][1]*b[1][j] + a[i][2]*b[2][j]); se calcula en la pila y se copia a r
	.align	2
_ql3d_mat_mul:
	movem.l	d2-d7/a2-a4,-(a7)
	movea.l	40(a7),a4		! r
	movea.l	44(a7),a0		! a
	movea.l	48(a7),a1		! b
	lea	-18(a7),a7
	movea.l	a7,a2			! t
	moveq	#2,d7
mm_i:	move.w	(a0)+,d5
	move.w	(a0)+,d2
	move.w	(a0)+,d3
	moveq	#2,d6
	movea.l	a1,a3
mm_j:	move.w	(a3),d0
	muls.w	d5,d0
	move.w	6(a3),d4
	muls.w	d2,d4
	add.l	d4,d0
	move.w	12(a3),d4
	muls.w	d3,d4
	add.l	d4,d0
	bsr	rc14
	move.w	d0,(a2)+
	addq.l	#2,a3
	dbra	d6,mm_j
	dbra	d7,mm_i
	move.l	(a7)+,(a4)+
	move.l	(a7)+,(a4)+
	move.l	(a7)+,(a4)+
	move.l	(a7)+,(a4)+
	move.w	(a7)+,(a4)+
	movem.l	(a7)+,d2-d7/a2-a4
	rts

!  void ql3d_mat_euler(i16 *m, u8 pitch, u8 yaw, u8 roll): m = Rz(roll) * Rx(pitch) * Ry(yaw)
!  Mismo resultado, bit a bit, que encadenar rotz, rotx, roty con mat_mul, pero con solo 14 multiplicaciones:
!  los terminos con un cero o con 16384 de las matrices de giro se simplifican exactamente.
!    t = Rz*Rx:  t00=c1 t01=R(-s1*c2) t02=R(s1*s2) | t10=s1 t11=R(c1*c2) t12=R(-c1*s2) | t20=0 t21=s2 t22=c2
!    m = t*Ry :  m_i0 = R(t_i0*c3 - t_i2*s3)   m_i1 = t_i1   m_i2 = R(t_i0*s3 + t_i2*c3)
!  d2=c1 d3=s1 (roll)  d4=c2 d5=s2 (pitch)  d6=c3 d7=s3 (yaw)
	.align	2
_ql3d_mat_euler:
	movem.l	d2-d7/a2,-(a7)
	movea.l	32(a7),a2		! m
	move.w	40(a7),d0		! roll
	bsr	sincos
	move.w	d0,d2
	move.w	d1,d3
	move.w	36(a7),d0		! pitch
	bsr	sincos
	move.w	d0,d4
	move.w	d1,d5
	move.w	38(a7),d0		! yaw
	bsr	sincos
	move.w	d0,d6
	move.w	d1,d7
	lea	-8(a7),a7		! t01 t02 t11 t12
	move.w	d3,d0
	muls.w	d4,d0
	neg.l	d0
	bsr	rc14
	move.w	d0,(a7)
	move.w	d3,d0
	muls.w	d5,d0
	bsr	rc14
	move.w	d0,2(a7)
	move.w	d2,d0
	muls.w	d4,d0
	bsr	rc14
	move.w	d0,4(a7)
	move.w	d2,d0
	muls.w	d5,d0
	neg.l	d0
	bsr	rc14
	move.w	d0,6(a7)
!   fila 0
	move.w	d2,d0
	muls.w	d6,d0
	move.w	2(a7),d1
	muls.w	d7,d1
	sub.l	d1,d0
	bsr	rc14
	move.w	d0,(a2)
	move.w	(a7),2(a2)
	move.w	d2,d0
	muls.w	d7,d0
	move.w	2(a7),d1
	muls.w	d6,d1
	add.l	d1,d0
	bsr	rc14
	move.w	d0,4(a2)
!   fila 1
	move.w	d3,d0
	muls.w	d6,d0
	move.w	6(a7),d1
	muls.w	d7,d1
	sub.l	d1,d0
	bsr	rc14
	move.w	d0,6(a2)
	move.w	4(a7),8(a2)
	move.w	d3,d0
	muls.w	d7,d0
	move.w	6(a7),d1
	muls.w	d6,d1
	add.l	d1,d0
	bsr	rc14
	move.w	d0,10(a2)
!   fila 2
	move.w	d4,d0
	muls.w	d7,d0
	neg.l	d0
	bsr	rc14
	move.w	d0,12(a2)
	move.w	d5,14(a2)
	move.w	d4,d0
	muls.w	d6,d0
	bsr	rc14
	move.w	d0,16(a2)
	lea	8(a7),a7
	movem.l	(a7)+,d2-d7/a2
	rts

!  void ql3d_mat_transpose(i16 *r, const i16 *a)
	.align	2
_ql3d_mat_transpose:
	movem.l	d2-d7,-(a7)
	movea.l	28(a7),a0
	movea.l	32(a7),a1
	movem.w	(a1),d0-d7
	move.w	16(a1),16(a0)
	move.w	d0,(a0)
	move.w	d3,2(a0)
	move.w	d6,4(a0)
	move.w	d1,6(a0)
	move.w	d4,8(a0)
	move.w	d7,10(a0)
	move.w	d2,12(a0)
	move.w	d5,14(a0)
	movem.l	(a7)+,d2-d7
	rts

!  void ql3d_mat_vec(const i16 *m, const i16 *v3, i16 *out3): out[i] = (m[i][0]*v0 + m[i][1]*v1 + m[i][2]*v2 + 8192) >> 14
!  (out no debe coincidir con v3: v3 se lee entero antes de escribir)
	.align	2
_ql3d_mat_vec:
	movem.l	d2-d6,-(a7)
	movea.l	24(a7),a0		! m
	movea.l	28(a7),a1		! v
	move.w	(a1)+,d1
	move.w	(a1)+,d2
	move.w	(a1),d3
	movea.l	32(a7),a1		! out
	moveq	#2,d5
	moveq	#14,d6
mv_i:	move.w	(a0)+,d0
	muls.w	d1,d0
	move.w	(a0)+,d4
	muls.w	d2,d4
	add.l	d4,d0
	move.w	(a0)+,d4
	muls.w	d3,d4
	add.l	d4,d0
	add.l	#8192,d0
	asr.l	d6,d0
	move.w	d0,(a1)+
	dbra	d5,mv_i
	movem.l	(a7)+,d2-d6
	rts

