/* t_asm.c - compara, en el QL (sQLux), cada rutina en ensamblador con su referencia en C (sufijo _c) con datos aleatorios.
 * Salida por marcas (qprof.h): 250, luego por prueba: id, fallos(hi,lo), primer caso fallido(hi,lo); 255 = fin.
 * Informe: python3 t_report.py */
#include "qprof.h"
#include "ql3d.h"
#include "ql3d_ref.h"
#include "ql3d_api.h"
#include "ql3d_unref.h"
#include "models.h"
#include "ships.h"
#include "dbg.h"

#define NPRIM 5
#ifndef GROUPS
#define GROUPS 0x7fff
#endif
static u8 bufA[32768], bufB[32768], bufC[32768], bufD[32768], scrA[32768], scrB[32768];
static unsigned long rs = 20260101UL;
static unsigned rnd(void) { rs = rs * 1103515245UL + 12345UL; return (unsigned)((rs >> 16) & 0x7fff); }
static int rr(int lo, int hi) { return lo + (int)(rnd() % (unsigned)(hi - lo + 1)); }   /* [lo,hi] */

static int nfail, firstfail, curtest, ncase;
static void begin_test(int id) { curtest = id; nfail = 0; firstfail = -1; ncase = 0; }
static void end_test(void)
{
    int ff = firstfail < 0 ? 0 : firstfail + 1, k;
    PROF_MARK(curtest);                                  /* id y dos valores de 16 bits en nibbles (nunca 250 ni 255) */
    for (k = 12; k >= 0; k -= 4) PROF_MARK((nfail >> k) & 15);
    for (k = 12; k >= 0; k -= 4) PROF_MARK((ff >> k) & 15);
}
static void check(int ok) { if (!ok) { nfail++; if (firstfail < 0) firstfail = ncase; } ncase++; }

/* n multiplo de 4 y direcciones pares: se mueven y comparan palabras largas (4 veces menos instrucciones) */
static long bufcmp(const u8 *a, const u8 *b, long n)
{
    const unsigned long *p = (const unsigned long *)a, *q = (const unsigned long *)b;
    long i, m = n >> 2;
    for (i = 0; i < m; i++) if (p[i] != q[i]) { long k; for (k = 0; k < 4; k++) if (a[4 * i + k] != b[4 * i + k]) return 4 * i + k; }
    return -1;
}
static void bufcpy(u8 *d, const u8 *s, long n) { unsigned long *p = (unsigned long *)d; const unsigned long *q = (const unsigned long *)s; long i, m = n >> 2; for (i = 0; i < m; i++) p[i] = q[i]; }
static void bufset(u8 *d, u8 v, long n) { long i; for (i = 0; i < n; i++) d[i] = v; }
static void randfill(u8 *d, long n)                       /* n multiplo de 4, d alineado a par */
{
    unsigned long *p = (unsigned long *)d, v = rs, i;
    for (i = 0; i < (unsigned long)(n >> 2); i++) { v = v * 1103515245UL + 12345UL; p[i] = v ^ (v << 13); }
    rs = v;
}
static int stcmp(const ql3d_state *a, const ql3d_state *b)
{
    const u8 *p = (const u8 *)a, *q = (const u8 *)b; int i;
    for (i = 0; i < (int)sizeof(ql3d_state); i++) if (p[i] != q[i]) return i;
    return -1;
}
static ql3d_state stA, stB;

/* ---- 0: tamanos y desplazamientos del estado (el ensamblador los da por fijos) ---- */
static void t_layout(void)
{
    ql3d_state *s = &ql3d_s;
    begin_test(0);
    check(sizeof(ql3d_state) == 76);
    check((char *)&s->base - (char *)s == 0);
    check((char *)&s->dmin - (char *)s == 12);
    check((char *)&s->dwl - (char *)s == 18);
    check((char *)&s->cur - (char *)s == 22);
    check((char *)&s->x0 - (char *)s == 26);
    check((char *)&s->fx - (char *)s == 30);
    check((char *)&s->znear - (char *)s == 36);
    check((char *)&s->scr[0] - (char *)s == 40);
    check((char *)&s->dirty[0][0] - (char *)s == 48);
    check((char *)&s->dirty[1][0] - (char *)s == 56);
    check((char *)&s->last[0] - (char *)s == 64);
    check((char *)&s->bgpat - (char *)s == 72);
    check(sizeof(ql3d_obj) == 32);
    check(sizeof(ql3d_sobj) == 16);
    check((char *)&ql3d_o.tx - (char *)&ql3d_o == 18);
    check((char *)&ql3d_o.ty - (char *)&ql3d_o == 22);
    check((char *)&ql3d_o.tz - (char *)&ql3d_o == 26);
    check((char *)&ql3d_o.shx - (char *)&ql3d_o == 28);
    check((char *)&ql3d_o.shz - (char *)&ql3d_o == 30);
    end_test();
}

/* ---- 1: pixels, pat_set, pat_default, set_projection, set_znear ---- */
static void t_small(void)
{
    int i, k;
    u32 pa[128];
    begin_test(1);
    for (i = 0; i < 400; i++) {
        i16 c0 = (i16)rr(0, 7), c1 = (i16)rr(0, 7), c2 = (i16)rr(0, 7), c3 = (i16)rr(0, 7);
        if (i % 3 == 0) { c0 = (i16)(rnd() & 0xff); c1 = (i16)(rnd() & 0xff); c2 = (i16)(rnd() & 0xff); c3 = (i16)(rnd() & 0xff); }
        check(ql3d_pixels(c0, c1, c2, c3) == ql3d_pixels_c(c0, c1, c2, c3));
    }
    for (i = 0; i < 100; i++) {
        i16 idx = (i16)rr(0, 63); u16 e = (u16)rnd() * 3, o = (u16)rnd() * 7;
        ql3d_pat_default_c();
        ql3d_pat_set(idx, e, o);
        for (k = 0; k < 128; k++) pa[k] = ql3d_pat[k];
        ql3d_pat_default_c();
        ql3d_pat_set_c(idx, e, o);
        for (k = 0; k < 128; k++) check(pa[k] == ql3d_pat[k]);
    }
    ql3d_pat_default();
    for (k = 0; k < 128; k++) pa[k] = ql3d_pat[k];
    for (k = 0; k < 128; k++) ql3d_pat[k] = 0xdeadbeefUL;
    ql3d_pat_default_c();
    for (k = 0; k < 128; k++) check(pa[k] == ql3d_pat[k]);
    for (i = 0; i < 200; i++) {
        i16 f = (i16)rr(16, 500), a = (i16)rr(64, 320);
        if (i % 5 == 0) { f = (i16)rr(1, 32000); a = (i16)rr(1, 255); }
        ql3d_set_projection(f, a); stA = ql3d_s;
        ql3d_set_projection_c(f, a); stB = ql3d_s;
        check(stA.fx == stB.fx && stA.fy == stB.fy && stA.fs == stB.fs);
        f = (i16)rr(-100, 400);
        ql3d_set_znear(f); k = ql3d_s.znear; ql3d_set_znear_c(f); check(k == ql3d_s.znear);
    }
    end_test();
}

/* ---- 2: init ---- */
static void t_init(void)
{
    int i;
    begin_test(2);
    for (i = 0; i < 100; i++) {
        i16 w = (i16)(4 * rr(1, 64)), h = (i16)rr(1, 256), x0 = (i16)(4 * rr(0, 63)), y0 = (i16)rr(0, 255);
        u8 *s1 = (i & 1) ? (u8 *)0 : (u8 *)0x28000L;
        randfill((u8 *)&stA, 76);                          /* estado previo comun (init no toca todos los campos) */
        stB = stA;
        ql3d_s = stA; ql3d_init((u8 *)0x20000L, s1, x0, y0, w, h); stA = ql3d_s;
        ql3d_s = stB; ql3d_init_c((u8 *)0x20000L, s1, x0, y0, w, h); stB = ql3d_s;
        check(stcmp(&stA, &stB) < 0);
    }
    end_test();
}

/* ---- 3: begin/end/blit_to con puntos aleatorios (un buffer y doble buffer) ---- */
static void frames(int variant, int seed, int ref, u8 *b0, u8 *b1, u8 *dst)
{
    int f, k, n;
    i16 w, h, x0, y0;
    rs = (unsigned long)seed * 7919UL + 13UL;
    w = (i16)(4 * rr(4, 64)); h = (i16)rr(8, 200); x0 = (i16)(4 * rr(0, (256 - w) / 4)); y0 = (i16)rr(0, 256 - h);
    if (ref) ql3d_init_c(b0, variant ? b1 : (u8 *)0, x0, y0, w, h); else ql3d_init(b0, variant ? b1 : (u8 *)0, x0, y0, w, h);
    for (f = 0; f < 6; f++) {
        u16 bg = (u16)(rnd() & 0xffff);
        if (ref) ql3d_begin_c(bg); else ql3d_begin(bg);
        n = rr(0, 40);
        for (k = 0; k < n; k++) {
            i16 x = (i16)rr(-4, w + 3), y = (i16)rr(-4, h + 3), c = (i16)rr(0, 7);
            if (k < 3) { x = (i16)rr(w / 4, w / 2); y = (i16)rr(h / 4, h / 2); }
            if (ref) ql3d_plot_c(x, y, c); else ql3d_plot(x, y, c);
        }
        if (ref) { ql3d_end_c(); if (!variant) ql3d_blit_to_c(dst); }
        else     { ql3d_end();   if (!variant) ql3d_blit_to(dst); }
    }
}
static void t_frame(void)
{
    int s, v;
    begin_test(3);
    for (s = 0; s < 40; s++)
        for (v = 0; v < 2; v++) {
            randfill(bufA, 32768L); bufcpy(bufB, bufA, 32768L); randfill(bufC, 32768L); bufcpy(bufD, bufC, 32768L);
            randfill(scrA, 32768L); bufcpy(scrB, scrA, 32768L);
            frames(v, s, 0, bufA, bufC, scrA); stA = ql3d_s;
            frames(v, s, 1, bufB, bufD, scrB); stB = ql3d_s;
            stA.base = stB.base = 0; stA.scr[0] = stB.scr[0] = 0; stA.scr[1] = stB.scr[1] = 0;     /* punteros: buffers distintos en cada pasada */
            { int st = stcmp(&stA, &stB); long b0 = bufcmp(bufA, bufB, 32768L), b1 = bufcmp(bufC, bufD, 32768L), sd = bufcmp(scrA, scrB, 32768L);
              if (st >= 0 || b0 >= 0 || b1 >= 0 || sd >= 0) {
                  nfail++;
                  if (firstfail < 0) firstfail = st >= 0 ? 1000 + st : (b0 >= 0 ? 2000 + (int)(b0 >> 7) : (b1 >= 0 ? 3000 + (int)(b1 >> 7) : 4000 + (int)(sd >> 7)));
              } ncase++; }
        }
    end_test();
}

/* ---- 4: clear y blit (rectangulos aleatorios; incluye ancho completo, ancho 1, anchos impares) ---- */
static void t_clearblit(void)
{
    int i;
    begin_test(4);
    for (i = 0; i < 300; i++) {
        i32 y0 = rr(0, 255), y1 = rr((int)y0, 255), wl = rr(0, 63), wr = rr((int)wl, 63);
        u32 pat = ((u32)rnd() << 16) | rnd();
        pat = (pat & 0xffffUL) * 0x10001UL;
        if (i % 7 == 0) { wl = 0; wr = 63; }
        if (i % 11 == 0) { wr = wl; }
        if (i % 13 == 0) { y1 = y0; }
        randfill(bufA, 32768L); bufcpy(bufB, bufA, 32768L);
        ql3d_s.base = bufA; ql3d_clear(y0, y1, wl, wr, pat);
        ql3d_s.base = bufB; ql3d_clear_c(y0, y1, wl, wr, pat);
        check(bufcmp(bufA, bufB, 32768L) < 0);
        randfill(bufC, 32768L); randfill(scrA, 32768L); bufcpy(scrB, scrA, 32768L);
        ql3d_s.base = bufC; ql3d_blit(scrA, y0, y1, wl, wr); ql3d_blit_c(scrB, y0, y1, wl, wr);
        check(bufcmp(scrA, scrB, 32768L) < 0);
    }
    end_test();
}

/* ---- 5: matrices ---- */
static void randmat(i16 *m) { int k; for (k = 0; k < 9; k++) m[k] = (i16)rr(-16384, 16384); }
static int matcmp(const i16 *a, const i16 *b) { int k; for (k = 0; k < 9; k++) if (a[k] != b[k]) return 0; return 1; }
static void t_mats(void)
{
    int i, k;
    i16 a[9], b[9], c[9], d[9], e[9];
    i16 v[3], o1[3], o2[3];
    begin_test(5);
    ql3d_mat_identity(a); ql3d_mat_identity_c(b); check(matcmp(a, b));
    for (i = 0; i < 256; i++) {
        ql3d_mat_rotx(a, (u8)i); ql3d_mat_rotx_c(b, (u8)i); check(matcmp(a, b));
        ql3d_mat_roty(a, (u8)i); ql3d_mat_roty_c(b, (u8)i); check(matcmp(a, b));
        ql3d_mat_rotz(a, (u8)i); ql3d_mat_rotz_c(b, (u8)i); check(matcmp(a, b));
    }
    for (i = 0; i < 80; i++) {
        randmat(a); randmat(b);
        if (i % 4 == 0) { for (k = 0; k < 9; k++) { a[k] = (i16)(a[k] > 0 ? 16384 : -16384); b[k] = (i16)(b[k] > 0 ? 16384 : -16384); } }
        ql3d_mat_mul(c, a, b); ql3d_mat_mul_c(d, a, b); check(matcmp(c, d));
        for (k = 0; k < 9; k++) { c[k] = a[k]; d[k] = a[k]; }
        ql3d_mat_mul(c, c, b); ql3d_mat_mul_c(d, d, b); check(matcmp(c, d));
        for (k = 0; k < 9; k++) { c[k] = b[k]; d[k] = b[k]; }
        ql3d_mat_mul(c, a, c); ql3d_mat_mul_c(d, a, d); check(matcmp(c, d));
        ql3d_mat_transpose(c, a); ql3d_mat_transpose_c(d, a); check(matcmp(c, d));
        for (k = 0; k < 9; k++) { c[k] = a[k]; d[k] = a[k]; }
        ql3d_mat_transpose(c, c); ql3d_mat_transpose_c(d, d); check(matcmp(c, d));
        for (k = 0; k < 3; k++) v[k] = (i16)rr(-2000, 2000);
        ql3d_mat_vec(a, v, o1); ql3d_mat_vec_c(a, v, o2);
        check(o1[0] == o2[0] && o1[1] == o2[1] && o1[2] == o2[2]);
    }
    for (i = 0; i < 700; i++) {
        u8 p = (u8)rnd(), y = (u8)rnd(), r = (u8)rnd();
        if (i < 256) { p = (u8)i; y = (u8)(i * 7); r = (u8)(i * 13); }
        if (i >= 256 && i < 400) { p = (u8)((i & 3) * 64); y = (u8)(((i >> 2) & 3) * 64); r = (u8)(((i >> 4) & 3) * 64); }
        ql3d_mat_euler(e, p, y, r); ql3d_mat_euler_c(d, p, y, r); check(matcmp(e, d));
    }
    end_test();
}

/* ---- 6: plot ---- */
static void t_plot(void)
{
    int i, k, n;
    i16 xs[64], ys[64], cs[64];
    begin_test(6);
    for (i = 0; i < 40; i++) {
        i16 w = (i16)(4 * rr(1, 64)), h = (i16)rr(1, 256);
        n = rr(1, 60);
        for (k = 0; k < n; k++) { xs[k] = (i16)rr(-3, w + 2); ys[k] = (i16)rr(-3, h + 2); cs[k] = (i16)rr(0, 15); }
        randfill(bufB, 32768L);
        ql3d_init_c(bufA, (u8 *)0, 0, 0, w, h); ql3d_begin_c(0);
        bufcpy(bufA, bufB, 32768L); stB = ql3d_s;          /* estado inicial comun */
        for (k = 0; k < n; k++) ql3d_plot(xs[k], ys[k], cs[k]);
        stA = ql3d_s; bufcpy(bufC, bufA, 32768L);          /* resultado del ensamblador */
        bufcpy(bufA, bufB, 32768L); ql3d_s = stB;
        for (k = 0; k < n; k++) ql3d_plot_c(xs[k], ys[k], cs[k]);
        check(stcmp(&stA, &ql3d_s) < 0 && bufcmp(bufC, bufA, 32768L) < 0);
    }
    end_test();
}

/* ---- 7: xform (vertices proyectados) ---- */
static i16 projA[512];
static void t_xform(void)
{
    const u8 *list[NPRIM + NSHIPS];
    int i, f, k, nv;
    i16 rot[9];
    long r;
    i16 pz;
    begin_test(7);
    list[0] = model_pyramid; list[1] = model_cube; list[2] = model_octa; list[3] = model_ship; list[4] = model_prism;
    for (i = 0; i < NSHIPS; i++) list[NPRIM + i] = ships[i].m;
    for (i = 0; i < NPRIM + NSHIPS; i++) {
        for (f = 0; f < 8; f++) {
            i16 w = (i16)(4 * rr(8, 64)), h = (i16)rr(32, 200);
            ql3d_init_c(bufA, (u8 *)0, 0, 0, w, h); ql3d_set_projection_c((i16)rr(40, 300), (i16)rr(150, 256));
            r = ((long)list[i][2] << 8) | list[i][3];
            pz = (i16)(rr((int)(r + 70), (int)(4 * r + 200)));
            ql3d_mat_euler_c(rot, (u8)rnd(), (u8)rnd(), (u8)rnd());
            ql3d_begin_c(0);
            if (ql3d_prepare_c(list[i], rot, (i16)rr(-30, 30), (i16)rr(-30, 30), pz) <= 0) continue;
            nv = list[i][0];
            for (k = 0; k < 512; k++) ql3d_proj[k] = (i16)0x5555;
            ql3d_xform(list[i]);
            for (k = 0; k < 4 * nv; k++) projA[k] = ql3d_proj[k];
            for (k = 0; k < 512; k++) ql3d_proj[k] = (i16)0x5555;
            ql3d_xform_c(list[i]);
            for (k = 0; k < nv; k++) check(projA[4*k] == ql3d_proj[4*k] && projA[4*k+1] == ql3d_proj[4*k+1] && projA[4*k+2] == ql3d_proj[4*k+2]);
        }
    }
    /* sinteticos: matriz y vertices aleatorios, z constante (m6..m8 = 0) para recorrer saturaciones y desbordes de divs */
    {
        static u8 mdl[6 + 3 * 60];
        for (i = 0; i < 300; i++) {
            ql3d_init_c(bufA, (u8 *)0, 0, 0, 128, 128);
            randfill(mdl, sizeof(mdl) & ~3);
            mdl[0] = 60;
            for (k = 0; k < 6; k++) ql3d_o.m[k] = (i16)rr(-16384, 16384);
            for (k = 6; k < 9; k++) ql3d_o.m[k] = 0;
            ql3d_o.tz = (i16)((i % 3 == 0) ? rr(1, 40) : rr(16, 32000));
            ql3d_o.tx = ((i32)rr(-30000, 30000) << 5); ql3d_o.ty = ((i32)rr(-30000, 30000) << 5);
            if (i % 2) { ql3d_o.tx = rr(-200, 200); ql3d_o.ty = rr(-200, 200); }
            ql3d_o.shx = (i16)rr(0, 14); ql3d_o.shz = (i16)rr(0, 14);
            for (k = 0; k < 240; k++) ql3d_proj[k] = (i16)0x5555;
            ql3d_xform(mdl);
            for (k = 0; k < 240; k++) projA[k] = ql3d_proj[k];
            ql3d_xform_c(mdl);
            for (k = 0; k < 60; k++) check(projA[4*k] == ql3d_proj[4*k] && projA[4*k+1] == ql3d_proj[4*k+1] && projA[4*k+2] == ql3d_proj[4*k+2]);
        }
    }
    end_test();
}

/* ---- 8/9: poly y tri (comparacion de pixeles, estado y valor devuelto) ---- */
static i16 gpts[32];
static void gen_poly(int n, int mode, int w, int h, i16 *p)
{
    int k, j, cx, cy, rx, ry, ang[16], t;
    switch (mode) {
    case 0: case 4:                                 /* convexo: n puntos de una elipse, ordenados por angulo */
        cx = rr(-10, w + 10); cy = rr(-10, h + 10); rx = rr(1, 130); ry = rr(1, 130);
        if (mode == 4) { rx = rr(1, 8); ry = rr(1, 8); }
        for (k = 0; k < n; k++) ang[k] = rr(0, 255);
        for (k = 1; k < n; k++) { t = ang[k]; for (j = k; j > 0 && ang[j - 1] > t; j--) ang[j] = ang[j - 1]; ang[j] = t; }
        for (k = 0; k < n; k++) {
            p[2 * k]     = (i16)(cx + (int)(((long)rx * ql3d_sintab[ang[k] + 64]) >> 14));
            p[2 * k + 1] = (i16)(cy + (int)(((long)ry * ql3d_sintab[ang[k]]) >> 14));
        }
        break;
    case 1:                                         /* puntos cualesquiera dentro y alrededor de la ventana */
        for (k = 0; k < n; k++) { p[2 * k] = (i16)rr(-5, w + 5); p[2 * k + 1] = (i16)rr(-5, h + 5); }
        break;
    case 2:                                         /* muy lejos de la ventana */
        for (k = 0; k < n; k++) { p[2 * k] = (i16)rr(-400, 600); p[2 * k + 1] = (i16)rr(-400, 600); }
        break;
    default:                                        /* x enorme, y normal: pendientes grandes */
        for (k = 0; k < n; k++) { p[2 * k] = (i16)rr(-16000, 16000); p[2 * k + 1] = (i16)rr(-30, h + 30); }
        break;
    }
    if (rnd() & 1) for (k = 0; k < n / 2; k++) {   /* sentido contrario */
        t = p[2 * k]; p[2 * k] = p[2 * (n - 1 - k)]; p[2 * (n - 1 - k)] = (i16)t;
        t = p[2 * k + 1]; p[2 * k + 1] = p[2 * (n - 1 - k) + 1]; p[2 * (n - 1 - k) + 1] = (i16)t;
    }
}

static void t_fill(int tri)
{
    int i, n, mode, ts;
    i32 r1, r2;
    u32 pe, po;
    begin_test(tri ? 9 : 8);
    for (i = 0; i < (tri ? 2500 : 1500); i++) {
        i16 w = (i16)(4 * rr(2, 64)), h = (i16)rr(4, 256);
        if (i % 5 == 0) { w = 64; h = 64; }
        n = tri ? 3 : rr(4, 9);
        if (!tri && i % 50 == 0) n = rr(10, 15);
        mode = (i % 11 == 0) ? 3 : ((i % 7 == 0) ? 2 : ((i % 3 == 0) ? 1 : ((i % 13 == 0) ? 4 : 0)));
        ts = rnd() & 1;
        gen_poly(n, mode, w, h, gpts);
#ifdef TRACE
        PROF_MARK(230); D16(i); D16(w); D16(h); D16(n); D16(mode); D16(ts);
        { int q; for (q = 0; q < 2 * n; q++) D16(gpts[q]); }
#endif
        pe = (u32)(rnd() & 0xffff); pe = (pe << 16) | pe; po = (u32)(rnd() & 0xffff); po = (po << 16) | po;
        randfill(bufB, 32768L);
        ql3d_init_c(bufA, (u8 *)0, 0, 0, w, h); ql3d_begin_c(0);
        bufcpy(bufA, bufB, 32768L); stB = ql3d_s;
        if (tri) r1 = ql3d_tri(&gpts[0], &gpts[2], &gpts[4], pe, po, ts);
        else r1 = ql3d_poly(n, gpts, pe, po, ts);
        stA = ql3d_s; bufcpy(bufC, bufA, 32768L);
        bufcpy(bufA, bufB, 32768L); ql3d_s = stB;
        if (tri) r2 = ql3d_tri_c(&gpts[0], &gpts[2], &gpts[4], pe, po, ts);
        else r2 = ql3d_poly_c(n, gpts, pe, po, ts);
        { long bd = bufcmp(bufC, bufA, 32768L); int sd = stcmp(&stA, &ql3d_s);
          if (r1 != r2 || bd >= 0 || sd >= 0) {
              nfail++;
              if (firstfail < 0) firstfail = i;
          } ncase++; }
    }
    end_test();
}

/* ---- 10: lineas (recorte + trazado) ---- */
static void t_line(void)
{
    int i, mode;
    begin_test(10);
    for (i = 0; i < 1500; i++) {
        i16 w = (i16)(4 * rr(1, 64)), h = (i16)rr(1, 256), c = (i16)rr(0, 15), x0, y0, x1, y1;
        mode = i % 7;
        switch (mode) {
        case 0: x0 = (i16)rr(0, w - 1); y0 = (i16)rr(0, h - 1); x1 = (i16)rr(0, w - 1); y1 = (i16)rr(0, h - 1); break;
        case 1: x0 = (i16)rr(-10, w + 10); y0 = (i16)rr(-10, h + 10); x1 = (i16)rr(-10, w + 10); y1 = (i16)rr(-10, h + 10); break;
        case 2: x0 = (i16)rr(-400, 600); y0 = (i16)rr(-400, 600); x1 = (i16)rr(-400, 600); y1 = (i16)rr(-400, 600); break;
        case 3: x0 = (i16)rr(-32000, 32000); y0 = (i16)rr(-32000, 32000); x1 = (i16)rr(-32000, 32000); y1 = (i16)rr(-32000, 32000); break;
        case 4: x0 = (i16)rr(-16384, 16383); y0 = (i16)rr(-40, h + 40); x1 = (i16)rr(-16384, 16383); y1 = (i16)rr(-40, h + 40); break;
        case 5: x0 = (i16)rr(-3, w + 2); y0 = (i16)rr(-3, h + 2); x1 = (rnd() & 1) ? x0 : (i16)rr(-3, w + 2); y1 = (rnd() & 1) ? y0 : (i16)rr(-3, h + 2); break;
        default: x0 = (i16)rr(0, w - 1); y0 = (i16)rr(0, h - 1); x1 = (i16)(x0 + rr(-3, 3)); y1 = (i16)(y0 + rr(-3, 3)); break;
        }
        randfill(bufB, 32768L);
        ql3d_init_c(bufA, (u8 *)0, 0, 0, w, h); ql3d_begin_c(0);
        bufcpy(bufA, bufB, 32768L); stB = ql3d_s;
        ql3d_line(x0, y0, x1, y1, c);
        stA = ql3d_s; bufcpy(bufC, bufA, 32768L);
        bufcpy(bufA, bufB, 32768L); ql3d_s = stB;
        ql3d_line_c(x0, y0, x1, y1, c);
        check(stcmp(&stA, &ql3d_s) < 0 && bufcmp(bufC, bufA, 32768L) < 0);
    }
    end_test();
}

/* ---- 11/12/13: prepare, draw, draw_wire ---- */
#define NM (NPRIM + NSHIPS)
static const u8 *mlist[NM];
static void mlist_init(void)
{
    int i;
    mlist[0] = model_pyramid; mlist[1] = model_cube; mlist[2] = model_octa; mlist[3] = model_ship; mlist[4] = model_prism;
    for (i = 0; i < NSHIPS; i++) mlist[NPRIM + i] = ships[i].m;
}
static void set_pats(int model)
{
    int k;
    ql3d_pat_default_c();
    if (model >= NPRIM) for (k = 0; k < 40; k++) ql3d_pat_set_c((i16)k, ship_pat[k][0], ship_pat[k][1]);
}
static ql3d_obj oA;
static void t_draw(int what)                 /* 0 prepare, 1 draw, 2 draw_wire */
{
    int i, m, k;
    i16 rot[9];
    begin_test(11 + what);
    mlist_init();
    for (i = 0; i < 700; i++) {
        i16 w = (i16)(4 * rr(4, 64)), h = (i16)rr(32, 256), x0, y0, px, py, pz, focal = (i16)rr(40, 300), asp = (i16)rr(150, 256), colr = (i16)rr(0, 7);
        long rad;
        i32 r1, r2;
        x0 = (i16)(4 * rr(0, (256 - w) / 4)); y0 = (i16)rr(0, 256 - h);
        m = rr(0, NM - 1);
        rad = ((long)mlist[m][2] << 8) | mlist[m][3];
        set_pats(m);
        ql3d_mat_euler_c(rot, (u8)rnd(), (u8)rnd(), (u8)rnd());
        k = i % 8;
        px = (i16)rr(-60, 60); py = (i16)rr(-60, 60); pz = (i16)rr((int)rad + 66, (int)(4 * rad + 200));
        if (k == 1) { px = (i16)rr(-400, 400); py = (i16)rr(-400, 400); }
        if (k == 2) pz = (i16)rr(16, (int)rad + 70);                      /* plano cercano */
        if (k == 3) pz = (i16)rr(20000, 32700);                           /* lejano: puntos y ZMAX */
        if (k == 4) { px = (i16)rr(-32000, 32000); py = (i16)rr(-32000, 32000); pz = (i16)rr((int)rad + 64, (int)rad + 400); }
        if (k == 5) { pz = (i16)rr((int)rad * 20 + 100, 31000); px = (i16)rr(-300, 300); py = (i16)rr(-300, 300); }   /* sub-pixel */
        ql3d_init_c(bufA, (u8 *)0, x0, y0, w, h); ql3d_set_projection_c(focal, asp); ql3d_set_znear_c((i16)rr(16, 100));
        set_pats(m);
        randfill(bufB, 32768L);
        ql3d_begin_c((u16)(rnd() & 7));
        bufcpy(bufA, bufB, 32768L); ql3d_s.alt = (i16)(rnd() & 1); stB = ql3d_s;
        randfill((u8 *)&ql3d_o, 32);
        { ql3d_obj sv = ql3d_o; oA = sv; }
        if (what == 0) r1 = ql3d_prepare(mlist[m], rot, px, py, pz);
        else if (what == 1) r1 = ql3d_draw(mlist[m], rot, px, py, pz);
        else r1 = ql3d_draw_wire(mlist[m], rot, px, py, pz, colr);
        stA = ql3d_s; bufcpy(bufC, bufA, 32768L);
        { ql3d_obj got = ql3d_o; ql3d_o = oA; oA = got; }                 /* oA = resultado asm ; ql3d_o = estado previo */
        bufcpy(bufA, bufB, 32768L); ql3d_s = stB;
        if (what == 0) r2 = ql3d_prepare_c(mlist[m], rot, px, py, pz);
        else if (what == 1) r2 = ql3d_draw_c(mlist[m], rot, px, py, pz);
        else r2 = ql3d_draw_wire_c(mlist[m], rot, px, py, pz, colr);
        {
            int ok = (r1 == r2) && stcmp(&stA, &ql3d_s) < 0 && bufcmp(bufC, bufA, 32768L) < 0;
            if (ok && r2 > 0) ok = (bufcmp((u8 *)&oA, (u8 *)&ql3d_o, 32L) < 0);
            if (!ok) { nfail++; if (firstfail < 0) firstfail = (what == 0) ? i : i; } ncase++;
        }
    }
    end_test();
}

/* ---- 14: escena ---- */
static i16 srot[40][9];
static void t_scene(void)
{
    int i, k, n;
    i32 c1, c2;
    i16 r1[40], r2[40];
    u8 ordA[32];
    begin_test(14);
    mlist_init();
    for (i = 0; i < 60; i++) {
        i16 w = (i16)(4 * rr(16, 64)), h = (i16)rr(64, 256);
        n = rr(0, 36);
        for (k = 0; k < n; k++) ql3d_mat_euler_c(srot[k], (u8)rnd(), (u8)rnd(), (u8)rnd());
        set_pats(NPRIM + 3);
        ql3d_init_c(bufA, (u8 *)0, 0, 0, w, h);
        randfill(bufB, 32768L); ql3d_begin_c(0); bufcpy(bufA, bufB, 32768L); stB = ql3d_s;
        ql3d_scene_reset();
        for (k = 0; k < n; k++) { int m = rr(0, NM - 1); long rad = ((long)mlist[m][2] << 8) | mlist[m][3];
            r1[k] = ql3d_scene_add(mlist[m], srot[k], (i16)rr(-50, 50), (i16)rr(-50, 50), (i16)rr((int)rad + 66, (int)(3 * rad + 300))); }
        for (k = 0; k < 32; k++) ordA[k] = ql3d_order[k];
        c1 = ql3d_scene_draw(); stA = ql3d_s; bufcpy(bufC, bufA, 32768L);
        k = ql3d_nscene;
        rs = rs;                                            /* la referencia repite los mismos objetos: se leen de la escena ya llena */
        { ql3d_sobj sv[32]; int q; for (q = 0; q < 32; q++) sv[q] = ql3d_scene[q];
          bufcpy(bufA, bufB, 32768L); ql3d_s = stB;
          ql3d_scene_reset_c();
          for (q = 0; q < k; q++) r2[q] = ql3d_scene_add_c(sv[q].model, sv[q].rot, sv[q].x, sv[q].y, sv[q].z);
        }
        c2 = ql3d_scene_draw_c();
        { int ok = (c1 == c2) && ql3d_nscene == k && stcmp(&stA, &ql3d_s) < 0 && bufcmp(bufC, bufA, 32768L) < 0;
          for (n = 0; n < 32; n++) if (ordA[n] != ql3d_order[n] && n < k) ok = 0;
          for (n = 0; n < k; n++) if (r1[n] != r2[n]) ok = 0;
          if (!ok) { nfail++; if (firstfail < 0) firstfail = i; } ncase++; }
    }
    end_test();
}

int main(void)
{
    PROF_MARK(250);
    if (GROUPS & 0x0001) t_layout();
    if (GROUPS & 0x0002) t_small();
    if (GROUPS & 0x0004) t_init();
    if (GROUPS & 0x0008) t_frame();
    if (GROUPS & 0x0010) t_clearblit();
    if (GROUPS & 0x0020) t_mats();
    if (GROUPS & 0x0040) t_plot();
    if (GROUPS & 0x0080) t_xform();
    if (GROUPS & 0x0100) t_fill(1);
    if (GROUPS & 0x0200) t_fill(0);
    if (GROUPS & 0x0400) t_line();
    if (GROUPS & 0x0800) t_draw(0);
    if (GROUPS & 0x1000) t_draw(1);
    if (GROUPS & 0x2000) t_draw(2);
    if (GROUPS & 0x4000) t_scene();
    PROF_MARK(255);
    for (;;) { }
    return 0;
}
