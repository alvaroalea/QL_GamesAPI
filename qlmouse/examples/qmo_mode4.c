/* qmo_mode4.c -- puntero en Modo 4 (512x256). Un pixel de Modo 4 mide la mitad de ancho que uno de Modo 8, asi que los punteros
 * predefinidos (dibujados para Modo 8) se ven estrechos. Solucion: duplicar las columnas del puntero (widen). Solo cabe si w <= 8
 * (el maximo es QMO_CUR_MAX = 16). Boton derecho = salir.
 *   qcc -DPLAT_QL -I../include -I../src qmo_mode4.c ../src/qlmouse.c ../src/qlmouse_ptr.c ../src/qlmouse_hw.s -o qmo_mode4 */
#include <stdio.h>
#include "qlmouse.h"

#define SCREEN ((unsigned char *)0x20000L)

/* copia src en dst con cada columna duplicada (ancho x2 y punto activo x2). 0 = ok, -1 si src->w > QMO_CUR_MAX / 2 */
static int widen(qmo_cursor_t *dst, const qmo_cursor_t *src)
{
    int r, k;

    if (src->w * 2 > QMO_CUR_MAX) return -1;
    *dst = *src;
    dst->w = src->w * 2; dst->hx = src->hx * 2;
    for (r = 0; r < src->h; r++) {
        dst->mask[r] = 0; dst->inkbits[r] = 0;
        for (k = 0; k < src->w; k++) {
            qmo_u16 two = (qmo_u16)(0xC000u >> (2 * k));          /* los dos bits de destino de la columna k */
            if (src->mask[r] & (0x8000u >> k)) dst->mask[r] |= two;
            if (src->inkbits[r] & (0x8000u >> k)) dst->inkbits[r] |= two;
        }
    }
    return 0;
}

int main(void)
{
    static qmo_cursor_t wide;
    int i, dev = qmo_init(QMO_AUTO, QMO_MODE4);     /* x: 0..511 */

    qmo_surfaces_auto(SCREEN);
    for (i = 0; i < 0x8000; i++) SCREEN[i] = (unsigned char)((((i >> 7) & 8) != 0) == ((i & 1) == 0) ? 0xFF : 0x00);   /* fondo en bandas */
    if (widen(&wide, qmo_cursor_std(QMO_CUR_ARROW)) == 0) qmo_set_cursor(&wide);
    printf("raton: %s, Modo 4\n", qmo_name(dev));
    while (!(qmo_pressed() & QMO_B_RIGHT)) {
        qmo_poll();
        qmo_show(0);
    }
    qmo_shutdown();
    return 0;
}
