/* showcase_host.c -- vuelca la pagina de muestra a PPM en PC: showcase_host mode8.ppm 8 | mode4.ppm 4 */
#include <stdio.h>
#include <stdlib.h>
#include "showcase.h"

int main(int argc, char **argv)
{
    static unsigned char scr[32768];
    qt_ctx c;
    int mode = argc > 2 ? atoi(argv[2]) : 8, x, y, k;
    FILE *f;
    qt_open(&c, scr, mode);
    showcase(&c);
    f = fopen(argc > 1 ? argv[1] : "out.ppm", "wb");
    fprintf(f, "P6\n%d %d\n255\n", c.w, c.h);
    for (y = 0; y < c.h; y++)
        for (x = 0; x < c.w; x++) {
            k = qt_getpixel(&c, x, y);
            fputc(k & 2 ? 255 : 0, f); fputc(k & 4 ? 255 : 0, f); fputc(k & 1 ? 255 : 0, f);
        }
    fclose(f);
    return 0;
}
