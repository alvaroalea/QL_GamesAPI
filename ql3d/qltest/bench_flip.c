/* bench_flip.c - fotograma completo (begin+draw+end [+blit_to]) con SPEED=1 (contencion del ZX8301):
 *   A: dibujo en un buffer de RAM de expansion + ql3d_blit_to() a la pantalla ($20000)      marcas 10+4i / 11+4i
 *   B: dibujo directo en RAM de pantalla ($20000, igual de contendida que $28000), sin copia  marcas 12+4i / 13+4i
 * Informe: python3 bench_flip_report.py */
#include "qprof.h"
#include "ql3d.h"
#include "models.h"
#include "ships.h"
#define BENCH_FRAMES 16
#ifndef WIN
#define WIN 128
#endif
#ifndef PZK
#define PZK 20
#endif
#define NPRIM 5
#define NM (NPRIM + NSHIPS)
static u8 back[32768];
#ifndef PAGE
#define PAGE ((u8 *)0x20000L)
#endif
static void setup(int i, const u8 **list)
{
    int f;
    ql3d_pat_default();
    if (i >= NPRIM) for (f = 0; f < 40; f++) ql3d_pat_set((i16)f, ship_pat[f][0], ship_pat[f][1]);
    (void)list;
}
int main(void)
{
    const u8 *list[NM];
    int i, f, pass;
    i16 rot[9];
    i16 pz;
    long r;
    u8 *buf;

    list[0] = model_pyramid; list[1] = model_cube; list[2] = model_octa; list[3] = model_ship; list[4] = model_prism;
    for (i = 0; i < NSHIPS; i++) list[NPRIM + i] = ships[i].m;
    for (i = 0; i < NM; i++) {
        r = ((long)list[i][2] << 8) | list[i][3];
        pz = (i16)(PZK * r / 10 + 64);
        for (pass = 0; pass < 2; pass++) {
            buf = pass ? PAGE : back;
            ql3d_init(buf, (u8 *)0, (256 - WIN) / 2, (256 - WIN) / 2, WIN, WIN);
            ql3d_set_projection(110, 192); ql3d_set_znear(64);
            setup(i, list);
            ql3d_begin(0); ql3d_end();
            if (!pass) ql3d_blit_to(PAGE);
            PROF_MARK(10 + 2 * pass + 4 * i);
            for (f = 0; f < BENCH_FRAMES; f++) {
                ql3d_mat_euler(rot, (u8)(20 + 3 * f), (u8)(f * 16 + 5), (u8)(f * 5));
                ql3d_begin(0);
                ql3d_draw(list[i], rot, 0, 0, pz);
                ql3d_end();
                if (!pass) ql3d_blit_to(PAGE);
            }
            PROF_MARK(11 + 2 * pass + 4 * i);
        }
    }
    PROF_MARK(255);
    for (;;) { }
    return 0;
}
