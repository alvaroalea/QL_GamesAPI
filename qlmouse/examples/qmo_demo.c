/* qmo_demo.c -- demo completa: botones con "hover", clic, doble clic, rueda (cambia de puntero), tres botones, punteros predefinidos y uno propio.
 * Mode 8. Teclado si no hay raton (cursores + espacio; con QMO_O_KB_MIDDLE la \ es el boton central). Boton derecho sobre el cuadro SALIR = salir.
 *   qcc -DPLAT_QL -I../include -I../src qmo_demo.c ../src/qlmouse.c ../src/qlmouse_ptr.c ../src/qlmouse_hw.s -o qmo_demo   (-DDEV=QMO_QIMI para forzar) */
#include <stdio.h>
#include "qlmouse.h"

#ifndef DEV
#define DEV QMO_AUTO
#endif
#define SCREEN ((unsigned char *)0x20000L)

typedef struct { int x, y, w, h, col; const char *name; } btn_t;
static btn_t btns[] = { { 16, 40, 64, 32, 2, "A" }, { 96, 40, 64, 32, 4, "B" }, { 176, 40, 64, 32, 1, "C" }, { 96, 200, 64, 32, 6, "SALIR" } };
#define NB 4

static void fill(unsigned char *page, int x, int y, int w, int h, int col)
{
    unsigned char e = (col & 4) ? 0xAA : 0, o = (unsigned char)(((col & 2) ? 0xAA : 0) | ((col & 1) ? 0x55 : 0));
    int r, c;

    for (r = y; r < y + h && r < 256; r++) {
        unsigned char *p = page + (long)r * 128 + (x >> 2) * 2;
        for (c = 0; c < (w >> 2); c++) { p[c * 2] = e; p[c * 2 + 1] = o; }
    }
}

static int over(int i) { return qmo_x() >= btns[i].x && qmo_x() < btns[i].x + btns[i].w && qmo_y() >= btns[i].y && qmo_y() < btns[i].y + btns[i].h; }

int main(void)
{
    static const char *const mine[7] = { "  WW  ", " WXXW ", "WXWWXW", "WXWWXW", " WXXW ", "  WW  ", "  WW  " };
    static qmo_cursor_t custom;
    int i, hot, shape = 0, quit = 0, marks[NB] = { 0, 0, 0, 0 }, last_hot = -2, last_btn = -1, redraw;
    qmo_state_t s;
    int dev = qmo_init(DEV, QMO_MODE8);

    qmo_surfaces_auto(SCREEN);
    qmo_cursor_make(&custom, mine, 7, 3, 3, 7, 2);
    printf("raton: %s\n", qmo_name(dev));
    qmo_irq_on();
    for (;;) {
        qmo_poll();
        qmo_get(&s);
        if (s.wheel) {                                   /* la rueda cambia el puntero: 0..5 predefinidos, 6 = el propio */
            shape = (shape + (s.wheel > 0 ? 1 : 6)) % (QMO_CUR_COUNT + 1);
            qmo_set_cursor(shape < QMO_CUR_COUNT ? qmo_cursor_std(shape) : &custom);
        }
        hot = -1;
        for (i = 0; i < NB; i++) if (over(i)) hot = i;
        if (hot >= 0 && (s.pressed & QMO_B_LEFT)) marks[hot] ^= 1;
        if (hot >= 0 && (s.dclick & QMO_B_LEFT)) marks[hot] = 2;
        if (hot == NB - 1 && (s.pressed & QMO_B_RIGHT)) quit = 1;
        if (quit) break;
        redraw = (hot != last_hot || s.buttons != last_btn || s.pressed || s.dclick);   /* solo se repinta si cambia algo */
        if (redraw) {
            last_hot = hot; last_btn = s.buttons;
            qmo_hide(0);                                 /* el puntero se borra antes de pintar debajo (si se repintara TODA la pantalla bastaria qmo_forget) */
            fill(SCREEN, 0, 0, 256, 256, 0);
            for (i = 0; i < NB; i++)
                fill(SCREEN, btns[i].x, btns[i].y, btns[i].w, btns[i].h, marks[i] == 2 ? 7 : (i == hot ? 6 : btns[i].col));
            for (i = 0; i < 3; i++)                      /* tres botones: se encienden mientras se mantienen */
                fill(SCREEN, 16 + i * 40, 120, 32, 16, (s.buttons & (1 << i)) ? 7 : 3);
        }
        qmo_show(0);                                     /* si el puntero no se movio, no hace nada */
    }
    qmo_shutdown();
    return 0;
}
