/* showcase_ql.c -- pagina de muestra en el QL (Mode 8 por omision; -DMODE4 para Mode 4; el modo de pantalla lo pone el programa
 * que lo lanza). Se sale con una tecla.
 *   qcc -DPLAT_QL -DQT_ASM -I../include -I. showcase_ql.c ../src/qltext.c ../src/fonts/*.c ../asm/qltext_asm.o -o showcase */
#include <stdio.h>
#include "showcase.h"

#ifdef MODE4
#define MODE QT_MODE4
#else
#define MODE QT_MODE8
#endif

int main(void)
{
    qt_ctx c;
    qt_open(&c, (void *)0x20000, MODE);
    showcase(&c);
    getchar();
    return 0;
}
