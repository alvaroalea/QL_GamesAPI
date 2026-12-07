/* Prueba en PC (x86-64) de la implementacion C de referencia: dibuja varios modelos y vuelca PPM */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ql3d.h"
#include "models/models.h"

static u16 screen0[16384], screen1[16384];

static void dump(const char *path, int w, int h, const u16 *scr, int x0, int y0, int scale)
{
    static const unsigned char pal[8][3] = {{0,0,0},{0,0,255},{255,0,0},{255,0,255},{0,255,0},{0,255,255},{255,255,0},{255,255,255}};
    FILE *f = fopen(path, "wb");
    int x, y, p, s, t;
    fprintf(f, "P6\n%d %d\n255\n", w * scale, h * scale);
    for (y = 0; y < h; y++)
        for (t = 0; t < scale; t++)
            for (x = 0; x < w; x++) {
                u16 wd = scr[(y0 + y) * 64 + (x0 + x) / 4];
                p = (x0 + x) & 3;
                { int g = (wd >> (15 - 2 * p)) & 1, r = (wd >> (7 - 2 * p)) & 1, b = (wd >> (6 - 2 * p)) & 1;
                  int c = g * 4 + r * 2 + b;
                  for (s = 0; s < scale; s++) fwrite(pal[c], 1, 3, f); }
            }
    fclose(f);
}

int main(int argc, char **argv)
{
    i16 rot[9];
    i32 n;
    const unsigned char *models[5];
    int i;
    models[0] = model_cube; models[1] = model_pyramid; models[2] = model_octa; models[3] = model_prism; models[4] = model_ship;

    ql3d_init((u8 *)screen0, (u8 *)screen1, 48, 31, 160, 128);
    ql3d_set_projection(110, 192);
    ql3d_set_znear(64);
    for (i = 0; i < 5; i++) {
        ql3d_begin(0);
        ql3d_mat_euler(rot, 20 + 7 * i, 30 + 11 * i, 5 + 3 * i);
        n = ql3d_draw(models[i], rot, 0, 0, 160);
        printf("modelo %d: caras dibujadas=%ld dmin=%d dmax=%d\n", i, (long)n, ql3d_s.dmin, ql3d_s.dmax);
        { char name[64]; u8 *scr = ql3d_end(); sprintf(name, "/tmp/host_%d.ppm", i); dump(name, 160, 128, (u16 *)scr, 48, 31, 2); }
    }
    return 0;
}
