/* t_asm.c -- en el QL (sQLux): compara el ensamblador con la referencia en C (qt_use_asm = 0/1) con datos aleatorios.
 * Salida por marcas (qprof.h): 250 al empezar; por prueba: id, fallos (4 nibbles), primer caso fallido (4 nibbles); 255 = fin. Informe: t_report.py */
#define offsetof(t, m) ((long)&((t *)0)->m)
#include "qprof.h"
#include "qltext.h"
#include "qltext_fonts.h"

static const unsigned char *fonts[] = {
    qtf_elite8, qtf_fs5x7, qtf_xcom_s, qtf_xcom_l, qtf_scumm_v2, qtf_scumm_v3, qtf_scumm_v5, qtf_scumm_big,
    qtf_scumm_v2_4c, qtf_scumm_v3_4c, qtf_scumm_v5_4c, qtf_scumm_big_4c
};
#define NFONTS 12

static unsigned long rs = 20261128UL;
static unsigned rnd(void) { rs = rs * 1103515245UL + 12345UL; return (unsigned)((rs >> 16) & 0x7fff); }
static int rr(int lo, int hi) { return lo + (int)(rnd() % (unsigned)(hi - lo + 1)); }

static int nfail, firstfail, curtest, ncase;
static void begin_test(int id) { curtest = id; nfail = 0; firstfail = -1; ncase = 0; }
static void end_test(void)
{
    int ff = firstfail < 0 ? 0 : firstfail + 1, k;
    PROF_MARK(curtest);
    for (k = 12; k >= 0; k -= 4) PROF_MARK((nfail >> k) & 15);
    for (k = 12; k >= 0; k -= 4) PROF_MARK((ff >> k) & 15);
}
static void check(int ok) { if (!ok) { nfail++; if (firstfail < 0) firstfail = ncase; } ncase++; }

static unsigned char base[32768], sa[32768], sb[32768];
static char txt[200];

static void randtext(int n)
{
    int i;
    for (i = 0; i < n; i++) txt[i] = (char)(rr(0, 9) ? rr(32, 126) : rr(1, 255));
    txt[n] = 0;
    for (i = 0; i < n; i++) if (txt[i] == 0 || txt[i] == '\n') txt[i] = 'x';
}
/* buffers alineados a par y multiplos de 4: se copian y comparan palabras largas (4 veces menos instrucciones) */
static void bufcpy(unsigned char *d, const unsigned char *s, long n)
{
    unsigned long *p = (unsigned long *)d;
    const unsigned long *q = (const unsigned long *)s;
    long i, m = n >> 2;
    for (i = 0; i < m; i++) p[i] = q[i];
}
static int bufsame(const unsigned char *a, const unsigned char *b, long n)
{
    const unsigned long *p = (const unsigned long *)a, *q = (const unsigned long *)b;
    long i, m = n >> 2;
    for (i = 0; i < m; i++) if (p[i] != q[i]) return 0;
    return 1;
}

static void randfill(unsigned char *d, long n)
{
    unsigned long *p = (unsigned long *)d, v = rs;
    long i;
    for (i = 0; i < (n >> 2); i++) { v = v * 1103515245UL + 12345UL; p[i] = v ^ (v << 13); }
    rs = v;
}

/* 0: desplazamientos de las estructuras que lee el ensamblador */
static void t_layout(void)
{
    begin_test(0);
    check(sizeof(qt_glyph) == 8 && offsetof(qt_glyph, x) == 4);
    check(offsetof(qt_js, extra) == 0 && offsetof(qt_js, rem) == 4 && offsetof(qt_js, nsp) == 8 && offsetof(qt_js, acc) == 12 && offsetof(qt_js, unit) == 16);
    check(offsetof(qt_job, dst) == 0 && offsetof(qt_job, stride) == 4 && offsetof(qt_job, gl) == 8 && offsetof(qt_job, r0) == 12 &&
          offsetof(qt_job, nrows) == 16 && offsetof(qt_job, rowbytes) == 20 && offsetof(qt_job, nl) == 24 && offsetof(qt_job, l0) == 28 &&
          offsetof(qt_job, l1) == 32 && offsetof(qt_job, clip) == 36 && offsetof(qt_job, box) == 40 && offsetof(qt_job, mode) == 44 &&
          offsetof(qt_job, pw) == 48 && offsetof(qt_job, qw) == 52 && offsetof(qt_job, buf) == 56);
    check(offsetof(qt_cjob, dst) == 0 && offsetof(qt_cjob, stride) == 4 && offsetof(qt_cjob, blob) == 8 && offsetof(qt_cjob, s) == 12 &&
          offsetof(qt_cjob, n) == 16 && offsetof(qt_cjob, nrows) == 20 && offsetof(qt_cjob, mode) == 24 && offsetof(qt_cjob, pw) == 28 &&
          offsetof(qt_cjob, qw) == 32 && offsetof(qt_cjob, fm) == 36);
    end_test();
}

/* 1: qt_layout_a = qt_layout_c (lista, x final y estado del justificado) */
static void t_lay(int iters)
{
    static qt_glyph ga[100], gb[100];
    qt_js ja, jb;
    int it, n, k, ok, fi, x;
    long xa, xb;
    begin_test(1);
    for (it = 0; it < iters; it++) {
        n = rr(0, 96);
        randtext(n);
        fi = rr(0, NFONTS - 1);
        x = rr(-50, 300);
        ja.extra = rr(0, 5); ja.rem = rr(0, 4); ja.nsp = rr(1, 9); ja.acc = rr(0, 8); ja.unit = rr(1, 8);
        if (rr(0, 2) == 0) { ja.extra = 0; ja.rem = 0; }
        jb = ja;
        xa = qt_layout_a(fonts[fi], (const unsigned char *)txt, n, x, &ja, ga);
        xb = qt_layout_c(fonts[fi], (const unsigned char *)txt, n, x, &jb, gb);
        ok = (xa == xb) && ja.acc == jb.acc;
        for (k = 0; ok && k < 100; k++) {
            if (ga[k].rec != gb[k].rec || (ga[k].rec && ga[k].x != gb[k].x)) ok = 0;
            if (!gb[k].rec) break;
        }
        check(ok);
    }
    end_test();
}

/* 2: operaciones publicas con C y con ensamblador sobre la misma pantalla aleatoria */
static void one_op(qt_ctx *c, int op, int x, int y, int w, int n)
{
    switch (op) {
    case 0: qt_puts_n(c, x, y, txt, n); break;
    case 1: qt_just(c, x, y, w, txt); break;
    case 2: qt_putsa(c, x, y, txt, rr(0, 2)); break;
    case 3: qt_para(c, x, y, w, txt, 3); break;
    default: qt_at(c, x, y); qt_print(c, txt); break;
    }
}

static void t_ops(int iters)
{
    qt_font f;
    qt_ctx a, b;
    int it, mode, fi, x, y, n, w, op, ink, paper, xr, fl, cx0, cy0, cx1, cy1, W;
    unsigned long seed;
    begin_test(2);
    for (it = 0; it < iters; it++) {
        mode = (it & 1) ? 8 : 4;
        W = mode == 8 ? 256 : 512;
        fi = rr(0, NFONTS - 1);
        qt_font_init(&f, fonts[fi]);
        cx0 = rr(0, 3) ? 0 : rr(0, W / 2); cx1 = rr(0, 3) ? W : rr(cx0 + 1, W);
        cy0 = rr(0, 3) ? 0 : rr(0, 100); cy1 = rr(0, 3) ? 256 : rr(cy0 + 1, 256);
        n = rr(0, 3) ? rr(0, 40) : rr(0, 150);
        randtext(n);
        x = rr(0, 4) ? rr(-30, W - 10) : rr(-300, W + 50);
        y = rr(0, 4) ? rr(-8, 250) : rr(-40, 276);
        w = rr(20, W);
        ink = rr(0, 7);
        paper = rr(0, 2) == 0 ? -1 : rr(0, 7);
        xr = rr(0, 4) == 0;
        fl = 0;
        if (rr(0, 4) == 0) fl |= QT_F_SHADOW;
        if (rr(0, 6) == 0) fl |= QT_F_OUTLINE;
        if (rr(0, 3) == 0) fl |= QT_F_CELLS;
        if (rr(0, 3) == 0) fl |= QT_F_CTRL;
        if (rr(0, 3) == 0) fl |= QT_F_NOWRAP;
        op = rr(0, 4);
        seed = rs;
        bufcpy(sa, base, 32768L);
        bufcpy(sb, base, 32768L);
        qt_open(&a, sa, mode);
        qt_open(&b, sb, mode);
        qt_set_font(&a, &f); qt_set_font(&b, &f);
        qt_set_clip(&a, cx0, cy0, cx1, cy1); qt_set_clip(&b, cx0, cy0, cx1, cy1);
        qt_set_colors(&a, ink, paper); qt_set_colors(&b, ink, paper);
        qt_set_edge(&a, rr(0, 7)); qt_set_edge(&b, a.edge);
        qt_set_xor(&a, xr); qt_set_xor(&b, xr);
        qt_set_flags(&a, fl); qt_set_flags(&b, fl);
        qt_use_asm = 0;
        one_op(&a, op, x, y, w, n);
        qt_use_asm = 1;
        rs = seed;
        one_op(&b, op, x, y, w, n);
        check(bufsame(sa, sb, 32768L));
    }
    qt_use_asm = 1;
    end_test();
}

/* 3: celdas alineadas (qt_cells8/4) con C y con ensamblador */
static void t_cells(int iters)
{
    static qt_u32 fm[256];
    static unsigned short mk[16] = { 0x0000, 0x0303, 0x0C0C, 0x0F0F, 0x3030, 0x3333, 0x3C3C, 0x3F3F, 0xC0C0, 0xC3C3, 0xCCCC, 0xCFCF, 0xF0F0, 0xF3F3, 0xFCFC, 0xFFFF };
    qt_cjob ja, jb;
    int it, n, mode, i, got_a, got_b;
    begin_test(3);
    for (i = 0; i < 256; i++) fm[i] = ((qt_u32)mk[i >> 4] << 16) | mk[i & 15];
    for (it = 0; it < iters; it++) {
        mode = (it & 1) ? 8 : 4;
        n = rr(1, 30);
        randtext(n);
        bufcpy(sa, base, 32768L);
        bufcpy(sb, base, 32768L);
        ja.dst = sa + (long)rr(0, 200) * 128 + (mode == 8 ? 4 : 2) * rr(0, 10);
        jb = ja;
        jb.dst = sb + (ja.dst - sa);
        ja.stride = jb.stride = 128;
        ja.blob = jb.blob = qtf_elite8;
        ja.s = jb.s = (const qt_u8 *)txt;
        ja.n = jb.n = n;
        ja.nrows = jb.nrows = rr(1, 8);
        ja.mode = jb.mode = rr(0, 2);
        ja.pw = jb.pw = rr(0, 65535);
        ja.qw = jb.qw = rr(0, 65535);
        ja.fm = jb.fm = fm;
        if (mode == 8) { got_a = (int)qt_cells8_c(&ja); got_b = (int)qt_cells8_a(&jb); }
        else { got_a = (int)qt_cells4_c(&ja); got_b = (int)qt_cells4_a(&jb); }
        check(got_a == got_b && bufsame(sa, sb, 32768L));
    }
    end_test();
}

#ifndef ITERS
#define ITERS 300
#endif

int main(void)
{
    PROF_MARK(250);
    randfill(base, 32768L);
    t_layout();
    t_lay(ITERS);
    t_cells(ITERS);
    t_ops(ITERS);
    PROF_MARK(255);
    return 0;
}
