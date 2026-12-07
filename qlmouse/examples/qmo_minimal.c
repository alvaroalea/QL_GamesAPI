/* qmo_minimal.c -- uso minimo: raton automatico, bucle principal con qmo_poll() y puntero en la pantalla ($20000, una sola pagina).
 * Boton izquierdo = pone un punto, doble clic izquierdo = borra la pantalla, boton derecho = salir.
 *   qcc -DPLAT_QL -I../include -I../src qmo_minimal.c ../src/qlmouse.c ../src/qlmouse_ptr.c ../src/qlmouse_hw.s -o qmo_minimal
 * Cambia QMO_AUTO por QMO_QIMSI, QMO_QIMI, QMO_MICE, QMO_THOR, QMO_CURSORS o QMO_STARMOUSE para forzar un raton. */
#include <stdio.h>
#include "qlmouse.h"

#define SCREEN ((unsigned char *)0x20000L)

static void dot(int x, int y)               /* un cuadrado de 4x2 pixeles blanco (Modo 8: una palabra) */
{
    unsigned char *p = SCREEN + (long)y * 128 + (x >> 2) * 2;
    int r;

    for (r = 0; r < 2 && y + r < 256; r++, p += 128) { p[0] = 0xFF; p[1] = 0xFF; }
}

int main(void)
{
    int dev, x, y, i, quit = 0;

    dev = qmo_init(QMO_AUTO, QMO_MODE8);    /* QIMSI, mICE, QIMI (QLiont/Next) o, si no hay, cursores */
    printf("raton: %s\n", qmo_name(dev));
    qmo_surfaces_auto(SCREEN);              /* una pagina (o dos con Minerva+F3: aqui solo se usa la 0) */

    while (!quit) {
        qmo_poll();                         /* 1) lee el hardware y actualiza todo */
        if (qmo_dclick() & QMO_B_LEFT) {    /* 2) eventos */
            qmo_forget(0);                  /*    la pantalla se va a repintar entera: no hay fondo que restaurar */
            for (i = 0; i < 0x8000; i++) SCREEN[i] = 0;
        }
        if (qmo_buttons() & QMO_B_LEFT) { qmo_hide(0); dot(qmo_x(), qmo_y()); }   /* dibujar bajo el puntero: primero borrarlo */
        if (qmo_pressed() & QMO_B_RIGHT) quit = 1;
        x = qmo_x(); y = qmo_y(); (void)x; (void)y;
        qmo_show(0);                        /* 3) puntero en su posicion (si no se movio, no hace nada) */
    }
    qmo_shutdown();                         /* siempre antes de salir */
    return 0;
}
