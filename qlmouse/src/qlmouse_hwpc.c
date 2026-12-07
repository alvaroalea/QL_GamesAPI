/* qlmouse_hwpc.c -- capa de hardware SIMULADA para el PC (sustituye a qlmouse_hw.s). La logica de las rutinas de interrupcion
 * es la misma que la del ensamblador: las pruebas llaman a qmo_sim_qimi_irq() / qmo_sim_thor_irq() como lo haria el sistema. */
#ifndef PLAT_QL
#include "qlmouse_int.h"

static qmo_u8 sim_rd_def(long a) { (void)a; return 0; }
static void sim_wr_def(long a, qmo_u8 v) { (void)a; (void)v; }
static int sim_key_def(int r) { (void)r; return 0; }

qmo_u8 (*qmo_sim_read)(long addr) = sim_rd_def;
void   (*qmo_sim_write)(long addr, qmo_u8 v) = sim_wr_def;
int    (*qmo_sim_keyrow)(int row) = sim_key_def;
int    qmo_sim_dual = 0;
int    qmo_sim_page = 0;

static void (*poll_fn)(void);
static int ext_kind;
static long ext_dx, ext_dy;
static qmo_u8 ext_pa;

void qmo_hw_poll_on(void (*fn)(void)) { poll_fn = fn; }
void qmo_hw_poll_off(void) { poll_fn = 0; }
void qmo_hw_ext_on(long kind) { ext_kind = (int)kind; ext_dx = ext_dy = 0; }
void qmo_hw_ext_off(void) { ext_kind = 0; }

void qmo_hw_ext_take(long *dx, long *dy)
{
    *dx = ext_dx; ext_dx -= *dx;
    *dy = ext_dy; ext_dy -= *dy;
}

long qmo_hw_ext_pa(void) { return ext_pa; }

long qmo_hw_keyrow(long row)
{
    int r = qmo_sim_keyrow((int)row);

    return r < 0 ? -1L : (long)(r & 0xFF);
}

long qmo_hw_sysvars(void) { return qmo_sim_dual ? 0x30000L : 0x28000L; }
void qmo_hw_page(long page, long sv) { (void)sv; qmo_sim_page = (int)page; }

void qmo_sim_qimi_irq(void)
{
    qmo_u8 m;

    if (ext_kind != QMO_EXT_QIMI) return;
    m = QMO_RD(0x1BFBCL);
    if (m & 0x04) ext_dx += (m & 0x10) ? 1 : -1;
    if (m & 0x20) ext_dy += (m & 0x01) ? -1 : 1;
    (void)QMO_RD(0x1BFBEL);
}

void qmo_sim_thor_irq(void)
{
    qmo_u8 c, pa;

    if (ext_kind != QMO_EXT_THOR) return;
    c = QMO_RD(0xFE044L);
    if (!(c & 0xC0)) return;                    /* no es nuestra */
    pa = QMO_RD(0xFE040L);                      /* leer el puerto A borra las banderas */
    ext_pa = pa;
    if (c & 0x80) ext_dx += (pa & 0x40) ? -1 : 1;
    if (c & 0x40) ext_dy += (pa & 0x80) ? 1 : -1;
}

void qmo_sim_tick_irq(void) { if (poll_fn) poll_fn(); }
int  qmo_sim_ext_installed(void) { return ext_kind != 0; }
int  qmo_sim_poll_installed(void) { return poll_fn != 0; }
#endif
