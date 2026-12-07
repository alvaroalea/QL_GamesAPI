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
