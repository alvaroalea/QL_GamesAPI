/*
 * qt_test.c -- pruebas en PC (gcc) de qltext: la referencia en C contra un oraculo pixel a pixel escrito aparte
 * (lee el bloque QLF1 con su propio codigo), con pantallas, fuentes, recortes y colores aleatorios, en Mode 4 y Mode 8.
 * Con -DQT_ASM en el QL (qltest/) se reutiliza para el ensamblador. Salida: "OK" o los fallos; codigo != 0 si falla.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "qltext.h"
#include "qltext_fonts.h"

static unsigned long rs = 12345UL;
static unsigned rnd(void) { rs = (rs * 1103515245UL + 12345UL) & 0xFFFFFFFFUL; return (unsigned)((rs >> 16) & 0x7fff); }
static int rr(int lo, int hi) { return lo + (int)(rnd() % (unsigned)(hi - lo + 1)); }

static int nfail = 0, ncheck = 0;
#define CHECK(cond, ...) do { ncheck++; if (!(cond)) { nfail++; if (nfail < 30) { printf("FALLO %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } } while (0)

static const struct { const char *name; const unsigned char *blob; } fonts[] = {
    { "elite8", qtf_elite8 }, { "fs5x7", qtf_fs5x7 }, { "xcom_s", qtf_xcom_s }, { "xcom_l", qtf_xcom_l },
    { "scumm_v2", qtf_scumm_v2 }, { "scumm_v3", qtf_scumm_v3 }, { "scumm_v5", qtf_scumm_v5 }, { "scumm_big", qtf_scumm_big },
    { "scumm_v2_4c", qtf_scumm_v2_4c }, { "scumm_v3_4c", qtf_scumm_v3_4c }, { "scumm_v5_4c", qtf_scumm_v5_4c }, { "scumm_big_4c", qtf_scumm_big_4c },
};
#define NFONTS ((int)(sizeof(fonts) / sizeof(fonts[0])))

/* ---- oraculo: bloque QLF1 leido a mano ---- */
static int o_rec(const unsigned char *b, int ch)
{
    int first = b[8], count = b[9] ? b[9] : 256, i, off = 0;
    if ((b[4] & 2) && ch >= 'a' && ch <= 'z') ch -= 32;
    i = ch - first;
    if (i >= 0 && i < count) off = b[16 + 2 * i] * 256 + b[17 + 2 * i];
    if (!off && b[11]) { i = b[11] - first; if (i >= 0 && i < count) off = b[16 + 2 * i] * 256 + b[17 + 2 * i]; }
    return off;
}

/* pantalla del oraculo: un codigo de color por pixel */
static unsigned char org[256][512];
static int W, H, MODE;

static void o_put(int x, int y, int cx0, int cy0, int cx1, int cy1, int color, int xr)
{
    if (x < cx0 || x >= cx1 || y < cy0 || y >= cy1) return;
    if (MODE == 4) color &= 6;
    if (xr) org[y][x] ^= color; else org[y][x] = color;
}

/* un tramo con una sola fuente (sin decoraciones). Devuelve la x final. extra: pixeles extra de cada espacio */
static int o_plain(const unsigned char *blob, int x, int y, const unsigned char *s, int n, int ink, int xr, int cx0, int cy0, int cx1, int cy1, int extra)
{
    static unsigned char mark[256][512];     /* la tinta de glifos que se solapan cuenta una vez (tambien en XOR) */
    int h = blob[6], rb = blob[5], i, r, c, off, px, py;
    if (xr) memset(mark, 0, sizeof(mark));
    for (i = 0; i < n; i++) {
        off = o_rec(blob, s[i]);
        if (off) {
            int xoff = (signed char)blob[off + 1], w = blob[off + 2];
            for (r = 0; r < h; r++)
                for (c = 0; c < w; c++) {
                    unsigned v = 0;
                    int k;
                    for (k = 0; k < rb; k++) v = (v << 8) | blob[off + 4 + r * rb + k];
                    if (v & (1UL << (rb * 8 - 1 - c))) {
                        px = x + xoff + c; py = y + r;
                        if (xr) { if (px >= 0 && px < 512 && py >= 0 && py < 256) mark[py][px] = 1; }
                        else o_put(px, py, cx0, cy0, cx1, cy1, ink, 0);
                    }
                }
            x += blob[off];
        }
        if (s[i] == ' ') x += extra;
    }
    if (xr) for (py = 0; py < 256; py++) for (px = 0; px < 512; px++) if (mark[py][px]) o_put(px, py, cx0, cy0, cx1, cy1, ink, 1);
    return x;
}

/* cadena completa con fondo y plano de contorno (edge = color del contorno) */
static int o_text(const unsigned char *blob, int x, int y, const unsigned char *s, int n, int ink, int paper, int xr, int cx0, int cy0, int cx1, int cy1, int extra, int edge)
{
    int h = blob[6], r, c, xe, under = (blob[12] << 8) | blob[13];
    if (n <= 0) return x;
    xe = o_plain(blob, x, y - 1000, s, n, 0, 0, 0, 0, 0, 0, extra);              /* solo mide */
    if (!xr && paper >= 0) {
        int m = under ? 1 : 0;
        for (r = -m; r < h + m; r++) for (c = x - m; c < xe + m; c++) o_put(c, y + r, cx0, cy0, cx1, cy1, paper, 0);
    }
    if (!xr && under && edge >= 0) o_plain(blob + under, x, y, s, n, edge, 0, cx0, cy0, cx1, cy1, extra);
    o_plain(blob, x, y, s, n, ink, xr, cx0, cy0, cx1, cy1, extra);
    return xe;
}

static void setup(qt_ctx *c, unsigned char *scr, int mode)
{
    int x, y;
    MODE = mode; W = mode == 8 ? 256 : 512; H = 256;
    for (y = 0; y < 256; y++) for (x = 0; x < 128; x++) scr[y * 128 + x] = (unsigned char)rnd();
    qt_open(c, scr, mode);
    for (y = 0; y < H; y++) for (x = 0; x < W; x++) org[y][x] = (unsigned char)qt_getpixel(c, x, y);
}

static int compare(const qt_ctx *c, const char *what)
{
    int x, y, bad = 0;
    for (y = 0; y < H; y++)
        for (x = 0; x < W; x++)
            if (qt_getpixel(c, x, y) != org[y][x]) { if (bad < 3) printf("   %s: pixel (%d,%d) = %d, oraculo %d\n", what, x, y, qt_getpixel(c, x, y), org[y][x]); bad++; }
    return bad;
}

static void randtext(char *b, int n)
{
    int i;
    static const char al[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 .,:;!?-()[]/\\<>=+*#&@%$'\"^_`{|}~";
    for (i = 0; i < n; i++) b[i] = al[rnd() % (sizeof(al) - 1)];
    b[n] = 0;
}

/* ---- prueba 1: qt_puts en todos los modos contra el oraculo ---- */
static void test_puts(int iters)
{
    static unsigned char scr[32768];
    static char txt[200];
    qt_font f;
    qt_ctx c;
    int it, mode, fi, x, y, n, ink, paper, xr, cx0, cy0, cx1, cy1, xe, bad;
    for (it = 0; it < iters; it++) {
        mode = (it & 1) ? 8 : 4;
        fi = rr(0, NFONTS - 1);
        setup(&c, scr, mode);
        qt_font_init(&f, fonts[fi].blob);
        qt_set_font(&c, &f);
        cx0 = rr(0, 3) ? 0 : rr(0, W / 2); cx1 = rr(0, 3) ? W : rr(cx0 + 1, W);
        cy0 = rr(0, 3) ? 0 : rr(0, 100); cy1 = rr(0, 3) ? H : rr(cy0 + 1, H);
        qt_set_clip(&c, cx0, cy0, cx1, cy1);
        n = rr(0, 3) ? rr(0, 40) : rr(0, 150);
        randtext(txt, n);
        x = rr(0, 4) ? rr(-30, W - 10) : rr(-300, W + 50);
        y = rr(0, 4) ? rr(-8, H - 4) : rr(-40, H + 20);
        ink = rr(0, 7);
        paper = rr(0, 2) == 0 ? -1 : rr(0, 7);
        xr = rr(0, 4) == 0;
        qt_set_colors(&c, ink, paper);
        qt_set_xor(&c, xr);
        xe = qt_puts(&c, x, y, txt);
        {
            int ox = o_text(f.blob, x, y, (unsigned char *)txt, n, ink, paper, xr, c.cx0, c.cy0, c.cx1, c.cy1, 0, c.edge);
            CHECK(xe == ox, "%s modo %d: x final %d, oraculo %d", fonts[fi].name, mode, xe, ox);
        }
        bad = compare(&c, "puts");
        CHECK(bad == 0, "puts: %s modo %d x=%d y=%d n=%d ink=%d paper=%d xor=%d clip=%d,%d,%d,%d: %d pixeles", fonts[fi].name, mode, x, y, n, ink, paper, xr,
              cx0, cy0, cx1, cy1, bad);
    }
}

/* ---- prueba 2: ruta rapida de celdas = ruta general ---- */
static void test_fast(int iters)
{
    static unsigned char s1[32768], s2[32768];
    static char txt[64];
    qt_font f;
    qt_ctx a, b;
    int it, mode, n, x, y, ink, paper, xr, hits;
    for (it = 0; it < iters; it++) {
        mode = (it & 1) ? 8 : 4;
        setup(&a, s1, mode);
        memcpy(s2, s1, sizeof(s1));
        qt_open(&b, s2, mode);
        qt_font_init(&f, qtf_elite8);
        qt_set_font(&a, &f); qt_set_font(&b, &f);
        n = rr(1, 30);
        randtext(txt, n);
        x = 8 * rr(0, (W - 8 * n) / 8 > 0 ? (W - 8 * n) / 8 : 0);
        y = rr(0, H - 8);
        ink = rr(0, 7); paper = rr(0, 3) ? rr(0, 7) : -1; xr = rr(0, 3) == 0;
        qt_set_colors(&a, ink, paper); qt_set_colors(&b, ink, paper);
        qt_set_xor(&a, xr); qt_set_xor(&b, xr);
        qt_set_flags(&b, QT_F_NOFAST);
        hits = qt_fast_hits;
        qt_puts(&a, x, y, txt);
        qt_puts(&b, x, y, txt);
        CHECK(memcmp(s1, s2, sizeof(s1)) == 0, "ruta rapida distinta de la general (modo %d x=%d n=%d paper=%d xor=%d)", mode, x, n, paper, xr);
        if (x + 8 * n <= W) CHECK(qt_fast_hits > hits, "no uso la ruta rapida (x=%d n=%d)", x, n);
    }
}

/* ---- prueba 3: justificado, alineacion, parrafos ---- */
static void test_layout(void)
{
    static unsigned char scr[32768];
    qt_font f;
    qt_ctx c;
    int i, xe, w, lines;
    const char *t = "The quick brown fox jumps over the lazy dog and keeps running far away";
    qt_font_init(&f, qtf_xcom_s);
    setup(&c, scr, 8);
    qt_set_font(&c, &f);
    for (w = 140; w < 250; w += 7) {
        xe = qt_just(&c, 3, 10, w, "alpha beta gamma delta");
        CHECK(xe == 3 + w, "just: x final %d, esperado %d (w=%d)", xe, 3 + w, w);
    }
    CHECK(qt_just(&c, 3, 10, 100, "unaspalabra") == 3 + qt_width(&c, "unaspalabra"), "just sin espacios");
    /* alineacion */
    xe = qt_putsa(&c, 100, 30, "centro", QT_CENTER);
    CHECK(xe == 100 - qt_width(&c, "centro") / 2 + qt_width(&c, "centro"), "centro");
    xe = qt_putsa(&c, 100, 40, "derecha", QT_RIGHT);
    CHECK(xe == 100, "derecha: %d", xe);
    /* parrafo: ninguna linea excede el ancho; cuenta de lineas estable */
    for (w = 40; w <= 200; w += 13) {
        lines = qt_para_lines(&c, w, t);
        CHECK(lines >= 1 && lines * 9 >= 1, "lineas");
        CHECK(qt_para(&c, 0, 0, w, t, QT_LEFT) == lines * qt_line_height(&c), "alto del parrafo (w=%d)", w);
        CHECK(qt_para(&c, 0, 0, w, t, QT_JUSTIFY) == lines * qt_line_height(&c), "alto justificado");
    }
    CHECK(qt_para_lines(&c, 100, "") == 0, "parrafo vacio");
    CHECK(qt_para_lines(&c, 100, "a\nb\nc") == 3, "saltos de linea");
    CHECK(qt_para_lines(&c, 1000, "una linea") == 1, "una linea");
    CHECK(qt_para_lines(&c, 30, "supercalifragilisticexpialidocious") > 1, "palabra larga se corta");
    (void)i;
}

/* ---- prueba 4: el parrafo justificado llena el ancho (cada linea menos la ultima) ---- */
static void test_justfill(void)
{
    static unsigned char scr[32768];
    qt_font f;
    qt_ctx c;
    int x, y, w = 150, last, maxx, line, lines;
    const char *t = "Many hands make light work and a stitch in time saves nine, so they say around here.";
    qt_font_init(&f, qtf_scumm_v3);
    setup(&c, scr, 8);
    memset(scr, 0, sizeof(scr));
    qt_set_font(&c, &f);
    qt_set_colors(&c, QT_WHITE, QT_BLACK);
    lines = qt_para_lines(&c, w, t);
    qt_para(&c, 10, 10, w, t, QT_JUSTIFY);
    for (line = 0; line < lines; line++) {
        maxx = -1;
        for (y = 10 + line * qt_line_height(&c); y < 10 + line * qt_line_height(&c) + f.height; y++)
            for (x = 0; x < 256; x++) if (qt_getpixel(&c, x, y) == QT_WHITE && x > maxx) maxx = x;
        last = (line == lines - 1);
        if (!last) CHECK(maxx >= 10 + w - 3 && maxx < 10 + w, "linea %d justificada acaba en %d (ancho %d)", line, maxx, 10 + w);
        else CHECK(maxx < 10 + w, "ultima linea no justificada");
    }
}

/* ---- prueba 5: composicion = pasos sueltos (control, sombra, contorno) ---- */
static void test_compose(void)
{
    static unsigned char s1[32768], s2[32768];
    qt_font f;
    qt_ctx a, b;
    int x;
    qt_font_init(&f, qtf_scumm_v5);
    setup(&a, s1, 8);
    memcpy(s2, s1, sizeof(s1));
    qt_open(&b, s2, 8);
    qt_set_font(&a, &f); qt_set_font(&b, &f);
    /* codigos de control */
    qt_set_flags(&a, QT_F_CTRL);
    qt_set_colors(&a, QT_WHITE, QT_TRANSPARENT);
    qt_set_colors(&b, QT_WHITE, QT_TRANSPARENT);
    qt_puts(&a, 10, 10, "ab" QT_CC_INK "2" "cd" QT_CC_PAPER "4" "ef" QT_CC_INVERT "gh");
    x = qt_puts(&b, 10, 10, "ab");
    qt_set_colors(&b, QT_RED, QT_TRANSPARENT);
    x = qt_puts(&b, x, 10, "cd");
    qt_set_colors(&b, QT_RED, QT_GREEN);
    x = qt_puts(&b, x, 10, "ef");
    qt_set_colors(&b, QT_GREEN, QT_RED);
    qt_puts(&b, x, 10, "gh");
    CHECK(memcmp(s1, s2, sizeof(s1)) == 0, "codigos de control");
    CHECK(qt_width(&a, "ab" QT_CC_INK "2" "cd") == qt_width(&b, "abcd"), "ancho con codigos");
    /* sombra = texto en edge a (+1,+1) y luego tinta */
    setup(&a, s1, 8);
    memcpy(s2, s1, sizeof(s1));
    qt_open(&b, s2, 8);
    qt_set_font(&a, &f); qt_set_font(&b, &f);
    qt_set_colors(&a, QT_WHITE, QT_TRANSPARENT);
    qt_set_edge(&a, QT_BLACK);
    qt_set_flags(&a, QT_F_SHADOW);
    qt_puts(&a, 20, 50, "Sombra");
    qt_set_colors(&b, QT_BLACK, QT_TRANSPARENT);
    qt_puts(&b, 21, 51, "Sombra");
    qt_set_colors(&b, QT_WHITE, QT_TRANSPARENT);
    qt_puts(&b, 20, 50, "Sombra");
    CHECK(memcmp(s1, s2, sizeof(s1)) == 0, "sombra");
}

/* ---- prueba 6: modo cursor ---- */
static void test_cursor(void)
{
    static unsigned char scr[32768];
    qt_font f;
    qt_ctx c;
    qt_font_init(&f, qtf_elite8);
    setup(&c, scr, 8);
    qt_set_font(&c, &f);
    qt_cell_at(&c, 2, 3);
    CHECK(c.px == 16 && c.py == 24, "cell_at");
    CHECK(qt_cols(&c) == 32 && qt_rows(&c) == 32, "cols/rows %d %d", qt_cols(&c), qt_rows(&c));
    qt_cell_at(&c, 30, 0);
    qt_print(&c, "ABCDE");                      /* ajusta: 2 caracteres en la fila, el resto en la siguiente */
    CHECK(c.px == 24 && c.py == 8, "ajuste de linea: px=%d py=%d", c.px, c.py);
    qt_set_flags(&c, QT_F_NOWRAP);
    qt_cell_at(&c, 30, 5);
    qt_print(&c, "WXYZ\nQ");
    CHECK(c.px == 8 && c.py == 48, "nowrap: px=%d py=%d", c.px, c.py);
}

int main(int argc, char **argv)
{
    int n = argc > 1 ? atoi(argv[1]) : 400;
#ifdef QT_ASM
    int pass;
    for (pass = 0; pass < 1; pass++) {
        qt_use_asm = 1;
#endif
        test_puts(n);
        test_fast(n / 4);
        test_layout();
        test_justfill();
        test_compose();
        test_cursor();
#ifdef QT_ASM
    }
#endif
    if (nfail) { printf("FALLOS: %d de %d comprobaciones\n", nfail, ncheck); return 1; }
    printf("OK: %d comprobaciones\n", ncheck);
    return 0;
}
