; ql_sys.asm - soporte de sistema QDOS para los ejemplos de ql3d (sintaxis as68 / XTC68).
;   long ql_ipc(char *blk)     MT.IPCOM (trap #1, D0=$11): devuelve D1.B de la respuesta o un error (<0)
;   long ql_trap1(d0,d1,d2,d3) trap #1 generico, devuelve D0
;   long ql_trap3(d0,d1,d2,d3,a0,a1) trap #3 generico (E/S de canal), devuelve D0
;   void ql_tick_on(void) / ql_tick_off(void) / long ql_ticks(void)
;       reloj de 50 Hz: una tarea enlazada a la interrupcion de cuadro (MT.LPOLL / MT.RPOLL) suma 1 por cuadro.
; Convencion de c68: argumentos en la pila (tras los 11 registros guardados: 48(sp) el primero), resultado en D0.
	.globl	_ql_ipc
	.globl	_ql_trap1
	.globl	_ql_trap3
	.globl	_ql_tick_on
	.globl	_ql_tick_off
	.globl	_ql_ticks
	.text
_ql_ipc:
	movem.l	d2-d7/a2-a6,-(sp)
	move.l	48(sp),a3
	moveq	#$11,d0
	trap	#1
	tst.l	d0
	bne	ipcfin
	moveq	#0,d0
	move.b	d1,d0
ipcfin:
	movem.l	(sp)+,d2-d7/a2-a6
	rts

_ql_trap1:
	movem.l	d2-d7/a2-a6,-(sp)
	move.l	48(sp),d0
	move.l	52(sp),d1
	move.l	56(sp),d2
	move.l	60(sp),d3
	trap	#1
	movem.l	(sp)+,d2-d7/a2-a6
	rts

_ql_trap3:
	movem.l	d2-d7/a2-a6,-(sp)
	move.l	48(sp),d0
	move.l	52(sp),d1
	move.l	56(sp),d2
	move.l	60(sp),d3
	move.l	64(sp),a0
	move.l	68(sp),a1
	trap	#3
	movem.l	(sp)+,d2-d7/a2-a6
	rts

_ql_tick_on:
	movem.l	d2-d7/a2-a6,-(sp)
	lea	tk_link,a0
	lea	tk_poll,a1
	move.l	a1,4(a0)
	moveq	#$1C,d0
	trap	#1
	movem.l	(sp)+,d2-d7/a2-a6
	rts

_ql_tick_off:
	movem.l	d2-d7/a2-a6,-(sp)
	lea	tk_link,a0
	moveq	#$1D,d0
	trap	#1
	movem.l	(sp)+,d2-d7/a2-a6
	rts

_ql_ticks:
	move.l	tk_count,d0
	rts

tk_poll:
	move.l	a0,-(sp)
	lea	tk_count,a0
	addq.l	#1,(a0)
	move.l	(sp)+,a0
	rts

	.data
tk_link:
	.long	0
	.long	0
tk_count:
	.long	0
