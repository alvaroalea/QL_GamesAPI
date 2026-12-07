/* bench_span.c - ciclos por fila del relleno segun la anchura del span (poligono rectangular de 32 y 64 filas; la resta da el coste por fila).
 * Marcas: 10+2k / 11+2k para (ancho k, 32 filas) ; 40+2k / 41+2k para 64 filas. */
#include "qprof.h"
#include "ql3d.h"
static u8 back[32768];
int main(void)
{
    static const int ws[] = { 1, 2, 4, 6, 8, 12, 16, 24, 32, 48, 64, 100 };
    int k, f;
    i16 p[8];
    u32 pe = 0x77777777UL, po = 0x66666666UL;
    ql3d_init(back, (u8 *)0, 0, 0, 128, 128);
    for (k = 0; k < 12; k++) {
        int x0 = 10, x1 = 10 + ws[k] - 1;
        p[0] = (i16)x0; p[1] = 20; p[2] = (i16)x1; p[3] = 20; p[4] = (i16)x1; p[5] = 52; p[6] = (i16)x0; p[7] = 52;       /* 32 filas */
        ql3d_begin(0);
        PROF_MARK(10 + 2 * k);
        for (f = 0; f < 4; f++) ql3d_poly(4, p, pe, po, 1);
        PROF_MARK(11 + 2 * k);
        p[5] = 84; p[7] = 84;                                                                                          /* 64 filas */
        ql3d_begin(0);
        PROF_MARK(40 + 2 * k);
        for (f = 0; f < 4; f++) ql3d_poly(4, p, pe, po, 1);
        PROF_MARK(41 + 2 * k);
    }
    PROF_MARK(255);
    for (;;) { }
    return 0;
}
