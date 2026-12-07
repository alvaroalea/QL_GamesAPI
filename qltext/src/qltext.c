/*
 * qltext.c -- libreria de texto para el QL: REFERENCIA EN C (manda sobre el ensamblador; ver doc/internals.md).
 *
 * Idea: el texto de una linea se compone, fila a fila, en un buffer de bits en RAM (1 bit por pixel, longs de 32 pixeles) y despues
 * se vuelca a la pantalla escribiendo cada palabra una sola vez (la memoria de pantalla del QL es lenta: no se lee salvo para
 * mezclar con lo que hay debajo). Eso da, sin coste extra: cualquier x, recorte exacto, fondo opaco sin leer la pantalla,
 * transparente y XOR con el mismo bucle. Las rutinas del nucleo (qt_layout, qt_rows8/4, qt_cells8/4) tienen version en ensamblador
 * con el mismo resultado bit a bit; el resto (maquetacion de alto nivel) es solo C.
 *
 * Pantalla: Mode 8 = palabra de 4 pixeles (byte par: G y flash; byte impar: R y B; pixel p en los bits 7-2p y 6-2p);
 *           Mode 4 = palabra de 8 pixeles (byte par: plano verde; byte impar: plano rojo).
 */
#include "qltext.h"

/* por omision la referencia en C aunque se compile con QT_ASM: qt_rows8_a/qt_rows4_a aun no estan verificados en el emulador
 * (ver claude/README.md, Estado); poner qt_use_asm = 1 para usar el ensamblador */
int qt_use_asm = 0;
int qt_fast_hits = 0;

#define NULL_ ((void *)0)

/* ---------------- acceso a memoria ---------------- */
#ifdef PLAT_QL
#define RD16(p) (*(volatile const qt_u16 *)(p))
#define WR16(p, v) (*(volatile qt_u16 *)(p) = (qt_u16)(v))
#define RD32(p) (*(const qt_u32 *)(p))
#define WR32(p, v) (*(qt_u32 *)(p) = (qt_u32)(v))
#else
static qt_u16 RD16(const qt_u8 *p) { return (qt_u16)((p[0] << 8) | p[1]); }
static void WR16(qt_u8 *p, qt_u32 v) { p[0] = (qt_u8)(v >> 8); p[1] = (qt_u8)v; }
static qt_u32 RD32(const qt_u8 *p) { return ((qt_u32)p[0] << 24) | ((qt_u32)p[1] << 16) | ((qt_u32)p[2] << 8) | p[3]; }
static void WR32(qt_u8 *p, qt_u32 v) { p[0] = (qt_u8)(v >> 24); p[1] = (qt_u8)(v >> 16); p[2] = (qt_u8)(v >> 8); p[3] = (qt_u8)v; }
#endif

/* mascara de pixeles de un nibble del Mode 8 (bit 3 = pixel izquierdo) */
static const qt_u16 maskw[16] = {
    0x0000, 0x0303, 0x0C0C, 0x0F0F, 0x3030, 0x3333, 0x3C3C, 0x3F3F,
    0xC0C0, 0xC3C3, 0xCCCC, 0xCFCF, 0xF0F0, 0xF3F3, 0xFCFC, 0xFFFF
};

/* ---------------- fuente ---------------- */
int qt_font_init(qt_font *f, const qt_u8 *b)
{
    int uo;
    if (!b || b[0] != 'Q' || b[1] != 'L' || b[2] != 'F' || b[3] != '1') return -1;
    f->blob = b;
    f->flags = b[4];
    f->rowbytes = b[5];
    f->height = b[6];
    f->ascent = b[7];
    f->first = b[8];
    f->count = b[9] ? b[9] : 256;
    f->line = b[10];
    f->defglyph = b[11];
    uo = (b[12] << 8) | b[13];
    f->ublob = uo ? b + uo : (const qt_u8 *)0;
    f->rowmask = (f->rowbytes == 4) ? 0xFFFFFFFFUL : 0xFFFF0000UL;
    return (f->rowbytes == 2 || f->rowbytes == 4) ? 0 : -1;
}

/* registro del glifo de un codigo o NULL: pliega a-z si la fuente lo pide y cae en el glifo por omision */
static const qt_u8 *glyph_rec(const qt_u8 *b, int ch)
{
    int first = b[8], count = b[9] ? b[9] : 256, i, off = 0;
    if ((b[4] & QT_FF_FOLDUP) && ch >= 'a' && ch <= 'z') ch -= 32;
    i = ch - first;
    if (i >= 0 && i < count) off = (b[16 + 2 * i] << 8) | b[17 + 2 * i];
    if (!off) {
        ch = b[11];
        if (!ch) return (const qt_u8 *)0;
        i = ch - first;
        if (i >= 0 && i < count) off = (b[16 + 2 * i] << 8) | b[17 + 2 * i];
        if (!off) return (const qt_u8 *)0;
    }
    return b + off;
}

/* ---------------- nucleo 1: maquetacion de un tramo ---------------- */
/* Coloca los glifos de s[0..n) desde x (relativa al origen del buffer); escribe una lista terminada en rec == NULL (los glifos sin tinta
 * y los ausentes no entran) y devuelve la x final. Los espacios reciben el ensanche del justificado (js). */
long qt_layout_c(const qt_u8 *blob, const qt_u8 *s, long n, long x, qt_js *js, qt_glyph *out)
{
    long i;
    const qt_u8 *r;
    for (i = 0; i < n; i++) {
        r = glyph_rec(blob, s[i]);
        if (r) {
            if (r[2]) { out->rec = r; out->x = (short)(x + (signed char)r[1]); out->pad = 0; out++; }
            x += r[0];
        }
        if (s[i] == ' ' && (js->extra || js->rem)) {
            x += js->extra;
            if (js->rem) {
                js->acc += js->rem;
                if (js->acc >= js->nsp) { js->acc -= js->nsp; x += js->unit; }
            }
        }
    }
    out->rec = (const qt_u8 *)0;
    return x;
}

/* ---------------- nucleo 2: filas de texto a la pantalla ---------------- */
/* compone la fila r de la lista en buf (nl + 1 longs) y la recorta con clip */
static void compose(const qt_job *j, long r, qt_u32 *buf)
{
    const qt_glyph *g;
    qt_u32 v;
    long i, p, s;
    for (i = 0; i <= j->nl; i++) buf[i] = 0;
    for (g = j->gl; g->rec; g++) {
        v = RD32(g->rec + 4 + r * j->rowbytes);
        if (j->rowbytes == 2) v &= 0xFFFF0000UL;
        p = g->x;
        if (!v || p >= j->nl * 32) continue;
        if (p < 0) {
            if (p <= -32) continue;
            v = (v << (-p)) & 0xFFFFFFFFUL;
            p = 0;
            if (!v) continue;
        }
        i = p >> 5;
        s = p & 31;
        buf[i] |= v >> s;
        if (s) buf[i + 1] |= (v << (32 - s)) & 0xFFFFFFFFUL;
    }
    for (i = 0; i < j->nl; i++) buf[i] &= j->clip[i];
}

void qt_rows8_c(qt_job *j)
{
    long r, i, k;
    qt_u32 v, b, m;
    qt_u8 *row, *a;
    unsigned P = (unsigned)j->pw, Q = (unsigned)j->qw, M, B, q, w;
    for (r = 0; r < j->nrows; r++) {
        compose(j, j->r0 + r, j->buf);
        row = j->dst + r * j->stride;
        for (i = j->l0; i <= j->l1; i++) {
            v = j->buf[i];
            if (j->mode == 1) {
                b = j->box[i] | v;                       /* la tinta que sobresale de la caja tambien se dibuja */
                if (!b) continue;
                for (k = 0; k < 8; k++) {
                    unsigned bn = (unsigned)((b >> (28 - 4 * k)) & 15);
                    if (!bn) continue;
                    M = maskw[(v >> (28 - 4 * k)) & 15];
                    B = maskw[bn];
                    q = Q ^ ((P ^ Q) & M);
                    a = row + i * 16 + k * 2;
                    if (bn == 15) w = q; else w = (RD16(a) & ~B & 0xFFFF) | (q & B);
                    WR16(a, w);
                }
            } else {
                if (!v) continue;
                for (k = 0; k < 8; k++) {
                    m = (v >> (28 - 4 * k)) & 15;
                    if (!m) continue;
                    M = maskw[m];
                    a = row + i * 16 + k * 2;
                    w = RD16(a);
                    if (j->mode == 2) w ^= (P & M); else w = (w & ~M & 0xFFFF) | (P & M);
                    WR16(a, w);
                }
            }
        }
    }
}

void qt_rows4_c(qt_job *j)
{
    long r, i, k;
    qt_u32 v, b;
    qt_u8 *row, *a;
    unsigned P = (unsigned)j->pw, Q = (unsigned)j->qw, M, B, q, w, bn, vn;
    for (r = 0; r < j->nrows; r++) {
        compose(j, j->r0 + r, j->buf);
        row = j->dst + r * j->stride;
        for (i = j->l0; i <= j->l1; i++) {
            v = j->buf[i];
            if (j->mode == 1) {
                b = j->box[i] | v;                       /* la tinta que sobresale de la caja tambien se dibuja */
                if (!b) continue;
                for (k = 0; k < 4; k++) {
                    bn = (unsigned)((b >> (24 - 8 * k)) & 255);
                    if (!bn) continue;
                    vn = (unsigned)((v >> (24 - 8 * k)) & 255);
                    M = vn | (vn << 8);
                    B = bn | (bn << 8);
                    q = Q ^ ((P ^ Q) & M);
                    a = row + i * 8 + k * 2;
                    if (bn == 255) w = q; else w = (RD16(a) & ~B & 0xFFFF) | (q & B);
                    WR16(a, w);
                }
            } else {
                if (!v) continue;
                for (k = 0; k < 4; k++) {
                    vn = (unsigned)((v >> (24 - 8 * k)) & 255);
                    if (!vn) continue;
                    M = vn | (vn << 8);
                    a = row + i * 8 + k * 2;
                    w = RD16(a);
                    if (j->mode == 2) w ^= (P & M); else w = (w & ~M & 0xFFFF) | (P & M);
                    WR16(a, w);
                }
            }
        }
    }
}

/* ---------------- nucleo 3: celdas alineadas (fuentes de avance 8, x multiplo de 8) ---------------- */
/* dibuja mientras los caracteres tengan glifo; devuelve cuantos */
long qt_cells8_c(qt_cjob *j)
{
    long n, r;
    const qt_u8 *rec;
    qt_u8 *a;
    qt_u32 P = ((qt_u32)(j->pw & 0xFFFF) << 16) | (j->pw & 0xFFFF), Q = ((qt_u32)(j->qw & 0xFFFF) << 16) | (j->qw & 0xFFFF), m, v;
    int rb = j->blob[5];
    for (n = 0; n < j->n; n++) {
        rec = glyph_rec(j->blob, j->s[n]);
        if (!rec) break;
        for (r = 0; r < j->nrows; r++) {
            m = j->fm[rec[4 + r * rb]];
            a = j->dst + r * j->stride + n * 4;
            if (j->mode == 1) v = Q ^ (m & (P ^ Q));
            else if (j->mode == 2) v = RD32(a) ^ (P & m);
            else { v = RD32(a); v ^= (v ^ P) & m; }
            WR32(a, v);
        }
    }
    return n;
}

long qt_cells4_c(qt_cjob *j)
{
    long n, r;
    const qt_u8 *rec;
    qt_u8 *a;
    unsigned P = (unsigned)j->pw & 0xFFFF, Q = (unsigned)j->qw & 0xFFFF, m, v;
    int rb = j->blob[5];
    for (n = 0; n < j->n; n++) {
        rec = glyph_rec(j->blob, j->s[n]);
        if (!rec) break;
        for (r = 0; r < j->nrows; r++) {
            m = rec[4 + r * rb];
            m |= m << 8;
            a = j->dst + r * j->stride + n * 2;
            if (j->mode == 1) v = Q ^ (m & (P ^ Q));
            else if (j->mode == 2) v = RD16(a) ^ (P & m);
            else { v = RD16(a); v ^= (v ^ P) & m; }
            WR16(a, v);
        }
    }
    return n;
}

/* ---------------- despacho C / ensamblador ---------------- */
static long do_layout(const qt_u8 *blob, const qt_u8 *s, long n, long x, qt_js *js, qt_glyph *out)
{
#ifdef QT_ASM
    if (qt_use_asm) return qt_layout_a(blob, s, n, x, js, out);
#endif
    return qt_layout_c(blob, s, n, x, js, out);
}
static void do_rows(int mode, qt_job *j)
{
#ifdef QT_ASM
    if (qt_use_asm) { if (mode == QT_MODE8) qt_rows8_a(j); else qt_rows4_a(j); return; }
#endif
    if (mode == QT_MODE8) qt_rows8_c(j); else qt_rows4_c(j);
}
static long do_cells(int mode, qt_cjob *j)
{
#ifdef QT_ASM
    if (qt_use_asm) return mode == QT_MODE8 ? qt_cells8_a(j) : qt_cells4_a(j);
#endif
    return mode == QT_MODE8 ? qt_cells8_c(j) : qt_cells4_c(j);
}

/* ---------------- estado interno ---------------- */
static qt_glyph gl_[QT_MAXRUN + 1];
static qt_u32 buf_[20], clip_[20], box_[20];
static qt_u32 fm_[256];                 /* mascara de 8 pixeles (Mode 8) de cada byte de fila */
static int fm_ok = 0;
static qt_js js_;                       /* ensanche de espacios del tramo en curso */

static void init_tables(void)
{
    int n;
    if (fm_ok) return;
    for (n = 0; n < 256; n++) fm_[n] = ((qt_u32)maskw[n >> 4] << 16) | maskw[n & 15];
    fm_ok = 1;
}

static unsigned colw(int mode, int c)
{
    if (mode == QT_MODE8) return ((c & 4) ? 0xAA00u : 0) | ((c & 2) ? 0x00AAu : 0) | ((c & 1) ? 0x0055u : 0);
    return ((c & 4) ? 0xFF00u : 0) | ((c & 2) ? 0x00FFu : 0);
}

/* pone a 1 los bits [a, e) del buffer de nl longs (pixel 0 = bit 31 del long 0) */
static void setbits(qt_u32 *b, int nl, int a, int e)
{
    int i, lo, s, t;
    qt_u32 m;
    for (i = 0; i < nl; i++) {
        lo = i * 32;
        s = a > lo ? a : lo;
        t = e < lo + 32 ? e : lo + 32;
        m = 0;
        if (t > s) m = (0xFFFFFFFFUL >> (s - lo)) & ((t - lo == 32) ? 0xFFFFFFFFUL : ~(0xFFFFFFFFUL >> (t - lo)));
        b[i] = m;
    }
}

/* ---------------- contexto ---------------- */
int qt_open_ex(qt_ctx *c, void *scr, int stride, int mode, int w, int h)
{
    if ((mode != QT_MODE4 && mode != QT_MODE8) || (w & 31) || w > 512 || h < 1) return -1;
    init_tables();
    c->scr = (qt_u8 *)scr;
    c->stride = stride;
    c->mode = mode;
    c->w = w;
    c->h = h;
    c->cx0 = c->cy0 = 0;
    c->cx1 = w;
    c->cy1 = h;
    c->font = (const qt_font *)0;
    c->ink = QT_WHITE;
    c->paper = QT_TRANSPARENT;
    c->edge = QT_BLACK;
    c->xor_ = 0;
    c->flags = 0;
    c->sdx = c->sdy = 1;
    c->px = c->py = c->home = 0;
    c->linegap = 0;
    c->clipped = 0;
    return 0;
}

int qt_open(qt_ctx *c, void *scr, int mode)
{
    return qt_open_ex(c, scr, 128, mode, mode == QT_MODE8 ? 256 : 512, 256);
}

void qt_set_clip(qt_ctx *c, int x0, int y0, int x1, int y1)
{
    c->cx0 = x0 < 0 ? 0 : x0;
    c->cy0 = y0 < 0 ? 0 : y0;
    c->cx1 = x1 > c->w ? c->w : x1;
    c->cy1 = y1 > c->h ? c->h : y1;
    c->home = c->cx0;
}
void qt_set_font(qt_ctx *c, const qt_font *f) { c->font = f; }
void qt_set_colors(qt_ctx *c, int ink, int paper) { c->ink = ink & 7; c->paper = paper < 0 ? QT_TRANSPARENT : (paper & 7); }
void qt_set_edge(qt_ctx *c, int edge) { c->edge = edge < 0 ? QT_TRANSPARENT : (edge & 7); }
void qt_set_xor(qt_ctx *c, int on) { c->xor_ = on ? 1 : 0; }
void qt_set_flags(qt_ctx *c, int flags) { c->flags = flags; }
void qt_set_shadow(qt_ctx *c, int dx, int dy) { c->sdx = dx; c->sdy = dy; }
void qt_set_linegap(qt_ctx *c, int gap) { c->linegap = gap; }
int  qt_line_height(const qt_ctx *c) { return c->font->line + c->linegap; }

/* ---------------- primitivas ---------------- */
static void fill_row(const qt_ctx *c, qt_u8 *row, int x0, int x1, unsigned P)
{
    int sh = c->mode == QT_MODE8 ? 2 : 3, per = 1 << sh, wi, lo, hi, nib;
    unsigned M, w;
    for (wi = x0 >> sh; wi <= (x1 - 1) >> sh; wi++) {
        lo = x0 - wi * per; if (lo < 0) lo = 0;
        hi = x1 - wi * per; if (hi > per) hi = per;
        if (lo == 0 && hi == per) { WR16(row + wi * 2, P); continue; }
        nib = ((1 << per) - 1) >> lo & ~(((1 << per) - 1) >> hi) & ((1 << per) - 1);
        M = c->mode == QT_MODE8 ? maskw[nib] : (unsigned)(nib | (nib << 8));
        w = RD16(row + wi * 2);
        WR16(row + wi * 2, (w & ~M & 0xFFFF) | (P & M));
    }
}

void qt_fill(qt_ctx *c, int x, int y, int w, int h, int color)
{
    int x1 = x + w, y1 = y + h, r;
    unsigned P;
    if (x < c->cx0) x = c->cx0;
    if (y < c->cy0) y = c->cy0;
    if (x1 > c->cx1) x1 = c->cx1;
    if (y1 > c->cy1) y1 = c->cy1;
    if (x1 <= x || y1 <= y) return;
    P = colw(c->mode, color);
    for (r = y; r < y1; r++) fill_row(c, c->scr + (long)r * c->stride, x, x1, P);
}

void qt_clear(qt_ctx *c)
{
    qt_fill(c, c->cx0, c->cy0, c->cx1 - c->cx0, c->cy1 - c->cy0, c->paper < 0 ? QT_BLACK : c->paper);
}

int qt_getpixel(const qt_ctx *c, int x, int y)
{
    const qt_u8 *a;
    unsigned w;
    int p;
    if (x < 0 || y < 0 || x >= c->w || y >= c->h) return -1;
    if (c->mode == QT_MODE8) {
        a = c->scr + (long)y * c->stride + (x >> 2) * 2;
        w = RD16(a);
        p = x & 3;
        return (((w >> (15 - 2 * p)) & 1) << 2) | (((w >> (7 - 2 * p)) & 1) << 1) | ((w >> (6 - 2 * p)) & 1);
    }
    a = c->scr + (long)y * c->stride + (x >> 3) * 2;
    w = RD16(a);
    p = x & 7;
    return (((w >> (15 - p)) & 1) << 2) | (((w >> (7 - p)) & 1) << 1);
}

/* ---------------- tramos ---------------- */
typedef struct { int ink, paper, xr; } qt_pen;

static int adv_of(const qt_u8 *blob, int ch)
{
    const qt_u8 *r = glyph_rec(blob, ch);
    return r ? r[0] : 0;
}

static int width_raw(const qt_u8 *blob, const qt_u8 *s, int n, int ctrl)
{
    int i, w = 0;
    for (i = 0; i < n; i++) {
        if (ctrl && s[i] >= 1 && s[i] <= 4) { i += (s[i] == 3) ? 0 : 1; continue; }
        w += adv_of(blob, s[i]);
    }
    return w;
}

/* x final de un tramo sin dibujarlo (gasta el justificado igual que al dibujar) */
static int advance(const qt_u8 *blob, const qt_u8 *s, int n, int x)
{
    int chunk;
    while (n > 0) {
        chunk = n > QT_MAXRUN ? QT_MAXRUN : n;
        x = (int)do_layout(blob, s, chunk, x, &js_, gl_);
        s += chunk;
        n -= chunk;
    }
    return x;
}

/* dibuja un tramo de glifos con una fuente, sin decoraciones; devuelve la x final */
static int run(qt_ctx *c, const qt_u8 *blob, int x, int y, const qt_u8 *s, int n, int ink, int paper, int xr)
{
    qt_job j;
    qt_cjob cj;
    int mode = xr ? 2 : (paper >= 0 ? 1 : 0);
    int height = blob[6];
    int B0, hi, nl, endx, chunk, r0, r1, k;

    if (n <= 0) return x;
    if (y >= c->cy1 || y + height <= c->cy0) return advance(blob, s, n, x);       /* fuera por arriba o abajo: solo avanza */
    r0 = c->cy0 > y ? c->cy0 - y : 0;
    r1 = c->cy1 - y < height ? c->cy1 - y : height;

    /* ruta rapida: celdas alineadas completas dentro del recorte (fuente FIXED8, sin justificado) */
    if ((blob[4] & QT_FF_FIXED8) && !(c->flags & QT_F_NOFAST) && !js_.extra && !js_.rem && r0 == 0 && !(x & 7)
        && x >= c->cx0 && x + 8 * n <= c->cx1) {
        cj.dst = c->scr + (long)y * c->stride + (c->mode == QT_MODE8 ? (x >> 1) : (x >> 2));
        cj.stride = c->stride;
        cj.blob = blob;
        cj.s = s;
        cj.n = n;
        cj.nrows = r1;
        cj.mode = mode;
        cj.pw = colw(c->mode, ink);
        cj.qw = colw(c->mode, paper < 0 ? 0 : paper);
        cj.fm = fm_;
        k = (int)do_cells(c->mode, &cj);
        qt_fast_hits++;
        x += 8 * k;
        s += k;
        n -= k;
    }

    while (n > 0) {
        if (x >= c->cx1) return advance(blob, s, n, x);                           /* a la derecha del recorte */
        chunk = n > QT_MAXRUN ? QT_MAXRUN : n;
        B0 = (x - 32 > c->cx0 ? x - 32 : c->cx0) & ~31;
        endx = (int)do_layout(blob, s, chunk, x - B0, &js_, gl_) + B0;
        hi = endx + 32 < c->cx1 ? endx + 32 : c->cx1;
        if (endx + 32 > c->cx0 && hi > B0) {
            nl = ((hi - B0) + 31) >> 5;
            if (nl > 16) nl = 16;
            setbits(clip_, nl, c->cx0 - B0, c->cx1 - B0);
            if (mode == 1) {
                int bx0 = x > c->cx0 ? x : c->cx0, bx1 = endx < c->cx1 ? endx : c->cx1;
                setbits(box_, nl, bx0 - B0, bx1 - B0);
            }
            j.dst = c->scr + (long)(y + r0) * c->stride + (c->mode == QT_MODE8 ? (B0 >> 1) : (B0 >> 2));
            j.stride = c->stride;
            j.gl = gl_;
            j.r0 = r0;
            j.nrows = r1 - r0;
            j.rowbytes = blob[5];
            j.nl = nl;
            j.l0 = 0;
            j.l1 = nl - 1;
            j.clip = clip_;
            j.box = mode == 1 ? box_ : (const qt_u32 *)0;
            j.mode = mode;
            j.pw = colw(c->mode, ink);
            j.qw = colw(c->mode, paper < 0 ? 0 : paper);
            j.buf = buf_;
            do_rows(c->mode, &j);
        }
        x = endx;
        s += chunk;
        n -= chunk;
    }
    return x;
}

/* mismo tramo con todas sus decoraciones; es el que usan las funciones publicas */
static int seg(qt_ctx *c, int x, int y, const qt_u8 *s, int n, const qt_pen *p)
{
    const qt_font *f = c->font;
    qt_font uf;
    qt_js save;
    int endx, dec, l, t, r, b, dx, dy;

    if (n <= 0) return x;
    dec = !p->xr && c->edge >= 0 && ((c->flags & (QT_F_SHADOW | QT_F_OUTLINE)) || f->ublob);
    if (!dec) return run(c, f->blob, x, y, s, n, p->ink, p->paper, p->xr);

    save = js_;
    endx = advance(f->blob, s, n, x);
    js_ = save;
    l = x; r = endx; t = y; b = y + f->height;
    if (c->flags & QT_F_SHADOW) {
        if (c->sdx < 0) l += c->sdx; else r += c->sdx;
        if (c->sdy < 0) t += c->sdy; else b += c->sdy;
    }
    if (c->flags & QT_F_OUTLINE) { l--; r++; t--; b++; }
    if (f->ublob) { l--; r++; t--; b++; }
    if (p->paper >= 0) qt_fill(c, l, t, r - l, b - t, p->paper);
    if (c->flags & QT_F_SHADOW) {
        run(c, f->blob, x + c->sdx, y + c->sdy, s, n, c->edge, -1, 0);
        js_ = save;
    }
    if (c->flags & QT_F_OUTLINE) {
        for (dy = -1; dy <= 1; dy++)
            for (dx = -1; dx <= 1; dx++) {
                if (!dx && !dy) continue;
                run(c, f->blob, x + dx, y + dy, s, n, c->edge, -1, 0);
                js_ = save;
            }
    }
    if (f->ublob) {
        qt_font_init(&uf, f->ublob);
        run(c, uf.blob, x, y, s, n, c->edge, -1, 0);
        js_ = save;
    }
    run(c, f->blob, x, y, s, n, p->ink, -1, 0);
    return endx;
}

/* ---------------- lineas con codigos de control ---------------- */
static int ctl(const qt_u8 *s, int i, int n, qt_pen *p)
{
    int code = s[i], a = (i + 1 < n) ? s[i + 1] : 0, t;
    if (code == 3) {
        if (p->paper >= 0) { t = p->ink; p->ink = p->paper; p->paper = t; }
        return i + 1;
    }
    if (i + 1 >= n) return n;
    if (code == 1) p->ink = (a - '0') & 7;
    else if (code == 2) p->paper = (a >= '0' && a <= '7') ? a - '0' : QT_TRANSPARENT;
    else p->xr = (a == 'X');
    return i + 2;
}

static int line(qt_ctx *c, int x, int y, const qt_u8 *s, int n, qt_pen *p)
{
    int a = 0, i = 0;
    if (!(c->flags & QT_F_CTRL)) return seg(c, x, y, s, n, p);
    while (i < n) {
        if (s[i] >= 1 && s[i] <= 4) {
            x = seg(c, x, y, s + a, i - a, p);
            i = ctl(s, i, n, p);
            a = i;
        } else i++;
    }
    return seg(c, x, y, s + a, n - a, p);
}

static void pen_of(const qt_ctx *c, qt_pen *p) { p->ink = c->ink; p->paper = c->paper; p->xr = c->xor_; }

/* ---------------- medidas ---------------- */
int qt_width_n(const qt_ctx *c, const char *s, int n)
{
    return width_raw(c->font->blob, (const qt_u8 *)s, n, c->flags & QT_F_CTRL);
}
int qt_width(const qt_ctx *c, const char *s)
{
    int n = 0;
    while (s[n]) n++;
    return qt_width_n(c, s, n);
}

/* ---------------- lineas sueltas ---------------- */
static void js_clear(void) { js_.extra = js_.rem = js_.nsp = js_.acc = js_.unit = 0; }

int qt_puts_n(qt_ctx *c, int x, int y, const char *str, int n)
{
    const qt_u8 *s = (const qt_u8 *)str;
    int i = 0, a = 0, x0 = x, lh = qt_line_height(c);
    qt_pen p;
    pen_of(c, &p);
    js_clear();
    for (i = 0; i <= n; i++) {
        if (i == n || s[i] == '\n') {
            x = line(c, x0, y, s + a, i - a, &p);
            if (i < n) y += lh;
            a = i + 1;
        }
    }
    return x;
}

int qt_puts(qt_ctx *c, int x, int y, const char *s)
{
    int n = 0;
    while (s[n]) n++;
    return qt_puts_n(c, x, y, s, n);
}

int qt_putsa(qt_ctx *c, int x, int y, const char *str, int align)
{
    const qt_u8 *s = (const qt_u8 *)str;
    int i = 0, a = 0, w, lh = qt_line_height(c), n = 0, xe = x;
    qt_pen p;
    while (s[n]) n++;
    pen_of(c, &p);
    js_clear();
    for (i = 0; i <= n; i++) {
        if (i == n || s[i] == '\n') {
            w = width_raw(c->font->blob, s + a, i - a, c->flags & QT_F_CTRL);
            xe = line(c, align == QT_CENTER ? x - w / 2 : (align == QT_RIGHT ? x - w : x), y, s + a, i - a, &p);
            if (i < n) y += lh;
            a = i + 1;
        }
    }
    return xe;
}

/* prepara js_ para estirar la linea s[0..n) hasta w pixeles */
static void just_setup(const qt_ctx *c, const qt_u8 *s, int n, int w)
{
    int tw = width_raw(c->font->blob, s, n, c->flags & QT_F_CTRL), nsp = 0, i, extra = w - tw, unit, u;
    js_clear();
    for (i = 0; i < n; i++) if (s[i] == ' ') nsp++;
    if (extra <= 0 || !nsp) return;
    if (c->flags & QT_F_CELLS) {
        unit = adv_of(c->font->blob, ' ');
        if (unit <= 0) return;
        u = extra / unit;
        js_.extra = (u / nsp) * unit;
        js_.rem = u % nsp;
        js_.unit = unit;
    } else {
        js_.extra = extra / nsp;
        js_.rem = extra % nsp;
        js_.unit = 1;
    }
    js_.nsp = nsp;
    js_.acc = 0;
}

int qt_just(qt_ctx *c, int x, int y, int w, const char *str)
{
    const qt_u8 *s = (const qt_u8 *)str;
    int n = 0, xe;
    qt_pen p;
    while (s[n]) n++;
    pen_of(c, &p);
    just_setup(c, s, n, w);
    xe = line(c, x, y, s, n, &p);
    js_clear();
    return xe;
}

/* ---------------- parrafos ---------------- */
/* recorre el texto linea a linea; si draw, las dibuja; devuelve el numero de lineas */
static int para(qt_ctx *c, int x, int y, int w, const char *str, int align, int draw)
{
    const qt_u8 *s = (const qt_u8 *)str, *blob = c->font->blob;
    int ctrl = c->flags & QT_F_CTRL, lh = qt_line_height(c), lines = 0, i, a = 0, e, lw, lastsp, adv, hard, nx, n = 0, lx;
    qt_pen p;
    while (s[n]) n++;
    if (!n) return 0;
    pen_of(c, &p);
    for (;;) {
        lw = 0; lastsp = -1; hard = 1; e = n; nx = n + 1;
        for (i = a; i < n; i++) {
            if (s[i] == '\n') { e = i; nx = i + 1; break; }
            if (ctrl && s[i] >= 1 && s[i] <= 4) { i += (s[i] == 3) ? 0 : 1; continue; }
            adv = adv_of(blob, s[i]);
            if (lw + adv > w && i > a && s[i] != ' ') {            /* no cabe: corta en el ultimo espacio o delante de este caracter */
                hard = 0;
                if (lastsp >= 0) { e = lastsp; nx = lastsp + 1; } else { e = i; nx = i; }
                while (nx < n && s[nx] == ' ') nx++;               /* la linea siguiente no empieza con espacios */
                break;
            }
            if (s[i] == ' ') lastsp = i;
            lw += adv;
        }
        if (draw) {
            while (e > a && s[e - 1] == ' ') e--;                  /* sin espacios finales */
            lw = width_raw(blob, s + a, e - a, ctrl);
            lx = x;
            if (align == QT_CENTER) lx = x + (w - lw) / 2;
            else if (align == QT_RIGHT) lx = x + w - lw;
            if (align == QT_JUSTIFY && (!hard || (c->flags & QT_F_JLAST))) just_setup(c, s + a, e - a, w);
            else js_clear();
            line(c, lx, y, s + a, e - a, &p);
            js_clear();
        }
        y += lh;
        lines++;
        if (nx >= n) break;
        a = nx;
    }
    return lines;
}

int qt_para(qt_ctx *c, int x, int y, int w, const char *s, int align)
{
    return y + para(c, x, y, w, s, align, 1) * qt_line_height(c);
}
int qt_para_lines(const qt_ctx *c, int w, const char *s)
{
    return para((qt_ctx *)c, 0, 0, w, s, QT_LEFT, 0);
}

/* ---------------- modo cursor ---------------- */
void qt_at(qt_ctx *c, int x, int y) { c->px = x; c->py = y; c->clipped = 0; }
void qt_set_home(qt_ctx *c, int x) { c->home = x; }

static int cell_w(const qt_ctx *c) { int w = adv_of(c->font->blob, ' '); return w > 0 ? w : 1; }

void qt_cell_at(qt_ctx *c, int col, int row) { qt_at(c, col * cell_w(c), row * qt_line_height(c)); }
int qt_cols(const qt_ctx *c) { return c->w / cell_w(c); }
int qt_rows(const qt_ctx *c) { return c->h / qt_line_height(c); }

static void newline(qt_ctx *c) { c->px = c->home; c->py += qt_line_height(c); c->clipped = 0; }

void qt_print(qt_ctx *c, const char *str)
{
    const qt_u8 *s = (const qt_u8 *)str, *blob = c->font->blob;
    qt_pen p;
    int i = 0, a, w, adv, n = 0, ctrl = c->flags & QT_F_CTRL;
    while (s[n]) n++;
    pen_of(c, &p);
    js_clear();
    while (i < n) {
        if (s[i] == '\n') { newline(c); i++; continue; }
        if (s[i] == '\r') { c->px = c->home; c->clipped = 0; i++; continue; }
        if (s[i] == '\b') { c->px -= cell_w(c); if (c->px < c->home) c->px = c->home; i++; continue; }
        if (ctrl && s[i] >= 1 && s[i] <= 4) { i = ctl(s, i, n, &p); continue; }
        if (c->clipped) { i++; continue; }
        a = i; w = 0;                                     /* tramo de caracteres imprimibles que caben en lo que queda de linea */
        while (i < n && s[i] != '\n' && s[i] != '\r' && s[i] != '\b' && !(ctrl && s[i] >= 1 && s[i] <= 4)) {
            adv = adv_of(blob, s[i]);
            if (c->px + w + adv > c->cx1) break;
            w += adv;
            i++;
        }
        if (i > a) c->px = seg(c, c->px, c->py, s + a, i - a, &p);
        if (i < n && s[i] != '\n' && s[i] != '\r' && s[i] != '\b' && !(ctrl && s[i] >= 1 && s[i] <= 4)) {
            if (c->flags & QT_F_NOWRAP) c->clipped = 1; else if (i == a && c->px == c->home) i++; else newline(c);
        }
    }
    if (ctrl) { c->ink = p.ink; c->paper = p.paper; c->xor_ = p.xr; }
}

void qt_putc(qt_ctx *c, int ch)
{
    char b[2];
    b[0] = (char)ch;
    b[1] = 0;
    qt_print(c, b);
}
