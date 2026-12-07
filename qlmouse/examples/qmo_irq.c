/* qmo_irq.c -- raton por interrupcion + doble buffer de Minerva (F3): el hardware se lee a 50 Hz aunque el bucle tarde, y el puntero
 * se guarda por separado en cada pagina de pantalla. Un cuadrado se mueve solo; el puntero va encima. Boton derecho = salir.
 *   qcc -DPLAT_QL -I../include -I../src qmo_irq.c ../src/qlmouse.c ../src/qlmouse_ptr.c ../src/qlmouse_hw.s -o qmo_irq
 * Con Minerva arrancada con F3 hay dos paginas ($20000 y $28000) y no parpadea; sin F3 se dibuja directamente en $20000 (parpadea un poco). */
#include <stdio.h>
#include "qlmouse.h"

#define SCREEN ((unsigned char *)0x20000L)

static void fill(unsigned char *page, int x, int y, int w, int h, int col)   /* x y w multiplos de 4 (palabras de Modo 8) */
{
    unsigned char e = (col & 4) ? 0xAA : 0, o = (unsigned char)(((col & 2) ? 0xAA : 0) | ((col & 1) ? 0x55 : 0));
    int r, c;

    for (r = y; r < y + h && r < 256; r++) {
        unsigned char *p = page + (long)r * 128 + (x >> 2) * 2;
        for (c = 0; c < (w >> 2); c++) { p[c * 2] = e; p[c * 2 + 1] = o; }
    }
}

int main(void)
{
    int pages, back = 0, frame = 0, bx = 0, dir = 4;
    unsigned char *pg;

    qmo_init(QMO_AUTO, QMO_MODE8);
    pages = qmo_surfaces_auto(SCREEN);                  /* 2 con Minerva + F3, si no 1 */
    qmo_irq_on();                                       /* tarea de 50 Hz: lee QIMSI/mICE; QIMI/Thor ya cuentan por interrupcion externa */
    if (pages == 2) back = 1;

    while (!(qmo_pressed() & QMO_B_RIGHT)) {            /* (qmo_pressed es de lectura-y-borrado: solo se mira aqui) */
        qmo_update();                                   /* con irq_on basta qmo_update (qmo_poll hace lo mismo) */
        pg = (unsigned char *)qmo_surface_base(back);
        fill(pg, 0, 0, 256, 256, 1);                    /* repinta toda la pagina de trabajo (azul) ... */
        qmo_forget(back);                               /* ... asi que no hay fondo viejo que restaurar */
        bx += dir; if (bx < 0 || bx > 224) dir = -dir;
        fill(pg, (bx & ~3), 100, 32, 32, (qmo_buttons() & QMO_B_LEFT) ? 6 : 2);
        qmo_show(back);                                 /* puntero encima, guardando el fondo de ESTA pagina */
        if (pages == 2) { qmo_page_show(back); back ^= 1; }   /* ensenar la pagina terminada y dibujar en la otra */
        frame++;
    }
    qmo_shutdown();                                     /* quita la tarea de 50 Hz y las interrupciones externas */
    printf("%d fotogramas, raton %s\n", frame, qmo_name(qmo_device()));
    return 0;
}
