/* qlmouse_ptr.c -- dibujo del puntero (Modo 4 y Modo 8), guardado y restauracion del fondo, punteros personalizables y superficies
 * (paginas de pantalla; dos con Minerva + F3). Ver include/qlmouse.h.
 *
 * Formato de pantalla del QL (128 bytes por linea, palabra = 2 bytes: byte par + byte impar):
 *   Modo 8: palabra = 4 pixeles; pixel k (0 = izquierda) con s = 2*(3-k): byte par = verde en el bit s+1 y flash en el s;
 *           byte impar = rojo en el bit s+1 y azul en el s.
 *   Modo 4: palabra = 8 pixeles; byte par = verde, byte impar = rojo (bit 7 = el pixel de la izquierda).
 * El puntero se dibuja por palabras con mascaras (no pixel a pixel): una fila del puntero son hasta 16 pixeles desplazados al
 * alineamiento de la pantalla (x & 3 en Modo 8, x & 7 en Modo 4) y partidos en palabras. Se guardan los bytes de las palabras que toca
 * (hasta 5 palabras por fila en Modo 8, 3 en Modo 4) y se restauran tal cual: no hace falta saber que habia debajo. */
#include <string.h>
#include "qlmouse_int.h"

#define SAVE_STRIDE 10          /* bytes guardados por fila: 5 palabras como mucho (Modo 8, 16 de ancho, desplazado 3) */

typedef struct qmo_surf {
    qmo_u8 *base;
    int on;                     /* dibujado */
    int x0, y0, w, h;           /* rectangulo ocupado (sin recortar) */
    int first, nw;              /* primera palabra y numero de palabras guardadas por fila (recortadas a la pantalla) */
    int ya, rows;               /* primera fila y numero de filas guardadas */
    int px, py;                 /* posicion del punto activo con la que se dibujo */
    const qmo_cursor_t *cur;    /* puntero con el que se dibujo */
    qmo_u8 save[QMO_CUR_MAX * SAVE_STRIDE];
} qmo_surf;

static qmo_surf sf[QMO_MAXSURF];
static int mode = QMO_MODE8, scrw = 256, scrh = 256;
static int visible = 1;
static const qmo_cursor_t *cur_active;
static long sysv;
static int dual;

/* tabla Modo 8: nibble (pixel 0 = bit 3) -> mascara de byte con los 2 bits de cada pixel */
static const qmo_u8 full8[16] = { 0x00, 0x03, 0x0C, 0x0F, 0x30, 0x33, 0x3C, 0x3F, 0xC0, 0xC3, 0xCC, 0xCF, 0xF0, 0xF3, 0xFC, 0xFF };

/* ================================ punteros ================================ */
int qmo_cursor_make(qmo_cursor_t *c, const char *const *rows, int h, int hx, int hy, int ink, int paper)
{
    int r, k, w = 0;

    if (h < 1 || h > QMO_CUR_MAX) return -1;
    memset(c, 0, sizeof(*c));
    for (r = 0; r < h; r++) {
        for (k = 0; rows[r][k]; k++) {
            char ch = rows[r][k];

            if (k >= QMO_CUR_MAX) return -1;
            if (ch == 'W' || ch == 'w' || ch == '#') {
                c->mask[r] |= (qmo_u16)(0x8000u >> k);
                c->inkbits[r] |= (qmo_u16)(0x8000u >> k);
            } else if (ch == 'X' || ch == 'x' || ch == 'o') {
                c->mask[r] |= (qmo_u16)(0x8000u >> k);
            }
            if (k + 1 > w) w = k + 1;
        }
    }
    if (w < 1) return -1;
    c->w = w; c->h = h;
    c->hx = hx; c->hy = hy;
    c->ink = ink & 7; c->paper = paper & 7;
    return 0;
}

static const char *const s_arrow[10] = {
    "X", "XX", "XWX", "XWWX", "XWWWX", "XWWWWX", "XWWWWWX", "XWWXXXX", "XXWX", "X  XX" };
static const char *const s_hand[14] = {
    "    XX", "   XWWX", "   XWWX", "   XWWX", "   XWWXXX", "   XWWXWWXX", " XXXWWXWWXWX", "XWWXWWWWWWWX",
    "XWWWWWWWWWWX", " XWWWWWWWWX", "  XWWWWWWWX", "   XWWWWWX", "   XWWWWWX", "   XXXXXXX" };
static const char *const s_cross[11] = {
    "    XWX", "    XWX", "    XWX", "    XWX", "XXXXXWXXXXX", "WWWWWWWWWWW", "XXXXXWXXXXX", "    XWX", "    XWX", "    XWX", "    XWX" };
static const char *const s_wait[11] = {
    "XXXXXXXXX", "XWWWWWWWX", " XWWWWWX", "  XWWWX", "   XWX", "    X", "   XWX", "  XWWWX", " XWWWWWX", "XWWWWWWWX", "XXXXXXXXX" };
static const char *const s_text[12] = {
    "XXXXX", "XWWWX", " XWX", " XWX", " XWX", " XWX", " XWX", " XWX", " XWX", " XWX", "XWWWX", "XXXXX" };
static const char *const s_target[15] = {
    "      XWX", "      XWX", "      XWX", "      XWX", "      XWX", "", "XXXXX     XXXXX", "WWWWW  W  WWWWW",
    "XXXXX     XXXXX", "", "      XWX", "      XWX", "      XWX", "      XWX", "      XWX" };

static qmo_cursor_t std_cur[QMO_CUR_COUNT];
static int std_ready;

static void std_build(void)
{
    qmo_cursor_make(&std_cur[QMO_CUR_ARROW], s_arrow, 10, 0, 0, 7, 0);
    qmo_cursor_make(&std_cur[QMO_CUR_HAND], s_hand, 14, 4, 0, 7, 0);
    qmo_cursor_make(&std_cur[QMO_CUR_CROSS], s_cross, 11, 5, 5, 7, 0);
    qmo_cursor_make(&std_cur[QMO_CUR_WAIT], s_wait, 11, 4, 5, 7, 0);
    qmo_cursor_make(&std_cur[QMO_CUR_TEXT], s_text, 12, 2, 6, 7, 0);
    qmo_cursor_make(&std_cur[QMO_CUR_TARGET], s_target, 15, 7, 7, 7, 0);
    std_ready = 1;
}

const qmo_cursor_t *qmo_cursor_std(int id)
{
    if (id < 0 || id >= QMO_CUR_COUNT) return (const qmo_cursor_t *)0;
    if (!std_ready) std_build();
    return &std_cur[id];
}

static const qmo_cursor_t *cursor_now(void)
{
    return cur_active ? cur_active : qmo_cursor_std(QMO_CUR_ARROW);
}

const qmo_cursor_t *qmo_get_cursor(void) { return cursor_now(); }

void qmo_set_cursor(const qmo_cursor_t *c)
{
    qmo_hide_all();
    cur_active = c;
}

/* ================================ superficies ================================ */
void qmo_ptr_setup(int m)
{
    int i;

    mode = m;
    scrw = (m == QMO_MODE4) ? 512 : 256;
    scrh = 256;
    for (i = 0; i < QMO_MAXSURF; i++) sf[i].on = 0;     /* el estado anterior ya no vale */
#ifdef PLAT_QL
    if (!sf[0].base) sf[0].base = (qmo_u8 *)0x20000L;
#endif
}

void qmo_surface(int s, void *base)
{
    if (s < 0 || s >= QMO_MAXSURF) return;
    sf[s].base = (qmo_u8 *)base;
    sf[s].on = 0;
}

void *qmo_surface_base(int s)
{
    return (s >= 0 && s < QMO_MAXSURF) ? (void *)sf[s].base : (void *)0;
}

int qmo_surfaces_auto(void *screen)
{
    int i;

#ifdef PLAT_QL
    if (!screen) screen = (void *)0x20000L;
#endif
    for (i = 1; i < QMO_MAXSURF; i++) qmo_surface(i, (void *)0);
    qmo_surface(0, screen);
    sysv = qmo_hw_sysvars();                    /* MT.INF: variables del sistema; con Minerva + F3 estan en $30000 o mas */
    dual = (sysv >= 0x30000L);                  /* en $28000 la segunda pagina es de QDOS: no hay doble buffer */
    if (!screen || !dual) return 1;
    qmo_surface(1, (qmo_u8 *)screen + 0x8000L);
    return 2;
}

void qmo_page_show(int s)
{
    if (dual && (s == 0 || s == 1)) qmo_hw_page((long)s, sysv);
}

/* ================================ dibujo ================================ */
static int floordiv(int a, int b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }

static void ptr_draw(qmo_surf *s, const qmo_cursor_t *c, int x, int y)
{
    int pix = (mode == QMO_MODE8) ? 4 : 8, wpr = scrw / pix;
    int x0 = x - c->hx, y0 = y - c->hy;
    int wc0 = floordiv(x0, pix), sh = x0 - wc0 * pix;
    int nwt = (sh + c->w + pix - 1) / pix;
    int first = wc0 < 0 ? 0 : wc0, last = wc0 + nwt > wpr ? wpr : wc0 + nwt;
    int ya = y0 < 0 ? 0 : y0, yb = y0 + c->h > scrh ? scrh : y0 + c->h;
    int gi = c->ink & 4, ri = c->ink & 2, bi = c->ink & 1, gp = c->paper & 4, rp = c->paper & 2, bp = c->paper & 1;
    int r, wi, j;

    s->on = 1;
    s->x0 = x0; s->y0 = y0; s->w = c->w; s->h = c->h;
    s->px = x; s->py = y; s->cur = c;
    s->first = first; s->nw = last > first ? last - first : 0;
    s->ya = ya; s->rows = yb > ya ? yb - ya : 0;
    if (!s->nw || !s->rows) { s->nw = 0; s->rows = 0; return; }

    for (r = ya; r < yb; r++) {
        qmo_u8 *line = s->base + ((long)r << 7);
        qmo_u8 *sv = s->save + (r - ya) * SAVE_STRIDE;
        qmo_u32 m = ((qmo_u32)c->mask[r - y0] << 16) >> sh;
        qmo_u32 k = ((qmo_u32)(c->mask[r - y0] & c->inkbits[r - y0]) << 16) >> sh;

        for (wi = first, j = 0; wi < last; wi++, j++) {
            volatile qmo_u8 *p = line + (wi << 1);
            int i = wi - wc0;
            qmo_u8 e = p[0], o = p[1], fm, fi, fp;

            sv[j * 2] = e; sv[j * 2 + 1] = o;
            if (mode == QMO_MODE8) {
                int sft = 28 - 4 * i;
                int nm = (int)(m >> sft) & 15, ni = (int)(k >> sft) & 15, np = nm & ~ni;

                if (!nm) continue;
                fi = full8[ni]; fp = full8[np]; fm = (qmo_u8)(fi | fp);
                e = (qmo_u8)((e & ~fm) | (gi ? (fi & 0xAA) : 0) | (gp ? (fp & 0xAA) : 0));
                o = (qmo_u8)((o & ~fm) | (ri ? (fi & 0xAA) : 0) | (rp ? (fp & 0xAA) : 0) | (bi ? (fi & 0x55) : 0) | (bp ? (fp & 0x55) : 0));
            } else {
                int sft = 24 - 8 * i;
                int nm = (int)(m >> sft) & 255, ni = (int)(k >> sft) & 255, np = nm & ~ni;

                if (!nm) continue;
                e = (qmo_u8)((e & ~nm) | (gi ? ni : 0) | (gp ? np : 0));
                o = (qmo_u8)((o & ~nm) | (ri ? ni : 0) | (rp ? np : 0));
            }
            p[0] = e; p[1] = o;
        }
    }
}

static void ptr_restore(qmo_surf *s)
{
    int r, wi, j;

    for (r = 0; r < s->rows; r++) {
        qmo_u8 *line = s->base + ((long)(s->ya + r) << 7);
        const qmo_u8 *sv = s->save + r * SAVE_STRIDE;

        for (wi = s->first, j = 0; j < s->nw; wi++, j++) {
            volatile qmo_u8 *p = line + (wi << 1);

            p[0] = sv[j * 2]; p[1] = sv[j * 2 + 1];
        }
    }
    s->on = 0;
}

void qmo_show(int n)
{
    qmo_surf *s;
    const qmo_cursor_t *c;
    int x = qmo_x(), y = qmo_y();

    if (n < 0 || n >= QMO_MAXSURF || !sf[n].base) return;
    s = &sf[n];
    c = cursor_now();
    if (!visible) { qmo_hide(n); return; }
    if (s->on) {
        if (s->px == x && s->py == y && s->cur == c) return;    /* ya esta ahi */
        ptr_restore(s);
    }
    ptr_draw(s, c, x, y);
}

void qmo_hide(int n)
{
    if (n < 0 || n >= QMO_MAXSURF || !sf[n].base) return;
    if (sf[n].on) ptr_restore(&sf[n]);
}

void qmo_hide_all(void)
{
    int i;

    for (i = 0; i < QMO_MAXSURF; i++) qmo_hide(i);
}

void qmo_forget(int n)
{
    if (n >= 0 && n < QMO_MAXSURF) sf[n].on = 0;
}

int qmo_shown(int n) { return (n >= 0 && n < QMO_MAXSURF) ? sf[n].on : 0; }

int qmo_hit(int n, int x, int y, int w, int h)
{
    qmo_surf *s;

    if (n < 0 || n >= QMO_MAXSURF) return 0;
    s = &sf[n];
    if (!s->on || !s->nw) return 0;
    return x < s->x0 + s->w && x + w > s->x0 && y < s->y0 + s->h && y + h > s->y0;
}

int qmo_guard(int n, int x, int y, int w, int h)
{
    if (!qmo_hit(n, x, y, w, h)) return 0;
    qmo_hide(n);
    return 1;
}

void qmo_set_visible(int on)
{
    visible = on != 0;
    if (!visible) qmo_hide_all();
}

int qmo_get_visible(void) { return visible; }
