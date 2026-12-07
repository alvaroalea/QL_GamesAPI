! ============================================================================
!  PENDIENTES DE ARISTAS
! ============================================================================
!  slope_calc: pendiente 16.16 de una arista.  entrada: d2.w = dx (con signo), d3.w = dy (1..32767)
!    dy==1: dx<<16 ; dy==2: dx<<15 ; dy<256: dx*recip[dy] ; dy>=256: (q<<16)+f, q = dx/dy, f = (r<<16)/dy con r=resto (signo de dx)
!    salida: d2.l = pendiente. Destruye d1, d3, a1.
	.align	2
slope_calc:
	cmp.w	#256,d3
	bge.b	sc_big
	cmp.w	#2,d3
	ble.b	sc_sm
	add.w	d3,d3
	lea	_ql3d_recip,a1
	muls.w	0(a1,d3.w),d2		! dx * recip[dy]
	rts
sc_sm:	swap	d2
	clr.w	d2			! dx<<16
	cmp.w	#2,d3
	bne.b	sc_r
	asr.l	#1,d2			! dy==2: dx<<15
sc_r:	rts
sc_big:	ext.l	d2
	divs.w	d3,d2			! d2.w = q, d2.high = r
	move.l	d2,d1
	swap	d1			! d1.w = r
	ext.l	d2			! d2 = q
	swap	d2
	clr.w	d2			! d2 = q<<16
	tst.w	d1
	bpl.b	sc_fp
	neg.w	d1
	swap	d1
	clr.w	d1
	divu.w	d3,d1
	and.l	#$ffff,d1
	neg.l	d1
	add.l	d1,d2
	rts
sc_fp:	swap	d1
	clr.w	d1
	divu.w	d3,d1
	and.l	#$ffff,d1
	add.l	d1,d2
	rts

!  slope_k: d2.l = d2.l * d3.w (d3 >= 0), modulo 2^32. Destruye d1, d2.
	.align	2
slope_k:
	move.w	d2,d1
	mulu.w	d3,d1			! parte baja (sin signo) * k
	swap	d2
	muls.w	d3,d2			! parte alta (con signo) * k
	swap	d2
	clr.w	d2
	add.l	d1,d2
	rts

