/* bench_cb.c - copia y borrado segun la anchura (palabras) con 128 filas. Marcas 10+2k/11+2k (blit), 50+2k/51+2k (clear) */
#include "qprof.h"
#include "ql3d.h"
static u8 back[32768], other[32768];
int main(void)
{
    static const int ws[] = { 5, 10, 16, 24, 32, 33, 48, 64 };
    int k, i;
    ql3d_init(back, (u8 *)0, 0, 0, 256, 256);
    for (k = 0; k < 8; k++) {
        PROF_MARK(10 + 2 * k); for (i = 0; i < 8; i++) ql3d_blit(other, 0, 127, 0, ws[k] - 1); PROF_MARK(11 + 2 * k);
        PROF_MARK(50 + 2 * k); for (i = 0; i < 8; i++) ql3d_clear(0, 127, 0, ws[k] - 1, 0L); PROF_MARK(51 + 2 * k);
    }
    PROF_MARK(255);
    for (;;) { }
    return 0;
}
