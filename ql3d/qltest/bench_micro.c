/* bench_micro.c - coste unitario de las rutinas del motor (ciclos del 68008). Marcas: 10+2i / 11+2i para la medida i (N repeticiones). */
#include "qprof.h"
#include "ql3d.h"
#include "models.h"
#include "ships.h"
static u8 back[32768], other[32768];
#define N 16
int main(void)
{
    i16 rot[9], rot2[9], p[8], v[3], o[3];
    int k, i;
    const u8 *cobra = ships[14].m;
    long rad = ((long)cobra[2] << 8) | cobra[3];
    ql3d_init(back, (u8 *)0, 0, 0, 128, 128);
    ql3d_set_projection(110, 192); ql3d_set_znear(64);
    ql3d_mat_euler(rot, 20, 40, 7); ql3d_mat_euler(rot2, 33, 12, 90);
    ql3d_begin(0);
    PROF_MARK(10); for (i = 0; i < N; i++) ql3d_mat_euler(rot, (u8)i, 40, 7); PROF_MARK(11);
    PROF_MARK(12); for (i = 0; i < N; i++) ql3d_mat_mul(rot, rot, rot2); PROF_MARK(13);
    PROF_MARK(14); for (i = 0; i < N; i++) ql3d_clear(0, 127, 0, 31, 0L); PROF_MARK(15);                /* 128x128 */
    PROF_MARK(16); for (i = 0; i < N; i++) ql3d_clear(0, 39, 4, 13, 0L); PROF_MARK(17);                 /* 40x40 px */
    PROF_MARK(18); for (i = 0; i < N; i++) ql3d_blit(other, 0, 127, 0, 31); PROF_MARK(19);              /* 128x128 */
    PROF_MARK(20); for (i = 0; i < N; i++) ql3d_blit(other, 0, 39, 4, 13); PROF_MARK(21);               /* 40x40 px */
    ql3d_set_projection(110, 192);
    ql3d_mat_euler(rot, 20, 40, 7);
    PROF_MARK(22); for (i = 0; i < N; i++) ql3d_prepare(cobra, rot, 0, 0, (i16)(2 * rad + 64)); PROF_MARK(23);
    ql3d_prepare(cobra, rot, 0, 0, (i16)(2 * rad + 64));
    PROF_MARK(24); for (i = 0; i < N; i++) ql3d_xform(cobra); PROF_MARK(25);                             /* 27 vertices */
    PROF_MARK(26); for (i = 0; i < N; i++) ql3d_line(5, 5, 100, 60, 7); PROF_MARK(27);                   /* ~95 px */
    PROF_MARK(28); for (i = 0; i < N; i++) ql3d_line(5, 5, 100, 5, 7); PROF_MARK(29);                    /* horizontal 95 px */
    p[0] = 20; p[1] = 20; p[2] = 40; p[3] = 20; p[4] = 30; p[5] = 40;
    PROF_MARK(30); for (i = 0; i < N; i++) ql3d_tri(&p[0], &p[2], &p[4], 0x77777777UL, 0x77777777UL, 1); PROF_MARK(31);       /* 20 px x 20 filas */
    p[0] = 10; p[1] = 10; p[2] = 110; p[3] = 20; p[4] = 60; p[5] = 110;
    PROF_MARK(32); for (i = 0; i < N; i++) ql3d_tri(&p[0], &p[2], &p[4], 0x77777777UL, 0x77777777UL, 1); PROF_MARK(33);       /* ~100 filas, ~55 px */
    p[0] = 10; p[1] = 10; p[2] = 40; p[3] = 10; p[4] = 40; p[5] = 40; p[6] = 10; p[7] = 40;
    PROF_MARK(34); for (i = 0; i < N; i++) ql3d_poly(4, p, 0x77777777UL, 0x77777777UL, 1); PROF_MARK(35);                       /* cuadrado 30x30 */
    v[0] = 100; v[1] = 200; v[2] = 300;
    PROF_MARK(36); for (i = 0; i < N; i++) ql3d_mat_vec(rot, v, o); PROF_MARK(37);
    ql3d_begin(0); ql3d_end();                                                                          /* el primer begin borra toda la ventana */
    PROF_MARK(38); for (i = 0; i < N; i++) { ql3d_begin(0); ql3d_end(); } PROF_MARK(39);                   /* begin con rectangulo vacio + end */
    PROF_MARK(40); for (i = 0; i < N; i++) {                                                            /* cadena rotz, rotx, mul, roty, mul */
        i16 a[9], b[9]; ql3d_mat_rotz(a, 7); ql3d_mat_rotx(b, (u8)i); ql3d_mat_mul(a, a, b); ql3d_mat_roty(b, 40); ql3d_mat_mul(rot, a, b); } PROF_MARK(41);
    PROF_MARK(255);
    for (;;) { }
    return 0;
}
