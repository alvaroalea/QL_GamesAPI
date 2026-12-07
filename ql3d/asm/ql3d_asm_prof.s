! ============================================================================
!  ql3d_asm.s - motor 3D ql3d para Sinclair QL (68008), sintaxis as68 / XTC68.
!  GENERADO por tools/gen_asm.py a partir de asm/src/*.s: no editar este fichero.
!
!  Todas las rutinas de la API estan aqui. Su comportamiento es, bit a bit, el de la referencia en C (src/ql3d.c);
!  qltest/ lo comprueba en el sQLux (68008 a 7,5 MHz) con datos aleatorios.
!
!  Convencion de llamada de c68: argumentos por la pila; un short/u8 ocupa 2 bytes (en orden, sin relleno), un long/puntero 4;
!  el resultado va en d0 (los i16/u16 en d0.w). El llamador solo salva d0-d1/a0-a1: el resto se conserva.
!  Las rutinas internas ("core") usan registros y no respetan esa convencion; lo indican en su cabecera.
! ============================================================================

!  ---- ql3d_state (include/ql3d.h) ----
S_BASE		equ	0
S_W		equ	4
S_H		equ	6
S_CX		equ	8
S_CY		equ	10
S_DMIN		equ	12
S_DMAX		equ	14
S_ALT		equ	16
S_DWL		equ	18
S_DWR		equ	20
S_CUR		equ	22
S_NBUF		equ	24
S_X0		equ	26
S_Y0		equ	28
S_FX		equ	30
S_FY		equ	32
S_FS		equ	34
S_ZNEAR		equ	36
S_STARTED	equ	38
S_SCR		equ	40
S_DIRTY		equ	48
S_LAST		equ	64
S_BGPAT		equ	72
!  ---- ql3d_obj ----
O_M		equ	0
O_TX		equ	18
O_TY		equ	22
O_TZ		equ	26
O_SHX		equ	28
O_SHZ		equ	30
!  ---- ql3d_sobj (escena) ----
SO_MODEL	equ	0
SO_ROT		equ	4
SO_X		equ	8
SO_Y		equ	10
SO_Z		equ	12

	.sect	.text
	.globl	clear_core
	.globl	blit_core
	.globl	sincos
	.globl	rc14
	.globl	plot_core
	.globl	span_sf
	.globl	span_sc
	.globl	slope_calc
	.globl	slope_k
	.globl	tri_core
	.globl	poly_core
	.globl	edge_next
	.globl	line_core
	.globl	oc_a
	.globl	oc_b
	.globl	clamp14
	.globl	prep_body
	.extern	_ql3d_s
	.extern	_ql3d_o
	.extern	_ql3d_proj
	.extern	_ql3d_pts
	.extern	_ql3d_pat
	.extern	_ql3d_scene
	.extern	_ql3d_order
	.extern	_ql3d_nscene
	.extern	_ql3d_sintab
	.extern	_ql3d_recip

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
	.align	2
pat_def_tab:
	dc.w	$0000,$0000,$0000,$0000
	dc.w	$0055,$0055,$0055,$0055
	dc.w	$00aa,$00aa,$00aa,$00aa
	dc.w	$00ff,$00ff,$00ff,$00ff
	dc.w	$aa00,$aa00,$aa00,$aa00
	dc.w	$aa55,$aa55,$aa55,$aa55
	dc.w	$aaaa,$aaaa,$aaaa,$aaaa
	dc.w	$aaff,$aaff,$aaff,$aaff
	dc.w	$0011,$0011,$0044,$0044
	dc.w	$0022,$0022,$0088,$0088
	dc.w	$0033,$0033,$00cc,$00cc
	dc.w	$2200,$2200,$8800,$8800
	dc.w	$2211,$2211,$8844,$8844
	dc.w	$2222,$2222,$8888,$8888
	dc.w	$2233,$2233,$88cc,$88cc
	dc.w	$0066,$0066,$0099,$0099
	dc.w	$0077,$0077,$00dd,$00dd
	dc.w	$2244,$2244,$8811,$8811
	dc.w	$2255,$2255,$8855,$8855
	dc.w	$2266,$2266,$8899,$8899
	dc.w	$2277,$2277,$88dd,$88dd
	dc.w	$00bb,$00bb,$00ee,$00ee
	dc.w	$2288,$2288,$8822,$8822
	dc.w	$2299,$2299,$8866,$8866
	dc.w	$22aa,$22aa,$88aa,$88aa
	dc.w	$22bb,$22bb,$88ee,$88ee
	dc.w	$22cc,$22cc,$8833,$8833
	dc.w	$22dd,$22dd,$8877,$8877
	dc.w	$22ee,$22ee,$88bb,$88bb
	dc.w	$22ff,$22ff,$88ff,$88ff
	dc.w	$aa11,$aa11,$aa44,$aa44
	dc.w	$aa22,$aa22,$aa88,$aa88
	dc.w	$aa33,$aa33,$aacc,$aacc
	dc.w	$aa66,$aa66,$aa99,$aa99
	dc.w	$aa77,$aa77,$aadd,$aadd
	dc.w	$aabb,$aabb,$aaee,$aaee
	dc.w	$0000,$0000,$0000,$0000
	dc.w	$0000,$0000,$0000,$0000
	dc.w	$0000,$0000,$0000,$0000
	dc.w	$0000,$0000,$0000,$0000
	dc.w	$0000,$0000,$0000,$0000
	dc.w	$0000,$0000,$0000,$0000
	dc.w	$0000,$0000,$0000,$0000
	dc.w	$0000,$0000,$0000,$0000
	dc.w	$0000,$0000,$0000,$0000
	dc.w	$0000,$0000,$0000,$0000
	dc.w	$0000,$0000,$0000,$0000
	dc.w	$0000,$0000,$0000,$0000
	dc.w	$0000,$0000,$0000,$0000
	dc.w	$0000,$0000,$0000,$0000
	dc.w	$0000,$0000,$0000,$0000
	dc.w	$0000,$0000,$0000,$0000
	dc.w	$0000,$0000,$0000,$0000
	dc.w	$0000,$0000,$0000,$0000
	dc.w	$0000,$0000,$0000,$0000
	dc.w	$0000,$0000,$0000,$0000
	dc.w	$0000,$0000,$0000,$0000
	dc.w	$0000,$0000,$0000,$0000
	dc.w	$0000,$0000,$0000,$0000
	dc.w	$0000,$0000,$0000,$0000
	dc.w	$0000,$0000,$0000,$0000
	dc.w	$0000,$0000,$0000,$0000
	dc.w	$0000,$0000,$0000,$0000
	dc.w	$0000,$0000,$0000,$0000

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


! ============================================================================
!  PUNTO
! ============================================================================
	.globl	_ql3d_plot

!  plot_core: pinta un pixel (sin comprobar limites) y anota la fila y la palabra en el rectangulo sucio.
!    entrada: a0 = _ql3d_s, d0.w = x, d1.w = y, d2.w = palabra de 4 pixeles del color (solid_tab)
!    Destruye d1, d3, a1 (d0 queda alterado). No usa la convencion C.
	.align	2
plot_core:
	move.w	d0,d3
	lsr.w	#2,d3			! palabra de la fila
	cmp.w	S_DWL(a0),d3
	bge.b	pk_1
	move.w	d3,S_DWL(a0)
pk_1:	cmp.w	S_DWR(a0),d3
	ble.b	pk_2
	move.w	d3,S_DWR(a0)
pk_2:	cmp.w	S_DMIN(a0),d1
	bge.b	pk_3
	move.w	d1,S_DMIN(a0)
pk_3:	cmp.w	S_DMAX(a0),d1
	ble.b	pk_4
	move.w	d1,S_DMAX(a0)
pk_4:	movea.l	S_BASE(a0),a1
	lsl.w	#7,d1
	adda.w	d1,a1
	add.w	d3,d3
	adda.w	d3,a1			! a1 = palabra que contiene el pixel
	and.w	#3,d0
	add.w	d0,d0
	move.w	#$c0c0,d3
	lsr.w	d0,d3			! d3 = mascara del pixel (0xC0C0 >> 2*(x&3))
	move.w	(a1),d0
	eor.w	d2,d0
	and.w	d3,d0
	eor.w	d0,(a1)
	rts

!  void ql3d_plot(i16 x, i16 y, i16 colour)
	.align	2
_ql3d_plot:
	movem.l	d2-d3,-(a7)
	lea	_ql3d_s,a0
	move.w	12(a7),d0
	bmi.b	pl_x
	cmp.w	S_W(a0),d0
	bge.b	pl_x
	move.w	14(a7),d1
	bmi.b	pl_x
	cmp.w	S_H(a0),d1
	bge.b	pl_x
	move.w	16(a7),d2
	and.w	#7,d2
	add.w	d2,d2
	lea	solid_tab(pc),a1
	move.w	0(a1,d2.w),d2
	bsr	plot_core
pl_x:	movem.l	(a7)+,d2-d3
	rts


! ============================================================================
!  TRANSFORMACION + PROYECCION
! ============================================================================
	.globl	_ql3d_xform

!  void ql3d_xform(const u8 *model): transforma y proyecta todos los vertices a ql3d_proj[] (x, y, z, sin usar)
!    z = ((m6*vx + m7*vy + m8*vz) >> shz) + tz ;  x = clamp(((m0*vx + m1*vy + m2*vz) >> shx) + tx) / z + cx ; y igual con m3..m5, ty, cy
!  Registros: a0 = vertices, a1 = salida, a2 = ql3d_o, a3 = 16384, a5 = cx, a6 = cy
!             d7 = contador, d6/d5/d4 = vx/vy/vz, d3 = z, d2 = shx, d0/d1 = temporales
!  Las multiplicaciones llevan como fuente la coordenada del vertice (pocos bits distintos): muls.w es mas rapido.
	.align	2
_ql3d_xform:
	movem.l	d2-d7/a2-a6,-(a7)
	movea.l	48(a7),a0
	lea	_ql3d_o,a2
	lea	_ql3d_proj,a1
	lea	_ql3d_s,a3
	movea.w	S_CX(a3),a5
	movea.w	S_CY(a3),a6
	movea.w	#16384,a3
	move.w	O_SHX(a2),d2
	moveq	#0,d7
	move.b	(a0),d7
	subq.w	#1,d7
	bmi	xf_end
	lea	6(a0),a0
!   copia de la matriz en la pila en el orden z, x, y (m6..m8, m0..m2, m3..m5): se recorre con (a4)+ (2 palabras menos por producto)
	lea	-18(a7),a7
	move.w	O_M+12(a2),(a7)
	move.w	O_M+14(a2),2(a7)
	move.w	O_M+16(a2),4(a7)
	move.l	O_M(a2),6(a7)
	move.w	O_M+4(a2),10(a7)
	move.l	O_M+6(a2),12(a7)
	move.w	O_M+10(a2),16(a7)
xf_v:	movea.l	a7,a4
	move.b	(a0)+,d6
	ext.w	d6
	move.b	(a0)+,d5
	ext.w	d5
	move.b	(a0)+,d4
	ext.w	d4
!   z
	move.w	(a4)+,d0
	muls.w	d6,d0
	move.w	(a4)+,d1
	muls.w	d5,d1
	add.l	d1,d0
	move.w	(a4)+,d1
	muls.w	d4,d1
	add.l	d1,d0
	move.w	O_SHZ(a2),d1
	asr.l	d1,d0
	add.w	O_TZ(a2),d0
	move.w	d0,d3
!   x
	move.w	(a4)+,d0
	muls.w	d6,d0
	move.w	(a4)+,d1
	muls.w	d5,d1
	add.l	d1,d0
	move.w	(a4)+,d1
	muls.w	d4,d1
	add.l	d1,d0
	asr.l	d2,d0
	add.l	O_TX(a2),d0
	divs.w	d3,d0
	bvc.b	xf_x1
	tst.l	d0
	bmi.b	xf_xn
	move.w	#16383,d0
	bra.b	xf_x3
xf_xn:	move.w	#-16384,d0
	bra.b	xf_x3
xf_x1:	move.w	d0,d1
	add.w	a3,d1
	bpl.b	xf_x3
	tst.w	d0
	bmi.b	xf_xn
	move.w	#16383,d0
xf_x3:	add.w	a5,d0
	move.w	d0,(a1)+
!   y
	move.w	(a4)+,d0
	muls.w	d6,d0
	move.w	(a4)+,d1
	muls.w	d5,d1
	add.l	d1,d0
	move.w	(a4)+,d1
	muls.w	d4,d1
	add.l	d1,d0
	asr.l	d2,d0
	add.l	O_TY(a2),d0
	divs.w	d3,d0
	bvc.b	xf_y1
	tst.l	d0
	bmi.b	xf_yn
	move.w	#16383,d0
	bra.b	xf_y3
xf_yn:	move.w	#-16384,d0
	bra.b	xf_y3
xf_y1:	move.w	d0,d1
	add.w	a3,d1
	bpl.b	xf_y3
	tst.w	d0
	bmi.b	xf_yn
	move.w	#16383,d0
xf_y3:	add.w	a6,d0
	move.w	d0,(a1)+
	move.w	d3,(a1)+
	addq.l	#2,a1
	dbra	d7,xf_v
	lea	18(a7),a7
xf_end:	movem.l	(a7)+,d2-d7/a2-a6
	rts


!  span_sf: rellena d7+1 filas de un poligono convexo entre dos bordes (version sin recorte horizontal)
!    d0 = x del borde A (16.16)   d1 = x del borde B (16.16)   a5 = pendiente A   a6 = pendiente B
!    a0 = fila actual (puntero)   d4 = patron de esta fila (long, palabra duplicada)   a2 = patron de la otra paridad
!    a3 = pr_masks (256 registros de 8 bytes por x: (mascara izq.<<16)|desplazamiento, (mascara der.<<16)|desplazamiento)   d7.w = filas-1   a4 = 1 si se escribio algun pixel (version con recorte)
!    sale con d0,d1,a0,d4,a2 avanzados. Destruye d2,d3,d5,d6,d7,a1.
!    Por fila: l = parte entera de A.x, r = la de B.x (se ordenan), y se escribe: palabra izquierda con mascara,
!    palabras enteras (par de palabras con move.l por salto calculado) y palabra derecha con mascara.
	.align	2
span_sf:
sf_row:
	move.l	d0,d5
	swap	d5
	move.l	d1,d6
	swap	d6
	cmp.w	d5,d6
	bge.b	sf_o
	exg	d5,d6
sf_o:

	lsl.w	#3,d5
	move.l	0(a3,d5.w),d5		! d5 = (mascara izq. << 16) | desplazamiento (bytes) de la palabra izquierda
	lea	0(a0,d5.w),a1
	lsl.w	#3,d6
	move.l	4(a3,d6.w),d6		! d6 = (mascara der. << 16) | desplazamiento de la palabra derecha
	move.w	d6,d3
	sub.w	d5,d3			! d3 = (wr-wl)*2
	swap	d5			! mascaras en la palabra baja
	swap	d6
	subq.w	#2,d3
	bmi.b	sf_one			! una sola palabra
	move.w	(a1),d2
	eor.w	d4,d2
	and.w	d5,d2
	eor.w	d2,(a1)+
	tst.w	d3
	beq.b	sf_end			! d3 = 0: las dos palabras son contiguas, sin palabras enteras en medio
	lsr.w	#2,d3			! d3 = pares de palabras enteras, C = una palabra suelta
	bcc.b	sf_ev
	move.w	d4,(a1)+
sf_ev:	neg.w	d3
	add.w	d3,d3
	jmp	sf_end(pc,d3.w)
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
sf_end:
	move.w	(a1),d2
	eor.w	d4,d2
	and.w	d6,d2
	eor.w	d2,(a1)
	bra.b	sf_adv
sf_one:
	and.w	d6,d5
	move.w	(a1),d2
	eor.w	d4,d2
	and.w	d5,d2
	eor.w	d2,(a1)
sf_adv:
	add.l	a5,d0
	add.l	a6,d1
	lea	128(a0),a0
	exg	d4,a2
	dbra	d7,sf_row
	rts


!  span_sc: rellena d7+1 filas de un poligono convexo entre dos bordes (version con recorte horizontal)
!    d0 = x del borde A (16.16)   d1 = x del borde B (16.16)   a5 = pendiente A   a6 = pendiente B
!    a0 = fila actual (puntero)   d4 = patron de esta fila (long, palabra duplicada)   a2 = patron de la otra paridad
!    a3 = pr_masks (256 registros de 8 bytes por x: (mascara izq.<<16)|desplazamiento, (mascara der.<<16)|desplazamiento)   d7.w = filas-1   a4 = 1 si se escribio algun pixel (version con recorte)
!    sale con d0,d1,a0,d4,a2 avanzados. Destruye d2,d3,d5,d6,d7,a1.
!    Por fila: l = parte entera de A.x, r = la de B.x (se ordenan), y se escribe: palabra izquierda con mascara,
!    palabras enteras (par de palabras con move.l por salto calculado) y palabra derecha con mascara.
	.align	2
span_sc:
sc_row:
	move.l	d0,d5
	swap	d5
	move.l	d1,d6
	swap	d6
	cmp.w	d5,d6
	bge.b	sc_o
	exg	d5,d6
sc_o:
!   recorte horizontal: l>=W o r<0 -> fila fuera ; l<0 -> 0 ; r>=W -> W-1
	cmp.w	_ql3d_s+S_W,d5
	bge	sc_adv
	tst.w	d6
	bmi	sc_adv
	tst.w	d5
	bpl.b	sc_c1
	moveq	#0,d5
sc_c1:	move.w	_ql3d_s+S_W,d2
	cmp.w	d2,d6
	blt.b	sc_c2
	move.w	d2,d6
	subq.w	#1,d6
sc_c2:	movea.w	#1,a4
	lsl.w	#3,d5
	move.l	0(a3,d5.w),d5		! d5 = (mascara izq. << 16) | desplazamiento (bytes) de la palabra izquierda
	lea	0(a0,d5.w),a1
	lsl.w	#3,d6
	move.l	4(a3,d6.w),d6		! d6 = (mascara der. << 16) | desplazamiento de la palabra derecha
	move.w	d6,d3
	sub.w	d5,d3			! d3 = (wr-wl)*2
	swap	d5			! mascaras en la palabra baja
	swap	d6
	subq.w	#2,d3
	bmi.b	sc_one			! una sola palabra
	move.w	(a1),d2
	eor.w	d4,d2
	and.w	d5,d2
	eor.w	d2,(a1)+
	tst.w	d3
	beq.b	sc_end			! d3 = 0: las dos palabras son contiguas, sin palabras enteras en medio
	lsr.w	#2,d3			! d3 = pares de palabras enteras, C = una palabra suelta
	bcc.b	sc_ev
	move.w	d4,(a1)+
sc_ev:	neg.w	d3
	add.w	d3,d3
	jmp	sc_end(pc,d3.w)
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
	move.l	d4,(a1)+
sc_end:
	move.w	(a1),d2
	eor.w	d4,d2
	and.w	d6,d2
	eor.w	d2,(a1)
	bra.b	sc_adv
sc_one:
	and.w	d6,d5
	move.w	(a1),d2
	eor.w	d4,d2
	and.w	d5,d2
	eor.w	d2,(a1)
sc_adv:
	add.l	a5,d0
	add.l	a6,d1
	lea	128(a0),a0
	exg	d4,a2
	dbra	d7,sc_row
	rts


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


! ============================================================================
!  RELLENO DE TRIANGULOS
! ============================================================================
	.globl	_ql3d_tri

!  tabla por x (0..255), 8 bytes por x: long (mascara izquierda << 16) | desplazamiento en bytes de la palabra (x>>2)*2,
!  long (mascara derecha << 16) | el mismo desplazamiento
	.align	2
pr_masks:
	dc.w	$ffff,$0000,$c0c0,$0000
	dc.w	$3f3f,$0000,$f0f0,$0000
	dc.w	$0f0f,$0000,$fcfc,$0000
	dc.w	$0303,$0000,$ffff,$0000
	dc.w	$ffff,$0002,$c0c0,$0002
	dc.w	$3f3f,$0002,$f0f0,$0002
	dc.w	$0f0f,$0002,$fcfc,$0002
	dc.w	$0303,$0002,$ffff,$0002
	dc.w	$ffff,$0004,$c0c0,$0004
	dc.w	$3f3f,$0004,$f0f0,$0004
	dc.w	$0f0f,$0004,$fcfc,$0004
	dc.w	$0303,$0004,$ffff,$0004
	dc.w	$ffff,$0006,$c0c0,$0006
	dc.w	$3f3f,$0006,$f0f0,$0006
	dc.w	$0f0f,$0006,$fcfc,$0006
	dc.w	$0303,$0006,$ffff,$0006
	dc.w	$ffff,$0008,$c0c0,$0008
	dc.w	$3f3f,$0008,$f0f0,$0008
	dc.w	$0f0f,$0008,$fcfc,$0008
	dc.w	$0303,$0008,$ffff,$0008
	dc.w	$ffff,$000a,$c0c0,$000a
	dc.w	$3f3f,$000a,$f0f0,$000a
	dc.w	$0f0f,$000a,$fcfc,$000a
	dc.w	$0303,$000a,$ffff,$000a
	dc.w	$ffff,$000c,$c0c0,$000c
	dc.w	$3f3f,$000c,$f0f0,$000c
	dc.w	$0f0f,$000c,$fcfc,$000c
	dc.w	$0303,$000c,$ffff,$000c
	dc.w	$ffff,$000e,$c0c0,$000e
	dc.w	$3f3f,$000e,$f0f0,$000e
	dc.w	$0f0f,$000e,$fcfc,$000e
	dc.w	$0303,$000e,$ffff,$000e
	dc.w	$ffff,$0010,$c0c0,$0010
	dc.w	$3f3f,$0010,$f0f0,$0010
	dc.w	$0f0f,$0010,$fcfc,$0010
	dc.w	$0303,$0010,$ffff,$0010
	dc.w	$ffff,$0012,$c0c0,$0012
	dc.w	$3f3f,$0012,$f0f0,$0012
	dc.w	$0f0f,$0012,$fcfc,$0012
	dc.w	$0303,$0012,$ffff,$0012
	dc.w	$ffff,$0014,$c0c0,$0014
	dc.w	$3f3f,$0014,$f0f0,$0014
	dc.w	$0f0f,$0014,$fcfc,$0014
	dc.w	$0303,$0014,$ffff,$0014
	dc.w	$ffff,$0016,$c0c0,$0016
	dc.w	$3f3f,$0016,$f0f0,$0016
	dc.w	$0f0f,$0016,$fcfc,$0016
	dc.w	$0303,$0016,$ffff,$0016
	dc.w	$ffff,$0018,$c0c0,$0018
	dc.w	$3f3f,$0018,$f0f0,$0018
	dc.w	$0f0f,$0018,$fcfc,$0018
	dc.w	$0303,$0018,$ffff,$0018
	dc.w	$ffff,$001a,$c0c0,$001a
	dc.w	$3f3f,$001a,$f0f0,$001a
	dc.w	$0f0f,$001a,$fcfc,$001a
	dc.w	$0303,$001a,$ffff,$001a
	dc.w	$ffff,$001c,$c0c0,$001c
	dc.w	$3f3f,$001c,$f0f0,$001c
	dc.w	$0f0f,$001c,$fcfc,$001c
	dc.w	$0303,$001c,$ffff,$001c
	dc.w	$ffff,$001e,$c0c0,$001e
	dc.w	$3f3f,$001e,$f0f0,$001e
	dc.w	$0f0f,$001e,$fcfc,$001e
	dc.w	$0303,$001e,$ffff,$001e
	dc.w	$ffff,$0020,$c0c0,$0020
	dc.w	$3f3f,$0020,$f0f0,$0020
	dc.w	$0f0f,$0020,$fcfc,$0020
	dc.w	$0303,$0020,$ffff,$0020
	dc.w	$ffff,$0022,$c0c0,$0022
	dc.w	$3f3f,$0022,$f0f0,$0022
	dc.w	$0f0f,$0022,$fcfc,$0022
	dc.w	$0303,$0022,$ffff,$0022
	dc.w	$ffff,$0024,$c0c0,$0024
	dc.w	$3f3f,$0024,$f0f0,$0024
	dc.w	$0f0f,$0024,$fcfc,$0024
	dc.w	$0303,$0024,$ffff,$0024
	dc.w	$ffff,$0026,$c0c0,$0026
	dc.w	$3f3f,$0026,$f0f0,$0026
	dc.w	$0f0f,$0026,$fcfc,$0026
	dc.w	$0303,$0026,$ffff,$0026
	dc.w	$ffff,$0028,$c0c0,$0028
	dc.w	$3f3f,$0028,$f0f0,$0028
	dc.w	$0f0f,$0028,$fcfc,$0028
	dc.w	$0303,$0028,$ffff,$0028
	dc.w	$ffff,$002a,$c0c0,$002a
	dc.w	$3f3f,$002a,$f0f0,$002a
	dc.w	$0f0f,$002a,$fcfc,$002a
	dc.w	$0303,$002a,$ffff,$002a
	dc.w	$ffff,$002c,$c0c0,$002c
	dc.w	$3f3f,$002c,$f0f0,$002c
	dc.w	$0f0f,$002c,$fcfc,$002c
	dc.w	$0303,$002c,$ffff,$002c
	dc.w	$ffff,$002e,$c0c0,$002e
	dc.w	$3f3f,$002e,$f0f0,$002e
	dc.w	$0f0f,$002e,$fcfc,$002e
	dc.w	$0303,$002e,$ffff,$002e
	dc.w	$ffff,$0030,$c0c0,$0030
	dc.w	$3f3f,$0030,$f0f0,$0030
	dc.w	$0f0f,$0030,$fcfc,$0030
	dc.w	$0303,$0030,$ffff,$0030
	dc.w	$ffff,$0032,$c0c0,$0032
	dc.w	$3f3f,$0032,$f0f0,$0032
	dc.w	$0f0f,$0032,$fcfc,$0032
	dc.w	$0303,$0032,$ffff,$0032
	dc.w	$ffff,$0034,$c0c0,$0034
	dc.w	$3f3f,$0034,$f0f0,$0034
	dc.w	$0f0f,$0034,$fcfc,$0034
	dc.w	$0303,$0034,$ffff,$0034
	dc.w	$ffff,$0036,$c0c0,$0036
	dc.w	$3f3f,$0036,$f0f0,$0036
	dc.w	$0f0f,$0036,$fcfc,$0036
	dc.w	$0303,$0036,$ffff,$0036
	dc.w	$ffff,$0038,$c0c0,$0038
	dc.w	$3f3f,$0038,$f0f0,$0038
	dc.w	$0f0f,$0038,$fcfc,$0038
	dc.w	$0303,$0038,$ffff,$0038
	dc.w	$ffff,$003a,$c0c0,$003a
	dc.w	$3f3f,$003a,$f0f0,$003a
	dc.w	$0f0f,$003a,$fcfc,$003a
	dc.w	$0303,$003a,$ffff,$003a
	dc.w	$ffff,$003c,$c0c0,$003c
	dc.w	$3f3f,$003c,$f0f0,$003c
	dc.w	$0f0f,$003c,$fcfc,$003c
	dc.w	$0303,$003c,$ffff,$003c
	dc.w	$ffff,$003e,$c0c0,$003e
	dc.w	$3f3f,$003e,$f0f0,$003e
	dc.w	$0f0f,$003e,$fcfc,$003e
	dc.w	$0303,$003e,$ffff,$003e
	dc.w	$ffff,$0040,$c0c0,$0040
	dc.w	$3f3f,$0040,$f0f0,$0040
	dc.w	$0f0f,$0040,$fcfc,$0040
	dc.w	$0303,$0040,$ffff,$0040
	dc.w	$ffff,$0042,$c0c0,$0042
	dc.w	$3f3f,$0042,$f0f0,$0042
	dc.w	$0f0f,$0042,$fcfc,$0042
	dc.w	$0303,$0042,$ffff,$0042
	dc.w	$ffff,$0044,$c0c0,$0044
	dc.w	$3f3f,$0044,$f0f0,$0044
	dc.w	$0f0f,$0044,$fcfc,$0044
	dc.w	$0303,$0044,$ffff,$0044
	dc.w	$ffff,$0046,$c0c0,$0046
	dc.w	$3f3f,$0046,$f0f0,$0046
	dc.w	$0f0f,$0046,$fcfc,$0046
	dc.w	$0303,$0046,$ffff,$0046
	dc.w	$ffff,$0048,$c0c0,$0048
	dc.w	$3f3f,$0048,$f0f0,$0048
	dc.w	$0f0f,$0048,$fcfc,$0048
	dc.w	$0303,$0048,$ffff,$0048
	dc.w	$ffff,$004a,$c0c0,$004a
	dc.w	$3f3f,$004a,$f0f0,$004a
	dc.w	$0f0f,$004a,$fcfc,$004a
	dc.w	$0303,$004a,$ffff,$004a
	dc.w	$ffff,$004c,$c0c0,$004c
	dc.w	$3f3f,$004c,$f0f0,$004c
	dc.w	$0f0f,$004c,$fcfc,$004c
	dc.w	$0303,$004c,$ffff,$004c
	dc.w	$ffff,$004e,$c0c0,$004e
	dc.w	$3f3f,$004e,$f0f0,$004e
	dc.w	$0f0f,$004e,$fcfc,$004e
	dc.w	$0303,$004e,$ffff,$004e
	dc.w	$ffff,$0050,$c0c0,$0050
	dc.w	$3f3f,$0050,$f0f0,$0050
	dc.w	$0f0f,$0050,$fcfc,$0050
	dc.w	$0303,$0050,$ffff,$0050
	dc.w	$ffff,$0052,$c0c0,$0052
	dc.w	$3f3f,$0052,$f0f0,$0052
	dc.w	$0f0f,$0052,$fcfc,$0052
	dc.w	$0303,$0052,$ffff,$0052
	dc.w	$ffff,$0054,$c0c0,$0054
	dc.w	$3f3f,$0054,$f0f0,$0054
	dc.w	$0f0f,$0054,$fcfc,$0054
	dc.w	$0303,$0054,$ffff,$0054
	dc.w	$ffff,$0056,$c0c0,$0056
	dc.w	$3f3f,$0056,$f0f0,$0056
	dc.w	$0f0f,$0056,$fcfc,$0056
	dc.w	$0303,$0056,$ffff,$0056
	dc.w	$ffff,$0058,$c0c0,$0058
	dc.w	$3f3f,$0058,$f0f0,$0058
	dc.w	$0f0f,$0058,$fcfc,$0058
	dc.w	$0303,$0058,$ffff,$0058
	dc.w	$ffff,$005a,$c0c0,$005a
	dc.w	$3f3f,$005a,$f0f0,$005a
	dc.w	$0f0f,$005a,$fcfc,$005a
	dc.w	$0303,$005a,$ffff,$005a
	dc.w	$ffff,$005c,$c0c0,$005c
	dc.w	$3f3f,$005c,$f0f0,$005c
	dc.w	$0f0f,$005c,$fcfc,$005c
	dc.w	$0303,$005c,$ffff,$005c
	dc.w	$ffff,$005e,$c0c0,$005e
	dc.w	$3f3f,$005e,$f0f0,$005e
	dc.w	$0f0f,$005e,$fcfc,$005e
	dc.w	$0303,$005e,$ffff,$005e
	dc.w	$ffff,$0060,$c0c0,$0060
	dc.w	$3f3f,$0060,$f0f0,$0060
	dc.w	$0f0f,$0060,$fcfc,$0060
	dc.w	$0303,$0060,$ffff,$0060
	dc.w	$ffff,$0062,$c0c0,$0062
	dc.w	$3f3f,$0062,$f0f0,$0062
	dc.w	$0f0f,$0062,$fcfc,$0062
	dc.w	$0303,$0062,$ffff,$0062
	dc.w	$ffff,$0064,$c0c0,$0064
	dc.w	$3f3f,$0064,$f0f0,$0064
	dc.w	$0f0f,$0064,$fcfc,$0064
	dc.w	$0303,$0064,$ffff,$0064
	dc.w	$ffff,$0066,$c0c0,$0066
	dc.w	$3f3f,$0066,$f0f0,$0066
	dc.w	$0f0f,$0066,$fcfc,$0066
	dc.w	$0303,$0066,$ffff,$0066
	dc.w	$ffff,$0068,$c0c0,$0068
	dc.w	$3f3f,$0068,$f0f0,$0068
	dc.w	$0f0f,$0068,$fcfc,$0068
	dc.w	$0303,$0068,$ffff,$0068
	dc.w	$ffff,$006a,$c0c0,$006a
	dc.w	$3f3f,$006a,$f0f0,$006a
	dc.w	$0f0f,$006a,$fcfc,$006a
	dc.w	$0303,$006a,$ffff,$006a
	dc.w	$ffff,$006c,$c0c0,$006c
	dc.w	$3f3f,$006c,$f0f0,$006c
	dc.w	$0f0f,$006c,$fcfc,$006c
	dc.w	$0303,$006c,$ffff,$006c
	dc.w	$ffff,$006e,$c0c0,$006e
	dc.w	$3f3f,$006e,$f0f0,$006e
	dc.w	$0f0f,$006e,$fcfc,$006e
	dc.w	$0303,$006e,$ffff,$006e
	dc.w	$ffff,$0070,$c0c0,$0070
	dc.w	$3f3f,$0070,$f0f0,$0070
	dc.w	$0f0f,$0070,$fcfc,$0070
	dc.w	$0303,$0070,$ffff,$0070
	dc.w	$ffff,$0072,$c0c0,$0072
	dc.w	$3f3f,$0072,$f0f0,$0072
	dc.w	$0f0f,$0072,$fcfc,$0072
	dc.w	$0303,$0072,$ffff,$0072
	dc.w	$ffff,$0074,$c0c0,$0074
	dc.w	$3f3f,$0074,$f0f0,$0074
	dc.w	$0f0f,$0074,$fcfc,$0074
	dc.w	$0303,$0074,$ffff,$0074
	dc.w	$ffff,$0076,$c0c0,$0076
	dc.w	$3f3f,$0076,$f0f0,$0076
	dc.w	$0f0f,$0076,$fcfc,$0076
	dc.w	$0303,$0076,$ffff,$0076
	dc.w	$ffff,$0078,$c0c0,$0078
	dc.w	$3f3f,$0078,$f0f0,$0078
	dc.w	$0f0f,$0078,$fcfc,$0078
	dc.w	$0303,$0078,$ffff,$0078
	dc.w	$ffff,$007a,$c0c0,$007a
	dc.w	$3f3f,$007a,$f0f0,$007a
	dc.w	$0f0f,$007a,$fcfc,$007a
	dc.w	$0303,$007a,$ffff,$007a
	dc.w	$ffff,$007c,$c0c0,$007c
	dc.w	$3f3f,$007c,$f0f0,$007c
	dc.w	$0f0f,$007c,$fcfc,$007c
	dc.w	$0303,$007c,$ffff,$007c
	dc.w	$ffff,$007e,$c0c0,$007e
	dc.w	$3f3f,$007e,$f0f0,$007e
	dc.w	$0f0f,$007e,$fcfc,$007e
	dc.w	$0303,$007e,$ffff,$007e

!  Marco de tri_core (desde a7): coordenadas ya ordenadas por y, y variables locales
F_X0		equ	0
F_Y0		equ	2
F_X1		equ	4
F_Y1		equ	6
F_X2		equ	8
F_Y2		equ	10
F_XMIN		equ	12
F_XMAX		equ	14
F_CLIP		equ	16
F_C2		equ	18
F_XS2		equ	20
F_S2		equ	24
F_T		equ	28
F_C1		equ	30
F_SIZE		equ	32

!  tri_core: rellena un triangulo (convexo, siempre).  Sin comprobar orientacion: la hace el llamador.
!    entrada: a1, a2, a3 = punteros a (x,y) (words) de los 3 vertices ; a4 = puntero al par de patrones (long par @0, long impar @4)
!    salida: d0 = 1 si escribio algun pixel, 0 si no. Anota filas y palabras tocadas. Destruye todos los registros salvo a7.
!    Se ordenan los vertices por y: T (arriba), M (medio), F (abajo). Bordes de arriba abajo, igual que el poligono general:
!      L = T->F (largo)   S1 = T->M   S2 = M->F ;  tramo 1: filas de T a M con (L, S1) ; tramo 2: filas de M a F con (L, S2).
!    Cada borde: x(y) = (xs<<16) + pendiente*(y-ys), con la pendiente de slope_calc (la misma que usa el poligono general).
	.align	2
tri_core:
	movem.w	(a1),d0-d1
	movem.w	(a2),d2-d3
	movem.w	(a3),d4-d5
	cmp.w	d1,d3
	bge.b	tc_s1
	exg	d0,d2
	exg	d1,d3
tc_s1:	cmp.w	d3,d5
	bge.b	tc_s3
	exg	d2,d4
	exg	d3,d5
	cmp.w	d1,d3
	bge.b	tc_s3
	exg	d0,d2
	exg	d1,d3
tc_s3:	lea	_ql3d_s,a6
	cmp.w	d1,d5
	beq	tc_rej			! sin altura
	tst.w	d5
	bmi	tc_rej			! ymax < 0
	cmp.w	S_H(a6),d1
	bge	tc_rej			! ymin >= h
	move.w	d0,d6
	move.w	d0,d7
	cmp.w	d6,d2
	bge.b	tc_a1
	move.w	d2,d6
tc_a1:	cmp.w	d7,d2
	ble.b	tc_a2
	move.w	d2,d7
tc_a2:	cmp.w	d6,d4
	bge.b	tc_a3
	move.w	d4,d6
tc_a3:	cmp.w	d7,d4
	ble.b	tc_a4
	move.w	d4,d7
tc_a4:	tst.w	d7
	bmi	tc_rej			! xmax < 0
	cmp.w	S_W(a6),d6
	bge	tc_rej			! xmin >= w
	lea	-16(a7),a7
	movem.w	d0-d7,-(a7)
!   y0c = max(y0,0) -> d6 ; y1c = min(y2,h) -> d7 ; filas sucias
	move.w	F_Y0(a7),d6
	bpl.b	tc_y0
	moveq	#0,d6
tc_y0:	move.w	F_Y2(a7),d7
	cmp.w	S_H(a6),d7
	ble.b	tc_y1
	move.w	S_H(a6),d7
tc_y1:	cmp.w	S_DMIN(a6),d6
	bge.b	tc_d1
	move.w	d6,S_DMIN(a6)
tc_d1:	move.w	d7,d0
	subq.w	#1,d0
	cmp.w	S_DMAX(a6),d0
	ble.b	tc_d2
	move.w	d0,S_DMAX(a6)
!   columnas sucias
tc_d2:	move.w	F_XMIN(a7),d0
	bpl.b	tc_c1
	moveq	#0,d0
tc_c1:	lsr.w	#2,d0
	cmp.w	S_DWL(a6),d0
	bge.b	tc_c2
	move.w	d0,S_DWL(a6)
tc_c2:	move.w	F_XMAX(a7),d0
	move.w	S_W(a6),d1
	cmp.w	d1,d0
	blt.b	tc_c3
	move.w	d1,d0
	subq.w	#1,d0
tc_c3:	lsr.w	#2,d0
	cmp.w	S_DWR(a6),d0
	ble.b	tc_c4
	move.w	d0,S_DWR(a6)
!   hace falta recortar en x?  (xmin < 1 o xmax >= w); si no, las filas no pueden salirse (error de pendiente < 1 px)
tc_c4:	moveq	#1,d2
	cmp.w	#1,F_XMIN(a7)
	blt.b	tc_cl
	move.w	S_W(a6),d0
	cmp.w	F_XMAX(a7),d0
	ble.b	tc_cl
	moveq	#0,d2
tc_cl:	move.w	d2,F_CLIP(a7)
!   puntero de fila, patrones (segun la paridad de la fila y0c), mascaras, flag de dibujo
	movea.l	S_BASE(a6),a0
	move.w	d6,d0
	lsl.w	#7,d0
	adda.w	d0,a0
	move.l	(a4),d4
	movea.l	4(a4),a2
	btst	#0,d6
	beq.b	tc_pp
	exg	d4,a2
tc_pp:	lea	pr_masks(pc),a3
	suba.l	a4,a4
!   borde L: pendiente (a5) y x en la fila y0c (d0)
	move.w	F_X2(a7),d2
	sub.w	F_X0(a7),d2
	move.w	F_Y2(a7),d3
	sub.w	F_Y0(a7),d3
	bsr	slope_calc
	movea.l	d2,a5
	move.w	F_X0(a7),d0
	swap	d0
	clr.w	d0
	move.w	d6,d3
	sub.w	F_Y0(a7),d3		! k = y0c - y0
	beq.b	tc_k1
	bsr	slope_k
	add.l	d2,d0
!   tramo 2 (de max(y0c,y1) a y1c): se prepara ahora, se ejecuta despues
tc_k1:	move.w	F_Y1(a7),d3
	cmp.w	d6,d3
	bge.b	tc_m1
	move.w	d6,d3
tc_m1:	move.w	d3,F_T(a7)
	move.w	d7,d5
	sub.w	d3,d5			! c2
	ble.b	tc_c2z
	move.w	d5,F_C2(a7)
	move.w	F_X2(a7),d2
	sub.w	F_X1(a7),d2
	move.w	F_Y2(a7),d3
	sub.w	F_Y1(a7),d3
	bsr	slope_calc
	move.l	d2,F_S2(a7)
	move.w	F_T(a7),d3
	sub.w	F_Y1(a7),d3		! k2
	beq.b	tc_k20
	bsr	slope_k
	move.w	F_X1(a7),d3
	swap	d3
	clr.w	d3
	add.l	d2,d3
	move.l	d3,F_XS2(a7)
	bra.b	tc_s1x
tc_k20:	move.w	F_X1(a7),d3
	swap	d3
	clr.w	d3
	move.l	d3,F_XS2(a7)
	bra.b	tc_s1x
tc_c2z:	clr.w	F_C2(a7)
!   tramo 1: filas de y0c a min(y1,y1c)-1, bordes L y S1
tc_s1x:	move.w	F_Y1(a7),d3
	cmp.w	d7,d3
	ble.b	tc_m2
	move.w	d7,d3
tc_m2:	sub.w	d6,d3			! c1
	ble	tc_seg2
	move.w	d3,F_C1(a7)
	move.w	F_X1(a7),d2
	sub.w	F_X0(a7),d2
	move.w	F_Y1(a7),d3
	sub.w	F_Y0(a7),d3
	bsr	slope_calc
	movea.l	d2,a6			! a6 = pendiente de S1
	move.w	d6,d3
	sub.w	F_Y0(a7),d3
	beq.b	tc_k3
	bsr	slope_k
	bra.b	tc_k4
tc_k3:	moveq	#0,d2
tc_k4:	move.w	F_X0(a7),d1
	swap	d1
	clr.w	d1
	add.l	d2,d1			! x de S1 en la fila y0c
	move.w	F_C1(a7),d7
	subq.w	#1,d7
	tst.w	F_CLIP(a7)
	bne.b	tc_r1c
	movea.w	#1,a4
	bsr	span_sf
	bra.b	tc_seg2
tc_r1c:	bsr	span_sc
tc_seg2:
	move.w	F_C2(a7),d7
	ble.b	tc_fin
	subq.w	#1,d7
	move.l	F_XS2(a7),d1
	movea.l	F_S2(a7),a6
	tst.w	F_CLIP(a7)
	bne.b	tc_r2c
	movea.w	#1,a4
	bsr	span_sf
	bra.b	tc_fin
tc_r2c:	bsr	span_sc
tc_fin:	move.l	a4,d0
	lea	F_SIZE(a7),a7
	rts
tc_rej:	moveq	#0,d0
	rts

!  i32 ql3d_tri(const i16 *p0, const i16 *p1, const i16 *p2, u32 pat_even, u32 pat_odd, i32 twosided)
	.align	2
_ql3d_tri:
	movem.l	d2-d7/a2-a6,-(a7)
	movea.l	48(a7),a1
	movea.l	52(a7),a2
	movea.l	56(a7),a3
	lea	60(a7),a4
	tst.l	68(a7)
	bne.b	tr_go
	move.w	(a2),d0
	sub.w	(a1),d0			! x1-x0
	move.w	2(a3),d1
	sub.w	2(a1),d1		! y2-y0
	muls.w	d1,d0
	move.w	(a3),d1
	sub.w	(a1),d1			! x2-x0
	move.w	2(a2),d2
	sub.w	2(a1),d2		! y1-y0
	muls.w	d2,d1
	sub.l	d1,d0
	ble.b	tr_rej
tr_go:	bsr	tri_core
	bra.b	tr_x
tr_rej:	moveq	#0,d0
tr_x:	movem.l	(a7)+,d2-d7/a2-a6
	rts


! ============================================================================
!  RELLENO DE POLIGONOS CONVEXOS (n >= 4; con n = 3 se usa tri_core)
! ============================================================================
	.globl	_ql3d_poly

!  Marco de poly_core (desde a7). Cadena = idx (w, en bytes: 4 por punto), rows (w), x (l), slope (l)
P_A		equ	0
P_B		equ	12
P_PTS		equ	24
P_N4		equ	28
P_YCUR		equ	30
P_Y1C		equ	32
P_CLIP		equ	34
P_SIZE		equ	36

!  poly_core: rellena un poligono convexo de n puntos.  Sin comprobar orientacion: la hace el llamador.
!    entrada: a1 = puntos (x,y) words, 4 bytes por punto ; d7.w = n (3..15) ; a4 = puntero al par de patrones (par @0, impar @4)
!    salida: d0 = 1 si escribio algun pixel. Anota filas y palabras tocadas. Destruye todos los registros salvo a7.
!    Dos cadenas desde el vertice superior (A hacia delante, B hacia atras) avanzadas con edge_next (el mismo algoritmo que la
!    referencia C); los tramos entre cambios de borde los rellena el motor de filas.
	.align	2
poly_core:
	lea	_ql3d_s,a6
	movea.l	a1,a0
	move.w	d7,d0
	subq.w	#2,d0
	move.w	(a0)+,d1		! xmin
	move.w	d1,d2			! xmax
	move.w	(a0)+,d3		! ymin
	move.w	d3,d5			! ymax
pb_l:	move.w	(a0)+,d6
	cmp.w	d1,d6
	bge.b	pb_1
	move.w	d6,d1
	bra.b	pb_2
pb_1:	cmp.w	d2,d6
	ble.b	pb_2
	move.w	d6,d2
pb_2:	move.w	(a0)+,d6
	cmp.w	d3,d6
	bge.b	pb_3
	move.w	d6,d3
	bra.b	pb_4
pb_3:	cmp.w	d5,d6
	ble.b	pb_4
	move.w	d6,d5
pb_4:	dbra	d0,pb_l
	cmp.w	d3,d5
	beq	pc_rej
	tst.w	d2
	bmi	pc_rej
	cmp.w	S_W(a6),d1
	bge	pc_rej
	tst.w	d5
	bmi	pc_rej
	cmp.w	S_H(a6),d3
	bge	pc_rej
	lea	-P_SIZE(a7),a7
	move.l	a1,P_PTS(a7)
	move.w	d7,d0
	lsl.w	#2,d0
	move.w	d0,P_N4(a7)
!   y0c -> d6 ; y1c -> d0 ; filas sucias
	move.w	d3,d6
	bpl.b	pc_y0
	moveq	#0,d6
pc_y0:	move.w	d5,d0
	cmp.w	S_H(a6),d0
	ble.b	pc_y1
	move.w	S_H(a6),d0
pc_y1:	move.w	d6,P_YCUR(a7)
	move.w	d0,P_Y1C(a7)
	cmp.w	S_DMIN(a6),d6
	bge.b	pc_d1
	move.w	d6,S_DMIN(a6)
pc_d1:	subq.w	#1,d0
	cmp.w	S_DMAX(a6),d0
	ble.b	pc_d2
	move.w	d0,S_DMAX(a6)
!   columnas sucias
pc_d2:	move.w	d1,d0
	bpl.b	pc_c1
	moveq	#0,d0
pc_c1:	lsr.w	#2,d0
	cmp.w	S_DWL(a6),d0
	bge.b	pc_c2
	move.w	d0,S_DWL(a6)
pc_c2:	move.w	d2,d0
	move.w	S_W(a6),d7
	cmp.w	d7,d0
	blt.b	pc_c3
	move.w	d7,d0
	subq.w	#1,d0
pc_c3:	lsr.w	#2,d0
	cmp.w	S_DWR(a6),d0
	ble.b	pc_c4
	move.w	d0,S_DWR(a6)
!   recorte en x necesario? (xmin < 1 o xmax >= w)
pc_c4:	moveq	#1,d0
	cmp.w	#1,d1
	blt.b	pc_cl
	cmp.w	d7,d2
	bge.b	pc_cl
	moveq	#0,d0
pc_cl:	move.w	d0,P_CLIP(a7)
!   vertice superior: primer indice con y == ymin
	movea.l	P_PTS(a7),a0
	addq.l	#2,a0
	moveq	#0,d0
pc_t:	cmp.w	(a0),d3
	beq.b	pc_tf
	addq.w	#4,d0
	addq.l	#4,a0
	bra.b	pc_t
pc_tf:	move.w	d0,P_A(a7)
	move.w	d0,P_B(a7)
	clr.w	P_A+2(a7)
	clr.w	P_B+2(a7)
!   puntero de fila, patrones, mascaras, flag de dibujo
	movea.l	S_BASE(a6),a0
	move.w	d6,d0
	lsl.w	#7,d0
	adda.w	d0,a0
	move.l	(a4),d4
	movea.l	4(a4),a2
	btst	#0,d6
	beq.b	pc_pp
	exg	d4,a2
pc_pp:	lea	pr_masks(pc),a3
	suba.l	a4,a4
!   ----- bucle de tramos -----
pm_top:	move.w	P_YCUR(a7),d0
	cmp.w	P_Y1C(a7),d0
	bge	pm_end
	tst.w	P_A+2(a7)
	bgt.b	pm_a
	lea	P_A(a7),a1
	moveq	#4,d5
	bsr	edge_next
	tst.w	d0
	beq	pm_end
pm_a:	tst.w	P_B+2(a7)
	bgt.b	pm_b
	lea	P_B(a7),a1
	moveq	#-4,d5
	bsr	edge_next
	tst.w	d0
	beq	pm_end
pm_b:	move.w	P_A+2(a7),d7
	cmp.w	P_B+2(a7),d7
	ble.b	pm_c1
	move.w	P_B+2(a7),d7
pm_c1:	move.w	P_Y1C(a7),d0
	sub.w	P_YCUR(a7),d0
	cmp.w	d0,d7
	ble.b	pm_c2
	move.w	d0,d7			! d7 = cnt
pm_c2:	sub.w	d7,P_A+2(a7)
	sub.w	d7,P_B+2(a7)
	add.w	d7,P_YCUR(a7)
	subq.w	#1,d7
	move.l	P_A+4(a7),d0
	move.l	P_B+4(a7),d1
	movea.l	P_A+8(a7),a5
	movea.l	P_B+8(a7),a6
	tst.w	P_CLIP(a7)
	bne.b	pm_rc
	movea.w	#1,a4
	bsr	span_sf
	bra.b	pm_sv
pm_rc:	bsr	span_sc
pm_sv:	move.l	d0,P_A+4(a7)
	move.l	d1,P_B+4(a7)
	bra	pm_top
pm_end:	move.l	a4,d0
	lea	P_SIZE(a7),a7
	rts
pc_rej:	moveq	#0,d0
	rts

!  edge_next: avanza una cadena al siguiente borde util (misma logica que edge_next de la referencia C).
!    entrada: a1 = cadena (en el marco de poly_core), d5.w = direccion (+4 / -4), el resto se lee del marco (P_PTS, P_N4, P_YCUR)
!    salida: d0 = 1 (cadena actualizada: x, slope, rows >= 1, idx) o 0 (cadena terminada).
!    Conserva a0, a2, a3, a4, d4 ; destruye d0-d3, d5-d7, a1, a5, a6. El marco esta 4 bytes mas arriba (por la direccion de retorno).
	.align	2
edge_next:
	movea.l	a1,a6
	movea.l	P_PTS+4(a7),a5
	move.w	P_N4+4(a7),d7
	lsr.w	#2,d7
	subq.w	#1,d7			! d7 = guarda-1: n vueltas como maximo
	move.w	P_YCUR+4(a7),d0
en_lp:	move.w	(a6),d1			! idx
	move.w	d1,d2
	add.w	d5,d2
	bpl.b	en_p
	move.w	P_N4+4(a7),d2
	subq.w	#4,d2
	bra.b	en_ok
en_p:	cmp.w	P_N4+4(a7),d2
	blt.b	en_ok
	moveq	#0,d2
en_ok:	move.w	2(a5,d1.w),d3		! ys
	move.w	2(a5,d2.w),d6		! ye
	cmp.w	d3,d6
	blt.b	en_fail			! ye < ys: cadena terminada
	beq.b	en_skip			! borde plano
	cmp.w	d0,d6
	ble.b	en_skip			! ye <= ycur: ya pasado
	move.w	0(a5,d1.w),d7		! xs
	move.w	d3,d5			! ys
	move.w	d2,(a6)			! idx = j
	move.w	0(a5,d2.w),d2
	sub.w	d7,d2			! dx
	move.w	d6,d3
	sub.w	d5,d3			! dy
	bsr	slope_calc
	move.l	d2,8(a6)
	move.w	d0,d3
	sub.w	d5,d3			! ycur - ys
	ble.b	en_k0
	bsr	slope_k			! d2 = pendiente * k
	move.w	d7,d3
	swap	d3
	clr.w	d3
	add.l	d2,d3
	move.l	d3,4(a6)
	sub.w	d0,d6
	move.w	d6,2(a6)		! rows = ye - ycur
	moveq	#1,d0
	rts
en_k0:	move.w	d7,d3
	swap	d3
	clr.w	d3
	move.l	d3,4(a6)
	sub.w	d5,d6
	move.w	d6,2(a6)		! rows = ye - ys
	moveq	#1,d0
	rts
en_skip:
	move.w	d2,(a6)
	dbra	d7,en_lp
en_fail:
	moveq	#0,d0
	rts

!  i32 ql3d_poly(i32 n, const i16 *pts, u32 pat_even, u32 pat_odd, i32 twosided)
	.align	2
_ql3d_poly:
	movem.l	d2-d7/a2-a6,-(a7)
	move.l	48(a7),d7
	movea.l	52(a7),a1
	lea	56(a7),a4
	tst.l	64(a7)
	bne.b	pw_go
	move.w	4(a1),d0
	sub.w	(a1),d0			! x1-x0
	move.w	10(a1),d1
	sub.w	2(a1),d1		! y2-y0
	muls.w	d1,d0
	move.w	8(a1),d1
	sub.w	(a1),d1			! x2-x0
	move.w	6(a1),d2
	sub.w	2(a1),d2		! y1-y0
	muls.w	d2,d1
	sub.l	d1,d0
	ble.b	pw_rej
pw_go:	cmp.w	#3,d7
	bne.b	pw_n
	lea	4(a1),a2
	lea	8(a1),a3
	bsr	tri_core
	bra.b	pw_x
pw_n:	bsr	poly_core
	bra.b	pw_x
pw_rej:	moveq	#0,d0
pw_x:	movem.l	(a7)+,d2-d7/a2-a6
	rts


! ============================================================================
!  LINEAS
! ============================================================================
	.globl	_ql3d_line

!  clamp14: d0.w saturado a [-16384, 16383]
	.align	2
clamp14:
	cmp.w	#-16384,d0
	bge.b	cl_1
	move.w	#-16384,d0
cl_1:	cmp.w	#16383,d0
	ble.b	cl_2
	move.w	#16383,d0
cl_2:	rts

!  line_core: recorta (Cohen-Sutherland) y dibuja (Bresenham) una linea de color solido.
!    entrada: d0.w=x0 d1.w=y0 d2.w=x1 d3.w=y1 (se saturan a [-16384,16383]), d4.w = palabra de 4 pixeles del color (solid_tab)
!    salida: d0 = 1 si dibujo algo, 0 si quedo fuera. Anota filas y palabras tocadas. Destruye todos los registros salvo a7.
!    Registros del recorte: d0,d1 = extremo a ; d2,d3 = extremo b ; d4/d5 = codigos de salida (a usa d6 de paso) ; a2 = w ; a3 = h
!    Registros del trazado: d0 = mascara del pixel (0xC0C0 >> 2*(x&3)), d1 = palabra de color, d2 = sentido en x (+1/-1),
!      d3 = temporal, d4 = error, d5 = dx, d6 = dy, d7 = pixeles restantes-1 ; a1 = palabra actual, a2 = salto de fila (+-128), a3 = -dy
	.align	2
line_core:
	movea.w	d4,a4			! color
	bsr	clamp14			! d0
	exg	d0,d1
	bsr	clamp14			! d1
	exg	d0,d1
	exg	d0,d2
	bsr	clamp14			! d2
	exg	d0,d2
	exg	d0,d3
	bsr	clamp14			! d3
	exg	d0,d3
	lea	_ql3d_s,a0
	movea.w	S_W(a0),a2
	movea.w	S_H(a0),a3
	bsr	oc_a
	bsr	oc_b
lc_loop:
	move.w	d4,d6
	or.w	d5,d6
	beq	lc_done
	move.w	d4,d6
	and.w	d5,d6
	bne	lc_rej
	tst.w	d4
	bne.b	lc_a
	exg	d0,d2
	exg	d1,d3
	exg	d4,d5			! se trabaja con el extremo que esta fuera
lc_a:	btst	#2,d4
	beq.b	lc_nt
!   arriba: ax += (bx-ax)*(0-ay)/(by-ay) ; ay = 0
	move.w	d2,d6
	sub.w	d0,d6
	move.w	d1,d7
	neg.w	d7
	muls.w	d7,d6
	move.w	d3,d7
	sub.w	d1,d7
	divs.w	d7,d6
	add.w	d6,d0
	moveq	#0,d1
	bra	lc_re
lc_nt:	btst	#3,d4
	beq.b	lc_nb
!   abajo: ax += (bx-ax)*((h-1)-ay)/(by-ay) ; ay = h-1
	move.w	d2,d6
	sub.w	d0,d6
	move.w	a3,d7
	subq.w	#1,d7
	sub.w	d1,d7
	muls.w	d7,d6
	move.w	d3,d7
	sub.w	d1,d7
	divs.w	d7,d6
	add.w	d6,d0
	move.w	a3,d1
	subq.w	#1,d1
	bra.b	lc_re
lc_nb:	btst	#0,d4
	beq.b	lc_nl
!   izquierda: ay += (by-ay)*(0-ax)/(bx-ax) ; ax = 0
	move.w	d3,d6
	sub.w	d1,d6
	move.w	d0,d7
	neg.w	d7
	muls.w	d7,d6
	move.w	d2,d7
	sub.w	d0,d7
	divs.w	d7,d6
	add.w	d6,d1
	moveq	#0,d0
	bra.b	lc_re
!   derecha: ay += (by-ay)*((w-1)-ax)/(bx-ax) ; ax = w-1
lc_nl:	move.w	d3,d6
	sub.w	d1,d6
	move.w	a2,d7
	subq.w	#1,d7
	sub.w	d0,d7
	muls.w	d7,d6
	move.w	d2,d7
	sub.w	d0,d7
	divs.w	d7,d6
	add.w	d6,d1
	move.w	a2,d0
	subq.w	#1,d0
lc_re:	bsr	oc_a
	bra	lc_loop
lc_rej:	moveq	#0,d0
	rts
!   ----- dentro de la ventana: filas y palabras tocadas -----
lc_done:
	move.w	d0,d6
	lsr.w	#2,d6
	cmp.w	S_DWL(a0),d6
	bge.b	ld_1
	move.w	d6,S_DWL(a0)
ld_1:	cmp.w	S_DWR(a0),d6
	ble.b	ld_2
	move.w	d6,S_DWR(a0)
ld_2:	cmp.w	S_DMIN(a0),d1
	bge.b	ld_3
	move.w	d1,S_DMIN(a0)
ld_3:	cmp.w	S_DMAX(a0),d1
	ble.b	ld_4
	move.w	d1,S_DMAX(a0)
ld_4:	move.w	d2,d6
	lsr.w	#2,d6
	cmp.w	S_DWL(a0),d6
	bge.b	ld_5
	move.w	d6,S_DWL(a0)
ld_5:	cmp.w	S_DWR(a0),d6
	ble.b	ld_6
	move.w	d6,S_DWR(a0)
ld_6:	cmp.w	S_DMIN(a0),d3
	bge.b	ld_7
	move.w	d3,S_DMIN(a0)
ld_7:	cmp.w	S_DMAX(a0),d3
	ble.b	ld_8
	move.w	d3,S_DMAX(a0)
!   dx, sentido en x ; dy, salto de fila
ld_8:	move.w	d2,d5
	sub.w	d0,d5
	moveq	#1,d6
	tst.w	d5
	bpl.b	ld_s1
	moveq	#-1,d6
	neg.w	d5
ld_s1:	move.w	d3,d7
	sub.w	d1,d7
	movea.w	#128,a2
	tst.w	d7
	bpl.b	ld_s2
	movea.w	#-128,a2
	neg.w	d7
!   puntero de la palabra y mascara del pixel inicial
ld_s2:	movea.l	S_BASE(a0),a1
	move.w	d1,d3
	lsl.w	#7,d3
	adda.w	d3,a1
	move.w	d0,d3
	lsr.w	#2,d3
	add.w	d3,d3
	adda.w	d3,a1
	and.w	#3,d0
	add.w	d0,d0
	move.w	#$c0c0,d3
	lsr.w	d0,d3
	move.w	d3,d0			! d0 = mascara
	move.w	a4,d1			! d1 = color
	move.w	d6,d2			! d2 = sentido en x
	move.w	d7,d6			! d6 = dy
	move.w	d5,d3
	add.w	d3,d3
	movea.w	d3,a5			! a5 = 2*dx
	move.w	d6,d3
	add.w	d3,d3
	movea.w	d3,a6			! a6 = 2*dy
	move.w	d6,d3
	neg.w	d3
	movea.w	d3,a3			! a3 = -dy
	move.w	a5,d4
	sub.w	a6,d4			! d4 = e2 = 2*(dx-dy)
!   Bresenham de dos errores: si dx >= dy el paso en x se da siempre; si dy > dx el paso en y se da siempre (comprobado
!   por fuerza bruta para dx,dy < 200): cuatro bucles especializados con los mismos pixeles que el general.
	cmp.w	d7,d5
	blt.b	ln_ym
	move.w	d5,d7			! x dominante: pixeles-1 = dx
	tst.w	d2
	bmi.b	ln_xml
ln_xmr:	move.w	(a1),d3
	eor.w	d1,d3
	and.w	d0,d3
	eor.w	d3,(a1)
	cmp.w	d5,d4			! e2 < dx ?  -> paso en y
	bge.b	ln_xr1
	add.w	a5,d4
	adda.w	a2,a1
ln_xr1:	sub.w	a6,d4			! paso en x (siempre)
	ror.w	#2,d0
	bpl.b	ln_xr2
	addq.l	#2,a1
ln_xr2:	dbra	d7,ln_xmr
	moveq	#1,d0
	rts
ln_xml:	move.w	(a1),d3
	eor.w	d1,d3
	and.w	d0,d3
	eor.w	d3,(a1)
	cmp.w	d5,d4
	bge.b	ln_xl1
	add.w	a5,d4
	adda.w	a2,a1
ln_xl1:	sub.w	a6,d4
	rol.w	#2,d0
	bcc.b	ln_xl2			! envuelve ($c0c0 -> $0303): bit 0 = 1
	subq.l	#2,a1
ln_xl2:	dbra	d7,ln_xml
	moveq	#1,d0
	rts
ln_ym:	tst.w	d2
	bmi.b	ln_yml
ln_ymr:	move.w	(a1),d3
	eor.w	d1,d3
	and.w	d0,d3
	eor.w	d3,(a1)
	cmp.w	a3,d4			! e2 > -dy ?  -> paso en x
	ble.b	ln_yr1
	sub.w	a6,d4
	ror.w	#2,d0
	bpl.b	ln_yr1
	addq.l	#2,a1
ln_yr1:	add.w	a5,d4			! paso en y (siempre)
	adda.w	a2,a1
	dbra	d7,ln_ymr
	moveq	#1,d0
	rts
ln_yml:	move.w	(a1),d3
	eor.w	d1,d3
	and.w	d0,d3
	eor.w	d3,(a1)
	cmp.w	a3,d4
	ble.b	ln_yl1
	sub.w	a6,d4
	rol.w	#2,d0
	bcc.b	ln_yl1
	subq.l	#2,a1
ln_yl1:	add.w	a5,d4
	adda.w	a2,a1
	dbra	d7,ln_yml
	moveq	#1,d0
	rts

!  oc_a / oc_b: codigo de salida del punto (d0,d1) -> d4 / del punto (d2,d3) -> d5  (a2 = w, a3 = h)
!    bit0 x<0, bit1 x>=w, bit2 y<0, bit3 y>=h
	.align	2
oc_a:	moveq	#0,d4
	tst.w	d0
	bpl.b	oa_1
	moveq	#1,d4
	bra.b	oa_y
oa_1:	cmp.w	a2,d0
	blt.b	oa_y
	moveq	#2,d4
oa_y:	tst.w	d1
	bpl.b	oa_2
	or.w	#4,d4
	rts
oa_2:	cmp.w	a3,d1
	blt.b	oa_r
	or.w	#8,d4
oa_r:	rts

	.align	2
oc_b:	moveq	#0,d5
	tst.w	d2
	bpl.b	ob_1
	moveq	#1,d5
	bra.b	ob_y
ob_1:	cmp.w	a2,d2
	blt.b	ob_y
	moveq	#2,d5
ob_y:	tst.w	d3
	bpl.b	ob_2
	or.w	#4,d5
	rts
ob_2:	cmp.w	a3,d3
	blt.b	ob_r
	or.w	#8,d5
ob_r:	rts

!  void ql3d_line(i16 x0, i16 y0, i16 x1, i16 y1, i16 colour)
	.align	2
_ql3d_line:
	movem.l	d2-d7/a2-a6,-(a7)
	move.w	48(a7),d0
	move.w	50(a7),d1
	move.w	52(a7),d2
	move.w	54(a7),d3
	move.w	56(a7),d4
	and.w	#7,d4
	add.w	d4,d4
	lea	solid_tab(pc),a0
	move.w	0(a0,d4.w),d4
	bsr	line_core
	movem.l	(a7)+,d2-d7/a2-a6
	rts


! ============================================================================
!  CARAS
! ============================================================================
	.globl	_ql3d_faces

!  Marco de faces (desde a7)
FA_P		equ	0		! puntero a la cara actual (l)
FA_DRAWN	equ	4		! caras dibujadas (w)
FA_PREV		equ	6		! la ultima cara no dependiente se dibujo (w)
FA_ALT		equ	8		! ql3d_s.alt (w)
FA_B		equ	10		! flags de la cara actual (w)
FA_SIZE		equ	12

!  i32 ql3d_faces(const u8 *model): recorre las caras (vertices ya proyectados en ql3d_proj) y las dibuja
!    n=1 punto, n=2 linea, n=3 triangulo (tri_core), n>=4 poligono (poly_core).  La orientacion (producto vectorial de los tres
!    primeros puntos) se comprueba aqui, salvo QL3D_F_2SIDED.  Una cara dependiente solo se procesa si la ultima no dependiente se dibujo.
!    En el bucle: d0 = flags, d1 = n, d2 = color, a1 = indices de vertice, a6 = inicio de los indices
	.align	2
_ql3d_faces:
	movem.l	d2-d7/a2-a6,-(a7)
	lea	-FA_SIZE(a7),a7
	movea.l	FA_SIZE+48(a7),a0
	moveq	#0,d0
	move.b	(a0),d0
	move.w	d0,d1
	add.w	d0,d0
	add.w	d1,d0			! 3*nverts
	lea	6(a0,d0.w),a0
	move.l	a0,FA_P(a7)
	clr.w	FA_DRAWN(a7)
	clr.w	FA_PREV(a7)
	move.w	_ql3d_s+S_ALT,FA_ALT(a7)
fl_loop:
	movea.l	FA_P(a7),a0
	moveq	#0,d0
	move.b	(a0)+,d0		! flags
	beq	fl_done
	move.w	d0,FA_B(a7)
	moveq	#15,d1
	and.w	d0,d1			! n
	moveq	#0,d2
	move.b	(a0)+,d2		! color
	btst	#6,d0
	beq.b	fl_na
	tst.w	FA_ALT(a7)
	beq.b	fl_a0
	move.b	(a0),d2			! color alterno
fl_a0:	addq.l	#1,a0
fl_na:	movea.l	a0,a1			! a1 = indices
	movea.l	a0,a6
	adda.w	d1,a0
	move.l	a0,FA_P(a7)
	btst	#5,d0
	beq.b	fl_nd
	tst.w	FA_PREV(a7)
	beq.b	fl_loop			! dependiente y la anterior no se dibujo
fl_nd:	tst.w	d1
	beq.b	fl_loop			! n = 0
	cmp.w	#2,d1
	beq	fl_ln
	blt	fl_pt
!   ----- poligono / triangulo -----
	lea	_ql3d_proj,a5
	moveq	#0,d3
	move.b	(a1)+,d3
	lsl.w	#3,d3
	lea	0(a5,d3.w),a2		! q0
	moveq	#0,d3
	move.b	(a1)+,d3
	lsl.w	#3,d3
	lea	0(a5,d3.w),a3		! q1
	moveq	#0,d3
	move.b	(a1)+,d3
	lsl.w	#3,d3
	lea	0(a5,d3.w),a4		! q2
	btst	#4,d0
	bne.b	fl_ok			! doble cara: sin descarte
!   cross = (x1-x0)*(y2-y0) - (x2-x0)*(y1-y0) > 0 ?
	move.w	(a3),d3
	sub.w	(a2),d3
	move.w	2(a4),d4
	sub.w	2(a2),d4
	muls.w	d4,d3
	move.w	(a4),d4
	sub.w	(a2),d4
	move.w	2(a3),d5
	sub.w	2(a2),d5
	muls.w	d5,d4
	sub.l	d4,d3
	ble	fl_nodraw
fl_ok:	lsl.w	#3,d2
	lea	_ql3d_pat,a0
	adda.w	d2,a0			! a0 = patrones de este color
	cmp.w	#3,d1
	bne.b	fl_poly
	movea.l	a2,a1
	movea.l	a3,a2
	movea.l	a4,a3
	movea.l	a0,a4
	bsr	tri_core
	bra.b	fl_res
!   n >= 4: copia los puntos (x,y) a ql3d_pts y rellena
fl_poly:
	move.w	d1,d7			! n
	move.w	d1,d6
	subq.w	#1,d6
	lea	_ql3d_pts,a3
	movea.l	a3,a2
	movea.l	a6,a1
fl_cp:	moveq	#0,d3
	move.b	(a1)+,d3
	lsl.w	#3,d3
	move.l	0(a5,d3.w),(a2)+
	dbra	d6,fl_cp
	movea.l	a3,a1
	movea.l	a0,a4
	bsr	poly_core
	bra.b	fl_res
!   ----- punto -----
fl_pt:	moveq	#0,d3
	move.b	(a1),d3
	lsl.w	#3,d3
	lea	_ql3d_proj,a5
	move.w	0(a5,d3.w),d0
	move.w	2(a5,d3.w),d1
	lea	_ql3d_s,a0
	cmp.w	S_W(a0),d0
	bcc.b	fl_nodraw		! x < 0 o x >= w (sin signo)
	cmp.w	S_H(a0),d1
	bcc.b	fl_nodraw
	and.w	#7,d2
	add.w	d2,d2
	lea	solid_tab(pc),a1
	move.w	0(a1,d2.w),d2
	bsr	plot_core
	moveq	#1,d0
	bra.b	fl_res
!   ----- linea -----
fl_ln:	moveq	#7,d4
	and.w	d2,d4
	add.w	d4,d4
	lea	solid_tab(pc),a0
	move.w	0(a0,d4.w),d4		! palabra de color
	lea	_ql3d_proj,a5
	moveq	#0,d3
	move.b	(a1)+,d3
	lsl.w	#3,d3
	move.w	0(a5,d3.w),d0
	move.w	2(a5,d3.w),d1
	moveq	#0,d3
	move.b	(a1),d3
	lsl.w	#3,d3
	move.w	0(a5,d3.w),d2
	move.w	2(a5,d3.w),d3
	bsr	line_core
	bra.b	fl_res
fl_nodraw:
	moveq	#0,d0
fl_res:	move.w	FA_B(a7),d1
	btst	#5,d1
	bne.b	fl_dep
	move.w	d0,FA_PREV(a7)
fl_dep:	add.w	d0,FA_DRAWN(a7)
	bra	fl_loop
fl_done:
	moveq	#0,d0
	move.w	FA_DRAWN(a7),d0
	lea	FA_SIZE(a7),a7
	movem.l	(a7)+,d2-d7/a2-a6
	rts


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


! ============================================================================
!  MALLA DE ALAMBRE
! ============================================================================
	.globl	_ql3d_wire

!  Marco de wire (desde a7)
WR_P		equ	0		! puntero a la cara actual (l)
WR_IDX		equ	4		! indices de la cara (l)
WR_COLW		equ	8		! palabra de 4 pixeles del color (w)
WR_N		equ	10		! n (w)
WR_K		equ	12		! arista actual (w)
WR_B		equ	14		! flags (w)
WR_SIZE		equ	16

!  void ql3d_wire(const u8 *model, i16 colour): aristas de las caras frontales del ultimo ql3d_xform
!    (las dobles caras y las lineas siempre; los puntos se pintan). Color solido (colour & 7), el de las caras se ignora.
	.align	2
_ql3d_wire:
	movem.l	d2-d7/a2-a6,-(a7)
	lea	-WR_SIZE(a7),a7
	movea.l	WR_SIZE+48(a7),a0
	move.w	WR_SIZE+52(a7),d0
	and.w	#7,d0
	add.w	d0,d0
	lea	solid_tab(pc),a1
	move.w	0(a1,d0.w),WR_COLW(a7)
	moveq	#0,d0
	move.b	(a0),d0
	move.w	d0,d1
	add.w	d0,d0
	add.w	d1,d0
	lea	6(a0,d0.w),a0
	move.l	a0,WR_P(a7)
wr_loop:
	movea.l	WR_P(a7),a0
	moveq	#0,d0
	move.b	(a0)+,d0
	beq	wr_done
	move.w	d0,WR_B(a7)
	moveq	#15,d1
	and.w	d0,d1
	move.w	d1,WR_N(a7)
	addq.l	#1,a0			! color de la cara (no se usa)
	btst	#6,d0
	beq.b	wr_na
	addq.l	#1,a0
wr_na:	move.l	a0,WR_IDX(a7)
	adda.w	d1,a0
	move.l	a0,WR_P(a7)
	tst.w	d1
	beq.b	wr_loop
	cmp.w	#1,d1
	beq	wr_pt
	cmp.w	#3,d1
	blt.b	wr_lines		! n = 2: una linea
	btst	#4,d0
	bne.b	wr_lines		! doble cara: sin descarte
!   orientacion de los tres primeros puntos
	movea.l	WR_IDX(a7),a1
	lea	_ql3d_proj,a5
	moveq	#0,d3
	move.b	(a1)+,d3
	lsl.w	#3,d3
	lea	0(a5,d3.w),a2
	moveq	#0,d3
	move.b	(a1)+,d3
	lsl.w	#3,d3
	lea	0(a5,d3.w),a3
	moveq	#0,d3
	move.b	(a1),d3
	lsl.w	#3,d3
	lea	0(a5,d3.w),a4
	move.w	(a3),d3
	sub.w	(a2),d3
	move.w	2(a4),d4
	sub.w	2(a2),d4
	muls.w	d4,d3
	move.w	(a4),d4
	sub.w	(a2),d4
	move.w	2(a3),d5
	sub.w	2(a2),d5
	muls.w	d5,d4
	sub.l	d4,d3
	ble	wr_loop
!   aristas k = 0..n-1 (n = 2: solo la 0)
wr_lines:
	clr.w	WR_K(a7)
wr_k:	move.w	WR_N(a7),d0
	move.w	WR_K(a7),d1
	cmp.w	#2,d0
	bne.b	wr_k1
	cmp.w	#1,d1
	bge	wr_loop
wr_k1:	cmp.w	d0,d1
	bge	wr_loop
	movea.l	WR_IDX(a7),a1
	lea	_ql3d_proj,a5
	moveq	#0,d2
	move.b	0(a1,d1.w),d2		! a
	addq.w	#1,d1
	cmp.w	d0,d1
	bne.b	wr_k2
	moveq	#0,d1			! la ultima arista vuelve al primer vertice
wr_k2:	moveq	#0,d3
	move.b	0(a1,d1.w),d3		! c2
	lsl.w	#3,d2
	lsl.w	#3,d3
	move.w	0(a5,d2.w),d0
	move.w	2(a5,d2.w),d1
	move.w	0(a5,d3.w),d2
	move.w	2(a5,d3.w),d3
	move.w	WR_COLW(a7),d4
	bsr	line_core
	addq.w	#1,WR_K(a7)
	bra.b	wr_k
!   punto
wr_pt:	movea.l	WR_IDX(a7),a1
	moveq	#0,d3
	move.b	(a1),d3
	lsl.w	#3,d3
	lea	_ql3d_proj,a5
	move.w	0(a5,d3.w),d0
	move.w	2(a5,d3.w),d1
	lea	_ql3d_s,a0
	cmp.w	S_W(a0),d0
	bcc	wr_loop
	cmp.w	S_H(a0),d1
	bcc	wr_loop
	move.w	WR_COLW(a7),d2
	bsr	plot_core
	bra	wr_loop
wr_done:
	lea	WR_SIZE(a7),a7
	movem.l	(a7)+,d2-d7/a2-a6
	rts

