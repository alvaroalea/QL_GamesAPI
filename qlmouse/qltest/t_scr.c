/* t_scr.c -- prueba visual en sQLux: dibuja los punteros predefinidos en la pantalla real (Modo 8 o 4 segun MODE) y, con Minerva + F3, en
 * las dos paginas; muestra la pagina 1 y borra/dibuja. Volcado de pantalla con SQLUX_DUMP. */
#include <stdio.h>
#include "qlmouse.h"
extern long qmo_hw_sysvars(void);
#ifndef MODE
#define MODE QMO_MODE8
#endif
#define SCR ((unsigned char *)0x20000L)

int main(void)
{
    int n, i, k, x, y, w = MODE == QMO_MODE8 ? 256 : 512;
    long t;
    unsigned char *p;
    FILE *f;

    qmo_init(QMO_CURSORS, MODE);
    n = qmo_surfaces_auto((void *)SCR);
    for (k = 0; k < n; k++) {                    /* fondo: franjas distintas en cada pagina */
        p = (unsigned char *)qmo_surface_base(k);
        for (i = 0; i < 0x8000; i++) p[i] = (unsigned char)((((i >> 7) & 8) != 0) == ((i & 1) == 0) ? 0xFF : 0x00);   /* bandas de 8 lineas: verde / rojo (blanco en modo 4) */
    }
    for (k = 0; k < n; k++) {
        for (i = 0; i < QMO_CUR_COUNT; i++) {
            qmo_set_cursor(qmo_cursor_std(i));
            x = 20 + i * 36 + k * 6; y = 30 + k * 60;
            qmo_set_pos(x, y);
            qmo_show(k);
            qmo_forget(k);                       /* se queda dibujado: asi se ven los seis */
        }
    }
    if (n == 2) qmo_page_show(1);
    qmo_clock_on(); t = qmo_time();
    while (qmo_time() - t < 1000L) ;             /* 20 s: espera para el volcado */
    f = fopen("win1_mlog", "w");
    if (f) { fprintf(f, "MLOG nsurf=%d w=%d sysv=%lx\n", n, w, qmo_hw_sysvars()); fprintf(f, "MLOG %s\n", "fin"); fclose(f); }
    if (n == 2) qmo_page_show(0);
    qmo_shutdown();
    return 0;
}
