/* qlmouse.c -- entrada del raton: lectura del hardware (QIMSI, QIMI, mICE, Thor, teclado), posicion, botones, rueda y doble clic.
 * Ver include/qlmouse.h. Los drivers vienen de QL_Mac/src/drivers/m_*.c (QIMSI verificado en QL real; QIMI, Thor y mICE en sQLux) y la
 * emulacion por teclado de QL_Heroquest / QL_Elite (KEYROW por IPC). Dos capas:
 *   - hw_poll(): lee el hardware y ACUMULA (cuentas, contadores de pulsar/soltar, rueda). Puede ejecutarse en una interrupcion de 50 Hz.
 *     Es la unica que escribe esas variables (una bandera hw_busy evita que entre a la vez desde el bucle y desde la interrupcion).
 *   - qmo_update(): solo en el bucle principal. Convierte lo acumulado en posicion (escala, limites), flancos y doble clic. Lee el
 *     teclado (KEYROW es una llamada al sistema: no se puede en una interrupcion).
 * Las variables que escribe la interrupcion se leen con "ultimo entregado" (cuenta - ya_entregada): una lectura de un long es una
 * sola instruccion del 68000 y no se parte con la interrupcion; no hace falta cortar interrupciones. */
#include <stdlib.h>
#include "qlmouse_int.h"

/* ---- direcciones de hardware ---- */
#define QS_COD  0xFEDDL         /* QIMSI: byte */
#define QS_ACK  0xFEDEL         /* leerlo lo da por recibido */
#define QS_EST  0xFEDFL         /* estado: bit 0 = hay byte, bit 4 = raton con rueda */
#define QI_BTN  0x1BF9CL        /* QIMI: botones (0 = pulsado) */
#define QI_MOV  0x1BFBCL
#define QI_ACK  0x1BFBEL
#define QI_ID   0x80001EL       /* QLiont / Next QL: palabra de identidad */
#define QI_SET  0x800060L
#define PIA_DA  0xFE040L        /* Thor */
#define PIA_CA  0xFE044L
#define ICE_PORT 0xFFFEL        /* mICE */
#define QS_MAXB 48              /* bytes de la QIMSI por llamada como mucho */

/* ---- estado ---- */
static int dev = QMO_NONE;
static int scrw = 256, scrh = 256;
static qmo_u32 opts;
static int atexit_set, irq_up, irq_hw, ext_clock;   /* irq_up: tarea de 50 Hz enlazada; irq_hw: ademas lee el hardware */
static volatile long tm;                /* tiempo en ticks */

/* capa de hardware */
static volatile int hw_busy;
static volatile long hw_cx, hw_cy;      /* cuentas acumuladas (+ = derecha / abajo) */
static volatile long hw_pcnt[3], hw_rcnt[3];    /* pulsaciones y soltadas contadas por boton */
static volatile long hw_pt0[3], hw_pt1[3];      /* instante (tick) de las dos ultimas pulsaciones de cada boton: el doble clic no depende de lo lento que sea el bucle */
static volatile int hw_btn;             /* botones pulsados en la ultima lectura */
static volatile long hw_wheel;          /* muescas acumuladas (+ = arriba) */

/* QIMSI */
static int qs_n, qs_len, qs_stale, qs_got;
static qmo_u8 qs_pk[4];
static volatile qmo_u8 trash;
/* mICE */
static long ice_quiet = 300, ice_max = 6000;
static int ice_px, ice_py, ice_dirx = 1, ice_diry = 1, ice_moving;
static const signed char gray2ph[4] = { 0, 1, 3, 2 };
/* teclado */
static int kb_step0 = 1, kb_accel = 6, kb_max = 6, kb_hx, kb_hy;
static long kb_last = -1;               /* tick de la ultima lectura del teclado (se lee a 50 Hz como mucho) */

/* parte del main */
static long u_cx, u_cy, u_wheel;                /* ya entregado a la posicion */
static long seen_p[3], seen_r[3];
static int pos_x, pos_y, bx0, by0, bx1 = 255, by1 = 255;
static int sp_num = 1, sp_den = 1;
static long acc_x, acc_y;
static int rep_dx, rep_dy, rep_pressed, rep_released, rep_dclick, rep_wheel, rep_px, rep_py;
static int dc_ticks = 30, dc_dist = 4;
static long dc_t[3];
static int dc_x[3], dc_y[3], dc_armed[3];

static const char *const dev_names[QMO_NDEV] = { "ninguno", "QIMSI", "QIMI", "mICE", "Thor", "Cursores", "StarMouse" };

const char *qmo_name(int d) { return (d >= 0 && d < QMO_NDEV) ? dev_names[d] : "?"; }
int qmo_device(void) { return dev; }
void qmo_set_options(qmo_u32 o) { opts = o; }
long qmo_time(void) { return tm; }
void qmo_tick(void) { tm++; ext_clock = 1; }

/* ---- botones: contar flancos ---- */
static void hw_set_buttons(int b)
{
    int ch = b ^ hw_btn, i;

    if (!ch) return;
    for (i = 0; i < 3; i++)
        if (ch & (1 << i)) {
            if (b & (1 << i)) { hw_pt0[i] = hw_pt1[i]; hw_pt1[i] = tm; hw_pcnt[i]++; } else hw_rcnt[i]++;
        }
    hw_btn = b;
}

/* ================================ QIMSI ================================ */
static int qimsi_probe(void)
{
    qmo_u8 e = QMO_RD(QS_EST);

    return (e & 0xE0) == 0 && (e & 0x10);       /* solo reconoce ratones con rueda: sin rueda no se distingue de un bus a 0 */
}

static void qimsi_drain(void)
{
    int nb = 0;

    while (nb < QS_MAXB) {
        qmo_u8 e = QMO_RD(QS_EST), b;

        if (!(e & 1)) break;
        b = QMO_RD(QS_COD);
        trash = QMO_RD(QS_ACK);
        nb++;
        qs_got = 1;
        if (qs_n == 0) {
            if (!(b & 8)) continue;             /* sin sincronia: descarta hasta una cabecera */
            qs_len = (e & 0x10) ? 4 : 3;
        }
        qs_pk[qs_n++] = b;
        if (qs_n < qs_len) continue;
        qs_n = 0;
        hw_cx += (long)(signed char)qs_pk[1];
        hw_cy -= (long)(signed char)qs_pk[2];   /* Y positiva = arriba en el raton */
        if (qs_len == 4) {
            int z = qs_pk[3] & 15;              /* IntelliMouse: 4 bits con signo (los ratones que mandan 8 bits dan lo mismo para +-1..7) */

            if (z & 8) z -= 16;
            hw_wheel -= z;                      /* PS/2: Z positivo = rueda hacia el usuario = abajo */
        }
        hw_set_buttons(qs_pk[0] & 7);
    }
}

/* ================================ QIMI ================================ */
static int board_id(void)
{
    qmo_u8 h = QMO_RD(QI_ID), l = QMO_RD(QI_ID + 1);

    return (h == 0x4C && l == 0x30) || (h == 0x4E && l >= 0x31 && l <= 0x33);   /* "L0" QLiont, "N1".."N3" core Next QL */
}

static void qimi_poll(void)
{
    long dx, dy;
    qmo_u8 b = QMO_RD(QI_BTN);
    int r;

    qmo_hw_ext_take(&dx, &dy);
    hw_cx += dx; hw_cy += dy;
    r = ((b & 0x20) ? 0 : QMO_B_LEFT) | ((b & 0x10) ? 0 : QMO_B_RIGHT);
    if ((opts & QMO_O_QIMI_MIDDLE) && !(b & 0x40)) r |= QMO_B_MIDDLE;
    hw_set_buttons(r);
}

/* ================================ Thor ================================ */
static int thor_probe(void)
{
    int ok;

    QMO_WR(PIA_CA, 0x00);                       /* control A = 0: se ve el registro de direccion */
    QMO_WR(PIA_DA, 0x55);
    QMO_WR(PIA_CA, 0x00);
    ok = QMO_RD(PIA_DA) == 0x55;
    QMO_WR(PIA_DA, 0xAA);
    QMO_WR(PIA_CA, 0x00);
    ok = ok && QMO_RD(PIA_DA) == 0xAA;
    QMO_WR(PIA_DA, 0x00);                       /* todo entradas */
    return ok;
}

static void thor_poll(void)
{
    long dx, dy;
    qmo_u8 pa;
    int r;

    qmo_hw_ext_take(&dx, &dy);
    hw_cx += dx; hw_cy += dy;
    if (!(QMO_RD(PIA_CA) & 0xC0)) pa = QMO_RD(PIA_DA);  /* botones (con banderas pendientes se usa lo que dejo la interrupcion) */
    else pa = (qmo_u8)qmo_hw_ext_pa();
    r = ((pa & 0x08) ? 0 : QMO_B_LEFT) | ((pa & 0x10) ? 0 : QMO_B_RIGHT) | ((pa & 0x20) ? 0 : QMO_B_MIDDLE);
    hw_set_buttons(r);
}

/* ================================ mICE ================================ */
static int ice_probe(void)
{
    int i;

    if (QMO_RD(0xC000L) != 0x4A || QMO_RD(0xC001L) != 0xFB || QMO_RD(0xC002L) != 0x00 || QMO_RD(0xC003L) != 0x01) return 0;
    for (i = 10; i < 40; i++)
        if (QMO_RD(0xC000L + i) == 'I' && QMO_RD(0xC001L + i) == 'C' && QMO_RD(0xC002L + i) == 'E') return 1;
    return 0;
}

static int ice_phase_x(qmo_u8 v) { return gray2ph[((v >> 4) & 1) | ((v >> 6) & 2)]; }
static int ice_phase_y(qmo_u8 v) { return gray2ph[((v >> 5) & 1) | ((v >> 5) & 2)]; }

/* pasos entre dos fases. Muestras seguidas (gap = 0): 1 = adelante, 3 = uno atras, 2 = dos en el sentido de antes. Primera muestra
 * tras un hueco: la fase pudo avanzar varios pasos; se suponen 1..3 en el sentido que llevaba (inercia) */
static int ice_step(int from, int to, int *dir, int gap)
{
    int d = (to - from) & 3;

    if (!d) return 0;
    if (gap) return *dir > 0 ? d : d - 4;
    if (d == 1) { *dir = 1; return 1; }
    if (d == 3) { *dir = -1; return -1; }
    return 2 * *dir;
}

static void ice_poll(int in_irq)
{
    long quiet = 0, n = 0, maxn = in_irq ? ice_max / 4 : ice_max, qn = ice_quiet;
    int x = 0, y = 0, nx, ny, r;
    qmo_u8 v = 0;

    if (in_irq && qn > maxn) qn = maxn;
    while (n++ < maxn && quiet < qn) {
        v = QMO_RD(ICE_PORT);
        nx = ice_phase_x(v); ny = ice_phase_y(v);
        if (nx == ice_px && ny == ice_py) {
            if (n == 1 && !x && !y) break;      /* quieto: una sola lectura */
            quiet++;
            continue;
        }
        quiet = 0;
        x += ice_step(ice_px, nx, &ice_dirx, n == 1 && ice_moving); ice_px = nx;    /* inercia solo si venia moviendose */
        y += ice_step(ice_py, ny, &ice_diry, n == 1 && ice_moving); ice_py = ny;
    }
    ice_moving = x || y;
    if (opts & QMO_O_MICE_INVX) x = -x;
    if (opts & QMO_O_MICE_INVY) y = -y;
    hw_cx += x; hw_cy += y;
    if (opts & QMO_O_MICE_INVBTN) v = (qmo_u8)~v;
    r = (v & 1) ? QMO_B_LEFT : 0;
    if (v & 2) r |= QMO_B_RIGHT;
    if ((opts & QMO_O_MICE_MIDDLE) && (v & 4)) r |= QMO_B_MIDDLE;
    hw_set_buttons(r);
}

void qmo_mice_tune(long quiet, long maxn)
{
    if (quiet > 0) ice_quiet = quiet;
    if (maxn > 0) ice_max = maxn;
}

int qmo_mice_calibrate(void)
{
    long t0 = tm, t, n = 0;
    volatile qmo_u8 v;

    while ((t = tm) == t0) if (++n > 200000L) return -1;        /* sin reloj */
    n = 0;
    while (tm == t) { v = QMO_RD(ICE_PORT); (void)v; if (++n > 200000L) break; }
    if (n > 50) { ice_quiet = n / 5; ice_max = n; }             /* 4 ms sin cambios acaban la rafaga; 20 ms como mucho */
    return 0;
}

/* ================================ teclado ================================ */
/* Filas de KEYROW (QL): fila 0: F4 b0, F1 b1, 5 b2, F2 b3, F3 b4, F5 b5; fila 1: ENTER b0, izq b1, arr b2, ESC b3, der b4, \ b5, ESPACIO b6, abj b7.
 * Joystick 1 (CTL1) = cursores + espacio; joystick 2 (CTL2) = F1 izq., F2 abajo, F3 der., F4 arriba, F5 disparo. */
static int kb_axis(int dir, int *hold)
{
    int step;

    if (!dir) { *hold = 0; return 0; }
    step = kb_step0 + (kb_accel > 0 ? *hold / kb_accel : 0);
    if (step > kb_max) step = kb_max;
    if (*hold < 30000) (*hold)++;
    return dir * step;
}

static void kbd_poll(void)
{
    long r1, r0 = 0, nt = tm - kb_last;
    int l, r, u, d, b = 0, mx = 0, my = 0;

    if (kb_last >= 0 && nt <= 0) return;        /* a lo sumo una lectura por tick: KEYROW es lento y la velocidad no depende de los fotogramas */
    if (kb_last < 0 || nt > 4) nt = 1;
    kb_last = tm;
    r1 = qmo_hw_keyrow(1);
    if (r1 < 0) r1 = 0;
    if (dev == QMO_CURSORS) {
        l = (r1 & 0x02) != 0; r = (r1 & 0x10) != 0; u = (r1 & 0x04) != 0; d = (r1 & 0x80) != 0;
        if (r1 & 0x40) b |= QMO_B_LEFT;
    } else {
        r0 = qmo_hw_keyrow(0);
        if (r0 < 0) r0 = 0;
        l = (r0 & 0x02) != 0; d = (r0 & 0x08) != 0; r = (r0 & 0x10) != 0; u = (r0 & 0x01) != 0;
        if (r0 & 0x20) b |= QMO_B_LEFT;
    }
    if (r1 & 0x01) b |= QMO_B_RIGHT;
    if ((opts & QMO_O_KB_MIDDLE) && (r1 & 0x20)) b |= QMO_B_MIDDLE;
    while (nt-- > 0) {
        mx += kb_axis(r - l, &kb_hx);
        my += kb_axis(d - u, &kb_hy);
    }
    hw_cx += mx; hw_cy += my;
    hw_set_buttons(b);
}

void qmo_kbd_config(int step0, int accel, int stepmax)
{
    if (step0 > 0) kb_step0 = step0;
    if (accel >= 0) kb_accel = accel;
    if (stepmax >= kb_step0) kb_max = stepmax;
}

/* ================================ lectura ================================ */
static void hw_poll(int in_irq)
{
    int tick_src = in_irq || !irq_hw;           /* quien llama a este ritmo (50 Hz o por fotograma) */

    if (hw_busy) return;
    hw_busy = 1;
    switch (dev) {
    case QMO_QIMSI:
        qs_got = 0;
        qimsi_drain();
        /* sin sincronia: un paquete a medias sin ningun byte nuevo en 3 lecturas seguidas se descarta */
        if (tick_src) {
            if (qs_n > 0 && !qs_got) { if (++qs_stale >= 3) { qs_n = 0; qs_stale = 0; } }
            else qs_stale = 0;
        }
        break;
    case QMO_QIMI: qimi_poll(); break;
    case QMO_THOR: thor_poll(); break;
    case QMO_MICE: ice_poll(in_irq); break;
    default: break;
    }
    hw_busy = 0;
}

static void irq_tick(void)
{
    tm++;
    if (irq_hw) hw_poll(1);
}

static int irq_start(int hw)
{
    if (dev == QMO_NONE) return -1;
    irq_hw = hw;
    if (!irq_up) {
        qmo_hw_poll_on(irq_tick);
        irq_up = 1;
    }
    return 0;
}

int qmo_irq_on(void) { return irq_start(1); }
int qmo_clock_on(void) { return irq_start(0); }

void qmo_irq_off(void)
{
    if (irq_up) { qmo_hw_poll_off(); irq_up = 0; }
    irq_hw = 0;
}

static int is_kbd(void) { return dev == QMO_CURSORS || dev == QMO_STARMOUSE; }

static int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

void qmo_update(void)
{
    long cx, cy, ddx, ddy, mv, w;
    int i, k, ox, oy;

    if (dev == QMO_NONE) return;
    if (!irq_up && !ext_clock) tm++;
    if (is_kbd()) kbd_poll();

    cx = hw_cx; cy = hw_cy;
    ddx = cx - u_cx; ddy = cy - u_cy;
    u_cx = cx; u_cy = cy;
    ox = pos_x; oy = pos_y;
    acc_x += ddx * sp_num;
    mv = acc_x >= 0 ? acc_x / sp_den : -((-acc_x) / sp_den);
    acc_x -= mv * sp_den;
    pos_x = clampi(pos_x + (int)mv, bx0, bx1);
    acc_y += ddy * sp_num;
    mv = acc_y >= 0 ? acc_y / sp_den : -((-acc_y) / sp_den);
    acc_y -= mv * sp_den;
    pos_y = clampi(pos_y + (int)mv, by0, by1);
    if (pos_x == bx0 || pos_x == bx1) acc_x = 0;        /* sin acumular contra el borde */
    if (pos_y == by0 || pos_y == by1) acc_y = 0;
    rep_dx += pos_x - ox; rep_dy += pos_y - oy;

    for (i = 0; i < 3; i++) {
        long p = hw_pcnt[i], r = hw_rcnt[i], np = p - seen_p[i], nr = r - seen_r[i];
        int bit = 1 << i;

        seen_p[i] = p; seen_r[i] = r;
        if (nr > 0) rep_released |= bit;
        if (np > 0) {
            if (np > 4) np = 4;
            rep_pressed |= bit;
            rep_px = pos_x; rep_py = pos_y;
            for (k = (int)np - 1; k >= 0; k--) {
                long tk = (k == 0) ? hw_pt1[i] : hw_pt0[i];     /* la ultima pulsacion, y la anterior (las mas viejas se aproximan por ella) */
                int ddx2 = pos_x - dc_x[i], ddy2 = pos_y - dc_y[i];

                if (ddx2 < 0) ddx2 = -ddx2;
                if (ddy2 < 0) ddy2 = -ddy2;
                if (dc_armed[i] && tk - dc_t[i] <= dc_ticks && ddx2 <= dc_dist && ddy2 <= dc_dist) {
                    rep_dclick |= bit;
                    dc_armed[i] = 0;
                } else {
                    dc_armed[i] = 1; dc_t[i] = tk; dc_x[i] = pos_x; dc_y[i] = pos_y;
                }
            }
        }
    }
    w = hw_wheel;
    rep_wheel += (int)(w - u_wheel);
    u_wheel = w;
}

void qmo_poll(void)
{
    if (dev == QMO_NONE) return;
    if (!irq_hw) hw_poll(0);
    qmo_update();
}

/* ================================ consulta ================================ */
int qmo_x(void) { return pos_x; }
int qmo_y(void) { return pos_y; }
int qmo_buttons(void) { return hw_btn; }
int qmo_pressed(void) { int r = rep_pressed; rep_pressed = 0; return r; }
int qmo_released(void) { int r = rep_released; rep_released = 0; return r; }
int qmo_dclick(void) { int r = rep_dclick; rep_dclick = 0; return r; }
int qmo_wheel(void) { int r = rep_wheel; rep_wheel = 0; return r; }

void qmo_get(qmo_state_t *s)
{
    s->x = pos_x; s->y = pos_y;
    s->dx = rep_dx; s->dy = rep_dy; rep_dx = rep_dy = 0;
    s->buttons = hw_btn;
    s->pressed = rep_pressed; rep_pressed = 0;
    s->released = rep_released; rep_released = 0;
    s->dclick = rep_dclick; rep_dclick = 0;
    s->wheel = rep_wheel; rep_wheel = 0;
    s->px = rep_px; s->py = rep_py;
}

void qmo_set_bounds(int x0, int y0, int x1, int y1)
{
    if (x1 < x0 || y1 < y0) return;
    bx0 = x0; by0 = y0; bx1 = x1; by1 = y1;
    pos_x = clampi(pos_x, bx0, bx1);
    pos_y = clampi(pos_y, by0, by1);
}

void qmo_set_pos(int x, int y)
{
    pos_x = clampi(x, bx0, bx1);
    pos_y = clampi(y, by0, by1);
    acc_x = acc_y = 0;
}

void qmo_set_speed(int num, int den)
{
    if (num > 0 && den > 0) { sp_num = num; sp_den = den; acc_x = acc_y = 0; }
}

void qmo_set_dclick(int ticks, int dist)
{
    if (ticks >= 0) dc_ticks = ticks;
    if (dist >= 0) dc_dist = dist;
}

/* ================================ presencia e inicio ================================ */
int qmo_present(int d)
{
    switch (d) {
    case QMO_QIMSI: return qimsi_probe();
    case QMO_QIMI:  return board_id();
    case QMO_MICE:  return ice_probe();
    case QMO_THOR:  return thor_probe();
    case QMO_CURSORS:
    case QMO_STARMOUSE: return 1;
    default: return 0;
    }
}

int qmo_detect(void)
{
    if (qimsi_probe()) return QMO_QIMSI;
    if (ice_probe()) return QMO_MICE;
    if (board_id()) return QMO_QIMI;
    if ((opts & QMO_O_AUTO_THOR) && thor_probe()) return QMO_THOR;
    return QMO_NONE;
}

void qmo_shutdown(void)
{
    qmo_irq_off();
    if (dev == QMO_QIMI) qmo_hw_ext_off();
    if (dev == QMO_THOR) { QMO_WR(PIA_CA, 0x04); qmo_hw_ext_off(); }       /* sin interrupciones */
    qmo_hide_all();
    dev = QMO_NONE;
}

int qmo_init(int d, int mode)
{
    int i;

    if (dev != QMO_NONE) qmo_shutdown();
    if (mode != QMO_MODE4 && mode != QMO_MODE8) return -1;
    if (d == QMO_AUTO) {
        d = qmo_detect();
        if (d == QMO_NONE) d = QMO_CURSORS;
    }
    if (d < QMO_QIMSI || d >= QMO_NDEV) return -1;

    scrw = (mode == QMO_MODE4) ? 512 : 256; scrh = 256;
    qmo_ptr_setup(mode);
    hw_busy = 0; hw_cx = hw_cy = u_cx = u_cy = 0; hw_wheel = u_wheel = 0; hw_btn = 0;
    acc_x = acc_y = 0;
    for (i = 0; i < 3; i++) { hw_pt0[i] = hw_pt1[i] = 0; hw_pcnt[i] = hw_rcnt[i] = seen_p[i] = seen_r[i] = 0; dc_armed[i] = 0; dc_t[i] = 0; dc_x[i] = dc_y[i] = 0; }
    rep_dx = rep_dy = rep_pressed = rep_released = rep_dclick = rep_wheel = 0;
    bx0 = 0; by0 = 0; bx1 = scrw - 1; by1 = scrh - 1;
    pos_x = scrw / 2; pos_y = scrh / 2;
    rep_px = pos_x; rep_py = pos_y;
    qs_n = 0; qs_stale = 0; qs_got = 0;
    kb_hx = kb_hy = 0; kb_last = -1;
    irq_up = 0; irq_hw = 0; ext_clock = 0; tm = 0;

    switch (d) {
    case QMO_QIMI:
        if ((opts & QMO_O_QLION_ENABLE) && board_id()) QMO_WR(QI_SET, 4);
        qmo_hw_ext_on(QMO_EXT_QIMI);
        trash = QMO_RD(QI_ACK);                 /* arma la primera interrupcion */
        break;
    case QMO_THOR:
        QMO_WR(PIA_CA, 0x00);
        QMO_WR(PIA_DA, 0x00);                   /* puerto A entero de entrada */
        qmo_hw_ext_on(QMO_EXT_THOR);
        QMO_WR(PIA_CA, 0x0D);                   /* datos; CA1 y CA2 con interrupcion */
        trash = QMO_RD(PIA_DA);
        break;
    case QMO_MICE: {
        qmo_u8 v = QMO_RD(ICE_PORT);

        ice_px = ice_phase_x(v); ice_py = ice_phase_y(v);
        ice_dirx = ice_diry = 1; ice_moving = 0;
        break;
    }
    default: break;
    }
    dev = d;
    if (!atexit_set) { atexit(qmo_shutdown); atexit_set = 1; }
    return d;
}
