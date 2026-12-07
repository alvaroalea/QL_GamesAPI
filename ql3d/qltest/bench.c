/* bench.c - mide en el sQLux parcheado los ciclos por fotograma de ql3d_begin + ql3d_draw + ql3d_end para cada modelo.
 * Cada modelo: BENCH_FRAMES fotogramas con rotaciones fijas (mismos datos en C y en ensamblador).
 * Marcas: 10+2i (inicio) / 11+2i (fin) para el modelo i; 255 = fin. Informe: python3 bench_report.py */
#include "qprof.h"
#include "ql3d.h"
#include "models.h"
#include "ships.h"

#define BENCH_FRAMES 16
#define NPRIM 5
#define NM (NPRIM + NSHIPS)
static u8 back[32768];

int main(void)
{
    const u8 *list[NM];
    int i, f, shp;
    i16 rot[9];
    i16 pz;
    long r;

    list[0] = model_pyramid; list[1] = model_cube; list[2] = model_octa; list[3] = model_ship; list[4] = model_prism;
    for (i = 0; i < NSHIPS; i++) list[NPRIM + i] = ships[i].m;
    ql3d_init(back, (u8 *)0, 64, 64, 128, 128);
    ql3d_set_projection(110, 192);
    ql3d_set_znear(64);
    for (i = 0; i < NM; i++) {
        shp = i >= NPRIM;
        ql3d_pat_default();
        if (shp) for (f = 0; f < 40; f++) ql3d_pat_set((i16)f, ship_pat[f][0], ship_pat[f][1]);
        r = ((long)list[i][2] << 8) | list[i][3];
        pz = (i16)(2 * r + 64);
        ql3d_begin(0); ql3d_end();                      /* primer fotograma (limpieza completa) fuera de la medida */
        PROF_MARK(10 + 2 * i);
        for (f = 0; f < BENCH_FRAMES; f++) {
            ql3d_mat_euler(rot, (u8)(20 + 3 * f), (u8)(f * 16 + 5), (u8)(f * 5));
            ql3d_begin(0);
            ql3d_draw(list[i], rot, 0, 0, pz);
            ql3d_end();
        }
        PROF_MARK(11 + 2 * i);
    }
    PROF_MARK(255);
    for (;;) { }
    return 0;
}
