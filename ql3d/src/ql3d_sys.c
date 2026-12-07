/* ql3d_sys.c - ver include/ql3d_sys.h. En el QL necesita asm/ql3d_sys.s; con -DQL3D_HOST (PC) nunca hay doble buffer. */
#include "ql3d_sys.h"

#ifndef QL3D_HOST
extern long ql3d_hw_sysvars(void);
extern void ql3d_hw_page(long page, long sv);
#endif

#ifdef QL3D_HOST
i16 ql3d_host_shown = 0;                        /* pagina visible simulada (examples/host_shim.c) */
#endif
static i16 dual = -1;
static long sysv = 0L;
static u8 *scr0;
static i16 shown = 0;

i16 ql3d_dual_screen(void)
{
    if (dual < 0) {
#ifdef QL3D_HOST
#ifdef QL3D_HOST_DUAL
        dual = 1;                               /* prueba en PC del camino de doble buffer */
#else
        dual = 0;
#endif
#else
        sysv = ql3d_hw_sysvars();               /* MT.INF: A0 = variables del sistema */
        dual = (i16)(sysv >= 0x30000L);         /* en $28000: la segunda pagina es de QDOS, no hay doble buffer */
#endif
    }
    return dual;
}

void ql3d_auto_init(u8 *work, u8 *screen, i16 x0, i16 y0, i16 w, i16 h)
{
    scr0 = screen;
    if (ql3d_dual_screen()) {
        ql3d_init(screen, screen + 0x8000L, x0, y0, w, h);
#ifndef QL3D_HOST
        ql3d_hw_page(0L, sysv);
#endif
        shown = 0;
    } else {
        ql3d_init(work, (u8 *)0, x0, y0, w, h);
    }
}

void ql3d_present(void)
{
    if (dual > 0) {
#ifdef QL3D_HOST
        ql3d_host_shown = ql3d_s.cur;
#else
        shown = ql3d_s.cur;                     /* el buffer que acaba de dibujar ql3d_begin/draw/end */
        ql3d_hw_page((long)shown, sysv);
#endif
    } else {
        ql3d_blit_to(scr0);
    }
}

i16 ql3d_auto_pages(u8 **pages)
{
    if (pages) {
        pages[0] = scr0;
        if (dual > 0) pages[1] = scr0 + 0x8000L;
    }
    return (i16)(dual > 0 ? 2 : 1);
}

void ql3d_auto_shutdown(void)
{
#ifndef QL3D_HOST
    if (dual > 0) ql3d_hw_page(0L, sysv);
#endif
}
