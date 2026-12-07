/* t_flip.c - comprueba el doble buffer por hardware en el sQLux: dibuja N fotogramas en las paginas $20000/$28000 alternando y
 * cambiando de pagina con el bit 7 de $18063. Termina con la pagina visible de cada fotograma en las marcas (10+k) y vuelca la pantalla.
 * Sin QDOS: modo supervisor con interrupciones enmascaradas (QDOS tiene sus variables en $28000 en el emulador). */
#include "qprof.h"
#include "ql3d.h"
#include "models.h"
#include "ships.h"
extern void t_super(void);
extern void ql3d_hw_page(long page);
extern long ql_trap1(long d0, long d1, long d2, long d3);
int main(void)
{
    i16 rot[9]; int f, i; i32 *p;
    ql_trap1(0x10L, 8L, -1L, 0L);               /* MT.DMODE: modo 8 */
    t_super();
    for (p = (i32 *)0x20000L, i = 0; i < 16384; i++) *p++ = 0L;
    ql3d_init((u8 *)0x20000L, (u8 *)0x28000L, 64, 64, 128, 128);
    ql3d_set_projection(110, 192); ql3d_set_znear(64);
    ql3d_pat_default();
    for (f = 0; f < 40; f++) ql3d_pat_set((i16)f, ship_pat[f][0], ship_pat[f][1]);
    for (f = 0; f < 21; f++) {
        ql3d_mat_euler(rot, (u8)(20 + 3 * f), (u8)(f * 16 + 5), (u8)(f * 5));
        ql3d_begin(0);
        ql3d_draw(ships[14].m, rot, 0, 0, 800);
        ql3d_end();
        PROF_MARK(10 + (ql3d_s.cur));
        ql3d_hw_page((long)ql3d_s.cur);
    }
    *(volatile i32 *)0x20000L = 0x77777777L; *(volatile i32 *)0x28000L = 0L; *(volatile i32 *)0x28004L = 0x77777777L; ql3d_hw_page(DUMPPAGE);
    PROF_MARK(255);
    for (;;) { }
    return 0;
}
