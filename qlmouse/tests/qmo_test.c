/* qmo_test.c -- pruebas de qlmouse en PC con el hardware simulado (QIMSI, QIMI, Thor, mICE, KEYROW, Minerva).
 *   make test
 * El dibujo del puntero se comprueba contra un oraculo independiente (pixel a pixel con el formato de pantalla del QL) en Modo 4 y 8. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "qlmouse.h"

static int nchk, nfail;
#define CHECK(c, msg) do { nchk++; if (!(c)) { nfail++; printf("FALLA: %s (linea %d)\n", msg, __LINE__); } } while (0)
#define CHECKI(a, b, msg) do { long a_ = (long)(a), b_ = (long)(b); nchk++; if (a_ != b_) { nfail++; printf("FALLA: %s: %ld != %ld (linea %d)\n", msg, a_, b_, __LINE__); } } while (0)

/* ---------------- hardware simulado ---------------- */
static unsigned char qs_q[256]; static int qs_h, qs_t, qs_wheel = 1, qs_present = 1;      /* QIMSI */
static unsigned char qi_mov, qi_btn = 0x30, qi_id_h, qi_id_l;              /* QIMI (btn: 1 = suelto) */
static unsigned char pia_da, pia_ca, pia_pa = 0xFF, pia_flags;             /* Thor: pia_pa = lo que ve el puerto A */
static int thor_present;
static unsigned char ice_v; static int ice_rom;                           /* mICE */
static unsigned char ice_script[2048]; static int ice_n, ice_i;
static int keyrows[8];
static unsigned char rom[64];

static void qs_push(int b) { qs_q[qs_t++ & 255] = (unsigned char)b; }
static void qs_packet(int btn, int dx, int dy, int z, int wheel)
{
    qs_push(0x08 | (btn & 7) | (dx < 0 ? 0x10 : 0) | (dy < 0 ? 0x20 : 0));
    qs_push(dx & 255); qs_push(dy & 255);
    if (wheel) qs_push(z & 255);
}

static unsigned char sim_rd(long a)
{
    switch (a) {
    case 0xFEDF: if (!qs_present) return 0xE0; return (unsigned char)((qs_h != qs_t ? 1 : 0) | (qs_wheel ? 0x10 : 0));
    case 0xFEDD: return qs_h != qs_t ? qs_q[qs_h & 255] : 0;
    case 0xFEDE: if (qs_h != qs_t) qs_h++; return 0;
    case 0x1BF9C: return qi_btn;
    case 0x1BFBC: return qi_mov;
    case 0x1BFBE: return 0;
    case 0x80001E: return qi_id_h;
    case 0x80001F: return qi_id_l;
    case 0xFE040: if (!thor_present) return 0xFF; if (pia_ca & 4) { pia_flags = 0; return pia_pa; } return pia_da;
    case 0xFE044: if (!thor_present) return 0xFF; return (unsigned char)(pia_ca | pia_flags);
    case 0xFFFE:
        if (ice_i < ice_n) ice_v = ice_script[ice_i++];
        return ice_v;
    default:
        if (a >= 0xC000 && a < 0xC040) return rom[a - 0xC000];
        return 0xFF;
    }
}
static void sim_wr(long a, unsigned char v)
{
    if (a == 0xFE040 && thor_present && !(pia_ca & 4)) pia_da = v;
    else if (a == 0xFE044 && thor_present) pia_ca = (unsigned char)(v & 0x3F);
}
static int sim_key(int row) { return keyrows[row & 7]; }

static void sim_reset(void)
{
    memset(qs_q, 0, sizeof qs_q); qs_h = qs_t = 0; qs_wheel = 1; qs_present = 1;
    qi_mov = 0; qi_btn = 0x30; qi_id_h = qi_id_l = 0xFF;
    pia_da = pia_ca = 0; pia_pa = 0xFF; pia_flags = 0; thor_present = 0;
    ice_v = 0; ice_rom = 0; ice_n = ice_i = 0; memset(rom, 0xFF, sizeof rom);
    memset(keyrows, 0, sizeof keyrows);
    qmo_sim_dual = 0; qmo_sim_page = 0;
    qmo_set_options(0);
}

static void qimi_step(int dx, int dy)       /* un paso por eje (como la interrupcion externa) */
{
    qi_mov = 0;
    if (dx) qi_mov |= (unsigned char)(0x04 | (dx > 0 ? 0x10 : 0));
    if (dy) qi_mov |= (unsigned char)(0x20 | (dy < 0 ? 0x01 : 0));
    qmo_sim_qimi_irq();
}

/* Thor: un paso en X o Y con su sentido; el puerto A lleva los botones en los bits 3..5 (0 = pulsado) */
static void thor_step(int dx, int dy)
{
    unsigned char pa = (unsigned char)(pia_pa & 0x3F);
    if (dx < 0) pa |= 0x40;
    if (dy > 0) pa |= 0x80;
    pia_pa = pa;
    pia_flags = (unsigned char)((dx ? 0x80 : 0) | (dy ? 0x40 : 0));
    qmo_sim_thor_irq();
}

/* ---------------- oraculo de pantalla ---------------- */
static unsigned char scr[2][0x8000];
static void pset(unsigned char *s, int mode, int x, int y, int col)
{
    unsigned char *e = s + (long)y * 128;
    if (mode == QMO_MODE8) {
        int w = x >> 2, k = x & 3, sh = 2 * (3 - k);
        unsigned char *p = e + w * 2;
        p[0] = (unsigned char)((p[0] & ~(3 << sh)) | ((col & 4) ? (2 << sh) : 0));
        p[1] = (unsigned char)((p[1] & ~(3 << sh)) | ((col & 2) ? (2 << sh) : 0) | ((col & 1) ? (1 << sh) : 0));
    } else {
        int w = x >> 3, b = 7 - (x & 7);
        unsigned char *p = e + w * 2;
        p[0] = (unsigned char)((p[0] & ~(1 << b)) | ((col & 4) ? (1 << b) : 0));
        p[1] = (unsigned char)((p[1] & ~(1 << b)) | ((col & 2) ? (1 << b) : 0));
    }
}
static void oracle(unsigned char *s, int mode, const qmo_cursor_t *c, int hx, int hy)
{
    int r, k, W = mode == QMO_MODE8 ? 256 : 512;
    for (r = 0; r < c->h; r++)
        for (k = 0; k < c->w; k++) {
            int x = hx - c->hx + k, y = hy - c->hy + r;
            if (!(c->mask[r] & (0x8000 >> k))) continue;
            if (x < 0 || y < 0 || x >= W || y >= 256) continue;
            pset(s, mode, x, y, (c->inkbits[r] & (0x8000 >> k)) ? c->ink : c->paper);
        }
}
static void randfill(unsigned char *s) { long i; for (i = 0; i < 0x8000; i++) s[i] = (unsigned char)(rand() >> 7); }

/* ---------------- pruebas ---------------- */
static void t_names_probe(void)
{
    printf("-- nombres, presencia y deteccion\n");
    sim_reset(); qs_present = 0;
    CHECK(!strcmp(qmo_name(QMO_QIMSI), "QIMSI") && !strcmp(qmo_name(QMO_STARMOUSE), "StarMouse") && !strcmp(qmo_name(99), "?"), "nombres");
    CHECKI(qmo_detect(), QMO_NONE, "sin hardware: ninguno");
    CHECK(qmo_present(QMO_CURSORS) && qmo_present(QMO_STARMOUSE), "teclado siempre presente");
    CHECK(!qmo_present(QMO_QIMSI) && !qmo_present(QMO_QIMI) && !qmo_present(QMO_MICE), "nada presente");
    qs_present = 1; qs_wheel = 1;
    CHECK(qmo_present(QMO_QIMSI), "QIMSI presente (estado con rueda)"); CHECKI(qmo_detect(), QMO_QIMSI, "detecta QIMSI");
    sim_reset(); qs_present = 0;
    qi_id_h = 0x4C; qi_id_l = 0x30; CHECK(qmo_present(QMO_QIMI), "QLiont: QIMI"); CHECKI(qmo_detect(), QMO_QIMI, "detecta QIMI");
    qi_id_h = 0x4E; qi_id_l = 0x32; CHECK(qmo_present(QMO_QIMI), "Next N2: QIMI");
    sim_reset(); qs_present = 0;
    rom[0] = 0x4A; rom[1] = 0xFB; rom[2] = 0; rom[3] = 1; memcpy(rom + 12, "mICE ICE v2", 11);
    CHECK(qmo_present(QMO_MICE), "mICE por la cabecera"); CHECKI(qmo_detect(), QMO_MICE, "detecta mICE");
    sim_reset(); qs_present = 0; thor_present = 1;
    CHECK(qmo_present(QMO_THOR), "Thor: el PIA guarda lo escrito");
    CHECKI(qmo_detect(), QMO_NONE, "AUTO no prueba el Thor por omision");
    qmo_set_options(QMO_O_AUTO_THOR); CHECKI(qmo_detect(), QMO_THOR, "con QMO_O_AUTO_THOR si");
    sim_reset(); qs_present = 0; CHECK(!qmo_present(QMO_THOR), "sin PIA no hay Thor");
    CHECKI(qmo_init(QMO_AUTO, QMO_MODE8), QMO_CURSORS, "AUTO sin hardware: cursores");
    qmo_shutdown();
    CHECKI(qmo_init(QMO_AUTO, 5), -1, "modo invalido");
    CHECKI(qmo_init(77, QMO_MODE8), -1, "tipo invalido");
}

static void t_qimsi(void)
{
    qmo_state_t s;
    int i;
    printf("-- QIMSI\n");
    sim_reset();
    CHECKI(qmo_init(QMO_QIMSI, QMO_MODE8), QMO_QIMSI, "init QIMSI");
    CHECKI(qmo_x(), 128, "empieza en el centro"); CHECKI(qmo_y(), 128, "centro y");
    qs_packet(0, 10, 5, 0, 1);                  /* Y positivo = arriba: y baja */
    qmo_poll();
    CHECKI(qmo_x(), 138, "x +10"); CHECKI(qmo_y(), 123, "y: arriba = menos");
    qs_packet(0, -20, -7, 0, 1);
    qmo_poll();
    CHECKI(qmo_x(), 118, "x -20"); CHECKI(qmo_y(), 130, "y +7");
    /* botones */
    qs_packet(QMO_B_LEFT, 0, 0, 0, 1); qmo_poll();
    CHECKI(qmo_buttons(), QMO_B_LEFT, "izquierdo pulsado");
    CHECKI(qmo_pressed(), QMO_B_LEFT, "flanco izquierdo"); CHECKI(qmo_pressed(), 0, "el flanco se consume");
    qs_packet(QMO_B_LEFT | QMO_B_RIGHT | QMO_B_MIDDLE, 0, 0, 0, 1); qmo_poll();
    CHECKI(qmo_buttons(), 7, "3 botones"); CHECKI(qmo_pressed(), QMO_B_RIGHT | QMO_B_MIDDLE, "flancos derecho y central");
    qs_packet(0, 0, 0, 0, 1); qmo_poll();
    CHECKI(qmo_buttons(), 0, "soltados"); CHECKI(qmo_released(), 7, "flancos de soltar");
    /* clic rapido: pulsar y soltar entre dos lecturas no se pierde */
    qs_packet(QMO_B_RIGHT, 0, 0, 0, 1); qs_packet(0, 0, 0, 0, 1); qmo_poll();
    CHECKI(qmo_buttons(), 0, "ya suelto"); CHECKI(qmo_pressed(), QMO_B_RIGHT, "clic rapido registrado"); CHECKI(qmo_released(), QMO_B_RIGHT, "y su soltar");
    /* rueda: Z positivo = hacia el usuario = abajo; nosotros: + = arriba */
    qs_packet(0, 0, 0, 0xFF, 1); qs_packet(0, 0, 0, 0xFF, 1); qs_packet(0, 0, 0, 0x01, 1); qmo_poll();
    CHECKI(qmo_wheel(), 1, "rueda: 2 arriba y 1 abajo = +1"); CHECKI(qmo_wheel(), 0, "rueda consumida");
    /* limites */
    qs_packet(0, 127, 0, 0, 1); for (i = 0; i < 4; i++) qs_packet(0, 127, 0, 0, 1);
    qmo_poll();
    CHECKI(qmo_x(), 255, "recorte derecho (Modo 8)");
    qs_packet(0, 0, 127, 0, 1); for (i = 0; i < 4; i++) qs_packet(0, 0, 127, 0, 1);
    qmo_poll();
    CHECKI(qmo_y(), 0, "recorte superior");
    /* paquete a medias + resincronizacion: bytes sueltos sin cabecera se descartan */
    qmo_set_pos(100, 100); qmo_get(&s);
    qs_push(0x00); qs_push(0x07);               /* basura sin bit 3: descartada */
    qs_packet(0, 3, 0, 0, 1);
    qmo_poll();
    CHECKI(qmo_x(), 103, "resincroniza tras basura");
    qs_push(0x08); qs_push(5);                  /* paquete a medias */
    qmo_poll(); CHECKI(qmo_x(), 103, "a medias: no se mueve");
    qs_push(0); qs_push(0); qmo_poll(); CHECKI(qmo_x(), 108, "se completa en la siguiente lectura");
    qs_push(0x08); qs_push(5);
    qmo_poll(); qmo_poll(); qmo_poll(); qmo_poll();   /* 1.a lee los bytes, luego 3 lecturas sin bytes: se descarta */
    qs_packet(0, 1, 0, 0, 1); qmo_poll();
    CHECKI(qmo_x(), 109, "paquete a medias descartado por tiempo");
    /* sin rueda: paquetes de 3 */
    qs_wheel = 0;
    qs_packet(0, 4, 0, 0, 0); qmo_poll();
    CHECKI(qmo_x(), 113, "paquetes de 3 bytes");
    /* qmo_get */
    qmo_get(&s);
    qs_wheel = 1; qs_packet(QMO_B_LEFT, 6, -2, 0, 1); qmo_poll();
    qmo_get(&s);
    CHECKI(s.dx, 6, "get.dx"); CHECKI(s.dy, 2, "get.dy"); CHECKI(s.pressed, 1, "get.pressed"); CHECKI(s.buttons, 1, "get.buttons");
    CHECKI(s.px, s.x, "posicion de la pulsacion");
    qmo_get(&s); CHECKI(s.dx, 0, "get consume el movimiento"); CHECKI(s.pressed, 0, "y los flancos");
    qmo_shutdown();
}

static void t_qimi_thor_ice(void)
{
    int i;
    printf("-- QIMI\n");
    sim_reset();
    CHECKI(qmo_init(QMO_QIMI, QMO_MODE8), QMO_QIMI, "init QIMI");
    CHECK(qmo_sim_ext_installed(), "interrupcion externa enlazada");
    for (i = 0; i < 12; i++) qimi_step(1, 0);
    for (i = 0; i < 4; i++) qimi_step(0, -1);   /* bit 0 = Y hacia arriba */
    for (i = 0; i < 3; i++) qimi_step(-1, 1);
    qmo_poll();
    CHECKI(qmo_x(), 128 + 12 - 3, "QIMI x"); CHECKI(qmo_y(), 128 - 4 + 3, "QIMI y");
    qi_btn = 0x30 & ~0x20; qmo_poll(); CHECKI(qmo_buttons(), QMO_B_LEFT, "QIMI izquierdo (bit 5, 0 = pulsado)");
    qi_btn = 0x30 & ~0x10; qmo_poll(); CHECKI(qmo_buttons(), QMO_B_RIGHT, "QIMI derecho (bit 4)");
    qi_btn = 0x30 | 0x40; qi_btn &= ~0x40; qmo_poll(); CHECKI(qmo_buttons() & QMO_B_MIDDLE, 0, "QIMI central: desactivado por omision");
    qmo_shutdown(); CHECK(!qmo_sim_ext_installed(), "shutdown quita la interrupcion externa");
    qmo_set_options(QMO_O_QIMI_MIDDLE);
    qmo_init(QMO_QIMI, QMO_MODE8); qi_btn = 0x30 & ~0x40; qmo_poll();
    CHECKI(qmo_buttons(), QMO_B_MIDDLE, "QIMI central con la opcion");
    qmo_shutdown();

    printf("-- Thor\n");
    sim_reset(); thor_present = 1;
    CHECKI(qmo_init(QMO_THOR, QMO_MODE4), QMO_THOR, "init Thor");
    CHECK(qmo_sim_ext_installed(), "ext enlazada"); CHECKI(qmo_x(), 256, "Modo 4: centro x = 256");
    for (i = 0; i < 9; i++) thor_step(1, 0);
    for (i = 0; i < 5; i++) thor_step(0, -1);
    for (i = 0; i < 2; i++) thor_step(-1, 1);
    qmo_poll();
    CHECKI(qmo_x(), 256 + 9 - 2, "Thor x"); CHECKI(qmo_y(), 128 - 5 + 2, "Thor y");
    pia_pa = 0xFF & ~0x08; pia_flags = 0; pia_ca |= 4; qmo_poll();
    CHECKI(qmo_buttons(), QMO_B_LEFT, "Thor izquierdo (PA3)");
    pia_pa = 0xFF & ~0x30; qmo_poll(); CHECKI(qmo_buttons(), QMO_B_RIGHT | QMO_B_MIDDLE, "Thor derecho (PA4) y central (PA5)");
    qmo_shutdown(); CHECK(!qmo_sim_ext_installed(), "ext quitada");

    printf("-- mICE\n");
    sim_reset();
    /* secuencia de cuadratura en X: fases (B A) 00 01 11 10; D4 = A, D7 = B. Y quieto en 00 */
    {
        static const int ph[4] = { 0x00, 0x10, 0x90, 0x80 };
        unsigned char *p = ice_script;
        ice_v = 0;
        for (i = 0; i < 40; i++) *p++ = (unsigned char)ph[(i + 1) & 3];                 /* 40 pasos adelante */
        for (i = 0; i < 10; i++) *p++ = (unsigned char)ph[(40 - i - 1) & 3];            /* 10 pasos atras */
        ice_n = (int)(p - ice_script);
    }
    qmo_mice_tune(5, 100);
    { int n = ice_n; ice_n = 0; CHECKI(qmo_init(QMO_MICE, QMO_MODE8), QMO_MICE, "init mICE"); ice_n = n; ice_i = 0; ice_v = 0; }
    qmo_poll();
    CHECKI(qmo_x(), 128 + 30, "mICE x neto = 40 - 10");
    CHECKI(qmo_y(), 128, "mICE y quieto");
    ice_script[0] = 0x01; ice_i = 0; ice_n = 1; qmo_poll();
    CHECKI(qmo_buttons(), QMO_B_LEFT, "mICE izquierdo (D0)");
    ice_script[0] = 0x02; ice_i = 0; qmo_poll(); CHECKI(qmo_buttons(), QMO_B_RIGHT, "mICE derecho (D1)");
    ice_script[0] = 0x04; ice_i = 0; qmo_poll(); CHECKI(qmo_buttons(), 0, "mICE central desactivado por omision");
    qmo_shutdown();
    qmo_set_options(QMO_O_MICE_MIDDLE | QMO_O_MICE_INVBTN);
    qmo_init(QMO_MICE, QMO_MODE8); ice_script[0] = (unsigned char)~0x04; ice_i = 0; ice_n = 1; qmo_poll();
    CHECKI(qmo_buttons(), QMO_B_MIDDLE, "mICE central + botones invertidos");
    qmo_shutdown();
}

static void t_keyboard(void)
{
    int i, x;
    printf("-- teclado: cursores y StarMouse\n");
    sim_reset();
    qmo_init(QMO_CURSORS, QMO_MODE8);
    qmo_kbd_config(1, 6, 6);
    keyrows[1] = 0x10;                          /* derecha */
    qmo_set_pos(10, 100);
    qmo_poll(); CHECKI(qmo_x(), 11, "cursores: 1 pixel la primera vez");
    for (i = 0; i < 5; i++) qmo_poll();
    CHECKI(qmo_x(), 11 + 5, "sigue a 1 px durante 'accel' lecturas");
    for (i = 0; i < 30; i++) qmo_poll();
    x = qmo_x();
    qmo_poll(); CHECKI(qmo_x() - x, 6, "velocidad maxima 6");
    keyrows[1] = 0; qmo_poll(); keyrows[1] = 0x10; x = qmo_x(); qmo_poll(); CHECKI(qmo_x() - x, 1, "al soltar vuelve a 1 px");
    keyrows[1] = 0x02 | 0x04; qmo_set_pos(100, 100); qmo_poll();
    CHECKI(qmo_x(), 99, "izquierda"); CHECKI(qmo_y(), 99, "arriba");
    keyrows[1] = 0x80; qmo_set_pos(100, 100); qmo_poll(); qmo_poll(); CHECKI(qmo_y(), 102, "abajo");
    keyrows[1] = 0x40; qmo_poll(); CHECKI(qmo_buttons(), QMO_B_LEFT, "espacio = izquierdo");
    keyrows[1] = 0x01; qmo_poll(); CHECKI(qmo_buttons(), QMO_B_RIGHT, "ENTER = derecho");
    keyrows[1] = 0x20; qmo_poll(); CHECKI(qmo_buttons(), 0, "\\ no es central por omision");
    /* con reloj propio: varias lecturas dentro del mismo tick no mueven mas */
    qmo_shutdown(); sim_reset(); qmo_init(QMO_CURSORS, QMO_MODE8); qmo_kbd_config(1, 6, 6); qmo_set_pos(10, 100);
    qmo_tick(); keyrows[1] = 0x10;
    for (i = 0; i < 5; i++) qmo_poll();
    CHECKI(qmo_x(), 11, "un tick = un paso aunque se llame 5 veces a qmo_poll");
    qmo_tick(); qmo_poll(); CHECKI(qmo_x(), 12, "tick siguiente");
    qmo_tick(); qmo_tick(); qmo_tick(); qmo_poll(); CHECKI(qmo_x(), 15, "tres ticks perdidos = tres pasos");
    keyrows[1] = 0; qmo_poll();
    qmo_shutdown(); qmo_set_options(QMO_O_KB_MIDDLE); qmo_init(QMO_CURSORS, QMO_MODE8);
    keyrows[1] = 0x20; qmo_poll(); CHECKI(qmo_buttons(), QMO_B_MIDDLE, "\\ = central con QMO_O_KB_MIDDLE");
    qmo_shutdown(); sim_reset();

    qmo_init(QMO_STARMOUSE, QMO_MODE8); qmo_kbd_config(2, 0, 2);
    qmo_set_pos(100, 100);
    keyrows[0] = 0x02; qmo_poll(); CHECKI(qmo_x(), 98, "F1 = izquierda");
    keyrows[0] = 0x10; qmo_poll(); CHECKI(qmo_x(), 100, "F3 = derecha");
    keyrows[0] = 0x01; qmo_poll(); CHECKI(qmo_y(), 98, "F4 = arriba");
    keyrows[0] = 0x08; qmo_poll(); CHECKI(qmo_y(), 100, "F2 = abajo");
    keyrows[0] = 0x20; qmo_poll(); CHECKI(qmo_buttons(), QMO_B_LEFT, "F5 = izquierdo");
    keyrows[0] = 0; keyrows[1] = 0x01; qmo_poll(); CHECKI(qmo_buttons(), QMO_B_RIGHT, "ENTER = derecho");
    keyrows[0] = 0x02 | 0x10; qmo_set_pos(100, 100); qmo_poll(); CHECKI(qmo_x(), 100, "izquierda + derecha = quieto");
    keyrows[1] = 0x10; keyrows[0] = 0; qmo_set_pos(100, 100); qmo_poll(); CHECKI(qmo_x(), 100, "StarMouse ignora los cursores");
    qmo_shutdown();
}

static void t_position(void)
{
    qmo_state_t s;
    int i;
    printf("-- posicion, limites, velocidad, doble clic\n");
    sim_reset();
    qmo_init(QMO_QIMSI, QMO_MODE4);
    CHECKI(qmo_x(), 256, "Modo 4: x = 256"); qmo_set_pos(600, -5); CHECKI(qmo_x(), 511, "set_pos recorta a la pantalla (Modo 4)"); CHECKI(qmo_y(), 0, "y recorta");
    qmo_set_bounds(10, 20, 30, 40); CHECKI(qmo_x(), 30, "set_bounds recorta la posicion"); CHECKI(qmo_y(), 20, "idem y");
    qmo_set_pos(0, 100); CHECKI(qmo_x(), 10, "set_pos dentro de los limites"); CHECKI(qmo_y(), 40, "idem");
    qmo_set_bounds(0, 0, 511, 255);
    qmo_set_pos(200, 100);
    qmo_set_speed(1, 2);
    for (i = 0; i < 7; i++) qs_packet(0, 1, 0, 0, 1);
    qmo_poll(); CHECKI(qmo_x(), 203, "velocidad 1/2: 7 cuentas = 3 px (resto 1)");
    qs_packet(0, 1, 0, 0, 1); qmo_poll(); CHECKI(qmo_x(), 204, "y el resto se acumula");
    qmo_set_speed(3, 2); qmo_set_pos(200, 100);
    for (i = 0; i < 4; i++) qs_packet(0, -1, 0, 0, 1);
    qmo_poll(); CHECKI(qmo_x(), 194, "velocidad 3/2 hacia la izquierda: 4 cuentas = -6 px");
    qmo_set_speed(0, 1); qmo_set_speed(1, 0);   /* invalidos: no cambian nada */
    qmo_set_speed(1, 1);
    /* doble clic */
    qmo_set_pos(100, 100); qmo_get(&s);
    qmo_set_dclick(30, 4);
    qs_packet(QMO_B_LEFT, 0, 0, 0, 1); qs_packet(0, 0, 0, 0, 1); qmo_poll();
    CHECKI(qmo_dclick(), 0, "un clic: no es doble");
    for (i = 0; i < 10; i++) qmo_poll();        /* sin irq ni qmo_tick: 1 tick por poll */
    qs_packet(QMO_B_LEFT, 0, 0, 0, 1); qs_packet(0, 0, 0, 0, 1); qmo_poll();
    CHECKI(qmo_dclick(), QMO_B_LEFT, "doble clic dentro del tiempo");
    qs_packet(QMO_B_LEFT, 0, 0, 0, 1); qs_packet(0, 0, 0, 0, 1); qmo_poll();
    CHECKI(qmo_dclick(), 0, "el tercer clic empieza una secuencia nueva");
    qs_packet(QMO_B_LEFT, 0, 0, 0, 1); qs_packet(0, 0, 0, 0, 1); qmo_poll();
    CHECKI(qmo_dclick(), QMO_B_LEFT, "y el cuarto la completa");
    for (i = 0; i < 40; i++) qmo_poll();
    qs_packet(QMO_B_LEFT, 0, 0, 0, 1); qs_packet(0, 0, 0, 0, 1); qmo_poll();
    CHECKI(qmo_dclick(), 0, "fuera de tiempo");
    for (i = 0; i < 3; i++) qmo_poll();
    qs_packet(QMO_B_LEFT, 20, 0, 0, 1); qs_packet(0, 0, 0, 0, 1); qmo_poll();
    CHECKI(qmo_dclick(), 0, "demasiado lejos: no es doble");
    for (i = 0; i < 40; i++) qmo_poll();
    qs_packet(QMO_B_RIGHT, 0, 0, 0, 1); qs_packet(0, 0, 0, 0, 1); qmo_poll();
    qs_packet(QMO_B_LEFT, 0, 0, 0, 1); qs_packet(0, 0, 0, 0, 1); qmo_poll();
    CHECKI(qmo_dclick(), 0, "botones distintos: no es doble");
    qs_packet(QMO_B_LEFT, 0, 0, 0, 1); qs_packet(0, 0, 0, 0, 1); qs_packet(QMO_B_LEFT, 0, 0, 0, 1); qs_packet(0, 0, 0, 0, 1); qmo_poll();
    CHECKI(qmo_dclick(), QMO_B_LEFT, "dos clics entre dos lecturas = doble");
    /* reloj propio: qmo_tick */
    qmo_dclick(); qmo_set_dclick(5, 4);
    qmo_tick();
    qs_packet(QMO_B_MIDDLE, 0, 0, 0, 1); qs_packet(0, 0, 0, 0, 1); qmo_poll();
    for (i = 0; i < 20; i++) qmo_poll();        /* con reloj propio, los poll no cuentan */
    qs_packet(QMO_B_MIDDLE, 0, 0, 0, 1); qs_packet(0, 0, 0, 0, 1); qmo_poll();
    CHECKI(qmo_dclick(), QMO_B_MIDDLE, "reloj propio: sin ticks no pasa el tiempo");
    for (i = 0; i < 6; i++) qmo_tick();
    qs_packet(QMO_B_MIDDLE, 0, 0, 0, 1); qs_packet(0, 0, 0, 0, 1); qmo_poll();
    qs_packet(QMO_B_MIDDLE, 0, 0, 0, 1); qs_packet(0, 0, 0, 0, 1); qmo_poll();
    CHECKI(qmo_dclick(), QMO_B_MIDDLE, "con ticks, dos clics rapidos de nuevo");
    qmo_shutdown();
}

static void t_irq(void)
{
    printf("-- interrupcion de 50 Hz\n");
    sim_reset();
    qmo_init(QMO_QIMSI, QMO_MODE8);
    CHECKI(qmo_irq_on(), 0, "irq_on"); CHECK(qmo_sim_poll_installed(), "tarea enlazada");
    qs_packet(QMO_B_LEFT, 7, 0, 0, 1);
    qmo_sim_tick_irq();                         /* la interrupcion lee el hardware */
    CHECKI(qs_h, qs_t, "la interrupcion vacio el registro");
    CHECKI(qmo_x(), 128, "...pero la posicion no cambia hasta qmo_poll/update");
    CHECKI(qmo_time(), 1, "la interrupcion cuenta el tiempo");
    qmo_poll();
    CHECKI(qmo_x(), 135, "qmo_poll entrega lo acumulado"); CHECKI(qmo_pressed(), QMO_B_LEFT, "y los flancos");
    qs_packet(0, 1, 0, 0, 1);
    qmo_poll();                                 /* con irq, qmo_poll no lee el hardware */
    CHECKI(qmo_x(), 135, "con irq, qmo_poll no toca el hardware");
    qmo_sim_tick_irq(); qmo_update(); CHECKI(qmo_x(), 136, "qmo_update tras la interrupcion");
    CHECKI(qmo_time(), 2, "tiempo = interrupciones");
    qmo_irq_off(); CHECK(!qmo_sim_poll_installed(), "irq_off");
    qmo_irq_on();
    qmo_shutdown(); CHECK(!qmo_sim_poll_installed(), "shutdown quita la tarea");
    CHECKI(qmo_irq_on(), -1, "irq_on sin raton iniciado");
    /* solo reloj: la tarea cuenta el tiempo pero no lee el hardware */
    sim_reset(); qmo_init(QMO_QIMSI, QMO_MODE8);
    CHECKI(qmo_clock_on(), 0, "clock_on"); CHECK(qmo_sim_poll_installed(), "tarea enlazada (solo reloj)");
    qs_packet(0, 9, 0, 0, 1);
    qmo_sim_tick_irq(); qmo_sim_tick_irq();
    CHECK(qs_h != qs_t, "clock_on: la tarea no lee el hardware"); CHECKI(qmo_time(), 2, "pero cuenta el tiempo");
    qmo_poll(); CHECKI(qmo_x(), 137, "qmo_poll si lee el hardware"); CHECKI(qmo_time(), 2, "y con reloj en marcha no suma ticks");
    qmo_irq_off(); CHECK(!qmo_sim_poll_installed(), "irq_off quita tambien el reloj");
    qmo_shutdown();
    /* QIMI: la interrupcion externa cuenta aunque nadie llame a poll */
    sim_reset(); qmo_init(QMO_QIMI, QMO_MODE8); qmo_irq_on();
    qimi_step(1, 0); qimi_step(1, 0); qmo_sim_tick_irq(); qmo_update();
    CHECKI(qmo_x(), 130, "QIMI + tarea de 50 Hz"); qmo_shutdown();
    /* mICE: calibracion con reloj */
    sim_reset(); qmo_init(QMO_MICE, QMO_MODE8);
    CHECKI(qmo_mice_calibrate(), -1, "mICE: sin reloj no se calibra");
    qmo_shutdown();
}

/* ---------------- puntero ---------------- */
static void check_cursor(int mode, const qmo_cursor_t *c, int iters, const char *tag)
{
    int it, W = mode == QMO_MODE8 ? 256 : 512;
    char msg[96];
    qmo_state_t s;

    for (it = 0; it < iters; it++) {
        unsigned char orig[0x8000], want[0x8000];
        int x = rand() % (W + 40) - 20, y = rand() % 296 - 20;

        randfill(scr[0]); memcpy(orig, scr[0], sizeof orig); memcpy(want, scr[0], sizeof want);
        qmo_set_bounds(-100, -100, 1000, 1000);
        qmo_set_pos(x, y); qmo_get(&s);
        qmo_set_cursor(c);
        qmo_show(0);
        oracle(want, mode, c, x, y);
        sprintf(msg, "%s Modo %d (%d,%d): dibujo = oraculo", tag, mode, x, y);
        nchk++; if (memcmp(scr[0], want, sizeof want)) { nfail++; printf("FALLA: %s\n", msg); }
        qmo_hide(0);
        sprintf(msg, "%s Modo %d (%d,%d): borrar restaura el fondo", tag, mode, x, y);
        nchk++; if (memcmp(scr[0], orig, sizeof orig)) { nfail++; printf("FALLA: %s\n", msg); }
    }
}

static void t_pointer(void)
{
    static const char *const custom[5] = { "WWWWWWWWWWWWWWWW", "WXXXXXXXXXXXXXXW", "WX            XW", "WX  W      W XW", "WWWWWWWWWWWWWWWW" };
    qmo_cursor_t cc;
    int mode, id;
    printf("-- puntero (oraculo pixel a pixel)\n");
    srand(12345);
    for (mode = QMO_MODE4; mode <= QMO_MODE8; mode += 4) {
        sim_reset();
        qmo_init(QMO_CURSORS, mode);
        qmo_surface(0, scr[0]); qmo_surface(1, (void *)0);
        for (id = 0; id < QMO_CUR_COUNT; id++) {
            CHECK(qmo_cursor_std(id) != 0, "puntero predefinido");
            check_cursor(mode, qmo_cursor_std(id), 60, "std");
        }
        CHECKI(qmo_cursor_make(&cc, custom, 5, 8, 2, 4, 3), 0, "cursor_make");
        CHECKI(cc.w, 16, "ancho 16"); CHECKI(cc.h, 5, "alto 5"); CHECKI(cc.ink, 4, "ink"); CHECKI(cc.paper, 3, "paper");
        check_cursor(mode, &cc, 80, "custom 16x5 verde/magenta");
        cc.ink = 1; cc.paper = 6; check_cursor(mode, &cc, 40, "custom azul/amarillo");
        qmo_shutdown();
    }
    {
        const char *r[1] = { "W" };
        CHECKI(qmo_cursor_make(&cc, r, 0, 0, 0, 7, 0), -1, "cursor_make: alto 0 no vale");
        CHECKI(qmo_cursor_make(&cc, r, 17, 0, 0, 7, 0), -1, "cursor_make: alto 17 no vale");
        CHECK(qmo_cursor_std(QMO_CUR_COUNT) == 0, "std fuera de rango");
    }
}

static void t_surfaces(void)
{
    static unsigned char orig0[0x8000], orig1[0x8000];
    const qmo_cursor_t *c;
    qmo_state_t s;
    int n;
    printf("-- superficies, doble buffer, hit/guard/forget\n");
    sim_reset();
    qmo_init(QMO_CURSORS, QMO_MODE8);
    CHECKI(qmo_surfaces_auto(scr[0]), 1, "sin F3: una superficie"); CHECK(qmo_surface_base(1) == 0, "no hay segunda");
    qmo_page_show(1); CHECKI(qmo_sim_page, 0, "page_show sin doble pagina no hace nada");
    qmo_sim_dual = 1;
    n = qmo_surfaces_auto(scr[0]);
    CHECKI(n, 2, "con F3 (variables en $30000): dos superficies"); CHECK(qmo_surface_base(1) == (void *)(scr[0] + 0x8000), "la segunda es +32 KB");
    qmo_page_show(1); CHECKI(qmo_sim_page, 1, "page_show(1)"); qmo_page_show(0); CHECKI(qmo_sim_page, 0, "page_show(0)");
    /* dos paginas independientes (en el test, dos buffers separados) */
    qmo_surface(0, scr[0]); qmo_surface(1, scr[1]);
    randfill(scr[0]); randfill(scr[1]); memcpy(orig0, scr[0], 0x8000); memcpy(orig1, scr[1], 0x8000);
    c = qmo_cursor_std(QMO_CUR_ARROW);
    qmo_set_cursor((const qmo_cursor_t *)0);
    qmo_set_pos(50, 60); qmo_get(&s);
    qmo_show(1);
    CHECK(qmo_shown(1) && !qmo_shown(0), "dibujado solo en la pagina 1");
    CHECK(!memcmp(scr[0], orig0, 0x8000), "la pagina 0 intacta");
    qmo_set_pos(70, 80);
    qmo_show(0);
    CHECK(qmo_shown(0) && qmo_shown(1), "dibujado en las dos");
    qmo_show(1);                                /* mueve el de la pagina 1 */
    {
        unsigned char want[0x8000];
        memcpy(want, orig1, sizeof want); oracle(want, QMO_MODE8, c, 70, 80);
        CHECK(!memcmp(scr[1], want, sizeof want), "mover = restaurar el viejo y dibujar el nuevo (sin restos)");
    }
    CHECK(qmo_hit(1, 70, 80, 2, 2) && !qmo_hit(1, 200, 200, 4, 4), "hit");
    CHECK(qmo_guard(1, 72, 82, 3, 3) && !qmo_shown(1), "guard: oculta si se solapa");
    CHECK(!qmo_guard(1, 72, 82, 3, 3), "guard: ya oculto");
    qmo_hide_all();
    CHECK(!memcmp(scr[0], orig0, 0x8000) && !memcmp(scr[1], orig1, 0x8000), "hide_all restaura las dos");
    /* forget: el programa repinta la pagina entera; no se debe restaurar el fondo viejo */
    qmo_show(0); randfill(scr[0]); memcpy(orig0, scr[0], 0x8000);
    qmo_forget(0); CHECK(!qmo_shown(0), "forget");
    qmo_hide(0); CHECK(!memcmp(scr[0], orig0, 0x8000), "tras forget, hide no escribe");
    /* visible */
    qmo_set_visible(0); qmo_show(0); CHECK(!qmo_shown(0), "invisible: show no dibuja");
    qmo_set_visible(1); qmo_show(0); CHECK(qmo_shown(0), "visible otra vez");
    qmo_set_visible(0); CHECK(!qmo_shown(0) && !memcmp(scr[0], orig0, 0x8000), "set_visible(0) borra");
    qmo_set_visible(1);
    /* cambiar de puntero quita el dibujado */
    qmo_show(0); qmo_set_cursor(qmo_cursor_std(QMO_CUR_HAND)); CHECK(!qmo_shown(0), "set_cursor borra el anterior");
    CHECK(qmo_get_cursor() == qmo_cursor_std(QMO_CUR_HAND), "get_cursor");
    qmo_show(0); qmo_show(0);                   /* idempotente */
    qmo_hide(0); CHECK(!memcmp(scr[0], orig0, 0x8000), "show doble + hide restaura");
    /* superficie invalida */
    qmo_show(7); qmo_hide(-1); CHECK(!qmo_shown(5), "indices invalidos se ignoran");
    qmo_shutdown();
    sim_reset();
}

int main(void)
{
    qmo_sim_read = sim_rd; qmo_sim_write = sim_wr; qmo_sim_keyrow = sim_key;
    t_names_probe();
    t_qimsi();
    t_qimi_thor_ice();
    t_keyboard();
    t_position();
    t_irq();
    t_pointer();
    t_surfaces();
    printf("\n%d comprobaciones, %d fallos\n", nchk, nfail);
    return nfail ? 1 : 0;
}
