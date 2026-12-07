/* host_shim.c - prueba de demo_fov en PC (make host): sustituye a QDOS y simula teclas.
 * Vuelca la pantalla simulada a PPM en los fotogramas indicados. Solo para pruebas. */
#include <stdio.h>
#include <stdlib.h>
#include "ql3d.h"

#ifdef QL3D_HOST_DUAL
static u16 scr2[32768];                 /* dos paginas de 32 KB */
#define scr scr2
#else
static u16 scr[16384];
#endif
extern short ql3d_host_shown;
u8 *host_screen = (u8 *)scr;
#ifdef QL3D_HOST_DUAL
#define SHOWN (scr + 16384 * ql3d_host_shown)
#else
#define SHOWN scr
#endif
static long ticks = 0, calls = 0, frame = -1;
#ifndef OUTDIR
#define OUTDIR "/tmp"
#endif
static const char *outdir = OUTDIR;
#ifdef SHIPS_TEST
/* recorre todos los modelos: ventana 256x256 y F3 cada 4 fotogramas; vuelca el 3o de cada uno */
#define NSCRIPT 0
#endif

/* guion: [fotograma desde, hasta) fila 0 / fila 1 */
typedef struct { int from, to, row, val; } ev;
static const ev script[] = {
    { 5, 6, 0, 0x02 },    /* F1: alto 64 */
    { 8, 9, 0, 0x08 },    /* F2: ancho 192 */
    { 11, 12, 0, 0x08 },  /* F2: ancho 256 */
    { 14, 15, 0, 0x02 },  /* F1: alto 128 */
    { 17, 18, 0, 0x02 },  /* F1: 192 */
    { 20, 21, 0, 0x02 },  /* F1: 256 */
    { 23, 24, 0, 0x10 },  /* F3: siguiente objeto */
    { 26, 36, 1, 0x02 },  /* izquierda mantenida */
    { 38, 48, 1, 0x04 },  /* arriba mantenida */
    { 50, 51, 0, 0x10 }, { 52, 53, 0, 0x10 }, { 54, 55, 0, 0x10 },
    { 56, 57, 0, 0x02 }, { 58, 59, 0, 0x08 }, { 60, 61, 0, 0x08 },
    { 63, 99, 1, 0x08 }   /* ESC */
};
static const int dump_at[] = { 4, 6, 10, 12, 15, 21, 24, 40, 49, 53, 62, 0 };
static int ships_test(int row, int f)
{
    int v = 0;
    if (row == 0) {
        if (f >= 2 && f <= 5) v |= (f % 2 == 0) ? 0x02 : 0x08;   /* F1, F2, F1, F2: 256x256 */
        if (f >= 6 && (f - 6) % 4 == 0) v |= 0x10;              /* F3 */
    }
    if (row == 1 && f >= 6 + 4 * 31 + 4) v |= 0x08;             /* ESC */
    return v;
}

static void dump(int f)
{
    static const unsigned char pal[8][3] = {{0,0,0},{0,0,255},{255,0,0},{255,0,255},{0,255,0},{0,255,255},{255,255,0},{255,255,255}};
    char name[256]; FILE *fp; int x, y;
    sprintf(name, "%s/f%03d.ppm", outdir, f);
    fp = fopen(name, "wb");
    fprintf(fp, "P6\n256 256\n255\n");
    for (y = 0; y < 256; y++)
        for (x = 0; x < 256; x++) {
            u16 w = SHOWN[y * 64 + x / 4]; int p = x & 3;
            int g = (w >> (15 - 2 * p)) & 1, r = (w >> (7 - 2 * p)) & 1, b = (w >> (6 - 2 * p)) & 1;
            fwrite(pal[g * 4 + r * 2 + b], 1, 3, fp);
        }
    fclose(fp);
}

long ql_ipc(char *blk)
{
    int row = blk[6], i, v = 0;
    if (row == 0) {                          /* primera lectura del fotograma */
#ifdef SHIPS_TEST
        if (frame >= 6 && (frame - 6) % 4 == 3) dump((frame - 6) / 4);
#else
        for (i = 0; dump_at[i]; i++) if (dump_at[i] == frame) dump(frame);
#endif
        frame++; ticks += 3 + (frame % 3);   /* tiempo simulado: 60-100 ms por fotograma */
    }
#ifdef SHIPS_TEST
    return ships_test(row, (int)frame);
#endif
    for (i = 0; i < (int)(sizeof(script) / sizeof(script[0])); i++)
        if (script[i].row == row && frame >= script[i].from && frame < script[i].to) v |= script[i].val;
    calls++;
    return v;
}
long ql_trap1(long d0, long d1, long d2, long d3) { (void)d1; (void)d2; (void)d3; if (d0 == 5) { printf("fin tras %ld fotogramas\n", frame); exit(0); } return 0; }
long ql_trap3(long d0, long d1, long d2, long d3, long a0, long a1) { (void)d0; (void)d1; (void)d2; (void)d3; (void)a0; (void)a1; return -1; }
void ql_tick_on(void) {}
void ql_tick_off(void) {}
long ql_ticks(void) { return ticks; }
void mt_dmode(short *mode, short *tv) { (void)tv; if (*mode < 0) *mode = 8; }
long fgetchid(void *f) { (void)f; return 1; }
