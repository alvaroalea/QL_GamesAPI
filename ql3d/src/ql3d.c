/*
 * ql3d.c - Motor 3D para Sinclair QL. IMPLEMENTACION DE REFERENCIA EN C (C89).
 *
 * Es el modelo exacto, bit a bit, de asm/ql3d_asm.s. Dos usos:
 *   - sin definiciones: biblioteca en C pura (PC o QL), nombres normales (ql3d_draw ...).
 *   - con -DQL3D_REF: todas las funciones pasan a llamarse *_c (ql3d_ref.h), para enlazarla junto al ensamblador y
 *     comparar los resultados (qltest/ en el QL, tests/ en el PC).
 * Los datos globales estan en ql3d_data.c y las tablas en ql3d_tables.c.
 */
#include "ql3d.h"
#ifdef QL3D_REF
#include "ql3d_ref.h"
#include "ql3d_api.h"
#endif

#define S ql3d_s

/* =================================================================== inicializacion */
void ql3d_init(u8 *screen0, u8 *screen1, i16 x0, i16 y0, i16 w, i16 h)
{
    i16 b;
    S.scr[0] = screen0;
    S.scr[1] = screen1 ? screen1 : screen0;
    S.nbuf = (i16)(screen1 ? 2 : 1);
    S.x0 = x0;
    S.y0 = y0;
    S.width = w;
    S.height = h;
    S.cx = (i16)(w >> 1);
    S.cy = (i16)(h >> 1);
    S.alt = 0;
    for (b = 0; b < 2; b++) {                         /* todo sucio: el primer begin borra la ventana entera */
        S.dirty[b][0] = 0; S.dirty[b][1] = (i16)(h - 1);
        S.dirty[b][2] = 0; S.dirty[b][3] = (i16)((w >> 2) - 1);
    }
    S.last[0] = h; S.last[1] = -1; S.last[2] = (i16)(w >> 2); S.last[3] = -1;    /* vacio */
    S.cur = (i16)(S.nbuf == 2 ? 1 : 0);
    S.started = 0;
    S.znear = 64;
    ql3d_pat_default();
    ql3d_set_projection((i16)(w >> 1), 192);
}

void ql3d_set_projection(i16 focal, i16 aspect256)
{
    i32 f;
    i16 m;
    S.fy = focal;
    f = ((i32)focal * (i32)aspect256) >> 8;
    S.fx = (i16)f;
    m = (S.fx > S.fy) ? S.fx : S.fy;
    S.fs = 0;
    while ((i32)(2 << S.fs) <= (i32)m) S.fs++;       /* fs = floor(log2(m)) */
}

void ql3d_set_znear(i16 z)
{
    S.znear = (i16)((z < QL3D_ZNEAR_MIN) ? QL3D_ZNEAR_MIN : z);
}

u16 ql3d_pixels(i16 c0, i16 c1, i16 c2, i16 c3)
{
    i16 c[4];
    i16 p;
    u16 hi, lo;
    c[0] = c0; c[1] = c1; c[2] = c2; c[3] = c3;
    hi = 0; lo = 0;
    for (p = 0; p < 4; p++) {
        if (c[p] & 4) hi |= (u16)(1 << (7 - 2 * p));      /* G */
        if (c[p] & 2) lo |= (u16)(1 << (7 - 2 * p));      /* R */
        if (c[p] & 1) lo |= (u16)(1 << (6 - 2 * p));      /* B */
    }
    return (u16)((hi << 8) | lo);
}

void ql3d_pat_set(i16 idx, u16 even, u16 odd)
{
    ql3d_pat[idx * 2]     = ((u32)even << 16) | even;
    ql3d_pat[idx * 2 + 1] = ((u32)odd << 16) | odd;
}

void ql3d_pat_default(void)
{
    i16 a, b, i;
    u16 w;
    for (i = 0; i < QL3D_NPATTERNS; i++) ql3d_pat_set(i, 0, 0);
    for (a = 0; a < 8; a++) {
        w = ql3d_pixels(a, a, a, a);
        ql3d_pat_set(a, w, w);
    }
    i = 8;
    for (a = 0; a < 7; a++)
        for (b = (i16)(a + 1); b < 8; b++) {
            ql3d_pat_set(i, ql3d_pixels(a, b, a, b), ql3d_pixels(b, a, b, a));
            i++;
        }
}

/* =================================================================== frame */
void ql3d_begin(u16 bg)
{
    i16 b;
    const i16 *d;
    S.bgpat = ((u32)bg << 16) | bg;
    if (S.nbuf == 2) S.cur ^= 1; else S.cur = 0;
    b = S.cur;
    S.base = S.scr[b] + (i32)S.y0 * QL3D_ROW_BYTES + (S.x0 >> 1);
    d = S.dirty[b];
    if (d[0] <= d[1])
        ql3d_clear((i32)d[0], (i32)d[1], (i32)d[2], (i32)d[3], S.bgpat);
    S.dmin = S.height;
    S.dmax = -1;
    S.dwl = (i16)(S.width >> 2);
    S.dwr = -1;
    S.alt ^= 1;
    S.started = 1;
}

u8 *ql3d_end(void)
{
    i16 b, k;
    b = S.cur;
    for (k = 0; k < 4; k++) S.last[k] = S.dirty[b][k];
    S.dirty[b][0] = S.dmin;
    S.dirty[b][1] = S.dmax;
    S.dirty[b][2] = S.dwl;
    S.dirty[b][3] = S.dwr;
    return S.scr[b];
}

void ql3d_blit_to(u8 *dst)
{
    i16 b, r0, r1, c0, c1;
    const i16 *d;
    b = S.cur;
    d = S.dirty[b];
    /* lo que puede diferir en el destino: lo dibujado ahora y lo que dejo el frame anterior en ese buffer */
    r0 = d[0]; r1 = d[1]; c0 = d[2]; c1 = d[3];
    if (S.last[0] <= S.last[1]) {
        if (r0 > r1) { r0 = S.last[0]; r1 = S.last[1]; c0 = S.last[2]; c1 = S.last[3]; }
        else {
            if (S.last[0] < r0) r0 = S.last[0];
            if (S.last[1] > r1) r1 = S.last[1];
            if (S.last[2] < c0) c0 = S.last[2];
            if (S.last[3] > c1) c1 = S.last[3];
        }
    }
    if (r0 > r1) return;
    ql3d_blit(dst + (i32)S.y0 * QL3D_ROW_BYTES + (S.x0 >> 1), (i32)r0, (i32)r1, (i32)c0, (i32)c1);
}

/* =================================================================== matrices */
void ql3d_mat_identity(i16 *m)
{
    i16 i;
    for (i = 0; i < 9; i++) m[i] = 0;
    m[0] = m[4] = m[8] = 16384;
}

void ql3d_mat_rotx(i16 *m, u8 a)
{
    i16 s = ql3d_sintab[a], c = ql3d_sintab[a + 64];
    m[0] = 16384; m[1] = 0;  m[2] = 0;
    m[3] = 0;     m[4] = c;  m[5] = (i16)-s;
    m[6] = 0;     m[7] = s;  m[8] = c;
}

void ql3d_mat_roty(i16 *m, u8 a)
{
    i16 s = ql3d_sintab[a], c = ql3d_sintab[a + 64];
    m[0] = c;         m[1] = 0;     m[2] = s;
    m[3] = 0;         m[4] = 16384; m[5] = 0;
    m[6] = (i16)-s;   m[7] = 0;     m[8] = c;
}

void ql3d_mat_rotz(i16 *m, u8 a)
{
    i16 s = ql3d_sintab[a], c = ql3d_sintab[a + 64];
    m[0] = c; m[1] = (i16)-s; m[2] = 0;
    m[3] = s; m[4] = c;       m[5] = 0;
    m[6] = 0; m[7] = 0;       m[8] = 16384;
}

void ql3d_mat_mul(i16 *r, const i16 *a, const i16 *b)
{
    i16 t[9];
    i16 i, j;
    i32 acc;
    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++) {
            acc = (i32)a[i * 3] * b[j] + (i32)a[i * 3 + 1] * b[3 + j] + (i32)a[i * 3 + 2] * b[6 + j];
            acc = (acc + 8192) >> 14;
            if (acc > 16384) acc = 16384;
            if (acc < -16384) acc = -16384;
            t[i * 3 + j] = (i16)acc;
        }
    for (i = 0; i < 9; i++) r[i] = t[i];
}

void ql3d_mat_euler(i16 *m, u8 pitch, u8 yaw, u8 roll)
{
    i16 a[9], b[9];
    ql3d_mat_rotz(a, roll);
    ql3d_mat_rotx(b, pitch);
    ql3d_mat_mul(a, a, b);
    ql3d_mat_roty(b, yaw);
    ql3d_mat_mul(m, a, b);
}

void ql3d_mat_transpose(i16 *r, const i16 *a)
{
    i16 t[9], i, j;
    for (i = 0; i < 3; i++) for (j = 0; j < 3; j++) t[j * 3 + i] = a[i * 3 + j];
    for (i = 0; i < 9; i++) r[i] = t[i];
}

void ql3d_mat_vec(const i16 *m, const i16 *v, i16 *o)
{
    i16 i;
    i32 acc;
    for (i = 0; i < 3; i++) {
        acc = (i32)m[i * 3] * v[0] + (i32)m[i * 3 + 1] * v[1] + (i32)m[i * 3 + 2] * v[2];
        o[i] = (i16)((acc + 8192) >> 14);
    }
}

/* =================================================================== nucleo: transformacion + proyeccion */
void ql3d_xform(const u8 *model)
{
    i16 n, i, vx, vy, vz, z, q;
    const u8 *p;
    i16 *out;
    i32 d;
    const ql3d_obj *o = &ql3d_o;
    i16 cx = S.cx, cy = S.cy;

    n = model[0];
    p = model + QL3D_HDR;
    out = ql3d_proj;
    for (i = 0; i < n; i++) {
        vx = (i16)(i8)p[0]; vy = (i16)(i8)p[1]; vz = (i16)(i8)p[2];
        p += 3;
        z = (i16)((((i32)o->m[6] * vx + (i32)o->m[7] * vy + (i32)o->m[8] * vz) >> o->shz) + o->tz);

        d = (((i32)o->m[0] * vx + (i32)o->m[1] * vy + (i32)o->m[2] * vz) >> o->shx) + o->tx;
        q = (i16)(d / z);
        if ((d / z) > 32767 || (d / z) < -32768) q = (d < 0) ? -16384 : 16383;   /* desbordamiento de divs.w */
        if (q > 16383) q = 16383;
        if (q < -16384) q = -16384;
        out[0] = (i16)(q + cx);

        d = (((i32)o->m[3] * vx + (i32)o->m[4] * vy + (i32)o->m[5] * vz) >> o->shx) + o->ty;
        q = (i16)(d / z);
        if ((d / z) > 32767 || (d / z) < -32768) q = (d < 0) ? -16384 : 16383;
        if (q > 16383) q = 16383;
        if (q < -16384) q = -16384;
        out[1] = (i16)(q + cy);
        out[2] = z;
        out += 4;
    }
}

/* =================================================================== nucleo: relleno de poligonos */
static const u16 lmask[4] = { 0xFFFF, 0x3F3F, 0x0F0F, 0x0303 };
static const u16 rmask[4] = { 0xC0C0, 0xF0F0, 0xFCFC, 0xFFFF };

static i16 hl_drawn;

static void hline_c(i16 l, i16 r, i16 y, u16 pat)
{
    i16 w = S.width, wl, wr, k;
    u16 *row, ml, mr;
    if (r < 0 || l >= w) return;
    if (l < 0) l = 0;
    if (r >= w) r = (i16)(w - 1);
    hl_drawn = 1;
    row = (u16 *)(S.base + (i32)y * QL3D_ROW_BYTES);
    wl = (i16)(l >> 2);
    wr = (i16)(r >> 2);
    ml = lmask[l & 3];
    mr = rmask[r & 3];
    if (wl == wr) {
        ml &= mr;
        row[wl] = (u16)((row[wl] & ~ml) | (pat & ml));
    } else {
        row[wl] = (u16)((row[wl] & ~ml) | (pat & ml));
        for (k = (i16)(wl + 1); k < wr; k++) row[k] = pat;
        row[wr] = (u16)((row[wr] & ~mr) | (pat & mr));
    }
}

typedef struct { i16 idx; i16 rows; i16 done; i32 x; i32 slope; } chain_t;

static i32 slope_of(i32 dx, i32 dy)
{
    i32 q, r, f;
    if (dy == 1) return dx << 16;
    if (dy == 2) return dx << 15;
    if (dy < 256) return dx * (i32)ql3d_recip[dy];
    q = dx / dy;
    r = dx - q * dy;
    if (r < 0) f = -(i32)((((u32)(-r)) << 16) / (u32)dy);
    else       f = (i32)((((u32)r) << 16) / (u32)dy);
    return (q << 16) + f;
}

static void edge_next(chain_t *c, const i16 *pts, i16 n, i16 dir, i16 ycur)
{
    i16 j, ys, ye, guard, k;
    i32 slope;
    guard = n;
    for (;;) {
        if (guard-- <= 0) { c->done = 1; return; }
        j = (i16)(c->idx + dir);
        if (j >= n) j = 0; else if (j < 0) j = (i16)(n - 1);
        ys = pts[2 * c->idx + 1];
        ye = pts[2 * j + 1];
        if (ye < ys) { c->done = 1; return; }
        if (ye == ys || ye <= ycur) { c->idx = j; continue; }
        slope = slope_of((i32)(pts[2 * j] - pts[2 * c->idx]), (i32)(ye - ys));
        k = (ycur > ys) ? (i16)(ycur - ys) : 0;
        c->x = ((i32)pts[2 * c->idx] << 16) + slope * (i32)k;
        c->slope = slope;
        c->rows = (i16)(ye - ((ycur > ys) ? ycur : ys));
        c->idx = j;
        c->done = 0;
        return;
    }
}

/* Rellena un poligono convexo. pts = x0,y0,x1,y1... ; devuelve 1 si escribio algun pixel.
 * Actualiza el rectangulo sucio (filas y palabras) del frame. */
i32 ql3d_poly(i32 n32, const i16 *pts, u32 pe, u32 po, i32 twosided32)
{
    i16 k, xmin, xmax, ymin, ymax, x, y, t, w, h, y0, y1, ycur, cnt, l, r, tmp;
    i16 n = (i16)n32, twosided = (i16)twosided32;
    chain_t A, B;
    u16 pw[2];
    i32 cross;

    w = S.width; h = S.height;
    xmin = xmax = pts[0]; ymin = ymax = pts[1];
    for (k = 1; k < n; k++) {
        x = pts[2 * k]; y = pts[2 * k + 1];
        if (x < xmin) xmin = x;
        if (x > xmax) xmax = x;
        if (y < ymin) ymin = y;
        if (y > ymax) ymax = y;
    }
    if (xmax < 0 || xmin >= w || ymax < 0 || ymin >= h || ymax == ymin) return 0;
    if (!twosided) {
        cross = (i32)(pts[2] - pts[0]) * (i32)(pts[5] - pts[1]) - (i32)(pts[4] - pts[0]) * (i32)(pts[3] - pts[1]);
        if (cross <= 0) return 0;
    }
    y0 = (ymin < 0) ? 0 : ymin;
    y1 = (ymax > h) ? h : ymax;                     /* exclusivo */
    if (y0 < S.dmin) S.dmin = y0;
    if ((i16)(y1 - 1) > S.dmax) S.dmax = (i16)(y1 - 1);
    x = (i16)((xmin < 0 ? 0 : xmin) >> 2);          /* columnas (palabras) tocadas */
    if (x < S.dwl) S.dwl = x;
    x = (i16)((xmax >= w ? w - 1 : xmax) >> 2);
    if (x > S.dwr) S.dwr = x;

    t = 0;
    for (k = 0; k < n; k++) if (pts[2 * k + 1] == ymin) { t = k; break; }
    A.idx = B.idx = t; A.rows = B.rows = 0; A.done = B.done = 0;
    pw[0] = (u16)(pe >> 16); pw[1] = (u16)(po >> 16);
    hl_drawn = 0;
    ycur = y0;
    edge_next(&A, pts, n, 1, ycur);
    edge_next(&B, pts, n, -1, ycur);
    while (ycur < y1) {
        if (A.rows <= 0) edge_next(&A, pts, n, 1, ycur);
        if (B.rows <= 0) edge_next(&B, pts, n, -1, ycur);
        if (A.done || B.done) break;
        cnt = (A.rows < B.rows) ? A.rows : B.rows;
        if (cnt > (i16)(y1 - ycur)) cnt = (i16)(y1 - ycur);
        A.rows = (i16)(A.rows - cnt);
        B.rows = (i16)(B.rows - cnt);
        while (cnt-- > 0) {
            l = (i16)(A.x >> 16);
            r = (i16)(B.x >> 16);
            if (l > r) { tmp = l; l = r; r = tmp; }
            hline_c(l, r, ycur, pw[ycur & 1]);
            A.x += A.slope;
            B.x += B.slope;
            ycur++;
        }
    }
    return hl_drawn;
}

/* Triangulo: mismos pixeles que ql3d_poly con n = 3 (los bordes se recorren igual, asi que no hay grietas con las caras vecinas).
 * p0,p1,p2 apuntan a pares (x,y) de i16 (p. ej. entradas de ql3d_proj). */
i32 ql3d_tri(const i16 *p0, const i16 *p1, const i16 *p2, u32 pe, u32 po, i32 twosided)
{
    i16 pts[6];
    pts[0] = p0[0]; pts[1] = p0[1];
    pts[2] = p1[0]; pts[3] = p1[1];
    pts[4] = p2[0]; pts[5] = p2[1];
    return ql3d_poly(3, pts, pe, po, twosided);
}

/* =================================================================== primitivas 2D: punto y linea */
#define CLAMPC(v) ((v) < -16384 ? -16384 : ((v) > 16383 ? 16383 : (v)))

static void touch_px(i16 x, i16 y)               /* anota fila y palabra tocadas */
{
    i16 wd = (i16)(x >> 2);
    if (y < S.dmin) S.dmin = y;
    if (y > S.dmax) S.dmax = y;
    if (wd < S.dwl) S.dwl = wd;
    if (wd > S.dwr) S.dwr = wd;
}

static void put_px(i16 x, i16 y, u16 wv)         /* sin comprobar limites */
{
    u16 *row, m;
    m = (u16)(0xC0C0 >> (2 * (x & 3)));
    row = (u16 *)(S.base + (i32)y * QL3D_ROW_BYTES) + (x >> 2);
    *row = (u16)((*row & ~m) | (wv & m));
}

void ql3d_plot(i16 x, i16 y, i16 colour)
{
    if (x < 0 || y < 0 || x >= S.width || y >= S.height) return;
    put_px(x, y, ql3d_pixels(colour, colour, colour, colour));
    touch_px(x, y);
}

#define OC_L 1
#define OC_R 2
#define OC_T 4
#define OC_B 8
static i16 outcode(i32 x, i32 y, i16 w, i16 h)
{
    i16 c = 0;
    if (x < 0) c |= OC_L; else if (x >= w) c |= OC_R;
    if (y < 0) c |= OC_T; else if (y >= h) c |= OC_B;
    return c;
}

/* Cohen-Sutherland + Bresenham. Las coordenadas se saturan a [-16384, 16383]. Devuelve 1 si dibujo algo. */
static i16 line_c(i16 x0, i16 y0, i16 x1, i16 y1, i16 colour)
{
    i32 ax = CLAMPC(x0), ay = CLAMPC(y0), bx = CLAMPC(x1), by = CLAMPC(y1), dx, dy, sx, sy, err, e2, t;
    i16 w = S.width, h = S.height, ca, cb, c;
    u16 wv;
    ca = outcode(ax, ay, w, h);
    cb = outcode(bx, by, w, h);
    for (;;) {
        if (!(ca | cb)) break;
        if (ca & cb) return 0;
        if (!ca) {                                   /* trabajar siempre con el extremo a (el que esta fuera) */
            t = ax; ax = bx; bx = t;
            t = ay; ay = by; by = t;
            c = ca; ca = cb; cb = c;
        }
        if (ca & OC_T)      { ax = ax + (bx - ax) * (0 - ay) / (by - ay);         ay = 0; }
        else if (ca & OC_B) { ax = ax + (bx - ax) * ((h - 1) - ay) / (by - ay);   ay = h - 1; }
        else if (ca & OC_L) { ay = ay + (by - ay) * (0 - ax) / (bx - ax);         ax = 0; }
        else                { ay = ay + (by - ay) * ((w - 1) - ax) / (bx - ax);   ax = w - 1; }
        ca = outcode(ax, ay, w, h);
    }
    touch_px((i16)ax, (i16)ay);
    touch_px((i16)bx, (i16)by);
    wv = ql3d_pixels(colour, colour, colour, colour);
    dx = bx - ax; if (dx < 0) dx = -dx;
    dy = by - ay; if (dy < 0) dy = -dy;
    sx = (ax < bx) ? 1 : -1;
    sy = (ay < by) ? 1 : -1;
    err = dx - dy;
    for (;;) {
        put_px((i16)ax, (i16)ay, wv);
        if (ax == bx && ay == by) break;
        e2 = 2 * err;
        if (e2 > -dy) { err -= dy; ax += sx; }
        if (e2 < dx)  { err += dx; ay += sy; }
    }
    return 1;
}

void ql3d_line(i16 x0, i16 y0, i16 x1, i16 y1, i16 colour)
{
    (void)line_c(x0, y0, x1, y1, colour);
}

/* =================================================================== nucleo: caras */
/* Recorre las caras del modelo (vertices ya proyectados en ql3d_proj). Devuelve cuantas dibujo (poligonos, lineas, puntos).
 * Una cara dependiente solo se procesa si la ultima cara no dependiente se dibujo. */
i32 ql3d_faces(const u8 *model)
{
    const u8 *p, *idx;
    i16 n, b, col, k, prev, d;
    i16 pts[QL3D_MAX_POLY * 2];
    const i16 *q0, *q1, *q2;
    i32 drawn, cross;

    p = model + QL3D_HDR + 3 * (i32)model[0];
    drawn = 0;
    prev = 0;
    for (;;) {
        b = *p++;
        if (b == 0) break;
        n = (i16)(b & 15);
        col = *p++;
        if (b & QL3D_F_ALT) {
            if (S.alt) col = *p;
            p++;
        }
        idx = p;
        p += n;
        if ((b & QL3D_F_DEPENDENT) && !prev) continue;
        if (n < 1) continue;
        d = 0;
        if (n == 1) {
            q0 = &ql3d_proj[idx[0] * 4];
            if (q0[0] >= 0 && q0[1] >= 0 && q0[0] < S.width && q0[1] < S.height) {
                ql3d_plot(q0[0], q0[1], (i16)(col & 7));
                d = 1;
            }
        } else if (n == 2) {
            q0 = &ql3d_proj[idx[0] * 4]; q1 = &ql3d_proj[idx[1] * 4];
            d = line_c(q0[0], q0[1], q1[0], q1[1], (i16)(col & 7));
        } else {
            q0 = &ql3d_proj[idx[0] * 4]; q1 = &ql3d_proj[idx[1] * 4]; q2 = &ql3d_proj[idx[2] * 4];
            cross = (i32)(q1[0] - q0[0]) * (i32)(q2[1] - q0[1]) - (i32)(q2[0] - q0[0]) * (i32)(q1[1] - q0[1]);
            if ((b & QL3D_F_2SIDED) || cross > 0) {             /* orientacion ya comprobada: el relleno no la repite */
                if (n == 3) {
                    d = (i16)ql3d_tri(q0, q1, q2, ql3d_pat[col * 2], ql3d_pat[col * 2 + 1], 1);
                } else {
                    for (k = 0; k < n; k++) {
                        pts[2 * k]     = ql3d_proj[idx[k] * 4];
                        pts[2 * k + 1] = ql3d_proj[idx[k] * 4 + 1];
                    }
                    d = (i16)ql3d_poly((i32)n, pts, ql3d_pat[col * 2], ql3d_pat[col * 2 + 1], 1);
                }
            }
        }
        if (!(b & QL3D_F_DEPENDENT)) prev = d;
        drawn += d;
    }
    return drawn;
}

/* =================================================================== nucleos: limpieza y copia */
void ql3d_clear(i32 y0, i32 y1, i32 wl, i32 wr, u32 pat)
{
    i32 y, k;
    u16 *row, wv = (u16)(pat >> 16);
    for (y = y0; y <= y1; y++) {
        row = (u16 *)(S.base + y * QL3D_ROW_BYTES);
        for (k = wl; k <= wr; k++) row[k] = wv;
    }
}

void ql3d_blit(u8 *dst, i32 y0, i32 y1, i32 wl, i32 wr)
{
    i32 y, k;
    const u16 *s;
    u16 *d;
    for (y = y0; y <= y1; y++) {
        s = (const u16 *)(S.base + y * QL3D_ROW_BYTES);
        d = (u16 *)(dst + y * QL3D_ROW_BYTES);
        for (k = wl; k <= wr; k++) d[k] = s[k];
    }
}

/* =================================================================== objetos */
/* Divisiones saturantes (lo que hacen divs.w / divu.w al desbordar): el resultado solo se compara con tamanos de
 * ventana, asi que saturar no cambia nunca el descarte. */
static i32 divs_sat(i32 a, i32 b)                 /* b > 0 */
{
    i32 q = a / b;
    if (q > 32767) q = 32767;
    if (q < -32768) q = -32768;
    return q;
}

static i32 divu_sat(u32 a, u32 b)
{
    u32 q = a / b;
    return (i32)(q > 65535UL ? 65535UL : q);
}

/* Prepara ql3d_o. Devuelve -1 (descartado), 0 (punto sub-pixel ya dibujado), 1 (listo para xform+faces). */
i32 ql3d_prepare(const u8 *model, const i16 *rot, i16 px, i16 py, i16 pz)
{
    i32 radius, sx, sy, rp, v;
    i16 sh, i, shx;
    i16 fmax;

    radius = ((i32)model[2] << 8) | model[3];
    sh = model[1];
    if ((i32)pz - radius < (i32)S.znear || (i32)pz + radius > QL3D_ZMAX) return -1;
    shx = (i16)(14 - sh - S.fs);
    if (shx < 0) return -1;

    fmax = (S.fx > S.fy) ? S.fx : S.fy;
    sx = divs_sat((i32)px * S.fx, pz);
    sy = divs_sat((i32)py * S.fy, pz);
    rp = divu_sat((u32)radius * (u32)fmax, (u32)pz) + 1;
    if (S.cx + sx + rp < 0 || S.cx + sx - rp >= S.width ||
        S.cy - sy + rp < 0 || S.cy - sy - rp >= S.height) return -1;
    if (radius * fmax < (i32)pz) {                      /* menos de 1 pixel */
        ql3d_plot((i16)(S.cx + sx), (i16)(S.cy - sy), (i16)(model[4] & 7));
        return 0;
    }
    for (i = 0; i < 3; i++) {
        v = ((i32)rot[i] * S.fx) >> S.fs;       if (v > 32767) v = 32767; if (v < -32768) v = -32768;
        ql3d_o.m[i] = (i16)v;
        v = -(((i32)rot[3 + i] * S.fy) >> S.fs); if (v > 32767) v = 32767; if (v < -32768) v = -32768;
        ql3d_o.m[3 + i] = (i16)v;
        ql3d_o.m[6 + i] = rot[6 + i];
    }
    ql3d_o.tx = (i32)px * S.fx;
    ql3d_o.ty = -((i32)py * S.fy);
    ql3d_o.tz = pz;
    ql3d_o.shx = shx;
    ql3d_o.shz = (i16)(14 - sh);
    return 1;
}

i32 ql3d_draw(const u8 *model, const i16 *rot, i16 px, i16 py, i16 pz)
{
    i32 r = ql3d_prepare(model, rot, px, py, pz);
    if (r <= 0) return r;
    ql3d_xform(model);
    return ql3d_faces(model);
}

i32 ql3d_draw_wire(const u8 *model, const i16 *rot, i16 px, i16 py, i16 pz, i16 colour)
{
    i32 r = ql3d_prepare(model, rot, px, py, pz);
    if (r <= 0) return r;
    ql3d_xform(model);
    ql3d_wire(model, colour);
    return 1;
}

/* ------------------------------------------------------------------ escena (orden del pintor) */
void ql3d_scene_reset(void) { ql3d_nscene = 0; }

i16 ql3d_scene_add(const u8 *model, const i16 *rot, i16 px, i16 py, i16 pz)
{
    i16 i, j;
    ql3d_sobj *s;
    if (ql3d_nscene >= QL3D_MAX_OBJECTS) return -1;
    s = &ql3d_scene[ql3d_nscene];
    s->model = model; s->rot = rot; s->x = px; s->y = py; s->z = pz;
    /* insercion ordenada: z descendente (lejos primero) */
    i = ql3d_nscene;
    while (i > 0 && ql3d_scene[ql3d_order[i - 1]].z < pz) { ql3d_order[i] = ql3d_order[i - 1]; i--; }
    ql3d_order[i] = (u8)ql3d_nscene;
    j = ql3d_nscene++;
    return j;
}

i32 ql3d_scene_draw(void)
{
    i16 i;
    i32 cnt = 0;
    const ql3d_sobj *s;
    for (i = 0; i < ql3d_nscene; i++) {
        s = &ql3d_scene[ql3d_order[i]];
        if (ql3d_draw(s->model, s->rot, s->x, s->y, s->z) >= 0) cnt++;
    }
    return cnt;
}

/* =================================================================== malla de alambre */
/* Aristas de las caras frontales del ultimo ql3d_xform (lineas y puntos siempre). */
void ql3d_wire(const u8 *model, i16 colour)
{
    const u8 *p, *idx;
    i16 n, b, k, a, c2;
    i32 cross;
    const i16 *q0, *q1, *q2;

    p = model + QL3D_HDR + 3 * (i32)model[0];
    for (;;) {
        b = *p++;
        if (b == 0) break;
        n = (i16)(b & 15);
        p++;
        if (b & QL3D_F_ALT) p++;
        idx = p;
        p += n;
        if (n < 1) continue;
        if (n == 1) {
            ql3d_plot(ql3d_proj[idx[0] * 4], ql3d_proj[idx[0] * 4 + 1], colour);
            continue;
        }
        if (n >= 3 && !(b & QL3D_F_2SIDED)) {
            q0 = &ql3d_proj[idx[0] * 4]; q1 = &ql3d_proj[idx[1] * 4]; q2 = &ql3d_proj[idx[2] * 4];
            cross = (i32)(q1[0] - q0[0]) * (q2[1] - q0[1]) - (i32)(q2[0] - q0[0]) * (q1[1] - q0[1]);
            if (cross <= 0) continue;
        }
        for (k = 0; k < n; k++) {
            if (n == 2 && k == 1) break;
            a = idx[k]; c2 = idx[(k + 1 == n) ? 0 : k + 1];
            (void)line_c(ql3d_proj[a * 4], ql3d_proj[a * 4 + 1], ql3d_proj[c2 * 4], ql3d_proj[c2 * 4 + 1], colour);
        }
    }
}
