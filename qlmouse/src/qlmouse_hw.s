! qlmouse_hw.s -- capa de hardware de qlmouse para el QL (as68). Escrita a mano; las rutinas de interrupcion vienen de QL_XCom
! (xc_asm.s: QIMI), QL_Mac (m_thor.c: Thor), QL_SCUMM / qlsound (psg_irq.s: tarea de 50 Hz) y QL_Heroquest (ql_ipc.asm: KEYROW).
! Su version en C (la que usan las pruebas de PC) esta en qlmouse_hwpc.c: si se cambia una, cambiar la otra.
!
!   void qmo_hw_poll_on(void (*fn)(void));  enlaza fn en la lista de tareas sincronizadas (MT.LPOLL = $1C): 50 Hz, modo supervisor, pila propia de
!                                           2 KB y todos los registros guardados. Dentro de fn no se puede llamar al sistema operativo ni a la libc.
!   void qmo_hw_poll_off(void);             la quita (MT.RPOLL = $1D)
!   void qmo_hw_ext_on(long kind);          enlaza la rutina de la interrupcion externa (MT.LXINT = $1A): 1 = QIMI, 2 = Thor
!   void qmo_hw_ext_off(void);              la quita (MT.RXINT = $1B)
!   void qmo_hw_ext_take(long *dx, long *dy)  entrega las cuentas (+ = derecha / abajo) y las resta (sub.l a memoria no se parte con la interrupcion)
!   long qmo_hw_ext_pa(void);               Thor: ultimo puerto A leido por la interrupcion
!   long qmo_hw_keyrow(long row);           KEYROW (IPC, orden 9): bits de la fila 0..7, o -1
!   long qmo_hw_sysvars(void);              MT.INF: direccion de las variables del sistema
!   void qmo_hw_page(long page, long sv);   muestra la pagina 0 ($20000) o 1 ($28000): bit 7 de $18063 y la copia de SV_MCSTA ($34)
! Convenio de c68: argumentos por la pila, d0/d1/a0/a1 libres, d2-d7/a2-a6 se conservan.
SV_MCSTA	equ	$34
	.sect	.text
	.align	2

! ---- tarea de 50 Hz ----
	.extern	_qmo_hw_poll_on
_qmo_hw_poll_on:
	movem.l	d2-d7/a2-a6,-(a7)
	move.l	48(a7),qh_fn
	tst.w	qh_up
	bne.b	qh_on_end		! ya enganchada: solo cambia fn
	clr.l	qh_link
	lea	qh_rut,a0
	move.l	a0,qh_link+4
	lea	qh_link,a0
	moveq	#$1c,d0
	trap	#1
	move.w	#1,qh_up
qh_on_end:
	movem.l	(a7)+,d2-d7/a2-a6
	rts

	.extern	_qmo_hw_poll_off
_qmo_hw_poll_off:
	movem.l	d2-d7/a2-a6,-(a7)
	tst.w	qh_up
	beq.b	qh_off_end
	lea	qh_link,a0
	moveq	#$1d,d0
	trap	#1
	clr.w	qh_up
qh_off_end:
	movem.l	(a7)+,d2-d7/a2-a6
	rts

qh_rut:
	movem.l	d0-d7/a0-a6,-(a7)
	move.l	a7,qh_sp
	lea	qh_stk,a0
	adda.l	#2048,a0
	movea.l	a0,a7
	movea.l	qh_fn,a0
	jsr	(a0)
	movea.l	qh_sp,a7
	movem.l	(a7)+,d0-d7/a0-a6
	rts

! ---- interrupcion externa (QIMI / Thor) ----
	.extern	_qmo_hw_ext_on
_qmo_hw_ext_on:
	movem.l	d2-d7/a2-a6,-(a7)
	move.l	48(a7),d1
	tst.w	qe_up
	bne.b	qe_on_end
	clr.l	qe_dx
	clr.l	qe_dy
	clr.l	qe_link
	lea	qimi_rut,a0
	cmp.l	#2,d1
	bne.b	qe_set
	lea	thor_rut,a0
qe_set:
	move.l	a0,qe_link+4
	lea	qe_link,a0
	moveq	#$1a,d0
	trap	#1
	move.w	#1,qe_up
qe_on_end:
	movem.l	(a7)+,d2-d7/a2-a6
	rts

	.extern	_qmo_hw_ext_off
_qmo_hw_ext_off:
	movem.l	d2-d7/a2-a6,-(a7)
	tst.w	qe_up
	beq.b	qe_off_end
	lea	qe_link,a0
	moveq	#$1b,d0
	trap	#1
	clr.w	qe_up
qe_off_end:
	movem.l	(a7)+,d2-d7/a2-a6
	rts

	.extern	_qmo_hw_ext_take
_qmo_hw_ext_take:
	move.l	4(a7),a0
	move.l	qe_dx,d0
	sub.l	d0,qe_dx
	move.l	d0,(a0)
	move.l	8(a7),a0
	move.l	qe_dy,d0
	sub.l	d0,qe_dy
	move.l	d0,(a0)
	rts

	.extern	_qmo_hw_ext_pa
_qmo_hw_ext_pa:
	moveq	#0,d0
	move.b	qe_pa,d0
	rts

! QIMI: $1BFBC = estado (bit 2 = paso en X, bit 4 = X a la derecha; bit 5 = paso en Y, bit 0 = Y hacia arriba); leer $1BFBE lo da por atendido
qimi_rut:
	movem.l	d0/a0,-(a7)
	move.l	#$1BFBC,a0
	move.b	(a0),d0
	btst	#2,d0
	beq.b	qi_y
	btst	#4,d0
	beq.b	qi_xl
	addq.l	#1,qe_dx
	bra.b	qi_y
qi_xl:
	subq.l	#1,qe_dx
qi_y:
	btst	#5,d0
	beq.b	qi_fin
	btst	#0,d0
	beq.b	qi_yd
	subq.l	#1,qe_dy
	bra.b	qi_fin
qi_yd:
	addq.l	#1,qe_dy
qi_fin:
	move.b	2(a0),d0		! $1BFBE: atendida
	movem.l	(a7)+,d0/a0
	rts

! Thor: PIA 6821 en $FE040 (datos/direccion A) y $FE044 (control A: bit 7 = CA1 = paso en X, bit 6 = CA2 = paso en Y).
! Puerto A: bit 6 = sentido X (1 = izquierda), bit 7 = sentido Y (1 = abajo). Leer el puerto A borra las banderas.
thor_rut:
	movem.l	d0-d1/a0,-(a7)
	move.l	#$FE040,a0
	move.b	4(a0),d0		! control A
	move.b	d0,d1
	and.b	#$C0,d1
	beq.b	th_fin			! no es nuestra
	move.b	(a0),d1			! puerto A (borra las banderas)
	move.b	d1,qe_pa
	btst	#7,d0
	beq.b	th_y
	btst	#6,d1
	bne.b	th_xl
	addq.l	#1,qe_dx
	bra.b	th_y
th_xl:
	subq.l	#1,qe_dx
th_y:
	btst	#6,d0
	beq.b	th_fin
	btst	#7,d1
	bne.b	th_yd
	subq.l	#1,qe_dy
	bra.b	th_fin
th_yd:
	addq.l	#1,qe_dy
th_fin:
	movem.l	(a7)+,d0-d1/a0
	rts

! ---- KEYROW: MT.IPCOM (trap #1, D0 = $11, A3 = bloque de 8 bytes: 9,1,0,0,0,0,fila,2; respuesta en D1.B) ----
	.extern	_qmo_hw_keyrow
_qmo_hw_keyrow:
	movem.l	d2-d7/a2-a6,-(a7)
	move.l	48(a7),d1
	lea	qk_blk,a3
	move.b	d1,6(a3)
	moveq	#$11,d0
	trap	#1
	tst.l	d0
	bmi.b	qk_err
	moveq	#0,d0
	move.b	d1,d0
	bra.b	qk_end
qk_err:
	moveq	#-1,d0
qk_end:
	movem.l	(a7)+,d2-d7/a2-a6
	rts

! ---- Minerva: variables del sistema y pagina visible ----
	.extern	_qmo_hw_sysvars
_qmo_hw_sysvars:
	movem.l	d2-d7/a2-a6,-(a7)
	moveq	#0,d0
	trap	#1			! MT.INF: A0 = variables del sistema
	move.l	a0,d0
	movem.l	(a7)+,d2-d7/a2-a6
	rts

	.extern	_qmo_hw_page
_qmo_hw_page:
	movem.l	d2/a2,-(a7)
	move.l	12(a7),d1
	movea.l	16(a7),a2
	trap	#0			! modo supervisor
	move.b	SV_MCSTA(a2),d0
	and.b	#$7f,d0
	tst.l	d1
	beq.b	hp_0
	or.b	#$80,d0
hp_0:
	move.b	d0,SV_MCSTA(a2)
	move.b	d0,$18063
	and.w	#$d8ff,sr		! de vuelta a modo usuario
	movem.l	(a7)+,d2/a2
	rts

	.sect	.data
	.align	2
qh_link:
	.data4	0
	.data4	0
qh_fn:
	.data4	0
qh_sp:
	.data4	0
qh_up:
	.data2	0
	.align	2
qe_link:
	.data4	0
	.data4	0
qe_dx:
	.data4	0
qe_dy:
	.data4	0
qe_up:
	.data2	0
qe_pa:
	.data2	0
	.align	2
qk_blk:
	.data1	9,1,0,0,0,0,0,2

	.sect	.bss
	.align	2
qh_stk:
	.space	2048
	.sect	.text
	.align	2
