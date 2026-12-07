/*
 * demo_fov.c - Ejemplo de uso de la API ql3d en el Sinclair QL (modo 8, 256x256).
 *
 *   F1       alto de la ventana 3D    (64 -> 128 -> 192 -> 256 -> 64 ...)
 *   F2       ancho de la ventana 3D   (64 -> 128 -> 192 -> 256 -> 64 ...)
 *   F4       distancia al objeto (1, 2, 3, 4, 6, 8 radios + plano cercano; cicla)
 *   F3       siguiente objeto, del mas simple al mas complejo (y vuelta al primero)
 *   cursores mueven el objeto (izq/der = X, arriba/abajo = Y)
 *   ESC      salir
 *
 * Con la focal fija, una ventana mas grande ve un campo de vision mayor (se ve mas escena), no la misma
 * escena ampliada. Por eso el objeto "se hace pequeno" respecto a la ventana al crecer.
 *
 * Teclado: SOLO se leen las filas 0 (F1..F5) y 1 (cursores, ESC) de la matriz con KEYROW (IPC, comando 9);
 * cada fila es una llamada IPC lenta, asi que se leen dos por fotograma y nada mas.
 *
 * Objetos: 5 primitivas (tests/models) y las 26 naves de la demo (ships.h, generado por
 * tools/datos2ql3d.py a partir de reference/demo). Las naves usan la tabla de 40 patrones del motor original.
 *
 * Datos en pantalla: FPS (media de 1 s), ms por fotograma y su reparto (dibujo 3D / copia a pantalla / texto),
 * tamano de ventana, datos del modelo (vertices, caras, puntos, radio), caras dibujadas, filas sucias y posicion.
 * El texto solo se rehace cada 10 fotogramas (o al cambiar de ventana u objeto): imprimir es caro en el 68008.
 * La ventana 3D esta centrada en la pantalla. Una raya blanca de 1 pixel la rodea por fuera (se ve solo si hay hueco:
 * con 256 de ancho o de alto no hay laterales o linea superior/inferior) y se pinta solo al cambiar el tamano.
 * El reloj es de 50 Hz (20 ms): los ms de cada fase son medias de 1 s, no medidas de un fotograma.
 *
 * Modo de dibujo (automatico, ql3d_auto_init): con Minerva arrancada con F3 hay dos paginas de pantalla ($20000 y $28000) y se
 * dibuja directamente en la oculta y se cambia de pagina (sin copiar); si no, un buffer de trabajo de 32 KB + ql3d_blit_to() a
 * la pantalla de QDOS ($20000), que solo copia las filas que cambian (ver doc/informe.md, secciones 7 y 9).
 *
 * Compilar:  make -C examples ql      (ver examples/Makefile)
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "ql3d.h"
#include "ql3d_sys.h"          /* doble buffer por hardware si Minerva arranco con F3 (automatico) */
#ifdef QL3D_HOST                 /* prueba en PC: examples/host_shim.c sustituye a QDOS */
extern void mt_dmode(short *mode, short *tv);
extern long fgetchid(void *f);
extern u8 *host_screen;
#else
#include <qdos.h>
#endif
#include "models.h"            /* model_cube, model_pyramid, ... (tests/models, generado por tools/qlmodel.py) */
#include "font8x8.h"
#ifdef DEMO_PROF
#include "qprof.h"            /* perfil en el sQLux (qltest/prof_demo.sh) */
#endif
#include "ships.h"            /* naves de la demo: ships[], NSHIPS, ship_pat[] (tools/datos2ql3d.py) */

/* ---------------------------- soporte QDOS (ql_sys.asm) ---------------------------- */
extern long ql_ipc(char *blk);
extern long ql_trap1(long d0, long d1, long d2, long d3);
extern long ql_trap3(long d0, long d1, long d2, long d3, long a0, long a1);
extern void ql_tick_on(void);
extern void ql_tick_off(void);
extern long ql_ticks(void);

#ifdef QL3D_HOST
#define SCREEN      host_screen
#else
#define SCREEN      ((u8 *)0x20000L)   /* pantalla de QDOS: 32 KB, 128 bytes por fila en modo 8 */
#endif
#define SCREEN_LONGS 8192L

/* ---------------------------- teclado: KEYROW ---------------------------- */
/* Fila 0: bit0 F4, bit1 F1, bit2 5, bit3 F2, bit4 F3, bit5 F5, bit6 4, bit7 7
 * Fila 1: bit0 ENTER, bit1 IZQ, bit2 ARRIBA, bit3 ESC, bit4 DER, bit5 \, bit6 ESPACIO, bit7 ABAJO */
#define ROW_F       0
#define ROW_CUR     1
#define KF1   0x02
#define KF2   0x08
#define KF3   0x10
#define KF4   0x01
#define KLEFT 0x02
#define KUP   0x04
#define KESC  0x08
#define KRIGHT 0x10
#define KDOWN 0x80

static long ipc_blk[2];                /* long: direccion par */

static int key_row(int row)
{
    char *b = (char *)ipc_blk;
    long r;
    b[0] = 9; b[1] = 1; b[2] = 0; b[3] = 0; b[4] = 0; b[5] = 0; b[6] = (char)row; b[7] = 2;
    r = ql_ipc(b);
    return (r < 0L) ? 0 : (int)(r & 0xFF);
}

/* ---------------------------- consola y modo de pantalla ---------------------------- */
#define IO_FBYTE 0x01L
#define SD_WDEF  0x0DL
#define SD_CURE  0x0EL
#define SD_CURS  0x0FL
#define SD_CLEAR 0x20L

static long con_in = -1L, con_out = -1L;
static short win_def[4];
static short orig_mode = -1;

static void flush_input(void)           /* KEYROW no consume las pulsaciones: vaciar la cola de la consola */
{
    int n;
    if (con_in < 0L) return;
    for (n = 0; n < 512; n++)
        if (ql_trap3(IO_FBYTE, 0L, 0L, 0L, con_in, 0L) != 0L) break;
}

static int sys_up = 0;

static void sys_shutdown(void)
{
    if (!sys_up) return;                /* idempotente: se llama a mano y desde atexit */
    sys_up = 0;
    ql_tick_off();                    /* la tarea del reloj esta en nuestro codigo: quitarla antes de salir */
    flush_input();
    if (orig_mode >= 0 && orig_mode != 8) {
        short mode = orig_mode, tv = -1;
        mt_dmode(&mode, &tv);
    }
    if (con_out >= 0L) {
        ql_trap3(SD_CLEAR, 0L, 0L, -1L, con_out, 0L);
        ql_trap3(SD_CURE, 0L, 0L, -1L, con_out, 0L);
    }
}

static void sys_init(void)
{
    short mode = -1, tv = -1;
    mt_dmode(&mode, &tv);               /* leer modo actual */
    if (mode == 0 || mode == 8) orig_mode = mode;
    mode = 8; tv = -1;
    mt_dmode(&mode, &tv);               /* modo 8: 256x256, 8 colores */
    con_in = (long)fgetchid(stdin);
    con_out = (long)fgetchid(stdout);
    win_def[0] = 512; win_def[1] = 256; win_def[2] = 0; win_def[3] = 0;
    ql_trap3(SD_WDEF, 0L, 0L, -1L, con_out, (long)win_def);   /* consola a pantalla completa, borde negro */
    ql_trap3(SD_CLEAR, 0L, 0L, -1L, con_out, 0L);
    ql_trap3(SD_CURS, 0L, 0L, -1L, con_out, 0L);              /* sin cursor */
    flush_input();
    ql_tick_on();
    sys_up = 1;
    atexit(sys_shutdown);
}

/* ---------------------------- texto 8x8 directo en pantalla ---------------------------- */
static u16 ink_tab[4][16];              /* nibble (4 pixeles de la fuente) -> palabra de modo 8, 4 tintas */
static const i16 ink_col[4] = { 7, 6, 4, 5 };   /* blanco, amarillo, verde, cian */
#define INK_W 0
#define INK_Y 1
#define INK_G 2
#define INK_C 3

static void text_init(void)
{
    int k, n, j, b[4];
    for (k = 0; k < 4; k++)
        for (n = 0; n < 16; n++) {
            for (j = 0; j < 4; j++) b[j] = ((n >> (3 - j)) & 1) ? ink_col[k] : 0;   /* bit alto = pixel izquierdo */
            ink_tab[k][n] = ql3d_pixels(b[0], b[1], b[2], b[3]);
        }
}

/* Escribe el caracter 'ch' en la celda (col,row) de 8x8 px de la pantalla 'dst' (base de una pantalla completa: la real o hud_img):
 * 2 palabras por fila de la celda. */
#define TEXT_COLS 32
static void text_cell(u8 *dst, int col, int row, int ch, int ink)
{
    int y;
    u16 *p;
    const unsigned char *g;
    if (ch < 32 || ch > 127) ch = '?';
    g = font8x8[ch - 32];
    p = (u16 *)(dst + (long)row * 8L * QL3D_ROW_BYTES + (long)col * 4L);
    for (y = 0; y < 8; y++) {
        p[0] = ink_tab[ink][g[y] >> 4];
        p[1] = ink_tab[ink][g[y] & 15];
        p = (u16 *)((u8 *)p + QL3D_ROW_BYTES);
    }
}

/* ---------------------------- modelos: datos y orden de complejidad ---------------------------- */
typedef struct {
    const u8 *m;
    const char *name;
    int is_ship;
    int nverts, nfaces, npts, radius, cost;
} model_info;

#define NPRIM   5
#define NMODELS (NPRIM + NSHIPS)
static model_info mi[NMODELS];

static void model_measure(model_info *mdl)
{
    const u8 *p = mdl->m;
    mdl->nverts = p[0];
    mdl->radius = (p[2] << 8) | p[3];
    p += QL3D_HDR + 3 * mdl->nverts;
    mdl->nfaces = 0;
    mdl->npts = 0;
    while (*p) {
        int n = *p & 15;
        p += 2 + ((*p & QL3D_F_ALT) ? 1 : 0) + n;
        mdl->nfaces++;
        mdl->npts += n;
    }
    mdl->cost = mdl->nverts + mdl->nfaces + mdl->npts;   /* aprox. del trabajo: transformar + recorrer + rellenar */
}

static void models_init(void)
{
    int i, j;
    model_info t;
    mi[0].m = model_pyramid; mi[0].name = "PIRAMIDE";
    mi[1].m = model_cube;    mi[1].name = "CUBO";
    mi[2].m = model_octa;    mi[2].name = "OCTAEDRO";
    mi[3].m = model_ship;    mi[3].name = "NAVE SIMPLE";
    mi[4].m = model_prism;   mi[4].name = "PRISMA 8";
    for (i = 0; i < NPRIM; i++) mi[i].is_ship = 0;
    for (i = 0; i < NSHIPS; i++) {
        mi[NPRIM + i].m = ships[i].m;
        mi[NPRIM + i].name = ships[i].name;
        mi[NPRIM + i].is_ship = 1;
    }
    for (i = 0; i < NMODELS; i++) model_measure(&mi[i]);
    for (i = 1; i < NMODELS; i++)            /* insercion: de menor a mayor coste */
        for (j = i; j > 0 && mi[j].cost < mi[j - 1].cost; j--) { t = mi[j]; mi[j] = mi[j - 1]; mi[j - 1] = t; }
}

/* Distancia del objeto segun su radio y el paso elegido con F4 (por defecto 2 radios + plano cercano 64) */
static const int dist_k[] = { 1, 2, 3, 4, 6, 8 };       /* distancia = k radios + plano cercano (F4 cicla) */
#define NDIST 6
static int dist_idx = 1;                                  /* 2 radios: llena la ventana de 128x128 */
static i16 model_pz(const model_info *mdl)
{
    return (i16)(dist_k[dist_idx] * mdl->radius + 64);
}

/* Las naves usan los 40 patrones extraidos de la demo; las primitivas, los de ql3d por defecto */
static void patterns_apply(const model_info *mdl)
{
    int i;
    ql3d_pat_default();
    if (mdl->is_ship)
        for (i = 0; i < 40; i++) ql3d_pat_set((i16)i, ship_pat[i][0], ship_pat[i][1]);
}

/* ---------------------------- ventana 3D ---------------------------- */
#define FOCAL     110           /* focal fija en pixeles: ventana mayor = campo de vision mayor */
static u8 back[32768];          /* buffer de trabajo: pantalla completa de modo 8 */
static i16 win_w = 128, win_h = 128;   /* siempre multiplos de 64: 64, 128, 192, 256 */
static i16 win_x0, win_y0;
static void border_rows(u8 *base, int ya, int yb);

static u8 *pg[2];                          /* paginas de pantalla (1 o 2): lo que se pinte aparte del 3D va en todas */
static int npg = 1;

static void clear_screen(void)
{
    i32 *p;
    long n;
    int k;
    for (k = 0; k < npg; k++)
        for (p = (i32 *)pg[k], n = 0; n < SCREEN_LONGS; n++) *p++ = 0;         /* i32 = 4 bytes tambien en el PC */
}

/* (Re)define la ventana, centrada en la pantalla (horizontal y vertical); el texto va arriba.
 * ql3d_init() reinicia patrones y proyeccion, asi que se vuelven a poner. */
static void viewport_apply(const model_info *mdl)
{
    int i;
    win_x0 = (i16)((256 - win_w) >> 1);
    win_y0 = (i16)((256 - win_h) >> 1);
    ql3d_auto_init(back, SCREEN, win_x0, win_y0, win_w, win_h);
    npg = ql3d_auto_pages(pg);
    ql3d_set_projection(FOCAL, 192);        /* 192 = aspecto del pixel de modo 8 */
    ql3d_set_znear(64);
    patterns_apply(mdl);
    clear_screen();
    for (i = 0; i < npg; i++) border_rows(pg[i], 0, 255);      /* el marco: una sola vez por cambio de tamano */
}

/* ---------------------------- marco blanco ---------------------------- */
/* Marco de 1 pixel en el anillo de pixeles JUSTO POR FUERA de la ventana 3D (x0-1 .. x0+w, y0-1 .. y0+h), recortado a la
 * pantalla: con 256 de ancho no hay columnas laterales y con 256x256 no se ve nada. Como la copia (ql3d_blit_to) solo toca
 * el interior de la ventana, se pinta UNA vez al cambiar el tamano. Solo se repone en hud_img (la imagen del texto) cuando el
 * texto llega hasta el marco, porque su copia a pantalla lo pisaria.
 * base = pantalla completa o hud_img (mismo formato, 128 bytes por fila); pinta las filas de pantalla ya..yb.
 * Mascaras de modo 8: el pixel 0 ocupa los bits 15,14,7,6 y el pixel 3 los bits 9,8,1,0. */
static void border_rows(u8 *base, int ya, int yb)
{
    u16 wh = ql3d_pixels(7, 7, 7, 7);
    u16 w0 = ql3d_pixels(7, 0, 0, 0), w3 = ql3d_pixels(0, 0, 0, 7);
    int xl = win_x0 - 1, xr = win_x0 + win_w;         /* columnas del marco (fuera de pantalla si < 0 o > 255) */
    int yt = win_y0 - 1, yd = win_y0 + win_h;         /* filas del marco */
    int y, k, kl = win_x0 >> 2, kr = xr >> 2;          /* kl..kr-1: palabras enteras bajo la ventana */
    u16 *row;
    if (ya < 0) ya = 0;
    if (yb > 255) yb = 255;
    for (y = ya; y <= yb; y++) {
        if (y < yt || y > yd) continue;
        row = (u16 *)(base + (long)y * QL3D_ROW_BYTES);
        if (y == yt || y == yd) {                      /* linea horizontal: pixeles x0-1 .. x0+w */
            if (xl >= 0) row[kl - 1] = (u16)((row[kl - 1] & 0xFCFC) | w3);
            for (k = kl; k < kr; k++) row[k] = wh;
            if (xr <= 255) row[kr] = (u16)((row[kr] & 0x3F3F) | w0);
        } else {                                       /* laterales */
            if (xl >= 0) row[kl - 1] = (u16)((row[kl - 1] & 0xFCFC) | w3);
            if (xr <= 255) row[kr] = (u16)((row[kr] & 0x3F3F) | w0);
        }
    }
}

/* ---------------------------- HUD ---------------------------- */
/* El texto se prepara en hud_img (una imagen de 8 lineas de texto = 64 filas de pantalla) y se copia a la pantalla.
 * Se rehace solo cada HUD_PERIOD fotogramas (o al cambiar de ventana u objeto): imprimir texto es caro en el 68008.
 * Si la ventana es de 256x256 invade esas filas: tras cada copia se vuelven a copiar desde hud_img las que se pisaron. */
#define HUD_LINES  8
#define HUD_ROWS   (8 * HUD_LINES)
#define HUD_PERIOD 10
static u16 hud_buf[HUD_ROWS * 64];        /* u16: direccion par */
#define hud_img ((u8 *)hud_buf)
#define HUD_STRIDE 36                       /* 32 columnas + terminador, multiplo de 4: se compara por palabras largas */
static u32 hud_w[HUD_LINES * HUD_STRIDE / 4], hud_old_w[HUD_LINES * HUD_STRIDE / 4];
#define hud     ((char (*)[HUD_STRIDE])hud_w)
#define hud_old ((char (*)[HUD_STRIDE])hud_old_w)
static char hud_dirty[TEXT_COLS];
static const int hud_ink[HUD_LINES] = { INK_Y, INK_G, INK_G, INK_W, INK_C, INK_C, INK_W, INK_W };

static void rows_copy(u8 *scr, int y0, int y1)      /* filas y0..y1 de hud_img -> la pagina scr */
{
    i32 *s, *d;
    int y, k;
    for (y = y0; y <= y1; y++) {
        s = (i32 *)(hud_img + (long)y * QL3D_ROW_BYTES);
        d = (i32 *)(scr + (long)y * QL3D_ROW_BYTES);
        for (k = 0; k < QL3D_ROW_BYTES / 4; k++) d[k] = s[k];
    }
}

/* Formateador minimo: el sprintf de la biblioteca de C cuesta decenas de miles de ciclos por llamada en el 68008. */
static char *hp, *hl;
static void hbeg(int line) { hp = hl = hud[line]; }
static void hend(void) { while (hp < hl + TEXT_COLS) *hp++ = ' '; *hp = 0; }       /* rellena a 32 columnas */
static void hs(const char *s) { while (*s && hp < hl + TEXT_COLS) *hp++ = *s++; }
static void hn(long v)                      /* entero decimal por restas: sin divisiones */
{
    static const long pw[9] = { 100000000L, 10000000L, 1000000L, 100000L, 10000L, 1000L, 100L, 10L, 1L };
    int i = 0, d;
    if (v < 0) { *hp++ = '-'; v = -v; }
    while (i < 8 && v < pw[i]) i++;          /* salta los ceros de la izquierda */
    for (; i < 9; i++) {
        for (d = 0; v >= pw[i]; d++) v -= pw[i];
        *hp++ = (char)('0' + d);
    }
}

/* Copia de hud_img a la pantalla la celda (col,row): 8 filas de 4 bytes */
static void cell_copy(int col, int row)
{
    i32 *s, *d;
    int y, k;
    for (y = 8 * row; y < 8 * row + 8; y++) {
        s = (i32 *)(hud_img + (long)y * QL3D_ROW_BYTES + (long)col * 4L);
        for (k = 0; k < npg; k++) {
            d = (i32 *)(pg[k] + (long)y * QL3D_ROW_BYTES + (long)col * 4L);
            *d = *s;
        }
    }
}

/* Redibuja SOLO los caracteres que han cambiado desde la ultima vez (force = todos): en hud_img y en la pantalla.
 * Los textos casi no cambian entre refrescos (cambian las cifras), asi que sale muy barato. */
static void hud_refresh(int force)
{
    int i, c, changed;
    char ch, old;
    for (i = 0; i < HUD_LINES; i++) {
        if (!force) {                                   /* linea sin cambios: 8 palabras largas */
            const u32 *a = &hud_w[i * (HUD_STRIDE / 4)], *b = &hud_old_w[i * (HUD_STRIDE / 4)];
            if (a[0] == b[0] && a[1] == b[1] && a[2] == b[2] && a[3] == b[3] && a[4] == b[4] && a[5] == b[5] && a[6] == b[6] && a[7] == b[7]) continue;
        }
        changed = 0;
        for (c = 0; c < TEXT_COLS; c++) {
            ch = hud[i][c]; if (ch == 0) ch = ' ';
            old = hud_old[i][c];
            if (!force && ch == old) continue;
            text_cell(hud_img, c, i, ch, hud_ink[i]);
            hud_old[i][c] = ch;
            changed = c + 1;                                 /* ultima celda tocada de la linea */
            hud_dirty[c] = 1;
        }
        if (!changed) continue;
        if (win_y0 - 1 < HUD_ROWS) border_rows(hud_img, 8 * i, 8 * i + 7);     /* el texto pisa el marco: se repone en la imagen */
        for (c = 0; c < changed; c++) if (hud_dirty[c]) { cell_copy(c, i); hud_dirty[c] = 0; }
    }
}

/* ---------------------------- programa ---------------------------- */
int main(void)
{
    i16 rot[9];
    i16 px = 0, py = 0, pz;
    u8 pitch = 24, yaw = 0, roll = 0;
    int cur = 0, keys0, keys1, prev0 = 0;
    int resized = 1, changed = 1;
    int overlay = 0, r0, r1;
    i32 ndrawn = 0;
    long t0, t1, t2, t3;                       /* ticks (20 ms) al inicio de cada fase */
    long acc_total = 0, acc_draw = 0, acc_blit = 0, acc_hud = 0, win_start;
    long frames = 0, fps10 = 0, ms_total = 0, ms_draw = 0, ms_blit = 0, ms_hud = 0;
    long total_frames = 0;
    int i;
    char *h;

#ifdef DEMO_PROF
    PROF_BASE(main);
#endif
    sys_init();
    text_init();
    models_init();
    memset(hud_w, 0, sizeof(hud_w));
    memset(hud_old_w, 0, sizeof(hud_old_w));
    memset(hud_buf, 0, sizeof(hud_buf));
    pz = model_pz(&mi[cur]);

    win_start = ql_ticks();
    for (;;) {
        t0 = ql_ticks();
#ifdef DEMO_PROF
        if (total_frames == 60) { PROF_DUMP(98); }
        if (total_frames == 300) { PROF_DUMP(1); PROF_MARK(255); break; }
#endif

        /* ---- entrada: solo las filas 0 y 1 de la matriz ---- */
        keys0 = key_row(ROW_F);
        keys1 = key_row(ROW_CUR);
        if (keys1 & KESC) break;
        if ((keys0 & KF1) && !(prev0 & KF1)) { win_h = (i16)(win_h >= 256 ? 64 : win_h + 64); resized = 1; }
        if ((keys0 & KF2) && !(prev0 & KF2)) { win_w = (i16)(win_w >= 256 ? 64 : win_w + 64); resized = 1; }
        if ((keys0 & KF3) && !(prev0 & KF3)) { cur = (cur + 1) % NMODELS; px = 0; py = 0; pz = model_pz(&mi[cur]); resized = 1; }
        if ((keys0 & KF4) && !(prev0 & KF4)) { dist_idx = (dist_idx + 1) % NDIST; pz = model_pz(&mi[cur]); changed = 1; }
        prev0 = keys0;
        if (keys1 & KLEFT)  px = (i16)(px - 4);
        if (keys1 & KRIGHT) px = (i16)(px + 4);
        if (keys1 & KUP)    py = (i16)(py + 4);
        if (keys1 & KDOWN)  py = (i16)(py - 4);
        if (px < -300) px = -300;
        if (px > 300) px = 300;
        if (py < -300) py = -300;
        if (py > 300) py = 300;

        if (resized) {                           /* ventana nueva (o patrones nuevos): pantalla en blanco y todo se repinta */
            viewport_apply(&mi[cur]);
            changed = 1;
            resized = 0;
        }
        /* la ventana (o su marco) llega hasta las lineas de texto: el texto se superpone a la imagen */
        overlay = (win_y0 - 1 < HUD_ROWS);

        /* ---- 3D: dibujar en el buffer de trabajo ---- */
        yaw = (u8)(yaw + 3);
        roll = (u8)(roll + 1);
        ql3d_mat_euler(rot, pitch, yaw, roll);
        ql3d_begin(0);                                           /* fondo negro, borra solo las filas sucias */
        ndrawn = ql3d_draw(mi[cur].m, rot, px, py, pz);
        ql3d_end();

        /* ---- filas de la ventana modificadas en la pagina/buffer de este fotograma: las dibujadas ahora y las que borro ---- */
        r0 = ql3d_s.dmin; r1 = ql3d_s.dmax;                 /* vacio si r0 > r1 (objeto descartado) */
        if (ql3d_s.last[0] <= ql3d_s.last[1]) {
            if (r0 > r1) { r0 = ql3d_s.last[0]; r1 = ql3d_s.last[1]; }
            else { if (ql3d_s.last[0] < r0) r0 = ql3d_s.last[0]; if (ql3d_s.last[1] > r1) r1 = ql3d_s.last[1]; }
        }
        /* ---- si la ventana invade el texto, el texto se superpone: restaurar solo las filas afectadas.
         *      Con doble buffer se hace antes de cambiar de pagina (en la pagina oculta); con copia, despues de copiar ---- */
        if (npg == 2 && overlay && r0 <= r1) {
            int a = win_y0 + r0, b = win_y0 + r1;
            if (b > HUD_ROWS - 1) b = HUD_ROWS - 1;
            if (a <= b) rows_copy(pg[ql3d_s.cur], a, b);
        }
        t1 = ql_ticks();

        /* ---- hacer visible el fotograma: cambio de pagina (doble buffer) o copia a la pantalla de QDOS (solo las filas que cambian) ---- */
        ql3d_present();
        t2 = ql_ticks();
        if (npg == 1 && overlay && r0 <= r1) {
            int a = win_y0 + r0, b = win_y0 + r1;
            if (b > HUD_ROWS - 1) b = HUD_ROWS - 1;
            if (a <= b) rows_copy(pg[0], a, b);
        }

        /* ---- texto: cada HUD_PERIOD fotogramas o al cambiar de ventana/objeto ---- */
        if (changed || total_frames % HUD_PERIOD == 0) {
            hbeg(0); hs("F1 ALTO F2 ANCHO F3 OBJ F4 Z ESC"); hend();
            hbeg(1); hs("FPS "); hn(fps10 / 10L); hs("."); hn(fps10 % 10L); hs("  FRAME "); hn(ms_total); hs("MS"); hend();
            hbeg(2); hs("3D "); hn(ms_draw); hs(npg == 2 ? " FLIP " : " BLIT "); hn(ms_blit); hs(" HUD "); hn(ms_hud); hs(" MS"); hend();
            hbeg(3); hs("VENTANA "); hn(win_w); hs("x"); hn(win_h); hs(" FOCAL "); hn(FOCAL); hend();
            hbeg(4); hn(cur + 1); hs("/"); hn(NMODELS); hs(" "); hs(mi[cur].name); hend();
            hbeg(5); hs("V"); hn(mi[cur].nverts); hs(" C"); hn(mi[cur].nfaces); hs(" P"); hn(mi[cur].npts); hs(" RADIO "); hn(mi[cur].radius); hend();
            hbeg(6);
            if (ndrawn < 0L) hs("FUERA DE CAMPO");
            else {
                if (ndrawn == 0L) hs("PUNTO (<1PX)"); else { hs("CARAS "); hn(ndrawn); }
                hs(" FILAS "); hn(ql3d_s.dmin); hs("-"); hn(ql3d_s.dmax);
            }
            hend();
            hbeg(7); hs("X"); hn(px); hs(" Y"); hn(py); hs(" Z"); hn(pz); hs(" #"); hn(total_frames); hend();
            hud_refresh(changed);
            flush_input();                              /* KEYROW no consume las pulsaciones: vaciar la cola de la consola de vez en cuando */
        }
        changed = 0;

        t3 = ql_ticks();

        /* ---- estadisticas: ventana de 1 s ---- */
        acc_total += t3 - t0; acc_draw += t1 - t0; acc_blit += t2 - t1; acc_hud += t3 - t2;
        frames++; total_frames++;
        if (t3 - win_start >= 50L) {
            long dt = t3 - win_start;                        /* cuadros de 20 ms */
            fps10 = frames * 500L / dt;                      /* FPS con un decimal */
            ms_total = acc_total * 20L / frames;
            ms_draw = acc_draw * 20L / frames;
            ms_blit = acc_blit * 20L / frames;
            ms_hud = acc_hud * 20L / frames;
            frames = 0; acc_total = acc_draw = acc_blit = acc_hud = 0; win_start = t3;
        }
    }

    ql3d_auto_shutdown();
    sys_shutdown();
    ql_trap1(5L, -1L, 0L, 0L);                 /* MT.FRJOB: termina sin el "Press a key to exit" del runtime de c68 */
    return 0;
}
