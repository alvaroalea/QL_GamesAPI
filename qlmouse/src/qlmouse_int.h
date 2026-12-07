/* qlmouse_int.h -- interno de qlmouse (no incluir desde los programas): capa de hardware (ensamblador en el QL, C en el PC) y acceso a E/S. */
#ifndef QLMOUSE_INT_H
#define QLMOUSE_INT_H
#include "qlmouse.h"

#ifdef PLAT_QL
#define QMO_RD(a)    (*(volatile qmo_u8 *)(a))
#define QMO_WR(a, v) (*(volatile qmo_u8 *)(a) = (qmo_u8)(v))
#else
#define QMO_RD(a)    (qmo_sim_read((long)(a)))
#define QMO_WR(a, v) (qmo_sim_write((long)(a), (qmo_u8)(v)))
#endif

/* tarea de 50 Hz (MT.LPOLL): fn se llama en supervisor con pila propia y todos los registros guardados */
void qmo_hw_poll_on(void (*fn)(void));
void qmo_hw_poll_off(void);
/* interrupcion externa (MT.LXINT): kind 1 = QIMI (cuenta pasos), 2 = Thor (cuenta pasos y guarda el puerto A). Cuentas + = derecha / abajo */
#define QMO_EXT_QIMI 1
#define QMO_EXT_THOR 2
void qmo_hw_ext_on(long kind);
void qmo_hw_ext_off(void);
void qmo_hw_ext_take(long *dx, long *dy);       /* entrega las cuentas acumuladas y las resta */
long qmo_hw_ext_pa(void);                       /* Thor: ultimo valor leido del puerto A */
/* KEYROW por IPC: bits de la fila (0..7) o -1 si falla */
long qmo_hw_keyrow(long row);
/* Minerva: MT.INF (variables del sistema) y cambio de pagina */
long qmo_hw_sysvars(void);
void qmo_hw_page(long page, long sv);

/* puntero (qlmouse_ptr.c) */
void qmo_ptr_setup(int mode);                   /* Modo 4/8: al iniciar */
#endif
