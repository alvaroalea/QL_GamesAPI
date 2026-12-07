/* prof_one.c - perfil por funcion (PROF_DUMP tras cada modelo). Modelos medidos: PROF_MODELS */
#include "qprof.h"
#include "ql3d.h"
#include "models.h"
#include "ships.h"
#define NPRIM 5
static u8 back[32768];
static u8 other[32768];
int main(void)
{
    static const int sel[3] = { 0, 19, 29 };       /* piramide, Cobra Mk III, estacion Coriolis (indices de la lista) */
    const u8 *list[5 + NSHIPS];
    int i, j, f;
    i16 rot[9];
    i16 pz;
    long r;
    PROF_BASE(main);
    list[0] = model_pyramid; list[1] = model_cube; list[2] = model_octa; list[3] = model_ship; list[4] = model_prism;
    for (i = 0; i < NSHIPS; i++) list[NPRIM + i] = ships[i].m;
    ql3d_init(back, (u8 *)0, 64, 64, 128, 128);
    ql3d_set_projection(110, 192);
    for (j = 0; j < 3; j++) {
        i = sel[j];
        ql3d_pat_default();
        if (i >= NPRIM) for (f = 0; f < 40; f++) ql3d_pat_set((i16)f, ship_pat[f][0], ship_pat[f][1]);
        r = ((long)list[i][2] << 8) | list[i][3];
        pz = (i16)(2 * r + 64);
        ql3d_begin(0); ql3d_end();
        PROF_DUMP(99);                                   /* descarta lo anterior */
        for (f = 0; f < 16; f++) {
            ql3d_mat_euler(rot, (u8)(20 + 3 * f), (u8)(f * 16 + 5), (u8)(f * 5));
            ql3d_begin(0);
            ql3d_draw(list[i], rot, 0, 0, pz);
            ql3d_end();
            if (f % 4 == 3) ql3d_blit_to(other);
        }
        PROF_DUMP(j);
    }
    PROF_MARK(255);
    for (;;) { }
    return 0;
}
