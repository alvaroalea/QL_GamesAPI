/*
 * minimal.c - uso minimo de ql3d: una nave girando en una ventana de 160x128, buffer unico + copia a la pantalla de QDOS.
 *
 * Para el QL (XTC68):   make minimal        (ver examples/Makefile)   -> build/minimal
 * Comprobacion en PC:   gcc -DQL3D_HOST -I../include -I../tests/models -fsyntax-only minimal.c
 *
 * Antes hay que poner el modo 8 (MT.DMODE: trap #1, D0=$10, D1=8, D2=-1); aqui se supone puesto (p. ej. MODE 8 en SuperBASIC
 * antes de EXEC). Para doble buffer por hardware automatico usa ql3d_auto_init / ql3d_present (include/ql3d_sys.h), ver demo_fov.c.
 */
#include "ql3d.h"
#include "models.h"                      /* model_cube, model_pyramid, model_octa, model_prism, model_ship (tools/qlmodel.py) */

static u8  back[32768];                  /* buffer de trabajo de 32 KB (una pantalla de modo 8) */
static i16 rot[9];                       /* matriz objeto -> vista (2.14) */

int main(void)
{
    u8 angle;

    ql3d_init(back, (u8 *)0, 48, 31, 160, 128);   /* ventana 160x128 en (48,31); screen1 = NULL: un solo buffer */
    ql3d_set_projection(110, 192);                /* focal 110 px, aspecto de pixel de modo 8 */
    ql3d_set_znear(64);

    for (angle = 0; ; angle += 2) {               /* sin condicion de salida: un juego real lee el teclado */
        ql3d_begin(0);                            /* limpia solo el rectangulo sucio (fondo = negro) */
        ql3d_mat_euler(rot, 20, angle, 5);        /* pitch, yaw, roll */
        ql3d_draw(model_ship, rot, 0, 0, 220);    /* posicion (x, y, z) en espacio de vista */
        ql3d_end();
        ql3d_blit_to((u8 *)0x20000);              /* copia solo el rectangulo tocado a la pantalla de QDOS */
    }
    return 0;
}
